#!/usr/bin/env python3
"""The platform layer's tests (port/platform/tests/, docs/PORT.md).

  platform_check.py [--cxx clang++] [--target windows]
        builds port/platform/ headless with its tests, with the flags of the
        native build, and runs them; its SDL3 side as well, where there's
        one (pkg-config sdl3). They need nothing of the game's.
        --target windows: built for it, and run in Wine
"""
from __future__ import annotations

import argparse
import os
import re
import shutil
import subprocess
import sys
from collections.abc import Sequence
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import game  # noqa: E402
import mac  # noqa: E402
import port  # noqa: E402
import windows  # noqa: E402

LAYER = port.PORT / "platform"


def run(command: Sequence[str | Path], env: dict[str, str] | None = None) -> bool:
    return subprocess.run(command, check=False, env=env and {**os.environ, **env}).returncode == 0


def build(cxx: str, sources: list[Path], extra: list[str], libraries: list[str],
          out: Path) -> bool:
    """A program of these files, at `out`; False if one doesn't compile."""
    objects = out.parent / f"{out.stem}.o"
    objects.mkdir(parents=True, exist_ok=True)

    def one(source: Path) -> Path | None:
        obj = objects / (str(source.relative_to(port.PORT)).replace("/", ".") + ".o")
        # What the game's own files would define is only missing where nothing
        # calls for it: the linker drops those functions
        flags = [*port.all_flags(cxx, source), port.MAPPED, "-O1", "-g", "-ffunction-sections", "-fdata-sections", *extra]
        return obj if run([cxx, *flags, "-c", source, "-o", obj]) else None

    with ThreadPoolExecutor(min(8, game.JOBS)) as pool:
        made = list(pool.map(one, sources))
    done = [obj for obj in made if obj is not None]
    if len(done) != len(made):
        return False
    if windows.made_by(cxx):
        return link_for_windows(cxx, [*done, *libraries], out)
    return run([cxx, "-Wl,-dead_strip" if mac.HERE else "-Wl,--gc-sections", *done, *libraries, "-pthread", "-o", out])


def link_for_windows(cxx: str, words: list[str | Path], out: Path) -> bool:
    """There the linker misses what functions that it drops call for, too: each such name
    gets a place that stops the program, should one be reached after all."""
    names: set[str] = set()
    while True:
        stops = out.parent / f"{out.stem}.stops.s"
        stops.write_text(".text\n" + "".join(f".globl {n}\n{n}: ud2\n" for n in sorted(names)))
        done = subprocess.run([cxx, "-Wl,--gc-sections", "-Wl,--no-demangle", stops, *words, "-o", out],
                              capture_output=True, text=True, check=False)
        missed = set(re.findall(r"undefined reference to [`']([^']+)'", done.stderr)) - names
        if not missed:
            print(done.stderr, end="")
            return done.returncode == 0
        names |= missed


def package(name: str) -> tuple[list[str], list[str]] | None:
    """What compiling and linking with a library needs; None without it."""
    if not shutil.which("pkg-config"):
        return None
    found = []
    for what in ("--cflags", "--libs"):
        # (on a Mac the libraries are built into the program)
        words = [what, "--static"] if mac.HERE else [what]
        asked = subprocess.run(["pkg-config", *words, name], env=mac.environment(), capture_output=True, text=True, check=False)
        if asked.returncode:
            return None
        found.append(asked.stdout.split())
    return found[0], found[1]


def between_programs(program: Path) -> bool:
    """The clipboard's test, on a display of its own."""
    if not shutil.which("xvfb-run"):
        print("sdl      the clipboard: not run, no xvfb-run here")
        return True
    return run(["env", "SDL_VIDEO_DRIVER=x11", "xvfb-run", "-a", program, "clipboard"])


def sources(system: str, side: str) -> list[Path]:
    """The files of a test program: side headless, with all the tests, or sdl."""
    # the game's sound needs the game: compiled with src/, not here
    of_system = [f"{under}{one}/*.cpp" for under in ("", "tests/") for one in port.SYSTEMS[system]]
    found = [path for pattern in ("*.cpp", *of_system, f"{side}/*.cpp", "tests/sdl/*.cpp" if side == "sdl" else "tests/*.cpp")
             for path in sorted(LAYER.glob(pattern)) if not path.name.startswith("game_") or path.parent.name == "tests"]
    return found if side == "sdl" else [*found, port.PORT / "runtime" / "executable.cpp", port.PORT / "runtime" / "findgame.cpp",
                                        port.PORT / "render" / "levels.cpp"]


def for_windows(out: Path) -> bool:
    """tests.exe and sdl.exe made in a directory."""
    libraries = ["-static", f"-L{windows.libraries()}/lib", "-lfreetype", "-lz"]
    made = True
    for side, more in (("headless", []), ("sdl", windows.SDL_LIBRARIES)):
        program = out / ("sdl.exe" if side == "sdl" else "tests.exe")
        made = build(windows.CXX, sources("windows", side), [], [*libraries, *more, *windows.SYSTEM_LIBRARIES, "-lgdi32", "-mconsole"], program) and made
    return made


def check_on_windows() -> int:
    """The same but for the clipboard's, which takes a desktop, in Wine."""
    out = port.ROOT / "build" / "platform" / windows.CXX
    out.mkdir(parents=True, exist_ok=True)
    if (why := windows.cannot_build("")) or not for_windows(out):
        print(f"platform: {why or 'the tests do not compile'}")
        return 1
    windows.prepare()
    nowhere = {**windows.environment(), "DISPLAY": "", "WAYLAND_DISPLAY": ""}
    good = run(["wine", out / "tests.exe", windows.path(out)], nowhere)
    print("sdl      the clipboard: not run, it takes a desktop (tools/windows_check.py)")
    return 0 if run(["wine", out / "sdl.exe"], nowhere) and good else 1


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0] if __doc__ else None)
    parser.add_argument("--cxx", default="clang++")
    parser.add_argument("--target", choices=("linux", "windows"), default="linux")
    arguments = parser.parse_args()
    if arguments.target == "windows":
        return check_on_windows()
    system = port.system_of(arguments.cxx)
    freetype = package("freetype2")
    if freetype is None:
        print("platform: no FreeType here (pkg-config freetype2), which the texts need")
        return 1
    out = port.ROOT / "build" / "platform" / Path(arguments.cxx).name
    out.mkdir(parents=True, exist_ok=True)
    good = build(arguments.cxx, sources(system, "headless"), freetype[0], [*freetype[1], "-lz"], out / "tests") and run([out / "tests", out])
    sdl = package("sdl3")
    if sdl is None:
        print("sdl      not built: no SDL3 here")
        return 0 if good else 1
    good = (build(arguments.cxx, sources(system, "sdl"), sdl[0] + freetype[0], [*sdl[1], *freetype[1], "-lz"], out / "sdl")
            and run([out / "sdl"])
            and between_programs(out / "sdl")) and good
    return 0 if good else 1


if __name__ == "__main__":
    sys.exit(main())
