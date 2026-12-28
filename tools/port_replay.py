#!/usr/bin/env python3
"""The replay harness's games played by the native build (docs/PORT.md,
"The replay"), against the original's own traces.

  port_replay.py --pictures DIR [--scene NAME,...] [--program PATH]
                 [--size WxH] [--options=TEXT]
                    the frames of tools/frames.py's scenes ("base": the
                    skirmish's own) as pictures, DIR/SCENE/TICK.bmp, each
                    scene's trace beside them; frames.py pictures compares two such directories
  port_replay.py [--game G,...] [--ticks N] [--speed N] [--original DIR]
                 [--program PATH] [--compare] [--shot PNG]
                 [--recording DIR] [--card] [--size WxH] [--options=TEXT]
                    each game (default: those it can play, GAMES) played by
                    the native build, on a hidden display of its own, by the
                    menus and with the orders of tools/replay.py; its trace,
                    build/lostsouls/port/replay/G.trace, must agree tick for tick
                    with the original's, DIR/G.original.trace (default:
                    build/lostsouls/port/original; where they're from:
                    docs/REPLAY.md, "The original's traces"). --compare: only
                    the traces there are. --speed: the
                    pinned clock's step, which seeds the shaking of the view,
                    is by it, so ours plays at the original's trace's, which
                    is in G.original.trace.speed; without that it isn't played. --shot: the screen at the end.
                    --program: another build than port.py's usual (link
                    --sanitize)
                    -j N: so many games at a time, each in a run of its own
                    --fast: for a first answer; what counts before a merge is the run
                    without it. The program goes through the menus by itself
                    (port/harness/start.cpp), by the same pages, but in BY_MOUSE's games;
                    and where nothing but the traces is asked for, nothing is drawn
                    (port/render/nothing.cpp), which needs no graphics card, its clock
                    runs CLOCK times as fast, and a game without input has a frame a second
                    --windows: the build for Windows (port.py link --harness --target
                    windows) in Wine, whose directory is $MOON_WINE (tools/windows.py)
                    --card: drawn all the same. What's drawn is by the graphics
                    card, in a gamescope that no screen shows, always checked by
                    Vulkan's validation layers, and what they say fails the game
                    --options: the picture's, as the program takes them,
                    --options='--anti-aliasing 4'
                    --own-pictures: this directory's PNG files as the player's
                    in place of the game's (docs/PORT.md, "Pictures of the
                    player's own"); --shipped: with the pictures and the models that
                    come with the port; --own-sounds: its WAV files
                    ("Sounds of the
                    player's own"); the traces must be the same as without
                    --recording: a person's game (tools/recording.py) instead,
                    --ticks of it or all, against the trace that was recorded

The program is tools/port.py link --harness: ours, with the harness's
trace and orders in it (port/harness/). Its settings, its players and its saved games are
in build/lostsouls/run-native/ ($E2150_RUN: another name, which its traces get too, G.NAME.trace), new each time. It needs Xvfb, and where
something is drawn gamescope, xdotool, ImageMagick and a graphics card with Vulkan.
"""
from __future__ import annotations

import argparse
import os
import re
import shutil
import signal
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import frames  # noqa: E402
import game as which  # noqa: E402
import heavy  # noqa: E402
import mac  # noqa: E402
import recording  # noqa: E402
import replay  # noqa: E402
import trace  # noqa: E402
import windows  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
PROGRAM = which.BUILD / "port" / (mac.CXX if mac.HERE else "g++") / "moon2510-harness"
FOR_WINDOWS = which.BUILD / "port" / windows.CXX / "moon2510-harness.exe"
OUT = which.BUILD / "port" / "replay"
ORIGINALS = which.BUILD / "port" / "original"
SPEED = 4                       # --speed, when nothing asks for another
GAMES = ["skirmish", "save", "lc", "savelc", "tutorial", "ui", "ui2", "battle", "battle2", "battle3",
         "mission", "goals", "natives", "keys", "ed", "mouse", "weapons", "weather"]
LONG = ["ui", "ui2", "battle", "goals", "mouse", "mission"]      # those that take longest, by the clock
BY_MOUSE = ["goals", "mouse"]     # whose menus are gone through with the mouse and the keys with --fast, too
DRAWN = os.environ.get("MOON_DRAWN", "1000")      # milliseconds between two pictures of a game that isn't played by input
CLOCK = os.environ.get("MOON_CLOCK", "16")         # how many times as fast its clock runs, on top of --speed
RUN = os.environ.get("E2150_RUN", "native")
# A directory with Liberation's fonts, for traces that are compared with ones made where Arial is these:
# what the windows show is in the ticks' hash, and Apple's Arial isn't the same to the pixel
FONTS = os.environ.get("MOON_FONTS", "")
LIKE_ARIAL = {f"LiberationSans-{style}.ttf": f"arial{ending}.ttf" for style, ending in
              (("Regular", ""), ("Bold", "bd"), ("Italic", "i"), ("BoldItalic", "bi"))}


def on_the_card(wide: str, high: str, *, in_wine: bool = False) -> list[str]:
    """What runs a program on the graphics card, with a display that no screen shows.
    (Without SDL_VIDEO_DRIVER the program would find the desktop's Wayland by itself. In
    Wine it's Windows' SDL, which has no X11: there it's Wine that finds the display.)"""
    return ["gamescope", "--backend", "headless", "-W", wide, "-H", high, "-w", wide, "-h", high, "-r", "240",
            "--force-grab-cursor", "--", "env", "-u", "WAYLAND_DISPLAY", *(["-u", "SDL_VIDEO_DRIVER"] if in_wine else ["SDL_VIDEO_DRIVER=x11"])]


def display_of(session: int, program: Path) -> str | None:
    """The display gamescope made: the one the game has, a process of the session we started."""
    for process in Path("/proc").iterdir():
        try:
            if process.name.isdigit() and os.getsid(int(process.name)) == session and (
                    os.path.samefile(process / "exe", program)
                    or program.suffix == ".exe" and program.name.encode() in (process / "cmdline").read_bytes()):  # (Wine's own exe)
                words = (process / "environ").read_bytes().split(b"\0")
                return next(v[8:].decode() for v in words if v.startswith(b"DISPLAY="))
        except (OSError, StopIteration):
            continue
    return None


def window_picture(display: str, path: str) -> bool:
    """The picture of the game's window alone, on a display of gamescope's: whether there was one."""
    e = {**os.environ, "DISPLAY": display}
    # (in Wine it's called as its program is)
    found = subprocess.run(["xdotool", "search", "--onlyvisible", "--class", r"^moon2510(|(-harness)?\.exe)$"], env=e,
                           capture_output=True, text=True, check=False).stdout.split()
    return bool(found) and not subprocess.run(["import", "-window", found[0], path], env=e, check=False,
                                              stderr=subprocess.DEVNULL).returncode


class Native:
    """Plays the native build, by the commands replay.py gives."""
    program: subprocess.Popen[bytes] | None = None
    screen: subprocess.Popen[bytes] | None = None
    display = ""
    path = PROGRAM
    in_wine = False                     # --windows
    shot: str | None = None
    recorded: Path | None = None
    own_pictures: Path | None = None    # to be the player's Pictures
    shipped = False                     # with what comes with the port: its pictures and models
    own_sounds: Path | None = None      # to be the player's Sounds
    options: list[str] = []             # the picture's, as the program takes them
    asks_card = False                   # --card
    card = False                        # whether this game is drawn, on the graphics card
    size = "1024x768"
    pictures: tuple[str, str, Path] | None = None     # the ticks, the camera, and where to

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
        # the menus gone through with the mouse are looked at
        self.card = self.is_seen() or not ("--start" in given or self.recorded)
        directory = replay.run_dir()
        # the lines for the game's console, which replay.input_args has put there
        lines = {f.name: f.read_bytes() for f in directory.glob("*.con")} if "--input" in given else {}
        # and the scripts of ours, which replay.put_scripts has
        scripts = {f: (directory / f).read_bytes() for f in replay.scripts_put()}
        shutil.rmtree(directory, ignore_errors=True)
        user = directory / "out"
        user.mkdir(parents=True)
        (directory / "hook.log").touch()        # only made here once there's a line for it
        for name, text in lines.items():
            (user / name).write_bytes(text)
        for name, data in scripts.items():
            (user / name).parent.mkdir(parents=True, exist_ok=True)
            (user / name).write_bytes(data)
        if self.own_pictures:
            shutil.copytree(self.own_pictures, user / "Pictures")
        if self.own_sounds:
            shutil.copytree(self.own_sounds, user / "Sounds")
        if self.in_wine:
            (user / "fonts").symlink_to(windows.fonts())
        elif FONTS:
            (user / "fonts").mkdir()
            for font in Path(FONTS).glob("Liberation*.ttf"):
                shutil.copyfile(font, user / "fonts" / font.name)
                if named := LIKE_ARIAL.get(font.name):          # before the system's own Arial
                    shutil.copyfile(font, user / "fonts" / named)
        if self.card and mac.HERE and "--start" not in given:
            raise replay.ReplayError("on a Mac there's no hidden screen to use the mouse on: --fast, and not goals or mouse")
        in_gamescope = self.card and not mac.HERE           # (a Mac shows the window, for as long as it lasts)
        if not self.card and not self.in_wine and not mac.HERE:
            self.start_screen()
        place = windows.path if self.in_wine else str       # a path as the program has it
        e = {**os.environ, "DISPLAY": self.display, "WAYLAND_DISPLAY": "", "SDL_VIDEO_DRIVER": "x11" if not mac.HERE else "cocoa" if self.card else "dummy", "MOON_USER": place(user),
             "E2150_TRACE": place(given["--trace"]), "E2150_HOOK_LOG": place(directory / "hook.log"),
             "E2150_SPEED": given.get("--speed", "1"), "MOON_GO_ON": "1"}
        # (gamescope's layer adds an extension to the program's device without
        # what that needs, which the validation layers would hold against us)
        e |= {"MOON_VULKAN_CHECK": "1", "DISABLE_GAMESCOPE_WSI": "1"} if in_gamescope else {} if self.card else {"MOON_DRAW_NOTHING": "1"}
        if self.shipped:
            e["MOON_SHIPPED"] = "1"
        if start := given.get("--start"):
            e["MOON_START"] = start
            if not self.card:
                e["MOON_CLOCK"] = CLOCK
                if "--input" not in given:
                    e |= {"MOON_DRAWN": DRAWN, "MOON_BETWEEN": "0"}      # and none between two frames
        if orders := given.get("--orders"):
            shutil.copyfile(orders, user / "orders.bin")
            e["E2150_ORDERS_IN"] = "U:\\orders.bin"
        if given_input := given.get("--input"):
            shutil.copyfile(given_input, user / "input.bin")
            e |= {"E2150_INPUT_IN": "U:\\input.bin", "E2150_INPUT_LOG": "U:\\input.log",
                  "E2150_FRAMES_PIN": given["--pin"],
                  # it clicks where the original's minimap and research tree have their places, and the
                  # windows' places are compared
                  "MOON_ORIGINAL_MINIMAP": "1", "MOON_ORIGINAL_RESEARCH": "1"}
            if not self.pictures:
                # What the windows show is hashed: without what the port adds there, its version in the
                # main menu and the fog that its renderer has, on the options' page
                e["MOON_ORIGINAL_PIXELS"] = "1"
        if self.pictures:
            ticks, camera, to = self.pictures
            to.mkdir(parents=True, exist_ok=True)
            e |= {"MOON_PICTURES": ticks, "MOON_PICTURES_DIR": place(to),
                  "E2150_FRAMES_PIN": given.get("--pin", "clock,pace")}     # (input waits for frames, and pace for ticks)
            if camera:
                e["E2150_CAMERA"] = camera
        if self.recorded:
            shutil.copyfile(self.recorded / "start.sav", user / "replay.sav")
            shutil.copyfile(self.recorded / "events.bin", user / "events.bin")
            e |= {"E2150_PLAY_DIR": "U:", "E2150_TRACE_TICKS": "short"}
        command = ["nice", "-n", "10", *os.environ.get("MOON_UNDER", "").split(), *(["wine"] if self.in_wine else []), str(self.path), "--install", place(which.ORIG),
                   "--size", self.size, "--window", *self.options]
        if self.in_wine:
            e |= windows.environment()
            if self.card:
                e |= windows.own_prefix(directory / "wine")
        if in_gamescope:
            for screen in ("DISPLAY", "WAYLAND_DISPLAY"):       # it has none of ours
                e.pop(screen)
            wide, high = self.size.split("x")
            # (Wine's Vulkan has no layers: they go under it, and not under gamescope's)
            under = [f"{name}={value}" for name, value in windows.CHECKED.items()] if self.in_wine else []
            command = [*on_the_card(wide, high, in_wine=self.in_wine), *under, *command]
        with open(directory / "log.txt", "wb") as log:
            self.program = subprocess.Popen(command, env=e, stdout=log, stderr=log, start_new_session=True)
        if in_gamescope:
            self.display = self.display_made()

    def is_seen(self) -> bool:
        """Whether somebody asks for what's drawn; else the ticks can go as fast as they
        like. A build of its own (--program) may be there to find faults in the drawing."""
        return bool(self.asks_card or self.pictures or self.own_pictures or self.shipped or self.shot or self.options
                    or self.path not in (PROGRAM.resolve(), FOR_WINDOWS.resolve()))

    def start_screen(self) -> None:
        r, w = os.pipe()
        # (its RandR can say 1280x1024 of any screen, and SDL puts the window in the middle of that)
        self.screen = subprocess.Popen(["Xvfb", "-r", "-displayfd", str(w), "-screen", "0",
                                        f"{self.size}x24", "-extension", "RANDR", "-nolisten", "tcp"], pass_fds=(w,),
                                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        os.close(w)
        with os.fdopen(r) as f:
            self.display = f":{f.readline().strip()}"
        if self.display == ":":
            raise replay.ReplayError("Xvfb didn't start")

    def display_made(self) -> str:
        for _ in range(100):
            self.alive()
            if self.program and (display := display_of(self.program.pid, self.path)):
                return display
            time.sleep(0.2)
        raise replay.ReplayError("gamescope made no display")

    def alive(self) -> None:
        if self.program and self.program.poll() is not None:
            log = replay.run_dir() / "log.txt"
            last = log.read_text(errors="replace").strip().splitlines()[-3:]
            raise replay.ReplayError(f"it ended ({self.program.returncode}, {log}): " + " / ".join(last))

    def move(self, dx: str, dy: str) -> None:
        # In one go: the game rounds each. But the program reads how
        # far the pointer has gone, which the screen's edge stops
        # (a count of the mouse's is a 640th of the picture's width, and the
        # menus are as large as the picture is high)
        wide, high = map(int, self.size.split("x"))
        x, y = (round(int(d) * 1024 * high / (768 * wide)) for d in (dx, dy))
        while x or y:
            by_x, by_y = max(-380, min(380, x)), max(-380, min(380, y))
            self.tool("mousemove_relative", "--", str(by_x), str(by_y))
            x, y = x - by_x, y - by_y
            time.sleep(0.03)

    def click(self, *args: str) -> None:
        # (it's no click to the game after 200 ms)
        self.tool("mousedown", "1")
        time.sleep(0.1)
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
        e = {**os.environ, "DISPLAY": self.display}
        if not self.card:
            subprocess.run(["import", "-window", "root", path], env=e, check=True)
            return
        for _ in range(100):            # gamescope keeps each window's picture to itself, and there may be none yet
            self.alive()
            if window_picture(self.display, path):
                return
            time.sleep(0.2)
        raise replay.ReplayError("the game has no window")

    def __getattr__(self, name: str) -> object:
        raise replay.ReplayError(f"the native build's driver hasn't got {name}")

    def stop(self) -> None:
        if self.shot and self.program and self.program.poll() is None:
            self.picture(self.shot)
        for process in (self.program, self.screen):
            if process and process.poll() is None:
                ours = process.pid if process is self.program and not self.in_wine else 0    # the session we gave it: gamescope's too
                os.killpg(ours, signal.SIGTERM) if ours else process.send_signal(signal.SIGTERM)
                try:
                    process.wait(10)
                except subprocess.TimeoutExpired:
                    os.killpg(ours, signal.SIGKILL) if ours else process.kill()
        self.program = self.screen = None


def unwritten() -> None:
    """What the last program went on without."""
    log = replay.run_dir() / "log.txt"
    text = log.read_text(errors="replace") if log.exists() else ""
    for name in sorted({line.split("gone on without ", 1)[1] for line in text.splitlines()
                        if "gone on without " in line}):
        print(f"port_replay: without {name}")


def card_lost(text: list[str]) -> list[str]:
    """What a log says of the graphics card lost while the program ran (port/render/renderer.cpp,
    port/render/vulkan/picture.cpp): it goes on with the card started again, as if nothing had been."""
    return [line for line in text if re.search(
        r"Vulkan: .* failed \(-?\d+\)|the graphics card is started again|The graphics card was lost", line)]


def drawn_wrong(native: Native) -> int:
    """Whether a game that was to be drawn wasn't, the card was lost, or the validation
    layers have something to say of how; and says so."""
    if not native.card:
        return 0
    text = (replay.run_dir() / "log.txt").read_text(errors="replace").splitlines()
    said = [line for line in text if "vulkan check: " in line]
    for line in said[:6]:
        print(f"port_replay: {line}")
    checked = any("Vulkan draws, checked" in line for line in text)
    if not checked:
        print("port_replay: Vulkan didn't draw, or not checked: " + " / ".join(
            line for line in text if "ulkan" in line))
    print(f"port_replay: the validation layers said {len(said)} things")
    lost = card_lost(text)
    for line in lost[:6]:
        print(f"port_replay: the card was lost: {line}")
    return int(bool(said) or not checked or bool(lost))


def play_scenes(native: Native, scenes: list[str], to: Path) -> int:
    """Pictures of tools/frames.py's scenes."""
    bad = 0
    for name in scenes:
        scene = frames.load_scene(None if name == "base" else name)
        ticks = [int(t) for t in scene.ticks.split(",")]
        directory = to / name
        shutil.rmtree(directory, ignore_errors=True)
        native.pictures = scene.ticks, scene.camera, directory
        directory.mkdir(parents=True)
        try:
            replay.play(scene.game, directory / f"{scene.game}.trace",
                        ticks[-1] - frames.FIRST_TICK - scene.waited + 3, scene.orders)
        except replay.ReplayError as e:
            print(f"port_replay: {name}: {e}")
            bad += 1
        made = {int(f.stem) for f in directory.glob("*.bmp")}
        missing = sorted(set(ticks) - made)
        print(f"port_replay: {name}: {len(made)} of {len(ticks)} pictures"
              + (f"; none of {', '.join(map(str, missing))}" if missing else ""))
        bad += bool(missing) + drawn_wrong(native)
    return int(bad > 0)


def shot(native: Native, path: str) -> None:
    """A picture for tools/replay.py to look at, which knows the menus on 1024
    by 768: their part of a picture of another size, made that large."""
    native.alive()
    native.picture(path)
    if native.size != "1024x768":
        subprocess.run(["magick", path, "-resize", "x768", "-crop", "1024x768+0+0", "+repage", path], check=True)


def traced(game: str) -> Path:
    """Its own for each name of a run, so that a game can be played twice at a time."""
    return OUT / (f"{game}.trace" if RUN == "native" else f"{game}.{RUN}.trace")


def speed_file(path: Path) -> Path:
    return path.with_name(path.name + ".speed")


def speed_of(path: Path) -> int | None:
    """The --speed a trace was made at, from the file beside it; None: not written down."""
    try:
        return int(speed_file(path).read_text())
    except (OSError, ValueError):
        return None


def play_noted(name: str, path: Path, ticks: int, speed: int) -> None:
    """A game played into a trace, with the speed beside it."""
    speed_file(path).unlink(missing_ok=True)
    replay.SPEED[0] = speed
    replay.play(name, path, ticks, replay.game_orders(name))
    speed_file(path).write_text(f"{speed}\n")


def original_speed(game: str, original: Path, asked: int | None) -> int | None:
    """The speed to play a game at: the original's trace's. None, and why said: it can't be compared."""
    theirs = original / f"{game}.original.trace"
    if not theirs.exists():
        return asked or SPEED
    speed = speed_of(theirs)
    if speed is None:
        print(f"port_replay: {game}: not played: nothing says at which speed {theirs} was made. "
              f"Write it into {speed_file(theirs).name} beside it if you know it")
    elif asked and asked != speed:
        print(f"port_replay: {game}: not played: the original's trace was made at --speed {speed}, not {asked}")
        return None
    return speed


def all_there_is(game: str, original: Path) -> int:
    """The ticks to play for: all that the original's trace has, and as far as its
    windows were written down, so that how much is compared isn't the clock's to say."""
    log = original / f"{game}.original.input.log"
    if replay.plays_input(game) and log.exists():
        replay.SHOWN_TO[game] = replay.shown(log)[-1].frame
    theirs = original / f"{game}.original.trace"
    count = sum(map(len, trace.games(trace.load(theirs)))) if theirs.exists() else 0
    return max(count, replay.LONGER.get(game, replay.TICKS))


def played(x: list[trace.Tick], y: list[trace.Tick]) -> str:
    """How far two games whose hash alone differs have the same objects, players and random numbers."""
    for n, (a, b) in enumerate(zip(x, y), 1):
        what = [w for w in trace.differ(a, b) if not w.startswith("hash")]
        if what:
            return f"; what's played from tick {n}: {'; '.join(what)}"
    return f"; what's played is the same over {min(len(x), len(y))} ticks: it's what the interface shows"


def compare(game: str, original: Path, ticks: int) -> int:
    ours = traced(game)
    theirs = original / f"{game}.original.trace"
    for path in (ours, theirs):
        if not path.exists():
            print(f"port_replay: {game}: no {path}" + (" (docs/REPLAY.md, \"The original's traces\")" if path is theirs else ""))
            return 1
    speeds = speed_of(theirs), speed_of(ours)
    if None in speeds or speeds[0] != speeds[1]:
        print(f"port_replay: {game}: not compared: the original's trace was made at --speed "
              f"{speeds[0] or 'unknown'}, ours at {speeds[1] or 'unknown'} (the .speed files beside them)")
        return 1
    a, b = trace.games(trace.load(theirs)), trace.games(trace.load(ours))
    if not a or not b or len(a) != len(b):
        print(f"port_replay: {game}: {len(b)} games traced, the original's {len(a)}")
        return 1
    count = 0
    for n, (x, y) in enumerate(zip(a, b), 1):
        what = trace.first_difference(x, y)
        if what:
            print(f"port_replay: {game}: part {n} differs at its tick {what[0]}: {'; '.join(what[1])}"
                  + (played(x, y) if what[1][0].startswith("hash") else ""))
            return 1
        if n < len(a) and len(x) != len(y):
            print(f"port_replay: {game}: part {n} has {len(y)} ticks, the original's {len(x)}")
            return 1
        count += min(len(x), len(y))
    print(f"port_replay: {game}: {count} ticks the original's")
    return 0 if count >= min(ticks, sum(map(len, a))) else 1


def play_recording(native: Native, directory: Path, ticks: int) -> int:
    """A person's game, from its saved game on, with what the player did."""
    recorded = recording.read_trace(directory / "trace.gz")
    if ticks:
        recorded = recorded[:ticks]
    path = traced(directory.name)
    path.unlink(missing_ok=True)
    native.recorded = directory
    began = changed = time.monotonic()
    n = last = 0
    native.start("--trace", str(path), "--speed", str(recording.SPEED))
    try:
        while (n := replay.records(path) if path.exists() else 0) < len(recorded):
            if n != last:
                last, changed = n, time.monotonic()
            if time.monotonic() - changed > recording.STALLED:
                print(f"port_replay: no tick for {recording.STALLED} seconds, after {n}")
                break
            time.sleep(1)
    except replay.ReplayError as e:
        print(f"port_replay: {directory.name}: {e}")
    finally:
        native.stop()
    print(f"port_replay: {n} ticks in {time.monotonic() - began:.0f} seconds")
    for line in (replay.run_dir() / "hook.log").read_text(errors="replace").splitlines():
        if line.startswith("recording: ") and line.split()[1] in ("tick", "an", "can't", "not"):
            print(f"port_replay: {line}")
    unwritten()
    ours = trace.load(path)[:len(recorded)] if n else []
    differs = recording.same(recorded, ours, f"{directory.name}, recorded / native") is not None
    return int(differs) | drawn_wrong(native)


def native_log() -> Path:
    """The interface's log of the native run (E2150_INPUT_LOG)."""
    log = replay.run_dir() / "out" / "input.log"
    # a file keeps this name until the program closes it, and a check ends the program first
    unfinished = log.with_name(log.name + ".unfinished")
    return unfinished if unfinished.exists() else log


def side_by_side(games: list[str], jobs: int) -> int:
    """The games, so many at a time, by this same command; the longest first."""
    words = sys.argv[1:]
    began = time.monotonic()
    running: list[subprocess.Popen[str]] = []

    def one(game: str) -> bool:
        program = subprocess.Popen([sys.executable, "-I", __file__, *words, "--game", game, "--jobs", "1"], text=True,
                                   env={**os.environ, "E2150_RUN": f"{RUN}-{game}"}, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        running.append(program)
        said = program.communicate()[0]
        print(said, end="", flush=True)
        return program.returncode == 0

    first = [g for g in LONG if g in games]
    order = [*first, *(g for g in games if g not in first)]
    with ThreadPoolExecutor(jobs) as pool:
        try:
            good = dict(zip(order, pool.map(one, order)))
        except BaseException:           # ended: each ends its game
            pool.shutdown(wait=False, cancel_futures=True)
            for program in running:
                program.terminate()
            raise
    wrong = [g for g in order if not good[g]]
    print(f"port_replay: {'fast: ' if '--fast' in words else ''}{len(order) - len(wrong)} of {len(order)} games the original's, in {time.monotonic() - began:.0f} s"
          + (f"; NOT {', '.join(wrong)}" if wrong else ""))
    return int(bool(wrong))


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--game", default=",".join(GAMES))
    ap.add_argument("--ticks", type=int, default=0)
    ap.add_argument("--speed", type=int)
    ap.add_argument("-j", "--jobs", type=int, default=1)
    ap.add_argument("--fast", action="store_true")
    ap.add_argument("--windows", action="store_true")
    ap.add_argument("--original", type=Path, default=ORIGINALS)
    ap.add_argument("--program", type=Path)
    ap.add_argument("--compare", action="store_true")
    ap.add_argument("--shot")
    ap.add_argument("--recording", type=Path)
    ap.add_argument("--options", default="", metavar="TEXT",
                    help="the picture's options as the program takes them, --options='--anti-aliasing 4'")
    ap.add_argument("--own-pictures", type=Path, metavar="DIR")
    ap.add_argument("--shipped", action="store_true")
    ap.add_argument("--own-sounds", type=Path, metavar="DIR")
    ap.add_argument("--card", action="store_true")
    ap.add_argument("--size", default="1024x768")
    ap.add_argument("--pictures", type=Path, metavar="DIR")
    ap.add_argument("--scene", default="base")
    args = ap.parse_args()
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(1))       # so that stop() is reached
    games = args.game.split(",")
    if args.windows:
        windows.prepare()
    if args.jobs > 1 and len(games) > 1 and not (args.pictures or args.recording):
        return side_by_side(games, args.jobs)
    native = Native()
    native.shot = args.shot
    native.asks_card, native.size = args.card, args.size
    native.options = args.options.split()
    native.own_pictures = args.own_pictures
    native.shipped = args.shipped
    native.own_sounds = args.own_sounds
    native.in_wine = args.windows
    native.path = (args.program or (FOR_WINDOWS if args.windows else PROGRAM)).resolve()
    if args.fast:
        replay.START_ITSELF[:] = [g for g in replay.GAMES if g not in BY_MOUSE]
    OUT.mkdir(parents=True, exist_ok=True)
    replay._local.name = RUN
    replay.SPEED[0] = args.speed or SPEED
    setattr(replay, "run", lambda *a: shot(native, a[1]) if a[0] == "shot" else native.run(*a))
    records = replay.records

    def counted(path: Path) -> int:
        native.alive()
        return records(path)

    setattr(replay, "records", counted)
    setattr(replay, "input_log", native_log)
    if args.pictures:
        return play_scenes(native, args.scene.split(","), args.pictures.resolve())
    if args.recording:
        heavy.take(f"recording {args.recording.name}", heavy.GAME)
        return play_recording(native, args.recording.resolve(), args.ticks)
    bad = 0
    for name in games:
        ticks = args.ticks or all_there_is(name, args.original)
        speed = original_speed(name, args.original, args.speed)
        if speed is None:
            bad += 1
            continue
        try:
            if not args.compare:
                play_noted(name, traced(name), ticks, speed)
        except replay.ReplayError as e:
            print(f"port_replay: {name}: {e}")
        if not args.compare:
            unwritten()
            bad += drawn_wrong(native)
        log = traced(name).with_suffix(".input.log")
        if not args.compare and native_log().exists():
            shutil.copyfile(native_log(), log)
        bad += compare(name, args.original, ticks)
        if replay.plays_input(name):
            shown = args.original / f"{name}.original.input.log"
            if shown.exists():
                bad += replay.compare_shown(name, log, shown)
            else:
                print(f"port_replay: {name}: what its windows showed isn't compared: no {shown.name}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
