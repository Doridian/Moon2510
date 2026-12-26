#!/usr/bin/env python3
"""Names given in Ghidra, back into config/symbols.tsv (make export-names).

Name functions, labels and vtables in the Ghidra GUI (ghidra-lostsouls/lostsouls, close it
first: the project can't be open twice), then run this. Every user-defined
name in the project that config/symbols.tsv doesn't have yet is added with
the evidence `TODO`, and every one that was renamed is updated. `make
symbols-check` fails until each TODO says what the name rests on: that is
the review step, and what a pull request is judged by.

Names under a class namespace are written Class::name. A data label whose
name ends in `vftable` is kind `vtable`.
"""
from __future__ import annotations

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import genv  # noqa: E402
import symbols  # noqa: E402


def main() -> None:
    have = {s.address: s for s in symbols.load()}
    found: dict[int, tuple[str, str]] = {}
    with genv.Program() as prog:
        from ghidra.program.model.symbol import SourceType, SymbolType
        st = prog.getSymbolTable()
        fm = prog.getFunctionManager()
        for sym in st.getAllSymbols(True):
            if sym.getSource() != SourceType.USER_DEFINED or sym.isExternal():
                continue
            t = sym.getSymbolType()
            if t not in (SymbolType.FUNCTION, SymbolType.LABEL):
                continue
            a = sym.getAddress().getOffset()
            ns = sym.getParentNamespace()
            name = sym.getName() if ns.isGlobal() else f"{ns.getName(True)}::{sym.getName()}"
            if t == SymbolType.FUNCTION:
                kind = "func"
            elif name.endswith("vftable"):
                kind = "vtable"
            elif fm.getFunctionAt(sym.getAddress()) is not None:
                continue  # a label on a function's entry: the function's name wins
            else:
                kind = "data"
            found[a] = (kind, name)

    lines = symbols.SYMBOLS.read_text().splitlines()
    head = [l for l in lines if l.startswith("#") or not l.strip()]
    body = {int(l.split("\t")[0], 16): l for l in lines if l.strip() and not l.startswith("#")}
    added = renamed = 0
    for a, (kind, name) in sorted(found.items()):
        old = have.get(a)
        if old is None:
            body[a] = f"{a:08x}\t{kind}\t{name}\tTODO"
            added += 1
        elif (old.kind, old.name) != (kind, name):
            body[a] = f"{a:08x}\t{kind}\t{name}\t{old.evidence}"
            renamed += 1
    symbols.SYMBOLS.write_text("\n".join(head + [body[k] for k in sorted(body)]) + "\n")
    print(f"export-names: {added} added (evidence TODO), {renamed} renamed")
    if added:
        print("export-names: write the evidence for each TODO line, then make symbols-check")


if __name__ == "__main__":
    main()
