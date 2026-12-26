#!/usr/bin/env python3
"""The port on a Mac (docs/PORT.md, "On a Mac"). Runs on macOS only, with Xcode's
command line tools, CMake, pkg-config and Go; GitHub's machines have them.

  mac.py libraries         SDL3 and FreeType from their releases' sources, each checked by its
                           sha256, into build/mac/prefix/, and MoltenVK's library
  mac.py build LAYOUTS     the program, and the replay harness without a window, linked by LAYOUTS,
                           which `port.py link --layouts-to` wrote on Linux
  mac.py pack              what a player's Mac needs of these, build/mac/Moon2510-VERSION-macos-ARCH.zip
"""
from __future__ import annotations

import argparse
import hashlib
import os
import platform
import shutil
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import hub  # noqa: E402
import port  # noqa: E402
import vulkan_headers  # noqa: E402

MADE = port.ROOT / "build" / "mac"
PREFIX = MADE / "prefix"
OLDEST = "13.0"                         # macOS
# name: (from where, its sha256)
RELEASES = {
    "sdl": ("https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz",
            "60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427"),
    "freetype": ("https://download.savannah.gnu.org/releases/freetype/freetype-2.13.3.tar.xz",
                 "0550350666d427c74daeb85d5ac7bb353acba5f76956395995311a9c6f063289"),
    "moltenvk": ("https://github.com/KhronosGroup/MoltenVK/releases/download/v1.4.2/MoltenVK-macos.tar",
                 "f95765a6229cb7b915990a2890ce12ebe36a730b021545d3d52ae69ce4c4024e"),
}
OPTIONS = {
    "sdl": ["-DSDL_SHARED=OFF", "-DSDL_STATIC=ON", "-DSDL_TEST_LIBRARY=OFF", "-DSDL_CAMERA=OFF", "-DSDL_GPU=OFF",
            "-DSDL_RENDER=OFF", "-DSDL_JOYSTICK=OFF", "-DSDL_HAPTIC=OFF", "-DSDL_HIDAPI=OFF", "-DSDL_SENSOR=OFF"],
    "freetype": ["-DBUILD_SHARED_LIBS=OFF", "-DFT_REQUIRE_ZLIB=ON", "-DFT_DISABLE_PNG=ON", "-DFT_DISABLE_BZIP2=ON",
                 "-DFT_DISABLE_BROTLI=ON", "-DFT_DISABLE_HARFBUZZ=ON"],
}
CXX = "clang++"


def run(*command: str | Path) -> None:
    print("mac:", *command[:6], flush=True)
    subprocess.run(command, check=True, env=environment())


def environment() -> dict[str, str]:
    return {**os.environ, "MACOSX_DEPLOYMENT_TARGET": OLDEST, "PKG_CONFIG_PATH": str(PREFIX / "lib" / "pkgconfig"),
            "CPATH": str(PREFIX / "include")}


def source(name: str) -> Path:
    """A release, fetched, checked and unpacked."""
    url, wanted = RELEASES[name]
    where = MADE / name
    if not where.exists():
        data = vulkan_headers.download(url)
        if hashlib.sha256(data).hexdigest() != wanted:
            raise SystemExit(f"mac: {url} isn't the file it should be (sha256)")
        where.mkdir(parents=True)
        packed = where / url.rsplit("/", 1)[1]
        packed.write_bytes(data)
        subprocess.run(["tar", "xf", packed, "-C", where, "--strip-components=1"], check=True)
    return where


def libraries() -> int:
    for name, options in OPTIONS.items():
        made = MADE / f"{name}-build"
        run("cmake", "-S", source(name), "-B", made, "-DCMAKE_BUILD_TYPE=Release", f"-DCMAKE_INSTALL_PREFIX={PREFIX}",
            f"-DCMAKE_OSX_DEPLOYMENT_TARGET={OLDEST}", *options)
        run("cmake", "--build", made, "--parallel", str(os.cpu_count() or 4))
        run("cmake", "--install", made)
    source("moltenvk")
    return 0


def build(layouts: Path) -> int:
    link = [sys.executable, "-I", port.ROOT / "tools" / "port.py", "link", "--cxx", CXX, "--layouts-from", layouts]
    run(*link)
    run(*link, "--window", "headless", "--harness", "--net", "none")
    return 0


def pack() -> int:
    out = port.objects(CXX)
    whole = MADE / f"Moon2510-{port.version()}-macos-{platform.machine()}"
    shutil.rmtree(whole, ignore_errors=True)
    whole.mkdir(parents=True)
    molten = MADE / "moltenvk" / "MoltenVK" / "dynamic" / "dylib" / "macOS" / "libMoltenVK.dylib"
    for file in (out / "moon2510", out / "moon2510-headless-harness", out / hub.NAME, molten):
        shutil.copy2(file, whole / file.name)
    for name, licence in (("SDL3", MADE / "sdl" / "LICENSE.txt"), ("FreeType", MADE / "freetype" / "docs" / "FTL.TXT"),
                          ("MoltenVK", MADE / "moltenvk" / "LICENSE"), ("Moon2510", port.ROOT / "LICENSE")):
        shutil.copy2(licence, whole / f"LICENSE-{name}.txt")
    shutil.make_archive(str(whole), "zip", MADE, whole.name)
    print(f"mac: {whole.name}.zip")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("libraries")
    commands.add_parser("build").add_argument("layouts", type=Path)
    commands.add_parser("pack")
    args = parser.parse_args()
    if sys.platform != "darwin":
        print("mac: this isn't macOS")
        return 1
    return libraries() if args.command == "libraries" else build(args.layouts) if args.command == "build" else pack()


if __name__ == "__main__":
    sys.exit(main())
