#!/usr/bin/env python3
"""The rendering baseline (docs/HOOK.md, "Frames"): the OpenGL calls of
chosen frames of the replay's skirmish, and a picture of each.

  frames.py capture DIR [--ticks N,...] [--pin PINS] [--camera X,Y,Z,A,B]
                        [--speed N] [--ours [--hooks-off NAMES]]
                        [--scene NAME] [--sse]
                    play the skirmish with its orders (tools/replay.py)
                    through the OpenGL renderer, and record the frame after
                    each of these world ticks into DIR: TICK.gl, TICK.bmp;
                    the game's trace beside them, GAME.trace. The
                    functions are the original's, but the fixes; --ours:
                    ours, with NAMES left the original's, and how often each was
                    called in GAME.calls.tsv. --pin: clock, pace (default both; "none");
                    --camera: the point it looks from, in tiles and height, and
                    two angles in 128ths of pi (default CAMERA; "" the game's).
                    --sse: Lost Souls' SSE functions light the meshes, not
                    the plain ones, whatever processor it is: the game takes
                    them on Intel's only (docs/RENDERER.md).
                    --scene: another game, or more orders, than the base's:
                    config/replay/scenes/NAME.tsv (config/lostsouls/...), orders as the replay's
                    (docs/HOOK.md, "Orders"), given with the game's own, after
                    lines saying which game it is and its ticks ("# game: lc",
                    "# ticks: 6200,6300")
  frames.py check [capture's options]
                    two captures side by side, into build/frames/a and b,
                    both of the original; --ours: b is of our functions
                    (Lost Souls': build/lostsouls/frames; each
                    a run.py instance of its own), and their diff
  frames.py show FILE [-v]
                    a frame's header and its calls counted; -v: each record
  frames.py diff A B [-n N]
                    two frames (.gl), or every frame in two directories:
                    what differs in their state, their calls and batches in
                    order, and their pictures. 1 if any does
  frames.py pictures A B [--near N]
                    two directories of port_replay.py --pictures: for each
                    scene's picture how many pixels differ, how many by more
                    than 1, 4 and 16 of 255, and by how much on average and at
                    most; and whether the scene's traces are the same. 1 if a
                    trace isn't, a picture is missing, or a pixel differs by
                    more than N (default 0)

A .gl file holds the state as the frame started, then its calls in order,
with their arguments; a glBegin to its glEnd is one record, a batch, with
hashes of its vertices and of its texture's images (hook/frames.h). Textures
are named by those hashes, so two runs that number them differently agree.
Nothing of a texture is in the file; the picture is the game's, though, so
these files stay in build/ or scratch/.
"""
from __future__ import annotations

import argparse
import operator
import os
import struct
import subprocess
import sys
from collections import Counter
from collections.abc import Callable
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
import game as which  # noqa: E402
import names  # noqa: E402
import replay  # noqa: E402
import trace  # noqa: E402

MAGIC = b"E2GL"
VERSION = 1
HEADER = struct.Struct("<4sIIIIIIIQ5fiII")      # hook/frames.h: FrameHeader
BATCH = struct.Struct("<IIIIII3f3f")            # BatchRecord
RECORD = struct.Struct("<HH")
STATE_RECORD, BATCH_RECORD = 0xFFFE, 0xFFFF
PINS = {1: "clock", 2: "pace", 4: "sse"}
FIRST_TICK = 6145                               # the skirmish's first world tick
TICKS = "6200,6600,7000,7400,7900"
# over our base (hook/frames.cpp, E2150_CAMERA)
CAMERA = "24,96,14,0,20" if replay.LOSTSOULS else "22,24,14,0,20"

ENUMS = {
    0x0B00: "CURRENT_COLOR", 0x0B44: "CULL_FACE", 0x0B50: "LIGHTING", 0x0B54: "SHADE_MODEL",
    0x0B57: "COLOR_MATERIAL", 0x0B60: "FOG", 0x0B62: "FOG_DENSITY", 0x0B63: "FOG_START",
    0x0B64: "FOG_END", 0x0B65: "FOG_MODE", 0x0B66: "FOG_COLOR", 0x0B71: "DEPTH_TEST",
    0x0B72: "DEPTH_WRITEMASK", 0x0B73: "DEPTH_CLEAR_VALUE", 0x0B74: "DEPTH_FUNC",
    0x0B90: "STENCIL_TEST", 0x0BA0: "MATRIX_MODE", 0x0BA2: "VIEWPORT",
    0x0BA6: "MODELVIEW_MATRIX", 0x0BA7: "PROJECTION_MATRIX", 0x0BC0: "ALPHA_TEST",
    0x0BD0: "DITHER", 0x0BE0: "BLEND_DST", 0x0BE1: "BLEND_SRC", 0x0BE2: "BLEND",
    0x0C11: "SCISSOR_TEST", 0x0DE1: "TEXTURE_2D", 0x2200: "TEXTURE_ENV_MODE",
    0x2300: "TEXTURE_ENV", 0x2800: "TEXTURE_MAG_FILTER", 0x2801: "TEXTURE_MIN_FILTER",
    0x2802: "TEXTURE_WRAP_S", 0x2803: "TEXTURE_WRAP_T",
}
MODES = ("POINTS", "LINES", "LINE_LOOP", "LINE_STRIP", "TRIANGLES", "TRIANGLE_STRIP",
         "TRIANGLE_FAN", "QUADS", "QUAD_STRIP", "POLYGON")
# The calls whose arguments aren't all enums, integers or hashes
FLOATS = {"glClearColor": 0, "glColor3f": 0, "glColor4f": 0, "glTexCoord2f": 0, "glVertex3f": 0,
          "glTexEnvf": 2, "glTexParameterf": 2}     # from this argument on
DOUBLES = {"glOrtho", "glClearDepth"}


class Batch(NamedTuple):
    """glBegin to glEnd (hook/frames.h, BatchRecord)."""
    mode: int
    vertices: int
    texture: int        # the bound texture's images' hash, 0 for none known
    positions: int      # hashes over its vertices'
    colors: int
    texcoords: int
    low: tuple[float, float, float]     # the corners of the box around them, in pixels
    high: tuple[float, float, float]    # (z the depth)

    def __str__(self) -> str:
        mode = MODES[self.mode] if self.mode < len(MODES) else f"{self.mode:#x}"
        return (f"{mode} {self.vertices} vertices {self.positions:08x} colours {self.colors:08x}"
                f" texcoords {self.texcoords:08x} texture {self.texture:08x} in"
                f" {self.low[0]:.1f},{self.low[1]:.1f}-{self.high[0]:.1f},{self.high[1]:.1f}")


class Call(NamedTuple):
    name: str
    words: tuple[int, ...]      # its arguments' DWORDs, a pointer's the hash of what's there

    def __str__(self) -> str:
        if self.name in DOUBLES:
            d = struct.pack(f"<{len(self.words)}I", *self.words)
            args = [f"{v:g}" for v in struct.unpack(f"<{len(self.words) // 2}d", d)]
        else:
            first = FLOATS.get(self.name, len(self.words))
            args = [f"{as_float(w):g}" if i >= first else ENUMS.get(w, f"{w:#x}")
                    for i, w in enumerate(self.words)]
        return f"{self.name}({', '.join(args)})"


Record = Batch | Call


class Frame(NamedTuple):
    path: Path
    tick: int           # the world tick it shows
    frame: int          # frames since the first world tick
    ticks: int          # ticks since it
    width: int
    height: int
    pins: int
    clock: int          # the game's clock as it started
    camera: tuple[float, ...]
    level: int
    state: dict[str, str]
    records: list[Record]


def as_float(word: int) -> float:
    return struct.unpack("<f", struct.pack("<I", word))[0]


def state_value(kind: int, words: tuple[int, ...]) -> str:
    return " ".join(f"{as_float(w):g}" if kind == 2 else f"{w:#x}" for w in words)


def load(path: Path) -> Frame:
    d = path.read_bytes()
    if len(d) < HEADER.size or d[:4] != MAGIC:
        raise SystemExit(f"frames: {path}: not a frame")
    h = HEADER.unpack_from(d)
    if h[1] != VERSION:
        raise SystemExit(f"frames: {path}: version {h[1]}, not {VERSION}")
    at = HEADER.size + h[16]
    names = [n.decode("ascii") for n in d[HEADER.size:at].split(b"\0")[:h[15]]]
    state: dict[str, str] = {}
    records: list[Record] = []
    while at < len(d):
        what, count = RECORD.unpack_from(d, at)
        at += RECORD.size
        words: tuple[int, ...] = struct.unpack_from(f"<{count}I", d, at)
        if what == STATE_RECORD:
            state[ENUMS.get(words[1], f"{words[1]:#x}")] = state_value(words[0], words[2:])
        elif what == BATCH_RECORD:
            b = BATCH.unpack_from(d, at)
            records.append(Batch(*b[:6], b[6:9], b[9:12]))
        else:
            records.append(Call(names[what], words))
        at += 4 * count
    return Frame(path, *h[2:9], camera=h[9:14], level=h[14], state=state, records=records)


def comparable(r: Record) -> Record:
    """A record without what only names a thing in its own run: a texture's
    number (what's in it is in the batches that use it)."""
    if isinstance(r, Call) and r.name in ("glBindTexture", "glDeleteTextures"):
        return Call(r.name, (r.words[0], int(r.words[1] != 0)))
    return r


# --- pictures -------------------------------------------------------------------

def bmp_rows(path: Path) -> tuple[int, int, bytes]:
    """A 24-bit .bmp as hook/frames.cpp writes it: width, height, pixels
    (blue, green, red; the bottom row first; no padding between rows)."""
    d = path.read_bytes()
    start, = struct.unpack_from("<I", d, 10)
    width, height, _, bits = struct.unpack_from("<iiHH", d, 18)
    if d[:2] != b"BM" or bits != 24 or height < 0:
        raise SystemExit(f"frames: {path}: not a 24-bit picture")
    stride = (width * 3 + 3) // 4 * 4
    return width, height, b"".join(d[start + y * stride:start + y * stride + width * 3]
                                   for y in range(height))


def diff_pictures(a: Path, b: Path) -> list[str]:
    if not a.exists() or not b.exists():
        return [f"picture: {(b if a.exists() else a).name} is missing in one"]
    wa, ha, pa = bmp_rows(a)
    wb, hb, pb = bmp_rows(b)
    if (wa, ha) != (wb, hb):
        return [f"picture: {wa}x{ha} / {wb}x{hb}"]
    if pa == pb:
        return []
    worst = count = total = 0
    x0, y0, x1, y1 = wa, ha, -1, -1
    row = wa * 3
    for y in range(ha):
        ra, rb = pa[y * row:(y + 1) * row], pb[y * row:(y + 1) * row]
        if ra == rb:
            continue
        for x in range(wa):
            pxa, pxb = ra[x * 3:x * 3 + 3], rb[x * 3:x * 3 + 3]
            if pxa != pxb:
                d = max(abs(u - v) for u, v in zip(pxa, pxb))
                worst, total, count = max(worst, d), total + d, count + 1
                top = ha - 1 - y
                x0, y0, x1, y1 = min(x0, x), min(y0, top), max(x1, x), max(y1, top)
    return [f"picture: {count} of {wa * ha} pixels ({100 * count / (wa * ha):.3f}%) differ, by"
            f" {total / count:.1f} of 255 on average and {worst} at most, in {x0},{y0}-{x1},{y1}"]


def cmd_pictures(args: argparse.Namespace) -> int:
    """What two renderers, or two builds, make of the same scenes."""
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
        for file in sorted({f.name for top in (a, b) for f in (top / scene).glob("*.trace")}):
            traces = [top / scene / file for top in (a, b)]
            # (the games are ended from outside, one some ticks later than the other)
            found = sorted((t.read_bytes() for t in traces if t.exists()), key=len)
            same = len(found) == 2 and found[1].startswith(found[0])
            print(f"{scene:10} trace {'the same' if same else 'NOT the same: trace.py diff'}, "
                  + " and ".join(f"{len(d) / 1e6:.1f}" for d in found) + " MB")
            bad |= not same
    return int(bad)


# --- comparing ------------------------------------------------------------------

def diff_frames(a: Frame, b: Frame, limit: int) -> tuple[list[str], list[str]]:
    """What differs between two frames, and what about them is only worth
    knowing (their place in the run)."""
    out: list[str] = []
    notes: list[str] = []
    for f in ("frame", "ticks", "pins", "clock"):
        if getattr(a, f) != getattr(b, f):
            notes.append(f"{f}: {getattr(a, f)} / {getattr(b, f)}")
    for f in ("tick", "width", "height", "camera", "level"):
        if getattr(a, f) != getattr(b, f):
            out.append(f"{f}: {getattr(a, f)} / {getattr(b, f)}")
    out += [f"state {k}: {a.state.get(k)} / {b.state.get(k)}" for k in a.state | b.state
            if a.state.get(k) != b.state.get(k)]
    ra, rb = [comparable(r) for r in a.records], [comparable(r) for r in b.records]
    if ra != rb:
        first = next((i for i, (x, y) in enumerate(zip(ra, rb)) if x != y), min(len(ra), len(rb)))
        ca, cb = Counter(ra), Counter(rb)
        only_a, only_b = ca - cb, cb - ca
        out.append(f"records: {len(ra)} / {len(rb)}, the first difference at {first};"
                   f" in one only, wherever: {only_a.total()} / {only_b.total()}"
                   + ("" if only_a or only_b else " (another order)"))
        for side, only, records in (("<", only_a, ra), (">", only_b, rb)):
            left = Counter(only)
            shown = 0
            for i, r in enumerate(records):
                if left[r] > 0 and shown < limit:
                    left[r] -= 1
                    shown += 1
                    out.append(f"  {side} {i}: {r}")
        out += what_differs(only_a, only_b)
    return out, notes


def what_differs(only_a: Counter[Record], only_b: Counter[Record]) -> list[str]:
    """Of the batches in one frame only, how many have the same vertices in
    the other, and so differ in something else."""
    a = [r for r in only_a.elements() if isinstance(r, Batch)]
    b = [r for r in only_b.elements() if isinstance(r, Batch)]
    out: list[str] = []
    keys: tuple[tuple[str, Callable[[Batch], tuple[int, int]]], ...] = (
        ("vertices", lambda r: (r.vertices, r.positions)),
        ("colours", lambda r: (r.vertices, r.colors)),
        ("texture and texture coordinates", lambda r: (r.texture, r.texcoords)))
    for what, key in keys:
        same = (Counter(key(r) for r in a) & Counter(key(r) for r in b)).total()
        if a and b:
            out.append(f"  of those batches ({len(a)} / {len(b)}), {same} have a batch with the"
                       f" same {what} in the other")
    return out


def frames_in(path: Path) -> dict[int, Path]:
    return {int(p.stem): p for p in path.glob("*.gl") if p.stem.isdigit()}


def cmd_diff(args: argparse.Namespace) -> int:
    a, b = Path(args.a), Path(args.b)
    if a.is_dir() != b.is_dir():
        raise SystemExit("frames: two frames, or two directories")
    if a.is_dir():
        fa, fb = frames_in(a), frames_in(b)
        missing = sorted(set(fa) ^ set(fb))
        if missing or not fa:
            print(f"frames: in one only: {', '.join(map(str, missing)) or 'none in either'}")
        pairs = [(fa[t], fb[t]) for t in sorted(set(fa) & set(fb))]
        bad = bool(missing) or not fa
    else:
        pairs, bad = [(a, b)], False
    for pa, pb in pairs:
        x, y = load(pa), load(pb)
        what, notes = diff_frames(x, y, args.n)
        what += diff_pictures(pa.with_suffix(".bmp"), pb.with_suffix(".bmp"))
        bad = bad or bool(what)
        print(f"frames: tick {x.tick}: " + ("differ" if what else
              f"the same {len(x.records)} records and picture"))
        for line in what:
            print(f"  {line}")
        if notes:
            print(f"  (its place in the run: {'; '.join(notes)})")
    return int(bad)


def cmd_show(args: argparse.Namespace) -> int:
    f = load(Path(args.file))
    pins = ",".join(n for bit, n in PINS.items() if f.pins & bit) or "none"
    batches = [r for r in f.records if isinstance(r, Batch)]
    print(f"{f.path}: world tick {f.tick}, frame {f.frame} of {f.ticks} ticks, {f.width}x{f.height},"
          f" pinned: {pins}\ncamera {' '.join(f'{v:g}' for v in f.camera)} in level {f.level}\n"
          f"{len(f.records)} records; {len(batches)} batches, {sum(b.vertices for b in batches)}"
          f" vertices, {len({b.texture for b in batches})} textures")
    for k, v in f.state.items():
        print(f"  {k} {v}")
    calls = Counter(r.name for r in f.records if isinstance(r, Call))
    print("  " + ", ".join(f"{n} {c}" for n, c in calls.most_common()))
    if args.v:
        for i, r in enumerate(f.records):
            print(f"{i}: {r}")
    return 0


# --- capturing ------------------------------------------------------------------

SCENES = replay.ORDERS / "scenes"


class Scene(NamedTuple):
    game: str                   # tools/replay.py's
    ticks: str
    camera: str
    orders: list[replay.Order]
    waited: int = 0             # the ticks its orders skip (hook/scene.h, WAITED)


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


def cmd_capture(args: argparse.Namespace) -> int:
    out = Path(args.dir).resolve()
    if not any(out.is_relative_to(replay.ROOT / d) or d in out.parts for d in ("build", "scratch")):
        raise SystemExit("frames: the pictures are the game's: a directory in build/ or scratch/")
    scene = load_scene(args.scene)
    ticks = sorted({int(t) for t in (args.ticks or scene.ticks).split(",")})
    camera = scene.camera if args.camera is None else args.camera
    out.mkdir(parents=True, exist_ok=True)
    for p in out.iterdir():
        if p.suffix in (".gl", ".bmp", ".part"):
            p.unlink()
    replay.SPEED[0] = args.speed
    replay.START_ARGS[:] = ["--renderer", "opengl", "--frames", ",".join(map(str, ticks)),
                            "--frames-dir", str(out)]
    if replay.LOSTSOULS and not args.sse:
        replay.START_ARGS.append("--no-sse")
    pins = [p for p in (args.pin, "sse" if args.sse else "none") if p != "none"]
    if pins:
        replay.START_ARGS.extend(["--pin", ",".join(pins)])
    if camera:
        replay.START_ARGS.append(f"--camera={camera}")
    path = out / f"{scene.game}.trace"
    try:
        # two ticks more: the last frame is whole once another tick has run
        replay.play(scene.game, path, ticks[-1] - FIRST_TICK - scene.waited + 3,
                    args.hooks_off if args.ours else replay.originals_list(),
                    scene.orders, calls=out / f"{scene.game}.calls.tsv" if args.ours else None)
    except replay.ReplayError as e:
        print(f"frames: {e}", file=sys.stderr)
        return 1
    first = trace.games(trace.load(path, details=False))[-1][0].world
    missing = [t for t in ticks if t not in frames_in(out)]
    print(f"frames: {out}: {len(ticks) - len(missing)} of {len(ticks)} frames"
          + (f"; none after {', '.join(map(str, missing))} (the game started at {first})"
             if missing else ""))
    return int(bool(missing))


def cmd_check(args: argparse.Namespace) -> int:
    options = ["--pin", args.pin, "--speed", str(args.speed)]
    options += ["--ticks", args.ticks] if args.ticks else []
    options += [f"--camera={args.camera}"] if args.camera is not None else []
    options += ["--scene", args.scene] if args.scene else []
    options += ["--sse"] if args.sse else []
    ours = ["--ours"] if args.ours else []
    ours += ["--hooks-off", args.hooks_off] if args.hooks_off else []
    dirs = [which.THIS.build / "frames" / name for name in ("a", "b")]
    runs = [subprocess.Popen([sys.executable, "-I", __file__, "capture", str(d), *options,
                              *(ours if d.name == "b" else [])],
                             env={**os.environ, "E2150_RUN": f"frames-{d.name}"}) for d in dirs]
    if any([r.wait() for r in runs]):
        return 1
    print("frames: a has the original's functions, b "
          + ("ours" if args.ours else "too: this says nothing of ours (--ours)"))
    return cmd_diff(argparse.Namespace(a=dirs[0], b=dirs[1], n=4))


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    for cmd in ("capture", "check"):
        s = sub.add_parser(cmd)
        if cmd == "capture":
            s.add_argument("dir")
        s.add_argument("--ticks", metavar="N,...")
        s.add_argument("--pin", default="clock,pace", metavar="PINS")
        s.add_argument("--camera", metavar="X,Y,Z,A,B")
        s.add_argument("--scene", metavar="NAME")
        s.add_argument("--speed", type=int, default=4, metavar="N")
        s.add_argument("--sse", action="store_true")
        s.add_argument("--ours", action="store_true")
        s.add_argument("--hooks-off", metavar="NAMES", type=names.old_list)
    s = sub.add_parser("show")
    s.add_argument("file")
    s.add_argument("-v", action="store_true")
    s = sub.add_parser("diff")
    s.add_argument("a")
    s.add_argument("b")
    s.add_argument("-n", type=int, default=4)
    s = sub.add_parser("pictures")
    s.add_argument("a")
    s.add_argument("b")
    s.add_argument("--near", type=int, default=0, metavar="N")
    args = ap.parse_args()
    return {"pictures": cmd_pictures, "capture": cmd_capture, "check": cmd_check, "show": cmd_show, "diff": cmd_diff}[args.cmd](args)


if __name__ == "__main__":
    sys.exit(main())
