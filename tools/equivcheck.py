#!/usr/bin/env python3
"""Our functions run beside the original's, on the same made-up states, and
what each does compared (make equivcheck, docs/HOOK.md "Running both").

  equivcheck.py                     every equiv and fix row of config/hooks.tsv
  equivcheck.py NAME|ADDRESS ...    these functions, whatever their status
  equivcheck.py --obj part          every function of build/hook/obj/src/part.obj
  equivcheck.py --status match --sample 200    200 of the match rows
  equivcheck.py --break N ...       instead, break each function's bytes N
                                    ways and count how many are noticed

It needs orig/, build/map/ and make hook's objects (make objects' do). Results: one line a
function in build/equivcheck/results.tsv, and the disagreements' details in
build/equivcheck/ADDRESS.txt.
"""
from __future__ import annotations

import argparse
import bisect
import concurrent.futures
import dataclasses
import functools
import hashlib
import os
import pickle
import re
import shutil
import struct
import sys
import time
from collections import Counter
from collections.abc import Callable, Iterable, Iterator
from dataclasses import dataclass, field
from pathlib import Path

from capstone import x86

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fcompare  # noqa: E402
import game  # noqa: E402
import names  # noqa: E402
import hook  # noqa: E402
import hooktable  # noqa: E402
import symbols  # noqa: E402
import x86dead  # noqa: E402
import x86flow  # noqa: E402
from emu import (  # noqa: E402
    ARGS, CELL, CODE, CODES, GLOBAL, HEAP, IMAGE, IMPORTS, ITSELF, LONG, M32, OURS, POINTER, REGS, RET, RETS, SLOT, SLOT_BASE, STUBS,
    COMPUTED,
    TOP, Call, Callee, Hint, Hints, Image, Input, Kind, Key, Layout, Limit, Side, Trace, Wild, World, in_frame, mix)
from emu import REG as REG_KEY  # noqa: E402
from emu import MADE, REGISTERS  # noqa: E402
from unicorn import x86_const as ux  # noqa: E402

ROOT = fcompare.ROOT
OUT = game.THIS.build / "equivcheck"
SRC = ROOT / "src"
REL32 = 0x14
# the C runtime's functions that run as they are, in both: they only compute
RUN = ("_ftol", "_alldiv", "_allmul", "_allshl", "_allshr", "_aullshr", "_aulldiv", "_allrem", "_aullrem",
       "strchr", "strncpy", "strstr", "strncat", "memchr", "strrchr", "strlen", "memset", "strcmp",
       "strncmp", "memcpy", "memmove", "memcmp", "strcpy", "strcat", "_chkstk", "_alloca_probe",
       "toupper", "tolower", "wcschr", "wcscmp", "wcslen", "wcsncpy")

# callees whose argument (-1: ecx) is only the place of an answer of 4 bytes, whatever is there before: read in
# the code, since no run reaches all of it, or none ends. What a run does read there counts all the same
ANSWERS = (("FUN_006f7a70", 0),     # both its ways to the end make the string there first
           ("FUN_00576620", 1),     # set to 0 before anything else
           ("FUN_00564af0", 3))     # the same, then bits put in: one number
# those that take the argument after one for the size of what that points at: a stream's write and read
SIZED = (("FUN_006f4990", 0), ("FUN_006f4590", 0))
# and those that get as many dwords at one as another argument says: (name, the pointer, how many)
COUNTED = (("FUN_004aa490", 1, 0),)


# what Windows fills in, all of it: an import's argument and the bytes there. Of the second kind it reads what's
# there first
FILLS = {"FileTimeToLocalFileTime": {1: 8}, "FileTimeToSystemTime": {1: 16}, "FindFirstFileA": {1: 320},
         "FindNextFileA": {1: 320}, "GetFileTime": {1: 8, 2: 8, 3: 8}, "GetLocalTime": {0: 16}, "GetStartupInfoA": {0: 68},
         "GetModuleFileNameA": {1: 260}, "GetSystemTime": {0: 16}, "GetTextMetricsA": {1: 56}, "GetTimeZoneInformation": {0: 172}, "PeekMessageA": {0: 28},
         "QueryPerformanceCounter": {0: 8}, "QueryPerformanceFrequency": {0: 8}, "ReadFile": {3: 4}, "WriteFile": {3: 4},
         "RegCreateKeyExA": {7: 4, 8: 4}, "RegOpenKeyExA": {4: 4}, "RegQueryValueExA": {3: 4},
         "SystemTimeToFileTime": {1: 8}, "SystemTimeToTzSpecificLocalTime": {2: 16}, "WideCharToMultiByte": {7: 4}}
CHANGES = {"AdjustWindowRect": {0: 16}, "ClientToScreen": {1: 8}, "OffsetRect": {0: 16}}

# Windows' that change nothing else of the game's memory, and call nothing of the game's before they're back: no
# other thread is waited for, no message sent
ONLY_FILL = {"CloseHandle", "CreateFileA", "DeleteObject", "FileTimeToLocalFileTime", "FileTimeToSystemTime",
             "FindFirstFileA", "FindNextFileA", "GetAsyncKeyState", "GetDC", "GetDeviceCaps", "GetFileSize", "GetFileTime",
             "GetKeyState", "GetLocalTime", "GetModuleFileNameA", "GetSystemTime", "GetTextMetricsA", "GetTickCount",
             "GetTimeZoneInformation", "OffsetRect", "QueryPerformanceCounter", "QueryPerformanceFrequency", "ResetEvent",
             "SetEvent", "SystemTimeToFileTime", "SystemTimeToTzSpecificLocalTime", "timeGetTime"}


# the C library's that change nothing of the game's (their own locks and locale besides)
PURE = {"tolower", "toupper", "towlower", "towupper", "_stricmp", "_strnicmp", "_wcsicmp", "_wcsnicmp", "strcmp", "strncmp",
        "wcscmp", "strlen", "wcslen", "strchr", "strrchr", "strstr", "wcschr", "wcsstr", "memcmp", "atoi", "atol", "atof",
        "__ftol", "abs"}
# those given one character and no more, and its bits that count: a wide one's upper half is what was in the register
ONE_CHARACTER = {"tolower": 0xFFFFFFFF, "toupper": 0xFFFFFFFF, "towlower": 0xFFFF, "towupper": 0xFFFF}
# instructions that only read the memory they name: as their second operand, or wherever it is
LOADS = {"mov", "movzx", "movsx", "lea", "add", "sub", "and", "or", "xor", "imul", "adc", "sbb", "cmp", "test"}
ONLY_READ = {"cmp", "test", "push", "mul", "imul", "div", "idiv", "fld", "fild", "fadd", "fsub", "fsubr", "fmul", "fdiv",
             "fdivr", "fiadd", "fisub", "fisubr", "fimul", "fidiv", "fidivr", "fcom", "fcomp", "ficom", "ficomp",
             "jmp"}


class CantRun(Exception):
    pass


# --- the original -----------------------------------------------------------------

# instructions that write to an absolute address ([address] or [address + reg*k]):
# opcode, then a ModRM byte of mode 0 with a disp32 (/r below 0: any), or a moffs
STORES: dict[int, set[int] | None] = {
    0x88: None, 0x89: None, 0xC6: {0}, 0xC7: {0}, 0xFE: {0, 1}, 0xFF: {0, 1}, 0x01: None, 0x29: None,
    0x09: None, 0x21: None, 0x31: None, 0x80: {0, 1, 4, 5, 6}, 0x81: {0, 1, 4, 5, 6}, 0x83: {0, 1, 4, 5, 6},
    0xD9: {2, 3}, 0xDD: {2, 3}, 0xDB: {2, 3}}


def variables(code: bytes, data: bytes, base: int, text: int, starts: list[int]) -> set[int]:
    """The dwords of data (from base) that the game changes, as far as its
    code shows without running it. .data is cut where the code or .data
    points into it; a piece is a variable if an instruction stores to its
    start (at a real instruction: the scan also meets bytes that only look
    like one, so what it finds is decoded from its function's start, code
    at text, functions at starts). So is one that's all zero, since an
    object's methods write to it through this, which no scan shows; but not
    if the code shows it to be text: the end of the letters before it, or
    what some inline strlen scans (the empty string). The rest is known,
    what starts it included. (Past .data's initialized part nothing is.)"""
    end = base + len(data)
    refs: set[int] = set()
    for blob, step in ((code, 1), (data, 4)):
        for k in range(0, len(blob) - 3, step):
            if blob[k + 3] == 0 and base >> 16 <= blob[k + 2] | blob[k + 3] << 8 <= end >> 16:
                v = int.from_bytes(blob[k:k + 4], "little")
                if base <= v < end:
                    refs.add(v)
    stores: dict[int, set[int]] = {}        # a variable: where an instruction may store to it
    for k in range(2, len(code) - 4):
        if code[k + 3] or not base >> 16 <= code[k + 2] <= end >> 16:
            continue
        v = int.from_bytes(code[k:k + 4], "little")
        if not base <= v < end:
            continue
        if code[k - 1] in (0xA2, 0xA3):
            stores.setdefault(v, set()).add(text + k - 1)
        for at, modrm in ((2, code[k - 1]), (3, code[k - 2])):
            # [disp32], [reg + disp32]; or through a SIB byte
            sib = modrm & 7 == 4
            if (at == 3) != sib or not (modrm >> 6 == 2 or modrm >> 6 == 0 and (sib or modrm & 7 == 5)):
                continue
            regs = STORES.get(code[k - at], set())
            if regs is None or (modrm >> 3 & 7) in regs:
                stores.setdefault(v, set()).add(text + k - at)
    real: dict[int, set[int]] = {}          # a function: where its instructions start

    def is_real(at: int) -> bool:
        n = bisect.bisect_right(starts, at) - 1
        if n < 0:
            return True
        start = starts[n]
        if start not in real:
            stop = starts[n + 1] if n + 1 < len(starts) else text + len(code)
            real[start] = x86flow.boundaries(code[start - text:stop - text], start)
        # an operand-size prefix is part of the instruction
        return at in real[start] or at - 1 in real[start] and code[at - 1 - text] == 0x66

    written = {v for v, sites in stores.items() if any(is_real(a) for a in sorted(sites))}
    cuts = sorted(refs | {base, end})
    out: set[int] = set()
    scanned = {int.from_bytes(m.group(1), "little")
               for m in re.finditer(rb"\xBF(....)(?=.{0,16}?\xF2\xAE)", code, re.S)}
    for lo, hi in zip(cuts, cuts[1:]):
        zero = not any(data[lo - base:hi - base])
        if lo in written or zero and not (hi - lo <= 4 and lo in scanned):
            ends_text = lo not in written and lo > base and 32 <= data[lo - base - 1] < 127
            # nor the zeros after a short text, read by themselves (a line's end copied by its word and its byte)
            ends_text |= lo not in written and any(data[(lo & ~3) - base:lo - base])
            out.update(range((lo & ~3) + (4 if ends_text else 0), hi, 4))
    return out


def pointer_sizes() -> dict[str, int]:
    """{a global function pointer's name: the bytes a call through it takes},
    of the __stdcall ones src/'s headers declare with plain parameters."""
    wide = {"double", "GLdouble", "GLclampd", "__int64"}
    plain = {"int", "unsigned", "float", "char", "short", "long", "BYTE", "WORD", "DWORD", "BOOL", "HDC", "HGLRC",
             "HWND", "UINT", "GLenum", "GLint", "GLuint", "GLsizei", "GLfloat", "GLclampf", "GLbitfield", "GLboolean"}
    sizes: dict[str, int] = {}
    for h in sorted((ROOT / "src").glob("*.h")):
        text = re.sub(r"//[^\n]*", "", names.names().old_text(h.read_text()))
        for name, args in re.findall(r"\(\s*(?:__stdcall|APIENTRY|WINAPI)\s*\*\s*(\w+)\)\s*\(([^()]*)\)", text):
            n = 0
            for p in args.split(",") if args.strip() not in ("", "void") else []:
                words = set(re.findall(r"\w+", p))
                if "*" in p or "&" in p or "[" in p or words & plain:
                    n += 4
                elif words & wide:
                    n += 8
                else:
                    break               # a structure, by value perhaps
            else:
                sizes[name] = n
    return sizes


def import_sizes() -> dict[str, int]:
    """{an import's name: the bytes it takes off the stack}, from the names
    in VC6's import libraries (__imp__F@N; __imp__F: none, it's __cdecl).
    They're kept beside the map, for a machine that has a copy of the build
    but no VC6: without them what lies past an import's arguments counted."""
    kept = game.THIS.build / "map" / "import_sizes.tsv"
    default = Path(os.environ.get("XDG_DATA_HOME") or Path.home() / ".local/share") / "moon2510" / "vc6"
    lib = Path(os.environ.get("VC6_DIR") or default) / "vc98" / "lib"
    out: dict[str, int] = {}
    if lib.is_dir():
        for p in sorted(lib.iterdir()):
            if p.name.lower() in ("kernel32.lib", "user32.lib", "gdi32.lib", "advapi32.lib", "winmm.lib",
                                  "ole32.lib", "shell32.lib", "comdlg32.lib", "comctl32.lib", "wsock32.lib",
                                  "ddraw.lib", "dinput.lib", "msacm32.lib", "version.lib"):
                for m in re.finditer(rb"__imp__(\w+?)(?:@(\d+))?\0", p.read_bytes()):
                    out[m.group(1).decode()] = int(m.group(2) or 0)
        text = "".join(f"{name}\t{n}\n" for name, n in sorted(out.items()))
        if kept.parent.is_dir() and not (kept.exists() and kept.read_text() == text):
            kept.write_text(text)
    elif kept.exists():
        out = {name: int(n) for name, n in (line.split("\t") for line in kept.read_text().splitlines())}
    return out


@dataclass
class Through:
    """What a callee does through a pointer it's given, by offset in dwords."""
    reads: set[int] = field(default_factory=set)        # before it writes there
    writes: set[int] = field(default_factory=set)
    bytes: dict[int, int] = field(default_factory=dict)     # of each it reads, which bytes
    always: set[int] = field(default_factory=set)       # of those, the ones it writes on every path to its return
    full: bool = True       # the runs reached all its blocks
    within: int = 0         # runs that went no further through it than the next argument says; -1: some did
    empty: int = 0          # runs that didn't, the next argument being 0
    known: bool = True      # that's all of it: it neither keeps nor passes on the pointer


class Original:
    """The executable, the names and what's known of its functions, once a
    process."""

    kept: Path | None = None        # where what's found of callees is kept for other processes and runs
    _watching = 0

    def __init__(self) -> None:
        self.exe = fcompare.Exe()
        _, self.imports, self.named = hook.original_addresses()
        base = self.exe.pe.OPTIONAL_HEADER.ImageBase
        secs = {getattr(s, "Name").rstrip(b"\0").decode(): s for s in self.exe.pe.sections}
        text, rdata, data = secs[".text"], secs[".rdata"], secs[".data"]

        def span(s: object, raw: bool = False) -> tuple[int, int]:
            va, size = getattr(s, "VirtualAddress"), getattr(s, "Misc_VirtualSize")
            return base + va, base + va + (min(size, getattr(s, "SizeOfRawData")) if raw else size)

        self.text = span(text)
        self.starts = sorted(self.exe.sizes)
        lo, hi = span(data, True)
        self.image = Image(self.exe.read, self.text, span(rdata), (lo, hi), {a: n for n, a in self.imports.items()},
                           variables(self.exe.read(self.text[0], self.text[1] - self.text[0]),
                                     self.exe.read(lo, hi - lo), lo, self.text[0], self.starts),
                           frozenset(self.starts) | {a for a in self.named.values() if self.text[0] <= a < self.text[1]},
                           span(secs[".data1"], True) if ".data1" in secs else (0, 0))
        self.takes_of_import = import_sizes()
        self.takes_of_pointer = {a: n for name, n in pointer_sizes().items() for a in self.exe.addresses("_" + name)}
        for obj in sorted((hook.OBJ / "src").glob("*.obj")):
            for s in fcompare.Coff(obj).symbols.values():
                m = re.fullmatch(r"__imp__(\w+?)@(\d+)", s.name)
                if m:
                    self.takes_of_import[m.group(1)] = int(m.group(2))
        self.regions = symbols.load_regions()
        self.run = {self.named[n] for n in RUN if n in self.named}
        # --real's, by the environment: the workers read it too
        self.run |= {int(a, 16) for a in os.environ.get("E2150_EQUIV_REAL", "").split(",") if a}
        self._flows: dict[int, x86flow.Flow] = {}
        self._callees: dict[int, Callee] = {}
        self._through: dict[int, dict[int | None, Through]] = {}

    def region(self, addr: int) -> str:
        return symbols.region_of(self.regions, addr)

    def read(self, addr: int, size: int) -> bytes:
        return self.exe.read(addr, size).ljust(size, b"\xF4")

    def inside(self, entry: int) -> Callable[[int], bool]:
        """Up to where the next function starts."""
        end = self.end(entry)
        return lambda a: entry <= a < end

    def end(self, entry: int) -> int:
        k = bisect.bisect_right(self.starts, entry)
        return self.starts[k] if k < len(self.starts) else self.text[1]

    def flow(self, entry: int) -> x86flow.Flow:
        f = self._flows.get(entry)
        if f is None:
            f = x86flow.Flow(self.read, entry, self.inside(entry))
            while self._cut_at_table(entry, f):
                f = x86flow.Flow(self.read, entry, self.inside(entry))
            self._flows[entry] = f
            f.solve(self.known, self.chkstk, self.methods)
            self.declared(f)
        return f

    def _cut_at_table(self, entry: int, f: x86flow.Flow) -> bool:
        """Whether the map has the function end before a target of one of its
        own jump tables; what it has as functions up to there is dropped."""
        end = last = self.end(entry)
        for a in f.tables:
            m = f.ins[a].ops[0].mem
            if m.index and m.scale == 4 and not m.base:
                for k in range(1024):
                    v = int.from_bytes(self.read((m.disp & M32) + 4 * k, 4), "little")
                    if not entry < v < entry + 0x4000:
                        break
                    last = max(last, v + 1)
        if last > end:
            self.starts = [s for s in self.starts if not entry < s < last]
        return last > end

    def declared(self, f: x86flow.Flow) -> None:
        """What its calls through a global pointer take, when src/*.h declares it."""
        for i in f.ins.values():
            if i.name == "call" and i.target() is None:
                op = i.ops[0]
                if op.type == x86.X86_OP_MEM and not op.mem.base and not op.mem.index:
                    n = self.takes_of_pointer.get(op.mem.disp & M32)
                    if n is not None:
                        f.takes[i.end] = n

    def known(self, call: x86flow.Ins) -> int | None:
        t = call.target()
        if t is None:
            op = call.ops[0]
            if op.type == x86.X86_OP_MEM and not op.mem.base and not op.mem.index:
                n = self.image.stub_names.get(self.image.slots.get(op.mem.disp & M32, 0))
                return self.takes_of_import.get(n) if n else self.takes_of_pointer.get(op.mem.disp & M32)
            return None
        return self.takes(t)

    @functools.cache
    def methods(self, disp: int) -> frozenset[int]:
        """What the methods at this offset of the game's virtual tables take
        off the stack (none if the offset is past every table)."""
        return frozenset(n for m in self.at_slot(disp) if (n := self.takes(m)) is not None)

    @functools.cache
    def at_slot(self, disp: int) -> tuple[int, ...]:
        """The methods at this offset of the game's virtual tables."""
        if disp < 0 or disp % 4:
            return ()
        return tuple(sorted({struct.unpack("<I", self.read(table + disp, 4))[0] for table, slots in vtables()
                             if disp // 4 < slots}))

    @functools.cache
    def slot_returns(self, disp: int, takes: int, how: str) -> bool:
        """Whether most methods at this offset that take as much give back
        their first argument (hidden) or their ecx (this)."""
        some = [m for m in self.at_slot(disp) if self.takes(m) == takes][:15]
        return sum(self.returns(m, how) for m in some) * 2 > len(some)

    def chkstk(self, call: x86flow.Ins) -> bool:
        t = call.target()
        return t is not None and self.exe.name(t).lstrip("_") in ("chkstk", "alloca_probe")

    @functools.cache
    def takes(self, addr: int, deep: int = 0) -> int | None:
        """The bytes the original's function at addr takes off the stack."""
        if not self.text[0] <= addr < self.text[1]:
            return None
        f = x86flow.Flow(self.read, addr, self.inside(addr))
        n = f.rets()
        if n is None and deep < 4:        # it only jumps on: an import's thunk, or another function
            for i in f.ins.values():
                if i.name == "jmp":
                    t = i.target()
                    if t is not None and not f.inside(t):
                        return self.takes(t, deep + 1)
                    if t is None:
                        return self.known(i)
        return n

    @functools.cache
    def leaves(self, target: int, reg: int, deep: int = 0) -> bool:
        """Whether target never touches reg, nor what it calls."""
        if not self.text[0] <= target < self.text[1] or deep > 2:
            return False
        f = self.flow(target)
        for i in f.ins.values():
            t = i.target()
            if i.name == "call" or i.name == "jmp" and i.addr not in f.tables and t not in f.ins:
                if t is None or not self.leaves(t, reg, deep + 1):
                    return False
            elif reg in i.writes:
                return False
        return True

    def sites(self, side: Side) -> None:
        """Mark the calls after which the function goes on with an ecx or edx
        from before, where the callee leaves it."""
        for i in side.flow.ins.values():
            t = i.target()
            if i.name == "call" and t is not None and t != ITSELF:
                for reg, name in ((x86.X86_REG_ECX, "ecx_kept"), (x86.X86_REG_EDX, "edx_kept")):
                    if side.flow.read_after(i.end, reg) and self.leaves(t, reg):
                        setattr(side.sites[i.end], name, True)

    def may_change(self, kind: Kind, target: int) -> str:
        """Whether a callee, or what it calls, has a store that may be to
        such a cell: by the address, or by the offset in an object. Empty if
        it has none. (One through a pointer to the cell, or by rep movs, isn't seen.)"""
        o = self
        if not o.text[0] <= target < o.text[1]:
            return "Windows or a virtual function"
        shape, off = kind
        seen: set[int] = set()
        work = [target]
        unseen = 0
        while work:
            a = work.pop()
            if a in seen:
                continue
            seen.add(a)
            if len(seen) > 400:
                return "it calls too much to tell"
            for i in o.flow(a).ins.values():
                t = i.target()
                if i.name in ("call", "jmp"):
                    if t is not None and o.text[0] <= t < o.text[1] and (i.name == "call" or t not in o.flow(a).ins):
                        work.append(t)
                    elif t is None and i.name == "call" and i.ops[0].type == x86.X86_OP_MEM and i.ops[0].mem.base:
                        unseen += 1
                    continue
                for n, op in enumerate(i.ops):
                    if op.type == x86.X86_OP_IMM and shape == GLOBAL and 0 <= off - (op.imm & M32) < 0x1000 \
                            and op.imm & M32 >= o.image.fixed[1]:
                        return f"{a:08x} has its address"
                    if op.type != x86.X86_OP_MEM or n or i.name in ("cmp", "test", "push") or i.name.startswith(("fld", "fcom", "fild")):
                        continue
                    d = op.mem.disp & M32
                    if shape == GLOBAL:
                        if d & ~3 == off or op.mem.index | op.mem.base and d >= IMAGE[0] and 0 <= off - d < 0x40000:
                            return f"{a:08x} stores there"
                    elif d < 0x10000 and d & ~3 == off and op.mem.base not in (x86.X86_REG_ESP, x86.X86_REG_EBP):
                        return f"{a:08x} stores at +{off:x}"
        return f"{unseen} virtual calls below it" if unseen else ""

    @functools.cache
    def quiet(self, target: int, deep: int = 0) -> bool:
        """Whether target stores nothing but in its own frame, nor what it
        calls: a getter, a search. Told from its instructions, so that the
        checker doesn't have memory change where it can't."""
        if not self.text[0] <= target < self.text[1] or deep > 4:
            return False
        if self.exe.name(target) in PURE:
            return True
        f = self.flow(target)
        if f.bad:
            return False
        body = [f.ins[a] for a in sorted(f.ins)]
        framed = [i.text for i in body[:2]] == ["push ebp", "mov ebp, esp"] \
            and not any(x86.X86_REG_EBP in i.writes for i in body[2:] if i.name not in ("pop", "leave"))
        for i in body:
            t = i.target()
            if i.name == "call" or i.name.startswith("j") and i.addr not in f.tables and t not in f.ins:
                if t is None or not self.quiet(t, deep + 1):
                    return False
            elif any(o.type == x86.X86_OP_MEM and (k == 0 or i.name not in LOADS) for k, o in enumerate(i.ops)):
                own = framed and i.name == "mov" and i.ops[0].type == x86.X86_OP_MEM \
                    and i.ops[0].mem.base == x86.X86_REG_EBP and not i.ops[0].mem.index
                if not own and i.name not in ONLY_READ:
                    return False
        return True

    def reads_this(self, target: int, deep: int = 0) -> bool:
        """Whether target reads ecx as it's called, itself or in a function it
        calls with it still there (0x428600 hands its this to 0x428630)."""
        f = self.flow(target)
        return f.reads_first(x86.X86_REG_ECX) or deep < 4 and any(
            self.text[0] <= t < self.text[1] and self.reads_this(t, deep + 1)
            for t in f.passed_on(x86.X86_REG_ECX))

    def callee(self, target: int, symbol: str | None = None) -> Callee:
        """What's known of a call's target: a function of the original's, an
        import, or a virtual function's stub."""
        c = self._callees.get(target)
        if c is not None:
            return c
        if target >= STUBS[0]:
            name = self.image.stub_names.get(target)
            if name:
                c = Callee(name, self.takes_of_import.get(name), None, False, sizes={**FILLS, **CHANGES}.get(name, {}),
                           only_sizes=name in ONLY_FILL)
            else:
                c = Callee(f"virtual {target:08x}", None, None, None)
        elif self.text[0] <= target < self.text[1]:
            f = self.flow(target)
            takes = self.takes(target)
            tail = any(i.name == "jmp" and (i.target() is None and i.addr not in f.tables
                       or i.target() is not None and not f.inside(i.target() or 0)) for i in f.ins.values())
            masks = None if f.bad or tail else f.arg_masks(takes or 0)
            if masks is not None and takes:
                masks = {k: masks.get(k, 0) for k in range(takes // 4)}
            if self.exe.name(target) in ONE_CHARACTER:
                masks = {0: ONE_CHARACTER[self.exe.name(target)]}
            c = Callee(self.exe.name(target), takes, masks,
                       True if self.reads_this(target) else (None if tail or f.bad else False),
                       f.reads_first(x86.X86_REG_EDX), not takes and f.varargs(), quiet=self.quiet(target))
        else:
            raise CantRun(f"a call to {target:08x}, which isn't code")
        self._callees[target] = c
        return c


    # --- what a callee reads through its arguments ------------------------------

    def through(self, target: int, arg: int, deep: int = 0) -> Through:
        """What target reads and writes through its argument number arg (-1:
        ecx), found by running it on a few inputs."""
        got = self._through.get(target)
        if got is None and self.kept and (file := self.kept / f"{target:08x}").exists():
            got = self._through[target] = {k: Through(**fields) for k, fields in pickle.loads(file.read_bytes()).items()}
        if got is None:
            got = self._through[target] = {}
            self._watching += 1
            try:
                self._watch(target, got, deep)
            except (CantRun, Limit):
                got.clear()
                got[None] = Through(known=False)
            finally:
                self._watching -= 1
            for answer in answers().get(target, ()):
                into = got.setdefault(answer, Through())
                into.full = into.known = True
                into.writes.add(0)
                into.always.add(0)
            # (one found on the way to another's may rest on what that one's isn't known to do yet)
            if self.kept and not self._watching:
                new = self.kept / f"{target:08x}.{os.getpid()}"
                # (as fields: a class of this file has another module's name in a worker than here)
                new.write_bytes(pickle.dumps({k: vars(t) for k, t in got.items()}))
                new.replace(self.kept / f"{target:08x}")
        return got.get(arg) or got.get(None) or Through()

    @functools.cache
    def returns(self, target: int, how: str) -> bool:
        """Whether target gives back its first argument (hidden) or its ecx
        (this), in all of 30 runs by itself, unlike whatever else is there."""
        if not self.text[0] <= target < self.text[1]:
            return False
        try:
            run = CalleeRun(self, target)
        except CantRun:
            return False
        ended = 0
        for k in range(30):
            try:
                t, w, _ = run.first(Input(mix(target, k, 5), small=k % 3))
            except Limit:
                return False
            if t.status == "ok":
                ended += 1
                at = (ARGS, 0) if how == "hidden" else (REGS, 0)
                if t.regs["eax"] not in [w.values.get(key) for key, path in t.paths.items() if path == at]:
                    return False
        return ended > 0

    @functools.cached_property
    def direct_calls(self) -> dict[int, list[int]]:
        """{a function: the return addresses of the direct calls to it}"""
        out: dict[int, list[int]] = {}
        code = self.exe.read(self.text[0], self.text[1] - self.text[0])
        for m in re.finditer(rb"(?=\xE8(....))", code, re.S):
            back = self.text[0] + m.start() + 5
            t = back + int.from_bytes(m.group(1), "little") & M32
            if t in self.image.starts:
                out.setdefault(t, []).append(back)
        return out

    @functools.cache
    def result_read(self, target: int, deep: int = 0) -> int | None:
        """Where a caller of target's uses eax after the call: the call's
        return address, if one of the direct calls does, or hands it on to a
        caller that does; 0 if none does, None if there are no direct calls."""
        backs = self.direct_calls.get(target)
        if not backs:
            return None
        for back in backs:
            caller = self.starts[max(0, bisect.bisect_right(self.starts, back - 1) - 1)]
            fate = x86flow.Flow(self.read, back, self.inside(caller)).fate(x86.X86_REG_EAX, False)
            if fate == "read" or fate == "kept" and deep < 3 and caller != target and self.result_read(caller, deep + 1):
                return back
        return 0

    def bounded(self, target: int, arg: int) -> bool:
        """Whether target takes its next argument for the size of what this one points at."""
        if arg < 0 or not self.text[0] <= target < self.text[1]:
            return False
        if (target, arg) in sized():
            return True
        t = self.through(target, arg)
        return t.within >= 1 and t.empty >= 3

    def spares(self, target: int, arg: int) -> bool:
        """Whether target is known not to write what this argument points at."""
        if not self.text[0] <= target < self.text[1]:
            return False
        t = self.through(target, arg)
        return t.known and t.full and not t.writes

    def short_of(self, target: int, arg: int, off: int) -> bool:
        """Whether target is known not to write the dword off bytes behind what this argument points at: what's there
        is no answer of its, but another variable."""
        if name := self.image.stub_names.get(target):
            size = {**FILLS, **CHANGES}.get(name, {}).get(arg)
            return size is not None and off >= size
        if not self.text[0] <= target < self.text[1] or arg in self.out_only(target):
            return False
        t = self.through(target, arg)
        return t.known and t.full and not any(off - 4 < w < off + 4 for w in t.writes)

    def out_only(self, target: int) -> range:
        """The arguments through which one of the library's functions, too long
        to be run by itself, only gives something back: a dword."""
        return range(2, 12) if target == self.named.get("sscanf") else \
            range(1, 2) if target in (self.named.get("strtol"), self.named.get("strtoul")) else range(0)

    def writes(self, target: int, arg: int) -> dict[int, bool]:
        """{offset it writes: whether it always does}"""
        if name := self.image.stub_names.get(target):
            return dict.fromkeys(range(0, {**FILLS, **CHANGES}.get(name, {}).get(arg, 0), 4), True)
        if not self.text[0] <= target < self.text[1]:
            return {}
        if arg in self.out_only(target):
            return {0: True}
        t = self.through(target, arg)
        return {o: o in t.always for o in sorted(t.writes)}

    def _watch(self, target: int, got: dict[int | None, Through], deep: int) -> None:
        if not self.text[0] <= target < self.text[1]:
            raise CantRun("no code")
        run = CalleeRun(self, target)
        ended = 0
        flow = run.one.flow
        reached: set[int] = set()
        # by instruction: the (argument, offset, whole dword) it stored to; None: elsewhere
        does: dict[int, set[tuple[int, int, bool] | None]] = {}
        run.sites = True
        # steered to all its blocks, or as many as there's time for: what isn't reached counts as not known
        search = Search(run, 120, until=time.process_time() + reading())
        search.search()
        sized = len(run.ended)
        unfollowed = run.as_pointers(search.corpus)
        for nth, (t, w) in enumerate(run.ended):
            ended += 1
            layout = run.layout
            at: dict[int, tuple[int, int]] = {}     # an argument's object: which argument (-1: ecx), its value
            shared = False
            for k2, path in t.paths.items():
                if path[0] in (ARGS, REGS) and k2 in w.values and HEAP[0] <= w.values[k2] < HEAP[1]:
                    v = w.values[k2]
                    base = layout.object_at(v)[0] + SLOT_BASE
                    shared |= base in at or v != base
                    at[base] = path[1] if path[0] == ARGS else -1, v
            # the search may have given some other cell the same pointer
            shared |= any(path[0] not in (ARGS, REGS) and HEAP[0] <= (v := w.values.get(k2, 0)) < HEAP[1]
                          and layout.object_at(v)[0] + SLOT_BASE in at for k2, path in t.paths.items())
            # an argument's slot, once handed to a call as an output, holds something else
            given_out = {v for c in t.calls for v in (c.ecx, *c.args[:c.takes // 4 or 8])}
            # (what the other arguments point at is told apart all the same)
            for key, path in t.paths.items():
                if path[0] == ARGS and key[0] == CELL and key[1] in given_out and HEAP[0] <= (v := w.values.get(key, 0)) < HEAP[1]:
                    at.pop(layout.object_at(v)[0] + SLOT_BASE, None)
                    got.setdefault(path[1], Through()).known = False
            if shared:
                continue        # whose is it, and where in it?

            def place(v: int) -> tuple[Through, int, int] | None:
                """The argument whose object v points into, where, and which argument."""
                if not HEAP[0] <= v < HEAP[1]:
                    return None
                base = layout.object_at(v)[0] + SLOT_BASE
                if base not in at:
                    return None
                arg, start = at[base]
                return got.setdefault(arg, Through()), v - start, arg

            reached |= t.blocks
            for site, a, whole in t.sites or ():
                p = place(a)
                does.setdefault(site, set()).add((p[2], p[1], whole) if p else None)
            for st in t.stores:
                for a, v in st.items():
                    p = place(a)
                    if p:
                        p[0].writes.add(p[1])
                    p = place(v)
                    if p:
                        p[0].known = False      # kept somewhere
            # how far it went through each argument, beside the next one's value
            far: dict[int, int] = {}
            for a in [key[1] for key in t.paths if key[0] == CELL] + [a for st in t.stores for a in st]:
                p = place(a)
                if p:
                    far[p[2]] = max(far.get(p[2], 0), p[1])
            given = {path[1]: w.values.get(key) for key, path in t.paths.items() if path[0] == ARGS}
            for arg, _ in at.values() if nth < sized else ():       # later ones may have a pointer for a size
                size, into = given.get(arg + 1), got.setdefault(arg, Through())
                if arg < 0 or arg in far and (size is None or far[arg] >= size or size >= HEAP[0]):
                    into.within = into.empty = -1
                elif arg in far and into.within >= 0:
                    into.within += 1
            for arg, size in given.items() if nth < sized else ():
                into = got.setdefault(arg - 1, Through())
                if size == 0 and arg - 1 not in far and into.empty >= 0:
                    into.empty += 1
            filled: dict[int, int] = {}         # a cell a call always writes: how many reads came before
            for c in t.calls:
                n = c.takes // 4 or 8
                for j, v in ((-1, c.ecx), *enumerate(c.args[:n])):
                    p = place(v)
                    if not p or j == -1 and self.callee(c.target).ecx is False:
                        continue
                    if deep < 3 and c.target < STUBS[0]:
                        further = self.through(c.target, j, deep + 1)
                        p[0].reads |= {m + p[1] for m in further.reads}
                        for m in further.reads:
                            p[0].bytes[m + p[1]] = p[0].bytes.get(m + p[1], 0) | further.bytes.get(m, 15)
                        p[0].writes |= {m + p[1] for m in further.writes}
                        p[0].full &= further.full
                        by_call = does.setdefault(c.back, set())
                        by_call |= {(p[2], m + p[1], True) for m in further.always}
                        for m in further.always:
                            filled.setdefault(v + m & M32, c.read)
                        p[0].known &= further.known
                    else:
                        p[0].known = False
            first: dict[Key, int] = {}
            for nth_read, key in enumerate(t.reads):
                first.setdefault(key, nth_read)
            for key in t.paths:
                p = place(key[1]) if key[0] == CELL else None
                # what a call has written before isn't what was there
                if p and first.get(key, -1) < filled.get(key[1], len(t.reads)):
                    p[0].reads.add(p[1])
                    p[0].bytes[p[1]] = p[0].bytes.get(p[1], 0) | t.bytes.get(key[1], 15)
        if not ended:
            raise CantRun("no run ended")
        calls = {i.end: i.addr for i in flow.ins.values() if i.name == "call"}
        got[None] = Through()       # the arguments no run read
        for arg in unfollowed:
            got.setdefault(arg, Through()).known = False
        # a copy of a made-up length (its own, or memcpy's) runs on: into the argument's object from another, past its start, or far.
        # That isn't what it writes
        to: dict[tuple[int, int], set[int]] = {}
        astray: set[int] = set()
        for i, what in does.items():
            stored = [w3 for w3 in what if w3 is not None]
            for w3 in stored:
                to.setdefault(w3[:2], set()).add(i)
            if (i not in flow.ins or flow.ins[i].name.startswith("rep")) \
                    and (None in what or len(stored) > 0x100 or any(off < 0 for _, off, _ in stored)):
                astray.add(i)
        for (arg2, off), by in to.items():
            if by <= astray:
                got[arg2].writes.discard(off)
        for arg, through in got.items():
            through.full &= reached >= set(flow.leaders)
            for off in through.writes:
                # an instruction counts if that's all it ever stored to; a call, if it always writes there
                sites = {calls.get(i, i) for i, what in does.items()
                         if arg is not None and ((arg, off, True) in what if i in calls else what == {(arg, off, True)})}
                if sites and flow.unavoidable(sites):
                    through.always.add(off)


# --- names --------------------------------------------------------------------------

WIDTHS = {"C": 1, "D": 1, "E": 1, "_N": 1, "F": 2, "G": 2, "H": 4, "I": 4, "J": 4, "K": 4, "M": 4, "N": 8,
          "_J": 8, "_K": 8}


def mangled_type(s: str, at: int, seen: list[str]) -> tuple[str, int, int]:
    """(type's letter, its bytes on the stack or 0 if not known, where it ends)"""
    c = s[at]
    if c == "_":
        t = s[at:at + 2]
        return t, WIDTHS.get(t, 0), at + 2
    if c in WIDTHS or c == "X":
        return c, WIDTHS.get(c, 0), at + 1
    if c in "PQRSA":        # pointers and references: qualifier, then what they point at
        if s[at + 1] == "6":
            return c, 0, len(s)
        return c, 4, mangled_type(s, at + 2, seen)[2]
    if c in "UVTW":         # struct, class, union, enum (W4)
        k = at + (2 if c == "W" else 1)
        if s[k].isdigit():
            return c, 4 if c == "W" else 0, s.index("@", k) + 1
        return c, 4 if c == "W" else 0, s.index("@@", k) + 2
    raise ValueError(s[at:])


@functools.cache
def plain_structs() -> dict[str, tuple[int, ...]]:
    """The structs of src/ made of numbers only, by name: which bits of each
    dword are theirs. One passed by value leaves the rest as it was."""
    widths = {"BYTE": 1, "char": 1, "WORD": 2, "short": 2, "int": 4, "unsigned": 4, "DWORD": 4, "float": 4, "KeptFloat": 4}
    out: dict[str, tuple[int, ...]] = {}
    for p in sorted(SRC.glob("*.h")):
        for m in re.finditer(r"^(?:struct|class) (\w+) \{\n(.*?)^\};", names.source(p), re.M | re.S):
            bits = at = 0
            for line in m.group(2).splitlines():
                f = re.match(r"    (\w+) (\w+(?:\[\d+\])?(?:, \w+)*);", line)
                if f and f.group(1) in widths:
                    w = widths[f.group(1)]
                    n = re.search(r"\[(\d+)\]", f.group(2))
                    for _ in range(int(n.group(1)) if n else f.group(2).count(",") + 1):
                        at = -(-at // w) * w
                        bits |= (1 << 8 * w) - 1 << 8 * at
                        at += w
                elif re.match(r"    (?!enum |typedef |static |friend )[^/ #].*[^)];", line) and not re.search(r"\(", line):
                    break               # a field of some other type
                elif "virtual" in line or re.match(r"    (?:union|struct|class)\b", line):
                    break
            else:
                if at:
                    out[m.group(1)] = tuple(bits >> 32 * k & M32 for k in range(-(-at // 4)))
    return out


def copies_plain(symbol: str) -> bool:
    """Whether a symbol is the copy constructor of such a struct."""
    m = re.fullmatch(r"\?\?0(\w+)@@QAE@ABU0@@Z", symbol)
    return bool(m) and m.group(1) in plain_structs()


Width = int | tuple[int, ...] | None       # an argument's bytes, a struct's bits by dwords, or not known


def mangled(symbol: str) -> tuple[str, list[Width], str] | None:
    """(result, each argument's width, convention) from a C++ symbol."""
    m = re.match(r"^\?(\?[01])?[\w@]*?@@(Q|U|A|I|M|E|Y|S)", symbol)
    if not m:
        return None
    s = symbol[m.end():]
    try:
        if m.group(2) not in ("Y", "S"):
            s = s[1:]                   # this's qualifier
        convention, s = s[0], s[1:]
        if m.group(1):
            result = "this" if m.group(1) == "?0" else "X"
            at = 1
        else:
            at = 0
            if s[0] == "?":             # a result by value: ?A, then the class
                at = 2
            result, _, at = mangled_type(s, at, [])
            if s[0] == "?" and result in ("U", "V", "T"):
                result = "hidden"
        return result, [w for w, _ in mangled_args(s, at)], convention
    except (ValueError, IndexError):
        return None


@functools.cache
def vtables() -> list[tuple[int, int]]:
    """(address, slots) of each class's virtual table (tools/classes.py)."""
    try:
        lines = (game.THIS.config / "classes.tsv").read_text().splitlines()
    except OSError:
        return []
    rows = [line.split("\t") for line in lines if line and not line.startswith("#")]
    return [(int(r[0], 16), int(r[3])) for r in rows[1:]]


# Windows' own, whose sizes never change
SIZES = {"tagRECT": 16, "tagPOINT": 8, "tagSIZE": 8, "_GUID": 16, "_FILETIME": 8, "_SYSTEMTIME": 16,
         # a text is a pointer and no more, a position three words
         **{n: size for name, size in (("ByteText", 4), ("WideText", 4), ("Position", 6)) for n in (name, names.old(name))}}


@functools.cache
def answers() -> dict[int, tuple[int, ...]]:
    return {at: tuple(k for n, k in ANSWERS if n == name) for name, _ in ANSWERS if (at := game.named(name))}


@functools.cache
def sized() -> set[tuple[int, int]]:
    return {(at, k) for name, k in SIZED if (at := game.named(name))}


@functools.cache
def counted() -> dict[int, tuple[int, int]]:
    return {at: (k, n) for name, k, n in COUNTED if (at := game.named(name))}


def mangled_args(s: str, at: int) -> list[tuple[Width, int]]:
    """Each argument's width, and how large the one struct is that it points
    at (0: not known, or not a struct)."""
    args: list[tuple[Width, int]] = []
    types: list[tuple[Width, int]] = []
    while at < len(s) and s[at] not in "@Z":
        if s[at].isdigit():
            args.append(types[int(s[at])])
            at += 1
            continue
        t, w, end = mangled_type(s, at, [])
        if t == "X":
            break
        width: Width = w or None
        size = 0
        if t in ("U", "V") and (tag := re.match(r"[UV](\w+)@@", s[at:])):
            width = plain_structs().get(tag.group(1))
        elif tag := re.match(r"[PQA][AB][UV](\w+)@@", s[at:]):
            size = SIZES.get(tag.group(1), 0)
        if end - at > 1:
            types.append((width, size))
        args.append((width, size))
        at = end
    return args


def pointed_sizes(symbol: str) -> dict[int, int]:
    """{dword of the arguments: how large the one struct is that it points at}"""
    m = re.match(r"^\?(\?[01])?[\w@]*?@@(Q|U|A|I|M|E|Y|S)", symbol)
    if m is None or m.group(1):
        return {}
    s = symbol[m.end():]
    s = s[1:] if m.group(2) in ("Y", "S") else s[2:]
    try:
        by_value = s[0] == "?"
        out, k = {}, int(by_value)
        for w, size in mangled_args(s, mangled_type(s, 2 if by_value else 0, [])[2]):
            if w is None:
                break
            if size:
                out[k] = size
            k += len(w) if isinstance(w, tuple) else 2 if w == 8 else 1
        return out
    except (ValueError, IndexError):
        return {}


def bits_of(some: int) -> int:
    """The bits of these bytes of a dword."""
    return sum(0xFF << 8 * k for k in range(4) if some >> k & 1)


def last_bits() -> int:
    """How far apart two roundings of one number may be: --exact allows none."""
    return 0 if os.environ.get("E2150_EQUIV_EXACT") else 16


def rounded(a: int, b: int) -> bool:
    """Whether two dwords may be one number, the last bits of its rounding
    apart (the x87 adds up in the order the compiler chose), or both not a
    number: the one the x87 makes, whose sign is nothing's."""
    x, y = a & 0x7FFFFFFF, b & 0x7FFFFFFF
    if x > 0x7F800000 and y > 0x7F800000 and 0x7FC00000 in (x, y):     # not any two small negative ints
        return True
    return a >> 31 == b >> 31 and 0x30000000 <= min(x, y) and max(x, y) < 0x60000000 and abs(x - y) <= last_bits()


def near(a: int, b: int) -> bool:
    """Whether two dwords are numbers with other last bits (rounded(), without what's no number)."""
    return a != b and rounded(a, b) and a & 0x7FFFFFFF < 0x7F800000


def masks_of(args: list[Width], hidden: bool) -> dict[int, int]:
    """{dword: the bits that count} up to the first argument of unknown size."""
    out: dict[int, int] = {}
    k = 0
    if hidden:
        out[k] = M32
        k += 1
    for w in args:
        if w is None:
            break
        if isinstance(w, tuple):
            out.update(enumerate(w, k))
            k += len(w)
            continue
        out[k] = M32 if w >= 4 else (1 << 8 * w) - 1
        if w == 8:
            out[k + 1] = M32
            k += 1
        k += 1
    return out


C_TYPES = {"void": "X", "bool": "_N", "BYTE": "E", "char": "D", "WORD": "G", "short": "F", "float": "M",
           "double": "N", "KeptFloat": "M", "__int64": "_K", "SIZE": "_K", "POINT": "_K"}      # two dwords by value: edx has the second


@functools.cache
def source_results() -> dict[str, str]:
    """The results src/ gives its extern "C" functions, by name."""
    out: dict[str, str] = {}
    pat = re.compile(r"^(?:extern \"C\"\s+)?((?:unsigned |signed )?[A-Za-z_]\w*(?:\s*\*+)?)\s*"
                     r"(?:(?:__\w+|WINAPI|CALLBACK)\s+)*(\w+)\(", re.M)
    for p in sorted(SRC.glob("*.*")):
        if p.suffix in (".cpp", ".h"):
            for m in pat.finditer(names.source(p)):
                t = m.group(1).strip()
                t = t.removeprefix("unsigned ").removeprefix("signed ")
                out[m.group(2)] = C_TYPES.get(t, "H")
    return out


@functools.cache
def source_sizes() -> dict[str, dict[int, int]]:
    """pointed_sizes() of src/'s extern "C" functions, by name."""
    sizes = {**SIZES, "RECT": 16, "POINT": 8, "SIZE": 8, "GUID": 16, "FILETIME": 8, "SYSTEMTIME": 16}
    out: dict[str, dict[int, int]] = {}
    for p in sorted(SRC.glob("*.*")):
        if p.suffix not in (".cpp", ".h"):
            continue
        for m in re.finditer(r"^extern \"C\" [^;{}()]*?\b(\w+)\(([^(){};]*)\)", names.source(p), re.M):
            of: dict[int, int] = {}
            for k, (a, w) in enumerate(zip(m.group(2).split(","), source_args().get(m.group(1), []))):
                one = re.fullmatch(r"(?:const )?(\w+) ?[*&]\s*(?:const )?\w*", a.strip())
                if one and one.group(1) in sizes:
                    of[k] = sizes[one.group(1)]
                if w != 4 and w not in (1, 2):
                    break               # where the next one lies isn't this simple
            out.setdefault(m.group(1), of)
    return out


@functools.cache
def source_args() -> dict[str, list[Width]]:
    """The arguments src/ gives its extern "C" functions, by name."""
    widths: dict[str, Width] = {"BYTE": 1, "char": 1, "bool": 1, "WORD": 2, "short": 2, "int": 4, "unsigned": 4,
                                "DWORD": 4, "float": 4, "KeptFloat": 4, "double": 8, **plain_structs()}
    out: dict[str, list[Width]] = {}
    for p in sorted(SRC.glob("*.*")):
        if p.suffix not in (".cpp", ".h"):
            continue
        for m in re.finditer(r"^extern \"C\" [^;{}()]*?\b(\w+)\(([^(){};]*)\)", names.source(p), re.M):
            args: list[Width] = []
            for a in m.group(2).split(","):
                a = re.sub(r"\bconst\b|/\*.*?\*/|//.*", "", a).strip()
                if a in ("", "void", "..."):
                    continue
                w = 4 if re.search(r"[*&]|\[", a) else widths.get(a.split()[0])
                args.append(w)
            out.setdefault(m.group(1), args)
    return out


# --- ours ---------------------------------------------------------------------------

@functools.cache
def coff(path: Path) -> fcompare.Coff:
    return fcompare.Coff(path)


class Loaded:
    """Our function out of its object, at OURS, bound to the original's
    addresses as tools/hook.py binds them; but for those in own (the
    original's addresses), which are the object's too."""

    def __init__(self, orig: Original, obj: Path, name: str, own: frozenset[int] = frozenset(),
                 first: int = OURS[0] + 0x1000) -> None:
        c = coff(obj)
        found = [f for f in c.functions() if fcompare.plain(f.name) == name]
        if not found:
            raise CantRun(f"{obj.name} doesn't define {name}")
        self.symbol = found[0].name
        self.symbols: dict[int, str] = {}       # the original's address: the symbol ours calls it by
        self.sections: dict[int, int] = {}      # section: where it is
        self.spans: list[tuple[int, int]] = []
        self.code: list[tuple[int, bytes]] = []
        self.text: list[tuple[int, int]] = []
        self.items: list[int] = []              # where each thing in its data starts, and its data ends
        self.own: list[tuple[int, tuple[int, int], int]] = []   # (a place, what of its own it refers to, + this)
        next_at = first
        work = [found[0].sec]
        while work:
            n = work.pop()
            if n in self.sections:
                continue
            sec = c.sections[n - 1]
            self.sections[n] = next_at
            next_at += len(sec.data) + 0x40 & ~0xF
            for si, _ in sec.relocs.values():
                s = c.symbols[si]
                theirs = self._original(orig, s, c) if s.sec > 0 and s.sec != found[0].sec else None
                if s.sec > 0 and (not theirs or theirs in own):
                    work.append(s.sec)
        for n, at in self.sections.items():
            sec = c.sections[n - 1]
            data = bytearray(sec.data)
            for off, (si, typ) in sec.relocs.items():
                s = c.symbols[si]
                a = self._original(orig, s, c) if not (s.sec > 0 and s.sec in self.sections) else None
                if s.sec > 0 and s.sec in self.sections:
                    v = self.sections[s.sec] + s.value
                    if typ != REL32 and s.sec != found[0].sec:
                        self.own.append((at + off, (s.sec, s.value), struct.unpack_from("<i", data, off)[0]))
                    # its own address, but for its calls to itself, is the original's
                    if typ == REL32 and s.sec == found[0].sec and s.value == found[0].start \
                            and data[off - 1] == 0xE8:
                        v = ITSELF
                    elif typ != REL32 and (s.sec == found[0].sec and s.value == found[0].start or own):
                        v = self._original(orig, s, c) or v
                elif a is not None:
                    v = a
                    self.symbols[a] = s.name
                elif s.name == "__fltused":
                    v = 0
                else:
                    raise CantRun(f"no address for {s.name}")
                old = struct.unpack_from("<I", data, off)[0]
                v = v + old - (at + off + 4 if typ == REL32 else 0)
                struct.pack_into("<I", data, off, v & M32)
            self.code.append((at, bytes(data)))
            self.spans.append((at, at + len(data)))
            if sec.code:
                self.text.append((at, at + len(data)))
        self.entry = self.sections[found[0].sec] + found[0].start
        self.items = sorted({self.sections[y.sec] + y.value for y in c.symbols.values() if y.sec in self.sections}
                            | {hi for _, hi in self.spans})
        self.names = {(y.sec, y.value): y.name for y in c.symbols.values() if y.sec > 0 and y.cls in (2, 3)}
        self.zero = {n for n in self.sections if c.sections[n - 1].name.startswith(".bss")}

    def bind(self, statics: dict[tuple[int, int], int]) -> None:
        """Have these of its own statics be the original's, at the addresses given."""
        for place, key, more in self.own:
            if key in statics:
                self.code = [(a, b[:place - a] + struct.pack("<I", statics[key] + more & M32) + b[place - a + 4:])
                             if a <= place < a + len(b) else (a, b) for a, b in self.code]

    def item(self, addr: int) -> bytes:
        """What's at addr, up to the next thing's start."""
        k = bisect.bisect_right(self.items, addr)
        return self.read(addr, self.items[k] - addr) if k < len(self.items) else b""

    @staticmethod
    def _original(orig: Original, s: fcompare.Symbol, c: fcompare.Coff) -> int | None:
        if s.sec > 0 and s.cls == 3:
            return None
        return hook.resolve(s.name, orig.imports, orig.named)

    def read(self, addr: int, size: int) -> bytes:
        for at, data in self.code:
            if at <= addr < at + len(data):
                return data[addr - at:addr - at + size].ljust(size, b"\xF4")
        return b"\xF4" * size

    def dword(self, addr: int) -> int | None:
        return int.from_bytes(self.read(addr, 4), "little")

    def span(self, addr: int) -> tuple[int, int] | None:
        for lo, hi in self.spans:
            if lo <= addr < hi:
                return lo, hi
        return None


# --- the comparison -----------------------------------------------------------------

@dataclass
class Difference:
    what: str           # target, argument, this, memory, result, registers, stack, fault, calls, limit
    where: str          # what tells one from another
    text: str
    call: int = -1      # by then
    only: tuple[int, ...] = ()      # targets only one side calls, to run rather than stand in for
    soft: bool = False
    rounding: bool = False          # two numbers but for their last bits: always soft
    uneven: list[int] = field(default_factory=list)     # targets one side calls more often


def used(layout: Layout, t: Trace, value: int) -> bool:
    """Whether a run read or wrote through a pointer it was given, or called
    a code address."""
    if value >= CODES:
        return any(c.target == value for c in t.calls)
    lo, hi = layout.object_at(value)
    return any(k[0] == CELL and lo <= k[1] < hi for k in t.paths) or any(lo <= a < hi for st in t.stores for a in st)


class Runner:
    """Runs a function of the original's, on inputs it mends."""
    orig: Original
    layout: Layout
    one: Side
    ecx: bool
    edx: bool
    unmended: Trace     # the first run of the last input, as it was given
    sites = False       # note which instruction stored where

    def world(self, inp: Input) -> World:
        return World(self.layout, self.orig.image, inp)

    def _go(self, side: Side, w: World) -> Trace:
        regs: dict[int, int] = {}
        paths: list[tuple[Key, Kind]] = []
        if self.ecx:
            regs[ux.UC_X86_REG_ECX] = w.value((REG_KEY, 0, 0), (REGS, 0))
            paths.append(((REG_KEY, 0, 0), (REGS, 0)))
        if self.edx:
            regs[ux.UC_X86_REG_EDX] = w.value((REG_KEY, 1, 0), (REGS, 1))
            paths.append(((REG_KEY, 1, 0), (REGS, 1)))
        t = side.run(w, regs, self.sites)
        t.reads[:0] = [k for k, _ in paths]
        t.paths.update(paths)
        if t.probed:
            t.probed = [(a, b, n + len(paths)) for a, b, n in t.probed]
        t.blocks, t.ways = side.reached(), side.went()
        return t

    def first(self, inp: Input) -> tuple[Trace, World, Input]:
        """Run the original, mending the input until it gets through: what it
        reads or calls through becomes a pointer, what's too much smaller."""
        tried: set[tuple[int, Kind, int]] = set()
        # a cell taken for a pointer or code: its path, its kind and set value before, its value now
        guess: tuple[Key, Kind, int | None, dict[Key, int], int] | None = None
        shrunk = 0
        inp = inp.but()
        w = self.world(inp)
        t = self._go(self.one, w)
        self.unmended = t
        kinds = self.layout.kinds
        for _ in range(120):
            if self.layout.grown is not None:
                self.layout.grow()
                if guess and guess[4] in self.layout.moved:
                    guess = *guess[:4], self.layout.moved[guess[4]]
                w = self.world(inp)
                t = self._go(self.one, w)
                continue
            if guess:
                # a pointer or a code address is one if it was used as one
                key, path, before, had, value = guess
                guess = None
                if not used(self.layout, t, value):
                    if before is None:
                        kinds.pop(path, None)
                    else:
                        kinds[path] = before
                    inp.set = had
                    w = self.world(inp)
                    t = self._go(self.one, w)
                    if t.status == "ok":
                        return t, w, inp
            if t.status == "ok":
                return t, w, inp
            if t.status == "limit":
                shrunk += 1
                if shrunk > 3:
                    return t, w, inp
                for k in list(dict.fromkeys(t.reads))[:200]:
                    v, kind = w.values.get(k, 0), kinds.get(t.paths[k], 0)
                    if kind == POINTER and k[0] != REG_KEY and HEAP[0] <= v < HEAP[1] and not used(self.layout, t, v):
                        kinds.pop(t.paths[k], None)     # taken for a pointer, but a count
                    elif v > 40 and kind in (0, 3):
                        inp.set[k] = v % 4
            else:
                eip, at, fetch = t.fault
                got = self._blame(t, w, eip, at, fetch, tried)
                if got is None:
                    return t, w, inp
                key, how = got
                path = t.paths[key]
                if how == "small":
                    inp.set[key] = mix(at, eip) % 3
                elif how == "more":
                    inp.set[key] = 1 + mix(at, eip) % 3
                    tried.add((eip, path, 0))
                else:
                    before, had, old = kinds.get(path), dict(inp.set), w.values.get(key, 0)
                    tried.add((eip, path, 0))
                    if how == "pointer":
                        kinds[path] = POINTER
                        now = inp.set[key] = self.layout.object(key, path)
                    else:
                        kinds[path] = CODE
                        now = self.layout.code(path)
                        inp.set.pop(key, None)
                    for k, v in had.items():        # what was set to the same stays the same
                        if v == old and v:
                            inp.set[k] = now
                    guess = key, path, before, had, now
            w = self.world(inp)
            t = self._go(self.one, w)
        return t, w, inp

    def _blame(self, t: Trace, w: World, eip: int, at: int, fetch: bool,
               tried: set[tuple[int, Kind, int]]) -> tuple[Key, str] | None:
        """The value read that led to the fault at address at, and what it
        should have been."""
        side = self.one
        reads = list(dict.fromkeys(reversed(t.reads)))
        if fetch:
            for k in reads:
                if w.values.get(k) == at and (eip, t.paths[k], 0) not in tried:
                    return k, "code"
            return None
        ins = next((f.ins[eip] for f in side.flows if eip in f.ins), None)
        if ins is None:
            if any(lo <= eip < lo + len(code) for lo, code in COMPUTED.values()):     # a string that isn't one
                text = side.uc.reg_read(ux.UC_X86_REG_ECX)
                return next(((k, "pointer") for k in reads if w.values.get(k) == text
                             and (eip, t.paths[k], 0) not in tried), None)
            return None
        if ins.name in ("div", "idiv") and "exception" in t.why.lower():
            by = side._operand(ins.ops[0])
            for k in reads:
                if (eip, t.paths[k], 0) not in tried and w.values.get(k) == by and self.layout.kinds.get(t.paths[k], 0) == 0:
                    return k, "more" if by == 0 else "small"
            return None
        regs: list[tuple[int, bool]] = []       # value, is an index
        for op in ins.ops:
            if op.type != x86.X86_OP_MEM:
                continue
            b, i = op.mem.base, op.mem.index
            if b in REGISTERS:
                regs.append((side.uc.reg_read(REGISTERS[b]), IMAGE[0] <= op.mem.disp < IMAGE[1]
                             or OURS[0] <= op.mem.disp < OURS[1]))
            if i in REGISTERS:
                regs.append((side.uc.reg_read(REGISTERS[i]), op.mem.scale > 1 or b == 0))
        if ins.name.startswith("rep"):
            regs.append((side.uc.reg_read(ux.UC_X86_REG_ECX), True))
        for v, index in regs:
            valid = in_frame(v) or IMAGE[0] <= v < IMAGE[1] or HEAP[0] <= v < HEAP[1]
            if valid and not index:
                continue
            for k in reads:
                got = w.values.get(k)
                if got == v and (eip, t.paths[k], 0) not in tried:
                    if not index:
                        return k, "pointer"
                    if v > 4:
                        return k, "small"
        if ins.name.startswith("rep"):      # more than there's room for: its count was worked out from one
            for k in reads[:12]:
                if self.layout.kinds.get(t.paths[k], 0) == 0 and 0x400 < w.values.get(k, 0) < HEAP[0] and k not in w.inp.set:
                    return k, "small"
        # not a value as it was read: near one, or worked out from one
        for k in reads[:12]:
            got = w.values.get(k, 0)
            if 0 <= at - got < 0x2000 and got < HEAP[0] and got and (eip, t.paths[k], 0) not in tried:
                return k, "pointer"
        for k in reads[:8]:
            got = w.values.get(k, 0)
            if self.layout.kinds.get(t.paths[k], 0) == 0 and got > 16 and k not in w.inp.set:
                return k, "small"
        return None


def pairings(refs: list[tuple[tuple[int, int], int, int]],
             places: list[tuple[int, int]]) -> list[dict[tuple[int, int], int]]:
    """The ways (two at most) to put our statics where the original refers
    to, so that both refer to the same places, as often and in the same
    sizes. refs: (which, + this, size); places: (address, size)."""
    want: dict[tuple[int, int], Counter[tuple[int, int]]] = {}
    for key, more, size in refs:
        want.setdefault(key, Counter())[(more, size)] += 1
    keys = sorted(want, key=lambda k: -len(want[k]))
    out: list[dict[tuple[int, int], int]] = []

    def go(n: int, left: Counter[tuple[int, int]], got: dict[tuple[int, int], int]) -> None:
        if len(out) == 2:
            return
        if n == len(keys):
            if not left:
                out.append(got)
            return
        need = want[keys[n]]
        more, size = min(need)
        for at in sorted({v - more for v, s in left if s == size}):
            here = Counter({(at + m, s): c for (m, s), c in need.items()})
            if all(left[k] >= c for k, c in here.items()):
                go(n + 1, left - here, {**got, keys[n]: at})

    go(0, Counter(places), {})
    return out


def numbers(constants: set[int], image: Image) -> list[int]:
    """Those that aren't addresses of data or of functions: one of these in
    a made-up object would be called, and only the original has its code."""
    return sorted(c for c in constants if not image.fixed[0] <= c < IMAGE[1] and c not in image.starts
                  and not OURS[0] <= c < OURS[1]) or [0]


class CalleeRun(Runner):
    """A callee alone, to see what it reads."""

    def __init__(self, orig: Original, target: int) -> None:
        self.orig = orig
        self.layout = Layout()
        f = orig.flow(target)
        if f.bad:
            raise CantRun(f.bad)
        self.layout.constants = numbers(f.constants(), orig.image)
        code = [(a, orig.read(a, orig.end(a) - a)) for a in sorted(orig.run | {target})]
        self.one = Side("the original", self.layout, orig.image, code,
                        [f, *(orig.flow(a) for a in sorted(orig.run - {target}))], orig.callee, lambda a: None)
        self.two = self.one         # for Search, which steers a function beside another
        self.addr = target
        self.ended: list[tuple[Trace, World]] = []
        self.runs = 0
        self.ecx = f.reads_first(x86.X86_REG_ECX)
        self.edx = f.reads_first(x86.X86_REG_EDX)
        self.layout.kinds[(REGS, 0)] = POINTER
        self.layout.hints = load_hints().get(target, Hints()).cells     # what its own check starts from, too

    def _go(self, side: Side, w: World) -> Trace:
        self.runs += 1
        if self.runs > 1000:
            raise Limit("runs of a callee")
        return super()._go(side, w)

    def check(self, inp: Input) -> tuple[str, Trace, Trace | None, Difference | None, Input]:
        t, w, inp = self.first(inp)
        if t.status != "ok":
            return "skip", t, None, None, inp
        self.ended.append((t, w))
        return "ok", t, t, None, inp

    def as_pointers(self, corpus: list[Input]) -> set[int]:
        """Run it again with each argument that was only ever a number as a
        pointer: it may be passed on as one. Returns those no run ended with."""
        cells: dict[int, tuple[Key, Kind]] = {}
        was: set[int] = set()
        for t, w in self.ended:
            for key, path in t.paths.items():
                if path[0] == ARGS:
                    cells[path[1]] = key, path
                    v = w.values.get(key, 0)
                    # (its own object, not another cell's, which the search may have tried there)
                    if HEAP[0] <= v < HEAP[1] and not any(
                            v2 == v and k2 != key and t.paths.get(k2, path)[0] not in (ARGS, REGS)
                            for k2, v2 in w.values.items()):
                        was.add(path[1])
        left = cells.keys() - was
        self.runs = 0           # what the search took doesn't count for these
        for arg in sorted(left):
            key, path = cells[arg]
            had = self.layout.kinds.get(path)
            for inp in corpus[:12]:
                inp = inp.but()
                self.layout.kinds[path] = POINTER
                value = inp.set[key] = self.layout.object(key, path)
                before = len(self.ended)
                try:
                    self.check(inp)
                except Limit:
                    return set(left)
                if len(self.ended) > before:
                    if self.ended[-1][1].values.get(key) == value:
                        left = left - {arg}
                    else:
                        self.ended.pop()
            if had is None:
                self.layout.kinds.pop(path, None)
            else:
                self.layout.kinds[path] = had
        return set(left)


@dataclass
class Case(Runner):
    """A function's two versions and what its runs have taught."""
    orig: Original
    addr: int
    name: str
    obj: Path
    run_real: set[int] = field(default_factory=set)
    results: dict[int | str, str] = field(default_factory=dict)       # callee: result, assumed
    takes: tuple[dict[int, int], dict[int, int]] = field(default_factory=lambda: ({}, {}))
    loaded: Loaded | None = None        # ours, if it isn't to come from obj
    ours_again: Trace | None = None # ours on the last input, with other junk
    void_unknown: bool = False      # void, eax differs, and nothing calls it directly
    statics: dict[str, int] = field(default_factory=dict)       # its own statics: where the original's are

    def __post_init__(self) -> None:
        self.orig.flow(self.addr)       # finds where it ends
        self.run_real = self.run_real | load_hints().get(self.addr, Hints()).run
        self.results = {**load_hints().get(self.addr, Hints()).returns, **self.results}
        self.ours = self.loaded or Loaded(self.orig, self.obj, self.name)
        self.pair_statics()
        self.build()

    def pair_statics(self) -> None:
        """Our object's own variables (a function's statics) and functions
        (what atexit gets) are the original's own. Which is which shows in
        what the two refer to; if there isn't exactly one way to pair them,
        the function can't be run."""
        o = self.orig
        lo, hi = next(t for t in self.ours.text if t[0] <= self.ours.entry < t[1])
        f2 = x86flow.Flow(self.ours.read, self.ours.entry, lambda a: lo <= a < hi)
        f1 = x86flow.Flow(o.read, self.addr, o.inside(self.addr))
        own = {place: (key, more) for place, key, more in self.ours.own}
        written = {own[i.addr + i.disp_offset][0] for i in f2.ins.values() if i.addr + i.disp_offset in own
                   and i.ops and i.ops[0].type == x86.X86_OP_MEM and i.name not in ("cmp", "test", "push")
                   and not i.name.startswith(("fld", "fild", "fcom", "fmul", "fadd", "fsub", "fdiv"))}
        code = {n for n, at in self.ours.sections.items() if (at, at) != (lo, lo)
                and any(a == at for a, _ in self.ours.text)}
        # by section kind (data, code): each reference as (what, + this, the access's size)
        mine: tuple[list[tuple[tuple[int, int], int, int]], list[tuple[tuple[int, int], int, int]]] = [], []
        literals: set[int] = set()
        known: set[int] = set()

        def size(i: x86flow.Ins, off: int) -> int:
            return next((op.size for op in i.ops if op.type == x86.X86_OP_MEM), 0) if off == i.disp_offset else 0

        for i in sorted(f2.ins.values(), key=lambda i: i.addr):
            for off, v in i.addresses():
                got = own.get(i.addr + off)
                if got is None:
                    known.add(v)
                elif got[0][0] in code:
                    mine[1].append((*got, 0))
                elif got[0][0] in self.ours.zero or got[0] in written:
                    mine[0].append((*got, size(i, off)))
                else:
                    literals.add(v)
        if not mine[0] and not mine[1]:
            return
        theirs: tuple[list[tuple[int, int]], list[tuple[int, int]]] = [], []
        for i in sorted(f1.ins.values(), key=lambda i: i.addr):
            for off, v in i.addresses():
                if v in known or any(self.same(v, x) for x in literals):
                    continue
                if o.image.fixed[0] <= v < IMAGE[1]:
                    theirs[0].append((v, size(i, off)))
                elif o.text[0] <= v < o.text[1] and v not in f1.ins:
                    theirs[1].append((v, 0))
        statics: dict[tuple[int, int], int] = {}
        for refs, places in zip(mine, theirs):
            ways = pairings(refs, places)
            if len(ways) != 1 and refs is mine[1]:
                ways = [found] if (found := self._by_what_they_touch({r[0] for r in refs}, {p[0] for p in places}, statics)) \
                    else ways
            if len(ways) != 1:
                raise CantRun(f"statics of its own, {len(ways) or 'no'} ways to pair them with the original's: "
                              + ", ".join(sorted({self.ours.names.get(r[0], "?") for r in refs})))
            statics.update(ways[0])
        self.ours.bind(statics)
        self.statics = {self.ours.names.get(k, "?"): v for k, v in statics.items()}

    def _by_what_they_touch(self, ours: set[tuple[int, int]], theirs: set[int],
                            statics: dict[tuple[int, int], int]) -> dict[tuple[int, int], int]:
        """Our functions that atexit gets, each with the only one of the
        original's that refers to the same statics; empty if one has none."""
        o = self.orig
        touched: dict[int, set[int]] = {}
        for at in theirs & o.image.starts:
            f = x86flow.Flow(o.read, at, o.inside(at))
            touched[at] = {v for i in f.ins.values() for _, v in i.addresses()}
        out: dict[tuple[int, int], int] = {}
        for key in ours:
            start = self.ours.sections[key[0]] + key[1]
            end = next((hi for lo, hi in self.ours.text if lo <= start < hi), start)
            wants = {statics[k] + more for place, k, more in self.ours.own if start <= place < end and k in statics}
            fits = [at for at, has in touched.items() if wants and wants <= has]
            if len(fits) != 1 or fits[0] in out.values():
                return {}
            out[key] = fits[0]
        return out

    def build(self) -> None:
        o = self.orig
        self.layout = Layout()
        # what copies a struct where it's pushed writes an argument: it runs itself
        self.run_real = self.run_real | {a for a, s in self.ours.symbols.items()
                                         if copies_plain(s) and o.text[0] <= a < o.text[1]}
        run = o.run | self.run_real
        real = sorted(a for a in run if a != self.addr)
        real_flows = [o.flow(a) for a in real]
        real_code = [(a, o.read(a, o.end(a) - a)) for a in real]
        f1 = x86flow.Flow(o.read, self.addr, o.inside(self.addr))
        f1.solve(o.known, o.chkstk, o.methods)
        lo, hi = next(t for t in self.ours.text if t[0] <= self.ours.entry < t[1])
        f2 = x86flow.Flow(self.ours.read, self.ours.entry, lambda a: lo <= a < hi)
        f2.solve(self._known, o.chkstk, o.methods)
        for f, t in zip((f1, f2), self.takes):
            o.declared(f)
            f.takes.update(t)
            if f.bad:
                raise CantRun(f.bad)
        # entries only our names tell of (the original jumps to them)
        o.image.starts |= {a for a in self.ours.symbols if o.text[0] <= a < o.text[1]}
        self.layout.constants = numbers(f1.constants() | f2.constants(), o.image)
        self.callees: dict[int, Callee] = {}
        code = bytearray(o.read(self.addr, o.end(self.addr) - self.addr))
        for i in f1.ins.values():
            if i.name == "call" and i.target() == self.addr:
                struct.pack_into("<I", code, i.addr - self.addr + 1, ITSELF - i.end & M32)
        own = (self.addr, bytes(code))
        self.one = Side("the original", self.layout, o.image, [*real_code, own], [f1, *real_flows], self.callee,
                        lambda a: None, o.writes, o.bounded, o.spares, self.short_of)
        helpers = []
        for at, _ in self.ours.text:
            if at != lo:
                g = x86flow.Flow(self.ours.read, at, lambda a, at=at: any(x <= a < y for x, y in self.ours.text
                                                                       if x == at))
                g.solve(self._known, o.chkstk, o.methods)
                helpers.append(g)
        self.two = Side("ours", self.layout, o.image, [*real_code, *self.ours.code], [f2, *real_flows, *helpers],
                        self.callee, self.ours.dword, o.writes, o.bounded, o.spares, self.short_of)
        for s in (self.one, self.two):
            o.sites(s)
        self.known(f1, f2)

    def known(self, f1: x86flow.Flow, f2: x86flow.Flow) -> None:
        """What our declaration, the hints and the two flows say of the function."""
        o = self.orig
        m = mangled(self.ours.symbol)
        self.result = m[0] if m else source_results().get(self.name, "H")
        conv = m[2] if m else ("I" if self.ours.symbol.startswith("@") else "")
        self.ecx = conv in ("E", "I", "F") if m else (conv == "I" or f1.reads_first(x86.X86_REG_ECX))
        self.edx = conv in ("I",) or f1.reads_first(x86.X86_REG_EDX)
        self.layout.kinds[(REGS, 0)] = POINTER
        hints = load_hints().get(self.addr, Hints())
        self.layout.hints = hints.cells
        self.layout.outputs = {self._named(c): v for c, v in hints.outputs.items() if not virtual(c)}
        self.layout.unread = {self._named(c): v for c, v in hints.unread.items() if not virtual(c)}
        # * is any object in a virtual one's path
        self.layout.virtual = [(re.compile(re.escape(str(c)).replace(r"\*", ".+")), v, hints.unread.get(c, set()))
                               for c, v in hints.outputs.items() if virtual(c)]
        self.layout.stub_names = self.orig.image.stub_names
        for stub, name in self.layout.stub_names.items():
            if name in FILLS:
                self.layout.unread.setdefault(stub, set()).update((arg, off) for arg, size in FILLS[name].items()
                                                                  for off in range(0, size, 4))
        for name in ("sscanf", "strtol", "strtoul"):
            if a := o.named.get(name):
                self.layout.unread.setdefault(a, set()).update((arg, 0) for arg in o.out_only(a))
        self.orig.image.hinted = {int(m.group(1), 16) & ~3 for h in self.layout.hints
                                  if (m := re.fullmatch(r"\\\[([0-9a-f]{8})\\\]", h.path.pattern))}
        x, y = x86dead.Dead(f1), x86dead.Dead(f2)
        self.dead = x.blocks(), y.blocks()          # blocks no state leads to
        self.dead_ways = x.ways(), y.ways()         # and ways from the others
        self.total = (len(f1.leaders) - len(self.dead[0]), len(f2.leaders) - len(self.dead[1]))

    def again(self, run: set[int], results: dict[int | str, str],
              takes: tuple[dict[int, int], dict[int, int]]) -> Case:
        """The same with other assumptions."""
        return Case(self.orig, self.addr, self.name, self.obj, run, results, takes, self.loaded)

    def more(self, s: Search) -> None:
        """Further runs at the end of a search."""

    def kept_over(self, o: Trace, u: Trace, inp: Input) -> list[tuple[Kind, int]]:
        """Where the two differ only since a call changed something that one
        version loads again after it and the other has kept: which cells, and
        which callees. From then on those don't change them, so that what comes
        after is compared too; whether they may is asked in what's told."""
        if Case.check(self, inp.but(change=0))[0] == "differs":
            return []
        had = set(self.layout.steady)
        changed = {(t.paths[k], t.calls[t.number[k[2]] - 1].target): None for t in (o, u) for k in t.reads
                   if k[0] == CELL and k[2] in t.number}
        some = [c for c in changed if c not in had]
        self.layout.steady |= set(some)
        if not some or Case.check(self, inp)[0] == "differs":
            self.layout.steady = had
            return []
        parts = [some]          # as few as do it: halves left out while it stays so
        while parts:
            part = parts.pop()
            self.layout.steady -= set(part)
            if Case.check(self, inp)[0] == "differs":
                self.layout.steady |= set(part)
                if len(part) > 1:
                    parts += [part[:len(part) // 2], part[len(part) // 2:]]
        return sorted(self.layout.steady - had)

    def told_kept(self, o: Trace, u: Trace, kind: Kind, target: int) -> str:
        """Which of the two loads such a cell again after such a call, and whether the call may change it."""
        after = [{k[2] for k in t.reads if k[0] == CELL and k[2] in t.number
                  and t.paths[k] == kind and t.calls[t.number[k[2]] - 1].target == target} for t in (o, u)]
        cell, call = self.layout.path(kind), self.target(target)
        who = f"only the original loads {cell} again after {call}, ours keeps it" if after[0] and not after[1] else \
            f"only ours loads {cell} again after {call}, the original keeps it" if after[1] and not after[0] else \
            f"{cell} is loaded before {call} in one and after it in the other"
        may = self.orig.may_change(kind, target)
        if target >= CODES:     # a virtual one: the methods that there are at the slot
            there = self.orig.at_slot(self.layout.code_kinds[(target - CODES) // 16][1])
            does = [f"{a:08x}: {m}" for a in there[:200] if (m := self.orig.may_change(kind, a))]
            may = f"{len(does)} of the {len(there)} methods at that slot may: {'; '.join(does[:3])}" if does else ""
        return f"{who} ({may or 'no store to it found in it'})"

    def may_run(self, target: int) -> bool:
        """Whether a callee that only one side calls may be run rather than stood in for."""
        return True

    def _named(self, callee: int | str) -> int:
        """A hint's callee: its address, or an import's stub by its name."""
        if isinstance(callee, int):
            return callee
        stub = next((a for a, n in self.orig.image.stub_names.items() if n == callee), None)
        if stub is None:
            raise CantRun(f"equivcheck.tsv names an import that isn't there: {callee}")
        return stub

    def _known(self, call: x86flow.Ins) -> int | None:
        t = call.target()
        if t == ITSELF:
            return self.orig.takes(self.addr)
        if t is not None and OURS[0] <= t < OURS[1]:
            for lo, hi in self.ours.text:
                if lo <= t < hi:
                    return x86flow.Flow(self.ours.read, t, lambda a, lo=lo, hi=hi: lo <= a < hi).rets()
        return self.orig.known(call)

    def told_sizes(self, target: int) -> dict[int, int]:
        """By argument (-1: ecx), how many bytes a hint says there are where it points."""
        told = load_hints().get(self.addr, Hints()).sizes
        if told and target not in told and target >= CODES:
            return told.get(self.target(target), {})
        return told.get(target, {})

    def short_of(self, target: int, arg: int, off: int) -> bool:
        size = self.told_sizes(target).get(arg)
        return off >= size if size is not None else self.orig.short_of(target, arg, off)

    def callee(self, target: int) -> Callee:
        c = self.callees.get(target)
        if c is None:
            c = self.orig.callee(self.addr if target == ITSELF else target)
            sym = self.ours.symbol if target == ITSELF else self.ours.symbols.get(target)
            if sym:
                m = mangled(sym)
                name = fcompare.plain(sym)
                if m is None and name in source_args():
                    m = ({"X": "X", "_K": "_K"}.get(source_results().get(name, ""), ""), source_args()[name], "")
                if m:
                    masks = masks_of(m[1], m[0] == "hidden")
                    if c.masks is not None:
                        masks = {k: c.masks[k] & masks.get(k, M32) for k in c.masks}
                    else:
                        masks = {k: masks.get(k, M32) for k in range(max((c.takes or 0) // 4, len(masks)))}
                    c = dataclasses.replace(c, reads=c.masks, masks=masks, result=m[0],
                                            sizes=pointed_sizes(sym) or source_sizes().get(name, {}))
                else:
                    c = dataclasses.replace(c, result={"X": "X", "_K": "_K"}.get(source_results().get(name, ""), ""))
            how = self.results.get(target) or target >= CODES and self.results.get(self.target(target))
            if how:
                c = dataclasses.replace(c, result=how)
            if at := self.told_sizes(target):
                c = dataclasses.replace(c, sizes={**c.sizes, **{j: n for j, n in at.items() if j >= 0}})
            self.callees[target] = c
        return c

    def close(self) -> None:
        self.one.close()
        self.two.close()

    def target(self, t: int) -> str:
        if t == ITSELF:
            return "itself"
        if t >= CODES:
            k = (t - CODES) // 16
            if k < len(self.layout.code_kinds):
                return self.layout.path(self.layout.code_kinds[k])
        if t >= IMPORTS:
            return self.orig.image.stub_names.get(t, f"{t:08x}")
        return f"{t:08x}"

    # --- judging ------------------------------------------------------------------

    def same(self, a: int, b: int) -> bool:
        """The original's a and ours b are the same value, or point at the
        same thing: a place in each one's frame, or equal constant data."""
        if a == b or in_frame(a) and in_frame(b):
            return True
        # never what the game writes to: that it starts the same doesn't make it the same
        if OURS[0] <= b < OURS[1] and self.orig.image.fixed[0] <= a < IMAGE[1] \
                and a & ~3 not in self.orig.image.variables:
            mine = self.ours.item(b)
            # all of it, whatever it is; only the zeros that pad a string to a dword may be missing
            size = len(mine) if len(mine) > 4 and not any(mine) else min(len(mine), len(mine.rstrip(b"\0")) + 1)
            return size > 0 and mine[:size] == self.orig.read(a, size)
        return False

    def shown(self, v: int, ours: bool = False) -> str:
        """A value, and the text it points at, if it does."""
        data = b""
        if ours and OURS[0] <= v < OURS[1]:
            data = self.ours.item(v)
        elif self.orig.image.fixed[0] <= v < IMAGE[1]:
            data = self.orig.exe.data(v, 60)
        text = data.split(b"\0")[0]
        if text and all(32 <= c < 127 or c in (9, 10, 13) for c in text):
            return f"{v:08x} ({text[:50].decode()!r})"
        return f"{v:08x}"

    def _this_as_argument(self, c: Call, d: Call) -> bool:
        """Whether a virtual call may take the object as its first argument:
        both sides push it, and a method at that slot doesn't read ecx."""
        if c.target < CODES or not c.args or not d.args or not c.ecx == c.args[0] == d.args[0]:
            return False
        slot = self.layout.code_kinds[(c.target - CODES) // 16][1]
        return any(self.orig.callee(m).ecx is False for m in self.orig.at_slot(slot))

    def compare(self, o: Trace, u: Trace, junk: list[Trace]) -> Difference | None:
        """The first thing the traces differ in, in the order they happened;
        one that may be nothing (soft) only if there's no other, numbers that
        differ in their last bits before the rest of those.
        junk: the original again, with other values where it reads what
        nothing wrote; what varies among those doesn't count."""
        maybe: Difference | None = None

        def differs(a: int, b: int, others: list[int], mask: int = M32) -> bool:
            if self.same(a, b):
                return False
            for x in others:
                d = a ^ x
                for k in range(8):
                    if d >> 8 * k & 0xFF:
                        mask &= ~(0xFF << 8 * k)
            return (a ^ b) & mask != 0

        for k in range(max(len(o.stores), len(u.stores))):
            if k < len(o.stores) and k < len(u.stores):
                for a in sorted(o.stores[k].keys() | u.stores[k].keys()):
                    x, y = self.one.at(a, k), self.two.at(a, k)
                    if x != y and differs(x, y, [self.junk_at[i](a, k) for i in range(len(junk))]):
                        path = self.layout.path(self.layout.kind_of(a))
                        when = f"at call {k + 1} ({self.target(o.calls[k].target)})" if k < len(o.calls) \
                            else "at the end"
                        found = Difference("memory", f"{path}", f"{path} is {self.shown(x)} in the original,"
                                           f" {self.shown(y, True)} in ours, {when}", k,
                                           soft=(maybe_so := rounded(x, y) and a not in o.parts | u.parts),
                                           rounding=maybe_so and near(x, y))
                        if not found.soft:
                            return found
                        maybe = found if maybe is None or found.rounding > maybe.rounding else maybe
            if k >= len(o.calls) and k >= len(u.calls):
                break
            if k >= len(o.calls) or k >= len(u.calls):
                c = (o.calls if k < len(o.calls) else u.calls)[k]
                who = "the original" if k < len(o.calls) else "ours"
                return Difference("calls", f"{who}:{c.target:x}", f"call {k + 1}: only {who} calls"
                                  f" {self.target(c.target)}", k, (c.target,))
            c, d = o.calls[k], u.calls[k]
            n = f"call {k + 1} ({self.target(c.target)})"
            if c.target != d.target:
                later = {x.target for x in u.calls[k:k + 12]}
                only = (c.target, d.target) if c.target not in later else (d.target, c.target)
                return Difference("calls", f"{c.target:x}:{d.target:x}", f"call {k + 1}: the original calls"
                                  f" {self.target(c.target)}, ours {self.target(d.target)}", k, only)
            info = self.callee(c.target)
            if c.takes != d.takes:
                return Difference("takes", f"{c.back:x}", f"{n}: the original pops {c.takes}, ours {d.takes}", k)
            if info.ecx is not False:
                com = info.ecx is None and c.args and c.args[0] and c.ecx != c.args[0] and \
                    self._object_of(c.target, c.args[0])
                if not com and differs(c.ecx, d.ecx, [j.calls[k].ecx for j in junk]):
                    found = Difference("this", f"{c.target:x}", f"{n}: ecx is {self.shown(c.ecx)} in the original,"
                                       f" {self.shown(d.ecx, True)} in ours", k, soft=self._plain_pointer(c.target)
                                       or self._this_as_argument(c, d))
                    if not found.soft:
                        return found
                    maybe = maybe or found
            if info.edx and differs(c.edx, d.edx, [j.calls[k].edx for j in junk]):
                return Difference("this", f"{c.target:x}", f"{n}: edx is {c.edx:08x} in the original,"
                                  f" {d.edx:08x} in ours", k)
            count = c.takes // 4 or min(self.one.count(info, c.back), self.two.count(info, d.back))
            for j in range(min(count, len(c.args), len(d.args))):
                mask = M32 if info.masks is None else info.masks.get(j, M32 if info.more else 0)
                a, b = c.args[j], d.args[j]
                if mask and differs(a, b, [x.calls[k].args[j] for x in junk], mask):
                    narrow = info.masks is None and ((a ^ b) & 0xFFFF == 0 or (a ^ b) & 0xFF == 0)
                    # a word pushed with its register's upper half as it was: an address's, or in ours another
                    # in the run with other junk; or an address's complement (NOT of a whole register for a word)
                    if (a ^ b) & 0xFFFF == 0:
                        x = self.ours_again
                        narrow |= a >> 16 in (TOP >> 16, (TOP >> 16) - 1) or b >> 16 in (TOP >> 16, (TOP >> 16) - 1) \
                            or any(HEAP[0] >> 16 <= (v ^ M32) >> 16 < HEAP[1] >> 16 for v in (a, b)) \
                            or x is not None and k < len(x.calls) and j < len(x.calls[k].args) \
                            and (x.calls[k].args[j] ^ b) >> 16 != 0
                    found = Difference("argument", f"{c.target:x}:{j}", f"{n}: argument {j} is {self.shown(a)} in the"
                                       f" original, {self.shown(b, True)} in ours", k, soft=narrow or rounded(a, b),
                                       rounding=not narrow and near(a, b))
                    if not found.soft:
                        return found
                    maybe = found if maybe is None or found.rounding > maybe.rounding else maybe
                reads = info.reads.get(j, 0) & ~mask if info.reads is not None else 0
                if reads and maybe is None and differs(a, b, [x.calls[k].args[j] for x in junk], reads):
                    maybe = Difference("argument", f"{c.target:x}:{j}:wide", f"{n}: argument {j} is {a:08x} in the"
                                       f" original, {b:08x} in ours: we declare it narrower than what the callee"
                                       f" reads", k, soft=True)
            for j in sorted(c.points.keys() & d.points.keys()):
                if j < 0 and self._plain_pointer(c.target):
                    continue
                for m, ((a, am), (b, bm)) in enumerate(zip(c.points[j], d.points[j])):
                    if m and not (am and bm):
                        break
                    if 0 < info.sizes.get(j, 0) <= 4 * m and 4 * m not in self.orig.through(c.target, j).reads:
                        break
                    if (many := counted().get(c.target)) and many[0] == j and m >= c.args[many[1]] == d.args[many[1]]:
                        break
                    # a callee that's run: its own frame ends at where it returns to
                    if m and a in self.one.sites and b in self.two.sites:
                        break
                    # past the size the callee takes, or at the saved ebp, it's something else
                    if self.orig.bounded(c.target, j) and j + 1 < len(c.args) and 4 * m >= c.args[j + 1] == d.args[j + 1]:
                        break
                    if m and max((c.args[j] if j >= 0 else c.ecx), (d.args[j] if j >= 0 else d.ecx)) + 4 * m >= TOP - 4 \
                            and min((c.args[j] if j >= 0 else c.ecx), (d.args[j] if j >= 0 else d.ecx)) < TOP - 4:
                        break
                    if self.orig.bounded(c.target, j) and j + 1 < len(c.args) and 0 < c.args[j + 1] - 4 * m < 4:
                        am &= (1 << 8 * (c.args[j + 1] - 4 * m)) - 1
                    if 0 < info.sizes.get(j, 0) - 4 * m < 4 \
                            and self.orig.through(c.target, j).bytes.get(4 * m, 0) >> info.sizes[j] - 4 * m == 0:
                        am &= (1 << 8 * (info.sizes[j] - 4 * m)) - 1
                    others = [x.calls[k].points.get(j, c.points[j])[m][0] for x in junk]
                    if am & bm and differs(a, b, others, am & bm):
                        # does the callee read it? Past the first dword it may be another variable
                        through = self.orig.through(c.target, j)
                        # what's straight at the pointer counts, unless all of the callee was seen not to read it
                        unread = 4 * m not in through.reads
                        # an output, by a hint, and nothing seen to the contrary
                        if unread and (j, 4 * m) in self.layout.unread.get(c.target, ()):
                            continue
                        if through.known and through.full and unread:
                            continue
                        found = Difference("pointed", f"{c.target:x}:{j}:{m}", f"{n}: what argument {j} points at"
                                           f"{f'+{4 * m:x}' if m else ''} is {self.shown(a)} in the original,"
                                           f" {self.shown(b, True)} in ours", k,
                                           # bytes no run saw it read: a turn's three, and the frame's own after them
                                           soft=rounded(a, b) or through.known and not unread
                                           and not differs(a, b, others, am & bm & bits_of(through.bytes.get(4 * m, 15)))
                                           or unread and (m > 0 or through.known and
                                                           (through.full or 4 * m in through.always)),
                                           rounding=near(a, b) and not (unread and m > 0))
                        if not found.soft:
                            return found
                        maybe = found if maybe is None or found.rounding > maybe.rounding else maybe
        for r in ("ebx", "esi", "edi", "ebp", "fs:[0]"):
            if o.regs[r] != u.regs[r]:
                return Difference("registers", r, f"{r} at the end is {o.regs[r]:08x} in the original,"
                                  f" {u.regs[r]:08x} in ours", len(o.calls))
        if o.regs["esp"] != u.regs["esp"]:
            return Difference("stack", "esp", f"the original takes {o.regs['esp'] - TOP - 4} bytes off, ours"
                              f" {u.regs['esp'] - TOP - 4}", len(o.calls))
        mask = {"X": 0, "M": 0, "N": 0, "_N": 0xFF, "D": 0xFF, "E": 0xFF, "C": 0xFF, "F": 0xFFFF,
                "G": 0xFFFF}.get(self.result, M32)
        a, b = o.regs["eax"], u.regs["eax"]
        if mask and differs(a, b, [j.regs["eax"] for j in junk], mask):
            return Difference("result", "eax", f"the result is {a & mask:x} in the original, {b & mask:x} in ours",
                              len(o.calls))
        a, b = o.regs["edx"], u.regs["edx"]
        if self.result in ("_J", "_K") and differs(a, b, [j.regs["edx"] for j in junk]):
            return Difference("result", "edx", f"the result's upper half is {a:x} in the original, {b:x} in ours",
                              len(o.calls))
        a, b = o.regs["eax"], u.regs["eax"]
        if self.result == "X" and differs(a, b, [j.regs["eax"] for j in junk]):
            read = self.orig.result_read(self.addr)
            if read:
                return Difference("void", "eax", f"we declare it void, but the original returns {a:x} (ours leaves"
                                  f" {b:x}) and the call before {read:08x} uses it", len(o.calls))
            self.void_unknown |= read is None
        if self.result in ("M", "N") and o.st0 != u.st0:
            return Difference("result", "st0", f"the result is {o.st0:016x} in the original, {u.st0:016x} in ours",
                              len(o.calls))
        return maybe

    def _plain_pointer(self, target: int) -> bool:
        """Whether target is a function pointer out of a global, or a field of
        an object (a sort's comparison, not a slot of a virtual table, which
        an object has at its start), or what a function gave back: no method, so ecx is nothing to it."""
        k = (target - CODES) // 16
        if not 0 <= k < len(self.layout.code_kinds):
            return False
        holder = self.layout.code_kinds[k][0]
        return holder == GLOBAL or not any(at == 0 and what == holder and of not in (ARGS, REGS, RETS)
                                           for (of, at), what in self.layout.shapes.items())

    def _object_of(self, target: int, this: int) -> bool:
        """Whether target came from the virtual table of the object at this
        (a call the way COM does it, with no this in ecx)."""
        k = (target - CODES) // 16
        if not 0 <= k < len(self.layout.code_kinds) or not HEAP[0] <= this < HEAP[0] + SLOT * len(self.layout.slots):
            return False
        table = self.layout.code_kinds[k][0]
        return self.layout.shapes.get((self.layout.kind_of(this)[0], 0)) == table

    def check(self, inp: Input) -> tuple[str, Trace, Trace | None, Difference | None, Input]:
        """Run both on inp: ('ok'|'skip'|'junk'|'differs', the traces, ...)."""
        o, w, inp = self.first(inp)
        if o.status != "ok":
            return "skip", o, None, None, inp
        u = self._go(self.two, w)
        d = self._judge(o, u, [], w)
        if d is None:
            return "ok", o, u, None, inp
        # again with other junk: does the original's own behaviour rest on it?
        others: list[Trace] = []
        self.junk_at: list[Callable[[int, int], int]] = []
        for j in (2, 3, 4):
            w2 = self.world(inp.but(junk=j))
            w2.values = w.values
            t = self._go(self.one, w2)
            if t.status != "ok" or [c.target for c in t.calls] != [c.target for c in o.calls] \
                    or [s.keys() for s in t.stores] != [s.keys() for s in o.stores]:
                return "junk", o, u, None, inp
            others.append(t)
            stores = t.stores
            self.junk_at.append(lambda a, k, stores=stores: self._stored(stores, a, k))
        w2 = self.world(inp.but(junk=2))
        w2.values = w.values
        self.ours_again = self._go(self.two, w2)
        o = self._go(self.one, w)
        u = self._go(self.two, w)
        d = self._judge(o, u, others, w)
        return ("differs" if d else "ok"), o, u, d, inp

    def check_stopped(self, inp: Input) -> tuple[list[set[int]], list[set[Way]], Difference | None] | None:
        """Both on an input the original doesn't get through, as it is: a null
        pointer used, a loop of billions. The blocks and ways of each that count, if
        both stop at the same: they've done the same by then, or what differs.
        In a loop without an end, only what came before the last call both
        made; where both stop at one address, what's stored since the last
        call counts where both did."""
        def go(junk: int) -> tuple[Trace, Trace, int, bool] | None:
            o = self._go(self.one, w if junk == 1 else other(junk))
            u = self._go(self.two, w)
            if "ok" in (o.status, u.status):
                return None
            at, there = o.fault[1], u.fault[1]
            same = o.status == u.status == "fault" and len(o.calls) == len(u.calls) and o.fault[2] == u.fault[2] \
                and (at == there or max(at, there) < 0x1000)
            if not same and "limit" not in (o.status, u.status):
                return None
            return o, u, min(len(o.calls), len(u.calls)), same

        def other(junk: int) -> World:
            x = self.world(inp.but(junk=junk))
            x.values = w.values
            return x

        def cut(t: Trace, n: int, last: set[int]) -> Trace:
            stores = [*t.stores[:n], {a: v for a, v in (t.stores[n] if n < len(t.stores) else {}).items() if a in last}]
            return dataclasses.replace(t, calls=t.calls[:n], stores=stores, regs=dict.fromkeys(
                ("ebx", "esi", "edi", "ebp", "fs:[0]", "esp", "eax", "edx"), 0), st0=0)

        w = self.world(inp)
        got = go(1)
        if got is None:
            return None
        o, u, n, same = got
        both = o.stores[n].keys() & u.stores[n].keys() if same else set()
        blocks = [side.reached(None if same else n) for side in (self.one, self.two)]
        ways = [side.went(None if same else n) for side in (self.one, self.two)]
        self.ours_again, self.junk_at = None, []
        d = self.compare(cut(o, n, both), cut(u, n, both), [])
        if d:
            others = []
            for j in (2, 3, 4):
                t = self._go(self.one, other(j))
                if t.status != o.status or [c.target for c in t.calls[:n]] != [c.target for c in o.calls[:n]] \
                        or len(t.stores) <= n or [x.keys() for x in t.stores[:n]] != [x.keys() for x in o.stores[:n]]:
                    return None
                others.append(cut(t, n, both))
                self.junk_at.append(lambda a, k, stores=t.stores: self._stored(stores, a, k))
            self.ours_again = self._go(self.two, other(2))
            if go(1) is None:
                return None
            d = self.compare(cut(o, n, both), cut(u, n, both), others)
        return blocks, ways, d

    def _stored(self, stores: list[dict[int, int]], a: int, k: int) -> int:
        for s in range(k, -1, -1):
            if a in stores[s]:
                return stores[s][a]
        return self.one.at(a, k)

    def _judge(self, o: Trace, u: Trace, junk: list[Trace], w: World) -> Difference | None:
        if u.status == "ok":
            return self.compare(o, u, junk) if junk or self._quick(o, u) else None
        # ours didn't get through: what it did before tells more, if it differs
        at = u.fault[0]
        ins = self.two.flow.ins.get(at)
        off = at - self.ours.entry
        if u.status == "limit":
            return Difference("limit", "limit", f"ours doesn't end ({u.why})", len(u.calls))
        return Difference("fault", f"{off:x}", f"ours stops at +{off:x}"
                          f" ({ins.text if ins else '?'}): {u.fault[1]:08x}", len(u.calls))

    def _quick(self, o: Trace, u: Trace) -> bool:
        self.ours_again = None
        self.junk_at = []
        return self.compare(o, u, []) is not None


# --- choosing inputs ----------------------------------------------------------------

HINTS = game.CONFIG / "equivcheck.tsv"


def virtual(callee: int | str) -> bool:
    """Whether a hint's callee is a virtual one's path."""
    return isinstance(callee, str) and callee.startswith("[")


@functools.cache
def load_hints() -> dict[int, Hints]:
    """config/equivcheck.tsv: the values some cells are to have, where the
    search doesn't find its way by itself. One a line: the function's
    address, the cell's path as the reports print it (* for any hex digits),
    its values, comma-separated (= before the first: in every run, for a
    cell that never has another), and a note. Or, for the path, what a call
    leaves somewhere: CALLEE>arg0+4, CALLEE>ecx+4, CALLEE>[address], an
    import by its name, a virtual one by its path, where * is any object:
    [*+a8]>arg0;
    CALLEE>out arg0+4 where the callee doesn't read it first, so that what
    was there isn't compared. Or run, with callees' addresses for values: they
    run themselves, as with --real; or longer, with how many times what a
    run may do at most (a loop over a picture); or size
    CALLEE arg1, with how many bytes there are where that argument points: no
    more are compared, nor written by a call that's stood in for (0: none; ecx
    for arg1: only the latter);
    or returns, with callees
    (addresses, or a virtual one's path) that give back the place they were
    told to write to. What a virtual call returns is its pointer's path,
    [[ecx+0]+98](); an import's, its name: lstrlenW(). A dword
    that .data starts with a value for, and that no store shows to change,
    changes for the functions that have it here."""
    out: dict[int, Hints] = {}
    if not HINTS.exists():
        return out
    for n, line in enumerate(HINTS.read_text().splitlines(), 1):
        if not line.strip() or line.startswith("#"):
            continue
        c = line.split("\t")
        try:
            addr, path, values = int(c[0], 16), c[1], [v.strip() for v in c[2].split(",")]
            of = out.setdefault(addr, Hints())
            if path == "run":
                of.run |= {int(v, 16) for v in values}
                continue
            if path == "returns":
                of.returns |= {v if v.startswith("[") else int(v, 16): "hidden" for v in values}
                continue
            if path == "longer":
                of.times = int(values[0], 16)
                continue
            m = re.fullmatch(r"size (\S+) (?:arg(\d+)|ecx)", path)
            if m:
                to: int | str = m.group(1) if m.group(1).startswith("[") else int(m.group(1), 16)
                of.sizes.setdefault(to, {})[int(m.group(2) or -1)] = int(values[0], 16)
                continue
            m = re.fullmatch(r"([0-9a-f]{8}|[A-Z]\w+|\[.+\])>(out )?(?:arg(\d+)|(ecx)|\[([0-9a-f]{8})\])(?:\+([0-9a-f]+))?", path)
            if m:
                callee: int | str = m.group(1) if re.match(r"[A-Z\[]", m.group(1)) else int(m.group(1), 16)
                at = int(m.group(5) or "0", 16) + int(m.group(6) or "0", 16)
                arg = None if m.group(5) else -1 if m.group(4) else int(m.group(3))
                of.outputs.setdefault(callee, []).append((arg, at, [int(v, 16) for v in values]))
                if m.group(2):
                    of.unread.setdefault(callee, set()).add((arg, at))
                continue
            always = values[0].startswith("=")
            values = [v.removeprefix("=") for v in values]
            for v in values:
                if not v.startswith("@"):
                    int(v.removeprefix("|"), 16)
        except (IndexError, ValueError):
            raise SystemExit(f"{HINTS.name}:{n}: want address, path, values[, note]")
        of.cells.append(Hint(re.compile(re.escape(path).replace(r"\*", "[0-9a-f]+")), values, always))
    return out


SETTERS = ("cmp", "test", "dec", "inc", "sub", "add", "and", "or", "xor", "neg", "sar", "shr", "shl", "fcomp",
           "fcom", "fcompp", "sbb")


@dataclass
class Result:
    addr: int
    name: str
    status: str
    verdict: str = "agrees"
    reached: tuple[int, int] = (0, 0)
    total: tuple[int, int] = (0, 0)
    runs: int = 0
    skipped: int = 0
    stops: list[str] = field(default_factory=list)      # where the original's runs that didn't end stopped
    junk: int = 0
    found: list[tuple[str, Difference, int, str]] = field(default_factory=list)  # class, what, times, story
    notes: list[str] = field(default_factory=list)
    seconds: float = 0
    missing: list[int] = field(default_factory=list)
    unreached: str = ""         # both sides' blocks no run came to, as tools/blocks.py writes them
    code: str = ""              # tools/hooktable.py's hash of ours, if it was asked for

    def percent(self) -> int:
        r, t = sum(self.reached), sum(self.total)
        return 100 * r // t if t else 0


# seconds of the processor's for one function: only the largest take more. Its own time, so that what else
# the machine does changes nothing; --time stretches it where the machine itself is slower
LONGEST = 240 * float(os.environ.get("E2150_EQUIV_TIME", "1"))


# what makes one sweep another (--seed, --lead, --change): the made-up inputs' seed, 0 the function's own; the
# side whose blocks and comparisons are gone after first, 0 the original's; and how many inputs more on which the
# calls change memory
SEED = int(os.environ.get("E2150_EQUIV_SEED", "0"))
LEAD = int(os.environ.get("E2150_EQUIV_LEAD", "0"))
CHANGING = int(os.environ.get("E2150_EQUIV_CHANGE", "0"))


SETTLING = 600      # runs before what stands between the tool and a verdict is looked at


def reading() -> float:
    """Seconds for the runs that tell what one callee does with its arguments."""
    return LONGEST / 8



Way = tuple[int, int]       # from a block to the next


class Search:
    """Runs a case on inputs chosen to reach what hasn't been."""

    def __init__(self, case: Case | CalleeRun, runs: int, stop_at_first: bool = False, seed: int = 0,
                 until: float = float("inf")) -> None:
        self.case = case
        self.until = until          # the time to stop at
        self.limit = runs
        self.stop_at_first = stop_at_first
        self.seed = seed or (mix(case.addr, SEED) if SEED else case.addr)
        self.n = self.skipped = self.junk = 0
        self.stops: Counter[str] = Counter()
        self.taught: dict[Kind, list[int]] = {}     # values that led somewhere new, by where they're read
        self.always = False         # every input has the calls write their arguments
        self.full = False           # no room left for the objects its pointers point at
        self.reached: tuple[set[int], set[int]] = (set(), set())
        self.stopped: tuple[set[int], set[int]] = (set(), set())    # only in runs that stop, both at the same
        # the same for the ways from block to block: a wrong one may lead to a block other runs came to
        self.ways: tuple[set[Way], set[Way]] = (set(), set())
        self.stopped_ways: tuple[set[Way], set[Way]] = (set(), set())
        self.reach: dict[tuple[int, int], list[Input]] = {}     # (side, block): inputs that get there
        self.found: dict[tuple[str, str, str], tuple[Difference, int, Input]] = {}
        self.corpus: list[Input] = []
        self.dead: dict[tuple[int, int, int], int] = {}         # a way: the rounds of steering that failed
        self.deepest: dict[int, tuple[int, Input]] = {}         # by the block of the side that leads: most blocks
        self.sizes: dict[tuple[str, str, str], int] = {}

    def kind_of_run(self, inp: Input) -> str:
        return "calls change memory" if inp.change else "calls write their arguments" \
            if inp.clobber and not self.always else ""

    def tryout(self, inp: Input) -> bool:
        """Run it; whether it reached a new block on either side."""
        self.n += 1
        given = inp
        try:
            got, o, u, d, inp = self.case.check(inp)
            if isinstance(self.case, Case) and self.case.unmended.status != "ok" \
                    and (self.case.unmended.blocks - self.reached[0] - self.stopped[0]
                         or self.case.unmended.ways - self.ways[0] - self.stopped_ways[0]):
                self.stop_alike(self.case, given)
        except Limit as e:
            self.full = True
            self.skipped += 1
            self.stops[f"a limit: {e}"] += 1
            return False
        if got == "skip":
            self.skipped += 1
            self.stops[f"{o.fault[0]:08x} {o.why}" if o.status == "fault" else o.why] += 1
            return False
        if got == "junk":
            self.junk += 1
            return False
        shown = True
        nan = False
        if d and not d.soft and isinstance(self.case, Case):
            # a comparison with what's no number: the two compilers' differ there (docs/HOOK.md)
            nan = self.no_number(self.case, inp)
        if d and not nan and (inp.change or inp.clobber and not self.always):
            # does it take the calls' doings to make them differ?
            plain = self.case.check(inp.but(change=0, clobber=self.always))
            if plain[0] == "differs":
                got, o, u, d, inp = plain
            elif not d.soft and u is not None and inp.change and (over := self.kept(o, u, inp)) is not None:
                got, o, u, d, inp = over        # with those as they were
            elif not d.soft and u is not None and not self.calls_doing(inp, o, u, d, plain[1:3]):
                shown = False
        new = False
        for side, t in ((0, o), (1, u)):
            if t is None:
                continue
            for b in t.blocks:
                if side == LEAD and len(t.blocks) > self.deepest.get(b, (0, inp))[0]:
                    self.deepest[b] = len(t.blocks), inp
                if b not in self.reached[side]:
                    self.reached[side].add(b)
                    new = True
                k = self.reach.setdefault((side, b), [])
                if len(k) < 4:
                    k.append(inp)
            if t.ways - self.ways[side]:
                self.ways[side].update(t.ways)
                new |= isinstance(self.case, Case)      # of a callee, only what each of its blocks does is asked
        if new:
            self.corpus.append(inp)
        if d:
            key = ("only for a value that is no number" if nan else self.kind_of_run(inp) if shown else "", d.what, d.where)
            old = self.found.get(key)
            size = len(o.reads) + len(o.calls)
            if old is None or size < self.sizes.get(key, M32):
                self.sizes[key] = size
                if u is not None:
                    n1, n2 = (Counter(c.target for c in x.calls) for x in (o, u))
                    d.uneven = [t for t in n1 | n2 if n1[t] != n2[t]]
                self.found[key] = (d, (old[1] if old else 0) + 1, inp)
            else:
                self.found[key] = (old[0], old[1] + 1, old[2])
        return new

    def kept(self, o: Trace, u: Trace, inp: Input) -> tuple[str, Trace, Trace | None, Difference | None, Input] | None:
        """What's left of a difference once calls don't change what one side
        kept over them; that itself is told as a difference of its own."""
        case, got = self.case, None
        assert isinstance(case, Case)
        for _ in range(8):
            some = case.kept_over(o, u, inp)
            if not some:
                break
            for kind, target in some:
                d = Difference("kept", f"{case.layout.path(kind)}:{case.target(target)}",
                               case.told_kept(o, u, kind, target), len(o.calls), soft=True)
                self.found["calls change memory", d.what, d.where] = d, 1, inp
            got = case.check(inp)
            _, o, now, d2, inp = got
            if got[0] != "differs" or d2 is None or d2.soft or now is None:
                break
            u = now
        return got

    def no_number(self, case: Case, inp: Input) -> bool:
        """Whether a difference is there only because the two compilers' code
        takes a comparison with what's no number different ways: with each
        such comparison coming out equal, in both, nothing differs. (Code for
        x < y and for y > x, or for !(x >= y), agrees on two that are equal;
        code for x <= y doesn't, and still disagrees.)"""
        for side in (case.one, case.two):
            side.ordered(True)
        try:
            how, _, _, d, _ = case.check(inp)
            return (case.one.unordered or case.two.unordered) and (how == "ok" or how == "differs" and d is not None and d.soft)
        finally:
            for side in (case.one, case.two):
                side.ordered(False)

    def calls_doing(self, inp: Input, o: Trace, u: Trace, d: Difference,
                    plain: tuple[Trace, Trace | None] | None = None) -> bool:
        """Whether two values passed to a call differ by what the made-up
        calls before it did (they wrote where their arguments point, or
        changed memory), and not by what each side loads: without that both
        (or with memory as the calls left it from the start) both come to the
        call and pass the same; or, by giving each thing they
        loaded another value, only one side's rests on what a call left in the
        frame, or both rest on the same fields and one loaded a field again
        after a call. Only arguments are looked at: anything else is taken for
        the calls' doing."""
        if d.what not in ("argument", "this") or d.call >= min(len(o.calls), len(u.calls)):
            return True
        n = d.call
        j = int(d.where.split(":")[1]) if d.what == "argument" else -1

        def passed(a: Trace, b: Trace) -> tuple[int, int] | None:
            """What both pass there, if they come to it by the same calls."""
            for t in (a, b):
                if len(t.calls) <= n or [c.target for c in t.calls[:n + 1]] != [c.target for c in o.calls[:n + 1]]:
                    return None
            x, y = a.calls[n], b.calls[n]
            if j >= min(len(x.args), len(y.args)):
                return None
            return (x.ecx, y.ecx) if j < 0 else (x.args[j], y.args[j])

        case = self.case
        assert isinstance(case, Case)
        info = case.callee(o.calls[n].target)
        mask = M32 if j < 0 else 0xFFFF if info.masks is None else info.masks.get(j, M32)

        def alike(x: int, y: int) -> bool:
            """As compare() has it: the upper half may be the register's as it was."""
            return case.same(x, y) or (x ^ y) & mask == 0

        there = passed(o, u)
        got = passed(plain[0], plain[1]) if plain is not None and plain[1] is not None else None
        if there is None or got is not None and alike(*got):
            return True
        if inp.change:
            # memory that's from the start what the calls made of it, first or last, and stays so
            w = self.case.world(inp)
            self.case._go(self.case.one, w)
            self.case._go(self.case.two, w)
            cells = sorted((k for k in w.values if k[0] == CELL), key=lambda k: o.number.get(k[2], u.number.get(k[2], 0)))
            for order in (cells[::-1], cells):
                still = {(CELL, k[1], 0): w.values[k] for k in order}
                w2 = self.case.world(inp.but(change=False, set={**inp.set, **still}))
                try:
                    got = passed(self.case._go(self.case.one, w2), self.case._go(self.case.two, w2))
                except (Limit, Wild):
                    continue
                if got is not None:
                    return alike(*got)
        paths = {**u.paths, **o.paths}
        # (the nearest before the call; what was left in the frame first)
        left = [k for t in (o, u) for k in sorted((k for k in t.reads[:t.calls[n].read + 2][::-1] if k[0] in (CELL, MADE)),
                                                  key=lambda k: k[0] != MADE)[:64]]
        rests: tuple[set[Key], set[Key]] = set(), set()         # what each side's value rests on
        for key in dict.fromkeys(left):
            old = self.case.world(inp).value(key, paths[key])
            for v in (old + 1 & M32, mix(inp.seed, 17, *key) & 0xF):
                w = self.case.world(inp.but(set={**inp.set, key: v}))
                try:
                    now = passed(self.case._go(self.case.one, w), self.case._go(self.case.two, w))
                except (Limit, Wild):
                    continue
                for side in (0, 1):
                    if now and now[side] != there[side]:
                        rests[side].add(key)
        made = [{k for k in r if k[0] == MADE} for r in rests]
        if made[0] or made[1]:
            # one kept what was there before; two that both load something a call left differ in what they load
            return not made[0] & made[1] and not all(any(k[2] == 0 for k in m) for m in made)
        # one still has what it stored in a field, the other loads that field after a call
        for side, t in ((0, o), (1, u)):
            if any(k[0] == CELL and k[2] and st.get(k[1]) == there[side] for k in rests[1 - side] - rests[side]
                   for st in t.stores[:n + 1]):
                return True
        # the same things, one of them loaded again after a call
        return rests[0] != rests[1] and {paths[k] for k in rests[0]} == {paths[k] for k in rests[1]}

    def stop_alike(self, case: Case, inp: Input) -> None:
        """What an input reaches that has the original stop, if ours does so too."""
        try:
            got = case.check_stopped(inp)
        except Wild:            # its stack is gone: nothing to compare
            return
        if got is None:
            return
        blocks, ways, d = got
        if d is None or d.soft:
            for side in (0, 1):
                self.stopped[side].update(blocks[side])
                self.stopped_ways[side].update(ways[side])
        elif blocks[0] - self.reached[0] - self.stopped[0] or ways[0] - self.ways[0] - self.stopped_ways[0]:
            # what's passed to a call before they stop differs as in any run, unless nothing set it
            w = case.world(inp)
            shown = self.calls_doing(inp, case._go(case.one, w), case._go(case.two, w), d)
            key = ("runs that stop" if shown else "", d.what, d.where)
            old = self.found.get(key)
            self.found[key] = (old[0], old[1] + 1, old[2]) if old else (d, 1, inp)

    def seen(self) -> tuple[set[int], set[int]]:
        """Each side's blocks that runs came to, those that stop there too."""
        return self.reached[0] | self.stopped[0], self.reached[1] | self.stopped[1]

    def untaken(self) -> tuple[list[Way], list[Way]]:
        """Each side's ways that no run took between blocks that runs came
        to, but those no state leads to."""
        assert isinstance(self.case, Case)
        out: tuple[list[Way], list[Way]] = [], []
        for side, s in ((0, self.case.one), (1, self.case.two)):
            f, seen = s.flow, self.seen()[side]
            gone = self.ways[side] | self.stopped_ways[side] | self.case.dead_ways[side]
            out[side].extend((b, t) for b in f.leaders if b in seen and len(f.succ.get(f.last(b), [])) > 1
                             for t in f.succ[f.last(b)] if t in seen and (b, t) not in gone)
        return out

    def done(self) -> bool:
        return self.full or time.process_time() > self.until or self.n >= self.limit or (self.stop_at_first and any(not k[0] and not v[0].soft
                                                                   for k, v in self.found.items())) \
            or sum(v[1] for v in self.found.values() if not v[0].soft) > 60

    def late(self) -> bool:
        """Whether the time for what comes after the blocks is up too: the
        comparisons' edges, and the last seeds."""
        return time.process_time() > self.until + LONGEST / 8

    def search(self, rounds: int = 4) -> None:
        """Up to so many rounds of steering for each way not taken; called
        again, it goes on from where it was."""
        k = 0
        first = self.n
        times = load_hints().get(self.case.addr, Hints()).times
        if times:
            self.case.layout.limits = (LONG[0] * times, LONG[1] * times, LONG[2] * times)
        while k < 12 and not self.done():
            self.tryout(Input(mix(self.seed, first + k), small=(1, 2, 0)[k % 3], clobber=self.always or k % 4 == 3))
            k += 1
            if k == 6 and self.skipped == self.n and not times:
                self.case.layout.limits = LONG
            if k == 9 and self.skipped == self.n and not self.always:
                # it needs what a call writes over a local set before
                self.always = True
                k = 0
        dead = self.dead
        while not self.done():
            # where only runs that stop get to, once more is enough; the blocks first, then the ways between
            open_ = [f for f in self.frontiers() if dead.get(f, 0) < (1 if f[1:] in self.stopped_ways[f[0]] else rounds)]
            open_ = [f for f in open_ if f[2] not in self.reached[f[0]]] or open_
            if not open_:
                break
            for f in open_:
                if self.done():
                    break
                if f[1:] in self.ways[f[0]]:
                    continue
                if not self.steer(*f, dead.get(f, 0)):
                    dead[f] = dead.get(f, 0) + 1
        self.together()
        self.edges()
        # what's left: more seeds over what was reached, and calls that change things
        left = max(40, min(200, self.limit // 3))
        base = self.corpus or [Input(mix(self.seed, 1))]
        for j in range(left):
            if self.full or self.late() or sum(v[1] for v in self.found.values()) > 60 \
                    or self.stop_at_first and self.done():
                break
            b = base[j % len(base)]
            self.tryout(b.but(seed=b.seed if j % 5 == 0 else mix(self.seed, 1000 + j), small=j % 3,
                              change=int(j % 4 == 1), clobber=self.always or j % 4 == 2))
        until = time.process_time() + LONGEST / 4
        for j in range(CHANGING if isinstance(self.case, Case) else 0):
            if self.full or time.process_time() > until or sum(v[1] for v in self.found.values()) > 60:
                break
            b = base[j % len(base)]
            self.tryout(b.but(seed=b.seed if j % 2 else mix(self.seed, 7000 + j), change=2 + j, clobber=self.always))
        if isinstance(self.case, Case):
            self.case.more(self)

    def together(self) -> None:
        """For the blocks still not reached: the values that led somewhere, or
        the constants the code has, several at once, their bits together. A
        flag tested on one way may have to be set beside another tested before."""
        flags = sorted({op.imm for f in (self.case.one.flow, self.case.two.flow) for i in f.ins.values()
                        if i.name in ("test", "and") for op in i.ops if op.type == x86.X86_OP_IMM
                        and op.imm > 0 and op.imm & op.imm - 1 == 0})
        for side, block, want in self.frontiers()[:24]:
            starts = self.reach.get((side, block), [])
            if (block, want) in self.ways[side] | self.stopped_ways[side] or not starts:
                continue
            for j in range(24):
                # past the limit on runs, as the edges are
                if self.full or time.process_time() > self.until or sum(f[1] for f in self.found.values()) > 60 \
                        or self.stop_at_first and self.done():
                    return
                if (block, want) in self.ways[side]:
                    break
                try:
                    t, w, inp = self.case.first(starts[j % len(starts)])
                except Limit:
                    self.full = True
                    return
                more: dict[Key, int] = {}
                for n, (key, kind) in enumerate(t.paths.items()):
                    known = self.taught.get(kind)
                    if known and (r := mix(self.seed, block, want, j, n)) % 4:
                        more[key] = known[r % len(known)]
                        for other in set(known):
                            if mix(r, other) % 2:
                                more[key] |= other
                    elif not known and flags and w.values.get(key, M32) < 0x10000 and mix(self.seed, block, j, n) % 2:
                        more[key] = w.values[key]
                        for k, flag in enumerate(flags):
                            if mix(self.seed, block, want, j, n, k) % 2:
                                more[key] |= flag
                self.tryout(inp.but(set={**inp.set, **more}))

    def edges(self) -> None:
        """Each comparison's own edge: equal, one more, one less, on the
        input that got furthest through its block."""
        s = (self.case.one, self.case.two)[LEAD]
        for block, (_, inp) in sorted(self.deepest.items()):
            end = s.flow.last(block)
            if len(s.flow.succ.get(end, [])) < 2:
                continue
            ins = self.setter(s.flow, block, end)
            if ins is None:
                continue
            if self.late():
                return
            s.set_probe(ins)
            try:
                t, w, inp = self.case.first(inp)
                if LEAD and t.status == "ok":
                    t = self.case._go(s, w)
            except Limit:
                self.full = True
                return
            finally:
                s.set_probe(None)
            if t.status != "ok" or not t.probed:
                continue
            for n, (key, v) in enumerate(self.guesses(s, ins, t, w, end, 0)):
                if n >= 8:
                    break
                if self.full or self.late() or sum(f[1] for f in self.found.values()) > 60 \
                        or self.stop_at_first and self.done():
                    return
                self.tryout(inp.but(set={**inp.set, key: v}))

    def frontiers(self) -> list[tuple[int, int, int]]:
        """(side, a reached block, one it leads to where no run has gone from it), but those no state leads to"""
        out: list[tuple[int, int, int]] = []
        for side, s in ((0, self.case.one), (1, self.case.two)):
            gone = self.ways[side] | (self.case.dead_ways[side] if isinstance(self.case, Case) else set())
            for b in sorted(self.reached[side]):
                if b in s.flow.ins:
                    out += [(side, b, t) for t in s.flow.succ.get(s.flow.last(b), []) if (b, t) not in gone
                            and (t not in self.reached[side] or isinstance(self.case, Case))]
        return sorted(out, key=lambda f: (f[2] in self.reached[f[0]], f[0] != LEAD))

    def steer(self, side: int, block: int, want: int, round_: int) -> bool:
        case = self.case
        s = (case.one, case.two)[side]
        end = s.flow.last(block)
        # what sets the flags the branch tests, here or in the block before
        ins = self.setter(s.flow, block, end)
        starts = self.reach.get((side, block), [])
        if not starts:
            return False
        inp = starts[round_ % len(starts)]
        s.set_probe(ins)
        try:
            o, w, inp = case.first(inp)
            t = case._go(case.two, w) if side and o.status == "ok" else o
        except Limit:
            self.full = True
            return False
        finally:
            s.set_probe(None)
        if t.status != "ok":
            return False
        tries = 0
        cap = (24, 60, 90, 120)[min(round_, 3)]
        done: set[tuple[Key, int]] = set()
        changes = self.guesses(s, ins, t, w, end, round_)
        if round_ >= 2:
            changes = iter(sorted(set(changes), key=lambda c: mix(block, round_, c[1], *c[0])))
        for change in changes:
            if change in done:
                continue
            done.add(change)
            tries += 1
            if tries > cap or self.done():
                break
            self.tryout(inp.but(set={**inp.set, change[0]: change[1]}))
            if (block, want) in self.ways[side]:
                if (kind := t.paths.get(change[0])) is not None:
                    self.taught.setdefault(kind, []).append(change[1])
                return True
        # or another seed altogether, with the same choices
        for j in range(4):
            if self.done():
                break
            self.tryout(inp.but(seed=mix(self.seed, block, want, round_, j), small=j % 3))
            if (block, want) in self.ways[side]:
                return True
        return False

    def setter(self, flow: x86flow.Flow, block: int, end: int) -> x86flow.Ins | None:
        # a table's index was compared with how many there are; what's between only looks it up
        names = ("cmp",) if end in flow.tables else SETTERS
        for _ in range(3):
            for i in reversed(flow.body(block)):
                if i.addr <= end and i.name in names and i.ops:
                    return i
            before = [b for b in flow.leaders if block in flow.succ.get(flow.last(b), [])]
            if len(before) != 1:
                return None
            block = before[0]
            end = flow.last(block)
        return None

    def guesses(self, s: Side, ins: x86flow.Ins | None, t: Trace, w: World, end: int,
                round_: int) -> Iterator[tuple[Key, int]]:
        """Values for what was read before the branch, likeliest first; but a
        virtual table is where it is, and an object that has one is met at
        its start: a pointer to the one isn't steered, nor one to the other into its middle."""
        layout = self.case.layout
        tables = {shape for (shape, _), kind in layout.kinds.items() if kind == CODE and shape > RETS}
        objects = {shape for (shape, at), to in layout.shapes.items() if at == 0 and to in tables}
        for key, v in self._guesses(s, ins, t, w, end, round_):
            shape = layout.shapes.get(t.paths[key])
            if shape in tables or shape in objects and HEAP[0] <= v < HEAP[1] and v != layout.object_at(v)[0] + SLOT_BASE:
                continue
            yield key, v

    def _guesses(self, s: Side, ins: x86flow.Ins | None, t: Trace, w: World, end: int,
                 round_: int) -> Iterator[tuple[Key, int]]:
        layout = self.case.layout
        table = s.flow.tables.get(end)
        probes = t.probed[-1:] + t.probed[:1] + t.probed[1:-1]
        if round_ and probes:
            # worked out from what was read: shifted, or from two cells
            near = list(dict.fromkeys(reversed(t.reads[:probes[0][2] + 1])))[:8]
            for key in near:
                for x in probes[0][:2]:
                    for sh in (3, 2, 1, 4, 5):
                        yield key, x << sh & M32
            for key in near:
                for other in near:
                    if other != key and w.values.get(other, 0) < HEAP[0]:
                        for d in (0, 1, -1):
                            yield key, w.values.get(other, 0) + d & M32
        if ins is not None:
            width = ins.ops[0].size or 4
            m = (1 << 8 * width) - 1
            for a, b, upto in probes[:2 + round_ * 3]:
                recent = list(dict.fromkeys(reversed(t.reads[:upto + 1])))[:8 + 8 * round_]
                if ins.name in ("test", "and"):
                    wants = [a | b, a & ~b & m, 0, b, a ^ (b & -b), 1]
                    pairs = [(a, x) for x in wants]
                elif ins.name in ("dec", "inc", "or", "neg", "shr", "sar", "shl"):
                    pairs = [(a, x) for x in (1, 0, 2, M32 & m, 3)]
                elif ins.name == "add":
                    pairs = [(a, -b & m), (b, -a & m), (a, 0), (a, 1 - b & m)]
                else:
                    pairs = [(a, b), (b, a), (a, b + 1 & m), (a, b - 1 & m), (b, a + 1 & m), (b, a - 1 & m)]
                    if table:
                        pairs += [(a, x) for x in range(min(max(len(table), b if b < 512 else 0) + 2, 40 + 100 * round_))]
                # a count read long before, a little up or down since
                for key in dict.fromkeys(t.reads[:upto + 1]):
                    v = w.values.get(key, 0)
                    if width == 4 and v > 64 and 0 < abs(v - a) <= 64:
                        for _, need in pairs[:3]:
                            yield key, need + v - a & M32
                for exact in (True, False):
                    for key in recent:
                        v = w.values.get(key)
                        if v is None:
                            continue
                        for have, need in pairs:
                            for sh in range(0, 32, 8 * width) if width < 4 else (0,):
                                part = v >> sh & m
                                if (part == have) != exact:
                                    continue
                                new = need if exact else part + need - have & m
                                new = v & ~(m << sh) & M32 | new << sh & M32
                                if new != v:
                                    yield key, new
        reads = list(dict.fromkeys(reversed(t.reads)))[:10 + 10 * round_]
        for key in reads:
            kind = layout.kinds.get(t.paths[key])
            if kind == POINTER:
                yield key, 0
                yield key, layout.object(key, t.paths[key])
            elif kind != CODE:
                r = mix(self.seed, round_, *key)
                for n in range(3):
                    yield key, w.number(mix(r, n) % 1000, mix(r, n, 5))


# --- a function ---------------------------------------------------------------------

def story(case: Case, inp: Input, d: Difference) -> str:
    """How to get to a disagreement: both sides' calls and what was read."""
    o, w, inp = case.first(inp)
    u = case._go(case.two, w)
    out = [d.text]
    for who, t in (("original", o), ("ours", u)):
        out.append(f"  {who}: {t.status} {t.why}, {len(t.calls)} calls, result {t.regs.get('eax', 0):x}")
        for n, c in enumerate(t.calls[:d.call + 3]):
            if n >= d.call - 6:
                count = c.takes // 4 or 4
                out.append(f"    {n + 1}: {case.target(c.target)} from {c.back:08x} ecx={c.ecx:08x}"
                           f" ({', '.join(f'{a:x}' for a in c.args[:count])}) -{c.takes}")
    out.append("  read: " + ", ".join(
        f"{case.layout.path(o.paths.get(k) or u.paths[k])}{f'@{o.number.get(k[2]) or u.number.get(k[2])}' if k[0] == CELL and k[2] else ''}"
        f"{f'#{o.number.get(k[1]) or u.number.get(k[1])}' if k[0] == RET else ''}={w.values.get(k, 0):x}"
        for k in list(dict.fromkeys(o.reads + u.reads))[:60]))
    return "\n".join(out)


def spans(some: list[int], others: list[int]) -> str:
    """Offsets of blocks, in hex: 1a-3c for all from the one at 1a to the one
    at 3c, where none of the others is between; - for none."""
    out: list[list[int]] = []
    rest = sorted(others)
    for b in sorted(some):
        if out and bisect.bisect(rest, b) == bisect.bisect(rest, out[-1][0]):
            out[-1][1] = b
        else:
            out.append([b, b])
    return ",".join(f"{a:x}" if a == b else f"{a:x}-{b:x}" for a, b in out) or "-"


def unrun_calls(case: Case, reached: tuple[set[int], set[int]]) -> list[str]:
    """The callees that one side has only in blocks no run came to, and the
    other nowhere: runs can't tell of those."""
    def called(f: x86flow.Flow, blocks: Iterable[int]) -> dict[str, int]:
        out: dict[str, int] = {}
        for i in (i for b in blocks for i in f.body(b)):
            t = i.target()
            if t is not None and (i.name == "call" or i.name == "jmp" and t not in f.ins):
                if not OURS[0] <= t < OURS[1]:
                    out.setdefault(f"{case.addr if t == ITSELF else t:08x}", i.addr)
            elif i.name == "call" and i.ops[0].type == x86.X86_OP_MEM:
                m = i.ops[0].mem
                out.setdefault(f"[+{m.disp:x}]" if m.base else f"[{m.disp & M32:08x}]", i.addr)
        return out

    one, two = case.one.flow, case.two.flow
    sides = [called(one, one.leaders), called(two, two.leaders)]
    for g in case.two.flows:
        if g is not two and OURS[0] <= min(g.ins, default=0) < OURS[1]:     # a function of ours beside it
            sides[1] |= called(g, g.leaders)
    out = []
    for f, who, there, seen, other in ((one, "the original", sides[0], reached[0], sides[1]),
                                       (two, "ours", sides[1], reached[1], sides[0])):
        ran = called(f, set(f.leaders) & seen)
        out += [f"{who} calls {t} at {at:08x}" for t, at in called(f, set(f.leaders) - seen).items()
                if t in there and t not in ran and t not in other]
    return out


def examine(orig: Original, addr: int, name: str, status: str, obj: Path, runs: int,
            settled: list[tuple[Case, Search]] | None = None, loaded: Loaded | None = None,
            start: Callable[[], Case] | None = None) -> Result:
    """Check one function, settling first what stands between the tool and
    a verdict: callees one side has inline (run in both), what a call takes
    off the stack or returns."""
    began = time.process_time()
    res = Result(addr, name, status)
    try:
        case = start() if start else Case(orig, addr, name, obj, loaded=loaded)
        for round_ in range(14):
            # fewer runs show what has to be settled first; more, once nothing has
            s = Search(case, min(runs, SETTLING), until=began + LONGEST)
            s.search()
            if runs > SETTLING and time.process_time() < s.until and all(d.soft for d, _, _ in s.found.values()):
                s.limit = runs
                s.search(10)
            if time.process_time() > s.until:
                res.notes.append(f"stopped after {LONGEST / 60:g} minutes")
                break
            hard = [(k, v) for k, v in s.found.items() if not v[0].soft]
            if not hard or round_ == 13:
                break
            better = settle(case, s, runs, res.notes)
            if better is None:
                break
            res.notes[:] = dict.fromkeys(res.notes)
            case.close()
            case = better
        for (how, what, _), (d, _, inp) in list(s.found.items()):
            if not how and not d.soft and what in ("argument", "pointed") and only_unwritten(case, d, inp):
                d.soft = True
                d.text += ": not if a call before it writes where it's told to"
        if settled is not None:
            settled.append((case, s))
        if case.void_unknown:
            res.notes.append("declared void; eax at the return differs, and only pointers lead to it: does a caller use it?")
        if case.statics:
            res.notes.append("its own statics are the original's: "
                             + ", ".join(f"{n} {v:08x}" for n, v in case.statics.items()))
        res.runs, res.skipped, res.junk = s.n, s.skipped, s.junk
        res.stops = [f"{n} at {why}" for why, n in s.stops.most_common(4)]
        seen = s.seen()
        for f, x, y in zip((case.one.flow, case.two.flow), case.dead, s.reached):
            if x & y:
                raise CantRun(f"tools/x86dead.py is wrong: +{min(x & y) - f.entry:x} was reached")
        if any(case.dead):
            res.notes.append(f"{len(case.dead[0])} of the original's blocks and {len(case.dead[1])} of ours that no state"
                             " leads to aren't counted")
        res.reached = (len(seen[0] & set(case.one.flow.leaders) - case.dead[0]),
                       len(seen[1] & set(case.two.flow.leaders) - case.dead[1]))
        if only := len(seen[0] & set(case.one.flow.leaders) - s.reached[0]):
            res.notes.append(f"{only} of the blocks only in runs that stop, both versions at the same")
        res.total = case.total
        res.missing = sorted(set(case.one.flow.leaders) - seen[0] - case.dead[0])
        more = ["".join(f",{b - f.entry:x}>{t - f.entry:x}" for b, t in x)
                for f, x in zip((case.one.flow, case.two.flow), s.untaken())]
        if any(more):
            res.notes.append(f"{more[0].count('>')} and {more[1].count('>')} ways not taken between blocks that were reached")
        res.unreached = "|".join((spans([b - f.entry for b in f.leaders if b not in x | y], [b - f.entry for b in f.leaders if b in x | y]) + w).removeprefix("-,")
                                 for f, x, y, w in zip((case.one.flow, case.two.flow), seen, case.dead, more))
        # what only a run could show, however few the blocks are: a call or a store none came to
        does = [b for b in res.missing if any(i.name == "call" or i.ops and i.ops[0].type == x86.X86_OP_MEM
                                              and i.name.startswith("mov") for i in case.one.flow.body(b))]
        if does:
            res.notes.append("a call or a store in blocks not reached: " + " ".join(f"{b:08x}" for b in does[:12])
                             + (f" and {len(does) - 12} more" if len(does) > 12 else ""))
        unrun = unrun_calls(case, (seen[0] | case.dead[0], seen[1] | case.dead[1]))
        if unrun:
            res.notes.append("only in blocks not reached, and not in the other: " + ", ".join(unrun[:6])
                             + (f" and {len(unrun) - 6} more" if len(unrun) > 6 else ""))
        plain = [v for k, v in s.found.items() if not k[0] and not v[0].soft]
        soft = [v for k, v in s.found.items() if k[0] or v[0].soft]
        if s.n == s.skipped + s.junk:
            res.verdict = "not run"
            res.notes.append("no run of the original ended")
        elif plain:
            res.verdict = "disagrees" if status != "fix" else "differs: fix"
        elif soft or unrun:
            res.verdict = "agrees, but"
        elif 100 * sum(res.reached) < 90 * sum(res.total):
            res.verdict = "agrees, part"        # of its code: the rest wasn't reached
        if rough := sum(v[1] for v in s.found.values() if v[0].rounding):
            res.notes.append(f"a number differs in its last bits, in {rough} of the runs")
        res.found = [(k[0] or ("rounding" if v[0].rounding else "soft" if v[0].soft else ""), v[0], v[1],
                      story(case, v[2], v[0]))
                     # only the first few are shown: what makes the verdict before the hints
                     for k, v in sorted(s.found.items(), key=lambda kv: (bool(kv[0][0]) or kv[1][0].soft, kv[0]))]
        if settled is None:
            case.close()
    except CantRun as e:
        res.verdict = "not run"
        res.notes.append(str(e))
    res.seconds = time.process_time() - began
    return res


def beside(orig: Original, addr: int, name: str, obj: Path, other: Path, runs: int) -> list[str]:
    """Two versions of ours, on the same inputs: those a check of the one
    chooses run on the other too, then the other way round. A check goes
    where the code it's given leads, so an input that one's check finds and
    the other's never tries tells nothing until both have run it."""
    out: list[str] = []
    for mine, its, who, whose in ((obj, other, "this", "the other"), (other, obj, "the other", "this")):
        settled: list[tuple[Case, Search]] = []
        res = examine(orig, addr, name, "equiv", mine, runs, settled)
        out.append(f"{addr:08x}  {who}: {res.verdict}, {res.runs - res.skipped - res.junk} of {res.runs} runs ended: {name}")
        if not settled:
            out += [f"        {n.splitlines()[0]}" for n in res.notes]
            continue
        case, s = settled[0]
        k = Case(orig, addr, name, its, set(case.run_real), dict(case.results))
        k.layout = k.one.layout = k.two.layout = case.layout        # the same objects, or the inputs mean others
        some = {id(i): i for i in [v[2] for v in s.found.values()] + s.corpus}
        tally: Counter[str] = Counter()
        for inp in some.values():
            told: list[str] = []
            for c in (case, k):
                try:
                    how, _, _, d, _ = c.check(inp)
                except Limit:
                    how, d = "skip", None
                told.append(d.text if d and not d.soft else "" if how in ("ok", "differs") else how)
            a, b = told
            tally["both agree" if not a and not b else "both differ, the same" if a == b else "both differ" if a and b else
                  f"only {who} differs" if a else f"only {whose} differs"] += 1
            if a or b:
                out.append(f"        {'calls change memory: ' if inp.change else ''}{who}: {a or 'agrees'} | {whose}: {b or 'agrees'}")
        out.append("        " + ", ".join(f"{v} {n}" for n, v in tally.most_common()))
        case.close()
        k.close()
    return out


def only_unwritten(case: Case, d: Difference, inp: Input) -> bool:
    """Whether a difference in what a call gets goes away once the calls before
    it write where their arguments point: a variable of the frame that only
    they fill, and that holds in each version what was there before. The two
    values must be just those that lie where such a call was seen to write,
    now and then: what's worked out from them, or lies elsewhere, counts."""
    if inp.clobber:
        return False
    _, o, u, _, inp = case.check(inp)
    if u is None or d.call >= min(len(o.calls), len(u.calls)):
        return False
    _, j, *m = d.where.split(":")
    x, y = o.calls[d.call], u.calls[d.call]
    try:
        given = (x.args[int(j)], y.args[int(j)]) if d.what == "argument" else \
            (x.points[int(j)][int(m[0])][0], y.points[int(j)][int(m[0])][0])
    except (KeyError, IndexError, ValueError):
        return False
    if not any((e[0], f[0]) == given and 4 * at in case.orig.writes(c.target, k)
               for c, e_call in zip(o.calls[:d.call], u.calls[:d.call]) if c.target == e_call.target
               for k in c.points.keys() & e_call.points.keys()
               for at, (e, f) in enumerate(zip(c.points[k], e_call.points[k]))):
        return False
    before = [c.target for c in o.calls[:d.call]]
    how, o, u, other, _ = case.check(inp.but(clobber=True))
    return u is not None and how in ("ok", "differs") and d.call <= min(len(o.calls), len(u.calls)) \
        and (other is None or other.soft) and [c.target for c in o.calls[:d.call]] == before


def settle(case: Case, s: Search, runs: int, notes: list[str]) -> Case | None:
    """The case with an assumption changed that a disagreement may rest on,
    if one makes that disagreement go away."""
    orig = case.orig

    again = case.again

    def can_run(t: int) -> bool:
        """Whether t is a function of the game's own that isn't run yet."""
        return orig.text[0] <= t < orig.text[1] and t not in case.run_real and t != case.addr \
            and orig.end(t) - t < 3000 and len(case.run_real) < 12 and orig.region(t) in ("game", "") and case.may_run(t)

    def tried(c: Case) -> tuple[int, float, int]:
        """A short search, the inputs found first: how many disagreements, how
        much of its runs end, how many blocks they reach."""
        t = Search(c, max(60, runs // 5), until=s.until)
        for _, _, inp in list(s.found.values())[:8]:
            t.tryout(Input(inp.seed, small=inp.small, change=inp.change, clobber=inp.clobber))
        t.search()
        return sum(v[1] for v in t.found.values() if not v[0].soft), (t.n - t.skipped) / max(1, t.n), \
            sum(map(len, t.reached))

    now: tuple[int, float, int] | None = None

    def better(c: Case) -> bool:
        """Whether a guess leaves few of the disagreements, and not because
        its runs stop before they come to them."""
        nonlocal now
        now = tried(case) if now is None else now
        left, ended, blocks = tried(c)
        return left * 4 < now[0] and ended >= 0.9 * now[1] and blocks >= now[2]

    def confirmed(side: int, takes: dict[int, int]) -> bool:
        """Whether the methods at those slots say so, and not what was assumed."""
        f = (case.one.flow, case.two.flow)[side]
        calls = {i.end: i for i in f.ins.values() if i.name == "call"}
        other = [s for s, n in takes.items() if f.takes.get(s) != n]
        for s in other:
            i = calls.get(s)
            can = orig.methods(i.ops[0].mem.disp) if i and i.ops[0].type == x86.X86_OP_MEM and i.ops[0].mem.base \
                else frozenset()
            if takes[s] not in can or f.takes.get(s) in can:
                return False
        return bool(other)

    for (_, what, _), (d, _, inp) in sorted(s.found.items(), key=lambda kv: kv[1][0].call):
        for t in d.only if what == "calls" else ():
            if can_run(t):
                notes.append(f"runs {t:08x} itself: only one side calls it")
                return again(case.run_real | {t}, case.results, case.takes)
        o, w, _ = case.first(inp)
        u = case._go(case.two, w)
        # a call that gives back the pointer it was given
        for c in o.calls[max(0, d.call - 8):d.call + 1]:
            if c.target in case.results or case.callee(c.target).result not in ("", "P", "A"):
                continue
            for how, v in (("hidden", c.args[0] if c.args else 0), ("this", c.ecx)):
                if c.target >= CODES and how == "hidden" and in_frame(v) and case.target(c.target) not in case.results:
                    # a virtual one: the methods that may be there tell, and what it makes better
                    if not orig.slot_returns(case.layout.code_kinds[(c.target - CODES) // 16][1], c.takes, how):
                        continue
                    other = again(case.run_real, {**case.results, case.target(c.target): how}, case.takes)
                    if better(other):
                        notes.append(f"{case.target(c.target)} returns its argument")
                        return other
                    other.close()
                elif v and (in_frame(v) or HEAP[0] <= v < HEAP[1]):
                    other = again(case.run_real, {**case.results, c.target: how}, case.takes) \
                        if c.target < STUBS[0] else None
                    if other is None or not orig.returns(c.target, how):
                        if other:
                            other.close()
                        continue
                    if better(other):
                        notes.append(f"{c.target:08x} returns its {'this' if how == 'this' else 'argument'}")
                        return other
                    other.close()
        # ours follows a pointer the original doesn't: what it calls next may, and ours have it inline
        if what == "fault" and len(o.calls) > len(u.calls):
            t = o.calls[len(u.calls)].target
            if can_run(t):
                notes.append(f"runs {t:08x} itself: ours goes on where the original calls it")
                return again(case.run_real | {t}, case.results, case.takes)
        # a callee one side calls more often than the other: inline there
        n1, n2 = (Counter(c.target for c in t.calls) for t in (o, u))
        apart = next((k for k, (c, d) in enumerate(zip(o.calls, u.calls)) if c.target != d.target),
                     min(len(o.calls), len(u.calls)))
        # where ours went wrong, only the first ones that differ tell
        for c in o.calls + u.calls if u.status == "ok" else o.calls[apart:apart + 1] + u.calls[apart:apart + 1]:
            if n1[c.target] != n2[c.target] and can_run(c.target):
                notes.append(f"runs {c.target:08x} itself: one side calls it more often")
                return again(case.run_real | {c.target}, case.results, case.takes)
        # the same as it was when it was found: what's learned since may have the input go another way now
        for t in d.uneven:
            if can_run(t):
                notes.append(f"runs {t:08x} itself: one side called it more often")
                return again(case.run_real | {t}, case.results, case.takes)
        if what in ("takes", "registers", "stack", "argument", "this", "fault", "calls"):
            for side, f in ((0, case.one.flow), (1, case.two.flow)):
                for alt in f.other_takes[:4]:
                    if all(case.takes[side].get(k) == v for k, v in alt.items()):
                        continue
                    if not confirmed(side, alt):
                        if (note := "other numbers of bytes that virtual calls may take weren't tried: no method there"
                                    " takes them") not in notes:
                            notes.append(note)
                        continue
                    t = (dict(alt), case.takes[1]) if side == 0 else (case.takes[0], dict(alt))
                    other = again(case.run_real, case.results, t)
                    if better(other):
                        notes.append("what a virtual call takes off the stack, guessed again")
                        return other
                    other.close()
    return None


# --- broken on purpose --------------------------------------------------------------

NEAR = {0x72: 0x76, 0x73: 0x77, 0x76: 0x72, 0x77: 0x73, 0x7C: 0x7E, 0x7D: 0x7F, 0x7E: 0x7C, 0x7F: 0x7D}


def breaks(case: Case) -> list[tuple[str, x86flow.Ins, bytes]]:
    """(the kind of break, the instruction, its broken bytes) for each way
    ours can be broken in one place."""
    out: list[tuple[str, x86flow.Ins, bytes]] = []
    c = coff(case.obj)
    fn = next(f for f in c.functions() if fcompare.plain(f.name) == case.name)
    relocs = c.sections[fn.sec - 1].relocs
    frame = (x86.X86_REG_EBP, x86.X86_REG_ESP)
    for i in case.two.flow.ins.values():
        off = i.addr - case.ours.entry + fn.start

        def changed(at: int, size: int, d: int, i: x86flow.Ins = i) -> bytes:
            b = bytearray(i.raw)
            v = int.from_bytes(b[at:at + size], "little") + d
            b[at:at + size] = (v & (1 << 8 * size) - 1).to_bytes(size, "little")
            return bytes(b)

        at = 1 if i.raw[0] == 0x0F else 0
        if i.name.startswith("j") and i.name != "jmp" and i.target() is not None and i.raw[0] != 0xE3:
            b = bytearray(i.raw)
            b[at] ^= 1
            out.append(("a branch turned round", i, bytes(b)))
            short = i.raw[at] - (0x10 if at else 0)
            if short in NEAR:
                b = bytearray(i.raw)
                b[at] = NEAR[short] + (0x10 if at else 0)
                out.append(("a comparison off by one", i, bytes(b)))
            continue
        on_stack = bool(i.ops) and i.ops[0].type == x86.X86_OP_REG and i.ops[0].reg in frame
        if i.imm_size and i.name not in ("ret", "call", "jmp") and not on_stack \
                and off + i.imm_offset not in relocs:
            out.append(("a constant changed", i, changed(i.imm_offset, i.imm_size, 1)))
        mem = [o for o in i.ops if o.type == x86.X86_OP_MEM]
        if mem and mem[0].mem.base not in frame and i.disp_size and off + i.disp_offset not in relocs \
                and i.name not in ("nop",) and not (i.name == "lea" and i.ops[0].reg == mem[0].mem.base
                                                  and not mem[0].mem.disp):
            out.append(("an offset changed", i, changed(i.disp_offset, i.disp_size, 4)))
        if i.name == "mov" and i.ops[0].type == x86.X86_OP_MEM and i.ops[0].mem.base not in frame:
            out.append(("a store dropped", i, b"\x90" * i.size))
    return out


def break_work(job: tuple[int, str, str, Path, int, int]) -> tuple[str, list[tuple[str, str, str, bool]]]:
    """(the function, [(the break's kind, where, noticed/hinted/missed,
    whether the unbroken runs reached its block)])"""
    addr, name, status, obj, runs, count = job
    out: list[tuple[str, str, str, bool]] = []
    settled: list[tuple[Case, Search]] = []
    try:
        res = examine(original(), addr, name, status, obj, runs, settled)
        if not settled or not res.verdict.startswith("agrees"):
            return name, []
        case = settled[0][0]
        s = Search(case, runs)
        s.search()
        ways = sorted(breaks(case), key=lambda b: mix(addr, b[1].addr, len(b[0]), 99))
        for kind, i, code in ways[:count]:
            case.layout.forget()
            case.two.patch(i.addr, code)
            t = Search(case, runs, stop_at_first=True)
            t.search()
            case.two.patch(i.addr, i.raw)
            hard = any(not k[0] and not v[0].soft for k, v in t.found.items())
            out.append((kind, f"{name}+{i.addr - case.ours.entry:x} {i.text}",
                        "noticed" if hard else "hinted" if t.found else "missed",
                        case.two.flow.block(i.addr) in s.reached[1]))
        case.close()
    except (CantRun, Limit):
        pass
    return name, out


def show_breaks(jobs: list[tuple[int, str, str, Path, int]], count: int, workers: int,
                tree: Path | None) -> None:
    total: Counter[tuple[str, str]] = Counter()
    with concurrent.futures.ProcessPoolExecutor(workers, initializer=ready, initargs=(tree,)) as pool:
        for _, got in pool.map(break_work, [(*j, count) for j in jobs]):
            for kind, where, how, reached in got:
                total[(kind, how)] += 1
                total[("reached" if reached else "not reached", how)] += 1
                if how != "noticed":
                    print(f"{how}: {kind}: {where}{'' if reached else ' (not reached)'}", flush=True)
    for kind in sorted({k for k, _ in total}):
        n = {h: total[(kind, h)] for h in ("noticed", "hinted", "missed")}
        t = sum(n.values())
        print(f"{kind:24} {t:5}: {100 * n['noticed'] / t:.1f}% noticed, {n['hinted']} only where calls change"
              f" memory or softly, {n['missed']} missed")


# --- the command --------------------------------------------------------------------

_orig: Original | None = None


def original() -> Original:
    global _orig
    if _orig is None:
        _orig = Original()
        _orig.kept = callees_kept()
    return _orig


def callees_kept() -> Path:
    """The directory for what's found of callees, by all it rests on: the
    executable, the tools, the configuration, our declarations and the sweep.
    Those of anything older go."""
    h = hashlib.sha1("".join(f"{k}={v};" for k, v in sorted(os.environ.items()) if k.startswith("E2150_EQUIV_")).encode())
    for p in (fcompare.EXE, *(Path(__file__).parent / f"{n}.py" for n in ("emu", "equivcheck", "x86flow")),
              *sorted(HINTS.parent.glob("*.tsv")), *sorted(SRC.glob("*.h")), *sorted(SRC.glob("*.cpp"))):
        h.update(p.name.encode() + hashlib.sha1(p.read_bytes()).digest())
    at = OUT / "callees" / h.hexdigest()
    if not at.exists():
        for old in (OUT / "callees").glob("*"):
            if time.time() - old.stat().st_mtime > 86400:
                shutil.rmtree(old, ignore_errors=True)
        at.mkdir(parents=True, exist_ok=True)
    return at


def ready(tree: Path | None) -> None:
    """What each worker process needs first."""
    if tree:
        use_tree(tree)


def work(job: tuple[int, str, str, Path, int]) -> Result:
    addr, name, status, obj, runs = job
    try:
        r = examine(original(), addr, name, status, obj, runs)
        r.code = codes(obj).get(name, "")
        return r
    except Exception as e:
        import traceback
        return Result(addr, name, status, "not run", notes=[f"the tool failed: {e!r}", traceback.format_exc()])


@functools.lru_cache(None)
def codes(obj: Path) -> dict[str, str]:
    """{function: tools/hooktable.py's hash of its code}"""
    return hooktable.hashes(obj, original().imports, original().named)


def objects() -> dict[str, Path]:
    """{function's name: the object that defines it}"""
    out: dict[str, Path] = {}
    for obj in sorted((hook.OBJ / "src").glob("*.obj")):
        for f in coff(obj).functions():
            out[fcompare.plain(f.name)] = obj
    if not out:
        raise SystemExit("equivcheck: no objects to check: run make hook")
    return out


def use_tree(tree: Path) -> None:
    """Take the functions of another checkout (a worktree with its own make
    hook) instead of this one's; the results still go to this one's build/."""
    global SRC, HINTS
    SRC = tree / "src"
    hook.OBJ = tree / game.THIS.build.relative_to(ROOT) / "hook" / "obj"
    config = tree / game.CONFIG.relative_to(ROOT)
    hook.TABLE = config / "hooks.tsv"
    if (config / "equivcheck.tsv").exists():
        HINTS = config / "equivcheck.tsv"
    symbols.SYMBOLS = config / "symbols.tsv"


ADDRESS_NAME = re.compile(r"(?:FUN|\bLS)_[0-9a-f]{8}$")      # a function whose address is in its name
FIRST_NAME = re.compile(r"FUN_([0-9a-f]{8})$")              # the first game's


def pick(args: argparse.Namespace) -> list[tuple[int, str, str, Path, int]]:
    where = objects()
    rows = hook.load_table()
    if game.THIS is not game.FIRST:     # what src/ has, in the game's own table or not yet
        own, taken = {name for _, name, _ in rows}, {a for a, _, _ in rows}
        rows = sorted(rows + [r for r in hook.placed() if r[1] not in own and (r[0] not in taken or r[1] in where)])
    want = set(args.function)
    if want:
        # an address: this game's or, when none of ours is there, the first game's
        numbers = {int(w, 16): w for w in want if re.fullmatch(r"(?:0[xX])?[0-9a-fA-F]{1,8}", w)}
        ours = {a: n for n in where if ADDRESS_NAME.search(n) and (a := game.named(n)) is not None}
        ours.update({a: n for a, n, _ in rows})
        if game.THIS is not game.FIRST:
            first = {int(m.group(1), 16): n for n in where if (m := FIRST_NAME.search(n))}
            first.update({a: n for a, n, _ in hook.read_table(game.FIRST.config / "hooks.tsv")})
            for a, w in numbers.items():
                if a in ours:
                    also = f" (the first game's {a:08x} is {first[a]}: by name)" if a in first else ""
                    print(f"equivcheck: {w} is {game.NAME}'s address of {ours[a]}{also}")
                elif a in first:
                    at = {n: x for x, n in ours.items()}.get(first[a])
                    where_now = "without a pair" if at is None else f"{at:08x} in {game.NAME}"
                    print(f"equivcheck: {w} is the first game's address of {first[a]}, {where_now}")
                    want.add(first[a])
        chosen = [r for r in rows if r[1] in want or r[1].split("::")[-1] in want or r[0] in numbers]
        listed = {r[1] for r in chosen}
        # a function of ours that isn't in the table yet: the address is in its name
        for name in where:
            at = game.named(name) if ADDRESS_NAME.search(name) else None
            if at is not None and name not in listed and ({name, name.split("::")[-1]} & want or at in numbers):
                chosen.append((at, name, "?"))
        got = {k for r in chosen for k in (r[1], r[1].split("::")[-1], f"{r[0]:08x}")}
        lost = [w for w in args.function if w not in got and w not in numbers.values()]
        lost += [w for a, w in numbers.items() if f"{a:08x}" not in got
                 and (game.THIS is game.FIRST or first.get(a) not in got)]
        if chosen and lost:
            print(f"equivcheck: not in config/hooks.tsv or src/: {' '.join(lost)}")
        if not chosen:
            raise SystemExit(f"equivcheck: no such function in config/hooks.tsv or src/: {' '.join(want)}")
    elif args.obj:
        stem = Path(args.obj).stem
        by_name = {r[1]: r for r in rows}
        chosen = []
        for name, obj in where.items():
            if obj.stem == stem:
                at = game.named(name) if ADDRESS_NAME.search(name) else None
                if name in by_name:
                    chosen.append(by_name[name])
                elif at is not None:
                    chosen.append((at, name, "?"))
        if args.status:
            chosen = [r for r in chosen if r[2] in args.status.split(",")]
    else:
        status = (args.status or "equiv,fix").split(",")
        chosen = [r for r in rows if r[2] in status]
    if args.sample:
        chosen = sorted(sorted(chosen, key=lambda r: mix(r[0], 123))[:args.sample])
    missing = [r[1] for r in chosen if r[1] not in where]
    if missing:
        raise SystemExit(f"equivcheck: not in the objects (make hook): {', '.join(missing[:5])}")
    return [(a, n, s, where[n], args.runs) for a, n, s in chosen]


def add_reached(lines: Iterable[str]) -> int:
    """Add to unreached.tsv what no run of a function reached: of the same code
    the runs add up. Only agreements count, so a run that disagrees replaces
    nothing but another."""
    path = OUT / "unreached.tsv"
    known = {line.split("\t")[0]: line.split("\t") for line in path.read_text().splitlines()} if path.exists() else {}
    added = 0
    for line in lines:
        new = line.split("\t")
        old = known.get(new[0])
        if old and old[1] == new[1]:
            if new[2].startswith("agrees") and old[2].startswith("agrees"):
                new[3] = str(int(old[3]) + int(new[3]))
                new[4] = both(old[4], new[4])
            elif old[2].startswith("agrees"):
                continue
        known[new[0]] = new
        added += 1
    OUT.mkdir(parents=True, exist_ok=True)
    path.write_text("".join("\t".join(known[k]) + "\n" for k in sorted(known)))
    return added


def both(a: str, b: str) -> str:
    """What's in both of two runs' blocks and ways not come to (original's|ours)."""
    def missed(way: Way, text: str) -> bool:        # named, or from or to a block that wasn't reached
        return way in ways_of(text) or any(p <= z <= q for z in way for p, q in ranges(text))

    out = []
    for x, y in zip(a.split("|"), b.split("|")):
        # a range of one can only be cut by blocks the other reached
        got = sorted((max(p, r), min(q, s)) for p, q in ranges(x) for r, s in ranges(y) if max(p, r) <= min(q, s))
        ways = {w for one, other in ((x, y), (y, x)) for w in ways_of(one) if "?" in other or missed(w, other)}
        # an older version's (?) doesn't say how the blocks that only it reached were come to
        unknown = "?" in x and "?" in y or any("?" in one and sorted(ranges(other)) != got for one, other in ((x, y), (y, x)))
        out.append(",".join([f"{p:x}" if p == q else f"{p:x}-{q:x}" for p, q in got]
                            + [f"{b:x}>{t:x}" for b, t in sorted(ways)
                               if not any(p <= z <= q for z in (b, t) for p, q in got)]
                            + ["?"] * unknown) or "-")
    return "|".join(out)


def ranges(text: str) -> list[tuple[int, int]]:
    """spans() read back."""
    return [(int(p[0], 16), int(p[-1], 16)) for part in text.split(",") if part not in ("-", "?") and ">" not in part
            for p in [part.split("-")]]


def ways_of(text: str) -> list[Way]:
    """The ways beside the blocks: 50>75."""
    return [(int(b, 16), int(t, 16)) for part in text.split(",") if ">" in part for b, t in [part.split(">")]]


def write(results: list[Result]) -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    path = OUT / "results.tsv"
    lines: dict[str, str] = {}
    if path.exists():
        for line in path.read_text().splitlines()[1:]:
            lines[line.split("\t")[0]] = line
    for r in results:
        a = f"{r.addr:08x}"
        notes = "; ".join([f"{n} {c} times{f' ({k})' if k else ''}: {d.text}" for k, d, c, _ in r.found[:3]
                           for n in [d.what]] + [n.splitlines()[0] for n in r.notes])
        lines[a] = "\t".join([a, r.name, r.status, r.verdict, f"{r.percent()}%",
                              f"{r.reached[0]}/{r.total[0]}", f"{r.reached[1]}/{r.total[1]}", str(r.runs), notes])
        log = OUT / f"{a}.txt"
        if r.found or r.notes or r.missing:
            log.write_text(f"{r.name} ({r.status}): {r.verdict}, {r.percent()}% of the blocks, {r.runs} runs,"
                           f" {r.skipped} didn't end, {r.junk} rested on what nothing wrote\n"
                           + "".join(f"note: {n}\n" for n in r.notes)
                           + (f"not ended: {'; '.join(r.stops)}\n" if r.stops else "")
                           + (f"the original's blocks not reached: {' '.join(f'{m:08x}' for m in r.missing)}\n"
                              if r.missing else "")
                           + "".join(f"\n{d.what}{f' ({k})' if k else ''}, {c} times: {st}\n"
                                     for k, d, c, st in r.found))
        else:
            log.unlink(missing_ok=True)
    path.write_text("address\tname\tstatus\tverdict\tblocks\toriginal\tours\truns\tnotes\n"
                    + "".join(lines[k] + "\n" for k in sorted(lines)))


def show(r: Result) -> None:
    ended = r.runs - r.skipped - r.junk
    print(f"{r.addr:08x}  {r.verdict}, {r.percent()}% of the blocks reached (the original's {r.reached[0]} of"
          f" {r.total[0]}, ours {r.reached[1]} of {r.total[1]}), {ended} of {r.runs} runs ended: {r.name}", flush=True)
    for k, d, c, _ in r.found[:4]:
        print(f"        {d.what}{f' ({k})' if k else ''}, {c} times: {d.text}")
    for n in r.notes:
        print(f"        {n.splitlines()[0]}")


def block_line(r: Result) -> str:
    """A line for unreached.tsv (tools/blocks.py)."""
    return "\t".join((r.name, r.code, r.verdict, str(r.runs - r.skipped - r.junk), r.unreached))


def main() -> int:
    global LONGEST, SEED, LEAD, CHANGING
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("function", nargs="*", type=names.old)
    ap.add_argument("--obj", help="every function of one object, by its name")
    ap.add_argument("--status", help="rows of config/hooks.tsv with this status (comma-separated)")
    ap.add_argument("--sample", type=int, help="only this many of them, always the same")
    ap.add_argument("--tree", type=Path, help="check another checkout's objects (its make hook run there)")
    ap.add_argument("--time", type=float, metavar="N", help="N times the time for a function, on a slower machine")
    ap.add_argument("--real", metavar="ADDR,...", help="callees to run themselves, on both sides, not stood in for")
    ap.add_argument("--numbers", action="store_true",
                    help="no made-up value that isn't a number as a float (nor -1): whether a difference is only there")
    ap.add_argument("--seed", type=int, default=0, help="other made-up inputs: an 'agrees' is one sample of them")
    ap.add_argument("--lead", choices=("original", "ours"), default="original",
                    help="whose branches the inputs are chosen by first, and whose comparisons' edges")
    ap.add_argument("--change", type=int, default=0, metavar="N",
                    help="N inputs more on which the calls change memory: what one side keeps over a call")
    ap.add_argument("--beside", type=Path, metavar="TREE",
                    help="with another checkout's objects: each side's inputs run on both, what differs in one only")
    ap.add_argument("--runs", type=int, default=5000, help="at most this many inputs a function (5000)")
    ap.add_argument("-j", "--jobs", type=int, default=max(1, (os.cpu_count() or 2) // 4))
    ap.add_argument("--break", dest="breaks", type=int, metavar="N", help="test the tool: break each N ways")
    ap.add_argument("--exact", action="store_true",
                    help="floats to the last bit: with the original's own order of sums and roundings")
    ap.add_argument("--blocks", action="store_true", help="print which blocks weren't reached (blocks.py take)")
    ap.add_argument("-v", "--verbose", action="store_true", help="print the disagreements' details")
    args = ap.parse_args()
    if args.numbers:
        os.environ["E2150_EQUIV_NUMBERS"] = "1"
    if args.exact:
        os.environ["E2150_EQUIV_EXACT"] = "1"
    if args.time:
        os.environ["E2150_EQUIV_TIME"] = str(args.time)      # the workers read it
        LONGEST = 240 * float(args.time)        # and this process, which checks a single function itself
    if args.real:
        os.environ["E2150_EQUIV_REAL"] = args.real
    SEED, LEAD, CHANGING = args.seed, int(args.lead == "ours"), args.change
    for name, v in (("SEED", SEED), ("LEAD", LEAD), ("CHANGE", CHANGING)):
        os.environ["E2150_EQUIV_" + name] = str(v)
    if not fcompare.EXE.exists():
        raise SystemExit(f"equivcheck: {game.missing()}")
    if args.tree:
        args.tree = args.tree.resolve()
        use_tree(args.tree)
    jobs = pick(args)
    if args.breaks:
        show_breaks(jobs, args.breaks, args.jobs, args.tree)
        return 0
    if args.beside:
        other = args.beside.resolve() / game.THIS.build.relative_to(ROOT) / "hook" / "obj" / "src"
        for addr, name, _, obj, runs in jobs:
            for line in beside(original(), addr, name, obj, other / obj.name, runs):
                print(line, flush=True)
        return 0
    results: list[Result] = []

    def told(r: Result) -> None:
        show(r)
        if args.blocks and r.unreached:
            print("unreached\t" + block_line(r), flush=True)

    if len(jobs) == 1 or args.jobs == 1:
        for r in map(work, jobs):
            results.append(r)
            told(r)
    else:
        with concurrent.futures.ProcessPoolExecutor(args.jobs, initializer=ready, initargs=(args.tree,)) as pool:
            futures = [pool.submit(work, j) for j in jobs]
            for f in concurrent.futures.as_completed(futures):
                results.append(f.result())
                told(results[-1])
    if args.verbose:
        for r in results:
            for _, _, _, st in r.found:
                print("\n" + st)
            for n in r.notes:
                print(n)
    write(results)
    add_reached(block_line(r) for r in results if r.unreached and r.code)
    verdicts = Counter(r.verdict for r in results)
    mean = sum(r.percent() for r in results) / max(1, len(results))
    print(f"equivcheck: {len(results)} functions: " + ", ".join(f"{n} {v}" for v, n in verdicts.most_common())
          + f"; {mean:.0f}% of the blocks reached on average; {OUT.relative_to(ROOT)}/results.tsv")
    return 1 if verdicts["disagrees"] else 0


if __name__ == "__main__":
    sys.exit(main())
