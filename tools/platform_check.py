#!/usr/bin/env python3
"""The platform layer's tests (port/platform/tests/, docs/PORT.md).

  platform_check.py [--cxx clang++] [--bits 64]...
        builds port/platform/ headless with its tests, with the flags of the
        native build, and runs them; at 64 bits its SDL3 side as well, where
        pkg-config finds sdl3. They need nothing of the game's.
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


def build(cxx: str, bits: int, sources: list[Path], extra: list[str], libraries: list[str],
          out: Path) -> bool:
    """A program of these files, at `out`; False if one doesn't compile."""
    objects = out.parent / f"{out.name}.o"
    objects.mkdir(parents=True, exist_ok=True)
    # What the game's own files would define is only missing where nothing
    # calls for it: the linker drops those functions
    flags = [*port.flags(cxx, bits), "-O1", "-g", "-ffunction-sections", "-fdata-sections", *extra]

    def one(source: Path) -> Path | None:
        obj = objects / (str(source.relative_to(port.PORT)).replace("/", "_") + ".o")
        return obj if run([cxx, *flags, "-c", source, "-o", obj]) else None

    with ThreadPoolExecutor(min(8, os.cpu_count() or 1)) as pool:
        made = list(pool.map(one, sources))
    done = [obj for obj in made if obj is not None]
    return len(done) == len(made) and run(
        [cxx, f"-m{bits}", "-Wl,--gc-sections", *done, *libraries, "-pthread", "-o", out])


def package(name: str) -> tuple[list[str], list[str]] | None:
    """What compiling and linking with a library needs; None without it."""
    if not shutil.which("pkg-config"):
        return None
    found = []
    for what in ("--cflags", "--libs"):
        asked = subprocess.run(["pkg-config", what, name], capture_output=True, text=True, check=False)
        if asked.returncode:
            return None
        found.append(asked.stdout.split())
    return found[0], found[1]


def x11(cxx: str, bits: int, out: Path) -> bool:
    """The clipboard between programs, on a display of its own."""
    if not shutil.which("xvfb-run"):
        print("x11      not run: no xvfb-run here")
        return True
    sources = [LAYER / "x11" / "clipboard.cpp", LAYER / "clock.cpp", LAYER / "tests" / "x11" / "clipboard.cpp"]
    return build(cxx, bits, sources, [], ["-lX11"], out / "x11") and run(["xvfb-run", "-a", out / "x11"])


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0] if __doc__ else None)
    parser.add_argument("--cxx", default="clang++")
    parser.add_argument("--bits", type=int, action="append", choices=(32, 64))
    arguments = parser.parse_args()
    good = True
    freetype = package("freetype2")
    if freetype is None:
        print("platform: no FreeType here (pkg-config freetype2), which the texts need")
        return 1
    # the game's sound needs the game: compiled with src/, not here
    layer = [path for path in sorted(LAYER.glob("*.cpp")) if not path.name.startswith("game_")]
    for bits in arguments.bits or [64]:
        out = port.ROOT / "build" / "platform" / f"{Path(arguments.cxx).name}-{bits}"
        out.mkdir(parents=True, exist_ok=True)
        print(f"{arguments.cxx}, {bits} bits")
        headless = [*layer, *sorted(LAYER.glob("headless/*.cpp")), *sorted(LAYER.glob("tests/*.cpp")),
                    port.PORT / "runtime" / "executable.cpp", port.PORT / "runtime" / "findgame.cpp"]
        good = (build(arguments.cxx, bits, headless, *freetype, out / "tests")
                and run([out / "tests", out])) and good
        good = x11(arguments.cxx, bits, out) and good
        sdl = package("sdl3") if bits == 64 else None
        if sdl is None:
            print("sdl      not built" + (": no SDL3 here" if bits == 64 else " at 32 bits"))
            continue
        sources = [*layer, *sorted(LAYER.glob("sdl/*.cpp")), *sorted(LAYER.glob("tests/sdl/*.cpp"))]
        good = (build(arguments.cxx, bits, sources, sdl[0] + freetype[0], sdl[1] + freetype[1], out / "sdl")
                and run([out / "sdl"])) and good
    return 0 if good else 1


if __name__ == "__main__":
    sys.exit(main())
