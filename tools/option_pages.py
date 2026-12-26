"""The options for the display, used as a player uses them.

  option_pages.py [--size WxH,...] [--shots DIR] [--card] [--only PART,...]

The native harness program (tools/port.py link --harness) on a
hidden display of each size, without sound, with a player's directory of its own. The
controls are clicked with the display's mouse and typed into with its keys; what a page
has is asked of the harness (port/harness/pages.cpp). The parts:

- menu: the main menu's options: every setting changed, kept, there again after a new start
- back: a changed size goes back by itself after 15 seconds, and after a no at once
- line: what's asked for on the command's line counts for that run and isn't saved
- nonsense: a settings file with values that can't be
- game: every setting changed in a skirmish, back by itself, saved and loaded
- campaign: the same in a campaign's first mission
- keys: the search among the keys, by name and by pressing one; keys given, kept, and as at first
- network: two programs in a network game, of which one changes its display: whether the other
  is held up, and whether their worlds stay the same

--card: on the graphics card in gamescope, which Vulkan needs; without it only
OpenGL is tried.
"""
from __future__ import annotations

import argparse
import os
import re
import shutil
import signal
import subprocess
import sys
import tempfile
import threading
import time
from collections.abc import Callable
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import net_pages  # noqa: E402
import netplay  # noqa: E402
import port_replay  # noqa: E402
import game as which  # noqa: E402

(OPTIONS, RESOLUTION, WHOLE_SCREEN, FRAME_LIMIT, RENDERER, ANTI_ALIASING, TEXTURE_FILTERING, TEXTURE_DETAIL,
 DISPLAY_SAID, KEY_SEARCH, KEYS_SAID, KEY_BY_PRESSING) = range(0x5d0, 0x5dc)
OK, CANCEL, YES, NO = 1, 2, 6, 7
NAMES, KEYS, FIRST_KEYS = 0x537, 0x51b, 0x538
KEYS_TAB = 3
SAVED_GAMES = 0x559
BACK_AFTER = 15                                 # seconds
OUT = which.THIS.build / "option_pages"
Bad = net_pages.Bad


class Alone:
    """The program by itself, as a player starts it."""

    def __init__(self, size: str, card: bool, pipe: Path, arguments: list[str], user: Path) -> None:
        self.size, self.card, self.log = size, card, user.parent / "log.txt"
        self.screen: subprocess.Popen[bytes] | None = None
        path = which.THIS.build / "port" / "g++" / "moon2510-harness"
        if not path.exists():
            raise Bad(f"no {path}: tools/port.py link --harness")
        self.display = "" if card else self.start_screen()
        e = {**os.environ, "DISPLAY": self.display, "WAYLAND_DISPLAY": "", "SDL_VIDEO_DRIVER": "x11", "MOON_USER": str(user),
             "MOON_GO_ON": "1", "MOON_PAGES": str(pipe), "MOON_VULKAN_CHECK": "1", "DISABLE_GAMESCOPE_WSI": "1",
             "E2150_HOOK_LOG": str(user.parent / "hook.log")}
        command = ["nice", "-n", "10", str(path), "--install", str(which.THIS.orig), *arguments]
        if card:
            for screen in ("DISPLAY", "WAYLAND_DISPLAY"):       # it has none of ours
                e.pop(screen)
            command = [*port_replay.on_the_card(*size.split("x")), *command]
        else:
            # (and no Vulkan: a card's driver may draw on Xvfb, too)
            e |= {"VK_DRIVER_FILES": os.devnull, "LIBGL_ALWAYS_SOFTWARE": "1", "__GLX_VENDOR_LIBRARY_NAME": "mesa", "LP_NUM_THREADS": "2"}
        with open(self.log, "ab") as log:
            self.process = subprocess.Popen(command, env=e, stdin=subprocess.DEVNULL, stdout=log, stderr=log,
                                            start_new_session=True)
        for _ in range(100 if card else 0):
            if display := port_replay.display_of(self.process.pid, path):
                self.display = display
                break
            time.sleep(0.2)
        if not self.display:
            self.stop()
            raise Bad("gamescope made no display")

    def start_screen(self) -> str:
        r, w = os.pipe()
        self.screen = subprocess.Popen(["Xvfb", "-r", "-displayfd", str(w), "-screen", "0", f"{self.size}x24",
                                        "-extension", "RANDR", "-nolisten", "tcp"], pass_fds=(w,), stdout=subprocess.DEVNULL,
                                       stderr=subprocess.DEVNULL)
        os.close(w)
        with os.fdopen(r) as f:
            return f":{f.readline().strip()}"

    def check(self) -> None:
        if self.process.poll() is not None:
            last = self.log.read_text(errors="replace").strip().splitlines()[-4:]
            raise Bad(f"the program ended ({self.process.returncode}, {self.log}): " + " / ".join(last))

    def picture(self, path: Path) -> None:
        path.parent.mkdir(parents=True, exist_ok=True)
        if self.card:
            port_replay.window_picture(self.display, str(path))
            return
        subprocess.run(["import", "-window", "root", str(path)], env={**os.environ, "DISPLAY": self.display}, check=False)

    def stop(self) -> None:
        # (each by its own number alone: gamescope's display goes with it, and the program with that)
        for process in (self.process, self.screen):
            if process and process.poll() is None:
                process.terminate()
                try:
                    process.wait(10)
                except subprocess.TimeoutExpired:
                    process.kill()


class Player(net_pages.Menu):
    """A player with the options, on a display of this size."""

    def __init__(self, size: str, card: bool, shots: Path | None, name: str = "") -> None:
        self.size, self.card, self.shots = size, card, shots
        self.name, self.speed = size + name, 0.0
        self.has_briefings = False
        self.program: Alone | netplay.Program | None = None
        self.directory = OUT / self.name
        shutil.rmtree(self.directory, ignore_errors=True)
        self.user = self.directory / "user"
        self.user.mkdir(parents=True)
        self.pipe = self.directory / "pages"
        for path in (self.pipe, Path(f"{self.pipe}.said")):
            os.mkfifo(path, 0o600)
        self.asks = os.open(self.pipe, os.O_RDWR)
        self.says = os.open(f"{self.pipe}.said", os.O_RDWR | os.O_NONBLOCK)

    def start(self, *arguments: str) -> None:
        self.speed = 0.0
        self.program = Alone(self.size, self.card, self.pipe, list(arguments), self.user)
        self.wait("the menu", lambda: self.ask("page") != "-", 180)
        time.sleep(3)                   # (it slides in)

    def stop(self) -> None:
        if self.program:
            self.program.stop()
        while True:                     # (what it said last)
            try:
                os.read(self.says, 4096)
            except BlockingIOError:
                break

    def settings(self) -> dict[str, str]:
        """The port's own part of the settings file."""
        text = (self.user / "moon2510.ini").read_text(errors="replace")
        part = re.search(r"^\[[^\]\n]*\\Moon2510\]\n(.*?)(?=^\[|\Z)", text, re.M | re.S)
        return dict(line.split("=", 1) for line in (part[1] if part else "").splitlines() if "=" in line)

    def chosen(self, control: int) -> str:
        """The text of the line a box has, or whether a check box is on."""
        return self.ask(f"box chosen {control}").partition(" ")[2] or self.ask(f"box chosen {control}")

    def lines(self, control: int) -> int:
        return int(self.ask(f"box lines {control}"))

    def choose(self, control: int, line: int) -> str:
        """A line of a box, by its button and a click on the line: its text."""
        self.click(control, "box")
        self.click(line, f"box line {control}")
        def chosen() -> tuple[str, str, str]:
            return self.ask(f"box chosen {control}").partition(" ")
        self.wait(f"line {line} of {control:#x} chosen", lambda: chosen()[0] == str(line), 5)
        return chosen()[2]

    def choose_text(self, control: int, text: str) -> None:
        """The line that starts so."""
        for line in range(self.lines(control)):
            self.click(control, "box") if not line else None
            if self.ask(f"box line text {control} {line}").startswith(text):
                self.click(line, f"box line {control}")
                break
        self.wait(f"{text!r} chosen in {control:#x}", lambda: self.chosen(control).startswith(text), 5)

    def open(self) -> None:
        self.click(OPTIONS)
        self.wait("the options", lambda: self.ask(f"box {RESOLUTION}") != "-", 10)
        time.sleep(1.5)

    def ask_tabs(self) -> int:
        """How many pages the options have: more in a network game."""
        self.ask("options")
        self.wait("the options", lambda: self.ask("box tab 0") != "-", 10)
        count = next(n for n in range(20) if self.ask(f"box tab {n}") == "-")
        self.click(CANCEL, "box")
        time.sleep(0.5)
        return count

    def display(self) -> str:
        return self.ask("display")

    def picture(self) -> list[str]:
        """The display without the window's inside where nobody makes a window fill the
        screen: Xvfb has no window manager, gamescope is one."""
        words = self.display().split()
        return words if self.card else words[:1] + words[2:]

    def changed(self, what: str, there: Callable[[str], bool], seconds: int = 20) -> None:
        """Waits until the display is so."""
        self.wait(what, lambda: there(self.display()), seconds)
        self.speed = 0.0                # (the pointer's, by the picture's size)
        time.sleep(1)


# --- the parts ---------------------------------------------------------------------------------


def expect(player: Player, what: str, found: object, wanted: object) -> None:
    if found != wanted:
        player.shot("stuck")
        raise Bad(f"{what}: {found!r}, not {wanted!r}")


def said(text: str) -> None:
    print(f"option_pages: {text}", flush=True)


def question(player: Player) -> bool:
    return player.ask(f"box {YES}") != "-"


def part_menu(player: Player) -> None:
    player.start()
    player.shot("menu")
    began = player.display()
    said(f"{player.size}: begins as {began}")
    if not began.endswith("vulkan" if player.card else "opengl"):
        raise Bad("a new player has Vulkan on a graphics card, and OpenGL without one")
    if player.card:                     # the other one, for this run: there's something to change then
        player.stop()
        player.start("--renderer", "opengl")
    player.open()
    if not player.chosen(FRAME_LIMIT).startswith("Automatic ("):
        raise Bad(f"a new player has the frame rate {player.chosen(FRAME_LIMIT)}")
    player.shot("display")
    player.click(RESOLUTION, "box")
    time.sleep(0.5)
    player.shot("sizes")
    player.click(RESOLUTION, "box")
    if player.card:
        player.choose_text(RENDERER, "Vulkan")
        player.choose_text(ANTI_ALIASING, "4x")
        player.choose_text(TEXTURE_FILTERING, "16x")
        player.choose(TEXTURE_DETAIL, 1)
    player.choose_text(FRAME_LIMIT, "120")
    player.choose_text(RESOLUTION, "800 x 600")
    player.click(WHOLE_SCREEN, "box")
    player.shot("chosen")
    player.click(OK, "box")
    wanted = "vulkan" if player.card else "opengl"
    player.changed("the new display", lambda now: now.startswith("800x600 ") and now.endswith(f"whole {wanted}"))
    player.wait("the question", lambda: question(player), 10)
    player.shot("question")
    if "Size" in player.settings():
        raise Bad("the size is saved before the player has said so")
    player.click(YES, "box")
    time.sleep(1)
    player.shot("kept")
    now = player.picture()
    expected = {"Size": '"800x600"', "FullScreen": "1", "Frames": "120"}
    if player.card:
        expected |= {"Renderer": '"vulkan"', "AntiAliasing": "4", "TextureFiltering": "16", "TextureDetail": "1"}
    expect(player, "the settings file", player.settings(), expected)
    player.stop()
    player.start()
    expect(player, "after a new start", player.picture(), now)
    player.open()
    shown = [player.chosen(c) for c in (RESOLUTION, WHOLE_SCREEN, FRAME_LIMIT, RENDERER, ANTI_ALIASING, TEXTURE_FILTERING)]
    expect(player, "the page after a new start", shown, ["800 x 600", "1", "120 fps",
           *(["Vulkan", "4x", "16x"] if player.card else ["OpenGL", "Off", "Normal"])])
    player.shot("after-start")
    # Nothing changed: nothing happens
    player.click(OK, "box")
    time.sleep(1)
    if question(player):
        raise Bad("it asks although nothing was changed")
    # And back to what it was, by the list's first line
    player.open()
    player.choose(RESOLUTION, 0)
    player.click(WHOLE_SCREEN, "box")
    player.click(OK, "box")
    player.changed("the first size", lambda now: now.split()[0] == began.split()[0] and " window " in now)
    player.click(YES, "box")
    time.sleep(1)
    expect(player, "the settings file's size", player.settings()["Size"], '"fit"')
    player.stop()
    said(f"{player.size}: every setting is changed at once, saved, and there after a new start")


def part_back(player: Player) -> None:
    player.start()
    before, had = player.display(), player.settings()
    player.open()
    player.choose_text(RESOLUTION, "800 x 600")
    player.click(WHOLE_SCREEN, "box")
    player.click(OK, "box")
    began = time.monotonic()
    player.changed("the new display", lambda now: now.startswith("800x600 ") and " whole " in now)
    time.sleep(5)
    player.shot("counting")
    player.changed("the display before", lambda now: now == before, 30)
    took = time.monotonic() - began
    if not BACK_AFTER - 1 < took < BACK_AFTER + 6:
        raise Bad(f"it went back after {took:.0f} seconds")
    player.shot("back")
    if question(player):
        raise Bad("the question is still there")
    player.open()
    player.choose_text(RESOLUTION, "800 x 600")
    player.click(OK, "box")
    player.changed("the new display", lambda now: now.startswith("800x600 "))
    player.click(NO, "box")
    player.changed("the display before, after a no", lambda now: now == before, 5)
    expect(player, "the settings file", player.settings(), had)
    player.stop()
    said(f"{player.size}: it goes back by itself after {took:.0f} seconds, and after a no")


def part_line(player: Player) -> None:
    ini = player.user / "moon2510.ini"
    root = re.search(r"^\[([^\]\n]*)\\Moon2510\]", ini.read_text(errors="replace"), re.M) if ini.exists() else None
    if root:
        player.start()                  # (as the part before has left it)
        player.stop()
    had = player.settings() if ini.exists() else {}
    player.start("--size", "640x480", "--frames", "100", "--texture-filtering", "8")
    if not player.display().startswith("640x480 "):
        raise Bad(f"--size isn't heeded: {player.display()}")
    player.open()
    expect(player, "the page", [player.chosen(RESOLUTION), player.chosen(FRAME_LIMIT)], ["640 x 480", "100 fps"])
    player.choose_text(FRAME_LIMIT, "60")
    player.click(OK, "box")
    time.sleep(1)
    expect(player, "the settings file", player.settings(), {**had, "Frames": "60"})
    player.stop()
    player.start()
    if player.display().startswith("640x480 "):
        raise Bad("--size was kept for the next time")
    player.stop()
    said(f"{player.size}: the command's line counts for one run")


NONSENSE = {
    "Size": ['"1x1"', '"99999x99999"', '"7680x4320"', '"wide"', "7", '""'],
    "FullScreen": ["7", '"yes"', '""'],
    "Frames": ["7", "100000", '"fast"'],
    "Renderer": ['"glide"', "3", '""'],
    "AntiAliasing": ["3", "4000000000", '"much"'],
    "TextureFiltering": ["5", "17", '"all"'],
    "TextureDetail": ["9", '"full"'],
}


def part_nonsense(player: Player) -> None:
    ini = player.user / "moon2510.ini"
    if not ini.exists():
        player.start()
        player.stop()
    text = ini.read_text(errors="replace")
    # The game's own part's name is in the executable: it's one of those that the first start made
    found = re.search(r"^\[([^\]\n]*)\\Graphics\\Default\]", text, re.M)
    if not found:
        raise Bad("the settings file has no part for the graphics")
    good = re.sub(r"^\[[^\]\n]*\\Moon2510\]\n(.*?)(?=^\[|\Z)", "", text, flags=re.M | re.S)
    ini.write_text(good)
    player.start()
    usual = player.display()
    player.open()
    limit = player.chosen(FRAME_LIMIT)  # by the monitor, whatever that has
    player.stop()
    for turn in range(max(map(len, NONSENSE.values()))):
        lines = [f"{name}={values[turn % len(values)]}\n" for name, values in NONSENSE.items()]
        ini.write_text(good + f"[{found[1]}\\Moon2510]\n" + "".join(lines) + "a line that's none\n=\n[\n\0\n")
        player.start()
        expect(player, f"with {lines}", player.display(), usual)
        player.open()
        shown = [player.chosen(c) for c in (WHOLE_SCREEN, FRAME_LIMIT, RENDERER, ANTI_ALIASING, TEXTURE_FILTERING)]
        expect(player, f"the page with {lines}", shown, ["0", limit, "Vulkan" if player.card else "OpenGL", "Off", "Normal"])
        player.stop()
    ini.write_text(good)
    said(f"{player.size}: settings that can't be are as if they weren't there")


# --- in a game ---------------------------------------------------------------------------------


NEW_PLAYER, SKIRMISH_START = 0x4d9, 0x109


def start_game(player: Player, key: str, button: int | str) -> None:
    """From the main menu to a game, as a new player."""
    player.input("key", key)
    time.sleep(3)
    player.click(NEW_PLAYER)
    player.input("type", "--delay", "120", "Tester")
    player.input("key", "Return")
    time.sleep(3)
    player.shot("before-game")
    player.click(button) if isinstance(button, int) else player.input("key", button)
    player.wait("the game", lambda: player.ask("page") == "-" and int(player.ask("ticks").split()[0]) > 0, 180)
    last, still = 0, 0
    while still < 5:                    # it goes on, once a briefing that has it wait is closed
        time.sleep(1.5)
        now, paused = (int(n) for n in player.ask("ticks").split())
        if paused or now == last:
            player.input("key", "Return")
            still = 0
        last, still = now, still + 1
    player.speed = 0.0


def goes_on(player: Player) -> None:
    """The world goes on after the options, which have it wait. (A mission's briefing
    does too, and can come at any time: it's closed.)"""
    before = int(player.ask("ticks").split()[0])

    def later() -> bool:
        now, paused = (int(n) for n in player.ask("ticks").split())
        if paused and player.has_briefings:
            time.sleep(1.5)
            if player.ask("ticks").endswith(" 1"):
                player.input("key", "Return")
        return now > before + 20
    player.wait("the game to go on", later, 30)


def open_tab(player: Player, tab: int, control: int) -> None:
    """The options of the game, at one of their pages."""
    player.ask("options")
    player.wait("the options", lambda: player.ask("box tab 0") != "-", 10)
    time.sleep(1)
    player.click(tab, "box tab")
    player.wait("the page", lambda: player.ask(f"box {control}") != "-", 5)


def part_game(player: Player) -> None:
    """The page in a skirmish: each setting changed, kept, gone back, saved and loaded."""
    player.start()
    start_game(player, "s", SKIRMISH_START)
    in_game(player, "skirmish")
    player.stop()


def part_campaign(player: Player) -> None:
    """The same in a campaign's mission, whose briefings are closed first."""
    player.start()
    start_game(player, "l", "s")
    player.has_briefings = True
    in_game(player, "campaign")
    player.stop()


def in_game(player: Player, name: str) -> None:
    began = player.display()
    player.shot(f"{name}")
    video = 6
    steps: list[tuple[int, str]] = [(FRAME_LIMIT, "120")]
    if player.card:
        steps += [(RENDERER, "Vulkan"), (ANTI_ALIASING, "4x"), (TEXTURE_FILTERING, "16x"), (TEXTURE_DETAIL, "High"),
                  (ANTI_ALIASING, "8x"), (ANTI_ALIASING, "Off"), (RENDERER, "OpenGL"), (RENDERER, "Vulkan")]
    for control, text in steps:
        open_tab(player, video, RESOLUTION)
        player.shot(f"{name}-video")
        player.choose_text(control, text)
        player.click(OK, "box")
        time.sleep(1.5)
        if question(player):
            player.shot(f"{name}-question")
            player.click(YES, "box")
        goes_on(player)
        player.shot(f"{name}-{control:x}-{text}")
        open_tab(player, video, RESOLUTION)
        expect(player, "the page again", player.chosen(control).startswith(text), True)
        player.click(CANCEL, "box")
        goes_on(player)
    before = player.display()
    # Another size, over the whole screen, and back by itself
    open_tab(player, video, RESOLUTION)
    player.choose_text(RESOLUTION, "1024 x 768" if not before.startswith("1024x768 ") else "800 x 600")
    player.click(WHOLE_SCREEN, "box")
    player.click(OK, "box")
    player.changed("the new display", lambda now: now != before)
    time.sleep(3)
    player.shot(f"{name}-counting")
    player.changed("the display before", lambda now: now == before, 30)
    goes_on(player)
    player.shot(f"{name}-back")
    # Kept
    open_tab(player, video, RESOLUTION)
    player.choose_text(RESOLUTION, "1024 x 768" if not before.startswith("1024x768 ") else "800 x 600")
    player.click(OK, "box")
    player.changed("the new display", lambda now: now != before)
    player.click(YES, "box")
    goes_on(player)
    kept = player.display()
    player.shot(f"{name}-kept")
    # Saved and loaded in it
    press(player, "F1", "Alt_L")
    time.sleep(2)
    saved = int(player.ask("ticks").split()[0])
    goes_on(player)
    press(player, "F3", "Alt_L")
    player.wait("the saved games", lambda: player.ask(f"box {SAVED_GAMES}") != "-", 10)
    time.sleep(1)
    player.shot(f"{name}-saves")
    player.click(0, f"box line {SAVED_GAMES}")
    player.input("key", "Return")
    player.wait("the saved game", lambda: int(player.ask("ticks").split()[0]) <= saved, 60)
    goes_on(player)
    expect(player, "the display after loading", player.display(), kept)
    player.shot(f"{name}-loaded")
    said(f"{player.size}: {name}: every setting changed in the game, {began} to {kept}, back by itself, saved and loaded")


class Watch(threading.Thread):
    """How long another player's world stands still at the most, looked at all the time."""

    def __init__(self, player: Player) -> None:
        super().__init__(daemon=True)
        self.player, self.longest, self.ends, self.wrong = player, 0.0, False, ""

    def run(self) -> None:
        last, since = "", time.monotonic()
        while not self.ends:
            try:
                tick = self.player.ask("ticks")
            except (Bad, netplay.Failed) as e:
                self.wrong = str(e)
                return
            now = time.monotonic()
            self.longest = max(self.longest, now - since)
            if tick != last:
                last, since = tick, now
            time.sleep(0.02)

    def said(self) -> float:
        """The longest since it was asked last."""
        if self.wrong:
            raise Bad(f"the other player: {self.wrong}")
        longest, self.longest = self.longest, 0.0
        return longest


HELD_UP = 1.0                                   # seconds that nobody would call it a game that waits


def part_network(player: Player) -> None:
    """One of two changes the display in a network game: the other plays on, and the worlds are the same."""
    players = [Player(player.size, player.card, player.shots, f"-net{i}") for i in range(2)]
    netplay.PLACE, netplay.SIZE, netplay.CARD = f"options{player.size}", player.size, player.card
    netplay.OUT.mkdir(parents=True, exist_ok=True)
    traces = netplay.Comparison([netplay.trace_of(i) for i in range(2)])
    with tempfile.TemporaryDirectory(prefix="netplay") as directory:
        hub = netplay.Hub(f"{directory}/hub")
        try:
            for i, one in enumerate(players):
                extra = {"MOON_PAGES": str(one.pipe), "MOON_NET_ORDERS": str(101 + i), "MOON_VULKAN_CHECK": "1",
                         **({} if i else {"MOON_NET_START": "2"})}
                one.program = netplay.Program(i, 1, ["--join", hub.invite(2)] if i else ["--host", hub.listens],
                                              extra, [], True)
                one.user = one.program.directory / "out"
                netplay.wait([one.program], "the hub", (lambda: hub.everybody(2)) if i else hub.ready, 60)
            programs = [one.program for one in players if isinstance(one.program, netplay.Program)]
            netplay.wait(programs, "the game", lambda: all(had > 40 for had in traces.had), 180)
            watch = Watch(players[1])
            watch.start()
            time.sleep(10)
            said(f"{player.size}: a network game: the other's world waits {watch.said():.2f} seconds at most by itself")
            in_network(players[0], watch)
            watch.ends = True
            watch.join()
            if traces.difference or traces.tell(200):
                raise Bad(f"the worlds aren't the same: {traces.difference}")
        finally:
            for one in players:
                if one.program:
                    one.program.stop()


def in_network(player: Player, watch: Watch) -> None:
    def change(what: str, control: int, line: str, kept: int | None) -> None:
        before = player.display()
        open_tab(player, video, RESOLUTION)
        player.choose_text(control, line)
        held = watch.said()
        player.click(OK, "box")
        time.sleep(2)
        if kept is None:
            if question(player):
                raise Bad(f"{what} is asked about")
        else:
            if not question(player):
                raise Bad(f"{what} isn't asked about")
            player.speed = 0.0
            player.shot("question")
            if kept:
                player.click(kept, "box")
            else:
                player.changed("the display before", lambda now: now == before, 30)
        goes_on(player)
        changing = watch.said()
        player.shot(f"{control:x}-{line}")
        said(f"{player.size}: {what}: the other waits {changing:.2f} seconds at most ({held:.2f} with the options open)")
        if max(changing, held) > HELD_UP:
            raise Bad(f"the other player is held up by {what}")

    player.speed = 0.0
    video = player.ask_tabs() - 1
    change("another frame rate", FRAME_LIMIT, "120", None)
    if player.card:
        change("Vulkan", RENDERER, "Vulkan", YES)
        change("anti-aliasing", ANTI_ALIASING, "8x", None)
        change("filtering", TEXTURE_FILTERING, "16x", None)
        change("texture detail", TEXTURE_DETAIL, "High", None)
    other = "800 x 600" if player.size != "800x600" else "640 x 480"
    change("another size, back by itself", RESOLUTION, other, 0)
    change("another size, kept", RESOLUTION, other, YES)


def keys_shown(player: Player) -> dict[str, str]:
    """The commands in the lists, and their keys."""
    return {player.ask(f"box line text {NAMES} {n}"): player.ask(f"box line text {KEYS} {n}")
            for n in range(player.lines(NAMES))}


def text_in(player: Player, control: int) -> str:
    text = player.ask(f"box text {control}")
    return "" if text == "-" else text


def search(player: Player, text: str) -> dict[str, str]:
    """What's found by a text typed into the emptied field."""
    player.click(KEY_SEARCH, "box")
    player.input("key", "End")
    for _ in range(len(text_in(player, KEY_SEARCH))):
        player.input("key", "BackSpace")
        time.sleep(0.06)
    if text:
        player.input("type", "--delay", "120", text)
    time.sleep(0.5)
    # (gamescope passes simulated keys on without Shift's state)
    expect(player, "the field", text_in(player, KEY_SEARCH).lower(), text.lower())
    return keys_shown(player)


def press(player: Player, key: str, held: str = "") -> None:
    if held:
        player.input("keydown", held)
        time.sleep(0.15)
    player.input("keydown", key)
    time.sleep(0.15)
    player.input("keyup", key)
    time.sleep(0.15)
    if held:
        player.input("keyup", held)
    time.sleep(0.5)


def pressed(player: Player, key: str, held: str = "") -> dict[str, str]:
    """What's found by the button and a key pressed."""
    player.click(KEY_BY_PRESSING, "box")
    press(player, key, held)
    return keys_shown(player)


def told_of_key(player: Player, *parts: str) -> None:
    """What the page says of the key given has these in it, or it's nothing."""
    told = text_in(player, KEYS_SAID)
    if not all(part in told for part in parts) or not parts and told:
        player.shot("stuck")
        raise Bad(f"the page says {told!r}, not {parts}")


def part_keys(player: Player) -> None:
    player.start()
    start_game(player, "s", SKIRMISH_START)
    open_tab(player, KEYS_TAB, KEY_SEARCH)
    player.shot("keys")
    first = keys_shown(player)
    if len(first) < 100:
        raise Bad(f"only {len(first)} commands")

    def name_of(key: str) -> str:
        return next(name for name, given in first.items() if given == key)

    # By names, whatever the size of the letters, and by keys
    word = name_of("F1").split()[-2]
    expect(player, f"found by {word}", search(player, word.upper()),
           {n: k for n, k in first.items() if word.lower() in n.lower()})
    player.shot("keys-name")
    expect(player, "found by F1", search(player, "f1"), {n: k for n, k in first.items() if k.split(" + ")[-1] == "F1"})
    player.shot("keys-key")
    expect(player, "found by zzz", search(player, "zzz"), {})
    told_of_key(player, "No commands found")
    player.shot("keys-none")
    expect(player, "without a search", search(player, ""), first)
    # By pressing them
    player.click(KEY_BY_PRESSING, "box")
    player.shot("keys-press")
    press(player, "Escape")
    expect(player, "after Escape", keys_shown(player), first)
    for key, held, name in (("F5", "", "F5"), ("F1", "Alt_L", "Left Alt + F1"), ("a", "", "A"),
                            ("space", "", "Space")):
        found = pressed(player, key, held)
        expect(player, f"found by pressing {name}", found, {n: k for n, k in first.items() if k == name
                                                            or not held and k.endswith(f"+ {name}")})
        said(f"{player.size}: {player.ask(f'box text {KEY_SEARCH}')} pressed finds {len(found)}")
    player.shot("keys-pressed")
    # A key given by the keyboard alone: Return goes to the first found, and again has it wait for one
    one, other = name_of("Left Alt + F1"), name_of("F5")
    search(player, one)
    player.input("key", "Return")
    time.sleep(0.5)
    expect(player, "after Return", keys_shown(player), {one: "Left Alt + F1"})
    press(player, "Return")
    player.shot("keys-waits")
    press(player, "F7")
    expect(player, "after F7", keys_shown(player), {one: "F7"})
    expect(player, "the field", text_in(player, KEY_SEARCH).lower(), one.lower())
    told_of_key(player)
    # One that another command has, which the search doesn't show
    press(player, "Return")
    press(player, "F5")
    player.shot("keys-taken")
    told_of_key(player, "F5", other)
    said(f"{player.size}: it says: {player.ask(f'box text {KEYS_SAID}')}")
    after = search(player, "")
    said(f"{player.size}: changed: " + str({n: k for n, k in after.items() if first[n] != k}))
    # One that several have
    line = list(first).index(one)
    player.click(line, f"box line {NAMES}")
    press(player, "Return")
    press(player, "u")
    said(f"{player.size}: it says: {player.ask(f'box text {KEYS_SAID}')}")
    player.shot("keys-several")
    # Kept by OK, and all as at first by the button
    player.click(OK, "box")
    goes_on(player)
    open_tab(player, KEYS_TAB, KEY_SEARCH)
    kept = keys_shown(player)
    said(f"{player.size}: kept: " + str({n: k for n, k in kept.items() if first[n] != k}))
    if kept == first:
        raise Bad("the key given isn't kept")
    player.click(FIRST_KEYS, "box")
    time.sleep(0.5)
    expect(player, "the keys as at first", keys_shown(player), first)
    player.click(OK, "box")
    goes_on(player)
    player.stop()
    said(f"{player.size}: the keys are found by name and by pressing them, given, kept and as at first again")


PARTS = {"menu": part_menu, "back": part_back, "line": part_line, "nonsense": part_nonsense,
         "game": part_game, "campaign": part_campaign, "keys": part_keys, "network": part_network}


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--size", default="1024x768,1920x1200,3440x1440")
    ap.add_argument("--shots", type=Path)
    ap.add_argument("--card", action="store_true")
    ap.add_argument("--only", default=",".join(PARTS))
    args = ap.parse_args()
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(1))   # (timeout's: what it started ends with it)
    for size in args.size.split(","):
        player = Player(size, args.card, args.shots)
        try:
            for part in args.only.split(","):
                PARTS[part](player)
        except (Bad, netplay.Failed) as e:
            print(f"option_pages: {size}: {e}")
            return 1
        finally:
            player.stop()
    print("option_pages: all of it as it should be")
    return 0


if __name__ == "__main__":
    sys.exit(main())
