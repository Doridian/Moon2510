#!/usr/bin/env python3
"""The native build of src/ (docs/PORT.md), surveyed.

  port.py compile [--cxx clang++] [--bits 64]
        every file of src/ compiled with port/flags.txt, as
        port/CMakeLists.txt does, into build/<game>/port/<cxx>-<bits>/.
        Fails when a file doesn't compile that port/blocked.tsv doesn't
        list, or one it lists does.
  port.py link [--cxx g++] [--bits 32] [--again] [--window sdl|headless]
               [--harness] [--sanitize address]
        the program, build/<game>/port/<cxx>-<bits>/moon2510, from src/,
        port/runtime/, port/platform/ and the tables tools/port_link.py
        makes. What isn't written says its name and stops when it's called
        (tables/stubs.txt there; tables/notes.txt has what the tables had
        to assume). --again: only what changed is compiled. --window
        headless: there's none, and no picture, moon2510-headless then;
        else SDL3 makes it. --harness: the replay harness's
        probes in it (docs/HOOK.md), moon2510-harness: E2150_TRACE,
        E2150_ORDERS_IN and E2150_SPEED as the hook DLL has them. --sanitize: with the
        compiler's checks, in a directory of its own.
  port.py slots
        the vtables' slots as src/ declares them against the functions there
        (tools/port_slots.py): slots.tsv.
  port.py types
        names that two files of src/ declare with different types, as gcc's
        link sees them: types.tsv.
  port.py missing [--cxx clang++] [--bits 32]
        what those objects leave undefined, by kind: functions nobody has
        written, ones written under another name (a stub that fills many
        slots, declared in each), ones in the files
        port/blocked.tsv leaves out, names with no address here, vtables, the original's data (with its size, and what the
        executable starts it with), Windows' functions and the C library's.
        Lists in build/<game>/port/*.tsv. Needs the import (orig*/).

"""
from __future__ import annotations

import argparse
import functools
import hashlib
import os
import re
import subprocess
import sys
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from collections.abc import Set as AbstractSet
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
import game  # noqa: E402
import names  # noqa: E402
import port_layout  # noqa: E402
import shaders  # noqa: E402
import vulkan_headers  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
PORT = ROOT / "port"
OUT = game.THIS.build / "port"


class Done(NamedTuple):
    source: Path
    good: bool
    output: str


def flags(cxx: str, bits: int) -> list[str]:
    """port/flags.txt's for a compiler, and what CMakeLists.txt adds."""
    kind = "clang" if "clang" in Path(cxx).name else "gnu"
    found = ["-std=gnu++17", "-DPORT", f"-I{PORT / 'include'}", "-include", "msvc.h", f"-m{bits}"]
    if bits == 32:
        found += ["-march=i686", "-mno-sse"]
    elif kind == "gnu":                 # the x87 as at 32 bits, fisttp with it (docs/PORT.md, "Numbers")
        found += ["-mfpmath=387", "-msse3"]
    else:                               # floats computed as doubles, on any processor
        found.append("-ffp-eval-method=double")
    if bits == 64:                      # what most distributions' compilers do unasked: the tables' linking counts on it
        found.append("-fPIE")
    for line in (PORT / "flags.txt").read_text().splitlines():
        if not line or line.startswith("#"):
            continue
        only = re.fullmatch(r"([a-z]+): (.*)", line)
        if only is None:
            found.append(line)
        elif only[1] == kind:
            found.append(only[2])
    return found


def own_flags(source: Path) -> list[str]:
    """What a file outside src/ takes more: where FreeType's headers are, or
    Vulkan's, and for the hook DLL's the rest of Windows' that it uses."""
    if source.parent == ROOT / "src":
        return []
    if source.parent.name == "vulkan":
        return [f"-isystem{vulkan()}"]
    asked = subprocess.run(["pkg-config", "--cflags", "freetype2"], capture_output=True, text=True, check=False)
    more = ["-include", str(PORT / "harness" / "windows_more.h")] if source.parent.name == "hook" else []
    return [*asked.stdout.split(), *more]


@functools.cache
def vulkan() -> Path | None:
    """Where Vulkan's headers are, fetched if need be; None: the port is built
    without. The renderer's shaders are compiled again if they were changed."""
    shaders.ensure()
    return vulkan_headers.include()


def replaced() -> set[str]:
    """The files left out at any width, whether they compile or not."""
    rows = (line.split("\t") for line in (PORT / "blocked.tsv").read_text().splitlines()
            if line and not line.startswith("#"))
    return {r[0] for r in rows if r[1] == "all"}


def blocked(bits: int) -> dict[str, str]:
    """{file: cause} for the files known not to compile."""
    rows = (line.split("\t") for line in (PORT / "blocked.tsv").read_text().splitlines()
            if line and not line.startswith("#"))
    return {r[0]: r[2] for r in rows if r[1] in ("all", str(bits))}


SANITIZE: list[str] = []                 # link's --sanitize


def objects(cxx: str, bits: int) -> Path:
    return OUT / ("-".join([Path(cxx).name, str(bits), *SANITIZE]) + os.environ.get("MOON_BUILD", ""))


def sanitizing() -> list[str]:
    return [f"-fsanitize={','.join(SANITIZE)}", "-fno-omit-frame-pointer"] if SANITIZE else []


# The two ways to have a window: SDL3's, and none. {way: (its files beside
# port/platform/'s own, what it links with)}. The harness makes no sound, and
# its message boxes are lines of the log
SIDES = {
    "headless": (["headless/*.cpp"], []),
    "sdl": (["sdl/*.cpp"], ["-lSDL3", "-ldl"]),
}
QUIET = ["headless/ask.cpp", "headless/sound.cpp"]


# The replay harness in the native build (link --harness): the hook DLL's own
# files, and what stands for the rest of it. What the linker sends to a probe
HARNESS = ["port/harness/*.cpp", *(f"hook/{f}.cpp" for f in ("trace", "world", "orders", "records",
                                                             "saves", "scene", "recording", "input", "frames"))]
PROBED = ["FUN_00469610", "FUN_00657ec0", "FUN_005d7010", "FUN_0066ec40", "FUN_006f3060", "GetProcAddress"]
# Commands that units get, which port/harness/proper.cpp sees (MOON_CHECK_ORDERS)
UNITS_GIVEN = [f"_ZN{len(owner)}{owner}16own_give_commandEP11UnitCommand"
               for owner in ("ScriptedUnit", "Building", "UnitList", "Transport")]

# Methods that port/harness/netgame.cpp wraps: where a player's orders and designs arrive
ARRIVALS = ["_ZN10PlayerPart13order_commandEP11UnitCommandP8ListSlot", "_ZN10PlayerPart18order_record_addedEPK16ProductionRecord",
            "_ZN10PlayerPart20order_record_changedEPK16ProductionRecord", "_Z18moon_order_is_goodPKhii"]


# What stands behind port/net/link.h (link --net): the hub's library, which the
# program opens when it needs it (tools/hub.py); nothing; or the tests' Unix socket,
# which the harness has if nothing else is said (tools/netplay.py)
NETS = {"hub": "port/net/hublink.cpp", "none": "port/net/nolink.cpp", "test": "port/net/testlink.cpp"}


def net_of(harness: bool, net: str) -> str:
    return net or ("test" if harness else "hub")


def sources(side: str = "headless", harness: bool = False, net: str = "") -> list[Path]:
    """src/'s files, and the port's own."""
    of_side = [f"port/platform/{pattern}" for pattern in
               (["sdl/window.cpp", *QUIET] if harness and side == "sdl" else SIDES[side][0])]
    more = [*(HARNESS if harness else []), "port/net/session.cpp", "port/net/pages.cpp", NETS[net_of(harness, net)]]
    render = ["port/render/*.cpp", f"port/render/{'vulkan' if vulkan() else 'without'}/*.cpp"]
    return [s for pattern in ("src/*.cpp", "port/runtime/*.cpp", "port/platform/*.cpp", *render, *of_side, *more)
            for s in sorted(ROOT.glob(pattern))]


def object_of(out: Path, source: Path) -> Path:
    return out / f"{'' if source.parent.name == 'src' else source.parent.name + '.'}{source.stem}.o"


def program_sum() -> bytes:
    """The sha1 of the sources that a program is made from, which programs that play
    together must have in common (port/runtime/samegame.cpp). The same for every
    build of them: neither the bits, the window nor the harness are in it."""
    said = hashlib.sha1()
    files = [f for f in (ROOT / "src").iterdir() if f.suffix in (".h", ".cpp")]
    files += [f for f in PORT.rglob("*") if f.suffix in (".h", ".cpp", ".txt", ".tsv")
              and not {"harness", "tests", "hub"} & set(f.relative_to(PORT).parts)]
    for file in sorted(files, key=lambda f: f.relative_to(ROOT).as_posix()):
        said.update(file.relative_to(ROOT).as_posix().encode() + b"\0" + file.read_bytes().replace(b"\r\n", b"\n") + b"\0")
    return said.digest()


def version() -> str:
    """The build's name for people: the day and the number of git's commit, and
    whether there's more in it than that."""
    def git(*words: str) -> str:
        return subprocess.run(["git", *words], cwd=ROOT, capture_output=True, text=True, check=False).stdout.strip()
    commit = git("show", "-s", "--format=%cs-%h", "--abbrev=8", "HEAD").replace("-", "", 2)
    return (commit or "unknown") + ("-changed" if git("status", "--porcelain", "--", "src", "port") else "")


def write_changed(path: Path, text: str) -> Path:
    if not path.exists() or path.read_text() != text:
        path.write_text(text)
    return path


# What a compiler says where the libraries that the port takes aren't installed
LIBRARY_HEADER = re.compile(r"fatal error: '?(?:(?:GL|SDL3)/\w|zlib\.h|ft2build\.h)")


def compile_all(cxx: str, bits: int, again: bool = False, side: str = "headless",
                harness: bool = False, net: str = "") -> list[Done]:
    """Every file compiled; again: but those whose object is newer than
    everything they could include."""
    out = objects(cxx, bits)
    out.mkdir(parents=True, exist_ok=True)
    headers = max(f.stat().st_mtime for d in ("src", "port") for f in (ROOT / d).rglob("*")
                  if f.suffix in (".h", ".txt"))
    # What two files are told about the whole
    told = {PORT / "runtime" / "samegame.cpp": write_changed(
                out / "program_sum.h",
                f"#define MOON_PROGRAM_SUM {', '.join(f'0x{b:02x}' for b in program_sum())}\n"),
            PORT / "runtime" / "main.cpp": write_changed(out / "version.h", f'#define MOON_VERSION "{version()}"\n')}
    # The flags the objects there were compiled with: others, and none counts
    given = " ".join([*flags(cxx, bits), *sanitizing(), os.environ.get("MOON_CXXFLAGS", "")])
    stamp = out / "flags"
    again = again and stamp.exists() and stamp.read_text() == given
    stamp.unlink(missing_ok=True)

    def one(source: Path) -> Done:
        obj = object_of(out, source)
        header = told.get(source)
        newest = max(headers, source.stat().st_mtime, header.stat().st_mtime if header else 0)
        if again and obj.exists() and obj.stat().st_mtime > newest:
            return Done(source, True, obj.with_suffix(".log").read_text())
        obj.unlink(missing_ok=True)
        r = subprocess.run(["nice", "-n", "10", cxx, *flags(cxx, bits), *own_flags(source), *(["-include", str(header)] if header else []),
                            *sanitizing(), *os.environ.get("MOON_CXXFLAGS", "").split(), "-O1", "-g", "-c", str(source), "-o", str(obj)],
                           capture_output=True, text=True)
        obj.with_suffix(".log").write_text(r.stderr)
        return Done(source, r.returncode == 0, r.stderr)

    with ThreadPoolExecutor(int(os.environ.get("MOON_JOBS", 16))) as pool:
        done = list(pool.map(one, sources(side, harness, net)))
    stamp.write_text(given)
    return done


def cmd_compile(args: argparse.Namespace) -> int:
    done = compile_all(args.cxx, args.bits)
    known = blocked(args.bits)
    bad = 0
    warnings: dict[str, set[str]] = {}
    for d in done:
        for where, name in re.findall(r"^(\S+): warning: .*\[(-W[\w+-]+)=?\]?$", d.output, re.M):
            warnings.setdefault(name, set()).add(where)
        if d.good and d.source.name in known and d.source.name not in replaced():
            print(f"port: {d.source.name} compiles: take it out of port/blocked.tsv")
            bad += 1
        elif not d.good and d.source.name not in known:
            first = next((line for line in d.output.splitlines() if "error:" in line), d.output[:200])
            print(f"port: {first}")
            bad += 1
    for name, places in sorted(warnings.items(), key=lambda w: -len(w[1])):
        print(f"{len(places):6d} {name}")
    print(f"port: {args.cxx} -m{args.bits}: {sum(d.good for d in done)} of {len(done)} files compile, "
          f"{len(known)} left out")
    return bad > 0


# --- what's missing to link --------------------------------------------------------

def nm(obj: Path) -> list[tuple[str, str]]:
    """(kind, symbol) for an object's names."""
    lines = subprocess.run(["nm", str(obj)], capture_output=True, text=True, check=True).stdout.splitlines()
    return [(c[-2], c[-1]) for c in (line.split() for line in lines)]


def source_named(file: str) -> Path:
    """A source by its path without the ending; a name alone is src/'s."""
    return ROOT / f"{file}.cpp" if "/" in file else ROOT / "src" / f"{file}.cpp"


def sizes_of(cxx: str, bits: int, source: Path, names: list[str], of: str = "sizeof") -> dict[str, int]:
    """The size of each of the original's globals as a file declares it (or
    with __alignof__ its alignment): an array of that size defined beside it,
    for nm to tell."""
    out = objects(cxx, bits)
    probe, obj = (object_of(out, source).with_suffix(f".sizes.{kind}") for kind in ("cpp", "o"))
    while names:
        text = [f'#include "{source}"']
        text += [f'extern "C" char size_of_{n}[{of}({n})]; char size_of_{n}[{of}({n})];' for n in names]
        probe.write_text("\n".join(text) + "\n")
        r = subprocess.run([cxx, *flags(cxx, bits), *own_flags(source), "-w", "-c", str(probe), "-o", str(obj)],
                           capture_output=True, text=True)
        if r.returncode == 0:
            break
        # one whose size isn't known there (an array's of no given length)
        lines = {int(n) for n in re.findall(rf"^{re.escape(str(probe))}:(\d+):\d+: error", r.stderr, re.M)}
        if not lines:
            return {}
        names = [n for i, n in enumerate(names, 2) if i not in lines]
    if not names:
        return {}
    listed = subprocess.run(["nm", "-S", str(obj)], capture_output=True, text=True, check=True).stdout
    return {n: int(size, 16) for size, n in re.findall(r"^\w+ (\w+) \w size_of_(\w+)$", listed, re.M)}


def types_probe(cxx: str, bits: int, source: Path, names: list[str]) -> Path | None:
    """An object whose debugging information has the types of a file's globals."""
    out = objects(cxx, bits)
    probe, obj = (object_of(out, source).with_suffix(f".types.{kind}") for kind in ("cpp", "o"))
    probe.write_text(f'#include "{source}"\n' + "".join(f"__typeof__({n}) *type_of_{n};\n" for n in names))
    whole = "-fstandalone-debug" if "clang" in cxx else "-femit-class-debug-always"
    r = subprocess.run([cxx, *flags(cxx, bits), *own_flags(source), "-w", "-g", whole, "-c", str(probe), "-o", str(obj)],
                       capture_output=True, text=True)
    if r.returncode:
        print(r.stderr[:1000])
        return None
    return obj


def demangled(symbols: list[str]) -> dict[str, str]:
    """{a symbol: what it names, by address names}"""
    lines = subprocess.run(["c++filt"], input="\n".join(symbols), capture_output=True, text=True, check=True).stdout
    return dict(zip(symbols, map(names.names().old_text, lines.splitlines())))


def text_size(data: bytes) -> int | None:
    """The bytes of a text with its end, of 8 or 16 bits a character; None if
    the data doesn't start one."""
    wide = len(data) > 3 and data[0] != 0 and data[1] == 0
    step = 2 if wide else 1
    for i in range(0, len(data) - step + 1, step):
        if not any(data[i:i + step]):
            return i + step
        if data[i] < 32 and data[i] not in b"\t\r\n":
            return None
    return None


def cmd_missing(args: argparse.Namespace) -> int:
    import hook
    import port_link
    compile_all(args.cxx, args.bits)
    out = objects(args.cxx, args.bits)
    defined: set[str] = set()
    users: dict[str, list[str]] = {}
    for obj in sorted(out.glob("*.o")):
        if obj.name.endswith((".sizes.o", ".types.o")):
            continue
        for kind, name in nm(obj):
            if kind == "U":
                users.setdefault(name, []).append(obj.stem)
            elif kind != "w":
                defined.add(name)
    undefined = sorted(set(users) - defined)
    plain = demangled(undefined)
    _, imports, named = hook.original_addresses()
    # functions and data, told apart by how the objects use them: by the
    # name, and by where the address is in the executable
    original = port_link.Original()
    exe, base = original.exe, original.base
    ours = {address for name in demangled(sorted(defined)).values()
            if (address := hook.resolve("_" + name.split("(")[0], {}, named)) is not None}
    left_out = {address for file in blocked(args.bits)
                for name in re.findall(r"^\S[^;{}]*?([\w:]+)\([^;{}]*\)\n\{", names.source(ROOT / "src" / file), re.M)
                if (address := hook.resolve("_" + name, {}, named)) is not None}
    windows = {re.sub(r"^_imp__", "", n) for n in imports}
    kinds: dict[str, list[str]] = {}
    addresses: dict[str, int] = {}
    for symbol in undefined:
        name = plain[symbol]
        bare = name.split("(")[0]
        address = hook.resolve("_" + bare, {}, named) if re.fullmatch(r"[\w:]+", bare) else None
        if bare.endswith("::vftable"):
            kind = "vtable"
        elif bare in windows or bare.removeprefix("moon_") in windows:
            kind = "windows"
        elif address is None:
            kind = "unplaced" if re.search(r"(FUN|DAT)_[0-9a-f]{8}", bare) and "<" not in bare else "other"
        else:
            kind = "data" if address >= exe.code_end else "renamed" if address in ours \
                else "leftout" if address in left_out else "function"
            addresses[symbol] = address
        kinds.setdefault(kind, []).append(symbol)
    wanted: dict[str, list[str]] = {}
    for symbol in kinds.get("data", []):
        if re.fullmatch(r"\w+", plain[symbol]):
            for user in users[symbol]:
                wanted.setdefault(user, []).append(symbol)
    sizes: dict[str, int] = {}
    with ThreadPoolExecutor(16) as pool:
        for found in pool.map(lambda w: sizes_of(args.cxx, args.bits, source_named(w[0]), w[1]),
                              wanted.items()):
            for name, size in found.items():
                sizes[name] = max(size, sizes.get(name, 0))
    end = base + exe.pe.OPTIONAL_HEADER.SizeOfImage
    rows: list[str] = []
    totals: dict[str, tuple[int, int]] = {}
    for symbol in kinds.get("data", []):
        address = addresses[symbol]
        size = sizes.get(symbol)
        data = original.read(address, size or 0x1000)
        text = text_size(data) if size is None else None
        words = [int.from_bytes(data[i:i + 4], "little") for i in range(0, len(data) - 3, 4)]
        if text is not None:
            size, holds = text, "text"
        elif size is None:
            holds = "unsized"
        elif not any(data):
            holds = "zeros"
        elif any(0x401000 <= w < end for w in words):
            holds = "addresses"
        else:
            holds = "values"
        count, total = totals.get(holds, (0, 0))
        totals[holds] = (count + 1, total + (size or 0))
        rows.append(f"{address:08x}\t{size or ''}\t{holds}\t{plain[symbol]}")
    (OUT / "data.tsv").write_text("\n".join(["address\tsize\tholds\tname", *sorted(rows)]) + "\n")
    for kind, symbols_ in kinds.items():
        if kind != "data":
            (OUT / f"{kind}.tsv").write_text("".join(
                f"{plain[s]}\t{' '.join(users[s])}\n" for s in symbols_))
        places = {addresses[s] for s in symbols_ if s in addresses}
        print(f"{len(symbols_):6d} {kind}" + (f", {len(places)} addresses" if places else ""))
    for holds, (count, total) in sorted(totals.items()):
        print(f"       data, {holds}: {count} names, {total} bytes")
    print(f"port: the lists are in {OUT.relative_to(ROOT)}/")
    return 0


def layouts_of(cxx: str, wanted: dict[str, list[str]], sizes: dict[str, int],
               more: AbstractSet[str] = frozenset()) -> dict[str, port_layout.Layout]:
    """Where the parts of the globals go in 64 bits, and those of src/'s
    classes and of more (a macro's aren't found), both by address names; a
    global whose size isn't known reaches to the next."""
    import port_link
    original = port_link.Original()
    places = {n: a for those in wanted.values() for n in those if (a := original.place(n)) is not None}
    in_order = sorted(set(places.values()))
    after = dict(zip(in_order, in_order[1:], strict=False))

    def room(name: str) -> int:
        a = places.get(name)
        return sizes.get(name) or (min(after[a] - a, 0x40000) if a in after else 4)

    classes = {m for f in (ROOT / "src").iterdir() if f.suffix in (".h", ".cpp") for m in
               re.findall(r"^(?:class|struct) (?:__declspec\(\w+\) )?(\w+)(?: : [^{;]*)?\s*\{", f.read_text(), re.M)}
    for bits in (32, 64):
        objects(cxx, bits).mkdir(parents=True, exist_ok=True)
    found = port_layout.layouts({source_named(file): those for file, those in wanted.items()},
                                lambda source, those, bits: types_probe(cxx, bits, source, those), room,
                                sorted(classes | set(map(names.shown, more))))
    return {f"class {names.old(k.removeprefix('class '))}" if k.startswith("class ") else k: v for k, v in found.items()}


def cmd_link(args: argparse.Namespace) -> int:
    SANITIZE[:] = [s for s in args.sanitize.split(",") if s]
    import port_link
    done = compile_all(args.cxx, args.bits, args.again, args.window, args.harness, args.net)
    known = blocked(args.bits)
    bad = [d for d in done if not d.good and not (d.source.name in known and d.source.parent.name == "src")]
    for d in bad:
        print("port: " + next((line for line in d.output.splitlines() if "error:" in line), d.output[:200]))
    if any(LIBRARY_HEADER.search(d.output) for d in bad):
        print('port: a library\'s headers aren\'t here: README.md, "Playing it", says which it takes (with Nix: nix develop)')
    if bad:
        return 1
    out = objects(args.cxx, args.bits)
    objs = [object_of(out, d.source) for d in done
            if d.good and not (d.source.name in known and d.source.parent.name == "src")]
    if "clang" in args.cxx:
        # Its tables give way to the original's, as gcc's do that are weak already
        for obj in objs:
            stamp = obj.stat()
            subprocess.run(["objcopy", "--wildcard", "--weaken-symbol=_ZTV*", str(obj)], check=True)
            os.utime(obj, ns=(stamp.st_atime_ns, stamp.st_mtime_ns))
    defined: set[str] = set()
    users: dict[str, list[str]] = {}
    source_of = {object_of(out, d.source): d.source for d in done}
    for obj in objs:
        for kind, name in nm(obj):
            if kind == "U":
                if re.fullmatch(r"(LS)?DAT_[0-9a-f]{8}|[a-z]_\w+|LONG\w*", names.old(name)):
                    # (port/'s declarations count too: one can be the only one with the whole size)
                    users.setdefault(name, []).append(str(source_of[obj].relative_to(ROOT).with_suffix("")))
            elif kind != "w":
                defined.add(name)
    wanted: dict[str, list[str]] = {}
    for name in sorted(set(users) - defined, key=port_link.by_address):
        for user in users[name]:
            wanted.setdefault(user, []).append(name)
    sizes: dict[str, int] = {}          # as the original has them
    objects(args.cxx, 32).mkdir(parents=True, exist_ok=True)
    with ThreadPoolExecutor(16) as pool:
        for found in pool.map(lambda w: sizes_of(args.cxx, 32, source_named(w[0]), w[1]),
                              wanted.items()):
            for name, size in found.items():
                sizes[name] = max(size, sizes.get(name, 0))
    fastcall = {name for f in (ROOT / "src").iterdir() if f.suffix in (".h", ".cpp")
                for name in re.findall(r"__fastcall (\w+)\(", names.source(f))}
    # The globals declared as pointers: what's in one is an address, even
    # where its bytes could be a short text
    pointers = {name for f in (ROOT / "src").iterdir() if f.suffix in (".h", ".cpp")
                for name in re.findall(r"^extern .*\*(?:const )?(\w+)[;\[]", f.read_text(), re.M)}
    # No address is in one whose fields are all bytes and halves, or that is
    # declared as numbers, whatever its bytes look like
    numbers = {name for f in (ROOT / "src").iterdir() if f.suffix in (".h", ".cpp")
               for name in re.findall(r'^extern (?:"C" )?(?:const )?(?:int|unsigned|DWORD|float|double|__int64|unsigned __int64|GUID)'
                                      r" (\w+)[;\[]", f.read_text(), re.M)}
    with ThreadPoolExecutor(16) as pool:
        for found in pool.map(lambda w: sizes_of(args.cxx, args.bits, source_named(w[0]), w[1], "__alignof__"),
                              wanted.items()):
            numbers |= {name for name, alignment in found.items() if alignment < 4}
    linker = port_link.Linker(args.cxx, args.bits, out, sizes, sorted(defined, key=port_link.by_address), fastcall, pointers, numbers,
                              layouts_of(args.cxx, wanted, sizes) if args.bits == 64 else {})
    program = out / ("moon2510" + ("-headless" if args.window == "headless" else "") + ("-harness" if args.harness else "")
                     + ("-hub" if args.harness and args.net == "hub" else ""))
    wrapped = [f"-Wl,--wrap={name}" for name in [*map(names.shown, PROBED), *ARRIVALS, *UNITS_GIVEN]] if args.harness else []
    if gone := [name for name in [*ARRIVALS, *UNITS_GIVEN] if args.harness and name not in defined]:
        print(f"port: the harness wraps methods with other names by now: {' '.join(gone)}")
        return 1
    # -rdynamic is for the names in a crash's log. The game's globals aren't given out with
    # them: g_resource_load is GLib's too, which SDL's window borders (libdecor, GTK) then called
    private = out / "private.ver"
    private.write_text("{ local: g_*; };\n")
    try:
        linker.link(objs, [*sanitizing(), "-rdynamic", f"-Wl,--version-script={private}", "-lz", "-lGL", "-lfreetype", "-lpthread", "-lm", *SIDES[args.window][1], *wrapped,
                          *os.environ.get("MOON_LDFLAGS", "").split()], program)
    except port_link.LinkError as e:
        print(f"port: {e}")
        return 1
    print(f"port: {program.relative_to(ROOT)}: {len(linker.vtables)} vtables, {len(linker.globals)} globals, "
          f"{len(linker.stubs)} names that stop")
    for kind, texts in linker.notes.items():
        print(f"{len(texts):6d} {kind}")
    if net_of(args.harness, args.net) == "hub":
        import hub
        return 0 if hub.library(args.bits, out) else 1
    return 0


def cmd_slots(args: argparse.Namespace) -> int:
    import port_slots
    compile_all(args.cxx, args.bits, True)
    wrong, looked = port_slots.check(args.cxx, args.bits)
    port_slots.write(OUT / "slots.tsv", wrong)
    by_file = Counter(w.file for w in wrong if w.why != "class")
    print(f"port: {looked} slots with a function of ours: " +
          ", ".join(f"{n} {why}" for why, n in Counter(w.why for w in wrong).most_common()))
    for file, n in by_file.most_common():
        print(f"{n:6d} {file}.cpp")
    return 1 if by_file else 0


def cmd_types(args: argparse.Namespace) -> int:
    """gcc at its link sees every file's idea of a name's type together."""
    out = objects(args.cxx, args.bits) / "lto"
    out.mkdir(parents=True, exist_ok=True)
    known = blocked(args.bits)
    files = [s for s in sorted((ROOT / "src").glob("*.cpp")) if s.name not in known]

    def one(source: Path) -> None:
        subprocess.run([args.cxx, *flags(args.cxx, args.bits), "-w", "-O1", "-flto", "-c", str(source), "-o",
                        str(out / f"{source.stem}.o")], capture_output=True, check=True)
    with ThreadPoolExecutor(8) as pool:
        list(pool.map(one, files))
    r = subprocess.run([args.cxx, f"-m{args.bits}", "-flto=8", "-O1", "-r", "-flinker-output=nolto-rel",
                        "-Wlto-type-mismatch", "-Wodr", *[str(out / f"{s.stem}.o") for s in files],
                        "-o", str(out / "all")], capture_output=True, text=True)
    (out / "all").unlink(missing_ok=True)
    rows: list[str] = []
    for block in re.split(r"\n(?=\S*src/\S+: warning)", "\n" + r.stderr):
        name = re.search(r"warning: (?:type of )?(?:type )?‘([^’]+)’", block)
        places = re.findall(r"src/([\w.]+):(\d+)", block)
        if not name or len(places) < 2:
            continue
        what = "result" if "return value type mismatch" in block else \
            "argument " + m[1] if (m := re.search(r"type mismatch in parameter (\d+)", block)) else "type"
        rows.append(f"{places[0][0]}:{places[0][1]}\t{places[1][0]}:{places[1][1]}\t{name[1]}\t{what}\n")
    (OUT / "types.tsv").write_text("".join(sorted(rows)))
    print(f"port: {len(rows)} names declared one way here and another there: " +
          ", ".join(f"{n} {what}" for what, n in Counter(x.split("\t")[3].split()[0] for x in rows).most_common()))
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    for name, bits in (("compile", 64), ("missing", 32), ("link", 32), ("slots", 32), ("types", 32)):
        sub = commands.add_parser(name)
        sub.add_argument("--cxx", default="g++" if name in ("link", "types") else "clang++")
        if name == "link":
            sub.add_argument("--again", action="store_true")
            sub.add_argument("--sanitize", default="", help="gcc's and clang's -fsanitize, e.g. address")
            sub.add_argument("--window", choices=SIDES, default="sdl")
            sub.add_argument("--harness", action="store_true")
            sub.add_argument("--net", choices=NETS, default="", help="what's behind port/net/link.h (NETS)")
        sub.add_argument("--bits", type=int, choices=(32, 64), default=bits)
    args = parser.parse_args()
    return {"compile": cmd_compile, "missing": cmd_missing, "link": cmd_link, "slots": cmd_slots, "types": cmd_types}[args.command](args)


if __name__ == "__main__":
    sys.exit(main())
