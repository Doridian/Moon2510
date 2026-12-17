#!/usr/bin/env python3
"""The game's sound packs, .wpk (docs/FORMATS.md): parse, list, check.

  wpk.py info FILE.wpk...   the header's counts and each entry
  wpk.py check              every .wpk in orig/'s archives parsed and written
                            back byte for byte (make wpk-check)

The layout is the reader's, 0x677000: a 0x18-byte header (a magic, a
version 0, three counts, the size of what follows), then the entries, as
many as the three counts together: each a word and a sound's path, ending
in a zero byte.
"""
import argparse
import os
import struct
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import Iterator

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import wd  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
MAGIC = 0x004B5057   # "WPK\0", 0x677000 compares it
VERSION = 0
HEADER = struct.Struct("<6I")


class FormatError(Exception):
    pass


@dataclass
class Pack:
    counts: tuple[int, int, int]    # kept at +0x1c, +0x20, +0x24; meanings not established
    entries: list[tuple[int, bytes]]  # (the word, the path)

    def pack(self) -> bytes:
        body = b"".join(struct.pack("<I", w) + p + b"\0" for w, p in self.entries)
        return HEADER.pack(MAGIC, VERSION, *self.counts, len(body)) + body


def parse(data: bytes, what: str = "sound pack") -> Pack:
    if len(data) < HEADER.size:
        raise FormatError(f"{what}: shorter than its header")
    magic, version, a, b, c, size = HEADER.unpack_from(data)
    if magic != MAGIC or version != VERSION:
        raise FormatError(f"{what}: not a .wpk (0x677000 wants the magic and version {VERSION})")
    if HEADER.size + size != len(data):
        raise FormatError(f"{what}: the header says {size} bytes follow, {len(data) - HEADER.size} do")
    at, entries = HEADER.size, []
    for _ in range(a + b + c):
        end = data.find(b"\0", at + 4)
        if end < 0:
            raise FormatError(f"{what}: an entry at {at:#x} has no end")
        entries.append((struct.unpack_from("<I", data, at)[0], data[at + 4:end]))
        at = end + 1
    if at != len(data):
        raise FormatError(f"{what}: {len(data) - at} bytes after the last entry")
    return Pack((a, b, c), entries)


def packs_in_archives() -> Iterator[tuple[str, str, bytes]]:
    for p in sorted((ROOT / "orig" / "WDFiles").glob("*.wd")):
        arc = wd.parse(p.read_bytes(), str(p))
        for e in arc.entries:
            if e.path.lower().endswith(b".wpk") and (data := arc.member(e)) is not None:
                yield p.name, e.path.decode("latin-1"), data


def cmd_info(args: argparse.Namespace) -> None:
    for f in args.files:
        p = parse(Path(f).read_bytes(), f)
        print(f"{f}: counts {p.counts}")
        for w, path in p.entries:
            print(f"  {w:10} {path.decode('latin-1')}")


def cmd_check(args: argparse.Namespace) -> None:
    n = entries = 0
    for arc, path, data in packs_in_archives():
        p = parse(data, f"{arc}:{path}")
        if p.pack() != data:
            raise SystemExit(f"wpk-check: {arc}:{path} doesn't write back byte for byte")
        n += 1
        entries += len(p.entries)
    if not n:
        raise SystemExit("wpk-check: no sound packs (make import first)")
    print(f"wpk-check: {n} packs, {entries} entries, parse exactly and write back byte for byte")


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
        raise SystemExit(f"wpk: {e}")


if __name__ == "__main__":
    main()
