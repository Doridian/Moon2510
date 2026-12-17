#!/usr/bin/env python3
"""The game's terrains: levels' .lnd, their tile sets, Terrains\\*.dat, and
the tunnels' shapes, Terrains\\Tunnels.atd (docs/FORMATS.md): parse,
describe, export, check.

  lnd.py info FILE...            a .lnd's header and what its grids hold, or a
                                 tile set's
  lnd.py png FILE.lnd... [-o DIR] each of a .lnd's grids as a grey PNG (the
                                 heights at 16 bits), into DIR/<name>/
                                 (default DIR: dump/lnd)
  lnd.py preview NAME [-o DIR]   a level from orig/'s archives (Levels\\NAME.lnd)
                                 drawn two ways: map.png, a pixel per point in
                                 its tile set's map colours, and tiles.png, each
                                 cell's tile from TerrainsEx at 8 x 8
  lnd.py check                   every .lnd and tile set in orig/'s archives
                                 parsed and written back byte for byte, each
                                 .lnd's tile set found, and Tunnels.atd read
                                 as 0x60d380 reads it, every line used
                                 (make lnd-check)

A .lnd is the reader's, 0x55bf50 (called by 0x468060 and 0x468bf0 once
they have the magic, the width and the height): the border, the level's
name, its tile set (a name, or the tile set's id from version 4 on), then
five grids of width x height points, row by row: the heights (u16), the
tunnels (u8), the terrain (u8), the resources (u8), the map's base height
(a word), the water (u16). The writer is 0x55c8c0. A tile set is
0x562030's: a byte, up to 513 u16 tile keys ended by 0xffff, a texture's
name and 8 map colours. Tunnels.atd is text, 0x60d380's.

The magic (`LD`, 0, version) is in the file at version 3. At version 4
it isn't: the archive's entry holds it as its value, and the game takes
it from there (wd.py's `value`). A tile set's is `TD`, 0, version: 4 in
the file, 5 in the entry, whose name then stands for the one the file
would hold. A file outside an archive is read as the higher version
when its first word isn't the lower one's magic. Exports are the game's
data: they stay in dump/.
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
NO_TUNNEL = 0x40    # tunnels grid: below it a tunnel's kind (0x560c60); 0x55c5d0's default
FORBIDDEN = 0x41    # tunnels grid: drawn when Graph.Tunnels.Forbidden is on (0x60d7a0), refused by 0x443ce0
HEIGHT = 0x1FFF     # the water grid's height bits (0x56ec80, 0x612f30); the heights' range too
# The terrain grid's low 3 bits, by the editor's texture buttons: control
# 0x4d8 + n selects kind n (0x6c16e0, 0x6a7890) and the brush writes it
# (0x6b51c0); the table at 0x753bc0 pairs each control with its language key,
# translateEditorTexture<name>.
TERRAIN_KINDS = ("Soil2", "Rock1", "Rock2", "Soil1", "Grass1", "Sand1", "Sand2", "Grass2")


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
    # The grids hold a value per point, the cells' corners (0x6abd00 takes a
    # cell's four), in rows of 256 in memory.
    heights: bytes = b""        # u16, into 0x99c8b8 (and 0x95c8b8): what an object put on
                                # the surface gets as its position's height (0x4397c0, 0x498030)
    tunnels: bytes = b""        # u8, into 0x7b00a0: below 0x40 a tunnel and its kind in
                                # Tunnels.atd (0x560c60, 0x60d7a0); 0x40 none; 0x41 forbidden
    terrain: bytes = b""        # u8, into 0x8780a0: bits 0-2 the kind (TERRAIN_KINDS), which
                                # pick the tiles (0x562620); bit 3 enters the tile key too
    resources: bytes = b""      # u8, into 0x9bc8b8: what's there to mine (0x4993f0); their
                                # sum is the .mis header's resources (0x55eb20)
    map_height: int = 0         # +0x28: the height the map's height colours count from (0x56a730)
    water: bytes = b""          # u16, into 0x8180a0: bits 0-12 the water's (or lava's, by the
                                # .mis) height, drawn where it's above the ground (0x612f30)

    @property
    def version(self) -> int:
        return self.magic >> 24

    def grids(self) -> list[tuple[str, int, bytes]]:
        """(name, bytes per point, data): the order of the file."""
        return [("heights", 2, self.heights), ("tunnels", 1, self.tunnels), ("terrain", 1, self.terrain),
                ("resources", 1, self.resources), ("water", 2, self.water)]

    def u16s(self, grid: bytes) -> tuple[int, ...]:
        return struct.unpack(f"<{self.width * self.height}H", grid)

    def pack(self) -> bytes:
        out = bytearray(struct.pack("<I", self.magic) if self.in_file else b"")
        out += struct.pack("<III", self.width, self.height, self.border)
        put_string(out, self.name)
        if self.version == 4:
            out += self.tiles_id
        else:
            put_string(out, self.tiles)
        out += self.heights + self.tunnels + self.terrain + self.resources
        out += struct.pack("<I", self.map_height) + self.water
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
    land.heights, land.tunnels, land.terrain, land.resources = r.take(2 * n), r.take(n), r.take(n), r.take(n)
    land.map_height = r.u32()
    land.water = r.take(2 * n)
    r.done()
    return land


@dataclass
class TileSet:
    magic: int
    in_file: bool               # version 4: the magic and the name are in the file
    name: bytes                 # version 4's string; version 5 takes the entry's name
    first: int                  # 0x78b098: picks a pair of words at 0x73a8d0, between which
                                # 0x568340 moves with the world tick's low 14 bits
    keys: list[int] = field(default_factory=list)   # tile n's key (tile_key); 0x562030 hashes them
    texture: bytes = b""        # a name for string resource 0x1103 (%s.tex): image n is tile n
    colours: bytes = b""        # 8 x 4 bytes, into 0x78b074: the map's colour of each terrain
                                # kind (0x56a730), the bytes summed one by one, the last 0xff

    def pack(self) -> bytes:
        out = bytearray()
        if self.in_file:
            out += struct.pack("<I", self.magic)
            put_string(out, self.name)
        out.append(self.first)
        out += struct.pack(f"<{len(self.keys)}H", *self.keys)
        if len(self.keys) < TILES:
            out += struct.pack("<H", END)
        put_string(out, self.texture)
        return bytes(out + self.colours)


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
    while len(t.keys) < TILES:
        v = r.u16()
        if v == END:
            break
        t.keys.append(v)
    t.texture = r.string()
    t.colours = r.take(32)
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


def tile_key(corners: tuple[int, int, int, int], flag: bool) -> int:
    """0x562620's key for a cell: its corners' terrain kinds, (x, y) first
    and then round by (x+1, y), (x+1, y+1), (x, y+1), 3 bits each from bit 9
    down, and 0x1000 for the flag (the first corner's bit 3, as 0x6abd00
    passes it)."""
    k = 0
    for c in corners:
        k = k << 3 | (c & 7)
    return k | (0x1000 if flag else 0)


def canonical(key: int) -> tuple[int, int]:
    """0x562790: the key turned to its least form among the four turns of
    its corners and the four of their mirror image, and how: bits 0-1 the
    turn, bit 2 the mirror."""
    def turns(v: int) -> Iterator[int]:
        for r in range(4):
            yield ((v | v << 12) >> (3 * r)) & 0xFFF
    low = key & 0xFFF
    best, how = 0xFFFF, -1
    for r, v in enumerate(turns(low)):
        if v < best:
            best, how = v, r
    mirror = ((key >> 6 & 0x38 | key & 0x1C0) >> 3) | ((key & 7) << 6 | key & 0x38) << 3
    for r, v in enumerate(turns(mirror)):
        if v < best:
            best, how = v, r | 4
    return key & 0xF000 | best, how


class Tiles:
    """0x562030's hash of a tile set: each key's least form to the tiles that
    have it, each with how its own key was turned (its bits 9-11)."""
    def __init__(self, t: TileSet) -> None:
        self.by_key: dict[int, list[int]] = {}
        for n, key in enumerate(t.keys):
            k, how = canonical(key)
            self.by_key.setdefault(k, []).append(how << 9 | n)

    def candidates(self, key: int) -> list[int]:
        """0x562620: the tiles for a cell's key, each as the tile's number
        (bits 0-8), the quarter turns to draw it with (bits 9-10) and the
        mirror (bit 11)."""
        k, how = canonical(key)
        out = []
        for e in self.by_key.get(k, []):
            own = e >> 9
            turn = ((own & 3) - (how & 3) + 4) & 3
            if own & 4:
                turn = (4 - turn) & 3
            mirror = bool(own & 4) != bool(how & 4)
            out.append((0x800 if mirror else 0) | turn << 9 | e & 0x1FF)
        return out


def summary(land: Land) -> list[str]:
    """What the grids hold, by their meanings (docs/FORMATS.md)."""
    n = land.width * land.height
    h = land.u16s(land.heights)
    w = land.u16s(land.water)
    kinds = [0] * 8
    for v in land.terrain:
        kinds[v & 7] += 1
    tunnels = sum(1 for v in land.tunnels if v < NO_TUNNEL)
    shapes = sorted({v for v in land.tunnels if v < NO_TUNNEL})
    wet = sum(1 for i in range(n) if (w[i] & HEIGHT) > h[i])
    return [
        f"  heights {min(h)} to {max(h)}; the map's base height {land.map_height}",
        f"  tunnels: {tunnels} points (kinds {shapes}), {land.tunnels.count(FORBIDDEN)} forbidden",
        "  terrain: " + ", ".join(f"{TERRAIN_KINDS[k]} {c}" for k, c in enumerate(kinds) if c)
        + f"; bit 3 on {sum(1 for v in land.terrain if v & 8)}, bit 7 on {sum(1 for v in land.terrain if v & 0x80)}",
        f"  resources: {sum(land.resources)} in {sum(1 for v in land.resources if v)} points",
        f"  water above the ground at {wet} points; bit 13 on {sum(1 for v in w if v & 0x2000)}",
    ]


def describe(f: str, data: bytes) -> str:
    if f.lower().endswith(".dat"):
        t = parse_dat(data, None, f)
        return (f"{f}: tile set version {t.magic >> 24}, first byte {t.first}, {len(t.keys)} tiles "
                f"({len({canonical(k)[0] for k in t.keys})} keys up to turns and mirrors), "
                f"texture {t.texture.decode('latin-1')!r}, map colours {t.colours.hex(' ', 4)}"
                + (f", name {t.name.decode('latin-1')!r}" if t.in_file else ""))
    land = parse_lnd(data, None, f)
    tiles = guid(land.tiles_id) if land.version == 4 else repr(land.tiles.decode("latin-1"))
    return "\n".join([f"{f}: .lnd version {land.version}{'' if land.in_file else ' (magic from the archive)'}, "
                      f"{land.width} x {land.height}, border {land.border}, name {land.name.decode('latin-1')!r}, "
                      f"tile set {tiles}"] + summary(land))


def cmd_info(args: argparse.Namespace) -> None:
    for f in args.files:
        print(describe(f, Path(f).read_bytes()))


def png(width: int, height: int, depth: int, rows: bytes, colour: bool = False) -> bytes:
    """A PNG, greyscale at 8 or 16 bits (big-endian samples, as PNG has them)
    or RGB at 8."""
    def chunk(kind: bytes, body: bytes) -> bytes:
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))
    stride = width * depth // 8 * (3 if colour else 1)
    raw = b"".join(b"\0" + rows[y * stride:(y + 1) * stride] for y in range(height))
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, depth, 2 if colour else 0, 0, 0, 0))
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


def map_picture(land: Land, t: TileSet) -> bytes:
    """RGB rows, a pixel per point: the tile set's colour for the terrain kind,
    or blue where the water's above the ground (the game's water colour is a
    table filled at run time, 0x78b068), shaded by the height. 0x56a730 sums
    the colours' bytes one by one; R, G, B is their order here as the data
    looks, not from the code."""
    h, w = land.u16s(land.heights), land.u16s(land.water)
    out = bytearray()
    for i in range(land.width * land.height):
        if (w[i] & HEIGHT) > h[i]:
            rgb = (40, 70, 140)
        else:
            c = t.colours[4 * (land.terrain[i] & 7):][:3]
            shade = 0.6 + 0.8 * h[i] / HEIGHT
            rgb = tuple(min(255, int(v * shade)) for v in c)
        out += bytes(rgb)
    return bytes(out)


def tile_picture(land: Land, t: TileSet, images: list[bytes], side: int = 8) -> tuple[int, int, bytes]:
    """RGB rows: each cell's tile, turned and mirrored, shrunk to side x side.
    0x6abd00 (the editor's) picks one of the candidates at random, keeping
    the one the cell has (0x91c8b8, which isn't in the file); here the
    cell's place picks. Which way a turn goes is the picture's guess: the
    tiles' edges meet that way."""
    tiles = Tiles(t)
    cw, ch = land.width - 1, land.height - 1
    small: dict[int, list[bytes]] = {}

    def shrunk(n: int) -> list[bytes]:
        if n not in small:
            im = images[n]
            step = 64 // side
            small[n] = [bytes(b for x in range(0, 64, step) for b in im[4 * (y * 64 + x):][:3])
                        for y in range(0, 64, step)]
        return small[n]

    rows = [bytearray(cw * side * 3) for _ in range(ch * side)]
    c = land.terrain
    W = land.width
    for y in range(ch):
        for x in range(cw):
            i = y * W + x
            corners = (c[i], c[i + 1], c[i + W + 1], c[i + W])
            cand = tiles.candidates(tile_key(corners, bool(c[i] & 8)))
            if not cand and c[i] & 8:      # 0x6abd00 tries again without the flag
                cand = tiles.candidates(tile_key(corners, False))
            cand = [e for e in cand if (e & 0x1FF) < len(images)]
            if not cand:
                continue
            e = cand[(x * 7 + y * 13) % len(cand)]
            px = [list(zip(*[iter(r)] * 3)) for r in shrunk(e & 0x1FF)]
            if e & 0x800:
                px = [r[::-1] for r in px]
            for _ in range((e >> 9) & 3):
                px = [list(r) for r in zip(*px[::-1])]      # a quarter turn clockwise
            for dy, r in enumerate(px):
                rows[y * side + dy][x * side * 3:(x + 1) * side * 3] = bytes(v for p in r for v in p)
    return cw * side, ch * side, b"".join(rows)


def find_level(name: str) -> tuple[Land, TileSet, list[bytes]]:
    """A level's .lnd, its tile set and the tile set's texture's images
    (RGBA, the top level), from orig/'s archives."""
    import tex
    want = f"levels\\{name}.lnd".lower().encode()
    land = next((parse_lnd(d, e.value) for _, e, d in in_archives(lambda p: p.lower() == want)), None)
    if land is None:
        raise SystemExit(f"lnd: no Levels\\{name}.lnd in orig/'s archives")
    t = None
    for _, e, d in in_archives(is_tile_set):
        if (land.version == 4 and e.id == land.tiles_id) or (
                land.version == 3 and e.path.lower() == b"terrains\\" + land.tiles.lower() + b".dat"):
            t = parse_dat(d, e.value)
    if t is None:
        raise SystemExit(f"lnd: {name}'s tile set isn't there")
    want = b"terrains\\" + t.texture.lower() + b".tex"
    data = next((d for _, e, d in in_archives(lambda p: p.lower() == want)), None)
    if data is None:
        raise SystemExit(f"lnd: no {want.decode()} in orig/'s archives")
    images = [im.data[:4 * im.width * im.height] for im in tex.parse(data).images]
    return land, t, images


def cmd_preview(args: argparse.Namespace) -> None:
    land, t, images = find_level(args.name)
    out = (Path(args.output) if args.output else ROOT / "dump" / "lnd") / args.name
    out.mkdir(parents=True, exist_ok=True)
    (out / "map.png").write_bytes(png(land.width, land.height, 8, map_picture(land, t), True))
    w, h, rows = tile_picture(land, t, images)
    (out / "tiles.png").write_bytes(png(w, h, 8, rows, True))
    print(out)


@dataclass
class Tunnel:
    """A `Tunnel n` block of Tunnels.atd: the kind n the tunnels grid gives
    (below 0x40, 0x60d7a0 indexes 0x9dd1a0 by it, 0xc0 bytes each)."""
    kind: int
    points: dict[int, tuple[float, ...]] = field(default_factory=dict)  # `Point i, five numbers`
    light1: tuple[float, ...] | None = None     # `Light1 five numbers`, at +0x94 (+0x90: it's there)
    light2: tuple[float, ...] | None = None     # `Light2`, at +0xac (+0xa8)


ATD = b"terrains\\tunnels.atd"
ATD_KINDS = 64          # 0x9dd1a0 to 0x9e01a0, 0xc0 bytes each
ATD_POINTS = 6          # 0x60d380 fills points 0 to 5 (of room for 8, 0x18 bytes each)


def parse_atd(data: bytes, what: str = "Tunnels.atd") -> list[Tunnel]:
    """0x60d380's reading. 0x60d2f0 gives it the lines one by one, the
    leading blanks and trailing control characters off, skipping those that
    start with `//`. First `Tunnels` and `{`; then up to `}`, each line that
    starts with `Tunnel` opens a block (its number by atoi), `{` must follow,
    and up to `}` the lines starting with `Point` (sscanf `%d,%f,%f,%f,%f,%f`
    after the keyword), `Light1` and `Light2` (`%f,%f,%f,%f,%f` from a
    character after it) count; other lines are passed over."""
    lines = [ln.lstrip(b" \t").rstrip(bytes(range(1, 32))) for ln in data.split(b"\n")]
    lines = [ln for ln in lines if not ln.startswith(b"//")]
    it = iter(lines)

    def nums(text: bytes) -> tuple[float, ...]:
        return tuple(float(v) for v in text.replace(b" ", b"").replace(b"\t", b"").split(b","))
    if next(it, None) != b"Tunnels" or next(it, None) != b"{":
        raise FormatError(f"{what}: doesn't start with Tunnels and {{")
    out: list[Tunnel] = []
    for ln in it:
        if ln == b"}":
            return out
        if not ln.startswith(b"Tunnel"):
            continue
        t = Tunnel(int(ln[6:].split()[0]))
        if not 0 <= t.kind < ATD_KINDS:
            raise FormatError(f"{what}: Tunnel {t.kind}, beyond the table's {ATD_KINDS}")
        if next(it, None) != b"{":
            raise FormatError(f"{what}: Tunnel {t.kind} without {{")
        for ln in it:
            if ln == b"}":
                break
            if ln.startswith(b"Point"):
                v = nums(ln[5:])
                t.points[int(v[0])] = v[1:]
            elif ln.startswith(b"Light1"):
                t.light1 = nums(ln[7:])
            elif ln.startswith(b"Light2"):
                t.light2 = nums(ln[7:])
        out.append(t)
    raise FormatError(f"{what}: no closing }}")


def check_atd(data: bytes, what: str) -> int:
    """Tunnels.atd parsed (each point 0 to 5 with five numbers, each light
    with five), and no line but blanks and comments left out by it; the
    number of blocks. It's text whose spacing the game ignores, so it isn't
    written back."""
    tunnels = parse_atd(data, what)
    for t in tunnels:
        for i, v in t.points.items():
            if not 0 <= i < ATD_POINTS or len(v) != 5:
                raise SystemExit(f"lnd-check: {what}: Tunnel {t.kind}'s point {i} isn't one of 0x60d380's")
        for v in (t.light1, t.light2):
            if v is not None and len(v) != 5:
                raise SystemExit(f"lnd-check: {what}: Tunnel {t.kind}'s light hasn't five numbers")
    keywords = (b"Tunnels", b"{", b"}", b"Tunnel", b"Point", b"Light1", b"Light2")
    for ln in data.split(b"\n"):
        ln = ln.strip(b" \t\r")
        if ln and not ln.startswith(b"//") and not ln.startswith(keywords):
            raise SystemExit(f"lnd-check: {what}: a line 0x60d380 passes over")
    used = sum(len(t.points) + (t.light1 is not None) + (t.light2 is not None) + 3 for t in tunnels) + 3
    lines = sum(1 for ln in data.split(b"\n") if ln.strip(b" \t\r") and not ln.strip(b" \t").startswith(b"//"))
    if used != lines:
        raise SystemExit(f"lnd-check: {what}: {lines} lines, {used} of them read")
    return len(tunnels)


def cmd_check(args: argparse.Namespace) -> None:
    sets: dict[bytes, bytes] = {}      # tile sets: id -> lower-case path
    nsets = 0
    for arc, e, data in in_archives(is_tile_set):
        t = parse_dat(data, e.value, f"{arc}:{e.path.decode('latin-1')}")
        if t.pack() != data:
            raise SystemExit(f"lnd-check: {arc}:{e.path.decode('latin-1')} doesn't write back byte for byte")
        if any(k >> 13 for k in t.keys) or len(t.keys) > 0x200:
            raise SystemExit(f"lnd-check: {arc}:{e.path.decode('latin-1')}: a key beyond 0x562620's 13 bits, "
                             "or more tiles than 9 bits number")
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
    atd = [check_atd(d, f"{arc}:{e.path.decode('latin-1')}") for arc, e, d in in_archives(lambda p: p.lower() == ATD)]
    if len(atd) != 1:
        raise SystemExit(f"lnd-check: {len(atd)} Terrains\\Tunnels.atd, not one")
    v = ", ".join(f"{c} at version {k}" for k, c in sorted(versions.items()))
    print(f"lnd-check: {n} .lnd ({v}) and {nsets} tile sets parse exactly, write back byte for byte, "
          f"and each .lnd's tile set is there; Tunnels.atd's {atd[0]} tunnels read, every line used")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("info")
    s.add_argument("files", nargs="+")
    s = sub.add_parser("png")
    s.add_argument("files", nargs="+")
    s.add_argument("-o", "--output")
    s = sub.add_parser("preview")
    s.add_argument("name")
    s.add_argument("-o", "--output")
    sub.add_parser("check")
    args = ap.parse_args()
    try:
        {"info": cmd_info, "png": cmd_png, "preview": cmd_preview, "check": cmd_check}[args.cmd](args)
    except (FormatError, wd.FormatError) as e:
        raise SystemExit(f"lnd: {e}")


if __name__ == "__main__":
    main()
