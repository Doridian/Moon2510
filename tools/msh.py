#!/usr/bin/env python3
"""The game's meshes, .msh (docs/FORMATS.md): parse, describe, check.

  msh.py info FILE.msh...   the kind, the nodes and their counts
  msh.py check              every .msh in orig/'s archives parsed and written
                            back byte for byte (make msh-check)

Every mesh starts with the header 0x5efb40 reads: a magic, version 1, four
words and fixed blocks. The header's first word says which class reads the
rest. 0: a geometry mesh (0x6080a0): a word, then a chain of nodes
(0x607910), each with its vertices, a texture's name, four arrays and a
link to the next. 1: a tree (0x5c9470, Class_0073acf0): fixed fields, two
strings, then child meshes, each a whole mesh again with its own header.
"""
import argparse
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
VERTEX_BLOCK = 0xA0  # four vertices, ten fields of four floats (0x607910)
ARRAYS = (8, 12, 12, 64)   # the element sizes of a node's four arrays
GEOMETRY, TREE = 0, 1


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


@dataclass
class Node:
    """A geometry node (0x607910)."""
    vertices: int               # +0x14: the vertex count
    blocks: bytes               # the vertices, VERTEX_BLOCK bytes per four
    word_28: int
    texture: bytes              # its name, to 0x5ece90
    arrays: list[bytes]         # four, of ARRAYS' element sizes
    word_80: int
    bytes_84: bytes             # 12 bytes
    byte_90: int
    more: int                   # +0x24: non-zero when another node follows

    @classmethod
    def read(cls, r: Reader) -> "Node":
        vertices = r.u32()
        blocks = r.take(r.u32() * VERTEX_BLOCK)
        word_28 = r.u32()
        texture = r.string()
        arrays = [r.take(r.u32() * size) for size in ARRAYS]
        word_80, bytes_84, byte_90, more = r.u32(), r.take(12), r.take(1)[0], r.u32()
        return cls(vertices, blocks, word_28, texture, arrays, word_80, bytes_84, byte_90, more)

    def pack(self, out: bytearray) -> None:
        put(out, self.vertices, len(self.blocks) // VERTEX_BLOCK)
        out += self.blocks
        put(out, self.word_28, len(self.texture))
        out += self.texture
        for a, size in zip(self.arrays, ARRAYS):
            put(out, len(a) // size)
            out += a
        put(out, self.word_80)
        out += self.bytes_84 + bytes([self.byte_90])
        put(out, self.more)


@dataclass
class Mesh:
    header: bytes               # after the magic and version: HEADER - 8 bytes
    word: int = 0               # a geometry mesh's word after the header (+0x5d4)
    nodes: list[Node] = field(default_factory=list)     # a geometry mesh's chain
    fixed: bytes = b""          # a tree's fields
    name: bytes = b""           # a tree's first string (+0x410)
    resource: bytes = b""       # its second, to 0x5ece90 (+0x414)
    children: list["Mesh"] = field(default_factory=list)

    @property
    def kind(self) -> int:
        return int.from_bytes(self.header[:4], "little")

    @classmethod
    def read(cls, r: Reader) -> "Mesh":
        if r.u32() != MAGIC or r.u32() != VERSION:
            raise FormatError(f"{r.what}: no mesh header at {r.at - 8:#x}")
        m = cls(r.take(HEADER - 8))
        if m.kind == GEOMETRY:
            m.word = r.u32()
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
            put(out, self.word)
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


def meshes_in_archives() -> Iterator[tuple[str, str, bytes]]:
    for p in sorted((ROOT / "orig" / "WDFiles").glob("*.wd")):
        arc = wd.parse(p.read_bytes(), str(p))
        for e in arc.entries:
            if e.path.lower().endswith(b".msh") and (data := arc.member(e)) is not None:
                yield p.name, e.path.decode("latin-1"), data


def describe(m: Mesh, depth: int = 0) -> Iterator[str]:
    pad = "  " * depth
    if m.kind == GEOMETRY:
        yield f"{pad}geometry, word {m.word:#x}, {len(m.nodes)} nodes"
        for n in m.nodes:
            counts = ", ".join(str(len(a) // s) for a, s in zip(n.arrays, ARRAYS))
            yield (f"{pad}  {n.vertices} vertices, texture {n.texture.decode('latin-1')!r},"
                   f" arrays {counts}")
    else:
        yield f"{pad}tree {m.name.decode('latin-1')!r}, {len(m.children)} children"
        for c in m.children:
            yield from describe(c, depth + 1)


def cmd_info(args: argparse.Namespace) -> None:
    for f in args.files:
        print(f)
        for line in describe(parse(Path(f).read_bytes(), f), 1):
            print(line)


def cmd_check(args: argparse.Namespace) -> None:
    n = 0
    kinds = {GEOMETRY: 0, TREE: 0}
    for arc, path, data in meshes_in_archives():
        m = parse(data, f"{arc}:{path}")
        if pack(m) != data:
            raise SystemExit(f"msh-check: {arc}:{path} doesn't write back byte for byte")
        n += 1
        kinds[m.kind] += 1
    if not n:
        raise SystemExit("msh-check: no meshes (make import first)")
    print(f"msh-check: {n} meshes ({kinds[GEOMETRY]} geometry, {kinds[TREE]} trees),"
          " parse exactly and write back byte for byte")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("info")
    s.add_argument("files", nargs="+")
    sub.add_parser("check")
    args = ap.parse_args()
    try:
        {"info": cmd_info, "check": cmd_check}[args.cmd](args)
    except (FormatError, wd.FormatError) as e:
        raise SystemExit(f"msh: {e}")


if __name__ == "__main__":
    main()
