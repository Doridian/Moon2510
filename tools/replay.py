#!/usr/bin/env python3
"""The replay harness (docs/HOOK.md, "Probes"): the same game played with
our functions and without, tick for tick.

  replay.py play TRACE [--game G] [--ticks N] [--hooks-off NAMES] [--orders TSV] [--calls TSV]
                    the game through the hook DLL with its probes on, a new
                    player, game G (below), until N world ticks are in TRACE;
                    then the game is stopped. --orders: the orders in TSV
                    given by tick (default none); --calls: each of ours's
                    calls counted into TSV (docs/HOOK.md)
  replay.py check [--game G] [--ticks N] [--jobs N] [--window]
                    play each game (or G) twice, with its orders: once with
                    every function of config/hooks.tsv ours, once with all
                    but the fixes the original's; the two traces must agree
                    (tools/trace.py diff). The run with ours counts the calls
                    to ours (build/lostsouls/replay/<game>.calls.tsv): how many the
                    game ran. The runs play side by side, N at a time
                    (default all), each a run.py instance of its own
                    (E2150_RUN, tools/run.py). --window: drawn by the graphics
                    card, unseen (run.py start --window), not on Xvfb
  replay.py crossed [--game G] [--ticks N] [--jobs N] [--window]
                    after a check: the games it saved (save, savelc), ours
                    loaded by the original and the original's by ours; each
                    must go on as the original's own did
  replay.py record TRACE ORDERS
                    play, giving the orders this script gives through the
                    interface, and write them to ORDERS (binary)
  replay.py orders ORDERS
                    a binary orders file as config/replay/GAME.tsv's lines

The games:

  skirmish  the menu's first map, with its own starting conditions ("Map
            default": each side's base and units, and its race, ED ours
            and UCS the computer's); config/replay/skirmish.tsv's orders
  lc        a new Lunar Corporation campaign, in its main base, with no
            orders: its script runs the mission natives (goals, briefings,
            the camera, a unit sent to the starting point). Each briefing
            pauses the game; once the trace stops growing, Return closes it.
            Paused, the game runs no ticks, so when that happens doesn't
            matter
  tutorial  the Lunar Corporation's tutorial, a mission of its own (its map,
            three units, a script that briefs and waits on the player), with
            no orders; its briefings closed the same way
  mission   the campaign's base, then its mission 1, chosen at a tick by
            config/replay/mission.tsv's order (docs/HOOK.md, "Orders"); the
            trace holds both levels. The mission is won
            by input and ended, then the next, chosen on the globe, saved and
            loaded
  save      the skirmish again, saved at a tick and that save loaded at a
            later one (config/replay/save.tsv; docs/HOOK.md, "Orders"): the
            trace goes on from the save's tick
  savelc    the campaign's base, saved and loaded the same way (its script,
            its briefings and its other levels are in the save)
  ui        the skirmish again, played through its interface: the mouse and the
            keyboard of config/replay/ui.input.tsv, given by the hook DLL
            frame by frame (tools/inputs.py; docs/HOOK.md, "Input"), with a
            frame to each tick. What the interface shows is in the ticks'
            hashes, and in build/lostsouls/replay/ui-ours.input.log as it changes:
            check compares the two logs of every game played by input, line by
            line to the shorter one's end. They hold what the windows contain
            (places, states, texts), the camera, the selection and the mouse,
            not what's drawn: a wrong pixel is in none of them
  battle    the skirmish by input again, two
            armies of every race made by the console out of battle.*.con, set
            on each other, and saved and loaded in the fight
  goals     the tutorial map under a script of ours (config/replay/
            goals.script, made by tools/scriptmake.py): every RegisterGoal the
            shipped scripts leave out, and the goals' page opened
  natives   the skirmish under scripts of ours (natives.script and
            the units' natives.*.script), which call the natives of players,
            units, buildings, weather and views that the shipped ones don't
  keys      the skirmish with an ally, its commands given by keys,
            and its end, the statistics
  mouse     the skirmish, with what the other games never do with
            the mouse: the middle button, double clicks, drags, the wheel
  weapons   the skirmish under a script of ours: superweapons, and
            launchers built by the buildings that carry them
  weather   the skirmish under a script of ours that makes every kind of weather
            at once, saved and loaded in it twice
  ed, ucs   the Eurasian Dynasty's and the UCS' campaign, each its
            base and its first mission, chosen on the globe; in ed the transport
            between the two

For save and savelc `check` compares the traces before and after the load, and
the saved games: the harness's and the game's own, kept in build/lostsouls/replay/.
Their bytes differ from run to run (compare_saves), so the original's run of
the check before is the baseline: ours may only differ where that does.

A side left to chance is drawn from the menu thread's rand(), which differs
from run to run; the map's starting conditions set the sides. Our orders
come from config/replay/GAME.tsv, given by the hook DLL at their tick
(docs/HOOK.md, "Orders"), written from a trace; `check` doesn't touch the
interface once the game has started. `record` records orders through the
interface, but its clicks (VEHICLE, GROUND) were placed for the menu's
default skirmish, one vehicle a side.

The menus are driven with tools/run.py (xdotool on the hidden display). The
game reads the mouse through DirectInput, relatively, so each position is
reached from the top left corner, where the cursor stops. The moves below
are in pointer units; the game's cursor moves about 1.6 pixels for each.
Each key and click is waited on: the part of the screen it changes must
change, or it's given again. A game can still be set up wrongly, or not at
all: the first tick's setup (each player's race, the level's cells, the
objects on the map; tools/trace.py) must be SETUP's, and come within three
minutes, or the game is played again, up to ATTEMPTS times in all, and then
the check fails with "setup", so a game set up differently is never taken
for one that plays differently.
"""
from __future__ import annotations

import argparse
import hashlib
import tempfile
import os
import re
import shutil
import subprocess
import threading
from concurrent.futures import ThreadPoolExecutor, as_completed
import sys
import time
import struct
from collections.abc import Callable
import zlib
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
import game as which  # noqa: E402
import heavy  # noqa: E402
import names  # noqa: E402
import inputs  # noqa: E402
import scriptmake  # noqa: E402
import trace  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
RUN_PY = ROOT / "tools" / "run.py"
OUT = which.BUILD / "replay"
HOOKS = which.CONFIG / "hooks.tsv"
ORDERS = which.CONFIG / "replay"     # <game>.tsv: a game's orders, if it has any
TICKS = 2400            # two minutes of game time
TICK_RATE = 20
# how many times as fast the game's time runs (run.py start --speed): set
# from --speed
SPEED = [1]
CHECK_SPEED = 4
# the games whose menus the program goes through by itself (port/harness/start.cpp), and
# how often they're looked at then, in seconds
SHOWN_TO: dict[str, int] = {}   # tools/port_replay.py's: up to which frame a game's windows are to be compared
START_ITSELF: list[str] = []
LOOK = 0.1
# more of run.py start's arguments (tools/frames.py's)
START_ARGS: list[str] = []

# (dx, dy) from the top left corner, for the 1024x768 screen run.py sets up
NEW_PLAYER = (186, 222)         # the players screen: the new player's name
STARTING = (370, 222)           # skirmish setup: the button opening the starting conditions
MAP_DEFAULT = (-60, 14)         # from it: the list's first, the map's own
START = (323, 343)              # the button starting the game

# In the game, from where the cursor is when the map comes up (the corner
# would scroll the map): the vehicle, then the ground to send it to.
VEHICLE = (20, -110)            # our builder,
GROUND = (100, 40)              # and the ground right of it
HOLD = "0.25"                   # DirectInput misses a quicker click

# The setup the menus are driven to, as a run's first tick shows it. The
# skirmish: Duel, a builder a side, both UCS; players, cells and objects. The
# menu's own starting conditions draw the races, which can come out the same.
# The campaign: its base's three players, cells and objects
SETUP = {
    "skirmish": "players=0:1,1:1 cells=0,0-40,40 objects=2624:ba64f220",
    "lc": "players=1:1,2:2,3:3 cells=0,40-16,60 objects=414:0de2a2f0",
    "tutorial": "players=1:1,3:3 cells=0,0-40,40 objects=133:866200c3",
}
SETUP["save"] = SETUP["skirmish"]
SETUP["savelc"] = SETUP["lc"]
SETUP["ui"] = SETUP["ui2"] = SETUP["battle"] = SETUP["battle2"] = SETUP["battle3"] = SETUP["natives"] = SETUP["skirmish"]
SETUP["mouse"] = SETUP["weapons"] = SETUP["weather"] = SETUP["skirmish"]
SETUP["keys"] = "players=0:1,1:1 cells=0,0-40,40 objects=2625:7abb103d"
SETUP["mission"] = SETUP["lc"]
SETUP["ed"] = "players=1:1,2:2,3:3 cells=0,20-16,40 objects=904:e71524ae"
SETUP["goals"] = SETUP["tutorial"]
SKIRMISHES = ("skirmish", "save", "ui", "ui2", "battle", "battle2", "battle3", "natives", "keys",
              "mouse", "weapons", "weather")       # the games on the skirmish's menus: no briefings
TUTORIALS = ("tutorial", "goals")
GAMES = tuple(SETUP)
LONGER = {"ui": 7300, "ui2": 5000, "battle": 5000, "battle2": 3900, "battle3": 4400, "mission": 2800, "goals": 200, "natives": 900, "keys": 1180, "ed": 3350,
          "mouse": 660, "weapons": 900, "weather": 1400}   # ticks a check plays a game for, if more than TICKS: its input goes on
AFTER = ("keys", "menus")       # played on after the end, by input: the statistics, the menus, the editor
PLAYED = {"ui": 2, "ui2": 3, "battle": 2, "battle2": 2, "battle3": 2, "mission": 2}   # the parts of a game's trace, if more than one: ui2 sets the clock, and starts another game
CAMPAIGN_KEYS = {"ed": "e", "ucs": "u"}       # the main menu's, of the other sides than the Lunar Corporation
START_NEW = (187, 59)           # a campaign's menu: Start new game
TUTORIAL = (187, 125)     # and Tutorial
PAUSED = 8                      # seconds without a tick: a briefing is up
MENU_SETTLE = 15                # seconds from the menu showing until it takes input reliably
ATTEMPTS = 3
RECORDING = "record"           # the instance of tools/recording.py start

# Parts of the screen, as magick's crop takes them: what a key or a click
# changes. Nothing in them moves but the cursor, some 160 pixels of it
PANEL = "340x470+120+75"        # every menu's left part
NAME = "100x16+156+348"         # the players screen: where the new player's name starts
CONDITIONS = "148x15+445+347"   # skirmish setup: the starting conditions chosen,
CONDITIONS_LIST = "160x100+442+370"     # and their list, open
CURSOR = 400                    # pixels: a change that's more than the cursor's
SHOWN = 30                      # seconds to wait for a change before trying again

ORDERS_MAGIC = b"E2OR"
ORDERS_VERSION = 2
ORDER = struct.Struct("<IHH20sHH")  # hook/orders.h: OrderRecord
UNIT = struct.Struct("<HH")         # UnitRef
NO_CELL = 0xFFFF
PARAMS = 0x14
SAVE_ORDER, LOAD_ORDER = 0xFFF9, 0xFFF8     # hook/orders.h


class Order(NamedTuple):
    tick: int                   # the world tick counter, before that tick runs
    type: int                   # the command's type
    params: bytes               # its 0x14 bytes of parameters
    target: tuple[int, int] | None  # its target (cell, rank), or none
    units: list[tuple[int, int]]    # (cell, rank among the cell's live objects)


def read_orders(path: Path) -> list[Order]:
    """A binary orders file, as hook/orders.cpp writes it."""
    d = path.read_bytes()
    if d[:4] != ORDERS_MAGIC or struct.unpack_from("<I", d, 4)[0] != ORDERS_VERSION:
        raise ReplayError(f"{path}: not an orders file")
    out: list[Order] = []
    at = 8
    while at + ORDER.size <= len(d):
        tick, typ, n, params, cell, rank = ORDER.unpack_from(d, at)
        at += ORDER.size
        units: list[tuple[int, int]] = [UNIT.unpack_from(d, at + i * UNIT.size) for i in range(n)]
        at += n * UNIT.size
        out.append(Order(tick, typ, params, None if cell == NO_CELL else (cell, rank), units))
    return out


def write_orders(orders: list[Order], path: Path) -> None:
    d = ORDERS_MAGIC + struct.pack("<I", ORDERS_VERSION)
    for o in orders:
        d += ORDER.pack(o.tick, o.type, len(o.units), o.params, *(o.target or (NO_CELL, 0)))
        d += b"".join(UNIT.pack(c, r) for c, r in o.units)
    path.write_bytes(d)


def tsv_line(o: Order) -> str:
    return "\t".join((str(o.tick), f"{o.type:#x}", o.params.hex(), ref(o.target),
                      ",".join(ref(u) for u in o.units)))


PLAYER_CELL = 0xFFFE    # hook/orders.h: a player, by its number, not a unit


def ref(unit: tuple[int, int] | None) -> str:
    """A unit by its place in the grid, cell:rank; a player, pN; or - for none."""
    if not unit:
        return "-"
    return f"p{unit[1]}" if unit[0] == PLAYER_CELL else f"{unit[0]}:{unit[1]}"


def parse_ref(text: str) -> tuple[int, int] | None:
    if text == "-":
        return None
    if text.startswith("p"):
        return PLAYER_CELL, int(text[1:])
    cell, rank = text.split(":")
    return int(cell), int(rank)


def read_tsv(path: Path) -> list[Order]:
    out: list[Order] = []
    for n, line in enumerate(path.read_text().splitlines(), 1):
        if not line.strip() or line.startswith("#"):
            continue
        c = line.split("\t")
        try:
            params = bytes.fromhex(c[2])
            refs = [parse_ref(u) for u in c[4].split(",") if u]
            tick, typ, target = int(c[0]), int(c[1], 0), parse_ref(c[3])
        except (IndexError, ValueError):
            raise ReplayError(f"{path.name}:{n}: want tick, type, params (hex), target"
                              " (cell:rank or -), units (cell:rank or pN for a player,...)")
        units = [u for u in refs if u is not None]
        if len(params) != PARAMS or len(units) != len(refs):
            raise ReplayError(f"{path.name}:{n}: params are {PARAMS:#x} bytes, units cell:rank")
        order = Order(tick, typ, params, target, units)
        # a load sets the counter back to its save's tick
        if out and out[-1].type != LOAD_ORDER and order.tick < out[-1].tick:
            raise ReplayError(f"{path.name}:{n}: not in tick order")
        out.append(order)
    return out


def game_orders(game: str) -> list[Order]:
    """The orders config/replay/GAME.tsv gives the game, or none."""
    path = ORDERS / f"{game}.tsv"
    return read_tsv(path) if path.exists() else []


class ReplayError(Exception):
    pass


# The run.py instance this thread drives (E2150_RUN; "": the default one),
# so that check can play its games side by side; otherwise $E2150_RUN's
_local = threading.local()


def instance() -> str:
    return getattr(_local, "name", "") or os.environ.get("E2150_RUN", "")


def scratch(name: str) -> Path:
    """A file of this thread's run in build/lostsouls/replay/ (screenshots, orders)."""
    return OUT / (f"{instance()}.{name}" if instance() else name)


def run_dir() -> Path:
    """run.py's directory for this thread's instance."""
    return which.BUILD / (f"run-{instance()}" if instance() else "run")


def saved_game() -> Path:
    """The game SAVE_ORDER saves, in the run's output directory (hook/saves.cpp)."""
    return run_dir() / "out" / "replay.sav"


def run(*args: str) -> str:
    e = dict(os.environ)
    if instance():
        e["E2150_RUN"] = instance()
    r = subprocess.run([sys.executable, "-I", str(RUN_PY), *args], capture_output=True, text=True,
                       env=e)
    if r.returncode:
        raise ReplayError(f"run.py {' '.join(args)}: {(r.stderr or r.stdout).strip()}")
    return r.stdout


def brightness(path: Path) -> float:
    run("shot", str(path))
    r = subprocess.run(["magick", str(path), "-format", "%[fx:mean]", "info:"],
                       capture_output=True, text=True, check=True)
    return float(r.stdout)


def look(part: str) -> bytes:
    """A part of the screen, a byte of brightness for each pixel."""
    shot = scratch("look.png")
    run("shot", str(shot))
    return subprocess.run(["magick", str(shot), "-crop", part, "+repage", "-colorspace", "gray",
                           "-depth", "8", "gray:-"], capture_output=True, check=True).stdout


def changed(a: bytes, b: bytes) -> int:
    """How many pixels differ, by more than a dithering's worth."""
    return sum(1 for x, y in zip(a, b) if abs(x - y) > 12)


def still(part: str) -> bytes:
    """A part of the screen once it has stopped changing: a menu opens by
    degrees."""
    last = look(part)
    for _ in range(SHOWN):
        time.sleep(1)
        now = look(part)
        if changed(last, now) <= CURSOR:
            return now
        last = now
    return last


def until(what: str, done: Callable[[], bool], act: Callable[[], object]) -> None:
    """Does ACT until DONE: a busy machine can lose a key or a click, or be
    long in drawing what it does."""
    for attempt in range(1, ATTEMPTS + 1):
        if attempt > 1:
            print(f"replay: {scratch('look.png').name}: {what}: given again ({attempt} of {ATTEMPTS})")
        act()
        deadline = time.monotonic() + SHOWN
        while time.monotonic() < deadline:
            if done():
                return
            time.sleep(1)
    raise SetupError(f"{what}: nothing came of it, {ATTEMPTS} times ({scratch('look.png')})")


def until_changed(what: str, part: str, act: Callable[[], object], least: int = CURSOR) -> None:
    """Does ACT until more than LEAST pixels of the part change."""
    before = still(part)
    until(what, lambda: changed(before, look(part)) > least, act)
    still(part)


def named() -> bool:
    """Whether there are letters in the new player's name: far brighter than
    the box, which the focus and the menu's opening light up evenly."""
    box = look(NAME)
    middle = sorted(box)[len(box) // 2]
    return sum(1 for pixel in box if pixel > middle + 40) > 60


def type_name() -> None:
    """The box clicked, which gives it the focus, and the name typed: a click
    that was lost leaves nothing to see but that the name doesn't come. On a
    slow machine the menu's key, pressed again, has got into the box: another
    name makes the saves another length."""
    at(*NEW_PLAYER)
    run("key", *["BackSpace"] * 24)
    run("type", "replay")


def at(dx: int, dy: int, click: bool = True) -> None:
    """The cursor to the corner, then (dx, dy) from it, and a click."""
    run("move", "--", "-3000", "-3000")
    time.sleep(1)
    run("move", "--", str(dx), str(dy))
    time.sleep(1)
    if click:
        run("click")
        time.sleep(2)


def nudge(dx: int, dy: int) -> None:
    run("move", "--", str(dx), str(dy))
    time.sleep(1)
    run("click")
    time.sleep(2)


class SetupError(ReplayError):
    """The menus set up another game than SETUP's, or none: nothing about how
    the game plays."""

    def __str__(self) -> str:
        return f"setup: {super().__str__()}"


_counters: dict[Path, trace.Counter] = {}


def records(path: Path) -> int:
    """How many records the trace has so far (counted as it grows; a new
    trace at the same path starts a new count)."""
    c = _counters.get(path)
    try:
        if c is None or path.stat().st_size < c.at:
            c = _counters[path] = trace.Counter(path)
    except OSError:
        return 0
    return c.count()


def first_setup(path: Path) -> str:
    """The setup at the first traced tick of the game in the trace: of its
    first part, a fast game may have loaded its next one by now."""
    gs = trace.games(trace.load(path))
    if not gs:
        raise ReplayError(f"{path}: no game traced")
    return gs[0][0].start()


def play(game: str, path: Path, ticks: int, hooks_off: str | None,
         orders: list[Order] | None = None, record: Path | None = None,
         calls: Path | None = None, save: Path | None = None) -> None:
    """play_once, again while the menus set up another game."""
    for attempt in range(1, ATTEMPTS + 1):
        try:
            play_once(game, path, ticks, hooks_off, orders, record, calls, save)
            return
        except SetupError as e:
            screen = scratch(f"attempt{attempt}.png")
            if scratch("look.png").exists():
                shutil.copyfile(scratch("look.png"), screen)
                print(f"replay: {game}: the screen as attempt {attempt} failed: {screen}")
            if attempt == ATTEMPTS:
                raise SetupError(f"{game}: wrong {ATTEMPTS} times over, the last: {e.args[0]}")
            print(f"replay: {e}; again ({attempt + 1} of {ATTEMPTS})")


def kind_of(game: str) -> str:
    """What port/harness/start.cpp calls a game's menus."""
    if game in SKIRMISHES:
        return "skirmish"
    return "tutorial" if game in TUTORIALS else game if game in CAMPAIGN_KEYS else "lc"


def skirmish_menus() -> None:
    """From the main menu to a skirmish on the map's own starting
    conditions, started."""
    until_changed("Skirmish's key", PANEL, lambda: run("key", "s"))
    new_player()
    until_changed("the starting conditions", CONDITIONS, map_default, 100)
    run("shot", str(scratch("setup.png")))
    until_changed("Start game", PANEL, lambda: at(*START), 20000)


def new_player() -> None:
    """The players screen: a new player, and the menu after it."""
    still(PANEL)
    until("the player's name", named, type_name)
    until_changed("the new player", PANEL, lambda: run("key", "Return"))


def map_default() -> None:
    """The starting conditions' list opened, if it isn't, and its first chosen."""
    until_changed("the starting conditions' list", CONDITIONS_LIST, lambda: at(*STARTING), 2000)
    nudge(*MAP_DEFAULT)


def campaign_menus(key: str, button: tuple[int, int] = START_NEW) -> None:
    """From the main menu to a new campaign of the side KEY opens, or the
    campaign menu's other BUTTON."""
    until_changed("the campaign's key", PANEL, lambda: run("key", key))
    new_player()
    run("shot", str(scratch("setup.png")))
    until_changed("the campaign menu's button", PANEL, lambda: at(*button), 20000)


def input_args(game: str) -> list[str]:
    """run.py start's arguments for a game with input by frame
    (config/replay/GAME.input.tsv), written for the hook DLL; or none. Its saved
    games are cleared away: an earlier run's would be in the dialogs' lists."""
    path = ORDERS / f"{game}.input.tsv"
    if not path.exists():
        return []
    try:
        inputs.write(inputs.read_tsv(path), scratch("input.bin"))
    except inputs.InputError as e:
        raise ReplayError(str(e)) from None
    scratch("input.log").unlink(missing_ok=True)        # an earlier run's would be compared, if this has none
    shutil.rmtree(run_dir() / "out" / "Players", ignore_errors=True)
    # Lines for the game's console, read by its @NAME.con: it knows the files that
    # are there as it starts
    for lines in ORDERS.glob(f"{game}.*.con"):
        run_dir().mkdir(parents=True, exist_ok=True)
        (run_dir() / lines.name.removeprefix(f"{game}.")).write_bytes(
            lines.read_bytes().replace(b"\n", b"\r\n"))
    return ["--pin", "clock", "--input", str(scratch("input.bin"))]


def scripts_put() -> dict[str, str]:
    """The scripts of ours in the run directory: their paths there, each with
    its sha1 as it was written."""
    listed = run_dir() / "scripts-of-ours.txt"
    if not listed.exists():
        return {}
    return {name: digest for digest, name in (line.split("  ", 1) for line in listed.read_text().splitlines())}


def clear_scripts() -> None:
    """The scripts of ours an earlier game was played with, taken out of the
    run directory: those listed there and still as they were written, and
    nothing else."""
    for name, digest in scripts_put().items():
        file = run_dir() / name
        if not file.exists() or hashlib.sha1(file.read_bytes()).hexdigest() != digest:
            continue
        file.unlink()
        for directory in file.parents:
            if directory == run_dir() or any(directory.iterdir()):
                break
            directory.rmdir()
    (run_dir() / "scripts-of-ours.txt").unlink(missing_ok=True)


def put_scripts(game: str) -> None:
    """The scripts of ours a game is played with (config/replay/GAME.script,
    GAME.*.script; tools/scriptmake.py), where the game finds them: in the run
    directory, where they take the place of its own. None is ever put into a
    person's recording (tools/recording.py start), nor over a file that's
    there already."""
    texts = sorted([*ORDERS.glob(f"{game}.script"), *ORDERS.glob(f"{game}.*.script")])
    if texts and instance() == RECORDING:
        raise ReplayError(f"{game} has scripts of ours: not in the instance a person plays in ({RECORDING})")
    clear_scripts()
    with tempfile.TemporaryDirectory() as made:
        try:
            files = {f.relative_to(made): f.read_bytes()
                     for text in texts for f in scriptmake.write(text, Path(made))[0]}
        except scriptmake.TextError as e:
            raise ReplayError(str(e)) from None
    there = [f for f in files if (run_dir() / f).exists()]
    if there:
        raise ReplayError(f"{run_dir() / there[0]}: there's one already, and it isn't ours")
    if not files:
        return
    run_dir().mkdir(parents=True, exist_ok=True)
    (run_dir() / "scripts-of-ours.txt").write_text(
        "".join(f"{hashlib.sha1(d).hexdigest()}  {f}\n" for f, d in files.items()))
    for f, d in files.items():
        (run_dir() / f).parent.mkdir(parents=True, exist_ok=True)
        (run_dir() / f).write_bytes(d)


class Shown(NamedTuple):
    """A line of the interface's log."""
    frame: int
    line: str

    def without_buttons(self) -> str:
        """The mouse's buttons left out: the machine can report one of its own."""
        return re.sub(r"(mouse -?\d+,-?\d+) \S+", r"\1", self.line)


def shown(log: Path) -> list[Shown]:
    """What the interface showed in a game played by input (build/lostsouls/replay/
    INSTANCE.input.log), a line for each frame where it changed: the tick; how
    many windows there are and a hash of their classes, places, states and
    texts; hashes of the game's mode and of what's selected; the camera's; the
    mouse, what's under it, the command chosen and the dialog open. Nothing of
    what's drawn: a wrong colour or picture, a mesh, a text's font show in no
    line (`make frames-check` is for those). A last line, "done", is where the
    input ended."""
    out: list[Shown] = []
    for line in log.read_text().splitlines():
        frame, _, rest = line.partition(" ")
        if frame.isdigit():
            out.append(Shown(int(frame), rest))
    return out


def plays_input(game: str) -> bool:
    """Whether a game is played by input, and so has a log of what was shown."""
    return (ORDERS / f"{game}.input.tsv").exists()


def input_log() -> Path:
    """What the interface showed in this thread's run, as it changed."""
    return scratch("input.log")


def last_frame(game: str) -> int:
    """Up to which frame a game's windows are written down: its input's last after the
    game's end, and the last that they're to be compared for."""
    of_input = inputs.read_tsv(ORDERS / f"{game}.input.tsv")[-1].frame if game in AFTER else 0
    return max(of_input, SHOWN_TO.get(game, 0))


def play_on(game: str) -> None:
    """The ticks are all there: on to the last frame that's asked for."""
    last = last_frame(game)
    deadline = time.monotonic() + 600
    while not (log := shown(input_log())) or log[-1].frame < last:
        if time.monotonic() > deadline:
            brightness(scratch("shot.png"))
            raise ReplayError(f"{game}: frame {log[-1].frame if log else 0} of {last} after its end"
                              f" ({scratch('shot.png')})")
        records(scratch("none"))        # (whether it still runs)
        time.sleep(LOOK if game in START_ITSELF else 1)


def compare_shown(game: str, ours: Path, original: Path) -> int:
    """What a game's windows showed (`shown`), line by line: 1 if it isn't the
    same with ours and with the original's. As far as the shorter log goes: a
    game is stopped some ticks after those asked for, not at the same one each
    time. A game in AFTER must have come to its input's last frame in both."""
    a, b = shown(ours), shown(original)
    if game in AFTER:
        last = inputs.read_tsv(ORDERS / f"{game}.input.tsv")[-1].frame
        for path, log in ((ours, a), (original, b)):
            if not log or log[-1].frame < last:
                print(f"replay: {game}: the windows: {path} ends at frame {log[-1].frame if log else 0},"
                      f" not at the input's last, {last}")
                return 1
        a, b = ([x for x in log if x.frame <= last] for log in (a, b))
        if len(a) != len(b):
            print(f"replay: {game}: the windows: {len(a)} lines with ours, {len(b)} without, to frame {last}")
            return 1
    lines = min(len(a), len(b))
    if not lines:
        print(f"replay: {game}: the windows: not one line in {original if a else ours}: nothing was compared")
        return 1
    buttons = 0
    for i, (x, y) in enumerate(zip(a, b), 1):
        if x == y:
            continue
        if x.frame == y.frame and x.without_buttons() == y.without_buttons():
            buttons += 1
            continue
        print(f"replay: {game}: the windows differ at line {i}:\n  ours:     {x.frame} {x.line}\n"
              f"  original: {y.frame} {y.line}")
        return 1
    print(f"replay: {game}: the windows agree over {lines} lines, to frame {a[lines - 1].frame}"
          + (f" (the longer log has {abs(len(a) - len(b))} more, not compared)" if len(a) != len(b) else "")
          + (f"; the mouse's buttons aren't the same in {buttons}" if buttons else ""))
    return 0


def play_once(game: str, path: Path, ticks: int, hooks_off: str | None,
              orders: list[Order] | None = None, record: Path | None = None,
              calls: Path | None = None, save: Path | None = None) -> None:
    """The game, when it's its turn (tools/heavy.py)."""
    with heavy.turn(f"game {game}", heavy.GAME):
        play_now(game, path, ticks, hooks_off, orders, record, calls, save)


def through_the_menus(game: str, shot: Path) -> float:
    """With the mouse and the keys; when the menu was there."""
    for _ in range(90):                 # the screen stops being black
        if brightness(shot) > 0:
            break
        time.sleep(2)
    else:
        raise ReplayError(f"no menu after three minutes ({shot})")
    there = time.monotonic()
    time.sleep(MENU_SETTLE)
    if game in SKIRMISHES:
        skirmish_menus()
    else:
        campaign_menus(CAMPAIGN_KEYS.get(game, "l"), TUTORIAL if game in TUTORIALS else START_NEW)
    return there


def play_now(game: str, path: Path, ticks: int, hooks_off: str | None, orders: list[Order] | None,
             record: Path | None, calls: Path | None, save: Path | None) -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    shot = scratch("shot.png")
    path.unlink(missing_ok=True)
    _counters.pop(path, None)
    saved_game().unlink(missing_ok=True)
    if save:                    # what a load order loads, if no save order writes it
        saved_game().parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(save, saved_game())
    start = ["start", "--hook", "--trace", str(path)]
    if SPEED[0] > 1:
        start += ["--speed", str(SPEED[0])]
    if hooks_off:
        start += ["--hooks-off", hooks_off]
    if orders:
        write_orders(orders, scratch("orders.bin"))
        start += ["--orders", str(scratch("orders.bin"))]
    if record:
        start += ["--record", str(record)]
    if calls:
        start += ["--calls", str(calls)]
    start += input_args(game)
    put_scripts(game)
    start += START_ARGS
    itself = game in START_ITSELF
    if itself:
        start += ["--start", kind_of(game)]
    times = [time.monotonic()]
    run(*start)
    try:
        check_hook_log(hooks_off)
        if not itself:
            times.append(through_the_menus(game, shot))
        deadline = time.monotonic() + 180
        while records(path) < 1:            # the map is up
            if time.monotonic() > deadline:
                brightness(shot)
                # a click missed: the menus are still up
                raise SetupError(f"no game after three minutes ({shot}, {scratch('setup.png')})")
            time.sleep(LOOK if itself else 1)
        times += [time.monotonic()] * (3 - len(times))
        got = first_setup(path)
        if got != SETUP[game]:
            raise SetupError(f"set up {got}, not {SETUP[game]} ({scratch('setup.png')})")
        if record:
            while records(path) < 20:      # the map is up
                time.sleep(1)
            time.sleep(2)
            for step in (VEHICLE, GROUND):
                run("move", "--", str(step[0]), str(step[1]))
                time.sleep(1)
                run("click", "--hold", HOLD)
                time.sleep(2)
        deadline = time.monotonic() + 180 + 3 * ticks / TICK_RATE
        last, last_change = 0, time.monotonic()
        closed = 0
        by_input = (ORDERS / f"{game}.input.tsv").exists()     # its input closes the briefings, at a frame
        while (n := records(path)) < ticks:
            now = time.monotonic()
            if n != last:
                last, last_change = n, now
            elif not itself and not by_input and game not in SKIRMISHES and now - last_change > PAUSED and closed < 20:
                run("key", "Return")        # a briefing: closed
                closed += 1
                last_change = now
            if now > deadline or (n and now - last_change > (300 if game in PLAYED else 60)):
                brightness(shot)
                raise ReplayError(f"{n} of {ticks} ticks traced ({shot}, {scratch('setup.png')})")
            time.sleep(LOOK if itself else 2)
        check_saves(orders or [])
        if last_frame(game):
            play_on(game)
    finally:
        run("stop")
        clear_scripts()
    times.append(time.monotonic())
    took = ", ".join(f"{b - a:.0f} s {what}" for what, a, b in zip(("starting", "in the menus", "playing"), times, times[1:]))
    print(f"replay: {path}: {records(path)} ticks ({took})")


def table() -> list[tuple[str, str]]:
    """config/hooks.tsv's functions: (name, status)."""
    rows: list[tuple[str, str]] = []
    for line in HOOKS.read_text().splitlines():
        c = line.split("\t")
        if line.startswith("#") or len(c) < 3:
            continue
        rows.append((c[1], c[2]))
    return rows


def originals() -> list[str]:
    """The functions of config/hooks.tsv to leave the original's: all but the
    fixes, which the game needs to play at all on some machines."""
    return [name for name, status in table() if status != "fix"]


def originals_list() -> str:
    """E2150_HOOKS_OFF for originals(): every function, but the fixes (a list
    of names would outgrow what the DLL reads)."""
    return ",".join(["*"] + [f"!{name}" for name, status in table() if status == "fix"])


def hooks_on(hooks_off: str | None) -> int | None:
    """How many functions are ours with this E2150_HOOKS_OFF, where the
    harness knows: all of them, or with * only the !NAMEs."""
    if not hooks_off:
        return len(table())
    words = [w for w in hooks_off.split(",") if w]
    if "*" in words:
        return sum(1 for w in words if w.startswith("!"))
    return None


def check_hook_log(hooks_off: str | None) -> None:
    """The DLL's log (in run.py's run directory) says it made as many of the
    table's functions ours as hooks_off means, or the run proves nothing."""
    want = hooks_on(hooks_off)
    if want is None:
        return
    log = run_dir() / "hook.log"
    for line in log.read_text(errors="replace").splitlines():
        words = line.split()
        if line.startswith("hook: ") and line.endswith("functions ours") and len(words) >= 5:
            if int(words[1]) != want:
                raise ReplayError(f"{log}: {words[1]} functions ours, not {want}")
            return
    raise ReplayError(f"{log}: no count of the functions made ours")


def check_saves(orders: list[Order]) -> None:
    """The DLL's log says that each save and load among the orders worked."""
    log = run_dir() / "hook.log"
    lines = log.read_text(errors="replace").splitlines()
    saves = [int.from_bytes(o.params[:4], "little") for o in orders if o.type == SAVE_ORDER]
    want = {"save": saves.count(0), "time": saves.count(0), "quick save": saves.count(1),
            "mission's save": saves.count(2),
            "load": sum(1 for o in orders if o.type == LOAD_ORDER)}
    for word, count in want.items():
        got = lines.count(f"saves: {word} worked")
        if got != count:
            raise ReplayError(f"{log}: {got} of {count} of '{word}' worked")


def cmd_play(args: argparse.Namespace) -> int:
    orders = read_tsv(Path(args.orders)) if args.orders else None
    calls = Path(args.calls).resolve() if args.calls else None
    play(args.game, Path(args.trace).resolve(), ticks_of(args.game, args), args.hooks_off, orders, calls=calls)
    return 0


def read_calls(path: Path) -> dict[str, int]:
    """hook.cpp's counts: a line per function, its address, name and calls."""
    out: dict[str, int] = {}
    for line in path.read_text().splitlines():
        address, name, n = line.split("\t")
        out[name] = int(n)
    return out


def cmd_record(args: argparse.Namespace) -> int:
    out = Path(args.orders).resolve()
    play("skirmish", Path(args.trace).resolve(), ticks_of("skirmish", args), None, record=out)
    for o in read_orders(out):
        print(tsv_line(o))
    return 0


def cmd_orders(args: argparse.Namespace) -> int:
    for o in read_orders(Path(args.orders)):
        print(tsv_line(o))
    return 0


def saved(game: str, side: str) -> Path:
    """The saved games check keeps of a run: SIDE is ours, original, or
    baseline, the original's of the check before."""
    return OUT / f"{game}.{side}.saves"


def keep_saves(game: str, ours: bool) -> None:
    """The run's saved games kept: the harness's and the game's own."""
    to = saved(game, "ours" if ours else "original")
    if not ours and to.exists():
        shutil.rmtree(saved(game, "baseline"), ignore_errors=True)
        to.rename(saved(game, "baseline"))
    shutil.rmtree(to, ignore_errors=True)
    to.mkdir(parents=True)
    for f in sorted((run_dir() / "out").rglob("*.sav")):
        shutil.copyfile(f, to / f.name)


HEAP = range(0x00200000, 0x10000000)     # where the game's objects are allocated


def inflated(path: Path) -> bytes:
    """A saved game's contents: the header's zlib stream, then the game's
    (0x70d810, 0x466ed0; docs/FORMATS.md)."""
    data = path.read_bytes()
    parts: list[bytes] = []
    while data:
        z = zlib.decompressobj()
        try:
            parts.append(z.decompress(data))
        except zlib.error:          # the header's id and value, between the two
            data = data[1:]
            continue
        if not z.eof:
            raise ReplayError(f"{path}: cut short")
        data = z.unused_data
    return parts[-1] if parts else b""


def differing(a: bytes, b: bytes) -> tuple[int, set[int]]:
    """How many bytes of two saved games differ, and where the ones do that
    can't be part of an object's address in both."""
    def address(at: int) -> bool:
        return any(int.from_bytes(a[k:k + 4], "little") in HEAP
                   and int.from_bytes(b[k:k + 4], "little") in HEAP
                   for k in range(max(at - 3, 0), at + 1))

    differ = [i for i in range(len(a)) if a[i] != b[i]]
    return len(differ), {i for i in differ if not address(i)}


def never_set(a: bytes, b: bytes) -> set[int]:
    """Where two saved games hold what the original never sets: a rain's or a
    snow's fields for storms and meteors (+0x28 to +0x30 of src/level.h's
    Class_00757fe8), which its makers (0x5702c0, 0x570430) copy from their
    stack as it was. Found in both by the kind, the strength, and the sums
    that they make of the effect's times."""
    def effect(data: bytes, at: int) -> bool:
        kind, _, x, y, radius, grow, stay, fade, strength = struct.unpack_from("<B8I", data, at)
        ends = struct.unpack_from("<2I", data, at + 0x2d)
        return (kind in (0, 1) and max(x, y) < 64 and 0 < radius < 32 and 0 < strength <= 255
                and min(grow, stay, fade) > 0 and max(grow, stay, fade) < 1 << 28
                and ends == (grow + stay, grow + stay + fade) and data[at + 0x35] <= 2)

    return {k for at in range(min(len(a), len(b)) - 0x36)
            if a[at:at + 0x21] == b[at:at + 0x21] and effect(a, at) and effect(b, at)
            for k in range(at + 0x21, at + 0x2d)}


HEADER = 0x100                  # bytes: a saved game's header has its time within these


def saved_at(a: bytes, b: bytes) -> set[int]:
    """Where two saved games' headers have the time they were saved at, a
    SYSTEMTIME up to its seconds: by chance two runs have some of it in common."""
    def time(data: bytes, at: int) -> bool:
        year, month, day, date, hour, minute, second = struct.unpack_from("<7H", data, at)
        return (1999 < year < 2100 and 0 < month < 13 and day < 7 and 0 < date < 32
                and hour < 24 and minute < 60 and second < 60)

    return {k for at in range(min(len(a), len(b), HEADER) - 16) if time(a, at) and time(b, at)
            for k in range(at, at + 16)}


def compare_saves(game: str) -> int:
    """A game's saved games with ours and without; 1 if there are others, if
    one is longer, or if one differs where two runs of the original's agree.
    An object is written with its address, which names it to those that point
    to it, and with the numbers of the last frames it was drawn in; the
    header has the time and an id made for the file. So the bytes differ from
    run to run, the original's too: BASELINE is the original's run of the
    check before. What the original never sets (never_set) and the
    time in the header (saved_at) don't count."""
    ours, orig, base = (saved(game, side) for side in ("ours", "original", "baseline"))
    names = [sorted(f.name for f in d.glob("*.sav")) for d in (ours, orig)]
    if names[0] != names[1] or not names[0]:
        print(f"replay: {game}: the saved games are {names[0]} with ours, {names[1]} without")
        return 1
    failed = 0
    for name in names[0]:
        a, b = inflated(ours / name), inflated(orig / name)
        if len(a) != len(b) or not a:
            print(f"replay: {game}: {name}'s length differs: {len(a)} bytes with ours,"
                  f" {len(b)} without")
            failed = 1
            continue
        count, other = differing(a, b)
        other -= never_set(a, b) | saved_at(a, b)
        line = (f"replay: {game}: {name} is {len(a)} bytes with ours and without; {count} differ,"
                f" {len(other)} of them not in an address")
        c = inflated(base / name) if (base / name).exists() else b""
        if len(c) != len(b):
            print(f"{line} (no other run of the original's to compare: check again)")
            continue
        count, usual = differing(c, b)
        print(f"{line}; two runs of the original's: {count} and {len(usual)}")
        # a value's other bytes may differ in one pair and not in the other
        odd = sorted(i for i in other if not any(k in usual for k in range(i - 3, i + 4)))
        if odd:
            print(f"replay: {game}: {name} differs where the original's agree:"
                  f" {', '.join(f'{i:#x}' for i in odd[:12])}{' ...' if len(odd) > 12 else ''}")
            failed = 1
    return failed


def ticks_of(game: str, args: argparse.Namespace) -> int:
    """How long to play a game for: --ticks, or its own length."""
    return args.ticks or LONGER.get(game, TICKS)


def cmd_check(args: argparse.Namespace) -> int:
    games = [args.game] if args.game else list(GAMES)
    off = originals()
    off_list = originals_list()
    # every run at once, each a run.py instance of its own: (game, ours?)
    runs = [(game, ours) for game in games for ours in (True, False)]

    def one(job: tuple[str, bool]) -> None:
        game, ours = job
        _local.name = f"{game}-{'ours' if ours else 'original'}"
        orders = game_orders(game)
        if ours:
            play(game, OUT / f"{game}.ours.trace", ticks_of(game, args), None, orders,
                 calls=OUT / f"{game}.calls.tsv")
        else:
            play(game, OUT / f"{game}.original.trace", ticks_of(game, args), off_list, orders)
        if any(o.type == SAVE_ORDER for o in orders):
            keep_saves(game, ours)

    # one that fails ends the check: those not started yet aren't played
    with ThreadPoolExecutor(max_workers=args.jobs or len(runs)) as pool:
        try:
            for f in as_completed([pool.submit(one, job) for job in runs]):
                f.result()
        except ReplayError as e:
            print(f"replay: {e}; what still plays is waited for", file=sys.stderr, flush=True)
            pool.shutdown(cancel_futures=True)
            raise
    ran: set[str] = set()
    counted: dict[str, int] = {}
    for game in games:
        if compare_game(game, ticks_of(game, args), off, ran):
            return 1
        if plays_input(game) and compare_shown(game, OUT / f"{game}-ours.input.log", OUT / f"{game}-original.input.log"):
            return 1
        if any(o.type == SAVE_ORDER for o in game_orders(game)) and compare_saves(game):
            return 1
        counted = read_calls(OUT / f"{game}.calls.tsv")
    if len(games) > 1:
        print(f"replay: the games called {len(ran)} of the {len(counted)} in all")
    return 0


def cmd_crossed(args: argparse.Namespace) -> int:
    """The games saved by the last check (save, savelc), each loaded by the
    other side in a game of its own: ours loads the original's, the
    original ours, and the original its own. From the load on the first two
    must agree with the third, and the third with the load in that check, but
    for the generator no save holds (random2)."""
    off_list = originals_list()
    games = [args.game] if args.game else ["save", "savelc"]
    sides = {"ours loads the original's save": (True, "original"), "the original loads ours": (False, "ours"),
             "the original loads its own": (False, "original")}

    def one(job: tuple[str, str]) -> list[trace.Tick]:
        game, what = job
        ours, side = sides[what]
        _local.name = f"{game}-crossed-{'ours' if ours else 'original'}-{side}"
        path = OUT / f"{_local.name}.trace"
        play(game, path, ticks_of(game, args), None if ours else off_list,
             [o for o in game_orders(game) if o.type == LOAD_ORDER],
             calls=OUT / f"{_local.name}.calls.tsv" if ours else None, save=saved(game, side) / "replay.sav")
        return after_load(path)

    jobs = [(game, what) for game in games for what in sides]
    with ThreadPoolExecutor(max_workers=args.jobs or len(jobs)) as pool:
        ticks = dict(zip(jobs, pool.map(one, jobs)))
    bad = 0
    for (game, what), a in ticks.items():
        own = what == "the original loads its own"
        b = after_load(OUT / f"{game}.original.trace") if own else ticks[game, "the original loads its own"]
        if own:
            a, b = ([t._replace(random2=0) for t in x]
                    for x in (a, b))
        n = min(len(a), len(b))
        d = trace.first_difference(a[:n], b[:n]) if n else (0, ["no game after the load"])
        bad += d is not None
        print(f"replay: {game}: {what}: " + (f"FAILED: differ {d[0]} ticks after it: {'; '.join(d[1][:6])}" if d
                                             else f"agree over {n} ticks after it"))
    return 1 if bad else 0


def after_load(path: Path) -> list[trace.Tick]:
    """The ticks of a trace's game that was loaded."""
    games = trace.games(trace.load(path))
    return games[-1] if len(games) > 1 else []


def compare_game(game: str, ticks: int, off: list[str], ran: set[str]) -> int:
    """A game's two traces, with ours and with the original's; 1 if they
    differ. The functions it called are added to RAN."""
    ours, orig = OUT / f"{game}.ours.trace", OUT / f"{game}.original.trace"
    orders = game_orders(game)
    calls = OUT / f"{game}.calls.tsv"
    a, b = trace.games(trace.load(ours)), trace.games(trace.load(orig))
    for path, some in ((ours, a), (orig, b)):
        if not some:
            raise ReplayError(f"{game}: not one tick in {path}: nothing was compared")
    # a load sets the counter back: a game of its own to trace.games
    parts = PLAYED.get(game, 1) + sum(1 for o in orders if o.type == LOAD_ORDER)
    if len(a) < parts or len(b) < parts:
        raise ReplayError(f"{game}: a trace without the loaded game: {len(a)} and {len(b)} parts,"
                          f" not {parts}")
    lengths = [len(g) for g in a[-parts:-1]], [len(g) for g in b[-parts:-1]]
    if lengths[0] != lengths[1]:
        print(f"replay: {game}: loaded after {lengths[0]} ticks with ours, {lengths[1]} without")
        return 1
    ga = [t for g in a[-parts:] for t in g][:ticks]
    gb = [t for g in b[-parts:] for t in g][:ticks]
    d = trace.first_difference(ga, gb)
    if d:
        i, what = d
        print(f"replay: {game}: differ at game tick {i}, with {len(off)} functions the"
              f" original's:\n  ours:     {ga[i - 1]}\n  original: {gb[i - 1]}")
        for w in what:
            print(f"  {w} (ours / original)")
        return 1
    print(f"replay: {game}: agree over {min(len(ga), len(gb))} ticks and {len(orders)} orders,"
          f" with {len(off)} functions the original's in one (all but the fixes)")
    counted = read_calls(calls) if calls.exists() else {}
    called = {name for name, n in counted.items() if n}
    ran |= called
    print(f"replay: {game}: the game called {len(called)} of the {len(counted)}"
          f" ({calls}: the calls to each)")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("play")
    s.add_argument("trace")
    s.add_argument("--game", choices=GAMES, default="skirmish")
    s.add_argument("--ticks", type=int)
    s.add_argument("--hooks-off", metavar="NAMES", type=names.old_list)
    s.add_argument("--orders", metavar="TSV")
    s.add_argument("--calls", metavar="TSV")
    s.add_argument("--speed", type=int, default=1, metavar="N")
    s.add_argument("--window", action="store_true")
    s = sub.add_parser("check")
    s.add_argument("--speed", type=int, default=CHECK_SPEED, metavar="N")
    s.add_argument("--game", choices=GAMES)
    s.add_argument("--jobs", type=int, default=0, metavar="N")
    s.add_argument("--window", action="store_true")
    s.add_argument("--ticks", type=int)
    s = sub.add_parser("crossed")
    s.add_argument("--speed", type=int, default=CHECK_SPEED, metavar="N")
    s.add_argument("--game", choices=("save", "savelc"))
    s.add_argument("--jobs", type=int, default=0, metavar="N")
    s.add_argument("--window", action="store_true")
    s.add_argument("--ticks", type=int)
    s = sub.add_parser("record")
    s.add_argument("trace")
    s.add_argument("orders")
    s.add_argument("--ticks", type=int)
    s = sub.add_parser("orders")
    s.add_argument("orders")
    args = ap.parse_args()
    SPEED[0] = getattr(args, "speed", 1)
    if getattr(args, "window", False):
        START_ARGS.append("--window")
    try:
        if args.cmd in ("play", "check", "crossed", "record") and (old := which.old_hook()):
            raise ReplayError(old)
        return {"play": cmd_play, "check": cmd_check, "crossed": cmd_crossed, "record": cmd_record,
                "orders": cmd_orders}[args.cmd](args)
    except ReplayError as e:
        print(f"replay: {e}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
