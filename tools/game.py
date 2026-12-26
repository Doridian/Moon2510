"""The game's files: the player's (orig-lostsouls/), what's derived from them
(ghidra-lostsouls/, build/lostsouls/, dump/lostsouls/) and what we know of them
(config/lostsouls/). The tools take the paths from here.

A name with an address in it (FUN_0046ded0) says where the thing is.
"""
from __future__ import annotations

import os
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ORIG = ROOT / "orig-lostsouls"          # the player's files (make import), ignored by git
SUMS = ROOT / "lostsouls.sha1"          # their sha1s
GHIDRA = ROOT / "ghidra-lostsouls"      # the Ghidra project's directory
PROJECT = "lostsouls"                   # and its name
BUILD = ROOT / "build" / "lostsouls"    # what's derived
DUMP = ROOT / "dump" / "lostsouls"      # and what's extracted
CONFIG = ROOT / "config" / "lostsouls"  # the shared names, regions, classes, hooks
EXE = ORIG / "LostSouls.exe"
MAP = BUILD / "map"
TEXT = 0x00401000, 0x0074577A           # .text
IMAGE = 0x00400000, 0x00AA1000          # the loaded executable
PURECALL = 0x00736BDF                   # the C runtime's _purecall, in vtables' slots without a function
FILLED = (0x00746000, 0x0077B000), (0x00A90000, 0x00A91000)      # its data, but for what starts as zero
JOBS = int(os.environ.get("MOON_JOBS", "16"))   # how much the port's build does at once


def named(name: str) -> int | None:
    """The address in a plain name of src/'s: FUN_x, DAT_x, Class_x::FUN_y,
    Class_x::vftable, FUN_x_s12 (one function in several of a class's slots),
    FUN_x_twin (another of ours that the linker made one with FUN_x). A name of
    ours (config/lostsouls/names*.tsv) is what it stands for. None if there's
    none in it."""
    import names
    m = re.search(r"_([0-9a-fA-F]{8})(?:_s\d+)?(?:_twin\d*)?(?:::vftable)?$", names.old(name))
    return int(m.group(1), 16) if m else None


def old_hook() -> str:
    """What to say when the hook DLL isn't built from the objects and the
    table that are there, or isn't there; empty if it is. `make objects`
    makes the objects anew and not the DLL, so a game would play another
    table's functions."""
    made = BUILD / "hook"
    built = [made / "e2150hook.dll", made / "e2150load.exe"]
    if not all(f.exists() for f in built):
        return "no hook DLL: run make hook"
    of = min(f.stat().st_mtime for f in built)
    newer = [f for f in (CONFIG / "hooks.tsv", CONFIG / "probes.tsv", *sorted((made / "obj").rglob("*.obj")))
             if f.exists() and f.stat().st_mtime > of]
    if not newer:
        return ""
    more = f" and {len(newer) - 1} more" if len(newer) > 1 else ""
    return f"the hook DLL is older than {newer[0].relative_to(ROOT)}{more}: run make hook"


def missing() -> str:
    """What to say when the executable isn't there."""
    return f"no {EXE.relative_to(ROOT)}: run make import"
