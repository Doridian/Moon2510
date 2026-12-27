#!/usr/bin/env python3
"""Sessions whose players haven't the same game, among native programs on this
machine (docs/NETPLAY.md, "The same game"), and what's asked of a player's files.

  same_check.py [--only NAME,...] [--shots DIR] [--place NAME] [--windows N,...|all]

Each session is of the port's harness (tools/port.py link --harness), on
hidden displays, over the hub in tools/netplay.py. The first program is the host and
has a map that the game doesn't come with; the second has the same map.
The third is the one that differs:

  missing     it hasn't got the map
  differs     it has another map with the same id
  late        it hasn't got the map, which the host chooses only as it starts
  parameters  a number in its parameter file is another one
  scripts     it has a script more for its units
  program     it's a program of another version
  mods        it has a mod on that the host hasn't
  hostmods    the host and one more have a mod on that it hasn't
  mends       it has the original's faults mended, which the others haven't (fixes.h)
  same        nothing differs: all three play, or this check says nothing
  names       all have the same mod on, but its files' names are written otherwise: all three play

It has to be told why in plain words, and the others too; and the game has to
begin without it, or it with it. Then files:

  asked       the host asks for a saved game of the guest's, and sends one of its own:
              it gets nothing, the guest takes nothing, and both have a line in the log
  wanted      a guest that wants the map that it hasn't got gets nothing
  sent        the same as `asked` with files allowed in both: they arrive, so the
              check for them can fail

--windows: these programs are the build for Windows, in Wine, the others Linux'. They
talk by the port's own hub then, so all of them are linked with --net hub.
"""
from __future__ import annotations

import argparse
import os
import struct
import sys
import tempfile
import time
from collections.abc import Callable
from dataclasses import dataclass, field
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import heavy  # noqa: E402
import mis  # noqa: E402
import netplay  # noqa: E402
import wd  # noqa: E402

MAP = "Made for a test"
MAP_ID, GROUND_ID, SAVED_ID, OTHER_ID, SCRIPT_ID = (bytes([n]) * 16 for n in range(0x51, 0x56))
SAVED = {"Players/Somebody/A game.sav": SAVED_ID, "Players/Somebody/Another.sav": OTHER_ID}
WORDS = {
    "missing": (f"({MAP}) isn't on this computer.", "I don't have the map"),
    "differs": (f"({MAP}) on this computer isn't the host's.", "I have another file of the map"),
    "parameters": ("Your game files differ from the host's: parameters.", "my game files differ from yours"),
    "scripts": ("Your game files differ from the host's: units' scripts.", "my game files differ from yours"),
    "program": ("The host has another version of Moon2510", "I have another version of Moon2510"),
    "mods": ("The host plays without mods. Turn yours off in Mods to join.", "I have other mods: Ours."),
    "hostmods": ("The host uses these mods: Ours. Turn on the same ones in Mods to join.", "I have no mods."),
    "mends": ("The host plays by other rules (MOON_MENDS)", "I play by other rules (MOON_MENDS)"),
}
MODS_ON = b'[Software\\Reality Pump\\LostSouls\\BaseGame\\Moon2510]\nMods="Ours"\n'
WORDS["late"] = WORDS["missing"]


def on_its_own(entry: wd.Entry, body: bytes, id_: bytes, name: bytes | None = None) -> bytes:
    """A member of an archive as a file on its own."""
    flags = entry.flags & (wd.NAME | wd.VALUE) | wd.ID
    return wd.Header(flags, name or entry.name, entry.value, id_).pack() + body


def guid(id_: bytes) -> str:
    a, b, c = struct.unpack_from("<IHH", id_)
    return f"{a:08x}-{b:04x}-{c:04x}-{id_[8:10].hex()}-{id_[10:].hex()}"


@dataclass
class Files:
    """What the programs get, made of the game's own files in ignored directories."""
    map: dict[str, bytes] = field(default_factory=dict)
    other_map: dict[str, bytes] = field(default_factory=dict)
    parameters: dict[str, bytes] = field(default_factory=dict)
    script: dict[str, bytes] = field(default_factory=dict)
    mod: dict[str, bytes] = field(default_factory=dict)
    renamed_mod: dict[str, bytes] = field(default_factory=dict)

    def __init__(self) -> None:
        all_ = {e.path.decode("latin-1").lower(): (e, body) for _, e, body in wd.loaded(
            lambda p: p.lower().endswith((b".mis", b".lnd", b".par", b"units\\tank.ecomp")))}
        for path, (entry, body) in sorted(all_.items()):
            if not path.endswith(".mis") or "!" in path:
                continue
            level = mis.parse(body, entry.value)
            if sum(slot.flags & 1 for slot in level.slots) >= 4:
                break
        ground, land = next((e, b) for e, b in all_.values() if e.id == level.land_id)
        name = MAP.encode()
        level.land_id = GROUND_ID
        self.map = {f"Levels/{MAP}.mis": on_its_own(entry, level.pack(), MAP_ID, name),
                    f"Levels/{MAP}.lnd": on_its_own(ground, land, GROUND_ID, name)}
        level.resources += 1
        self.other_map = {**self.map, f"Levels/{MAP}.mis": on_its_own(entry, level.pack(), MAP_ID, name)}
        entry, body = next(v for k, v in all_.items() if k.endswith(".par"))
        at = len(body) - 5                  # (somewhere in the last entry)
        self.parameters = {"Parameters/EARTH2150.par": on_its_own(entry, body[:at] + bytes([body[at] ^ 1]) + body[at + 1:],
                                                                  entry.id or bytes(16))}
        entry, body = next(v for k, v in all_.items() if k.endswith(".ecomp"))
        self.script = {"Scripts/Units/Own.ecoMP": on_its_own(entry, body, SCRIPT_ID, b"Own")}
        self.mod = {f"mods/Ours/{path}": content for path, content in self.script.items()} | {"moon2510.ini": MODS_ON}
        self.renamed_mod = {name if name == "moon2510.ini" else f"mods/Ours/{name.removeprefix('mods/Ours/').upper()}": content
                            for name, content in self.mod.items()}


def new_hub(socket: str) -> netplay.Hub | netplay.OwnHub:
    """The tests' at this place, or the one in the first program."""
    return netplay.OwnHub(netplay.directory_of(0) / "invite", 1, 0, 0, 0) if netplay.OWN_HUB else netplay.Hub(socket)


class Session:
    def __init__(self, name: str, hub: netplay.Hub | netplay.OwnHub, shots: Path | None) -> None:
        self.name, self.hub, self.shots = name, hub, shots
        self.programs: list[netplay.Program] = []

    def add(self, files: dict[str, bytes], extra: dict[str, str]) -> netplay.Program:
        i = len(self.programs)
        came = self.came(i)
        netplay.trace_of(i).unlink(missing_ok=True)
        extra = {"MOON_NET_LINES": "1", "E2150_TRACE": "NUL" if i in netplay.ON_WINDOWS else os.devnull, **extra}
        program = netplay.Program(i, 1,
                                  ["--join", self.hub.invite(i + 1)] if i else ["--host", self.hub.listens],
                                  extra, [], True, files)
        self.programs.append(program)
        # One after the other, so that each has its number
        netplay.wait(self.programs, f"program {i} at the hub", lambda: self.hub.ready() and self.came(i) > came, 60)
        return program

    def came(self, i: int) -> int:
        """How many have come so far. One with another game leaves within a tenth of a second, so who's there
        at the moment doesn't tell."""
        if isinstance(self.hub, netplay.OwnHub):        # (that one's own word for it)
            return int(i < len(self.programs) and "part in the session is" in self.log(i))
        return len(self.hub.members) + len(self.hub.left)

    def log(self, i: int) -> str:
        return "".join((self.programs[i].directory / file).read_text(errors="replace")
                       for file in ("log.txt", "hook.log") if (self.programs[i].directory / file).exists())

    def wait(self, what: str, there: Callable[[], bool], seconds: int = 60) -> None:
        netplay.wait(self.programs, f"{self.name}: {what}", there, seconds)

    def says(self, i: int, words: str, seconds: int = 60) -> None:
        self.wait(f"program {i} says {words!r}", lambda: words in self.log(i), seconds)

    def plays(self, i: int) -> bool:
        return "part in the session is 0xc" in self.log(i) or "part in the session is 0xd" in self.log(i)

    def pictures(self, after: str = "") -> None:
        for program in self.programs if self.shots else []:
            assert self.shots
            program.picture(self.shots / f"{self.name}{after}-{program.index}.png")

    def stop(self) -> None:
        self.pictures()
        for program in self.programs:
            program.stop()


class Bad(Exception):
    pass


def somebody_differs(it: Session, files: Files) -> None:
    """Three programs, of which the third has another game, or the same."""
    late = {"MOON_NET_MAP_LATE": "1", "MOON_NET_MAP": "6"} if it.name == "late" else {}
    players = 3 if it.name in ("same", "names", "late") else 2
    host = files.map | (files.mod if it.name in ("hostmods", "names") else {})
    it.add(host, {"MOON_NET_START": str(players), "MOON_NET_MAP_FILE": MAP, **late})
    others = {"missing": {}, "late": {}, "differs": files.other_map, "parameters": files.map | files.parameters,
              "scripts": files.map | files.script, "mods": files.map | files.mod, "names": files.map | files.renamed_mod}
    # The one that differs comes first: it's there when the others are ready
    it.add(others.get(it.name, files.map), {"program": {"MOON_NET_PROGRAM": "1"}, "mends": {"MOON_MENDS": "all"}}.get(it.name, {}))
    if it.name not in ("same", "names", "late"):
        here, told = WORDS[it.name]
        it.says(1, here)
        it.says(0, told)
        time.sleep(3)
        it.pictures("-told")
        if "the page's lines are gone" in it.log(1):
            raise Bad("the words on the guest's page are gone at once")
        if it.plays(0) or it.plays(1):
            raise Bad("a game has begun")
    it.add(host, {})
    it.wait("the game", lambda: it.plays(0) and it.plays(2), 90)
    if "nothing is read of" in it.log(0) + it.log(1):
        raise Bad("files were compared without being read")
    if it.name in ("same", "names"):
        it.wait("the third in the game", lambda: it.plays(1), 30)
        return
    if it.name == "late":
        here, told = WORDS[it.name]
        it.says(1, here)
        it.says(0, told)
    time.sleep(3)
    if it.plays(1):
        raise Bad("the one that differs plays")
    if it.name in ("missing", "differs", "late"):
        it.wait("the first told why it's out",
                lambda: any("You were removed from the game." in line and WORDS[it.name][0] in line
                            for line in it.log(1).splitlines()), 30)


def files_are_asked_for(it: Session, files: Files) -> None:
    saved = {name: wd.Header(wd.ID, None, None, id_).pack() + name.encode() * 5000 for name, id_ in SAVED.items()}
    (first, asked), (second, offered) = saved.items()
    allowed = {"MOON_NET_FILES": "1"}
    if it.name == "wanted":
        it.add(files.map, {"MOON_NET_START": "2", "MOON_NET_MAP_FILE": MAP})
        it.add({}, allowed)
        it.says(0, "asks for a file: none is sent")
        time.sleep(5)
        if list((it.programs[1].directory / "out").rglob("*.mis")):
            raise Bad("the map has arrived")
        return
    it.add({second: offered}, {**allowed, "MOON_NET_ASKS": guid(SAVED_ID)})
    it.add({first: asked}, allowed if it.name == "sent" else {})
    it.says(0, "part in the session is 0x4")

    def has(i: int, content: bytes) -> bool:
        return any(content[-5000:] in f.read_bytes() for f in (it.programs[i].directory / "out").rglob("*") if f.is_file())

    if it.name == "sent":
        it.wait("the file at the host", lambda: has(0, asked), 60)
        return
    it.says(1, "the host asks for a file: none is sent")
    time.sleep(8)
    if has(0, asked):
        raise Bad("the host has the saved game")
    it.programs[0].stop()
    it.programs[1].stop()
    it.programs.clear()
    it.hub = new_hub(it.hub.listens + "2")
    it.add({second: offered}, {**allowed, "MOON_NET_SENDS": guid(OTHER_ID)})
    it.add({first: asked}, {})
    it.says(1, "the host sends a file: none is taken")
    time.sleep(5)
    if has(1, offered):
        raise Bad("the guest has taken a file")


CHECKS: dict[str, Callable[[Session, Files], None]] = {
    **dict.fromkeys(("same", "names", "missing", "differs", "late", "parameters", "scripts", "program", "mends", "mods", "hostmods"),
                    somebody_differs),
    **dict.fromkeys(("asked", "wanted", "sent"), files_are_asked_for)}


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--only", default=",".join(CHECKS))
    ap.add_argument("--shots", type=Path)
    ap.add_argument("--place", default="same")
    ap.add_argument("--windows", default="")
    args = ap.parse_args()
    netplay.PLACE, netplay.CARD = args.place, args.shots is not None
    netplay.choose_windows(args.windows, 3)
    netplay.OWN_HUB = bool(netplay.ON_WINDOWS)
    netplay.OUT.mkdir(parents=True, exist_ok=True)
    heavy.take("same-check", 2 * heavy.GAME)
    files, bad = Files(), 0
    for name in args.only.split(","):
        with tempfile.TemporaryDirectory(prefix="same") as directory:
            it = Session(name, new_hub(f"{directory}/hub"), args.shots)
            try:
                CHECKS[name](it, files)
                print(f"same_check: {name}: as it should be", flush=True)
            except (Bad, netplay.Failed) as e:
                bad += 1
                print(f"same_check: {name}: {e}", flush=True)
            finally:
                it.stop()
    print(f"same_check: {bad} of {len(args.only.split(','))} went wrong")
    return int(bool(bad))


if __name__ == "__main__":
    sys.exit(main())
