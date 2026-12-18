#!/usr/bin/env python3
"""The game's meshes, .msh (docs/FORMATS.md): parse, describe, check, convert.

  msh.py info [-v] FILE.msh...   the kind, the nodes and their counts
                                 (-v: the header's points, lights, footprint
                                 and slots, and each node's fields)
  msh.py obj FILE.msh... [-f N] [-o DIR]
                                 a geometry mesh as Wavefront OBJ (z up, y as
                                 the source had it), its nodes placed at frame
                                 N of their animations, or their last
                                 (default DIR: dump/msh)
  msh.py check                   every .msh in orig/'s archives parsed, its
                                 derived header fields recomputed, and written
                                 back byte for byte (make msh-check)

Every mesh starts with the header 0x5efb40 reads: a magic, version 1, four
words and fixed blocks: the points other objects attach at, the lights, the
footprint and the slots. The header's first word says which class reads the
rest. 0: a geometry mesh (0x6080a0): a word, then a chain of nodes
(0x607910), each with its vertices, a texture's name, its faces, its
animation's keys and a link to the next. 1: a tree (0x5c9470,
Class_0073acf0): an effect's fields, two strings, then child meshes, each a
whole mesh again with its own header.

What each field holds comes from the code that reads and draws them and
from the game's reader of the meshes' text source, which fills the same
fields (0x603300; docs/FORMATS.md). Exported meshes are the game's: they
stay in dump/.
"""
import argparse
import math
import os
import struct
import sys
from dataclasses import dataclass, field
from pathlib import Path
from typing import Iterator

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import wd  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
MAGIC = 0x4853454D   # "MESH", 0x5efb40 compares it
VERSION = 1
# what 0x5efb40 reads after the magic and version: four words, then blocks
# of these sizes (the object has four bytes between the 0x10 at +0x1ac and the
# 0x20 at +0x1c0 that the file doesn't fill)
HEADER_BLOCKS = (16, 0x30, 0xC0, 0x70, 0x20, 0x10, 0x10, 0x20, 0x188, 8)
HEADER = 8 + sum(HEADER_BLOCKS)
TREE_FIXED = 0x9C    # 0x5c9470's fields from +0x370 to +0x40c
VERTEX_BLOCK = 0xA0  # four vertices, ten fields of four lanes (0x607910)
ARRAYS = (8, 12, 12, 64)   # the element sizes of a node's four arrays
ARRAY_NAMES = ("faces", "scales", "translations", "rotations")
GEOMETRY, TREE = 0, 1
UNSET = -0x8000      # a slot's coordinates when the mesh has no such slot
FIXED = 256          # the slots' and extents' units: 1/256 (0x73ac98, 0x736190)

# The node's flags (+0x28): the low byte is how many levels the node closes
# before it (the transforms 0x604410 pops); the rest are bits
NODE_CHILD = 0x800          # opens a level: its own transform under the last
NODE_VIEWER_FACED = 0x100   # turned to face the viewer
NODE_BARREL = 0x200         # turned by the barrel's angle
NODE_ROTOR = 0x400          # turned about z by the rotor's angle
NODE_ATTACH = 0xF000        # 0x1000 << i: the object's attachment i hangs here, at slot 5 + i

# The header's fields, by their offset in the object (0x5efb40): name, offset,
# struct format. The file holds them from +0xc on, less the gap at +0x1bc.
HEADER_FIELDS: tuple[tuple[str, int, str], ...] = (
    ("kind", 0x0C, "<I"),          # 0 geometry, 1 tree
    ("footprint", 0x10, "<I"),     # cells of a 4x4 grid: bit 15 - (x + 4y)
    ("frames", 0x14, "<I"),        # animation a's frame count: byte 3 - a
    ("frame", 0x18, "<I"),         # the current frames, likewise (0 in files)
    ("points", 0x1C, "<12f"),      # slots 1 to 4 again, as floats (x, y, z)
    ("spots", 0x4C, "<" + "7fI4f" * 4),  # four spot lights (SPOT_FIELDS)
    ("omnis", 0x10C, "<28f"),      # four omni lights (OMNI_FIELDS)
    ("heights", 0x17C, "<16h"),    # each footprint cell's height, 1/256
    ("cells", 0x19C, "<16B"),      # each cell's four flags
    ("facings", 0x1AC, "<4I"),     # the footprint turned to each of 4 facings
    ("facing_cells", 0x1C0, "<4Q"),  # the cells' flags, likewise, 4 bits each
    ("slots", 0x1E0, "<" + "3h2B" * 49),  # 49 slots (SLOTS)
    ("extent", 0x368, "<4H"),      # the top level's |max y|, |min y|, |max x|, |min x|, 1/256
)
SPOT_FIELDS = ("x", "y", "z", "r", "g", "b", "reach", "heading", "tan_half_cone",
               "spread", "slope", "value")
OMNI_FIELDS = ("x", "y", "z", "r", "g", "b", "value")
# The slots' two-letter codes, as the text source names them (0x602090, the
# table at 0x751538): the code, its first slot and how many. SC fills the
# same slots as BC, and both their floats in "points"; MI's mark the node
# they're given in (NODE_ATTACH). Slots 13 to 16 are the spot lights' and
# 17 to 20 the omni lights' (0x602340).
SLOTS: tuple[tuple[str, int, int], ...] = (
    ("BC", 1, 4), ("MI", 5, 4), ("SS", 9, 4), ("spot", 13, 4), ("omni", 17, 4),
    ("TR", 21, 4), ("HT", 25, 4), ("SM", 29, 4), ("WT", 33, 4), ("CH", 37, 2),
    ("ST", 39, 2), ("SE", 41, 2), ("SK", 43, 2), ("IN", 45, 1), ("CE", 46, 1),
    ("PR", 47, 1), ("MV", 48, 1), ("LN", 49, 1),
)

# A tree's fields (0x5c9470, from +0x370; the names from 0x5c8710's keywords)
TREE_FIELDS: tuple[tuple[str, int, str], ...] = (
    ("effect", 0x370, "<I"),       # TREE_EFFECTS
    ("light_type", 0x374, "<I"),   # 0 Const, 1 Pyramid, 2 Trapezium, 3 Random
    ("frames", 0x378, "<5i"),      # Frames: the first, the count (last - first + 1), the fourth, fifth and third
    ("frame_steps", 0x38C, "<2f"),  # 1 / the fourth and fifth
    ("size", 0x394, "<4f"),        # a rectangle: x0, y0, x1, y1
    ("size2", 0x3A4, "<4f"),       # another
    ("size_extra", 0x3B4, "<2f"),  # Size's fifth value; half its width
    ("additive", 0x3C0, "<I"),
    ("light", 0x3C4, "<3f"),       # r, g, b times the intensity
    ("color", 0x3D0, "<4f"),       # r, g, b and a fourth
    ("alpha", 0x3E0, "<I2f"),      # Alpha's integer, its second and first floats
    ("scale", 0x3EC, "<2f"),       # Scale's second and first
    ("position", 0x3F4, "<3f"),
    ("position2", 0x400, "<3f"),
)
TREE_EFFECTS = {0: "none", 1: "Explosion", 2: "Track", 3: "ScaleableObject",
                4: "MappedExplosion", 5: "FlatExplosion", 6: "Laser", 7: "LaserWall",
                8: "Shockwave", 9: "line", 10: "Sphere", 11: "ElectricalCannon",
                12: "Lighting", 13: "Smoke", 14: "Kilwater"}


class FormatError(Exception):
    pass


class Reader:
    def __init__(self, data: bytes, what: str) -> None:
        self.data, self.what, self.at = data, what, 0

    def take(self, n: int) -> bytes:
        if n < 0 or self.at + n > len(self.data):
            raise FormatError(f"{self.what}: ends at {self.at:#x}, {n} bytes wanted")
        b = self.data[self.at:self.at + n]
        self.at += n
        return b

    def u32(self) -> int:
        return int.from_bytes(self.take(4), "little")

    def string(self) -> bytes:
        return self.take(self.u32())


def put(out: bytearray, *words: int) -> None:
    out += struct.pack(f"<{len(words)}I", *words)


def header_at(offset: int) -> int:
    """Where the object's header field at +offset is in the header's bytes."""
    return offset - 0xC if offset < 0x1BC else offset - 0x10


@dataclass
class Vertex:
    position: tuple[float, float, float]
    normal: tuple[float, float, float]
    uv: tuple[float, float]     # v as the game draws it: 1 - the source's
    zero: int                   # field 8: 0 in every file
    same_normal: int            # an earlier vertex with this normal, or 0xffff
    same_position: int          # an earlier vertex at this position, or 0xffff


@dataclass
class Node:
    """A geometry node (0x607910; Class_0073af84, 0x94 bytes)."""
    vertices: int               # +0x14: the vertex count
    blocks: bytes               # +0x4: the vertices, VERTEX_BLOCK bytes per four
    flags: int                  # +0x28: levels closed (low byte) and NODE_* bits
    texture: bytes              # +0x2c: its name, to 0x5ece90
    arrays: list[bytes]         # +0x30, +0x44, +0x58, +0x6c: ARRAY_NAMES
    animation: int              # +0x80: which of the four animations its keys follow
    position: bytes             # +0x84: 3 floats, its place when it has no translations
    barrel: int                 # +0x90: the barrel's number (with NODE_BARREL)
    more: int                   # +0x24: non-zero when another node follows

    @classmethod
    def read(cls, r: Reader) -> "Node":
        vertices = r.u32()
        blocks = r.take(r.u32() * VERTEX_BLOCK)
        flags = r.u32()
        texture = r.string()
        arrays = [r.take(r.u32() * size) for size in ARRAYS]
        animation, position, barrel, more = r.u32(), r.take(12), r.take(1)[0], r.u32()
        return cls(vertices, blocks, flags, texture, arrays, animation, position, barrel, more)

    def pack(self, out: bytearray) -> None:
        put(out, self.vertices, len(self.blocks) // VERTEX_BLOCK)
        out += self.blocks
        put(out, self.flags, len(self.texture))
        out += self.texture
        for a, size in zip(self.arrays, ARRAYS):
            put(out, len(a) // size)
            out += a
        put(out, self.animation)
        out += self.position + bytes([self.barrel])
        put(out, self.more)

    def vertex(self, i: int) -> Vertex:
        """Vertex i: field k of block i / 4 holds four floats, lane i % 4."""
        base = i // 4 * VERTEX_BLOCK
        lane = i % 4

        def f(k: int) -> float:
            return struct.unpack_from("<f", self.blocks, base + 16 * k + 4 * lane)[0]

        def h(off: int) -> int:
            return struct.unpack_from("<H", self.blocks, base + off + 2 * lane)[0]

        zero = struct.unpack_from("<I", self.blocks, base + 0x80 + 4 * lane)[0]
        return Vertex((f(0), f(1), f(2)), (f(3), f(4), f(5)), (f(6), f(7)), zero,
                      h(0x90), h(0x98))

    def faces(self) -> Iterator[tuple[int, int, int, int]]:
        """Three vertex indices and the flags: 1, and 2 when it faces up."""
        a = self.arrays[0]
        for i in range(0, len(a), 8):
            yield struct.unpack_from("<4H", a, i)

    def key(self, array: int, frame: int) -> tuple[float, ...] | None:
        """A scale (1), translation (2) or rotation (3, a 4x4 matrix) at a frame."""
        size = ARRAYS[array]
        a = self.arrays[array]
        n = len(a) // size
        if not n:
            return None
        frame = min(frame, n - 1)
        return struct.unpack_from(f"<{size // 4}f", a, frame * size)


@dataclass
class Mesh:
    header: bytes               # after the magic and version: HEADER - 8 bytes
    closes: int = 0             # a geometry mesh's levels closed after the last node (+0x5d4)
    nodes: list[Node] = field(default_factory=list)     # a geometry mesh's chain
    fixed: bytes = b""          # a tree's fields (TREE_FIELDS)
    name: bytes = b""           # a tree's first string (+0x410)
    resource: bytes = b""       # its second, a texture to 0x5ece90 (+0x414)
    children: list["Mesh"] = field(default_factory=list)

    @property
    def kind(self) -> int:
        return int.from_bytes(self.header[:4], "little")

    def field(self, name: str) -> tuple[int | float, ...]:
        for n, off, fmt in HEADER_FIELDS:
            if n == name:
                return struct.unpack_from(fmt, self.header, header_at(off))
        raise KeyError(name)

    def tree_field(self, name: str) -> tuple[int | float, ...]:
        for n, off, fmt in TREE_FIELDS:
            if n == name:
                return struct.unpack_from(fmt, self.fixed, off - 0x370)
        raise KeyError(name)

    def frame_count(self, animation: int) -> int:
        return int(self.field("frames")[0]) >> (24 - 8 * animation) & 0xFF

    @classmethod
    def read(cls, r: Reader) -> "Mesh":
        if r.u32() != MAGIC or r.u32() != VERSION:
            raise FormatError(f"{r.what}: no mesh header at {r.at - 8:#x}")
        m = cls(r.take(HEADER - 8))
        if m.kind == GEOMETRY:
            m.closes = r.u32()
            while True:
                m.nodes.append(Node.read(r))
                if not m.nodes[-1].more:
                    break
        elif m.kind == TREE:
            m.fixed = r.take(TREE_FIXED)
            m.name, m.resource = r.string(), r.string()
            m.children = [cls.read(r) for _ in range(r.u32())]
        else:
            raise FormatError(f"{r.what}: a mesh of kind {m.kind}, neither 0 nor 1")
        return m

    def pack(self, out: bytearray) -> None:
        put(out, MAGIC, VERSION)
        out += self.header
        if self.kind == GEOMETRY:
            put(out, self.closes)
            for n in self.nodes:
                n.pack(out)
        else:
            out += self.fixed
            for s in (self.name, self.resource):
                put(out, len(s))
                out += s
            put(out, len(self.children))
            for c in self.children:
                c.pack(out)

    def walk(self) -> Iterator["Mesh"]:
        yield self
        for c in self.children:
            yield from c.walk()


def parse(data: bytes, what: str = "mesh") -> Mesh:
    r = Reader(data, what)
    m = Mesh.read(r)
    if r.at != len(data):
        raise FormatError(f"{what}: {len(data) - r.at} bytes after the mesh")
    return m


def pack(m: Mesh) -> bytes:
    out = bytearray()
    m.pack(out)
    return bytes(out)


# The footprint's cell for each facing (0x607220's four cases): cell
# x + 4y of the mask moves to this one
FACING_CELL = (
    lambda y, x: y + (3 - x) * 4,
    lambda y, x: y * 4 + x,
    lambda y, x: x * 4 - y + 3,
    lambda y, x: 15 - y * 4 - x,
)


def derived_facings(footprint: int) -> list[int]:
    """The low 16 bits of each facing's mask, as 0x607220 turns the footprint."""
    out = []
    for turn in FACING_CELL:
        mask = 0
        for i in range(16):
            if footprint >> (15 - i) & 1:
                mask |= 1 << (15 - turn(i >> 2, i & 3))
        out.append(mask)
    return out


def derived_extent(m: Mesh) -> list[int] | None:
    """+0x368 as 0x6070e0 computes it: the top level's vertices' extremes."""
    xs: list[float] = []
    ys: list[float] = []
    depth = 0
    for n in m.nodes:
        depth -= n.flags & 0xFF
        if n.flags & NODE_CHILD:
            depth += 1
        if depth == 0:
            for i in range(n.vertices):
                p = n.vertex(i).position
                xs.append(p[0])
                ys.append(p[1])
    if not xs:
        return None
    return [int(abs(v) * FIXED) for v in (max(ys), min(ys), max(xs), min(xs))]


def meshes_in_archives() -> Iterator[tuple[str, str, bytes]]:
    for p in sorted((ROOT / "orig" / "WDFiles").glob("*.wd")):
        arc = wd.parse(p.read_bytes(), str(p))
        for e in arc.entries:
            if e.path.lower().endswith(b".msh") and (data := arc.member(e)) is not None:
                yield p.name, e.path.decode("latin-1"), data


def fmt_floats(v: tuple[int | float, ...]) -> str:
    return "(" + ", ".join(f"{x:g}" for x in v) + ")"


def describe_header(m: Mesh, pad: str) -> Iterator[str]:
    frames = [m.frame_count(a) for a in range(4)]
    if any(frames):
        yield f"{pad}frames by animation: {frames}"
    pts = m.field("points")
    for i in range(4):
        p = pts[3 * i:3 * i + 3]
        if any(p) and p != (-0.5, -0.5, 0.0):
            yield f"{pad}point {i + 1}: {fmt_floats(p)}"
    spots = m.field("spots")
    for i in range(4):
        s = spots[12 * i:12 * i + 12]
        if any(s[3:]):
            yield f"{pad}spot {i + 1}: " + ", ".join(f"{k} {v:g}" for k, v in zip(SPOT_FIELDS, s))
    omnis = m.field("omnis")
    for i in range(4):
        s = omnis[7 * i:7 * i + 7]
        if any(s[3:]):
            yield f"{pad}omni {i + 1}: " + ", ".join(f"{k} {v:g}" for k, v in zip(OMNI_FIELDS, s))
    fp = int(m.field("footprint")[0])
    if fp:
        heights, cells = m.field("heights"), m.field("cells")
        yield f"{pad}footprint (x across, y down; height/256 and flags):"
        for y in range(4):
            row = []
            for x in range(4):
                c = x + 4 * y
                row.append(f"{heights[c] / FIXED:5.2f}/{cells[c]:x}" if fp >> (15 - c) & 1 else "    .   ")
            yield f"{pad}  " + " ".join(row)
    ext = m.field("extent")
    if any(ext):
        yield f"{pad}extent: y {-ext[1] / FIXED:g} to {ext[0] / FIXED:g}, x {-ext[3] / FIXED:g} to {ext[2] / FIXED:g}"
    slots = m.field("slots")
    for code, first, count in SLOTS:
        for k in range(count):
            s = first + k
            x, y, z, angle, value = slots[5 * (s - 1):5 * s]
            if (x, y, z) != (UNSET,) * 3:
                yield (f"{pad}slot {s} ({code} {k + 1}): ({x / FIXED:g}, {y / FIXED:g}, {z / FIXED:g}),"
                       f" angle {angle}, value {value}")


def describe(m: Mesh, depth: int = 0, verbose: bool = False) -> Iterator[str]:
    pad = "  " * depth
    if m.kind == GEOMETRY:
        yield f"{pad}geometry, {len(m.nodes)} nodes, {m.closes} levels closed at the end"
        if verbose:
            yield from describe_header(m, pad + "  ")
        for n in m.nodes:
            counts = ", ".join(f"{len(a) // s} {name}" for a, s, name in zip(n.arrays, ARRAYS, ARRAY_NAMES))
            yield (f"{pad}  {n.vertices} vertices, texture {n.texture.decode('latin-1')!r},"
                   f" {counts}")
            if verbose:
                bits = [name for bit, name in ((NODE_CHILD, "child"), (NODE_VIEWER_FACED, "viewer-faced"),
                                               (NODE_BARREL, f"barrel {n.barrel}"), (NODE_ROTOR, "rotor"))
                        if n.flags & bit]
                bits += [f"attachment {i}" for i in range(4) if n.flags & 0x1000 << i]
                pos = struct.unpack("<3f", n.position)
                yield (f"{pad}    closes {n.flags & 0xFF}, {', '.join(bits) or 'no bits'},"
                       f" animation {n.animation}, position {fmt_floats(pos)}")
    else:
        effect = int(m.tree_field("effect")[0])
        yield (f"{pad}tree {m.name.decode('latin-1')!r}, {TREE_EFFECTS.get(effect, effect)},"
               f" texture {m.resource.decode('latin-1')!r}, {len(m.children)} children")
        if verbose:
            for name, _, _ in TREE_FIELDS[1:]:
                yield f"{pad}  {name}: {fmt_floats(m.tree_field(name))}"
        for c in m.children:
            yield from describe(c, depth + 1, verbose)


def cmd_info(args: argparse.Namespace) -> None:
    for f in args.files:
        print(f)
        for line in describe(parse(Path(f).read_bytes(), f), 1, args.verbose):
            print(line)


# Row vectors, as the game's matrices (0x5ee050 multiplies P * C: P first):
# a matrix is 16 floats, rows the x, y and z axes' images and the translation
Matrix = list[float]
IDENTITY: Matrix = [1.0, 0, 0, 0, 0, 1.0, 0, 0, 0, 0, 1.0, 0, 0, 0, 0, 1.0]


def mul(p: Matrix, c: Matrix) -> Matrix:
    return [sum(p[4 * i + k] * c[4 * k + j] for k in range(4)) for i in range(4) for j in range(4)]


def node_matrices(m: Mesh, frame: int) -> list[Matrix]:
    """Each node's transform at a frame of its animation, as 0x604410 builds
    them: a node with NODE_CHILD pushes the current one and puts its own
    under it (translation, the rotor's and the key's rotation, the scale);
    the low byte of the next node's flags pops levels. The barrel and the
    rotor are left at rest, a viewer-faced node unturned."""
    current = IDENTITY
    stack: list[Matrix] = []
    out = []
    for n in m.nodes:
        for _ in range(n.flags & 0xFF):
            current = stack.pop() if stack else IDENTITY
        if n.flags & NODE_CHILD:
            stack.append(current)
            f = min(frame, max(m.frame_count(n.animation) - 1, 0))
            t = n.key(2, f) if not n.flags & NODE_VIEWER_FACED else None
            x, y, z = t if t else struct.unpack("<3f", n.position)
            current = mul([1.0, 0, 0, 0, 0, 1.0, 0, 0, 0, 0, 1.0, 0, x, y, z, 1.0], current)
            if not n.flags & NODE_VIEWER_FACED:
                rot = n.key(3, f)
                if rot:
                    current = mul(list(rot), current)
                s = n.key(1, f)
                if s:
                    current = mul([s[0], 0, 0, 0, 0, s[1], 0, 0, 0, 0, s[2], 0, 0, 0, 0, 1.0], current)
        out.append(current)
    return out


def obj_text(m: Mesh, frame: int, mtl: str) -> tuple[str, str]:
    lines = [f"mtllib {mtl}"]
    textures: list[str] = []
    base = 1
    for i, (n, c) in enumerate(zip(m.nodes, node_matrices(m, frame))):
        tex = n.texture.decode("latin-1")
        mat = Path(tex.replace("\\", "/")).stem or "none"
        if tex not in textures:
            textures.append(tex)
        lines.append(f"g node{i}")
        lines.append(f"usemtl {mat}")
        for k in range(n.vertices):
            v = n.vertex(k)
            p = v.position
            w = [p[0] * c[j] + p[1] * c[4 + j] + p[2] * c[8 + j] + c[12 + j] for j in range(3)]
            nm = [v.normal[0] * c[j] + v.normal[1] * c[4 + j] + v.normal[2] * c[8 + j] for j in range(3)]
            ln = math.sqrt(sum(x * x for x in nm)) or 1.0
            # the source's frame: the game's y is the source's negated (0x603300),
            # which makes the game's clockwise faces counter-clockwise, as OBJ has them
            lines.append("v {:.6g} {:.6g} {:.6g}".format(w[0], -w[1], w[2]))
            lines.append("vn {:.6g} {:.6g} {:.6g}".format(nm[0] / ln, -nm[1] / ln, nm[2] / ln))
            lines.append(f"vt {v.uv[0]:.6g} {1 - v.uv[1]:.6g}")
        for a, b, cc, _ in n.faces():
            lines.append("f " + " ".join(f"{base + j}/{base + j}/{base + j}" for j in (a, b, cc)))
        base += n.vertices
    mats = []
    for tex in textures:
        stem = Path(tex.replace("\\", "/")).stem or "none"
        mats += [f"newmtl {stem}", f"map_Kd {stem}.png", ""]
    return "\n".join(lines) + "\n", "\n".join(mats)


def cmd_obj(args: argparse.Namespace) -> None:
    out = Path(args.output)
    out.mkdir(parents=True, exist_ok=True)
    for f in args.files:
        m = parse(Path(f).read_bytes(), f)
        if m.kind != GEOMETRY:
            print(f"msh: {f}: a tree, no geometry of its own: not exported")
            continue
        stem = Path(f).stem
        obj, mtl = obj_text(m, args.frame, f"{stem}.mtl")
        (out / f"{stem}.obj").write_text(obj)
        (out / f"{stem}.mtl").write_text(mtl)
        print(f"msh: {f}: {sum(n.vertices for n in m.nodes)} vertices to {out / stem}.obj")


def check_derived(m: Mesh, what: str) -> None:
    """The header fields the game derives from others when it reads the text
    source (0x607220, 0x6070e0) agree with what the file holds."""
    if m.kind != GEOMETRY:
        return
    facings = m.field("facings")
    want = derived_facings(int(m.field("footprint")[0]))
    if [int(f) & 0xFFFF for f in facings] != want:
        raise SystemExit(f"msh-check: {what}: the facings aren't the footprint turned")
    ext = derived_extent(m)
    if ext is not None and any(abs(a - int(b)) > 1 for a, b in zip(ext, m.field("extent"))):
        raise SystemExit(f"msh-check: {what}: the extent isn't the top level's")
    for n in m.nodes:
        for name, k in (("scales", 1), ("translations", 2), ("rotations", 3)):
            count = len(n.arrays[k]) // ARRAYS[k]
            if count and abs(count - m.frame_count(n.animation)) > 1:
                raise SystemExit(f"msh-check: {what}: {count} {name}, not one per frame")
        for a, b, c, _ in n.faces():
            if max(a, b, c) >= n.vertices:
                raise SystemExit(f"msh-check: {what}: a face past the vertices")


def cmd_check(args: argparse.Namespace) -> None:
    n = 0
    kinds = {GEOMETRY: 0, TREE: 0}
    for arc, path, data in meshes_in_archives():
        what = f"{arc}:{path}"
        m = parse(data, what)
        if pack(m) != data:
            raise SystemExit(f"msh-check: {what} doesn't write back byte for byte")
        for sub in m.walk():
            check_derived(sub, what)
        n += 1
        kinds[m.kind] += 1
    if not n:
        raise SystemExit("msh-check: no meshes (make import first)")
    print(f"msh-check: {n} meshes ({kinds[GEOMETRY]} geometry, {kinds[TREE]} trees),"
          " parse exactly, their derived fields agree, and write back byte for byte")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("info")
    s.add_argument("-v", "--verbose", action="store_true")
    s.add_argument("files", nargs="+")
    s = sub.add_parser("obj")
    s.add_argument("files", nargs="+")
    s.add_argument("-f", "--frame", type=int, default=0)
    s.add_argument("-o", "--output", default=str(ROOT / "dump" / "msh"))
    sub.add_parser("check")
    args = ap.parse_args()
    try:
        {"info": cmd_info, "obj": cmd_obj, "check": cmd_check}[args.cmd](args)
    except (FormatError, wd.FormatError) as e:
        raise SystemExit(f"msh: {e}")


if __name__ == "__main__":
    main()
