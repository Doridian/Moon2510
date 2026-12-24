#!/usr/bin/env python3
"""The index of the game's files built by our functions and by the original's,
in an emulator, compared (make index-check).

The builder (0x6f6940), the reader of a file or an archive (0x6f8570) and the
removal of a name (0x6fc3d0) walk maps and read archives for thousands of
instructions, so equivcheck's made-up states reach little of them. Here each
runs whole, with the original's own streams, zlib and maps under it; only
Windows and the C runtime's heap are answered in Python, from files given as
bytes. Run twice, once with ours in the place of the original's, and compared:
every name, id and file of the index with their reference counts, the calls to
Windows, the blocks still allocated.

  indexcheck.py              made-up files (--runs of them, always the same)
  indexcheck.py --install    the install's, also against tools/wd.py's reading
"""
from __future__ import annotations

import argparse
import fnmatch
import os
import random
import struct
import sys
import uuid
import zlib
from dataclasses import dataclass
from pathlib import Path
from typing import TYPE_CHECKING

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import equivcheck  # noqa: E402
import game  # noqa: E402
import hook  # noqa: E402
import wd  # noqa: E402

if TYPE_CHECKING:
    from unicorn import Uc

M32 = 0xFFFFFFFF
STACK, HEAP, STOP, PLACE = 0x10000000, 0x40000000, 0x60000000, 0x2D000000
HEAP_SIZE = 0x8000000
WINDOWS = STOP + 0x1000         # an address for each import
DIRECTORY = "C:\\Game\\"
SEARCH, DATA, KEY, USER, MACHINE = b"Search\0", b"Data\0", b"Key\0", 0x101, 0x102
OURS = {"FUN_006f6940": "index", "FUN_006f8570": "index", "FUN_006fc3d0": "indexfind"}
CLASS = "Type_006f6940::"
MALLOC, CALLOC, FREE = 0x738039, 0x738CEE, 0x738E2B     # Lost Souls'
LIMIT = 60_000_000                      # instructions: a run that goes on is cut off


@dataclass
class File:
    data: bytes
    stamp: int


Files = dict[str, File]                 # by path under DIRECTORY


LOADED: dict[tuple[str, int], equivcheck.Loaded] = {}   # ours, by name and place


class Stuck(Exception):
    pass


class Machine:
    """The executable in memory, ours in place of its functions if asked."""

    table = OURS                        # its functions of ours, and their objects
    prefix = CLASS                      # the class they're of
    step = 0x1000000                    # the room for each

    def __init__(self, orig: equivcheck.Original, ours: bool, files: Files) -> None:
        import unicorn
        from unicorn import x86_const as x
        self.x = x
        self.orig, self.files = orig, files
        self.uc = uc = unicorn.Uc(unicorn.UC_ARCH_X86, unicorn.UC_MODE_32)
        lo, hi = game.THIS.image
        uc.mem_map(lo, (hi - lo + 0xFFF) & ~0xFFF)
        for s in orig.exe.pe.sections:
            uc.mem_write(orig.exe.pe.OPTIONAL_HEADER.ImageBase + s.VirtualAddress, s.get_data())
        uc.mem_map(STACK, 0x200000)
        uc.mem_map(HEAP, HEAP_SIZE)
        uc.mem_map(STOP, 0x3000)
        self.names = sorted(orig.imports)
        for i, n in enumerate(self.names):
            uc.mem_write(orig.imports[n], struct.pack("<I", WINDOWS + i))
        self.next = HEAP + 16
        self.live: dict[int, int] = {}
        self.calls: list[tuple[object, ...]] = []
        self.handles: dict[int, list[int | str]] = {}
        self.finds: dict[int, list[tuple[str, File | None]]] = {}
        self.handle = 0x1000
        self.error: Exception | None = None
        self.blocks: set[int] = set()
        self.entry: dict[str, int] = {}
        for name in self.table:
            at = orig.named.get(self.prefix + name) or game.named(name)
            assert at is not None, name
            self.entry[name] = at
        self.ranges = [(a, orig.end(a)) for a in self.entry.values()]
        if ours:
            self.ranges = []
            for i, (name, obj) in enumerate(self.table.items()):
                setattr(equivcheck, "OURS", (PLACE + self.step * i, PLACE + self.step * (i + 1)))
                setattr(equivcheck, "ITSELF", self.entry[name])     # where it calls itself
                loaded = LOADED.get((self.prefix + name, i))
                if loaded is None:
                    loaded = equivcheck.Loaded(orig, hook.OBJ / "src" / f"{obj}.obj", self.prefix + name)
                    LOADED[self.prefix + name, i] = loaded
                self._place(loaded, self.entry[name])
        uc.hook_add(unicorn.UC_HOOK_CODE, self._windows, begin=WINDOWS, end=WINDOWS + len(self.names))
        for at in (MALLOC, CALLOC, FREE):
            uc.hook_add(unicorn.UC_HOOK_CODE, self._heap, begin=at, end=at)
        for at in self.entry.values():
            uc.hook_add(unicorn.UC_HOOK_CODE, self._enter, begin=at, end=at)
        for lo, hi in self.ranges:
            uc.hook_add(unicorn.UC_HOOK_CODE, self._block, begin=lo, end=hi - 1)
        # what the game's static constructors made: the empty string
        empty = self.alloc(16)
        uc.mem_write(empty, struct.pack("<IIII", 1000, 0, 0, 0))
        uc.mem_write(0x77ADD0, struct.pack("<I", empty))

    def _place(self, loaded: equivcheck.Loaded, entry: int) -> None:
        low = min(a for a, _ in loaded.code) & ~0xFFF
        self.uc.mem_map(low, (max(a + len(d) for a, d in loaded.code) + 0xFFF & ~0xFFF) - low)
        for a, d in loaded.code:
            self.uc.mem_write(a, d)
        self.uc.mem_write(entry, b"\xE9" + struct.pack("<i", loaded.entry - entry - 5))
        self.ranges += loaded.text

    # --- memory ---

    def dword(self, at: int) -> int:
        return int(struct.unpack("<I", self.uc.mem_read(at, 4))[0])

    def text(self, at: int) -> str:
        out = bytearray()
        while (c := self.uc.mem_read(at + len(out), 1)[0]) and len(out) < 2000:
            out.append(c)
        return out.decode("latin-1")

    def alloc(self, size: int) -> int:
        at = self.next
        self.next = (at + size + 16 + 15) & ~15
        if self.next > HEAP + HEAP_SIZE:
            raise Stuck("out of memory")
        self.live[at] = size
        self.uc.mem_write(at, b"\xCD" * size)
        return at

    def give(self, data: bytes) -> int:
        at = self.alloc(len(data) + 1)
        self.uc.mem_write(at, data + b"\0")
        del self.live[at]
        return at

    # --- what's answered ---

    def _return(self, value: int, popped: int) -> None:
        esp = self.uc.reg_read(self.x.UC_X86_REG_ESP)
        self.uc.reg_write(self.x.UC_X86_REG_EIP, self.dword(esp))
        self.uc.reg_write(self.x.UC_X86_REG_ESP, esp + 4 + popped)
        self.uc.reg_write(self.x.UC_X86_REG_EAX, value & M32)
        for r in (self.x.UC_X86_REG_ECX, self.x.UC_X86_REG_EDX):
            self.uc.reg_write(r, 0xCCCCCCCC)

    def _args(self, n: int) -> list[int]:
        esp = self.uc.reg_read(self.x.UC_X86_REG_ESP)
        return [self.dword(esp + 4 + 4 * i) for i in range(n)]

    def _block(self, uc: Uc, at: int, size: int, _: object) -> None:
        self.blocks.add(at)

    def _enter(self, uc: Uc, at: int, size: int, _: object) -> None:
        """What a function finds in its locals before it sets them is the
        same byte everywhere: the original reads some that it hasn't set (a
        file's stamp, when the index has the file already), and what it finds
        there is chance."""
        esp = uc.reg_read(self.x.UC_X86_REG_ESP)
        uc.mem_write(esp - 0x2000, bytes([self.unset]) * 0x2000)

    def _heap(self, uc: Uc, at: int, size: int, _: object) -> None:
        try:
            a, b = self._args(2)
            if at != FREE:
                got = self.alloc(a if at == MALLOC else a * b)
                if at == CALLOC:
                    uc.mem_write(got, bytes(a * b))
                self._return(got, 0)
                return
            if a:
                if a not in self.live:
                    raise Stuck(f"freed what isn't allocated: {a:08x}")
                n = self.live.pop(a)
                uc.mem_write(a, b"\xDD" * n)
            self._return(0, 0)
        except Exception as e:
            self.error = e
            uc.emu_stop()

    def _windows(self, uc: Uc, at: int, size: int, _: object) -> None:
        name = self.names[at - WINDOWS]
        try:
            fn = getattr(self, "win_" + name, None)
            if fn is None:
                raise Stuck(f"Windows' {name} isn't answered")
            n = fn.__code__.co_argcount - 1
            args = self._args(n)
            v = fn(*args)
            self._return(v, 4 * n)
        except Exception as e:
            self.error = e
            uc.emu_stop()

    def _path(self, at: int) -> str:
        p = self.text(at)
        return p[len(DIRECTORY):] if p.lower().startswith(DIRECTORY.lower()) else "?" + p

    def _find_data(self, at: int, name: str, f: File | None) -> None:
        s = f.stamp if f else 0
        self.uc.mem_write(at, struct.pack("<I", 0x20 if f else 0x10) + b"\x11" * 16
                          + struct.pack("<QIIII", s, 0, len(f.data) if f else 0, 0, 0)
                          + name.encode("latin-1") + b"\0")

    def _listing(self, pattern: str) -> list[tuple[str, File | None]]:
        head, _, last = pattern.rpartition("\\")
        under = head.lower() + "\\" if head else ""
        got: dict[str, tuple[str, File | None]] = {}
        for p, f in self.files.items():
            if p.lower().startswith(under):
                first, more, _ = p[len(under):].partition("\\")
                if fnmatch.fnmatch(first.lower(), last.lower()):
                    got[first.upper()] = (first, None if more else f)
        return [got[k] for k in sorted(got)]

    def win_FindFirstFileA(self, path: int, found: int) -> int:
        got = self._listing(self._path(path))
        self.calls.append(("find", self._path(path), len(got)))
        if not got:
            return M32
        self.handle += 4
        self._find_data(found, *got[0])
        self.finds[self.handle] = got[1:]
        return self.handle

    def win_FindNextFileA(self, find: int, found: int) -> int:
        if not self.finds[find]:
            return 0
        self._find_data(found, *self.finds[find].pop(0))
        return 1

    def win_FindClose(self, find: int) -> int:
        del self.finds[find]
        self.closed += 1
        return int(self.closed != self.unclosing)

    def win_CreateFileA(self, path: int, access: int, share: int, security: int, how: int, flags: int,
                        template: int) -> int:
        name = self._path(path)
        self.calls.append(("open", name, access, how))
        hits = [p for p in self.files if p.lower() == name.lower()]
        self.opened += 1
        if self.opened == self.failing:
            return M32
        if not hits:
            return M32
        self.handle += 4
        self.handles[self.handle] = [hits[0], 0]
        return self.handle

    def win_ReadFile(self, h: int, data: int, size: int, got: int, overlapped: int) -> int:
        f = self.handles[h]
        assert isinstance(f[1], int) and isinstance(f[0], str)
        part = self.files[f[0]].data[f[1]:f[1] + size]
        self.uc.mem_write(data, part)
        self.uc.mem_write(got, struct.pack("<I", len(part)))
        f[1] += len(part)
        return 1

    def win_SetFilePointer(self, h: int, by: int, high: int, origin: int) -> int:
        f = self.handles[h]
        assert isinstance(f[1], int) and isinstance(f[0], str)
        start = (0, f[1], len(self.files[f[0]].data))[origin]
        f[1] = max(0, start + (by - (1 << 32) if by >> 31 else by))
        return f[1]

    def win_GetFileSize(self, h: int, high: int) -> int:
        return len(self.files[str(self.handles[h][0])].data)

    def win_CloseHandle(self, h: int) -> int:
        self.calls.append(("close", str(self.handles.pop(h, ["?"])[0])))
        return 1

    def win_GetLastError(self) -> int:
        return 2

    def win_SetLastError(self, e: int) -> int:
        return 0

    def win_GetModuleFileNameA(self, module: int, name: int, size: int) -> int:
        p = b"C:\\Game\\Program.exe\0"
        self.uc.mem_write(name, p)
        return len(p) - 1

    def win_RegCreateKeyExA(self, key: int, name: int, r: int, c: int, o: int, access: int, s: int, out: int,
                            what: int) -> int:
        which = MACHINE if access == 0x20019 else USER
        self.calls.append(("key", which))
        self.uc.mem_write(out, struct.pack("<I", which))
        return 0

    def win_RegQueryValueExA(self, key: int, name: int, r: int, kind: int, data: int, size: int) -> int:
        n = self.text(name)
        self.calls.append(("value", key, n))
        if key != (USER if self.user else MACHINE):
            return 2
        v = (self.directory if n == DATA[:-1].decode() else self.search).encode() + b"\0"
        if data:
            self.uc.mem_write(data, v)
        self.uc.mem_write(size, struct.pack("<I", len(v)))
        return 0

    def win_RegCloseKey(self, key: int) -> int:
        self.calls.append(("key closed", key))
        return 0

    def win_EnterCriticalSection(self, s: int) -> int:
        return 0

    def win_LeaveCriticalSection(self, s: int) -> int:
        return 0

    def win_InitializeCriticalSection(self, s: int) -> int:
        return 0

    # --- running ---

    def _error(self) -> Exception | None:
        return self.error

    search = DIRECTORY[:-1] + "/>"
    directory = DIRECTORY[:-1]
    unset = 0
    failing = 0                         # which opening of a file fails, 0 none
    opened = 0
    unclosing = 0                       # which search isn't closed, 0 none
    closed = 0
    user = False                        # the values are the user's, not the machine's

    def call(self, name: str, this: int, *args: int) -> int:
        import unicorn
        esp = STACK + 0x1F0000
        self.uc.mem_write(esp, struct.pack(f"<{1 + len(args)}I", STOP, *args))
        self.uc.reg_write(self.x.UC_X86_REG_ESP, esp)
        self.uc.reg_write(self.x.UC_X86_REG_EBP, 0)
        self.uc.reg_write(self.x.UC_X86_REG_ECX, this)
        for r, v in ((self.x.UC_X86_REG_EBX, 0x11), (self.x.UC_X86_REG_ESI, 0x22), (self.x.UC_X86_REG_EDI, 0x33)):
            self.uc.reg_write(r, v)
        self.error = None
        try:
            self.uc.emu_start(self.entry[name], STOP, count=LIMIT)
        except unicorn.UcError as e:
            raise Stuck(f"{name}: {e} at {self.uc.reg_read(self.x.UC_X86_REG_EIP):08x}") from None
        if (error := self._error()) is not None:
            raise Stuck(f"{name}: {error}")
        if self.uc.reg_read(self.x.UC_X86_REG_EIP) != STOP:
            raise Stuck(f"{name}: goes on")
        if self.uc.reg_read(self.x.UC_X86_REG_ESP) != esp + 4 + 4 * len(args):
            raise Stuck(f"{name}: the stack isn't as it was")
        if [self.uc.reg_read(r) for r in (self.x.UC_X86_REG_EBX, self.x.UC_X86_REG_ESI, self.x.UC_X86_REG_EDI)] \
                != [0x11, 0x22, 0x33]:
            raise Stuck(f"{name}: a register isn't as it was")
        return int(self.uc.reg_read(self.x.UC_X86_REG_EAX))

    def string(self, at: int) -> tuple[str, int]:
        """A string's text and its reference count (the empty one's isn't
        told apart: what holds it is counted there)."""
        block = self.dword(at)
        size = self.dword(block + 8)
        return bytes(self.uc.mem_read(block + 12, size)).decode("latin-1"), self.dword(block)

    def index(self, at: int) -> dict[str, object]:
        """The index as it can be compared: buckets in order, no addresses."""
        names: list[tuple[object, ...]] = []
        buckets, n = self.dword(at + 4), self.dword(at + 8)
        for b in range(n if buckets else 0):
            e = self.dword(buckets + 4 * b)
            while e:
                v = e + 0xC
                held = self.dword(v + 0x14)
                names.append((b, self.dword(e + 4), self.string(e + 8), self.uc.mem_read(v, 1)[0],
                              self.dword(v + 4), self.dword(v + 8), self.string(v + 0xC), self.dword(v + 0x10),
                              self.dword(v + 0x18),
                              (bytes(self.uc.mem_read(held + 8, 16)), self.dword(held + 4)) if held else None))
                e = self.dword(e)
        ids: list[tuple[object, ...]] = []
        buckets, n = self.dword(at + 0x20), self.dword(at + 0x24)
        for b in range(n if buckets else 0):
            e = self.dword(buckets + 4 * b)
            while e:
                ids.append((b, self.dword(e + 4), bytes(self.uc.mem_read(e + 8, 16)), self.string(e + 0x18)))
                e = self.dword(e)
        files, n = self.dword(at + 0x3C), self.dword(at + 0x40)
        return {"names": names, "names' count": self.dword(at + 0xC), "ids": ids, "ids' count": self.dword(at + 0x28),
                # (+4 is the stamp's alignment, which nothing sets)
                "files": [(self.string(files + 16 * i),
                           bytes(self.uc.mem_read(files + 16 * i + 8, 8))) for i in range(n)],
                "directory": self.string(at + 0x60), "calls to Windows": self.calls,
                "blocks": sorted(self.live.values()), "handles open": len(self.handles) + len(self.finds)}


Way = tuple[str, str, bool, bytes]       # the search list, the data directory, the user's or not, the key
# What's done after the building: "add" or "remove" and the name, or "write", which gives the file other contents
Step = tuple[str, str] | tuple[str, str, File]


def run(orig: equivcheck.Original, ours: bool, files: Files, steps: list[Step], later: Files,
        way: Way | None = None, unset: int = 0,
        failing: int = 0, unclosing: int = 0) -> tuple[dict[str, object], Machine]:
    m = Machine(orig, ours, files)
    m.unset, m.failing, m.unclosing = unset, failing, unclosing
    key = KEY[:-1]
    if way:
        m.search, m.directory, m.user, key = way
    at = game.named("DAT_00759f58")
    assert at is not None
    out: dict[str, object] = {}
    try:
        m.call("FUN_006f6940", at, m.give(b"Program"), m.give(b"Title"),
               m.give(str(uuid.UUID(int=77)).encode()), 5, m.give(key), m.give(SEARCH[:-1]), m.give(DATA[:-1]))
        m.files = files | later
        for what, name, *contents in steps:
            if what == "write":
                m.files = m.files | {name: contents[0]}
            elif what == "add":
                m.call("FUN_006f8570", at, m.give(DIRECTORY.encode()), m.give(name.encode()))
            else:
                m.call("FUN_006fc3d0", at, m.give(name.encode()))
    except Stuck as e:
        text = str(e).split(" at ")[0]          # not the place: ours has others
        return {"stopped": text}, m
    out = m.index(at)
    return out, m


# --- made-up files ------------------------------------------------------------

NAMES = ["a.txt", "B.txt", "dir\\c.msh", "dir\\sub\\d.tex", "e.wd", "dir\\F.WD", "g.wd", "h",
         "Program"]             # (the name the builder gives its own entry)

# Names in one bucket of the names' 503 with a.txt, e.wd and x1, and ids in one
# of the ids' 199 with 01...01 and 02...02: chains to walk
BESIDE = ["qafg", "qcaf", "qbia", "qabk"]
IDS_BESIDE = [bytes.fromhex("0000b201010101010101010101010101"), bytes.fromhex("00002902020202020202020202020202")]


def made(r: random.Random) -> tuple[Files, list[Step], Files, Way]:
    """Files whose names, ids and stamps meet, some of them archives."""
    few = NAMES[:r.choice((3, 5, 8))] + ["e.wd", "g.wd"] + ["Program"] * (r.random() < .1)
    chained = r.random() < .5
    if chained:
        few += BESIDE[:3]
    ids = [bytes([i]) * 16 for i in range(1, r.choice((2, 5)))] + [uuid.UUID(int=77).bytes_le] * (r.random() < .1)
    if chained:
        ids += IDS_BESIDE

    def optional(kind: int) -> tuple[int, bytes | None, int | None, bytes | None]:
        flags = r.choice((0, 0, wd.ID, wd.ID, wd.NAME, wd.NAME | wd.ID)) | kind
        return (flags, r.choice((b"n", b"a longer name", b"")) if flags & wd.NAME else None,
                (wd.MAGIC if kind else None), r.choice(ids) if flags & wd.ID else None)

    def one(name: str) -> File:
        stamp = r.choice((5, 100, 1 << 33, 0x1C0000000000000)) + r.randrange(3)
        body = bytes(r.randrange(256) for _ in range(r.randrange(40)))
        if r.random() < .5:
            entries, contents = [], []
            for n in r.sample(sorted(set(few)) + ["x1", "x2"] + BESIDE[3:] * chained, r.randrange(1, 6)):
                flags, title, _, id_ = optional(0)
                flags |= r.choice((0, wd.COMPRESSED))
                value = None
                if r.random() < .2:
                    flags, value = flags | wd.VALUE, r.randrange(99)
                archive = None
                if r.random() < .08:
                    flags, archive = flags | wd.ARCHIVE, r.choice((b"C:\\Game\\e.wd", b"none.wd"))
                entries.append(wd.Entry(n.encode(), flags, name=title, value=value, id=id_, archive=archive))
                contents.append(None if archive else body)
            flags, title, value, id_ = optional(wd.VALUE)
            flags |= r.choice((0, wd.COMPRESSED))
            data = wd.build(wd.Header(flags, title, value, id_), stamp + r.randrange(-1, 2), entries, contents,
                            zlib.compress)
            how = r.random()
            if how < .06:
                data = data[:-r.randrange(1, 9)]
            elif how < .1:
                data = data[:-4] + struct.pack("<I", r.randrange(len(data) + 9))
            return File(data, stamp)
        if r.random() < .5:
            flags, title, _, id_ = optional(0)
            value = None
            if r.random() < .3:
                flags, value = flags | wd.VALUE, r.randrange(99)
            zipped = r.random() < .5
            if zipped != (r.random() < .05):
                flags |= wd.COMPRESSED
            head = wd.Header(flags, title, value, id_).pack()
            if r.random() < .1:
                head = head[:r.randrange(3, len(head) + 1)]
            if len(head) > 3 and r.random() < .15:      # held by another file, whose name follows
                other = r.choice((b"C:\\Game\\e.wd", b"none.wd", DIRECTORY.encode() + name.encode()))
                head = head[:3] + bytes([head[3] | wd.ARCHIVE]) + head[4:] + bytes([len(other)]) + other
            return File((zlib.compress(head) if zipped else head) + body, stamp)
        return File(body, stamp)

    few = sorted(set(few))
    names = r.sample(few, r.randrange(1, len(few) + 1))
    files = {n: one(n) for n in names}
    later = {n: one(n) for n in r.sample(few, r.randrange(4))}
    alone = r.random() < .3             # the index emptied first: what's taken out can be the last
    steps: list[Step] = [("add", n) for n in later]
    for _ in range(r.randrange(6)):
        steps.append((r.choice(("remove", "remove", "add")), r.choice(NAMES + ["x1", "x2", "nothing"])))
    r.shuffle(steps)
    if alone:
        files = {} if r.random() < .5 else files
        first = [("remove", n) for n in [*files, "Program"]]
        steps = first + steps + [("remove", n) for n in r.sample(few, r.randrange(3))] + r.sample(steps, len(steps))
    game_dir = DIRECTORY[:-1]
    way: Way = (r.choice([game_dir + "/>"] * 12 + [
        game_dir + "/*.wd;" + game_dir + "/dir/>", ";;" + game_dir + "/dir\\>;relative/>;C:\\Ga*/>;" + game_dir + "/>",
        game_dir + "/d?r\\*.*", "", game_dir, "\\\\share/>"]),
        r.choice((game_dir, game_dir, game_dir, DIRECTORY, "")), r.random() < .3,
        KEY[:-1] if r.random() > .12 else b"")
    return files, steps, later, way


def small(r: random.Random) -> tuple[Files, list[Step], Files, Way]:
    """An index of a few names, ids and stamps, often emptied, its files
    written anew between: what's added meets what's there, and the last of
    a table is taken out."""
    names = r.sample(["a.txt", "e.wd", *BESIDE], r.randrange(1, 5))
    ids = r.sample([b"\x01" * 16, b"\x02" * 16, *IDS_BESIDE], r.randrange(1, 4))
    stamps = (100, 101, 102 + (1 << 32))

    def optional(kind: int) -> tuple[int, bytes | None, int | None, bytes | None]:
        named = r.random() < .5
        with_id = r.random() < .8
        return (wd.NAME * named | wd.ID * with_id | kind, r.choice((b"n", b"a longer name")) if named else None,
                wd.MAGIC if kind else None, r.choice(ids) if with_id else None)

    def one() -> File:
        stamp, body = r.choice(stamps), bytes(r.randrange(20))
        if r.random() < .4:
            entries, contents = [], []
            for n in [r.choice(names) for _ in range(r.randrange(1, 4))]:
                flags, title, _, id_ = optional(0)
                archive = r.choice((b"C:\\Game\\e.wd", b"none.wd", b"other.wd")) if r.random() < .3 else None
                entries.append(wd.Entry(n.encode(), flags | wd.ARCHIVE * (archive is not None), name=title, id=id_,
                                        archive=archive))
                contents.append(None if archive else body)
            flags, title, value, id_ = optional(wd.VALUE)
            data = wd.build(wd.Header(flags, title, value, id_), r.choice(stamps), entries, contents, zlib.compress)
            if r.random() < .2:             # its members end early: the count says one more
                cut = data[:-4] + struct.pack("<I", struct.unpack("<I", data[-4:])[0] - 1)
                data = cut[:-5] + cut[-4:]
            return File(data, stamp)
        flags, title, _, id_ = optional(0)
        return File(wd.Header(flags, title, None, id_).pack() + body, stamp)

    steps: list[Step] = [("remove", "Program")] * (r.random() < .8)
    for _ in range(r.randrange(2, 9)):
        n = r.choice(names)
        if r.random() < .15:
            steps.append(("remove", n))
        else:
            steps += [("write", n, one()), ("add", n)]
    return {}, steps, {}, (DIRECTORY[:-1] + "/>", DIRECTORY[:-1], False, KEY[:-1])


# --- the comparison -----------------------------------------------------------

def differs(a: dict[str, object], b: dict[str, object]) -> str:
    """The first thing that isn't the same, or nothing."""
    if a.keys() != b.keys():
        return f"the original {a.get('stopped', 'ends')}, ours {b.get('stopped', 'ends')}"
    for k in a:
        if a[k] != b[k]:
            x, y = a[k], b[k]
            if isinstance(x, list) and isinstance(y, list):
                for i, (p, q) in enumerate(zip(x, y)):
                    if p != q:
                        return f"{k}, number {i}: the original's {p}, ours {q}"
                return f"{k}: {len(x)} in the original's, {len(y)} in ours"
            return f"{k}: the original's {x}, ours {y}"
    return ""


def against_wd(got: dict[str, object], files: Files, root: Path) -> list[str]:
    """What tools/wd.py's index of the same directory has otherwise."""
    index = wd.load_index(root)
    held = got["files"]
    names = got["names"]
    assert isinstance(held, list) and isinstance(names, list)
    ours: dict[str, tuple[object, ...]] = {}
    for _, _, (key, _), _, offset, size, _, _, file, id_ in names:
        path = held[file][0][0]
        if key == "Program":
            continue
        ours[key.lower()] = (path[len(DIRECTORY):].lower(), offset if size != M32 else -1,
                             size if size != M32 else -1, id_[0] if id_ else None)
    theirs = {k: (str(s.file.relative_to(root)).replace("/", "\\").lower(), s.entry.offset if s.entry else -1,
                  s.entry.csize if s.entry else -1, s.id) for k, s in index.names.items()}
    out = [f"{k}: {ours.get(k)} read, {theirs.get(k)} by wd.py" for k in sorted(ours.keys() | theirs.keys())
           if ours.get(k) != theirs.get(k) and k != ".ok"]
    print(f"indexcheck: {len(ours)} names read, {len(theirs.keys() - {'.ok'})} by wd.py, {len(out)} differ")
    return out


def coverage(orig: equivcheck.Original, seen: list[set[int]]) -> str:
    """Of the original's blocks, which were run."""
    out = []
    for name in OURS:
        at = orig.named.get(CLASS + name) or game.named(name)
        assert at is not None
        starts = set(orig.flow(at).leaders)
        hit = starts & seen[0]
        out.append(f"{name} {len(hit)} of {len(starts)}")
    return "; ".join(out)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--install", action="store_true")
    ap.add_argument("--runs", type=int, default=800)
    ap.add_argument("--first", type=int, default=0, help="the first run's number")
    ap.add_argument("--missed", action="store_true", help="the original's blocks not run")
    args = ap.parse_args()
    orig = equivcheck.Original()
    seen: list[set[int]] = [set(), set()]
    bad = 0
    stopped: dict[str, int] = {}
    if args.install:
        root = game.THIS.orig
        files = {str(p.relative_to(root)).replace("/", "\\"): File(p.read_bytes(), wd._filetime(p))
                 for p in wd._search(root) if p.name != ".ok"}      # (make import's own mark)
        got = [run(orig, side, files, [], {}) for side in (False, True)]
        if d := differs(got[0][0], got[1][0]):
            print("indexcheck: the install:", d[:600])
            return 1
        if "stopped" in got[0][0]:
            print("indexcheck: the install: both stop:", got[0][0]["stopped"])
            return 1
        lost = against_wd(got[1][0], files, root)
        for line in lost[:10]:
            print("  " + line)
        print("indexcheck: the install's index: the same by ours and the original's; blocks run:",
              coverage(orig, [got[0][1].blocks]))
        return 1 if lost else 0
    for n in range(args.first, args.first + args.runs):
        few = n % 2 == 1
        files, steps, later, way = (small if few else made)(random.Random(n))
        got = [run(orig, side, dict(files), steps, later, way, n * 37 & 0xFF, 0 if few else n % 5 and n // 5 % 24,
                   n // 2 % 7 if few and n % 5 == 0 else 0) for side in (False, True)]
        for i in (0, 1):
            seen[i] |= got[i][1].blocks
        if d := differs(got[0][0], got[1][0]):
            bad += 1
            if bad <= 5:
                print(f"indexcheck: run {n}: {d[:600]}")
        elif "stopped" in got[0][0]:
            why = str(got[0][0]["stopped"])
            stopped[why] = stopped.get(why, 0) + 1
    print(f"indexcheck: {args.runs} runs, {bad} differ, {sum(stopped.values())} stopped in both"
          + "".join(f"\n  {v}: {k}" for k, v in sorted(stopped.items())))
    print("indexcheck: the original's blocks run:", coverage(orig, seen))
    if args.missed:
        for name in OURS:
            at = orig.named.get(CLASS + name) or game.named(name)
            assert at is not None
            print(name, " ".join(f"{b:08x}" for b in sorted(set(orig.flow(at).leaders) - seen[0])))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
