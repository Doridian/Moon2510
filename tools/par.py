#!/usr/bin/env python3
"""The game's parameters, .par (docs/FORMATS.md): parse, dump, check.

  par.py info FILE.par...        the header and each collection's counts
  par.py dump FILE.par [-o FILE] every record as JSON (default dump/par/<name>.json)
  par.py check                   every .par in orig/'s archives parsed and written
                                 back byte for byte (make par-check)

The layout is the reader's, 0x4ba160: a magic, a word, then two collections,
each a count, a word and that many records. A record of the first
(Class_00730f78, loaded by 0x47af00) is two words and a list of entries
(Class_00738318, 0x550230): a name, a list of words, and fields, each a word
or a string as a kind byte says. A record of the second (Class_00735bb0,
0x531910) has fixed fields. What the fields mean is in the code that reads
the records once loaded, not in the file. Dumps are the game's data: they
stay in dump/.
"""
import argparse
import json
import os
import struct
import sys
from dataclasses import asdict, dataclass, field
from pathlib import Path
from typing import Iterator

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import wd  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
MAGIC = 0x00524150   # "PAR\0", 0x4ba160 compares it
NO_INDEX = 0xFFFFFFFF    # a collection's word: kept unless it's this (0x4ba7d0)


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

    def u32(self) -> int:
        return int.from_bytes(self.take(4), "little")

    def string(self) -> bytes:
        """A length, then that many bytes, no terminator (an empty one is a
        zero length: 0x550230 allocates nothing for it)."""
        return self.take(self.u32())

    def words(self) -> list[int]:
        return [self.u32() for _ in range(self.u32())]


def put_string(out: bytearray, s: bytes) -> None:
    out += struct.pack("<I", len(s)) + s


def put_words(out: bytearray, ws: list[int]) -> None:
    out += struct.pack(f"<I{len(ws)}I", len(ws), *ws)


@dataclass
class Entry:
    """Class_00738318 (0x550230): a name, words, then fields: each a word
    (kind 0) or a string (any other kind)."""
    name: bytes
    words: list[int]
    kinds: list[int]
    values: list[int | bytes]

    @classmethod
    def read(cls, r: Reader) -> "Entry":
        name = r.string()
        words = r.words()
        n = r.u32()
        kinds = [r.u8() for _ in range(n)]
        values: list[int | bytes] = [r.string() if k else r.u32() for k in kinds]
        return cls(name, words, kinds, values)

    def pack(self, out: bytearray) -> None:
        put_string(out, self.name)
        put_words(out, self.words)
        out += struct.pack("<I", len(self.kinds)) + bytes(self.kinds)
        for k, v in zip(self.kinds, self.values):
            if k:
                assert isinstance(v, bytes)
                put_string(out, v)
            else:
                assert isinstance(v, int)
                out += struct.pack("<I", v)


@dataclass
class Group:
    """Class_00730f78 (0x47af00): two words (+4, +8), then its entries."""
    a: int
    b: int
    entries: list[Entry]

    @classmethod
    def read(cls, r: Reader) -> "Group":
        a, b = r.u32(), r.u32()
        return cls(a, b, [Entry.read(r) for _ in range(r.u32())])

    def pack(self, out: bytearray) -> None:
        out += struct.pack("<III", self.a, self.b, len(self.entries))
        for e in self.entries:
            e.pack(out)


@dataclass
class Item:
    """Class_00735bb0 (0x531910): six words (+4..+0x18), two strings (+0x1c,
    +0x20), a word (+0x24), a string (+0x28), a word (+0x2c), and words
    (+0x30 the count, +0x34 the array)."""
    head: list[int]
    text1: bytes
    text2: bytes
    c: int
    text3: bytes
    d: int
    words: list[int]

    @classmethod
    def read(cls, r: Reader) -> "Item":
        head = [r.u32() for _ in range(6)]
        text1, text2 = r.string(), r.string()
        c = r.u32()
        text3 = r.string()
        d = r.u32()
        return cls(head, text1, text2, c, text3, d, r.words())

    def pack(self, out: bytearray) -> None:
        out += struct.pack("<6I", *self.head)
        put_string(out, self.text1)
        put_string(out, self.text2)
        out += struct.pack("<I", self.c)
        put_string(out, self.text3)
        out += struct.pack("<I", self.d)
        put_words(out, self.words)


@dataclass
class Params:
    word: int                   # read after the magic, then not used by 0x4ba160
    groups_index: int           # each collection's word (NO_INDEX: none)
    groups: list[Group] = field(default_factory=list)
    items_index: int = NO_INDEX
    items: list[Item] = field(default_factory=list)

    def pack(self) -> bytes:
        out = bytearray(struct.pack("<II", MAGIC, self.word))
        out += struct.pack("<II", len(self.groups), self.groups_index)
        for g in self.groups:
            g.pack(out)
        out += struct.pack("<II", len(self.items), self.items_index)
        for i in self.items:
            i.pack(out)
        return bytes(out)


def parse(data: bytes, what: str = "parameters") -> Params:
    r = Reader(data, what)
    if r.u32() != MAGIC:
        raise FormatError(f"{what}: not a .par")
    p = Params(r.u32(), 0)
    n, p.groups_index = r.u32(), r.u32()
    p.groups = [Group.read(r) for _ in range(n)]
    n, p.items_index = r.u32(), r.u32()
    p.items = [Item.read(r) for _ in range(n)]
    if r.at != len(data):
        raise FormatError(f"{what}: {len(data) - r.at} bytes after the last record")
    return p


def params_in_archives() -> Iterator[tuple[str, str, bytes]]:
    for p in sorted((ROOT / "orig" / "WDFiles").glob("*.wd")):
        arc = wd.parse(p.read_bytes(), str(p))
        for e in arc.entries:
            if e.path.lower().endswith(b".par") and (data := arc.member(e)) is not None:
                yield p.name, e.path.decode("latin-1"), data


def as_json(p: Params) -> dict[str, object]:
    def plain(v: object) -> object:
        if isinstance(v, bytes):
            return v.decode("latin-1")
        if isinstance(v, list):
            return [plain(x) for x in v]
        if isinstance(v, dict):
            return {k: plain(x) for k, x in v.items()}
        return v
    d = plain(asdict(p))
    assert isinstance(d, dict)
    return d


def cmd_info(args: argparse.Namespace) -> None:
    for f in args.files:
        p = parse(Path(f).read_bytes(), f)
        entries = sum(len(g.entries) for g in p.groups)
        kinds: dict[tuple[int, int], int] = {}
        for g in p.groups:
            kinds[(g.a, g.b)] = kinds.get((g.a, g.b), 0) + 1
        print(f"{f}: word {p.word:#x}; {len(p.groups)} groups ({entries} entries), {len(p.items)} items")
        for (a, b), n in sorted(kinds.items()):
            print(f"  groups {a}, {b}: {n}")


def cmd_dump(args: argparse.Namespace) -> None:
    f = Path(args.file)
    out = Path(args.output) if args.output else ROOT / "dump" / "par" / (f.stem + ".json")
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(as_json(parse(f.read_bytes(), str(f))), indent=1))
    print(out)


def cmd_check(args: argparse.Namespace) -> None:
    n = records = 0
    for arc, path, data in params_in_archives():
        p = parse(data, f"{arc}:{path}")
        if p.pack() != data:
            raise SystemExit(f"par-check: {arc}:{path} doesn't write back byte for byte")
        n += 1
        records += len(p.groups) + len(p.items)
    if not n:
        raise SystemExit("par-check: no parameters (make import first)")
    print(f"par-check: {n} files, {records} records, parse exactly and write back byte for byte")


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
        raise SystemExit(f"par: {e}")


if __name__ == "__main__":
    main()
