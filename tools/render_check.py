#!/usr/bin/env python3
"""The drawing's test (port/render/tests/, docs/PORT.md, "Vulkan").

  render_check.py [--on card|software] [--cxx clang++]
        builds port/render/'s Vulkan with the test and runs it, on a display that
        no screen shows. It needs nothing of the game's.
        card: this machine's graphics card, in a gamescope.
        software: Mesa's Vulkan that computes in software (lavapipe), in an Xvfb.
        Its driver is the one that $VK_DRIVER_FILES names, or $MOON_LAVAPIPE (flake.nix),
        or the system's.
        Without --on: the card where there's one and a gamescope, else software.
        On a Mac: its graphics by MoltenVK, in a window that's seen for a moment, once, and
        without the validation layers.

Each run is done twice: with the validation layers, and without them as players have
it, since a driver gives other names to things then. Whatever the layers say is a
failure; where they aren't installed, a line says so. Without any Vulkan that's one in CI, and elsewhere nothing is tried.
"""
from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import mac  # noqa: E402
import platform_check  # noqa: E402
import port  # noqa: E402
import port_replay  # noqa: E402

SIZE = ("1024", "768")                          # of the display. X only tells of windows that lie on it as a whole
LONGEST = 300                                   # seconds
NO_VULKAN = "render: no Vulkan here"            # port/render/tests/main.cpp's


def has_card() -> bool:
    return bool(shutil.which("gamescope")) and any(Path("/dev/dri").glob("renderD*"))


def software_driver() -> str | None:
    """The file that tells Vulkan's library of lavapipe."""
    if asked := os.environ.get("VK_DRIVER_FILES") or os.environ.get("MOON_LAVAPIPE"):
        return asked
    found = [f for top in ("/usr/share", "/usr/local/share", "/etc") for f in Path(top, "vulkan/icd.d").glob("lvp_icd*.json")]
    return str(found[0]) if found else None


def build(cxx: str) -> Path | None:
    """The test's program; None: it can't be built here."""
    sdl, freetype = platform_check.package("sdl3"), platform_check.package("freetype2")
    headers = port.vulkan()
    if sdl is None or freetype is None or headers is None:
        print("render: it takes SDL3, FreeType (pkg-config sdl3 freetype2) and Vulkan's headers (tools/vulkan_headers.py)")
        return None
    out = port.ROOT / "build" / "render" / Path(cxx).name
    out.mkdir(parents=True, exist_ok=True)
    render = port.PORT / "render"
    layer = port.PORT / "platform"
    sources = [f for pattern in ("*.cpp", *(f"{one}/*.cpp" for one in port.SYSTEMS[port.system_of(cxx)])) for f in sorted(layer.glob(pattern)) if not f.name.startswith("game_")]
    sources += [*sorted(layer.glob("sdl/*.cpp")), render / "times.cpp", *sorted(render.glob("vulkan/*.cpp")),
                *sorted(render.glob("tests/*.cpp"))]
    good = platform_check.build(cxx, sources, [*sdl[0], *freetype[0], f"-isystem{headers}"],
                                [*sdl[1], *freetype[1], "-ldl", "-lz"], out / "tests")
    return out / "tests" if good else None


def run_on_card(program: Path, checked: bool) -> str:
    # (gamescope's own layer does what the validation layers would hold against us)
    env = {name: value for name, value in os.environ.items() if name not in ("DISPLAY", "WAYLAND_DISPLAY")}
    return said_by([*port_replay.on_the_card(*SIZE), str(program)], env | {"DISABLE_GAMESCOPE_WSI": "1"}, checked)


def run_in_software(program: Path, driver: str, checked: bool) -> str:
    read, write = os.pipe()
    with subprocess.Popen(["Xvfb", "-displayfd", str(write), "-screen", "0", f"{'x'.join(SIZE)}x24", "-nolisten", "tcp"],
                          pass_fds=(write,), stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL) as screen:
        os.close(write)
        try:
            with os.fdopen(read) as said:
                display = said.readline().strip()
            if not display:
                return "render: Xvfb didn't start"
            return said_by([str(program)], {**os.environ, "DISPLAY": f":{display}", "WAYLAND_DISPLAY": "",
                                            "SDL_VIDEO_DRIVER": "x11", "VK_DRIVER_FILES": driver}, checked)
        finally:
            screen.terminate()


def said_by(command: list[str], env: dict[str, str], checked: bool) -> str:
    env = {name: value for name, value in env.items() if name != "MOON_VULKAN_CHECK"}
    done = subprocess.run(command, env=env | ({"MOON_VULKAN_CHECK": "1"} if checked else {}), stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          text=True, errors="replace", timeout=LONGEST, check=False)
    # (gamescope tells much of its own)
    return "\n".join(line for line in done.stdout.splitlines() if line.startswith(("render:", "moon2510:")))


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--on", choices=("card", "software"))
    parser.add_argument("--cxx", default="clang++")
    args = parser.parse_args()
    if mac.HERE:
        return on_a_mac(args.cxx)
    on = args.on or ("card" if has_card() else "software")
    driver = software_driver()
    if on == "software" and (not driver or not shutil.which("Xvfb")):
        print(f"{NO_VULKAN}: no graphics card with a gamescope, and no lavapipe (mesa-vulkan-drivers) with an Xvfb")
        return nothing_tried(args.on)
    program = build(args.cxx)
    if program is None:
        return 1
    good = True
    for checked in (True, False):
        said = run_on_card(program, checked) if on == "card" else run_in_software(program, str(driver), checked)
        print(said)
        if NO_VULKAN in said:
            return nothing_tried(args.on)
        if on == "software" and "llvmpipe" not in said:
            print("render: that isn't lavapipe")
            return 1
        checks = said.count("vulkan check: ")
        if checks:
            print(f"render: the validation layers said {checks} things")
        good = good and said.endswith("render: ok") and not checks
    return 0 if good else 1


def on_a_mac(cxx: str) -> int:
    """By MoltenVK, in a window that the desktop shows for a moment: there's no hidden screen, and the
    validation layers aren't in MoltenVK's release."""
    program = build(cxx)
    if program is None:
        return 1
    mac.source("moltenvk")
    mac.beside(program)
    said = said_by([str(program)], dict(os.environ), checked=False)
    print(said)
    return 0 if said.endswith("render: ok") else 1


def nothing_tried(asked: str | None) -> int:
    print("render: nothing was tried")
    return 1 if asked or "CI" in os.environ else 0


if __name__ == "__main__":
    sys.exit(main())
