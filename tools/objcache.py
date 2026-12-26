"""Which objects a build has to compile (docs/HOOK.md, "What is compiled again").

An object goes by a key: the sha256 of everything that decides it, which is
the compiler (its programs and what they say of themselves), the command, the
environment a compiler reads, and the name and contents of each file the source
can include. tools/port.py (g++, clang) and tools/hook.py (VC6) both build with
it. An object that is there with its key stays; one that another worktree or
branch has compiled comes from the cache; the rest is compiled.

What a source can include is found by reading, conditions left aside, so it's
more than what it does include, never less: a name counts wherever the compiler
could look for it, so a new header in front of another changes the key as well.
g++ and clang then say what they did read (-MD), and an object that read
anything else isn't kept. Nor is one whose files changed meanwhile.

The cache is shared by every worktree: $MOON_CACHE, or moon2510/objects in
$XDG_CACHE_HOME (~/.cache). MOON_CACHE=off: none, and each worktree has only its
own objects. Over $MOON_CACHE_GB (10) the ones longest unused go. A file there
has its own sha256: a cut-off one is compiled again. It can be deleted at any time.
"""
from __future__ import annotations

import contextlib
import functools
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import threading
import time
from collections import Counter
from collections.abc import Callable, Iterable, Sequence
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import names  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
FORMAT = b"moon2510 object 1"           # another number when what's in a key or a file changes
HERE = "@ROOT@"                         # stands for the worktree in what's kept

# What g++, clang and VC6's cl read from the environment (and Nix's wrappers of the first two)
ENVIRONMENT = re.compile(r"CPATH|C_INCLUDE_PATH|CPLUS_INCLUDE_PATH|GCC_\w+|COMPILER_PATH|SOURCE_DATE_EPOCH|CCC_\w+"
                         r"|LANG|LANGUAGE|LC_ALL|LC_CTYPE|LC_MESSAGES|NIX_\w*(?:FLAGS|COMPILE|HARDENING)\w*|_?CL_?")
# Flags that have a compiler read or write files this module doesn't know of
UNKNOWN = re.compile(r"@|-fprofile|-fauto-profile|-fbranch-prob|--coverage|-ftest-coverage|-save-temps|--save-temps|-fplugin"
                     r"|-specs|--specs|-gsplit-dwarf|-fdump|-M|-B|-wrapper|-imacros|-Xclang|-fmodule|-ivfsoverlay|-Wp,|-Wa,")

INCLUDE = re.compile(rb"""^[ \t]*(?:/\*[^\n]*?\*/[ \t]*)*\#[ \t]*(?:/\*[^\n]*?\*/[ \t]*)*
                          (?:include|include_next|import|embed)\b[ \t]*(?:/\*[^\n]*?\*/[ \t]*)*
                          (?:<([^>\n]+)>|"([^"\n]+)"|(\w+))""", re.M | re.X)
ASKED = re.compile(rb'__has_(?:include|include_next|embed)[ \t]*\([ \t]*(?:<([^>\n]+)>|"([^"\n]+)")')
# A macro that names a header (FreeType's): whoever sees it may include it
NAMING = re.compile(rb'^[ \t]*#[ \t]*define[ \t]+(\w+)[ \t]+(?:<([^>\n]+)>|"([^"\n]+\.\w+)")', re.M)


def sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def placeless(text: str) -> str:
    """A text without the worktree's own path in it."""
    return text.replace(str(ROOT), HERE)


class Sign(NamedTuple):
    """What tells that a file was written again."""
    size: int
    modified: int
    changed: int
    node: int


def sign(path: str) -> Sign | None:
    try:
        s = os.stat(path)
    except OSError:
        return None
    return Sign(s.st_size, s.st_mtime_ns, s.st_ctime_ns, s.st_ino)


class Tool(NamedTuple):
    """A compiler with its flags: what tells it from others, and where it looks
    for headers. microsoft: whatever a name's case, and also beside the source
    for what a header includes by "..."."""
    identity: str
    quoted: tuple[str, ...]
    system: tuple[str, ...]
    always: tuple[str, ...] = ()
    microsoft: bool = False


class File(NamedTuple):
    sign: Sign | None
    sha: str
    includes: tuple[tuple[str, bool], ...]      # a name, and whether it's in "..."
    unknown: frozenset[str]                     # macros it includes by
    naming: frozenset[str]                      # macros of its own that name a header


class Inputs(NamedTuple):
    """What an object is made from; key is None if that can't be told."""
    key: str | None
    files: dict[str, File]


class Headers:
    """What the sources of one build include; each file is read once."""

    def __init__(self) -> None:
        self.files: dict[str, File] = {}
        self.found: dict[tuple[str, str, bool], str | None] = {}
        self.listed: dict[str, dict[str, str]] = {}
        self.nexts: dict[str, dict[tuple[str, Tool], tuple[str, ...]]] = {}
        self.there: dict[str, frozenset[str]] = {}

    def file(self, path: str) -> File:
        if known := self.files.get(path):
            return known
        at = sign(path)                         # before it's read: a later change shows
        data = Path(path).read_bytes()
        text = data.replace(b"\\\r\n", b"").replace(b"\\\n", b"")
        names_: dict[tuple[str, bool], None] = {}
        unknown, naming = set(), set()
        for system, quoted, macro in INCLUDE.findall(text):
            if macro:
                unknown.add(macro.decode())
            else:
                names_[os.fsdecode(system or quoted), bool(quoted)] = None
        for system, quoted in ASKED.findall(text):
            names_[os.fsdecode(system or quoted), bool(quoted)] = None
        for macro, system, quoted in NAMING.findall(text):
            naming.add(macro.decode())
            names_[os.fsdecode(system or quoted), bool(quoted)] = None
        if path.startswith(f"{ROOT}/build/"):    # made by a tool, maybe with the worktree's path in it
            data = data.replace(os.fsencode(ROOT), HERE.encode())
        self.files[path] = File(at, sha(data), tuple(names_), frozenset(unknown), frozenset(naming))
        return self.files[path]

    def forget(self, path: Path) -> None:
        """A file that this run has written again."""
        real = os.path.realpath(path)
        self.files.pop(real, None)
        self.nexts.pop(real, None)

    def find(self, directory: str, name: str, microsoft: bool) -> str | None:
        """The file a name is in a directory, by its real path."""
        asked = directory, name, microsoft
        if asked not in self.found:
            at: str | None = os.path.join(directory, name)
            if microsoft:
                at = directory
                for part in name.replace("\\", "/").split("/"):
                    at = os.path.join(at, part) if part in ("", ".", "..") else self.folded(at).get(part.lower())
                    if at is None:
                        break
            self.found[asked] = os.path.realpath(at) if at is not None and os.path.isfile(at) else None
        return self.found[asked]

    def folded(self, directory: str) -> dict[str, str]:
        if directory not in self.listed:
            try:
                self.listed[directory] = {n.lower(): os.path.join(directory, n) for n in os.listdir(directory)}
            except OSError:
                self.listed[directory] = {}
        return self.listed[directory]

    def next(self, path: str, beside: str, tool: Tool) -> tuple[str, ...]:
        """Every file that one's includes could be."""
        known = self.nexts.setdefault(path, {})
        asked = beside, tool
        if asked not in known:
            own = dict.fromkeys([os.path.dirname(path), *([beside] if tool.microsoft else [])])
            out: dict[str, None] = {}
            for name, quoted in self.file(path).includes:
                for directory in (*own, *tool.quoted, *tool.system) if quoted else tool.system:
                    if at := self.find(directory, name, tool.microsoft):
                        out[at] = None
            known[asked] = tuple(out)
        return known[asked]

    def closure(self, source: Path, tool: Tool, forced: Sequence[str] = ()) -> dict[str, File]:
        """The source and every file it can include. forced: -include's names."""
        first = os.path.realpath(source)
        beside = os.path.dirname(first)
        todo = [first]
        for name in forced:
            for directory in (os.getcwd(), beside, *tool.quoted, *tool.system):
                for one in (name, name + ".gch", name + ".pch"):
                    if at := self.find(directory, one, tool.microsoft):
                        todo.append(at)
        for name in tool.always:
            todo += [at for d in tool.system if (at := self.find(d, name, tool.microsoft))]
        seen: dict[str, File] = {}
        while todo:
            path = todo.pop()
            if path not in seen:
                seen[path] = self.file(path)
                todo += self.next(path, beside, tool)
        for directory in {os.path.dirname(p) for p in seen if p.startswith(f"{ROOT}/")}:
            if directory not in self.there:
                self.there[directory] = headers_in(directory)
        return seen

    def inputs(self, source: Path, tool: Tool, command: Sequence[str], forced: Sequence[str] = ()) -> Inputs:
        """command: with nothing in it of where the object goes."""
        files = self.closure(source, tool, forced)
        # What includes by a macro that names nothing here can't be told for VC6, which doesn't say what it read
        unknown = {m for f in files.values() for m in f.unknown} - {m for f in files.values() for m in f.naming}
        if any(UNKNOWN.match(word) for word in command) or (tool.microsoft and unknown):
            return Inputs(None, files)
        environment = sorted((k, v) for k, v in os.environ.items() if ENVIRONMENT.fullmatch(k))
        said = [tool.identity, list(command), os.getcwd(), environment, sorted((p, f.sha) for p, f in files.items())]
        return Inputs(sha(FORMAT + placeless(json.dumps(said, ensure_ascii=False)).encode(errors="surrogateescape")), files)

    def unchanged(self, inputs: Inputs) -> bool:
        """Whether the files are still what the key was made from, and no
        header of the worktree's is new beside them."""
        return (all(sign(p) == f.sign for p, f in inputs.files.items())
                and all(headers_in(d) <= self.there[d] for d in {os.path.dirname(p) for p in inputs.files} if d in self.there))


def headers_in(directory: str) -> frozenset[str]:
    return frozenset(n for n in os.listdir(directory) if n.lower().endswith((".h", ".gch", ".pch")))


# --- the compilers --------------------------------------------------------------

def ours(path: str) -> bool:
    """Whether it's in the worktree."""
    return os.path.realpath(path).startswith(f"{ROOT}/")


def programs(found: Iterable[str | None]) -> str:
    """The programs' files, and those of the libraries they load, as they are now."""
    out: dict[str, Sign | None] = {}
    for path in found:
        if path and os.path.isabs(path):
            out[os.path.realpath(path)] = sign(path)
            with contextlib.suppress(OSError):
                loads = subprocess.run(["ldd", path], capture_output=True, text=True, check=False).stdout
                out |= {os.path.realpath(p): sign(p) for p in re.findall(r"(/\S+) \(0x", loads)}
    return repr(sorted(out.items()))


ASKING = threading.Lock()                       # so that a build's threads don't all ask a compiler the same


@functools.cache
def gnu(cxx: str, flags: tuple[str, ...]) -> Tool:
    """g++ or clang++ with these flags (none of them -include): what it says of
    itself with -v has its version, its own defaults and its directories.
    $MOON_COMPILER: it's in a container, whose image that names (tools/appimage.py).
    What's in there can't be read from here, and the image's name stands for it all."""
    def ask(*words: str) -> str:
        r = subprocess.run([cxx, *words], capture_output=True, text=True, check=False, env={**os.environ, "LC_ALL": "C"})
        return r.stderr or r.stdout
    said = ask(*flags, "-v", "-E", "-x", "c++", "/dev/null")
    parts = re.search(r'^#include "\.\.\." search starts here:\n(.*?)^#include <\.\.\.> search starts here:\n(.*?)^End of search list', said, re.M | re.S)
    if parts is None:
        raise RuntimeError(f"{cxx} doesn't say where it looks for headers: {said[-500:]}")
    quoted, system = (tuple(line.strip() for line in part.splitlines()) for part in parts.groups())
    if image := os.environ.get("MOON_COMPILER"):
        return Tool(said + image, tuple(filter(ours, quoted)), tuple(filter(ours, system)), ("stdc-predef.h",))
    parted = [shutil.which(ask(f"-print-prog-name={p}").strip()) for p in ("cc1plus", "as")]
    return Tool(said + programs([shutil.which(cxx), *parted]), quoted, system, ("stdc-predef.h",))


@functools.cache
def vc6() -> Tool:
    """VC6's cl under Wine, as tools/vc6.sh runs it: its programs by their
    contents, and Wine's by its version and the C library its programs use."""
    at = names.vc6()
    wine = shutil.which("wine")
    said = subprocess.run([wine, "--version"], capture_output=True, text=True, check=False).stdout if wine else ""
    files = [f for f in sorted((at / "bin").glob("*")) if f.suffix.lower() in (".exe", ".dll")]
    files += [ROOT / "tools" / "vc6.sh", *sorted((at.parent / "prefix/drive_c/windows").glob("sys*/msvcrt.dll"))]
    identity = [said, programs([wine]), [(f.name, sha(f.read_bytes())) for f in files]]
    return Tool(json.dumps(identity), (), tuple(str(at / d / "include") for d in (".", "atl", "mfc")), microsoft=True)


# --- the cache ------------------------------------------------------------------

class Kept(NamedTuple):
    log: str
    obj: bytes                                  # empty: it doesn't compile, for what log says


class Cache:
    def __init__(self, at: Path, limit: int) -> None:
        self.at, self.limit = at, limit

    def path(self, key: str) -> Path:
        return self.at / key[:2] / key[2:]

    def get(self, key: str) -> Kept | None:
        path = self.path(key)
        try:
            data = path.read_bytes()
        except OSError:
            return None
        try:
            head, rest = data.split(b"\n", 1)
            digest, body = rest.split(b"\n", 1)
            if head != FORMAT or sha(body).encode() != digest:
                raise ValueError
            whose, length, body = body.split(b"\n", 2)
            if whose.decode() != key:
                raise ValueError
        except ValueError:                      # cut off, or not one of ours
            path.unlink(missing_ok=True)
            return None
        with contextlib.suppress(OSError):
            os.utime(path)                      # used now, for trim
        return Kept(body[:int(length)].decode(), body[int(length):])

    def put(self, key: str, kept: Kept) -> None:
        """Whole or not at all; a cache that can't be written is none."""
        log = kept.log.encode()
        body = b"%s\n%d\n%s%s" % (key.encode(), len(log), log, kept.obj)
        path = self.path(key)
        with contextlib.suppress(OSError):
            path.parent.mkdir(parents=True, exist_ok=True)
            write_whole(path, b"%s\n%s\n%s" % (FORMAT, sha(body).encode(), body))

    def trim(self) -> None:
        """Over the limit, the ones longest unused go, down to four fifths of it."""
        files: list[tuple[float, int, str]] = []
        for directory in self.at.glob("??"):
            with contextlib.suppress(OSError):
                for f in os.scandir(directory):
                    with contextlib.suppress(OSError):
                        s = f.stat()
                        if not f.name.startswith("."):
                            files.append((s.st_mtime, s.st_size, f.path))
                        elif s.st_mtime < time.time() - 3600:       # a build that was ended left it
                            os.unlink(f.path)
        total = sum(size for _, size, _ in files)
        if total <= self.limit:
            return
        for _, size, path in sorted(files):
            if total <= self.limit * 4 // 5:
                break
            with contextlib.suppress(OSError):
                os.unlink(path)
            total -= size


def write_whole(path: Path, data: bytes) -> None:
    """A file that's never seen half written, whoever else writes it."""
    handle, part = tempfile.mkstemp(prefix=".", dir=path.parent)
    try:
        with os.fdopen(handle, "wb") as f:
            f.write(data)
        os.replace(part, path)
    except BaseException:
        Path(part).unlink(missing_ok=True)
        raise


def shared() -> Cache | None:
    given = os.environ.get("MOON_CACHE", "")
    if given.lower() in ("off", "no", "0"):
        return None
    home = os.environ.get("XDG_CACHE_HOME", "")
    home = home if os.path.isabs(home) else os.path.expanduser("~/.cache")
    if not given and not os.path.isabs(home):   # nobody's home, as in some containers
        return None
    return Cache(Path(given or f"{home}/moon2510/objects").absolute(), int(float(os.environ.get("MOON_CACHE_GB") or 10) * 1e9))


# --- a build --------------------------------------------------------------------

class Ran(NamedTuple):
    """What a compiler did: whether it went well, what it said, and the files it
    says it read, if it does."""
    good: bool
    log: str
    read: frozenset[str] | None = None


class Got(NamedTuple):
    good: bool
    log: str
    how: str                                    # "there", "cache" or "compiled"


class Build:
    """One run's objects. finish does more to each object after it was compiled
    or taken from the cache, and finished says by what: another, and it's done again."""

    def __init__(self, finish: Callable[[Path], None] = lambda obj: None, finished: str = "") -> None:
        self.headers = Headers()
        self.cache = shared()
        self.finish, self.finished = finish, finished
        self.count: Counter[str] = Counter()
        self.stored = False

    def get(self, obj: Path, inputs: Inputs, compile_: Callable[[Path], Ran]) -> Got:
        """The object at obj, however; compile_ makes one at the path it's given."""
        got = self._get(obj, inputs, compile_)
        self.count[got.how] += 1
        return got

    def _get(self, obj: Path, inputs: Inputs, compile_: Callable[[Path], Ran]) -> Got:
        beside = obj.with_name(obj.name + ".made")      # the key obj is there by, and what it holds
        key = inputs.key
        if key:
            with contextlib.suppress(OSError, ValueError, KeyError, TypeError):
                made = json.loads(beside.read_text())
                if (made["key"], made["finished"]) == (key, self.finished) and made["object"] == sha(obj.read_bytes()):
                    return Got(True, made["log"].replace(HERE, str(ROOT)), "there")
        obj.unlink(missing_ok=True)
        beside.unlink(missing_ok=True)
        how = "cache"
        kept = self.cache.get(key) if self.cache and key else None
        part = obj.with_name(f"{obj.name}.{os.getpid()}.part")
        try:
            if kept is None:
                how = "compiled"
                ran = compile_(part)
                good = ran.good and part.exists()
                kept = Kept(placeless(ran.log), part.read_bytes() if good else b"")
                if (ran.read is not None and not ran.read <= inputs.files.keys()) or not self.headers.unchanged(inputs):
                    key = None                  # used now, and compiled again the next time
                if key and self.cache and (good or only_errors(ran.log)):
                    self.cache.put(key, kept)
                    self.stored = True
            if not kept.obj:
                return Got(False, kept.log.replace(HERE, str(ROOT)), how)
            if how == "cache":
                part.write_bytes(kept.obj)
            self.finish(part)
            done = sha(part.read_bytes())
            os.replace(part, obj)
        finally:
            part.unlink(missing_ok=True)
        if key:
            write_whole(beside, json.dumps({"key": key, "finished": self.finished, "object": done, "log": kept.log}).encode())
        return Got(True, kept.log.replace(HERE, str(ROOT)), how)

    def end(self) -> str:
        """The cache kept to its size; how many objects came from where since the last time."""
        if self.cache and self.stored:
            self.cache.trim()
        count, self.count, self.stored = self.count, Counter(), False
        return f"{count['compiled']} compiled, {count['cache']} from the cache, {count['there']} there already"


def only_errors(log: str) -> bool:
    """Whether g++ or clang refused the source's own lines, which they would
    again; not that a header is missing, the disk is full or they were ended."""
    errors = [line for line in log.splitlines() if re.search(r"error:|[Kk]illed|terminated|signal ", line)]
    return bool(errors) and all(re.match(r"\S[^:]*:\d+:\d+: error: ", line) for line in errors)


def compile_gnu(build: Build, words: Sequence[str], source: Path, obj: Path) -> Got:
    """A source by g++ or clang++; words: the compiler and its flags."""
    given = iter(words[1:])
    flags: list[str] = []
    forced: list[str] = []
    for word in given:
        if word == "-include":
            forced.append(next(given))
        else:
            flags.append(word)
    with ASKING:
        tool = gnu(words[0], tuple(flags))
    inputs = build.headers.inputs(source, tool, [*words, str(source)], forced)

    def compile_(part: Path) -> Ran:
        said = part.with_suffix(".d")
        r = subprocess.run(["nice", "-n", "10", *words, "-MD", "-MF", str(said), "-c", str(source), "-o", str(part)],
                           capture_output=True, text=True, check=False, env={**os.environ, "PWD": os.getcwd()})
        try:
            read = gnu_read(said)
            if os.environ.get("MOON_COMPILER"):
                read = frozenset(filter(ours, read))
        except OSError:
            read = frozenset({"nothing said"})
        said.unlink(missing_ok=True)
        return Ran(r.returncode == 0, r.stderr, read)
    return build.get(obj, inputs, compile_)


def gnu_read(depfile: Path) -> frozenset[str]:
    """The files that g++ or clang say they read (-MD -MF), by their real paths."""
    text = depfile.read_text().replace("\\\n", " ").partition(": ")[2]
    words = re.findall(r"(?:\\.|[^\s\\])+", text)
    return frozenset(os.path.realpath(re.sub(r"\\(.)", r"\1", w).replace("$$", "$")) for w in words)
