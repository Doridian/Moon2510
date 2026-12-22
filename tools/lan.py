#!/usr/bin/env python3
"""The game's language table, .lan (docs/FORMATS.md): parse, dump, check.

  lan.py info FILE.lan...         the header and the number of pairs
  lan.py dump FILE.lan [-o FILE]  the pairs as JSON (default dump/lan/<name>.json)
  lan.py check                    every .lan of the game's files parsed and written
                                  back byte for byte (make lan-check)

The layout is the reader's, 0x6ee0e0: a magic, a version (1), a count, then
that many pairs of strings, each read by 0x6ff0e0 (a length, then the
bytes). The first of a pair is a key, the second its text; 0x6ee0e0 puts
them in the game's table of strings by key. Lost Souls' reader (0x705b30)
takes version 2 too, whose texts are UTF-16 (0x716a40: a length in
characters, then two bytes for each); any other version it reads as 1 and
converts. The text is the game's: dumps stay in dump/.
"""
from __future__ import annotations

import argparse
import json
import os
import struct
import sys
from dataclasses import dataclass, field
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game  # noqa: E402
import wd  # noqa: E402

MAGIC = 0x004E414C   # "LAN\0", 0x6ee0e0 compares it
VERSION = 1
WIDE = 2             # Lost Souls': the texts in UTF-16
VERSIONS = {"e2150": (VERSION,), "lostsouls": (VERSION, WIDE)}[game.NAME]


class FormatError(Exception):
    pass


@dataclass
class Table:
    version: int = VERSION
    pairs: list[tuple[bytes, bytes]] = field(default_factory=list)  # key, text as the file has it

    @property
    def unit(self) -> int:
        """The bytes a text's length counts."""
        return 2 if self.version == WIDE else 1

    def text(self, raw: bytes) -> str:
        return raw.decode("utf-16-le" if self.version == WIDE else "latin-1")

    def pack(self) -> bytes:
        out = bytearray(struct.pack("<III", MAGIC, self.version, len(self.pairs)))
        for key, text in self.pairs:
            out += struct.pack("<I", len(key)) + key + struct.pack("<I", len(text) // self.unit) + text
        return bytes(out)


def parse(data: bytes, what: str = "language") -> Table:
    def u32(at: int) -> int:
        if at + 4 > len(data):
            raise FormatError(f"{what}: ends at {at:#x}")
        return struct.unpack_from("<I", data, at)[0]

    if u32(0) != MAGIC:
        raise FormatError(f"{what}: not a .lan")
    if u32(4) not in VERSIONS:
        raise FormatError(f"{what}: version {u32(4)}, not one of {VERSIONS}")
    t = Table(u32(4))
    at = 12
    for _ in range(u32(8)):
        pair: list[bytes] = []
        for unit in (1, t.unit):
            n = u32(at) * unit
            if at + 4 + n > len(data):
                raise FormatError(f"{what}: a string at {at:#x} runs past the end")
            pair.append(data[at + 4:at + 4 + n])
            at += 4 + n
        t.pairs.append((pair[0], pair[1]))
    if at != len(data):
        raise FormatError(f"{what}: {len(data) - at} bytes after the last pair")
    return t


def cmd_info(args: argparse.Namespace) -> None:
    for f in args.files:
        t = parse(Path(f).read_bytes(), f)
        keys = {k for k, _ in t.pairs}
        print(f"{f}: version {t.version}, {len(t.pairs)} pairs, {len(keys)} keys")


def cmd_dump(args: argparse.Namespace) -> None:
    f = Path(args.file)
    out = Path(args.output) if args.output else game.THIS.dump / "lan" / (f.stem + ".json")
    out.parent.mkdir(parents=True, exist_ok=True)
    t = parse(f.read_bytes(), str(f))
    out.write_text(json.dumps([[k.decode("latin-1"), t.text(x)] for k, x in t.pairs],
                              indent=0, ensure_ascii=False))
    print(out)


def cmd_check(args: argparse.Namespace) -> None:
    n = pairs = 0
    for arc, path, data in wd.files(".lan"):
        t = parse(data, f"{arc}:{path}")
        if t.pack() != data:
            raise SystemExit(f"lan-check: {arc}:{path} doesn't write back byte for byte")
        n += 1
        pairs += len(t.pairs)
    if not n:
        raise SystemExit("lan-check: no language tables (make import first)")
    print(f"lan-check: {n} files, {pairs} pairs, parse exactly and write back byte for byte")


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
        raise SystemExit(f"lan: {e}")


if __name__ == "__main__":
    main()
