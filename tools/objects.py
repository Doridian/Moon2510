#!/usr/bin/env python3
"""The game's objects (source files): candidates and the checked list.

  tools/objects.py            measure the evidence and write candidate cuts to
                              build/lostsouls/map/objects-candidates.tsv (needs the project)
  tools/objects.py --check    config/objects.tsv well-formed (CI; no game needed)

How the evidence stands (docs/SUBSYSTEMS.md, "Objects"):

- The linker lays out each object's .text, .rdata and .data contributions in
  the same object order. So data that only nearby code uses ("local" data:
  all its users within SPAN bytes of each other) should rise with the code.
  It does only loosely: the rank correlation of a function's address with
  its local data's is about 0.78 in .rdata and 0.52 in .data.
- String literals are pooled across objects (/GF): no literal text has two
  copies, and 1% of literals are used from code up to 2.9 MB apart. So a
  literal doesn't place its users in one object.
- Identical function bodies calling identical targets exist (107 groups),
  but they're compiler-generated per-class functions used from all over the
  code, not copies of one static, so they don't separate objects either.

A candidate cut is a point where, in a window of W functions on each side,
every local data item the left side uses lies below every one the right
side uses, in each section both sides touch. That's consistent with an
object boundary but doesn't prove one (an object's own data can be in
order), so candidates stay in build/. Only boundaries with evidence that
proves them go in config/objects.tsv:

  start   end   name   evidence      (game region, [start, end), sorted, no overlap)
"""
from __future__ import annotations

import argparse
import os
import statistics
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import symbols  # noqa: E402

OBJECTS = symbols.ROOT / "config" / "objects.tsv"


def check() -> int:
    err: list[str] = []
    regions = symbols.load_regions()
    prev_end = 0
    for i, raw in enumerate(OBJECTS.read_text().splitlines(), 1):
        if not raw.strip() or raw.startswith("#"):
            continue
        c = raw.split("\t")
        if len(c) != 4:
            err.append(f"objects.tsv:{i}: want 4 tab-separated columns")
            continue
        try:
            a, b = int(c[0], 16), int(c[1], 16)
        except ValueError:
            err.append(f"objects.tsv:{i}: bad address")
            continue
        if not a < b:
            err.append(f"objects.tsv:{i}: empty range")
        if symbols.region_of(regions, a) != "game" or symbols.region_of(regions, b - 1) != "game":
            err.append(f"objects.tsv:{i}: outside the game region")
        if a < prev_end:
            err.append(f"objects.tsv:{i}: overlaps or isn't sorted")
        if not c[3].strip() or c[3].strip().upper().startswith("TODO"):
            err.append(f"objects.tsv:{i}: no evidence")
        prev_end = b
    for e in err:
        print(e, file=sys.stderr)
    print("objects: ok" if not err else "objects: errors", file=sys.stderr)
    return 0 if not err else 1


def candidates(span: int, window: int) -> None:
    import genv
    with genv.Program() as prog:
        fm = prog.getFunctionManager()
        mem = prog.getMemory()
        lst = prog.getListing()
        regions = symbols.load_regions()
        funcs = [f for f in fm.getFunctions(True) if not f.isExternal()
                 and symbols.region_of(regions, f.getEntryPoint().getOffset()) == "game"]
        entries = [f.getEntryPoint().getOffset() for f in funcs]
        refs: dict[tuple[str, int], set[int]] = {}
        for f in funcs:
            e = f.getEntryPoint().getOffset()
            for ins in lst.getInstructions(f.getBody(), True):
                for r in ins.getReferencesFrom():
                    t = r.getToAddress()
                    b = mem.getBlock(t)
                    if b is None or b.isExecute() or not t.isMemoryAddress():
                        continue
                    refs.setdefault((b.getName(), t.getOffset()), set()).add(e)
    local = {k: v for k, v in refs.items() if max(v) - min(v) <= span}
    idx = {e: i for i, e in enumerate(entries)}
    per: dict[int, dict[str, list[int]]] = {}
    for (sec, a), fs in local.items():
        for e in fs:
            per.setdefault(idx[e], {}).setdefault(sec, []).append(a)
    secs = sorted({s for d in per.values() for s in d})
    report = [f"data items used by the game's code: {len(refs)}; local (users within {span:#x}): {len(local)}"]
    for s in secs:
        xs = [(i, statistics.mean(per[i][s])) for i in per if s in per[i]]
        if len(xs) > 50:
            ra = {i: r for r, (i, _) in enumerate(sorted(xs))}
            rb = {i: r for r, (i, _) in enumerate(sorted(xs, key=lambda t: t[1]))}
            m = len(xs)
            d2 = sum((ra[i] - rb[i]) ** 2 for i, _ in xs)
            report.append(f"{s}: {m} functions use local data; rank correlation with code order {1 - 6 * d2 / (m * (m * m - 1)):.3f}")
    n = len(entries)
    cuts: list[tuple[int, str]] = []
    for i in range(n - 1):
        left = range(max(0, i - window + 1), i + 1)
        right = range(i + 1, min(n, i + 1 + window))
        ok = True
        seen: list[str] = []
        for s in secs:
            L = [a for j in left for a in per.get(j, {}).get(s, [])]
            R = [a for j in right for a in per.get(j, {}).get(s, [])]
            if L and R:
                if max(L) >= min(R):
                    ok = False
                    break
                seen.append(f"{s} {max(L):08x}<{min(R):08x}")
        if ok and seen:
            cuts.append((entries[i + 1], "; ".join(seen)))
    report.append(f"candidate cuts (window {window}): {len(cuts)} among {n} functions")
    out = symbols.ROOT / "build" / "map"
    out.mkdir(parents=True, exist_ok=True)
    with open(out / "objects-candidates.tsv", "w") as w:
        w.write("cut_before\tdata on each side\n")
        for a, why in cuts:
            w.write(f"{a:08x}\t{why}\n")
    print("\n".join(report))
    print("objects: candidates in build/lostsouls/map/objects-candidates.tsv (not evidence of a boundary on their own)")


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--span", type=lambda s: int(s, 0), default=0x4000)
    ap.add_argument("--window", type=int, default=6)
    args = ap.parse_args()
    if args.check:
        return check()
    candidates(args.span, args.window)
    return 0


if __name__ == "__main__":
    sys.exit(main())
