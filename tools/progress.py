#!/usr/bin/env python3
"""How much of the game's own code is decompiled (make progress).

Counts config/hooks.tsv's functions against the game region's in
the map's functions.tsv (make map), by number and by size, with a row for
each 0x80000 bytes of the region. The size says more: what's done first is
mostly small. The denominator is all of the game region, with the code the
port replaces (the renderers, DirectPlay) still in it. For Lost Souls
(MOON_GAME=lostsouls) without a table of its own, nothing counts as done:
it says how much has a pair among the first game's done functions.
"""
from __future__ import annotations

import csv
import os
import sys
from collections import Counter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game  # noqa: E402
import hook  # noqa: E402

ROOT = game.ROOT
MAP = game.MAP / "functions.tsv"
STEP = 0x80000


def game_sizes() -> dict[int, int]:
    """The game region's functions: address -> size."""
    with MAP.open(newline="") as f:
        return {int(r["address"], 16): int(r["size"])
                for r in csv.DictReader(f, delimiter="\t") if r["region"] == "game"}


def hooked() -> dict[int, str]:
    """config/hooks.tsv's functions: address -> status."""
    return {address: status for address, _, status in hook.load_table()}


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
    if not hook.TABLE.exists():
        print(share("done", 0, len(sizes), 0, sum(sizes.values())))
        print(f"paired with the first game's done functions (config/{game.NAME}/pairs.tsv):")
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
