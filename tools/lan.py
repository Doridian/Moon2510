#!/usr/bin/env python3
"""The game's language table, .lan (docs/FORMATS.md): parse, dump, check.

  lan.py info FILE.lan...         the header and the number of pairs
  lan.py dump FILE.lan [-o FILE]  the pairs as JSON (default dump/lan/<name>.json)
  lan.py check                    every .lan in orig/'s archives parsed and written
                                  back byte for byte (make lan-check)

The layout is the reader's, 0x6ee0e0: a magic, a version (1), a count, then
that many pairs of strings, each read by 0x6ff0e0 (a length, then the
bytes). The first of a pair is a key, the second its text; 0x6ee0e0 puts
them in the game's table of strings by key. The text is the game's: dumps
stay in dump/.
"""
import argparse
import json
import os
import struct
import sys
from pathlib import Path
from typing import Iterator

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import wd  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
MAGIC = 0x004E414C   # "LAN\0", 0x6ee0e0 compares it
VERSION = 1


class FormatError(Exception):
    pass


def parse(data: bytes, what: str = "language") -> list[tuple[bytes, bytes]]:
    def u32(at: int) -> int:
        if at + 4 > len(data):
            raise FormatError(f"{what}: ends at {at:#x}")
        return struct.unpack_from("<I", data, at)[0]

    if u32(0) != MAGIC:
        raise FormatError(f"{what}: not a .lan")
    if u32(4) != VERSION:
        raise FormatError(f"{what}: version {u32(4)}, 0x6ee0e0 reads only {VERSION}")
    at, pairs = 12, []
    for _ in range(u32(8)):
        pair: list[bytes] = []
        for _ in range(2):
            n = u32(at)
            if at + 4 + n > len(data):
                raise FormatError(f"{what}: a string at {at:#x} runs past the end")
            pair.append(data[at + 4:at + 4 + n])
            at += 4 + n
        pairs.append((pair[0], pair[1]))
    if at != len(data):
        raise FormatError(f"{what}: {len(data) - at} bytes after the last pair")
    return pairs


def pack(pairs: list[tuple[bytes, bytes]]) -> bytes:
    out = bytearray(struct.pack("<III", MAGIC, VERSION, len(pairs)))
    for key, text in pairs:
        out += struct.pack("<I", len(key)) + key + struct.pack("<I", len(text)) + text
    return bytes(out)


def languages_in_archives() -> Iterator[tuple[str, str, bytes]]:
    for p in sorted((ROOT / "orig" / "WDFiles").glob("*.wd")):
        arc = wd.parse(p.read_bytes(), str(p))
        for e in arc.entries:
            if e.path.lower().endswith(b".lan") and (data := arc.member(e)) is not None:
                yield p.name, e.path.decode("latin-1"), data


def cmd_info(args: argparse.Namespace) -> None:
    for f in args.files:
        pairs = parse(Path(f).read_bytes(), f)
        keys = {k for k, _ in pairs}
        print(f"{f}: {len(pairs)} pairs, {len(keys)} keys")


def cmd_dump(args: argparse.Namespace) -> None:
    f = Path(args.file)
    out = Path(args.output) if args.output else ROOT / "dump" / "lan" / (f.stem + ".json")
    out.parent.mkdir(parents=True, exist_ok=True)
    pairs = parse(f.read_bytes(), str(f))
    out.write_text(json.dumps([[k.decode("latin-1"), t.decode("latin-1")] for k, t in pairs],
                              indent=0, ensure_ascii=False))
    print(out)


def cmd_check(args: argparse.Namespace) -> None:
    n = pairs = 0
    for arc, path, data in languages_in_archives():
        p = parse(data, f"{arc}:{path}")
        if pack(p) != data:
            raise SystemExit(f"lan-check: {arc}:{path} doesn't write back byte for byte")
        n += 1
        pairs += len(p)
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
