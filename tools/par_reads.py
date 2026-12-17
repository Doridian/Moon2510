#!/usr/bin/env python3
"""Where the map objects' code reads their parameters (make par-reads).

A map object (Class_00730aec and every class on it, config/classes.tsv)
keeps its parameter entry's values at +0x10 (docs/FORMATS.md, "What the
values are"): value n is the word at +0x10's 4*n. This tool decompiles every
function in those classes' vtables and finds each read of a value through
`this`, and what becomes of it, from Ghidra's p-code:

  build/map/par_reads.tsv   one row per function and value: the function,
                            the slots and classes it fills, the kinds of
                            entry those classes make (tools/par.py,
                            KIND_CLASSES; a class without a kind of its own
                            makes its base's), the value's index, the size
                            read, and where it goes: a field of the object
                            (this+0x..), a comparison or a bit test with a
                            constant, a call's argument, the return value

Most values are read once, by the class's slot 6, which sets an object's
entry and copies what it needs into fields: the field a value goes to is
where the rest of the code finds it. Functions outside the vtables, and
natives that read another object's values, aren't covered.
"""
from __future__ import annotations

import os
import sys
from pathlib import Path
from typing import TYPE_CHECKING, Any

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import genv  # noqa: E402
import par  # noqa: E402

if TYPE_CHECKING:
    from ghidra.program.model.pcode import Varnode

ROOT = Path(__file__).resolve().parent.parent
CLASSES = ROOT / "config" / "classes.tsv"
VTABLES = ROOT / "build" / "map" / "vtables.tsv"
OUT = ROOT / "build" / "map" / "par_reads.tsv"
MAP_OBJECT = "00730aec"
VALUES = 0x10           # a map object's field holding its values


def load_bases() -> dict[str, str]:
    """vtable -> its base's vtable ("-" for a root), from config/classes.tsv."""
    bases: dict[str, str] = {}
    for line in CLASSES.read_text().splitlines():
        if line.startswith("#") or line.startswith("vtable"):
            continue
        c = line.split("\t")
        bases[c[0]] = c[2].rstrip("?")
    return bases


def load_slots() -> dict[str, list[str]]:
    """vtable -> its slots' functions, from build/map/vtables.tsv (make map)."""
    if not VTABLES.exists():
        raise SystemExit(f"par_reads: {VTABLES} is missing: make map")
    slots: dict[str, list[str]] = {}
    for line in VTABLES.read_text().splitlines()[1:]:
        c = line.split("\t")
        slots[c[0]] = c[3].split(",") if c[3] else []
    return slots


def chain(vtable: str, bases: dict[str, str]) -> list[str]:
    """The class and its bases, nearest first."""
    out: list[str] = []
    while vtable and vtable != "-" and vtable not in out:
        out.append(vtable)
        vtable = bases.get(vtable, "-")
    return out


def main() -> int:
    bases = load_bases()
    slots = load_slots()
    kind_of = {v: k for k, v in par.KIND_CLASSES.items()}
    # every function in a map class's vtable: its (class, slot)s
    owners: dict[str, list[tuple[str, int]]] = {}
    kinds: dict[str, set[int]] = {}
    for vtable in bases:
        line = chain(vtable, bases)
        if MAP_OBJECT not in line:
            continue
        kind = next((kind_of[v] for v in line if v in kind_of), None)
        for i, f in enumerate(slots.get(vtable, [])):
            owners.setdefault(f, []).append((vtable, i))
            if kind is not None:
                kinds.setdefault(f, set()).add(kind)

    rows: list[str] = []
    with genv.Program() as prog:
        from ghidra.app.decompiler import DecompInterface, DecompileOptions
        from ghidra.program.model.pcode import PcodeOp
        from ghidra.util.task import ConsoleTaskMonitor

        di = DecompInterface()
        di.setOptions(DecompileOptions())
        di.openProgram(prog)
        monitor = ConsoleTaskMonitor()
        af, fm = prog.getAddressFactory(), prog.getFunctionManager()
        ecx = prog.getRegister("ECX").getAddress().getOffset()
        passing = {PcodeOp.CAST, PcodeOp.COPY}
        compares = {PcodeOp.INT_EQUAL, PcodeOp.INT_NOTEQUAL, PcodeOp.INT_LESS, PcodeOp.INT_SLESS,
                    PcodeOp.INT_LESSEQUAL, PcodeOp.INT_SLESSEQUAL}
        widening = {PcodeOp.INT_ZEXT, PcodeOp.INT_SEXT}

        def strip(vn: Varnode | None) -> Varnode | None:
            while vn is not None and vn.getDef() is not None and vn.getDef().getOpcode() in passing:
                vn = vn.getDef().getInput(0)
            return vn

        def is_this(vn: Varnode | None) -> bool:
            # the object arrives in ECX: a register nothing defines
            vn = strip(vn)
            return (vn is not None and vn.getDef() is None and vn.isRegister()
                    and vn.getAddress().getOffset() == ecx)

        def base_offset(vn: Varnode | None) -> tuple[Varnode | None, int]:
            vn = strip(vn)
            d = vn.getDef() if vn is not None else None
            if d is not None and d.getOpcode() in (PcodeOp.INT_ADD, PcodeOp.PTRSUB):
                a, b = d.getInput(0), d.getInput(1)
                if b.isConstant():
                    return a, b.getOffset()
                if a.isConstant():
                    return b, a.getOffset()
            return vn, 0

        def is_values(vn: Varnode | None) -> bool:
            vn = strip(vn)
            d = vn.getDef() if vn is not None else None
            if d is None or d.getOpcode() != PcodeOp.LOAD:
                return False
            b, off = base_offset(d.getInput(1))
            return off == VALUES and is_this(b)

        def constant(op: Any, vn: Varnode) -> int | None:
            other = op.getInput(1) if op.getInput(0) == vn else op.getInput(0)
            return other.getOffset() if other.isConstant() else None

        def uses(vn: Varnode, depth: int = 0) -> list[str]:
            out: list[str] = []
            for d in vn.getDescendants():
                op = d.getOpcode()
                if (op in passing or op in widening) and depth < 4:
                    out += uses(d.getOutput(), depth + 1)
                elif op == PcodeOp.STORE:
                    b, off = base_offset(d.getInput(1))
                    out.append(f"this+{off:#x}" if is_this(b) else "stored")
                elif op == PcodeOp.CALL:
                    out.append(f"argument to {d.getInput(0).getAddress().getOffset():08x}")
                elif op == PcodeOp.CALLIND:
                    out.append("argument to a virtual call")
                elif op in compares:
                    c = constant(d, vn)
                    out.append("compared" if c is None else f"compared with {c:#x}")
                elif op == PcodeOp.INT_AND:
                    c = constant(d, vn)
                    out.append("bits" if c is None else f"bits {c:#x}")
                elif op == PcodeOp.RETURN:
                    out.append("returned")
                else:
                    out.append(d.getMnemonic().lower())
            return out

        for f_addr in sorted(owners):
            f = fm.getFunctionAt(af.getAddress(f_addr))
            if f is None:
                continue
            hf = di.decompileFunction(f, 60, monitor).getHighFunction()
            if hf is None:
                print(f"par_reads: {f_addr} didn't decompile", file=sys.stderr)
                continue
            found: dict[tuple[int, int], list[str]] = {}
            for op in hf.getPcodeOps():
                if op.getOpcode() != PcodeOp.LOAD:
                    continue
                b, off = base_offset(op.getInput(1))
                if off % 4 or not is_values(b):
                    continue
                found.setdefault((off // 4, op.getOutput().getSize()), []).extend(uses(op.getOutput()))
            where = ",".join(f"{v}[{i}]" for v, i in owners[f_addr])
            ks = ",".join(f"{k:#x}" for k in sorted(kinds.get(f_addr, ()))) or "-"
            for (value, size), u in sorted(found.items()):
                rows.append(f"{f_addr}\t{where}\t{ks}\t{value}\t{size}\t{'; '.join(sorted(set(u)))}")

    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text("function\tslots\tkinds\tvalue\tsize\tuses\n" + "".join(r + "\n" for r in rows))
    print(f"par_reads: {len(owners)} functions, {len(rows)} reads of a value; {OUT}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
