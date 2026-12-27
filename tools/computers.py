#!/usr/bin/env python3
"""Whole games of computer players against each other in the native program, on a hidden display: how
each does, with the original's faults (docs/PORT.md, "Mended faults") and without, or some of either
in one game.

  computers.py [--map FILE] [--kind N] [--boxes ID:LINE,...] [--script NAME] [--mends NAMES]
               [--of PLACE:NAMES;...] [--seed N] [--ticks N] [--speed N] [--place NAME] [--program PATH]
               [--target KIND] [--log FILE]
                    one skirmish. Every place taken is the computer's, with SCRIPT (a name of
                    Scripts/AIPlayers: by default Single\\singleHard). --map: part of the map's file
                    name; --kind and --boxes: the page's choices, as tools/netplay.py has them; which
                    there are is in the log, and the places are 0x52d and on (line 0 nobody, then the computer's scripts, then the
                    person), their races 0x53e and on (0 by chance, 1 UCS, 2 ED, 3 LC). --mends:
                    $MOON_MENDS, for all; --of: other ones for a place's computer player alone.
                    --target: each is told to attack a building of its enemy's and a kind of building
                    (src/buildingkind.h), and the log says where it goes.
                    --seed: another one, another game; the same one, the same game. It ends when at
                    most one player has anything left or isn't defeated by the kind of game's rules,
                    or after --ticks. Then how each did is printed;
                    --log keeps every line of port/harness/computers.cpp.

A game to its end: Tech War, where everything is researched and there's always money, won over all
structures, and one vehicle each to begin with (some maps' own units have no builder for a race):

  computers.py --map Duel --kind 4 --boxes 0x45e:0,0x45f:1,0x460:1,0x461:0,0x52e:3,0x53e:1,0x53f:2 --ticks 150000

ends after 15,000 to 150,000 ticks, in half a minute to two. In other kinds the money goes, and
nobody wins.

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
DEFEATED = re.compile(r"computer: tick (\d+) place (\d+) is defeated")
STALLED = 300                                   # seconds without a line: the game stands


def last_of(text: str) -> dict[int, tuple[int, int, str]]:
    """By place: the last tick told of, the race and the rest."""
    return {int(m[2]): (int(m[1]), int(m[3]), m[4]) for m in LINE.finditer(text)}


def ended(text: str, ticks: int) -> bool:
    places = last_of(text)
    out = {int(m[2]) for m in DEFEATED.finditer(text)}
    left = [place for place, (_, _, rest) in places.items() if "GONE" not in rest and place not in out]
    return len(places) > 1 and (len(left) < 2 or max(tick for tick, _, _ in places.values()) >= ticks)


def play(args: argparse.Namespace) -> int:
    given = {"MOON_COMPUTERS": args.script, "MOON_MENDS": args.mends, "MOON_COMPUTER_MENDS": args.of,
             "MOON_COMPUTER_SEED": args.seed, "MOON_NET_MAP_FILE": args.map, "MOON_NET_KIND": args.kind,
             "MOON_NET_BOXES": args.boxes, "MOON_COMPUTER_TARGET": args.target, "MOON_CLOCK": port_replay.CLOCK, "MOON_DRAWN": port_replay.DRAWN,
             "MOON_BETWEEN": "0"}
    os.environ.update({name: value for name, value in given.items() if value})
    heavy.take(f"computer players on {args.map or 'a map'}", heavy.GAME)
    native = port_replay.Native()
    native.path = Path(args.program or port_replay.PROGRAM).resolve()
    replay._local.name = args.place
    replay.OUT.mkdir(parents=True, exist_ok=True)
    log = replay.run_dir() / "hook.log"
    failed = 0
    try:
        native.start("--trace", os.devnull, "--speed", str(args.speed), "--start", "skirmish")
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
    for m in DEFEATED.finditer(text):
        print(f"computers: place {m[2]} is defeated at tick {m[1]}")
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
    ap.add_argument("--target")
    ap.add_argument("--place", default="computers")
    ap.add_argument("--program")
    ap.add_argument("--log")
    args = ap.parse_args()
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(1))       # so that the program is stopped
    return play(args)


if __name__ == "__main__":
    sys.exit(main())
