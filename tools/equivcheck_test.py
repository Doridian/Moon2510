#!/usr/bin/env python3
"""tools/equivcheck.py on small made-up functions (make equivcheck-test):
what must agree and what must not, each case one the tool once got wrong or
one it's for. It needs the tools' venv, but neither the game nor VC6."""
from __future__ import annotations

import contextlib
import os
import re
import struct
import sys
import types
import tempfile
from collections.abc import Generator
from pathlib import Path
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import blocks  # noqa: E402
import emu  # noqa: E402
import equivcheck  # noqa: E402
import x86dead  # noqa: E402
import x86flow  # noqa: E402
from emu import ITSELF, OURS, Hint, Hints, Image, Input  # noqa: E402

TEXT = 0x00401000
FIXED = 0x0072B000
DATA = 0x00740000
WORD = DATA + 0x10          # four letters, and the zero after them
OTHER = DATA + 0x20         # other letters
COUNT = DATA + 0x30         # a variable: STORE writes it
MADE = DATA + 0x40          # a pointer to KEEPS
TABLE = DATA + 0x70         # two numbers
OBJECT = DATA + 0x80        # zero, never stored to directly
METHODS = DATA + 0xA0       # a virtual table: GIVES at 14h
LOADS = FIXED + 0x10        # LoadStringA's import
EMPTY = DATA + 0x60         # the shared empty string

FUNCTION = TEXT             # the original under test
IGNORES = TEXT + 0x100      # sets ecx before it reads it
TAKES = TEXT + 0x120        # returns ecx
READS = TEXT + 0x140        # returns its argument
STORE = TEXT + 0x160        # writes COUNT
PASSES = TEXT + 0x190       # calls TAKES
KEEPS = TEXT + 0x180        # like IGNORES, called through MADE
SETS = TEXT + 0x1A0         # writes 7 where its argument points
NEARLY = TEXT + 0x1C0       # add eax, 1; mov edi, EMPTY: read out of step, a store to it
SELDOM = TEXT + 0x200       # reads what its argument points at if a global is 0x12345
CALLER = TEXT + 0x1E0       # calls FUNCTION, where a test puts it
HALF = TEXT + 0x220         # writes 7 where its argument points, or not, and has code no run comes to
CHECKS = TEXT + 0x260       # like it, but reads what's there before
SOMETIMES = TEXT + 0x2A0    # writes 7 where its argument points, if COUNT is 5
IDLE = TEXT + 0x2C0         # takes its argument and does nothing with it
WORDS = TEXT + 0x2D0        # reads the two bytes its argument points at
EACH = TEXT + 0x2E0         # reads as many dwords there as its second says
AGAIN = TEXT + 0x300        # reads what's there, has SETS write it, and reads it again
GIVES = TEXT + 0x340        # a method that returns its argument, and takes it off
KEPT = TEXT + 0x350         # stores its argument away, so what's done with it isn't known
END = TEXT + 0x360

LITERAL = OURS[0] + 0x2000  # ours: its own copy of a literal
STATIC = OURS[0] + 0x3000   # ours: its own static, two dwords; the original's is COUNT


def d(v: int) -> bytes:
    return struct.pack("<I", v & 0xFFFFFFFF)


class MadeUpExe:
    def __init__(self, function: bytes) -> None:
        code = {FUNCTION: function, IGNORES: b"\x83\xC9\xFF\xC3", TAKES: b"\x8B\xC1\xC3",
                READS: b"\x8B\x44\x24\x04\xC3", STORE: b"\xA3" + d(COUNT) + b"\xC3",
                KEEPS: b"\x83\xC9\xFF\xC3", SETS: b"\x8B\x44\x24\x04\xC7\x00" + d(7) + b"\xC3",
                PASSES: call(PASSES, TAKES) + b"\xC3", CALLER: b"\xC3", SELDOM: b"\x81\x3D" + d(COUNT) + d(0x12345) + b"\x75\x06\x8B\x44\x24\x04\x8B\x00\xC3", NEARLY: b"\x83\xC0\x01\xBF" + d(EMPTY) + b"\xC3"}
        # cmp [COUNT], 5; jne over; mov eax, [esp+4]; (cmp [eax], 9;) mov [eax], 7; over: xor eax, eax; test eax, eax;
        # je out; hlt; out: ret
        for at, look in ((HALF, b""), (CHECKS, b"\x83\x38\x09")):
            then = b"\x8B\x44\x24\x04" + look + b"\xC7\x00" + d(7)
            code[at] = b"\x83\x3D" + d(COUNT) + b"\x05\x75" + bytes([len(then)]) + then + b"\x33\xC0\x85\xC0\x74\x01\xF4\xC3"
        code[GIVES] = b"\x8B\x44\x24\x04\xC2\x04\0"
        code[KEPT] = b"\x8B\x44\x24\x04\xA3" + d(COUNT) + RET
        code |= {SOMETIMES: b"\x83\x3D" + d(COUNT) + b"\x05\x75\x0A\x8B\x44\x24\x04\xC7\x00" + d(7) + b"\xC3",
                 IDLE: b"\x8B\x44\x24\x04\x33\xC0\xC3", WORDS: b"\x8B\x44\x24\x04\x0F\xB7\x00\xC3",
                 # mov ecx, [esp+8]; mov edx, [esp+4]; next: dec ecx; js out; mov eax, [edx+ecx*4]; jmp next; out: ret
                 EACH: b"\x8B\x4C\x24\x08\x8B\x54\x24\x04\x49\x78\x05\x8B\x04\x8A\xEB\xF8\xC3",
                 AGAIN: build([b"\x8B\x44\x24\x04\x8B\x08\x50", SETS, b"\x59\x8B\x4C\x24\x04\x8B\x01", RET], AGAIN)}
        self.mem = bytearray(b"\xCC" * 0x1000 + b"\0" * (DATA + 0x100 - TEXT - 0x1000))
        for a, b in [*code.items(), (WORD, b"<l4>"), (OTHER, b"tran"), (COUNT, d(5)), (MADE, d(KEEPS)),
                     (TABLE, d(1) + d(2)), (METHODS + 0x14, d(GIVES))]:
            self.mem[a - TEXT:a - TEXT + len(b)] = b
        # something refers to each, or the data isn't cut into pieces
        refs = b"".join(b"\x68" + d(a) for a in (WORD, OTHER, COUNT, MADE, DATA + 0x50, EMPTY, EMPTY + 4, TABLE, TABLE + 8, OBJECT, OBJECT + 4,
                                                OBJECT + 8)) + b"\xBF" + d(EMPTY) + b"\xF2\xAE"
        self.mem[0x800:0x800 + len(refs)] = refs
        self.sizes = {a: len(b) for a, b in code.items()} | {END: 1}

    def data(self, addr: int, size: int) -> bytes:
        return self.read(addr, size)

    def read(self, addr: int, size: int) -> bytes:
        o = addr - TEXT
        return bytes(self.mem[o:o + size]) if o >= 0 else b""

    def name(self, addr: int) -> str:
        return f"FUN_{addr:08x}"


class MadeUp(equivcheck.Original):
    clock = False                       # its one import is GetSystemTime

    def __init__(self, function: bytes) -> None:
        self.exe = MadeUpExe(function)
        name = "GetSystemTime" if self.clock else "LoadStringA"
        self.imports, self.named, self.takes_of_import = {name: LOADS}, {}, {name: 4 if self.clock else 16}
        self.takes_of_pointer: dict[int, int] = {}
        self.text = (TEXT, TEXT + 0x1000)
        self.starts = sorted(self.exe.sizes)
        data = (DATA, DATA + 0x100)
        self.image = Image(self.exe.read, self.text, (FIXED, FIXED + 0x1000), data, {LOADS: name},
                           equivcheck.variables(self.exe.read(TEXT, 0x1000), self.exe.read(DATA, 0x100), DATA,
                                                TEXT, self.starts),
                           frozenset(self.starts))
        self.run, self.regions = set(), []
        self._flows, self._callees, self._through = {}, {}, {}


class MadeUpOurs(equivcheck.Loaded):
    called: dict[int, str] = {}         # the symbols ours calls functions by

    def __init__(self, function: bytes, literal: bytes, static: int | None = None) -> None:
        self.symbol = "_made_up"
        self.symbols = dict(self.called)
        self.entry = OURS[0] + 0x1000
        self.code = [(self.entry, function), (LITERAL, literal)]
        self.spans = [(a, a + len(b)) for a, b in self.code]
        self.text = self.spans[:1]
        self.sections = {1: self.entry, 2: LITERAL, 3: STATIC}
        self.items = sorted([self.entry, LITERAL] + [hi for _, hi in self.spans])
        self.own, self.names, self.zero = [], {(3, 0): "static"}, {3}
        if static is not None:
            self.code.append((STATIC, bytes(8)))
            self.spans.append((STATIC, STATIC + 8))
            k = -1
            while (k := function.find(d(STATIC)[1:], k + 1)) >= 0:
                self.own.append((self.entry + k - 1, (3, 0), function[k - 1] - (STATIC & 0xFF)))


def call(at: int, target: int) -> bytes:
    return b"\xE8" + d(target - at - 5)


def build(parts: list[bytes | int], base: int) -> bytes:
    """Bytes, with each number a call to it."""
    out = b""
    for p in parts:
        out += call(base + len(out), p) if isinstance(p, int) else p
    return out


def verdict(original: list[bytes | int], ours: list[bytes | int], literal: bytes = b"<l4>\0") -> tuple[str, str]:
    ours_code = build(ours, OURS[0] + 0x1000)
    r = equivcheck.examine(MadeUp(build(original, FUNCTION)), FUNCTION, "made_up", "equiv", Path("none"), 200,
                           loaded=MadeUpOurs(ours_code, literal,
                                                  STATIC if d(STATIC)[1:] in ours_code else None))
    return r.verdict, "; ".join([f"{x.what}: {x.text}" for _, x, _, _ in r.found] + r.notes)


RET = b"\xC3"


def gives(v: int) -> list[bytes | int]:
    """mov eax, [esp+4]; mov dword ptr [eax], v; ret"""
    return [b"\x8B\x44\x24\x04\xC7\x00" + d(v), RET]


# mov eax, [esp+4]; test eax, eax; jz ret; mov eax, [the image's last byte and three past it]; ret
PAST: list[bytes | int] = [b"\x8B\x44\x24\x04\x85\xC0\x74\x05\xA1" + d(emu.IMAGE[1] - 1), RET]
SQUARE_IS_3 = b"\x8B\x44\x24\x04\x0F\xAF\xC0\x83\xF8\x03\x74\x01"     # x = arg0; if (x * x != 3) one byte's instruction
ZERO = b"\x33\xC0"                                          # xor eax, eax
ARG = b"\x8B\x4C\x24\x04"                                   # mov ecx, [esp+4]
STORE_4 = b"\xC7\x41\x04\x01\0\0\0"                         # mov dword [ecx+4], 1
STORE_8 = b"\xC7\x41\x08\x02\0\0\0"                         # mov dword [ecx+8], 2
POP = b"\x83\xC4\x04"                                       # add esp, 4
SEH = [b"\x64\xA1" + d(0) + b"\x50\x64\x89\x25" + d(0)]        # push fs:[0]; mov fs:[0], esp
UNSEH = [b"\x59\x64\x89\x0D" + d(0)]                          # pop ecx; mov fs:[0], ecx
LOCAL = [b"\x51\xC7\x04\x24" + d(3) + b"\x54", SETS, POP]   # int local = 3; SETS(&local)

# (what it shows, the original, ours, whether they agree[, our literal])
CASES: list[tuple[str, list[bytes | int], list[bytes | int], bool, bytes]] = [
    ("the zero after a literal in .data is known",
     [b"\xA1" + d(WORD + 4), RET], [ZERO, RET], True, b""),
    ("so is an empty string that only looks written to",
     [b"\xA1" + d(EMPTY), RET], [ZERO, RET], True, b""),
    ("but an object's zero, which its methods may write, isn't",
     [b"\xA1" + d(OBJECT + 4), RET], [ZERO, RET], False, b""),
    ("what the game writes in .data isn't",
     [b"\xA1" + d(COUNT), RET], [b"\xB8" + d(5), RET], False, b""),
    ("ecx is nothing to a callee that sets it first",
     [b"\xB9" + d(1), IGNORES, RET], [b"\xB9" + d(2), IGNORES, RET], True, b""),
    ("nor to one called through a pointer in .data",
     [b"\xB9" + d(1), b"\xFF\x15" + d(MADE), RET], [b"\xB9" + d(2), b"\xFF\x15" + d(MADE), RET], True, b""),
    ("but it is to one that reads it",
     [b"\xB9" + d(1), TAKES, RET], [b"\xB9" + d(2), TAKES, RET], False, b""),
    ("and to one that hands it on to such a one",
     [b"\xB9" + d(1), PASSES, RET], [b"\xB9" + d(2), PASSES, RET], False, b""),
    ("equal literals at different addresses are the same argument",
     [b"\x68" + d(WORD), READS, POP, ZERO, RET], [b"\x68" + d(LITERAL), READS, POP, ZERO, RET], True, b"<l4>\0"),
    ("different ones aren't",
     [b"\x68" + d(WORD), READS, POP, ZERO, RET], [b"\x68" + d(LITERAL), READS, POP, ZERO, RET], False, b"tran\0"),
    ("nor are tables that start alike",
     [b"\x68" + d(TABLE), READS, POP, ZERO, RET], [b"\x68" + d(LITERAL), READS, POP, ZERO, RET], False, d(1) + d(3)),
    ("a string that differs after the first letters",
     [b"\x68" + d(WORD), READS, POP, ZERO, RET], [b"\x68" + d(LITERAL), READS, POP, ZERO, RET], False, b"tr\0\0"),
    ("nor is a variable the literal it starts as",
     [b"\x68" + d(COUNT), READS, POP, ZERO, RET], [b"\x68" + d(LITERAL), READS, POP, ZERO, RET], False, d(5)),
    ("its own static is the original's",                        # static++ != 0; both dwords written
     [b"\xFF\x05" + d(COUNT), b"\xC7\x05" + d(COUNT + 4) + d(1), ZERO, RET],
     [b"\xFF\x05" + d(STATIC), b"\xC7\x05" + d(STATIC + 4) + d(1), ZERO, RET], True, b""),
    ("and written otherwise, it shows",
     [b"\xFF\x05" + d(COUNT), b"\xC7\x05" + d(COUNT + 4) + d(1), ZERO, RET],
     [b"\xFF\x05" + d(STATIC), b"\xC7\x05" + d(STATIC + 4) + d(2), ZERO, RET], False, b""),
    ("independent stores in another order",
     [ARG, STORE_4, STORE_8, ZERO, RET], [ARG, STORE_8, STORE_4, ZERO, RET], True, b""),
    ("a store dropped", [ARG, STORE_4, STORE_8, ZERO, RET], [ARG, STORE_4, ZERO, RET], False, b""),
    ("a store at another offset", [ARG, STORE_4, ZERO, RET], [ARG, STORE_8, ZERO, RET], False, b""),
    ("a store moved past a call",
     [ARG, STORE_4, STORE, ZERO, RET], [STORE, ARG, STORE_4, ZERO, RET], False, b""),
    ("a dead store to the frame", [b"\x51\xC7\x04\x24" + d(3), POP, ZERO, RET], [ZERO, RET], True, b""),
    ("calls in another order",
     [IGNORES, STORE, ZERO, RET], [STORE, IGNORES, ZERO, RET], False, b""),
    ("a comparison one off, on a value nothing hints at",       # cmp ecx, 0x1234; setl al
     [ARG, ZERO, b"\x81\xF9" + d(0x1234) + b"\x0F\x9C\xC0", RET],
     [ARG, ZERO, b"\x81\xF9" + d(0x1234) + b"\x0F\x9E\xC0", RET], False, b""),
    ("a pointer to the argument itself, or to a copy, to a callee that only reads",
     [b"\x8B\x44\x24\x04\x50\x54", READS, POP, b"\x54", READS, POP, POP, ZERO, RET],
     [b"\x8D\x44\x24\x04\x50", READS, POP, b"\x8D\x44\x24\x04\x50", READS, POP, ZERO, RET], True, b""),
    ("another field handed on by pointer to a callee that seldom reads it",      # int local = arg0->field
     [ARG, b"\x8B\x41\x04\x50\x54", SELDOM, POP, POP, ZERO, RET],
     [ARG, b"\x8B\x41\x08\x50\x54", SELDOM, POP, POP, ZERO, RET], False, b""),
    ("entries 8 bytes further into a block a callee returns",    # a global keeps the entry
     [READS, b"\x83\xC0\x08\xC7\x00" + d(1) + b"\xA3" + d(COUNT), ZERO, RET],
     [READS, b"\x83\xC0\x10\xC7\x00" + d(1) + b"\xA3" + d(COUNT), ZERO, RET], False, b""),
    ("a function with __try's frame", [*SEH, ZERO, *UNSEH, RET], [*SEH, ZERO, *UNSEH, RET], True, b""),
    ("or without it, put back", [*SEH, ZERO, *UNSEH, RET], [ZERO, RET, *SEH, *UNSEH], True, b""),
    ("a handler left in the chain", [ZERO, RET], [b"\x64\xA3" + d(0), ZERO, RET], False, b""),
    ("what a callee writes in a local counts, not what was there",
     [*LOCAL, b"\x58", RET], [*LOCAL, POP, b"\xB8" + d(3), RET], False, b""),
]


def local(callee: int, before: int) -> list[bytes | int]:
    """int local = before; callee(&local); return 0"""
    return [b"\x51\xC7\x04\x24" + d(before) + b"\x54", callee, POP, POP, ZERO, RET]


def past_stop(before: int, passes: bytes) -> list[bytes | int]:
    """int local = before; f(&local); if (local == before) *(int *)0; g(...):
    what's passed is only seen where f is taken to write the local."""
    return [b"\x53\x8B\xD9\x51\xC7\x04\x24" + d(before) + b"\x54", KEPT, POP,
            b"\x8B\x04\x24\x3D" + d(before) + b"\x75\x05\xA1" + d(0) + passes, KEPT, POP, POP, b"\x5B" + ZERO + RET]


def made_in(callee: int, hint: bool) -> str:
    """The verdict on what a call made in a local that another value was in
    before, known to give back the place it was told, or not."""
    def code(before: int) -> list[bytes | int]:         # local = before; f(&local); g(local)
        return [b"\x51\xC7\x04\x24" + d(before) + b"\x54", callee, POP + b"\xFF\x34\x24", callee, POP, POP, ZERO, RET]
    given = Hints(returns={callee: "hidden"} if hint else {}, unread={callee: {(0, 0)}})
    with told("load_hints", {FUNCTION: given}):
        return verdict(code(3), code(4))[0]


def output(callee: int, hint: bool) -> str:
    """The verdict on a local that has another value before a call, with
    a hint that the callee only writes there, or without it."""
    real = equivcheck.load_hints
    given = Hints(outputs={callee: [(0, 0, [7])]}, unread={callee: {(0, 0)}} if hint else {})
    equivcheck.load_hints = lambda: {FUNCTION: given}  # type: ignore
    try:
        return verdict(local(callee, 3), local(callee, 4))[0]
    finally:
        equivcheck.load_hints = real


def output_of_virtual(callee: str) -> str:
    """The same of a virtual method's, called by the hint's path or by none."""
    def code(before: int) -> list[bytes | int]:
        return [b"\x51\xC7\x04\x24" + d(before) + b"\x54" + VIRTUAL + POP + ZERO + RET]
    given = Hints(outputs={callee: [(0, 0, [7])]}, unread={callee: {(0, 0)}}) if callee else Hints()
    with told("load_hints", {FUNCTION: given}):
        return verdict(code(3), code(4))[0]


@contextlib.contextmanager
def told(name: str, value: object) -> Generator[None]:
    """With what equivcheck.NAME() gives set."""
    real = getattr(equivcheck, name)
    setattr(equivcheck, name, lambda: value)
    try:
        yield
    finally:
        setattr(equivcheck, name, real)


def called_below() -> str:
    """The verdict on an argument that's called unless it's above FUNCTION."""
    code = b"\x8B\x44\x24\x04" + b"\x3D" + d(FUNCTION) + b"\x76\x01" + RET + b"\xFF\xD0" + RET
    return verdict([code], [b"\x90" + code])[0]


def never(both: bool = False) -> str:
    """The verdict on a call behind a condition that can't be."""
    calls: list[bytes | int] = [SQUARE_IS_3 + RET, SETS, RET]
    return verdict(calls if both else [SQUARE_IS_3 + RET, b"\x90" * 5, RET], calls)[0]


def upper_half(ours: int, called: bool = False) -> str:
    """The verdict on a result of 64 bits, 5 << 32 in the original; called:
    what a call returns so, whose upper half ours stores plus something."""
    def code(n: int) -> bytes:
        # mov edx, n; xor eax, eax; ret, or: inc edx n - 5 times; mov [count], edx; xor eax, eax; ret
        return b"\x42" * (n - 5) + b"\x89\x15" + d(COUNT) + ZERO + RET if called else b"\xBA" + d(n) + ZERO + RET
    front: list[bytes | int] = [SETS] if called else []
    with mock.patch.object(equivcheck, "source_results", lambda: {"made_up": "_K", "g": "_K"}), \
            mock.patch.object(equivcheck, "source_args", lambda: {"g": []}), \
            mock.patch.object(MadeUpOurs, "called", {SETS: "_g"} if called else {}):
        return verdict([*front, code(5)], [*front, code(ours)])[0]


def turned(ours: bytes) -> tuple[str, str]:
    """What's said of a way between two blocks that no run takes, while runs
    come to both: int f(int x) { if (x * x == 3) goto end; g(5); end: }."""
    code: list[bytes | int] = [b"\x8B\x44\x24\x04\x0F\xAF\xC0\x83\xF8\x03\x74\x08\x6A\x05", SETS, b"\x58", ours + ZERO + RET]
    settled: list[tuple[equivcheck.Case, equivcheck.Search]] = []
    r = equivcheck.examine(MadeUp(build(code, FUNCTION)), FUNCTION, "made_up", "equiv", Path("none"), 100, settled,
                           MadeUpOurs(build(code, OURS[0] + 0x1000), b"<l4>\0"))
    settled[0][0].close()
    return r.verdict, r.unreached


def far(offset: int) -> str:
    """The verdict on two fields far into an object, and one of another."""
    # mov ecx, [esp+4]; mov eax, [ecx+offset]; mov [ecx+offset+4], eax; mov edx, [esp+8]; mov eax, [edx]; ret
    def code(at: int) -> list[bytes | int]:
        return [ARG + b"\x8B\x81" + d(at) + b"\x89\x81" + d(at + 4) + b"\x8B\x54\x24\x08\x8B\x02" + RET]
    return verdict(code(0x52068), code(offset))[0]


def null_way(ours: bytes) -> tuple[str, str]:
    """void f(X *p) { p->a = 1; if (!p) { g(5); p->b = 2; } }, but that the
    pointer is looked at first; ours: what it does where p is null."""
    # mov ecx, [esp+4]; test ecx, ecx; jne +15; push N; g; pop eax; xor ecx, ecx; mov [ecx+8], 2; mov [ecx+4], 1; ret
    def code(n: bytes) -> list[bytes | int]:
        return [ARG + b"\x85\xC9\x75\x11" + n, SETS, b"\x58\x33\xC9" + STORE_8 + STORE_4 + RET]
    return verdict(code(b"\x6A\x05"), code(ours))


def dead(code: bytes) -> list[int]:
    """The offsets of the blocks no state leads to."""
    lo = 0x1000
    f = x86flow.Flow(lambda a, n: code[a - lo:a - lo + n].ljust(n, b"\xF4"), lo, lambda a: lo <= a < lo + len(code))
    return sorted(b - lo for b in x86dead.dead(f))


def two_tables() -> list[list[int]]:
    """Where each of two switches goes whose tables lie in a row, the first's two cases and the second's three."""
    # mov eax, [esp+4]; mov ecx, [esp+8]; cmp ecx, 1; ja end; jmp [ecx*4+table]; the same with eax and 2; six rets
    lo, start = 0x1000, 0x1000 + 0x40
    first, second = lo + 0x80, lo + 0x88
    code = b"\x8B\x44\x24\x04\x8B\x4C\x24\x08\x83\xF9\x01\x77\x07\xFF\x24\x8D" + d(first) \
        + b"\x83\xF8\x02\x77\x07\xFF\x24\x85" + d(second) + RET
    code = code.ljust(0x40, b"\x90") + (RET + b"\x90") * 5
    code = code.ljust(0x80, b"\x90") + b"".join(d(start + 2 * k) for k in range(5))
    f = x86flow.Flow(lambda a, n: code[a - lo:a - lo + n].ljust(n, b"\xF4"), lo, lambda a: lo <= a < lo + len(code))
    return [[t - start for t in f.tables[a]] for a in sorted(f.tables) if f.tables[a]]


def side_by_side(ours: int) -> str:
    """What tools/blocks.py says of a block no run comes to, whose stored
    number is 7 in the original."""
    def code(n: int) -> bytes:
        return SQUARE_IS_3 + RET + ARG + b"\xC7\x41\x04" + d(n) + RET
    settled: list[tuple[equivcheck.Case, equivcheck.Search]] = []
    equivcheck.examine(MadeUp(code(7)), FUNCTION, "made_up", "equiv", Path("none"), 100, settled,
                       MadeUpOurs(code(ours), b"<l4>\0"))
    case, s = settled[0]
    out = "\n".join(blocks.sides(case, s, s.seen(), s.untaken(), True))
    case.close()
    return out


def rows_read() -> bool:
    """What was read covers what no run reached while it's the same code."""
    with tempfile.TemporaryDirectory() as at, mock.patch.object(blocks, "READ", Path(at) / "read.tsv"), \
            mock.patch.object(equivcheck, "OUT", Path(at)):
        equivcheck.add_reached(["f\tc1\tagrees, part\t10\t10-30,50|14-20"])
        first = blocks.covered({"f": "c1"})
        blocks.write_rows([blocks.Row("00401000", "f", "c1", "10-40|14-20", "me", "the same")])
        part = blocks.covered({"f": "c1"})
        equivcheck.add_reached(["f\tc1\tagrees\t5\t20-60|14"])       # a run that reached 10 and 50, not 60
        more = blocks.covered({"f": "c1"})
        equivcheck.add_reached(["f\tc2\tagrees\t5\t20-30|14"])
        return [x["f"] for x in (first, part, more, blocks.covered({"f": "c2"}))] == [
            (False, "10,50|14"), (False, "50|-"), (False, "50|-"), (False, "20|14")] and not blocks.covered({"f": "c1"})


def in_time(seconds: float) -> bool:
    """Whether a callee read for so long is known whole."""
    with told("reading", seconds):
        t = MadeUp(RET).through(SETS, 0)
        return t.known and t.full


def answer(callee: int, listed: bool = True) -> str:
    """The verdict on a local that has another value before a call of one
    of the functions listed as only writing there."""
    with told("answers", {callee: (0,)} if listed else {}):
        return verdict(local(callee, 3), local(callee, 4))[0]


def after(callee: int, more: bytes = b"") -> str:
    """The verdict on a local with another value that a call may write to,
    and that another gets after it (more done to it before)."""
    def code(before: int) -> list[bytes | int]:
        return [b"\x51\xC7\x04\x24" + d(before) + b"\x54", callee, POP + more, READS, POP, ZERO, RET]
    return verdict(code(3), code(4))[0]


def beyond(callee: int, second: int, name: str, value: object) -> str:
    """The verdict on int a[2] = {0x103, 5}; callee(a, second), ours with
    other bits past what the callee gets."""
    def code(first: int, last: int) -> list[bytes | int]:
        return [b"\x83\xEC\x08\x68" + d(last) + b"\x68" + d(first) + b"\x8B\xC4\x6A" + bytes([second]) + b"\x50", callee,
                b"\x83\xC4\x18", ZERO, RET]
    with told(name, value):
        return verdict(code(0x103, 5), code(0x103, 6) if name == "counted" else code(0x203, 5))[0]


def rect(callee: int) -> str:
    """The verdict on another fifth dword behind a pointer declared RECT *."""
    def code(fifth: int) -> list[bytes | int]:
        return [b"\x83\xEC\x08\x68" + d(fifth) + b"\x6A\x01\x6A\x01\x6A\x01\x6A\x01\x8B\xC4\x6A\x05\x50", callee, b"\x83\xC4\x24", ZERO, RET]
    ours = build(code(4), OURS[0] + 0x1000)
    loaded = MadeUpOurs(ours, b"\0")
    loaded.symbols = {callee: "?f@@YAHPAUtagRECT@@H@Z"}
    return equivcheck.examine(MadeUp(build(code(3), FUNCTION)), FUNCTION, "made_up", "equiv", Path("none"), 200,
                              loaded=loaded).verdict


def result_of(symbol: str) -> str:
    """What a callee returns that src/ declares void by this name."""
    ours = MadeUpOurs(ZERO + RET, b"\0")
    ours.symbols = {IDLE: symbol}
    with told("source_results", {"FUN_first": "X"}):
        case = equivcheck.Case(MadeUp(ZERO + RET), FUNCTION, "made_up", Path("none"), loaded=ours)
        try:
            return case.callee(IDLE).result
        finally:
            case.close()


def leftover(tables: list[tuple[int, int]]) -> str:
    """The verdicts on object->method(object), ecx the object in one and 5 in
    the other, for a method that doesn't read ecx and a slot without one."""
    # mov eax, [ecx]; push ecx; (mov ecx, 5 or nops as long); call [eax+14h or 18h]; xor eax, eax
    def code(ecx: bytes, slot: bytes) -> list[bytes | int]:
        return [FRAME + b"\x8B\x01\x51" + ecx + b"\xFF\x50" + slot + b"\x33\xC0" + UNFRAME]
    with told("vtables", tables):
        return "; ".join(verdict(code(b"\x90" * 5, slot), code(b"\xB9" + d(5), slot))[0] for slot in (b"\x14", b"\x18"))


def recursive(second: int) -> str:
    """The verdict on int f(int x) { return x ? f(x - 1) : 7 }, ours with
    another number."""
    def code(n: int, base: int, to: int) -> bytes:
        front = b"\x8B\x44\x24\x04\x85\xC0\x74\x0B\x48\x50"
        return front + call(base + len(front), to) + b"\x59\xC3\x90\x90\xB8" + d(n) + RET
    return verdict([code(7, FUNCTION, FUNCTION)], [code(second, OURS[0] + 0x1000, ITSELF)])[0]


def import_leaves(value: int) -> str:
    """The verdict on whether what LoadStringA leaves at its third argument
    is 7, against never, with a hint that it leaves value there."""
    real = equivcheck.load_hints
    given = Hints(outputs={"LoadStringA": [(2, 0, [value])]})
    equivcheck.load_hints = lambda: {FUNCTION: given}  # type: ignore
    # int s; LoadStringA(0, 0, &s, 4); return s == 7
    front = FRAME + b"\x51\x8D\x45\xFC\x6A\x04\x50\x6A\0\x6A\0\xFF\x15" + d(LOADS)
    try:
        return verdict([front + b"\x33\xC0\x83\x7D\xFC\x07\x0F\x94\xC0" + UNFRAME], [front + ZERO + UNFRAME])[0]
    finally:
        equivcheck.load_hints = real


def filled(listed: bool) -> str:
    """The verdict on the second dword of what LoadStringA fills in, 8 bytes
    at its third argument, if it's listed: before it, the original has 1
    there, ours 2."""
    # int s[2]; s[1] = n; LoadStringA(0, 0, s, 4); return s[1]
    def code(n: int) -> list[bytes | int]:
        return [FRAME + b"\x83\xEC\x08\xC7\x45\xFC" + d(n) + b"\x8D\x45\xF8\x6A\x04\x50\x6A\0\x6A\0\xFF\x15" + d(LOADS)
                + b"\x8B\x45\xFC" + UNFRAME]
    with mock.patch.object(equivcheck, "FILLS", {"LoadStringA": {2: 8}} if listed else {}):
        return verdict(code(1), code(2))[0]


def set_to(value: int) -> int:
    """What an input that sets a field to a value has there."""
    layout = emu.Layout()
    key = (emu.CELL, emu.HEAP[0], 0)
    return emu.World(layout, MadeUp(RET).image, Input(1, set={key: value})).value(key, (9, 0))


def at_least(jump: bytes) -> str:
    """The verdict on int f(int x) { if (x < 5) x = 5; g(&x); h(&x); }, ours
    storing where they're equal too, or not."""
    # mov eax, [ebp+8]; cmp eax, 5; jcc +7; mov [ebp+8], 5; lea eax, [ebp+8]; push eax; g; pop ecx; and again
    front = FRAME + b"\x8B\x45\x08\x83\xF8\x05"
    rest: list[bytes | int] = [b"\x8D\x45\x08\x50", KEPT, b"\x59\x8D\x45\x08\x50", AGAIN, b"\x59" + ZERO + UNFRAME]
    store = b"\x07\xC7\x45\x08" + d(5)
    return verdict([front + b"\x7F" + store, *rest], [front + jump + store, *rest])[0]


def reused(callee: int) -> str:
    """The verdict on int f(int x) { int y = x; g(&z); return y + z; }, z
    being x's own slot in the original and a local in ours."""
    # sub esp, 4; mov eax, [ebp+8]; push eax; lea ecx, [z]; push ecx; g; pop ecx; pop eax; add eax, [z]
    def code(z: bytes) -> list[bytes | int]:
        return [FRAME + b"\x83\xEC\x04\x8B\x45\x08\x50\x8D\x4D" + z + b"\x51", callee, b"\x59\x58\x03\x45" + z + UNFRAME]
    return verdict(code(b"\x08"), code(b"\xFC"))[0]


def exits(shared: bool) -> dict[tuple[int, int], int]:
    """Two functions of ours that atexit gets, paired with the original's by
    the static each clears; shared: both of ours clear the same one."""
    # and dword [a static], 0; ret
    clears = [bytes.fromhex("8325") + d(a) + b"\0" + RET for a in (COUNT, OBJECT)]
    made, exe = MadeUp(RET), MadeUpExe(RET)
    at = [TEXT + 0x800, TEXT + 0x810]
    for a, code in zip(at, clears):
        exe.mem[a - TEXT:a - TEXT + len(code)] = code
    made.exe = exe
    made.image.starts |= set(at)
    made.inside = lambda f: lambda a: f <= a < f + 8  # type: ignore
    ours = types.SimpleNamespace(sections={4: OURS[0], 5: OURS[0] + 0x10}, text=[(OURS[0], OURS[0] + 8), (OURS[0] + 0x10, OURS[0] + 0x18)],
                                 own=[(OURS[0] + 2, (1, 0), 0), (OURS[0] + 0x12, (1, 0 if shared else 4), 0)])
    case = types.SimpleNamespace(orig=made, ours=ours)
    return equivcheck.Case._by_what_they_touch(case, {(4, 0), (5, 0)}, {*at, TEXT + 0x900},  # type: ignore
                                               {(1, 0): OBJECT, (1, 4): COUNT})


def by_value(tables: list[tuple[int, int]]) -> str:
    """The verdict on struct s = method(...), a virtual one that gives back
    the pointer it's given: read through it, or where it points."""
    # sub esp, 8; lea eax, [esp]; push eax; mov eax, [ecx]; call [eax+14h]; mov eax, [eax] or [esp]; add esp, 8; ret
    def code(read: bytes) -> list[bytes | int]:
        return [b"\x83\xEC\x08\x8D\x04\x24\x50\x8B\x01\xFF\x50\x14" + read + b"\x83\xC4\x08", RET]
    with told("vtables", tables):
        return verdict(code(b"\x8B\x00"), code(b"\x8B\x04\x24"))[0]


def takes(code: bytes, methods: frozenset[int] = frozenset()) -> list[int]:
    """What each virtual call of a function takes, in order."""
    f = x86flow.Flow(lambda a, n: code[a:a + n], 0, lambda a: 0 <= a < len(code))
    f.solve(lambda i: None, lambda i: False, lambda disp: methods)
    return [f.takes[k] for k in sorted(f.takes)]


def declared() -> bool:
    """Whether src/'s structs of numbers and extern "C" arguments are read as written."""
    real = equivcheck.SRC
    cached = (equivcheck.plain_structs, equivcheck.source_args)
    with tempfile.TemporaryDirectory() as tmp:
        (Path(tmp) / "a.h").write_text("struct Pair {\n    int a;\n    WORD b;\n};\nstruct Other {\n    Pair *a;\n};\n"
                                       "extern \"C\" int made_up(BYTE a, Pair b, Other *c, Other d);\n")
        equivcheck.SRC = Path(tmp)
        try:
            for f in cached:
                f.cache_clear()
            pair = (0xFFFFFFFF, 0xFFFF)
            return equivcheck.plain_structs() == {"Pair": pair} \
                and equivcheck.source_args() == {"made_up": [1, pair, 4, None]} \
                and equivcheck.mangled("?f@@YAXUPair@@H@Z") == ("X", [pair, 4], "A") \
                and equivcheck.copies_plain("??0Pair@@QAE@ABU0@@Z") and not equivcheck.copies_plain("??0Other@@QAE@ABU0@@Z")
        finally:
            equivcheck.SRC = real
            for f in cached:
                f.cache_clear()


VIRTUAL = b"\x8B\x01\xFF\x50\x14"                          # mov eax, [ecx]; call [eax+14h]
FRAME, UNFRAME = b"\x55\x8B\xEC", b"\x8B\xE5\x5D\xC3"


def cleared(result: int) -> list[bytes | int]:
    """int local[0x5000]; memset(local, 0, sizeof local), by a REP; return result"""
    return [b"\x57\x81\xEC" + d(0x14000) + b"\x8B\xFC\xB9" + d(0x5000) + ZERO + b"\xF3\xAB\x81\xC4" + d(0x14000)
            + b"\x5F\xB8" + d(result), RET]


# for (int i = 0x9000; --i;); return 0: its loop is three bytes long, no REP
SPINS: list[bytes | int] = [b"\xB9" + d(0x9000) + b"\x49\x75\xFD", ZERO, RET]


def through_calls(callee: int) -> MadeUp:
    """int f(int *p) { callee(p); return *p; }"""
    return MadeUp(build([b"\x8B\x44\x24\x04\x50", callee, b"\x59\x8B\x4C\x24\x04\x8B\x01", RET], FUNCTION))


def slot_again(callee: int) -> dict[int, bool]:
    """What's known to be written by void f(int *out, int *p) { *p; callee(&p); *out = 7; }"""
    # mov ecx, [esp+8]; mov ecx, [ecx]; lea eax, [esp+8]; push eax; call; pop ecx; mov eax, [esp+4]; mov [eax], 7
    return MadeUp(build([b"\x8B\x4C\x24\x08\x8B\x09\x8D\x44\x24\x08\x50", callee,
                         b"\x59\x8B\x44\x24\x04\xC7\x00" + d(7), RET], FUNCTION)).writes(FUNCTION, 0)


def callers(after: bytes) -> int | None:
    """What's said of FUNCTION's result with a caller that does this after the call."""
    made = MadeUp(RET)
    exe = MadeUpExe(RET)
    code = call(CALLER, FUNCTION) + after + RET
    exe.mem[CALLER - TEXT:CALLER - TEXT + len(code)] = code
    made.exe = exe
    return made.result_read(FUNCTION)


def hinted(value: int) -> int:
    """In how many of 50 runs of a callee by itself the argument is value,
    once a hint asks for it: without its hints the write of a stream isn't
    seen to stop at the size it's given, and what lies beside a byte written
    was compared with it."""
    real = equivcheck.load_hints
    equivcheck.load_hints = lambda: {FUNCTION: Hints([Hint(re.compile("arg0"), [f"{value:x}"])])}  # type: ignore
    try:
        run = equivcheck.CalleeRun(MadeUp(build([ARG, b"\x8B\xC1", RET], FUNCTION)), FUNCTION)
    finally:
        equivcheck.load_hints = real
    return sum(run.first(Input(k))[1].by_path["arg0"] == value for k in range(50))


def taken_after_branch() -> int:
    """What a virtual call takes whose argument is pushed two blocks before:
    push ebp; mov ebp, esp; push 0; test ecx, ecx; je +2; mov eax, [ecx];
    call [eax+4]; mov esp, ebp; pop ebp; ret."""
    code = b"\x55\x8B\xEC\x6A\x00\x85\xC9\x74\x02\x8B\x01\xFF\x50\x04\x8B\xE5\x5D\xC3"
    f = x86flow.Flow(lambda a, n: code[a:a + n], 0, lambda a: 0 <= a < len(code))
    f.solve(lambda i: None, lambda i: False)
    return f.takes[14]


def taken_under_another() -> int:
    """The same where two of the three pushed stay for the next call, which
    takes them and the result: push ebp; mov ebp, esp; push 1; push 2;
    push 0; mov eax, [ecx]; call [eax+4]; push eax; call a function that
    takes 12; mov esp, ebp; pop ebp; ret."""
    code = b"\x55\x8B\xEC\x6A\x01\x6A\x02\x6A\x00\x8B\x01\xFF\x50\x04\x50\xE8\x00\x01\0\0\x8B\xE5\x5D\xC3"
    f = x86flow.Flow(lambda a, n: code[a:a + n], 0, lambda a: 0 <= a < len(code))
    f.solve(lambda i: 12 if i.raw[0] == 0xE8 else None, lambda i: False)
    return f.takes[14]


# int bits = *(int *)&x (x the argument), so that x isn't known for a float when it's first read; bits pushed
BITS = b"\x8B\x44\x24\x04\x50"
OVER = b"\xD9\xE8\xD8\x1C\x24\xDF\xE0"           # fld1; fcomp [esp]; fnstsw ax: C0 (100h) if 1 < x or x is no number
NOT_UNDER = b"\x25" + d(0x100)                     # and eax, 100h: !(x <= 1)
IS_OVER = b"\x25" + d(0x4500) + b"\x3D" + d(0x100) + b"\x0F\x94\xC0\x0F\xB6\xC0\xC1\xE0\x08"     # x > 1, as 100h


def is_int(offset: int, n: int) -> bytes:
    """eax = *(int *)(arg1 + offset) == n, once BITS is pushed"""
    return b"\x8B\x4C\x24\x0C\x33\xC0\x83\x79" + bytes([offset, n & 0xFF]) + b"\x0F\x94\xC0"


def no_number() -> list[tuple[str, bool]]:
    """What a value that is no number excuses, and what it mustn't: planted
    differences that come with one, and aren't its doing."""
    def v(a: bytes, b: bytes) -> str:
        return verdict([a + POP, RET], [b + POP, RET])[0]
    keep = b"\xA3" + d(COUNT)                       # what's in eax into a variable
    fld = b"\x8B\x4C\x24\x0C\x8B\x41\x04\xD9\x41\x04\xD9\x59\x08"      # arg1->b = arg1->a, as floats, after a look at it
    # fld [esp]; fldz; fcompp; fnstsw ax; and eax, 100h: x > 0, or no number
    sign = b"\xD9\x04\x24\xD9\xEE\xDE\xD9\xDF\xE0\x25"
    # x - x, which is none for infinity (compared with here, so that it's tried)
    inf = b"\x81\x3C\x24" + d(0x7F800000) + b"\xD9\x04\x24\xD8\x24\x24\xD9\xEE\xDE\xD9\xDF\xE0"
    # x / x: fld [esp]; fdiv [esp]; fldz; fcompp; fnstsw ax
    ratio = b"\xD9\x04\x24\xD8\x34\x24\xD9\xEE\xDE\xD9\xDF\xE0"
    # x > 1e20: push 1e20; fld [esp + 4]; fcomp [esp]; fnstsw ax; pop ecx; and eax, 4500h
    far = b"\x68" + d(0x60AD78EC) + b"\xD9\x44\x24\x04\xD8\x1C\x24\xDF\xE0\x59\x25" + d(0x4500)
    double = b"\x8B\x4C\x24\x08\x8B\x41\x04\x50\x8B\x01\x50\xD9\xE8\xDC\x1C\x24\xDF\xE0"     # 1 against a double copied
    return [
        ("two comparisons that differ only for what is no number", v(BITS + OVER + NOT_UNDER, BITS + OVER + IS_OVER)
         == "agrees, but"),
        ("so for a double's", verdict([BITS + double + NOT_UNDER + b"\x83\xC4\x0C", RET],
                                      [BITS + double + IS_OVER + b"\x83\xC4\x0C", RET])[0] == "agrees, but"),
        ("a small negative integer looks like one, and isn't", v(BITS + is_int(4, -5), BITS + is_int(4, -6))
         == "disagrees"),
        ("nor where a float beside it is one", v(BITS + OVER + NOT_UNDER + keep + is_int(4, -5),
                                                 BITS + OVER + IS_OVER + keep + is_int(4, -6)) == "disagrees"),
        ("nor where it's copied as a float too", v(BITS + fld + is_int(4, -5), BITS + fld + is_int(4, -6))
         == "disagrees"),
        ("another number compared after it", v(BITS + OVER + NOT_UNDER + keep + is_int(4, 5),
                                               BITS + OVER + IS_OVER + keep + is_int(4, 6)) == "disagrees"),
        # !(x <= 0) against x is no number: the same for that, and not for numbers over 0
        ("one that's wrong for some numbers besides", v(BITS + sign + d(0x100), BITS + sign + d(0x400)) == "disagrees"),
        ("one worked out from numbers: 0 / 0", v(BITS + ratio + NOT_UNDER, BITS + ratio + IS_OVER) == "agrees, but"),
        ("one worked out from what's no number yet", v(BITS + inf + NOT_UNDER, BITS + inf + IS_OVER) == "agrees, but"),
        ("a number far off isn't one", v(BITS + far + b"\x0F\x94\xC0", BITS + far + ZERO) == "disagrees"),
        ("a call left out where one is", v(BITS + OVER + NOT_UNDER + b"\x74\x05" + call(FUNCTION + 0x13, STORE),
                                           BITS + OVER + NOT_UNDER + b"\x74\x05" + b"\x90" * 5) == "disagrees"),
    ]


def quiet_ones() -> bool:
    """Which callees are taken to store nothing, those of the made-up program
    and some that store in another way."""
    made = MadeUp(RET)
    stores = [b"\xFF\x00",                         # inc [eax]
              b"\x8F\x00", b"\x87\x08", b"\xAB",     # pop [eax]; xchg [eax], ecx; stosd
              b"\xF3\xA5", b"\xD9\x18",              # rep movsd; fstp [eax]
              b"\x0F\x94\x00", b"\xFF\x10",          # sete [eax]; call [eax]
              b"\x55\x8B\xEC\x8B\x6D\x08\x89\x45\x04\x5D",    # push ebp; mov ebp, esp; mov ebp, [ebp+8]; mov [ebp+4], eax; pop ebp
              b"\x89\x44\x8C\x04"]                   # mov [esp+ecx*4+4], eax
    reads = [b"\x3B\x00", b"\xFF\x30\x59", b"\xD8\x00", b"\x55\x8B\xEC\x51\x89\x45\xFC\xC9"]
    return all(made.quiet(a) for a in (READS, TAKES, PASSES, IDLE, WORDS, EACH, GIVES)) \
        and not any(made.quiet(a) for a in (STORE, SETS, HALF, CHECKS, SOMETIMES, KEPT, AGAIN, LOADS, 0)) \
        and not any(MadeUp(x + RET).quiet(FUNCTION) for x in stores) and all(MadeUp(x + RET).quiet(FUNCTION) for x in reads)


def loaded_late(callee: int) -> str:
    """The verdict on a field that ours loads after a call, not before it."""
    load = b"\x8B\x4C\x24\x04\x8B\x59\x04"             # mov ecx, [esp+4]; mov ebx, [ecx+4]
    return verdict([load + b"\x6A\x01", callee, POP + b"\x8B\xC3", RET], [b"\x6A\x01", callee, POP + load + b"\x8B\xC3", RET])[0]


def windows_clock(at: int) -> str:
    """The verdict on a field that ours loads after Windows was asked to put
    the time at that offset of the same object, not before it."""
    load = b"\x8B\x4C\x24\x04\x8B\x59\x04"             # mov ecx, [esp+4]; mov ebx, [ecx+4]
    ask = b"\x8B\x4C\x24\x04\x83\xC1" + bytes([at]) + b"\x51\xFF\x15" + d(LOADS)       # f(arg0 + at)
    with mock.patch.object(MadeUp, "clock", True):
        return verdict([load + ask + b"\x8B\xC3", RET], [ask + load + b"\x8B\xC3", RET])[0]


def kept_told(ours_late: bool) -> str:
    """What's told of a field that one of the two loads again after a call."""
    load = b"\x8B\x4C\x24\x04\x8B\x59\x04"
    early: list[bytes | int] = [load + b"\x6A\x01", STORE, POP + b"\x8B\xC3", RET]
    late: list[bytes | int] = [b"\x6A\x01", STORE, POP + load + b"\x8B\xC3", RET]
    return verdict(early, late)[1] if ours_late else verdict(late, early)[1]


def other_sweeps() -> list[tuple[str, bool]]:
    """Another seed gives other inputs, and either side may lead."""
    code: list[bytes | int] = [b"\x33\xC0\x81\x7C\x24\x04" + d(1000) + b"\x7C\x01\x40", RET]      # arg0 >= 1000
    wrong: list[bytes | int] = [b"\x33\xC0\x81\x7C\x24\x04" + d(1001) + b"\x7C\x01\x40", RET]
    seeds, verdicts = [], []
    was = equivcheck.SEED, equivcheck.LEAD, equivcheck.CHANGING
    try:
        for equivcheck.SEED, equivcheck.LEAD, equivcheck.CHANGING in ((0, 0, 0), (0, 0, 0), (1, 0, 0), (2, 1, 30)):
            for ours in (code, wrong):
                settled: list[tuple[equivcheck.Case, equivcheck.Search]] = []
                r = equivcheck.examine(MadeUp(build(code, FUNCTION)), FUNCTION, "made_up", "equiv", Path("none"), 200, settled,
                                       loaded=MadeUpOurs(build(ours, OURS[0] + 0x1000), b"", None))
                verdicts.append(r.verdict)
                if ours is code:
                    seeds.append(({i.seed for i in settled[0][1].corpus}, r.runs))
    finally:
        equivcheck.SEED, equivcheck.LEAD, equivcheck.CHANGING = was
    return [("the same seed gives the same inputs", seeds[0] == seeds[1]),
            ("another gives others", not seeds[0][0] & seeds[2][0]),
            ("more inputs whose calls change memory are asked for", seeds[3][1] >= seeds[2][1] + 30),
            ("whatever the seed and the side that leads, the verdict", verdicts == ["agrees", "disagrees"] * 4)]


def same_call(before: list[bytes | int], ours: list[bytes | int], change: int = 0) -> bool:
    """Whether a function gives back the same on one input with a call more
    before it, that ours has inline or somewhere else."""
    case = equivcheck.Case(MadeUp(build([*before, *ours], FUNCTION)), FUNCTION, "made_up", Path("none"),
                           loaded=MadeUpOurs(build(ours, OURS[0] + 0x1000), b"", None))
    try:
        alike = []
        for seed in range(20):
            o, w, _ = case.first(Input(seed, change=change))
            alike.append(o.regs["eax"] == case._go(case.two, w).regs["eax"])
        return all(alike)
    finally:
        case.close()


def kept_for_others() -> bool:
    """What one process finds of a callee is what the next one takes, from the directory it's kept in."""
    with tempfile.TemporaryDirectory() as at:
        first, second, other = MadeUp(RET), MadeUp(RET), MadeUp(RET)
        first.kept = second.kept = Path(at)
        with mock.patch.object(equivcheck, "answers", lambda: {HALF: (0,)}):
            found = [first.through(c, 0) for c in (PASSES, HALF)]
        with mock.patch.object(MadeUp, "_watch", side_effect=AssertionError):
            again = [second.through(c, 0) for c in (PASSES, HALF)]
        # (that PASSES calls TAKES was found on the way: not kept)
        return found == again and found[0] == other.through(PASSES, 0) and found[1].known and found[1].full \
            and sorted(p.name for p in Path(at).iterdir()) == [f"{c:08x}" for c in sorted((PASSES, HALF))]


def beside_answer(callee: int) -> str:
    """The verdict on a local that nothing sets, behind one that a call is
    given: 8 bytes behind it in ours and 4 in the original."""
    def code(k: int) -> list[bytes | int]:      # sub esp, 12; lea eax, [esp + 8 - k]; push eax; g; pop ecx; mov eax, [esp + 8]; add esp, 12
        return [b"\x83\xEC\x0C\x8D\x44\x24" + bytes([8 - k]) + b"\x50", callee, POP + b"\x8B\x44\x24\x08\x83\xC4\x0C", RET]
    return verdict(code(4), code(8))[0]


def always(ours: int) -> str:
    """The verdict on arg0 == 7, where a hint says it's never another, and
    ours compares with something else."""
    def code(n: int) -> bytes:
        return b"\x33\xC0\x83\x7C\x24\x04" + bytes([n]) + b"\x0F\x94\xC0" + RET
    with told("load_hints", {FUNCTION: Hints([Hint(re.compile("arg0"), ["7"], True)])}):
        return verdict([code(7)], [code(ours)])[0]


def never_other() -> bool:
    """A cell that never has another value isn't steered to one, nor is it
    one seed in five that doesn't follow the hint."""
    layout = emu.Layout()
    layout.hints = [Hint(re.compile("arg0"), ["7"], True), Hint(re.compile("arg1"), ["7"])]
    image, key = MadeUp(RET).image, (emu.CELL, emu.TOP + 4, 0)
    got = [{emu.World(layout, image, Input(k, set={key: 9} if k % 2 else {})).value(key, (emu.ARGS, a)) for k in range(50)} for a in (0, 1)]
    return got[0] == {7} and len(got[1]) > 2


def sized_hint(callee: int, bytes_: int) -> str:
    """The verdict on a local's upper half, where a hint says how many bytes
    the callee is given there."""
    with told("load_hints", {FUNCTION: Hints(sizes={callee: {0: bytes_}})}):
        return verdict(local(callee, 0x1000003), local(callee, 0x2000003))[0]


def sized_answer(bytes_: int) -> str:
    """The verdict on a local that nothing sets, behind one that a virtual
    method is given, which a hint says how many bytes it writes."""
    def code(k: int) -> list[bytes | int]:      # sub esp, 12; mov ecx, [esp + 16]; mov edx, [ecx]; lea eax, [esp + 8 - k]; push eax; call [edx]; mov eax, [esp + 8]; add esp, 12
        return [b"\x83\xEC\x0C\x8B\x4C\x24\x10\x8B\x11\x8D\x44\x24" + bytes([8 - k]) + b"\x50\xFF\x12\x8B\x44\x24\x08\x83\xC4\x0C", RET]
    with told("load_hints", {FUNCTION: Hints(sizes={"[[arg0+0]+0]": {0: bytes_}})}):
        return verdict(code(4), code(8))[0]


def character(n: int, name: str) -> str:
    """The verdict on a call with 1000041h in the original and n in ours, of
    a function by that name."""
    with mock.patch.object(MadeUpExe, "name", lambda self, a: name if a == READS else f"FUN_{a:08x}"):
        return verdict([b"\x68" + d(0x1000041), READS, POP, ZERO, RET], [b"\x68" + d(n), READS, POP, ZERO, RET])[0]


def main() -> int:
    bad = 0
    for what, original, ours, agree, literal in CASES:
        got, why = verdict(original, ours, literal or b"\0")
        if (got == "agrees") != agree or got == "not run":
            print(f"equivcheck-test: {what}: {got} ({why})")
            bad += 1
    more = [("a callee that always writes its output is known to", MadeUp(RET).writes(SETS, 0) == {0: True}),
            ("one that only sometimes does isn't",
             MadeUp(b"\x83\x7C\x24\x08\x05\x74\x0A\x8B\x44\x24\x04\xC7\x00" + d(7) + b"\xC3").writes(FUNCTION, 0)
             == {0: False}),
            ("a caller that uses the result is found, one that doesn't isn't taken for it",
             bool(callers(b"\x50\xE8" + d(READS - CALLER - 11))) and callers(ZERO) == 0),
            ("the last bits of a number's rounding are only a hint",
             verdict([b"\xC7\x41\x04" + d(0x3F800000), RET], [b"\xC7\x41\x04" + d(0x3F800001), RET])[0]
             == "agrees, but"),
            ("but not a byte stored in what may be one",       # mov dword [ecx+4], 1.0; mov byte [ecx+4], 1 or 2
             verdict([b"\xC7\x41\x04" + d(0x3F800000) + b"\xC6\x41\x04\x01", RET],
                     [b"\xC7\x41\x04" + d(0x3F800000) + b"\xC6\x41\x04\x02", RET])[0] == "disagrees"),
            ("so is ecx where a function's address in a field is called",
             verdict([b"\x8B\x41\x14\xFF\xD0", RET], [b"\x8B\x41\x14\x33\xC9\xFF\xD0", RET])[0]
             == "agrees, but"),
            ("or one that a function gave back",
             verdict([b"\x6A\x01", READS, POP, b"\xB9" + d(5) + b"\xFF\xD0", RET], [b"\x6A\x01", READS, POP, b"\x33\xC9\xFF\xD0", RET])[0]
             in ("agrees", "agrees, but")),
            ("but not where it's a virtual one's",
             verdict([b"\x8B\x01\xFF\x50\x14", RET], [b"\x8B\x01\x33\xC9\xFF\x50\x14", RET])[0]
             == "disagrees"),
            ("an argument pushed before a branch is the call's after it", taken_after_branch() == 4),
            ("what a known call takes wasn't the one's before it", taken_under_another() == 4),
            ("a method's own number is taken before a guess",
             takes(FRAME + b"\x6A\0\x6A\0" + VIRTUAL + UNFRAME, frozenset({4})) == [4]),
            ("but not against what the function's stack says",
             takes(b"\x6A\0\x6A\0" + VIRTUAL + b"\xC3", frozenset({4})) == [8]),
            ("what most calls through a slot take is the guess for the others",
             takes(FRAME + (b"\x6A\0" + VIRTUAL) * 2 + b"\x6A\0\x6A\0" + VIRTUAL + UNFRAME) == [4, 4, 4]),
            ("two small negative numbers aren't one that isn't a number",
             verdict([b"\xC7\x41\x04" + d(-1), RET], [b"\xC7\x41\x04" + d(-2), RET])[0] == "disagrees"),
            ("nor is the next integer a rounding",
             verdict([b"\xC7\x41\x04" + d(7), RET], [b"\xC7\x41\x04" + d(8), RET])[0] == "disagrees"),
            ("a dword's upper bytes are a hint where the callee reads the lower ones",
             verdict(local(WORDS, 0x1000003), local(WORDS, 0x2000003))[0] == "agrees, but"),
            ("and count where it reads them", verdict(local(SELDOM, 0x1000003), local(SELDOM, 0x2000003))[0]
             == "disagrees"),
            ("a local that a call before may have written is a hint", after(SOMETIMES) == "agrees, but"),
            ("a class of three words leaves half a dword as it was",
             equivcheck.mangled("?f@@YGXVType_004127b0@@@Z") == ("X", [(0xFFFFFFFF, 0xFFFF)], "G")),
            ("a number compared with a function's address isn't called as one but where both stop", called_below() == "agrees"),
            ("COM's object is pushed: what's pushed is taken, not what the game's methods there take",
             # mov eax, [ebp+8]; push 0; push 10h; mov ecx, [eax]; push eax; call [ecx+24h]
             takes(FRAME + b"\x8B\x45\x08\x6A\0\x6A\x10\x8B\x08\x50\xFF\x51\x24" + UNFRAME, frozenset({0, 4, 8})) == [12]),
            ("and so where ecx is what holds it",        # mov ecx, [ebp+8]; push 0; push 10h; mov edx, [ecx]; push ecx; call [edx+24h]
             takes(FRAME + b"\x8B\x4D\x08\x6A\0\x6A\x10\x8B\x11\x51\xFF\x52\x24" + UNFRAME, frozenset({0, 4, 8})) == [12]),
            ("unless ecx is given it too",      # mov edx, [eax]; mov ecx, eax; push eax; call [edx+24h]
             takes(FRAME + b"\x8B\x45\x08\x6A\0\x6A\x10\x8B\x10\x8B\xC8\x50\xFF\x52\x24" + UNFRAME,
                   frozenset({0, 4, 8})) == [8]),
            ("another ecx is a hint where a method there takes the object pushed, and doesn't read ecx",
             leftover([(METHODS, 6)]) == "agrees, but; disagrees"),
            ("a function's call to itself", (recursive(7), recursive(8)) == ("agrees", "disagrees")),
            ("what an import leaves, by its name", (import_leaves(7), import_leaves(8)) == ("disagrees", "agrees")),
            ("all of a structure that Windows fills in", (filled(True), filled(False)) == ("agrees", "disagrees")),
            ("no number that's read is a place in the frame", (set_to(0x2F3BFFD7), set_to(0x1234)) == (0xBFFD7, 0x1234)),
            ("what atexit gets is paired by the statics it clears",
             (exits(False), exits(True)) == ({(4, 0): TEXT + 0x810, (5, 0): TEXT + 0x800}, {})),
            ("unless the callee writes there: its slot may be used again", reused(SOMETIMES).startswith("agrees")),
            ("a parameter that's read and passed on isn't an output, stored to or not", at_least(b"\x7D") == "agrees"),
            ("a call that only ours has, where no run comes", never() == "agrees, but"),       # xor eax, eax; jnz
            ("a block no state leads to isn't counted",
             verdict([ZERO + b"\x75\x01" + RET, SETS, RET], [ZERO + b"\x75\x01" + RET, b"\x90" * 5, RET])[0] == "agrees"),
            # mov eax, [ecx+8]; test eax, eax; je +7; mov [ecx+8], 0; cmp [ecx+8], 0; je +1; nop; ret
            ("a field that was null or has just been set to it",
             dead(b"\x8B\x41\x08\x85\xC0\x74\x07\xC7\x41\x08" + d(0) + b"\x83\x79\x08\0\x74\x01\x90\xC3") == [0x14]),
            ("but not with a call between, or a store through another pointer",
             [dead(b"\xC7\x41\x08" + d(0) + x + b"\x83\x79\x08\0\x74\x01\x90\xC3")
              for x in (b"\xE8" + d(0x400), b"\x89\x02", b"\x89\x41\x04")] == [[], [], [0x10]]),
            ("a jump table ends where the next one starts", two_tables() == [[0, 2], [4, 6, 8]]),
            # xor eax, eax; next: inc eax; cmp eax, 5; jl next; cmp eax, 5; jge +1; nop; ret
            ("a loop's counter after it", dead(b"\x33\xC0\x40\x83\xF8\x05\x7C\xFA\x83\xF8\x05\x7D\x01\x90\xC3") == [0xD]),
            ("a counter that's still changing is no number", dead(b"\x33\xC0\x40\x3B\xC2\x7C\xFB\x83\xF8\x05\x74\x01\x90\xC3") == []),
            ("where both use a null pointer, what they did before is compared",
             (null_way(b"\x6A\x05")[0], null_way(b"\x6A\x06")[0]) == ("agrees", "disagrees")),
            ("a block no run comes to, beside the original's",
             "only" not in (same := side_by_side(7)) and "the same in" in same),
            ("and with another number in ours", "only the original has: 7" in (other := side_by_side(8))
             and "runs differ" in other),
            ("a result's upper half", (upper_half(5), upper_half(6)) == ("agrees", "disagrees")),
            ("and what a call returns there", (upper_half(5, True), upper_half(6, True)) == ("agrees", "disagrees")),
            ("a way no run takes between blocks that runs come to", turned(b"") == ("agrees", "0>14|0>14")),
            ("what two runs both didn't take, or an older one doesn't say",
             [equivcheck.both(*x) for x in (("10-30,50|5>9", "20-60,70>80|5-7"), ("1>2|-", "1>2,3>4|-"), ("10,?|-", "10,5>6|-"),
                                            ("10,?|-", "10-20|-"))]
             == ["20-30,50|5>9", "1>2|-", "10,5>6|-", "10,?|-"]),
            ("an object of 300 KB", (far(0x52068), far(0x5206C)) == ("agrees", "disagrees")),
            ("a string's length is asked of a string",        # push [esp+4]; call lstrlen; ret
             verdict([b"\xFF\x74\x24\x04\xE8" + d(emu.COMPUTED["lstrlenA"][0] - FUNCTION - 9), RET],
                     [b"\xFF\x74\x24\x04\xE8" + d(emu.COMPUTED["lstrlenA"][0] - OURS[0] - 0x1009), RET])[0] == "agrees"),
            ("a division by what's read",                     # mov ecx, [esp+4]; mov eax, 100; cdq; idiv ecx; ret
             [verdict([ARG + b"\xB8" + d(100) + b"\x99\xF7\xF9" + RET], [ARG + b"\xB8" + d(n) + b"\x99\xF7\xF9" + RET])[0]
              for n in (100, 101)] == ["agrees", "disagrees"]),
            ("edx from before a call that leaves it alone",   # mov edx, 5; g; mov [count], edx; xor eax, eax; ret
             [verdict([b"\xBA" + d(5), IDLE, b"\x89\x15" + d(COUNT) + ZERO + RET],
                      [b"\xBA" + d(n), IDLE, b"\x89\x15" + d(COUNT) + ZERO + RET])[0] for n in (5, 6)]
             == ["agrees", "disagrees"]),
            ("blocks once read are read, while it's the same code", rows_read()),
            ("one that both have there", never(both=True) == "agrees, part"),
            ("a callee that there's no time to read isn't known whole", in_time(30.0) and not in_time(-1000.0)),
            ("but not what's worked out from it", after(SOMETIMES, b"\xFF\x04\x24") == "disagrees"),     # inc [esp]
            ("nor if that call never writes", after(IDLE) == "disagrees"),
            ("a listed function's answer isn't compared before it", answer(HALF) == "agrees"),
            ("one that isn't listed", answer(HALF, False) != "agrees"),
            ("nor one that's seen to read it", answer(CHECKS) == "disagrees"),
            ("one that's listed to take a size gets no more than that", beyond(SELDOM, 1, "sized", {(SELDOM, 0)}) == "agrees"),
            ("one that isn't", beyond(SELDOM, 1, "sized", set()) == "disagrees"),
            ("nor one that takes a number of dwords", beyond(EACH, 1, "counted", {EACH: (0, 1)}) == "agrees"),
            ("the dwords it does get count", beyond(EACH, 2, "counted", {EACH: (0, 1)}) == "disagrees"),
            ("what lies behind a struct isn't the callee's", rect(HALF) == "agrees"),
            ("unless it reads on", rect(EACH) == "disagrees"),
            ("a struct returned by a virtual call is where its pointer says",
             by_value([(METHODS, 6)]).startswith("agrees")),
            ("if a method there does that", by_value([]) == "disagrees"),
            ("an argument too many isn't guessed away",      # ours pushes 5 and 6 where the original pushes 6
             verdict([FRAME + b"\x6A\x06" + VIRTUAL + UNFRAME], [FRAME + b"\x6A\x05\x6A\x06" + VIRTUAL + UNFRAME])[0]
             == "disagrees"),
            ("a copy that runs far with a made-up length isn't known to write anything",
             # push edi; mov edi, [esp+8]; mov ecx, [esp+12]; shl ecx, 9; rep stosd; pop edi; ret
             MadeUp(b"\x57\x8B\x7C\x24\x08\x8B\x4C\x24\x0C\xC1\xE1\x09\xF3\xAB\x5F\xC3").writes(FUNCTION, 0) == {}),
            ("a callee's first look at its argument counts, whatever writes there after",
             MadeUp(RET).through(AGAIN, 0).reads == {0}),
            ("src/'s structs and arguments are as wide as they're declared", declared()),
            ("a struct's unused half doesn't count",
             equivcheck.masks_of([(0xFFFFFFFF, 0xFFFF), 4], False) == {0: 0xFFFFFFFF, 1: 0xFFFF, 2: 0xFFFFFFFF}),
            ("a callee's hint is used when it's run by itself", 30 < hinted(0x1234567) < 50),
            ("a callee's result is src/'s by our symbol, not by the address in this game", result_of("_FUN_first") == "X"),
            ("a hint of a function is always followed", hinted(IDLE) == 50),
            ("a string loaded is no longer than its room",      # push 4; push ecx; push 1; push 0; call; return n >= 4
             verdict([b"\x6A\x04\x51\x6A\x01\x6A\0\xFF\x15" + d(LOADS) + b"\x83\xF8\x04\x1B\xC0\x40", RET],
                     [b"\x6A\x04\x51\x6A\x01\x6A\0\xFF\x15" + d(LOADS), ZERO, RET])[0].startswith("agrees")),
            ("what another callee has written there for it isn't what was there",
             [through_calls(c).through(FUNCTION, 0).reads for c in (SETS, SELDOM)] == [set(), {0}]),
            ("an argument's slot used again leaves the other arguments known",
             [slot_again(c) for c in (SETS, READS)] == [{0: True}] * 2),
            ("what a hint says a callee only writes isn't compared before the call", output(HALF, True) == "agrees"),
            ("a hint that it's written doesn't say that it isn't read", output(HALF, False) != "agrees"),
            ("a virtual callee's hint goes by its path", output_of_virtual("[[ecx+0]+14]") == "agrees"),
            ("or by its slot, for any object's", output_of_virtual("[*+14]") == "agrees"),
            ("and another slot's isn't taken for it", output_of_virtual("[*+18]") == output_of_virtual("") != "agrees"),
            ("nor is a hint believed that says so of what the callee does read", output(CHECKS, True) == "disagrees"),
            ("a REP over 0x5000 dwords ends", verdict(cleared(0), cleared(0))[0] == "agrees"),
            ("and what comes after it is compared", verdict(cleared(0), cleared(1))[0] == "disagrees"),
            ("a short loop's steps count whole", verdict(SPINS, SPINS)[0] == "not run"),
            ("a read across the end of what's mapped stops the run, not the tool",
             verdict(PAST, PAST)[0].startswith("agrees")),
            ("a number that differs in its last bits is said to, not passed",
             (v := verdict(gives(0x3F8CCCCD), gives(0x3F8CCCCE)))[0] == "agrees, but" and "last bits" in v[1]),
            # push [ebx+4], push [ebx+8]: 0x674fb0 passed another object's element, as a field of this one
            ("another field passed counts where only made-up calls lead to it",
             verdict(past_stop(3, b"\xFF\x73\x04"), past_stop(3, b"\xFF\x73\x08"))[0] == "disagrees"),
            ("a local that they may have written, against what it was before, is a hint",        # push eax, push 3
             verdict(past_stop(3, b"\x50\x90"), past_stop(3, b"\x6A\x03"))[0] == "agrees, but"),
            ("but not one more than what they left there",      # push eax; inc eax, push eax
             verdict(past_stop(3, b"\x50\x90"), past_stop(3, b"\x40\x50"))[0] == "disagrees"),
            ("what gives back the place it was told has made something there",
             (made_in(KEPT, True), made_in(HALF, True), made_in(HALF, False)) == ("agrees", "agrees", "agrees, but")),
            ("one that differs by more disagrees", verdict(gives(0x3F8CCCCD), gives(0x3F8CCD00))[0] == "disagrees"),
            ("what's found of a callee is kept for the next process", kept_for_others()),
            ("a local that nothing sets isn't an answer of the call given the one before it", beside_answer(SETS) == "agrees"),
            ("unless all of the callee isn't known", beside_answer(KEPT) == "disagrees"),
            ("nor of a virtual method's, where a hint says how much it writes", sized_answer(4) == "agrees"),
            ("which is no less than that", sized_answer(16) == "disagrees"),
            ("a callee that stores nothing is told from its code", quiet_ones()),
            ("no field changes across a call of one", loaded_late(IDLE) == "agrees"),
            ("but it may across another's", loaded_late(STORE) == "agrees, but"),
            ("nor does the clock's change it",       # push [esp+4]; f(where it's put): a field, or another object
             [windows_clock(k) for k in (0x40, 4)] == ["agrees", "agrees, but"]),
            ("who loads it late is told", "only ours loads [arg0+4] again after" in kept_told(True)),
            ("either way", "only the original loads [arg0+4] again after" in kept_told(False)),
            ("a call's result goes by its callee, whatever others are called before it",
             same_call([b"\x6A\x01", IDLE, POP], [b"\x6A\x02", READS, POP, RET])),
            ("and by how many calls of that one came before", not same_call([b"\x6A\x01", READS, POP], [b"\x6A\x02", READS, POP, RET])),
            ("so does what a call changes in memory",        # g(2); return count
             same_call([b"\x6A\x01", IDLE, POP], [b"\x6A\x02", STORE, POP + b"\xA1" + d(COUNT), RET], 1)),
            *other_sweeps(),
            ("a hint that a cell never has another value", never_other()),
            ("hides nothing at that value", (always(7), always(8)) == ("agrees", "disagrees")),
            ("a hint of what size a callee is given", sized_hint(HALF, 2) == "agrees"),
            ("counts what lies within it", sized_hint(HALF, 4) != "agrees"),
            ("and isn't believed where the callee reads on", sized_hint(SELDOM, 2) == "disagrees"),
            ("a wide character is 16 bits", [character(n, name) for n, name in ((0x2000041, "towlower"), (0x1000042, "towlower"),
                                                                                 (0x2000041, "f"))]
             == ["agrees", "disagrees", "disagrees"]),
            *no_number()]
    for what, right in more:
        if not right:
            print(f"equivcheck-test: {what}: no")
            bad += 1
    n = len(CASES) + len(more)
    print(f"equivcheck-test: {n - bad} of {n} cases as they should be")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
