#!/usr/bin/env python3
"""The script VM's native functions, from the Ghidra project (make script-bindings).

The game registers every native function the scripts can call in one
routine, ScriptNatives_RegisterAll: one ScriptNative::ScriptNative call
per native, with the native's address, a flag, an (empty) name, and its
return and argument type objects, the list ending in 0 (docs/SCRIPTS.md).
Natives report bad arguments through the ReportScriptError_* functions,
passing their own name.

This tool reads both, from the addresses config/symbols.tsv names:

  build/lostsouls/map/script_bindings.tsv   one row per registration, in order: index,
                                  the call's address, the native, the flag,
                                  the type objects, the names it reports
  --propose                       symbols.tsv lines for natives whose
                                  reported name is theirs alone (reported
                                  by no other native, and the only name
                                  they report), not yet in symbols.tsv; a
                                  function that isn't a native and reports
                                  the name too (0x57a3c0 does
                                  AIEnableFeatures' work from a string of
                                  three numbers) is cited in the evidence.
                                  Natives that report the same name are
                                  overloads, registered with other argument
                                  types: each is named NAME_INDEX, by its
                                  first registration (docs/SCRIPTS.md)
"""
from __future__ import annotations

import argparse
import os
import sys
from typing import TYPE_CHECKING, TypedDict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import genv  # noqa: E402
import symbols  # noqa: E402

if TYPE_CHECKING:
    from ghidra.program.model.address import Address
    from ghidra.program.model.listing import Program
    from ghidra.program.model.mem import Memory

REGISTER_ALL = "ScriptNatives_RegisterAll"
CTOR = "ScriptNative::ScriptNative"
REPORTER_PREFIX = "ReportScriptError_"


class Registration(TypedDict):
    site: int
    native: int | None
    flag: str
    types: list[str]


def cstring(mem: Memory, addr: Address, limit: int = 64) -> str | None:
    out = bytearray()
    a = addr
    for _ in range(limit):
        try:
            v = mem.getByte(a) & 0xFF
        except Exception:
            return None
        if v == 0:
            break
        if not 0x20 <= v < 0x7F:
            return None
        out.append(v)
        a = a.add(1)
    return out.decode() if out else None


def scan(prog: Program) -> tuple[list[Registration], dict[int, set[str]], dict[str, set[int]]]:
    syms = {s.name: s.address for s in symbols.load()}
    for need in (REGISTER_ALL, CTOR):
        if need not in syms:
            raise SystemExit(f"script-bindings: {need} isn't in config/symbols.tsv")
    reporters = {a for n, a in syms.items() if n.startswith(REPORTER_PREFIX)}
    sp = prog.getAddressFactory().getDefaultAddressSpace()
    fm = prog.getFunctionManager()
    lst = prog.getListing()
    rm = prog.getReferenceManager()
    mem = prog.getMemory()

    # registrations, in order, with a little register tracking for the pushed values
    regs: list[Registration] = []
    f = fm.getFunctionAt(sp.getAddress(syms[REGISTER_ALL]))
    pushes: list[str] = []
    regval: dict[str, str] = {}
    for ins in lst.getInstructions(f.getBody(), True):
        m = ins.getMnemonicString()
        if m == "MOV" and ins.getNumOperands() == 2:
            dst = ins.getDefaultOperandRepresentation(0)
            refs = [r for r in ins.getReferencesFrom() if not r.getReferenceType().isFlow()]
            sc = ins.getScalar(1)
            if refs:
                regval[dst] = f"[{refs[0].getToAddress().getOffset():08x}]"
            elif sc is not None:
                regval[dst] = f"{sc.getUnsignedValue():x}"
            else:
                regval.pop(dst, None)
        elif m == "XOR" and ins.getDefaultOperandRepresentation(0) == ins.getDefaultOperandRepresentation(1):
            regval[ins.getDefaultOperandRepresentation(0)] = "0"
        elif m == "PUSH":
            op = ins.getDefaultOperandRepresentation(0)
            sc = ins.getScalar(0)
            pushes.append(f"{sc.getUnsignedValue():x}" if sc is not None else regval.get(op, "?"))
        elif m == "CALL":
            flows = ins.getFlows()
            if flows and flows[0].getOffset() == syms[CTOR]:
                args = list(reversed(pushes))  # this, native, flag, name, types..., 0
                native = int(args[1], 16) if len(args) > 1 and args[1] not in ("?",) and not args[1].startswith("[") else None
                types = args[4:]
                if types and types[-1] == "0":
                    types = types[:-1]
                regs.append(Registration(site=ins.getAddress().getOffset(), native=native,
                                         flag=args[2] if len(args) > 2 else "?", types=types))
            pushes = []

    # names reported: the first argument of each call to a reporter
    reported: dict[int, set[str]] = {}   # function -> {name}
    reporters_of: dict[str, set[int]] = {}  # name -> {function}
    for ra in reporters:
        for r in rm.getReferencesTo(sp.getAddress(ra)):
            if not r.getReferenceType().isCall():
                continue
            caller = fm.getFunctionContaining(r.getFromAddress())
            if caller is None:
                continue
            ins = lst.getInstructionAt(r.getFromAddress())
            # walk back to the last push before the call: the first argument
            p = ins.getPrevious()
            name = None
            for _ in range(12):
                if p is None:
                    break
                if p.getMnemonicString() == "PUSH":
                    refs = [x for x in p.getReferencesFrom() if not x.getReferenceType().isFlow()]
                    if refs:
                        name = cstring(mem, refs[0].getToAddress())
                    break
                p = p.getPrevious()
            if name:
                c = caller.getEntryPoint().getOffset()
                reported.setdefault(c, set()).add(name)
                reporters_of.setdefault(name, set()).add(c)
    return regs, reported, reporters_of


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--propose", action="store_true")
    args = ap.parse_args()
    with genv.Program() as prog:
        regs, reported, reporters_of = scan(prog)

    out = genv.MAP_DIR / "script_bindings.tsv"
    out.parent.mkdir(parents=True, exist_ok=True)
    rows = ["index\tsite\tnative\tflag\ttypes\treported"]
    for i, r in enumerate(regs):
        n = r["native"]
        rows.append(f"{i}\t{r['site']:08x}\t{'' if n is None else f'{n:08x}'}\t{r['flag']}\t"
                    f"{','.join(r['types'])}\t{','.join(sorted(reported.get(n, ())))}")
    out.write_text("\n".join(rows) + "\n")
    natives = {r["native"] for r in regs if r["native"] is not None}
    named = sum(1 for n in natives if len(reported.get(n, ())) == 1
                and reporters_of[next(iter(reported[n]))] == {n})
    print(f"script-bindings: {len(regs)} registrations, {len(natives)} distinct natives, "
          f"{sum(1 for n in natives if n in reported)} report a name, {named} uniquely; "
          f"{out.relative_to(genv.ROOT)}")

    if args.propose:
        first: dict[int, int] = {}
        types: dict[int, list[str]] = {}
        for i, r in enumerate(regs):
            if r["native"] is not None and r["native"] not in first:
                first[r["native"]], types[r["native"]] = i, r["types"]
        have = {s.address for s in symbols.load()}
        taken = {s.name for s in symbols.load()}
        for n in sorted(natives):
            names = reported.get(n, set())
            if len(names) != 1 or n in have:
                continue
            name = next(iter(names))
            idx = [i for i, r in enumerate(regs) if r["native"] == n]
            others = sorted(reporters_of[name] - natives)
            also = "" if not others else (" (also " + ", ".join(f"{a:08x}" for a in others)
                                          + ", not a native)")
            overloads = sorted(reporters_of[name] & natives - {n})
            if overloads:
                symbol = f"{name}_{idx[0]}"
                same = [first[o] for o in overloads if types[o] == types[n]]
                how = ("other argument types" if not same else
                       "the same types as #" + ", #".join(str(i) for i in same))
                count = ("another native" if len(overloads) == 1
                         else f"{len(overloads)} other natives")
                evidence = (f"as {'does' if len(overloads) == 1 else 'do'} {count}{also}, "
                            f"registered with {how}: an overload, named by its registration")
            else:
                symbol = name
                evidence = ("the only function to do so" if not others
                            else "the only native to do so" + also)
            if symbol in taken:
                continue
            print(f"{n:08x}\tfunc\t{symbol}\tscript native #{idx[0]} (registered in {REGISTER_ALL}); "
                  f"reports itself as '{name}' to ReportScriptError_*, {evidence}")


if __name__ == "__main__":
    main()
