#!/usr/bin/env python3
"""The player's executable, for the tools that look into it, and one of its
functions to read: what the original does settles a question about ours
(docs/ANALYSIS.md, "Reading a function").

  exe.py FUNCTION...    its instructions, each address with the name of what is
                        there: by an address (0x46f700), an address name
                        (FUN_0046f700), or a name (config/)

Where a function ends is the map's (build/lostsouls/map/functions.tsv, make map),
or config/sizes.tsv's where the map cuts it. What it prints is the game's code:
to be read, and never to be put into the repository (CLAUDE.md).
"""
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import game  # noqa: E402
import names  # noqa: E402
import symbols  # noqa: E402

EXE = game.EXE
MAP = game.MAP / "functions.tsv"
SIZES = game.CONFIG / "sizes.tsv"
LIBRARIES = ("crt", "zlib")    # regions whose names Ghidra's Function ID gives (config/regions.tsv)


def plain(name: str) -> str:
    """A decorated name of Microsoft's, as the map has the library's, as config/symbols.tsv
    would write it: _f -> f, @f@8 -> f, _f@8 -> f, ?f@Class@@... -> Class::f,
    ??0Class@@... -> Class::Class."""
    if name.startswith("??0") or name.startswith("??1"):
        cls = name[3:].split("@", 1)[0]
        return f"{cls}::{'~' if name[2] == '1' else ''}{cls}"
    if name.startswith("?"):
        parts = name[1:].split("@@", 1)[0].split("@")
        return "::".join(reversed(parts[1:])) + "::" + parts[0] if len(parts) > 1 else parts[0]
    n = name[1:] if name[:1] in "_@" else name
    return re.sub(r"@\d+$", "", n)


# --- the original ---------------------------------------------------------------

class Exe:
    def __init__(self) -> None:
        import pefile
        self.pe = pefile.PE(str(EXE), fast_load=True)
        text = self.pe.sections[0]
        self.code_end = self.pe.OPTIONAL_HEADER.ImageBase + text.VirtualAddress + text.Misc_VirtualSize
        self.sizes: dict[int, int] = {}
        self.names: dict[int, str] = {}
        if MAP.exists():
            for line in MAP.read_text().splitlines()[1:]:
                c = line.split("\t")
                a = int(c[0], 16)
                self.sizes[a] = int(c[1])
                self.names[a] = c[3]
            # a tail elsewhere, shared with others, is in the map's size
            starts = sorted(self.sizes)
            for a, following in zip(starts, starts[1:]):
                self.sizes[a] = min(self.sizes[a], following - a)
            # what the analysis cuts short or into pieces: the pieces are no
            # functions
            if SIZES.exists():
                whole = {int(c[0], 16): int(c[1]) for c in
                         (line.split("\t") for line in SIZES.read_text().splitlines() if line[:1] != "#")}
                for a, size in whole.items():
                    for piece in [s for s in starts if a < s < a + size]:
                        self.sizes.pop(piece, None)
                    self.sizes[a] = size
        self.names.update({a: n for n, a in symbols.addresses().items()})
        # the import table's slots, by name
        self.imports: dict[str, int] = {}
        self.pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
        for dll in getattr(self.pe, "DIRECTORY_ENTRY_IMPORT", []):
            for imp in dll.imports:
                if imp.name:
                    self.imports[imp.name.decode()] = imp.address
                    self.names[imp.address] = "_imp__" + imp.name.decode()

    def read(self, addr: int, size: int) -> bytes:
        return self.pe.get_data(addr - self.pe.OPTIONAL_HEADER.ImageBase, size)

    def data(self, addr: int, size: int) -> bytes:
        """As loaded: zeros where the file has nothing (uninitialised data)."""
        rva = addr - self.pe.OPTIONAL_HEADER.ImageBase
        for s in self.pe.sections:
            o = rva - s.VirtualAddress
            if 0 <= o < max(s.Misc_VirtualSize or 0, s.SizeOfRawData or 0):
                return s.get_data()[o:o + size].ljust(size, b"\0")
        return b""

    def name(self, addr: int) -> str:
        return self.names.get(addr, f"DAT_{addr:08x}")


# --- names ------------------------------------------------------------------------

def library_names() -> dict[str, int]:
    """The C runtime's and zlib's functions by name (malloc, memcpy, ...), as
    Ghidra's Function ID named them in the map: config/symbols.tsv leaves those out."""
    if not MAP.exists():
        raise SystemExit(f"{MAP.relative_to(game.ROOT)} is missing: make map")
    found: dict[str, int] = {}
    for line in MAP.read_text().splitlines()[1:]:
        c = line.split("\t")
        if len(c) > 4 and c[2] in LIBRARIES and c[4] == "fid":
            found.setdefault(plain(c[3]), int(c[0], 16))
    return found


def addresses() -> dict[str, int]:
    """Where the original has what has a name: the libraries' and config/'s."""
    return library_names() | symbols.addresses()


def resolve(name: str, named: dict[str, int]) -> int | None:
    """Where the original has a plain name of src/'s, or None: by its name, or by
    the address in it (FUN_x, DAT_x; one in several of a class's slots has the slot
    after it; Class_x::vftable is the class's vtable itself)."""
    if name in named:
        return named[name]
    at = game.named(name)
    return at if at is not None and game.IMAGE[0] <= at < game.IMAGE[1] else None


# --- reading ----------------------------------------------------------------------

def shown(exe: Exe, start: int, size: int) -> list[str]:
    """A function's instructions, a line each: where, and what, with names for the
    addresses in it. A jump within it goes to the address it says."""
    import capstone
    from capstone import x86
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True

    def called(at: int) -> str:
        name = exe.names.get(at)
        if name is None:
            return f"{at:08x}"
        ours = names.shown(name)
        return f"{at:08x} {ours}" + (f" ({name})" if ours != name else "")

    out: list[str] = []
    for ins in md.disasm(exe.read(start, size), start):
        said: list[str] = []
        for op in ins.operands:
            value = op.imm if op.type == x86.X86_OP_IMM else op.mem.disp if op.type == x86.X86_OP_MEM else 0
            value &= 0xFFFFFFFF
            if game.IMAGE[0] <= value < game.IMAGE[1] and not start <= value < start + size:
                said.append(called(value))
        out.append(f"{ins.address:08x}  {ins.mnemonic} {ins.op_str}".rstrip() + (f"    ; {', '.join(said)}" if said else ""))
    return out


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("function", nargs="+")
    args = ap.parse_args()
    if not EXE.exists():
        raise SystemExit(f"exe: {game.missing()}")
    exe, named = Exe(), addresses()
    bad = 0
    for what in args.function:
        number = re.fullmatch(r"(?:0x)?([0-9a-fA-F]{6,8})", what)
        at = int(number[1], 16) if number else resolve(names.old(what), named)
        size = exe.sizes.get(at, 0) if at is not None else 0
        if at is None or not size:
            print(f"exe: {what}: no function that the map knows")
            bad = 1
            continue
        name = exe.name(at)
        print(f"{at:08x}  {names.shown(name)} ({name}), {size} bytes")
        print("\n".join(shown(exe, at, size)))
    return bad


if __name__ == "__main__":
    try:
        sys.exit(main())
    except BrokenPipeError:
        sys.exit(1)
