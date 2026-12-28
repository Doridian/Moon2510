#!/usr/bin/env python3
"""The port on a Mac (docs/PORT.md, "On a Mac"). Needs Xcode's command line tools, CMake,
pkg-config and Go (brew install cmake pkgconf go).

  mac.py libraries   SDL3 and FreeType from their releases' sources, each checked by its sha256,
                     into build/mac/, and MoltenVK's library
  mac.py layouts     where the original's globals have their parts, asked of a compiler for i386
                     and gdb in a container (docker), into build/mac/layouts.json
  mac.py build [WORDS]
                     the libraries where they're missing, the layouts where src/ has changed since,
                     and the program: tools/port.py link WORDS
  mac.py pack        Moon2510.app of it with a README, and build/mac/Moon2510-VERSION-macos-ARCH.zip
"""
from __future__ import annotations

import argparse
import hashlib
import os
import platform
import plistlib
import shutil
import subprocess
import sys
from pathlib import Path

HERE = sys.platform == "darwin"         # whether this is one: what the tools build here is for it
ROOT = Path(__file__).resolve().parent.parent
MADE = ROOT / "build" / "mac"
LAYOUTS = MADE / "layouts.json"
README = ROOT / "port" / "mac" / "README"
OLDEST = "13.0"                         # macOS
CXX = "clang++"
# What clang takes more there: the oldest system to run on, and no word about sprintf, which the game is full of
FLAGS = [f"-mmacosx-version-min={OLDEST}", "-Wno-deprecated-declarations"]
# c++filt's, for names as nm gives them on Linux, without a _ before each
AS_ON_LINUX = ["-n"] if HERE else []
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
# Where each is, by what it is: another version is fetched and built anew
PLACES = {name: MADE / f"{name}-{wanted[:12]}" for name, (_, wanted) in RELEASES.items()}
PREFIX = MADE / f"prefix-{hashlib.sha256(repr((RELEASES, OPTIONS, OLDEST)).encode()).hexdigest()[:12]}"
MOLTENVK = PLACES["moltenvk"] / "MoltenVK" / "dynamic" / "dylib" / "macOS" / "libMoltenVK.dylib"
IMAGE = "moon2510-layouts"
# What Linux needs for it: a compiler for i386 too, and gdb
CONTAINER = """FROM debian:trixie-slim
RUN apt-get update -qq && DEBIAN_FRONTEND=noninteractive apt-get install -qqy --no-install-recommends \\
    g++ g++-multilib gdb python3 git ca-certificates curl pkg-config libfreetype-dev zlib1g-dev
"""
IN_CONTAINER = """
set -e
cp -r /tree /work
cd /work
python3 -I tools/port.py link --cxx g++ --window headless --harness --net none --layouts-to /out/layouts.part
"""


def environment() -> dict[str, str]:
    """What's run here sees the libraries of libraries()."""
    if not HERE:
        return dict(os.environ)
    return {**os.environ, "MACOSX_DEPLOYMENT_TARGET": OLDEST, "PKG_CONFIG_PATH": str(PREFIX / "lib" / "pkgconfig")}


def libraries_of(package: str) -> list[str]:
    """What a library takes to be linked, itself in the program."""
    return subprocess.run(["pkg-config", "--static", "--libs", package], env=environment(), capture_output=True,
                          text=True, check=True).stdout.split()


def beside(program: Path) -> None:
    """MoltenVK's library where a program looks for it."""
    if MOLTENVK.exists():
        shutil.copy2(MOLTENVK, program.parent / MOLTENVK.name)


def run(*command: str | Path) -> None:
    print("mac:", *command[:6], flush=True)
    subprocess.run(command, check=True, env=environment())


def source(name: str) -> Path:
    """A release, fetched, checked and unpacked."""
    import vulkan_headers
    url, wanted = RELEASES[name]
    where = PLACES[name]
    if not where.exists():
        data = vulkan_headers.download(url, 600)
        if hashlib.sha256(data).hexdigest() != wanted:
            raise SystemExit(f"mac: {url} isn't the file it should be (sha256)")
        part = MADE / f"{name}.part"
        shutil.rmtree(part, ignore_errors=True)
        part.mkdir(parents=True)
        packed = part / url.rsplit("/", 1)[1]
        packed.write_bytes(data)
        subprocess.run(["tar", "xf", packed, "-C", part, "--strip-components=1"], check=True)
        part.rename(where)
    return where


def libraries() -> int:
    for name, options in OPTIONS.items():
        made = PREFIX.with_name(f"{PREFIX.name}-{name}")
        run("cmake", "-S", source(name), "-B", made, "-DCMAKE_BUILD_TYPE=Release", f"-DCMAKE_INSTALL_PREFIX={PREFIX}",
            f"-DCMAKE_OSX_DEPLOYMENT_TARGET={OLDEST}", *options)
        run("cmake", "--build", made, "--parallel", str(os.cpu_count() or 4))
        run("cmake", "--install", made)
    source("moltenvk")
    return 0


def layouts() -> int:
    """Only what git tracks goes into the container."""
    if not shutil.which("docker"):
        print("mac: no docker here: on Linux, tools/port.py link --layouts-to FILE writes it")
        return 1
    tree = MADE / "tree"
    shutil.rmtree(tree, ignore_errors=True)
    tree.mkdir(parents=True)
    listed = subprocess.run(["git", "ls-files", "-z", "-co", "--exclude-standard"], cwd=ROOT, capture_output=True, check=True).stdout
    for name in filter(None, listed.decode().split("\0")):
        if (ROOT / name).is_file() and not name.startswith("art/"):
            (tree / name).parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(ROOT / name, tree / name)
    subprocess.run(["docker", "build", "-q", "--platform", "linux/amd64", "-t", IMAGE, "-"], input=CONTAINER.encode(), check=True)
    # (its objects are kept for the next time)
    run("docker", "run", "--rm", "--platform", "linux/amd64", "-e", "MOON_CACHE=/out/cache", "-e", "MOON_QUEUE=off",
        "-v", f"{tree}:/tree:ro", "-v", f"{MADE}:/out", IMAGE, "sh", "-c", IN_CONTAINER)
    (MADE / "layouts.part").replace(LAYOUTS)
    shutil.rmtree(tree)
    return 0


def build(words: list[str]) -> int:
    if not (PREFIX / "lib" / "pkgconfig" / "sdl3.pc").exists() or not MOLTENVK.exists():
        libraries()
    import port
    if not port.are_current(LAYOUTS) and layouts():
        return 1
    run(sys.executable, "-I", ROOT / "tools" / "port.py", "link", *words)
    return 0


def icon(to: Path) -> bool:
    """The port's icon as a Mac has it, drawn by the system from the SVG."""
    drawn, sizes = MADE / "icon", MADE / "moon2510.iconset"
    for one in (drawn, sizes):
        shutil.rmtree(one, ignore_errors=True)
        one.mkdir(parents=True)
    svg = ROOT / "port" / "appimage" / "moon2510.svg"
    subprocess.run(["sips", "-s", "format", "png", "-z", "1024", "1024", svg, "--out", drawn / "whole.png"], capture_output=True, check=False)
    if not (drawn / "whole.png").exists():
        return False
    for size in (16, 32, 128, 256, 512):
        for scale in (1, 2):
            name = f"icon_{size}x{size}{'@2x' if scale == 2 else ''}.png"
            subprocess.run(["sips", "-z", str(size * scale), str(size * scale), drawn / "whole.png", "--out", sizes / name],
                           capture_output=True, check=True)
    return subprocess.run(["iconutil", "-c", "icns", sizes, "-o", to], check=False).returncode == 0


def not_every_macs(program: Path) -> list[str]:
    """The libraries that a program asks for and that are neither the system's nor in the app."""
    asked = subprocess.run(["otool", "-L", program], capture_output=True, text=True, check=True).stdout
    names = {line.split(" (")[0].strip() for line in asked.splitlines() if line.startswith("\t")}
    ours = {file.name for file in program.parent.iterdir()}
    return sorted(name for name in names if not name.startswith(("/usr/lib/", "/System/Library/"))
                  and not (name.rsplit("/", 1)[-1] in ours and (name.startswith("@") or "/" not in name)))


def pack() -> int:
    import hub
    import licences
    import port
    out = port.objects(CXX)
    folder = MADE / "Moon2510"
    app = folder / "Moon2510.app"
    shutil.rmtree(folder, ignore_errors=True)
    code, resources = app / "Contents" / "MacOS", app / "Contents" / "Resources"
    code.mkdir(parents=True)
    resources.mkdir()
    for file in (out / "moon2510", out / hub.NAME, MOLTENVK):
        shutil.copy2(file, code / file.name)
    for file in sorted(code.iterdir()):
        if strange := not_every_macs(file):
            print(f"mac: {file.name} asks for what not every Mac has: {', '.join(strange)}")
            return 1
    shutil.copytree(ROOT / "art" / "pictures", resources / "share" / "moon2510" / "pictures")   # port/runtime/main.cpp, shipped
    shutil.copytree(port.models.MADE, resources / "share" / "moon2510" / "models")
    texts = resources / "licences"
    licences.copy(texts, port.version(), CXX)
    for name, licence in (("SDL3", PLACES["sdl"] / "LICENSE.txt"), ("FreeType", PLACES["freetype"] / "docs" / "FTL.TXT"),
                          ("MoltenVK", PLACES["moltenvk"] / "LICENSE")):
        shutil.copy2(licence, texts / f"{name}.txt")
    about = {"CFBundleName": "Moon2510", "CFBundleDisplayName": "Moon2510", "CFBundleIdentifier": "io.github.doridian.moon2510",
             "CFBundleExecutable": "moon2510", "CFBundlePackageType": "APPL", "CFBundleVersion": "1",
             "CFBundleShortVersionString": port.version(), "LSMinimumSystemVersion": OLDEST, "NSHighResolutionCapable": True,
             "LSApplicationCategoryType": "public.app-category.strategy-games"}
    if icon(resources / "moon2510.icns"):
        about["CFBundleIconFile"] = "moon2510"
    else:
        print("mac: the icon couldn't be drawn, the app has none")
    (app / "Contents" / "Info.plist").write_bytes(plistlib.dumps(about))
    # (without a developer's name: Apple's processors run nothing that isn't signed at all)
    run("codesign", "--force", "--deep", "--sign", "-", app)
    run("codesign", "--verify", "--deep", "--strict", app)
    (folder / "README.txt").write_text(README.read_text().replace("@VERSION@", port.version()).replace("@SOURCE@", licences.SOURCE))
    packed = MADE / f"Moon2510-{port.version()}-macos-{platform.machine()}.zip"
    # (files of what else the system knows of them would break the signature, unpacked by others than Apple's)
    run("ditto", "-c", "-k", "--norsrc", "--noextattr", "--keepParent", folder, packed)
    print(f"mac: {packed.relative_to(ROOT)}")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("command", choices=("libraries", "layouts", "build", "pack"))
    args, words = parser.parse_known_args()
    if words and args.command != "build":
        parser.error(f"unknown: {' '.join(words)}")
    if not HERE:
        print("mac: this isn't macOS")
        return 1
    return {"libraries": libraries, "layouts": layouts, "build": lambda: build(words), "pack": pack}[args.command]()


if __name__ == "__main__":
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    sys.exit(main())
