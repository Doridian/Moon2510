#!/usr/bin/env python3
"""The game's terrains: levels' .lnd and their tile sets, Terrains\\*.dat
(docs/FORMATS.md): parse, describe, export, check.

  lnd.py info FILE...            a .lnd's or a tile set's header
  lnd.py png FILE.lnd... [-o DIR] each of a .lnd's grids as a grey PNG,
                                 into DIR/<name>/ (default DIR: dump/lnd)
  lnd.py check                   every .lnd and tile set in orig/'s archives
                                 parsed and written back byte for byte, and
                                 each .lnd's tile set found (make lnd-check)

A .lnd is the reader's, 0x55bf50 (called by 0x468060 and 0x468bf0 once
they have the magic, the width and the height): a word, the level's
name, its tile set (a name, or the tile set's id from version 4 on),
then five grids of width x height: u16, u8, u8, u8, a word, u16. The
writer is 0x55c8c0. A tile set is 0x562030's: a byte, up to 513 u16
entries ended by 0xffff, a texture's name and 32 bytes.

The magic (`LD`, 0, version) is in the file at version 3. At version 4
it isn't: the archive's entry holds it as its value, and the game takes
it from there (wd.py's `value`). A tile set's is `TD`, 0, version: 4 in
the file, 5 in the entry, whose name then stands for the one the file
would hold. A file outside an archive is read as the higher version
when its first word isn't the lower one's magic.
"""
import argparse
import os
import struct
import sys
import zlib
from dataclasses import dataclass, field
from pathlib import Path
from typing import Callable, Iterator

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import wd  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
LND3 = 0x0300444C   # "LD", 0, 3: in the file (0x468060, 0x468bf0, 0x55d5b0)
LND4 = 0x0400444C   # "LD", 0, 4: the archive entry's value; the tile set is an id
TD4 = 0x04004454    # "TD", 0, 4: in the file, a name follows (0x562030)
TD5 = 0x05004454    # "TD", 0, 5: the entry's value; its name is the entry's
MAX_SIDE = 0x100    # 0x55bf50: sides from 1 to 256, multiples of 16
TILES = 0x201       # 0x562030 reads at most this many entries; fewer end with END
END = 0xFFFF


class FormatError(Exception):
    pass


class Reader:
    def __init__(self, data: bytes, what: str) -> None:
        self.data, self.what, self.at = data, what, 0

    def take(self, n: int) -> bytes:
        if self.at + n > len(self.data):
            raise FormatError(f"{self.what}: ends at {self.at:#x}, {n} bytes wanted")
        b = self.data[self.at:self.at + n]
        self.at += n
        return b

    def u8(self) -> int:
        return self.take(1)[0]

    def u16(self) -> int:
        return int.from_bytes(self.take(2), "little")

    def u32(self) -> int:
        return int.from_bytes(self.take(4), "little")

    def string(self) -> bytes:
        """0x6ff0e0's: a u32 length, then that many bytes, no terminator."""
        return self.take(self.u32())

    def done(self) -> None:
        if self.at != len(self.data):
            raise FormatError(f"{self.what}: {len(self.data) - self.at} bytes after the end")


def put_string(out: bytearray, s: bytes) -> None:
    out += struct.pack("<I", len(s)) + s


def magic_of(data: bytes, value: int | None, low: int, high: int) -> tuple[int, bool]:
    """The magic and whether it's in the file: an entry's value counts when
    its high half isn't zero, as 0x468060 has it; otherwise the first word."""
    if value is not None and value >> 16:
        return value, False
    if value is None and data[:4] != struct.pack("<I", low):
        return high, False
    return int.from_bytes(data[:4], "little"), True


@dataclass
class Land:
    magic: int
    in_file: bool               # the magic is the file's first word (version 3)
    width: int
    height: int
    border: int                 # +0x30: 0x55bf50 wants 0 <= it < width/2, height/2
    name: bytes                 # +0x18: a language key in the install
    tiles: bytes                # version 3: the tile set's name (string resource 0x1104, %s.dat)
    tiles_id: bytes             # version 4: the tile set's id in the index (16 bytes)
    grid_a: bytes = b""         # u16 each, into 0x99c8b8 (copied to 0x95c8b8)
    grid_b: bytes = b""         # u8 each, into 0x7b00a0
    grid_c: bytes = b""         # u8 each, into 0x8780a0
    grid_d: bytes = b""         # u8 each, into 0x9bc8b8
    word: int = 0               # +0x28
    grid_e: bytes = b""         # u16 each, into 0x8180a0

    @property
    def version(self) -> int:
        return self.magic >> 24

    def grids(self) -> list[tuple[str, int, bytes]]:
        """(name, bytes per cell, data): the order of the file."""
        return [("a", 2, self.grid_a), ("b", 1, self.grid_b), ("c", 1, self.grid_c),
                ("d", 1, self.grid_d), ("e", 2, self.grid_e)]

    def pack(self) -> bytes:
        out = bytearray(struct.pack("<I", self.magic) if self.in_file else b"")
        out += struct.pack("<III", self.width, self.height, self.border)
        put_string(out, self.name)
        if self.version == 4:
            out += self.tiles_id
        else:
            put_string(out, self.tiles)
        out += self.grid_a + self.grid_b + self.grid_c + self.grid_d
        out += struct.pack("<I", self.word) + self.grid_e
        return bytes(out)


def parse_lnd(data: bytes, value: int | None = None, what: str = ".lnd") -> Land:
    magic, in_file = magic_of(data, value, LND3, LND4)
    if magic not in (LND3, LND4):
        raise FormatError(f"{what}: magic {magic:#x}, not a .lnd's (0x468060 wants {LND3:#x} or {LND4:#x})")
    r = Reader(data, what)
    if in_file:
        r.u32()
    w, h, border = r.u32(), r.u32(), r.u32()
    if not (0 < w <= MAX_SIDE and 0 < h <= MAX_SIDE and w % 16 == 0 and h % 16 == 0):
        raise FormatError(f"{what}: {w} x {h}, which 0x55bf50 refuses")
    if not 0 <= border < min(w, h) // 2:
        raise FormatError(f"{what}: border {border}, which 0x55bf50 refuses")
    name = r.string()
    tiles, tiles_id = (b"", r.take(16)) if magic >> 24 == 4 else (r.string(), b"")
    n = w * h
    land = Land(magic, in_file, w, h, border, name, tiles, tiles_id)
    land.grid_a, land.grid_b, land.grid_c, land.grid_d = r.take(2 * n), r.take(n), r.take(n), r.take(n)
    land.word = r.u32()
    land.grid_e = r.take(2 * n)
    r.done()
    return land


@dataclass
class TileSet:
    magic: int
    in_file: bool               # version 4: the magic and the name are in the file
    name: bytes                 # version 4's string; version 5 takes the entry's name
    first: int                  # 0x78b098: 0x55bf50 indexes 0x73a8d0 by it, 0x5602e0 keeps it
    entries: list[int] = field(default_factory=list)  # 0x562030 hashes each by its value
    texture: bytes = b""        # a name for string resource 0x1103 (%s.tex)
    tail: bytes = b""           # 32 bytes, into 0x78b074

    def pack(self) -> bytes:
        out = bytearray()
        if self.in_file:
            out += struct.pack("<I", self.magic)
            put_string(out, self.name)
        out.append(self.first)
        out += struct.pack(f"<{len(self.entries)}H", *self.entries)
        if len(self.entries) < TILES:
            out += struct.pack("<H", END)
        put_string(out, self.texture)
        return bytes(out + self.tail)


def parse_dat(data: bytes, value: int | None = None, what: str = "tile set") -> TileSet:
    magic, in_file = magic_of(data, value, TD4, TD5)
    if magic not in (TD4, TD5):
        raise FormatError(f"{what}: magic {magic:#x}, not a tile set's (0x562030 wants {TD4:#x} or {TD5:#x})")
    r = Reader(data, what)
    name = b""
    if in_file:
        r.u32()
        name = r.string()
    t = TileSet(magic, in_file, name, r.u8())
    while len(t.entries) < TILES:
        v = r.u16()
        if v == END:
            break
        t.entries.append(v)
    t.texture = r.string()
    t.tail = r.take(32)
    r.done()
    return t


def is_tile_set(path: bytes) -> bool:
    p = path.lower()
    return p.startswith(b"terrains\\") and p.endswith(b".dat")


def in_archives(want: Callable[[bytes], bool]) -> Iterator[tuple[str, wd.Entry, bytes]]:
    for p in sorted((ROOT / "orig" / "WDFiles").glob("*.wd")):
        arc = wd.parse(p.read_bytes(), str(p))
        for e in arc.entries:
            if want(e.path) and (data := arc.member(e)) is not None:
                yield p.name, e, data


def guid(b: bytes) -> str:
    a, b2, c = struct.unpack_from("<IHH", b)
    return f"{a:08x}-{b2:04x}-{c:04x}-{b[8:10].hex()}-{b[10:16].hex()}"


def describe(f: str, data: bytes) -> str:
    if f.lower().endswith(".dat"):
        t = parse_dat(data, None, f)
        return (f"{f}: tile set version {t.magic >> 24}, first byte {t.first}, {len(t.entries)} entries, "
                f"texture {t.texture.decode('latin-1')!r}" + (f", name {t.name.decode('latin-1')!r}" if t.in_file else ""))
    land = parse_lnd(data, None, f)
    tiles = guid(land.tiles_id) if land.version == 4 else repr(land.tiles.decode("latin-1"))
    return (f"{f}: .lnd version {land.version}{'' if land.in_file else ' (magic from the archive)'}, "
            f"{land.width} x {land.height}, border {land.border}, name {land.name.decode('latin-1')!r}, "
            f"tile set {tiles}, word {land.word}")


def cmd_info(args: argparse.Namespace) -> None:
    for f in args.files:
        print(describe(f, Path(f).read_bytes()))


def png(width: int, height: int, depth: int, rows: bytes) -> bytes:
    """A greyscale PNG, 8 or 16 bits (big-endian samples, as PNG has them)."""
    def chunk(kind: bytes, body: bytes) -> bytes:
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))
    stride = width * depth // 8
    raw = b"".join(b"\0" + rows[y * stride:(y + 1) * stride] for y in range(height))
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, depth, 0, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b""))


def cmd_png(args: argparse.Namespace) -> None:
    for f in args.files:
        land = parse_lnd(Path(f).read_bytes(), None, f)
        out = (Path(args.output) if args.output else ROOT / "dump" / "lnd") / Path(f).stem
        out.mkdir(parents=True, exist_ok=True)
        for name, size, grid in land.grids():
            if size == 2:   # little-endian u16 to PNG's big-endian
                grid = b"".join(grid[i + 1:i + 2] + grid[i:i + 1] for i in range(0, len(grid), 2))
            (out / f"{name}.png").write_bytes(png(land.width, land.height, 8 * size, grid))
        print(out)


def cmd_check(args: argparse.Namespace) -> None:
    sets: dict[bytes, bytes] = {}      # tile sets: id -> lower-case path
    nsets = 0
    for arc, e, data in in_archives(is_tile_set):
        t = parse_dat(data, e.value, f"{arc}:{e.path.decode('latin-1')}")
        if t.pack() != data:
            raise SystemExit(f"lnd-check: {arc}:{e.path.decode('latin-1')} doesn't write back byte for byte")
        if e.id:
            sets[e.id] = e.path.lower()
        nsets += 1
    names = set(sets.values())
    n = 0
    versions: dict[int, int] = {}
    for arc, e, data in in_archives(lambda p: p.lower().endswith(b".lnd")):
        what = f"{arc}:{e.path.decode('latin-1')}"
        land = parse_lnd(data, e.value, what)
        if land.pack() != data:
            raise SystemExit(f"lnd-check: {what} doesn't write back byte for byte")
        if land.version == 4 and land.tiles_id not in sets:
            raise SystemExit(f"lnd-check: {what}: no tile set has the id {guid(land.tiles_id)}")
        if land.version == 3 and b"terrains\\" + land.tiles.lower() + b".dat" not in names:
            raise SystemExit(f"lnd-check: {what}: no tile set Terrains\\{land.tiles.decode('latin-1')}.dat")
        versions[land.version] = versions.get(land.version, 0) + 1
        n += 1
    if not n or not nsets:
        raise SystemExit("lnd-check: no levels or tile sets (make import first)")
    v = ", ".join(f"{c} at version {k}" for k, c in sorted(versions.items()))
    print(f"lnd-check: {n} .lnd ({v}) and {nsets} tile sets parse exactly, write back byte for byte, "
          "and each .lnd's tile set is there")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("info")
    s.add_argument("files", nargs="+")
    s = sub.add_parser("png")
    s.add_argument("files", nargs="+")
    s.add_argument("-o", "--output")
    sub.add_parser("check")
    args = ap.parse_args()
    try:
        {"info": cmd_info, "png": cmd_png, "check": cmd_check}[args.cmd](args)
    except (FormatError, wd.FormatError) as e:
        raise SystemExit(f"lnd: {e}")


if __name__ == "__main__":
    main()
