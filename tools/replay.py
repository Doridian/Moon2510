#!/usr/bin/env python3
"""The replay harness (docs/HOOK.md, "Probes"): the same game played with
our functions and without, tick for tick.

  replay.py play TRACE [--game G] [--ticks N] [--hooks-off NAMES] [--orders TSV] [--calls TSV]
                    the game through the hook DLL with its probes on, a new
                    player, game G (below), until N world ticks are in TRACE;
                    then the game is stopped. --orders: the orders in TSV
                    given by tick (default none); --calls: each of ours's
                    calls counted into TSV (docs/HOOK.md)
  replay.py check [--game G] [--ticks N] [--jobs N]
                    play each game (or G) twice, with its orders: once with
                    every function of config/hooks.tsv ours, once with all
                    but the fixes the original's; the two traces must agree
                    (tools/trace.py diff). The run with ours counts the calls
                    to ours (build/replay/<game>.calls.tsv): how many the
                    game ran. The runs play side by side, N at a time
                    (default all), each a run.py instance of its own
                    (E2150_RUN, tools/run.py)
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
  mission   the campaign's base, then its mission 0, chosen at a tick by
            config/replay/mission.tsv's order (docs/HOOK.md, "Orders"); the
            trace holds both levels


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
import os
import shutil
import subprocess
import threading
from concurrent.futures import ThreadPoolExecutor
import sys
import time
import struct
from collections.abc import Callable
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
import trace  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
RUN_PY = ROOT / "tools" / "run.py"
OUT = ROOT / "build" / "replay"
HOOKS = ROOT / "config" / "hooks.tsv"
ORDERS = ROOT / "config" / "replay"     # <game>.tsv: a game's orders, if it has any
TICKS = 2400            # two minutes of game time
TICK_RATE = 20
# how many times as fast the game's time runs (run.py start --speed): set
# from --speed
SPEED = [1]
CHECK_SPEED = 4
# more of run.py start's arguments (tools/frames.py's)
START_ARGS: list[str] = []

# (dx, dy) from the top left corner, for the 1024x768 screen run.py sets up
NEW_PLAYER = (186, 209)         # the players screen: the new player's name
STARTING = (359, 209)           # skirmish setup: the button opening the starting conditions
MAP_DEFAULT = (-72, 13)         # from it: the list's first, the map's own
START = (330, 312)              # the button starting the game

# In the game, from where the cursor is when the map comes up (the corner
# would scroll the map): the vehicle, then the ground to send it to.
VEHICLE = (31, -67)
GROUND = (-112, -61)
HOLD = "0.25"                   # DirectInput misses a quicker click

# The setup the menus are driven to, as a run's first tick shows it. The
# skirmish: the first map's races (player 0 ED, player 1 UCS), cells and
# objects; the menu's own starting conditions draw the races, which can come
# out the same, and leave out the bases (61 objects). The campaign: its
# base's three players, cells and objects
SETUP = {
    "skirmish": "players=0:2,1:1 cells=0,0-24,24 objects=116:21f642b5",
    "lc": "players=1:1,2:2,3:3 cells=0,40-16,60 objects=286:b7fd1fd2",
    "tutorial": "players=1:1,3:3 cells=0,0-40,40 objects=133:96aef8fc",
    "mission": "players=1:1,2:2,3:3 cells=0,40-16,60 objects=286:b7fd1fd2",
}
GAMES = tuple(SETUP)
START_NEW = (187, 59)           # a campaign's menu: Start new game
TUTORIAL = (187, 117)           # and Tutorial
PAUSED = 8                      # seconds without a tick: a briefing is up
MENU_SETTLE = 15                # seconds from the menu showing until it takes input reliably
ATTEMPTS = 3

# Parts of the screen, as magick's crop takes them: what a key or a click
# changes. Nothing in them moves but the cursor, some 160 pixels of it
PANEL = "340x470+120+75"        # every menu's left part
NAME = "100x16+152+324"         # the players screen: where the new player's name starts
CONDITIONS = "148x15+413+327"   # skirmish setup: the starting conditions chosen,
CONDITIONS_LIST = "160x100+412+350"     # and their list, open
CURSOR = 400                    # pixels: a change that's more than the cursor's
SHOWN = 30                      # seconds to wait for a change before trying again

ORDERS_MAGIC = b"E2OR"
ORDERS_VERSION = 2
ORDER = struct.Struct("<IHH20sHH")  # hook/orders.h: OrderRecord
UNIT = struct.Struct("<HH")         # UnitRef
NO_CELL = 0xFFFF
PARAMS = 0x14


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
        if out and order.tick < out[-1].tick:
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
    """A file of this thread's run in build/replay/ (screenshots, orders)."""
    return OUT / (f"{instance()}.{name}" if instance() else name)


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
    that was lost leaves nothing to see but that the name doesn't come."""
    at(*NEW_PLAYER)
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
    """The setup at the first traced tick of the game in the trace."""
    gs = trace.games(trace.load(path))
    if not gs:
        raise ReplayError(f"{path}: no game traced")
    return gs[-1][0].start()


def play(game: str, path: Path, ticks: int, hooks_off: str | None,
         orders: list[Order] | None = None, record: Path | None = None,
         calls: Path | None = None) -> None:
    """play_once, again while the menus set up another game."""
    for attempt in range(1, ATTEMPTS + 1):
        try:
            play_once(game, path, ticks, hooks_off, orders, record, calls)
            return
        except SetupError as e:
            screen = scratch(f"attempt{attempt}.png")
            if scratch("look.png").exists():
                shutil.copyfile(scratch("look.png"), screen)
                print(f"replay: {game}: the screen as attempt {attempt} failed: {screen}")
            if attempt == ATTEMPTS:
                raise SetupError(f"{game}: wrong {ATTEMPTS} times over, the last: {e.args[0]}")
            print(f"replay: {e}; again ({attempt + 1} of {ATTEMPTS})")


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


def play_once(game: str, path: Path, ticks: int, hooks_off: str | None,
              orders: list[Order] | None = None, record: Path | None = None,
              calls: Path | None = None) -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    shot = scratch("shot.png")
    path.unlink(missing_ok=True)
    _counters.pop(path, None)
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
    start += START_ARGS
    run(*start)
    try:
        check_hook_log(hooks_off)
        # the main menu: the screen stops being black
        for _ in range(90):
            if brightness(shot) > 0:
                break
            time.sleep(2)
        else:
            raise ReplayError(f"no menu after three minutes ({shot})")
        time.sleep(MENU_SETTLE)
        if game == "skirmish":
            skirmish_menus()
        else:
            campaign_menus("l", TUTORIAL if game == "tutorial" else START_NEW)
        deadline = time.monotonic() + 180
        while records(path) < 1:            # the map is up
            if time.monotonic() > deadline:
                brightness(shot)
                # a click missed: the menus are still up
                raise SetupError(f"no game after three minutes ({shot}, {scratch('setup.png')})")
            time.sleep(1)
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
        while (n := records(path)) < ticks:
            now = time.monotonic()
            if n != last:
                last, last_change = n, now
            elif game != "skirmish" and now - last_change > PAUSED and closed < 20:
                run("key", "Return")        # a briefing: closed
                closed += 1
                last_change = now
            if now > deadline or (n and now - last_change > 60):
                brightness(shot)
                raise ReplayError(f"{n} of {ticks} ticks traced ({shot}, {scratch('setup.png')})")
            time.sleep(2)
    finally:
        run("stop")
    print(f"replay: {path}: {records(path)} ticks")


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
    log = ROOT / "build" / (f"run-{instance()}" if instance() else "run") / "hook.log"
    for line in log.read_text(errors="replace").splitlines():
        words = line.split()
        if line.startswith("hook: ") and line.endswith("functions ours") and len(words) >= 5:
            if int(words[1]) != want:
                raise ReplayError(f"{log}: {words[1]} functions ours, not {want}")
            return
    raise ReplayError(f"{log}: no count of the functions made ours")


def cmd_play(args: argparse.Namespace) -> int:
    orders = read_tsv(Path(args.orders)) if args.orders else None
    calls = Path(args.calls).resolve() if args.calls else None
    play(args.game, Path(args.trace).resolve(), args.ticks, args.hooks_off, orders, calls=calls)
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
    play("skirmish", Path(args.trace).resolve(), args.ticks, None, record=out)
    for o in read_orders(out):
        print(tsv_line(o))
    return 0


def cmd_orders(args: argparse.Namespace) -> int:
    for o in read_orders(Path(args.orders)):
        print(tsv_line(o))
    return 0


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
            play(game, OUT / f"{game}.ours.trace", args.ticks, None, orders,
                 calls=OUT / f"{game}.calls.tsv")
        else:
            play(game, OUT / f"{game}.original.trace", args.ticks, off_list, orders)

    with ThreadPoolExecutor(max_workers=args.jobs or len(runs)) as pool:
        for f in [pool.submit(one, job) for job in runs]:
            f.result()
    ran: set[str] = set()
    counted: dict[str, int] = {}
    for game in games:
        if compare_game(game, args.ticks, off, ran):
            return 1
        counted = read_calls(OUT / f"{game}.calls.tsv")
    if len(games) > 1:
        print(f"replay: the games called {len(ran)} of the {len(counted)} in all")
    return 0


def compare_game(game: str, ticks: int, off: list[str], ran: set[str]) -> int:
    """A game's two traces, with ours and with the original's; 1 if they
    differ. The functions it called are added to RAN."""
    ours, orig = OUT / f"{game}.ours.trace", OUT / f"{game}.original.trace"
    orders = game_orders(game)
    calls = OUT / f"{game}.calls.tsv"
    a, b = trace.games(trace.load(ours)), trace.games(trace.load(orig))
    if not a or not b:
        raise ReplayError("no game in a trace")
    ga, gb = a[-1][:ticks], b[-1][:ticks]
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
    print(f"replay: {game}: the game called {len(called)} of the {len(counted)} through their"
          f" address ({calls}: the calls to each)")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("play")
    s.add_argument("trace")
    s.add_argument("--game", choices=GAMES, default="skirmish")
    s.add_argument("--ticks", type=int, default=TICKS)
    s.add_argument("--hooks-off", metavar="NAMES")
    s.add_argument("--orders", metavar="TSV")
    s.add_argument("--calls", metavar="TSV")
    s.add_argument("--speed", type=int, default=1, metavar="N")
    s = sub.add_parser("check")
    s.add_argument("--speed", type=int, default=CHECK_SPEED, metavar="N")
    s.add_argument("--game", choices=GAMES)
    s.add_argument("--jobs", type=int, default=0, metavar="N")
    s.add_argument("--ticks", type=int, default=TICKS)
    s = sub.add_parser("record")
    s.add_argument("trace")
    s.add_argument("orders")
    s.add_argument("--ticks", type=int, default=TICKS)
    s = sub.add_parser("orders")
    s.add_argument("orders")
    args = ap.parse_args()
    SPEED[0] = getattr(args, "speed", 1)
    try:
        return {"play": cmd_play, "check": cmd_check, "record": cmd_record,
                "orders": cmd_orders}[args.cmd](args)
    except ReplayError as e:
        print(f"replay: {e}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
