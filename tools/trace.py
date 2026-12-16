#!/usr/bin/env python3
"""The replay harness's traces, from the hook DLL's probes (docs/HOOK.md).

  trace.py show FILE [-n N]     the header, the games in it, and the records
                                (all, or the last N)
  trace.py diff A B             where the last games of two traces first
                                differ, tick by tick, or that they agree

A record per world tick, written only in a game: the tick counters, the
game's state, the three random generators' states, the objects in the
current level's grid, counted and hashed, and the game's setup: each
player's race and the level's cells (hook/trace.h). The
world tick counter runs on from one game to the next, so a game is a run of
records whose counter goes up by one.
"""
from __future__ import annotations

import argparse
import struct
import sys
from pathlib import Path
from typing import NamedTuple

MAGIC = b"E2TR"
VERSION = 3
RECORD = struct.Struct("<IIiIIIII16s4s")
NO_PLAYER = 0xFF


class Tick(NamedTuple):
    world: int          # DAT_00767a50, the world tick counter
    other: int          # DAT_00767b3c, counted instead when the state is above 2
    state: int          # DAT_00745420
    random0: int        # DAT_00757134
    random1: int        # DAT_00757138
    random2: int        # DAT_0075713c
    objects: int        # the live objects in the current level's grid
    object_hash: int    # FNV-1a over their cells and classes (vtables), cell by cell
    races: bytes        # each player's race, by number (DAT_00767a6c); NO_PLAYER for none
    cells: bytes        # the current level's cells: x0, y0, x1, y1

    def setup(self) -> str:
        """Who plays which race, on which cells: number:race, then x0,y0-x1,y1."""
        players = ",".join(f"{n}:{r}" for n, r in enumerate(self.races) if r != NO_PLAYER)
        c = self.cells
        return f"players={players or '-'} cells={c[0]},{c[1]}-{c[2]},{c[3]}"

    def __str__(self) -> str:
        return (f"world={self.world} other={self.other} state={self.state} "
                f"random={self.random0:08x},{self.random1:08x},{self.random2:08x} "
                f"objects={self.objects} hash={self.object_hash:08x} {self.setup()}")


def load(path: str | Path) -> list[Tick]:
    d = Path(path).read_bytes()
    if len(d) < 12 or d[:4] != MAGIC:
        raise SystemExit(f"trace: {path}: not a trace")
    version, size = struct.unpack_from("<II", d, 4)
    if version != VERSION or size != RECORD.size:
        raise SystemExit(f"trace: {path}: version {version}, record size {size}: not this tool's")
    body = d[12:]
    return [Tick(*RECORD.unpack_from(body, o)) for o in range(0, len(body) - RECORD.size + 1, RECORD.size)]


def games(ticks: list[Tick]) -> list[list[Tick]]:
    """The games in a trace: runs of records whose counter goes up by one."""
    out: list[list[Tick]] = []
    for t in ticks:
        if out and out[-1][-1].world + 1 == t.world:
            out[-1].append(t)
        else:
            out.append([t])
    return out


def cmd_show(args: argparse.Namespace) -> int:
    ticks = load(args.file)
    gs = games(ticks)
    print(f"{args.file}: {len(ticks)} records, {len(gs)} games: "
          + ", ".join(f"{len(g)} ticks from {g[0].world}" for g in gs))
    for t in ticks[-args.n:] if args.n else ticks:
        print(t)
    return 0


def cmd_diff(args: argparse.Namespace) -> int:
    ga, gb = games(load(args.a)), games(load(args.b))
    if not ga or not gb:
        raise SystemExit("trace: no game in one of them")
    a, b = ga[-1], gb[-1]
    n = min(len(a), len(b))
    for i in range(n):
        if a[i] != b[i]:
            print(f"differ at game tick {i + 1}:\n  {a[i]}\n  {b[i]}")
            return 1
    print(f"agree over {n} game ticks (of {len(a)} and {len(b)})")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("show")
    s.add_argument("file")
    s.add_argument("-n", type=int, default=0)
    s = sub.add_parser("diff")
    s.add_argument("a")
    s.add_argument("b")
    args = ap.parse_args()
    return {"show": cmd_show, "diff": cmd_diff}[args.cmd](args)


if __name__ == "__main__":
    sys.exit(main())
