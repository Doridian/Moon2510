#!/usr/bin/env python3
"""Whom the drawing shows through the ground (docs/PORT.md, "Units underground"): nobody
that the player doesn't see already.

  underground_check.py [--only PART,...]

The program is the port's harness (tools/port.py link --harness), which writes down in each
tick every vehicle in the tunnels, whether its player here sees it by what the ticks keep
in it, and whether it's shown (port/harness/underground.cpp). The parts:

- battle: the scene `tunnels` (config/replay/scenes/), by the graphics card, with the setting on and off:
  our units, enemies near them, enemies that nobody of ours sees, one group of those behind a
  tile of rock; and these as an ally's, and as an enemy's again. The game has to be
  the same to the tick, the pictures too where nobody is seen, and what's under the pointer. Over
  a shape that's nothing; in the tunnels, at the same place, it's the vehicle
- net: a network game of two on this machine, without a card. Everybody's vehicles are put below, first far
  from each other, then together where the host's was, and then where the guest's was
- netoff: the same with the setting off in the second program: their worlds have to stay the same

Each fails too if there was nobody to be hidden or nobody to be shown.
"""
from __future__ import annotations

import argparse
import os
import shutil
import struct
import subprocess
import sys
import tempfile
from collections import Counter
from functools import partial
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import frames  # noqa: E402
import game as which  # noqa: E402
import heavy  # noqa: E402
import netplay  # noqa: E402
import replay  # noqa: E402

OUT = which.BUILD / "underground"
SCENE = "tunnels"
SIZE = "1920x1200"                              # by which the pointer is where OVER_ONE wants it
NOBODY_SEEN = (6955,)                           # the scene's picture over enemies that none of ours sees
OVER_ONE, ON_ONE = 7075, 7079                   # the pointer over one of ours, seen from above and from below
BURIED = 0xFFEC                                 # port/harness/play/scene.h
MAP, TICKS, SPEED = 6, 900, 8                   # the network game's: its map by the list's line
APART, AT_HOST, AT_GUEST = 6300, 6500, 6750     # the ticks at which its vehicles are put below


class Bad(Exception):
    pass


def lines(log: Path) -> Counter[tuple[str, bool, bool]]:
    """How many vehicles below there were, in all ticks together: whose, seen, shown."""
    counts: Counter[tuple[str, bool, bool]] = Counter()
    for line in log.read_text().splitlines():
        tick, *words = line.split()
        if words[0] == "shown":
            if words[1] != words[4]:
                raise Bad(f"tick {tick}: {words[1]} are shown, of which {words[4]} are vehicles below: {log}")
            continue
        _, whose, seen, shown, *_ = words
        counts[whose, seen == "1", shown == "1"] += 1
    return counts


def check_sight(log: Path, wanted: tuple[tuple[str, bool, bool], ...]) -> str:
    """Nobody is shown that isn't seen; and there were those that are wanted."""
    counts = lines(log)
    given_away = {whose: n for (whose, seen, shown), n in counts.items() if shown and not seen}
    if given_away:
        raise Bad(f"shown although the player doesn't see them: {given_away} ({log})")
    for one in wanted:
        if not counts[one]:
            raise Bad(f"there was nobody {one[0]}, {'seen' if one[1] else 'not seen'}, {'shown' if one[2] else 'not shown'}: "
                      f"this says nothing ({log})")
    return ", ".join(f"{whose} {'seen' if seen else 'unseen'}: {counts[whose, seen, True]} shown, {counts[whose, seen, False]} not"
                     for whose, seen in sorted({key[:2] for key in counts}))


def battle() -> None:
    for how in ("on", "off"):
        done = subprocess.run([sys.executable, "-I", str(Path(__file__).with_name("port_replay.py")), "--pictures", str(OUT / how),
                               "--scene", SCENE, "--card", "--size", SIZE, f"--options=--show-underground {how}"],
                              env={**os.environ, "MOON_UNDERGROUND": str(OUT / f"battle-{how}.txt"), "E2150_RUN": f"underground-{how}"},
                              capture_output=True, text=True, check=False)
        if done.returncode:
            raise Bad(f"the scene with the setting {how}: " + " / ".join(done.stdout.strip().splitlines()[-4:]))
    print("underground: battle: " + check_sight(OUT / "battle-on.txt", (
        ("own", True, True), ("other", True, True), ("other", False, False), ("ally", True, True))))
    if (OUT / "battle-off.txt").read_text():
        raise Bad("something is shown with the setting off")
    on, off = OUT / "on" / SCENE, OUT / "off" / SCENE
    # (the games are ended from outside, after the last picture, one some ticks later than the other)
    game = f"{frames.load_scene(SCENE).game}.trace"
    traces = sorted(((directory / game).read_bytes() for directory in (on, off)), key=len)
    if not traces[0] or not traces[1].startswith(traces[0]):
        raise Bad("the game isn't the same with the setting on and off")
    for name in ["pointed.txt", *(f"{tick}.bmp" for tick in NOBODY_SEEN)]:
        if (on / name).read_bytes() != (off / name).read_bytes():
            raise Bad(f"{name} isn't the same with the setting on and off")
    pointed = dict(line.split(": ") for line in (on / "pointed.txt").read_text().splitlines())
    if pointed[str(OVER_ONE)] != "nothing" or pointed[str(ON_ONE)] == "nothing":
        raise Bad(f"under the pointer over a shape: {pointed[str(OVER_ONE)]}; on the vehicle in the tunnels: {pointed[str(ON_ONE)]}")
    different = [f.name for f in sorted(on.glob("*.bmp")) if f.read_bytes() != (off / f.name).read_bytes()]
    if not different:
        raise Bad("no picture shows anybody")
    print(f"underground: battle: the same to the tick with and without; {len(different)} pictures show somebody; "
          "the pointer over one finds nothing")


def order(tick: int, *numbers: int) -> replay.Order:
    return replay.Order(tick, BURIED, struct.pack("<10h", *numbers, *[0] * (10 - len(numbers))), None, [])


def are_there(hub: netplay.Hub, players: int) -> bool:
    return hub.everybody(players) if players > 1 else bool(hub.ready())


def net(name: str, second: str) -> None:
    directory = OUT / name
    shutil.rmtree(directory, ignore_errors=True)
    directory.mkdir(parents=True)
    netplay.PLACE = f"underground-{name}"
    netplay.OUT.mkdir(parents=True, exist_ok=True)
    replay.write_orders([order(APART, *EVERYWHERE), order(AT_HOST, *GUEST_TO_HOST),
                         order(AT_GUEST, *BOTH_TO_GUEST)], directory / "orders.bin")
    orders = {"orders.bin": (directory / "orders.bin").read_bytes()}
    programs: list[netplay.Program] = []
    with tempfile.TemporaryDirectory(prefix="underground") as place:
        hub = netplay.Hub(f"{place}/hub", 1, 0, 0, 0)
        traces = netplay.Comparison([netplay.trace_of(i) for i in range(2)])
        try:
            for i, how in enumerate(("on", second)):
                extra = {"E2150_ORDERS_IN": "U:\\orders.bin", "MOON_UNDERGROUND": str(directory / f"{i}.txt"),
                         **({} if i else {"MOON_NET_START": "2", "MOON_NET_MAP": str(MAP)})}
                programs.append(netplay.Program(
                    i, SPEED, [*(["--join", hub.invite(2)] if i else ["--host", hub.listens]), "--show-underground", how],
                    extra, [], True, orders))
                netplay.wait(programs, "a program at the hub", partial(are_there, hub, i + 1), 60)
            netplay.wait(programs, "the game", lambda: traces.same >= TICKS or bool(traces.difference), 600)
        finally:
            traces.finish()             # what one still does while the other ends isn't compared
            for program in programs:
                program.stop()
    if traces.difference:
        raise Bad(f"the worlds differ: {traces.difference}")
    shown = (("own", True, True), ("other", True, True), ("other", False, False))
    for i in range(1 if second == "off" else 2):
        print(f"underground: {name}: program {i}: " + check_sight(directory / f"{i}.txt", shown))
    if second == "off" and (directory / "1.txt").read_text():
        raise Bad("the second shows something with the setting off")
    print(f"underground: {name}: {traces.same} ticks the same in both")


# Areas and where they go, as BURIED has them: all where they are, what the guest has to the host's
# place, and both to the guest's: each one's view stays where it began
EVERYWHERE = (4, 4, 250, 250, 4, 4)
GUEST_TO_HOST = (150, 37, 154, 41, 43, 160, 1)
BOTH_TO_GUEST = (40, 158, 48, 165, 150, 35, 1)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--only", default="battle,net,netoff")
    args = ap.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    bad = 0
    for part in args.only.split(","):
        try:
            if part == "battle":
                battle()
            else:
                with heavy.turn("underground-check", 2 * heavy.GAME):
                    net(part, "off" if part == "netoff" else "on")
        except (Bad, netplay.Failed) as e:
            print(f"underground: {part}: {e}")
            bad += 1
    return int(bool(bad))


if __name__ == "__main__":
    sys.exit(main())
