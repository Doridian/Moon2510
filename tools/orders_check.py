#!/usr/bin/env python3
"""The check of what other machines send refuses no order that the game itself
gives (port/runtime/ordercheck.cpp, docs/NETPLAY.md, "What's checked").

  orders_check.py [--game G,...] [--recording DIR]... [--bits 32|64]
                  [--program PATH]
        Games are played by port_replay.py (default: those with orders in
        them), and recordings of a person's (tools/recording.py). Each order
        of the interface, and each command that a unit gets from a computer
        player, a script or a button, is made the message that a network game
        would send, and checked (port/harness/proper.cpp). At the first one each
        kind is made once more by the interface's own functions, with what the
        player of that game has, for those that no game gives. None may be refused.
        And every type of command that src/ makes must be one that the check
        knows. Told: which of those types the games gave.

The games' own traces aren't looked at here: make port-replay does that.
"""
from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import game as which  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
GAMES = "skirmish,lc,ui,ui2,battle,battle2,battle3,mission,natives,keys,mouse,weapons"
# Made by the editor and by the views alone, never an order in a network game
NOT_ORDERS: dict[int, str] = {}


def named_types() -> dict[str, int]:
    text = (ROOT / "src" / "commandnumbers.h").read_text()
    return {name: int(value, 0) for name, value in re.findall(r"(COMMAND_\w+)\s*=\s*(\w+)", text)}


def given_types() -> dict[int, str]:
    """The types of the commands that src/ makes, each with a place."""
    named = named_types()
    found: dict[int, str] = {}
    for path in sorted((ROOT / "src").glob("*.cpp")):
        for number, line in enumerate(path.read_text(encoding="latin-1").splitlines(), 1):
            if line.lstrip().startswith("//"):
                continue
            for word in re.findall(r"(?:make_command|GIVE\w*|\bgive)\((?:\w+, )?(0x[0-9a-f]+|COMMAND_\w+)\b", line) \
                    + re.findall(r"\btype = (0x[0-9a-f]+|COMMAND_\w+);", line) \
                    + re.findall(r"\? (0x[0-9a-f]+|COMMAND_\w+) : (?:0x[0-9a-f]+|COMMAND_\w+)", line) \
                    + re.findall(r"\? (?:0x[0-9a-f]+|COMMAND_\w+) : (0x[0-9a-f]+|COMMAND_\w+)", line):
                value = int(word, 16) if word.startswith("0x") else named.get(word)
                if value is not None and 0 < value < 0x200:
                    found.setdefault(value, f"{path.name}:{number}")
    return found


def play(arguments: list[str], bits: int, name: str) -> list[str]:
    environment = {**os.environ, "MOON_CHECK_ORDERS": "1", "E2150_RUN": name}
    subprocess.run([sys.executable, str(ROOT / "tools" / "port_replay.py"), "--bits", str(bits), *arguments],
                   env=environment, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    log = which.THIS.build / f"run-{name if bits == 32 else f'{name}{bits}'}" / "hook.log"
    return [line for line in log.read_text(errors="replace").splitlines() if line.startswith("order ")] \
        if log.exists() else []


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--game", default=GAMES)
    ap.add_argument("--recording", action="append", default=[])
    ap.add_argument("--bits", type=int, choices=(32, 64), default=64)
    ap.add_argument("--program")
    args = ap.parse_args()
    more = ["--program", args.program] if args.program else []
    runs = [(name, ["--game", name, "--speed", "4", *more]) for name in args.game.split(",") if name]
    runs += [(Path(directory).name, ["--recording", directory, *more]) for directory in args.recording]
    bad = 0
    seen: dict[str, set[int]] = {"interface": set(), "unit": set(), "made": set()}
    unknown: set[int] = set()
    for name, arguments in runs:
        lines = play(arguments, args.bits, f"orders-{name}")
        refused = [line for line in lines if line.startswith("order REFUSED")]
        for line in lines:
            if found := re.match(r"order (?:good|REFUSED): (\w+), type (0x\w+)", line):
                seen[found[1]].add(int(found[2], 16))
            if found := re.match(r"order unknown: (0x\w+)", line):
                unknown.add(int(found[1], 16))
        records = sum(": record, " in line for line in lines)
        print(f"orders: {name}: {sum(': interface, ' in line for line in lines)} sorts of the interface's, "
              f"{records} of records, {sum(': unit, ' in line for line in lines)} of units', {len(refused)} refused", flush=True)
        for line in refused[:20]:
            print(f"  {line}")
        bad += len(refused)
        if not lines:
            print("  it didn't play, or has no orders")
            bad += 1
    given = given_types()
    missing = {type: place for type, place in given.items() if type in unknown and type not in NOT_ORDERS}
    for type, place in sorted(missing.items()):
        print(f"orders: the check doesn't know {type:#x}, made at src/{place}")
    all_seen = seen["interface"] | seen["unit"] | seen["made"]
    print(f"orders: src/ makes {len(given)} types, {len(missing)} unknown to the check; "
          f"{len(all_seen & given.keys())} of them seen, {len(seen['interface'])} from the interface in play")
    print("orders: not seen: " + " ".join(f"{type:#x}" for type in sorted(given.keys() - all_seen)))
    return 1 if bad or missing else 0


if __name__ == "__main__":
    sys.exit(main())
