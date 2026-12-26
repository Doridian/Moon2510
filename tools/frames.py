#!/usr/bin/env python3
"""The scenes of the recorded games (docs/REPLAY.md, "Pictures"), and pictures
of them compared. tools/port_replay.py --pictures makes them.

  frames.py pictures A B [--near N]
                    two directories of port_replay.py --pictures: for each
                    scene's picture how many pixels differ, how many by more
                    than 1, 4 and 16 of 255, and by how much on average and at
                    most; whether the game found the same under the pointer; and
                    whether the scene's traces are the same. 1 if a trace or what
                    was found isn't, a picture is missing, or a pixel differs by
                    more than N (default 0)

The pictures are the game's: they stay in build/ or scratch/.
"""
from __future__ import annotations

import argparse
import operator
import struct
import sys
from collections import Counter
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
import replay  # noqa: E402

TICKS = "6200,6600,7000,7400,7900"
FIRST_TICK = 6145                               # the skirmish's first world tick
# over our base (port/harness/play/pins.cpp, E2150_CAMERA)
CAMERA = "24,96,14,0,20"


# --- pictures -------------------------------------------------------------------

def bmp_rows(path: Path) -> tuple[int, int, bytes]:
    """A 24-bit .bmp as port/harness/pictures.cpp writes it: width, height, pixels
    (blue, green, red; the bottom row first; no padding between rows)."""
    d = path.read_bytes()
    start, = struct.unpack_from("<I", d, 10)
    width, height, _, bits = struct.unpack_from("<iiHH", d, 18)
    if d[:2] != b"BM" or bits != 24 or height < 0:
        raise SystemExit(f"frames: {path}: not a 24-bit picture")
    stride = (width * 3 + 3) // 4 * 4
    return width, height, b"".join(d[start + y * stride:start + y * stride + width * 3]
                                   for y in range(height))


def cmd_pictures(args: argparse.Namespace) -> int:
    """What two builds make of the same scenes."""
    a, b = Path(args.a), Path(args.b)
    scenes = sorted({d.name for top in (a, b) for d in top.iterdir() if d.is_dir()})
    bad = False
    print(f"{'scene':10} {'tick':>5} {'differ':>8} {'by >1':>8} {'by >4':>8} {'by >16':>8} {'average':>8} {'most':>5}")
    for scene in scenes:
        files = sorted({f.name for top in (a, b) for f in (top / scene).glob("*.bmp")}, key=lambda n: int(Path(n).stem))
        for name in files:
            pictures = [top / scene / name for top in (a, b)]
            missing = [p for p in pictures if not p.exists()]
            if missing:
                print(f"{scene:10} {Path(name).stem:>5} there's no {missing[0]}")
                bad = True
                continue
            (wa, ha, pa), (wb, hb, pb) = map(bmp_rows, pictures)
            if (wa, ha) != (wb, hb):
                print(f"{scene:10} {Path(name).stem:>5} {wa}x{ha} / {wb}x{hb}")
                bad = True
                continue
            by = list(map(abs, map(operator.sub, pa, pb)))
            pixels = Counter(map(max, by[::3], by[1::3], by[2::3]))
            worst, count = max(pixels), wa * ha
            shares = [100 * sum(n for d, n in pixels.items() if d > more) / count for more in (0, 1, 4, 16)]
            print(f"{scene:10} {Path(name).stem:>5} " + " ".join(f"{s:7.3f}%" for s in shares)
                  + f" {sum(by) / len(by):8.4f} {worst:5}")
            bad |= worst > args.near
        pointed = [p.read_text().splitlines() if (p := top / scene / "pointed.txt").exists() else [] for top in (a, b)]
        if any(pointed):
            same = pointed[0] == pointed[1]
            print(f"{scene:10} under the pointer {'the same' if same else 'NOT the same'}: "
                  f"something in {sum(not line.endswith('nothing') for line in pointed[1])} of {len(pointed[1])}")
            bad |= not same
        for file in sorted({f.name for top in (a, b) for f in (top / scene).glob("*.trace")}):
            traces = [top / scene / file for top in (a, b)]
            # (the games are ended from outside, one some ticks later than the other)
            found = sorted((t.read_bytes() for t in traces if t.exists()), key=len)
            same = len(found) == 2 and found[1].startswith(found[0])
            print(f"{scene:10} trace {'the same' if same else 'NOT the same: trace.py diff'}, "
                  + " and ".join(f"{len(d) / 1e6:.1f}" for d in found) + " MB")
            bad |= not same
    return int(bad)


# --- the scenes ------------------------------------------------------------------

SCENES = replay.ORDERS / "scenes"


class Scene(NamedTuple):
    game: str                   # tools/replay.py's
    ticks: str
    camera: str
    orders: list[replay.Order]
    waited: int = 0             # the ticks its orders skip (port/harness/play/scene.h, WAITED)


WAITED = 0xFFF3


def load_scene(name: str | None) -> Scene:
    """What to play and record: the scene's file, or the base of the skirmish."""
    if not name:
        return Scene("skirmish", TICKS, CAMERA, replay.game_orders("skirmish"))
    path = SCENES / f"{name}.tsv"
    if not path.exists():
        raise SystemExit(f"frames: no scene {name}: " + ", ".join(p.stem for p in sorted(SCENES.glob("*.tsv"))))
    said = dict(line[1:].split(":", 1) for line in path.read_text().splitlines()
                if line.startswith(("# game:", "# ticks:")))
    said = {k.strip(): v.strip() for k, v in said.items()}
    game = said.get("game", "skirmish")
    orders = sorted(replay.game_orders(game) + replay.read_tsv(path), key=lambda o: o.tick)
    waited = sum(int.from_bytes(o.params[:4], "little") for o in orders if o.type == WAITED)
    return Scene(game, said["ticks"], "", orders, waited)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("pictures")
    s.add_argument("a")
    s.add_argument("b")
    s.add_argument("--near", type=int, default=0, metavar="N")
    args = ap.parse_args()
    return cmd_pictures(args)


if __name__ == "__main__":
    sys.exit(main())
