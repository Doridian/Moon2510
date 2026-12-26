#!/usr/bin/env python3
"""The native game on a hidden display, for trying a change without anybody's screen, sound or saved games.

  hidden_play.py start [--name N] [--size 1024x768] [--program P] [--player DIR] [--windows] [-- OPTIONS...]
                      starts it (default: build/lostsouls/port/g++/moon2510) with a player's directory of its
                      own, build/hidden/N/player, copied from DIR if given; says when its window is there.
                      --windows: the build for Windows, moon2510.exe, in Wine, in a copy of
                      its directory, $MOON_WINE (tools/windows.py)
  hidden_play.py do [--name N] ACTION...
                      X,Y click; r:X,Y right click; m:X,Y move; d:X,Y,X2,Y2 drag; key:NAME (xdotool's names);
                      text:TEXT; +MS wait; @FILE.png picture. Ends with 1 if the game is gone
  hidden_play.py log [--name N]       the end of what it wrote
  hidden_play.py stop [--name N]      ends the game and its display

The display is gamescope's, on the graphics card, and no screen shows it.
Several can run side by side under different names. Places are the window's, which fills the display."""
import argparse
import os
import pathlib
import shutil
import signal
import subprocess
import sys
import time

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import port_replay  # noqa: E402
import windows  # noqa: E402

ROOT = pathlib.Path(__file__).resolve().parent.parent
STEP = 40           # the pointer goes in steps: the game reads how far it moved


class Session:
    def __init__(self, name: str) -> None:
        self.at = ROOT / "build/hidden" / name

    def read(self, what: str) -> str:
        f = self.at / what
        return f.read_text().strip() if f.exists() else ""

    def env(self) -> dict[str, str]:
        e = {k: v for k, v in os.environ.items() if k not in ("WAYLAND_DISPLAY", "E2150_RUN")}
        return {**e, "DISPLAY": self.read("display"), "MOON_USER": str(self.at / "player"), "MOON_SOUND": "null",
                "PULSE_SERVER": "unix:/nonexistent", "PIPEWIRE_REMOTE": "none", "DISABLE_GAMESCOPE_WSI": "1"}

    def alive(self, what: str) -> bool:
        pid = self.read(what)
        try:
            return bool(pid) and pathlib.Path(f"/proc/{pid}/stat").read_text().rsplit(")", 1)[1].split()[0] != "Z"
        except OSError:
            return False

    def xdotool(self, *words: object) -> str:
        r = subprocess.run(["xdotool", *map(str, words)], env=self.env(), capture_output=True, text=True, check=False)
        return r.stdout.strip()


def start(s: Session, args: argparse.Namespace) -> int:
    if s.alive("game.pid"):
        print("hidden_play: one of that name runs already")
        return 1
    stop(s)
    made = f"{windows.CXX}/moon2510.exe" if args.windows else "g++/moon2510"
    program = pathlib.Path(args.program or ROOT / "build/lostsouls/port" / made).resolve()
    if not program.exists():
        print(f"hidden_play: no {program}: make port first")
        return 1
    shutil.rmtree(s.at, ignore_errors=True)
    s.at.mkdir(parents=True)
    if args.player:
        shutil.copytree(args.player, s.at / "player", ignore=shutil.ignore_patterns("*.log*"))
    (s.at / "player").mkdir(exist_ok=True)
    env = s.env()
    del env["DISPLAY"]                  # (it has none of ours)
    if args.windows:
        env |= {**windows.environment(), **windows.own_prefix(s.at / "wine"), "MOON_USER": windows.path(s.at / "player")}
        if not (s.at / "player/fonts").exists():
            (s.at / "player/fonts").symlink_to(windows.fonts())
    with (s.at / "out.log").open("w") as log:
        game = subprocess.Popen([*port_replay.on_the_card(*args.size.split("x"), in_wine=args.windows),
                                 *(["wine"] if args.windows else []), str(program), "--window", "--size", args.size, *args.options], cwd=ROOT, env=env,
                                stdin=subprocess.DEVNULL, stdout=log, stderr=log, start_new_session=True)
    (s.at / "game.pid").write_text(str(game.pid))       # gamescope's, which ends with the game, and the game with it
    size = [int(n) for n in args.size.split("x")]
    for _ in range(120):
        if game.poll() is not None:
            print(f"hidden_play: it ended with {game.returncode}")
            show_log(s)
            stop(s)
            return 1
        if not s.read("display"):
            (s.at / "display").write_text(port_replay.display_of(game.pid, program) or "")
            time.sleep(0.25)
            continue
        for window in s.xdotool("search", "--onlyvisible", "--name", ".").split():
            said = dict(line.split("=") for line in s.xdotool("getwindowgeometry", "--shell", window).split("\n") if "=" in line)
            if [int(said.get("WIDTH", 0)), int(said.get("HEIGHT", 0))] == size:
                time.sleep(args.wait or (15 if args.windows else 6))
                corner(s)
                print(f"hidden_play: runs on {s.read('display')}, process {game.pid}")
                return 0
        time.sleep(0.25)
    print("hidden_play: no window after 30 s; stop it, or see its log")
    return 1


def corner(s: Session) -> None:
    """The game counts movements, so begin where both agree: the upper left corner."""
    for _ in range(max(1, 5000 // STEP)):
        s.xdotool("mousemove_relative", "--", -STEP, -STEP)
    (s.at / "pointer").write_text("0 0")


def move(s: Session, x: int, y: int) -> None:
    at = [int(n) for n in s.read("pointer").split()]
    while at != [x, y]:
        step = [max(-STEP, min(STEP, to - now)) for to, now in zip((x, y), at, strict=True)]
        s.xdotool("mousemove_relative", "--", *step)
        at = [now + by for now, by in zip(at, step, strict=True)]
        time.sleep(0.03)
    (s.at / "pointer").write_text(f"{x} {y}")
    time.sleep(0.2)


def button(s: Session, which: int) -> None:
    s.xdotool("mousedown", which)
    time.sleep(0.1)
    s.xdotool("mouseup", which)
    time.sleep(0.15)


def act(s: Session, actions: list[str]) -> int:
    for a in actions:
        if not s.alive("game.pid"):
            break
        kind, _, rest = a.partition(":")
        if a.startswith("+"):
            time.sleep(int(a[1:]) / 1000)
        elif a.startswith("@"):
            if not port_replay.window_picture(s.read("display"), a[1:]):
                print(f"hidden_play: no picture for {a[1:]}")
        elif kind == "key":
            s.xdotool("keydown", rest)
            time.sleep(0.1)
            s.xdotool("keyup", rest)
            time.sleep(0.15)
        elif kind == "text":
            s.xdotool("type", "--delay", 60, rest)
        else:
            places = [int(n) for n in (rest or a).split(",")]
            move(s, *places[:2])
            if kind == "d":
                s.xdotool("mousedown", 1)
                time.sleep(0.1)
                move(s, *places[2:4])
                s.xdotool("mouseup", 1)
            elif kind != "m":
                button(s, 3 if kind == "r" else 1)
    if s.alive("game.pid"):
        return 0
    print("hidden_play: the game is gone")
    show_log(s)
    return 1


def show_log(s: Session) -> None:
    print("\n".join(s.read("out.log").split("\n")[-25:]))


def stop(s: Session) -> int:
    if s.alive("game.pid"):
        pid = int(s.read("game.pid"))
        os.kill(pid, signal.SIGTERM)
        for _ in range(40):
            if not s.alive("game.pid"):
                break
            time.sleep(0.1)
        else:
            os.kill(pid, signal.SIGKILL)
    (s.at / "game.pid").unlink(missing_ok=True)
    return 0


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("command", choices=["start", "do", "log", "stop"])
    p.add_argument("actions", nargs="*")
    p.add_argument("--name", default="one")
    p.add_argument("--size", default="1024x768")
    p.add_argument("--program", default="")
    p.add_argument("--player", default="")
    p.add_argument("--windows", action="store_true")
    p.add_argument("--wait", type=float, default=0, help="seconds from the window to the menu: 6, 15 in Wine")
    given = sys.argv[1:]
    cut = given.index("--") if "--" in given else len(given)
    args = p.parse_args(given[:cut])
    args.options = given[cut + 1:]
    s = Session(args.name)
    if args.command == "start":
        return start(s, args)
    if args.command == "do":
        return act(s, args.actions)
    if args.command == "log":
        show_log(s)
        return 0
    return stop(s)


if __name__ == "__main__":
    sys.exit(main())
