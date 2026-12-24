#!/usr/bin/env python3
"""The original game, run under Wine on a hidden X display (docs/RUNNING.md).

$MOON_GAME chooses which (tools/game.py): the first game without it.

  run.py setup                  the Wine prefix, build/run/ and the registry
  run.py start [--visible] [--fullscreen | --window] [--music] [--debug CHANNELS] [--timeout S]
               [--hook] [--hooks-off NAMES] [--wide] [--trace FILE]
               [--orders FILE | --record FILE] [--calls FILE] [--speed N]
               [--input FILE [--live]] [--size WxH]
               [--record-dir DIR | --play-dir DIR] [--trace-ticks TICKS]
               [--renderer direct3d|opengl] [--no-sse] [--true-colour]
               [--frames TICKS --frames-dir DIR [--pin PINS] [--camera X,Y,Z,A,B]]
                                setup, then the game in a Wine desktop on a fresh
                                Xvfb display (--visible: on $DISPLAY instead);
                                returns once its window is up. --hook: through
                                the hook DLL (tools/hook.py build, docs/HOOK.md),
                                with NAMES (comma-separated, or *) left original;
                                --wide: with it, the interface fitted to a screen
                                wider than 4:3 (the original crashes on 16:9);
                                --trace: the probes on, their trace to FILE
                                (tools/trace.py reads it); with it, --orders
                                gives the orders FILE holds by tick, --record
                                writes the interface's there (docs/HOOK.md);
                                --input: with --trace, the mouse and the
                                keyboard FILE has by frame (tools/inputs.py),
                                and FILE's .log says what the interface shows;
                                --live: at FILE's end, more is waited for;
                                --size: the screen's (default 1024x768);
                                --fullscreen: in gamescope, scaled to fill the
                                main monitor (with --visible, for a person);
                                --window: in gamescope, in a window; without
                                --visible, unseen but drawn by the graphics card,
                                and the other commands work as on Xvfb;
                                --record-dir, --play-dir: with --trace, a
                                person's game recorded or played again
                                (tools/recording.py does it all);
                                --trace-ticks: "short" for a few numbers a
                                tick, or FIRST-LAST for those world ticks only;
                                --calls: each of ours's calls counted, to FILE
                                (written every 20 traced ticks); --speed: the
                                game's time N times as fast (docs/HOOK.md);
                                --renderer: the game's, in the registry (default
                                direct3d; docs/RUNNING.md); --no-sse: Lost
                                Souls' lights the meshes without its SSE
                                functions; --true-colour: Direct3D's textures
                                of 32 bits, not 16; --frames: with
                                opengl and --trace, the GL calls and a picture
                                of the frame after each of these world ticks
                                (comma-separated), into DIR (tools/frames.py)
  run.py shot [FILE]            a screenshot (default build/run/shot.png, or the
                                instance's run directory)
  run.py key KEY...             keys, by X keysym names (Return, Escape, s, ...)
  run.py type TEXT              text, typed
  run.py move DX DY             the mouse, relatively (the game reads DirectInput's
                                deltas, so absolute positions don't map 1:1)
  run.py click [BUTTON] [--hold S]
                                a mouse click (default 1); in a game, hold it
                                (0.25 s): DirectInput misses a quick one
  run.py running                "yes" or "no": whether the game has been left
  run.py stop                   the game, the prefix's Wine processes and our Xvfb

The prefix is $E2150_WINEPREFIX, or ~/.local/share/moon2510/wine-game. It
holds nothing but this game, so stop's `wineserver -k` touches nothing else.
build/run/ links the player's files from orig/; the game writes its own
files (players, saves) to build/run/out/. Lost Souls has its own of each:
that prefix's path with -lostsouls after it, and build/lostsouls/run/.
Without --visible the game is silent: the prefix has no sound driver, or the
one $E2150_AUDIO names (pulse, for a sound server of a test's own in
$PULSE_SERVER).

Several games run side by side as instances: with $E2150_RUN=NAME, every
command works on its own run directory, build/run-NAME/, and its own prefix,
the default one's path with -NAME after it (made the first time, about a
minute). In a git worktree the worktree's name comes before NAME, so that
two checkouts' runs of one name don't meet; its prefixes (400 MB each) stay
when it's deleted. One prefix serves one game at a time, so each instance
has one. The registry values are those the game's code reads
(docs/RUNNING.md has each with its reader).
"""
from __future__ import annotations

import argparse
import json
import os
import re
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path
from typing import NamedTuple, TypedDict

sys.path.insert(0, str(Path(__file__).resolve().parent))
import game  # noqa: E402
import names  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
INSTANCE = os.environ.get("E2150_RUN", "")
if INSTANCE and not INSTANCE.replace("-", "").replace("_", "").isalnum():
    raise SystemExit(f"run: E2150_RUN={INSTANCE!r}: letters, digits, - and _ only")
SUFFIX = f"-{INSTANCE}" if INSTANCE else ""
# A git worktree's runs have prefixes of their own: its build/ is its own already
WORKTREE = f"-{ROOT.name}" if (ROOT / ".git").is_file() else ""
RUN = game.THIS.build / f"run{SUFFIX}"
STATE = RUN / "state.json"
PREFIX = Path(str(Path(os.environ.get("E2150_WINEPREFIX")
                       or Path.home() / ".local" / "share" / "moon2510" / "wine-game"))
              + ("" if game.NAME == "e2150" else f"-{game.NAME}") + WORKTREE + SUFFIX)
WIDTH, HEIGHT = 1024, 768
DESKTOP = "E2150 - Wine Desktop"  # the title Wine gives /desktop=E2150's window


class Install(NamedTuple):
    """What a game needs to run, and its window."""
    files: tuple[str, ...]      # what of orig it's run on
    title: str                  # its main window's (CreateMainWindow, 0x40a790)
    key: str                    # its key under Software (string resource 0x1f00)


INSTALLS = {
    "e2150": Install(("Earth2150.exe", "ijl10.dll", "Setup.exe", "WDFiles", "Music", "Video"),
                     "Earth 2150", r"Software\Topware\Earth 2150\BaseGame"),
    "lostsouls": Install(("LostSouls.exe", "IJL10.DLL", "Setup.exe", "WDFiles", "Music", "Video",
                          "Interface", "Language"),
                         "Lost Souls 2.1", r"Software\Reality Pump\LostSouls\BaseGame"),
}
FILES, TITLE, KEY = INSTALLS[game.NAME]


class State(TypedDict, total=False):
    """state.json: a started game's display, our Xvfb's pid (None: --visible),
    and gamescope's (with --fullscreen or --window)."""
    display: str
    xvfb: int | None
    screen: int


def hooks_on(hooks_off: str) -> int:
    """How many functions this list leaves ours, by the table: the DLL counts
    too, and refuses to load if it comes to another number."""
    table = {c[1].lower() for line in (game.CONFIG / "hooks.tsv").read_text().splitlines()
             if not line.startswith("#") and len(c := line.split("\t")) > 2}
    words = {w.lower() for w in hooks_off.replace(",", " ").split()}
    if unknown := sorted(w for w in words if w != "*" and w.removeprefix("!") not in table):
        raise SystemExit(f"run: --hooks-off: not in {game.CONFIG.relative_to(game.ROOT)}/hooks.tsv:"
                         f" {', '.join(unknown[:5])} ({len(unknown)})")
    kept = {w[1:] for w in words if w.startswith("!")}
    return len(kept) if "*" in words else len(table - (words - kept))


def env(display: str | None = None, music: bool = False, debug: str | None = None,
        hooks_off: str | None = None, trace: str | None = None, orders: str | None = None,
        record: str | None = None, calls: str | None = None, speed: int | None = None,
        frames: str | None = None, frames_dir: str | None = None, pin: str | None = None,
        camera: str | None = None,
        inputs: str | None = None, live: bool = False, record_dir: str | None = None,
        play_dir: str | None = None, trace_ticks: str | None = None,
        wide: bool = False) -> dict[str, str]:
    e = dict(os.environ)
    if record_dir:
        e["E2150_RECORD_DIR"] = winpath(Path(record_dir).resolve())
    if play_dir:
        e["E2150_PLAY_DIR"] = winpath(Path(play_dir).resolve())
    if trace_ticks:
        e["E2150_TRACE_TICKS"] = trace_ticks
    if frames and frames_dir:
        e["E2150_FRAMES"] = frames
        e["E2150_FRAMES_DIR"] = winpath(Path(frames_dir).resolve())
    if pin:
        e["E2150_FRAMES_PIN"] = pin
    if camera:
        e["E2150_CAMERA"] = camera
    if inputs:
        e["E2150_INPUT_IN"] = winpath(Path(inputs).resolve())
        e["E2150_INPUT_LOG"] = winpath(Path(inputs).resolve().with_suffix(".log"))
        if live:
            e["E2150_INPUT_LIVE"] = "1"
    e.pop("E2150_WIDE", None)
    if wide:
        e["E2150_WIDE"] = "1"
    if speed:
        e["E2150_SPEED"] = str(speed)
    if calls:
        e["E2150_CALLS"] = winpath(Path(calls).resolve())
    if trace:
        e["E2150_TRACE"] = winpath(Path(trace).resolve())
    if orders:
        e["E2150_ORDERS_IN"] = winpath(Path(orders).resolve())
    if record:
        e["E2150_ORDERS_OUT"] = winpath(Path(record).resolve())
    if hooks_off is not None:
        e["E2150_HOOKS_ON"] = str(hooks_on(hooks_off))
        # a Windows environment variable holds 32,767 characters: longer in a file
        if len(hooks_off) > 32000:
            (RUN / "hooks-off.txt").write_text(hooks_off)
            hooks_off = "@hooks-off.txt"
        e["E2150_HOOKS_OFF"] = hooks_off
    e["WINEPREFIX"] = str(PREFIX)
    e["WINEDEBUG"] = debug or "-all"
    # no Mono/Gecko prompts; without --music, no DirectShow: the music thread
    # retries a graph it can't build and stalls the game (docs/RUNNING.md)
    e["WINEDLLOVERRIDES"] = "mscoree,mshtml=" + ("" if music else ";amstream,quartz=")
    e.pop("WAYLAND_DISPLAY", None)
    if display:
        e["DISPLAY"] = display
    return e


def winpath(path: str | Path) -> str:
    # Wine maps / to Z:
    return "Z:" + str(path).replace("/", "\\")


def need(*tools: str) -> None:
    missing = [t for t in tools if not shutil.which(t)]
    if missing:
        raise SystemExit(f"run: missing {', '.join(missing)} (docs/RUNNING.md)")


# The devices the game enumerates: RendererType (WinMain, 0x409920: 1 is
# OpenGL, 0x5f4bf0; 2 Glide, 0x5e4490; 3 Direct3D) and the name 0x5fff70
# looks for ("OpenGL Hardware": 0x5f3e20, on one monitor)
RENDERERS = {"direct3d": (3, "display Direct3D HAL"), "opengl": (1, "OpenGL Hardware")}


Size = tuple[int, int]


def screen(text: str) -> Size:
    """--size's WxH."""
    width, height = text.split("x")
    return int(width), int(height)


def own_sound() -> str:
    """The sound driver of a game that must not be heard: none, or
    $E2150_AUDIO with a server that isn't the machine's."""
    driver = os.environ.get("E2150_AUDIO", "")
    if driver and (driver != "pulse" or not os.environ.get("PULSE_SERVER")):
        raise SystemExit("run: E2150_AUDIO is for pulse, with a server of its own in PULSE_SERVER")
    return driver


def registry(renderer: str = "direct3d", size: Size = (WIDTH, HEIGHT), kept: bool = False,
             silent: bool = True, sse: bool = True,
             true_colour: bool = False) -> str:
    """REGEDIT4 text for the values the game needs. The 32-bit regedit writes
    HKLM\\Software into Wow6432Node, where the 32-bit game reads it. KEPT: the
    game finds the players and the saved games of earlier runs, as in an install,
    where the output directory is the data's. SSE: the renderer lights the
    meshes with its SSE functions, else with the plain ones. SILENT: Wine without a sound
    driver, so that a run nobody sees isn't heard either."""
    data = winpath(RUN) + "/>"   # "<directory>/<pattern>", ';'-separated (0x6f6940)
    out = winpath(RUN / "out")
    if kept:
        data += ";" + out + "/>"
    renderer_type, device = RENDERERS[renderer]

    def esc(s: str) -> str:
        return s.replace("\\", "\\\\").replace('"', '\\"')

    def dword(v: int) -> str:
        return f"dword:{v:08x}"

    keys: list[tuple[str, dict[str, str]]] = [
        (f"HKEY_LOCAL_MACHINE\\{KEY}", {"version": '"2.8.7.1"'}),
        (f"HKEY_LOCAL_MACHINE\\{KEY}\\FileSystem",
         {"DataPath": f'"{esc(data)}"', "OutputDir": f'"{esc(out)}"'}),
        (f"HKEY_LOCAL_MACHINE\\{KEY}\\Graphics\\Enumeration",
         {"Glide": dword(0), "OpenGL": dword(1), "Direct3D": dword(1),
          "Hardware": dword(1), "Software": dword(0)}),
        (f"HKEY_CURRENT_USER\\{KEY}\\Graphics\\Default",
         {"RendererType": dword(renderer_type), "Renderer": f'"{device}"',
          "Width": dword(size[0]), "Height": dword(size[1]), "BitDepth": dword(32),
          "FullScreen": dword(1)}),
        (f"HKEY_CURRENT_USER\\{KEY}\\Intro", {"ShowOnStart": dword(0)}),
        # the rest as Setup.exe saves them by default; without them a click's
        # sound goes through 0x677800 and fails there
        (f"HKEY_CURRENT_USER\\{KEY}\\Graphics", {"GammaCorrection": dword(1)}),
        (f"HKEY_CURRENT_USER\\{KEY}\\Graphics\\Direct3D", {"UseTrueColorTextures": dword(int(true_colour))}),
        (f"HKEY_CURRENT_USER\\{KEY}\\Graphics\\Textures", {"ManualAdjust": dword(0)}),
        (f"HKEY_CURRENT_USER\\{KEY}\\Interface",
         {"AllFontsAtStart": dword(1), "Charset": dword(1), "TranslateNumKeys": dword(1)}),
        (f"HKEY_CURRENT_USER\\{KEY}\\Processor", {"Katmai": dword(int(sse))}),
        (f"HKEY_CURRENT_USER\\{KEY}\\Sound",
         {"EnumerateEmulatedDrivers": dword(1), "Frequency": dword(22050),
          "HardwareChannels": dword(16), "SoftwareChannels": dword(16),
          "MixerType": dword(0), "SoundType": dword(2)}),
        (r"HKEY_CURRENT_USER\Software\Wine\Drivers", {"Audio": f'"{own_sound()}"' if silent else "-"}),
    ]
    lines = ["REGEDIT4", ""]
    for key, values in keys:
        lines.append(f"[{key}]")
        lines += [f'"{name}"={value}' for name, value in values.items()]
        lines.append("")
    return "\r\n".join(lines) + "\r\n"


def cmd_setup(args: argparse.Namespace | None = None, display: str | None = None,
              renderer: str = "direct3d", size: Size = (WIDTH, HEIGHT),
              kept: bool = False, silent: bool = True, sse: bool = True,
              true_colour: bool = False) -> None:
    """Runs Wine on DISPLAY (none: no display), and waits for it to end: a
    Wine session started on another display keeps that display's size."""
    need("wine", "wineboot", "wineserver")
    if not game.EXE.exists():
        raise SystemExit(f"run: no {game.THIS.orig.name}/ (make import)")
    (RUN / "out").mkdir(parents=True, exist_ok=True)
    for name in FILES:
        link = RUN / name
        if link.is_symlink() or link.exists():
            link.unlink()
        link.symlink_to(game.THIS.orig / name)
    e = env(display)
    if not display:
        e.pop("DISPLAY", None)
    if not (PREFIX / "system.reg").exists():
        PREFIX.parent.mkdir(parents=True, exist_ok=True)
        print(f"run: new Wine prefix {PREFIX}")
        subprocess.run(["wineboot", "-i"], env=e, check=True,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    reg = RUN / "e2150.reg"
    reg.write_text(registry(renderer, size, kept, silent, sse, true_colour), newline="")
    regedit = "C:\\windows\\syswow64\\regedit.exe"
    if not (PREFIX / "drive_c" / "windows" / "syswow64").exists():
        regedit = "regedit"   # a 32-bit prefix
    subprocess.run(["wine", regedit, "/S", winpath(reg)], env=e, check=True,
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    subprocess.run(["wineserver", "-w"], env=e, check=False)


def prefix_busy() -> int | None:
    """The pid of a wineserver already serving our prefix (another checkout's
    run, say): a second game would open its window on that one's display."""
    found = prefix_process(("wineserver",))
    return found[0] if found else None


def load_state() -> State:
    try:
        return json.loads(STATE.read_text())
    except (OSError, ValueError):
        return {}


def xdotool(*args: str, check: bool = True) -> str:
    st = load_state()
    if "display" not in st:
        raise SystemExit("run: not started (run.py start)")
    return subprocess.run(["xdotool", *args], env={**os.environ, "DISPLAY": st["display"]},
                          check=check, capture_output=True, text=True).stdout


def start_xvfb(size: Size) -> tuple[str, int]:
    need("Xvfb")
    r, w = os.pipe()
    # -r: no auto-repeat, which under load types a key twice
    proc = subprocess.Popen(["Xvfb", "-r", "-displayfd", str(w), "-screen", "0",
                             f"{size[0]}x{size[1]}x24", "-nolisten", "tcp"],
                            pass_fds=(w,), stdout=subprocess.DEVNULL,
                            stderr=subprocess.DEVNULL, start_new_session=True)
    os.close(w)
    with os.fdopen(r) as f:
        number = f.readline().strip()
    if not number:
        proc.kill()
        raise SystemExit("run: Xvfb didn't start")
    return f":{number}", proc.pid


def cmd_start(args: argparse.Namespace) -> None:
    need("xdotool")
    if load_state().get("display"):
        raise SystemExit("run: already started (run.py stop)")
    busy = prefix_busy()
    if busy:
        raise SystemExit(f"run: {PREFIX} is in use (wineserver {busy}): stop that run first")
    display: str | None
    xvfb: int | None
    if args.visible:
        display, xvfb = os.environ.get("DISPLAY"), None
        if not display:
            raise SystemExit("run: --visible needs $DISPLAY")
    elif args.window:
        display, xvfb = None, None      # gamescope makes one
    else:
        display, xvfb = start_xvfb(args.size)
    RUN.mkdir(parents=True, exist_ok=True)
    if display:
        STATE.write_text(json.dumps({"display": display, "xvfb": xvfb}))
    cmd_setup(display=display, renderer=args.renderer, size=args.size,
              kept=bool(args.record_dir), silent=not args.visible, sse=not args.no_sse,
              true_colour=args.true_colour)
    program = game.THIS.exe
    if args.trace and not args.hook:
        raise SystemExit("run: --trace needs --hook")
    if (args.orders or args.record) and not args.trace:
        raise SystemExit("run: --orders and --record need --trace")
    if args.orders and args.record:
        raise SystemExit("run: --orders or --record, not both")
    if (args.record_dir or args.play_dir or args.trace_ticks) and not args.trace:
        raise SystemExit("run: --record-dir, --play-dir and --trace-ticks need --trace")
    if args.calls and not args.trace:
        raise SystemExit("run: --calls needs --trace")
    if args.speed and not args.hook:
        raise SystemExit("run: --speed needs --hook")
    if args.wide and not args.hook:
        raise SystemExit("run: --wide needs --hook")
    if args.frames and not (args.trace and args.frames_dir and args.renderer == "opengl"):
        raise SystemExit("run: --frames needs --frames-dir, --trace and --renderer opengl")
    if args.hook:
        if old := game.old_hook():
            raise SystemExit(f"run: {old}")
        for name in ("e2150hook.dll", "e2150load.exe"):
            built = game.THIS.build / "hook" / name
            (RUN / name).unlink(missing_ok=True)
            shutil.copyfile(built, RUN / name)      # its own: a build would pull the DLL from under a game being played
        program = "e2150load.exe"
        (RUN / "hook.log").unlink(missing_ok=True)
    log = open(RUN / "wine.log", "w")
    # a Wine desktop: with no window manager, Wine never makes the game the
    # foreground window by itself, and DirectInput then sees no input
    # stdin: the OpenGL start calls scanf where it means sscanf (0x5f0530)
    command = ["wine", "explorer", f"/desktop={DESKTOP.split()[0]},{args.size[0]}x{args.size[1]}",
               winpath(RUN / program)]
    e = env(display, args.music, args.debug, args.hooks_off, args.trace,
            args.orders, args.record, args.calls, args.speed,
            args.frames, args.frames_dir, args.pin, args.camera,
            args.input, args.live, args.record_dir, args.play_dir,
            args.trace_ticks, args.wide)
    if args.fullscreen or args.window:
        # gamescope: a screen of the game's size, in a window or scaled to the
        # monitor's, that keeps the mouse; it has an X display of its own
        need("gamescope")
        wide, high = monitor() if args.visible and args.fullscreen else args.size
        command = ["gamescope", *([] if args.visible else ["--backend", "headless"]),
                   "-W", str(wide), "-H", str(high), "-w", str(args.size[0]),
                   "-h", str(args.size[1]), *(["-f"] if args.fullscreen else []),
                   "--force-grab-cursor", "--",
                   "env", "-u", "WAYLAND_DISPLAY", *command]
        if args.visible and "WAYLAND_DISPLAY" in os.environ:
            e["WAYLAND_DISPLAY"] = os.environ["WAYLAND_DISPLAY"]
    proc = subprocess.Popen(command, cwd=RUN, env=e, stdin=subprocess.DEVNULL, stdout=log,
                            stderr=subprocess.STDOUT, start_new_session=True)
    deadline = time.time() + args.timeout
    if args.window and not args.visible:
        # the game's display is the one gamescope made, which it has from there
        while not (display := game_display()):
            if proc.poll() is not None or time.time() > deadline:
                raise SystemExit(f"run: the game didn't start ({RUN / 'wine.log'})")
            time.sleep(1)
        STATE.write_text(json.dumps({"display": display, "xvfb": None, "screen": proc.pid}))
    elif args.fullscreen or args.window:    # its windows can't be searched from here: gamescope stands for them
        STATE.write_text(json.dumps({"display": display, "xvfb": xvfb, "screen": proc.pid}))
        time.sleep(8)
        if proc.poll() is not None:
            raise SystemExit(f"run: the game ended at once ({RUN / 'wine.log'})")
        print("run: up")
        return
    while time.time() < deadline:
        if xdotool("search", "--name", f"^{re.escape(TITLE)}$", check=False).strip():
            print(f"run: up on {display}")
            return
        time.sleep(1)
    raise SystemExit(f"run: no window after {args.timeout}s ({RUN / 'wine.log'})")


def prefix_process(names: tuple[str, ...]) -> tuple[int, dict[str, str]] | None:
    """A process of our prefix with one of these names: its pid and environment."""
    for proc in Path("/proc").iterdir():
        if not proc.name.isdigit():
            continue
        try:
            if (proc / "comm").read_text().strip() not in names:
                continue
            pairs = [v.split("=", 1) for v in (proc / "environ").read_bytes()
                     .decode(errors="replace").split("\0") if "=" in v]
        except OSError:
            continue
        environ = {k: v for k, v in pairs}
        if environ.get("WINEPREFIX") == str(PREFIX):
            return int(proc.name), environ
    return None


def game_display() -> str | None:
    """The display the game's process has."""
    found = prefix_process((game.THIS.exe,))
    return found[1].get("DISPLAY") if found else None


def monitor() -> Size:
    """The person's main monitor's size: xrandr's primary, or its first."""
    need("xrandr")
    out = subprocess.run(["xrandr"], capture_output=True, text=True, check=True).stdout
    found = (re.search(r" connected primary (\d+)x(\d+)", out)
             or re.search(r" connected (\d+)x(\d+)", out))
    if not found:
        raise SystemExit("run: xrandr shows no monitor")
    return int(found[1]), int(found[2])


def running() -> bool:
    """Whether the game that was started hasn't been left."""
    st = load_state()
    if "screen" in st:
        try:
            stat = Path(f"/proc/{st['screen']}/stat").read_text()
        except OSError:
            return False
        return stat.rsplit(")", 1)[1].split()[0] != "Z"
    # the window goes with the game, the Wine desktop a little later
    return bool(st) and bool(xdotool("search", "--name", f"^{re.escape(TITLE)}$", check=False).strip())


def cmd_shot(args: argparse.Namespace) -> None:
    need("import")
    path = Path(args.file or RUN / "shot.png")
    st = load_state()
    if "display" not in st:
        raise SystemExit("run: not started (run.py start)")
    # gamescope keeps each window's picture to itself: the root has none
    window = xdotool("search", "--name", f"^{DESKTOP}$").split()[0] if "screen" in st else "root"
    subprocess.run(["import", "-window", window, str(path)],
                   env={**os.environ, "DISPLAY": st["display"]}, check=True)
    print(path)


def cmd_stop(args: argparse.Namespace) -> None:
    st = load_state()
    subprocess.run(["wineserver", "-k"], env=env(), check=False,
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    xvfb = st.get("xvfb")
    if xvfb:
        try:
            os.kill(xvfb, signal.SIGTERM)
        except ProcessLookupError:
            pass
    STATE.unlink(missing_ok=True)


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("setup")
    s = sub.add_parser("start")
    s.add_argument("--visible", action="store_true")
    s.add_argument("--fullscreen", action="store_true")
    s.add_argument("--window", action="store_true")
    s.add_argument("--music", action="store_true")
    s.add_argument("--debug", metavar="CHANNELS", help="WINEDEBUG, e.g. +relay,-heap")
    s.add_argument("--timeout", type=int, default=120)
    s.add_argument("--hook", action="store_true")
    s.add_argument("--hooks-off", metavar="NAMES", type=names.old_list)
    s.add_argument("--wide", action="store_true")
    s.add_argument("--trace", metavar="FILE")
    s.add_argument("--orders", metavar="FILE")
    s.add_argument("--record", metavar="FILE")
    s.add_argument("--calls", metavar="FILE")
    s.add_argument("--speed", type=int, metavar="N")
    s.add_argument("--renderer", choices=tuple(RENDERERS), default="direct3d")
    s.add_argument("--no-sse", action="store_true")
    s.add_argument("--true-colour", action="store_true")
    s.add_argument("--frames", metavar="TICKS")
    s.add_argument("--frames-dir", metavar="DIR")
    s.add_argument("--pin", metavar="PINS", help="clock, pace (docs/HOOK.md, \"Frames\")")
    s.add_argument("--camera", metavar="X,Y,Z,A,B")
    s.add_argument("--input", metavar="FILE")
    s.add_argument("--live", action="store_true")
    s.add_argument("--size", type=screen, default=(WIDTH, HEIGHT), metavar="WxH")
    s.add_argument("--record-dir", metavar="DIR")
    s.add_argument("--play-dir", metavar="DIR")
    s.add_argument("--trace-ticks", metavar="TICKS")
    s = sub.add_parser("shot")
    s.add_argument("file", nargs="?")
    s = sub.add_parser("key")
    s.add_argument("keys", nargs="+")
    s = sub.add_parser("type")
    s.add_argument("text")
    s = sub.add_parser("move")
    s.add_argument("dx", type=int)
    s.add_argument("dy", type=int)
    s = sub.add_parser("click")
    s.add_argument("button", nargs="?", default="1")
    s.add_argument("--hold", type=float, default=0, metavar="S")
    sub.add_parser("running")
    sub.add_parser("stop")
    args = ap.parse_args()
    if args.cmd == "running":
        print("yes" if running() else "no")
    elif args.cmd == "key":
        xdotool("key", "--delay", "100", *args.keys)
    elif args.cmd == "type":
        xdotool("type", "--delay", "120", args.text)
    elif args.cmd == "move":
        xdotool("mousemove_relative", "--", str(args.dx), str(args.dy))
    elif args.cmd == "click":
        if args.hold:
            xdotool("mousedown", args.button)
            time.sleep(args.hold)
            xdotool("mouseup", args.button)
        else:
            xdotool("click", args.button)
    else:
        {"setup": cmd_setup, "start": cmd_start, "shot": cmd_shot, "stop": cmd_stop}[args.cmd](args)


if __name__ == "__main__":
    main()
