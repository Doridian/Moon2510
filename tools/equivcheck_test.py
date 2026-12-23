#!/usr/bin/env python3
"""tools/equivcheck.py on small made-up functions (make equivcheck-test):
what must agree and what must not, each case one the tool once got wrong or
one it's for. It needs the tools' venv, but neither the game nor VC6."""
from __future__ import annotations

import os
import re
import struct
import sys
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import equivcheck  # noqa: E402
import x86flow  # noqa: E402
from emu import OURS, Hint, Hints, Image, Input  # noqa: E402

TEXT = 0x00401000
FIXED = 0x0072B000
DATA = 0x00740000
WORD = DATA + 0x10          # four letters, and the zero after them
OTHER = DATA + 0x20         # other letters
COUNT = DATA + 0x30         # a variable: STORE writes it
MADE = DATA + 0x40          # a pointer to KEEPS
TABLE = DATA + 0x70         # two numbers
OBJECT = DATA + 0x80        # zero, never stored to directly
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
END = TEXT + 0x2A0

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
        self.mem = bytearray(b"\xCC" * 0x1000 + b"\0" * (DATA + 0x100 - TEXT - 0x1000))
        for a, b in [*code.items(), (WORD, b"<l4>"), (OTHER, b"tran"), (COUNT, d(5)), (MADE, d(KEEPS)),
                     (TABLE, d(1) + d(2))]:
            self.mem[a - TEXT:a - TEXT + len(b)] = b
        # something refers to each, or the data isn't cut into pieces
        refs = b"".join(b"\x68" + d(a) for a in (WORD, OTHER, COUNT, MADE, DATA + 0x50, EMPTY, EMPTY + 4, TABLE, TABLE + 8, OBJECT, OBJECT + 4,
                                                OBJECT + 8)) + b"\xBF" + d(EMPTY) + b"\xF2\xAE"
        self.mem[0x800:0x800 + len(refs)] = refs
        self.sizes = {a: len(b) for a, b in code.items()} | {END: 1}

    def read(self, addr: int, size: int) -> bytes:
        o = addr - TEXT
        return bytes(self.mem[o:o + size]) if o >= 0 else b""

    def name(self, addr: int) -> str:
        return f"FUN_{addr:08x}"


class MadeUp(equivcheck.Original):
    def __init__(self, function: bytes) -> None:
        self.exe = MadeUpExe(function)
        self.imports, self.named, self.takes_of_import = {}, {}, {}
        self.takes_of_pointer: dict[int, int] = {}
        self.text = (TEXT, TEXT + 0x1000)
        self.starts = sorted(self.exe.sizes)
        data = (DATA, DATA + 0x100)
        self.image = Image(self.exe.read, self.text, (FIXED, FIXED + 0x1000), data, {},
                           equivcheck.variables(self.exe.read(TEXT, 0x1000), self.exe.read(DATA, 0x100), DATA,
                                                TEXT, self.starts),
                           frozenset(self.starts))
        self.run, self.regions = set(), []
        self._flows, self._callees, self._through = {}, {}, {}


class MadeUpOurs(equivcheck.Loaded):
    def __init__(self, function: bytes, literal: bytes, static: int | None = None) -> None:
        self.symbol = "_made_up"
        self.symbols = {}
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


def cleared(result: int) -> list[bytes | int]:
    """int local[0x5000]; memset(local, 0, sizeof local), by a REP; return result"""
    return [b"\x57\x81\xEC" + d(0x14000) + b"\x8B\xFC\xB9" + d(0x5000) + ZERO + b"\xF3\xAB\x81\xC4" + d(0x14000)
            + b"\x5F\xB8" + d(result), RET]


# for (int i = 0x9000; --i;); return 0: its loop is three bytes long, no REP
SPINS: list[bytes | int] = [b"\xB9" + d(0x9000) + b"\x49\x75\xFD", ZERO, RET]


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
            ("so is ecx where a function's address in a field is called",
             verdict([b"\x8B\x41\x14\xFF\xD0", RET], [b"\x8B\x41\x14\x33\xC9\xFF\xD0", RET])[0]
             == "agrees, but"),
            ("but not where it's a virtual one's",
             verdict([b"\x8B\x01\xFF\x50\x14", RET], [b"\x8B\x01\x33\xC9\xFF\x50\x14", RET])[0]
             == "disagrees"),
            ("an argument pushed before a branch is the call's after it", taken_after_branch() == 4),
            ("what a known call takes wasn't the one's before it", taken_under_another() == 4),
            ("a struct's unused half doesn't count",
             equivcheck.masks_of([(0xFFFFFFFF, 0xFFFF), 4], False) == {0: 0xFFFFFFFF, 1: 0xFFFF, 2: 0xFFFFFFFF}),
            ("a callee's hint is used when it's run by itself", 30 < hinted(0x1234567) < 50),
            ("what a hint says a callee only writes isn't compared before the call", output(HALF, True) == "agrees"),
            ("a hint that it's written doesn't say that it isn't read", output(HALF, False) != "agrees"),
            ("nor is a hint believed that says so of what the callee does read", output(CHECKS, True) == "disagrees"),
            ("a REP over 0x5000 dwords ends", verdict(cleared(0), cleared(0))[0] == "agrees"),
            ("and what comes after it is compared", verdict(cleared(0), cleared(1))[0] == "disagrees"),
            ("a short loop's steps count whole", verdict(SPINS, SPINS)[0] == "not run")]
    for what, right in more:
        if not right:
            print(f"equivcheck-test: {what}: no")
            bad += 1
    n = len(CASES) + len(more)
    print(f"equivcheck-test: {n - bad} of {n} cases as they should be")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
