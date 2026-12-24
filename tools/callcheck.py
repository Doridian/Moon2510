#!/usr/bin/env python3
"""Compare what our non-matching functions call, and how often, with what the
original's call, without running either (make calls-check).

  tools/callcheck.py                 every row of hooks.tsv that compares as no match
  tools/callcheck.py NAME|ADDRESS..  these functions only
  --all                              what the rules explained only by likeness, too
  --plant N                          test the tool: N errors planted in each of ours that has nothing listed (a
                                     call dropped, made twice or to another), and how many are then listed
  -j N                               processes (8)

A call that ours lacks, has too many of, or makes to another function is a
bug that equivcheck sees only where a run gets to it. This counts the calls
in the code, by whom they call: a function, a slot of a vtable, an import.
What the compiler may do by itself is set aside, by these rules:

  shared    calls to one function that go on alike (the same calls may come
            next, up to the return) are one place in the source as easily as
            several: the compiler joins equal ends and repeats them. Each side
            has at least as many as differ in that, and at most as many as
            there are; only sides that can't be equal so are told apart
  direct    a slot's call that is a direct one on the other side, to a
            function that a vtable has in that slot
  inline    a function called on one side whose own calls the other side has
            in its place; one that calls nothing by its fields, globals and
            numbers, most of which the other side then uses
  library   memcpy, memset, strlen and such, which are inline code or not; an
            import called through a pointer that isn't followed; wcslen for
            lstrlenW, if it's the original's (a null stops it)

What's left is listed by function:

  missing   the original calls it, ours never does
  extra     ours calls it, the original never does
  count     both do, but one more often than the shared ends explain

`not run` stands by those in blocks that no run of equivcheck came to, by its
own log (build/.../equivcheck/ADDRESS.txt), if that isn't older than our
object: nothing else has looked there. It's a list to read, not a verdict:
arguments and conditions aren't compared, a call dropped from one of two
branches that go on alike is taken for a shared end, and a wrong call beside
a function that the rules lay open can be explained by it. What was read and
is right goes into config/callcheck.tsv (Lost Souls':
config/lostsouls/callcheck.tsv): address, callee, why ("unread" for the callee:
one that can't be followed, read by hand).
"""
from __future__ import annotations

import argparse
import concurrent.futures as cf
import contextlib
import functools
import io
import os
import random
import re
import struct
import sys
from collections import Counter, defaultdict
from collections.abc import Callable
from dataclasses import dataclass, field
from pathlib import Path

from capstone import x86

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fcompare  # noqa: E402
import game  # noqa: E402
import names  # noqa: E402
import tellcheck  # noqa: E402
import x86flow  # noqa: E402

KNOWN = game.THIS.config / "callcheck.tsv"
LOGS = game.THIS.build / "equivcheck"
LIBRARY = re.compile(r"_*(mem(cpy|set|cmp|move)|str(len|cpy|cat|cmp)|wcs(len|cpy)|chkstk|alloca_probe|ftol|purecall"
                     r"|abs|labs|a(ll|ull)(mul|div|rem|shl|shr|dvrm)|except_list|SEH_prolog|SEH_epilog|CxxFrameHandler)")
KINDS = ("missing", "extra", "count")
DATA = game.THIS.text[1] + 0x20000      # (.rdata lies between the code and it)
TRIES = 400                     # and how often in one function
DEEP = 4                        # how many functions inside one another are laid open
SECTION, SYMBOLS = 0x10000000, 0x20000000       # where our code and what it names are put to be read


@dataclass
class Calls:
    """One side's calls."""
    most: Counter[str]                          # how many there are of each
    least: Counter[str]                         # how many of them go on differently
    sites: dict[str, list[int]] = field(default_factory=lambda: defaultdict(list))
    marks: frozenset[str] = frozenset()         # the fields, globals and numbers it uses
    size: int = 0                               # in instructions
    blocks: dict[int, int] = field(default_factory=dict)    # a call's address: its block's
    wrong: str = ""                             # the error planted


# What a name stands for: its calls, or None if it isn't known.
Body = Callable[[str], "Calls | None"]


def read_calls(read: x86flow.Read, entry: int, inside: Callable[[int], bool], name: Callable[[int, bool], str],
               plant: random.Random | None = None) -> Calls | None:
    """The calls of the function at entry; name(address) says what an address
    outside it is. None if its code can't be followed, or if there's no call to
    plant an error in."""
    flow = x86flow.Flow(read, entry, inside)
    if flow.bad:
        return None
    label: dict[int, str] = {}
    marks: set[str] = set()
    loaded: dict[int, set[str]] = defaultdict(set)      # what a register gets from memory
    for ins in flow.ins.values():
        if ins.name == "mov" and ins.ops[0].type == x86.X86_OP_REG and ins.ops[1].type == x86.X86_OP_MEM:
            m = ins.ops[1].mem
            if not m.index and m.base not in (x86.X86_REG_EBP, x86.X86_REG_ESP):
                loaded[ins.ops[0].reg].add(f"slot {m.disp:#x}" if m.base else name(m.disp & 0xFFFFFFFF, True))
    for block in flow.leaders:
        last: dict[int, str] = {}
        for ins in flow.body(block):
            leaves = ins.name == "jmp" and (ins.target() is not None and not inside(ins.target() or 0)
                                            or ins.target() is None and ins.addr not in flow.tables)
            if ins.name == "jmp" and ins.addr in flow.tables and not flow.tables[ins.addr]:
                leaves = True
            if ins.name == "call" or leaves:
                to, op = ins.target(), ins.ops[0]
                if to is not None:
                    label[ins.addr] = name(to, True)
                elif op.type == x86.X86_OP_MEM and op.mem.base in (x86.X86_REG_EBP, x86.X86_REG_ESP):
                    label[ins.addr] = "a pointer"       # kept in the frame, or a parameter
                elif op.type == x86.X86_OP_MEM and op.mem.base and not op.mem.index:
                    label[ins.addr] = f"slot {op.mem.disp:#x}"
                elif op.type == x86.X86_OP_MEM and not op.mem.base and not op.mem.index:
                    label[ins.addr] = name(op.mem.disp & 0xFFFFFFFF, True)
                elif op.type == x86.X86_OP_REG:
                    of = loaded.get(op.reg, set())
                    label[ins.addr] = last.get(op.reg) or (next(iter(of)) if len(of) == 1 else "a pointer")
                else:
                    label[ins.addr] = "a pointer"
                continue
            if ins.name == "mov" and ins.ops[0].type == x86.X86_OP_REG:
                last.pop(ins.ops[0].reg, None)
                m = ins.ops[1].mem if ins.ops[1].type == x86.X86_OP_MEM else None
                if m and not m.index and m.base not in (x86.X86_REG_EBP, x86.X86_REG_ESP):
                    last[ins.ops[0].reg] = f"slot {m.disp:#x}" if m.base else name(m.disp & 0xFFFFFFFF, True)
            for op in ins.ops:
                if op.type == x86.X86_OP_MEM and op.mem.base not in (x86.X86_REG_EBP, x86.X86_REG_ESP):
                    d = op.mem.disp & 0xFFFFFFFF
                    if d >= 0x10000 and d < 0xFFFF0000:
                        marks.add(name(d, False))
                    elif 4 <= d < 0x10000:
                        marks.add(f"+{d:#x}")
                elif op.type == x86.X86_OP_IMM and not ins.name.startswith("j"):
                    v = op.imm & 0xFFFFFFFF
                    if ins.imm_size == 4 and 0x400000 <= v < 0x80000000:
                        marks.add(name(v, False))
                    elif 16 < v < 0xFFFFFFF0 and ins.name in ("cmp", "push", "mov", "test", "add"):
                        marks.add(f"{v:#x}")

    wrong = ""
    copy: int | None = None
    if plant is not None:
        if not label:
            return None
        at = plant.choice(sorted(label))
        wrong, was = plant.choice(("dropped", "doubled", "another")), label[at]
        if wrong == "dropped":
            del label[at]
        elif wrong == "another":
            label[at] = plant.choice(sorted(set(label.values()) - {was}) or ["?another"])
        else:
            copy = at
        wrong += f" {was}" + (f" by {label[at]}" if wrong == "another" else "")

    # which calls may come next after each, and then which go on alike: those
    # of one name whose next ones are alike (the coarsest such division)
    first: dict[int, list[int]] = {b: [i.addr for i in flow.body(b) if i.addr in label] for b in flow.leaders}
    if copy is not None:            # (an address in the middle of the call)
        label[copy + 1] = label[copy]
        first[flow.block(copy)].insert(first[flow.block(copy)].index(copy), copy + 1)
    ends = {b: flow.succ.get(flow.last(b), []) for b in flow.leaders}

    def after(blocks: list[int]) -> frozenset[int]:
        out: set[int] = set()
        seen: set[int] = set()
        work = list(blocks)
        while work:
            b = work.pop()
            if b in seen:
                continue
            seen.add(b)
            if first.get(b):
                out.add(first[b][0])
            elif not ends.get(b):
                out.add(0)              # it returns
            else:
                work += ends[b]
        return frozenset(out or {0})
    nexts: dict[int, frozenset[int]] = {}
    for b, sites in first.items():
        for a, follows in zip(sites, sites[1:]):
            nexts[a] = frozenset({follows})
        if sites:
            nexts[sites[-1]] = after(ends[b]) if ends[b] else frozenset({0})
    names = {n: k for k, n in enumerate(sorted(set(label.values())), 1)}
    of_site = {0: 0, **{a: names[n] for a, n in label.items()}}
    while True:
        found: dict[tuple[int, frozenset[int]], int] = {}
        new = {0: 0}
        for a in label:
            new[a] = found.setdefault((of_site[a], frozenset(of_site[n] for n in nexts[a])), len(found) + 1)
        done = len(set(new.values())) == len(set(of_site.values()))
        of_site = new
        if done:
            break
    out = Calls(Counter(label.values()), Counter(), marks=frozenset(marks), size=len(flow.ins), wrong=wrong)
    for _, n in {(of_site[a], n) for a, n in label.items()}:
        out.least[n] += 1
    for a, n in sorted(label.items()):
        out.sites[n].append(a)
        out.blocks[a] = flow.block(a)
    return out


# --- the rules -------------------------------------------------------------------

Gaps = dict[str, int]           # a callee: how many more the original has (less than 0: ours)


@dataclass
class Count:
    """How many of each there can be, as functions are laid open."""
    least: Counter[str]
    most: Counter[str]

    def opened(self, name: str, times: int, body: Calls) -> Count:
        """name's calls in its place, times of them."""
        least, most = Counter(self.least), Counter(self.most)
        least[name] = max(0, least[name] - times)
        most[name] = max(0, most[name] - times)
        for n, k in body.least.items():
            least[n] += k               # (its places may share their ends)
        for n, k in body.most.items():
            most[n] += k * times
        return Count(+least, +most)


def gaps(orig: Count, ours: Count, slots: Callable[[str], set[str]]) -> Gaps:
    """Where the two can't be equal: shared, direct and library."""
    out: Gaps = {}
    for n in {*orig.most, *ours.most}:
        if LIBRARY.fullmatch(n.lstrip("?").removeprefix("_imp_")) or n == "a pointer":
            continue
        if (over := orig.least[n] - ours.most[n]) > 0:
            out[n] = over
        elif (over := ours.least[n] - orig.most[n]) > 0:
            out[n] = -over
    # an import called through a register that isn't followed (it was kept in
    # the frame), and the length of a text by the C library's function, which
    # is lstrlenW but for a null
    known = {k: ours.most["a pointer"] if out[k] > 0 else orig.most["a pointer"] for k in out if k.startswith("_imp__")}
    if out.get("_imp__lstrlenW", 0) < 0:
        known["_imp__lstrlenW"] += orig.most["wcslen"]
    for k, n in known.items():
        if (left := max(0, abs(out[k]) - n)) == 0:
            del out[k]
        else:
            out[k] = left if out[k] > 0 else -left
    for n in sorted(k for k in out if not k.startswith("slot ")):
        for s in sorted(slots(n)):
            # the slot's calls that the other side has to spare, too
            here, there = (ours, orig) if out.get(n, 0) < 0 else (orig, ours)
            if n not in out:
                break
            spare = max(0, there.most[s] - here.least[s])
            if spare:
                k = min(spare, abs(out[n]))
                sign = 1 if out[n] > 0 else -1
                out[n] -= sign * k
                if s in out and (out[s] > 0) != (sign > 0):
                    out[s] += sign * min(k, abs(out[s]))
                for z in (n, s):
                    if out.get(z) == 0:
                        del out[z]
    return out


def like(callee: Calls, there: Calls) -> bool:
    """Whether most of what callee uses is used there too: its fields at their
    offsets, or four and more of them all moved alike (it's called on a part
    of what the caller has)."""
    if not callee.marks:
        return callee.size <= 24
    need = 3 * len(callee.marks)
    if 5 * len(callee.marks & there.marks) >= need:
        return True
    its = [int(m[1:], 16) for m in callee.marks if m[0] == "+"]
    has = [int(m[1:], 16) for m in there.marks if m[0] == "+"]
    by = Counter(h - i for i in its for h in has)
    return bool(by) and (n := max(by.values())) >= 4 and 5 * (n + len({m for m in callee.marks if m[0] != "+"}
                                                                    & there.marks)) >= need


def differences(orig: Calls, ours: Calls, body: Body, slots: Callable[[str], set[str]] = lambda n: set()
                ) -> tuple[Gaps, dict[str, str]]:
    """(what's left, {a function laid open: by which rule})."""
    a, b = Count(+orig.least, +orig.most), Count(+ours.least, +ours.most)
    opened: dict[str, str] = {}

    tries = 0

    def weight(g: Gaps) -> int:
        return sum(map(abs, g.values()))

    def lay(a: Count, b: Count, g: Gaps, depth: int, tried: frozenset[str]) -> tuple[Count, Count, Gaps, dict[str, str]]:
        """The best that laying functions open gives."""
        nonlocal tries
        how: dict[str, str] = {}
        again = True
        while again and g:
            again = False
            # those that one side has more of, there; and on the other side
            # those that would bring it what it has less of
            ways = [(n, g[n] > 0, abs(g[n])) for n in sorted(g, key=lambda n: (g[n] < 0, n))]
            for k in sorted(g) if depth >= DEEP - 1 else []:
                there = b if g[k] > 0 else a
                ways += [(n, g[k] < 0, times) for n in sorted(there.most) for times in range(1, min(there.most[n], 3) + 1)
                         if n not in g and not n.startswith("slot ") and (c := body(n)) is not None and k in c.most]
            for n, in_orig, times in ways:
                if n.startswith("slot ") or n in tried:
                    continue
                c = body(n)
                if c is None or tries >= TRIES:
                    continue
                tries += 1
                x, y = (a.opened(n, times, c), b) if in_orig else (a, b.opened(n, times, c))
                h = gaps(x, y, slots)
                more: dict[str, str] = {}
                alien = any(k not in orig.most and k not in ours.most for k in h)
                if depth and (alien or weight(h) >= weight(g) - (0 if c.most else 1)):
                    x, y, h, more = lay(x, y, h, depth - 1, tried | {n})
                if not c.most:
                    if not like(c, ours if in_orig else orig):
                        continue
                    rule = "likeness"
                else:
                    rule = "its calls"
                # (what neither side calls itself: it isn't that function in line)
                if weight(h) < weight(g) and not any(k not in orig.most and k not in ours.most for k in h):
                    a, b, g = x, y, h
                    how |= {**more, n: rule}
                    again = True
                    break
        return a, b, g, how
    a, b, g, opened = lay(a, b, gaps(a, b, slots), DEEP, frozenset())
    return g, opened


# --- both sides, by the original's addresses -------------------------------------------

@functools.lru_cache(maxsize=1)
def the_exe() -> fcompare.Exe:
    return fcompare.Exe()


def by_address(val: int, calling: bool = False) -> str:
    """An address of the original's: the library's and the imports by name."""
    exe = the_exe()
    n = exe.names.get(val, "")
    if n.startswith("_imp__") or LIBRARY.fullmatch(n):
        return n
    if calling and exe.code_end <= val < DATA:      # a slot of a vtable known when it was compiled
        to = int.from_bytes(exe.data(val, 4), "little")
        if to in exe.sizes:
            return f"{to:08x}"
    return f"{val:08x}"


@functools.lru_cache(maxsize=1)
def imports() -> frozenset[str]:
    return frozenset(n for n in the_exe().names.values() if n.startswith("_imp__"))


@functools.lru_cache(maxsize=None)
def calls_there(addr: int) -> Calls | None:
    size = tellcheck.whole_size(addr)
    if not size:
        return None
    exe = the_exe()
    return read_calls(exe.read, addr, lambda v: addr <= v < addr + size, by_address)


@functools.lru_cache(maxsize=None)
def in_game(addr: int) -> bool:
    """Whether a function is the game's own; the libraries' aren't laid open."""
    return any(a <= addr < b for a, b in game_regions())


@functools.lru_cache(maxsize=1)
def game_regions() -> list[tuple[int, int]]:
    rows = [line.split("\t") for line in (game.THIS.config / "regions.tsv").read_text().splitlines() if line[:1] != "#"]
    return [(int(c[0], 16), int(c[1], 16)) for c in rows if c[2] == "game"]


@functools.lru_cache(maxsize=1)
def slots_of() -> dict[str, set[str]]:
    """A function: the slots that vtables have it in."""
    out: dict[str, set[str]] = defaultdict(set)
    exe = the_exe()
    for line in (game.THIS.config / "classes.tsv").read_text().splitlines():
        c = line.split("\t")
        if line[:1] == "#" or not re.fullmatch("[0-9a-f]{8}", c[0]):
            continue
        table = int(c[0], 16)
        for k in range(2048):
            to = int.from_bytes(exe.data(table + 4 * k, 4), "little")
            if not game.THIS.text[0] <= to < game.THIS.text[1]:
                break
            out[f"{to:08x}"].add(f"slot {4 * k:#x}")
    return out


class Ours:
    """One of our objects, laid out so that it reads as the original does."""

    def __init__(self, path: str) -> None:
        self.obj = fcompare.Coff(path)
        self.images: dict[int, bytes] = {}
        self.functions = self.obj.functions()
        self.by_name = {fcompare.plain(f.name): f for f in self.functions}
        self.starts = {(f.sec, f.start): f for f in self.functions}

    def image(self, sec_i: int) -> bytes:
        if sec_i not in self.images:
            sec = self.obj.sections[sec_i - 1]
            data = bytearray(sec.data)
            for off, (si, typ) in sec.relocs.items():
                s = self.obj.symbols[si]
                to = SECTION + s.value if s.sec == sec_i else SYMBOLS + si * 0x2000
                v, = struct.unpack_from("<i", data, off)
                struct.pack_into("<I", data, off, (to + v - (SECTION + off + 4 if typ == 20 else 0)) & 0xFFFFFFFF)
            self.images[sec_i] = bytes(data)
        return self.images[sec_i]

    def symbol(self, name: str, add: int, theirs: set[str], calling: bool) -> str:
        """The address that a symbol of ours has in the original."""
        exe = the_exe()
        named = fcompare.plain(name)
        m = re.fullmatch(r"((?:LS)?(?:Class|Type)_[0-9a-f]{8})::\1", named)
        one = game.named(named) if m else None
        places = {one} if one is not None else exe.addresses(name)
        if places:
            known = {by_address(p + add & 0xFFFFFFFF, calling) for p in places}
            return min(known & theirs or known)
        for a in theirs:
            if re.fullmatch("[0-9a-f]{8}", a) and exe.names.get(int(a, 16), "").lstrip("_") == named.lstrip("_"):
                return a
        return named if LIBRARY.fullmatch(named) or named in imports() else "?" + named

    def calls(self, fn: fcompare.Function, theirs: set[str], plant: random.Random | None = None) -> Calls | None:
        image = self.image(fn.sec)

        def name(val: int, calling: bool) -> str:
            if val >= SYMBOLS:
                si, add = divmod(val - SYMBOLS, 0x2000)
                if si in self.obj.symbols:
                    return self.symbol(self.obj.symbols[si].name, add, theirs, calling)
            f = self.starts.get((fn.sec, val - SECTION))
            return self.symbol(f.name, 0, theirs, calling) if f else f"{val:#x}"
        return read_calls(lambda a, n: image[max(0, a - SECTION):a - SECTION + n], SECTION + fn.start,
                          lambda v: SECTION + fn.start <= v < SECTION + fn.end, name, plant)


@dataclass(frozen=True)
class Found:
    addr: int
    name: str
    obj: str
    kind: str
    callee: str
    original: int               # how many calls there are
    ours: int
    not_run: bool = False       # in blocks that no run came to


def not_reached(addr: int, built: float) -> set[int] | None:
    """The blocks that equivcheck's runs didn't come to; None if there's no
    log, or one of older code."""
    log = LOGS / f"{addr:08x}.txt"
    if not log.exists() or log.stat().st_mtime < built:
        return None
    for line in log.read_text().splitlines():
        if line.startswith("the original's blocks not reached:"):
            return {int(b, 16) for b in line.split(":", 1)[1].split()}
    return set()


def left_of(mine: Ours, addr: int, orig: Calls, ours: Calls) -> tuple[Gaps, dict[str, str]]:
    theirs = set(orig.most) | set(orig.marks)

    def body(n: str) -> Calls | None:
        if n.startswith("?"):
            f = mine.by_name.get(n[1:])
            return mine.calls(f, theirs) if f else None
        a = int(n, 16) if re.fullmatch("[0-9a-f]{8}", n) else addr
        return calls_there(a) if a != addr and in_game(a) else None
    return differences(orig, ours, body, lambda n: slots_of().get(n, set()))


def function(mine: Ours, fn: fcompare.Function, addr: int, path: Path, everything: bool) -> list[Found] | None:
    """None: one of the two can't be followed."""
    orig = calls_there(addr)
    if orig is None:
        return None
    theirs = set(orig.most) | set(orig.marks)
    ours = mine.calls(fn, theirs)
    if ours is None:
        return None
    left, opened = left_of(mine, addr, orig, ours)
    missed = not_reached(addr, path.stat().st_mtime) or set()
    fn_name = fcompare.plain(fn.name)
    out = []
    for n in sorted(left):
        a, b = orig.most[n], ours.most[n]
        kind = ("missing" if not b else "extra" if not a else "count")
        out.append(Found(addr, fn_name, path.stem, kind, n, a, b,
                         bool(orig.sites[n]) and all(orig.blocks[s] in missed for s in orig.sites[n])))
    if everything:
        out += [Found(addr, fn_name, path.stem, "likeness", n, orig.most[n], ours.most[n])
                for n, how in sorted(opened.items()) if how == "likeness"]
    return out


def planted(mine: Ours, fn: fcompare.Function, addr: int, n: int) -> list[tuple[str, bool]]:
    """[(which error, whether it's listed)]"""
    orig = calls_there(addr)
    out = []
    for k in range(n):
        ours = mine.calls(fn, set(orig.most) | set(orig.marks), random.Random(f"{addr} {k}")) if orig else None
        if orig is None or ours is None:
            break
        out.append((ours.wrong, bool(left_of(mine, addr, orig, ours)[0])))
    return out


def in_object(path: str, wanted: dict[str, int], everything: bool, plant: int
              ) -> tuple[list[Found], list[str], int, list[tuple[str, bool]]]:
    """(what's found, those that can't be followed, how many were compared,
    how the planted errors fared)"""
    mine, exe = Ours(path), the_exe()
    out: list[Found] = []
    lost: list[str] = []
    n = 0
    tests: list[tuple[str, bool]] = []
    for fn in mine.functions:
        name = fcompare.plain(fn.name)
        if name not in wanted:
            continue
        with contextlib.redirect_stdout(io.StringIO()):     # it prints its verdict
            verdict = fcompare.compare(mine.obj, fn, exe, wanted[name])
        if verdict == "match":
            continue
        n += 1
        found = function(mine, fn, wanted[name], Path(path), everything)
        if found is None:
            lost.append(f"{wanted[name]:08x} {name}")
        else:
            out += found
            if plant and not found:
                tests += planted(mine, fn, wanted[name], plant)
    return out, lost, n, tests


def known() -> dict[tuple[int, str], str]:
    if not KNOWN.exists():
        return {}
    rows = [line.split("\t") for line in KNOWN.read_text().splitlines() if line and line[0] != "#"]
    return {(int(r[0], 16), r[1]): r[2] for r in rows}


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("names", nargs="*", type=names.old)
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--plant", type=int, default=0, metavar="N")
    ap.add_argument("-j", type=int, default=8)
    args = ap.parse_args()
    if not fcompare.EXE.exists():
        raise SystemExit(f"callcheck: {game.missing()}")
    wanted = tellcheck.chosen(args.names)
    objects = sorted(str(p) for p in tellcheck.OBJECTS.glob("*.obj"))
    found: list[Found] = []
    lost: list[str] = []
    compared = 0
    tests: list[tuple[str, bool]] = []
    with cf.ProcessPoolExecutor(args.j) as pool:
        for fs, bad, n, ts in pool.map(in_object, objects, [wanted] * len(objects), [args.all] * len(objects),
                                       [args.plant] * len(objects)):
            tests += ts
            found += fs
            lost += bad
            compared += n
    if args.plant:
        of, seen = Counter(w.split()[0] for w, _ in tests), Counter(w.split()[0] for w, ok in tests if ok)
        print("callcheck: planted and listed: " + ", ".join(f"{k} {seen[k]} of {of[k]}" for k in sorted(of)))
        return 0
    read = known()
    left = [f for f in found if (f.addr, f.callee) not in read]
    lost = [s for s in lost if (int(s.split()[0], 16), "unread") not in read]
    kinds = (*KINDS, "likeness")
    exe = the_exe()
    for f in sorted(left, key=lambda f: (kinds.index(f.kind), f.addr, f.callee)):
        size = f" ({exe.sizes[int(f.callee, 16)]} bytes)" if re.fullmatch("[0-9a-f]{8}", f.callee) \
            and int(f.callee, 16) in exe.sizes else ""
        print(f"{f.kind:8s} {f.addr:08x} {f.name} ({f.obj}): {f.callee}{size}: {f.original} in the original,"
              f" {f.ours} in ours{', not run' if f.not_run else ''}")
    for s in lost:
        print(f"unread   {s}: its code or the original's can't be followed")
    counts = Counter(f.kind for f in left)
    print("callcheck: " + (", ".join(f"{counts[k]} {k}" for k in kinds if counts[k]) or "nothing")
          + f", in {len({f.addr for f in left})} of {compared} functions; {len(lost)} unread; {len(read)} read before")
    return 1 if counts.total() - counts["likeness"] or lost else 0


if __name__ == "__main__":
    sys.exit(main())
