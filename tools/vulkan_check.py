#!/usr/bin/env python3
"""The renderer's Vulkan device by itself, on a window with a small picture of the
test's own (port/tests/vulkan.cpp). Needs nothing of the game's, but a screen and a
driver; a software one does (Mesa's lavapipe).

  vulkan_check.py [--cxx clang++]
"""
from __future__ import annotations

import argparse
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import platform_check  # noqa: E402
import port  # noqa: E402


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--cxx", default="clang++")
    arguments = parser.parse_args()
    packages = [platform_check.package(name) for name in ("sdl3", "freetype2")]
    headers = port.vulkan()
    if None in packages or not headers:
        print("vulkan: not checked: it takes SDL3, FreeType and Vulkan's headers")
        return 1
    layer = [p for p in sorted(platform_check.LAYER.glob("*.cpp")) if not p.name.startswith("game_")]
    sources = [*layer, *sorted(platform_check.LAYER.glob("sdl/*.cpp")), *sorted((port.PORT / "render" / "vulkan").glob("*.cpp")),
               port.PORT / "tests" / "vulkan.cpp"]
    out = port.ROOT / "build" / "platform" / Path(arguments.cxx).name
    out.mkdir(parents=True, exist_ok=True)
    flags, libraries = ([word for package in packages if package for word in package[i]] for i in (0, 1))
    if not platform_check.build(arguments.cxx, sources, [*flags, f"-isystem{headers}"], [*libraries, "-ldl"], out / "vulkan"):
        return 1
    return subprocess.run([out / "vulkan"], check=False).returncode


if __name__ == "__main__":
    sys.exit(main())
