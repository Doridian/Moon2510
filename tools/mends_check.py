#!/usr/bin/env python3
"""The faults of the original's that are mended by a switch (port/runtime/fixes.h,
docs/PORT.md, "Mended faults"): each has to show in the scene `mends`
(config/replay/mends.script) with its switch off, and be gone with it on.

  mends_check.py [--states DIR]     --states: what the games' units and players were is kept there

The scene is played by the native harness (tools/port.py link --harness), once
with none and once with all, side by side on hidden displays. The computer player's
faults come up in whole games of its own (tools/computers.py), each played both ways too.
"""
from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys
import tempfile
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import game as which  # noqa: E402
import par  # noqa: E402
import wd  # noqa: E402

STATES = "20-420/10"
FOUR_WEAPONS = "b0001"          # the scene's chassis with four, as the harness names it


@dataclass
class Unit:
    entry: str = ""
    range: int = 0
    places: set[tuple[int, int]] = field(default_factory=set)               # in its platoon, one after the other


@dataclass
class Game:
    items: dict[tuple[int, str], set[int]] = field(default_factory=dict)    # (player, list): items, at the end
    units: dict[int, Unit] = field(default_factory=lambda: defaultdict(Unit))


def played(mends: str, states: Path) -> Game:
    e = {**os.environ, "MOON_MENDS": mends, "MOON_STATES": STATES, "MOON_STATES_FILE": str(states.resolve()),
         "E2150_RUN": f"mends-{mends}"}
    # (it says that there's no trace of the original's to compare with, and there is none)
    ran = subprocess.run([sys.executable, str(ROOT / "tools" / "port_replay.py"), "--game", "mends", "--speed", "4",
                          "--original", os.devnull], env=e, capture_output=True, text=True, check=False)
    if not states.exists() or not states.stat().st_size:
        raise SystemExit(f"mends_check: the scene wasn't played with {mends}:\n{ran.stdout}{ran.stderr}")
    game = Game()
    for line in states.read_text().splitlines():
        tick, what, *rest = line.split()
        if what == "items":
            game.items[int(rest[0]), rest[1]] = {int(i) for i in rest[2:]}
        else:
            unit = game.units[int(rest[0])]
            said = rest[1:]
            unit.entry = said[said.index("entry") + 1]
            unit.range = int(said[said.index("range") + 1])
            place = said.index("place")
            if said[said.index("group") + 1] == "1":
                unit.places.add((int(said[place + 1]), int(said[place + 2])))
    return game


def computers(mends: str, log: Path, *args: str) -> str:
    """What the harness tells of a game of computer players, always the same one."""
    ran = subprocess.run([sys.executable, str(ROOT / "tools" / "computers.py"), "--mends", mends, "--seed", "1",
                          "--place", log.stem, "--log", str(log.resolve()), *args], capture_output=True, text=True, check=False)
    if ran.returncode or not log.exists():
        raise SystemExit(f"mends_check: no game of computer players with {mends}:\n{ran.stdout}{ran.stderr}")
    return log.read_text(errors="replace")


# The four players of a map of islands: by turns the UCS and the ED, with one vehicle each and 50 000
ISLANDS = ["--kind", "5", "--map", "aegean", "--ticks", "12000",
           "--boxes", "0x45e:3,0x460:3,0x461:1,0x52e:3,0x52f:3,0x530:3,0x53e:1,0x53f:2,0x540:1,0x541:2"]
# Two who are told of a building to attack, and to attack factories
TARGET = ["--kind", "5", "--map", "Duel", "--ticks", "8000", "--boxes", "0x45e:3,0x461:0,0x52e:3,0x53e:1,0x53f:2", "--target", "6"]

# Four who are to capture all heroes, with much money and quick research: transporters come at tick 8000 or so
HEROES = ["--kind", "1", "--map", "srilanka", "--ticks", "14000",
          "--boxes", "0x45e:1,0x45f:4,0x460:3,0x52e:3,0x52f:3,0x530:3,0x53e:1,0x53f:2,0x540:1,0x541:2"]
# The UCS against the ED, with everything researched
SHADOWS = ["--kind", "4", "--map", "Duel", "--ticks", "16000", "--boxes", "0x45e:0,0x45f:1,0x460:0,0x461:0,0x52e:3,0x53e:1,0x53f:2"]


def sent_for_heroes_at_home(log: str) -> bool:
    """Whether transporters flew for heroes who stood at home already, for more than what's left of a flight."""
    last = {m[1]: int(m[2]) for m in re.finditer(r"place (\d+) race .* fetches (\d+)/", log)}
    return sum(last.values()) > 1000


def hides_groups(log: str) -> bool:
    return "a unit that hides its friends is made" in log


def sent_without_way(log: str) -> bool:
    return "has no way" in log


def goes_to_target(log: str) -> list[bool]:
    """Of each attack, whether it goes to the building told of."""
    return [m[1] == m[2] for m in re.finditer(r"attack goes to (\S+); first on the list is (\S+)", log)
            if not m[1].startswith("32768")]             # nowhere yet


def item(name: str) -> int:
    """A research item's index, as the game's parameters have it."""
    for _, _, body in wd.loaded(lambda p: p.lower().endswith(b".par")):
        for i in par.parse(body, "").items:
            if i.text1 == name.encode():
                return i.head[0]
    raise SystemExit(f"mends_check: no item {name}")


def shown(without: Game, with_: Game) -> dict[str, tuple[bool, bool]]:
    """For each mend, whether the scene has its fault without it, and what's right with it."""
    held = item("RES_UCS_WMR1")
    mine, foe = 0, 1                    # the players: it's held back for one, who hands on to the other
    # The tank with four weapons, of which only one that sits on another reaches this far
    tank = next(n for n, unit in with_.units.items() if unit.entry == FOUR_WEAPONS)
    # The platoon's third unit, three tiles below its first
    third = [n for n, unit in with_.units.items() if (0, 3) in unit.places]
    return {
        "held-research": (held in without.items[mine, "held"] and held in without.items[foe, "open"],
                          held in with_.items[foe, "held"] and held not in with_.items[foe, "open"]),
        "second-weapon": (without.units[tank].range == 8, with_.units[tank].range == 10),
        "formation": (bool(third) and (0, 3) not in without.units[third[0]].places, len(third) == 1),
    }


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--states", type=Path)
    args = ap.parse_args()
    if not which.ORIG.exists():
        print("mends_check: not checked: no game")
        return 0
    with tempfile.TemporaryDirectory() as made:
        to = args.states or Path(made)
        to.mkdir(parents=True, exist_ok=True)
        with ThreadPoolExecutor() as pool:
            ways = ("none", "all")
            islands = pool.map(lambda w: computers(w, to / f"islands-{w}.log", *ISLANDS), ways)
            targets = pool.map(lambda w: computers(w, to / f"target-{w}.log", *TARGET), ways)
            heroes = pool.map(lambda w: computers(w, to / f"heroes-{w}.log", *HEROES), ways)
            shadows = pool.map(lambda w: computers(w, to / f"shadows-{w}.log", *SHADOWS), ways)
            without, with_ = pool.map(played, ways, (to / "none.txt", to / "all.txt"))
            island, island_with = map(sent_without_way, islands)
            target, target_with = map(goes_to_target, targets)
            hero, hero_with = map(sent_for_heroes_at_home, heroes)
            shadow, shadow_with = map(hides_groups, shadows)
    checks = shown(without, with_)
    checks["builder-way"] = island, not island_with
    checks["first-target"] = bool(target) and not any(target), bool(target_with) and all(target_with)
    checks["hero-at-home"] = hero, not hero_with
    checks["shadow-units"] = not shadow, shadow_with
    for name, (off, on) in checks.items():
        print(f"mends_check: {name}: " + ("shown without it, gone with it" if off and on else
                                          "not gone with it" if off else "NOT shown without it"))
    wrong = sum(not (off and on) for off, on in checks.values())
    print(f"mends_check: {wrong} of {len(checks)} went wrong")
    return wrong != 0


if __name__ == "__main__":
    sys.exit(main())
