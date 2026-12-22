#!/usr/bin/env python3
"""The game's parameters, .par (docs/FORMATS.md): parse, dump, check.

  par.py info FILE.par...        the header and each collection's counts
  par.py dump FILE.par [-o FILE] every record as JSON (default dump/par/<name>.json)
  par.py schema FILE.par...      the entries by kind, the class each kind makes and
                                 its words, and whether the file meets the schema
  par.py refs FILE.par...        for each word that names another entry, what the
                                 named entries are (kinds, or data types)
  par.py check                   every .par of the game's files parsed, checked
                                 against the schema, and written back byte for
                                 byte (make par-check)

The layout is the reader's, 0x4ba160: a magic, a word, then two collections,
each a count, a word and that many records. A record of the first
(Class_00730f78, loaded by 0x47af00) is two words and a list of entries
(Class_00738318, 0x550230): a name, a list of words, and fields, each a word
or a string as a kind byte says. A record of the second (Class_00735bb0,
0x531910) has fixed fields. What the fields mean is in the code that reads
the records once loaded, not in the file. Dumps are the game's data: they
stay in dump/.

Once loaded, the game checks the entries against a schema that static
objects register before WinMain runs (SCHEMA below, docs/FORMATS.md): an
entry's value 0 is the kind of object it makes, and each kind has a struct
of so many words, some of which name other entries.
"""
import argparse
import json
import os
import struct
import sys
from dataclasses import asdict, dataclass, field
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game  # noqa: E402
import wd  # noqa: E402

MAGIC = 0x00524150   # "PAR\0", 0x4ba160 compares it
NO_INDEX = 0xFFFFFFFF    # a collection's word: kept unless it's this (0x4ba7d0)


# The schema (docs/FORMATS.md, "What the values are"), from the static
# registrations at 0x4bb180-0x4bccf0. 0x4bd4e0 checks the loaded entries
# against it, at the end of 0x4b9d40, which doesn't look at its answer. Lost
# Souls' (0x4bbc70-0x4bd9e0, checked by 0x4be190, called at the end of
# 0x4baa50) is the same but for the 0x202 struct, four words longer.
#
# KIND_SIZES (0x4bcda0: kind, size): an entry whose value 0 has all of a
# kind's bits makes an object of a class on that kind (the class whose slot 0
# returns it), and has the struct's words: exactly as many for the kind
# itself, at least as many for one built on it (0x4bd6b0). The kinds are the
# classes' slot 0 constants; a class's bits include its base's.
KIND_SIZES: dict[int, int] = {
    0x0: 0x38, 0x1: 0x54, 0x2: 0x4c, 0x101: 0x7c, 0x102: 0x94, 0x201: 0x60,
    0x202: 0xb0 if game.NAME == "e2150" else 0xc0,
    0x401: 0x54, 0x402: 0x5c, 0x801: 0x60, 0x802: 0x64, 0x1002: 0x4c, 0x10004: 0xe4,
    0x10101: 0x148, 0x10201: 0x60, 0x10401: 0x90, 0x20201: 0x60, 0x20401: 0x5c,
    0x40101: 0x84, 0x40401: 0x98, 0x80101: 0x80, 0x80401: 0x84, 0x100401: 0x54,
    0xc00101: 0xc4, 0x1020201: 0x6c, 0x1020401: 0x5c, 0x1040101: 0x8c, 0x1100401: 0x54,
    0x1c00101: 0xd8, 0x2040101: 0x94, 0x2100401: 0x54, 0x2c00101: 0x144,
    0x4040101: 0xac, 0x4c00101: 0xf0, 0x8c00101: 0xec, 0x80000000: 0x38,
}
# KIND_REFS (0x4bd150: kind, the name's offset, the id's): in an entry of
# the kind, the string at the offset names another entry (or is empty), and
# the word after it, -1 in the file, gets that entry's id when loaded
# (0x4bd790; 0x4ba660 looks the name up). Every registration puts the id
# right after the name, so only the names' offsets are kept.
KIND_REFS: dict[int, tuple[int, ...]] = {
    0x0: (0x18, 0x20, 0x28, 0x30),
    0x101: (0x58, 0x60),
    0x102: (0x60, 0x8c),
    0x201: (0x58,),
    0x10004: (0x44, 0x58, 0x6c, 0x80, 0x94, 0xa8, 0xbc, 0xd0),
    0x10101: (0x88, 0x90, 0x98, 0xa0, 0xa8, 0xb4, 0xbc, 0xc4, 0xcc, 0xd8, 0xfc, 0x10c,
              0x114, 0x120, 0x12c, 0x13c),
    0x10401: (0x60, 0x88),
    0x40401: (0x58, 0x64, 0x70, 0x7c),
    0xc00101: (0x9c, 0xa4, 0xac, 0xb4, 0xbc),
    0x1040101: (0x84,),
    0x2c00101: (0xc4, 0xcc, 0x13c),
    0x4c00101: (0xe8,),
    0x8c00101: (0xc8, 0xe4),
}
# The kinds' classes: the class whose slot 0 returns the kind
# (config/classes.tsv). Kind 0 is the map object's, whose slot 0 returns 0.
KIND_CLASSES: dict[int, str] = {
    0x0: "00730aec", 0x1: "007372b8", 0x2: "0072f50c", 0x101: "0072b6fc", 0x102: "0072d8d4",
    0x201: "00733060", 0x202: "00735148", 0x401: "0072eabc", 0x402: "0072e3d8",
    0x801: "00731624", 0x802: "0073118c", 0x1002: "0073832c", 0x10004: "00732c88",
    0x10101: "0072c744", 0x10201: "0072cdc4", 0x10401: "00732114", 0x20101: "00733594",
    0x20201: "00737df8",
    0x20401: "0072f9b0", 0x40101: "007387c8", 0x40401: "00730438", 0x80101: "00736cf8",
    0x80401: "007367d0", 0x100401: "0072efe0", 0xc00101: "00732688", 0x1020201: "0072bcf8",
    0x1020401: "0072fed8", 0x1040101: "00738d7c", 0x1100401: "0073a350",
    0x1c00101: "007377f4", 0x2040101: "0073933c", 0x2100401: "0072c21c",
    0x2c00101: "0072d2e4", 0x4040101: "007398f0", 0x4c00101: "00731b44",
    0x8c00101: "00735bc4", 0x80000000: "00739ec0",
} if game.NAME == "e2150" else {   # Lost Souls', found the same way; two kinds are new
    0x0: "0074c3a0", 0x1: "00753810", 0x2: "0074abc8", 0x101: "00746770", 0x102: "00748c90",
    0x201: "0074ec48", 0x202: "00751368", 0x401: "0074a080", 0x402: "007498a0", 0x801: "0074d000",
    0x802: "0074cae8", 0x1002: "00755580", 0x10004: "0074e868", 0x10101: "00747940",
    0x10201: "00748070", 0x10401: "0074dc00", 0x20101: "0074f1e8", 0x20201: "00754458",
    0x20401: "0074b0e8", 0x40101: "00755a98", 0x40401: "0074bc70", 0x80101: "007531c0",
    0x80401: "00752c18", 0x100401: "0074a620", 0xc00101: "0074e1e0", 0x1020201: "00746df8",
    0x1020401: "0074b690", 0x1040101: "007560d8", 0x1100401: "007578c8", 0x1c00101: "00753dc8",
    0x2040101: "00756728", 0x2100401: "00747398", 0x2c00101: "00748610", 0x4040101: "00756d68",
    0x4c00101: "0074d5a0", 0x8c00101: "00751ef0", 0x80000000: "007573b8", 0x2002: "007549f8",
    0x40c00101: "00754f10",
}
# Groups of these types (a group's second word) hold data, not objects: the
# kinds' checks skip them (0x4bd6b0, 0x4bd790).
DATA_TYPES = (7, 8, 9, 10)
# TYPE_SIZES (0x4bcf90: the struct's name, a group type, size): every entry
# of a group of the type has the struct's words. 0x4bd4e0 checks types 7 and
# 9 only: 8 and 10 hold several structs. The names are the game's (the
# strings each registration passes).
TYPE_SIZES: tuple[tuple[str, int, int], ...] = (
    ("CShieldGeneratorData", 7, 0x14),
    ("CSoundPackData", 8, 0x20),
    ("CTalkPackData", 8, 0x1c),
    ("CPlayerTalkPackData", 8, 0x5c),
    ("CTalkPackDelaysData", 10, 0x1c),
    ("CPlayerTalkPackDelaysData", 10, 0x5c),
    ("CMusicPackData", 10, 0x4c),
    ("CMeshButtonData", 10, 0x14),
    ("CPlayerInterfaceMeshesData", 10, 0x40),
    ("CSpecialMeshData", 10, 0x8),
    ("CExperienceLevelData", 10, 0x18),
    ("CSpecialUpdateLinkData", 9, 0x8),
    ("CSpecialNameData", 10, 0x4),
)
CHECKED_TYPES = (7, 9)
# TYPE_REFS (0x4bd310: the struct's name, a group type, the name's offset,
# the id's): as KIND_REFS, for every entry of a group of the type (0x4bd890).
TYPE_REFS: tuple[tuple[str, int, int], ...] = (
    ("CSpecialUpdateLinkData", 9, 0x0),
)
NO_ID = 0xFFFFFFFF      # an id the loader fills in, in the file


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
    rest: bytes = b""           # after the last item, where the reader stops: a zero byte in two of Lost Souls'

    def pack(self) -> bytes:
        out = bytearray(struct.pack("<II", MAGIC, self.word))
        out += struct.pack("<II", len(self.groups), self.groups_index)
        for g in self.groups:
            g.pack(out)
        out += struct.pack("<II", len(self.items), self.items_index)
        for i in self.items:
            i.pack(out)
        return bytes(out + self.rest)


def parse(data: bytes, what: str = "parameters") -> Params:
    r = Reader(data, what)
    if r.u32() != MAGIC:
        raise FormatError(f"{what}: not a .par")
    p = Params(r.u32(), 0)
    n, p.groups_index = r.u32(), r.u32()
    p.groups = [Group.read(r) for _ in range(n)]
    n, p.items_index = r.u32(), r.u32()
    p.items = [Item.read(r) for _ in range(n)]
    p.rest = data[r.at:]
    if p.rest.strip(b"\0") or len(p.rest) > 1:
        raise FormatError(f"{what}: {len(p.rest)} bytes after the last record")
    return p


def schema_problems(p: Params) -> tuple[list[str], list[str]]:
    """Where the entries don't meet the schema, as 0x4bd4e0 checks it (and
    0x4ba3d0 before it: names unique), and with the id after each name -1,
    as the file holds it; and the names that no entry has, whose ids stay -1
    (0x4bd790)."""
    problems: list[str] = []
    missing: list[str] = []
    names: set[bytes] = set()
    for g in p.groups:
        for e in g.entries:
            if e.name in names:
                problems.append(f"{e.name!r}: a second entry of the name")
            names.add(e.name)

    def ref(e: Entry, at: int, what: str) -> None:
        i = at // 4
        if i + 1 >= len(e.values):
            problems.append(f"{e.name!r}: no word {i + 1} for {what}")
            return
        name, id_ = e.values[i], e.values[i + 1]
        if not isinstance(name, bytes) or id_ != NO_ID:
            problems.append(f"{e.name!r}: words {i}, {i + 1} aren't a name and -1 ({what})")
        elif name and name not in names:
            missing.append(f"{e.name!r}: word {i} names no entry ({what})")

    for g in p.groups:
        if g.b in DATA_TYPES:
            continue
        for e in g.entries:
            if not e.values or not isinstance(e.values[0], int):
                problems.append(f"{e.name!r}: no kind in word 0")
                continue
            kind = e.values[0]
            for k, size in KIND_SIZES.items():
                if kind & k == k:
                    n, want = len(e.values), size // 4
                    if n != want if kind == k else n < want:
                        problems.append(f"{e.name!r}: {n} words, kind {k:#x}'s struct has {want}")
            for k, offsets in KIND_REFS.items():
                if kind & k == k:
                    for at in offsets:
                        ref(e, at, f"kind {k:#x}")
    for name, t, size in TYPE_SIZES:
        if t not in CHECKED_TYPES:
            continue
        for g in p.groups:
            if g.b == t:
                problems += [f"{e.name!r}: {len(e.values)} words, {name} has {size // 4}"
                             for e in g.entries if len(e.values) != size // 4]
    for name, t, at in TYPE_REFS:
        for g in p.groups:
            if g.b == t:
                for e in g.entries:
                    ref(e, at, name)
    return problems, missing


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
    out = Path(args.output) if args.output else game.THIS.dump / "par" / (f.stem + ".json")
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(as_json(parse(f.read_bytes(), str(f))), indent=1))
    print(out)


def cmd_schema(args: argparse.Namespace) -> None:
    for f in args.files:
        p = parse(Path(f).read_bytes(), f)
        by_kind: dict[int, int] = {}
        for g in p.groups:
            if g.b not in DATA_TYPES:
                for e in g.entries:
                    if e.values and isinstance(e.values[0], int):
                        by_kind[e.values[0]] = by_kind.get(e.values[0], 0) + 1
        print(f"{f}:")
        for kind, n in sorted(by_kind.items()):
            size = KIND_SIZES.get(kind)
            words = f"{size // 4} words" if size is not None else "no struct of its own"
            cls = KIND_CLASSES.get(kind, "?")
            print(f"  kind {kind:#010x}: {n:4} entries, class {cls}, {words}")
        problems, missing = schema_problems(p)
        for problem in problems + missing:
            print(f"  {problem}")
        print(f"  {'meets the schema' if not problems else f'{len(problems)} problems'}")


def named_targets(p: Params) -> dict[tuple[str, int], dict[str, int]]:
    """For each word that names another entry ((kind or struct, word) as
    KIND_REFS and TYPE_REFS give it), what the named entries are: their
    kind, or the data type of their group, and how many name each."""
    where: dict[bytes, tuple[Group, Entry]] = {}
    for g in p.groups:
        for e in g.entries:
            where[e.name] = (g, e)

    def what(name: bytes) -> str:
        g, e = where[name]
        if g.b in DATA_TYPES:
            return f"type {g.b}"
        kind = e.values[0]
        return f"kind {kind:#x}" if isinstance(kind, int) else "?"

    out: dict[tuple[str, int], dict[str, int]] = {}

    def count(key: tuple[str, int], name: int | bytes) -> None:
        if isinstance(name, bytes) and name in where:
            c = out.setdefault(key, {})
            c[what(name)] = c.get(what(name), 0) + 1

    for g in p.groups:
        for e in g.entries:
            kind = e.values[0] if e.values else None
            if g.b in DATA_TYPES or not isinstance(kind, int):
                continue
            for k, offsets in KIND_REFS.items():
                if kind & k == k:
                    for at in offsets:
                        count((f"kind {k:#x}", at // 4), e.values[at // 4])
    for name, t, at in TYPE_REFS:
        for g in p.groups:
            if g.b == t:
                for e in g.entries:
                    count((name, at // 4), e.values[at // 4])
    return out


def cmd_refs(args: argparse.Namespace) -> None:
    for f in args.files:
        print(f"{f}:")
        for (owner, word), targets in named_targets(parse(Path(f).read_bytes(), f)).items():
            named = ", ".join(f"{t} ({n})" for t, n in sorted(targets.items(), key=lambda x: -x[1]))
            print(f"  {owner}, word {word}: {named}")


def cmd_check(args: argparse.Namespace) -> None:
    n = records = unnamed = 0
    for arc, path, data in wd.files(".par"):
        p = parse(data, f"{arc}:{path}")
        if p.pack() != data:
            raise SystemExit(f"par-check: {arc}:{path} doesn't write back byte for byte")
        problems, missing = schema_problems(p)
        unnamed += len(missing)
        if problems:
            raise SystemExit(f"par-check: {arc}:{path} doesn't meet the schema: {problems[0]}"
                             f" ({len(problems)} in all)")
        n += 1
        records += len(p.groups) + len(p.items)
    if not n:
        raise SystemExit("par-check: no parameters (make import first)")
    print(f"par-check: {n} files, {records} records, parse exactly, meet the schema and write"
          f" back byte for byte" + (f"; {unnamed} names in them that no entry has" if unnamed else ""))


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("info")
    s.add_argument("files", nargs="+")
    s = sub.add_parser("dump")
    s.add_argument("file")
    s.add_argument("-o", "--output")
    s = sub.add_parser("schema")
    s.add_argument("files", nargs="+")
    s = sub.add_parser("refs")
    s.add_argument("files", nargs="+")
    sub.add_parser("check")
    args = ap.parse_args()
    try:
        {"info": cmd_info, "dump": cmd_dump, "schema": cmd_schema, "refs": cmd_refs,
         "check": cmd_check}[args.cmd](args)
    except (FormatError, wd.FormatError) as e:
        raise SystemExit(f"par: {e}")


if __name__ == "__main__":
    main()
