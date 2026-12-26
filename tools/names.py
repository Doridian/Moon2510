#!/usr/bin/env python3
"""Our own names for what the original's strings don't name (docs/NAMING.md).

  names.py check          the table (config/lostsouls/names*.tsv) well-formed, its
                          names free and in the style of their kind (CI)
  names.py find X..       what's named so: a name, an address of either game's
                          (0x569920), an address name (FUN_00569920) or a part
                          of one of those, with where src/ has it
  names.py take FILE..    lines "present name, new name, what it rests on" into
                          the table; those that can't be are listed, with why
  names.py rename X NAME  another name for what has one, in the table (what it
                          rests on may follow) and in the code
  names.py apply          the table's names into src/, hook/, port/ and docs/;
                          run it again after merging code with address names;
                          --renames FILE: other names for what src/ has a name
                          for already, in the same step (lines as for take)
  names.py proof OLD NEW  whether two directories of objects are the same but
                          for the names (build/lostsouls/hook/obj/src before
                          and after, or the native build's)

The table is the one place that ties a name of ours to an address. Its first
column is the address name (FUN_x, Class_x::field_4), which stays the key: the
tables in config/, the tools and their output go by it, before and after a
renaming, so none of them changes when a name does. Two doors lead there:
tools/hook.py puts the address names back into each object VC6 has compiled
(restore), and game.named() takes either name.

apply goes by clang's reading of the code for members (tools/names_refs.cpp,
which it builds: clang's development files and VC6's headers are needed), so
field_4 is renamed in one class and not in another. Afterwards it reads the
code again: every name has to stand for the same thing as before.
"""
from __future__ import annotations

import argparse
import concurrent.futures
import functools
import hashlib
import os
import pickle
import re
import shutil
import struct
import subprocess
import sys
from bisect import bisect_right
from collections import Counter, defaultdict
from collections.abc import Iterable
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game  # noqa: E402

ROOT = game.ROOT
CONFIG = game.GAMES["lostsouls"].config
# one table in several files: the repository takes none over 512 KB (tools/guard.py)
FILES = {
    "names.tsv": "classes, structs and globals",
    "names-functions.tsv": "functions outside classes, and those of several (*::)",
    "names-members-1.tsv": "members of the classes (Class_) with the first game's vtable below 0x734000",
    "names-members-2.tsv": "members of the classes (Class_) with the first game's vtable from 0x734000 on",
    "names-members-3.tsv": "members of all other types",
}
TABLES = tuple(CONFIG / name for name in FILES)
HELPER = ROOT / "tools" / "names_refs.cpp"
OUT = ROOT / "build" / "names"
TRIED = OUT / "tried"          # the text apply gave up on
# "none" is a member of a template's parameter that no instantiation places
KINDS = ("class", "function", "global", "field", "none")

ADDRESS = re.compile(r"[A-Za-z]\w*?_[0-9a-f]{8}(?:_\w+)?")
MEMBER = re.compile(r"(?:field|bits|unknown|slot)_\w+")
CAMEL = re.compile(r"[A-Z][a-z0-9]+(?:[A-Z][a-z0-9]*)*")
SNAKE = re.compile(r"[a-z][a-z0-9]*(?:_[a-z0-9]+)*")
WORDS = frozenset("""
    asm auto bool break case catch char class const const_cast continue default delete do double dynamic_cast else enum
    explicit export extern false float for friend goto if inline int long mutable namespace new operator private
    protected public register reinterpret_cast return short signed sizeof static static_cast struct switch template this
    throw true try typedef typeid typename union unsigned using virtual void volatile wchar_t while and and_eq bitand
    bitor compl not not_eq or or_eq xor xor_eq alignas alignof constexpr decltype noexcept nullptr static_assert
    thread_local concept requires import module final override linux unix i386
    near far small hyper interface environ errno stdin stdout stderr min max offsetof assert pascal cdecl major minor
    makedev signal random index abs main exit time clock remove rename
    """.split())


class NamesError(Exception):
    pass


class Row(NamedTuple):
    old: str            # the address name, with its class's for one class's member
    name: str           # ours
    kind: str
    where: str          # Lost Souls' address, or +offset of a field
    basis: str          # what in the code it rests on
    line: int = 0
    file: str = ""

    @property
    def owner(self) -> str:
        return self.old.rpartition("::")[0]

    @property
    def token(self) -> str:
        return self.old.rpartition("::")[2]

    @property
    def home(self) -> str:
        """The file it belongs in."""
        if not self.owner:
            return "names-functions.tsv" if self.kind == "function" else "names.tsv"
        if self.owner == "*":
            return "names-functions.tsv"
        if m := re.match(r"Class_([0-9a-f]{8})", self.owner):
            return "names-members-1.tsv" if m[1] < "00734000" else "names-members-2.tsv"
        return "names-members-3.tsv"


HEADER = """\
# Our own names for what the original's strings don't name (docs/NAMING.md): the
# developers' are in symbols.tsv and classes.tsv, with their evidence. The table is
# in several files, names*.tsv; this one has the {what}.
# Columns: address name	name	kind	where	what in the code it rests on
# address name: what the tables and tools go by, with the first game's address (FUN_,
# DAT_, Class_, Type_) or Lost Souls' (LS_, LSDAT_, LSClass_, LSType_); a member's has its
# class before it, "Class::", or "*::" where it's one function in many classes. where: Lost
# Souls' address, or a field's offset. Sorted; written by tools/names.py take, read by all
# through names.py.
"""


def read(paths: Iterable[Path] = TABLES, errors: list[str] | None = None) -> list[Row]:
    out: list[Row] = []
    for path in paths:
        if not path.exists():
            continue
        for n, line in enumerate(path.read_text().splitlines(), 1):
            if not line.strip() or line.startswith("#"):
                continue
            c = line.split("\t")
            if len(c) != 5:
                message = f"{path.name}:{n}: want 5 tab-separated columns"
                if errors is None:
                    raise NamesError(message)
                errors.append(message)
                continue
            out.append(Row(*c, n, path.name))
    return out


def order(row: Row) -> tuple[int, str]:
    return KINDS.index(row.kind) if row.kind in KINDS else len(KINDS), row.old


def write(rows: Iterable[Row]) -> None:
    by_file: dict[str, list[Row]] = {name: [] for name in FILES}
    for r in rows:
        by_file[r.home].append(r)
    for name, what in FILES.items():
        text = HEADER.format(what=what) + "".join("\t".join(r[:5]) + "\n" for r in sorted(by_file[name], key=order))
        path = CONFIG / name
        if not path.exists() or path.read_text() != text:
            path.write_text(text)


# --- between the two names ------------------------------------------------------

class Names:
    """The table, both ways."""

    def __init__(self, rows: list[Row]) -> None:
        self.rows = rows
        self.classes = {r.name: r.old for r in rows if r.kind == "class"}
        self.new_classes = {r.old: r.name for r in rows if r.kind == "class"}
        self.flat = {r.name: r.old for r in rows if r.kind in ("function", "global") and not r.owner}
        self.members = {(r.owner, r.name): r.token for r in rows if r.kind in ("function", "global") and r.owner}
        self.fields = {(r.owner, r.name): r.token for r in rows if r.kind == "field"}
        self.folded = {r.name: r.token for r in rows if r.owner == "*"}
        self.new = {r.old: r.name for r in rows}
        # a class's name after the letter that says class, struct, union, enum
        # or template in a symbol
        self.any = {*self.classes, *self.flat, *(name for _, name in self.members)}

    def member(self, owner: str, name: str) -> str | None:
        """The address name of a class's function by ours, if there's one."""
        return self.members.get((owner, name)) or self.folded.get(name)

    def old(self, name: str) -> str:
        """The address name of a plain name (A::B::f, f, A::vftable), whole or
        in part ours; any other as it is."""
        parts = name.split("::")
        owner = "::".join(self.old_class(p) for p in parts[:-1])
        last = parts[-1]
        if owner and (token := self.member(owner, last) or self.fields.get((owner, last))):
            last = token
        elif not owner and (token := self.flat.get(last) or self.folded.get(last)):
            last = token
        elif last.startswith("~"):
            last = "~" + self.old_class(last[1:])
        else:
            last = self.old_class(last)
        return f"{owner}::{last}" if owner else last

    def old_class(self, name: str) -> str:
        return self.classes.get(name, name)

    def shown(self, name: str) -> str:
        """Our name of an address name; any other as it is."""
        owner, _, last = name.rpartition("::")
        last = self.new.get(name) or self.new.get(f"*::{last}") or last
        return "::".join([*(self.new_classes.get(p, p) for p in owner.split("::")), last]) if owner else last

    def old_text(self, text: str) -> str:
        """A demangled name, or a piece of source, with address names."""
        if not self.any:
            return text
        return re.sub(r"(?<![\w:])~?[A-Za-z_]\w*(?:::~?[A-Za-z_]\w*)*",
                      lambda m: self.old(m[0]), text)

    def old_symbol(self, symbol: str) -> str:
        """A symbol of VC6's with address names, as if src/ had them."""
        if not self.any or symbol.startswith(("??_C", "__real@", "$", ".")):
            return symbol
        # a static of a function's, and the bit that says it's made: ?x@?1? and
        # then the function's own, a _ before it all
        if m := re.fullmatch(r"(_?\?\$?\w+@\?\w+\?)(\?.*)", symbol):
            return m[1] + self.old_symbol(m[2])
        if not symbol.startswith("?"):          # _f, _f@8, @f@8, __imp__f
            m = re.fullmatch(r"([_@])(\w+?)((?:@\d+)?)", symbol)
            return m[1] + self.flat.get(m[2], m[2]) + m[3] if m else symbol
        out = symbol.split("@")
        # what the symbol names: ?name@Class@Outer@@, or in ??0Class@@ (a
        # constructor), ??_7Class@@ (a vtable) and ??$name@..@ (a template) after the mark
        m = re.match(r"\?(?:\?(?:_[A-Z0-9]|[A-Z0-9])|\?\$)?", out[0])
        mark = m[0] if m else "?"
        classes = [self.old_class(p) for p in self._outer(out[1:])]
        first = out[0][len(mark):]
        owner = "::".join(reversed(classes))
        plain = mark in ("?", "??$")
        if plain and owner and (token := self.member(owner, first)):
            out[0] = mark + token
        elif plain and not owner and first in self.flat:
            out[0] = mark + self.flat[first]
        else:
            out[0] = mark + self.old_class(first)
        for i, piece in enumerate(out[1:], 1):
            out[i] = self._piece(piece)
        return "@".join(out)

    @staticmethod
    def _outer(pieces: list[str]) -> list[str]:
        """The classes around the name a symbol begins with."""
        if pieces and (m := re.fullmatch(r"\?\$(\w+)", pieces[0])):       # one of a template's
            return [m[1]]
        out: list[str] = []
        for p in pieces:
            if not re.fullmatch(r"[A-Za-z_]\w*", p):
                break
            out.append(p)
        return out

    def _piece(self, piece: str) -> str:
        """One of a symbol's pieces between two @: a class's name by itself,
        or with what's before it (PAVBuilding, ?1??start for a static of a
        function's)."""
        if piece in self.classes:
            return self.classes[piece]
        m = re.fullmatch(r"(\?.*\?|\?)(\w+)", piece)
        if m and m[2] in self.flat:
            return m[1] + self.flat[m[2]]
        for m in re.finditer(r"[UVT]|W4|\$", piece):
            if piece[m.end():] in self.classes:
                return piece[:m.end()] + self.classes[piece[m.end():]]
        return piece


@functools.cache
def names() -> Names:
    return Names(read())


def old(name: str) -> str:
    """The address name of a name, whichever it is: what the tables have."""
    return names().old(name)


def shown(name: str) -> str:
    """The name src/ has for an address name."""
    return names().shown(name)


def old_list(text: str) -> str:
    """--hooks-off's NAMES with address names: with commas or spaces between,
    a ! before some."""
    return ",".join("!" * word.startswith("!") + old(word.removeprefix("!")) for word in re.split(r"[,\s]+", text))


def source(path: Path) -> str:
    """A file of src/ with address names, for what looks things up in its text."""
    return names().old_text(path.read_text(encoding="utf-8"))


def restore(path: Path) -> None:
    """Puts the address names back into the symbols of an object that VC6 has
    compiled, so that whatever reads or links it goes by those."""
    d = path.read_bytes()
    symoff, nsym = struct.unpack_from("<II", d, 8)
    strtab = symoff + 18 * nsym
    table = bytearray(d[symoff:strtab])
    strings = bytearray(d[strtab:])
    known = names()
    changed = False
    i = 0
    while i < nsym:
        o = 18 * i
        if table[o:o + 4] == bytes(4):
            at = struct.unpack_from("<I", table, o + 4)[0]
            name = bytes(strings[at:strings.index(0, at)]).decode("latin-1")
        else:
            name = bytes(table[o:o + 8]).rstrip(b"\0").decode("latin-1")
        was = known.old_symbol(name)
        if was != name:
            changed = True
            raw = was.encode("latin-1")
            if len(raw) <= 8:
                table[o:o + 8] = raw.ljust(8, b"\0")
            else:
                struct.pack_into("<II", table, o, 0, len(strings))
                strings += raw + b"\0"
        i += 1 + table[o + 17]
    if changed:
        struct.pack_into("<I", strings, 0, len(strings))
        path.write_bytes(d[:symoff] + bytes(table) + bytes(strings))


# --- the check ------------------------------------------------------------------

def vc6() -> Path:
    given = os.environ.get("VC6_DIR")
    share = Path(os.environ.get("XDG_DATA_HOME") or Path.home() / ".local/share")
    return (Path(given) if given else share / "moon2510" / "vc6") / "vc98"


@functools.cache
def taken() -> frozenset[str]:
    """What Windows' and the C library's headers name: port/include's always,
    VC6's where they are."""
    found = set(WORDS)
    paths = [*(ROOT / "port" / "include").rglob("*.h")]
    if (include := vc6() / "include").exists():
        paths += [include / f for f in ("windef.h", "winbase.h", "wingdi.h", "winuser.h", "winnt.h", "winreg.h",
                                        "mmsystem.h", "winsock.h", "objbase.h", "stdlib.h", "stdio.h", "string.h",
                                        "math.h", "ddraw.h", "dsound.h", "dinput.h", "basetsd.h", "shellapi.h", "winerror.h",
                                        "commdlg.h", "ole2.h", "unknwn.h", "objidl.h", "winnls.h", "time.h", "io.h")]
    for path in paths:
        if path.exists():
            text = re.sub(r"//[^\n]*|/\*.*?\*/", " ", path.read_text("latin-1"), flags=re.S)
            # declared, or a macro's own name; an argument's name is free
            found.update(re.findall(r"^[ \t]*#[ \t]*define[ \t]+(\w+)", text, re.M))
            found.update(re.findall(r"\b(\w+)\s*\(", text))
            found.update(re.findall(r"\b(?:struct|class|union|enum|interface)\s+(\w+)", text))
            found.update(re.findall(r"\b(\w+)\s*;", re.sub(r"\{[^{}]*\}", "", text)))
    return frozenset(found)


@functools.cache
def developers() -> frozenset[str]:
    """The classes the original's strings name (classes.tsv's name column)."""
    found: set[str] = set()
    for one in game.GAMES.values():
        for line in (one.config / "classes.tsv").read_text().splitlines():
            c = line.split("\t")
            if line[:1] != "#" and len(c) > 2 and re.fullmatch(r"C[A-Z]\w*", c[1]):
                found.add(c[1])
    return frozenset(found)


def style(row: Row) -> str:
    """What's wrong with a name by itself, or nothing."""
    if row.kind == "class":
        if not CAMEL.fullmatch(row.name):
            return "" if row.name in developers() else "a class is CamelCase"
        if row.name in taken():
            return "Windows' headers have it"
    else:
        if not SNAKE.fullmatch(row.name):
            return "all but classes is snake_case"
        # a member hides Windows' function, a macro hides the member
        if row.name in WORDS or row.kind != "field" and not row.owner and row.name in taken():
            return "C++ or the system's headers have it"
    if ADDRESS.fullmatch(row.name) or MEMBER.fullmatch(row.name):
        return "that's an address name"
    return ""


def problems(rows: list[Row]) -> list[str]:
    """What's wrong with the table, by itself."""
    out: list[str] = []
    seen: dict[str, Row] = {}
    outside: dict[str, Row] = {}
    inside: dict[tuple[str, str], Row] = {}
    classes = {r.name for r in rows if r.kind == "class"}
    previous: Row | None = None
    for r in rows:
        at = f"{r.file}:{r.line}: {r.old}"
        if r.kind not in KINDS[:4]:
            out.append(f"{at}: kind {r.kind!r} isn't one of {', '.join(KINDS[:4])}")
            continue
        if wrong := style(r):
            out.append(f"{at}: {r.name}: {wrong}")
        if not r.basis.strip() or r.basis.strip().upper().startswith("TODO"):
            out.append(f"{at}: no word of what the name rests on")
        if r.kind == "field":
            if not r.owner or not MEMBER.fullmatch(r.token):
                out.append(f"{at}: a field is Class::field_x")
            if not re.fullmatch(r"\+[0-9a-f]+(\.\d+)?|-", r.where):
                out.append(f"{at}: {r.where!r} isn't an offset")
        else:
            if not ADDRESS.fullmatch(r.token):
                out.append(f"{at}: not an address name")
            if not re.fullmatch(r"[0-9a-f]{8}|-", r.where):
                out.append(f"{at}: {r.where!r} isn't an address")
        if r.file and r.file != r.home:
            out.append(f"{at}: belongs in {r.home} (tools/names.py take, with no file, puts it there)")
        if previous is not None and previous.file == r.file and order(previous) > order(r):
            out.append(f"{at}: not sorted (tools/names.py take, with no file, sorts)")
        previous = r
        if (other := seen.setdefault(r.old, r)) is not r:
            out.append(f"{at}: also in {other.file}:{other.line}")
        if r.owner:
            other = inside.setdefault((r.owner, r.name), r)
        else:
            other = outside.setdefault(r.name, r)
        if other is not r and other.old != r.old:
            out.append(f"{at}: {r.name} is also {other.old}'s")
    for r in rows:
        for part in r.owner.split("::"):
            if part in classes:
                out.append(f"{r.file}:{r.line}: {r.old}: a class goes by its address name here")
        # an address name with two names is one function in several classes
        # that the linker folded: each class's name is said by itself
        if r.owner not in ("", "*") and (every := seen.get(f"*::{r.token}")):
            out.append(f"{r.file}:{r.line}: {r.old}: {every.file}:{every.line} names it for every class")
        # VUnit after a V in a symbol would be read as Unit, with a V before it
        if r.kind == "class" and r.name[0] in "UVT" and r.name[1:] in classes:
            out.append(f"{r.file}:{r.line}: {r.name} and {r.name[1:]} can't be told apart in a symbol")
    return out


# --- what clang says ------------------------------------------------------------

class Ref(NamedTuple):
    file: str
    offset: int
    name: str
    kind: str           # field, method, function, global, local, type, constant, none
    owner: str
    what: str           # declared, used, based, pasted
    at: str             # a field's offset, by VC6's rules where it compiles the file; "virtual"


def helper() -> Path:
    out = OUT / "names_refs"
    if not out.exists() or out.stat().st_mtime < HELPER.stat().st_mtime:
        OUT.mkdir(parents=True, exist_ok=True)
        try:
            flags = subprocess.run(["llvm-config", "--cxxflags", "--libs"], capture_output=True, text=True,
                                   check=True).stdout.split()
        except (OSError, subprocess.CalledProcessError) as e:
            raise NamesError("clang's and LLVM's development files are needed (llvm-config, clang/AST)") from e
        r = subprocess.run(["clang++", "-O1", "-w", "-fno-rtti", str(HELPER), "-o", str(out), "-lclang-cpp",
                            *(f for f in flags if f != "-D_GNU_SOURCE")], capture_output=True, text=True, check=False)
        if r.returncode:
            raise NamesError(f"{HELPER.name} doesn't compile:\n{r.stderr[-2000:]}")
    return out


def readings() -> list[tuple[list[str], list[str]]]:
    """(files, flags) of the two programs src/ is part of: VC6's, with its own
    headers, and the port's, with 32 bits and with 64."""
    import port
    if not (vc6() / "include").exists():
        raise NamesError(f"VC6's headers aren't in {vc6()} (tools/get_vc6.sh)")
    resource = ["-resource-dir", subprocess.run(["clang++", "-print-resource-dir"], capture_output=True, text=True,
                                                check=True).stdout.strip(), "-w", "-ferror-limit=0"]
    ours = [str(p.relative_to(ROOT)) for d in ("src", "hook") for p in sorted((ROOT / d).glob("*.cpp"))]
    original = ["--target=i686-pc-windows-msvc", "-fms-extensions", "-fms-compatibility",
                "-fms-compatibility-version=12.00", "-std=c++98", "-isystem", str(vc6() / "include")]
    native = [str(p.relative_to(ROOT)) for p in sorted((ROOT / "src").glob("*.cpp"))]
    native += [str(p.relative_to(ROOT)) for p in sorted((ROOT / "port").rglob("*.cpp"))]
    freetype = port.own_flags(ROOT / "port" / "platform" / "x.cpp")
    return [(ours, original + resource),
            *((native, port.flags("clang++", bits) + freetype + resource) for bits in (32, 64))]


def sources() -> list[Path]:
    """What's renamed in and read by clang."""
    return [p for d in ("src", "hook", "port") for p in sorted((ROOT / d).rglob("*"))
            if p.suffix in (".cpp", ".h")]


def references() -> set[Ref]:
    """Every use and declaration of something declared in src/, hook/ or port/
    (about a minute; kept in build/names/ for the same files)."""
    h = hashlib.sha256(HELPER.read_bytes() + repr(readings()).encode())
    for p in sources():
        h.update(str(p.relative_to(ROOT)).encode() + b"\0" + hashlib.sha256(p.read_bytes()).digest())
    kept = OUT / f"refs-{h.hexdigest()[:16]}.pickle"
    if kept.exists():
        return {Ref(*r) for r in pickle.loads(kept.read_bytes())}
    program = helper()

    def one(command: list[str]) -> list[str]:
        r = subprocess.run(["nice", "-n", "10", *command], cwd=ROOT, capture_output=True, text=True, check=False)
        if r.returncode:
            raise NamesError(f"names_refs failed:\n{r.stderr[-2000:]}")
        return r.stdout.splitlines()

    out: set[Ref] = set()
    placed: set[tuple[str, int, str]] = set()
    for files, flags in readings():
        n = min(24, len(files))         # in pieces, the long files spread among them
        jobs = [[str(program), str(ROOT), "-", *files[i::n], "--", *flags] for i in range(n)]
        lines: set[str] = set()
        with concurrent.futures.ThreadPoolExecutor(min(12, len(os.sched_getaffinity(0)))) as pool:
            for found in pool.map(one, jobs):
                lines.update(found)
        refs = {Ref(c[0], int(c[1]), c[2], c[3], c[4], c[5], c[6]) for c in (line.split("\t") for line in lines)}
        out |= {r for r in refs if r.at == "-" or (r.file, r.offset, r.owner) not in placed}
        placed |= {(r.file, r.offset, r.owner) for r in refs if r.at != "-"}
    for stale in OUT.glob("refs-*.pickle"):
        if len(list(OUT.glob("refs-*.pickle"))) > 3:
            stale.unlink()
    kept.write_bytes(pickle.dumps([tuple(r) for r in out]))
    return out


class Code:
    """What src/ declares, by address names, from the references."""

    def __init__(self, refs: set[Ref]) -> None:
        self.refs = refs
        known = names()
        self.members: dict[str, dict[str, str]] = defaultdict(dict)     # class -> member -> kind
        self.declaring: dict[str, set[str]] = defaultdict(set)          # member -> the classes that declare it
        self.offsets: dict[tuple[str, str], int] = {}
        self.virtual: set[tuple[str, str]] = set()
        self.outside: dict[str, str] = {}                               # a name outside classes -> kind
        self.bases: dict[str, set[str]] = defaultdict(set)
        self.types: set[str] = set()
        for r in refs:
            if r.what == "based":
                self.bases[known.old(r.name)].add(known.old(r.owner))
            if r.what != "declared" or r.kind in ("local", "none"):
                continue
            if r.kind == "type":
                self.types.add(known.old(r.name))
            if r.owner == "-":
                self.outside[known.old(r.name)] = r.kind
                continue
            if r.kind == "constant":        # a platform's enum may have a Player too
                self.members[known.old(r.owner)][r.name] = r.kind
                continue
            owner, name = known.old(f"{r.owner}::{r.name}").rsplit("::", 1)
            self.members[owner][name] = r.kind
            self.declaring[name].add(owner)
            if r.at == "virtual":
                self.virtual.add((owner, name))
            elif r.at != "-":
                self.offsets[owner, name] = int(r.at)
        # members that a template or a macro names in one place, of several classes
        spots: dict[tuple[str, int, str], set[str]] = defaultdict(set)
        for r in refs:
            if r.kind in ("field", "method") and r.what != "pasted" and r.owner != "-":
                owner, token = known.old(f"{r.owner}::{r.name}").rsplit("::", 1)
                if ADDRESS.fullmatch(token) or MEMBER.fullmatch(token):
                    spots[r.file, r.offset, token].add(owner)
        self.together = {(token, frozenset(owners)) for (_, _, token), owners in spots.items() if len(owners) > 1}
        self.derived: dict[str, set[str]] = defaultdict(set)
        for c, bases in self.bases.items():
            for b in bases:
                self.derived[b].add(c)

    @staticmethod
    def _reach(start: str, ways: dict[str, set[str]]) -> set[str]:
        out: set[str] = set()
        todo = [start]
        while todo:
            for c in ways.get(todo.pop(), ()):
                if c not in out:
                    out.add(c)
                    todo.append(c)
        return out

    def above(self, c: str) -> set[str]:
        return self._reach(c, self.bases)

    def related(self, c: str) -> set[str]:
        """A class's bases and what derives from it."""
        return self.above(c) | self._reach(c, self.derived)

    def chain(self, c: str, member: str) -> set[str]:
        """The classes whose declaration of a member is the same function:
        those that declare it, from one to its bases and what derives from
        them and so on."""
        out: set[str] = set()
        todo = [c]
        while todo:
            one = todo.pop()
            if one in out:
                continue
            out.add(one)
            todo += [r for r in self.related(one) if member in self.members.get(r, {})]
        return {o for o in out if member in self.members.get(o, {})}


def clashes(rows: list[Row], code: Code) -> dict[Row, str]:
    """The rows whose name means something else where theirs is seen, and what."""
    known = Names(rows)
    out: dict[Row, str] = {}
    by_name: dict[str, set[str]] = defaultdict(set)     # a shown name outside classes -> the address names
    for name in code.outside:
        by_name[known.shown(name)].add(name)
    for r in rows:
        if r.kind == "class" or not r.owner:
            if others := by_name[r.name] - {r.old}:
                out[r] = min(others)
            continue
        if r.owner == "*":      # its name alone says which it is
            if other := next((f"{d}::{m}" for d, here in sorted(code.members.items()) for m in here if m != r.token
                              and known.shown(f"{d}::{m}").rpartition("::")[2] == r.name), None):
                out[r] = other
            continue
        for c in [r.owner]:
            for d in {c, *code.related(c)}:
                other = next((m for m in code.members.get(d, {}) if m != r.token
                              and known.shown(f"{d}::{m}").rpartition("::")[2] == r.name), None)
                # one that isn't virtual may hide a base's, as its constructor
                # does; two of one name in a slot's chain would be one slot
                if other and (d == c or {(c, r.token), (d, other)} & code.virtual
                              or "field" in (code.members[c][r.token], code.members[d][other])):
                    out[r] = f"{d}::{other}"
    return out


# --- into the table ---------------------------------------------------------------

def place(kind: str, owner: str, token: str, code: Code) -> str:
    if kind == "field":
        at = code.offsets.get((owner, token))
        return "-" if at is None else f"+{at:x}"
    at = game.named(token)
    return "-" if at is None else f"{at:08x}"


def spread(rows: dict[str, Row], code: Code) -> list[Row]:
    """What a template or a macro calls by one name has one: the rows that
    takes more, put in."""
    more: list[Row] = []
    spreading = True
    while spreading:
        spreading = False
        for token, owners in sorted(code.together, key=lambda t: (t[0], sorted(t[1]))):
            here = {o: rows[f"{o}::{token}"] for o in sorted(owners) if f"{o}::{token}" in rows}
            if f"*::{token}" in rows or not here or len({r.name for r in here.values()}) > 1:
                continue        # two names: apply says where
            like = next(iter(here.values()))
            for o in sorted(owners - here.keys()):
                basis = f"a template or macro uses it as {like.owner}'s"
                one = Row(f"{o}::{token}", like.name, like.kind, place(like.kind, o, token, code), basis)
                rows[one.old] = one
                more.append(one)
                spreading = True
    return more


def take(paths: list[Path], code: Code) -> list[str]:
    """The files' lines into the table; what's wrong with those left out."""
    known = names()
    rows = {r.old: r for r in known.rows}
    said: list[str] = []
    for path in paths:
        for n, line in enumerate(path.read_text().splitlines(), 1):
            if not line.strip() or line.startswith("#"):
                continue
            c = [x.strip() for x in line.split("\t")]
            at = f"{path.name}:{n}: {c[0]}"
            if len(c) < 3 or not c[2]:
                said.append(f"{at}: want present name, new name, what it rests on")
                continue
            present, name, basis = known.old(c[0]), c[1].rpartition("::")[2], " ".join(c[2:])
            owner, _, token = present.rpartition("::")
            owner = owner if owner != "*" else ""
            kinds = {"type": "class", "method": "function", "function": "function", "global": "global",
                     "field": "field"}
            if not ADDRESS.fullmatch(token) and not (owner and MEMBER.fullmatch(token)):
                said.append(f"{at}: has a name, not an address")
                continue
            if owner:
                if owner not in code.members:
                    said.append(f"{at}: no class {owner}")
                    continue
                if token not in code.members[owner]:    # a base's
                    above = [b for b in code.above(owner) if token in code.members.get(b, {})]
                    if len(above) != 1:
                        said.append(f"{at}: {owner} has no {token}")
                        continue
                    owner = above[0]
                kind = kinds.get(code.members[owner][token], "")
                owners = code.chain(owner, token) if kind == "function" else {owner}
            elif token in code.outside:
                kind, owners = kinds.get(code.outside[token], ""), {""}
            elif token in code.declaring:
                every = code.declaring[token]
                some = min(every)
                kind = kinds.get(code.members[some][token], "")
                owners = every if code.chain(some, token) == every else {"*"}
            else:
                said.append(f"{at}: src/ has no {token}")
                continue
            if not kind:
                said.append(f"{at}: not a kind that's named here")
                continue
            if (every_ := rows.get(f"*::{token}")) and every_.name == name:
                continue
            for o in sorted(owners):
                key = f"{o}::{token}" if o else token
                one = Row(key, name, kind, place(kind, o, token, code), basis)
                if wrong := style(one):
                    said.append(f"{at}: {name}: {wrong}")
                    break
                if key in rows and rows[key].name != name:     # the table alone would leave src/ with the old one
                    said.append(f"{at}: {name}: it's {rows[key].name} already ({rows[key].basis}); "
                                f"another name goes through apply --renames, which changes src/, too")
                    break
                rows[key] = one
    spread(rows, code)
    # one name for several functions: each says for which classes it is
    by_name: dict[str, set[str]] = defaultdict(set)
    for r in rows.values():
        if r.kind == "function" and r.token in code.declaring:
            by_name[r.name].add(r.token)
    for r in [r for r in rows.values() if r.owner == "*" and len(by_name.get(r.name, ())) > 1]:
        del rows[r.old]
        rows.update({f"{c}::{r.token}": r._replace(old=f"{c}::{r.token}") for c in code.declaring[r.token]})
    # of several that clash, the later ones give way
    before = {r.old for r in known.rows}
    while clash := clashes(list(rows.values()), code):
        turn = {old_: i for i, old_ in enumerate(rows)}
        out = {max((r.old, other), key=lambda o: turn.get(o, -1)): (r, other) for r, other in clash.items()}
        for key, (r, other) in out.items():
            if key in before:
                raise NamesError(f"{r.old} and {other} are both {r.name}, and the table has them so")
            said.append(f"{key}: {r.name}: {other if key == r.old else r.old} is named so")
            del rows[key]
    write(rows.values())
    return said


# --- into the code ------------------------------------------------------------------

class Edit(NamedTuple):
    start: int
    end: int
    text: str


TOKEN = re.compile(r"(?<![A-Za-z0-9_])(__real_|__wrap_)?([A-Za-z]\w*)")


class Moved:
    """A file's text with edits made, and where each place of it went."""

    def __init__(self, text: str, edits: Iterable[Edit]) -> None:
        self.edits = sorted(set(edits))
        self.starts: list[int] = []
        self.shifts: list[int] = [0]
        parts: list[str] = []
        at = shift = 0
        for e in self.edits:
            if e.start < at:
                raise NamesError(f"two edits of one place: {text[e.start:e.end]!r}")
            parts += [text[at:e.start], e.text]
            at = e.end
            shift += len(e.text) - (e.end - e.start)
            self.starts.append(e.end)
            self.shifts.append(shift)
        self.text = "".join([*parts, text[at:]])

    def to(self, offset: int) -> int:
        """Where a place outside the edits, or at the start of one, is now."""
        return offset + self.shifts[bisect_right(self.starts, offset)]


def aligned(text: str, edits: list[Edit]) -> list[Edit]:
    """What the lines need to stay in place around the edits: what's lined up
    with an open parenthesis moves along, a comment or a \\ at the end keeps
    its column if there's room."""
    out: list[Edit] = []
    todo = sorted(edits)
    k = 0
    start = 0
    open_at: list[tuple[int, int]] = []     # the open parentheses' columns, before and after
    in_comment = False
    for line in text.splitlines(keepends=True):
        end = start + len(line)
        mine: list[Edit] = []
        while k < len(todo) and todo[k].start < end:
            mine.append(todo[k])
            k += 1
        body = line.rstrip("\n")
        indent = len(body) - len(body.lstrip(" "))
        shift = 0
        if open_at and indent and body.strip() and indent == open_at[-1][0] + 1:
            shift = open_at[-1][1] - open_at[-1][0]
            if shift:
                out.append(Edit(start, start + indent, " " * (indent + shift)))
        # the parentheses this line opens and closes, and where its comment is
        comment = None
        i = 0
        moved = shift
        at = iter(mine)
        following = next(at, None)
        while i < len(body):
            while following is not None and following.end <= start + i:
                moved += len(following.text) - (following.end - following.start)
                following = next(at, None)
            if in_comment:
                if body.startswith("*/", i):
                    in_comment = False
                    i += 1
            elif body.startswith("//", i):
                comment = i
                break
            elif body.startswith("/*", i):
                in_comment = True
                comment = i if "*/" not in body[i:] or not body[body.index("*/", i) + 2:].strip(" \\") else comment
                i += 1
            elif body[i] in "\"'":
                j = i + 1
                while j < len(body) and body[j] != body[i]:
                    j += 2 if body[j] == "\\" else 1
                i = j
            elif body[i] == "(":
                open_at.append((i, i + moved))
            elif body[i] == ")" and open_at:
                open_at.pop()
            elif body[i] in "{}" or body[i] == ";" and len(open_at) > 3:
                open_at.clear()
            i += 1
        # the end's comment and backslash
        for column, least in ((comment, 2), (len(body) - 1 if body.endswith("\\") else None, 1)):
            if column is None or not body[:column].strip():
                continue
            by = shift + sum(len(e.text) - (e.end - e.start) for e in mine if e.end <= start + column)
            by += sum(len(e.text) - (e.end - e.start) for e in out if start < e.start and e.end <= start + column
                      and e.start >= start + indent)
            room = column - len(body[:column].rstrip(" "))
            want = max(min(room, least), room - by)
            if by and room >= least and want != room:
                out.append(Edit(start + column - room, start + column, " " * want))
        start = end
    return out


WIDTH = 110         # what a renaming keeps lines to
MASKED = re.compile(r"//[^\n]*|/\*.*?\*/|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*'", re.S)
BREAK = re.compile(r"(?P<after>[,;]) (?=\S)| (?P<before>&&|\|\||\?|[-+*/|&]|<<|>>|[<>!=]=) ")


def split(line: str, bare: str, continued: bool) -> list[str] | None:
    """A line in two or more, each WIDTH at most: at a comma or an operator,
    the least deep in parentheses and then the last that fits, the rest
    under the parenthesis it stands in. None: no such place."""
    indent = len(bare) - len(bare.lstrip(" "))
    open_at: list[int] = []
    inside: list[list[int] | None] = []     # what's open before each column; None: one of a line before is closed
    below = False
    for c in bare:
        inside.append(None if below else list(open_at))
        if c in "([{":
            open_at.append(len(inside) - 1)
        elif c in ")]}":
            if open_at:
                open_at.pop()
            else:
                below = True
    best: tuple[int, int, int] | None = None
    for m in BREAK.finditer(bare):
        at = m.end() if m["after"] else m.start() + 1
        here = inside[at]
        if here is None or at <= indent or len(bare[:at].rstrip()) > WIDTH:
            continue
        if any(o >= at and bare[o] != "{" for o in open_at):    # the lines after are lined up with one that would move
            continue
        if m["after"] == ";" and (not here or bare[here[-1]] == "{"):   # another statement
            continue
        to = here[-1] + 1 if here else indent if continued else indent + 4
        if best is None or (-len(here), at) > (-best[0], best[1]):
            best = len(here), at, to
    if best is None:
        return None
    _, at, to = best
    rest, rest_bare = " " * to + line[at:], " " * to + bare[at:]
    if len(rest) >= len(line):
        return None
    if len(rest) <= WIDTH:
        return [line[:at].rstrip(" "), rest]
    more = split(rest, rest_bare, True)
    return None if more is None else [line[:at].rstrip(" "), *more]


def reflowed(lines: list[str], n: int) -> int:
    """Lines from n on, a // comment longer than WIDTH in the first: what's
    too much goes to the next line, before what's there if the comment goes
    on. How many lines are done, 0 if there's no room for it."""
    line = lines[n]
    masked = re.sub(r"\"(?:\\.|[^\"\\])*\"|'(?:\\.|[^'\\])*'", lambda m: "_" * len(m[0]), line)
    column = masked.find("//")
    if column < 0 or line.lstrip().startswith("#") or line.endswith("\\") or WIDTH - column < 40:
        return 0
    at = line.rfind(" ", 0, WIDTH + 1)
    if at < column + 20 or not line[column:].startswith("// ") or line[column + 3:column + 4] == " ":
        return 0
    head, rest = line[:at].rstrip(), line[at:].strip()
    lead = " " * column + "// "
    lines[n] = head
    follows = lines[n + 1] if n + 1 < len(lines) else ""
    if follows.startswith(lead) and follows[len(lead):len(lead) + 1].strip() and not follows.startswith(lead + "---"):
        lines[n + 1] = lead + rest + " " + follows[len(lead):]
    else:
        lines.insert(n + 1, lead + rest)
    return 1


def wrapped(before: str, after: str) -> tuple[str, list[int]]:
    """The text with the lines that a renaming made longer than WIDTH in
    several, and the numbers of those it leaves: a macro's, a comment's, one
    with no good place. Nothing but spaces between tokens changes."""
    bare = MASKED.sub(lambda m: re.sub(r"[^\n]", "_" if m[0][0] in "\"'" else "\0", m[0]), after).split("\n")
    lines = after.split("\n")
    out: list[str] = []
    left: list[int] = []
    for n, (a, b) in enumerate(zip(before.split("\n"), lines, strict=True)):
        if len(b) <= WIDTH or len(a) > WIDTH:
            out.append(b)
            continue
        parts = None
        macro = b.lstrip().startswith("#") or b.endswith("\\") or n and lines[n - 1].endswith("\\")
        if not macro and "\0" not in bare[n]:
            last = next((x for i in range(n - 1, -1, -1) if (x := bare[i].replace("\0", "").rstrip())), ";")
            parts = split(b, bare[n], last[-1] not in ";{}:" and not last.lstrip().startswith("#"))
        if parts is None:
            left.append(len(out) + 1)
        out += parts or [b]
    done: list[int] = []
    n = 0
    while n < len(out):         # the comments: first those left, then what they push down
        if len(out[n]) > WIDTH and (n + 1 in left or n in done):
            count = len(out)
            if reflowed(out, n):
                done.append(n + 1)
                left = [x + (len(out) - count if x > n + 1 else 0) for x in left if x != n + 1]
        n += 1
    text = "\n".join(out)
    if [w for w in text.split() if w != "//"] != [w for w in after.split() if w != "//"]:
        raise NamesError("wrapping changed more than spaces")
    return text, left


def textual(known: Names, code: Code) -> dict[str, str]:
    """{address name: ours} for those that mean one thing wherever they stand."""
    found: dict[str, set[str]] = defaultdict(set)
    owners: dict[str, set[str]] = defaultdict(set)
    for r in known.rows:
        if r.kind != "field" and not MEMBER.fullmatch(r.token):
            found[r.token].add(r.name)
            owners[r.token].add(r.owner)
    return {token: min(ours) for token, ours in found.items()
            if len(ours) == 1 and (token not in code.outside or "" in owners[token])
            and ("*" in owners[token] or code.declaring.get(token, set()) <= owners[token])}


STRINGS = re.compile(r'//[^\n]*|/\*.*?\*/|\'(?:\\.|[^\'\\\n])+\'|("(?:\\.|[^"\\\n])*")', re.S)


def renaming(known: Names, code: Code, refs: set[Ref], others: dict[tuple[str, str], str]) -> dict[str, list[Edit]]:
    """The edits of each file that put the table's names in, and those of
    others: {(a class by its address name or "-", a name src/ has): its new one}."""
    everywhere = textual(known, code)
    edits: dict[str, set[Edit]] = defaultdict(set)
    texts = sources() + [p for p in sorted((ROOT / "port").rglob("*")) if p.suffix in (".txt", ".tsv", ".S")] \
        + sorted((ROOT / "docs").glob("*.md"))
    qualified = {f"{r.owner}::{r.token}": r.name for r in known.rows if r.owner and r.token not in everywhere}
    several = {old.rpartition("::")[2] for old in qualified}

    def member(owner: str, token: str) -> str | None:
        return qualified.get(f"{owner}::{token}") or qualified.get(f"*::{token}")

    for path in texts:
        name, text = str(path.relative_to(ROOT)), path.read_text(encoding="utf-8")
        if name in ("docs/NAMING.md", "port/include/windows.h"):
            continue
        # a text of the program's is no name: the hook's table goes by address names
        strings_ = [m.span() for m in STRINGS.finditer(text) if m[1]] if path.suffix in (".cpp", ".h") else []
        for m in TOKEN.finditer(text):
            if any(a <= m.start() < b for a, b in strings_):
                continue
            if ours := everywhere.get(m[2]):
                edits[name].add(Edit(m.start(2), m.end(2), ours))
            elif m[2] in several and text[:m.start()].endswith("::"):   # Class_x::field_4, in a comment too
                before = re.search(r"([\w:]+)::$", text[max(0, m.start() - 200):m.start()])
                if before and (ours := member(known.old(before[1]), m[2])):
                    edits[name].add(Edit(m.start(2), m.end(2), ours))
    # members, by whose they are: a function that some classes share and others
    # name otherwise too
    at: dict[tuple[str, int], dict[str, str]] = defaultdict(dict)   # place -> owner -> name after
    for r in refs:
        if others and r.kind not in ("local", "none") and (known.old(r.owner), r.name) in others and r.what != "pasted":
            ours = others[known.old(r.owner), r.name]
            if r.kind == "type":        # its constructors and destructor too, which clang names otherwise
                for m in re.finditer(rf"\b{r.name}\b", _text(r.file)):
                    edits[r.file].add(Edit(m.start(), m.end(), ours))
            else:
                at[r.file, r.offset][r.owner] = ours
        elif r.name in several and r.kind in ("field", "method", "global") and r.owner != "-":
            owner = known.old(r.owner)
            after = member(owner, r.name) or r.name
            if r.what == "pasted":
                if after != r.name:
                    raise NamesError(f"{r.file}: {owner}::{r.name} is put together by a macro's ##: write it out")
                continue
            at[r.file, r.offset][owner] = after
    wrong: dict[str, list[str]] = {}
    for (file, offset), found in sorted(at.items()):
        if len(set(found.values())) > 1:
            text = (ROOT / file).read_text(encoding="utf-8")
            by_name: dict[str, list[str]] = defaultdict(list)
            for o, n in sorted(found.items()):
                by_name[n].append(o)
            said = "; ".join(f"{n} in {', '.join(o[:12])}{f' and {len(o) - 12} more' if len(o) > 12 else ''}"
                             for n, o in sorted(by_name.items(), key=lambda x: len(x[1])))
            wrong.setdefault(said, []).append(f"{file}:{text.count(chr(10), 0, offset) + 1}")
        elif (ours := next(iter(found.values()))) and (ROOT / file).exists():
            text = _text(file)
            m = re.compile(r"\w+").match(text, offset)
            if m and m[0] != ours:
                edits[file].add(Edit(offset, m.end(), ours))
    if wrong:
        raise NamesError("a macro or a template says one name for all the classes it's used with:\n  "
                         + "\n  ".join(f"{said} ({', '.join(places[:3])})" for said, places in wrong.items()))
    comments = Comments(known, code, refs)
    for p in sources():
        file = str(p.relative_to(ROOT))
        if p.parent.name in ("src", "hook") and (more := comments.edits(file, _text(file))):
            have = {(e.start, e.end) for e in edits[file]}
            edits[file] |= {e for e in more if (e.start, e.end) not in have}
    for file, e in edits.items():
        if file.endswith((".h", ".cpp")) and (ROOT / file).exists():
            e |= parameters(_text(file), e)
    return {f: sorted(e) for f, e in edits.items() if e}


COMMENT = re.compile(r"//[^\n]*|/\*.*?\*/|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*'", re.S)
CODE_ADDRESS = re.compile(r"(?<![\w.+])0x([4-9a][0-9a-f]{5})(?![\w.])")
# an address that's told, not gone to: what's made or destroyed there, a range, the other game's
TOLD = re.compile(r"(?:vtables?|constructors?|destructors?|slots?|Lost Souls'(?: own)?|\bto|through|size|bits?|---)[\s(,:]*$")


class Comments:
    """What a comment says of the code by an address: field_4 without its
    class, 0x423470."""

    def __init__(self, known: Names, code: Code, refs: set[Ref]) -> None:
        self.known, self.code = known, code
        self.fields = {r.old: r.name for r in known.rows if r.owner and MEMBER.fullmatch(r.token)}
        self.refs: dict[str, list[Ref]] = defaultdict(list)
        for r in refs:
            if r.kind in ("field", "method") and r.owner != "-" and MEMBER.fullmatch(r.name):
                self.refs[r.file].append(r)
        first: dict[int, list[Row]] = defaultdict(list)     # by the first game's address, which src/ gives
        there: dict[int, set[str]] = defaultdict(set)       # by Lost Souls'
        for r in known.rows:
            # a Type_ has the address of one of its functions
            if r.kind != "field" and not r.token.startswith("Type_") and (m := re.search(r"_00([0-9a-f]{6})(?:_s\d+)?$", r.token)):
                first[int(m[1], 16)].append(r)
            if re.fullmatch(r"[0-9a-f]{8}", r.where):
                there[int(r.where, 16)].add(r.token)
        self.at = {a: rows for a, rows in first.items() if len({r.token for r in rows}) == 1
                   and there.get(a, {rows[0].token}) == {rows[0].token} and len({r.name for r in rows}) == 1}

    def field(self, owner: str, token: str) -> str | None:
        """Our name of a class's field or of one of its bases'."""
        every = {n for c in (owner, *self.code.above(owner)) if (n := self.fields.get(f"{c}::{token}"))}
        return every.pop() if len(every) == 1 else None

    def edits(self, file: str, text: str) -> set[Edit]:
        ends = [m.start() for m in re.finditer(r"^\}", text, re.M)]     # what's said together: a function or a class
        near: dict[tuple[int, str], set[str]] = defaultdict(set)
        for r in self.refs[file]:
            near[bisect_right(ends, r.offset), r.name].add(self.field(self.known.old(r.owner), r.name) or r.name)
        around: dict[int, str] = {}
        for m in re.finditer(r"^(?:(?:class|struct|union)\b[^;\n]*?\b(\w+)\s*(?::[^;\n]*)?\{?[ \t]*$|\w[^;\n=]*?\b(\w+)::~?\w+\()", text, re.M):
            around.setdefault(bisect_right(ends, m.start()), m[1] or m[2])
        out: set[Edit] = set()
        for comment in COMMENT.finditer(text):
            if comment[0][0] != "/":
                continue
            here = bisect_right(ends, comment.start())
            for m in re.finditer(r"(?<![\w:])(?:field|bits)_[0-9a-f]\w*", comment[0]):
                before = re.sub(r"\s*\n\s*(?://)?\s*", " ", text[max(0, comment.start() + m.start() - 80):comment.start() + m.start()])
                if of := re.search(r"([A-Za-z_]\w*)'s (?:own )?$", before):
                    owner = self.known.old_class(of[1])
                    name = self.field(owner, m[0]) if owner in self.code.members else None
                else:
                    every = near.get((here, m[0]), set())
                    name = next(iter(every)) if len(every) == 1 else None
                if name and name != m[0]:
                    out.add(Edit(comment.start() + m.start(), comment.start() + m.end(), name))
            for m in CODE_ADDRESS.finditer(comment[0]):
                start = comment.start() + m.start()
                rows = self.at.get(int(m[1], 16))
                line = text[text.rfind("\n", 0, start) + 1:(text.find("\n", start) + 1 or len(text) + 1) - 1]
                before = re.sub(r"\s*\n\s*(?://)?\s*", " ", text[max(0, start - 60):start])
                if not rows or TOLD.search(before) or re.match(r"[\s/]*(?:to|-)\s", comment[0][m.end():]) or "---" in line \
                        or rows[0].token in line or rows[0].name in line:
                    continue
                owners = {r.owner for r in rows}
                owner = self.known.shown(next(iter(owners))) if len(owners) == 1 else ""
                plain = not owner or owner == "*" or owner == self.known.shown(around.get(here, ""))
                out.add(Edit(start, comment.start() + m.end(), rows[0].name if plain else f"{owner}::{rows[0].name}"))
        return out


MACRO = re.compile(r"^[ \t]*#[ \t]*define[ \t]+\w+\(([^)]*)\)((?:[^\n]*\\\n)*[^\n]*)", re.M)


def parameters(text: str, edits: set[Edit]) -> set[Edit]:
    """The macros' parameters that a member is now named like (`text.field_c`
    of a macro's `text`): with a _ behind."""
    out: set[Edit] = set()
    for m in MACRO.finditer(text):
        of = {p.strip() for p in m[1].replace("\\\n", "").split(",")}
        inside = {(e.start, e.end): e.text for e in edits if m.start(2) <= e.start < m.end(2)}
        for p in of & set(inside.values()):
            out |= {Edit(w.start() + m.start(1), w.end() + m.start(1), p + "_")
                    for w in re.finditer(rf"\b{p}\b", text[m.start(1):m.end(2)])}
    return out


@functools.cache
def _text(file: str) -> str:
    return (ROOT / file).read_text(encoding="utf-8")


def expected(refs: set[Ref], moved: dict[str, Moved], known: Names, others: dict[tuple[str, str], str]) -> set[Ref]:
    """The references as they have to be after the edits."""
    out: set[Ref] = set()
    classes = {**known.new_classes, **{name: ours for (owner, name), ours in others.items() if owner == "-"}}
    for r in refs:
        if r.what == "pasted":
            continue
        owner = "::".join(classes.get(p, p) for p in r.owner.split("::"))
        offset, name = r.offset, r.name
        if (m := moved.get(r.file)) is not None:
            offset = m.to(r.offset)
            word = re.compile(r"\w+").match(m.text, offset)
            old = re.compile(r"\w+").match(_text(r.file), r.offset)
            if word and old and old[0] == r.name:
                name = word[0]
        out.add(Ref(r.file, offset, name, r.kind, owner, r.what, r.at))
    return out


FOR = re.compile(r"\bfor\s*\(\s*(?:const\s+)?[A-Za-z_][\w:]*(?:\s+|\s*[*&]+\s*)(\w+)\s*=")


def outlived(refs: set[Ref], edits: dict[str, list[Edit]]) -> dict[str, dict[int, str]]:
    """What has to say this-> or :: because a for's variable has its new name:
    VC6's lives on to the end of the block around the for, clang's doesn't."""
    out: dict[str, dict[int, str]] = defaultdict(dict)
    used = {(r.file, r.offset): r for r in refs if r.what == "used" and r.kind in ("field", "method", "global", "function")}
    for file, all_ in edits.items():
        if not file.endswith((".cpp", ".h")):
            continue
        text = _text(file)
        blank = re.sub(r"//[^\n]*|/\*.*?\*/|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*'", lambda m: " " * len(m[0]), text, flags=re.S)
        news: dict[str, list[Edit]] = defaultdict(list)
        for e in all_:
            news[e.text].append(e)
        for m in FOR.finditer(blank):
            if m[1] not in news:
                continue
            depth, end = 0, m.start()
            while end < len(blank) and depth >= 0:
                depth += {"{": 1, "}": -1}.get(blank[end], 0)
                end += 1
            for e in news[m[1]]:
                r = used.get((file, e.start))
                if r and m.start() < e.start < end and not re.search(r"(->|\.|::)\s*$", blank[max(0, e.start - 8):e.start]):
                    out[file][e.start] = "::" if r.owner == "-" else "this->"
    return out


def _line(moved: dict[str, Moved], r: Ref) -> int:
    text = moved[r.file].text if r.file in moved else _text(r.file)
    return text.count("\n", 0, r.offset) + 1


def _errors(root: Path, file: str) -> list[str]:
    """What clang says about a file of the tree in root: most often a macro or
    a name that's nearer, and all that's lost follows from it."""
    files, flags = readings()[0]
    if file not in files:
        return []
    r = subprocess.run(["clang++", "-fsyntax-only", *flags, file],
                       cwd=root, capture_output=True, text=True, check=False)
    return [line for line in r.stderr.splitlines() if " error: " in line][:8]


def apply(others: dict[tuple[str, str], str] | None = None) -> None:
    known = names()
    refs = references()
    code = Code(refs)
    rows = {r.old: r for r in known.rows}
    if more := spread(rows, code):      # a class that's new since the table was made
        write(rows.values())
        names.cache_clear()
        known, code = names(), Code(refs)
        print(f"names: into the table too, used as others are: {', '.join(r.old for r in more)}")
    if clash := clashes(known.rows, code):
        raise NamesError("\n  ".join(["names taken:", *(f"{r.old}: {r.name}: {o} is named so" for r, o in clash.items())]))
    edits = renaming(known, code, refs, others or {})
    if not edits:
        print("names: nothing to rename")
        return
    originals = {f: _text(f) for f in edits}
    # this-> and ::, where another name is nearer: at a place of a file
    clear: dict[str, dict[int, str]] = defaultdict(dict)
    for file, places in outlived(refs, edits).items():
        clear[file].update(places)
    for turn in range(4):
        every = {f: sorted([*edits.get(f, ()), *(Edit(o, o, how) for o, how in clear[f].items())]) for f in {*edits, *clear}}
        moved = {f: Moved(_text(f), [*e, *aligned(_text(f), e)]) for f, e in every.items()}
        for f, m in moved.items():
            (ROOT / f).write_text(m.text, encoding="utf-8")
        want = expected(refs, moved, known, others or {})
        have = {r for r in references() if r.what != "pasted"}
        lost, new = want - have, have - want
        # the class that says which member is meant is a name more
        said = {(f, m.to(o) - len(how)) for f, m in moved.items() for o, how in clear[f].items()}
        new = {r for r in new if (r.file, r.offset) not in said}
        if not lost and not new:
            break
        now: dict[tuple[str, int], list[Ref]] = defaultdict(list)
        for r in have:
            now[r.file, r.offset].append(r)
        back = {(r.file, m.to(r.offset)) if (m := moved.get(r.file)) else (r.file, r.offset): r for r in refs}
        added = 0
        for r in lost:
            before = back.get((r.file, r.offset))
            if before is None or r.what != "used" or r.kind not in ("field", "method", "global", "function"):
                continue
            text = _text(r.file)
            led = re.search(r"(->|\.|::)\s*$", text[max(0, before.offset - 8):before.offset])
            # another class's of the name is nearer: said with its class
            hidden = r.at != "virtual" and any(h.owner not in ("-", r.owner) for h in now[r.file, r.offset])
            if led and (led[1] == "::" or not hidden):
                continue
            how = "::" if r.owner == "-" else f"{r.owner}::" if hidden else "this->"
            if clear[r.file].get(before.offset) in (None, "this->") and clear[r.file].get(before.offset) != how:
                clear[r.file][before.offset] = how
                added += 1
        if not added:
            tried = TRIED / "wrong.txt"
            shutil.rmtree(TRIED, ignore_errors=True)
            for f in {str(p.relative_to(ROOT)) for p in sources()} | originals.keys() | moved.keys():
                (TRIED / f).parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(ROOT / f, TRIED / f)
            for f, text in originals.items():
                (ROOT / f).write_text(text, encoding="utf-8")
            some = [f"{'lost' if r in lost else 'new'}: {r.file}:{_line(moved, r)}: {r.owner}::{r.name}, {r.kind}, {r.at}"
                    for r in sorted(lost | new)]
            tried.write_text("\n".join(some) + "\n", encoding="utf-8")
            worst = Counter(r.file for r in lost if r.file.endswith(".cpp")).most_common(1)
            some = _errors(TRIED, worst[0][0]) + some if worst else some
            raise NamesError("\n  ".join(["the names would mean other things (nothing is renamed; "
                                          f"the text tried is in {TRIED.relative_to(ROOT)}/, all of these in wrong.txt):",
                                          *some[:40]]))
    else:
        raise NamesError("the names still mean other things after four turns")
    count = sum(len(e) for e in edits.values())
    print(f"names: {count} places in {len(edits)} files, {sum(map(len, clear.values()))} made clear by this-> or ::;"
          " every name stands for what it did")
    long: list[str] = []
    count = 0
    for f, m in moved.items():
        if f.endswith((".cpp", ".h")):
            text, left = wrapped(originals[f] if f in originals else m.text, m.text)
            long += [f"{f}:{n}" for n in left]
            if text != m.text:
                count += text.count("\n") - m.text.count("\n")
                (ROOT / f).write_text(text, encoding="utf-8")
    if count:
        print(f"names: {count} lines more, as those over {WIDTH} characters are wrapped")
    if long:
        print(f"names: {len(long)} lines are over {WIDTH} characters now (macros, comments, no good place to wrap):"
              f" {', '.join(long[:20])}")


# --- the proof --------------------------------------------------------------------

def old_elf(known: Names, symbol: str) -> str:
    """A symbol of clang's or gcc's with address names."""
    if (thunk := "moon_without_object_") in symbol:     # tools/port_link.py's
        head, _, last = symbol.rpartition(thunk)
        return head + thunk + old_elf(known, last)
    found = re.match(r"((?:\.(?:text|data|rodata|bss|rel|group|data\.rel\.ro|Lswitch\.table|L__const)[\w.]*?\.)|)(_Z.*)$", symbol)
    if found is None and (m := re.match(r"(.*\.L__const\.|.*\.Lswitch\.table\.|\.rodata\.)(\w+)(\..*)$", symbol)):    # what a function keeps
        return m[1] + known.flat.get(m[2], m[2]) + m[3]
    if found is None:
        head, _, last = symbol.rpartition(".") if symbol.startswith(".") else ("", "", symbol)
        return f"{head}.{known.flat.get(last, last)}" if head else known.flat.get(last, last)
    s = found[2]
    out = ""
    owner: list[str] = []
    around: list[list[str]] = []
    at = 0
    while at < len(s):
        # numbers that are no name's length: a literal, an array's size, a
        # substitution or a parameter by number
        if m := re.compile(r"L[a-z]n?\d+E|A\d+_|S[0-9A-Z]*_|T\d*_").match(s, at):
            out, at, owner = out + m[0], m.end(), []
            continue
        m = re.compile(r"\d+").match(s, at)
        if m is None:
            if s[at] == "I":            # a template's arguments: the class goes on after them
                around.append(owner)
            elif s[at] == "N":
                around.append([])
            if s[at] == "E" and around:
                owner = around.pop()
            elif s[at] not in "KVrL":
                owner = []
            out, at = out + s[at], at + 1
            continue
        name = s[m.end():m.end() + int(m[0])]
        inside = "::".join(owner)
        was = known.member(inside, name) if owner else known.flat.get(name)
        was = was or known.old_class(name)
        owner.append(was)
        out, at = f"{out}{len(was)}{was}", m.end() + int(m[0])
    return found[1] + out


class Piece(NamedTuple):
    """A section of an object: what it holds and what it points at."""
    name: str
    data: bytes
    symbols: tuple[tuple[int, str], ...]
    relocations: tuple[tuple[int, int, str], ...]


def coff_pieces(path: Path, known: Names) -> list[Piece]:
    import fcompare
    c = fcompare.Coff(path)
    # VC6 counts its labels, strings and guards through the file: by their order here
    count = re.compile(r"(?<=\$[LSET])\d+|(?<=\$SG)\d+")
    turn = {n: str(i) for i, n in enumerate(sorted({n for s in c.symbols.values() for n in count.findall(s.name)}, key=int))}
    label = {i: known.old_symbol(count.sub(lambda m: turn[m[0]], s.name)) for i, s in c.symbols.items()}
    return [Piece(sec.name, b"" if sec.name == ".bss" else sec.data,
                  # it orders a function's statics by their names
                  tuple(sorted((0 if sec.name == ".bss" else s.value, label[i])
                               for i, s in c.symbols.items() if s.sec == n)),
                  tuple((o, typ, label[si]) for o, (si, typ) in sorted(sec.relocs.items())))
            for n, sec in enumerate(c.sections, 1)]


def elf_pieces(path: Path, known: Names) -> list[Piece]:
    d = path.read_bytes()
    wide = d[4] == 2
    shoff = struct.unpack_from("<Q" if wide else "<I", d, 40 if wide else 32)[0]
    size, count, names_at = struct.unpack_from("<HHH", d, 58 if wide else 46)
    heads = [struct.unpack_from("<IIQQQQIIQQ" if wide else "<10I", d, shoff + size * i) for i in range(count)]
    body = [d[h[4]:h[4] + h[5]] if h[1] != 8 else h[5].to_bytes(8, "little") for h in heads]

    def text(table: int, at: int) -> str:
        return body[table][at:body[table].index(0, at)].decode()

    label = [old_elf(known, text(names_at, h[0])) for h in heads]
    symbols: list[tuple[str, int, int]] = []
    for i, h in enumerate(heads):
        if h[1] == 2:       # .symtab
            for o in range(0, h[5], 24 if wide else 16):
                if wide:
                    name, _, _, sec, value, _ = struct.unpack_from("<IBBHQQ", body[i], o)
                else:
                    name, value, _, _, _, sec = struct.unpack_from("<IIIBBH", body[i], o)
                shown_ = old_elf(known, text(h[6], name)) if name else label[sec] if sec < count else ""
                symbols.append((shown_, value, sec))
    out: list[Piece] = []
    for i, h in enumerate(heads):
        if h[1] in (0, 2, 3, 4, 9, 17) or h[1] >= 0x6FFF0000:     # symbols, strings, relocations, groups, addresses
            continue
        if text(names_at, h[0]).startswith(".debug"):       # which hold the names
            continue
        relocations: list[tuple[int, int, str]] = []
        for k, r in enumerate(heads):
            if r[1] in (4, 9) and r[7] == i:
                shape = ("<QQq" if r[1] == 4 else "<QQ") if wide else ("<IIi" if r[1] == 4 else "<II")
                for o in range(0, r[5], struct.calcsize(shape)):
                    offset, info, *add = struct.unpack_from(shape, body[k], o)
                    si, typ = (info >> 32, info & 0xFFFFFFFF) if wide else (info >> 8, info & 0xFF)
                    relocations.append((offset, typ, symbols[si][0] + (f"+{add[0]}" if add else "")))
        out.append(Piece(label[i], body[i], tuple(sorted((v, n) for n, v, s in symbols if s == i)),
                         tuple(sorted(relocations))))
    return out


def proof(before: Path, after: Path) -> list[str]:
    """What differs between two directories' objects but the names."""
    nothing, known = Names([]), names()
    pieces: dict[str, list[list[Piece]]] = {}
    for d in (before, after):
        for f in sorted([*d.rglob("*.obj"), *d.rglob("*.o")]):
            if f.name.endswith((".sizes.o", ".types.o")):    # port.py's questions
                continue
            read_ = coff_pieces if f.suffix == ".obj" else elf_pieces
            pieces.setdefault(str(f.relative_to(d)), []).append(read_(f, known if d is after else nothing))
    out: list[str] = []
    for name, both in sorted(pieces.items()):
        if len(both) != 2:
            out.append(f"{name}: in one of the two only")
        elif both[0] != both[1]:
            a, b = (sorted(x) for x in both)        # the compiler may order them by name
            if a != b:
                one = next((p for p in b if p not in a), None) or next(p for p in a if p not in b)
                out.append(f"{name}: {one.name}: {', '.join(n for _, n in one.symbols[:4])}")
    if not pieces:
        out.append("no objects there")
    return out


# --- finding ------------------------------------------------------------------------

def find(what: str) -> list[str]:
    """What's named so: lines to print."""
    known = names()
    asked = known.old(what)
    number = re.fullmatch(r"(?:0x)?([0-9a-fA-F]{6,8})", what)
    at = number[1].lower().zfill(8) if number else None
    hits = [r for r in known.rows
            if (at in (r.where, *re.findall(r"_([0-9a-f]{8})", r.token)) if at
                else what in (r.name, r.token, r.old) or asked == r.old)]
    if not hits and not at:
        hits = [r for r in known.rows if what.lower() in f"{known.shown(r.owner)}::{r.name}".lower()]
    out: list[str] = []
    for r in hits:
        name = known.shown(r.old)
        files = [str(p.relative_to(ROOT)) for p in sources()
                 if re.search(rf"^(?!extern\b|\s).*\b{re.escape(name)}(?:\(|\b[^;(]*\{{?$)", _text(str(p.relative_to(ROOT))),
                              re.M)][:4] if r.kind != "field" else []
        out.append(f"{name}  ({r.kind}, {r.old}, {r.where} in Lost Souls){' in ' + ', '.join(files) if files else ''}: "
                   f"{r.basis}")
    if not hits and at:     # no name of ours: what src/ calls it
        spelled = {m for p in sources() for m in re.findall(r"\b[A-Za-z]\w*?_[0-9a-f]{8}(?:_s\d+)?\b", _text(str(p.relative_to(ROOT))))}
        address = int(at, 16)
        out = [f"{m}: no name of ours yet" for m in sorted(spelled) if m.endswith(at) or game.named(m) == address]
        import symbols
        out += [f"{s.name}: the developers' ({s.evidence})" for s in symbols.load() if s.address == address]
    return out


def renamed(lines: list[tuple[str, str, str]]) -> dict[tuple[str, str], str]:
    """Another name for each of what has one, in the table where it's there;
    what apply does with the code."""
    others: dict[tuple[str, str], str] = {}
    known = names()
    rows = known.rows
    for present, name, why in lines:
        owner, _, last = present.rpartition("::")
        key = known.old(present)
        if any(r.old == key for r in rows) or present != key:       # in the table: its line too
            rows = [r._replace(name=name, basis=why or r.basis)
                    if r.old == key or r.token == key.rpartition("::")[2] and r.name == last else r for r in rows]
        # what's in src/ is the present name still, so its class goes by the table as it was
        others[known.old(owner) if owner else "-", last] = name
    if rows != known.rows:
        write(rows)
        names.cache_clear()
        print("names: the table has it; now the code")
    return others


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="command", required=True)
    sub.add_parser("check").add_argument("--code", action="store_true", help="against what src/ declares too (clang)")
    sub.add_parser("find").add_argument("what", nargs="+")
    sub.add_parser("take").add_argument("files", nargs="*", type=Path)
    sub.add_parser("apply").add_argument("--renames", type=Path, help="lines: present name, new name, why")
    p = sub.add_parser("rename")
    p.add_argument("present")
    p.add_argument("name")
    p.add_argument("basis", nargs="?")
    p = sub.add_parser("proof")
    p.add_argument("before", type=Path)
    p.add_argument("after", type=Path)
    args = ap.parse_args()
    bad: list[str] = []
    if args.command == "check":
        rows = read(errors=bad)
        bad += problems(rows)
        if args.code and not bad:
            bad += [f"{r.old}: {r.name}: {o} is named so" for r, o in clashes(rows, Code(references())).items()]
        if not bad:
            print(f"names: {len(rows)}, ok")
    elif args.command == "find":
        for one in args.what:
            print("\n".join(find(one)) or f"{one}: nothing")
    elif args.command == "take":
        said = take(args.files, Code(references()))
        print("\n".join(said))
        print(f"names: {len(read())} in the table, {len(said)} lines left out")
    elif args.command == "apply":
        others = renamed([(c[0], c[1], " ".join(c[2:])) for c in
                          (line.split("\t") for line in args.renames.read_text().splitlines() if line.strip())]
                         if args.renames else [])
        bad = problems(read())
        if not bad:
            apply(others)
    elif args.command == "rename":
        apply(renamed([(args.present, args.name, args.basis or "")]))
        names.cache_clear()
        bad = problems(read())
    else:
        bad = proof(args.before, args.after)
        if not bad:
            print("names: the objects are the same but for the names")
    if bad:
        raise SystemExit("\n".join(bad))


if __name__ == "__main__":
    try:
        main()
    except NamesError as e:
        raise SystemExit(f"names: {e}")
