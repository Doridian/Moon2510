#!/usr/bin/env python3
"""The replay harness's games played by the native build (docs/PORT.md,
"The replay"), against the original's own traces.

  port_replay.py [--game G,...] [--ticks N] [--speed N] [--original DIR]
                 [--bits 32|64] [--program PATH] [--compare] [--shot PNG] [--frames TICK,... DIR]
                    each game (default: those it can play, GAMES) played by
                    the native build, on a hidden display of its own, by the
                    menus and with the orders of tools/replay.py; its trace,
                    build/<game>/port/replay/G.trace, must agree tick for tick
                    with the original's, DIR/G.original.trace. DIR is where
                    replay.py check leaves them (build/<game>/replay), which
                    needs Wine and the hook DLL. --compare: only the traces
                    there are. --shot: the screen at the end. --bits: which
                    build plays (default: 32); 64's traces are G-64.trace.
                    --program: another build of that width (link --sanitize)
                    --frames: the frames of these ticks into DIR, TICK.bmp,
                    pinned and with the camera as tools/frames.py has them

The program is tools/port.py link --window x11 --harness: ours, with the hook
DLL's trace and orders in it. Its settings, its players and its saved games are
in build/<game>/run-native/, new each time. It needs Xvfb, xdotool and
ImageMagick, and the 32-bit OpenGL of Mesa, which draws without a card.
"""
from __future__ import annotations

import argparse
import os
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import frames  # noqa: E402
import game as which  # noqa: E402
import replay  # noqa: E402
import trace  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
PROGRAMS = {bits: which.THIS.build / "port" / f"g++-{bits}" / "moon2510-x11-harness" for bits in (32, 64)}
OUT = which.THIS.build / "port" / "replay"
GAMES = ["skirmish", "save", "lc", "savelc", "tutorial"]
RUN = "native"


class Native:
    """What run.py does for the original, for the commands replay.py gives."""
    program: subprocess.Popen[bytes] | None = None
    screen: subprocess.Popen[bytes] | None = None
    display = ""
    path = PROGRAMS[32]
    shot: str | None = None
    frames: tuple[str, str] | None = None

    def run(self, *args: str) -> str:
        words = [a for a in args[1:] if a != "--"]
        getattr(self, args[0])(*words)
        return ""

    def tool(self, *args: str) -> None:
        subprocess.run(["xdotool", *args], env={**os.environ, "DISPLAY": self.display},
                       check=True, stdout=subprocess.DEVNULL)

    def start(self, *args: str) -> None:
        self.stop()
        given = dict(zip(args, args[1:]))
        directory = replay.run_dir()
        shutil.rmtree(directory, ignore_errors=True)
        user = directory / "out"
        user.mkdir(parents=True)
        r, w = os.pipe()
        self.screen = subprocess.Popen(["Xvfb", "-r", "-displayfd", str(w), "-screen", "0",
                                        "1024x768x24", "-nolisten", "tcp"], pass_fds=(w,),
                                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        os.close(w)
        with os.fdopen(r) as f:
            self.display = f":{f.readline().strip()}"
        if self.display == ":":
            raise replay.ReplayError("Xvfb didn't start")
        e = {**os.environ, "DISPLAY": self.display, "WAYLAND_DISPLAY": "", "MOON_USER": str(user),
             "LIBGL_ALWAYS_SOFTWARE": "1", "__GLX_VENDOR_LIBRARY_NAME": "mesa",
             "E2150_TRACE": given["--trace"], "E2150_HOOK_LOG": str(directory / "hook.log"),
             "E2150_SPEED": given.get("--speed", "1"), "MOON_GO_ON": "1"}
        if orders := given.get("--orders"):
            shutil.copyfile(orders, user / "orders.bin")
            e["E2150_ORDERS_IN"] = "U:\\orders.bin"
        if self.frames:
            Path(self.frames[1]).mkdir(parents=True, exist_ok=True)
            e |= {"E2150_FRAMES": self.frames[0], "E2150_FRAMES_DIR": str(Path(self.frames[1]).resolve()),
                  "E2150_CAMERA": frames.CAMERA}
        with open(directory / "log.txt", "wb") as log:
            self.program = subprocess.Popen(["nice", "-n", "10", str(self.path), "--install", str(which.THIS.orig)],
                                            env=e, stdout=log, stderr=log)

    def alive(self) -> None:
        if self.program and self.program.poll() is not None:
            log = replay.run_dir() / "log.txt"
            last = log.read_text(errors="replace").strip().splitlines()[-3:]
            raise replay.ReplayError(f"it ended ({self.program.returncode}, {log}): " + " / ".join(last))

    def move(self, dx: str, dy: str) -> None:
        # the program reads how far the pointer has gone, and a step of the
        # whole screen's width can't be told from the screen's edge
        x, y = int(dx), int(dy)
        steps = max(1, min(12, max(abs(x), abs(y)) // 100 + 1))
        for i in range(steps):
            at = [(v * (i + 1) // steps) - (v * i // steps) for v in (max(-1500, min(1500, x)), max(-1500, min(1500, y)))]
            self.tool("mousemove_relative", "--", str(at[0]), str(at[1]))
            time.sleep(0.03)

    def click(self, *args: str) -> None:
        self.tool("mousedown", "1")
        time.sleep(0.2)
        self.tool("mouseup", "1")

    def key(self, *keys: str) -> None:
        self.alive()
        for k in keys:
            self.tool("keydown", k)
            time.sleep(0.08)
            self.tool("keyup", k)
            time.sleep(0.05)

    def type(self, text: str) -> None:
        self.tool("type", "--delay", "120", text)

    def picture(self, path: str) -> None:
        subprocess.run(["import", "-window", "root", path], env={**os.environ, "DISPLAY": self.display},
                       check=True)

    def __getattr__(self, name: str) -> object:
        raise replay.ReplayError(f"the native build's driver hasn't got {name}")

    def stop(self) -> None:
        if self.shot and self.program and self.program.poll() is None:
            self.picture(self.shot)
        for process in (self.program, self.screen):
            if process and process.poll() is None:
                process.send_signal(signal.SIGTERM)
                try:
                    process.wait(10)
                except subprocess.TimeoutExpired:
                    process.kill()
        self.program = self.screen = None


def unwritten() -> None:
    """What the last program went on without."""
    log = replay.run_dir() / "log.txt"
    text = log.read_text(errors="replace") if log.exists() else ""
    for name in sorted({line.split("gone on without ", 1)[1] for line in text.splitlines()
                        if "gone on without " in line}):
        print(f"port_replay: without {name}")


def shot(native: Native, path: str) -> None:
    native.alive()
    native.picture(path)


def traced(game: str, bits: int) -> Path:
    return OUT / (f"{game}.trace" if bits == 32 else f"{game}-{bits}.trace")


def compare(game: str, original: Path, ticks: int, bits: int) -> int:
    ours = traced(game, bits)
    theirs = original / f"{game}.original.trace"
    for path in (ours, theirs):
        if not path.exists():
            print(f"port_replay: {game}: no {path}")
            return 1
    a, b = trace.games(trace.load(theirs)), trace.games(trace.load(ours))
    if not a or not b or len(a) != len(b):
        print(f"port_replay: {game}: {len(b)} games traced, the original's {len(a)}")
        return 1
    count = 0
    for n, (x, y) in enumerate(zip(a, b), 1):
        what = trace.first_difference(x, y)
        if what:
            print(f"port_replay: {game}: part {n} differs at its tick {what[0]}: {'; '.join(what[1])}")
            return 1
        if n < len(a) and len(x) != len(y):
            print(f"port_replay: {game}: part {n} has {len(y)} ticks, the original's {len(x)}")
            return 1
        count += min(len(x), len(y))
    print(f"port_replay: {game}: {count} ticks the original's")
    return 0 if count >= min(ticks, sum(map(len, a))) else 1


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--game", default=",".join(GAMES))
    ap.add_argument("--ticks", type=int, default=0)
    ap.add_argument("--speed", type=int, default=4)
    ap.add_argument("--original", type=Path, default=replay.OUT)
    ap.add_argument("--bits", type=int, choices=tuple(PROGRAMS), default=32)
    ap.add_argument("--program", type=Path)
    ap.add_argument("--compare", action="store_true")
    ap.add_argument("--shot")
    ap.add_argument("--frames", nargs=2, metavar=("TICKS", "DIR"))
    args = ap.parse_args()
    native = Native()
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(1))       # so that stop() is reached
    native.shot = args.shot
    native.path = args.program or PROGRAMS[args.bits]
    native.frames = tuple(args.frames) if args.frames else None
    OUT.mkdir(parents=True, exist_ok=True)
    replay._local.name = RUN if args.bits == 32 else f"{RUN}{args.bits}"
    replay.SPEED[0] = args.speed
    # A count is 1.6 pixels here to the last one; under Wine the cursor comes
    # some 20 further, on the button, which this would miss
    if which.NAME == "lostsouls":
        setattr(replay, "STARTING", (384, 222))
    setattr(replay, "run", lambda *a: shot(native, a[1]) if a[0] == "shot" else native.run(*a))
    records = replay.records

    def counted(path: Path) -> int:
        native.alive()
        return records(path)

    setattr(replay, "records", counted)
    setattr(replay, "check_hook_log", lambda hooks_off: None)
    bad = 0
    for name in args.game.split(","):
        ticks = args.ticks or replay.LONGER.get(name, replay.TICKS)
        try:
            if not args.compare:
                replay.play(name, traced(name, args.bits), ticks, None, replay.game_orders(name))
        except replay.ReplayError as e:
            print(f"port_replay: {name}: {e}")
        if not args.compare:
            unwritten()
        bad += compare(name, args.original, ticks, args.bits)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
