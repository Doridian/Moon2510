"""The build for Windows (docs/PORT.md, "For Windows"): its compiler, its libraries,
and Wine, which runs its programs here.
"""
from __future__ import annotations

import os
import shutil
import subprocess
from collections.abc import Iterable
from pathlib import Path

import game

CXX = "x86_64-w64-mingw32-g++"          # MinGW-w64's GCC, with the newer C runtime (flake.nix, windows)


STACK = 8 << 20                         # bytes of each thread's stack: Linux' usual, Windows' is 1 MB
# The system's that the port's own side asks (port/platform/windows/)
SYSTEM_LIBRARIES = ["-lshell32", "-lole32", "-luuid", "-ladvapi32"]


def made_by(cxx: str) -> bool:
    """Whether what a compiler makes is for Windows."""
    return "mingw" in Path(cxx).name


def tool(cxx: str, name: str) -> str:
    """The nm, objcopy or the like that goes with a compiler."""
    return cxx.removesuffix("g++") + name if made_by(cxx) else name


def libraries() -> Path | None:
    """Where zlib, FreeType and mcfgthread are for Windows, with include/ and lib/."""
    said = os.environ.get("MOON_WINDOWS")
    return Path(said) if said else None


def names_taken(cxx: str, defined: Iterable[str]) -> list[str]:
    """Those of our objects' names that Windows' libraries have, too: port/include/windows_names.h
    lacks them. A library's call of its own would come to ours."""
    theirs: set[str] = set()
    for library in ("kernel32", "user32", "gdi32", "advapi32", "shell32", "ole32", "winmm", "version", "ucrtbase"):
        file = subprocess.run([cxx, f"-print-file-name=lib{library}.a"], capture_output=True, text=True, check=True).stdout.strip()
        listed = subprocess.run([tool(cxx, "nm"), "-g", "--defined-only", file], capture_output=True, text=True, check=False).stdout
        theirs |= {line.split()[-1] for line in listed.splitlines() if len(line.split()) == 3}
    return sorted(theirs & set(defined))


def with_weak_tables(cxx: str, obj: Path, names: list[tuple[str, str]]) -> Path:
    """An object whose vtables give way to the original's, as they do on Linux where gcc's are
    weak already: itself if it has none, else a copy. Only those it has are named: one that it
    only uses would be weak too, and then nobody misses it."""
    tables = [name for kind, name in names if kind not in "Uw" and name.startswith("_ZTV")]
    if not tables:
        return obj
    copies = obj.parent / "weak"
    copies.mkdir(exist_ok=True)
    subprocess.run([tool(cxx, "objcopy"), *(f"--weaken-symbol={t}" for t in tables), str(obj), str(copies / obj.name)], check=True)
    return copies / obj.name


def cannot_build(window: str, net: str) -> str:
    """Why a build isn't there for Windows, or nothing."""
    if window != "headless" or net not in ("", "none"):
        return "the build for Windows has no window and no network game yet: --window headless, --net none"
    if shutil.which(CXX) is None or libraries() is None:
        return f"{CXX} and its libraries aren't here: nix develop .#windows has them"
    return ""


# --- Wine ------------------------------------------------------------------------------

def prefix() -> Path:
    """Its directory for these programs, never the player's own: $MOON_WINE, or one in build/."""
    return Path(os.environ.get("MOON_WINE") or game.BUILD / "wine").resolve()


def environment() -> dict[str, str]:
    """What Wine needs to know: where its directory is, that nothing is to be shown or said, and
    that it needs neither of the packages it would ask for (.NET, a browser)."""
    return {"WINEPREFIX": str(prefix()), "WINEDEBUG": os.environ.get("WINEDEBUG", "-all"), "WINEDLLOVERRIDES": "mscoree,mshtml="}


def path(of: Path | str) -> str:
    """A path of this system as a program in Wine has it."""
    return "Z:" + str(of)


def fonts() -> Path:
    """Where this system has the fonts the game's texts are drawn with: a prefix of Wine's has none,
    and the player's directory may (docs/PORT.md, "The text")."""
    r = subprocess.run(["fc-match", "-f", "%{file}", "Liberation Sans:style=Regular"], capture_output=True, text=True, check=True)
    found = Path(r.stdout)
    if found.name != "LiberationSans-Regular.ttf":
        raise FileNotFoundError("Liberation Sans isn't installed, which the game's texts are drawn with")
    return found.parent
