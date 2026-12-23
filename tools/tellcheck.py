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
  call    a function that only one side calls (weak: an inline one)
  number  a constant only one side has (weak)
  field   bytes of an object that only one side reads or writes (weak)

Values known to have no sign (widened from a byte or word, masked) count the
same by either jump or shift. It's a list to read, not a verdict: the
compilers order and share code differently, and the following goes wrong where
paths meet. What was read and is right goes into config/tellcheck.tsv
(Lost Souls': config/lostsouls/tellcheck.tsv) with its reason: address, kind,
place, why. The weak kinds are listed with --all or --kind.
"""
from __future__ import annotations

import argparse
import concurrent.futures as cf
import contextlib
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

STRONG = ("jump", "zero", "extend", "shift", "divide", "slot", "string", "lost", "ret")
WEAK = ("call", "number", "field")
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


@dataclass
class Told:
    """What one side's code says: kind -> place -> the ways it was treated."""
    ways: dict[str, dict[str, Counter[str]]] = field(default_factory=lambda: defaultdict(lambda: defaultdict(Counter)))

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
        return f"+{m.disp:#x}" if m.disp >= 4 else "", None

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
        for i, op in enumerate(ops):
            if op.type == x86.X86_OP_MEM and name != "lea" and not name.startswith("nop"):
                place, at = memory(ins, op)
                if place.startswith("+") and name != "call":
                    writes = i == 0 and name.startswith(("mov", "add", "sub", "or", "and", "inc", "dec", "fst", "xor"))
                    for b in range(op.size):
                        out.add("field", f"+{op.mem.disp + b:#x}", "written" if writes else "read")
            elif op.type == x86.X86_OP_IMM and not ins.group(x86.X86_GRP_BRANCH_RELATIVE):
                v = op.imm & 0xFFFFFFFF
                sp = ops[0].type == x86.X86_OP_REG and ins.reg_name(ops[0].reg) in ("esp", "ebp")
                # (masks are cut to bytes, sums folded, by either compiler as it likes)
                if (ins.imm_size != 4 or address(off + ins.imm_offset, v, False) is None) \
                        and not sp and name in ("mov", "push", "cmp", "imul"):
                    out.add("number", f"{v:#x}", "there")
        if name in ("cmp", "test"):
            same = name == "test" and ops[0].type == ops[1].type == x86.X86_OP_REG and ops[0].reg == ops[1].reg
            number = ops[1].imm if ops[1].type == x86.X86_OP_IMM else 0 if same else None
            values = [value(ins, ops[0])] + ([] if same or ops[1].type == x86.X86_OP_IMM else [value(ins, ops[1])])
            compared = ("cmp" if name == "cmp" or same else "test", values, number, ops[0].size)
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
                                       moved=True)
                else:
                    v = regs.get(full, NOTHING)
                    other = value(ins, ops[1]) if len(ops) > 1 else NOTHING
                    stays = name in ("add", "inc", "shl", "imul", "or") and v.unsigned and (
                        len(ops) < 2 or other.unsigned or ops[1].type == x86.X86_OP_IMM and ops[1].imm >= 0)
                    regs[full] = Value(v.place if v.place != "0" else other.place, stays,
                                       moved=name in ("add", "sub", "inc", "dec"))
                # its flags: compared with 0
                compared = None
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

    for kind in STRONG + WEAK:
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
            elif kind in ("slot", "string", "call", "field"):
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


# --- both sides' addresses by the original's -------------------------------------

def function(obj: fcompare.Coff, fn: fcompare.Function, exe: fcompare.Exe, addr: int) -> list[tuple[str, str, str, str]]:
    sec = obj.sections[fn.sec - 1]
    code = sec.data[fn.start:fn.end]
    size = exe.sizes.get(addr) or len(code)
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
    for side, only in (a, whole - mine_too), (b, mine_too - pointed):
        for t in only - {""}:
            side.add("string", t, "there")
    out = differences(a, b)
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


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("names", nargs="*")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--kind", choices=STRONG + WEAK)
    ap.add_argument("-j", type=int, default=8)
    args = ap.parse_args()
    if not fcompare.EXE.exists():
        raise SystemExit(f"tellcheck: {game.missing()}")
    wanted = rows()
    if args.names:
        wanted = {n: a for n, a in wanted.items() if n in args.names or f"{a:08x}" in args.names}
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
