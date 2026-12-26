#!/usr/bin/env python3
"""A person's game, recorded to be played again (docs/REPLAY.md, "Recordings").

  recording.py show RECORDING
                    how it starts, and each thing the player did, by tick

tools/port_replay.py --recording plays one. New ones can't be made (docs/REPLAY.md). A recording is a directory: start.sav, the
saved game it starts from; events.bin, what reached the world
(port/harness/play/recording.cpp); trace.gz, some numbers of each tick; about.json.
It has no paths, and the player's name in start.sav is replaced.
"""
from __future__ import annotations

import argparse
import gzip
import struct
import sys
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
import replay  # noqa: E402
import trace  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
SPEED = 200                     # a recording played: as fast as the machine can
STALLED = 120                  # seconds without a tick: it won't go on

CAMPAIGN = 0                    # g_is_one_level_file in a campaign, 1 in a skirmish

MAGIC, VERSION = b"E2RC", 1
FILE_HEADER = struct.Struct("<4sI")
EVENT = struct.Struct("<IBBBBI")        # port/harness/play/recording.h: RecordedEvent
START, END, ORDER, DESIGN, GLOBAL, CONSOLE = range(1, 7)
STARTED = struct.Struct("<IIiii")       # StartedGame
ORDERED = struct.Struct("<HH20sHH")     # OrderedUnits
DESIGNED = struct.Struct("<i6i16s8i")   # Design
GLOBALS = ("the mission chosen on the globe", "0x9f1af0", "0x9f1ab4", "the mission's end")


class Event(NamedTuple):
    tick: int
    kind: int
    player: int
    level: int
    data: bytes

    def packed(self) -> bytes:
        return EVENT.pack(self.tick, self.kind, self.player, self.level, 0,
                          len(self.data)) + self.data

    def __str__(self) -> str:
        who = f"{self.tick}\tplayer {self.player} level {self.level}\t"
        if self.kind == START:
            return f"{self.tick}\tstart\trandom {STARTED.unpack(self.data)[2:]}"
        if self.kind == ORDER:
            typ, n, params, cell, rank = ORDERED.unpack_from(self.data)
            refs = [replay.UNIT.unpack_from(self.data, ORDERED.size + i * replay.UNIT.size)
                    for i in range(n)]
            target = None if cell == replay.NO_CELL else (cell, rank)
            return (f"{who}order {typ:#x}\t{params.hex()}\t{replay.ref(target)}\t"
                    + ",".join(replay.ref((c, r)) for c, r in refs))
        if self.kind == DESIGN:
            what, record, *_ = DESIGNED.unpack_from(self.data)
            return f"{who}design {'new' if what == 1 else 'changed'}\t{record}"
        if self.kind == GLOBAL:
            which, value = struct.unpack("<ii", self.data)
            return f"{self.tick}\t{GLOBALS[which]}\t{value}"
        if self.kind == CONSOLE:
            return f"{self.tick}\tconsole\t{self.data.rstrip(bytes(1)).decode('latin-1')}"
        return f"{self.tick}\tend"


def read_events(path: Path) -> list[Event]:
    d = path.read_bytes()
    if d[:FILE_HEADER.size] != FILE_HEADER.pack(MAGIC, VERSION):
        raise replay.ReplayError(f"{path}: not a recording's events of this version")
    out: list[Event] = []
    at = FILE_HEADER.size
    while at + EVENT.size <= len(d):
        tick, kind, player, level, _, size = EVENT.unpack_from(d, at)
        at += EVENT.size
        if at + size > len(d):
            break               # cut off
        out.append(Event(tick, kind, player, level, d[at:at + size]))
        at += size
    return out


# --- the saved game -------------------------------------------------------------

def read_trace(path: Path) -> list[trace.Tick]:
    with gzip.open(path) as z:
        plain = replay.scratch("recorded.trace")
        plain.parent.mkdir(parents=True, exist_ok=True)
        plain.write_bytes(z.read())
    return trace.load(plain)


def same(a: list[trace.Tick], b: list[trace.Tick], names: str) -> int | None:
    """The first tick where two traces differ, or None. The level shown
    (cells) is the player's view, which a recording played doesn't have."""
    def seen(t: trace.Tick) -> trace.Tick:
        return t._replace(cells=b"")

    if not a or not b:
        raise replay.ReplayError(f"{names}: not one tick in {' and '.join(n for n, t in zip(names.split(' / '), (a, b)) if not t)}:"
                                 " nothing was compared")
    for x, y in zip(a, b):
        if seen(x) != seen(y):
            print(f"recording: {names}: differ at tick {x.world}")
            for w in trace.differ(x, y._replace(cells=x.cells)):
                print(f"  {w}")
            return x.world
    if len(a) != len(b):
        print(f"recording: {names}: {len(a)} ticks, {len(b)}")
        return min(a[-1].world, b[-1].world) + 1
    print(f"recording: {names}: agree over {len(a)} ticks")
    return None


def cmd_show(args: argparse.Namespace) -> int:
    recording = Path(args.recording)
    print((recording / "about.json").read_text(), end="")
    for e in read_events(recording / "events.bin"):
        print(e)
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("show").add_argument("recording")
    args = ap.parse_args()
    try:
        return cmd_show(args)
    except replay.ReplayError as e:
        print(f"recording: {e}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
