#!/usr/bin/env python3
"""Compare in which order our functions that don't match add their floating-
point numbers, and where they round them, with the original's, without
running either (make floats-check).

  tools/floatcheck.py                 every row of hooks.tsv that compares as no match
  tools/floatcheck.py NAME|ADDRESS..  these functions only
  --out                               ours that are no match and in no row, instead
  --all                               also what only one side computes, in whatever order
  -j N                                processes (8)

(a + b) + c and a + (b + c) differ in the last bit, and so does a sum that was
stored to a float on its way. VC6 adds in an order of its own whatever the
parentheses say, keeps in the FPU what the source stores, and the original's
compiler was another. equivcheck's made-up numbers show it once in a thousand
runs; a unit that's moved by such a sum ends elsewhere after some minutes.

Each side's FPU is followed through the registers, the frame and the variables,
each way into a place by itself (up to some), and what it computes is kept as a
tree: what's added to what, and `r(...)` where it's stored to a float. A line is
the innermost value that's of the same terms on both sides, but by another tree:

  order   the terms, roundings and all, are the same, added otherwise
  round   a rounding that one side hasn't
  only    (--all) a value that the other side hasn't at all: other terms, or in
          a function that one side calls
  untold  (--all) a sum of three whose terms can't be told apart, so its order
          isn't known to be the same (it's counted without --all too)

What makes no difference is set aside: which of two is added to the other, a
sign taken in or out of a product, a division by a power of two, a double
rounding, a number times 0 or plus 0 (they're something for infinities), and
rounding an integer, some 256ths or their sums (a float has them exactly, up to
24 bits). Where a number comes from isn't always
known (`?`): two sums that may be the same by it aren't listed. So nothing said
proves little, and hand-check or equivcheck to the last bit is the proof.

Read the `only` lines too (they need --all): most are a value one side has under
another name or in a function it calls, but a rounding that's really missing can
end up there, when its terms aren't known to be the same (the camera's angle in
0x6057c0, which only `equivcheck.py --exact` showed).

What was read and is right goes into config/floatcheck.tsv: address, `*`, why.
"""
from __future__ import annotations

import argparse
import concurrent.futures as cf
import contextlib
import functools
import io
import itertools
import math
import os
import re
import struct
import sys
from collections import Counter, defaultdict
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

import capstone
from capstone import x86

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import constcheck  # noqa: E402
import fcompare  # noqa: E402
import game  # noqa: E402
import heavy  # noqa: E402
import names as ours  # noqa: E402
import tellcheck  # noqa: E402

KNOWN = game.CONFIG / "floatcheck.tsv"
M32 = 0xFFFFFFFF
WAYS_IN = 24                # how many states a place is looked at with
DEEP = 60                   # a tree deeper than that isn't followed on (a loop unrolled)
TO_INT = {"__ftol"}         # takes the FPU's top; the others by what they leave there

# A tree: ("c", number), ("v", variable), ("i", variable) an integer, ("+", a, b), ("*", a, b), ("/", a, b),
# ("-", a), ("r", a) rounded to a float, ("f", name, a...)
Tree = tuple[Any, ...]
UNKNOWN: Tree = ("v", "?")
LEAVES = ("c", "v", "i")


# --- trees, each in one form of several that are the same number ------------------

def negated(a: Tree) -> Tree:
    if a[0] == "c":
        return "c", -a[1]
    if a[0] == "-":
        return a[1]
    if a[0] == "+":
        return added(negated(a[1]), negated(a[2]))
    return "-", a


def power(c: float) -> bool:
    """Whether it's a power of two."""
    return c != 0 and math.isfinite(c) and abs(math.frexp(c)[0]) == 0.5


def small(a: Tree, room: int = 3) -> bool:
    """Whether it's some integers' sum, in halves or 256ths: a float has room for it."""
    if a[0] == "i":
        return True
    if a[0] == "c":
        return a[1] * 256 == int(a[1] * 256) if math.isfinite(a[1]) else False
    if a[0] == "-":
        return small(a[1], room)
    if a[0] == "*":
        return a[1][0] == "c" and power(a[1][1]) and small(a[2], room) or a[2][0] == "c" and power(a[2][1]) and small(a[1], room)
    return a[0] == "+" and room > 0 and small(a[1], room - 1) and small(a[2], room - 1)


def rounded(a: Tree) -> Tree:
    if a[0] in ("v", "i", "r"):             # (a variable of 8 bytes is a "v" of another name)
        return ("r", a) if a[0] == "v" and str(a[1]).endswith("d") else a
    if a[0] == "c":
        try:
            return "c", struct.unpack("<f", struct.pack("<f", a[1]))[0]
        except OverflowError:
            return "c", math.copysign(math.inf, a[1])
    if a[0] == "-":
        return negated(rounded(a[1]))
    if small(a):
        return a
    if a[0] == "*":                         # (a power of two moves the point, not the digits)
        for x, y in ((a[1], a[2]), (a[2], a[1])):
            if x[0] == "c" and power(x[1]):
                return times(x, rounded(y))
    return "r", a


def pair(op: str, a: Tree, b: Tree) -> Tree:
    return (op, a, b) if repr(a) <= repr(b) else (op, b, a)


def added(a: Tree, b: Tree) -> Tree:
    if a == ("c", 0.0):
        return b
    if b == ("c", 0.0):
        return a
    if a[0] == b[0] == "c":
        return "c", a[1] + b[1]
    if a == b:
        return times(a, ("c", 2.0))
    return pair("+", a, b)


def times(a: Tree, b: Tree) -> Tree:
    less = False
    if a[0] == "-":
        a, less = a[1], not less
    if b[0] == "-":
        b, less = b[1], not less
    if a[0] == b[0] == "c":
        return "c", a[1] * b[1] * (-1 if less else 1)
    if b[0] == "c":
        a, b = b, a
    if a[0] == "c":
        if a[1] < 0:
            a, less = ("c", -a[1]), not less
        if a[1] == 0:
            return a
        if a[1] == 1:
            return negated(b) if less else b
    out = pair("*", a, b)
    return negated(out) if less else out


def over(a: Tree, b: Tree) -> Tree:
    if b[0] == "c" and power(b[1]):
        return times(a, ("c", 1 / b[1]))
    less = (a[0] == "-") != (b[0] == "-")
    a, b = (x[1] if x[0] == "-" else x for x in (a, b))
    if a[0] == "c" and a[1] < 0:
        a, less = ("c", -a[1]), not less
    if a[0] == b[0] == "c" and b[1]:
        return "c", a[1] / b[1] * (-1 if less else 1)
    return negated(("/", a, b)) if less else ("/", a, b)


@functools.lru_cache(maxsize=200000)
def depth_of(t: Tree) -> int:
    return 0 if t[0] in LEAVES else 1 + max((depth_of(x) for x in t[1:] if isinstance(x, tuple)), default=0)


def shown(t: Tree) -> str:
    if t[0] == "c":
        return f"{t[1]:.9g}"
    if t[0] == "v":
        return str(t[1])
    if t[0] == "i":
        return f"int({t[1]})"
    if t[0] == "-":
        return "-" + shown(t[1])
    if t[0] == "r":
        inner = shown(t[1])
        return f"r{inner}" if inner.startswith("(") else f"r({inner})"
    if t[0] == "f":
        return f"{t[1]}({', '.join(shown(x) for x in t[2:])})"
    a, b = t[1:]
    if t[0] == "+" and b[0] == "+" and a[0] != "+":     # what's added first, first
        a, b = b, a
    if t[0] == "+" and b[0] == "-":
        return f"({shown(a)} - {shown(b[1])})"
    if t[0] == "+" and a[0] == "-":
        return f"({shown(b)} - {shown(a[1])})"
    return f"({shown(a)} {t[0]} {shown(b)})"


def parts(t: Tree) -> list[Tree]:
    out, todo = [], [t]
    while todo:
        x = todo.pop()
        if x[0] not in LEAVES:
            out.append(x)
            todo += [y for y in x[1:] if isinstance(y, tuple)]
    return out


@functools.lru_cache(maxsize=200000)
def terms(t: Tree, rounds: bool) -> Tree:
    """A tree without the order of its sums and products; without its roundings too, unless `rounds`."""
    if t[0] in LEAVES:
        return t
    if t[0] == "r":
        inner = terms(t[1], rounds)
        return ("r", inner) if rounds else inner
    if t[0] in "+*":
        out: list[Tree] = []
        for x in t[1:]:
            y = terms(x, rounds)
            out += y[1] if y[0] == t[0] else [y]
        return t[0], tuple(sorted(out, key=repr))
    if t[0] == "-" and t[1][0] == "r" and not rounds:       # (the sign goes into what was rounded)
        return terms(negated(t[1][1]), rounds)
    return tuple(terms(x, rounds) if isinstance(x, tuple) else x for x in t)


@functools.lru_cache(maxsize=200000)
def blank(t: Tree) -> Tree:
    """A tree with its variables left open."""
    if t[0] in ("v", "i"):
        return ("?",)
    if t[0] in "+*":
        return (t[0], *sorted((blank(x) for x in t[1:]), key=repr))
    return tuple(blank(x) if isinstance(x, tuple) else x for x in t)


def may_be(a: Tree, b: Tree) -> bool:
    """Whether two trees may be the same, by what isn't known: a variable, or the object that it's in."""
    if a == b:
        return True
    if a[0] in ("v", "i") and a[0] == b[0]:
        return "?" in (a[1], b[1]) or a[1][0] in "+?" and b[1][0] in "+?"
    if a[0] != b[0] or len(a) != len(b):
        return False
    if a[0] in "+*":
        return may_be(a[1], b[1]) and may_be(a[2], b[2]) or may_be(a[1], b[2]) and may_be(a[2], b[1])
    return all(may_be(x, y) if isinstance(x, tuple) else x == y for x, y in zip(a[1:], b[1:]))


def untold(t: Tree) -> bool:
    """Whether another order of a sum (or product) of three and more would look the same: its last term may be
    one of the others."""
    if t[0] not in ("+", "*"):
        return False
    sides = [(x, y) for x, y in ((t[1], t[2]), (t[2], t[1])) if x[0] == t[0] and y[0] != t[0]]
    return any(may_be(y, z) for x, y in sides for z in x[1:] if y[0] != "c")


# --- one side ---------------------------------------------------------------------

@dataclass(frozen=True)
class Whole:
    """An integer or a pointer: what it's called, and the variable it was loaded from."""
    text: str
    place: str = "?"
    plus: int = 0
    fixed: bool = False         # an address: plus is all of it


Held = "Whole | Tree"


@dataclass
class State:
    stack: tuple[Tree, ...] = ()
    regs: dict[str, Any] = field(default_factory=dict)
    memory: dict[str, Any] = field(default_factory=dict)       # the frame and the variables, by what they're called

    def copy(self) -> State:
        return State(self.stack, dict(self.regs), dict(self.memory))

    def key(self) -> object:
        """What tells it from another: the numbers, and which variables the integers are."""
        return self.stack, *(frozenset((k, (v.place, v.fixed, v.plus if v.fixed else 0) if isinstance(v, Whole) else v)
                                       for k, v in what.items()) for what in (self.regs, self.memory))


@dataclass
class Side:
    trees: dict[Tree, int] = field(default_factory=dict)    # every value, with where it's first used
    leaves_one: bool = False                                # a number is in the FPU at the end


CONDITIONAL = re.compile(r"j(?!mp)\w+|loop\w*")
SIMPLE = {"fsqrt": "sqrt", "fsin": "sin", "fcos": "cos", "fabs": "abs", "frndint": "round", "f2xm1": "2^x-1"}
CONSTANTS = {"fld1": 1.0, "fldz": 0.0, "fldpi": math.pi, "fldl2e": math.log2(math.e), "fldln2": math.log(2),
             "fldl2t": math.log2(10), "fldlg2": math.log10(2)}
IGNORED = ("fnstsw", "fstsw", "fldcw", "fnstcw", "fstcw", "fnclex", "fclex", "fwait", "wait", "ffree", "fninit", "fincstp",
           "fdecstp", "fxam", "fnop")


def read(code: bytes, base: int, names: constcheck.Names, constant: constcheck.Constant,
         leaves: "Leaves" = lambda to: None) -> Side:
    """The code followed, each block after those that lead to it, with every
    state they leave (a loop's body once)."""
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    listing = list(md.disasm(code, base))
    if not any(ins.mnemonic.startswith("f") for ins in listing):
        return Side()
    index = {ins.address: k for k, ins in enumerate(listing)}
    starts = {listing[0].address} if listing else set()
    for k, ins in enumerate(listing):
        if ins.mnemonic == "jmp" or CONDITIONAL.fullmatch(ins.mnemonic) or ins.mnemonic.startswith("ret"):
            if k + 1 < len(listing):
                starts.add(listing[k + 1].address)
            if ins.operands and ins.operands[0].type == x86.X86_OP_IMM and ins.operands[0].imm in index:
                starts.add(ins.operands[0].imm)
    order = sorted(starts)
    blocks: dict[int, list[capstone.CsInsn]] = {}
    after: dict[int, list[int]] = {}
    for n, at in enumerate(order):
        end = index[order[n + 1]] if n + 1 < len(order) else len(listing)
        blocks[at] = listing[index[at]:end]
        last = blocks[at][-1]
        to = [last.operands[0].imm] if last.operands and last.operands[0].type == x86.X86_OP_IMM \
            and (last.mnemonic == "jmp" or CONDITIONAL.fullmatch(last.mnemonic)) and last.operands[0].imm in blocks | dict.fromkeys(order) else []
        if last.mnemonic != "jmp" and not last.mnemonic.startswith("ret") and n + 1 < len(order):
            to.append(order[n + 1])
        after[at] = to
    out = Side()
    done: set[int] = set()
    waiting: dict[int, list[list[State]]] = defaultdict(list)       # by the block that they come from
    slots = {at: {f"ebp{op.mem.disp:+x}" for ins in block for op in ins.operands
                  if op.type == x86.X86_OP_MEM and op.mem.base == x86.X86_REG_EBP and not op.mem.index}
             for at, block in blocks.items()}

    @functools.lru_cache(maxsize=None)
    def wanted(at: int) -> set[str]:
        """The frame's slots that a block, or one after it, touches."""
        reached, todo_ = {at}, [at]
        while todo_:
            for t in after[todo_.pop()]:
                if t not in reached:
                    reached.add(t)
                    todo_.append(t)
        return set().union(*(slots[t] for t in reached))

    for first in order:             # (a switch's cases are nobody's: each its own beginning)
        if first in done:
            continue
        seen: set[int] = set()
        way: list[int] = []
        todo: list[tuple[int, bool]] = [(first, False)]
        while todo:
            at, left = todo.pop()
            if left:
                way.append(at)
            elif at not in seen and at not in done:
                seen.add(at)
                todo.append((at, True))
                todo += [(t, False) for t in after[at]]
        for at in reversed(way):
            done.add(at)
            states: dict[object, State] = {}
            for each in itertools.zip_longest(*waiting.pop(at, []) or [[State(regs={"ecx": Whole("this")})]]):
                for s in each:
                    if s is not None:
                        s.memory = {k: v for k, v in s.memory.items() if not k.startswith("ebp") or k in wanted(at)}
                        states.setdefault(s.key(), s)
            kept = list(states.values())[:WAYS_IN]
            for s in kept:
                follow(blocks[at], s, base, names, constant, leaves, out)
            for to_ in after[at]:
                if to_ not in done:
                    waiting[to_].append([s.copy() for s in kept])
    return out


Leaves = Any        # Callable[[str], bool | None]: whether a function leaves a number in the FPU


def follow(block: list[capstone.CsInsn], s: State, base: int, names: constcheck.Names, constant: constcheck.Constant,
           leaves: Leaves, out: Side) -> None:
    def place(ins: capstone.CsInsn, op: Any) -> tuple[str, str]:
        """(what the memory is called here, what variable that is for both sides)"""
        m = op.mem
        fixed = names(ins.address - base + ins.disp_offset, m.disp & M32, False) if ins.disp_size == 4 else None
        by = ins.reg_name(m.base) if m.base else ""
        if fixed:
            if m.index or by:
                return f"{fixed}[{ins.address:x}]", "?"
            return fixed, fixed
        if m.index:
            return f"[{ins.address:x}]", "?"
        if by == "ebp":
            return f"ebp{m.disp:+x}", f"arg{m.disp:x}" if m.disp >= 8 else "?"
        if by == "esp" or not by:
            return f"[{ins.address:x}]", "?"
        held = s.regs.get(by)
        if not isinstance(held, Whole):
            return f"[{ins.address:x}]", "?"
        if held.fixed:
            at = held.plus + m.disp & M32
            return f"{at:08x}", f"{at:08x}"
        if held.text.startswith("ebp"):
            return f"ebp{held.plus + m.disp:+x}", "?"
        return f"{held.text}{held.plus + m.disp:+x}", f"+{held.plus + m.disp:x}"

    def loaded(ins: capstone.CsInsn, op: Any) -> Any:
        """What's in memory, as it was put there; a Whole if nothing's known of it."""
        called, what = place(ins, op)
        if called in s.memory:
            return s.memory[called]
        return Whole(f"[{called}]", what)

    def number(ins: capstone.CsInsn, op: Any) -> Tree:
        """A float or a double from memory."""
        if op.type == x86.X86_OP_REG:
            return top(int(ins.reg_name(op.reg)[3:-1] or 0) if "(" in ins.reg_name(op.reg) else 0)
        if ins.disp_size == 4 and not op.mem.base and not op.mem.index:
            data = constant(ins.address - base + ins.disp_offset, op.mem.disp, op.size)
            if data is not None and len(data) == op.size and op.size in (4, 8):
                return "c", struct.unpack("<f" if op.size == 4 else "<d", data)[0]
        v = loaded(ins, op)
        if isinstance(v, Whole):
            return "v", v.place + ("d" if op.size == 8 and v.place != "?" else "")
        return v

    def integer(ins: capstone.CsInsn, op: Any) -> Tree:
        v = loaded(ins, op)
        return ("i", v.place) if isinstance(v, Whole) else ("i", "?")

    def use(t: Tree, at: int) -> None:
        todo = [t]
        while todo:
            x = todo.pop()
            if x[0] in LEAVES or x in out.trees:
                continue
            out.trees[x] = at
            todo += [y for y in x[1:] if isinstance(y, tuple)]

    def top(i: int) -> Tree:
        return s.stack[-1 - i] if i < len(s.stack) else UNKNOWN

    def put(i: int, t: Tree) -> None:
        if i < len(s.stack):
            k = len(s.stack) - 1 - i
            s.stack = (*s.stack[:k], t if depth_of(t) < DEEP else UNKNOWN, *s.stack[k + 1:])

    def push(t: Tree) -> None:
        s.stack = (*s.stack, t if depth_of(t) < DEEP else UNKNOWN)

    def pop() -> None:
        s.stack = s.stack[:-1]

    def register(ins: capstone.CsInsn, op: Any) -> str:
        name = ins.reg_name(op.reg)
        return tellcheck.LOW.get(name, name)

    def st(ins: capstone.CsInsn, op: Any) -> int:
        found = re.search(r"\d", ins.reg_name(op.reg))
        return int(found[0]) if found else 0

    for ins in block:
        name: str = ins.mnemonic
        ops = ins.operands
        at = ins.address
        if name.startswith("f") or name == "wait":
            if name in IGNORED:
                continue
            if name in CONSTANTS:
                push(("c", CONSTANTS[name]))
            elif name == "fld":
                push(number(ins, ops[0]))
            elif name == "fild":
                push(integer(ins, ops[0]))
            elif name in ("fst", "fstp"):
                t = top(0)
                if ops[0].type == x86.X86_OP_MEM:
                    use(t, at)
                    called, what = place(ins, ops[0])
                    s.memory[called] = rounded(t) if ops[0].size == 4 else t
                else:
                    put(st(ins, ops[0]), t)
                if name == "fstp":
                    pop()
            elif name in ("fist", "fistp"):
                use(top(0), at)
                s.memory[place(ins, ops[0])[0]] = Whole(f"int{at:x}")
                if name == "fistp":
                    pop()
            elif name == "fxch":
                i = st(ins, ops[-1]) if ops else 1
                a, b = top(0), top(i)
                put(0, b)
                put(i, a)
            elif name == "fchs":
                put(0, negated(top(0)))
            elif name in SIMPLE:
                put(0, ("f", SIMPLE[name], top(0)))
            elif name == "fsincos":
                a = top(0)
                put(0, ("f", "sin", a))
                push(("f", "cos", a))
            elif name == "fptan":
                put(0, ("f", "tan", top(0)))
                push(("c", 1.0))
            elif name in ("fpatan", "fyl2x", "fyl2xp1"):
                a, b = top(1), top(0)
                pop()
                put(0, ("f", name[1:], a, b))
            elif name in ("fprem", "fprem1", "fscale"):
                put(0, ("f", name[1:], top(0), top(1)))
            elif name.startswith(("fcom", "fucom", "ftst", "ficom")):
                use(top(0), at)
                if name.startswith("ficom"):
                    use(integer(ins, ops[0]), at)
                elif name != "ftst":
                    use(number(ins, ops[-1]) if ops else top(1), at)
                for _ in range(2 if name.endswith("pp") else name.endswith("p")):
                    pop()
            elif match := re.fullmatch(r"f(i?)(add|sub|subr|mul|div|divr)(p?)", name):
                whole, what_, pops = match.groups()
                to = 0
                if ops and ops[0].type == x86.X86_OP_MEM:
                    b = integer(ins, ops[0]) if whole else number(ins, ops[0])
                elif pops:
                    to = st(ins, ops[0]) if ops else 1
                    b = top(0)
                elif len(ops) == 2:
                    to = st(ins, ops[0])
                    b = top(st(ins, ops[1]))
                else:
                    b = top(st(ins, ops[0])) if ops else top(1)
                a = top(to)
                if what_.endswith("r"):
                    a, b = b, a
                put(to, added(a, b) if what_ == "add" else added(a, negated(b)) if what_.startswith("sub")
                    else times(a, b) if what_ == "mul" else over(a, b))
                if pops:
                    pop()
            else:
                s.stack = ()
            continue
        if name == "call":
            called_ = ""
            if ops[0].type == x86.X86_OP_IMM:
                called_ = names(at - base + 1, ops[0].imm & M32, True) or ""
            one = leaves(called_)
            if called_ and one is None:         # it takes the top (the C runtime's __ftol)
                use(top(0), at)
                pop()
            elif one:
                push(("v", "?"))
            for reg in ("eax", "ecx", "edx"):
                s.regs[reg] = Whole(f"{reg}{at:x}")
            continue
        if name.startswith("ret"):
            if s.stack:
                use(top(0), at)
                out.leaves_one = True
            continue
        if name in ("mov", "movzx", "movsx") and ops:
            v: Any = Whole(f"u{at:x}")
            if ops[1].type == x86.X86_OP_IMM:
                fixed = names(at - base + ins.imm_offset, ops[1].imm & M32, False) if ins.imm_size == 4 else None
                n = ops[1].imm & M32
                if fixed and fixed[0] != "?":
                    v = Whole(fixed, "?", int(fixed, 16), True)
                elif fixed is None and ops[1].size == 4:        # it may be a float's bits
                    v = "c", struct.unpack("<f", struct.pack("<I", n))[0]
            elif ops[1].type == x86.X86_OP_REG:
                v = s.regs.get(register(ins, ops[1]), v) if ops[1].size == 4 else v
            elif ops[1].type == x86.X86_OP_MEM:
                if ops[1].size == 4 or name != "mov":
                    v = loaded(ins, ops[1])
                    data = constant(at - base + ins.disp_offset, ops[1].mem.disp, 4) if ins.disp_size == 4 \
                        and not ops[1].mem.base and not ops[1].mem.index and ops[1].size == 4 else None
                    if data is not None and len(data) == 4:
                        v = "c", struct.unpack("<f", data)[0]
            if ops[0].type == x86.X86_OP_REG:
                reg = register(ins, ops[0])
                s.regs[reg] = v if ops[0].size == 4 else Whole(f"u{at:x}", v.place if isinstance(v, Whole) else "?") \
                    if ops[1].type != x86.X86_OP_MEM else Whole(f"u{at:x}", place(ins, ops[1])[1])
            elif ops[0].type == x86.X86_OP_MEM:
                s.memory[place(ins, ops[0])[0]] = v if ops[0].size == 4 else Whole(f"u{at:x}")
        elif name == "lea":
            m = ops[1].mem
            by = ins.reg_name(m.base) if m.base else ""
            fixed = names(at - base + ins.disp_offset, m.disp & M32, False) if ins.disp_size == 4 else None
            held = s.regs.get(by)
            to_reg = register(ins, ops[0])
            if m.index or fixed or not by or by == "esp":
                s.regs[to_reg] = Whole(f"u{at:x}")
            elif by == "ebp":
                s.regs[to_reg] = Whole("ebp", "?", m.disp)
            elif isinstance(held, Whole):
                s.regs[to_reg] = Whole(held.text, "?", held.plus + m.disp, held.fixed)
            else:
                s.regs[to_reg] = Whole(f"u{at:x}")
        elif name in ("add", "sub") and ops[0].type == x86.X86_OP_REG and ops[1].type == x86.X86_OP_IMM and ops[0].size == 4 \
                and isinstance(held := s.regs.get(register(ins, ops[0])), Whole):
            by_ = ops[1].imm * (1 if name == "add" else -1)
            s.regs[register(ins, ops[0])] = Whole(held.text, "?", held.plus + by_, held.fixed)
        elif name == "xor" and ops[0].type == ops[1].type == x86.X86_OP_REG and ops[0].reg == ops[1].reg:
            s.regs[register(ins, ops[0])] = "c", 0.0
        elif name == "and" and ops[0].type == x86.X86_OP_REG and isinstance(held := s.regs.get(register(ins, ops[0])), Whole):
            s.regs[register(ins, ops[0])] = Whole(f"u{at:x}", held.place)       # some bits of it
        elif name in ("push", "cmp", "test", "nop") or CONDITIONAL.fullmatch(name) or name == "jmp":
            pass
        elif ops and ops[0].type == x86.X86_OP_REG:
            s.regs[register(ins, ops[0])] = Whole(f"u{at:x}")
        elif ops and ops[0].type == x86.X86_OP_MEM:
            s.memory[place(ins, ops[0])[0]] = Whole(f"u{at:x}")


# --- both, beside each other --------------------------------------------------------

@dataclass(frozen=True)
class Difference:
    addr: int
    name: str
    where: str
    kind: str           # order, round, only
    side: str           # which one has it: "the original", "ours"
    at: int
    tree: Tree
    other: Tree | None

    def __str__(self) -> str:
        a, b = shown(self.tree), "" if self.other is None else shown(self.other)
        said = ""
        if self.other is not None:          # what's the same in both, by a letter
            for letter in "ABCDEFGH":
                common = max((x for t in parts(self.tree) if len(x := shown(t)) > 24 and x in a and x in b), key=len, default="")
                if not common:
                    break
                a, b = a.replace(common, letter), b.replace(common, letter)
                said += f"\n      {letter}: {common if len(common) < 100 else common[:97] + '...'}"
        head = f"{self.kind:5s} {self.addr:08x} {self.name} ({self.where}), {self.side} at {self.at:x}: {a}"
        return head + (f"\n  the other: {b}{said}" if b else "")


def compared(addr: int, name: str, where: str, a: Side, b: Side) -> list[Difference]:
    """a: the original's, b: ours."""
    out: list[Difference] = []
    paired: set[Tree] = set()
    for side, one, two in (("the original", a, b), ("ours", b, a)):
        shapes: dict[Tree, list[Tree]] = defaultdict(list)
        strict: dict[Tree, Tree] = {}
        loose: dict[Tree, Tree] = {}
        for t in two.trees:
            shapes[blank(t)].append(t)
            if t[0] != "r":
                strict.setdefault(terms(t, True), t)
                loose.setdefault(terms(t, False), t)

        def has(t: Tree) -> bool:
            return t[0] in LEAVES or t in two.trees or any(may_be(t, x) for x in shapes.get(blank(t), ()))

        lacks = {t for t in one.trees if t[0] not in "r-" and not has(t)}
        said: set[Tree] = set()
        for t in sorted(lacks, key=depth_of):
            inner = [t]
            within = False
            while inner:
                x = inner.pop()
                for y in x[1:]:
                    if isinstance(y, tuple) and y[0] not in LEAVES:
                        within = within or y in said
                        inner.append(y)
            if within:
                said.add(t)
                continue
            other = strict.get(terms(t, True))
            kind = "order"
            if other is None:
                other, kind = loose.get(terms(t, False)), "round"
            if other is not None:
                said.add(t)
                if t in paired:
                    continue
                paired.add(other)
            elif any(isinstance(x, tuple) and x in lacks for x in t[1:]):
                continue                    # (what it's made of is listed)
            out.append(Difference(addr, name, where, kind if other is not None else "only", side, one.trees[t], t, other))
    for t in a.trees:
        if untold(t):
            out.append(Difference(addr, name, where, "untold", "the original", a.trees[t], t, None))
    # what's within such a pair is explained by it
    within_one = {x for d in out if d.other is not None for t in (d.tree, d.other) for x in parts(t)}
    return [d for d in out if d.other is not None or d.kind == "untold" or d.tree not in within_one]


@functools.lru_cache(maxsize=None)
def leaves_there(addr: int) -> bool:
    """Whether one of the original's functions leaves a number in the FPU, by its ends."""
    exe = constcheck.original()
    if addr not in exe.sizes or addr >= exe.code_end:
        return False
    return read(exe.read(addr, tellcheck.whole_size(addr)), addr, *constcheck.names_there(addr)).leaves_one


@functools.lru_cache(maxsize=1)
def takes() -> frozenset[int]:
    """__ftol and its like, which take the FPU's top."""
    exe = constcheck.original()
    return frozenset(a for n in TO_INT for a in exe.addresses(n))


@functools.lru_cache(maxsize=None)
def there(addr: int) -> Side:
    def leaves(to: str) -> bool | None:
        if not re.fullmatch("[0-9a-f]{8}", to):
            return False
        n = int(to, 16)
        return None if n in takes() else leaves_there(n)
    return read(constcheck.original().read(addr, tellcheck.whole_size(addr)), addr, *constcheck.names_there(addr), leaves)


def function(obj: fcompare.Coff, fn: fcompare.Function, addr: int, name: str, where: str) -> list[Difference]:
    a = there(addr)
    if not a.trees:
        return []
    ours = {fcompare.plain(f.name): f for f in obj.functions()}

    def leaves(to: str) -> bool | None:
        if to.startswith("?"):
            if to[1:] in TO_INT or to[1:].lstrip("_") == "ftol":
                return None
            f = ours.get(to[1:])
            return f is not None and f != fn and read(obj.sections[f.sec - 1].data[f.start:f.end], 0,
                                                      *constcheck.names_here(obj, f, frozenset())).leaves_one
        if not re.fullmatch("[0-9a-f]{8}", to):
            return False
        n = int(to, 16)
        return None if n in takes() else leaves_there(n)
    b = read(obj.sections[fn.sec - 1].data[fn.start:fn.end], 0, *constcheck.names_here(obj, fn, frozenset()), leaves)
    return compared(addr, name, where, a, b)


def in_object(path: str, wanted: dict[str, int], out_of: bool) -> list[Difference]:
    obj = fcompare.Coff(path)
    exe = constcheck.original()
    found: list[Difference] = []
    if out_of:
        import hooktable
        wanted = {n: a for a, n, match in hooktable.compared(Path(path)) if not match and n not in wanted}
    for fn in obj.functions():
        name = fcompare.plain(fn.name)
        if name not in wanted:
            continue
        with contextlib.redirect_stdout(io.StringIO()):     # it prints its verdict
            verdict = fcompare.compare(obj, fn, exe, wanted[name])
        if verdict != "match":
            found += function(obj, fn, wanted[name], name, Path(path).stem)
    return found


def known() -> set[int]:
    if not KNOWN.exists():
        return set()
    return {int(line.split("\t")[0], 16) for line in KNOWN.read_text().splitlines() if line and line[0] != "#"}


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("names", nargs="*", type=ours.old)
    ap.add_argument("--out", action="store_true")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("-j", type=int, default=8)
    args = ap.parse_args()
    heavy.take("floatcheck", args.j)
    if not fcompare.EXE.exists():
        raise SystemExit(f"floatcheck: {game.missing()}")
    wanted = tellcheck.chosen(args.names)
    objects = sorted(str(p) for p in tellcheck.OBJECTS.glob("*.obj"))
    found: list[Difference] = []
    with cf.ProcessPoolExecutor(args.j) as pool:
        for ds in pool.map(in_object, objects, [wanted] * len(objects), [args.out] * len(objects)):
            found += ds
    read_before = known()
    left = sorted({(d.addr, d.name, d.at, str(d)): d for d in found
                   if (args.all or d.kind in ("order", "round")) and d.addr not in read_before}.items())
    for _, d in left:
        print(d)
    counts = Counter(d.kind for _, d in left)
    print("floatcheck: " + (", ".join(f"{n} {k}" for k, n in sorted(counts.items())) or "nothing")
          + f", in {len({d.addr for _, d in left})} functions; {len(read_before)} read before")
    if not args.all:
        print(f"floatcheck: {len({d.addr for d in found if d.kind == 'untold'})} functions with sums whose terms "
              "can't be told apart (--all)")
    return 1 if left else 0


if __name__ == "__main__":
    sys.exit(main())
