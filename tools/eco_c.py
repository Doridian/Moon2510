#!/usr/bin/env python3
"""The game's compiled scripts (.eco) translated to C, for the port (make eco-c).

  eco_c.py FILE.eco [-o OUT.c]      one script
  eco_c.py all [-o DIR]             every script the game loads (where two
                                    archives hold one, the copy the index
                                    keeps), into build/eco/ (the archive's
                                    paths, .c for .eco), eco.h beside them
  eco_c.py check                    all, and every file compiled by cc
                                    (-std=c99 -Wall -Werror), make eco-c
  eco_c.py test [-j N] [--seeds N]  each script's translation against its
                                    original code (make eco-c-test, below)

A script is i386 code from a small compiler: 25 instructions in 70
forms, every memory operand the variables (`[esi + n]`, the copy's words
below them at `[esi - n]`) or the function's frame (`[ebp - n]`, its
arguments at `[ebp + n]`), never a computed address (docs/SCRIPTS.md,
"Entering a script"). So it translates instruction by instruction to C
that a compiler checks, with nothing of the machine left but its words:

- Every function is entered by `push ebp; mov ebp, esp` and its stack is
  as deep at each instruction whichever way it's reached; the frame's
  words, locals and pushes alike, become an array `s`, word n at
  `[ebp - 4n]`. A native or a script function called takes its arguments
  from the top of it, first argument last pushed, and pops them.
- `esi` (the variables), `ebx` (the owner) and `edi` (the loop budget)
  are the script's functions' shared registers: a context they all get.
  `eax`, `ecx` and `edx` are each function's own, and must be set before
  they're read on every path (a call sets `eax` and clobbers the others).
- A conditional jump's condition comes from the instruction before it
  that sets the flags, with no jump target between them.
- Words are `eco_word`, an integer as wide as a pointer: a string, an
  object or a variable's address fits in one in the port. Arithmetic is
  32-bit, as the original's, sign-extended back (`ECO_I32`).
- A native is called through `eco_native(index, argc, argv)`, by its
  registration index (docs/SCRIPTS.md); its argument count is its
  registration's, plus the hidden owner for flag 0, except the
  compiler's six helpers, which take one.

`test` builds tools/eco_c_harness.c 32-bit for each script with its
translation, and maps the script's original code at a fixed address with
its relocations applied, its native calls going to stubs. It plays every
state, event and slot both ways from the same variables and arguments,
with fake natives that answer small numbers from a seed and the calls
before, so that comparisons go both ways, and compares the natives
called, with what (a string or a variable's address by its offset), the
answer and the variables after, for each of a few seeds. A division that
faults faults both ways. The port's own machine for the scripts' code
(port/runtime/eco_machine.h) plays the same beside them.

The C is made from the player's own files and stays out of the repository
like them: it goes to build/eco/ (ignored). eco.h, which declares what
the C needs from the port's runtime, is written beside it.
"""
from __future__ import annotations

import argparse
import os
import re
import shutil
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass, field
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import eco  # noqa: E402
import game  # noqa: E402
import wd  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
OUT = game.THIS.build / "eco"
# The compiler's helpers: registered with flag 0 and one argument, but they
# take only that one (docs/SCRIPTS.md, "Registration").
HELPERS = {"e2150": {0x547AC0, 0x6D1DD0, 0x6D1E00, 0x6D1E30, 0x6D1E60, 0x6D1ED0},
           "lostsouls": {0x6CCD70, 0x6E8010, 0x6E8040, 0x6E8070, 0x6E80A0, 0x6E8100}}[game.NAME]
REGS = ("eax", "ebx", "ecx", "edx", "esi", "edi", "ebp", "esp")
SHARED = ("ebx", "esi", "edi")      # in the context
OWN = ("eax", "ecx", "edx")         # each function's

HEADER = """\
/* What the scripts translated by tools/eco_c.py need from the runtime.
   Generated; the runtime that defines these is the port's. */
#ifndef ECO_H
#define ECO_H
#include <stdint.h>

typedef intptr_t eco_word;

/* esi, ebx and edi: the variables, the owner, the loop budget */
typedef struct eco_ctx {
    eco_word *esi;
    eco_word ebx;
    eco_word edi;
} eco_ctx;

/* A word as the original's 32-bit arithmetic leaves it */
#define ECO_I32(x) ((eco_word)(int32_t)(uint32_t)(x))
#define ECO_U32(x) ((uint32_t)(x))

/* Native n, by its registration index, with argc arguments, first first */
eco_word eco_native(int index, int argc, const eco_word *argv);

/* Division as the processor's: a quotient and a remainder; the original
   faults on a zero divisor or an overflow, the runtime decides */
void eco_idiv(eco_word *eax, eco_word *edx, eco_word divisor);
void eco_div(eco_word *eax, eco_word *edx, eco_word divisor);

/* A function the engine calls: a state, an event or a slot, with the
   variables and the engine's arguments */
typedef eco_word (*eco_entry)(eco_word *vars, const eco_word *args);

typedef struct eco_slot {
    eco_entry code;          /* or 0 */
    uint32_t descriptor;     /* an offset in the strings, or 0 */
} eco_slot;

typedef struct eco_script {
    uint32_t variables;      /* bytes, as the file has them: header / 4 words */
    const char *strings;
    uint32_t strings_size;
    int states_count;
    const eco_entry *states;
    int slots_count;
    const eco_slot *slots;
    int events_count;
    const eco_entry *events;
} eco_script;

#endif
"""


class TranslateError(Exception):
    pass


@dataclass
class Op:
    kind: str               # reg, imm, mem
    reg: str = ""
    value: int = 0          # imm, or mem's displacement


OPERAND = re.compile(r"(?:dword ptr )?\[(\w+)(?: ([+-]) (0x[0-9a-f]+|\d+))?\]$")


def operand(text: str) -> Op:
    text = text.strip()
    if text in REGS:
        return Op("reg", text)
    if m := OPERAND.match(text):
        disp = int(m.group(3), 0) if m.group(3) else 0
        return Op("mem", m.group(1), -disp if m.group(2) == "-" else disp)
    try:
        return Op("imm", value=int(text, 0))
    except ValueError:
        raise TranslateError(f"operand {text!r}") from None


@dataclass
class Ins:
    addr: int
    size: int
    mnemonic: str
    ops: list[Op]
    native: int | None = None      # a native call's registration index
    string: int | None = None      # an immediate that is a string's offset

    @property
    def end(self) -> int:
        return self.addr + self.size


def decode(s: eco.Script) -> dict[int, Ins]:
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    calls = {off - 1: idx for off, idx in s.native_relocs}
    strings = set(s.string_relocs)
    out: dict[int, Ins] = {}
    for i in md.disasm(s.code, 0):
        ops = [operand(t) for t in i.op_str.split(",")] if i.op_str else []
        ins = Ins(i.address, i.size, i.mnemonic, ops, calls.get(i.address))
        imm = next((o for o in range(i.address + 1, i.address + i.size - 3) if o in strings), None)
        if imm is not None:
            ins.string = int.from_bytes(s.code[imm:imm + 4], "little")
        out[i.address] = ins
    return out


def native_args(idx: int, natives: dict[int, tuple[int, int, str, str | None]]) -> int:
    if idx not in natives:
        raise TranslateError(f"native #{idx} isn't registered (make script-bindings)")
    addr, flag, types, _ = natives[idx]
    if addr in HELPERS:
        return 1
    return (len(types.split(",")) - 1 if types else 0) + (1 - flag)


def target(ins: Ins) -> int:
    if len(ins.ops) != 1 or ins.ops[0].kind != "imm":
        raise TranslateError(f"{ins.addr:#x}: {ins.mnemonic} without a direct target")
    return ins.ops[0].value


JCC = {"je": "==", "jne": "!=", "jl": "<", "jle": "<=", "jg": ">", "jge": ">="}
FLAGS = {"cmp", "and", "or", "xor", "add", "sub", "neg", "inc", "dec", "imul", "mul", "idiv", "div"}


@dataclass
class Function:
    start: int
    args: int = -1                              # words its ret pops
    depth: dict[int, int] = field(default_factory=dict)   # instruction -> depth before it
    defined: dict[int, frozenset[str]] = field(default_factory=dict)
    labels: set[int] = field(default_factory=set)
    max_depth: int = 0
    answer: bool = True             # eax set on every path to the return


class Translator:
    def __init__(self, s: eco.Script, name: str,
                 natives: dict[int, tuple[int, int, str, str | None]], cover: bool = False) -> None:
        self.s, self.name, self.natives = s, name, natives
        self.cover = cover          # ECO_HIT(n) at each block, for the test's coverage
        self.blocks = 0
        self.code = decode(s)
        self.funcs: dict[int, Function] = {}

    def err(self, ins: Ins, msg: str) -> TranslateError:
        return TranslateError(f"{self.name}: {ins.addr:#x} {ins.mnemonic}: {msg}")

    def at(self, addr: int) -> Ins:
        if addr not in self.code:
            raise TranslateError(f"{self.name}: no instruction at {addr:#x}")
        return self.code[addr]

    # -- the stack and the registers, by walking each function's paths

    def effect(self, f: Function, ins: Ins, depth: int, defined: set[str]) -> int:
        """The depth after INS, checking what it reads; updates DEFINED."""
        m, ops = ins.mnemonic, ins.ops

        def reads(op: Op) -> None:
            if op.kind == "reg" and op.reg in OWN and op.reg not in defined:
                raise self.err(ins, f"{op.reg} read before it's set")
            if op.kind == "mem" and op.reg == "ebp" and op.value < 0 and -op.value // 4 > depth:
                raise self.err(ins, f"[ebp - {-op.value:#x}] below the stack ({depth} words)")

        def writes(op: Op) -> None:
            if op.kind == "reg" and op.reg in OWN:
                defined.add(op.reg)
            elif op.kind == "mem":
                reads(op)
                if op.reg == "ebp" and op.value < 0:
                    defined.add(f"s{-op.value // 4}")

        if m == "push":
            # a register saved, whatever it holds: the word is as defined as it was
            src = ops[0]
            if src.kind == "reg" and src.reg in OWN:
                ok = src.reg in defined
            else:
                reads(src)
                ok = True
            (defined.add if ok else defined.discard)(f"s{depth + 1}")
            return depth + 1
        if m == "pop":
            if ops[0].kind == "reg" and ops[0].reg in OWN:
                (defined.add if f"s{depth}" in defined else defined.discard)(ops[0].reg)
            defined.discard(f"s{depth}")
            return depth - 1
        if m == "call":
            if ins.native is not None:
                n = native_args(ins.native, self.natives)
            else:
                callee = self.function(target(ins))
                n = callee.args
                if not callee.answer:
                    defined.difference_update(OWN)
                    return depth - n
            if n > depth:
                raise self.err(ins, f"{n} arguments on a stack of {depth} words")
            defined.difference_update(OWN)
            defined.add("eax")
            for k in range(depth - n + 1, depth + 1):
                defined.discard(f"s{k}")
            return depth - n
        if m == "sub" and ops[0].kind == "reg" and ops[0].reg == "esp":
            for k in range(depth + 1, depth + ops[1].value // 4 + 1):
                defined.discard(f"s{k}")
            return depth + ops[1].value // 4
        if m == "mov" and ops[0].kind == "reg" and ops[0].reg == "esp":
            return 0
        if m in ("mov", "lea"):
            src = ops[1]
            unset_local = (src.kind == "mem" and src.reg == "ebp" and src.value < 0
                           and f"s{-src.value // 4}" not in defined)
            if unset_local and ops[0].kind == "reg" and ops[0].reg in OWN:
                reads(src)
                defined.discard(ops[0].reg)   # a word never set, copied: as unset
                return depth
            reads(src)
            writes(ops[0])
            return depth
        if m == "xor" and ops[0].kind == "reg" and ops[1].kind == "reg" and ops[0].reg == ops[1].reg:
            writes(ops[0])
            return depth
        if m in ("cmp", "and", "or", "xor", "add", "sub"):
            reads(ops[0])
            reads(ops[1])
            if m != "cmp":
                writes(ops[0])
            return depth
        if m in ("neg", "inc", "dec"):
            reads(ops[0])
            return depth
        if m == "cdq":
            reads(Op("reg", "eax"))
            defined.add("edx")
            return depth
        if m in ("imul", "mul", "idiv", "div"):
            reads(Op("reg", "eax"))
            if m in ("idiv", "div"):
                reads(Op("reg", "edx"))
            reads(ops[0])
            defined.update(("eax", "edx"))
            return depth
        if m.startswith("j") or m == "ret":
            return depth
        raise self.err(ins, "not in the compiler's subset")

    def function(self, start: int) -> Function:
        if start in self.funcs:
            f = self.funcs[start]
            if f.args < 0:
                raise TranslateError(f"{self.name}: {start:#x} calls itself, directly or not")
            return f
        f = Function(start)
        self.funcs[start] = f
        first, second = self.at(start), None
        if first.mnemonic == "push" and first.ops[0].reg == "ebp":
            second = self.at(first.end)
        if second is None or second.mnemonic != "mov" or [o.reg for o in second.ops] != ["ebp", "esp"]:
            raise TranslateError(f"{self.name}: {start:#x} isn't entered by push ebp; mov ebp, esp")
        body = second.end
        work: list[tuple[int, int, frozenset[str]]] = [(body, 0, frozenset())]
        rets: set[int] = set()
        while work:
            addr, depth, defined = work.pop()
            while True:
                if addr in f.depth:
                    if f.depth[addr] != depth:
                        raise TranslateError(f"{self.name}: {addr:#x} reached with {f.depth[addr]} "
                                             f"and {depth} words on the stack")
                    common = f.defined[addr] & defined
                    if common == f.defined[addr]:
                        break
                    f.defined[addr] = common
                    defined = common
                else:
                    f.depth[addr] = depth
                    f.defined[addr] = defined
                ins = self.at(addr)
                d = set(defined)
                depth = self.effect(f, ins, depth, d)
                defined = frozenset(d)
                f.max_depth = max(f.max_depth, depth)
                if ins.mnemonic == "pop" and ins.ops[0].reg == "ebp":
                    nxt = self.at(ins.end)
                    if depth != -1 or nxt.mnemonic != "ret":
                        raise self.err(ins, "the frame left other than by pop ebp; ret")
                    rets.add((nxt.ops[0].value if nxt.ops else 0) // 4)
                    if "eax" not in defined:
                        f.answer = False
                    break
                if depth < 0:
                    raise self.err(ins, "pops past the frame")
                if ins.mnemonic == "ret":
                    raise self.err(ins, "a return without the frame's pop ebp")
                if ins.mnemonic == "jmp":
                    addr = target(ins)
                    f.labels.add(addr)
                    continue
                if ins.mnemonic in JCC:
                    t = target(ins)
                    f.labels.add(t)
                    work.append((t, depth, defined))
                addr = ins.end
        if len(rets) != 1:
            raise TranslateError(f"{self.name}: {start:#x} returns popping {sorted(rets)} words")
        f.args = rets.pop()
        return f

    # -- C

    def operand_c(self, op: Op, ins: Ins) -> str:
        if op.kind == "reg":
            if op.reg in SHARED:
                return "(eco_word)c->esi" if op.reg == "esi" else f"c->{op.reg}"
            return op.reg
        if op.kind == "imm":
            if ins.string is not None and op.value == ins.string:
                return f"(eco_word)(STR + {op.value:#x})"
            return str(op.value - (1 << 32) if op.value >= 1 << 31 else op.value)
        if op.reg == "esi":
            if op.value % 4:
                raise self.err(ins, "a variable not on a word")
            return f"c->esi[{op.value // 4}]"
        if op.reg == "ebp":
            if op.value < 0:
                return f"s[{-op.value // 4}]"
            if op.value < 8 or op.value % 4:
                raise self.err(ins, f"[ebp + {op.value:#x}] isn't an argument")
            return f"a{(op.value - 8) // 4}"
        raise self.err(ins, f"memory through {op.reg}")

    def store(self, op: Op, value: str, ins: Ins) -> str:
        if op.kind == "reg" and op.reg == "esi":
            return f"c->esi = (eco_word *){value};"
        if op.kind == "imm":
            raise self.err(ins, "a store to a constant")
        return f"{self.operand_c(op, ins)} = {value};"

    def condition(self, flags: Ins | None, jcc: Ins) -> str:
        if flags is None:
            raise self.err(jcc, "no flags before it")
        rel = JCC[jcc.mnemonic]
        m = flags.mnemonic
        a = self.operand_c(flags.ops[0], flags) if flags.ops else "eax"
        if m == "cmp":
            return f"{a} {rel} {self.operand_c(flags.ops[1], flags)}"
        if m in ("and", "or", "xor", "add", "sub", "neg", "inc", "dec") and rel in ("==", "!="):
            return f"{a} {rel} 0"
        if m in ("and", "or", "xor") and rel in ("<", ">=", "<=", ">"):
            return f"{a} {rel} 0"      # no overflow: the sign alone
        raise self.err(jcc, f"after {m}: not a condition the compiler makes")

    def statement(self, f: Function, ins: Ins, depth: int) -> list[str]:
        m, ops = ins.mnemonic, ins.ops
        v = lambda op: self.operand_c(op, ins)   # noqa: E731
        if m == "push":
            return [f"s[{depth + 1}] = {v(ops[0])};"]
        if m == "pop":
            return [self.store(ops[0], f"s[{depth}]", ins)]
        if m == "call":
            if ins.native is not None:
                n = native_args(ins.native, self.natives)
                argv = ", ".join(f"s[{depth - i}]" for i in range(n))
                _, _, _, name = self.natives[ins.native]
                note = f"  /* {name} */" if name else ""
                if n == 0:
                    return [f"eax = eco_native({ins.native}, 0, 0);{note}"]
                return [f"{{ const eco_word argv[] = {{{argv}}}; eax = eco_native({ins.native}, {n}, argv); }}{note}"]
            callee = self.funcs[target(ins)]
            args = "".join(f", s[{depth - i}]" for i in range(callee.args))
            return [f"eax = f_{callee.start:04x}(c{args});"]
        if m == "sub" and ops[0].kind == "reg" and ops[0].reg == "esp":
            return []
        if m == "mov" and ops[0].kind == "reg" and ops[0].reg == "esp":
            return []
        if m == "mov":
            return [self.store(ops[0], v(ops[1]), ins)]
        if m == "lea":
            if ops[1].kind != "mem" or ops[1].reg != "esi":
                raise self.err(ins, "an address other than a variable's")
            return [self.store(ops[0], f"(eco_word)&c->esi[{ops[1].value // 4}]", ins)]
        if m == "xor" and ops[0].kind == "reg" and ops[1].kind == "reg" and ops[0].reg == ops[1].reg:
            return [self.store(ops[0], "0", ins)]
        c_op = {"and": "&", "or": "|", "xor": "^", "add": "+", "sub": "-"}
        if m in c_op:
            a, b = v(ops[0]), v(ops[1])
            if m == "and" and a == b:
                return []      # flags only
            return [self.store(ops[0], f"ECO_I32({a} {c_op[m]} {b})", ins)]
        if m == "neg":
            return [self.store(ops[0], f"ECO_I32(-ECO_U32({v(ops[0])}))", ins)]
        if m in ("inc", "dec"):
            return [self.store(ops[0], f"ECO_I32({v(ops[0])} {'+' if m == 'inc' else '-'} 1)", ins)]
        if m == "cdq":
            return ["edx = eax < 0 ? -1 : 0;"]
        if m == "imul":
            if len(ops) != 1:
                raise self.err(ins, "imul with more than one operand")
            return [f"{{ int64_t p = (int64_t)(int32_t)eax * (int32_t){v(ops[0])}; "
                    f"eax = ECO_I32(p); edx = ECO_I32(p >> 32); }}"]
        if m == "mul":
            return [f"{{ uint64_t p = (uint64_t)ECO_U32(eax) * ECO_U32({v(ops[0])}); "
                    f"eax = ECO_I32(p); edx = ECO_I32(p >> 32); }}"]
        if m == "idiv":
            return [f"eco_idiv(&eax, &edx, {v(ops[0])});"]
        if m == "div":
            return [f"eco_div(&eax, &edx, {v(ops[0])});"]
        if m == "cmp":
            return []
        raise self.err(ins, "not in the compiler's subset")

    def function_c(self, f: Function) -> list[str]:
        params = "".join(f", eco_word a{i}" for i in range(f.args))
        out = [f"static eco_word f_{f.start:04x}(eco_ctx *c{params})", "{"]
        decl = [f"eco_word s[{f.max_depth + 1}];"] if f.max_depth else []
        out += ["    " + d for d in decl + ["eco_word eax = 0, ecx = 0, edx = 0;"]]
        flags: Ins | None = None
        addrs = sorted(f.depth)

        def hit() -> None:
            if self.cover:
                out.append(f"    ECO_HIT({self.blocks});")
                self.blocks += 1
        hit()
        for i, addr in enumerate(addrs):
            ins = self.code[addr]
            if addr in f.labels:
                out.append(f"l_{addr:04x}: ;")
                hit()
                flags = None
            depth = f.depth[addr]
            if ins.mnemonic == "pop" and ins.ops[0].reg == "ebp":
                out.append("    return eax;" if f.answer else "    return 0;  /* no answer: the caller's eax */")
                continue
            if ins.mnemonic == "ret":
                continue
            if ins.mnemonic in JCC:
                out.append(f"    if ({self.condition(flags, ins)}) goto l_{target(ins):04x};")
                hit()
            elif ins.mnemonic == "jmp":
                t = target(ins)
                nxt = addrs[i + 1] if i + 1 < len(addrs) else None
                if t != nxt:
                    out.append(f"    goto l_{t:04x};")
            else:
                out += ["    " + st for st in self.statement(f, ins, depth)]
            if ins.mnemonic in FLAGS:
                flags = ins
            elif ins.mnemonic == "call":
                flags = None
            # a fall-through into code the walk didn't reach in order
            nxt = addrs[i + 1] if i + 1 < len(addrs) else None
            if (ins.mnemonic not in ("jmp", "ret") and not (ins.mnemonic == "pop" and ins.ops[0].reg == "ebp")
                    and nxt is not None and nxt != ins.end):
                out.append(f"    goto l_{ins.end:04x};")
                f.labels.add(ins.end)
        out.append("}")
        gotos = set(re.findall(r"goto (l_[0-9a-f]+);", "\n".join(out)))
        out = [line for line in out if not (line.startswith("l_") and line[:-3] not in gotos)]
        # labels used by gotos but placed later in the walk: none may be missing
        missing = {a for a in f.labels if a not in f.depth}
        if missing:
            raise TranslateError(f"{self.name}: {f.start:#x} jumps outside itself: {sorted(missing)}")
        return out

    def translate(self) -> str:
        s = self.s
        starts = set(s.entries) | {h.code for h in s.handlers if h.code} | {t for t in s.table if t}
        for start in sorted(starts):
            self.function(start)
        # labels that the fall-through rule adds are known only while writing; write twice
        for f in self.funcs.values():
            self.function_c(f)
        self.blocks = 0
        body: list[str] = []
        for start in sorted(self.funcs):
            body += self.function_c(self.funcs[start]) + [""]
        k = eco.kind(s)
        out = [f"/* {self.name}: a {k or 'unknown kind of'} script, translated by tools/eco_c.py. */",
               '#include "eco.h"', ""]
        out.append(f"static const char STR[{max(len(s.strings), 1)}] = {{")
        data = s.strings or b"\0"
        for i in range(0, len(data), 16):
            out.append("    " + ", ".join(str(b) for b in data[i:i + 16]) + ",")
        out += ["};", ""]
        out += [f"static eco_word f_{a:04x}(eco_ctx *c{''.join(f', eco_word a{i}' for i in range(f.args))});"
                for a, f in sorted(self.funcs.items())]
        out.append("")
        out += body

        def entry(off: int) -> str:
            f = self.funcs[off]
            args = "".join(f", args[{i}]" for i in range(f.args - 1))
            return (f"static eco_word e_{off:04x}(eco_word *vars, const eco_word *args)\n"
                    f"{{\n    eco_ctx c = {{0, 0, 0}};\n    (void)args;\n"
                    f"    return f_{off:04x}(&c, (eco_word)vars{args});\n}}\n")
        for off in sorted(starts):
            if self.funcs[off].args < 1:
                raise TranslateError(f"{self.name}: {off:#x}, called by the engine, takes no variables")
            out.append(entry(off))

        def ref(off: int) -> str:
            return f"e_{off:04x}" if off else "0"
        sym = "eco_" + re.sub(r"\W", "_", Path(self.name).stem.lower())
        out.append(f"static const eco_entry states[] = {{{', '.join(ref(o) for o in s.entries) or '0'}}};")
        out.append(f"static const eco_slot slots[] = {{"
                   f"{', '.join(f'{{{ref(h.code)}, {h.value:#x}}}' for h in s.handlers) or '{0, 0}'}}};")
        out.append(f"static const eco_entry events[] = {{{', '.join(ref(o) for o in s.table) or '0'}}};")
        if self.cover:
            out.append(f"enum {{ ECO_BLOCKS = {self.blocks} }};")
        out.append(f"const eco_script {sym} = {{{s.header:#x}, STR, {len(s.strings)}, "
                   f"{len(s.entries)}, states, {len(s.handlers)}, slots, {len(s.table)}, events}};")
        return "\n".join(out) + "\n"


def translator(data: bytes, name: str, natives: dict[int, tuple[int, int, str, str | None]],
               cover: bool = False) -> Translator:
    s = eco.parse(data, name)
    eco.validate(s, name)
    return Translator(s, name, natives, cover)


def translate(data: bytes, name: str, natives: dict[int, tuple[int, int, str, str | None]]) -> str:
    return translator(data, name, natives).translate()


def scripts_loaded() -> list[tuple[str, bytes]]:
    """(name, bytes) of every script, the copy the game's index keeps for each
    name where two archives hold one (docs/FORMATS.md, "Which copy wins")."""
    return [(e.path.decode("latin-1"), data)
            for _, e, data in wd.loaded(lambda p: p.lower().endswith(eco.ENDING.encode()))]


def c_path(member: str, out: Path) -> Path:
    return out / Path(member.replace("\\", "/")).with_suffix(".c")


def write_all(out: Path) -> list[Path]:
    natives = eco.load_natives()
    if not natives:
        raise SystemExit(f"eco_c: {game.MAP}/script_bindings.tsv is missing: make script-bindings")
    out.mkdir(parents=True, exist_ok=True)
    (out / "eco.h").write_text(HEADER)
    paths: list[Path] = []
    errors = 0
    for member, data in scripts_loaded():
        try:
            text = translate(data, member, natives)
        except (TranslateError, eco.FormatError) as e:
            print(f"eco_c: {e}", file=sys.stderr)
            errors += 1
            continue
        p = c_path(member, out)
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(text)
        paths.append(p)
    if errors:
        raise SystemExit(f"eco_c: {errors} scripts not translated")
    return paths


HARNESS = ROOT / "tools" / "eco_c_harness.c"
CODE_BASE, STR_BASE, STUB_BASE, STUB_SIZE = 0x13570000, 0x24680000, 0x35790000, 16   # tools/eco_c_harness.c


def test_files(t: Translator, d: Path, seeds: int) -> None:
    """The harness's inputs for one script: its code relocated, its strings, its table."""
    s = t.s
    translated = t.translate()
    code = bytearray(s.code)
    for off in s.string_relocs:
        struct.pack_into("<I", code, off, (struct.unpack_from("<I", code, off)[0] + STR_BASE) & 0xFFFFFFFF)
    for off, idx in s.native_relocs:
        struct.pack_into("<i", code, off, STUB_BASE + idx * STUB_SIZE - (CODE_BASE + off + 4))
    d.mkdir(parents=True, exist_ok=True)
    (d / "code.bin").write_bytes(bytes(code))
    (d / "strings.bin").write_bytes(s.strings)
    count = max(t.natives) + 1
    nargs = [native_args(i, t.natives) if i in t.natives else 0 for i in range(count)]
    entries: list[str] = []
    for i, off in enumerate(s.entries):
        entries.append(f'{{{off:#x}, {t.funcs[off].args - 1}, e_{off:04x}, "state {i}", {int(t.funcs[off].answer)}}}')
    for i, h in enumerate(s.handlers):
        if h.code:
            entries.append(f'{{{h.code:#x}, {t.funcs[h.code].args - 1}, e_{h.code:04x}, "slot {i}", '
                           f'{int(t.funcs[h.code].answer)}}}')
    for i, off in enumerate(s.table):
        if off:
            entries.append(f'{{{off:#x}, {t.funcs[off].args - 1}, e_{off:04x}, "event {i}", {int(t.funcs[off].answer)}}}')
    (d / "table.h").write_text(
        f"#define CODE_SIZE {len(s.code)}\n#define STRINGS_SIZE {len(s.strings)}\n"
        f"#define VARIABLES {s.header}\n#define SEEDS {seeds}\n"
        f"static const int32_t NATIVE_ARGS[{count}] = {{{', '.join(map(str, nargs))}}};\n"
        f"static const EcoLink LINKS[] = {{{''.join(f'{{{o}, {i}}}, ' for o, i in s.native_relocs)}{{0, 0}}}};\n"
        f"static const struct entry ENTRIES[] = {{\n    {(',' + chr(10) + '    ').join(entries)}\n}};\n")
    (d / "translated.c").write_text(translated)


def test_one(d: Path, name: str) -> tuple[str, bool, str]:
    cc = os.environ.get("CC", "cc")
    exe = d / "run"
    r = subprocess.run([cc, "-m32", "-O1", "-w", "-I", str(OUT), f'-DTRANSLATED="{d / "translated.c"}"',
                        f'-DTABLE="{d / "table.h"}"', str(HARNESS), "-o", str(exe)],
                       capture_output=True, text=True)
    if r.returncode:
        return name, False, "doesn't build: " + r.stderr[:1500]
    try:
        r = subprocess.run([str(exe), str(d / "code.bin"), str(d / "strings.bin")],
                           capture_output=True, text=True, timeout=120)
    except subprocess.TimeoutExpired:
        return name, False, "ran over two minutes"
    return name, r.returncode == 0, (r.stdout + r.stderr).strip()


def cmd_test(args: argparse.Namespace) -> None:
    natives = eco.load_natives()
    if not natives:
        raise SystemExit(f"eco_c: {game.MAP}/script_bindings.tsv is missing: make script-bindings")
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "eco.h").write_text(HEADER)
    shutil.rmtree(OUT / "test", ignore_errors=True)
    jobs: list[tuple[Path, str]] = []
    for archive, member, data in wd.files(eco.ENDING):
        if args.only and args.only.lower() not in member.lower():
            continue
        d = OUT / "test" / archive / Path(member.replace("\\", "/")).with_suffix("")
        member = f"{archive}: {member}"
        test_files(translator(data, member, natives, cover=True), d, args.seeds)
        jobs.append((d, member))
    failed = 0
    runs = calls = hit = blocks = 0
    with ThreadPoolExecutor(args.j) as pool:
        for name, ok, text in pool.map(lambda j: test_one(*j), jobs):
            last = text.splitlines()[-1] if text else ""
            if m := re.match(r"(\d+) entries, (\d+) runs, (\d+) native calls, \d+ differ, (\d+) of (\d+)",
                             last):
                runs += int(m.group(2))
                calls += int(m.group(3))
                hit += int(m.group(4))
                blocks += int(m.group(5))
            if not ok:
                failed += 1
                print(f"eco_c: {name}: {text}", file=sys.stderr)
    if failed:
        raise SystemExit(f"eco_c: {failed} of {len(jobs)} scripts differ")
    print(f"eco_c: all {len(jobs)} scripts' translations, and the port's machine, do as the original's code: "
          f"{runs} runs, {calls} native calls compared, {hit} of {blocks} blocks reached "
          f"({100 * hit / max(blocks, 1):.1f}%)")


def cmd_one(args: argparse.Namespace) -> None:
    natives = eco.load_natives()
    text = translate(Path(args.file).read_bytes(), args.file, natives)
    if args.o:
        Path(args.o).write_text(text)
    else:
        sys.stdout.write(text)


def cmd_all(args: argparse.Namespace) -> None:
    paths = write_all(Path(args.o) if args.o else OUT)
    print(f"eco_c: {len(paths)} scripts translated into {Path(args.o) if args.o else OUT}")


def cmd_check(args: argparse.Namespace) -> None:
    paths = write_all(OUT)
    cc = os.environ.get("CC", "cc")
    failed = 0
    lines = 0
    for p in paths:
        r = subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-Wno-unused-parameter",
                            "-Wno-unused-but-set-variable", "-Wno-unused-variable", "-fsyntax-only",
                            "-I", str(OUT), str(p)], capture_output=True, text=True)
        if r.returncode:
            failed += 1
            print(f"eco_c: {p.relative_to(OUT)} doesn't compile:\n{r.stderr[:2000]}", file=sys.stderr)
        lines += p.read_text().count("\n")
    if failed:
        raise SystemExit(f"eco_c: {failed} of {len(paths)} scripts don't compile")
    print(f"eco_c: all {len(paths)} scripts translated and compiled ({lines} lines of C in {OUT})")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    a = sub.add_parser("all")
    a.add_argument("-o")
    a.set_defaults(fn=cmd_all)
    c = sub.add_parser("check")
    c.set_defaults(fn=cmd_check)
    t = sub.add_parser("test")
    t.add_argument("-j", type=int, default=os.cpu_count() or 4)
    t.add_argument("--seeds", type=int, default=32)
    t.add_argument("--only", help="only the scripts whose path holds this")
    t.set_defaults(fn=cmd_test)
    args, rest = ap.parse_known_args()
    args.fn(args)


if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1].lower().endswith((".eco", ".ecomp")):
        p = argparse.ArgumentParser()
        p.add_argument("file")
        p.add_argument("-o")
        cmd_one(p.parse_args())
    else:
        main()
