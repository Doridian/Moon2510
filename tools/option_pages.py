"""The options for the display, used as a player uses them.

  option_pages.py [--bits 64] [--size WxH,...] [--shots DIR] [--card] [--only PART,...]

The native harness program (tools/port.py link --bits 64 --window sdl --harness) on a
hidden display of each size, without sound, with a player's directory of its own. The
controls are clicked with the display's mouse and typed into with its keys; what a page
has is asked of the harness (port/harness/pages.cpp). The parts:

- menu: the main menu's options: every setting changed, kept, there again after a new start
- back: a changed size goes back by itself after 15 seconds, and after a no at once
- line: what's asked for on the command's line counts for that run and isn't saved
- nonsense: a settings file with values that can't be

Not here yet: the options' window in a game, with the search among the keys.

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
import time
from collections.abc import Callable
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import net_pages  # noqa: E402
import netplay  # noqa: E402
import port_replay  # noqa: E402
import game as which  # noqa: E402

(OPTIONS, RESOLUTION, WHOLE_SCREEN, FRAME_LIMIT, RENDERER, ANTI_ALIASING, TEXTURE_FILTERING, TEXTURE_DETAIL,
 DISPLAY_SAID, KEY_SEARCH, KEYS_SAID) = range(0x5d0, 0x5db)
OK, CANCEL, YES, NO = 1, 2, 6, 7
NAMES, KEYS = 0x537, 0x51b
KEYS_TAB = 3
BACK_AFTER = 15                                 # seconds
OUT = which.THIS.build / "option_pages"
Bad = net_pages.Bad


class Alone:
    """The program by itself, as a player starts it."""

    def __init__(self, size: str, bits: int, card: bool, pipe: Path, arguments: list[str], user: Path) -> None:
        self.size, self.card, self.log = size, card, user.parent / "log.txt"
        self.screen: subprocess.Popen[bytes] | None = None
        path = which.THIS.build / "port" / f"g++-{bits}" / "moon2510-harness"
        if not path.exists():
            raise Bad(f"no {path}: tools/port.py link --bits {bits} --window sdl --harness")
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
            e |= {"LIBGL_ALWAYS_SOFTWARE": "1", "__GLX_VENDOR_LIBRARY_NAME": "mesa", "LP_NUM_THREADS": "2"}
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
        for process in (self.process, self.screen):
            if process and process.poll() is None:
                ours = process.pid if process is self.process else 0    # the session we gave it: gamescope's too
                os.killpg(ours, signal.SIGTERM) if ours else process.send_signal(signal.SIGTERM)
                try:
                    process.wait(10)
                except subprocess.TimeoutExpired:
                    os.killpg(ours, signal.SIGKILL) if ours else process.kill()


class Player(net_pages.Menu):
    """A player with the options, on a display of this size."""

    def __init__(self, size: str, bits: int, card: bool, shots: Path | None) -> None:
        self.size, self.bits, self.card, self.shots = size, bits, card, shots
        self.name, self.speed = size, 0.0
        self.program: Alone | None = None
        self.directory = OUT / size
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
        self.program = Alone(self.size, self.bits, self.card, self.pipe, list(arguments), self.user)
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
        if (chosen := self.ask(f"box chosen {control}")).partition(" ")[0] != str(line):
            self.shot("stuck")
            raise Bad(f"line {line} of {control:#x} was clicked, and {chosen!r} is chosen")
        return chosen.partition(" ")[2]

    def choose_text(self, control: int, text: str) -> None:
        """The line that starts so."""
        for line in range(self.lines(control)):
            self.click(control, "box") if not line else None
            if self.ask(f"box line text {control} {line}").startswith(text):
                self.click(line, f"box line {control}")
                break
        if not self.chosen(control).startswith(text):
            self.shot("stuck")
            raise Bad(f"{control:#x} has {self.chosen(control)!r}, not {text!r}")

    def open(self) -> None:
        self.click(OPTIONS)
        self.wait("the options", lambda: self.ask(f"box {RESOLUTION}") != "-", 10)
        time.sleep(1.5)

    def display(self) -> str:
        return self.ask("display")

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
    player.open()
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
    now = player.display()
    expected = {"Size": '"800x600"', "FullScreen": "1", "Frames": "120"}
    if player.card:
        expected |= {"Renderer": '"vulkan"', "AntiAliasing": "4", "TextureFiltering": "16", "TextureDetail": "1"}
    expect(player, "the settings file", player.settings(), expected)
    player.stop()
    player.start()
    expect(player, "after a new start", player.display(), now)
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
    player.start("--size", "800x600", "--frames", "100", "--texture-filtering", "8")
    if not player.display().startswith("800x600 "):
        raise Bad(f"--size isn't heeded: {player.display()}")
    player.open()
    expect(player, "the page", [player.chosen(RESOLUTION), player.chosen(FRAME_LIMIT)], ["800 x 600", "100 fps"])
    player.choose_text(FRAME_LIMIT, "60")
    player.click(OK, "box")
    time.sleep(1)
    expect(player, "the settings file", player.settings(), {**had, "Frames": "60"})
    player.stop()
    player.start()
    if player.display().startswith("800x600 "):
        raise Bad("--size was kept for the next time")
    player.stop()
    said(f"{player.size}: the command's line counts for one run")


NONSENSE = {
    "Size": ['"1x1"', '"99999x99999"', '"7680x4320"', '"wide"', "7", '""'],
    "FullScreen": ["7", '"yes"', '""'],
    "Frames": ["0", "100000", '"fast"'],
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
    player.stop()
    for turn in range(max(map(len, NONSENSE.values()))):
        lines = [f"{name}={values[turn % len(values)]}\n" for name, values in NONSENSE.items()]
        ini.write_text(good + f"[{found[1]}\\Moon2510]\n" + "".join(lines) + "a line that's none\n=\n[\n\0\n")
        player.start()
        expect(player, f"with {lines}", player.display(), usual)
        player.open()
        shown = [player.chosen(c) for c in (WHOLE_SCREEN, FRAME_LIMIT, RENDERER, ANTI_ALIASING, TEXTURE_FILTERING)]
        expect(player, f"the page with {lines}", shown, ["0", "60 fps", "OpenGL", "Off", "Normal"])
        player.stop()
    ini.write_text(good)
    said(f"{player.size}: settings that can't be are as if they weren't there")


PARTS = {"menu": part_menu, "back": part_back, "line": part_line, "nonsense": part_nonsense}


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--bits", type=int, default=64)
    ap.add_argument("--size", default="1024x768,1920x1200,3440x1440")
    ap.add_argument("--shots", type=Path)
    ap.add_argument("--card", action="store_true")
    ap.add_argument("--only", default=",".join(PARTS))
    args = ap.parse_args()
    for size in args.size.split(","):
        player = Player(size, args.bits, args.card, args.shots)
        try:
            for part in args.only.split(","):
                PARTS[part](player)
        except Bad as e:
            print(f"option_pages: {size}: {e}")
            return 1
        finally:
            player.stop()
    print("option_pages: all of it as it should be")
    return 0


if __name__ == "__main__":
    sys.exit(main())
