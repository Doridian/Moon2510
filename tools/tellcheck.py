#!/usr/bin/env python3
"""Compare what our non-matching functions' instructions say about types with
what the original's say, without running either (make tellcheck).

  tools/tellcheck.py                 every row of hooks.tsv that compares as no match
  tools/tellcheck.py NAME|ADDRESS..  these functions only
  --all                              the kinds that are mostly the compiler's too
  --kind KIND                        this kind of difference only
  -j N                               processes (8)

A function that compiles to other instructions than the original's can hide a
wrong type: an unsigned field compared with an int makes jb of jl, a BYTE
that's a signed char makes movzx of movsx. equivcheck finds those only if a run
gets there with a value that shows it. This looks at the instructions alone.
Every value is followed from where it was loaded (a field's offset, a global,
an argument, a call's answer) through registers and the frame, in the order of
the code, and what's done to it is noted under that place. A difference is a
place that the two sides treat differently:

  jump    compared as signed on one side, as unsigned on the other
  zero    tested for more than 0 on one side, for other than 0 on the other
  extend  widened with its sign (movsx) or without (movzx, and, xor + mov)
  shift   shifted right with its sign (sar) or without (shr)
  divide  idiv or div, and a signed division by a power of two (cdq)
  slot    a virtual call by an offset that the other side never calls by
  string  a string only one side has
  lost    a function of 90 bytes or more that only the original calls: its
          call may be missing, or inline in ours
  ret     the bytes of arguments taken off
  bound   where a place is told apart: less than 5 on one side, than 4 on
          the other; or a loop whose end is one off (weak)
  call    a function that only one side calls (weak: an inline one)
  number  a constant only one side has (weak)
  field   bytes of an object that only one side reads or writes (weak)

Values known to have no sign (widened from a byte or word, masked) count the
same by either jump or shift. It's a list to read, not a verdict: the
compilers order and share code differently, and the following goes wrong where
paths meet. Nothing said isn't a verdict either: docs/HOOK.md has how many
of a hundred planted errors it saw. The weak kinds leave out what an inlined
function, a folded constant or a moved pointer explains. What was read and is right goes into config/tellcheck.tsv
(Lost Souls': config/lostsouls/tellcheck.tsv) with its reason: address, kind,
place, why. The weak kinds are listed with --all or --kind.
"""
from __future__ import annotations

import argparse
import concurrent.futures as cf
import contextlib
import functools
import io
import os
import re
import sys
from collections import Counter, defaultdict
from collections.abc import Callable
from dataclasses import dataclass, field, replace
from pathlib import Path
from typing import Any

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fcompare  # noqa: E402
import game  # noqa: E402
import names  # noqa: E402

STRONG = ("jump", "zero", "extend", "shift", "divide", "slot", "string", "lost", "ret")
WEAK = ("bound", "call", "number", "field")
KNOWN = game.THIS.config / "tellcheck.tsv"
OBJECTS = game.THIS.build / "hook" / "obj" / "src"
SIGNED = {"jl", "jle", "jg", "jge", "setl", "setle", "setg", "setge"}
UNSIGNED = {"jb", "jbe", "ja", "jae", "setb", "setbe", "seta", "setae"}
EQUAL = {"je", "jne", "sete", "setne"}
LOW = {"al": "eax", "bl": "ebx", "cl": "ecx", "dl": "edx", "ah": "eax", "bh": "ebx", "ch": "ecx", "dh": "edx",
       "ax": "eax", "bx": "ebx", "cx": "ecx", "dx": "edx", "si": "esi", "di": "edi", "bp": "ebp", "sp": "esp"}


@dataclass(frozen=True)
class Value:
    place: str = ""             # where it came from, "" if that's not known
    unsigned: bool = False      # can't be negative: widened without a sign, or masked
    low: bool = False           # only its low bytes were loaded: the rest is what was there
    moved: bool = False         # something was added or taken away
    plus: int = 0               # how far past what it points at, by its own lea
    less: int = 0               # what was taken away from it, a case at a time


@dataclass
class Told:
    """What one side's code says: kind -> place -> the ways it was treated."""
    ways: dict[str, dict[str, Counter[str]]] = field(default_factory=lambda: defaultdict(lambda: defaultdict(Counter)))
    numbers: set[int] = field(default_factory=set)      # every one in it, an offset or a mask too
    tables: list[tuple[int, int]] = field(default_factory=list)    # the cases that jump tables have, from and to
    leas: set[int] = field(default_factory=set)         # those a pointer is moved by

    def add(self, kind: str, place: str, way: str) -> None:
        self.ways[kind][place][way] += 1


NOTHING = Value()


def told(code: bytes, base: int, address: Callable[[int, int, bool], str | None]) -> Told:
    """The code's instructions followed in order. address(offset, value,
    is_branch) names what an operand points at, None for a mere number."""
    import capstone
    from capstone import x86
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    out = Told()
    regs: dict[str, Value] = {"ecx": Value("this")}
    frame: dict[int, Value] = {}
    compared: tuple[str, list[Value], int | None, int] | None = None    # how, what, the number, the width
    ins_imm: tuple[int, int] | None = None                              # where its number is, if it may be an address
    pushed = 0
    instructions = list(md.disasm(code, base))

    def memory(ins: Any, op: Any) -> tuple[str, int | None]:
        """(the place's name, its offset in the frame if it's there)"""
        m = op.mem
        disp = m.disp & 0xFFFFFFFF
        name = address(ins.address - base + ins.disp_offset, disp, False) if ins.disp_size == 4 else None
        if name is not None:
            return name, None
        base_reg = ins.reg_name(m.base) if m.base else ""
        if base_reg in ("ebp", "esp"):
            return (f"arg{m.disp:#x}" if base_reg == "ebp" and m.disp >= 8 and not m.index else ""), \
                m.disp if base_reg == "ebp" and not m.index else None
        at = m.disp + (regs.get(base_reg, NOTHING).plus if base_reg else 0)
        return f"+{at:#x}" if at >= 4 else "", None

    def value(ins: Any, op: Any) -> Value:
        if op.type == x86.X86_OP_REG:
            name = ins.reg_name(op.reg)
            v = regs.get(LOW.get(name, name), NOTHING)
            if v.place == "0":
                return replace(v, place="")
            return v if op.size == 4 else replace(v, unsigned=False)
        if op.type == x86.X86_OP_MEM:
            place, at = memory(ins, op)
            if at is not None and at in frame:
                return frame[at]
            return Value(place)
        return NOTHING

    for k, ins in enumerate(instructions):
        name: str = ins.mnemonic
        ops = ins.operands
        off = ins.address - base
        for op in ops:
            if op.type == x86.X86_OP_MEM:
                out.numbers.add(op.mem.disp & 0xFFFFFFFF)
                if name == "lea":
                    out.leas.add(op.mem.disp)
            elif op.type == x86.X86_OP_IMM:
                out.numbers.add(op.imm & 0xFFFFFFFF)
                if name in ("add", "sub"):
                    out.leas.add(op.imm)
        for i, op in enumerate(ops):
            if op.type == x86.X86_OP_MEM and name != "lea" and not name.startswith("nop"):
                place, at = memory(ins, op)
                if place.startswith("+") and name not in ("call", "jmp"):
                    writes = i == 0 and name.startswith(("mov", "add", "sub", "or", "and", "inc", "dec", "fst", "xor"))
                    for b in range(op.size):
                        out.add("field", f"+{int(place, 16) + b:#x}", "written" if writes else "read")
            elif op.type == x86.X86_OP_IMM and not ins.group(x86.X86_GRP_BRANCH_RELATIVE):
                v = op.imm & 0xFFFFFFFF
                signed = op.imm - (1 << 8 * op.size) if op.imm >> 8 * op.size - 1 == 1 else op.imm
                sp = ops[0].type == x86.X86_OP_REG and ins.reg_name(ops[0].reg) in ("esp", "ebp")
                # (masks are cut to bytes, sums folded, by either compiler as it likes)
                if (ins.imm_size != 4 or address(off + ins.imm_offset, v, False) is None) \
                        and not sp and name in ("mov", "push", "cmp", "imul"):
                    out.add("number", f"{signed & 0xFFFFFFFF:#x}", "compared" if name == "cmp" else "passed"
                            if name == "push" else "stored" if ops[0].type == x86.X86_OP_MEM else "loaded")
        if name in ("cmp", "test"):
            same = name == "test" and ops[0].type == ops[1].type == x86.X86_OP_REG and ops[0].reg == ops[1].reg
            number = ops[1].imm if ops[1].type == x86.X86_OP_IMM else 0 if same else None
            values = [value(ins, ops[0])] + ([] if same or ops[1].type == x86.X86_OP_IMM else [value(ins, ops[1])])
            if name == "cmp" and number is None and any(     # with a register that's 0
                    o.type == x86.X86_OP_REG and regs.get(ins.reg_name(o.reg), NOTHING).place == "0" for o in ops[1:]):
                number, values = 0, values[:1]
            compared = ("cmp" if name == "cmp" or same else "test", values, number, ops[0].size)
            ins_imm = (off + ins.imm_offset, number & 0xFFFFFFFF) if number is not None and ins.imm_size == 4 else None
            continue
        if name in ("js", "jns", "sets", "setns") and compared is not None and compared[0] != "test" and compared[2] == 0:
            out.add("bound", "<0", compared[1][0].place or "a value")
            continue
        if name in SIGNED | UNSIGNED | EQUAL:
            if compared is not None and compared[0] != "test":
                _, values, number, width = compared
                places = sorted({v.place for v in values if v.place})
                where = " and ".join(places)
                table = any(j.mnemonic == "jmp" and j.operands and j.operands[0].type == x86.X86_OP_MEM
                            or j.mnemonic in ("mov", "movzx") and j.operands[1].type == x86.X86_OP_MEM
                            and j.operands[1].mem.index and j.operands[1].mem.disp > 0x10000
                            and j.operands[1].size == 1 for j in instructions[k + 1:k + 4])
                ranged = name in UNSIGNED and any(v.moved for v in values)
                if not where or table or ranged:
                    pass
                elif name in EQUAL:
                    if number == 0:
                        out.add("zero", where, "other than 0")
                else:
                    positive = all(v.unsigned for v in values) and (number is None or number >= 0)
                    if name in UNSIGNED:
                        way = "bytes" if width < 4 or positive else "unsigned"
                    else:
                        way = "bytes" if positive and width == 4 else "signed"
                    if number == 0 and not positive and name in ("jle", "jg", "setle", "setg"):
                        out.add("zero", where, "more than 0")
                    out.add("jump", where, way)
                first, last = values[0], values[-1]
                past = name.endswith(("le", "g", "be", "a"))            # (<= and > are < one more)
                if number is not None:
                    n = number - (1 << 8 * width) if number >> 8 * width - 1 == 1 else number
                    n += first.less
                    if table:
                        out.tables.append((first.less, n + past))
                    elif not (ins_imm and address(*ins_imm, False) is not None):
                        if ranged:          # x - 3 <= 4, without a sign: 3 <= x and x < 8
                            out.add("bound", f"<{first.less}", first.place or "a value")
                        # (as unsigned, less than 1 is 0)
                        same = name in EQUAL or n + past == 1 and name in UNSIGNED
                        out.add("bound", f"={n}" if name in EQUAL else "=0" if same else f"<{n + past}",
                                first.place or "a value")
                elif (first.place or last.place) and first.place != last.place and name not in EQUAL:
                    a, b = (last, first) if past else (first, last)
                    out.add("bound", f"{a.place or '?'}<{b.place or '?'}", "one of them")
            continue
        if name in ("movsx", "movzx"):
            v = value(ins, ops[1])
            if v.place:
                out.add("extend", v.place, "signed" if name == "movsx" else "unsigned")
            regs[LOW.get(ins.reg_name(ops[0].reg), ins.reg_name(ops[0].reg))] = Value(v.place, name == "movzx")
        elif name == "mov":
            v = value(ins, ops[1]) if ops[1].type != x86.X86_OP_IMM else NOTHING
            if ops[0].type == x86.X86_OP_REG:
                reg = ins.reg_name(ops[0].reg)
                full = LOW.get(reg, reg)
                if ops[0].size < 4:
                    zero = regs.get(full, NOTHING).place == "0"
                    if zero and v.place and ops[1].type == x86.X86_OP_MEM:
                        out.add("extend", v.place, "unsigned")
                    v = Value(v.place, zero, not zero)
                regs[full] = v
            else:
                place, at = memory(ins, ops[0])
                if at is not None:
                    frame[at] = v if ops[0].size == 4 else replace(v, low=True, unsigned=False)
        elif name == "xor" and all(o.type == x86.X86_OP_REG for o in ops) and ops[0].reg == ops[1].reg:
            regs[ins.reg_name(ops[0].reg)] = Value("0", True)
        elif name == "and" and ops[0].type == x86.X86_OP_REG and ops[1].type == x86.X86_OP_IMM:
            reg = LOW.get(ins.reg_name(ops[0].reg), ins.reg_name(ops[0].reg))
            v = regs.get(reg, NOTHING)
            mask = ops[1].imm & 0xFFFFFFFF
            if v.low and mask in (0xFF, 0xFFFF) and v.place:
                out.add("extend", v.place, "unsigned")
            regs[reg] = Value(v.place, (mask < 0x80000000 or v.unsigned) and ops[0].size == 4)
        elif name in ("sar", "shr"):
            v = value(ins, ops[0])
            n = f"{ops[1].imm}" if len(ops) > 1 and ops[1].type == x86.X86_OP_IMM else "1" if len(ops) < 2 else "cl"
            if v.place and v.place != "0":
                out.add("shift", f"{v.place}>>{n}", "bytes" if v.unsigned or ops[0].size < 4 and name == "shr" else
                        "signed" if name == "sar" else "unsigned")
            if ops[0].type == x86.X86_OP_REG:
                full = LOW.get(ins.reg_name(ops[0].reg), ins.reg_name(ops[0].reg))
                regs[full] = Value(v.place, v.unsigned or name == "shr" and ops[0].size == 4, v.low)
        elif name in ("idiv", "div"):
            out.add("divide", "a division", "signed" if name == "idiv" else "unsigned")
            regs["eax"] = regs["edx"] = NOTHING
        elif name == "cdq":
            regs["edx"] = NOTHING
        elif name == "call":
            op = ops[0]
            regs.pop("ecx", None)
            regs.pop("edx", None)
            regs["eax"] = NOTHING
            if op.type == x86.X86_OP_IMM:
                callee = address(off + 1, op.imm & 0xFFFFFFFF, True)
                if callee:
                    out.add("call", callee, "called")
                    regs["eax"] = Value(f"{callee}()")
            elif op.type == x86.X86_OP_MEM:
                place, at = memory(ins, op)
                if op.mem.base and not op.mem.index and ins.reg_name(op.mem.base) not in ("ebp", "esp"):
                    out.add("slot", f"[{op.mem.disp:#x}]", "called")
                    regs["eax"] = Value(f"[{op.mem.disp:#x}]()")
                elif place:
                    out.add("call", place, "called")
                    regs["eax"] = Value(f"{place}()")
            compared = None
        elif name == "jmp":
            # a call at the end, and what follows is come to from elsewhere
            op = ops[0]
            if op.type == x86.X86_OP_MEM and op.mem.base and not op.mem.index:
                out.add("slot", f"[{op.mem.disp:#x}]", "called")
            elif op.type == x86.X86_OP_IMM:
                callee = address(off + ins.imm_offset, op.imm & 0xFFFFFFFF, True)
                if callee:
                    out.add("call", callee, "called")
            for reg in ("eax", "ecx", "edx"):
                regs.pop(reg, None)
            compared = None
        elif name.startswith("ret"):
            for reg in ("eax", "ecx", "edx"):
                regs.pop(reg, None)
            out.add("ret", "it takes", f"{ops[0].imm if ops else 0}")
        elif name in ("add", "sub", "inc", "dec", "lea", "imul", "or", "shl", "neg", "not", "xor", "and", "sbb", "adc"):
            if ops[0].type == x86.X86_OP_REG:
                full = LOW.get(ins.reg_name(ops[0].reg), ins.reg_name(ops[0].reg))
                if name == "lea":
                    m = ops[1].mem
                    v = regs.get(ins.reg_name(m.base), NOTHING) if m.base else NOTHING
                    regs[full] = Value(v.place if v.place != "0" else "", v.unsigned and not m.index and m.disp >= 0,
                                       moved=True, plus=0 if m.index or v.place == "0" else v.plus + m.disp)
                else:
                    v = regs.get(full, NOTHING)
                    other = value(ins, ops[1]) if len(ops) > 1 else NOTHING
                    stays = name in ("add", "inc", "shl", "imul", "or") and v.unsigned and (
                        len(ops) < 2 or other.unsigned or ops[1].type == x86.X86_OP_IMM and ops[1].imm >= 0)
                    less = v.less + (1 if len(ops) < 2 else ops[1].imm if ops[1].type == x86.X86_OP_IMM else 0) \
                        if name in ("sub", "dec") else 0
                    out.numbers.add(less & 0xFFFFFFFF)
                    regs[full] = Value(v.place if v.place != "0" else other.place, stays, less=less,
                                       moved=name in ("add", "sub", "inc", "dec"))
                # its flags: compared with 0, or a switch's next case
                compared = ("cmp", [replace(v, less=0)], less, 4) \
                    if name in ("sub", "dec") and less and v.place and ops[0].size == 4 else None
            else:
                place, at = memory(ins, ops[0])
                if at is not None:
                    frame.pop(at, None)
                compared = None
        elif name == "pop" and ops[0].type == x86.X86_OP_REG:
            regs.pop(ins.reg_name(ops[0].reg), None)
        elif name.startswith(("f", "wait")):
            pass
        elif not name.startswith("j") and name != "push":
            compared = None
    return out


@dataclass(frozen=True)
class Difference:
    addr: int
    name: str
    obj: str
    kind: str
    place: str
    original: str
    ours: str


def differences(orig: Told, ours: Told) -> list[tuple[str, str, str, str]]:
    out: list[tuple[str, str, str, str]] = []

    def shown(c: Counter[str]) -> str:
        return ", ".join(f"{w}*{n}" if n > 1 else w for w, n in sorted(c.items())) or "-"

    for kind in (k for k in STRONG + WEAK if k != "bound"):
        a, b = orig.ways[kind], ours.ways[kind]
        for place in sorted(set(a) | set(b)):
            x, y = a.get(place, Counter()), b.get(place, Counter())
            if kind == "ret":
                # (the map's sizes leave out what follows a guarded block, and
                # a function that ends in a jump has none)
                if set(x) - set(y) and y:
                    out.append((kind, place, shown(x), shown(y)))
            elif kind == "number":
                # x < 5 is x <= 4 too
                near = {f"{int(place, 16) + by & 0xFFFFFFFF:#x}" for by in (-1, 1)}
                if bool(x) != bool(y) and not near & set(b if x else a):
                    out.append((kind, place, shown(x), shown(y)))
            elif kind == "field":
                # (what's read again is the compiler's to choose)
                if not x or not y or ("written" in x) != ("written" in y):
                    out.append((kind, place, shown(x), shown(y)))
            elif kind in ("slot", "string", "call"):
                if set(x) != set(y):
                    out.append((kind, place, shown(x), shown(y)))
            elif x and y and (not set(x) & set(y) or
                              kind in ("jump", "shift", "extend", "divide") and
                              ("signed" in x) != ("signed" in y) and ("unsigned" in x) != ("unsigned" in y)):
                # `bytes` beside `signed` is a sum of bytes, that has no sign either
                if {*x, *y} == {"bytes", "unsigned"}:
                    continue
                out.append((kind, place, shown(x), shown(y)))
    return out


def explained(kind: str, place: str, way: str, there: Told, callees: list[Told], callee: Told | None) -> bool:
    """Whether what one side alone has is the compiler's doing: inlined on the
    other side, or called there (callees: what the other side calls), folded
    into another number or a pointer's offset."""
    if kind == "call":
        if callee is None:
            return False
        has = [(k, p) for k in ("call", "slot", "field", "string") for p in callee.ways[k]]
        shifts = there.leas | {0}
        found = sum(p in there.ways[k] or any(p in c.ways[k] for c in callees)
                    or k == "field" and any(f"+{int(p, 16) + by:#x}" in there.ways[k] for by in shifts) for k, p in has)
        return 2 * found >= len(has)
    if kind == "number":
        n = int(place, 16)
        near = {n, n + 1, n - 1, -n & 0xFFFFFFFF, ~n & 0xFFFFFFFF, n >> 1, n << 1}
        return n in (0, 1, 2, 4, 0xFFFFFFFF) or bool(near & there.numbers) or any(n in c.numbers for c in callees) \
            or f"{n:08x}" in there.ways["call"]
    # through a pointer moved by a loop or kept in the middle, or a word where
    # the other side has its dword
    offset, here = int(place, 16), there.ways[kind]
    return any(f"+{offset - by:#x}" in c.ways[kind] for c in callees for by in there.leas | {0} if offset >= by) \
        or any(offset == by or f"+{abs(offset - by):#x}" in here for by in there.leas if by) \
        or f"+{offset & ~3:#x}" in here and way == "read"


def bounds(a: Told, b: Told, callees: list[list[Told]]) -> list[tuple[str, str, str, str]]:
    """The bounds worth reading of those one side has more of: first those whose
    neighbour the other side has more of, 5 here for 4 there, or a < b for b < a.
    A loop to 5 may be counted down from a 5 that's loaded, or go by a pointer's
    steps to 20: those are the same. What else is left out: the one more is in
    what the other side calls, or one of a switch's."""
    def count(t: Told, w: str) -> int:
        n = sum(t.ways["bound"].get(w, Counter()).values())
        if w[1:].isdigit() and int(w[1:]) > 1 and w[0] == "<":
            c = t.ways["number"].get(f"{int(w[1:]):#x}", Counter())
            n += c["loaded"] + c["stored"]
        return n

    def where(t: Told, w: str) -> str:
        c = t.ways["bound"].get(w) or {"loaded": count(t, w)}
        return ", ".join(f"{p}*{n}" if n > 1 else p for p, n in sorted(c.items()))

    every = {w for t in (a, b) for w in t.ways["bound"]} | {
        f"<{int(n, 16)}" for t in (a, b) for n, c in t.ways["number"].items() if c["loaded"] + c["stored"] and 1 < int(n, 16) < 1024}
    more = [{w for w in every if count(x, w) > count(y, w)} for x, y in ((a, b), (b, a))]
    near: list[tuple[str, str, str, str]] = []
    rest: list[tuple[str, str, str, str]] = []

    def number(w: str) -> int | None:
        return int(w[1:]) if w[0] in "<=" and w[1:].lstrip("-").isdigit() else None

    def inside(w: str, side: int) -> bool:
        return any(w in c.ways["bound"] for c in callees[side])

    for w in sorted(more[0]):
        n = number(w)
        if n is None:
            beside = ["<".join(reversed(w.split("<")))]
        else:
            beside = [f"{w[0]}{n - 1}", f"{w[0]}{n + 1}"]
            if w[0] == "<" and n > 1:       # by steps of 4 bytes or more
                same = {m for o in more[1] if (m := number(o)) and o[0] == "<" and m != n
                        and (max(m, n) % min(m, n) == 0 and max(m, n) // min(m, n) % 4 == 0)}
                if same:
                    continue
                beside += [f"<{k * step}" for step in (4, 8, 12, 16) for k in (n - 1, n + 1) if k > 1]
                beside += [f"<{n // step + d}" for step in (4, 8, 12, 16) if n % step == 0 for d in (-1, 1) if n // step + d > 1]
        for o in beside:
            if o in more[1] and (w in a.ways["bound"] or o in b.ways["bound"] or abs((n or 0) - (number(o) or 0)) == 1):
                near.append(("bound", f"{w} for {o}", where(a, w), where(b, o)))
    told_near = {w for d in near for w in d[1].split(" for ")}
    for side in (0, 1):
        there = (b, a)[side]
        for w in sorted(more[side] - told_near):
            n = number(w)
            if n is None or w in ("<0", "<1", "=0", "=1", "=-1") or w not in (a, b)[side].ways["bound"] or inside(w, 1 - side):
                continue
            if any(lo <= n <= hi for lo, hi in there.tables) \
                    or w[0] == "<" and (f"={n}" in there.ways["bound"] or f"={n - 1}" in there.ways["bound"]):
                continue
            rest.append(("bound", w, where(a, w) if side == 0 else "-", where(b, w) if side else "-"))
    return near + rest


# --- both sides' addresses by the original's -------------------------------------

@functools.lru_cache(maxsize=None)
def whole_size(addr: int) -> int:
    """The original's size with what the map leaves out: what its branches and
    its switches' tables go to past the end, each up to a return or a jump."""
    import capstone
    exe = fcompare.Exe()
    size = exe.sizes.get(addr, 0)
    after = min((a for a in exe.sizes if a > addr + size and a % 16 == 0), default=addr + size)
    if not size:
        return 0
    code = exe.read(addr, min(after - addr, 0x8000))
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    end = size
    while True:
        past = set()
        for ins in md.disasm(code[:end], addr):
            if ins.mnemonic.startswith("j") and ins.op_str.startswith("0x"):
                past.add(int(ins.op_str, 16) - addr)
            m = re.fullmatch(r"dword ptr \[e..\*4 \+ (0x[0-9a-f]+)\]", ins.op_str) if ins.mnemonic == "jmp" else None
            if m and size <= int(m[1], 16) - addr < len(code):
                return int(m[1], 16) - addr
        past = {p for p in past if end <= p < len(code)}
        if not past:
            return end
        for ins in md.disasm(code[max(past):], addr + max(past)):
            end = ins.address - addr + ins.size
            if ins.mnemonic.startswith(("ret", "jmp")):
                break


@functools.lru_cache(maxsize=None)
def told_there(addr: int) -> Told:
    """What a function of the original says, its calls by their addresses."""
    exe = fcompare.Exe()
    return told(exe.read(addr, whole_size(addr)), addr, lambda off, val, branch: f"{val:08x}"
                if branch or fcompare.IMAGE[0] <= val < fcompare.IMAGE[1] else None)


def helper(obj: fcompare.Coff, fn: fcompare.Function, exe: fcompare.Exe, theirs: set[str]) -> Told:
    """The same of one of ours that the original has inline."""
    sec = obj.sections[fn.sec - 1]

    def name(off: int, val: int, branch: bool) -> str | None:
        r = sec.relocs.get(fn.start + off)
        if r is None:
            return None
        named = {f"{p:08x}" for p in exe.addresses(obj.symbols[r[0]].name)}
        return min(named & theirs or named, default="?" + fcompare.plain(obj.symbols[r[0]].name))
    return told(sec.data[fn.start:fn.end], 0, name)


def function(obj: fcompare.Coff, fn: fcompare.Function, exe: fcompare.Exe, addr: int) -> list[tuple[str, str, str, str]]:
    sec = obj.sections[fn.sec - 1]
    code = sec.data[fn.start:fn.end]
    size = whole_size(addr) or len(code)
    theirs: set[str] = set()                # the addresses it has
    # the original's strings, any that it points at (into the middle of one
    # too), and ours
    whole: set[str] = set()
    pointed: set[str] = set()
    mine_too: set[str] = set()

    def text(data: bytes) -> str:
        """The string there, if it looks like one."""
        s = data.split(b"\0")[0]
        return repr(s.decode()) if 4 < len(s) < 200 and all(c in b"\t\r\n" or 32 <= c < 127 for c in s) else ""

    def original(off: int, val: int, branch: bool) -> str | None:
        if addr <= val < addr + size:
            return "" if not branch else None
        if branch or fcompare.IMAGE[0] <= val < fcompare.IMAGE[1]:
            theirs.add(f"{val:08x}")
            if val >= exe.code_end:
                pointed.add(text(exe.data(val, 200)))
                if exe.data(val - 1, 1) == b"\0":
                    whole.add(text(exe.data(val, 200)))
            return f"{val:08x}"
        return None

    def mine(off: int, val: int, branch: bool) -> str | None:
        r = sec.relocs.get(fn.start + off)
        if r is None:
            if not branch:
                return None
            at = [s for s in obj.symbols.values() if s.sec == fn.sec and s.value == fn.start + val and s.cls in (2, 3)]
            if not at or at[0].value == fn.start:
                return None
            sym = at[0]
        else:
            sym = obj.symbols[r[0]]
        if sym.name.startswith("$L"):
            return ""
        add = 0 if branch else val
        if sym.sec > 0 and not obj.sections[sym.sec - 1].code:
            mine_too.add(text(obj.sections[sym.sec - 1].data[sym.value + add:][:200]))
        named = fcompare.plain(sym.name)
        m = re.fullmatch(r"((?:LS)?(?:Class|Type)_[0-9a-f]{8})::\1", named)
        one = game.named(named) if m else None
        places = {one} if one is not None else exe.addresses(sym.name)
        if places:
            known = {f"{p + add & 0xFFFFFFFF:08x}" for p in places}
            if not add:         # (past its start it may be an end to count to)
                mine_too.update(text(exe.data(p, 200)) for p in places if p >= exe.code_end)
            return min(known & theirs or known)
        for a in theirs:        # an import, the C library's: by the name itself
            if exe.names.get(int(a, 16), "").lstrip("_") == named.lstrip("_"):
                return a
        return "?" + named

    a = told(exe.read(addr, size), addr, original)
    b = told(code, 0, mine)
    names = {fcompare.plain(f.name): f for f in obj.functions()}

    def callee(place: str) -> Told | None:
        """What a function called says itself."""
        if re.fullmatch("[0-9a-f]{8}", place) and exe.code_end <= int(place, 16) < fcompare.IMAGE[1]:
            to = int.from_bytes(exe.data(int(place, 16), 4), "little")      # a table's function called directly
            return told_there(to) if to in exe.sizes else None
        if place.startswith("?"):
            f = names.get(place[1:])
            return None if f is None or f.start == fn.start and f.sec == fn.sec else helper(obj, f, exe, theirs)
        if not re.fullmatch("[0-9a-f]{8}", place):      # one it was given, as arg0x1c
            return None
        at = int(place, 16)
        return told_there(at) if at in exe.sizes and at < exe.code_end else None
    for side, only in (a, whole - mine_too), (b, mine_too - pointed):
        for t in only - {""}:
            side.add("string", t, "there")
    out = differences(a, b)
    calls_of = [[c for p in side.ways["call"] if (c := callee(p)) is not None] for side in (a, b)]
    kept: list[tuple[str, str, str, str]] = []
    for d in out:
        if d[0] in WEAK:
            ours_too = d[3] != "-" and (d[2] == "-" or "written" in d[3])
            there, callees = (a, calls_of[0]) if ours_too else (b, calls_of[1])
            mine_is = d[0] == "call" and d[1] == f"{addr:08x}"
            if mine_is or explained(d[0], d[1], (d[2] if d[3] == "-" else d[3]).split("*")[0], there, callees, callee(d[1]) if d[0] == "call" else None):
                continue
        kept.append(d)
    out = kept + bounds(a, b, calls_of)
    out += [("lost", *d[1:]) for d in out if d[0] == "call" and d[3] == "-"
            and re.fullmatch("[0-9a-f]{8}", d[1]) and exe.sizes.get(int(d[1], 16), 0) >= 90
            and int(d[1], 16) < exe.code_end]
    return out


def in_object(path: str, wanted: dict[str, int]) -> list[Difference]:
    obj, exe = fcompare.Coff(path), fcompare.Exe()
    out: list[Difference] = []
    for fn in obj.functions():
        name = fcompare.plain(fn.name)
        if name not in wanted:
            continue
        with contextlib.redirect_stdout(io.StringIO()):     # it prints its verdict
            verdict = fcompare.compare(obj, fn, exe, wanted[name])
        if verdict != "match":
            out += [Difference(wanted[name], name, Path(path).stem, *d) for d in function(obj, fn, exe, wanted[name])]
    return out


def known() -> dict[tuple[int, str, str], str]:
    if not KNOWN.exists():
        return {}
    rows = [line.split("\t") for line in KNOWN.read_text().splitlines() if line and line[0] != "#"]
    return {(int(r[0], 16), r[1], r[2]): r[3] for r in rows}


def rows() -> dict[str, int]:
    """The functions this game's table has, with their addresses in it."""
    out: dict[str, int] = {}
    for line in (game.THIS.config / "hooks.tsv").read_text().splitlines():
        c = line.split("\t")
        if len(c) > 2 and not line.startswith("#"):
            out[c[1]] = int(c[0], 16)
    return out


def chosen(names: list[str]) -> dict[str, int]:
    """The functions to look at: the table's, or those named, by name or
    address, in the table or in src/ alone. A name that's neither is an
    error: a check that looked at nothing says nothing."""
    table = rows()
    if not names:
        return table
    import equivcheck       # which finds an object's functions by the addresses in their names
    written = {n: game.named(n) for n in equivcheck.objects() if equivcheck.ADDRESS_NAME.search(n)}
    every = {**{n: a for n, a in written.items() if a is not None}, **table}
    want = {f"{int(w, 16):08x}" if re.fullmatch(r"(0x)?[0-9a-fA-F]{1,8}", w) else w for w in names}
    out = {n: a for n, a in every.items() if n in want or f"{a:08x}" in want}
    if missing := want - set(out) - {f"{a:08x}" for a in out.values()}:
        raise SystemExit(f"no function of ours: {' '.join(sorted(missing))}")
    return out


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("names", nargs="*", type=names.old)
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--kind", choices=STRONG + WEAK)
    ap.add_argument("-j", type=int, default=8)
    args = ap.parse_args()
    if not fcompare.EXE.exists():
        raise SystemExit(f"tellcheck: {game.missing()}")
    wanted = chosen(args.names)
    objects = sorted(str(p) for p in OBJECTS.glob("*.obj"))
    found: list[Difference] = []
    with cf.ProcessPoolExecutor(args.j) as pool:
        for ds in pool.map(in_object, objects, [wanted] * len(objects)):
            found += ds
    kinds = (args.kind,) if args.kind else STRONG + WEAK if args.all else STRONG
    read = known()
    left = [d for d in found if d.kind in kinds and (d.addr, d.kind, d.place) not in read]
    for d in sorted(left, key=lambda d: (kinds.index(d.kind), d.addr, d.place)):
        print(f"{d.kind:7s} {d.addr:08x} {d.name} ({d.obj}): {d.place}: {d.original} in the original, {d.ours} in ours")
    counts = Counter(d.kind for d in left)
    print("tellcheck: " + (", ".join(f"{counts[k]} {k}" for k in kinds if counts[k]) or "nothing")
          + f", in {len({d.addr for d in left})} functions; {len(read)} read before")
    return 1 if left else 0


if __name__ == "__main__":
    sys.exit(main())
