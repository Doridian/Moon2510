#!/usr/bin/env python3
"""The game's missions, .mis (docs/FORMATS.md): parse, describe, dump, check.

  mis.py info FILE.mis...         the header and the counts
  mis.py dump FILE.mis [-o FILE]  everything as JSON (default dump/mis/<name>.json)
  mis.py check                    every .mis in orig/'s archives parsed and written
                                  back byte for byte, and each one's .lnd found
                                  with the size its header gives (make mis-check)

0x468060 loads a level: the .mis, then the .lnd its header names
(tools/lnd.py). The header is 0x568b70's: a name, the .lnd (its name at
version 6, its id in the index at version 7), a byte, a word, the
width and height as u16s, a word, and 16 slots of a word and two bytes.
The rest is 0x55eb20's: a u16 and, when it isn't zero, changes to the
.lnd's grids; a u16 count of word pairs; then, as 0x468060 has it, the
level's objects as lines of text, each parsed by 0x479420, up to an
empty one. The writers are 0x568e10 and 0x55f7d0.

The magic (`MD`, 0, version) is in the file at version 6. At version 7
it isn't: the archive's entry holds it as its value (tools/lnd.py says
the same of the .lnd). A file outside an archive is read as version 7
when its first word isn't version 6's magic. Dumps are the game's data:
they stay in dump/.
"""
import argparse
import json
import os
import struct
import sys
from dataclasses import dataclass, field
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lnd  # noqa: E402
import wd  # noqa: E402
from lnd import FormatError, Reader, guid, in_archives, magic_of, put_string  # noqa: E402

ROOT = lnd.ROOT
MIS6 = 0x0600444D   # "MD", 0, 6: in the file; the .lnd by name (string resource 0x1301, %s.lnd)
MIS7 = 0x0700444D   # "MD", 0, 7: the archive entry's value; the .lnd by its id
SLOTS = 16          # 0x568b70; 0x468060 makes a player of each slot whose word has bit 0


@dataclass
class Slot:
    word: int       # +4 of each 8-byte slot from +0x24
    a: int          # +0
    b: int          # +1


@dataclass
class Changes:
    """0x55eb20, when the u16 before them isn't zero: the .lnd's grids again,
    grid a, b, c and d as differences added to the .lnd's, the word and
    grid e as they are (0x55e070 and 0x55f7d0 write them)."""
    grid_a: bytes
    grid_b: bytes
    grid_c: bytes
    grid_d: bytes
    word: int
    grid_e: bytes


@dataclass
class Mission:
    magic: int
    in_file: bool
    name: bytes                 # +0
    land: bytes                 # version 6: the .lnd's name
    land_id: bytes              # version 7: the .lnd's id (+4, 16 bytes)
    byte: int                   # +0x14
    word1: int                  # +0x18
    width: int                  # +0x1c: 0x468060 wants the .lnd's
    height: int                 # +0x1e
    word2: int                  # +0x20
    slots: list[Slot] = field(default_factory=list)
    flag: int = 0               # the u16 before the changes
    changes: Changes | None = None
    pairs: list[tuple[int, int]] = field(default_factory=list)  # into the hash at +0x178
    lines: list[bytes] = field(default_factory=list)            # each to 0x479420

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
        out += struct.pack("<BIHHI", self.byte, self.word1, self.width, self.height, self.word2)
        for s in self.slots:
            out += struct.pack("<IBB", s.word, s.a, s.b)
        out += struct.pack("<H", self.flag)
        if self.changes:
            c = self.changes
            out += c.grid_a + c.grid_b + c.grid_c + c.grid_d + struct.pack("<I", c.word) + c.grid_e
        out += struct.pack("<H", len(self.pairs))
        for p in self.pairs:
            out += struct.pack("<II", *p)
        for line in self.lines:
            put_string(out, line)
        put_string(out, b"")
        return bytes(out)


def parse(data: bytes, value: int | None = None, what: str = ".mis") -> Mission:
    magic, in_file = magic_of(data, value, MIS6, MIS7)
    if magic not in (MIS6, MIS7):
        raise FormatError(f"{what}: magic {magic:#x}, not a .mis's (0x468060 wants {MIS6:#x} or {MIS7:#x})")
    r = Reader(data, what)
    if in_file:
        r.u32()
    name = r.string()
    land, land_id = (r.string(), b"") if magic >> 24 == 6 else (b"", r.take(16))
    byte, word1, w, h, word2 = struct.unpack("<BIHHI", r.take(13))
    m = Mission(magic, in_file, name, land, land_id, byte, word1, w, h, word2)
    m.slots = [Slot(*struct.unpack("<IBB", r.take(6))) for _ in range(SLOTS)]
    m.flag = r.u16()
    if m.flag:
        n = w * h
        m.changes = Changes(r.take(2 * n), r.take(n), r.take(n), r.take(n), r.u32(), r.take(2 * n))
    m.pairs = [(r.u32(), r.u32()) for _ in range(r.u16())]
    while line := r.string():
        m.lines.append(line)
    r.done()
    return m


def as_json(m: Mission) -> dict[str, object]:
    return {
        "version": m.version, "magic_in_file": m.in_file,
        "name": m.name.decode("latin-1"),
        "land": m.land.decode("latin-1") if m.version == 6 else guid(m.land_id),
        "byte": m.byte, "word1": m.word1, "width": m.width, "height": m.height, "word2": m.word2,
        "slots": [[s.word, s.a, s.b] for s in m.slots],
        "flag": m.flag,
        "changes": None if not m.changes else {
            k: getattr(m.changes, k).hex() if k != "word" else m.changes.word
            for k in ("grid_a", "grid_b", "grid_c", "grid_d", "word", "grid_e")},
        "pairs": [list(p) for p in m.pairs],
        "lines": [x.decode("latin-1") for x in m.lines],
    }


def cmd_info(args: argparse.Namespace) -> None:
    for f in args.files:
        m = parse(Path(f).read_bytes(), None, f)
        land = repr(m.land.decode("latin-1")) if m.version == 6 else guid(m.land_id)
        used = sum(1 for s in m.slots if s.word & 1)
        print(f"{f}: .mis version {m.version}{'' if m.in_file else ' (magic from the archive)'}, "
              f".lnd {land}, {m.width} x {m.height}, byte {m.byte}, words {m.word1:#x} {m.word2:#x}, "
              f"{used} slots with bit 0, changes {'yes' if m.changes else 'none'}, "
              f"{len(m.pairs)} pairs, {len(m.lines)} lines")


def cmd_dump(args: argparse.Namespace) -> None:
    f = Path(args.file)
    out = Path(args.output) if args.output else ROOT / "dump" / "mis" / (f.stem + ".json")
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(as_json(parse(f.read_bytes(), None, str(f))), indent=1))
    print(out)


def cmd_check(args: argparse.Namespace) -> None:
    sizes: dict[bytes, tuple[int, int]] = {}    # .lnd by id and by lower-case path
    for arc, e, data in in_archives(lambda p: p.lower().endswith(b".lnd")):
        land = lnd.parse_lnd(data, e.value, f"{arc}:{e.path.decode('latin-1')}")
        sizes[e.path.lower()] = (land.width, land.height)
        if e.id:
            sizes[e.id] = (land.width, land.height)
    n = lines = 0
    versions: dict[int, int] = {}
    for arc, e, data in in_archives(lambda p: p.lower().endswith(b".mis")):
        what = f"{arc}:{e.path.decode('latin-1')}"
        m = parse(data, e.value, what)
        if m.pack() != data:
            raise SystemExit(f"mis-check: {what} doesn't write back byte for byte")
        key = m.land_id if m.version == 7 else b"levels\\" + m.land.lower() + b".lnd"
        if sizes.get(key) != (m.width, m.height):
            raise SystemExit(f"mis-check: {what}: no .lnd of {m.width} x {m.height} for its header")
        versions[m.version] = versions.get(m.version, 0) + 1
        n += 1
        lines += len(m.lines)
    if not n:
        raise SystemExit("mis-check: no missions (make import first)")
    v = ", ".join(f"{c} at version {k}" for k, c in sorted(versions.items()))
    print(f"mis-check: {n} .mis ({v}), {lines} object lines, parse exactly, write back byte for byte, "
          "and each one's .lnd is there with its size")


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
