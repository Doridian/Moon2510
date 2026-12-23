#!/usr/bin/env python3
"""Functions that make-believe callees can't take far (tools/equivcheck.py),
run whole by ours and by the original's code instead, with the game's own
functions under them, and compared (Lost Souls').

    handcheck.py [NAME...] [--runs N]   coded: texts with the characters that mean something in them
                                        written otherwise, and back (src/coded.cpp)
                                        said: what a player says, with the name (src/turnthread.cpp)
                                        files: the files and the registry value there must be (src/installcheck.cpp)
                                        crash: the report's lines, and a place's source file and
                                        function by the symbols (src/crash.cpp)
"""
from __future__ import annotations

import argparse
import os
import random
import struct
import sys
from typing import TYPE_CHECKING

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import equivcheck  # noqa: E402
import indexcheck  # noqa: E402
from indexcheck import M32, Stuck  # noqa: E402

if TYPE_CHECKING:
    from unicorn import Uc

BYTES, WIDE = "FUN_00698820", "LS_006b0230"
SAID = "FUN_006985e0"
FILES = "Type_00700870::FUN_00700870"
SYMBOLS, LINE = "FUN_006f3730", "FUN_006f3900"
KINDS = {"coded": {BYTES: "coded", WIDE: "coded"}, "said": {SAID: "turnthread"},
         "files": {FILES: "installcheck"}, "crash": {SYMBOLS: "crash", LINE: "crash"}}
# Lost Souls' addresses
EMPTY_WIDE = 0x77ADE0
STATE, OWN, MACHINES, PLAYERS = 0xA61A38, 0xA61A3C, 0xA61A14, 0x788BE0
NAME_BYTES, NAME_WIDE = 0x7AAF84, 0x7AAF90
EXIT, SIZE_OF, FIND, WRITE = 0x736285, 0x70F390, 0x70F120, 0x70B260
TIME, LOCALTIME, ASCTIME = 0x7386BE, 0x73855E, 0x73879A
LAST_ID = 0x776344                      # the id that the last file has
REPORT, CONTROL, DATA_DIRECTORY = 0x77596C, 0xA89EDC, 0x77ADB8
LAST_FILE, LONG_NAMES, SYMBOL_COUNT, SYMBOL_TABLE = 0xA89F18, 0xA89EF8, 0xA89EFC, 0xA89F00


class Ended(Exception):
    """The program ends itself."""


class Machine(indexcheck.Machine):
    prefix = ""

    def __init__(self, orig: equivcheck.Original, ours: bool, kind: str, seed: int) -> None:
        import unicorn
        setattr(self, "table", KINDS[kind])
        super().__init__(orig, ours, {})
        self.unset = 0x5A
        self.seed = seed
        self.trace: list[object] = []
        self.set(EMPTY_WIDE, self.given(100000, 0, 0, 0))
        hooks = {"files": {EXIT: 0, SIZE_OF: 4, FIND: 8}, "crash": {TIME: 0, LOCALTIME: 0, ASCTIME: 0}}.get(kind, {})
        self.pops = hooks
        for at in hooks:
            self.uc.hook_add(unicorn.UC_HOOK_CODE, self._answer, begin=at, end=at)

    def set(self, at: int, *values: int) -> None:
        self.uc.mem_write(at, struct.pack(f"<{len(values)}I", *(v & M32 for v in values)))

    def given(self, *values: int) -> int:
        return self.give(struct.pack(f"<{len(values)}I", *values))

    def held(self, text: str, wide: bool = False) -> int:
        """A string of the game's: the address of what holds it."""
        data = text.encode("utf-16-le" if wide else "latin-1") + b"\0\0"
        return self.given(self.give(struct.pack("<III", 50, 0, len(text)) + data))

    def made(self, at: int, width: int) -> bytes:
        block = self.dword(at)
        return bytes(self.uc.mem_read(block, 4)) + bytes(
            self.uc.mem_read(block + 8, 4 + (self.dword(block + 8) + 1) * width))

    def of(self, *what: object) -> random.Random:
        """What's chance is the same for both."""
        return random.Random(f"{self.seed} {what}")

    def _answer(self, uc: Uc, at: int, size: int, _: object) -> None:
        a, b = self._args(2)
        try:
            if at == EXIT:
                raise Ended
            if at == SIZE_OF:
                name = self.text(a)
                self.trace.append(("size", name))
                found = self.of("size", name).random() < 0.9
                esp = uc.reg_read(self.x.UC_X86_REG_ESP)
                self._return(self.dword(esp + 4) if found else 0, 4)
                uc.reg_write(self.x.UC_X86_REG_EDX, 0)
            elif at == FIND:
                name = self.text(a)
                self.trace.append(("find", name))
                r = self.of("find", name)
                if r.random() < 0.7:
                    key = bytes(uc.mem_read(LAST_ID, 16)) if r.random() < 0.6 else bytes(16)
                    if r.random() < 0.9:
                        self.set(b + 0x14, self.give(struct.pack("<II", 0, 5) + key))
                    self._return(b, 8)
                else:
                    self._return(0, 8)
            elif at == ASCTIME:
                when = struct.unpack("<9i", uc.mem_read(a, 36))
                self.trace.append(("time", when[:7], when[8]))
                self._return(self.give(b"Sat Jan 01 00:00:00 2000\n"), 0)
            else:
                self.trace.append(hex(at))
                self._return(self.given(*range(9)) if at == LOCALTIME else 7, 0)
        except Exception as e:
            self.error = e
            uc.emu_stop()

    # --- Windows ---

    def win_lstrlenW(self, at: int) -> int:
        n = 0
        while self.uc.mem_read(at + 2 * n, 2) != b"\0\0":
            n += 1
        return n

    def win_InterlockedIncrement(self, at: int) -> int:
        self.set(at, self.dword(at) + 1)
        return self.dword(at)

    def win_InterlockedDecrement(self, at: int) -> int:
        self.set(at, self.dword(at) - 1)
        return self.dword(at)

    def win_WideCharToMultiByte(self, page: int, flags: int, wide: int, n: int, out: int, room: int, default: int,
                                used: int) -> int:
        text = bytes(self.uc.mem_read(wide, 2 * self.win_lstrlenW(wide)))[::2]
        if room:
            self.uc.mem_write(out, text[:room - 1] + b"\0")
        return len(text) + 1

    def win_MultiByteToWideChar(self, page: int, flags: int, text: int, n: int, out: int, room: int) -> int:
        wide = self.text(text)
        if room:
            self.uc.mem_write(out, wide[:room - 1].encode("utf-16-le") + b"\0\0")
        return len(wide) + 1

    def win_LoadStringA(self, module: int, number: int, out: int, room: int) -> int:
        text = "" if self.of("text", number).random() < 0.05 else f"text{number:x}"
        self.trace.append(("text", module, number, room))
        self.uc.mem_write(out, text.encode() + b"\0")
        return len(text)

    def win_MessageBoxA(self, window: int, text: int, title: int, kind: int) -> int:
        self.trace.append(("message", window, self.text(text), self.text(title), kind))
        return 1

    def win_RegOpenKeyExA(self, root: int, name: int, options: int, access: int, out: int) -> int:
        self.trace.append(("open", root, self.text(name), options, access))
        self.set(out, 77)
        return 2 if self.of("open").random() < 0.2 else 0

    def win_RegQueryValueExA(self, key: int, name: int, r: int, kind: int, data: int, size: int) -> int:
        self.trace.append(("query", key, self.text(name), r, self.dword(size)))
        some = self.of("query")
        self.set(kind, some.choice((1, 1, 1, 3)))
        self.uc.mem_write(data, some.choice((b"\0", b"x\0", b"value\0")))
        return 2 if some.random() < 0.2 else 0

    def win_RegCloseKey(self, key: int) -> int:
        self.trace.append(("close", key))
        return 0

    def win_GetComputerNameA(self, out: int, size: int) -> int:
        self.trace.append(("computer", self.dword(size)))
        self.uc.mem_write(out, b"HERE\0")
        return 1

    def win_GetModuleHandleA(self, name: int) -> int:
        return 0x400000

    def win_GetModuleFileNameA(self, module: int, name: int, size: int) -> int:
        self.uc.mem_write(name, b"C:\\Game\\it.exe\0")
        return 14

    def win_CreateFileA(self, path: int, access: int, share: int, security: int, how: int, flags: int,
                        template: int) -> int:
        self.trace.append(("file", self.text(path), access, share, security, how, flags, template))
        return M32 if self.of("file", access).random() < 0.3 else 0x500 + (access & 1)

    def win_SetFilePointer(self, h: int, by: int, high: int, origin: int) -> int:
        self.trace.append(("seek", h, by, high, origin))
        return 0

    def win_WriteFile(self, file: int, data: int, size: int, written: int, overlapped: int) -> int:
        self.trace.append(("write", file, bytes(self.uc.mem_read(data, size)), overlapped))
        return 1

    def win_FlushFileBuffers(self, file: int) -> int:
        return 1

    def win_GetFileTime(self, file: int, made: int, read: int, written: int) -> int:
        self.set(written, self.seed, 0x1C00000)
        return 1

    def win_CloseHandle(self, h: int) -> int:
        self.trace.append(("closed", h))
        return 1

    def win_FileTimeToLocalFileTime(self, time: int, out: int) -> int:
        self.set(out, self.dword(time), self.dword(time + 4))
        return 1

    def win_FileTimeToSystemTime(self, time: int, out: int) -> int:
        r = self.of("time", self.dword(time))
        self.uc.mem_write(out, struct.pack("<8H", r.randrange(1980, 2030), r.randrange(1, 13), r.randrange(7),
                                           r.randrange(1, 29), r.randrange(24), r.randrange(60), r.randrange(60), 9))
        return 1

    def win_SendMessageA(self, window: int, message: int, a: int, b: int) -> int:
        self.trace.append(("control", window, message, a, self.text(b)))
        return 0

    # --- the runs: each gives what's to be the same ---

    def run(self, name: str, this: int, *args: int) -> int | str:
        try:
            return self.call(name, this, *args)
        except Ended:
            return "ended"
        except Stuck:
            if isinstance(self.error, Ended):
                return "ended"
            raise

    def coded(self, r: random.Random) -> object:
        name = r.choice((BYTES, WIDE))
        text = "".join(r.choice('<<%%""019afAFgz :') for _ in range(r.randrange(24)))
        out = self.given(0)
        self.call(name, 0, out, self.give(text.encode("utf-16-le" if name == WIDE else "latin-1") + b"\0"),
                  r.randrange(8))
        return name, self.made(out, 2 if name == WIDE else 1), len(self.live)

    def said(self, r: random.Random) -> object:
        def line() -> str:
            return "".join(r.choice("<<%ab c") for _ in range(r.randrange(20)))
        self.set(NAME_BYTES, self.dword(self.held(line())))
        self.set(NAME_WIDE, self.dword(self.held(line(), True)))
        n = r.randrange(5)
        own = r.randrange(5)
        machines = [v for i in range(n) for v in (0x1000 + i, 0, 0, 0, 0, 0, r.randrange(16), 0, 0, 0)]
        self.set(MACHINES, self.given(*machines), n)
        self.set(OWN, 0x1000 + own)
        for i in range(16):
            player = self.static_player(r.randrange(16)) if r.random() < 0.5 else 0
            self.set(PLAYERS + 4 * i, player)
        self.set(PLAYERS + 4 * 0xFF, self.static_player(3))
        self.set(STATE, r.choice((0x20D, 0x10020D, 0x100000)))
        out = self.given(0)
        self.call(SAID, 0, out, self.give(line().encode("utf-16-le") + b"\0"), r.choice((0, 1, 2)))
        return self.made(out, 2), len(self.live)

    def static_player(self, colour: int) -> int:
        return self.given(*([0] * 14), colour, 0)

    def files_there(self, r: random.Random) -> object:
        self.set(0x77AC84, 0)
        return self.run(FILES, 0x1234, r.choice((1, 1, 1, 0, 0, 2)))

    def crash(self, r: random.Random) -> object:
        self.set(REPORT, r.choice((M32, 0x500)))
        self.set(CONTROL, r.choice((0, 0x99)))
        self.set(DATA_DIRECTORY, self.dword(self.held("C:\\Game\\")))
        if r.random() < 0.3:
            self.call_line(r)
            return None
        names = b"\0\0\0\0" + b"_a_long_name_of_one\0" + b".text$long\0"
        symbols, count = b"", 0
        for _ in range(r.randrange(12)):
            name = r.choice((b".text\0\0\0", b".TEXT$x\0", b".data\0\0\0", b"_short\0\0", b"exactly8",
                             struct.pack("<II", 0, 4), struct.pack("<II", 0, 24)))
            kind = r.choice((103, 2, 3, 3, 5))
            more = r.choice((0, 1, 2)) if kind != 103 else 1
            symbols += name + struct.pack("<IhHBB", r.randrange(100), 1, r.choice((0, 0x20, 0x20, 0x30)), kind, more)
            if kind == 103:
                symbols += r.choice((b"one.cpp", b"Two.cpp")).ljust(18, b"\0")
            else:
                symbols += b"".join(struct.pack("<I14x", r.randrange(60)) for _ in range(more))
            count += 1 + more
        self.set(LONG_NAMES, self.give(names))
        self.set(SYMBOL_COUNT, count)
        self.set(SYMBOL_TABLE, self.give(symbols + bytes(40)))
        self.uc.mem_write(LAST_FILE, r.choice((b"\0", b"ONE.CPP\0", b"other.cpp\0")))
        self.call(SYMBOLS, 0, r.randrange(120))
        return self.text(LAST_FILE)

    def call_line(self, r: random.Random) -> None:
        """The report's line, of its caller's arguments (__cdecl), no longer
        than there's room for: a longer one isn't ended, in the original."""
        args = [self.give(b"%d %s\r\n"), r.randrange(100), self.give(b"x" * r.choice((3, 100, 240)))]
        try:
            self.call(LINE, 0, *args)
        except Stuck as e:
            if "the stack isn't as it was" not in str(e):
                raise


ONE = {"coded": Machine.coded, "said": Machine.said, "files": Machine.files_there, "crash": Machine.crash}


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("name", nargs="*", choices=[*KINDS, []], help="which; all without")
    ap.add_argument("--runs", type=int, default=400)
    args = ap.parse_args()
    orig = equivcheck.Original()
    failed = 0
    for kind in args.name or KINDS:
        bad = 0
        seen: set[int] = set()
        for n in range(args.runs):
            sides = [Machine(orig, ours, kind, n) for ours in (False, True)]
            given = [(ONE[kind](m, random.Random(n)), m.trace) for m in sides]
            seen |= sides[0].blocks
            if given[0] != given[1]:
                bad += 1
                if bad <= 3:
                    print(f"handcheck: {kind} {n}: the original's {given[0]}\n  ours {given[1]}")
        failed += bad
        print(f"handcheck: {kind}: {args.runs} runs, {bad} differ; the original's blocks: " + ", ".join(
            f"{name} {len(starts & seen)} of {len(starts)}" for name in KINDS[kind]
            for starts in [set(orig.flow(sides[0].entry[name]).leaders)]))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
