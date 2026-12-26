#!/usr/bin/env python3
"""A person's game, recorded to be played again (docs/REPLAY.md, "Recordings").

  recording.py show RECORDING
                    how it starts, and each thing the player did, by tick
  recording.py pack DIR --players DIR
                    the recordings made of what a game with E2150_RECORD_DIR=DIR
                    (the harness's program) left there: one for each game played

tools/port_replay.py --recording plays one. A recording is a directory: start.sav, the
saved game it starts from; events.bin, what reached the world
(port/harness/play/recording.cpp); trace.gz, some numbers of each tick; about.json.
It has no paths, and the player's name in start.sav is replaced.
"""
from __future__ import annotations

import argparse
import gzip
import json
import struct
import sys
import zlib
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

def streams(data: bytes) -> list[tuple[bool, bytes]]:
    """A saved game's parts: (whether it's a zlib stream, its contents), the
    others as they are."""
    out: list[tuple[bool, bytes]] = []
    plain = b""
    while data:
        z = zlib.decompressobj()
        try:
            part = z.decompress(data)
            whole = z.eof
        except zlib.error:
            whole = False
        if not whole:
            plain, data = plain + data[:1], data[1:]
            continue
        if plain:
            out.append((False, plain))
            plain = b""
        out.append((True, part))
        data = z.unused_data
    if plain:
        out.append((False, plain))
    return out


def nameless(data: bytes, names: list[str]) -> bytes:
    """The saved game with the players' names replaced by as many x."""
    out = b""
    for packed, part in streams(data):
        for name in names:
            raw = name.encode("latin-1", "replace")
            part = part.replace(struct.pack("<I", len(raw)) + raw,
                                struct.pack("<I", len(raw)) + b"x" * len(raw))
        out += zlib.compress(part) if packed else part
    return out


# --- packing ----------------------------------------------------------------------

def pack(raw: Path, names: list[str]) -> list[Path]:
    """The recordings of a session's directory: one for each game loaded in it."""
    whole = (raw / "trace").read_bytes()
    screen = raw / "screen.json"
    shown = json.loads(screen.read_text()) if screen.exists() else {}
    trace.check_header(whole, raw / "trace")
    ticks = whole[trace.HEADER.size:]
    size = trace.RECORD.size
    games: list[list[Event]] = []
    for e in read_events(raw / "events.bin"):
        if e.kind == START:
            games.append([])
        if games:
            games[-1].append(e)
    made: list[Path] = []
    for events in games:
        number, first, *_ = STARTED.unpack(events[0].data)
        last = len(ticks) // size
        if events[-1].kind == END:
            last = struct.unpack("<I", events.pop().data)[0]
        if last <= first:
            continue
        to = raw.parent / f"{raw.name.removesuffix('.raw')}-{len(made) + 1}"
        to.mkdir()
        save = (raw / f"{number}.sav").read_bytes()
        (to / "start.sav").write_bytes(nameless(save, names))
        (to / "events.bin").write_bytes(FILE_HEADER.pack(MAGIC, VERSION)
                                        + b"".join(e.packed() for e in events))
        with open(to / "trace.gz", "wb") as f, gzip.GzipFile("", "wb", 9, f, mtime=0) as z:
            z.write(whole[:trace.HEADER.size] + ticks[first * size:last * size])
        campaign = trace.RECORD.unpack_from(ticks, first * size)[2] == CAMPAIGN
        about = {"ticks": last - first, "first": events[0].tick + 1, "events": len(events) - 1,
                 "campaign": campaign, "game": "lostsouls", **shown}
        (to / "about.json").write_text(json.dumps(about, indent=1) + "\n")
        made.append(to)
        print(f"recording: {to}: {about['ticks']} ticks ({about['ticks'] / 1200:.1f} minutes),"
              f" {about['events']} events")
        if campaign:
            print(f"recording: {to.name}: a campaign's saved game can hold its missions' texts,"
                  " the game's own: not for the repository")
    return made


# --- its trace ----------------------------------------------------------------------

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


def cmd_pack(args: argparse.Namespace) -> int:
    # the players' names, by their directories
    names = [d.name.rsplit(".", 1)[0] for d in args.players.glob("*.*") if d.is_dir()]
    return 0 if pack(args.dir.resolve(), names) else 1


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("show").add_argument("recording")
    s = sub.add_parser("pack")
    s.add_argument("dir", type=Path)
    s.add_argument("--players", type=Path, required=True, help="the directory Players/ of the game played")
    args = ap.parse_args()
    try:
        return {"show": cmd_show, "pack": cmd_pack}[args.cmd](args)
    except replay.ReplayError as e:
        print(f"recording: {e}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
