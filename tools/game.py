"""Which game the tools work on, and where its files are.

$MOON_GAME chooses: e2150 (Escape from the Blue Planet, the first one
decompiled) or lostsouls (Lost Souls). Each has its own import, Ghidra
project, map and config; the tools that read them take the paths from here.
"""
from __future__ import annotations

import os
from pathlib import Path
from typing import NamedTuple

ROOT = Path(__file__).resolve().parent.parent


class Game(NamedTuple):
    exe: str                    # the executable, in orig
    orig: Path                  # the player's files (make import), ignored by git
    sums: Path                  # their sha1s
    ghidra: Path                # the Ghidra project's directory
    project: str                # and its name
    build: Path                 # what's derived: map/
    dump: Path                  # and what's extracted
    config: Path                # the shared names, regions, classes, hooks
    text: tuple[int, int]       # .text
    image: tuple[int, int]      # the loaded executable


GAMES = {
    "e2150": Game("Earth2150.exe", ROOT / "orig", ROOT / "e2150.sha1", ROOT / "ghidra", "e2150",
                  ROOT / "build", ROOT / "dump", ROOT / "config",
                  (0x00401000, 0x0072A92A), (0x00400000, 0x00A7E000)),
    "lostsouls": Game("LostSouls.exe", ROOT / "orig-lostsouls", ROOT / "lostsouls.sha1",
                      ROOT / "ghidra-lostsouls", "lostsouls", ROOT / "build" / "lostsouls",
                      ROOT / "dump" / "lostsouls", ROOT / "config" / "lostsouls",
                      (0x00401000, 0x0074577A), (0x00400000, 0x00AA1000)),
}

NAME = os.environ.get("MOON_GAME", "e2150")
if NAME not in GAMES:
    raise SystemExit(f"game: MOON_GAME={NAME!r}: {' or '.join(GAMES)}")
THIS = GAMES[NAME]
EXE = THIS.orig / THIS.exe
MAP = THIS.build / "map"
CONFIG = THIS.config
