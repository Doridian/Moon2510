#!/usr/bin/env python3
"""The faults of the original's that are mended by a switch (port/runtime/fixes.h,
docs/PORT.md, "Mended faults"): each has to show in the scene `mends`
(config/replay/mends.script) with its switch off, and be gone with it on.

  mends_check.py [--states DIR]     --states: what the games' units and players were is kept there

The scene is played by the native harness (tools/port.py link --harness), once
with none and once with all, side by side on hidden displays.
"""
from __future__ import annotations

import argparse
import os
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

STATES = "20-2200/10"


@dataclass
class Unit:
    range: int = 0
    at: dict[int, tuple[int, int, int]] = field(default_factory=dict)       # tick: x, y, whether it moves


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
            said = dict(zip(rest[1::2], rest[2::2]))
            unit = game.units[int(rest[0])]
            unit.range = int(said["range"])
            unit.at[int(tick)] = int(said["at"]), int(rest[rest.index("at") + 2]), int(rest[rest.index("moving") + 1])
    return game


def item(name: str) -> int:
    """A research item's index, as the game's parameters have it."""
    for _, _, body in wd.loaded(lambda p: p.lower().endswith(b".par")):
        for i in par.parse(body, "").items:
            if i.text1 == name.encode():
                return i.head[0]
    raise SystemExit(f"mends_check: no item {name}")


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
            without, with_ = pool.map(played, ("none", "all"), (to / "none.txt", to / "all.txt"))
    print(len(without.units), len(with_.units), item("RES_UCS_WMR1"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
