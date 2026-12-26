#!/usr/bin/env python3
"""The game's .wd archives (docs/FORMATS.md): list, extract, rebuild.

  wd.py list ARCHIVE...                   the header and the directory
  wd.py extract ARCHIVE... [-o DIR]       members to DIR/<archive>/, with DIR/<archive>.json
                                          (default DIR: dump/lostsouls/wd, which git ignores)
  wd.py build DIR/<archive>.json -o OUT   an archive again, from an extracted tree
  wd.py check [ARCHIVE...]                rebuild each in memory and compare, byte for byte
                                          (default: every orig-lostsouls/WDFiles/*.wd; make wd-check)
  wd.py resolve NAME... [--root DIR]      which archive (or loose file) the game opens NAME from,
                                          by its rule for names held more than once
  wd.py overrides [--root DIR]            every name held more than once, and which copy wins
                                          (DIR: the directory the game searches, default orig-lostsouls/)

Archives are read with Python's zlib. They are written with zlib 1.1.3 at
level 6, the game's own copy and settings, built here with the system's C
compiler ($CC, else cc) from the pinned source, fetched into build/zlib/. That is what makes a rebuild byte for byte: newer zlibs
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
import tarfile
import urllib.request
import zlib
from collections.abc import Callable, Iterator
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, overload

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
ZLIB = "https://zlib.net/fossils/zlib-1.1.3.tar.gz"
ZLIB_SHA256 = "cae5847bc0e1cf113d3f70d037400da3e47c2e2b7b1c96b0b08447a5fbb906f4"

# The header starts with these three bytes, then its flags byte (read at 0x70ff60).
TAG = b"\xff\xa1\xd0"
# The header's 0x10 value an archive must carry ("WD", 0, 2), compared at 0x70ff60.
MAGIC = 0x02004457
# Flags, of the header and of each directory entry. 0x02 and 0x04 occur in
# entries but neither the reader (0x70ff60) nor the opener (0x70d460) reads them.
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


def read_header(data: bytes, what: str = "archive") -> tuple[Header, int] | None:
    """(header, where the data after it starts), or None when the file has no
    header tag: the reader opens a file inflating first, and again raw when
    the tag isn't there."""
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
        return None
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
    return header, body_start


def parse(data: bytes, what: str = "archive") -> Archive:
    got = read_header(data, what)
    if got is None:
        raise FormatError(f"{what}: no header tag")
    header, body_start = got
    if header.value != MAGIC:
        raise FormatError(f"{what}: not an archive (value {header.value})")

    # the directory: the trailing u32 is its distance from the end, itself included
    back = struct.unpack("<I", data[-4:])[0]
    start = len(data) - back
    if not body_start <= start <= len(data) - 4:
        raise FormatError(f"{what}: the directory's position is out of range")
    raw = data[start:-4]
    r = Reader(_inflate(raw, f"{what}: directory") if header.flags & COMPRESSED else raw, f"{what}: directory")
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


def installed() -> list[Path]:
    """The game's archives (tools/game.py), by name."""
    return sorted((game.ORIG / "WDFiles").glob("*.wd"))


def members(want: Callable[[bytes], bool]) -> Iterator[tuple[str, Entry, bytes]]:
    """(archive, entry, contents) of every member of the game's archives whose
    path is wanted, then the same of every loose file: its directory, and an
    entry with the path the index gives it (docs/FORMATS.md, "The index")."""
    for p in installed():
        arc = parse(p.read_bytes(), str(p))
        for e in arc.entries:
            if want(e.path) and (data := arc.member(e)) is not None:
                yield p.name, e, data
    for p in sorted(game.ORIG.rglob("*")):
        rel = p.relative_to(game.ORIG)
        if want(_key(rel)) and p.is_file():
            yield str(rel.parent), *_loose(p, _key(rel))


def _key(rel: Path) -> bytes:
    return str(rel).replace("/", "\\").encode("latin-1")


def _loose(p: Path, path: bytes) -> tuple[Entry, bytes]:
    """A file on its own, behind a header or not."""
    data = p.read_bytes()
    got = read_header(data, str(p))
    if got is None:
        return Entry(path, 0, 0, len(data), len(data)), data
    h, start = got
    body = _inflate(data[start:], str(p)) if h.flags & COMPRESSED else data[start:]
    return Entry(path, h.flags, start, len(data) - start, len(body), h.name, h.value, h.id), body


def files(ending: str) -> Iterator[tuple[str, str, bytes]]:
    """(archive or directory, path, contents) of every file of the game with that ending."""
    for where, e, data in members(lambda p: p.lower().endswith(ending.encode())):
        yield where, _s(e.path), data


def zlib_source(dest: Path) -> Path:
    """zlib 1.1.3's source in dest/zlib-1.1.3, downloaded once and checked."""
    src = dest / "zlib-1.1.3"
    if src.is_dir():
        return src
    dest.mkdir(parents=True, exist_ok=True)
    tgz = dest / "zlib-1.1.3.tar.gz"
    if not tgz.exists():
        print(f"wd: fetching {ZLIB}")
        # curl first: it uses the system's certificates where Python's may not find them
        if subprocess.run(["curl", "-sSfL", "-o", str(tgz), ZLIB], check=False).returncode:
            urllib.request.urlretrieve(ZLIB, tgz)
    if hashlib.sha256(tgz.read_bytes()).hexdigest() != ZLIB_SHA256:
        tgz.unlink()
        raise SystemExit("wd: the download's sha256 is wrong")
    with tarfile.open(tgz) as t:
        t.extractall(dest, filter="data")
    return src


class Deflate113:
    """zlib 1.1.3's compress2, built once into build/zlib/."""

    def __init__(self) -> None:
        work = ROOT / "build" / "zlib"
        lib = work / "libz113.so"
        if not lib.exists():
            src = zlib_source(work)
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
    paths = args.archives or [str(p) for p in installed()]
    if not paths:
        raise SystemExit("wd: no archives (make import first)")
    deflate = Deflate113()
    bad = 0
    for p in paths:
        data = Path(p).read_bytes()
        arc = parse(data, p)
        contents = [arc.member(e) for e in arc.entries]
        again = build(arc.header, arc.stamp, [Entry(**e.__dict__) for e in arc.entries], contents, deflate)
        same = again == data
        bad += not same
        print(f"{'ok  ' if same else 'DIFF'} {Path(p).name:20} {len(arc.entries):5} entries  "
              f"sha1 {hashlib.sha1(data).hexdigest()[:12]}{'' if same else ' rebuilt ' + hashlib.sha1(again).hexdigest()[:12]}")
    if bad:
        raise SystemExit(f"wd-check: {bad} of {len(paths)} archives don't rebuild byte for byte")
    print(f"wd-check: all {len(paths)} archives rebuild byte for byte")


# --- the game's index of files (docs/FORMATS.md, "Which copy wins") --------------

@dataclass
class Source:
    """Where the index sends a name: a member of an archive, or a file on its own."""
    key: str                  # the name it's kept under
    file: Path                # the file opened: the archive, or the loose file
    stamp: int                # its archive's directory stamp, or the loose file's
                              # last-write time (both FILETIMEs)
    id: bytes | None = None
    entry: Entry | None = None


def _filetime(path: Path) -> int:
    return int(path.stat().st_mtime * 10_000_000) + 116444736000000000


def _search(root: Path) -> Iterator[Path]:
    """The files under root in the order the game's search finds them for the
    pattern `>` (0x70f960, 0x70fbb0): in each directory first every
    subdirectory, recursively, then the directory's own files, each in
    FindFirstFileA's order (NTFS's: by name, case ignored)."""
    names = sorted(os.listdir(root), key=str.upper)
    for n in names:
        if (root / n).is_dir():
            yield from _search(root / n)
    for n in names:
        if (root / n).is_file():
            yield root / n


class Index:
    """The rule 0x70ff60 applies to each name it adds, kept by name with case
    ignored (the index hashes and compares names that way)."""

    def __init__(self) -> None:
        self.names: dict[str, Source] = {}       # lowercased key -> Source
        self.ids: dict[bytes, str] = {}          # id -> the key it's kept under
        self.lost: list[tuple[Source, Source]] = []  # (Source dropped, Source that kept the name)

    def add(self, src: Source) -> None:
        key = src.key.lower()
        old = self.names.get(key)
        if old is not None and src.stamp <= old.stamp:
            # not newer: the name stays the first one's. A copy with an id of
            # its own, other than that one's, is kept under ">" and its id
            # instead, unless one there is as new
            if src.id and old.id and src.id != old.id:
                alt = ">" + _guid(src.id)
                there = self.names.get(alt)
                if there is None or src.stamp > there.stamp:
                    self._set(Source(alt, src.file, src.stamp, src.id, src.entry))
                    return
            self.lost.append((src, old))
            return
        if old is not None:
            # newer: the old copy goes, or moves to ">" and its id when the
            # two ids differ
            if src.id and old.id and src.id != old.id:
                self._set(Source(">" + _guid(old.id), old.file, old.stamp, old.id, old.entry))
            else:
                self.ids.pop(old.id, None)
                self.lost.append((old, src))
        self._set(src)

    def _set(self, src: Source) -> None:
        self.names[src.key.lower()] = src
        if src.id:
            self.ids[src.id] = src.key

    def add_file(self, root: Path, path: Path) -> None:
        """One file the search found: its own entry, and an archive's members."""
        data = path.read_bytes()
        key = str(path.relative_to(root)).replace("/", "\\")
        stamp = _filetime(path)
        got = read_header(data, str(path))
        header = got[0] if got else None
        self.add(Source(key, path, stamp, header.id if header else None))
        if header is None or header.value != MAGIC:
            return
        arc = parse(data, str(path))
        for e in arc.entries:
            # members are dated by the directory's stamp; 0x40 (another
            # archive) occurs nowhere in the install and isn't modelled
            self.add(Source(_s(e.path), path, arc.stamp, e.id, e))


def load_index(root: Path) -> Index:
    index = Index()
    for path in _search(root):
        index.add_file(root, path)
    return index


def loaded(want: Callable[[bytes], bool]) -> Iterator[tuple[str, Entry, bytes]]:
    """As members, but only the copy the index keeps under each name, by name."""
    archives: dict[Path, Archive] = {}
    for key, src in sorted(load_index(game.ORIG).names.items()):
        if key.startswith(">") or not want(_b(src.key)):
            continue
        if src.entry is None:
            yield str(src.file.parent.relative_to(game.ORIG)), *_loose(src.file, _b(src.key))
            continue
        if src.file not in archives:
            archives[src.file] = parse(src.file.read_bytes(), str(src.file))
        if (data := archives[src.file].member(src.entry)) is not None:
            yield src.file.name, src.entry, data


def _where(src: Source) -> str:
    return f"{src.file.name}" + (f" (stamp {src.stamp:#018x})" if src.entry else " (on its own)")


def cmd_resolve(args: argparse.Namespace) -> None:
    root = Path(args.root)
    index = load_index(root)
    for name in args.names:
        src = index.names.get(name.replace("/", "\\").lower())
        print(f"{name}: " + (_where(src) if src else "not in the index"))


def cmd_overrides(args: argparse.Namespace) -> None:
    root = Path(args.root)
    index = load_index(root)
    held: dict[str, list[tuple[str, Source]]] = {}
    for src in index.names.values():
        held.setdefault(src.key.lower(), []).append(("kept", src))
    for lost, by in index.lost:
        held.setdefault(lost.key.lower(), []).append(("dropped", lost))
    moved = [s for s in index.names.values() if s.key.startswith(">")]
    for s in moved:
        k = _s(s.entry.path).lower() if s.entry else s.key.lower()
        held.setdefault(k, []).append((f"kept as {s.key}", s))
    shared = {k: v for k, v in held.items() if len(v) > 1 and not k.startswith(">")}
    for k in sorted(shared):
        win = index.names[k]
        print(f"{win.key}: {_where(win)}")
        for how, s in shared[k]:
            if s is not win:
                print(f"    {how}: {_where(s)}")
    print(f"wd: {len(shared)} names held more than once; {len(moved)} copies kept by id, "
          f"{len(index.lost)} dropped")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("list")
    s.add_argument("archives", nargs="+")
    s = sub.add_parser("extract")
    s.add_argument("archives", nargs="+")
    s.add_argument("-o", "--output", default=str(game.DUMP / "wd"))
    s = sub.add_parser("build")
    s.add_argument("manifest")
    s.add_argument("-o", "--output", required=True)
    s = sub.add_parser("check")
    s.add_argument("archives", nargs="*")
    s = sub.add_parser("resolve")
    s.add_argument("names", nargs="+")
    s.add_argument("--root", default=str(game.ORIG))
    s = sub.add_parser("overrides")
    s.add_argument("--root", default=str(game.ORIG))
    args = ap.parse_args()
    try:
        {"list": cmd_list, "extract": cmd_extract, "build": cmd_build, "check": cmd_check,
         "resolve": cmd_resolve, "overrides": cmd_overrides}[args.cmd](args)
    except FormatError as e:
        raise SystemExit(f"wd: {e}")


if __name__ == "__main__":
    main()
