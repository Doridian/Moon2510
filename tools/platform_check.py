#!/usr/bin/env python3
"""The platform layer's tests (port/platform/tests/, docs/PORT.md).

  platform_check.py [--cxx clang++]
        builds port/platform/ headless with its tests, with the flags of the
        native build, and runs them; its SDL3 side as well, where there's
        one (pkg-config sdl3). They need nothing of the game's.
"""
from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
from collections.abc import Sequence
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import port  # noqa: E402

LAYER = port.PORT / "platform"


def run(command: Sequence[str | Path]) -> bool:
    return subprocess.run(command, check=False).returncode == 0


def build(cxx: str, sources: list[Path], extra: list[str], libraries: list[str],
          out: Path) -> bool:
    """A program of these files, at `out`; False if one doesn't compile."""
    objects = out.parent / f"{out.name}.o"
    objects.mkdir(parents=True, exist_ok=True)
    # What the game's own files would define is only missing where nothing
    # calls for it: the linker drops those functions
    flags = [*port.flags(cxx), "-O1", "-g", "-ffunction-sections", "-fdata-sections", *extra]

    def one(source: Path) -> Path | None:
        obj = objects / (str(source.relative_to(port.PORT)).replace("/", "_") + ".o")
        return obj if run([cxx, *flags, "-c", source, "-o", obj]) else None

    with ThreadPoolExecutor(min(8, os.cpu_count() or 1)) as pool:
        made = list(pool.map(one, sources))
    done = [obj for obj in made if obj is not None]
    return len(done) == len(made) and run(
        [cxx, port.DROP_UNUSED, *done, *libraries, "-pthread", "-o", out])


def package(name: str) -> tuple[list[str], list[str]] | None:
    """What compiling and linking with a library needs; None without it."""
    if not shutil.which("pkg-config"):
        return None
    found = []
    for what in ("--cflags", "--libs"):
        # (on a Mac the libraries are built into the program)
        words = [what, "--static"] if sys.platform == "darwin" else [what]
        asked = subprocess.run(["pkg-config", *words, name], capture_output=True, text=True, check=False)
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


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0] if __doc__ else None)
    parser.add_argument("--cxx", default="clang++")
    arguments = parser.parse_args()
    freetype = package("freetype2")
    if freetype is None:
        print("platform: no FreeType here (pkg-config freetype2), which the texts need")
        return 1
    # the game's sound needs the game: compiled with src/, not here
    layer = [path for path in sorted(LAYER.glob("*.cpp")) if not path.name.startswith("game_")]
    out = port.ROOT / "build" / "platform" / Path(arguments.cxx).name
    out.mkdir(parents=True, exist_ok=True)
    headless = [*layer, *sorted(LAYER.glob("headless/*.cpp")), *sorted(LAYER.glob("tests/*.cpp")),
                port.PORT / "runtime" / "executable.cpp", port.PORT / "runtime" / "findgame.cpp"]
    good = build(arguments.cxx, headless, *freetype, out / "tests") and run([out / "tests", out])
    sdl = package("sdl3")
    if sdl is None:
        print("sdl      not built: no SDL3 here")
        return 0 if good else 1
    sources = [*layer, *sorted(LAYER.glob("sdl/*.cpp")), *sorted(LAYER.glob("tests/sdl/*.cpp"))]
    good = (build(arguments.cxx, sources, sdl[0] + freetype[0], sdl[1] + freetype[1], out / "sdl")
            and run([out / "sdl"])
            and between_programs(out / "sdl")) and good
    return 0 if good else 1


if __name__ == "__main__":
    sys.exit(main())
