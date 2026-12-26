#!/usr/bin/env python3
"""A person's game, recorded to be played again (docs/HOOK.md, "Recordings").

  recording.py start [NAME] [--size WxH] [--fullscreen] [--no-music] [--wide]
                    the original in a window (--size: its resolution, 1920x1200
                    unless given; --fullscreen: filling your main monitor), with its music and sound if GStreamer has the
                    plugins for them (gst-plugins-good), to play as you like: load a saved game, or start one. Once you leave
                    it, each game you played is a recording of its own, in
                    scratch/recordings/NAME-1, NAME-2, ... (NAME: the date and
                    time unless given)
  recording.py check RECORDING [--window] [--ticks N] [--detail TICK]
                    the recording played again, first by the original, which
                    must do as it did when it was recorded (or the recording is
                    bad), then with our functions, which must do as the
                    original. --detail: only the ticks near that one compared,
                    but object by object: what differs, after a check said when
  recording.py show RECORDING
                    how it starts, and each thing the player did, by tick
  recording.py pack DIR
                    the recordings made of what a session left in DIR (start
                    does it; for one that was cut off)

A recording is a directory: start.sav, the saved game it starts from; events.bin,
what reached the world (hook/recording.cpp); trace.gz, some numbers of each tick;
about.json (with --wide it says so, and the size: check plays it the same). It has no paths, and the player's name in start.sav is
replaced. The games you save while you record stay in
build/lostsouls/run-record/out/Players/NAME/:
to go on from a saved game of another
install, copy it there.
"""
from __future__ import annotations

import argparse
import gzip
import json
import os
import shutil
import struct
import subprocess
import sys
import time
import zlib
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
import game  # noqa: E402
import heavy  # noqa: E402
import replay  # noqa: E402
import run  # noqa: E402
import trace  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
RECORDINGS = ROOT / "scratch" / "recordings"
INSTANCE = "record"             # run.py's, for the person's game
WINDOWED = False                # check --window: drawn by the graphics card, on no screen
WINDOW = "1920x1200"            # its resolution, in a window
SPEED = 200                     # a recording played: as fast as the machine can
STALLED = 120                  # seconds without a tick: it won't go on
NEAR = 20                       # ticks before and after --detail's

CAMPAIGN = 0                    # DAT_00763cf8 in a campaign, 1 in a skirmish

MAGIC, VERSION = b"E2RC", 1
FILE_HEADER = struct.Struct("<4sI")
EVENT = struct.Struct("<IBBBBI")        # hook/recording.h: RecordedEvent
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
    others as they are (tools/replay.py, inflated)."""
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


# --- recording --------------------------------------------------------------------

def run_dir() -> Path:
    return game.BUILD / f"run-{INSTANCE}"


def players() -> list[str]:
    """The names of the players made there, by their directories."""
    return [d.name.rsplit(".", 1)[0] for d in (run_dir() / "out" / "Players").glob("*.*")
            if d.is_dir()]


def pack(raw: Path) -> list[Path]:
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
        (to / "start.sav").write_bytes(nameless(save, players()))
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


def plays_mpeg() -> bool:
    """Whether GStreamer has what Wine needs for the game's music
    (docs/RUNNING.md); without it the game would freeze."""
    return all(shutil.which("gst-inspect-1.0") and subprocess.run(
        ["gst-inspect-1.0", "--exists", element], check=False).returncode == 0
        for element in ("mpegaudioparse", "mpg123audiodec"))


def cmd_start(args: argparse.Namespace) -> int:
    name = args.name or time.strftime("%Y%m%d-%H%M%S")
    raw = RECORDINGS / f"{name}.raw"
    if raw.exists() or (RECORDINGS / f"{name}-1").exists():
        raise replay.ReplayError(f"{RECORDINGS / name}: there's one already")
    raw.mkdir(parents=True)
    os.environ["E2150_RUN"] = INSTANCE
    size = args.size or ("{}x{}".format(*run.monitor()) if args.fullscreen else WINDOW)
    (raw / "screen.json").write_text(json.dumps({"size": size, "wide": args.wide}))
    start = ["start", "--hook", "--hooks-off", replay.originals_list(), "--trace",
             str(raw / "trace"), "--trace-ticks", "short", "--record-dir", str(raw),
             "--size", size]
    if not args.hidden:
        start.append("--visible")
    if args.wide:
        start.append("--wide")
    start.append("--fullscreen" if args.fullscreen else "--window")
    if args.no_music:
        pass
    elif plays_mpeg():
        start.append("--music")
    else:
        print("recording: no music, and few sounds: GStreamer can't play MPEG audio"
              " (the package gst-plugins-good)")
    print("recording: starting the game")
    try:
        replay.run(*start)
        replay.check_hook_log(replay.originals_list())
        print("recording: play. Leave the game when you're done, and it's kept", flush=True)
        while replay.run("running").strip() == "yes":
            time.sleep(2)
    except KeyboardInterrupt:
        print("recording: stopping the game")
    finally:
        replay.run("stop")
    for line in (run_dir() / "hook.log").read_text(errors="replace").splitlines():
        if line.startswith("recording: tick"):
            print(line)
    made = pack(raw)
    shutil.rmtree(raw)
    if not made:
        print("recording: no game was played, so there's no recording")
    return 0 if made else 1


# --- playing ----------------------------------------------------------------------

def read_trace(path: Path) -> list[trace.Tick]:
    with gzip.open(path) as z:
        plain = replay.scratch("recorded.trace")
        plain.parent.mkdir(parents=True, exist_ok=True)
        plain.write_bytes(z.read())
    return trace.load(plain)


def play(recording: Path, ours: bool, ticks: int, which: str) -> list[trace.Tick]:
    """The recording played, with ours or the original's, and its trace. A game
    that never gets to its first tick is started once more: the graphics
    driver can stand still for minutes (docs/HOOK.md, "Recordings"). One that
    doesn't get there the second time either has no ticks, which same() says."""
    played = play_once(recording, ours, ticks, which)
    if not played:
        print("recording: not one tick: started again")
        played = play_once(recording, ours, ticks, which)
    return played


def play_once(recording: Path, ours: bool, ticks: int, which: str) -> list[trace.Tick]:
    side = "ours" if ours else "original"
    replay._local.name = f"play-{side}"
    path = replay.OUT / f"{recording.name}.{side}.trace"
    path.parent.mkdir(parents=True, exist_ok=True)
    path.unlink(missing_ok=True)
    replay._counters.pop(path, None)
    out = replay.run_dir() / "out"
    shutil.rmtree(out / "Players", ignore_errors=True)
    out.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(recording / "start.sav", out / "replay.sav")
    start = ["start", "--hook", "--trace", str(path), "--trace-ticks", which, "--play-dir",
             str(recording), "--speed", str(SPEED), "--timeout", "300"]
    if WINDOWED:
        start.append("--window")
    about = json.loads((recording / "about.json").read_text())
    if about.get("wide"):       # the interface as it was fitted then
        start += ["--wide", "--size", about["size"]]
    if ours:
        start += ["--calls", str(replay.OUT / f"{recording.name}.calls.tsv")]
    else:
        start += ["--hooks-off", replay.originals_list()]
    began = time.monotonic()
    replay.run(*start)
    log = replay.run_dir() / "hook.log"
    try:
        replay.check_hook_log(None if ours else replay.originals_list())
        last, changed = 0, time.monotonic()
        while (n := replay.records(path)) < ticks:
            if n != last:
                last, changed = n, time.monotonic()
            if time.monotonic() - changed > STALLED:
                replay.run("shot", str(replay.scratch("shot.png")))
                print(f"recording: {side}: no tick for {STALLED} seconds, after {n} of {ticks}"
                      f" ({replay.scratch('shot.png')})")
                break
            time.sleep(1)
    finally:
        replay.run("stop")
    for line in log.read_text(errors="replace").splitlines():
        if line.startswith("recording: ") and line.split()[1] in ("tick", "an", "can't", "not"):
            print(f"{side}: {line}")
    print(f"recording: {side}: {replay.records(path)} ticks in {time.monotonic() - began:.0f}"
          " seconds")
    return trace.load(path)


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


def cmd_check(args: argparse.Namespace) -> int:
    global WINDOWED
    WINDOWED = args.window
    recording = Path(args.recording).resolve()
    about = json.loads((recording / "about.json").read_text())
    if (of := about.get("game")) != "lostsouls":
        raise replay.ReplayError(f"{recording.name} is no game of Lost Souls ({of})")
    if old := game.old_hook():
        raise replay.ReplayError(old)
    recorded = read_trace(recording / "trace.gz")
    if args.detail:
        heavy.take(f"recording {recording.name}", heavy.GAME)
        near = [t for t in recorded if abs(t.world - args.detail) <= NEAR]
        if not near:
            raise replay.ReplayError(f"no tick {args.detail} in it")
        which = f"{near[0].world}-{near[-1].world}"
        original = play(recording, False, len(near), which)
        same(near, [t._replace(body=b"") for t in original], "recorded / original")
        ours = play(recording, True, len(near), which)
        return 0 if same(ours, original, "ours / original") is None else 1
    if args.ticks:
        recorded = recorded[:args.ticks]
    heavy.take(f"recording {recording.name}", heavy.GAME)
    original = play(recording, False, len(recorded), "short")[:len(recorded)]
    if same(recorded, original, "recorded / original") is not None:
        print("recording: a bad recording: the original doesn't play it as it was played."
              " Nothing is said about ours")
        return 2
    ours = play(recording, True, len(recorded), "short")[:len(recorded)]
    at = same(ours, original, "ours / original")
    if at is not None:
        print(f"recording: what differs: recording.py check {args.recording} --detail {at}")
        return 1
    calls = replay.read_calls(replay.OUT / f"{recording.name}.calls.tsv")
    print(f"recording: the game called {sum(1 for n in calls.values() if n)} of the {len(calls)}")
    return 0


def cmd_show(args: argparse.Namespace) -> int:
    recording = Path(args.recording)
    print((recording / "about.json").read_text(), end="")
    for e in read_events(recording / "events.bin"):
        print(e)
    return 0


def cmd_pack(args: argparse.Namespace) -> int:
    return 0 if pack(Path(args.dir).resolve()) else 1


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("start")
    s.add_argument("name", nargs="?")
    s.add_argument("--size", metavar="WxH")
    s.add_argument("--fullscreen", action="store_true")
    s.add_argument("--no-music", action="store_true")
    s.add_argument("--wide", action="store_true", help="the interface fitted to a screen wider than 4:3")
    s.add_argument("--hidden", action="store_true", help="on a hidden display, for tests")
    s = sub.add_parser("check")
    s.add_argument("recording")
    s.add_argument("--window", action="store_true", help="drawn by the graphics card, on no screen")
    s.add_argument("--ticks", type=int, metavar="N")
    s.add_argument("--detail", type=int, metavar="TICK")
    s = sub.add_parser("show")
    s.add_argument("recording")
    s = sub.add_parser("pack")
    s.add_argument("dir")
    args = ap.parse_args()
    try:
        return {"start": cmd_start, "check": cmd_check, "show": cmd_show,
                "pack": cmd_pack}[args.cmd](args)
    except replay.ReplayError as e:
        print(f"recording: {e}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
