#!/usr/bin/env python3
"""The replay harness's traces, from its probes (docs/REPLAY.md).

  trace.py show FILE [-n N] [-v]   the header, the games in it, and the
                                   records (all, or the last N); -v: each
                                   one's players and objects too
  trace.py diff A B                where the last games of two traces first
                                   differ, tick by tick, and in what: the
                                   player or object and its field

A record per world tick, written only in a game: the tick counters, the
game's state, the three random generators' states and the game's setup
(each player's race, the level's cells), then each player's part in each
level (its money, its research and production) and each live object in
every level's cells, cell by cell (its class, cell, position, hit points
and the other Get natives' values, its commands), with a hash over those
(port/harness/play/trace.h). The world tick counter runs on from one game to the
next, so a game is a run of
records whose counter goes up by one.
"""
from __future__ import annotations

import argparse
import struct
import sys
import zlib
from pathlib import Path
from typing import NamedTuple

MAGIC = b"E2TR"
VERSION = 8
HEADER = struct.Struct("<4sIIII")
RECORD = struct.Struct("<IIiIIIIII16s4s")
PLAYER = struct.Struct("<BBHiiiiHHHhI")
OBJECT = struct.Struct("<IH3HBBBB5HHHHIii")
NO_PLAYER = 0xFF


class Player(NamedTuple):
    """port/harness/play/trace.h, PlayerRecord: a player's part in a level."""
    number: int
    level: int
    unused: int
    money: int          # +0x48
    collected: int      # +0x134
    field_13c: int
    sent_to_base: int   # +0x16c
    researched: int     # its player's research items (+0x54, src/research.h)
    records: int        # and production records
    queued: int         # the items in its research queue (+0x114)
    current: int        # the one being researched, or -1 (+0x128)
    research: int       # a hash over its player's research, production and diplomacy

    def key(self) -> str:
        return f"player {self.number} in level {self.level}"


class Object(NamedTuple):
    """port/harness/play/trace.h, ObjectRecord: an object in the grid."""
    vtable: int         # its class
    cell: int
    x: int              # +0x28, in 256ths of a tile
    y: int
    z: int              # the top 3 bits the layer
    heading: int
    tilt: int
    roll: int
    unit: int           # 1: a unit or a building; the fields below are theirs
    hp: int
    shield: int
    temperature: int
    electronics: int
    ammo: int
    command: int        # the command's type it's carrying out, 0xffff none
    commands: int       # the commands it has in turn
    unused: int
    command_bits: int
    command_at: int
    money: int          # a building's, in the kinds that hold it

    def key(self) -> str:
        return f"Class_{self.vtable:08x} in cell {self.cell % 64},{self.cell // 64}"


class Tick(NamedTuple):
    world: int          # DAT_00788bc4, the world tick counter
    other: int          # DAT_00788cc0, counted instead when the state is above 2
    state: int          # DAT_00763cf8
    random0: int        # DAT_00775ea8
    random1: int        # DAT_00775eac
    random2: int        # DAT_00775eb4
    n_players: int
    n_objects: int      # the live objects in every level's cells
    object_hash: int    # FNV-1a over the players' and objects' records
    races: bytes        # each player's race, by number (DAT_00788be0); NO_PLAYER for none
    cells: bytes        # the current level's cells: x0, y0, x1, y1
    body: bytes = b""   # the players' and objects' records, as written

    @property
    def players(self) -> list[Player]:
        return [Player(*PLAYER.unpack_from(self.body, i * PLAYER.size))
                for i in range(len(self.body) and self.n_players)]

    @property
    def objects(self) -> list[Object]:
        at = self.n_players * PLAYER.size
        return [Object(*OBJECT.unpack_from(self.body, at + i * OBJECT.size))
                for i in range(len(self.body) and self.n_objects)]

    def setup(self) -> str:
        """Who plays which race, on which cells: number:race, then x0,y0-x1,y1."""
        players = ",".join(f"{n}:{r}" for n, r in enumerate(self.races) if r != NO_PLAYER)
        c = self.cells
        return f"players={players or '-'} cells={c[0]},{c[1]}-{c[2]},{c[3]}"

    def start(self) -> str:
        """The setup and what's on the map: how many objects, and a CRC over
        each one's class and cell."""
        crc = 0
        for o in self.objects:
            crc = zlib.crc32(b"%x:%x " % (o.vtable, o.cell), crc)
        return f"{self.setup()} objects={self.n_objects}:{crc:08x}"

    def __str__(self) -> str:
        return (f"world={self.world} other={self.other} state={self.state} "
                f"random={self.random0:08x},{self.random1:08x},{self.random2:08x} "
                f"players={self.n_players} objects={self.n_objects} hash={self.object_hash:08x} "
                f"{self.setup()}")


# The records' sizes, or none: a short trace has each tick's own fields alone
SHORT = (0, 0)
SIZES = ((PLAYER.size, OBJECT.size), SHORT)


def check_header(d: bytes, path: str | Path) -> None:
    if len(d) < HEADER.size or d[:4] != MAGIC:
        raise SystemExit(f"trace: {path}: not a trace")
    _, version, size, psize, osize = HEADER.unpack_from(d)
    if (version, size) != (VERSION, RECORD.size) or (psize, osize) not in SIZES:
        raise SystemExit(f"trace: {path}: version {version}, record sizes {size}, {psize},"
                         f" {osize}: not this tool's")


def load(path: str | Path, details: bool = True) -> list[Tick]:
    """The trace's records; without details, the players and objects skipped."""
    d = Path(path).read_bytes()
    check_header(d, path)
    psize, osize = HEADER.unpack_from(d)[3:]
    out: list[Tick] = []
    at = HEADER.size
    while at + RECORD.size <= len(d):
        head = RECORD.unpack_from(d, at)
        np, no = head[6], head[7]
        end = at + RECORD.size + np * psize + no * osize
        if end > len(d):
            break               # still being written
        out.append(Tick(*head, d[at + RECORD.size:end] if details else b""))
        at = end
    return out


class Counter:
    """How many records a trace being written has, read as it grows."""

    def __init__(self, path: Path) -> None:
        self.path, self.at, self.n = path, HEADER.size, 0
        self.sizes: tuple[int, int] | None = None

    def count(self) -> int:
        try:
            with open(self.path, "rb") as f:
                if not self.sizes:
                    head = f.read(HEADER.size)
                    if len(head) < HEADER.size:
                        return 0
                    self.sizes = HEADER.unpack(head)[3:]
                psize, osize = self.sizes
                while True:
                    f.seek(self.at)
                    head = f.read(RECORD.size)
                    if len(head) < RECORD.size:
                        break
                    r = RECORD.unpack(head)
                    end = self.at + RECORD.size + r[6] * psize + r[7] * osize
                    f.seek(0, 2)
                    if end > f.tell():
                        break
                    self.at, self.n = end, self.n + 1
        except OSError:
            pass
        return self.n


def games(ticks: list[Tick]) -> list[list[Tick]]:
    """The games in a trace: runs of records whose counter goes up by one."""
    out: list[list[Tick]] = []
    for t in ticks:
        if out and out[-1][-1].world + 1 == t.world:
            out[-1].append(t)
        else:
            out.append([t])
    return out


TICK_FIELDS = ("world", "other", "state", "random0", "random1", "random2", "n_players",
               "n_objects", "races", "cells")


def differ(a: Tick, b: Tick) -> list[str]:
    """What first differs between two ticks: the tick's own fields, then the
    first player or object whose record differs, and its fields."""
    out = [f"{f}: {getattr(a, f)} / {getattr(b, f)}" for f in TICK_FIELDS
           if getattr(a, f) != getattr(b, f)]
    for kind, xs, ys in (("player", a.players, b.players), ("object", a.objects, b.objects)):
        for i, (x, y) in enumerate(zip(xs, ys)):
            if x != y:
                fields = [f"{f} {getattr(x, f)} / {getattr(y, f)}" for f in x._fields
                          if getattr(x, f) != getattr(y, f)]
                out.append(f"{kind} {i} ({x.key()} / {y.key()}): " + ", ".join(fields))
                break
        else:
            if len(xs) != len(ys):
                more = xs[len(ys)] if len(xs) > len(ys) else ys[len(xs)]
                out.append(f"{kind} {min(len(xs), len(ys))}: in one only ({more.key()})")
    if not out and a != b:
        out.append(f"hash: {a.object_hash:08x} / {b.object_hash:08x}")
    return out


def first_difference(a: list[Tick], b: list[Tick]) -> tuple[int, list[str]] | None:
    """The first game tick (from 1) where two games differ, and in what."""
    for i, (x, y) in enumerate(zip(a, b)):
        if x != y:
            return i + 1, differ(x, y)
    return None


def cmd_show(args: argparse.Namespace) -> int:
    ticks = load(args.file, details=args.v)
    gs = games(ticks)
    print(f"{args.file}: {len(ticks)} records, {len(gs)} games: "
          + ", ".join(f"{len(g)} ticks from {g[0].world}" for g in gs))
    for t in ticks[-args.n:] if args.n else ticks:
        print(t)
        for p in t.players:
            print(f"  {p.key()}: money {p.money}, collected {p.collected},"
                  f" +0x13c {p.field_13c}, sent to base {p.sent_to_base},"
                  f" research {p.researched} items, {p.records} records, {p.queued} queued,"
                  f" at {p.current} ({p.research:08x})")
        for o in t.objects:
            print(f"  {o.key()}: at {o.x:#06x},{o.y:#06x},{o.z:#06x}"
                  f" {o.heading:02x}{o.tilt:02x}{o.roll:02x} hp {o.hp}"
                  + (f" shield {o.shield} temperature {o.temperature} electronics"
                     f" {o.electronics} ammo {o.ammo} command {o.command:#x}"
                     f" ({o.commands} in turn, at {o.command_at}, bits {o.command_bits:#x})"
                     f" money {o.money}" if o.unit else ""))
    return 0


def cmd_diff(args: argparse.Namespace) -> int:
    ga, gb = games(load(args.a)), games(load(args.b))
    if not ga or not gb:
        raise SystemExit("trace: no game in one of them")
    a, b = ga[-1], gb[-1]
    d = first_difference(a, b)
    if d:
        i, what = d
        print(f"differ at game tick {i}:\n  {a[i - 1]}\n  {b[i - 1]}")
        for w in what:
            print(f"  {w}")
        return 1
    print(f"agree over {min(len(a), len(b))} game ticks (of {len(a)} and {len(b)})")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("show")
    s.add_argument("file")
    s.add_argument("-n", type=int, default=0)
    s.add_argument("-v", action="store_true")
    s = sub.add_parser("diff")
    s.add_argument("a")
    s.add_argument("b")
    args = ap.parse_args()
    return {"show": cmd_show, "diff": cmd_diff}[args.cmd](args)


if __name__ == "__main__":
    sys.exit(main())
