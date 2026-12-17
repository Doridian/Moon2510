#!/usr/bin/env python3
"""The game's .wd archives (docs/FORMATS.md): list, extract, rebuild.

  wd.py list ARCHIVE...                   the header and the directory
  wd.py extract ARCHIVE... [-o DIR]       members to DIR/<archive>/, with DIR/<archive>.json
                                          (default DIR: dump/wd, which git ignores)
  wd.py build DIR/<archive>.json -o OUT   an archive again, from an extracted tree
  wd.py check [ARCHIVE...]                rebuild each in memory and compare, byte for byte
                                          (default: every orig/WDFiles/*.wd; make wd-check)

Archives are read with Python's zlib. They are written with zlib 1.1.3 at
level 6, the game's own copy and settings, built here with the system's C
compiler ($CC, else cc) from the pinned source tools/zlib_check.py fetches
into build/zlib/. That is what makes a rebuild byte for byte: newer zlibs
deflate the same data differently.

Everything extracted is the game's: it stays in dump/ (or another ignored
directory), never in the repository.
"""
from __future__ import annotations

import argparse
import ctypes
import hashlib
import json
import os
import struct
import subprocess
import sys
import zlib
from collections.abc import Callable
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, overload

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import zlib_check  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent

# The header starts with these three bytes, then its flags byte (read at 0x6f8570).
TAG = b"\xff\xa1\xd0"
# The header's 0x10 value an archive must carry ("WD", 0, 2), compared at 0x6f8570.
MAGIC = 0x02004457
# Flags, of the header and of each directory entry. 0x02 and 0x04 occur in
# entries but neither the reader (0x6f8570) nor the opener (0x6f59d0) reads them.
COMPRESSED = 0x01  # zlib: the opener adds 0x6000 (inflate) to the stream's mode
NAME = 0x08        # a u8-length string
VALUE = 0x10       # a u32
ID = 0x20          # 16 bytes
ARCHIVE = 0x40     # entries only: a u8-length archive name; the data is in that archive
LEVEL = 6          # the stream mode's level (0x6000 >> 12), deflate's


class FormatError(Exception):
    pass


class Reader:
    def __init__(self, data: bytes, what: str) -> None:
        self.data, self.pos, self.what = data, 0, what

    def take(self, n: int) -> bytes:
        if self.pos + n > len(self.data):
            raise FormatError(f"{self.what}: ends inside a field at {self.pos}")
        b = self.data[self.pos:self.pos + n]
        self.pos += n
        return b

    def u8(self) -> int:
        return self.take(1)[0]

    def u16(self) -> int:
        return struct.unpack("<H", self.take(2))[0]

    def u32(self) -> int:
        return struct.unpack("<I", self.take(4))[0]

    def u64(self) -> int:
        return struct.unpack("<Q", self.take(8))[0]

    def string(self) -> bytes:
        return self.take(self.u8())

    def done(self) -> None:
        if self.pos != len(self.data):
            raise FormatError(f"{self.what}: {len(self.data) - self.pos} bytes left over")


@dataclass
class Header:
    flags: int
    name: bytes | None = None
    value: int | None = None
    id: bytes | None = None

    def pack(self) -> bytes:
        out = bytearray(TAG + bytes([self.flags]))
        _pack_optional(out, self.flags, self.name, self.value, self.id)
        return bytes(out)


@dataclass
class Entry:
    path: bytes
    flags: int
    offset: int = 0
    csize: int = 0
    size: int = 0
    name: bytes | None = None
    value: int | None = None
    id: bytes | None = None
    archive: bytes | None = None

    def pack(self) -> bytes:
        out = bytearray([len(self.path)]) + self.path + bytes([self.flags])
        out += struct.pack("<III", self.offset, self.csize, self.size)
        _pack_optional(out, self.flags, self.name, self.value, self.id)
        if self.flags & ARCHIVE:
            archive = _given(self.archive, "an archive name")
            out += bytes([len(archive)]) + archive
        return bytes(out)


@dataclass
class Archive:
    header: Header
    stamp: int
    entries: list[Entry] = field(default_factory=list)
    data: bytes = b""

    def member(self, e: Entry) -> bytes | None:
        """An entry's contents (None for one whose data is in another archive)."""
        if e.flags & ARCHIVE:
            return None
        raw = self.data[e.offset:e.offset + e.csize]
        if len(raw) != e.csize:
            raise FormatError(f"{e.path!r}: runs past the end of the file")
        out = _inflate(raw, repr(e.path)) if e.flags & COMPRESSED else raw
        if len(out) != e.size:
            raise FormatError(f"{e.path!r}: {len(out)} bytes, the directory says {e.size}")
        return out


def _given[T](v: T | None, what: str) -> T:
    """A field its flags say is there."""
    if v is None:
        raise FormatError(f"flagged with {what} but has none")
    return v


def _pack_optional(out: bytearray, flags: int, name: bytes | None, value: int | None, id_: bytes | None) -> None:
    if flags & NAME:
        name = _given(name, "a name")
        out += bytes([len(name)]) + name
    if flags & VALUE:
        out += struct.pack("<I", value)
    if flags & ID:
        out += _given(id_, "an id")


def _read_optional(r: Reader, flags: int) -> tuple[bytes | None, int | None, bytes | None]:
    name = r.string() if flags & NAME else None
    value = r.u32() if flags & VALUE else None
    id_ = r.take(16) if flags & ID else None
    return name, value, id_


def _inflate(raw: bytes, what: str) -> bytes:
    """One whole zlib stream, which must fill raw exactly."""
    d = zlib.decompressobj()
    try:
        out = d.decompress(raw)
    except zlib.error as e:
        raise FormatError(f"{what}: {e}") from None
    if not d.eof or d.unused_data:
        raise FormatError(f"{what}: not one whole zlib stream")
    return out


def parse(data: bytes, what: str = "archive") -> Archive:
    # the reader opens the file inflating first, and again raw when the tag isn't there
    d = zlib.decompressobj()
    try:
        head = d.decompress(data[:4096])
        compressed = d.eof and head.startswith(TAG)
    except zlib.error:
        compressed = False
    if compressed:
        body_start = len(data[:4096]) - len(d.unused_data)
    else:
        head = data
    if not head.startswith(TAG):
        raise FormatError(f"{what}: no header tag")
    r = Reader(head, f"{what}: header")
    r.take(3)
    flags = r.u8()
    header = Header(flags, *_read_optional(r, flags))
    if compressed:
        r.done()
    else:
        body_start = r.pos
    if bool(flags & COMPRESSED) != compressed:
        raise FormatError(f"{what}: the header's compressed flag doesn't match the file")
    if header.value != MAGIC:
        raise FormatError(f"{what}: not an archive (value {header.value})")

    # the directory: the trailing u32 is its distance from the end, itself included
    back = struct.unpack("<I", data[-4:])[0]
    start = len(data) - back
    if not body_start <= start <= len(data) - 4:
        raise FormatError(f"{what}: the directory's position is out of range")
    raw = data[start:-4]
    r = Reader(_inflate(raw, f"{what}: directory") if compressed else raw, f"{what}: directory")
    arc = Archive(header, r.u64(), data=data)
    for _ in range(r.u16()):
        path = r.string()
        eflags = r.u8()
        offset, csize, size = r.u32(), r.u32(), r.u32()
        e = Entry(path, eflags, offset, csize, size, *_read_optional(r, eflags))
        if eflags & ARCHIVE:
            e.archive = r.string()
        arc.entries.append(e)
    r.done()
    return arc


class Deflate113:
    """zlib 1.1.3's compress2, built once into build/zlib/."""

    def __init__(self) -> None:
        work = ROOT / "build" / "zlib"
        lib = work / "libz113.so"
        if not lib.exists():
            src = zlib_check.fetch(work, "wd")
            files = ["adler32", "compress", "crc32", "deflate", "trees", "zutil"]
            cc = os.environ.get("CC", "cc")
            cmd = [cc, "-O2", "-fPIC", "-shared", "-w", "-o", str(lib)] + [str(src / f"{f}.c") for f in files]
            if subprocess.run(cmd).returncode:
                raise SystemExit("wd: couldn't build zlib 1.1.3 (needs a C compiler: $CC or cc)")
        self.z = ctypes.CDLL(str(lib))
        self.z.compress2.argtypes = [ctypes.c_char_p, ctypes.POINTER(ctypes.c_ulong),
                                     ctypes.c_char_p, ctypes.c_ulong, ctypes.c_int]

    def __call__(self, data: bytes) -> bytes:
        n = ctypes.c_ulong(len(data) + len(data) // 100 + 64)
        out = ctypes.create_string_buffer(n.value)
        if self.z.compress2(out, ctypes.byref(n), data, len(data), LEVEL):
            raise SystemExit("wd: deflate failed")
        return out.raw[:n.value]


def build(header: Header, stamp: int, entries: list[Entry], contents: list[bytes | None],
          deflate: Callable[[bytes], bytes]) -> bytes:
    """An archive's bytes. entries: Entry list (offsets and sizes are filled in);
    contents: each entry's data (None where it is in another archive)."""
    out = bytearray()
    head = header.pack()
    out += deflate(head) if header.flags & COMPRESSED else head
    for e, data in zip(entries, contents):
        if e.flags & ARCHIVE:
            continue
        if data is None:
            raise FormatError(f"{e.path!r}: no data, and not in another archive")
        stored = deflate(data) if e.flags & COMPRESSED else data
        e.offset, e.csize, e.size = len(out), len(stored), len(data)
        out += stored
    d = struct.pack("<QH", stamp, len(entries)) + b"".join(e.pack() for e in entries)
    d = deflate(d) if header.flags & COMPRESSED else d
    out += d + struct.pack("<I", len(d) + 4)
    return bytes(out)


# names in the archives are Windows paths in the game's 8-bit codepage; latin-1 keeps every byte
@overload
def _s(b: bytes) -> str: ...
@overload
def _s(b: bytes | None) -> str | None: ...
def _s(b: bytes | None) -> str | None:
    return None if b is None else b.decode("latin-1")


@overload
def _b(s: str) -> bytes: ...
@overload
def _b(s: str | None) -> bytes | None: ...
def _b(s: str | None) -> bytes | None:
    return None if s is None else s.encode("latin-1")


def _guid(b: bytes) -> str:
    """16 bytes as a GUID's text, the way most of these read (docs/FORMATS.md)."""
    a, b2, c = struct.unpack_from("<IHH", b)
    return f"{a:08x}-{b2:04x}-{c:04x}-{b[8:10].hex()}-{b[10:].hex()}"


def _local(path: bytes) -> Path:
    """A member's path under the extraction directory, refusing anything that escapes it."""
    parts = _s(path).replace("\\", "/").split("/")
    if not parts or any(p in ("", ".", "..") or ":" in p for p in parts):
        raise FormatError(f"unsafe member path {path!r}")
    return Path(*parts)


def cmd_list(args: argparse.Namespace) -> None:
    for p in args.archives:
        arc = parse(Path(p).read_bytes(), p)
        h = arc.header
        print(f"{p}: header flags {h.flags:#04x}" + (f" name {_s(h.name)!r}" if h.name is not None else "")
              + (f" id {_guid(h.id)}" if h.id else "") + f", stamp {arc.stamp:#018x}, {len(arc.entries)} entries")
        for e in arc.entries:
            extra: list[str] = []
            if e.name is not None:
                extra.append(f"name={_s(e.name)!r}")
            if e.value is not None:
                extra.append(f"value={e.value:#x}")
            if e.id is not None:
                extra.append(f"id={_guid(e.id)}")
            if e.archive is not None:
                extra.append(f"in={_s(e.archive)}")
            print(f"  {e.flags:#04x} {e.offset:10} {e.csize:10} {e.size:10}  {_s(e.path)}  {' '.join(extra)}".rstrip())


def cmd_extract(args: argparse.Namespace) -> None:
    out = Path(args.output)
    for p in args.archives:
        arc = parse(Path(p).read_bytes(), p)
        stem = Path(p).name
        base = out / stem
        written: dict[str, str] = {}  # member path -> its data's sha1: a path can occur twice (Update001.wd)
        manifest: dict[str, Any] = {"archive": stem, "stamp": arc.stamp,
                    "header": {"flags": arc.header.flags, "name": _s(arc.header.name),
                               "value": arc.header.value, "id": arc.header.id.hex() if arc.header.id else None},
                    "entries": []}
        for e in arc.entries:
            m: dict[str, str | int | None] = {"path": _s(e.path), "flags": e.flags, "name": _s(e.name), "value": e.value,
                 "id": e.id.hex() if e.id else None, "archive": _s(e.archive)}
            data = arc.member(e)
            if data is not None:
                rel = _local(e.path)
                digest = hashlib.sha1(data).hexdigest()
                if written.get(str(rel), digest) != digest:
                    # the same path again with other data: kept beside the tree, named in the manifest
                    rel = Path(".dup", str(len(manifest["entries"])), rel)
                    m["file"] = rel.as_posix()
                if str(rel) not in written:
                    (base / rel).parent.mkdir(parents=True, exist_ok=True)
                    (base / rel).write_bytes(data)
                    written[str(rel)] = digest
            manifest["entries"].append({k: v for k, v in m.items() if v is not None})
        out.mkdir(parents=True, exist_ok=True)
        (out / f"{stem}.json").write_text(json.dumps(manifest, indent=1) + "\n")
        print(f"wd: {p}: {len(arc.entries)} entries to {base}/")


def cmd_build(args: argparse.Namespace) -> None:
    mpath = Path(args.manifest)
    m = json.loads(mpath.read_text())
    base = mpath.parent / m["archive"]
    h = m["header"]
    header = Header(h["flags"], _b(h.get("name")), h.get("value"), bytes.fromhex(h["id"]) if h.get("id") else None)
    entries: list[Entry] = []
    contents: list[bytes | None] = []
    for x in m["entries"]:
        e = Entry(_b(x["path"]), x["flags"], name=_b(x.get("name")), value=x.get("value"),
                  id=bytes.fromhex(x["id"]) if x.get("id") else None, archive=_b(x.get("archive")))
        entries.append(e)
        rel = Path(x["file"]) if "file" in x else _local(e.path)
        contents.append(None if e.flags & ARCHIVE else (base / rel).read_bytes())
    data = build(header, m["stamp"], entries, contents, Deflate113())
    Path(args.output).write_bytes(data)
    print(f"wd: {args.output}: {len(entries)} entries, {len(data)} bytes")


def cmd_check(args: argparse.Namespace) -> None:
    paths = args.archives or sorted(str(p) for p in (ROOT / "orig" / "WDFiles").glob("*.wd"))
    if not paths:
        raise SystemExit("wd: no archives (make import first)")
    deflate = Deflate113()
    bad = 0
    for p in paths:
        data = Path(p).read_bytes()
        arc = parse(data, p)
        contents = [arc.member(e) for e in arc.entries]
        again = build(arc.header, arc.stamp, [Entry(**{**e.__dict__}) for e in arc.entries], contents, deflate)
        same = again == data
        bad += not same
        print(f"{'ok  ' if same else 'DIFF'} {Path(p).name:20} {len(arc.entries):5} entries  "
              f"sha1 {hashlib.sha1(data).hexdigest()[:12]}{'' if same else ' rebuilt ' + hashlib.sha1(again).hexdigest()[:12]}")
    if bad:
        raise SystemExit(f"wd-check: {bad} of {len(paths)} archives don't rebuild byte for byte")
    print(f"wd-check: all {len(paths)} archives rebuild byte for byte")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("list")
    s.add_argument("archives", nargs="+")
    s = sub.add_parser("extract")
    s.add_argument("archives", nargs="+")
    s.add_argument("-o", "--output", default=str(ROOT / "dump" / "wd"))
    s = sub.add_parser("build")
    s.add_argument("manifest")
    s.add_argument("-o", "--output", required=True)
    s = sub.add_parser("check")
    s.add_argument("archives", nargs="*")
    args = ap.parse_args()
    try:
        {"list": cmd_list, "extract": cmd_extract, "build": cmd_build, "check": cmd_check}[args.cmd](args)
    except FormatError as e:
        raise SystemExit(f"wd: {e}")


if __name__ == "__main__":
    main()
