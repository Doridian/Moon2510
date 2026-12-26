#!/usr/bin/env python3
"""The executable's map from the Ghidra project, as text in build/lostsouls/map/.

  functions.tsv  address, size, region, name, source (default, fid: Function
                 ID's library names, ours: config/symbols.tsv), class,
                 callers, callees
  vtables.tsv    candidate vtables: address, slots, the functions that store
                 it (constructors and destructors), each slot's target
  summary.txt    counts per region: functions, bytes, named

Run by make analyze; `make map` alone redoes it from the project.
"""
from __future__ import annotations

import os
import sys
from collections import Counter
from pathlib import Path
from typing import TYPE_CHECKING

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import genv  # noqa: E402
import symbols  # noqa: E402

if TYPE_CHECKING:
    from ghidra.program.model.address import Address
    from ghidra.program.model.listing import Instruction, Program


def export(prog: Program, out: Path) -> None:
    from ghidra.program.model.symbol import SourceType
    out.mkdir(parents=True, exist_ok=True)
    regions = symbols.load_regions()
    ours = {s.address for s in symbols.load()}
    fm = prog.getFunctionManager()
    rm = prog.getReferenceManager()
    lst = prog.getListing()
    mem = prog.getMemory()

    stats: Counter[tuple[str, str]] = Counter()
    rows: list[str] = []
    for f in fm.getFunctions(True):
        if f.isExternal():
            continue
        e = f.getEntryPoint().getOffset()
        size = int(f.getBody().getNumAddresses())
        reg = symbols.region_of(regions, e) or "?"
        src = f.getSymbol().getSource()
        if e in ours:
            how = "ours"
        elif src == SourceType.DEFAULT or f.getName().startswith(("caseD_", "Catch@")):
            how = "default"
        else:
            how = "fid"
        callers = sum(1 for r in rm.getReferencesTo(f.getEntryPoint()) if r.getReferenceType().isCall())
        callees = len(f.getCalledFunctions(None))
        ns = f.getParentNamespace()
        rows.append(f"{e:08x}\t{size}\t{reg}\t{f.getName()}\t{how}\t{'' if ns.isGlobal() else ns.getName(True)}\t{callers}\t{callees}")
        stats[(reg, "functions")] += 1
        stats[(reg, "bytes")] += size
        if how != "default":
            stats[(reg, "named")] += 1
    (out / "functions.tsv").write_text(
        "address\tsize\tregion\tname\tsource\tclass\tcallers\tcallees\n" + "\n".join(rows) + "\n")

    # vtables: 2+ consecutive pointers to function entries in non-executable
    # memory, the first referenced from code (a constructor storing it).
    # Only an instruction that carries the address itself counts: Ghidra's
    # constant propagation also refers to a slot that a call reads through
    # a known vtable (`call [eax+4]`), which would cut that vtable short
    # at the slot.
    from ghidra.program.model.address import Address
    from ghidra.program.model.scalar import Scalar

    def carries(ins: Instruction, target: int) -> bool:
        for op in range(ins.getNumOperands()):
            for o in ins.getOpObjects(op):
                if isinstance(o, Scalar) and o.getUnsignedValue() == target:
                    return True
                if isinstance(o, Address) and o.getOffset() == target:
                    return True
        return False

    def code_refs(a: Address) -> list[Address]:
        out_: list[Address] = []
        for r in rm.getReferencesTo(a):
            b = mem.getBlock(r.getFromAddress())
            if b is None or not b.isExecute():
                continue
            ins = lst.getInstructionAt(r.getFromAddress())
            if ins is not None and carries(ins, a.getOffset()):
                out_.append(r.getFromAddress())
        return out_

    vrows: list[str] = []
    for blk in mem.getBlocks():
        if blk.isExecute() or not blk.isInitialized():
            continue
        a = blk.getStart()
        end = blk.getEnd().getOffset() - 3
        while a.getOffset() <= end:
            slots: list[int] = []
            p = a
            while p.getOffset() <= end:
                f = fm.getFunctionAt(p.getNewAddress(mem.getInt(p) & 0xFFFFFFFF))
                if f is None or f.isExternal() or (slots and code_refs(p)):
                    break
                slots.append(f.getEntryPoint().getOffset())
                p = p.add(4)
            refs = code_refs(a) if len(slots) >= 2 else []
            if refs:
                writers = sorted({fm.getFunctionContaining(r).getEntryPoint().getOffset()
                                  for r in refs if fm.getFunctionContaining(r)})
                vrows.append(f"{a.getOffset():08x}\t{len(slots)}\t{','.join(f'{w:08x}' for w in writers)}\t"
                             + ",".join(f"{s:08x}" for s in slots))
                stats[("vtables", "")] += 1
                a = p
            else:
                a = a.add(4)
    (out / "vtables.tsv").write_text("address\tslots\twriters\ttargets\n" + "\n".join(vrows) + "\n")

    lines = [f"{'region':8s} {'functions':>9s} {'bytes':>9s} {'named':>6s}"]
    for r in [x.region for x in regions] + ["?"]:
        if stats[(r, "functions")]:
            lines.append(f"{r:8s} {stats[(r, 'functions')]:9d} {stats[(r, 'bytes')]:9d} {stats[(r, 'named')]:6d}")
    lines.append(f"vtables (candidates): {stats[('vtables', '')]}")
    (out / "summary.txt").write_text("\n".join(lines) + "\n")
    print("\n".join(lines))


def main(argv: list[str] | None = None) -> None:
    with genv.Program() as prog:
        export(prog, genv.MAP_DIR)
    print(f"map: written to {genv.MAP_DIR.relative_to(genv.ROOT)}/")


if __name__ == "__main__":
    main(sys.argv[1:])
