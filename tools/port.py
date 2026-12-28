#!/usr/bin/env python3
"""The native build of src/ (docs/PORT.md), surveyed.

  port.py compile [--cxx clang++]
        every file of src/ compiled with port/flags.txt, as
        port/CMakeLists.txt does, into build/lostsouls/port/<cxx>/.
        Fails when a file doesn't compile that port/blocked.tsv doesn't
        list.
  port.py link [--cxx g++] [--again] [--window sdl|headless]
               [--harness] [--readers] [--sanitize address] [--target windows]
               [--layouts-to|--layouts-from FILE]
        the program, build/lostsouls/port/<cxx>/moon2510, from src/,
        port/runtime/, port/platform/ and the tables tools/port_link.py
        makes. What isn't written says its name and stops when it's called
        (tables/stubs.txt there; tables/notes.txt has what the tables had
        to assume). --again: only what changed is compiled. --window
        headless: there's none, and no picture, moon2510-headless then;
        else SDL3 makes it. --harness: the replay harness's
        probes in it (docs/REPLAY.md), moon2510-harness: E2150_TRACE,
        E2150_ORDERS_IN and E2150_SPEED as port/harness/play/ has them. --readers: a
        program that gives the readers of files changed ones, moon2510-readers
        (tools/files_check.py). --sanitize: with the
        compiler's checks, in a directory of its own. --target windows: for
        Windows, moon2510.exe in the directory of its compiler, by
        MinGW-w64's GCC from `nix develop .#windows` (docs/PORT.md, "For
        Windows"); without a network game yet. --layouts-to: keeps where the
        original's globals have their parts, which takes a compiler for i386
        and gdb. --layouts-from: takes that from such a file, on a Mac, which
        has neither (tools/mac.py; docs/PORT.md, "On a Mac").
  port.py slots
        the vtables' slots as src/ declares them against the functions there
        (tools/port_slots.py): slots.tsv.
  port.py types
        names that two files of src/ declare with different types, as gcc's
        link sees them: types.tsv.
  port.py missing [--cxx clang++]
        what those objects leave undefined, by kind: functions nobody has
        written, ones written under another name (a stub that fills many
        slots, declared in each), ones in the files
        port/blocked.tsv leaves out, names with no address here, vtables, the original's data (with its size, and what the
        executable starts it with), Windows' functions and the C library's.
        Lists in build/lostsouls/port/*.tsv. Needs the import (orig-lostsouls/).

"""
from __future__ import annotations

import argparse
import functools
import hashlib
import json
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
import heavy  # noqa: E402
import mac  # noqa: E402
import macho  # noqa: E402
import models  # noqa: E402
import names  # noqa: E402
import objcache  # noqa: E402
import port_layout  # noqa: E402
import shaders  # noqa: E402
import vulkan_headers  # noqa: E402
import windows  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
PORT = ROOT / "port"
OUT = game.BUILD / "port"


class Done(NamedTuple):
    source: Path
    good: bool
    output: str


def asked_of(cxx: str) -> str:
    """The compiler that's asked for the original's layout (sizes_of, types_probe): the
    one for Windows hasn't got the headers for i386."""
    return "g++" if windows.made_by(cxx) else cxx


def flags(cxx: str, original: bool = False) -> list[str]:
    """port/flags.txt's for a compiler, and what CMakeLists.txt adds. original:
    for i386, as the original is. Nothing that runs is built so: it's how the
    compiler is asked for the sizes and the places of what src/ declares as the
    original has them (sizes_of, types_probe), which the tables' addresses go by."""
    kind = "clang" if "clang" in Path(cxx).name else "gnu"
    found = ["-std=gnu++17", "-DPORT", f"-I{PORT / 'include'}", "-include", "msvc.h"]
    if original:
        found += ["-m32", "-march=i686", "-mno-sse"]
    elif kind == "gnu":                 # the x87 as the original has it, fisttp with it (docs/PORT.md, "Numbers")
        found += ["-mfpmath=387", "-msse3"]
    else:                               # floats computed as doubles, on any processor
        found.append("-ffp-eval-method=double")
    if mac.HERE and not original:
        found += mac.FLAGS
    if windows.made_by(cxx):            # bit fields where they are on Linux
        found.append("-mno-ms-bitfields")
    elif not original:                  # what most distributions' compilers do unasked: the tables' linking counts on it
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


def own_flags(source: Path, cxx: str = "g++") -> list[str]:
    """What a file outside src/ takes more: where FreeType's headers are, or
    Vulkan's, and for the played games' (port/harness/play/) the rest of Windows' that they use."""
    found = [f"-isystem{there / 'include'}"] if windows.made_by(cxx) and (there := windows.libraries()) else []
    if source.parent == ROOT / "src":
        return found
    if source.parent.name == "vulkan":
        return [*found, f"-isystem{vulkan()}"]
    more = ["-include", str(PORT / "harness" / "windows_more.h")] if source.parent.name == "play" else []
    if found:
        return [*found, f"{found[0]}/freetype2", *more]
    asked = subprocess.run(["pkg-config", "--cflags", "freetype2", *(["sdl3"] if mac.HERE else [])],
                           env=mac.environment(), capture_output=True, text=True, check=False)
    return [*asked.stdout.split(), *more]


# The only files with the system's own windows.h: Windows' side of the platform layer, and of the tests
WITH_WINDOWS = tuple(PORT / d for d in ("platform/windows", "platform/tests/windows", "net/tests/windows", "tests/windows"))


def all_flags(cxx: str, source: Path) -> list[str]:
    """What a file of the program is compiled with. WITH_WINDOWS' haven't got our windows.h."""
    found = [*flags(cxx), *own_flags(source, cxx)]
    if source.parent in WITH_WINDOWS:
        found = [f for f in found if f not in (f"-I{PORT / 'include'}", "-include", "msvc.h")]
    return found


@functools.cache
def vulkan() -> Path | None:
    """Where Vulkan's headers are, fetched if need be; None: the port is built
    without. The renderer's shaders are compiled again if they were changed."""
    shaders.ensure()
    return vulkan_headers.include()


def blocked() -> dict[str, str]:
    """{file: cause} for src/'s files that aren't in the port."""
    rows = (line.split("\t") for line in (PORT / "blocked.tsv").read_text().splitlines()
            if line and not line.startswith("#"))
    return {r[0]: r[1] for r in rows}


SANITIZE: list[str] = []                 # link's --sanitize


def objects(cxx: str, original: bool = False) -> Path:
    return OUT / ("-".join([Path(cxx).name, *(["original"] if original else []), *SANITIZE]) + os.environ.get("MOON_BUILD", ""))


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
# What of the harness only Linux has, and the file that says so on Windows
LINUX_ONLY = ["port/harness/natives.cpp"]
MISSING = "port/harness/windows/missing.cpp"


# The replay harness in the native build (link --harness): what stands around the
# game, and play/, which gives orders and input and writes traces. What the linker
# sends to a probe
HARNESS = ["port/harness/*.cpp", "port/harness/play/*.cpp"]
PROBED = ["FUN_0046ae20", "FUN_00668880", "FUN_005e2760", "FUN_00684270", "FUN_0070aa60"]
# Commands that units get, which port/harness/proper.cpp sees (MOON_CHECK_ORDERS)
UNITS_GIVEN = [f"_ZN{len(owner)}{owner}16own_give_commandEP11UnitCommand"
               for owner in ("ScriptedUnit", "Building", "UnitList", "Transport")]

# Methods that port/harness/netgame.cpp wraps: where a player's orders and designs arrive
ARRIVALS = ["_ZN10PlayerPart13order_commandEP11UnitCommandP8ListSlot", "_ZN10PlayerPart18order_record_addedEPK16ProductionRecord",
            "_ZN10PlayerPart20order_record_changedEPK16ProductionRecord", "_Z18moon_order_is_goodPKhii"]
# What a computer player is told, and its tick (port/harness/computers.cpp)
COMPUTER_TOLD = ["_ZN6PartAi4tickEi", "_ZN6PartAi14order_buildingEiiii",
                 "_ZN6PartAi12order_failedEjjiiiP13CountedObject", "_ZN6PartAi14building_addedEP8Building",
                 "_ZN6PartAi16building_removedEP8Building", "_ZN6PartAi16assign_made_unitEP7CActiveP13CountedObject",
                 "_ZN6PartAi15vehicle_removedEP7CActive"]


# What stands behind port/net/link.h (link --net): the hub's library, which the
# program opens when it needs it (tools/hub.py); nothing; or the tests' Unix socket,
# which the harness has if nothing else is said (tools/netplay.py)
NETS = {"hub": "port/net/hublink.cpp", "none": "port/net/nolink.cpp", "test": "port/net/testlink.cpp"}


def net_of(harness: bool, net: str, system: str = "linux") -> str:
    # (the tests' socket is Linux')
    return net or ("hub" if not harness else "none" if system == "windows" else "test")


# The program that tries the readers of files (link --readers): what's the game's or its
# window's own is left to port/tests/files/
READERS = "port/tests/files/*.cpp"
READERS_WRAPPED = ["main", "LoadStringA", "construct_install_check", "set_progress_title", "show_loading_step", "show_only_interface"]


def sources(side: str = "headless", harness: bool = False, net: str = "", system: str = "linux", readers: bool = False) -> list[Path]:
    """src/'s files, and the port's own."""
    of_side = [f"port/platform/{pattern}" for pattern in
               (["sdl/window.cpp", *QUIET] if harness and side == "sdl" else SIDES[side][0])]
    on_windows = system == "windows"
    more = [*(HARNESS if harness else []), *([READERS] if readers else []), *([MISSING] if harness and on_windows else []),
            "port/net/session.cpp", "port/net/pages.cpp", NETS[net_of(harness, net, system)]]
    render = ["port/render/*.cpp", f"port/render/{'vulkan' if vulkan() else 'without'}/*.cpp"]
    left_out = {ROOT / one for one in (LINUX_ONLY if on_windows else [])}
    return [s for pattern in ("src/*.cpp", "port/runtime/*.cpp", "port/platform/*.cpp", *(f"port/platform/{one}/*.cpp" for one in SYSTEMS[system]),
                                *render, *of_side, *more)
            for s in sorted(ROOT.glob(pattern)) if s not in left_out]


# The directories in port/platform/ that a system's side is in
SYSTEMS = {"linux": ("posix", "linux"), "mac": ("posix", "mac"), "windows": ("windows",)}


def system_of(cxx: str) -> str:
    """The directory in port/platform/ of the system a compiler makes programs for."""
    return "windows" if windows.made_by(cxx) else "mac" if mac.HERE else "linux"


def object_of(out: Path, source: Path) -> Path:
    return out / f"{'' if source.parent.name == 'src' else source.parent.name + '.'}{source.stem}.o"


def program_sum() -> bytes:
    """The sha1 of the sources that a program is made from, which programs that play
    together must have in common (port/runtime/samegame.cpp). The same for every
    build of them: neither the compiler, the window nor the harness are in it."""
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
LIBRARY_HEADER = re.compile(r"fatal error: '?(?:SDL3/\w|zlib\.h|ft2build\.h)")


@functools.cache
def building() -> objcache.Build:
    """This run's objects: compiled, or as they are where nothing they're made from changed."""
    return objcache.Build()


# No object has the worktree's path in it: its files are ./src/..., from there
MAPPED = f"-ffile-prefix-map={ROOT}=."


def compile_all(cxx: str, side: str = "headless", harness: bool = False, net: str = "", readers: bool = False) -> list[Done]:
    """Every file's object, compiled where something it's made from changed (tools/objcache.py)."""
    out = objects(cxx)
    out.mkdir(parents=True, exist_ok=True)
    # What two files are told about the whole
    told = {PORT / "runtime" / "samegame.cpp": write_changed(
                out / "program_sum.h",
                f"#define MOON_PROGRAM_SUM {', '.join(f'0x{b:02x}' for b in program_sum())}\n"),
            PORT / "runtime" / "main.cpp": write_changed(out / "version.h", f'#define MOON_VERSION "{version()}"\n')}

    def one(source: Path) -> Done:
        header = told.get(source)
        words = [cxx, *all_flags(cxx, source), *(["-include", str(header)] if header else []),
                 *sanitizing(), *os.environ.get("MOON_CXXFLAGS", "").split(), "-O1", "-g", MAPPED]
        got = objcache.compile_gnu(building(), words, source, object_of(out, source))
        return Done(source, got.good, got.log)

    with ThreadPoolExecutor(game.JOBS) as pool:
        done = list(pool.map(one, sources(side, harness, net, system_of(cxx), readers)))
    print(f"port: {cxx}: {building().end()}")
    return done


def cmd_compile(args: argparse.Namespace) -> int:
    done = compile_all(args.cxx)
    known = blocked()
    bad = 0
    warnings: dict[str, set[str]] = {}
    for d in done:
        for where, name in re.findall(r"^(\S+): warning: .*\[(-W[\w+-]+)=?\]?$", d.output, re.M):
            warnings.setdefault(name, set()).add(where)
        if not d.good and d.source.name not in known:
            first = next((line for line in d.output.splitlines() if "error:" in line), d.output[:200])
            print(f"port: {first}")
            bad += 1
    for name, places in sorted(warnings.items(), key=lambda w: -len(w[1])):
        print(f"{len(places):6d} {name}")
    print(f"port: {args.cxx}: {sum(d.good for d in done)} of {len(done)} files compile, "
          f"{len(known)} left out")
    return bad > 0


# --- what's missing to link --------------------------------------------------------

def nm(obj: Path, cxx: str = "g++") -> list[tuple[str, str]]:
    """(kind, symbol) for an object's names."""
    lines = subprocess.run([windows.tool(cxx, "nm"), str(obj)], capture_output=True, text=True, check=True).stdout.splitlines()
    # (without those of Windows' objects that are a section's or the compiler's own: .refptr.g_tiles)
    before = "_" if mac.HERE else ""    # what Apple's compiler puts before each
    return [(c[-2], c[-1].removeprefix(before)) for c in (line.split() for line in lines) if len(c) > 1 and not c[-1].startswith(".")]


def source_named(file: str) -> Path:
    """A source by its path without the ending; a name alone is src/'s."""
    return ROOT / f"{file}.cpp" if "/" in file else ROOT / "src" / f"{file}.cpp"


def sizes_of(cxx: str, source: Path, names: list[str]) -> dict[str, int]:
    """The size that each of the original's globals has there, as a file declares it: an
    array of that size defined beside it, for nm to tell."""
    host = asked_of(cxx)
    out = objects(cxx, original=True)
    probe, obj = (object_of(out, source).with_suffix(f".sizes.{kind}") for kind in ("cpp", "o"))
    while names:
        text = [f'#include "{source}"']
        text += [f'extern "C" char size_of_{n}[sizeof({n})]; char size_of_{n}[sizeof({n})];' for n in names]
        probe.write_text("\n".join(text) + "\n")
        building().headers.forget(probe)
        got = objcache.compile_gnu(building(), [host, *flags(host, original=True), *own_flags(source), "-w", MAPPED], probe, obj)
        if got.good:
            break
        # one whose size isn't known there (an array's of no given length)
        lines = {int(n) for n in re.findall(rf"^{re.escape(str(probe))}:(\d+):\d+: error", got.log, re.M)}
        if not lines:
            raise SystemExit(f"port: {source.name}: the sizes of its globals can't be asked for: "
                             + got.log.strip()[:1000])
        names = [n for i, n in enumerate(names, 2) if i not in lines]
    if not names:
        return {}
    listed = subprocess.run(["nm", "-S", str(obj)], capture_output=True, text=True, check=True).stdout
    return {n: int(size, 16) for size, n in re.findall(r"^\w+ (\w+) \w size_of_(\w+)$", listed, re.M)}


def types_probe(cxx: str, source: Path, names: list[str], original: bool) -> Path | None:
    """An object whose debugging information has the types of a file's globals, the port's or as the original has them."""
    out = objects(cxx, original)
    probe, obj = (object_of(out, source).with_suffix(f".types.{kind}") for kind in ("cpp", "o"))
    probe.write_text(f'#include "{source}"\n' + "".join(f"__typeof__({n}) *type_of_{n};\n" for n in names))
    whole = "-fstandalone-debug" if "clang" in cxx else "-femit-class-debug-always"
    building().headers.forget(probe)
    asked = asked_of(cxx) if original else cxx
    got = objcache.compile_gnu(building(), [asked, *flags(asked, original), *own_flags(source, asked), "-w", "-g", whole, MAPPED], probe, obj)
    if not got.good:
        print(got.log[:1000])
        return None
    return obj


def demangled(symbols: list[str]) -> dict[str, str]:
    """{a symbol: what it names, by address names}"""
    lines = subprocess.run(["c++filt", *mac.AS_ON_LINUX], input="\n".join(symbols), capture_output=True, text=True, check=True).stdout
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
    import exe as executable
    import port_facts
    done = compile_all(args.cxx)
    out = objects(args.cxx)
    source_of = {object_of(out, d.source).stem: str(d.source.relative_to(ROOT).with_suffix("")) for d in done}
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
    named = executable.addresses()
    # functions and data, told apart by how the objects use them: by the
    # name, and by where the address is in the executable
    original = port_facts.Original()
    exe, base = original.exe, original.base
    ours = {address for name in demangled(sorted(defined)).values()
            if (address := executable.resolve(name.split("(")[0], named)) is not None}
    left_out = {address for file in blocked()
                for name in re.findall(r"^\S[^;{}]*?([\w:]+)\([^;{}]*\)\n\{", names.source(ROOT / "src" / file), re.M)
                if (address := executable.resolve(name, named)) is not None}
    windows = set(original.exe.imports)
    kinds: dict[str, list[str]] = {}
    addresses: dict[str, int] = {}
    for symbol in undefined:
        name = plain[symbol]
        bare = name.split("(")[0]
        address = executable.resolve(bare, named) if re.fullmatch(r"[\w:]+", bare) else None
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
                if user in source_of:
                    wanted.setdefault(source_of[user], []).append(symbol)
    sizes: dict[str, int] = {}
    objects(args.cxx, original=True).mkdir(parents=True, exist_ok=True)
    with ThreadPoolExecutor(game.JOBS) as pool:
        for found in pool.map(lambda w: sizes_of(args.cxx, source_named(w[0]), w[1]),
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
    """Where the parts of the globals go in the port, and those of src/'s
    classes and of more (a macro's aren't found), both by address names; a
    global whose size isn't known reaches to the next."""
    import port_facts
    original = port_facts.Places()
    places = {n: a for those in wanted.values() for n in those if (a := original.place(n)) is not None}
    in_order = sorted(set(places.values()))
    after = dict(zip(in_order, in_order[1:], strict=False))

    def room(name: str) -> int:
        a = places.get(name)
        return sizes.get(name) or (min(after[a] - a, 0x40000) if a in after else 4)

    classes = {m for f in (ROOT / "src").iterdir() if f.suffix in (".h", ".cpp") for m in
               re.findall(r"^(?:class|struct) (?:__declspec\(\w+\) )?(\w+)(?: : [^{;]*)?\s*\{", f.read_text(), re.M)}
    for out in (objects(cxx, original=True), objects(cxx)):
        out.mkdir(parents=True, exist_ok=True)
    found = port_layout.layouts({source_named(file): those for file, those in wanted.items()},
                                functools.partial(types_probe, cxx), room,
                                sorted(classes | set(map(names.shown, more))))
    return {f"class {names.old(k.removeprefix('class '))}" if k.startswith("class ") else k: v for k, v in found.items()}


def layouts_sum() -> str:
    """The sha1 of all that says how the original's globals are laid out: kept layouts are only for the same."""
    said = hashlib.sha1()
    files = [f for f in (ROOT / "src").iterdir() if f.suffix in (".h", ".cpp")]
    files += [f for f in PORT.rglob("*") if f.suffix in (".h", ".cpp")
              and not {"platform", "tests", "hub"} & set(f.relative_to(PORT).parts)]
    files += [PORT / "flags.txt", ROOT / "tools" / "port_layout.py", Path(__file__).resolve()]
    for file in sorted(files):
        said.update(file.relative_to(ROOT).as_posix().encode() + b"\0" + file.read_bytes() + b"\0")
    return said.hexdigest()


def keep_layouts(path: Path, sizes: dict[str, int], layouts: dict[str, port_layout.Layout]) -> None:
    path.write_text(json.dumps({"of": layouts_sum(), "sizes": sizes, "layouts": layouts}))


def are_current(path: Path) -> bool:
    """Whether there are kept layouts, of the sources as they are."""
    return path.exists() and json.loads(path.read_text())["of"] == layouts_sum()


def kept_layouts(path: Path) -> tuple[dict[str, int], dict[str, port_layout.Layout]]:
    """What keep_layouts wrote."""
    if not are_current(path):
        raise SystemExit(f"port: {path} isn't there or is of other sources than these: tools/mac.py build makes it again")
    kept = json.loads(path.read_text())
    return kept["sizes"], {name: port_layout.Layout(size32, size64, [port_layout.Part(*p) for p in parts], *more)
                           for name, (size32, size64, parts, *more) in kept["layouts"].items()}


def cmd_link(args: argparse.Namespace) -> int:
    SANITIZE[:] = [s for s in args.sanitize.split(",") if s]
    if wrong := windows.cannot_build(args.net) if windows.made_by(args.cxx) else "":
        print(f"port: {wrong}")
        return 1
    import port_facts
    import port_link
    done = compile_all(args.cxx, args.window, args.harness, args.net, args.readers)
    known = blocked()
    bad = [d for d in done if not d.good and not (d.source.name in known and d.source.parent.name == "src")]
    for d in bad:
        print("port: " + next((line for line in d.output.splitlines() if "error:" in line), d.output[:200]))
    if any(LIBRARY_HEADER.search(d.output) for d in bad):
        print('port: a library\'s headers aren\'t here: README.md, "Playing it", says which it takes (with Nix: nix develop)')
    if bad:
        return 1
    out = objects(args.cxx)
    objs = [object_of(out, d.source) for d in done
            if d.good and not (d.source.name in known and d.source.parent.name == "src")]
    if "clang" in args.cxx and not mac.HERE:
        # Its tables give way to the original's, as gcc's do that are weak already
        for obj in objs:
            stamp = obj.stat()
            subprocess.run(["objcopy", "--wildcard", "--weaken-symbol=_ZTV*", str(obj)], check=True)
            os.utime(obj, ns=(stamp.st_atime_ns, stamp.st_mtime_ns))
    defined: set[str] = set()
    users: dict[str, list[str]] = {}
    source_of = {object_of(out, d.source): d.source for d in done}
    with ThreadPoolExecutor(game.JOBS) as pool:
        listed = list(pool.map(lambda obj: nm(obj, args.cxx), objs))
    for obj, its in zip(objs, listed, strict=True):
        for kind, name in its:
            if kind == "U":
                if re.fullmatch(r"DAT_[0-9a-f]{8}|[a-z]_\w+|LONG\w*", names.old(name)):
                    # (port/'s declarations count too: one can be the only one with the whole size)
                    users.setdefault(name, []).append(str(source_of[obj].relative_to(ROOT).with_suffix("")))
            elif kind != "w":
                defined.add(name)
    if windows.made_by(args.cxx):
        with ThreadPoolExecutor(game.JOBS) as pool:
            objs = list(pool.map(functools.partial(windows.with_weak_tables, args.cxx), objs, listed))
    wanted: dict[str, list[str]] = {}
    for name in sorted(set(users) - defined, key=port_link.by_address):
        for user in users[name]:
            wanted.setdefault(user, []).append(name)
    sizes: dict[str, int] = {}          # as the original has them
    if args.layouts_from:
        sizes, layouts = kept_layouts(args.layouts_from)
    else:
        objects(args.cxx, original=True).mkdir(parents=True, exist_ok=True)
        with ThreadPoolExecutor(game.JOBS) as pool:
            for found in pool.map(lambda w: sizes_of(args.cxx, source_named(w[0]), w[1]),
                                  wanted.items()):
                for name, size in found.items():
                    sizes[name] = max(size, sizes.get(name, 0))
        layouts = layouts_of(args.cxx, wanted, sizes)
    if args.layouts_to:
        keep_layouts(args.layouts_to, sizes, layouts)
    object_first = {name for f in (ROOT / "src").iterdir() if f.suffix in (".h", ".cpp")
                for name in re.findall(r"OBJECT_FIRST (\w+)\(", names.source(f))}
    on_windows = windows.made_by(args.cxx)
    if on_windows and (taken := windows.names_taken(args.cxx, defined)):
        print(f"port: Windows has functions of these names, port/include/windows_names.h is where ours get others: {' '.join(taken)}")
        return 1
    program = out / ("moon2510-readers" if args.readers else "moon2510" + ("-headless" if args.window == "headless" else "") + ("-harness" if args.harness else "")
                     + ("-hub" if args.harness and args.net == "hub" else "") + (".exe" if on_windows else ""))
    probed = [*map(names.shown, PROBED), *ARRIVALS, *COMPUTER_TOLD, *UNITS_GIVEN] if args.harness else []
    probed += READERS_WRAPPED if args.readers else []
    wrapped = [f"-Wl,--wrap={name}" for name in probed]
    if gone := [name for name in [*ARRIVALS, *COMPUTER_TOLD, *UNITS_GIVEN] if args.harness and name not in defined]:
        print(f"port: the harness wraps methods with other names by now: {' '.join(gone)}")
        return 1
    if on_windows:
        libraries = [*sanitizing(), "-static", f"-L{windows.libraries()}/lib", "-lfreetype", "-lz",
                     *(windows.SDL_LIBRARIES if args.window == "sdl" else []), *windows.SYSTEM_LIBRARIES, f"-Wl,--stack,{windows.STACK}",
                     # (a player's program opens no console; what the harness says is read)
                     "-mconsole" if args.harness else "-mwindows"]
        objs.append(windows.resources(args.cxx, out, program.name, version()))
    # -rdynamic is for the names in a crash's log. The game's globals aren't given out with
    # them: g_resource_load is GLib's too, which SDL's window borders (libdecor, GTK) then called
    private = out / "private.ver"
    private.write_text("{ local: g_*; };\n")
    if mac.HERE:
        changed = out / "changed"
        changed.mkdir(exist_ok=True)
        for obj in objs:
            macho.change(obj, changed / obj.name, "_ZTV", probed)
        objs, wrapped = [changed / obj.name for obj in objs], []
        libraries = [*sanitizing(), "-lz", *mac.libraries_of("freetype2"), *(mac.libraries_of("sdl3") if args.window == "sdl" else [])]
    elif not on_windows:
        libraries = [*sanitizing(), "-rdynamic", f"-Wl,--version-script={private}", "-lz", "-lfreetype", "-lpthread", "-lm", *SIDES[args.window][1]]
    try:
        linker = port_link.Linker(args.cxx, out, sizes, sorted(defined, key=port_link.by_address), object_first, layouts)
        linker.link(objs, [*libraries, *wrapped, *os.environ.get("MOON_LDFLAGS", "").split()], program)
    except (port_link.LinkError, port_facts.FactsError) as e:
        print(f"port: {e}")
        return 1
    building().end()
    if mac.HERE:
        mac.beside(program)
    # The pictures that come with the program, where it looks for them (port/runtime/main.cpp, shipped)
    shared = OUT / "share" / "moon2510"
    shared.mkdir(parents=True, exist_ok=True)
    pictures = shared / "pictures"
    if not pictures.is_symlink():
        pictures.symlink_to(ROOT / "art" / "pictures")
    # and the models, with their pictures in the size that ships
    try:
        if made := models.make():
            print(f"port: {made} files of the models made")
    except models.pictures.Failed as e:
        print(f"port: {e}")
        return 1
    print(f"port: {program.relative_to(ROOT)}: {len(linker.vtables)} vtables, {len(linker.globals)} globals, "
          f"{len(linker.stubs)} names that stop")
    for kind, texts in linker.notes.items():
        print(f"{len(texts):6d} {kind}")
    if net_of(args.harness, args.net, system_of(args.cxx)) == "hub":
        import hub
        return 0 if hub.library(out, args.cxx) else 1
    return 0


def cmd_slots(args: argparse.Namespace) -> int:
    import port_slots
    compile_all(args.cxx)
    wrong, looked = port_slots.check(args.cxx)
    port_slots.write(OUT / "slots.tsv", wrong)
    by_file = Counter(w.file for w in wrong if w.why != "class")
    print(f"port: {looked} slots with a function of ours: " +
          ", ".join(f"{n} {why}" for why, n in Counter(w.why for w in wrong).most_common()))
    for file, n in by_file.most_common():
        print(f"{n:6d} {file}.cpp")
    return 1 if by_file else 0


def cmd_types(args: argparse.Namespace) -> int:
    """gcc at its link sees every file's idea of a name's type together."""
    out = objects(args.cxx) / "lto"
    out.mkdir(parents=True, exist_ok=True)
    known = blocked()
    files = [s for s in sorted((ROOT / "src").glob("*.cpp")) if s.name not in known]

    def one(source: Path) -> None:
        subprocess.run([args.cxx, *flags(args.cxx), "-w", "-O1", "-flto", "-c", str(source), "-o",
                        str(out / f"{source.stem}.o")], capture_output=True, check=True)
    with ThreadPoolExecutor(8) as pool:
        list(pool.map(one, files))
    r = subprocess.run([args.cxx, "-flto=8", "-O1", "-r", "-flinker-output=nolto-rel",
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
    for name in ("compile", "missing", "link", "slots", "types"):
        sub = commands.add_parser(name)
        sub.add_argument("--cxx", default="g++" if name in ("link", "types") and not mac.HERE else "clang++")
        if name == "link":
            sub.add_argument("--again", action="store_true", help="as without it: only what changed is compiled")
            sub.add_argument("--sanitize", default="", help="gcc's and clang's -fsanitize, e.g. address")
            sub.add_argument("--window", choices=SIDES, default="", help="sdl if nothing is said")
            sub.add_argument("--harness", action="store_true")
            sub.add_argument("--readers", action="store_true")
            sub.add_argument("--net", choices=NETS, default="", help="what's behind port/net/link.h (NETS)")
            sub.add_argument("--target", choices=("linux", "windows"), default="linux")
            sub.add_argument("--layouts-to", type=Path, metavar="FILE")
            sub.add_argument("--layouts-from", type=Path, metavar="FILE", default=mac.LAYOUTS if mac.HERE else None)
    args = parser.parse_args()
    if args.command == "link" and args.target == "windows":
        args.cxx = windows.CXX
    if args.command == "link":
        args.window = args.window or "sdl"
    heavy.take(f"port.py {args.command}", heavy.BUILD)
    return {"compile": cmd_compile, "missing": cmd_missing, "link": cmd_link, "slots": cmd_slots, "types": cmd_types}[args.command](args)


if __name__ == "__main__":
    sys.exit(main())
