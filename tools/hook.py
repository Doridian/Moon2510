#!/usr/bin/env python3
"""The hook DLL and its loader, built with VC6 (docs/HOOK.md).

  hook.py build     src/ compiled with the game's flags, hook/ with ours, the
                    table from config/hooks.tsv, and the original's symbols,
                    linked: build/hook/e2150hook.dll and build/hook/e2150load.exe
  hook.py check     config/hooks.tsv well-formed; with build's objects, also
                    each function in src/ listed and each listed one in src/

Our functions use the original's functions, globals and imports by name.
build binds every name src/'s objects leave undefined to an address: the
executable's import slot for __imp__F (so we call through the game's own
import table), config/symbols.tsv's address for its names, the address in a
FUN_/DAT_-style name for the rest. Those go into build/hook/orig.obj as
absolute symbols. The DLL links no CRT (the game's is ours too) and loads at
a fixed base, since calls to absolute addresses aren't relocated.
"""
import argparse
import os
import re
import struct
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fcompare  # noqa: E402
import symbols  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "src"
HOOK = ROOT / "hook"
OUT = ROOT / "build" / "hook"
OBJ = OUT / "obj"
TABLE = ROOT / "config" / "hooks.tsv"
VC6 = ROOT / "tools" / "vc6.sh"
GAME_FLAGS = ["/O2", "/Oy-"]      # the game's (CLAUDE.md); __cdecl by default
OUR_FLAGS = ["/O1"]
BASE = 0x20000000                 # the DLL's fixed base
LIBS = ["kernel32.lib", "user32.lib"]
STATUS = ("match", "equiv", "fix")


class HookError(Exception):
    pass


# --- config/hooks.tsv -----------------------------------------------------------

def load_table():
    rows, last = [], -1
    for n, line in enumerate(TABLE.read_text().splitlines(), 1):
        if not line.strip() or line.startswith("#"):
            continue
        c = line.split("\t")
        if len(c) < 3 or len(c) > 4:
            raise HookError(f"{TABLE.name}:{n}: want address, name, status[, note]")
        try:
            addr = int(c[0], 16)
        except ValueError:
            raise HookError(f"{TABLE.name}:{n}: bad address {c[0]!r}")
        if addr <= last:
            raise HookError(f"{TABLE.name}:{n}: not sorted")
        if c[2] not in STATUS:
            raise HookError(f"{TABLE.name}:{n}: status is one of {', '.join(STATUS)}")
        if c[2] in ("equiv", "fix") and (len(c) < 4 or not c[3].strip()):
            raise HookError(f"{TABLE.name}:{n}: {c[2]} needs its reason in the note")
        last = addr
        rows.append((addr, c[1], c[2]))
    return rows


# --- compiling ------------------------------------------------------------------

def compile_dir(srcdir, flags, outdir):
    """Each .cpp in srcdir to outdir/NAME.obj, when the object is older than
    it or than any header beside it."""
    outdir.mkdir(parents=True, exist_ok=True)
    headers = max((h.stat().st_mtime for h in srcdir.glob("*.h")), default=0)
    objs = []
    for cpp in sorted(srcdir.glob("*.cpp")):
        obj = outdir / (cpp.stem + ".obj")
        objs.append(obj)
        if obj.exists() and obj.stat().st_mtime > max(cpp.stat().st_mtime, headers):
            continue
        rel = os.path.relpath(obj, srcdir)
        r = subprocess.run(["nice", "-n", "10", str(VC6), "/nologo", "/c", *flags, "/W3",
                            f"/Fo{rel}", cpp.name], cwd=srcdir, capture_output=True, text=True)
        out = "\n".join(l for l in r.stdout.replace("\r", "").splitlines() if l.strip() != cpp.name)
        if out.strip():
            print(out)
        if r.returncode or not obj.exists():
            obj.unlink(missing_ok=True)
            raise HookError(f"{cpp.relative_to(ROOT)} doesn't compile")
    return objs


def defined_and_undefined(objs):
    """{symbol: is code} for the external symbols objs define, and the set of
    those they use without defining."""
    defined, undefined = {}, set()
    for obj in objs:
        coff = fcompare.Coff(obj)
        for s in coff.symbols.values():
            if s["cls"] != 2:
                continue
            if s["sec"] > 0:
                defined[s["name"]] = coff.sections[s["sec"] - 1]["code"]
            elif s["sec"] == 0 and s["value"] == 0:
                undefined.add(s["name"])
    return defined, undefined - set(defined)


def functions(defined):
    """{plain name: symbol} for the functions defined."""
    return {fcompare.plain(sym): sym for sym, code in defined.items() if code}


# --- the original's addresses ---------------------------------------------------

def original_addresses():
    import pefile
    pe = pefile.PE(str(fcompare.EXE), fast_load=True)
    pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
    imports = {imp.name.decode(): imp.address
               for dll in getattr(pe, "DIRECTORY_ENTRY_IMPORT", []) for imp in dll.imports if imp.name}
    named = {s.name: s.address for s in symbols.load()}
    return pe.FILE_HEADER.TimeDateStamp, imports, named


def resolve(name, imports, named):
    """The original's address for an undefined COFF symbol, or None."""
    if name.startswith("__imp_"):
        return imports.get(fcompare.plain(name[6:]))
    plain = fcompare.plain(name)
    if plain in named:
        return named[plain]
    m = re.search(r"_([0-9a-fA-F]{8})$", plain)
    if m:
        a = int(m.group(1), 16)
        if fcompare.IMAGE[0] <= a < fcompare.IMAGE[1]:
            return a
    return None


# --- COFF objects we write ------------------------------------------------------

class CoffWriter:
    """An i386 COFF object with at most one data section."""

    def __init__(self):
        self.symbols = []       # (name, value, section, type, class, aux bytes)
        self.data = b""
        self.relocs = []        # (offset, symbol index)

    def symbol(self, name, value=0, section=0, typ=0, cls=2, aux=b""):
        self.symbols.append((name, value, section, typ, cls, aux))
        return sum(1 + len(s[5]) // 18 for s in self.symbols[:-1])

    def write(self, path):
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
            # .data: initialized, 4-byte aligned, read/write
            out += struct.pack("<8sIIIIIIHHI", b".data", 0, 0, len(self.data), raw, rel, 0,
                               len(self.relocs), 0, 0xC0300040)
            out += self.data
            for off, si in self.relocs:
                out += struct.pack("<IIH", off, si, 6)   # IMAGE_REL_I386_DIR32
        out += syms + struct.pack("<I", 4 + len(strtab)) + strtab
        Path(path).write_bytes(out)


def write_table(path, rows, decorated, stamp):
    """g_hooks[] (address, ours, name), g_hookCount, g_exeTimeStamp."""
    w = CoffWriter()
    n = len(rows)
    strings_at = 12 * n + 8
    strings = b""
    name_offsets = []
    for _, name, _ in rows:
        name_offsets.append(strings_at + len(strings))
        strings += name.encode() + b"\0"
    data = b""
    for (addr, _, _), off in zip(rows, name_offsets):
        data += struct.pack("<III", addr, 0, off)
    data += struct.pack("<II", n, stamp) + strings
    w.data = data
    sec = w.symbol(".data", section=1, cls=3,
                   aux=struct.pack("<IHHIHB3x", len(data), 2 * n, 0, 0, 0, 0))
    w.symbol("_g_hooks", 0, 1)
    w.symbol("_g_hookCount", 12 * n, 1)
    w.symbol("_g_exeTimeStamp", 12 * n + 4, 1)
    for i, (_, name, _) in enumerate(rows):
        si = w.symbol(decorated[name])
        w.relocs.append((12 * i + 4, si))
        w.relocs.append((12 * i + 8, sec))
    w.write(path)


def write_absolutes(path, addresses):
    w = CoffWriter()
    for name, addr in sorted(addresses.items()):
        w.symbol(name, addr, -1)    # IMAGE_SYM_ABSOLUTE
    w.write(path)


# --- linking --------------------------------------------------------------------

def link(args):
    rel = [os.path.relpath(a, OUT) if isinstance(a, Path) else a for a in args]
    r = subprocess.run(["nice", "-n", "10", str(VC6), "link", "/nologo", "/MACHINE:I386", *rel],
                       cwd=OUT, capture_output=True, text=True)
    out = r.stdout.replace("\r", "").strip()
    if out:
        print(out)
    if r.returncode:
        raise HookError("link failed")


def check(rows, ours):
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
    stray = sorted(set(ours) - listed)
    if stray:
        raise HookError(f"src/ defines functions {TABLE.name} doesn't list: {', '.join(stray)}")


def cmd_build(args):
    rows = load_table()
    src_objs = compile_dir(SRC, GAME_FLAGS, OBJ / "src")
    hook_objs = compile_dir(HOOK, OUR_FLAGS, OBJ / "hook")
    defined, undefined = defined_and_undefined(src_objs)
    ours = functions(defined)
    check(rows, ours)

    stamp, imports, named = original_addresses()
    absolutes, missing = {}, []
    for name in sorted(undefined):
        a = resolve(name, imports, named)
        if a is None:
            missing.append(name)
        else:
            absolutes[name] = a
    if missing:
        raise HookError("no address for: " + ", ".join(missing))
    write_absolutes(OBJ / "orig.obj", absolutes)
    write_table(OBJ / "table.obj", rows, ours, stamp)

    hook = OBJ / "hook" / "hook.obj"
    load = OBJ / "hook" / "load.obj"
    link(["/DLL", "/NODEFAULTLIB", "/ENTRY:DllMain", f"/BASE:{BASE:#x}", "/FIXED",
          "/SUBSYSTEM:WINDOWS", "/OUT:e2150hook.dll", hook, OBJ / "table.obj", OBJ / "orig.obj",
          *src_objs, *LIBS])
    link(["/NODEFAULTLIB", "/ENTRY:start", "/SUBSYSTEM:WINDOWS", "/OUT:e2150load.exe", load, *LIBS])
    print(f"hook: {len(rows)} functions, {len(absolutes)} of the original's names bound;"
          f" build/hook/e2150hook.dll, build/hook/e2150load.exe")


def cmd_check(args):
    rows = load_table()
    objs = sorted((OBJ / "src").glob("*.obj"))
    if objs:
        defined, _ = defined_and_undefined(objs)
        check(rows, functions(defined))
    print(f"hooks: {len(rows)} functions, ok" + ("" if objs else " (the table; no objects to check it against)"))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("build")
    sub.add_parser("check")
    args = ap.parse_args()
    try:
        {"build": cmd_build, "check": cmd_check}[args.cmd](args)
    except HookError as e:
        raise SystemExit(f"hook: {e}")


if __name__ == "__main__":
    main()
