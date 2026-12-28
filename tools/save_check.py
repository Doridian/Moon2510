#!/usr/bin/env python3
"""Whether a saved network game goes on as the one that was saved, and what damaged ones do.

  save_check.py trial [--every N] [--ticks N] [--count N] [GAME...]
  save_check.py damaged [--files N] [--chance N] [--program PATH] [--keep]

Both are played by tools/computers.py: a skirmish of computer players, in the port's harness
(tools/port.py link --harness; port/harness/savetrial.cpp), without a picture.

trial: --count times, --every ticks apart, the game is saved with what the original leaves out,
played on for --ticks, loaded, and played again: the two have to be the same, tick for tick, by all
that the trace has. For network games themselves there's `netplay.py --save`.

damaged: a save is written, and --files copies of it are loaded one after the other, each of which has
something wrong: cut off, bytes changed as it's stored, or, which its own checks can't find, bytes
changed in what the port adds and packed again. A copy may be refused or loaded, and what was loaded
plays on for a while; the program has to live. Best with a build that finds what's read or written
outside of what's there (tools/port.py link --harness --sanitize).

What differs from computers.py's own options goes to it: --map, --kind, --boxes, --seed.
"""
from __future__ import annotations

import argparse
import hashlib
import os
import random
import re
import shutil
import subprocess
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RUNS = ROOT / "build" / "lostsouls"
ADDED = b"ESW1"                 # where what the port adds begins (port/runtime/wholesave.cpp)
SECTORS = 2 * 16 * 16           # that the map's regions are kept by
PLAYED = 40                     # ticks, of each that was loaded


def play(place: str, asked: dict[str, str], rest: list[str], program: str) -> str:
    """What the harness wrote."""
    log = RUNS / f"{place}.log"
    done = subprocess.run([sys.executable, "-I", str(ROOT / "tools/computers.py"), "--place", place, "--log", str(log),
                           "--ticks", "10000000", *(["--program", program] if program else []), *rest],
                          env={**os.environ, **asked}, capture_output=True, text=True, check=False)
    said = log.read_text(errors="replace") if log.exists() else done.stdout + done.stderr
    log.unlink(missing_ok=True)
    return said


def trial(args: argparse.Namespace, rest: list[str]) -> int:
    said = play(args.place, {"MOON_SAVE_TRIAL": f"{args.first}:{args.every}:{args.ticks}:{args.count}",
                             "MOON_SAVE_TRIAL_DIR": str(RUNS)}, rest, args.program)
    end = re.findall(r"trials: (\d+) done, (\d+) differ", said)
    for line in re.findall(r"trial \d+: .*DIFFERS.*", said):
        print(f"save_check: {line}")
    if not end:
        print("save_check: the game didn't get to its end")
        return 1
    print(f"save_check: {end[0][0]} saves gone on with for {args.ticks} ticks, {end[0][1]} not as the game that was saved")
    return int(end[0][1] != "0")


def packed_at(save: bytes) -> tuple[int, bytes, bytes]:
    """Where a save's packed part begins, what's in it, and what follows."""
    # The index packs the header again at zlib's usual level to know where it ends: with another one a save in a
    # hundred couldn't be loaded, as its id takes another size then
    if save[:2] != b"\x78\x9c":
        raise SystemExit("save_check: the save's header isn't packed at the usual level")
    for at in range(400):
        unpacker = zlib.decompressobj()
        try:
            content = unpacker.decompress(save[at:])
        except zlib.error:
            continue
        if unpacker.eof and ADDED in content:
            return at, content, unpacker.unused_data
    raise SystemExit("save_check: the save's packed part isn't found")


def without_regions(content: bytes) -> bytes:
    """What's added, but for the regions that ways are found through: there are none, and the vehicles go through them
    all the same (port/runtime/wholesave.cpp, write_regions: their counts by sector, how many more, 29 bytes each, their
    neighbours, then the vehicles)."""
    def number(at: int) -> int:
        return int.from_bytes(content[at:at + 4], "little")

    def vehicles_at(at: int) -> int:
        """Where the vehicles begin, if the regions do here; or 0."""
        counts = content[at:at + 4 * SECTORS]
        if any(counts[1::4]) or any(counts[2::4]) or any(counts[3::4]) or not any(counts):
            return 0
        regions = sum(counts[::4]) + number(at + 4 * SECTORS)
        at += 4 * SECTORS + 4 + 29 * regions
        for _ in range(regions):
            if at + 4 > len(content) or number(at) > regions:
                return 0
            for i in range(number(at)):
                if number(at + 4 + 6 * i) >= regions:
                    return 0
            at += 4 + 6 * number(at)
        # Those are the last: each has 30 bytes, how many regions it goes through, and which
        after = at + 4
        for _ in range(number(at)):
            if after + 34 > len(content):
                return 0
            after += 34 + 4 * number(after + 30)
        return at if number(at) and after == len(content) else 0

    for at in range(max(0, len(content) - 1000000), len(content) - 4 * SECTORS):
        if after := vehicles_at(at):
            return content[:at] + bytes(4 * SECTORS + 4) + content[after:]
    raise SystemExit("save_check: the regions aren't found in what's added")


def damaged_copies(save: bytes, count: int, chance: random.Random) -> list[tuple[str, bytes]]:
    start, content, notes = packed_at(save)
    added = content.rindex(ADDED)
    print(f"save_check: the save has {len(save)} bytes; unpacked {len(content)}, {len(content) - added} of them what the port adds")
    alone = len(zlib.compress(content[:added]))
    print(f"save_check: without it, it would have about {start + alone + len(notes)}")
    copies = [("as it was", save),
              ("without what's added", save[:start] + zlib.compress(content[:added]) + notes),
              ("cut off where what's added begins", save[:start] + zlib.compress(content[:added + 4]) + notes),
              ("without the regions that its vehicles go through", save[:start] + zlib.compress(without_regions(content)) + notes)]
    while len(copies) < count:
        kind = len(copies) % 4
        changed = bytearray(content)
        if kind == 0:
            to = chance.randrange(added, len(content))
            copies.append((f"what's added cut off after {to - added} bytes", save[:start] + zlib.compress(content[:to]) + notes))
            continue
        if kind == 1:
            stored = bytearray(save)
            stored[chance.randrange(start, len(save) - len(notes))] ^= 1 << chance.randrange(8)
            copies.append(("a bit changed as it's stored", bytes(stored)))
            continue
        # The grids are most of it: the lists after them get their share, too
        first = added if kind == 2 else max(added, len(content) - chance.randrange(16, 60000))
        for _ in range(chance.choice((1, 4, 40))):
            changed[chance.randrange(first, len(content))] = chance.choice((0, 1, 0x7f, 0x80, 0xff, chance.randrange(256)))
        copies.append(("bytes changed in what's added", save[:start] + zlib.compress(bytes(changed)) + notes))
    return copies


def damaged(args: argparse.Namespace, rest: list[str]) -> int:
    play(args.place, {"MOON_SAVE_TRIAL": f"{args.first}:1:1:1", "MOON_SAVE_TRIAL_DIR": str(RUNS)}, rest, args.program)
    found = list((RUNS / f"run-{args.place}").rglob("replay.sav"))
    if not found:
        print("save_check: no save was made")
        return 1
    copies = damaged_copies(found[0].read_bytes(), args.files, random.Random(args.chance))
    directory = RUNS / f"{args.place}.files"
    shutil.rmtree(directory, ignore_errors=True)
    directory.mkdir(parents=True)
    names = [directory / f"{i:04}.sav" for i in range(len(copies))]
    for name, (_, content) in zip(names, copies, strict=True):
        name.write_bytes(content)
    (directory / "list").write_text("".join(f"{name}\n" for name in names))
    said = play(args.place, {"MOON_SAVE_TRIAL": f"{args.first}:1:{PLAYED}:0", "MOON_SAVE_FILES": str(directory / "list")}, rest, args.program)
    results = []
    for number, told in re.findall(r"files: \S*/(\d{4})\.sav\n((?:(?!files: \S*/\d{4}\.sav).*\n)*)", said):
        found = re.search(r"files: (loaded|refused)", told)
        there = re.search(r"files: in place: (\w+)", told)
        what, content = copies[int(number)]
        if not there or there[1] != hashlib.sha1(content).hexdigest():
            print(f"save_check: {number} {what}: the game had another file to load, so nothing is shown")
            return 1
        if found:
            results.append((number, found[1]))
            print(f"save_check: {number} {what}: {found[1]}")
    if "files: all tried" not in said:
        last = re.findall(r"files: \S*/(\d{4})\.sav", said)
        print(f"save_check: the program ended at {last[-1] if last else 'the start'}"
              + (f", {copies[int(last[-1])][0]}: {names[int(last[-1])]}" if last else ""))
        return 1
    if not args.keep:
        shutil.rmtree(directory)
    # The first two are good ones, and what's cut off or gone has to be found out
    wrong = [n for n, r in results
             if int(n) < 2 and r != "loaded"
             or any(what in copies[int(n)][0] for what in ("cut off after", "without the regions")) and r != "refused"]
    print(f"save_check: {len(results)} copies tried, {sum(r == 'refused' for _, r in results)} refused, and the program lives"
          + (f"; wrongly loaded or refused: {', '.join(wrong)}" if wrong else ""))
    return int(bool(wrong) or len(results) != len(copies))


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("what", choices=["trial", "damaged"])
    ap.add_argument("--first", type=int, default=3000)
    ap.add_argument("--every", type=int, default=400)
    ap.add_argument("--ticks", type=int, default=500)
    ap.add_argument("--count", type=int, default=5)
    ap.add_argument("--files", type=int, default=60)
    ap.add_argument("--chance", type=int, default=1, help="the damages': another number, other ones")
    ap.add_argument("--keep", action="store_true")
    ap.add_argument("--program", default="")
    ap.add_argument("--place", default="savecheck")
    args, rest = ap.parse_known_args()
    return trial(args, rest) if args.what == "trial" else damaged(args, rest)


if __name__ == "__main__":
    sys.exit(main())
