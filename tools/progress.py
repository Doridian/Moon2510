#!/usr/bin/env python3
"""How much of the game's own code is decompiled (make progress).

Counts config/hooks.tsv's functions against the game region's in
build/map/functions.tsv (make map), by number and by size, with a row for
each 0x80000 bytes of the region. The size says more: what's done first is
mostly small. The denominator is all of the game region, with the code the
port replaces (the renderers, DirectPlay) still in it.
"""
from __future__ import annotations

import csv
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MAP = ROOT / "build/map/functions.tsv"
HOOKS = ROOT / "config/hooks.tsv"
STEP = 0x80000


def game_sizes() -> dict[int, int]:
    """The game region's functions: address -> size."""
    with MAP.open(newline="") as f:
        return {int(r["address"], 16): int(r["size"])
                for r in csv.DictReader(f, delimiter="\t") if r["region"] == "game"}


def hooked() -> dict[int, str]:
    """config/hooks.tsv's functions: address -> status."""
    rows = (line.split("\t") for line in HOOKS.read_text().splitlines()
            if line and not line.startswith("#"))
    return {int(r[0], 16): r[2] for r in rows}


def share(name: str, done: int, total: int, size: int, all_size: int) -> str:
    return (f"{name:<19} {done:5} of {total:5} functions {100 * done / total:5.1f}%"
            f"  {size:8} of {all_size:8} bytes {100 * size / all_size:5.1f}%")


def main() -> int:
    if not MAP.exists():
        print(f"progress: no {MAP.relative_to(ROOT)}: make map first", file=sys.stderr)
        return 1
    sizes = game_sizes()
    status = hooked()
    done = {a for a in status if a in sizes}
    for start in range(0x400000, max(sizes) + 1, STEP):
        here = [a for a in sizes if start <= a < start + STEP]
        ours = [a for a in here if a in done]
        if here:
            print(share(f"{start:08x}-{start + STEP:08x}", len(ours), len(here),
                        sum(sizes[a] for a in ours), sum(sizes[a] for a in here)))
    print(share("all", len(done), len(sizes), sum(sizes[a] for a in done), sum(sizes.values())))
    kinds = Counter(status[a] for a in done)
    print("  " + ", ".join(f"{n} {kind}" for kind, n in kinds.most_common()))
    return 0


if __name__ == "__main__":
    sys.exit(main())
