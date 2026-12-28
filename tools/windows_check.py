#!/usr/bin/env python3
"""What's made for Windows tried without the game: on Windows itself, as GitHub does it
(.github/workflows/build.yml), or here in Wine (docs/PORT.md, "For Windows").

  windows_check.py build              the test programs, build/windows/tests/ (nix develop .#windows has
                                      what it takes); on Linux only
  windows_check.py run [--tests DIR] [--zip FILE] [PART...]
      zip        what tools/windows_zip.py made: how it's packed, whether Windows has every library and
                 function that its programs ask for, and that the tests' network library is the same
      program    its moon2510.exe started as a player does, from a path with a space and an umlaut: its
                 version, its help, and what it says where the game isn't, each window answered
      platform   files, settings, threads, texts, sounds, finding the game (port/platform/tests/)
      desktop    the window's side without a screen, and the clipboard between two programs
      hub        the network library: the hub's own tests, sessions of two programs, a crash's report
      maths      sines, cosines and slopes as Linux has them, and other checks of numbers and messages
      Without a PART all of them. Nothing waits for ever: each program has its time, and is ended after it.

On Windows this takes Python alone, so what other tools have is asked for only where it's needed.
"""
from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
import tempfile
import zipfile
from collections.abc import Callable, Sequence
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
import hub_programs  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
MADE = ROOT / "build" / "windows"
ON_WINDOWS = os.name == "nt"
FOLDER = "Moon2510"                     # the one in the zip (tools/windows_zip.py)
PROGRAM, LIBRARY = "moon2510.exe", "moon2510-net.dll"
AWKWARD = "Moon 2510 Übung"


# --- making them -------------------------------------------------------------------

def build() -> int:
    import game
    import heavy
    import hub
    import platform_check
    import port
    import windows
    import windows_zip
    if why := windows.cannot_build("hub"):
        print(f"windows_check: {why}")
        return 1
    heavy.take("the tests for Windows", heavy.BUILD)
    out = MADE / "tests"
    shutil.rmtree(out, ignore_errors=True)
    objects = MADE / "objects"
    for directory in (out / "platform", objects):
        directory.mkdir(parents=True, exist_ok=True)
    cxx = windows.CXX
    if not platform_check.for_windows(objects):
        return 1
    for name in ("tests.exe", "sdl.exe"):
        shutil.copy2(objects / name, out / "platform")
    if not hub.test_programs(cxx, out / "hub") or not hub.own_tests_for(out / "hub" / "hub-test.exe", cxx):
        return 1
    tests, runtime = port.PORT / "tests", port.PORT / "runtime"
    small = {"starter": [tests / "windows" / "starter.cpp"], "maths": [tests / "maths.cpp"],
             "addresses": [tests / "addresses.cpp", runtime / "addresses.cpp"],
             "setupcheck": [tests / "setup" / "main.cpp", runtime / "setupcheck.cpp"],
             "turncheck": [tests / "setup" / "turnparts.cpp", runtime / "turncheck.cpp"]}
    for name, sources in small.items():
        made = []
        for source in sources:
            made.append(objects / f"{name}.{source.parent.name}.{source.stem}.o")
            hub.compiled([cxx, *port.all_flags(cxx, source), port.MAPPED, "-w", "-O2" if name == "maths" else "-O1", "-c", source, "-o", made[-1]])
        hub.compiled([cxx, *made, "-static", *(["-municode"] if name == "starter" else []), f"-L{windows.libraries()}/lib", "-lz",
                      "-mconsole", "-o", out / f"{name}.exe"])
    shutil.rmtree(out / "hub" / "objects")
    subprocess.run([windows.tool(cxx, "strip"), *(f for f in out.rglob("*.exe") if f.name != "hub-test.exe")], check=True)
    if not windows_zip.all_for_windows(sorted([*out.rglob("*.exe"), *out.rglob("*.dll")])):
        return 1
    size = sum(f.stat().st_size for f in out.rglob("*") if f.is_file())
    print(f"windows_check: {out.relative_to(ROOT)}: {size >> 20} MB, at most {game.JOBS} at once")
    return 0


# --- trying them -------------------------------------------------------------------

def text_of(output: bytes) -> str:
    """What a program wrote, without what this system's graphics say under Wine when there's no card."""
    lines = output.decode(errors="replace").replace("\r\n", "\n").split("\n")
    return "\n".join(line for line in lines if ON_WINDOWS or not line.startswith(("MESA-", "pci id for fd", "libEGL")))


class Tried(NamedTuple):
    ended: int | None                   # None: not over in time
    text: str


class Check:
    """What the parts share: where things are, and what went wrong."""

    def __init__(self, tests: Path, packed: Path | None, directory: Path) -> None:
        self.tests, self.packed, self.directory = tests, packed, directory
        self.by: tuple[str, ...] = () if ON_WINDOWS else hub_programs.WINE
        self.wrong: list[str] = []
        self.unpacked: Path | None = None

    def say(self, what: str, good: bool, more: str = "") -> bool:
        print(f"  {what:58} {'good' if good else 'BAD'}", flush=True)
        if not good:
            self.wrong.append(what)
            if more:
                print("    " + more.strip().replace("\n", "\n    "), flush=True)
        return good

    def run(self, words: Sequence[str | Path], seconds: int, env: dict[str, str] | None = None, cwd: Path | None = None) -> Tried:
        try:
            done = subprocess.run([*self.by, *words], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                  check=False, timeout=seconds, env={**os.environ, **(env or {})}, cwd=cwd or self.directory)
        except subprocess.TimeoutExpired as late:
            return Tried(None, text_of(late.stdout or b"") + f"\nnot over after {seconds} s: ended")
        except OSError as error:
            return Tried(None, f"it doesn't start: {error}")
        return Tried(done.returncode, text_of(done.stdout))

    def passes(self, what: str, words: Sequence[str | Path], seconds: int, env: dict[str, str] | None = None) -> bool:
        ended, text = self.run(words, seconds, env)
        return self.say(what, ended == 0, f"{text[-6000:]}\nended with {ended}")

    def folder(self) -> Path:
        """The zip unpacked."""
        if not self.unpacked:
            assert self.packed
            to = self.directory / AWKWARD
            with zipfile.ZipFile(self.packed) as file:
                file.extractall(to)
            self.unpacked = to / FOLDER
        return self.unpacked


def path(of: Path) -> str:
    """As a program for Windows has it."""
    return str(of) if ON_WINDOWS else "Z:" + str(of).replace("/", "\\")


def check_zip(check: Check) -> None:
    assert check.packed
    with zipfile.ZipFile(check.packed) as file:
        names = file.namelist()
        check.say("every file in it is whole", file.testzip() is None)
    check.say("all of it is in one folder", all(n.startswith(FOLDER + "/") for n in names), "\n".join(names[:20]))
    folder = check.folder()
    wanted = [PROGRAM, LIBRARY, "README.txt", "licences/LICENSE.txt", "licences/NOTICES.md", "share/moon2510/pictures", "share/moon2510/models/meshes"]
    missed = [n for n in wanted if not (folder / n).exists()]
    check.say("what a player needs is there", not missed, f"not there: {missed}")
    ended, text = check.run([check.tests / "starter.exe", "has", path(folder / PROGRAM), path(folder / LIBRARY)], 60)
    print("    " + text.strip().replace("\n", "\n    "))
    check.say("Windows has all that its programs ask for", ended == 0)
    same = (check.tests / "hub" / "whole" / LIBRARY).read_bytes() == (folder / LIBRARY).read_bytes()
    check.say("its network library is the one that part hub tries", same)


def check_program(check: Check) -> None:
    folder, player, empty = check.folder(), check.directory / "player Ü", check.directory / "nothing here"
    empty.mkdir(exist_ok=True)
    env = {"MOON_USER": path(player)}

    def started(what: str, arguments: Sequence[str], status: int, says: str, windows: str = "-", quiet: bool = False) -> None:
        output = check.directory / "output.txt"
        output.write_bytes(b"")
        ended, text = check.run([check.tests / "starter.exe", "run", "60", "-" if quiet else path(output), windows,
                                 path(folder / PROGRAM), *arguments], 90, env, empty)
        written = text_of(output.read_bytes())
        print("".join(f"    {line}\n" for line in text.splitlines()), end="")
        check.say(what, ended == status and says in written, f"{written}\nended with {ended}, and not with {status} and the words \"{says}\"")

    version = (folder / "README.txt").read_text().split()[1]
    started("--version says the README's", ["--version"], 0, f"Moon2510 {version}")
    started("--help writes where it's started", ["--help"], 2, "--install")
    started("--help from the desktop is a window", ["--help"], 2, "", "OK", quiet=True)
    started("a folder without the game is said to be one", ["--install", path(empty)], 2, "There is no LostSouls.exe", "OK")
    started("where the game isn't found it asks, and can be left", [], 2, "was not found on this computer", "Cancel")
    started("Windows' window for the folder comes, and can be left", [], 2, "was not found on this computer", "OK,Cancel,Cancel")


def check_platform(check: Check) -> None:
    check.passes("the platform layer's tests", [check.tests / "platform" / "tests.exe", path(check.directory)], 300)
    awkward = check.directory / AWKWARD
    awkward.mkdir(exist_ok=True)
    check.passes("the same in a directory with a space and an umlaut", [check.tests / "platform" / "tests.exe", path(awkward)], 300)


def check_desktop(check: Check) -> None:
    check.passes("window, input and sound without a screen or a device", [check.tests / "platform" / "sdl.exe"], 120)
    check.passes("the clipboard between two programs", [check.tests / "platform" / "sdl.exe", "clipboard"], 120)


def check_hub(check: Check) -> None:
    hub = check.tests / "hub"
    program = hub / "whole" / "hublink.exe"
    check.passes("the hub's own tests", [hub / "hub-test.exe", "-test.parallel=12", "-test.timeout=8m"], 600)
    check.say("a program with the library, and without", hub_programs.alone(program, check.by))
    check.say("two programs", hub_programs.session([*check.by, program], [*check.by, program]))


def check_maths(check: Check) -> None:
    check.passes("sines, cosines, tangents and slopes are Linux'", [check.tests / "maths.exe"], 300)
    check.passes("the numbers that stand for addresses", [check.tests / "addresses.exe"], 120)
    check.passes("what other machines send before a game", [check.tests / "setupcheck.exe", "0", "2000"], 300)
    check.passes("and in its turns", [check.tests / "turncheck.exe", "0", "8000"], 300)


PARTS: dict[str, Callable[[Check], None]] = {"zip": check_zip, "program": check_program, "platform": check_platform,
                                             "desktop": check_desktop, "hub": check_hub, "maths": check_maths}


def run(args: argparse.Namespace) -> int:
    parts = args.part or list(PARTS)
    tests = args.tests.resolve()
    if not (tests / "starter.exe").exists():
        print(f"windows_check: no test programs in {tests}: windows_check.py build")
        return 1
    if not args.zip and {"zip", "program"} & set(parts):
        print("windows_check: the parts zip and program take --zip")
        return 1
    if not ON_WINDOWS:
        import windows
        windows.prepare()
        # (Windows has Arial, Wine nothing that the texts are drawn with)
        fonts = windows.prefix() / "drive_c" / "windows" / "Fonts"
        fonts.mkdir(parents=True, exist_ok=True)
        for font in windows.fonts().glob("LiberationSans-*.ttf"):
            shutil.copyfile(font, fonts / font.name)
        # (its window manager is none and no screen shows it: xvfb-run or the like gives the display)
        os.environ.update(windows.environment() | {"WAYLAND_DISPLAY": ""})
        os.environ["WINEDLLOVERRIDES"] += ";winedbg.exe="       # (it would come up with a window of its own)
    with tempfile.TemporaryDirectory(prefix="moon2510-", ignore_cleanup_errors=True) as made:
        check = Check(tests, args.zip and args.zip.resolve(), Path(made).resolve())
        for part in parts:
            print(f"{part}:", flush=True)
            PARTS[part](check)
    if check.wrong:
        print(f"windows_check: {len(check.wrong)} NOT as it should be:")
        for what in check.wrong:
            print(f"  {what}")
            if os.environ.get("GITHUB_ACTIONS"):
                print(f"::error::{what}")
        return 1
    print("windows_check: all as it should be")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("build")
    runs = commands.add_parser("run")
    runs.add_argument("--tests", type=Path, default=MADE / "tests")
    runs.add_argument("--zip", type=Path)
    runs.add_argument("part", nargs="*", choices=[*PARTS, []])
    args = parser.parse_args()
    if ON_WINDOWS:                      # (its console's own characters lack some of ours)
        for stream in (sys.stdout, sys.stderr):
            stream.reconfigure(encoding="utf-8", errors="replace")
    return build() if args.command == "build" else run(args)


if __name__ == "__main__":
    sys.exit(main())
