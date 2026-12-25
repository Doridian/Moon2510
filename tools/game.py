"""Which game the tools work on, and where its files are.

Lost Souls, unless $MOON_GAME says e2150 (Escape from the Blue Planet, the
first one decompiled, on its way out of here). Each has its own import, Ghidra
project, map and config; the tools that read them take the paths from here.

The names in src/ carry the first game's addresses (FUN_00462c20). here()
gives the address of the same thing in the game the tools work on: the same
one in the first game, and in Lost Souls what config/lostsouls/pairs.tsv and
pairs-data.tsv pair with it.
"""
from __future__ import annotations

import functools
import os
import re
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
    filled: tuple[tuple[int, int], ...]     # its data, but for what starts as zero
    purecall: int               # the C runtime's _purecall, in vtables' slots without a function


GAMES = {
    "e2150": Game("Earth2150.exe", ROOT / "orig", ROOT / "e2150.sha1", ROOT / "ghidra", "e2150",
                  ROOT / "build", ROOT / "dump", ROOT / "config",
                  (0x00401000, 0x0072A92A), (0x00400000, 0x00A7E000),
                  ((0x0072B000, 0x0075A000), (0x00A6D000, 0x00A6E000)), 0x0071F1DF),
    "lostsouls": Game("LostSouls.exe", ROOT / "orig-lostsouls", ROOT / "lostsouls.sha1",
                      ROOT / "ghidra-lostsouls", "lostsouls", ROOT / "build" / "lostsouls",
                      ROOT / "dump" / "lostsouls", ROOT / "config" / "lostsouls",
                      (0x00401000, 0x0074577A), (0x00400000, 0x00AA1000),
                      ((0x00746000, 0x0077B000), (0x00A90000, 0x00A91000)), 0x00736BDF),
}

NAME = os.environ.get("MOON_GAME") or "lostsouls"
if NAME not in GAMES:
    raise SystemExit(f"game: MOON_GAME={NAME!r}: {' or '.join(GAMES)}")
THIS = GAMES[NAME]
EXE = THIS.orig / THIS.exe
MAP = THIS.build / "map"
CONFIG = THIS.config
FIRST = GAMES["e2150"]          # whose addresses the names in src/ carry
JOBS = int(os.environ.get("MOON_JOBS", "16"))   # how much the port's build does at once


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
    each line of config/<game>/pairs.tsv and pairs-data.tsv, if they exist;
    pairs-hand.tsv, found by reading, before both."""
    out: dict[int, int] = {}
    for one in reversed(pair_lists()):
        out.update(one)
    return out


def here(address: int) -> int | None:
    """Where the thing at an address of the first game's is in this one, or
    None if nothing says."""
    return address if THIS is FIRST else pairs().get(address)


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
        return a if NAME == "lostsouls" else None
    return here(a)


def old_hook() -> str:
    """What to say when the hook DLL isn't built from the objects and the
    table that are there, or isn't there; empty if it is. `make objects`
    makes the objects anew and not the DLL, so a game would play another
    table's functions."""
    made = THIS.build / "hook"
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
    make = f"MOON_GAME={NAME} make import" if THIS is FIRST else "make import"
    return f"no {EXE.relative_to(ROOT)}: run {make}"
