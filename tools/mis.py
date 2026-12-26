#!/usr/bin/env python3
"""The game's missions, .mis (docs/FORMATS.md): parse, describe, dump, check.

  mis.py info FILE.mis...         the header and the counts
  mis.py dump FILE.mis [-o FILE]  everything as JSON (default dump/lostsouls/mis/<name>.json)
  mis.py check                    every .mis of the game's files parsed and written
                                  back byte for byte, each one's .lnd found with
                                  the size and the resources' total its header
                                  gives, each object line read (make mis-check)

0x469850 loads a level: the .mis, then the .lnd its header names
(tools/lnd.py). The header is 0x56b380's, which the level's constructor
(0x55ea40) copies to the level's +0x44: a name, the .lnd (its name at
version 6, its id in the index at version 7), whether the level's water
is water or lava, the resources' total, the width and height, a word, and
the 16 players' starting points with their flags. The rest is 0x561980's:
a u16 and, when it isn't zero, changes to the .lnd's grids; the level's
points (GetPointX's); then, as 0x469850 has it, the level's objects as
lines of text, each parsed by 0x47ac70, up to an empty one. The writers
are 0x56b5f0 and 0x5625a0.

The magic (`MD`, 0, version) is in the file at version 6. At version 7
it isn't: the archive's entry holds it as its value (tools/lnd.py says
the same of the .lnd). A file outside an archive is read as version 7
when its first word isn't version 6's magic. Dumps are the game's data:
they stay in dump/.
"""
import argparse
import json
import os
import re
import struct
import sys
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game  # noqa: E402
import lnd  # noqa: E402
import wd  # noqa: E402
from lnd import FormatError, Reader, guid, magic_of, put_string  # noqa: E402

MIS6 = 0x0600444D   # "MD", 0, 6: in the file; the .lnd by name (string resource 0x1301, %s.lnd)
MIS7 = 0x0700444D   # "MD", 0, 7: the archive entry's value; the .lnd by its id
SLOTS = 16          # 0x56b380; 0x469850 makes a player of each slot whose flags have bit 0
LAVA = 2            # the header's water byte (the level's +0x58): 0x6204c0 draws the water
                    # grid with Terrains\Lava.tex when it's 2, 0x61daa0 with Water.tex at 0 or 1


@dataclass
class Slot:
    """A player's slot, the level's +0x68 + 8 n (player.h): read flags, x,
    y; kept x, y, two bytes, flags."""
    flags: int      # +4: bit 0 there's a player (0x469850 makes it, mask 1 << n) and the
                    # starting point is set (GetStartingPointX, 0x589b50); bits 2-3 its race
                    # (0x469850 passes them to the player's 0x46e640, GetRace's)
    x: int          # +0: the starting point's x from the level's left edge (GetStartingPointX)
    y: int          # +1: its y from the top edge (GetStartingPointY, 0x589bb0)

    @property
    def race(self) -> int:
        return self.flags >> 2 & 3


@dataclass
class Point:
    """A level's point (0x561980 hashes them at the level's +0x178), as
    0x5653a0 reads it for PointExist, GetPointX, GetPointY and GetPointZ."""
    number: int     # the scripts' point number
    value: int      # bits 0-7 x from the left edge, 8-15 y from the top, bit 16 the level's
                    # layer (GetPointZ: 0 the surface, 1 the tunnels), from bit 17 a word
                    # 0x5653a0 hands out masked with 0x8fff, which no native returns

    @property
    def x(self) -> int:
        return self.value & 0xFF

    @property
    def y(self) -> int:
        return self.value >> 8 & 0xFF

    @property
    def z(self) -> int:
        return self.value >> 16 & 1


@dataclass
class Changes:
    """0x561980, when the u16 before them isn't zero: the .lnd's grids again
    (tools/lnd.py), the heights, tunnels, terrain and resources as
    differences added to the .lnd's, the map's base height and the water as
    they are (0x560f40 and 0x5625a0 write them)."""
    heights: bytes
    tunnels: bytes
    terrain: bytes
    resources: bytes
    map_height: int
    water: bytes


@dataclass
class Mission:
    magic: int
    in_file: bool
    name: bytes                 # +0
    land: bytes                 # version 6: the .lnd's name
    land_id: bytes              # version 7: the .lnd's id (+4, 16 bytes)
    water: int                  # +0x14: 0 or 1 water, 2 (LAVA) lava; 0x56ce70 colours the map's
                                # water by it (0x7ac24c), and 0 and 1 by the depth
    resources: int              # +0x18: the resources' total, the level's +0x5c, which
                                # ResourcesLeftInMoney (0x5c0bc0) scales; 0x561980 sets it to
                                # the .lnd's resources grid's sum again (equal in every file)
    width: int                  # +0x1c: 0x469850 wants the .lnd's
    height: int                 # +0x1e
    flags: int                  # +0x20: bit 0 the size and the .lnd are known (0x55efb0 sets it)
    slots: list[Slot] = field(default_factory=list)
    flag: int = 0               # the u16 before the changes
    changes: Changes | None = None
    points: list[Point] = field(default_factory=list)
    lines: list[bytes] = field(default_factory=list)            # each to 0x47ac70 (parse_object)

    @property
    def version(self) -> int:
        return self.magic >> 24

    def pack(self) -> bytes:
        out = bytearray(struct.pack("<I", self.magic) if self.in_file else b"")
        put_string(out, self.name)
        if self.version == 6:
            put_string(out, self.land)
        else:
            out += self.land_id
        out += struct.pack("<BIHHI", self.water, self.resources, self.width, self.height, self.flags)
        for s in self.slots:
            out += struct.pack("<IBB", s.flags, s.x, s.y)
        out += struct.pack("<H", self.flag)
        if self.changes:
            c = self.changes
            out += c.heights + c.tunnels + c.terrain + c.resources + struct.pack("<I", c.map_height) + c.water
        out += struct.pack("<H", len(self.points))
        for p in self.points:
            out += struct.pack("<II", p.number, p.value)
        for line in self.lines:
            put_string(out, line)
        put_string(out, b"")
        return bytes(out)


def parse(data: bytes, value: int | None = None, what: str = ".mis") -> Mission:
    magic, in_file = magic_of(data, value, MIS6, MIS7)
    if magic not in (MIS6, MIS7):
        raise FormatError(f"{what}: magic {magic:#x}, not a .mis's (0x469850 wants {MIS6:#x} or {MIS7:#x})")
    r = Reader(data, what)
    if in_file:
        r.u32()
    name = r.string()
    land, land_id = (r.string(), b"") if magic >> 24 == 6 else (b"", r.take(16))
    water, resources, w, h, flags = struct.unpack("<BIHHI", r.take(13))
    m = Mission(magic, in_file, name, land, land_id, water, resources, w, h, flags)
    m.slots = [Slot(*struct.unpack("<IBB", r.take(6))) for _ in range(SLOTS)]
    m.flag = r.u16()
    if m.flag:
        n = w * h
        m.changes = Changes(r.take(2 * n), r.take(n), r.take(n), r.take(n), r.u32(), r.take(2 * n))
    m.points = [Point(r.u32(), r.u32()) for _ in range(r.u16())]
    while line := r.string():
        m.lines.append(line)
    r.done()
    return m


def _scan(fmt: str, line: str) -> list[Any]:
    """sscanf, as far as 0x47ac70's formats need: `%d`, `%s` (up to a
    blank), literal characters and blanks (any run of blank, or none). The
    fields matched until the first that doesn't."""
    out: list[Any] = []   # ints for %d, strs for %s
    i = 0
    toks = re.findall(r"%d|%s|\s+|[^%\s]", fmt)
    for t in toks:
        if t.isspace():
            while i < len(line) and line[i].isspace():
                i += 1
            continue
        if t in ("%d", "%s"):
            while i < len(line) and line[i].isspace():
                i += 1
            m = re.compile(r"[-+]?\d+" if t == "%d" else r"\S+").match(line, i)
            if not m:
                break
            out.append(int(m.group()) if t == "%d" else m.group())
            i = m.end()
            continue
        if i < len(line) and line[i] == t:
            i += 1
        else:
            break
    return out


BRIDGE = "bridge %s %d, %d, %d, %d, %d"                                         # 0x763fd4
OBJECT13 = "%d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d %s # %s %s %s %s"  # 0x763f90
OBJECT9 = "%d, %d, %d, %d, %d, %d, %d, %d, %d %s # %s %s %s %s"                  # 0x763f58


def parse_object(line: bytes) -> dict[str, Any] | None:
    """An object line as 0x47ac70 reads it: a bridge, or an object by its
    parameters entry. Positions are from the level's left and top edges
    (0x47ac70 adds the level's +8 and +0xc). The clamps are 0x47ac70's;
    names are what the entries' names are, and fields whose use isn't
    established keep the place they have in the line. None: no format
    matches."""
    text = line.decode("latin-1")
    v = _scan(BRIDGE, text)
    if len(v) == 6:     # to 0x4be600's object, through slot 6 and 0x4bef70
        return {"bridge": v[0], "x": v[1], "y": v[2], "n3": v[3], "n4": v[4], "n5": v[5]}
    v = _scan(OBJECT13, text)
    if len(v) < 14:
        v = _scan(OBJECT9, text)
        if len(v) < 10:
            return None
        v = v[:9] + [-1, -1, -1, -1] + v[9:]
    names = v[13:]
    return {
        "x": v[0], "y": v[1],
        "layer": min(v[2], 1),          # 0 the surface, 1 the tunnels: slot 13's third, the
                                        # position's height's top bits (0x546bb0)
        "n4": v[3],                     # slot 13's fourth, a byte beside the position (0x546bb0)
        "player": v[4],                 # 0 to 15, else the line is dropped: the player's slot
        "hp": max(0, min(v[5], 100)),   # percent of the object's +0x44, GetHP's (slot 48)
        "n7": max(0, min(v[6], 0x3FC)),  # into the object's +0xc0
        "electronics": max(0, min(v[7], 100)),  # percent, as 1024ths into +0xa2, GetElectronics'
                                                # (slot 56, 0x410220)
        "n9": max(-1, min(v[8], 2)),    # given to the unit's making (0x476b40) when its entry's
                                        # +0x68 isn't negative
        "link1": None if v[9] == -1 else [v[9], v[10]],     # positions of objects 0x47ac70
        "link2": None if v[11] == -1 else [v[11], v[12]],   # joins to it (0x42de40) when both are
                                                            # of the kind 0x1b (entry +0x7c)
        "entry": names[0],              # the parameters entry it's made from (0x4bb340)
        "parts": names[1:],             # up to four more entries, each `a` or `a@b`, into its
                                        # four slots when the entry leaves them free (-1)
    }


def as_json(m: Mission) -> dict[str, object]:
    return {
        "version": m.version, "magic_in_file": m.in_file,
        "name": m.name.decode("latin-1"),
        "land": m.land.decode("latin-1") if m.version == 6 else guid(m.land_id),
        "water": "lava" if m.water == LAVA else f"water {m.water}", "resources": m.resources,
        "width": m.width, "height": m.height, "flags": m.flags,
        "slots": [{"flags": s.flags, "race": s.race, "x": s.x, "y": s.y} for s in m.slots],
        "flag": m.flag,
        "changes": None if not m.changes else {
            k: getattr(m.changes, k).hex() if k != "map_height" else m.changes.map_height
            for k in ("heights", "tunnels", "terrain", "resources", "map_height", "water")},
        "points": [{"number": p.number, "x": p.x, "y": p.y, "z": p.z, "rest": p.value >> 17}
                   for p in m.points],
        "objects": [parse_object(x) or {"line": x.decode("latin-1")} for x in m.lines],
    }


def cmd_info(args: argparse.Namespace) -> None:
    for f in args.files:
        m = parse(Path(f).read_bytes(), None, f)
        land = repr(m.land.decode("latin-1")) if m.version == 6 else guid(m.land_id)
        players = [f"{n}: race {s.race} at {s.x},{s.y}" for n, s in enumerate(m.slots) if s.flags & 1]
        objects = [parse_object(x) for x in m.lines]
        print(f"{f}: .mis version {m.version}{'' if m.in_file else ' (magic from the archive)'}, "
              f".lnd {land}, {m.width} x {m.height}, {'lava' if m.water == LAVA else 'water'} ({m.water}), "
              f"resources {m.resources}, flags {m.flags:#x}, changes {'yes' if m.changes else 'none'}")
        print(f"  players {'; '.join(players) or 'none'}")
        print(f"  {len(m.points)} points ({sum(p.z for p in m.points)} in the tunnels), "
              f"{len(m.lines)} objects ({sum(1 for o in objects if o and 'bridge' in o)} bridges)")


def cmd_dump(args: argparse.Namespace) -> None:
    f = Path(args.file)
    out = Path(args.output) if args.output else game.DUMP / "mis" / (f.stem + ".json")
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(as_json(parse(f.read_bytes(), None, str(f))), indent=1))
    print(out)


def cmd_check(args: argparse.Namespace) -> None:
    sizes: dict[bytes, tuple[int, int]] = {}    # .lnd by id and by lower-case path
    lands: dict[bytes, lnd.Land] = {}
    for arc, e, data in wd.members(lambda p: p.lower().endswith(b".lnd")):
        land = lnd.parse_lnd(data, e.value, f"{arc}:{e.path.decode('latin-1')}")
        sizes[e.path.lower()] = (land.width, land.height)
        lands[e.path.lower()] = land
        if e.id:
            sizes[e.id] = (land.width, land.height)
            lands[e.id] = land
    n = lines = 0
    versions: dict[int, int] = {}
    for arc, e, data in wd.members(lambda p: p.lower().endswith(b".mis")):
        what = f"{arc}:{e.path.decode('latin-1')}"
        m = parse(data, e.value, what)
        if m.pack() != data:
            raise SystemExit(f"mis-check: {what} doesn't write back byte for byte")
        key = m.land_id if m.version == 7 else b"levels\\" + m.land.lower() + b".lnd"
        if sizes.get(key) != (m.width, m.height):
            raise SystemExit(f"mis-check: {what}: no .lnd of {m.width} x {m.height} for its header")
        if m.resources != sum(lands[key].resources):
            raise SystemExit(f"mis-check: {what}: resources {m.resources}, not its .lnd's sum")
        for line in m.lines:
            if parse_object(line) is None:
                raise SystemExit(f"mis-check: {what}: an object line none of 0x47ac70's formats reads")
        versions[m.version] = versions.get(m.version, 0) + 1
        n += 1
        lines += len(m.lines)
    if not n:
        raise SystemExit("mis-check: no missions (make import first)")
    v = ", ".join(f"{c} at version {k}" for k, c in sorted(versions.items()))
    print(f"mis-check: {n} .mis ({v}), {lines} object lines, parse exactly, write back byte for byte, "
          "each one's .lnd is there with its size and its resources' sum, and each object line "
          "reads with one of 0x47ac70's formats")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("info")
    s.add_argument("files", nargs="+")
    s = sub.add_parser("dump")
    s.add_argument("file")
    s.add_argument("-o", "--output")
    sub.add_parser("check")
    args = ap.parse_args()
    try:
        {"info": cmd_info, "dump": cmd_dump, "check": cmd_check}[args.cmd](args)
    except (FormatError, wd.FormatError) as e:
        raise SystemExit(f"mis: {e}")


if __name__ == "__main__":
    main()
