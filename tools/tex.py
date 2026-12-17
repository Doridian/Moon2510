#!/usr/bin/env python3
"""The game's textures, .tex (docs/FORMATS.md): parse, export to PNG, check.

  tex.py info FILE.tex...              header, counts and each image's fields
  tex.py png FILE.tex... [-o DIR]      each image's top level as PNG (default DIR: dump/tex)
  tex.py check                         every .tex in orig/'s archives parsed and written
                                       back byte for byte (make tex-check)

The layout is 0x619e40's and 0x61a2b0's. The pixel byte order (R, G, B, A)
is read from the textures themselves, not yet from the code that uploads
them (docs/FORMATS.md). Exported images are the game's: they stay in dump/.
"""
from __future__ import annotations

import argparse
import os
import struct
import sys
import zlib
from collections.abc import Iterator
from dataclasses import dataclass, field
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import wd  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
MAGIC = 0x00584554   # "TEX\0"
VERSION = 1
# file flags: counts whose product is the number of images (0x619e40)
COUNTS = (0x80000000, 0x40000000, 0x10000000)
# image flags (0x61a2b0)
IMAGE = 0x02         # required
MIPS = 0x04          # a mip level count
WIDTH = 0x01000000
HEIGHT = 0x02000000
EXTRA = (0x10000, 0x20000, 0x40000, 0x80000)  # four optional u32s, meaning not established
# pixel formats
GREY8 = 0x8          # one byte per pixel (none in the install)
RGBA8888 = 0x8888    # four bytes per pixel
PACKED = 0x20000888  # a sized blob, decoded by 0x61ae50 (none in the install)


class FormatError(Exception):
    pass


@dataclass
class Image:
    flags: int
    format: int
    width: int = 1
    height: int = 1
    mips: int = 1
    extra: dict[int, int] = field(default_factory=dict)
    data: bytes = b""

    def pixels(self) -> int:
        """Pixels in all mip levels: each level a quarter of the one before (0x61a2b0)."""
        n = total = self.width * self.height
        for _ in range(self.mips - 1):
            n >>= 2
            total += n
        return total

    def pack(self) -> bytes:
        out = bytearray(struct.pack("<I", self.format))
        if self.flags & WIDTH:
            out += struct.pack("<I", self.width)
        if self.flags & HEIGHT:
            out += struct.pack("<I", self.height)
        if self.flags & MIPS:
            out += struct.pack("<I", self.mips)
        for bit in EXTRA:
            if self.flags & bit:
                out += struct.pack("<I", self.extra[bit])
        if self.format == PACKED:
            out += struct.pack("<I", len(self.data))
        return bytes(out + self.data)


@dataclass
class Texture:
    flags: int
    counts: tuple[int, ...] = (1, 1, 1)
    images: list[Image] = field(default_factory=list)

    def pack(self) -> bytes:
        out = bytearray(struct.pack("<III", MAGIC, VERSION, self.flags))
        for bit, n in zip(COUNTS, self.counts):
            if self.flags & bit:
                out += struct.pack("<I", n)
        if len(self.images) == 1 and _product(self.counts) < 2:
            return bytes(out + self.images[0].pack())
        for im in self.images:
            out += struct.pack("<III", MAGIC, VERSION, im.flags) + im.pack()
        return bytes(out)


def _product(c: tuple[int, ...]) -> int:
    return c[0] * c[1] * c[2]


class _Reader:
    def __init__(self, data: bytes, what: str) -> None:
        self.data, self.pos, self.what = data, 0, what

    def u32(self) -> int:
        if self.pos + 4 > len(self.data):
            raise FormatError(f"{self.what}: ends at {self.pos}")
        v = struct.unpack_from("<I", self.data, self.pos)[0]
        self.pos += 4
        return v

    def take(self, n: int) -> bytes:
        if self.pos + n > len(self.data):
            raise FormatError(f"{self.what}: pixels run past the end")
        b = self.data[self.pos:self.pos + n]
        self.pos += n
        return b

    def header(self) -> int:
        if self.u32() != MAGIC:
            raise FormatError(f"{self.what}: not a .tex")
        if (v := self.u32()) != VERSION:
            raise FormatError(f"{self.what}: version {v}")
        return self.u32()

    def image(self, flags: int) -> Image:
        if not flags & IMAGE:
            raise FormatError(f"{self.what}: image flags {flags:#x} without 0x02")
        im = Image(flags, self.u32())
        if flags & WIDTH:
            im.width = self.u32()
        if flags & HEIGHT:
            im.height = self.u32()
        if flags & MIPS:
            im.mips = self.u32()
        for bit in EXTRA:
            if flags & bit:
                im.extra[bit] = self.u32()
        if im.format == GREY8:
            im.data = self.take(im.pixels())
        elif im.format == RGBA8888:
            im.data = self.take(4 * im.pixels())
        elif im.format == PACKED:
            im.data = self.take(self.u32())
        else:
            raise FormatError(f"{self.what}: pixel format {im.format:#x}")
        return im


def parse(data: bytes, what: str = "texture") -> Texture:
    r = _Reader(data, what)
    flags = r.header()
    counts = tuple(r.u32() if flags & bit else 1 for bit in COUNTS)
    t = Texture(flags, counts)
    n = _product(counts)
    if n < 2:
        t.images.append(r.image(flags))
    else:
        for _ in range(n):
            t.images.append(r.image(r.header()))
    if r.pos != len(data):
        raise FormatError(f"{what}: {len(data) - r.pos} bytes left over")
    return t


def png(width: int, height: int, rgba: bytes) -> bytes:
    """A plain RGBA PNG."""
    rows = b"".join(b"\0" + rgba[y * width * 4:(y + 1) * width * 4] for y in range(height))

    def chunk(kind: bytes, body: bytes) -> bytes:
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(rows, 6)) + chunk(b"IEND", b""))


def textures_in_archives() -> Iterator[tuple[str, str, bytes]]:
    for p in sorted((ROOT / "orig" / "WDFiles").glob("*.wd")):
        arc = wd.parse(p.read_bytes(), str(p))
        for e in arc.entries:
            if e.path.lower().endswith(b".tex") and (data := arc.member(e)) is not None:
                yield p.name, e.path.decode("latin-1"), data


def cmd_info(args: argparse.Namespace) -> None:
    for p in args.files:
        t = parse(Path(p).read_bytes(), p)
        print(f"{p}: flags {t.flags:#010x}, counts {t.counts}, {len(t.images)} images")
        for i, im in enumerate(t.images):
            extra = " ".join(f"{k:#x}={v}" for k, v in im.extra.items())
            print(f"  {i:4}: flags {im.flags:#010x} format {im.format:#x} {im.width}x{im.height} mips {im.mips} {extra}".rstrip())


def cmd_png(args: argparse.Namespace) -> None:
    out = Path(args.output)
    out.mkdir(parents=True, exist_ok=True)
    for p in args.files:
        t = parse(Path(p).read_bytes(), p)
        stem = Path(p).stem
        for i, im in enumerate(t.images):
            if im.format != RGBA8888:
                print(f"tex: {p}: image {i} has format {im.format:#x}, not exported")
                continue
            name = f"{stem}.png" if len(t.images) == 1 else f"{stem}_{i:03}.png"
            (out / name).write_bytes(png(im.width, im.height, im.data[:4 * im.width * im.height]))
        print(f"tex: {p}: {len(t.images)} images to {out}/")


def cmd_check(args: argparse.Namespace) -> None:
    n = images = 0
    for arc, path, data in textures_in_archives():
        t = parse(data, f"{arc}:{path}")
        if t.pack() != data:
            raise SystemExit(f"tex-check: {arc}:{path} doesn't write back byte for byte")
        n += 1
        images += len(t.images)
    if not n:
        raise SystemExit("tex-check: no textures (make import first)")
    print(f"tex-check: {n} textures, {images} images, parse exactly and write back byte for byte")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("info")
    s.add_argument("files", nargs="+")
    s = sub.add_parser("png")
    s.add_argument("files", nargs="+")
    s.add_argument("-o", "--output", default=str(ROOT / "dump" / "tex"))
    sub.add_parser("check")
    args = ap.parse_args()
    try:
        {"info": cmd_info, "png": cmd_png, "check": cmd_check}[args.cmd](args)
    except (FormatError, wd.FormatError) as e:
        raise SystemExit(f"tex: {e}")


if __name__ == "__main__":
    main()
