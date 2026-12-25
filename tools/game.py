"""The game's files: the player's (orig-lostsouls/), what's derived from them
(ghidra-lostsouls/, build/lostsouls/, dump/lostsouls/) and what we know of them
(config/lostsouls/). The tools take the paths from here.

Address names in src/ still carry the first game's addresses, with Lost Souls'
in those with LS before them: here() gives Lost Souls' for one, from
config/lostsouls/pairs*.tsv.
"""
from __future__ import annotations

import functools
import os
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
# $MOON_GAME chose among two games once, and our own scripts may still say it
if os.environ.get("MOON_GAME") not in (None, "", "lostsouls"):
    raise SystemExit(f"game: MOON_GAME={os.environ['MOON_GAME']!r}: there's only Lost Souls here")

ORIG = ROOT / "orig-lostsouls"          # the player's files (make import), ignored by git
SUMS = ROOT / "lostsouls.sha1"          # their sha1s
GHIDRA = ROOT / "ghidra-lostsouls"      # the Ghidra project's directory
PROJECT = "lostsouls"                   # and its name
BUILD = ROOT / "build" / "lostsouls"    # what's derived
DUMP = ROOT / "dump" / "lostsouls"      # and what's extracted
CONFIG = ROOT / "config" / "lostsouls"  # the shared names, regions, classes, hooks
FIRST = ROOT / "config"                 # the first game's, until the names carry Lost Souls' addresses
EXE = ORIG / "LostSouls.exe"
MAP = BUILD / "map"
TEXT = 0x00401000, 0x0074577A           # .text
IMAGE = 0x00400000, 0x00AA1000          # the loaded executable
PURECALL = 0x00736BDF                   # the C runtime's _purecall, in vtables' slots without a function


def pair_lists() -> list[dict[int, int]]:
    """Each list of pairs there is, the one that counts first."""
    out: list[dict[int, int]] = []
    for path in (CONFIG / "pairs-hand.tsv", CONFIG / "pairs.tsv", CONFIG / "pairs-data.tsv"):
        one: dict[int, int] = {}
        if path.exists():
            for line in path.read_text().splitlines():
                at = [c for c in line.split("\t") if re.fullmatch(r"[0-9a-f]{8}", c)]
                if len(at) > 1 and not line.startswith("#"):
                    one.setdefault(int(at[0], 16), int(at[1], 16))
        out.append(one)
    return out


def pairs_differ() -> list[str]:
    """The addresses that two lists pair with different ones: one is wrong,
    and what's bound by it calls another function than the game does."""
    hand, *others = pair_lists()
    return [f"{a:08x} is {hand[a]:08x} in pairs-hand.tsv, {one[a]:08x} in pairs.tsv or pairs-data.tsv"
            for one in others for a in sorted(hand.keys() & one.keys()) if hand[a] != one[a]]


@functools.cache
def pairs() -> dict[int, int]:
    """The first game's address -> this one's: the first two addresses in
    each line of config/lostsouls/pairs.tsv and pairs-data.tsv, if they exist;
    pairs-hand.tsv, found by reading, before both."""
    out: dict[int, int] = {}
    for one in reversed(pair_lists()):
        out.update(one)
    return out


def here(address: int) -> int | None:
    """Where the thing at an address of the first game's is in this one, or
    None if nothing says."""
    return pairs().get(address)


def named(name: str) -> int | None:
    """The address in a plain name of src/'s, in the game the tools work on:
    FUN_x, DAT_x, Class_x::FUN_y, Class_x::vftable, FUN_x_s12 (one function in
    several of a class's slots) carry the first game's, LS_x, LSDAT_x and
    LSClass_x Lost Souls' own. A name of ours (config/lostsouls/names*.tsv) is
    what it stands for. None if there's none in it, or no pair."""
    import names
    name = names.old(name)
    m = re.search(r"(\w*)_([0-9a-fA-F]{8})(?:_s\d+|::vftable)?$", name)
    if m is None:
        return None
    a = int(m.group(2), 16)
    if re.fullmatch(r"(?:thunk_)?LS(?:FUN|DAT|Class|Type)?", m.group(1)):
        return a
    return here(a)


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
