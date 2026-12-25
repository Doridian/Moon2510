#!/usr/bin/env python3
"""Compare our compiled functions with the original's (make compare).

  tools/fcompare.py OBJ                       every function in OBJ whose name is
                                              in config/symbols.tsv, or a FUN_ name
  tools/fcompare.py OBJ SYMBOL ADDRESS        one function, by its symbol in OBJ
                                              and the original's address
  -v                                          the instructions side by side
  --one-sided                                 for each function that isn't a match,
                                              the strings, constants and addresses
                                              that only one of the two uses

OBJ is an i386 COFF object (what VC6's cl /c writes). Each function is
disassembled from the object and from the original executable (tools/game.py
says which; its size from the map's functions.tsv), and every operand that is
an address is replaced by what it points at: in ours the relocation's symbol,
in the original the name config/symbols.tsv or the map gives the target. Then:

  match      same bytes, every jump inside the function to the same place in
             it, and every address is the same thing, or something
             the original hasn't named yet and nothing here can check (-v
             lists those: names to add to config/symbols.tsv, with the match
             as their evidence); the compiler's anonymous symbols (jump
             tables, statics) pair with the original's unnamed addresses
  reloc      same bytes, but an address isn't the same thing: a name of ours
             that stands for another address (the one in it, or the one
             config/hooks.tsv, config/symbols.tsv or the map give it), or a
             constant of ours (a float, a string, a const table) that isn't
             the bytes the original has there. A difference: never a match
  NN%        the instructions' similarity (difflib), for a near miss

With MOON_GAME=lostsouls the addresses in our names, which are the first
game's, are looked up in config/lostsouls/pairs.tsv (game.here).
"""
from __future__ import annotations

import argparse
import difflib
import os
import re
import struct
import sys
from collections.abc import Callable, Sequence
from dataclasses import dataclass
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game  # noqa: E402
import names  # noqa: E402
import symbols  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
EXE = game.EXE
MAP = game.MAP / "functions.tsv"
SIZES = game.CONFIG / "sizes.tsv"
HOOKS = game.FIRST.config / "hooks.tsv"     # what the first game had of src/, by its addresses
IMAGE = game.THIS.image


# --- COFF objects -------------------------------------------------------------

@dataclass
class Section:
    name: str
    data: bytes
    relocs: dict[int, tuple[int, int]]     # offset: (symbol index, type)
    code: bool


@dataclass
class Symbol:
    name: str
    value: int
    sec: int        # section number from 1; 0 undefined, -1 absolute
    func: bool
    cls: int        # storage class: 2 external, 3 static


class Function(NamedTuple):
    name: str
    sec: int        # section number, from 1
    start: int
    end: int


class Coff:
    def __init__(self, path: str | Path) -> None:
        d = Path(path).read_bytes()
        machine, nsec, _, symoff, nsym, optsz, _ = struct.unpack_from("<HHIIIHH", d, 0)
        if machine != 0x14C:
            raise SystemExit(f"fcompare: {path}: not an i386 COFF object (machine {machine:#x})")
        strtab = symoff + 18 * nsym
        self.sections: list[Section] = []
        for i in range(nsec):
            o = 20 + optsz + 40 * i
            name = d[o:o + 8].rstrip(b"\0").decode("latin-1")
            if name.startswith("/"):
                name = self._str(d, strtab + int(name[1:]))
            size, rawoff, reloff, _, nrel, _, chars = struct.unpack_from("<IIIIHHI", d, o + 16)
            relocs: dict[int, tuple[int, int]] = {}
            for k in range(nrel):
                va, si, typ = struct.unpack_from("<IIH", d, reloff + 10 * k)
                relocs[va] = (si, typ)
            self.sections.append(Section(name=name, data=d[rawoff:rawoff + size] if rawoff else b"\0" * size,
                                         relocs=relocs, code=bool(chars & 0x20)))
        self.symbols: dict[int, Symbol] = {}
        i = 0
        while i < nsym:
            o = symoff + 18 * i
            raw = d[o:o + 8]
            name = self._str(d, strtab + struct.unpack_from("<I", raw, 4)[0]) if raw[:4] == b"\0\0\0\0" \
                else raw.rstrip(b"\0").decode("latin-1")
            value, secno, typ, cls, aux = struct.unpack_from("<IhHBB", d, o + 8)
            self.symbols[i] = Symbol(name=names.names().old_symbol(name), value=value, sec=secno, func=(typ >> 4) == 2, cls=cls)
            i += 1 + aux

    @staticmethod
    def _str(d: bytes, o: int) -> str:
        return d[o:d.index(b"\0", o)].decode("latin-1")

    def functions(self) -> list[Function]:
        """(name, section index, start, end) for each function defined here."""
        out: list[Function] = []
        for sec_i, sec in enumerate(self.sections, 1):
            if not sec.code:
                continue
            # external (2) and static (3) symbols in a code section start
            # functions: VC6 doesn't mark statics as functions in their type
            syms = sorted({(s.value, s.name) for s in self.symbols.values()
                           if s.sec == sec_i and s.cls in (2, 3) and not s.name.startswith((".", "$"))})
            # data in the section (switch jump tables, which VC6 puts after
            # their function's code): where absolute relocations point into it
            # a table is a run of 4-byte absolute relocations to code labels in
            # this section; it starts where the run starts
            sites = sorted(off for off, (si, typ) in sec.relocs.items()
                           if typ == 6 and si in self.symbols and self.symbols[si].sec == sec_i)
            tables = [o for i, o in enumerate(sites)
                      if i + 1 < len(sites) and sites[i + 1] == o + 4 and (i == 0 or sites[i - 1] != o - 4)]
            for k, (v, n) in enumerate(syms):
                end = syms[k + 1][0] if k + 1 < len(syms) else len(sec.data)
                end = min([t for t in tables if v < t < end] + [end])
                out.append(Function(n, sec_i, v, end))
        return out


def plain(name: str) -> str:
    """A COFF symbol as the name config/symbols.tsv uses: _f -> f, @f@8 -> f,
    _f@8 -> f, ?f@Class@@... -> Class::f, ??0Class@@... -> Class::Class."""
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
        # where each name is, the other way round; more than one address for
        # some of the library's
        self.places: dict[str, set[int]] = {}
        for a, n in self.names.items():
            self.places.setdefault(plain(n), set()).add(a)
        # the first game's name and this one's can both stand for one address
        for n, a in symbols.addresses().items():
            self.places.setdefault(plain(n), set()).add(a)
        if HOOKS.exists():
            for line in HOOKS.read_text().splitlines():
                c = line.split("\t")
                if len(c) > 2 and re.fullmatch(r"[0-9a-f]{8}", c[0]):
                    at = game.here(int(c[0], 16))
                    if at is not None:
                        self.places.setdefault(c[1], set()).add(at)
        # the import table's slots, by the name VC6 gives them (__imp__F@N,
        # which plain() makes _imp__F)
        self.pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
        for dll in getattr(self.pe, "DIRECTORY_ENTRY_IMPORT", []):
            for imp in dll.imports:
                if imp.name:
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

    def addresses(self, symbol: str) -> set[int]:
        """Where a COFF symbol of ours is in the original, by its name: the
        address in it (FUN_x, DAT_x, Class::FUN_x, Class_x::vftable), or
        those config/ and the map give the name. Empty: nothing says."""
        m = re.match(r"\?\?_7(\w+_[0-9a-f]{8})@@", symbol)   # a vtable of the compiler's
        sym = plain(symbol)
        m = m or re.fullmatch(r"(?:.*::)?((?:thunk_)?(?:FUN|DAT|LS|LSDAT)_[0-9a-f]{8})", sym) \
            or re.fullmatch(r"(?:.*::)?(\w+_[0-9a-f]{8})::vftable", sym)
        if m is None:
            return self.places.get(sym, set())
        at = game.named(m.group(1))
        return set() if at is None else {at}

    def name(self, addr: int) -> str:
        # Ghidra's default names for what nobody has named yet, so our C can
        # declare `extern int DAT_00767b28;` and still compare equal
        return self.names.get(addr, f"DAT_{addr:08x}")


# --- comparing --------------------------------------------------------------------

def disasm(code: bytes, base: int, addr_name: Callable[[int, int, bool], str | None],
           has_reloc: Callable[[int], bool] = lambda off: False) -> list[tuple[bytes, str]]:
    """[(bytes with addresses masked, text with addresses named)].

    Branches (jumps and calls with a target) inside the function become
    `+offset` from its start on both sides, whatever their encoding's size.
    Other branches, and every 4-byte displacement or immediate, go through
    addr_name(offset_in_function, value, is_branch), which names what the
    operand points at, or returns None if it isn't an address."""
    import capstone
    from capstone import x86
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    end = base + len(code)
    out: list[tuple[bytes, str]] = []
    for ins in md.disasm(code, base):
        b = bytearray(ins.bytes)
        off = ins.address - base
        ops: list[str] = []
        is_branch = ins.group(x86.X86_GRP_BRANCH_RELATIVE)
        for op in ins.operands:
            if op.type == x86.X86_OP_IMM:
                if is_branch:
                    t = op.imm & 0xFFFFFFFF
                    size = ins.imm_size or (ins.size - ins.imm_offset)
                    fo = ins.size - size
                    b[fo:] = b"\0" * size
                    if base <= t < end and not has_reloc(off + fo):
                        # where it goes counts too: its offset from the start
                        b[fo:] = struct.pack("<I", t - base)[:size]
                        ops.append(f"+{t - base:x}")
                    else:
                        nm = addr_name(off + fo, t, True)
                        ops.append(nm if nm and nm.startswith("+") else f"<{nm}>")
                    continue
                v = op.imm & 0xFFFFFFFF
                nm = addr_name(off + ins.imm_offset, v, False) if ins.imm_size == 4 else None
                if nm is not None:
                    b[ins.imm_offset:ins.imm_offset + 4] = b"\0\0\0\0"
                    ops.append(f"<{nm}>")
                else:
                    ops.append(f"{op.imm:#x}")
            elif op.type == x86.X86_OP_MEM:
                m = op.mem
                parts: list[str] = []
                if m.base:
                    parts.append(ins.reg_name(m.base))
                if m.index:
                    parts.append(f"{ins.reg_name(m.index)}*{m.scale}")
                disp = m.disp & 0xFFFFFFFF
                nm = addr_name(off + ins.disp_offset, disp, False) if ins.disp_size == 4 else None
                if nm is not None:
                    b[ins.disp_offset:ins.disp_offset + 4] = b"\0\0\0\0"
                    parts.append(f"<{nm}>")
                elif m.disp or not parts:
                    parts.append(f"{m.disp:#x}")
                seg = f"{ins.reg_name(m.segment)}:" if m.segment else ""
                ops.append(f"{op.size * 8}:{seg}[{'+'.join(parts)}]")
            elif op.type == x86.X86_OP_REG:
                ops.append(ins.reg_name(op.reg))
        text = f"{' '.join(ins.prefix_names) if hasattr(ins, 'prefix_names') else ''}{ins.mnemonic} {', '.join(ops)}".strip()
        out.append((bytes(b), text))
    return out


PADDING = {"90", "cc", "8bff", "8bc0", "8bc9", "8bd2", "8bdb", "8bf6", "8d4900", "8d642400",
           "8da42400000000", "8d9b00000000", "8da4240000000000", "8d4000", "8d7600", "8dbf00000000"}


def anonymous(n: str) -> bool:
    """The compiler's own symbols: jump tables and labels ($L), string literals
    (??_C@), floating-point constants (__real@), static data ($S, $SG)."""
    return bool(re.match(r"^(\$L|\$S|\$SG|::.*\?_C|\?\?_C@|__real@|[0-9a-f]{8}$)", n))


def unnamed(n: str) -> bool:
    # Ghidra's own names, thunk_FUN_x for a function that only jumps to x among them
    return bool(re.match(r"^(thunk_)?(DAT|FUN|LAB|switchD|caseD)_[0-9a-f]+$", n))


def same_data(obj: Coff, exe: Exe, sec_i: int, at: int, addr: int, literal: bool) -> bool:
    """Whether our constant at `at` in a section is what the original has at
    addr: up to the next symbol, without the padding (a string to its end)."""
    sec = obj.sections[sec_i - 1]
    end = min([s.value for s in obj.symbols.values() if s.sec == sec_i and s.value > at] + [len(sec.data)])
    ours = sec.data[at:end]
    used = len(ours.rstrip(b"\0"))
    size = min(len(ours), used + 1 if literal else max(4, (used + 3) & ~3))
    theirs = exe.data(addr, size)
    if len(theirs) != size:
        return False
    k = 0
    while k < size:
        r = sec.relocs.get(at + k)
        if r is None:
            if ours[k] != theirs[k]:
                return False
            k += 1
            continue
        # a pointer in it: checked if its symbol's address is known
        known = exe.addresses(obj.symbols[r[0]].name)
        if known and k + 4 <= size:
            add, = struct.unpack_from("<I", ours, k)
            if struct.unpack_from("<I", theirs, k)[0] not in {a + add & 0xFFFFFFFF for a in known}:
                return False
        k += 4
    return True


def compare(obj: Coff, fn: Function, exe: Exe, addr: int, verbose: bool = False) -> str:
    name, sec_i, start, end = fn
    sec = obj.sections[sec_i - 1]
    ours_code = sec.data[start:end]
    # what each operand is, by its offset: our symbol and what's added to it,
    # and the original's address
    ours_at: dict[int, tuple[Symbol, int]] = {}
    orig_at: dict[int, int] = {}

    def ours_name(off: int, val: int, branch: bool) -> str | None:
        r = sec.relocs.get(start + off)
        if r is None:
            if branch:  # a call to a function in the same section: no relocation
                for s_ in obj.symbols.values():
                    if s_.sec == sec_i and s_.value == start + val and s_.cls in (2, 3):
                        ours_at[off] = (s_, 0)
                        return plain(s_.name)
                return f"{val:08x}"
            return None
        target = obj.symbols[r[0]]
        if branch and target.sec == sec_i and target.value == start:
            return "+0"     # a call to itself, as the original's side shows one
        ours_at[off] = (target, 0 if branch else val)
        sym = plain(target.name)
        # a field of a global known by its address name (DAT_x.field): the
        # address it reaches, named as the original's side names it
        m = re.fullmatch(r"(?:LS)?DAT_[0-9a-f]{8}", sym)
        at = game.named(sym) if m and val and not branch else None
        if at is not None:
            return exe.name(at + val & 0xFFFFFFFF)
        # another game's side shows its own names: ours by the pairs
        known = exe.addresses(target.name) if game.THIS is not game.FIRST else set()
        return exe.name(min(known)) if len(known) == 1 else sym

    size = exe.sizes.get(addr)
    if size is None:
        size = len(ours_code)
        note = " (no size in the map: ours used)"
    else:
        note = ""
    orig_code = exe.read(addr, size)
    # padding after the function's end, where its size takes it in
    end = len(ours_code.rstrip(b"\x90"))
    if not orig_code[end:].strip(b"\x90"):
        ours_code, orig_code = ours_code[:end], orig_code[:end]

    def constant(off: int, val: int) -> bool:
        """Whether a value in the image's range is a constant all the same (a
        kind such as 0x400101): ours has the same 4 bytes there, with no
        relocation, and the original has no function, named thing or data at
        it. Data (after .text) counts as an address, named or not, but for a
        single bit: in the data's range that's 0x800000 alone, which the
        original only ever has as a number (its 49 uses are immediates: masks,
        and half a turn of an angle's 24 bits)."""
        return ((val < exe.code_end or val & (val - 1) == 0) and val not in exe.names
                and not any(start + k in sec.relocs for k in range(off - 3, off + 4))
                and ours_code[off:off + 4] == struct.pack("<I", val))

    def orig_name(off: int, val: int, branch: bool) -> str | None:
        if branch or (IMAGE[0] <= val < IMAGE[1] and not constant(off, val)):
            orig_at[off] = val
            return exe.name(val)
        return None

    a = disasm(ours_code, 0, ours_name, lambda off: start + off in sec.relocs)
    # the compiler's padding to the next function isn't part of this one
    # (nop, int3, and the no-op moves and leas VC6 aligns jump tables with)
    while len(a) > 1 and a[-1][0].hex() in PADDING:
        a.pop()
    b = disasm(orig_code, addr, orig_name)
    same_bytes = [x for x, _ in a] == [x for x, _ in b]
    proposals: dict[str, str] = {}
    conflicts: set[tuple[str, str]] = set()
    if same_bytes:
        for off, (target, add) in ours_at.items():
            if off not in orig_at:
                continue        # the padding's, or a call to itself
            at = orig_at[off]
            x, y = plain(target.name), exe.name(at)
            known = exe.addresses(target.name)
            literal = target.name.startswith(("$SG", "??_C@"))
            if add:     # a field of it, or past it (negative: before it)
                x += f"{add - (1 << 32) if add >> 31 else add:+#x}"
            if at in {a + add & 0xFFFFFFFF for a in known}:
                continue
            if target.sec > 0 and (literal or target.name.startswith("__real@")
                                   or obj.sections[target.sec - 1].name.startswith(".rdata")):
                if not same_data(obj, exe, target.sec, target.value + add, at, literal):
                    conflicts.add((y, x))
                continue
            # the map keeps library names as the linker spells them (_malloc),
            # a method by its address name alone (FUN_x for Class::FUN_x), and
            # each of a chain of thunks by the last's (thunk_FUN_x)
            if x == y or x == plain(y) or x.endswith("::" + y):
                continue
            if known or not unnamed(y):
                if not (anonymous(target.name) and unnamed(y)):
                    conflicts.add((y, x))
            elif not anonymous(target.name) and not anonymous(x):
                proposals[y] = x  # ours names what the original doesn't yet
    ratio = similarity([x for x, _ in a], [x for x, _ in b])
    status = ("match" if not conflicts else "reloc") if same_bytes else f"{ratio * 100:.0f}%"
    print(f"{status:>6}  {addr:08x}  {plain(name)}{note}")
    if verbose and proposals:
        for y, x in sorted(proposals.items()):
            print(f"        name: {y} is {x}")
    if verbose and conflicts:
        for y, x in sorted(conflicts):
            print(f"        differs: the original's {y}, ours {x}")
    if verbose and not same_bytes:
        ta = [t for _, t in a]
        tb = [t for _, t in b]
        for line in difflib.unified_diff(tb, ta, "original", "ours", lineterm="", n=3):
            print("        " + line)
    return status


def similarity(a: Sequence[object], b: Sequence[object], piece: int = 4000) -> float:
    """difflib's ratio; of a long function (ScriptNatives_RegisterAll has 39,892
    instructions, which would take minutes) piece by piece, each beside the
    same part of the other."""
    n = max(len(a), len(b)) // piece + 1
    ratios = [difflib.SequenceMatcher(None, a[len(a) * i // n:len(a) * (i + 1) // n],
                                      b[len(b) * i // n:len(b) * (i + 1) // n], autojunk=False).ratio()
              for i in range(n)]
    return sum(ratios) / n


def described(exe: Exe, addr: int) -> str:
    """An address of the original's: its name, and the string or bytes there."""
    if addr < exe.code_end or addr in exe.names and not unnamed(exe.names[addr]):
        return f"{addr:08x} {exe.name(addr)}"
    data = exe.data(addr, 40)
    text = data.split(b"\0")[0]
    printable = len(text) > 1 and all(32 <= c < 127 for c in text)
    return f"{addr:08x} {exe.name(addr)}, {repr(text.decode()) if printable else data[:8].hex(' ')}"


def one_sided(obj: Coff, fn: Function, exe: Exe, addr: int) -> tuple[list[str], list[str]]:
    """What only one of the two functions uses: (the original's, ours), each
    a function called, a string, a constant or a named address. Neither where
    in the function nor how often counts, so it holds for functions whose
    instructions differ, which compare() can't pair. What it lists may still
    be right: a call that is inline on the other side, an address the
    compiler folded an offset into, a store nothing reads."""
    sec = obj.sections[fn.sec - 1]
    code = sec.data[fn.start:fn.end]
    size = exe.sizes.get(addr) or len(code)
    theirs: set[int] = set()
    numbers: set[int] = set()                   # values of ours with no relocation
    known: list[tuple[str, set[int]]] = []      # what our name is, where it can be there
    data: list[tuple[Symbol, int]] = []         # our strings and constants
    unknown: set[str] = set()

    def original(off: int, val: int, branch: bool) -> str | None:
        if (branch or IMAGE[0] <= val < IMAGE[1]) and not addr <= val < addr + size:
            theirs.add(val)
        return None

    def ours(off: int, val: int, branch: bool) -> str | None:
        r = sec.relocs.get(fn.start + off)
        add = 0 if branch else val
        if r is not None:
            sym = obj.symbols[r[0]]
        elif branch:        # a call to a function in the same section: no relocation
            at = [x for x in obj.symbols.values() if x.sec == fn.sec and x.value == fn.start + val and x.cls in (2, 3)]
            if not at:
                return None
            sym = at[0]
        else:
            numbers.add(val)
            return None
        if sym.sec == fn.sec and fn.start <= sym.value < fn.end or sym.name.startswith("$L"):
            return None     # itself, or its jump tables
        name = plain(sym.name)
        # a constructor of ours by its class's name: Type_x::Type_x
        m = re.fullmatch(r"((?:LS)?(?:Class|Type)_[0-9a-f]{8})::\1", name)
        at = game.named(name) if m else None
        places = {at} if at is not None else exe.addresses(sym.name)
        if places:
            known.append((name + (f"+{add:#x}" if add else ""), {p + add & 0xFFFFFFFF for p in places}))
        elif sym.sec > 0 and obj.sections[sym.sec - 1].name.startswith((".rdata", ".data")):
            data.append((sym, add))
        else:
            unknown.add(name)
        return None

    disasm(exe.read(addr, size), addr, original)
    disasm(code, 0, ours, lambda off: fn.start + off in sec.relocs)
    left = {a for a in theirs if a not in numbers and not any(a in places for _, places in known)}
    only: set[str] = {n for n, places in known if not places & theirs}
    for sym, add in data:
        literal = sym.name.startswith(("$SG", "??_C@"))
        same = {a for a in theirs if same_data(obj, exe, sym.sec, sym.value + add, a, literal)}
        left -= same
        if not same:
            raw = obj.sections[sym.sec - 1].data[sym.value + add:][:40]
            only.add(repr(raw.split(b"\0")[0].decode("latin-1")) if literal else f"{plain(sym.name)}, {raw[:8].hex(' ')}")
    # a name nothing places (an import, the C library's): by the name itself
    for n in unknown:
        same = {a for a in left if n in (exe.name(a), plain(exe.name(a)))
                or n.lstrip("_") == exe.name(a).lstrip("_")}
        left -= same
        if not same:
            only.add(n)
    # a number in the code's range that nothing starts at (a kind such as 0x400101)
    left = {a for a in left if a >= exe.code_end or a in exe.names}
    return [described(exe, a) for a in sorted(left)], sorted(only)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("obj")
    ap.add_argument("symbol", nargs="?")
    ap.add_argument("address", nargs="?")
    ap.add_argument("-v", "--verbose", action="store_true")
    ap.add_argument("--one-sided", action="store_true",
                    help="what only one of the two uses, for each function that isn't a match")
    args = ap.parse_args()
    if not EXE.exists():
        raise SystemExit(f"fcompare: {game.missing()}")
    obj = Coff(args.obj)
    exe = Exe()
    fns = obj.functions()
    results: list[str] = []

    def one(fn: Function, addr: int) -> None:
        results.append(compare(obj, fn, exe, addr, args.verbose))
        if args.one_sided and results[-1] != "match":
            for whose, what in zip(("the original's", "ours"), one_sided(obj, fn, exe, addr)):
                for w in what:
                    print(f"        only {whose}: {w}")

    if args.symbol:
        fn = [f for f in fns if f[0] == args.symbol or plain(f[0]) == args.symbol]
        if not fn:
            raise SystemExit(f"fcompare: no function {args.symbol} in {args.obj}: {[f[0] for f in fns]}")
        one(fn[0], int(args.address, 16))
    else:
        by_name = symbols.addresses("func")
        for fn in fns:
            a = by_name.get(plain(fn[0]))
            m = re.fullmatch(r"(?:\w+::)?(?:FUN|LS)_[0-9a-f]{8}", plain(fn[0]))
            if a is None and m:
                a = game.named(plain(fn[0]))   # an address name: the address is in it
            if a is None:
                print(f"     -            {plain(fn[0])} (" + ("no pair in " + game.NAME if m else
                                                                 "not in config/symbols.tsv") + ")")
                continue
            one(fn, a)
    return 0 if results and all(r == "match" for r in results) else 1


if __name__ == "__main__":
    sys.exit(main())
