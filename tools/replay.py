#!/usr/bin/env python3
"""The replay harness (docs/HOOK.md, "Probes"): the same skirmish played
with our functions and without, tick for tick.

  replay.py play TRACE [--ticks N] [--hooks-off NAMES]
                    the game through the hook DLL with its probes on, a new
                    player, a skirmish with the sides chosen, until N world
                    ticks are in TRACE; then the game is stopped
  replay.py check [--ticks N]
                    play twice: once with every function of config/hooks.tsv
                    ours, once with all but the fixes the original's; the
                    two traces must agree (tools/trace.py diff)

The skirmish takes the menu's defaults (the first map, one vehicle each),
with the sides set: ours the first in the list, the computer's the second.
A side left to chance is drawn from the menu thread's rand(), which differs
from run to run. Nobody gives an order in the game yet, so what moves is
the computer player and the world.

The menus are driven with tools/run.py (xdotool on the hidden display). The
game reads the mouse through DirectInput, relatively, so each position is
reached from the top left corner, where the cursor stops. The moves below
are in pointer units; the game's cursor moves about 1.6 pixels for each.
"""
from __future__ import annotations

import argparse
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import trace  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
RUN_PY = ROOT / "tools" / "run.py"
OUT = ROOT / "build" / "replay"
HOOKS = ROOT / "config" / "hooks.tsv"
TICKS = 1200            # a minute of game time
TICK_RATE = 20

# (dx, dy) from the top left corner, for the 1024x768 screen run.py sets up
NEW_PLAYER = (186, 209)         # the players screen: the new player's name
OUR_SIDE = (559, 70)            # skirmish setup: the button opening our side's list
COMPUTER_SIDE = (559, 89)       # the same for the computer
SIDE_FIRST = (-51, 22)          # from a side's button: the list's first side
SIDE_SECOND = (-57, 32)         # and its second
START = (330, 312)              # the button starting the game


class ReplayError(Exception):
    pass


def run(*args: str) -> str:
    r = subprocess.run([sys.executable, "-I", str(RUN_PY), *args], capture_output=True, text=True)
    if r.returncode:
        raise ReplayError(f"run.py {' '.join(args)}: {(r.stderr or r.stdout).strip()}")
    return r.stdout


def brightness(path: Path) -> float:
    run("shot", str(path))
    r = subprocess.run(["magick", str(path), "-format", "%[fx:mean]", "info:"],
                       capture_output=True, text=True, check=True)
    return float(r.stdout)


def at(dx: int, dy: int, click: bool = True) -> None:
    """The cursor to the corner, then (dx, dy) from it, and a click."""
    run("move", "--", "-3000", "-3000")
    time.sleep(1)
    run("move", "--", str(dx), str(dy))
    time.sleep(1)
    if click:
        run("click")
        time.sleep(2)


def nudge(dx: int, dy: int) -> None:
    run("move", "--", str(dx), str(dy))
    time.sleep(1)
    run("click")
    time.sleep(2)


def records(path: Path) -> int:
    try:
        return max(0, (path.stat().st_size - 12) // trace.RECORD.size)
    except OSError:
        return 0


def play(path: Path, ticks: int, hooks_off: str | None) -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    shot = OUT / "shot.png"
    path.unlink(missing_ok=True)
    start = ["start", "--hook", "--trace", str(path)]
    if hooks_off:
        start += ["--hooks-off", hooks_off]
    run(*start)
    try:
        # the main menu: the screen stops being black
        for _ in range(90):
            if brightness(shot) > 0:
                break
            time.sleep(2)
        else:
            raise ReplayError(f"no menu after three minutes ({shot})")
        time.sleep(3)
        run("key", "s")                 # skirmish
        time.sleep(6)
        at(*NEW_PLAYER)
        run("type", "replay")
        run("key", "Return")
        time.sleep(8)
        at(*OUR_SIDE)
        nudge(*SIDE_FIRST)
        at(*COMPUTER_SIDE)
        nudge(*SIDE_SECOND)
        run("shot", str(OUT / "setup.png"))
        at(*START)
        deadline = time.monotonic() + 180 + 3 * ticks / TICK_RATE
        last, last_change = 0, time.monotonic()
        while (n := records(path)) < ticks:
            now = time.monotonic()
            if n != last:
                last, last_change = n, now
            if now > deadline or (n and now - last_change > 60):
                brightness(shot)
                raise ReplayError(f"{n} of {ticks} ticks traced ({shot}, {OUT / 'setup.png'})")
            time.sleep(2)
    finally:
        run("stop")
    print(f"replay: {path}: {records(path)} ticks")


def originals() -> list[str]:
    """The functions of config/hooks.tsv to leave the original's: all but the
    fixes, which the game needs to play at all on some machines."""
    names = []
    for line in HOOKS.read_text().splitlines():
        c = line.split("\t")
        if line.startswith("#") or len(c) < 3:
            continue
        if c[2] != "fix":
            names.append(c[1])
    return names


def cmd_play(args: argparse.Namespace) -> int:
    play(Path(args.trace).resolve(), args.ticks, args.hooks_off)
    return 0


def cmd_check(args: argparse.Namespace) -> int:
    ours, orig = OUT / "ours.trace", OUT / "original.trace"
    off = originals()
    play(ours, args.ticks, None)
    play(orig, args.ticks, ",".join(off) if off else None)
    a, b = trace.games(trace.load(ours)), trace.games(trace.load(orig))
    if not a or not b:
        raise ReplayError("no game in a trace")
    ga, gb = a[-1][:args.ticks], b[-1][:args.ticks]
    for i, (x, y) in enumerate(zip(ga, gb)):
        if x != y:
            print(f"replay: differ at game tick {i + 1}, with {len(off)} functions the original's:\n"
                  f"  ours:     {x}\n  original: {y}")
            return 1
    print(f"replay: agree over {min(len(ga), len(gb))} ticks, with {len(off)} functions"
          f" the original's in one ({', '.join(off) or 'none'})")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("play")
    s.add_argument("trace")
    s.add_argument("--ticks", type=int, default=TICKS)
    s.add_argument("--hooks-off", metavar="NAMES")
    s = sub.add_parser("check")
    s.add_argument("--ticks", type=int, default=TICKS)
    args = ap.parse_args()
    try:
        return {"play": cmd_play, "check": cmd_check}[args.cmd](args)
    except ReplayError as e:
        print(f"replay: {e}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
