#!/usr/bin/env python3
"""Compare the constants of our functions that don't match with the original's,
without running either (make consts-check).

  tools/constcheck.py                 every row of hooks.tsv that compares as no match
  tools/constcheck.py NAME|ADDRESS..  these functions only
  --out                               ours that are no match and in no row, instead
  --all                               what's weak, too: numbers without a place, and what another function explains
  --plant N                           test the tool: N errors planted in each of ours that has nothing listed (a
                                      constant, an offset or a mask changed), and how many are then listed
  -j N                                processes (8)

The same source has the same fields, masks, bounds and numbers, however it was
compiled. One that only the original has is a test or a store that ours lacks:
equivcheck sees it only where a run gets there with a value that shows it, and
where the original's own runs didn't, it says "agrees". The kinds:

  field   an object's dword (by its offset) that's read or written
  bits    bits of a field, a global or something else that are tested, set or
          cleared, by the dword they're in: `test byte [x + 4dh], 10h` and
          `mov eax, [x + 4ch]; shr eax, 8; and al, 10h` are the same
  tested  bits of a known place that one side looks at and the other only sets
          or clears (a mask that lost one of its bits)
  told    a field or a global compared with a number
  global  a variable that's used
  float   a floating-point constant, by its value
  number  a number compared, passed or stored

`missing` is what only the original has, `extra` what only ours has, `count`
bits or a comparison of a known place that the original has more often. What
the compiler may do by itself is set aside, by these rules:

  inline  a function that one side calls and the other doesn't (or calls less
          often) has it, or what that calls so
  near    x < 5 is x <= 4; a number negated, inverted, halved or doubled
  moved   an offset from a pointer that the other side moves (lea, add) first
  joined  bits that the other side tests or sets together with others (`--all`
          lists a mask that the other side has only in parts)
  switch  a number among the cases of the other side's jump tables

It's a list to read, not a verdict, and nothing said isn't one either: a test
dropped whose constant is used elsewhere in the function isn't seen, nor are
numbers that are only passed or stored (`--all` has those without a match). What was
read and is right goes into config/constcheck.tsv: address, item, why.
"""
from __future__ import annotations

import argparse
import concurrent.futures as cf
import contextlib
import functools
import io
import os
import random
import re
import struct
import sys
from collections import Counter
from collections.abc import Callable
from dataclasses import dataclass, field, replace
from pathlib import Path

import capstone
from capstone import x86

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fcompare  # noqa: E402
import game  # noqa: E402
import heavy  # noqa: E402
import names  # noqa: E402
import tellcheck  # noqa: E402

KNOWN = game.CONFIG / "constcheck.tsv"
WAYS = ("missing", "extra", "count")
WEAK = ("number",)
M32 = 0xFFFFFFFF
SMALL = 0x14                    # the fields before it are everybody's: tables, counts, arrays
WIDE = {8: 0xFF, 16: 0xFFFF, 32: M32}
SIGN = ("js", "jns", "sets", "setns")

# (what an operand's four bytes at an offset name: None for a mere number, "" for a label; is_branch)
Names = Callable[[int, int, bool], "str | None"]
# (the bytes of the constant there, if it's one; how many)
Constant = Callable[[int, int, int], "bytes | None"]


@dataclass(frozen=True)
class Value:
    place: str = ""             # the dword it was loaded from: `+4c`, an address; "" if that's not known
    shift: int = 0              # how far up in the dword its lowest bit was
    wide: int = 32              # how many bits it can have
    plus: int = 0               # what a pointer was moved by
    less: int = 0               # what was taken away from it, a switch's case at a time
    to: int = 0                 # the variable it points into (with plus)
    added: int = 0              # as much of plus as may be a loop's steps
    n: int | None = None        # what it is, if that's a number


NOTHING = Value()


@dataclass
class Side:
    """What one side's code has."""
    items: Counter[str] = field(default_factory=Counter)
    bits: dict[str, int] = field(default_factory=dict)      # by place: every bit that's told apart from others there
    kept: dict[str, int] = field(default_factory=dict)      # and those of them that are looked at, not only set or cleared
    numbers: set[int] = field(default_factory=set)          # every one in it, offsets and masks too
    moves: set[int] = field(default_factory=set)            # those a pointer may be moved by
    tables: list[tuple[int, int]] = field(default_factory=list)
    parts: set[tuple[str, int]] = field(default_factory=set)       # bytes and words loaded or stored by themselves
    calls: Counter[str] = field(default_factory=Counter)
    told: dict[str, set[int]] = field(default_factory=dict)     # by place: what it's compared with
    arrays: set[int] = field(default_factory=set)               # the variables used with an index

    def bit(self, place: str, mask: int, looked_at: bool = True) -> None:
        self.bits[place] = self.bits.get(place, 0) | mask
        if looked_at:
            self.kept[place] = self.kept.get(place, 0) | mask


def full(ins: capstone.CsInsn, reg: int) -> tuple[str, int]:
    """(the dword register a register is in, how far up)"""
    name = ins.reg_name(reg)
    return tellcheck.LOW.get(name, name), 8 if name in ("ah", "bh", "ch", "dh") else 0


def read(code: bytes, base: int, names: Names, constant: Constant) -> Side:
    """The code's instructions followed in order, each value from where it was
    loaded through registers and the frame."""
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    out = Side()
    regs: dict[str, Value] = {}
    frame: dict[int, Value] = {}
    flags: tuple[Value, int | None, int] = NOTHING, None, 32        # what was compared, with what, how wide
    code_list = list(md.disasm(code, base))
    arriving: dict[int, tuple[dict[str, Value], dict[int, Value]]] = {}     # the registers and the frame where jumps go
    ended = False                                   # the instruction before was a jmp or a ret

    def memory(ins: capstone.CsInsn, op: x86.X86Op) -> tuple[Value, int | None]:
        """(the value there, its offset in the frame if it's there)"""
        m = op.mem
        wide = min(op.size, 4) * 8
        name = names(ins.address - base + ins.disp_offset, m.disp & M32, False) if ins.disp_size == 4 else None
        if name is not None:
            if not re.fullmatch("[0-9a-f]{8}", name):
                return Value(name and name, 0, wide), None
            at = int(name, 16)
            if m.base or m.index:
                out.arrays.add(at)
            return Value(f"{at & ~3:08x}", 8 * (at & 3), wide), None
        by = ins.reg_name(m.base) if m.base else ""
        if by in ("ebp", "esp"):
            return Value(wide=wide), m.disp if by == "ebp" and not m.index else None
        if not by and not m.index:
            return Value(wide=wide), None       # fs:[0]
        base_value = regs.get(by, NOTHING)
        at = m.disp + base_value.plus
        if base_value.to:
            at += base_value.to
            out.arrays.add(at)
            return Value(f"{at & ~3:08x}", 8 * (at & 3), wide), None
        if at < 4:
            return Value("?", 0, wide), None        # (anything's start)
        return (Value(f"+{at & ~3:x}", 8 * (at & 3), wide) if at >= 0 else Value(wide=wide)), None

    def value(ins: capstone.CsInsn, op: x86.X86Op) -> Value:
        if op.type == x86.X86_OP_REG:
            reg, up = full(ins, op.reg)
            v = regs.get(reg, NOTHING)
            return replace(v, shift=v.shift + up, wide=min(max(v.wide - up, 0), op.size * 8)) if op.size < 4 else v
        if op.type == x86.X86_OP_MEM:
            v, at = memory(ins, op)
            return frame.get(at, v) if at is not None else v
        return NOTHING

    def touch(v: Value, mask: int, how: str, looked_at: bool = True) -> None:
        """Bits of a value told apart from its others (as wide as it is: all of it)."""
        mask &= WIDE.get(v.wide, (1 << v.wide) - 1)
        here = mask << v.shift & M32
        if v.place == "fpu" or v.place == "+4" and here == 1:   # (whether an object let go of is to be deleted)
            return
        out.numbers.add(mask)
        if not here or mask == WIDE.get(v.wide) or mask in (0xFF, 0xFFFF) and how == "bits":
            return
        place = v.place or "?"
        # one bit of anything; a remainder, a division, what's left to copy
        if place == "?" and (mask.bit_count() < 2 or not (mask & 0x7FFFFFFF) + 1 & mask & 0x7FFFFFFF
                             or not (~mask & M32) + 1 & ~mask or not (~mask & 0xFFFF) + 1 & ~mask & 0xFFFF):
            how = "weak"
        out.bit(place, here, looked_at)
        out.items[f"{how}:{place}&{here:x}"] += 1

    def immediate(ins: capstone.CsInsn, op: x86.X86Op) -> int | None:
        """A number in the instruction, or in a register or the frame for it."""
        if op.type == x86.X86_OP_IMM:
            return op.imm
        n = value(ins, op).n
        return None if n is None else signed(n, op.size)

    def number(ins: capstone.CsInsn, op: x86.X86Op, how: str) -> None:
        if ins.imm_size == 4 and names(ins.address - base + ins.imm_offset, op.imm & M32, False) is not None:
            return
        out.items[f"number:{signed(op.imm, op.size) & M32:x}"] += how != "loaded"

    for k, ins in enumerate(code_list):
        name: str = ins.mnemonic
        ops = ins.operands
        off = ins.address - base
        if ended and off in arriving:               # only jumps get here: not what the code before it had
            regs = {r: v for r, v in regs.items() if arriving[off][0].get(r) == v}
            frame = {k: v for k, v in frame.items() if arriving[off][1].get(k) == v}
        ended = name == "jmp" or name.startswith("ret")
        if name.startswith("j") and ops[0].type == x86.X86_OP_IMM and ops[0].imm - base > off:
            to_ = ops[0].imm - base
            was = arriving.get(to_, (regs, frame))
            arriving[to_] = ({r: v for r, v in was[0].items() if regs.get(r) == v},
                             {k: v for k, v in was[1].items() if frame.get(k) == v})
        if ins.group(x86.X86_GRP_BRANCH_RELATIVE) or name in ("call", "jmp"):
            pass
        else:
            for op in ops:
                if op.type == x86.X86_OP_IMM:
                    address = names(off + ins.imm_offset, op.imm & M32, False) if ins.imm_size == 4 else None
                    if address is None:
                        out.numbers.add(signed(op.imm, op.size) & M32)
                        if name in ("add", "sub"):
                            out.moves |= {op.imm, -op.imm}
                    elif address and name != "cmp":             # (an array's end)
                        out.items[f"global:{address}"] += 1
                elif op.type == x86.X86_OP_MEM:
                    v, _ = memory(ins, op)
                    if v.place and op.size < 4:
                        out.parts.add((v.place, WIDE[op.size * 8] << v.shift & M32))
                    by = ins.reg_name(op.mem.base) if op.mem.base else ""
                    fixed = names(off + ins.disp_offset, op.mem.disp & M32, False) if ins.disp_size == 4 else None
                    if name == "lea":
                        if by not in ("ebp", "esp") and fixed is None:
                            out.moves.add(op.mem.disp)
                            out.numbers.add(op.mem.disp & M32)
                    elif fixed:
                        data = constant(off + ins.disp_offset, op.mem.disp, op.size) if not op.mem.base and not op.mem.index else None
                        if data is not None and op.size == 4 and name[0] != "f":
                            out.numbers.add(int.from_bytes(data, "little"))
                        elif data is not None and len(data) == op.size and op.size in (4, 8):
                            f, = struct.unpack("<f" if op.size == 4 else "<d", data)
                            out.items[f"float:{f:.7g}"] += 1
                        else:
                            out.items[f"global:{fixed}"] += 1
                    elif v.place.startswith("+") and int(v.place[1:], 16) >= SMALL & ~3:
                        start = int(v.place[1:], 16) - regs.get(by, NOTHING).added & M32
                        for at_ in range(start & ~3, start + max(1, op.size - 3), 4) if SMALL <= start < 0x100000 else ():
                            out.items[f"field:+{at_:x}"] += 1
        if name in ("cmp", "test"):
            a, b = value(ins, ops[0]), value(ins, ops[1])
            n = immediate(ins, ops[1])
            if n is None and name == "test" and ops[0].type == x86.X86_OP_REG and value(ins, ops[0]).n is not None and ops[0].reg != ops[1].reg:
                n, a, b = immediate(ins, ops[0]), b, a
            wide = ops[0].size * 8
            if name == "test" and n is not None:
                touch(a, n, "bits")
                flags = NOTHING, None, wide
            elif name == "test" and ops[0].reg == ops[1].reg:
                flags = a, 0, wide
            elif name == "cmp" and n is not None:
                if ops[1].type == x86.X86_OP_IMM:
                    number(ins, ops[1], "compared")
                flags = a, signed(n, ops[0].size), wide
                if ops[1].type == x86.X86_OP_IMM and ins.imm_size == 4 and names(off + ins.imm_offset, n & M32, False) is not None:
                    flags = NOTHING, None, wide
            else:
                flags = NOTHING, None, wide
            v, n, _ = flags
            if n is not None and n + v.less > 1:
                jump = code_list[k + 1] if k + 1 < len(code_list) else None
                past = jump is not None and jump.mnemonic.endswith(("le", "g", "be", "a"))
                equal = jump is not None and jump.mnemonic in ("je", "jne", "sete", "setne")
                if any(j.mnemonic == "jmp" and j.operands[0].type == x86.X86_OP_MEM for j in code_list[k + 1:k + 6]):
                    out.tables.append((v.less, v.less + n + past))
                    continue
                v = v if v.place else replace(v, place="?")
                out.told.setdefault(v.place, set()).add(n + v.less << v.shift)
                out.items[f"told:{v.place}{'=' if equal else '<'}{n + v.less + past << v.shift:x}"] += 1
            continue
        if name in SIGN and flags[0].place and flags[1] == 0:
            out.bit(flags[0].place, 1 << min(flags[2], flags[0].wide) - 1 + flags[0].shift & M32)
        if name.startswith("j") and name != "jmp" or name.startswith("set"):
            continue
        if name in ("mov", "movzx", "movsx"):
            v = value(ins, ops[1]) if ops[1].type != x86.X86_OP_IMM else Value(n=ops[1].imm) \
                if ins.imm_size != 4 or names(off + ins.imm_offset, ops[1].imm & M32, False) is None else NOTHING
            if ops[1].type == x86.X86_OP_IMM:
                number(ins, ops[1], "stored" if ops[0].type == x86.X86_OP_MEM else "loaded")
            if ops[0].type == x86.X86_OP_REG:
                reg, up = full(ins, ops[0].reg)
                regs[reg] = NOTHING if up else v
            else:
                _, at = memory(ins, ops[0])
                if at is not None:
                    frame[at] = v
        elif name in ("and", "or", "xor") and (by_ := immediate(ins, ops[1])) is not None \
                and not (name == "xor" and ops[0].type == ops[1].type and ops[0].reg == ops[1].reg):
            v = value(ins, ops[0])
            n = by_ & WIDE[ops[0].size * 8]
            if name == "and":
                gone = ~n & WIDE[ops[0].size * 8]
                if gone.bit_count() < n.bit_count() and n.bit_count() > 4 * ops[0].size:
                    touch(replace(v, wide=ops[0].size * 8), gone, "bits", False)
                else:
                    touch(v, n, "bits")
                    if n & n + 1 == 0:
                        v = replace(v, wide=min(v.wide, n.bit_length()))
            else:
                touch(replace(v, wide=ops[0].size * 8), n, "bits", False)
            if ops[0].type == x86.X86_OP_REG:
                reg, up = full(ins, ops[0].reg)
                if ops[0].size == 4:
                    regs[reg] = v
            flags = NOTHING, None, 32
        elif name in ("shr", "sar", "shl") and ops[0].type == x86.X86_OP_REG:
            reg, _ = full(ins, ops[0].reg)
            v = regs.get(reg, NOTHING)
            by = ops[1].imm if len(ops) > 1 and ops[1].type == x86.X86_OP_IMM else 1 if len(ops) < 2 else None
            if by is None or ops[0].size < 4 or not v.place:
                regs[reg] = NOTHING
            elif name == "shl":
                regs[reg] = replace(v, shift=v.shift - by, wide=min(32, v.wide + by)) if v.shift >= by else NOTHING
            else:
                if v.wide > by:
                    out.bit(v.place, ((1 << v.wide) - (1 << by)) << v.shift & M32)
                    out.bit(v.place, ((1 << by) - 1) << v.shift & M32)
                regs[reg] = replace(v, shift=v.shift + by, wide=max(0, v.wide - by), less=0, plus=0)
            flags = regs[reg], 0, 32
        elif name == "call":
            op = ops[0]
            if op.type == x86.X86_OP_IMM:
                to = names(off + 1, op.imm & M32, True)
                if to:
                    out.calls[to] += 1
            elif op.type == x86.X86_OP_MEM and not op.mem.base:
                to = names(off + ins.disp_offset, op.mem.disp & M32, False)
                if to:
                    out.calls[to] += 1
            for reg in ("eax", "ecx", "edx"):
                regs.pop(reg, None)
            flags = NOTHING, None, 32
        elif name == "jmp" or name.startswith("ret"):
            if name == "jmp" and ops[0].type == x86.X86_OP_IMM:
                to = names(off + ins.imm_offset, ops[0].imm & M32, True)
                if to:
                    out.calls[to] += 1
            for reg in ("eax", "ecx", "edx"):
                regs.pop(reg, None)
            flags = NOTHING, None, 32
        elif name == "push":
            if ops[0].type == x86.X86_OP_IMM:
                number(ins, ops[0], "passed")
        elif name in ("lea", "add", "sub", "inc", "dec") and ops[0].type == x86.X86_OP_REG:
            reg, _ = full(ins, ops[0].reg)
            if name == "lea":
                m = ops[1].mem
                v = regs.get(ins.reg_name(m.base), NOTHING) if m.base else NOTHING
                fixed = names(off + ins.disp_offset, m.disp & M32, False) if ins.disp_size == 4 else None
                if fixed:
                    out.items[f"global:{fixed}"] += 1
                    out.arrays.add(int(fixed, 16) if fixed[0] != "?" else 0)
                regs[reg] = Value(to=int(fixed, 16)) if fixed and fixed[0] != "?" else Value(to=v.to, plus=v.plus + m.disp, added=v.added) if not m.index and m.base and fixed is None \
                    and ins.reg_name(m.base) not in ("ebp", "esp") else NOTHING
            elif name in ("sub", "dec") and (len(ops) < 2 or ops[1].type == x86.X86_OP_IMM):
                v = regs.get(reg, NOTHING)
                less = v.less + (1 if len(ops) < 2 else signed(ops[1].imm, 4))
                regs[reg] = replace(v, less=less)
                if v.place and 1 < less < 0x10000:
                    out.told.setdefault(v.place, set()).add(less << v.shift)
                    if k + 1 < len(code_list) and code_list[k + 1].mnemonic in ("je", "jne"):
                        out.items[f"told:{v.place}={less << v.shift:x}"] += 1
                        out.numbers.add(less)
            elif name in ("add", "sub") and ops[1].type == x86.X86_OP_IMM:
                v = regs.get(reg, NOTHING)
                by_ = signed(ops[1].imm, 4) * (1 if name == "add" else -1)
                fixed = names(off + ins.imm_offset, ops[1].imm & M32, False) if ins.imm_size == 4 else None
                regs[reg] = Value(to=int(fixed, 16)) if fixed and fixed[0] != "?" else Value(to=v.to, plus=v.plus + by_, added=v.added + by_)
            else:
                regs[reg] = NOTHING
            flags = NOTHING, None, 32
        elif name == "imul":
            if len(ops) == 3 and ops[2].type == x86.X86_OP_IMM:
                number(ins, ops[2], "loaded")
            if ops and ops[0].type == x86.X86_OP_REG:
                regs.pop(full(ins, ops[0].reg)[0], None)
        elif name in ("fnstsw", "fstsw"):
            regs["eax"] = Value("fpu", 0, 16)
        elif name == "xor" and ops[0].type == ops[1].type == x86.X86_OP_REG and ops[0].reg == ops[1].reg:
            regs[full(ins, ops[0].reg)[0]] = Value(n=0)
        elif not name.startswith(("f", "wait", "nop")):
            if ops and ops[0].type == x86.X86_OP_REG:
                regs.pop(full(ins, ops[0].reg)[0], None)
            elif ops and ops[0].type == x86.X86_OP_MEM:
                _, at = memory(ins, ops[0])
                if at is not None:
                    frame.pop(at, None)
    return out


def signed(n: int, size: int) -> int:
    n &= (1 << 8 * size) - 1
    return n - (1 << 8 * size) if n >> 8 * size - 1 else n


# --- both sides, by the original's addresses --------------------------------------

@functools.lru_cache(maxsize=1)
def rdata() -> tuple[int, int]:
    exe = fcompare.Exe()
    s = next(s for s in exe.pe.sections if bytes(getattr(s, "Name")).startswith(b".rdata"))
    at = exe.pe.OPTIONAL_HEADER.ImageBase + s.VirtualAddress
    return at, at + s.Misc_VirtualSize


@functools.lru_cache(maxsize=1)
def original() -> fcompare.Exe:
    return fcompare.Exe()


def names_there(addr: int) -> tuple[Names, Constant]:
    """What the numbers in a function of the original's are."""
    exe = original()
    size = tellcheck.whole_size(addr)

    def names(off: int, val: int, branch: bool) -> str | None:
        if addr <= val < addr + size:
            return "" if not branch else None
        if branch:
            return f"{val:08x}"
        if not fcompare.IMAGE[0] <= val < fcompare.IMAGE[1] or not val & 0xFFFF:
            return None             # (0x400000, 0x800000: masks and flags)
        # (what isn't a function's start is a switch's table or a handler's code)
        return f"{val:08x}" if val >= exe.code_end or val in exe.sizes else ""

    def constant(off: int, val: int, n: int) -> bytes | None:
        return exe.data(val & M32, n) if rdata()[0] <= val & M32 < rdata()[1] else None
    return names, constant


@functools.lru_cache(maxsize=None)
def there(addr: int) -> Side:
    """A function of the original's."""
    return read(original().read(addr, tellcheck.whole_size(addr)), addr, *names_there(addr))


def names_here(obj: fcompare.Coff, fn: fcompare.Function, theirs: frozenset[str]) -> tuple[Names, Constant]:
    """The same for one of ours, by the original's addresses (theirs: those that the other side has, of several)."""
    exe = original()
    sec = obj.sections[fn.sec - 1]

    def symbol(off: int, val: int, branch: bool) -> tuple[fcompare.Symbol, int] | None:
        r = sec.relocs.get(fn.start + off)
        if r is not None:
            return obj.symbols[r[0]], 0 if branch else val
        if not branch:
            return None
        at = [s for s in obj.symbols.values() if s.sec == fn.sec and s.value == fn.start + val and s.cls in (2, 3)]
        return (at[0], 0) if at and at[0].value != fn.start else None

    def names(off: int, val: int, branch: bool) -> str | None:
        found = symbol(off, val, branch)
        if found is None:
            return None
        sym, add = found
        if sym.name.startswith("$L"):
            return ""
        places = {f"{p + add & M32:08x}" for p in exe.addresses(sym.name)}
        return min(places & theirs or places, default="?" + fcompare.plain(sym.name))

    def constant(off: int, val: int, n: int) -> bytes | None:
        found = symbol(off, val, False)
        if found is None:
            return None
        sym, add = found
        if sym.sec > 0 and not obj.sections[sym.sec - 1].code and (
                sym.name.startswith("__real@") or "rdata" in obj.sections[sym.sec - 1].name):
            return obj.sections[sym.sec - 1].data[sym.value + add:][:n]
        for p in exe.addresses(sym.name):
            if rdata()[0] <= p + add & M32 < rdata()[1]:
                return exe.data(p + add & M32, n)
        return None
    return names, constant


def here(obj: fcompare.Coff, fn: fcompare.Function, theirs: frozenset[str], code: bytes | None = None) -> Side:
    """One of ours."""
    if code is None:
        code = obj.sections[fn.sec - 1].data[fn.start:fn.end]
    return read(code, 0, *names_here(obj, fn, theirs))


# --- what only one side has --------------------------------------------------------

def inlined(side: Side, other: Side, callee: Callable[[str], Side | None], deep: int = 3) -> list[Side]:
    """What's called on one side and not (or less often) on the other, and what that calls so."""
    out: list[Side] = []
    seen: set[str] = set()
    todo = [(c, 0) for c, n in side.calls.items() if n > other.calls[c]]
    while todo:
        name, depth = todo.pop()
        if name in seen:
            continue
        seen.add(name)
        s = callee(name)
        if s is None:
            continue
        out.append(s)
        if depth < deep:
            todo += [(c, depth + 1) for c in s.calls if not other.calls[c]]
    return out


def beside(a: int, b: int) -> bool:
    """Whether two variables may be one array's, a row or some elements on (256 by 256 dwords, words or bytes)."""
    return any(abs(abs(a - b) - row) <= 16 for row in (0, 0x100, 0x200, 0x400))


def has(item: str, s: Side) -> bool:
    """Whether that's in a side too, by the rules."""
    if item in s.items:
        return True
    kind, _, what = item.partition(":")
    if kind == "field":
        at = int(what[1:], 16)
        return any(at == by or f"field:+{at - by & ~3:x}" in s.items or at - by in range(SMALL + 4) for by in s.moves if by)
    if kind in ("bits", "weak"):
        place, _, m = what.partition("&")
        mask = int(m, 16)
        if s.bits.get(place, 0) & mask == mask or (place, mask) in s.parts:
            return True
        # x & 0xe000 is x < 0x2000; an array's neighbours by an index
        if s.bits.get(place, 0) & (M32 if mask >> 16 else 0xFFFF) & ~mask == (M32 if mask >> 16 else 0xFFFF) & ~mask \
                and not (mask & -mask) + mask & mask:
            return True
        if re.fullmatch("[0-9a-f]{8}", place) and any(beside(int(place, 16), a) for a in s.arrays) \
                and any(b & mask == mask and re.fullmatch("[0-9a-f]{8}", p) and beside(int(place, 16), int(p, 16))
                        for p, b in s.bits.items()):
            return True
        # the place isn't known on one of the sides
        others = s.bits if place == "?" else {"?": s.bits.get("?", 0)}
        shifts = range(-31, 32)
        low = mask >> (mask & -mask).bit_length() - 1
        return any(i.startswith(("bits:", "weak:")) and (int(i.partition("&")[2], 16) >> sh if sh >= 0 else int(i.partition("&")[2], 16) << -sh) == mask
                   for i in s.items for sh in shifts if i.partition("&")[2] and i.split(":")[1].partition("&")[0] in others) \
            or low.bit_count() > 1 and low in s.numbers and place == "?"
    if kind == "told":
        m = re.match(r"(.*?)([=<])([0-9a-f]+)$", what)
        assert m
        n = int(m[3], 16)
        told = s.numbers.union(*s.told.values()) if m[1] == "?" else s.told.get(m[1], set()) | s.told.get("?", set())
        if re.fullmatch("[0-9a-f]{8}", m[1]) and any(beside(int(m[1], 16), a) for a in s.arrays):
            told = told.union(*(ns for p, ns in s.told.items() if re.fullmatch("[0-9a-f]{8}", p) and beside(int(m[1], 16), int(p, 16))))
        # the one place not known, but the number there
        low = [n >> sh for sh in (8, 16, 24) if n and not n & (1 << sh) - 1]
        return any(t in told for t in (n - 1, n, n + 1, n - (n & -n), n + (n & -n))) or any(v in told for v in low) or any(lo <= n <= hi for lo, hi in s.tables)
    if kind == "float":
        return any(what == f"{struct.unpack('<f', struct.pack('<I', n))[0]:.7g}" for n in s.numbers)
    if kind == "global":
        if not re.fullmatch("[0-9a-f]{8}", what):
            return False
        at = int(what, 16)
        return any(f"global:{at + by:08x}" in s.items for by in range(-32, 33)) or what in s.calls \
            or any(beside(at, a) for a in s.arrays)
    if kind == "number":
        n = int(what, 16)
        near = {n, n + 1, n - 1, -n & M32, ~n & M32, n >> 1, n << 1 & M32}
        return n in (0, 1, 2, 3, 4, M32) or bool(near & s.numbers) or any(lo <= n <= hi for lo, hi in s.tables)
    return False


@dataclass(frozen=True)
class Difference:
    addr: int
    name: str
    obj: str
    way: str                    # missing, extra, count
    item: str
    there: int                  # how often the original has it
    here: int                   # and ours
    weak: str                   # why it's a weak one, "" if it isn't


def compared(addr: int, name: str, where: str, a: Side, b: Side,
             callee: Callable[[str], Side | None]) -> list[Difference]:
    """a: the original's, b: ours."""
    out: list[Difference] = []
    for way, one, two in (("missing", a, b), ("extra", b, a)):
        within = inlined(two, one, callee)
        mine = inlined(one, two, callee)
        unnamed = any(i.startswith("global:?") for i in two.items)
        for item, n in sorted(one.items.items()):
            kind = item.partition(":")[0]
            if n < 1 or has(item, two) or any(has(item, s) for s in within):
                # the bits are all there, but not tested, set or cleared by one mask: the compiler's or a bit less
                if n > 0 and kind == "bits" and "?" not in item and item not in two.items and (int(item.partition("&")[2], 16)).bit_count() > 1 \
                        and not any(item in s.items for s in within):
                    out.append(Difference(addr, name, where, way, item, a.items[item], b.items[item], "in parts"))
                continue
            if kind == "field" and any(f"field:+{int(item[7:], 16) + by & ~3:x}" in two.items for by in one.moves if by > 0):
                continue                # (the pointer moved on this side)
            weak = "number" if kind in WEAK or kind == "weak" else "a loop's" if item.startswith("told:?<") else ""
            if kind == "global" and (unnamed or item.startswith("global:?")):
                weak = "unnamed"
            if not weak and any(item in s.items for s in mine):
                weak = "called too"
            out.append(Difference(addr, name, where, way, item, a.items[item], b.items[item], weak))
        for place, mask in sorted(one.kept.items()):
            # looked at on one side, only set or cleared on the other
            gone = mask & two.bits.get(place, 0) & ~two.kept.get(place, 0)
            for s in within:
                gone &= ~s.kept.get(place, 0)
            unknown = two.kept.get("?", 0)         # (weak ones too)
            if place == "?" or not gone or gone & unknown == gone or two.told.get(place) or any(
                    p == place and m & gone and not m & two.kept.get(place, 0) for p, m in two.parts):
                continue
            item = f"tested:{place}&{gone:x}"
            # (a mask that was put in a register before a join isn't followed: ours may only seem to look)
            out.append(Difference(addr, name, where, way, item, int(one is a), int(one is b), "" if one is a else "extra"))
    for item, n in sorted(a.items.items()):
        # (a compiler repeats and joins ends, and reads a field again: only what's told apart counts)
        if item.startswith(("bits:", "told:")) and "?" not in item and 0 < b.items[item] < n:
            out.append(Difference(addr, name, where, "count", item, n, b.items[item], ""))
    return out


def function(obj: fcompare.Coff, fn: fcompare.Function, addr: int, name: str, where: str,
             code: bytes | None = None) -> list[Difference]:
    a = there(addr)
    theirs = frozenset(i.partition(":")[2] for i in a.items if i.startswith("global:")) | frozenset(a.calls)
    b = here(obj, fn, theirs, code)
    ours = {fcompare.plain(f.name): f for f in obj.functions()}
    exe = original()

    def callee(to: str) -> Side | None:
        if to.startswith("?"):
            f = ours.get(to[1:])
            return here(obj, f, theirs) if f is not None and f != fn else None
        at = int(to, 16)
        if at == addr:
            return None
        if at >= exe.code_end:
            at = int.from_bytes(exe.data(at, 4), "little")      # a table's function called directly
        return there(at) if at in exe.sizes and at < exe.code_end else None
    return compared(addr, name, where, a, b, callee)


def plant(code: bytearray, relocs: set[int], pick: random.Random) -> str:
    """One constant of the code changed; which, or "" if there's none."""
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    sites: list[tuple[int, int, str]] = []
    for ins in md.disasm(bytes(code), 0):
        if ins.group(x86.X86_GRP_BRANCH_RELATIVE):
            continue
        for op in ins.operands:
            if op.type == x86.X86_OP_IMM and ins.mnemonic in ("cmp", "test", "and", "or", "push", "mov") \
                    and ins.address + ins.imm_offset not in relocs and op.imm & 0xFF not in (0, 1, 0xFF):
                sites.append((ins.address + ins.imm_offset, 1, ins.mnemonic))
            elif op.type == x86.X86_OP_MEM and op.mem.base and ins.reg_name(op.mem.base) not in ("ebp", "esp") \
                    and ins.disp_size and ins.address + ins.disp_offset not in relocs and op.mem.disp >= SMALL \
                    and ins.mnemonic not in ("lea", "call", "jmp"):
                sites.append((ins.address + ins.disp_offset, 4, "field"))
    if not sites:
        return ""
    at, by, what = pick.choice(sites)
    code[at] = code[at] << 1 & 0xFF or 1 if what in ("test", "and", "or") else code[at] + 4 * pick.randrange(1, 9) & 0xFF
    return what


def in_object(path: str, wanted: dict[str, int], out_of: bool, plants: int) -> tuple[list[Difference], Counter[str]]:
    obj = fcompare.Coff(path)
    exe = original()
    found: list[Difference] = []
    seen: Counter[str] = Counter()
    if out_of:
        import hooktable
        wanted = {n: a for a, n, match in hooktable.compared(Path(path)) if not match and n not in wanted}
    for fn in obj.functions():
        name = fcompare.plain(fn.name)
        if name not in wanted:
            continue
        with contextlib.redirect_stdout(io.StringIO()):     # it prints its verdict
            verdict = fcompare.compare(obj, fn, exe, wanted[name])
        if verdict == "match":
            continue
        ds = function(obj, fn, wanted[name], name, Path(path).stem)
        found += ds
        if plants and not [d for d in ds if not d.weak]:
            sec = obj.sections[fn.sec - 1]
            pick = random.Random(wanted[name])
            relocs = {o - fn.start for o in sec.relocs}
            for _ in range(plants):
                code = bytearray(sec.data[fn.start:fn.end])
                what = plant(code, relocs, pick)
                if what:
                    seen[what] += 1
                    seen[what + " listed"] += any(not d.weak for d in function(obj, fn, wanted[name], name, "", bytes(code)))
    return found, seen


def known() -> dict[tuple[int, str], str]:
    if not KNOWN.exists():
        return {}
    rows = [line.split("\t") for line in KNOWN.read_text().splitlines() if line and line[0] != "#"]
    return {(int(r[0], 16), r[1]): r[2] for r in rows}


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("names", nargs="*", type=names.old)
    ap.add_argument("--out", action="store_true")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--plant", type=int, default=0, metavar="N")
    ap.add_argument("-j", type=int, default=8)
    args = ap.parse_args()
    heavy.take("constcheck", args.j)
    if not fcompare.EXE.exists():
        raise SystemExit(f"constcheck: {game.missing()}")
    wanted = tellcheck.chosen(args.names)
    objects = sorted(str(p) for p in tellcheck.OBJECTS.glob("*.obj"))
    found: list[Difference] = []
    seen: Counter[str] = Counter()
    with cf.ProcessPoolExecutor(args.j) as pool:
        for ds, s in pool.map(in_object, objects, [wanted] * len(objects), [args.out] * len(objects), [args.plant] * len(objects)):
            found += ds
            seen += s
    read_before = known()
    left = [d for d in found if (args.all or not d.weak) and (d.addr, d.item) not in read_before
            and (d.addr, "*") not in read_before]
    for d in sorted(left, key=lambda d: (WAYS.index(d.way), d.addr, d.item)):
        print(f"{d.way:7s} {d.addr:08x} {d.name} ({d.obj}): {d.item}: {d.there} in the original, {d.here} in ours"
              + (f" ({d.weak})" if d.weak else ""))
    counts = Counter(d.way for d in left)
    print("constcheck: " + (", ".join(f"{counts[w]} {w}" for w in WAYS if counts[w]) or "nothing")
          + f", in {len({d.addr for d in left})} functions; {len(read_before)} read before")
    if args.plant:
        for what in sorted(k for k in seen if not k.endswith(" listed")):
            print(f"constcheck: planted: {seen[what + ' listed']} of {seen[what]} {what} listed")
    return 1 if left else 0


if __name__ == "__main__":
    sys.exit(main())
