#!/usr/bin/env python3
"""The hook DLL and its loader, built with VC6 (docs/HOOK.md).

  hook.py objects   src/ alone compiled, for tools/fcompare.py and tools/equivcheck.py
  hook.py build     src/ compiled with the game's flags, hook/ with ours, the
                    table from config/hooks.tsv and config/probes.tsv, and the
                    original's symbols, linked: build/hook/e2150hook.dll and
                    build/hook/e2150load.exe
  hook.py check     config/hooks.tsv and config/probes.tsv well-formed; with
                    build's objects, also each function in src/ listed and
                    each listed one in src/, and each Class::vftable a vtable

Our functions use the original's functions, globals and imports by name.
build binds every name src/'s objects leave undefined to an address: the
executable's import slot for __imp__F (so we call through the game's own
import table), config/symbols.tsv's address for its names, the address in a
FUN_/DAT_-style name for the rest. Those go into build/hook/orig.obj as
absolute symbols, except the ones our code calls (a relative relocation, which
VC6's linker resolves to an absolute symbol plus the image base): those get a
thunk there, push and ret to the original's address. The DLL links no CRT (the
game's is ours too) and loads at a fixed base, since calls to absolute
addresses aren't relocated.
"""
from __future__ import annotations

import argparse
import concurrent.futures
import os
import re
import struct
import subprocess
import sys
from collections.abc import Callable, Sequence
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fcompare  # noqa: E402
import game  # noqa: E402
import names  # noqa: E402
import objcache  # noqa: E402
import symbols  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "src"
HOOK = ROOT / "hook"
OUT = game.THIS.build / "hook"
OBJ = OUT / "obj"
TABLE = game.CONFIG / "hooks.tsv"
CLASSES = game.CONFIG / "classes.tsv"
PROBES = game.CONFIG / "probes.tsv"
TOGETHER = game.CONFIG / "hooks-together.tsv"
# cmp with a 32-bit constant: eax's own form, a register, memory at a register
# (with a byte, with 32 bits, with neither) or at an address; a SIB byte first or not
COMPARES = re.compile(rb"\x3d|\x81(?:[\xf8-\xff]|[\x38-\x3b\x3e\x3f]|\x3c.|\x3d.{4}"
                      rb"|[\x78-\x7b\x7d-\x7f].|\x7c..|[\xb8-\xbb\xbd-\xbf].{4}|\xbc.{5})", re.S)
VC6 = ROOT / "tools" / "vc6.sh"
GAME_FLAGS = ["/O2", "/Oy-"]      # the game's (CLAUDE.md); __cdecl by default
OUR_FLAGS = ["/O1"]
BASE = 0x20000000                 # the DLL's fixed base
LIBS = ["kernel32.lib", "user32.lib"]
STATUS = ("match", "equiv", "fix")


class HookError(Exception):
    pass


# --- config/hooks.tsv -----------------------------------------------------------

def load_table() -> list[tuple[int, str, str]]:
    """(address, name, status) from config/hooks.tsv. A game without its own
    has the first game's, at the addresses the pairs give its functions."""
    if differ := game.pairs_differ():
        raise HookError("the pairs differ: " + "; ".join(differ))
    if not TABLE.exists() and game.THIS is not game.FIRST:
        return placed()
    return read_table(TABLE)


def placed() -> list[tuple[int, str, str]]:
    """The first game's table, at the addresses the pairs give its functions."""
    rows = [(game.here(a), n, s) for a, n, s in read_table(game.FIRST.config / "hooks.tsv")]
    return sorted((a, n, s) for a, n, s in rows if a is not None)


def read_table(table: Path) -> list[tuple[int, str, str]]:
    rows: list[tuple[int, str, str]] = []
    last = -1
    for n, line in enumerate(table.read_text().splitlines(), 1):
        if not line.strip() or line.startswith("#"):
            continue
        c = line.split("\t")
        if len(c) < 3 or len(c) > 4:
            raise HookError(f"{table.name}:{n}: want address, name, status[, note]")
        try:
            addr = int(c[0], 16)
        except ValueError:
            raise HookError(f"{table.name}:{n}: bad address {c[0]!r}")
        if addr <= last:
            raise HookError(f"{table.name}:{n}: not sorted")
        if c[2] not in STATUS:
            raise HookError(f"{table.name}:{n}: status is one of {', '.join(STATUS)}")
        if c[2] in ("equiv", "fix") and (len(c) < 4 or not c[3].strip()):
            raise HookError(f"{table.name}:{n}: {c[2]} needs its reason in the note")
        last = addr
        rows.append((addr, c[1], c[2]))
    return rows


def load_probes() -> list[tuple[int, str, str]]:
    """(call site, callee, probe) from config/probes.tsv."""
    if not PROBES.exists() and game.THIS is not game.FIRST:
        return []       # call sites have no pairs
    rows: list[tuple[int, str, str]] = []
    last = -1
    for n, line in enumerate(PROBES.read_text().splitlines(), 1):
        if not line.strip() or line.startswith("#"):
            continue
        c = line.split("\t")
        if len(c) != 4 or not c[3].strip():
            raise HookError(f"{PROBES.name}:{n}: want address, callee, probe, note")
        try:
            addr = int(c[0], 16)
        except ValueError:
            raise HookError(f"{PROBES.name}:{n}: bad address {c[0]!r}")
        if addr <= last:
            raise HookError(f"{PROBES.name}:{n}: not sorted")
        last = addr
        rows.append((addr, c[1], c[2]))
    return rows


def check_probes(probes: list[tuple[int, str, str]], exe: fcompare.Exe,
                 named: dict[str, int], ours: dict[str, str]) -> None:
    """Each site is a call (E8 rel32) to its callee, and the probe is ours."""
    for site, callee, probe in probes:
        target = resolve("_" + callee, {}, named)
        code = exe.read(site, 5)
        if target is None:
            raise HookError(f"{PROBES.name}: no address for {callee}")
        if code[0] != 0xE8 or site + 5 + struct.unpack("<i", code[1:])[0] != target:
            raise HookError(f"{PROBES.name}: {site:08x} isn't a call to {callee}")
        if probe not in ours:
            raise HookError(f"{PROBES.name}: {probe} isn't defined in hook/")


# --- compiling ------------------------------------------------------------------

def run_cl(cpp: Path, flags: list[str], obj: Path) -> objcache.Ran:
    """One file with VC6, from its own directory; obj as cl made it."""
    rel = os.path.relpath(obj, cpp.parent)
    r = subprocess.run(["nice", "-n", "10", str(VC6), "/nologo", "/c", *flags, "/W3",
                        f"/Fo{rel}", cpp.name], cwd=cpp.parent, capture_output=True, text=True)
    out = "\n".join(l for l in r.stdout.replace("\r", "").splitlines() if l.strip() != cpp.name)
    return objcache.Ran(r.returncode == 0 and obj.exists(), out)


def compile_to(cpp: Path, flags: list[str], obj: Path) -> None:
    """One file with VC6; its symbols with the address names."""
    ran = run_cl(cpp, flags, obj)
    if ran.log.strip():
        print(ran.log)
    if not ran.good:
        obj.unlink(missing_ok=True)
        raise HookError(f"{cpp.relative_to(ROOT)} doesn't compile")
    names.restore(obj)


def compile_dir(srcdir: Path, flags: list[str], outdir: Path) -> list[Path]:
    """Each .cpp in srcdir to outdir/NAME.obj, compiled where something it's
    made from changed (tools/objcache.py). Its symbols have the address names,
    whatever src/ calls things (tools/names.py): they're put back again when
    the names' tables changed, in the object as cl made it."""
    outdir.mkdir(parents=True, exist_ok=True)
    by = [ROOT / "tools" / "names.py", *(t for t in names.TABLES if t.exists())]
    build = objcache.Build(names.restore, objcache.sha(b"".join(objcache.sha(t.read_bytes()).encode() for t in by)))

    tool = objcache.vc6()

    def compile_one(cpp: Path) -> Path:
        obj = outdir / (cpp.stem + ".obj")
        inputs = build.headers.inputs(cpp, tool, ["cl", "/nologo", "/c", *flags, "/W3", cpp.name])
        got = build.get(obj, inputs, lambda part: run_cl(cpp, flags, part))
        if got.log.strip() and got.how != "there":
            print(got.log)
        if not got.good:
            raise HookError(f"{cpp.relative_to(ROOT)} doesn't compile")
        return obj

    with concurrent.futures.ThreadPoolExecutor(int(os.environ.get("MOON_JOBS", 8))) as pool:
        objs = list(pool.map(compile_one, sorted(srcdir.glob("*.cpp"))))
    print(f"hook: {srcdir.name}/: {build.end()}")
    return objs


REL32 = 0x14     # IMAGE_REL_I386_REL32


def through_original(obj: Path, names: set[str], out: Path) -> Path:
    """A copy of a hook/ object whose calls of our functions (names) go to the
    original's address instead, as the game's own calls do: there the hook's
    jump sends them on to ours, or doesn't when ours is off. Without it a run
    of the original (--hooks-off '*') would carry out the harness's orders
    with our code, and compare it with itself. Each name's first character is
    changed to ORIGINAL, in place; thunks.obj defines the new names."""
    d = bytearray(obj.read_bytes())
    symoff, nsym = struct.unpack_from("<II", d, 8)
    strtab = symoff + 18 * nsym
    i = 0
    while i < nsym:
        o = symoff + 18 * i
        long = d[o:o + 4] == bytes(4)
        at = strtab + struct.unpack_from("<I", d, o + 4)[0] if long else o
        end = d.index(0, at) if long else at + len(bytes(d[o:o + 8]).rstrip(bytes(1)))
        sec, cls = struct.unpack_from("<h", d, o + 12)[0], d[o + 16]
        if cls == 2 and sec == 0 and d[at:end].decode("latin-1") in names:
            d[at:at + 1] = ORIGINAL.encode()
        i += 1 + d[o + 17]
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(d)
    return out


def probed_calls(rows: list[tuple[int, str, str]], probes: list[tuple[int, str, str]], ours: dict[str, str],
                 decorated: dict[str, str], exe: fcompare.Exe) -> dict[str, dict[int, str]]:
    """{a listed function whose original has a probe on a call: {the callee's
    address: the probe}}. The original's call never runs while ours is on, so
    ours has to call the probe itself."""
    if not exe.sizes:
        raise HookError("no map, so where the original's functions end isn't known (make map)")
    out: dict[str, dict[int, str]] = {}
    for site, callee, probe in probes:
        for addr, name, _ in rows:
            if addr <= site < addr + exe.sizes.get(addr, 0):
                out.setdefault(ours[name], {})[resolve_named(callee)] = decorated[probe]
    return out


def apart(obj: Path, names: set[str], out: Path, probed: dict[str, dict[int, str]] | None = None,
          where: Callable[[str], int | None] = lambda name: None) -> Path:
    """A copy of a src/ object where every use of a function of src/'s goes to
    the original's address instead, as in through_original: those the table
    lists come back by the jump there, the others (not moved yet, or turned
    off) are the original's. names: src/'s functions that have an address. A function defined here keeps its name for the table, and its
    uses get a new, undefined symbol. probed: of a function here, the callees
    (by address, which where gives for a name) whose calls go to a probe."""
    d = bytearray(obj.read_bytes())
    nsec, _, symoff, nsym, optsz = struct.unpack_from("<HIIIH", d, 2)
    strtab = symoff + 18 * nsym
    sections = [20 + optsz + 40 * i for i in range(nsec)]
    strings, more = bytearray(d[strtab:]), bytearray()
    moved: dict[int, int] = {}
    calls: dict[tuple[int, int, int], str] = {}     # (section, offset, symbol) of a relocation: its probe
    if probed:
        coff = fcompare.Coff(obj)
        for f in coff.functions():
            for off, (si, _) in coff.sections[f.sec - 1].relocs.items() if f.name in probed else ():
                at = where(coff.symbols[si].name) if f.start <= off < f.end and si in coff.symbols else None
                if at in probed[f.name]:
                    calls[f.sec, off, si] = probed[f.name][at]
        missed = {n for n in probed if any(f.name == n for f in coff.functions())} - {
            f.name for f in coff.functions() for (sec, off, _) in calls if f.sec == sec and f.start <= off < f.end}
        if missed:
            raise HookError(f"{obj.name}: the probed call isn't in {', '.join(sorted(missed))}")
    i = 0
    while i < nsym:
        o = symoff + 18 * i
        sec, _, cls, aux = struct.unpack_from("<hHBB", d, o + 12)
        if cls == 2 and sec >= 0:
            if d[o:o + 4] == bytes(4):
                at = struct.unpack_from("<I", d, o + 4)[0]
                name = bytes(strings[at:strings.index(0, at)])
            else:
                name = bytes(d[o:o + 8]).rstrip(b"\0")
            if name.decode("latin-1") in names:
                moved[i] = nsym + len(more) // 18
                more += struct.pack("<IIIhHBB", 0, len(strings), 0, 0, 0x20, 2, 0)
                strings += ORIGINAL.encode() + name[1:] + b"\0"
        i += 1 + aux
    for o in sections:
        at, n = struct.unpack_from("<I", d, o + 24)[0], struct.unpack_from("<H", d, o + 32)[0]
        for r in range(at, at + 10 * n, 10):
            si = struct.unpack_from("<I", d, r + 4)[0]
            if si in moved:
                struct.pack_into("<I", d, r + 4, moved[si])
            probe = calls.get((sections.index(o) + 1, struct.unpack_from("<I", d, r)[0], si))
            if probe:
                struct.pack_into("<I", d, r + 4, nsym + len(more) // 18)
                more += struct.pack("<IIIhHBB", 0, len(strings), 0, 0, 0x20, 2, 0)
                strings += probe.encode() + b"\0"
    struct.pack_into("<I", d, 12, nsym + len(more) // 18)
    struct.pack_into("<I", strings, 0, len(strings))
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(bytes(d[:strtab]) + bytes(more) + bytes(strings))
    return out


def without_address(objs: list[Path], missing: set[str]) -> dict[str, str]:
    """{function: the first name in missing it reaches} in objs, by its own
    references and those of what else it reaches there: such a function can't
    be in the DLL's table."""
    out: dict[str, str] = {}
    for obj in objs:
        c = fcompare.Coff(obj)
        uses = {n: [c.symbols[si] for si, _ in s.relocs.values() if si in c.symbols]
                for n, s in enumerate(c.sections, 1)}
        for f in c.functions():
            seen, todo = {f.sec}, [f.sec]
            while todo:
                for y in uses[todo.pop()]:
                    if y.name in missing:
                        out.setdefault(f.name, y.name)
                    elif y.sec > 0 and y.sec not in seen:
                        seen.add(y.sec)
                        todo.append(y.sec)
    return out


ORIGINAL = "%"      # through_original's names: a character no C++ name starts with


def called_relative(objs: list[Path]) -> set[str]:
    """The symbols objs reach by a relative relocation (a call or a jump)."""
    names: set[str] = set()
    for obj in objs:
        coff = fcompare.Coff(obj)
        for sec in coff.sections:
            for si, typ in sec.relocs.values():
                if typ == REL32 and si in coff.symbols:
                    names.add(coff.symbols[si].name)
    return names


def defined_and_undefined(objs: list[Path]) -> tuple[dict[str, bool], set[str]]:
    """{symbol: is code} for the external symbols objs define, and the set of
    those they use without defining."""
    defined: dict[str, bool] = {}
    undefined: set[str] = set()
    for obj in objs:
        coff = fcompare.Coff(obj)
        for s in coff.symbols.values():
            if s.cls != 2:
                continue
            if s.sec > 0:
                defined[s.name] = coff.sections[s.sec - 1].code
            elif s.sec == 0 and s.value == 0:
                undefined.add(s.name)
    return defined, undefined - set(defined)


def functions(defined: dict[str, bool]) -> dict[str, str]:
    """{plain name: symbol} for the functions defined."""
    return {fcompare.plain(sym): sym for sym, code in defined.items() if code}


# --- the original's addresses ---------------------------------------------------

def original_addresses() -> tuple[int, dict[str, int], dict[str, int]]:
    """The executable's timestamp, its import slots by name and the
    original's addresses by name."""
    import pefile
    pe = pefile.PE(str(fcompare.EXE), fast_load=True)
    pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
    imports: dict[str, int] = {imp.name.decode(): imp.address
               for dll in getattr(pe, "DIRECTORY_ENTRY_IMPORT", []) for imp in dll.imports if imp.name}
    named = library_names()
    named.update(symbols.addresses())
    return pe.FILE_HEADER.TimeDateStamp, imports, named


LIBRARIES = ("crt", "zlib")    # regions whose names Ghidra's Function ID gives (config/regions.tsv)


def library_names() -> dict[str, int]:
    """The C runtime's and zlib's functions by name (malloc, memcpy, ...), as
    Ghidra's Function ID named them in build/map/functions.tsv (make map):
    config/symbols.tsv leaves those out."""
    path = game.MAP / "functions.tsv"
    if not path.exists():
        raise HookError(f"{path.relative_to(ROOT)} is missing: make map")
    names: dict[str, int] = {}
    for line in path.read_text().splitlines()[1:]:
        c = line.split("\t")
        if len(c) > 4 and c[2] in LIBRARIES and c[4] == "fid":
            names.setdefault(fcompare.plain(c[3]), int(c[0], 16))
    return names


def resolve(name: str, imports: dict[str, int], named: dict[str, int]) -> int | None:
    """The original's address for an undefined COFF symbol, or None."""
    if name.startswith("__imp_"):
        return imports.get(fcompare.plain(name[6:]))
    if name == "__except_list":     # a __try's link at fs:[0]: the CRT's own is absolute, 0
        return 0
    plain = fcompare.plain(name)
    if plain in named:
        return named[plain]
    # FUN_/DAT_ names (one in several of a class's slots has the slot after it),
    # and Class_<vtable>::vftable: the class's vtable itself; LS_, LSDAT_, LSClass_
    # the same by Lost Souls' addresses
    a = game.named(plain)
    return a if a is not None and fcompare.IMAGE[0] <= a < fcompare.IMAGE[1] else None


def vtable_slots() -> dict[int, int]:
    """How many slots each vtable of config/classes.tsv has, if there's one."""
    if not CLASSES.exists():
        return {}
    rows = (line.split("\t") for line in CLASSES.read_text().splitlines())
    return {int(r[0], 16): int(r[3]) for r in rows if re.fullmatch(r"[0-9a-f]{8}", r[0])}


def stores_immediate(text: bytes, value: int) -> bool:
    """Whether the code has value where an instruction that stores a vtable
    has it: mov dword ptr [r/m], imm32, or mov reg, imm32 before the store."""
    imm = struct.pack("<I", value)
    at = text.find(imm)
    while at >= 0:
        if at and 0xB8 <= text[at - 1] <= 0xBF:
            return True
        for back in (2, 3, 4, 6, 7):    # C7 /0, its ModRM, SIB and displacement
            if at < back or text[at - back] != 0xC7 or text[at - back + 1] & 0x38:
                continue
            mod, rm = text[at - back + 1] >> 6, text[at - back + 1] & 7
            sib = mod != 3 and rm == 4
            disp = {0: 4 if rm == 5 else 0, 1: 1, 2: 4, 3: 0}[mod]
            if sib and mod == 0 and text[at - back + 2] & 7 == 5:
                disp = 4
            if back == 2 + sib + disp:
                return True
        at = text.find(imm, at + 1)
    return False


def check_vftables(addresses: dict[str, int], exe: fcompare.Exe) -> None:
    """Each Class::vftable is bound to a vtable: a table of code addresses
    (every slot config/classes.tsv gives the class, the first if it doesn't
    know it) in initialised data, whose address some code stores. A class
    named by its constructor and not its vtable has the constructor's code
    there, and the comparison can't tell."""
    base = exe.pe.OPTIONAL_HEADER.ImageBase
    text = exe.pe.sections[0]
    code = range(base + text.VirtualAddress, exe.code_end)
    slots = vtable_slots()
    bad: list[str] = []
    for name, addr in sorted(addresses.items()):
        plain = fcompare.plain(name)
        if not plain.endswith("::vftable"):
            continue
        size = 4 * slots.get(addr, 1)
        stored = any(base + s.VirtualAddress <= addr
                     and addr + size <= base + s.VirtualAddress + min(s.Misc_VirtualSize or 0, s.SizeOfRawData or 0)
                     for s in exe.pe.sections[1:])
        if not stored:
            bad.append(f"{plain} ({addr:08x} isn't in initialised data)")
        elif any(a not in code for a in struct.unpack(f"<{size // 4}I", exe.read(addr, size))):
            bad.append(f"{plain} ({addr:08x} isn't a table of {size // 4} code addresses)")
        elif not stores_immediate(text.get_data(), addr):
            bad.append(f"{plain} (no code stores {addr:08x})")
    if bad:
        raise HookError("not a vtable: " + ", ".join(bad))


# --- COFF objects we write ------------------------------------------------------

class CoffWriter:
    """An i386 COFF object with at most one section: data, or with code set,
    code."""

    def __init__(self, code: bool = False) -> None:
        self.symbols: list[tuple[str, int, int, int, int, bytes]] = []  # name, value, section, type, class, aux
        self.data = b""
        self.relocs: list[tuple[int, int]] = []    # (offset, symbol index), DIR32
        self.code = code

    def symbol(self, name: str, value: int = 0, section: int = 0, typ: int = 0, cls: int = 2,
               aux: bytes = b"") -> int:
        self.symbols.append((name, value, section, typ, cls, aux))
        return sum(1 + len(s[5]) // 18 for s in self.symbols[:-1])

    def write(self, path: Path) -> None:
        nsec = 1 if self.data else 0
        hdr = 20
        sec_hdr = hdr
        raw = sec_hdr + 40 * nsec
        rel = raw + len(self.data)
        symoff = rel + 10 * len(self.relocs)
        strtab = b""
        syms = b""
        for name, value, section, typ, cls, aux in self.symbols:
            b = name.encode("latin-1")
            if len(b) <= 8:
                field = b.ljust(8, b"\0")
            else:
                field = struct.pack("<II", 0, 4 + len(strtab))
                strtab += b + b"\0"
            syms += field + struct.pack("<IhHBB", value, section, typ, cls, len(aux) // 18) + aux
        nsym = len(syms) // 18
        out = struct.pack("<HHIIIHH", 0x14C, nsec, 0, symoff, nsym, 0, 0)
        if nsec:
            # .text: code, 16-byte aligned, execute/read; .data: initialized,
            # 4-byte aligned, read/write
            name, chars = (b".text", 0x60500020) if self.code else (b".data", 0xC0300040)
            out += struct.pack("<8sIIIIIIHHI", name, 0, 0, len(self.data), raw, rel, 0,
                               len(self.relocs), 0, chars)
            out += self.data
            for off, si in self.relocs:
                out += struct.pack("<IIH", off, si, 6)   # IMAGE_REL_I386_DIR32
        out += syms + struct.pack("<I", 4 + len(strtab)) + strtab
        Path(path).write_bytes(out)


def write_table(path: Path, rows: list[tuple[int, str, str]], probes: list[tuple[int, str, str]],
                decorated: dict[str, str], stamp: int) -> None:
    """g_hooks[] (address, ours, name), g_probes[] (call site, callee, ours,
    name), g_hookCount, g_probeCount, g_exeTimeStamp."""
    w = CoffWriter()
    n, m = len(rows), len(probes)
    at_probes = 12 * n
    at_counts = at_probes + 16 * m
    strings_at = at_counts + 12
    strings = b""

    def string(s: str) -> int:
        nonlocal strings
        off = strings_at + len(strings)
        strings += s.encode() + b"\0"
        return off

    data = b""
    refs: list[tuple[int, str | None]] = []    # (offset, symbol name, or None for a string)
    for addr, name, _ in rows:
        refs += [(len(data) + 4, decorated[name]), (len(data) + 8, None)]
        data += struct.pack("<III", addr, 0, string(name))
    for site, callee, probe in probes:
        refs += [(len(data) + 8, decorated[probe]), (len(data) + 12, None)]
        data += struct.pack("<IIII", site, resolve_named(callee), 0, string(probe))
    data += struct.pack("<III", n, m, stamp) + strings
    w.data = data
    sec = w.symbol(".data", section=1, cls=3,
                   aux=struct.pack("<IHHIHB3x", len(data), len(refs), 0, 0, 0, 0))
    w.symbol("_g_hooks", 0, 1)
    w.symbol("_g_probes", at_probes, 1)
    w.symbol("_g_hookCount", at_counts, 1)
    w.symbol("_g_probeCount", at_counts + 4, 1)
    w.symbol("_g_exeTimeStamp", at_counts + 8, 1)
    syms: dict[str, int] = {}
    for off, target in refs:
        if target is None:
            w.relocs.append((off, sec))
        else:
            if target not in syms:
                syms[target] = w.symbol(target)
            w.relocs.append((off, syms[target]))
    w.write(path)


def resolve_named(name: str) -> int:
    a = resolve("_" + name, {}, symbols.addresses())
    if a is None:
        raise HookError(f"no address for {name}")
    return a


def write_absolutes(path: Path, addresses: dict[str, int]) -> None:
    w = CoffWriter()
    for name, addr in sorted(addresses.items()):
        w.symbol(name, addr, -1)    # IMAGE_SYM_ABSOLUTE
    w.write(path)


THUNK = 6   # push imm32; ret


def write_thunks(path: Path, addresses: dict[str, int]) -> None:
    """A thunk named for each, to the original's address: no relocation (the
    address is the executable's, which doesn't move) and no register touched."""
    w = CoffWriter(code=True)
    names = sorted(addresses)
    w.data = b"".join(b"\x68" + struct.pack("<I", addresses[n]) + b"\xC3" for n in names)
    w.symbol(".text", section=1, cls=3, aux=struct.pack("<IHHIHB3x", len(w.data), 0, 0, 0, 0, 0))
    for i, name in enumerate(names):
        w.symbol(name, THUNK * i, 1, typ=0x20)
    w.write(path)


# --- linking --------------------------------------------------------------------

def link(args: Sequence[str | Path]) -> None:
    rel = [os.path.relpath(a, OUT) if isinstance(a, Path) else a for a in args]
    r = subprocess.run(["nice", "-n", "10", str(VC6), "link", "/nologo", "/MACHINE:I386", *rel],
                       cwd=OUT, capture_output=True, text=True)
    out = r.stdout.replace("\r", "").strip()
    if out:
        print(out)
    if r.returncode:
        raise HookError("link failed")


def together() -> list[tuple[set[int], str]]:
    """hooks-together.tsv's groups: the functions that go into
    the table all or none, and why."""
    if not TOGETHER.exists():
        return []
    rows = [line.split("\t") for line in TOGETHER.read_text().splitlines()
            if line.strip() and not line.startswith("#")]
    return [({int(a, 16) for a in c[0].split()}, c[1]) for c in rows]


def check_together(rows: list[tuple[int, str, str]]) -> None:
    listed = {a: name for a, name, _ in rows}
    for group, _ in together():
        if (some := group & listed.keys()) and some != group:
            raise HookError(f"{TABLE.name}: {', '.join(listed[a] for a in sorted(some))} without "
                            f"{', '.join(f'{a:08x}' for a in sorted(group - some))} ({TOGETHER.name})")


def check_compared(rows: list[tuple[int, str, str]], exe: fcompare.Exe) -> None:
    """Every listed function whose address the original's code compares
    something with is in one of the groups: a copy of ours never equals it."""
    listed = {a.to_bytes(4, "little"): name for a, name, _ in rows}
    grouped = {a for group, _ in together() for a in group}
    text = exe.pe.sections[0]
    code = text.get_data()
    base = exe.pe.OPTIONAL_HEADER.ImageBase + text.VirtualAddress
    at = -1
    while m := COMPARES.search(code, at + 1):
        at = m.start()                  # any byte may begin an instruction
        with_ = code[m.end():m.end() + 4]
        if with_ in listed and int.from_bytes(with_, "little") not in grouped:
            raise HookError(f"{TABLE.name}: {listed[with_]}'s address is compared with at {base + at:08x}: "
                            f"it, what compares it and what hands it out need a line in {TOGETHER.name}")


def check(rows: list[tuple[int, str, str]], ours: dict[str, str]) -> None:
    """Every function in src/ is in the table, and every one there is in src/."""
    exe = fcompare.Exe()
    listed = {name for _, name, _ in rows}
    for addr, name, _ in rows:
        if name not in ours:
            raise HookError(f"{TABLE.name}: {name} isn't defined in src/")
        size = exe.sizes.get(addr, 5)
        # the jump is five bytes: a shorter function needs padding after it
        if size < 5 and any(b not in (0x90, 0xCC) for b in exe.read(addr + size, 5 - size)):
            raise HookError(f"{TABLE.name}: {name} is under 5 bytes, with no padding after it for a jump")
    check_together(rows)
    check_compared(rows, exe)
    stray = sorted(set(ours) - listed)
    if stray and game.THIS is game.FIRST:   # elsewhere those are left the original's (apart)
        raise HookError(f"src/ defines functions {TABLE.name} doesn't list: {', '.join(stray)}")


def cmd_build(args: argparse.Namespace) -> None:
    rows = load_table()
    probes = load_probes()
    src_objs = compile_dir(SRC, GAME_FLAGS, OBJ / "src")
    hook_objs = compile_dir(HOOK, OUR_FLAGS, OBJ / "hook")
    load = OBJ / "hook" / "load.obj"
    defined, undefined = defined_and_undefined(src_objs)
    ours = functions(defined)
    check(rows, ours)
    address = {ours[name]: addr for addr, name, _ in rows}
    stamp, imports, named = original_addresses()
    ours_at = dict(address)
    if game.THIS is not game.FIRST:
        # not all of src/ is this game's yet: every call goes by the original
        for sym in ours.values():
            if sym not in ours_at and (at := resolve(sym, imports, named)) is not None:
                ours_at[sym] = at
        ours_hook = functions(defined_and_undefined([o for o in hook_objs if o != load])[0])
        probed = probed_calls(rows, probes, ours, ours_hook, fcompare.Exe())
        src_objs = [apart(o, set(ours_at), OBJ / "apart" / o.name, probed,
                          lambda name: resolve(name, imports, named)) for o in src_objs]
        defined, undefined = defined_and_undefined(src_objs)
    dll_objs = [through_original(o, set(ours_at), OBJ / "bound" / o.name)
                for o in hook_objs if o != load]

    absolutes: dict[str, int] = {}
    missing: list[str] = []
    # hook/ defines a few names src/ needs from a C runtime it isn't linked
    # with (_fltused)
    hook_defined, hook_undefined = defined_and_undefined(dll_objs)
    originals = {ORIGINAL + sym[1:]: a for sym, a in ours_at.items()}
    for name in sorted(undefined - set(hook_defined)):
        a = originals[name] if name in originals else resolve(name, imports, named)
        if a is None:
            missing.append(name)
        else:
            absolutes[name] = a
    if missing and game.THIS is game.FIRST:
        raise HookError("no address for: " + ", ".join(missing))
    # elsewhere what isn't moved yet may use them, linked but never run
    stuck = without_address(src_objs, set(missing))
    bad = [f"{name} ({fcompare.plain(stuck[ours[name]])})" for _, name, _ in rows if ours[name] in stuck]
    if bad:
        raise HookError(f"{TABLE.name} lists {len(bad)} functions that use names without an address: " + ", ".join(bad))
    absolutes.update(dict.fromkeys(missing, 0))
    # hook/ uses the original's names too (probes); its Windows calls are its own
    for name, addr in originals.items():
        if name in hook_undefined:
            absolutes[name] = addr
    for name in sorted(hook_undefined - set(defined)):
        if not name.startswith(("__imp_", ORIGINAL)):
            a = resolve(name, {}, named)
            if a is not None:
                absolutes.setdefault(name, a)
    exe = fcompare.Exe()
    check_probes(probes, exe, named, functions(hook_defined))
    check_vftables({n: a for n, a in absolutes.items() if a}, exe)
    called = called_relative(src_objs + dll_objs)
    write_absolutes(OBJ / "orig.obj", {n: a for n, a in absolutes.items() if n not in called})
    write_thunks(OBJ / "thunks.obj", {n: a for n, a in absolutes.items() if n in called})
    write_table(OBJ / "table.obj", rows, probes, {**ours, **functions(hook_defined)}, stamp)

    link(["/DLL", "/NODEFAULTLIB", "/ENTRY:DllMain", f"/BASE:{BASE:#x}", "/FIXED",
          "/SUBSYSTEM:WINDOWS", "/OUT:e2150hook.dll", *dll_objs, OBJ / "table.obj", OBJ / "orig.obj",
          OBJ / "thunks.obj", *src_objs, *LIBS])
    link(["/NODEFAULTLIB", "/ENTRY:start", "/SUBSYSTEM:WINDOWS", "/OUT:e2150load.exe", load, *LIBS])
    print(f"hook: {len(rows)} functions, {len(probes)} probes, {len(absolutes)} of the original's names bound"
          f" ({len(called & set(absolutes))} called, through thunks);"
          f" {OUT.relative_to(ROOT)}/e2150hook.dll, {OUT.relative_to(ROOT)}/e2150load.exe")


def cmd_objects(args: argparse.Namespace) -> None:
    objs = compile_dir(SRC, GAME_FLAGS, OBJ / "src")
    print(f"hook: {len(objs)} objects in {(OBJ / 'src').relative_to(ROOT)}")
    first: dict[str, Path] = {}
    twice: list[str] = []
    for obj in objs:
        for sym in functions(defined_and_undefined([obj])[0]).values():
            if re.search(r"_[0-9a-f]{8}$", fcompare.plain(sym)) and first.setdefault(sym, obj) != obj:
                twice.append(f"{fcompare.plain(sym)} ({first[sym].stem}, {obj.stem})")
    if twice:
        raise HookError("defined twice, so the DLL won't link: " + ", ".join(twice))


def cmd_check(args: argparse.Namespace) -> None:
    rows = load_table()
    load_probes()
    check_together(rows)                # without objects or the game too
    if not TABLE.exists():
        print(f"hooks: no {TABLE.relative_to(ROOT)}; {len(rows)} of the first game's functions have a pair")
        return
    objs = sorted((OBJ / "src").glob("*.obj"))
    if objs:
        defined, undefined = defined_and_undefined(objs)
        check(rows, functions(defined))
        _, imports, named = original_addresses()
        bound = {n: resolve(n, imports, named) for n in undefined}
        check_vftables({n: a for n, a in bound.items() if a is not None}, fcompare.Exe())
    print(f"hooks: {len(rows)} functions, ok" + ("" if objs else " (the table; no objects to check it against)"))


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("build")
    sub.add_parser("check")
    sub.add_parser("objects")
    args = ap.parse_args()
    try:
        {"build": cmd_build, "check": cmd_check, "objects": cmd_objects}[args.cmd](args)
    except HookError as e:
        raise SystemExit(f"hook: {e}")


if __name__ == "__main__":
    main()
