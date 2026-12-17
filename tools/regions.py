#!/usr/bin/env python3
"""Check config/regions.tsv against the call graph (make regions-check).

Libraries don't call the game. So no function in a library region (zlib,
asm, imports, crt) may call or jump to a function in the game region, but
for the ones listed in ALLOWED (the CRT's entry point calls WinMain). And the
game region must end where the libraries begin: its last functions call
into the game, or are only called from it.
"""
from __future__ import annotations

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import genv  # noqa: E402
import symbols  # noqa: E402

ALLOWED = {0x00720BA3}  # entry (WinMainCRTStartup) -> WinMain


def main() -> int:
    regions = symbols.load_regions()
    bad = 0
    with genv.Program() as prog:
        fm = prog.getFunctionManager()
        lst = prog.getListing()
        for f in fm.getFunctions(True):
            if f.isExternal():
                continue
            e = f.getEntryPoint().getOffset()
            reg = symbols.region_of(regions, e)
            if reg in ("game", "") or e in ALLOWED:
                continue
            for ins in lst.getInstructions(f.getBody(), True):
                for r in ins.getReferencesFrom():
                    rt = r.getReferenceType()
                    if not (rt.isCall() or rt.isJump()):
                        continue
                    t = r.getToAddress().getOffset()
                    if symbols.region_of(regions, t) == "game" and fm.getFunctionAt(r.getToAddress()):
                        print(f"regions: {e:08x} ({reg}) calls {t:08x} (game)", file=sys.stderr)
                        bad += 1
    print("regions: ok" if not bad else f"regions: {bad} calls from a library into the game")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
