#!/usr/bin/env python3
"""Whole games of computer players against each other in the native program, on a hidden display: how
each does, with the original's faults (docs/PORT.md, "Mended faults") and without, or some of either
in one game.

  computers.py [--map FILE] [--kind N] [--boxes ID:LINE,...] [--script NAME] [--mends NAMES]
               [--of PLACE:NAMES;...] [--seed N] [--ticks N] [--speed N] [--place NAME] [--program PATH]
               [--shot PNG] [--log FILE]
                    one skirmish. Every place taken is the computer's, with SCRIPT (a name of
                    Scripts/AIPlayers: by default Single\\singleHard). --map: part of the map's file name; --kind and --boxes: the
                    page's choices, as tools/netplay.py has them; which there are is in the log, and
                    the places are 0x52d and on (line 0 nobody, then the computer's scripts, then the
                    person), their races 0x53e and on (0 by chance, 1 UCS, 2 ED, 3 LC). --mends:
                    $MOON_MENDS, for all; --of: other ones for a place's computer player alone.
                    --seed: another one, another game. --shot: a picture at the end. It ends when at
                    most one player has anything left, or after --ticks. Then how each did is printed;
                    --log keeps every line of port/harness/computers.cpp.

It needs what tools/port_replay.py needs. A few games don't show who plays better: chance decides much.
"""
from __future__ import annotations

import argparse
import os
import re
import signal
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import heavy  # noqa: E402
import port_replay  # noqa: E402
import replay  # noqa: E402

LINE = re.compile(r"computer: tick (\d+) place (\d+) race (\d+) (.*)")
STALLED = 300                                   # seconds without a line: the game stands


def last_of(text: str) -> dict[int, tuple[int, int, str]]:
    """By place: the last tick told of, the race and the rest."""
    return {int(m[2]): (int(m[1]), int(m[3]), m[4]) for m in LINE.finditer(text)}


def start(native: port_replay.Native, speed: int) -> None:
    """The program at the skirmish's page, where the harness goes on by itself."""
    native.start("start", "--trace", os.devnull, "--speed", str(speed))
    shot = replay.scratch("shot.png")
    for _ in range(90):
        if replay.brightness(shot) > 0:
            break
        time.sleep(2)
    else:
        raise replay.ReplayError("no menu after three minutes")
    time.sleep(replay.MENU_SETTLE)
    replay.until_changed("Skirmish's key", replay.PANEL, lambda: native.run("key", "s"))
    replay.new_player()


def ended(text: str, ticks: int) -> bool:
    places = last_of(text)
    left = [place for place, (_, _, rest) in places.items() if "GONE" not in rest]
    return len(places) > 1 and (len(left) < 2 or max(tick for tick, _, _ in places.values()) >= ticks)


def play(args: argparse.Namespace) -> int:
    given = {"MOON_COMPUTERS": args.script, "MOON_MENDS": args.mends, "MOON_COMPUTER_MENDS": args.of,
             "MOON_COMPUTER_SEED": args.seed, "MOON_NET_MAP_FILE": args.map, "MOON_NET_KIND": args.kind,
             "MOON_NET_BOXES": args.boxes, "MOON_NET_DRAWN": "2000", "LP_NUM_THREADS": "1"}
    os.environ.update({name: value for name, value in given.items() if value})
    heavy.take(f"computer players on {args.map or 'a map'}", heavy.GAME)
    native = port_replay.Native()
    native.path = Path(args.program or port_replay.PROGRAM).resolve()
    native.shot = args.shot
    replay._local.name = args.place
    replay.OUT.mkdir(parents=True, exist_ok=True)
    setattr(replay, "run", lambda *a: native.picture(a[1]) if a[0] == "shot" else native.run(*a))
    log = replay.run_dir() / "hook.log"
    failed = 0
    try:
        start(native, args.speed)
        text, since = "", time.monotonic()
        while not ended(text, args.ticks):
            time.sleep(2)
            native.alive()
            now = log.read_text(errors="replace")
            if len(now) != len(text):
                text, since = now, time.monotonic()
            elif time.monotonic() - since > STALLED:
                raise replay.ReplayError(f"nothing told for {STALLED} seconds")
    except (replay.ReplayError, KeyboardInterrupt) as e:
        print(f"computers: {e}")
        failed = 1
    finally:
        native.stop()
    text = log.read_text(errors="replace") if log.exists() else ""
    if args.log:
        Path(args.log).write_text(text)
    for place, (tick, race, rest) in sorted(last_of(text).items()):
        print(f"computers: place {place}, race {race}, tick {tick}: {rest}")
    return failed


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--map")
    ap.add_argument("--kind")
    ap.add_argument("--boxes")
    ap.add_argument("--script", default="Single\\singleHard")
    ap.add_argument("--mends", default="none")
    ap.add_argument("--of")
    ap.add_argument("--seed")
    ap.add_argument("--ticks", type=int, default=20000)
    ap.add_argument("--speed", type=int, default=16)
    ap.add_argument("--place", default="computers")
    ap.add_argument("--program")
    ap.add_argument("--shot")
    ap.add_argument("--log")
    args = ap.parse_args()
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(1))       # so that the program is stopped
    return play(args)


if __name__ == "__main__":
    sys.exit(main())
