#!/usr/bin/env python3
"""Which function, vtable and global of Lost Souls is which of the first game's (make pairs).

  tools/pair.py               pairs them, and writes config/lostsouls/pairs.tsv (functions and
                              vtables) and config/lostsouls/pairs-data.tsv (globals, constants, strings)
                              (config/lostsouls/pairs-read.tsv has those a person or an agent read:
                              what it says goes before anything else)
  tools/pair.py --test        and measures the methods on pairs held out from them
  tools/pair.py --symbols     the first game's names into config/lostsouls/symbols.tsv, through the pairs
                              (make script-bindings for each game first)
  tools/pair.py --check       both files well-formed (CI; no game needed)

It reads both executables and both maps (make analyze for each game). How it goes
(docs/LOSTSOULS.md, "The pairs", has the numbers):

- every function is cut into instructions, each a token with its addresses masked, but
  strings and imports standing for themselves;
- seeds: bodies that are the same and found once in each game; and functions that use
  strings nobody else does;
- then, round after round: calls and addresses at the aligned instructions of paired
  functions; the slots of paired vtables, aligned; and what lies between two paired
  neighbours, aligned as a sequence. Each candidate has a score, the log of how much
  likelier a true pair is to look so than a wrong one, and is taken only if it's well
  above every other candidate of both functions: a tie is never a pair;
- last, every pair is checked against its evidence, and those it speaks against dropped.
"""
from __future__ import annotations

import argparse
import csv
import difflib
import math
import multiprocessing
import os
import random
import re
import struct
import sys
from bisect import bisect_left, bisect_right
from collections import Counter, defaultdict
from collections.abc import Callable, Hashable, Iterable, Iterator, Sequence
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game  # noqa: E402

OUT = game.GAMES["lostsouls"].config / "pairs.tsv"
READ = game.GAMES["lostsouls"].config / "pairs-read.tsv"
OUT_DATA = game.GAMES["lostsouls"].config / "pairs-data.tsv"
OUT_ELSEWHERE = game.GAMES["lostsouls"].config / "pairs-elsewhere.tsv"
KINDS = ("func", "vtable", "data")
HOWS = {
    "func": ("read", "bytes", "strings", "calls", "data", "vtable", "order", "place", "folded"),
    "vtable": ("read", "stores", "slots", "folded"),
    "data": ("read", "operands", "text", "between", "folded"),
}

NUMBER = re.compile(r"0x[0-9a-f]+|\b\d+\b")
MEMORY = re.compile(r"\[([^\]]*)\]")
BRANCH = re.compile(r"^(j|loop|call)")


# --- the executables ----------------------------------------------------------

class Ref(NamedTuple):
    at: int             # the instruction's index
    kind: str           # f a function's start, d data, s a string, c inside code
    to: int


class Function:
    """One function's instructions, as the pairing compares them."""

    def __init__(self, address: int, size: int, region: str) -> None:
        self.address = address
        self.size = size
        self.region = region
        self.shape: list[str] = []      # mnemonic, operands; addresses, displacements and jumps masked
        self.detail: list[str] = []     # the same with the displacements
        self.jumps: list[int] = []      # where the jumps go, from the start
        self.code: list[tuple[int, str, str]] = []      # address, mnemonic, operands
        self.refs: list[Ref] = []
        self.disps: list[tuple[int, str, int]] = []     # instruction, base register, displacement
        self.strings: set[str] = set()

        self.virtual: list[int] = []    # its calls through far slots of a vtable
        self._exact: Hashable = None
        self._at: dict[int, list[Ref]] | None = None

    def exact(self) -> Hashable:
        if self._exact is None:
            self._exact = hash((tuple(self.detail), tuple(self.jumps)))
        return self._exact

    def refs_at(self, i: int) -> list[Ref]:
        if self._at is None:
            self._at = {}
            for r in self.refs:
                self._at.setdefault(r.at, []).append(r)
        return self._at.get(i, [])


class Exe:
    """An executable: its functions in order, vtables, strings."""

    def __init__(self, name: str) -> None:
        import capstone
        import pefile
        self.game = game.GAMES[name]
        pe = pefile.PE(str(self.game.orig / self.game.exe), fast_load=True)
        pe.parse_data_directories([pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
        self.base = self.game.image[0]
        self.image = bytes(pe.get_memory_mapped_image())
        self.text = self.game.text
        self.end = self.game.image[1]
        sections = {bytes(getattr(s, "Name")).rstrip(b"\0"): self.base + int(getattr(s, "VirtualAddress")) for s in pe.sections}
        self.data, self.writable, self.rsrc = sections[b".rdata"], sections[b".data"], sections[b".rsrc"]
        self.imports: dict[int, str] = {}
        for d in getattr(pe, "DIRECTORY_ENTRY_IMPORT"):
            for i in d.imports:
                n = i.name.decode() if i.name else f"#{i.ordinal}"
                self.imports[i.address] = f"{d.dll.decode().lower()}!{n}"
        with open(self.game.build / "map" / "functions.tsv", newline="") as fh:
            rows = [(int(r["address"], 16), int(r["size"]), r["region"]) for r in csv.DictReader(fh, delimiter="\t")]
        self.pieces: dict[int, int] = {}        # not functions: a piece's address, its function's
        md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        md.skipdata = True
        code: dict[int, list[tuple[int, int, str, str]]] = {}
        region_of: dict[int, str] = {}
        head = 0
        was_over = False
        for k, (a, size, region) in enumerate(rows):
            after = rows[k + 1][0] if k + 1 < len(rows) else a + size
            over = a + size > after     # it goes on elsewhere: a shared end
            size = min(size, after - a)
            lines = list(md.disasm_lite(self.image[a - self.base:a - self.base + size], a))
            # Ghidra's map also has functions that aren't: a switch's cases, and code a number seems to point at.
            # The compiler starts its functions at multiples of 16, and none falls through into the next.
            last = code[head][-1] if head and code[head] else None
            falls = last is not None and not was_over and last[0] + last[1] >= a and last[2] not in ("ret", "jmp", "int3", "call")
            was_over = over
            if region == "game" and head and (a % 16 or falls):
                self.pieces[a] = head
                code[head] += lines
            else:
                head = a
                code[a] = lines
                region_of[a] = region
        self.starts = set(code)
        self.vtables: dict[int, list[int]] = {}
        with open(self.game.build / "map" / "vtables.tsv", newline="") as fh:
            for r in csv.DictReader(fh, delimiter="\t"):
                self.vtables[int(r["address"], 16)] = [int(t, 16) for t in r["targets"].split(",")]
        self._strings: dict[int, str | None] = {}
        self.functions: dict[int, Function] = {}
        for a, lines in code.items():
            f = Function(a, sum(n for _, n, _, _ in lines), region_of[a])
            self._read(lines, f)
            self.functions[a] = f

    def string(self, a: int) -> str | None:
        """The text at an address, if it's one: four characters or more, of a byte or (Lost Souls' newer ones) two."""
        if a not in self._strings:
            o = a - self.base
            e = self.image.find(b"\0", o, o + 2048)
            b = self.image[o:e] if e >= 0 else b""
            ok = len(b) >= 4 and all(c >= 0x20 or c in (9, 10, 13) for c in b) and sum(0x20 <= c < 0x7F for c in b) >= len(b) * 0.7
            wide = re.match(rb"(?:[\t\n\r -~]\0){4,}\0\0", self.image[o:o + 4096]) if not ok else None
            self._strings[a] = b.decode("latin-1") if ok else wide.group()[:-2:2].decode() if wide else None
        return self._strings[a]

    def _read(self, instructions: Iterable[tuple[int, int, str, str]], f: Function) -> None:
        for i, (at, _, m, ops) in enumerate(instructions):
            f.code.append((at, m, ops))
            if BRANCH.match(m) and ops.startswith("0x"):
                t = int(ops, 16)
                if t in self.starts and t != f.address:
                    f.refs.append(Ref(i, "f", t))
                    s = d = f"{m} F"
                else:
                    f.jumps.append(t - f.address)
                    s = d = f"{m} J"
            else:
                inside = [x.span() for x in MEMORY.finditer(ops)]
                shape: list[str] = []
                detail: list[str] = []
                last = 0
                for x in NUMBER.finditer(ops):
                    v = int(x.group(), 0)
                    lo, hi = x.span()
                    shape.append(ops[last:lo])
                    detail.append(ops[last:lo])
                    last = hi
                    memory = next((s for s in inside if s[0] < lo < s[1]), None)
                    negative = ops[max(0, lo - 2):lo] == "- "
                    if self.base + 0x1000 <= v < self.rsrc and not negative:
                        w = self._address(i, v, f)
                        shape.append(w)
                        detail.append(w)
                    elif memory and ops[max(0, lo - 2):lo] in ("+ ", "- "):
                        base = re.match(r"\w+", ops[memory[0] + 1:])
                        f.disps.append((i, base.group() if base else "", -v if negative else v))
                        shape.append("D")
                        detail.append(x.group())
                    else:
                        shape.append(x.group())
                        detail.append(x.group())
                shape.append(ops[last:])
                detail.append(ops[last:])
                s, d = f"{m} {''.join(shape)}", f"{m} {''.join(detail)}"
                plain = MEMORY.search(ops)
                if plain and re.fullmatch(r"e[a-ds][xip]", plain.group(1)) and plain.group(1) != "esp":
                    f.disps.append((i, plain.group(1), 0))
                    s = s.replace(plain.group(), f"[{plain.group(1)} + D]")
            f.shape.append(s)
            f.detail.append(d)
            if m == "call" and f.disps and f.disps[-1][0] == i and f.disps[-1][2] >= 0x100:
                f.virtual.append(f.disps[-1][2])

    def _address(self, i: int, v: int, f: Function) -> str:
        if v in self.imports:
            return "I:" + self.imports[v]
        if v in self.starts:
            f.refs.append(Ref(i, "f", v))
            return "F"
        if self.text[0] <= v < self.text[1]:
            return "C"
        if v < self.data:
            return hex(v)
        s = self.string(v)
        if s is not None:
            f.refs.append(Ref(i, "s", v))
            f.strings.add(s)
            return "S:" + s
        f.refs.append(Ref(i, "d", v))
        return "A"


# --- what was read by hand --------------------------------------------------

class Reading(NamedTuple):
    address: int
    other: int
    kind: str
    pair: bool          # or that it isn't one
    evidence: str


def readings(errors: list[str] | None = None) -> list[Reading]:
    out: list[Reading] = []
    err: list[str] = [] if errors is None else errors
    for i, l in enumerate(READ.read_text().splitlines(), 1):
        if not l or l.startswith("#"):
            continue
        c = l.split("\t")
        if len(c) != 5 or c[2] not in KINDS or c[3] not in ("yes", "no") or not c[4].strip() or not all(re.fullmatch(r"[0-9a-f]{8}", x) for x in c[:2]):
            err.append(f"{READ.name}:{i}: want two addresses, func, vtable or data, yes or no, evidence")
            continue
        out.append(Reading(int(c[0], 16), int(c[1], 16), c[2], c[3] == "yes", c[4]))
    if [r[:2] for r in out] != sorted({r[:2] for r in out}):
        err.append(f"{READ.name}: not sorted by address, or a pair twice")
    if errors is None and err:
        raise SystemExit("\n".join(err))
    return out


# --- alikeness ----------------------------------------------------------------

def common(x: Sequence[Hashable], y: Sequence[Hashable]) -> int:
    """The length of the longest common subsequence, by bits (Hyyro)."""
    where: dict[Hashable, int] = {}
    for i, t in enumerate(x):
        where[t] = where.get(t, 0) | 1 << i
    full = (1 << len(x)) - 1
    v = full
    for t in y:
        m = where.get(t)
        if m is not None:
            u = v & m
            v = ((v + u) | (v - u)) & full
    return len(x) - v.bit_count()


def alike(x: Sequence[Hashable], y: Sequence[Hashable]) -> float:
    return 2 * common(x, y) / (len(x) + len(y)) if x or y else 1.0


def percent(f: Function, g: Function) -> int:
    """How alike two functions are: 100 is the same, addresses aside."""
    if f.exact() == g.exact():
        return 100
    return min(99, round(100 * alike(f.detail, g.detail)))


class Aligned(NamedTuple):
    a: int              # instruction
    b: int
    run: int            # how many in a row are the same


def align(x: Sequence[str], y: Sequence[str]) -> list[Aligned]:
    """The instructions of one function beside those of the other: first those found once in both, in order
    (patience), then what lies between them."""
    pairs: list[tuple[int, int]] = []

    def part(a: int, b: int, c: int, d: int) -> None:
        while a < b and c < d and x[a] == y[c]:
            pairs.append((a, c))
            a, c = a + 1, c + 1
        while a < b and c < d and x[b - 1] == y[d - 1]:
            b, d = b - 1, d - 1
            pairs.append((b, d))
        if a == b or c == d:
            return
        n, m = Counter(x[a:b]), Counter(y[c:d])
        at = {y[j]: j for j in range(c, d) if m[y[j]] == 1}
        marks = rising([(i, at[x[i]]) for i in range(a, b) if n[x[i]] == 1 and x[i] in at])
        if marks:
            for i, j in marks:
                part(a, i, c, j)
                pairs.append((i, j))
                a, c = i + 1, j + 1
            part(a, b, c, d)
        else:
            for k in difflib.SequenceMatcher(None, x[a:b], y[c:d], False).get_matching_blocks():
                pairs.extend((a + k.a + i, c + k.b + i) for i in range(k.size))

    part(0, len(x), 0, len(y))
    return in_runs(sorted(pairs))


def in_runs(pairs: list[tuple[int, int]]) -> list[Aligned]:
    out: list[Aligned] = []
    i = 0
    while i < len(pairs):
        k = i + 1
        while k < len(pairs) and pairs[k] == (pairs[k - 1][0] + 1, pairs[k - 1][1] + 1):
            k += 1
        out += [Aligned(a, b, k - i) for a, b in pairs[i:k]]
        i = k
    return out


# --- sequences ----------------------------------------------------------------

def add(x: float, y: float) -> float:
    if x < y:
        x, y = y, x
    return x if y < x - 40 else x + math.log1p(math.exp(y - x))


def posterior(n: int, m: int, score: Callable[[int, int], float], gap: float) -> dict[tuple[int, int], float]:
    """How sure each pair (i, j) is, over all ways to align two sequences of n and m things."""
    s = [[score(i, j) for j in range(m)] for i in range(n)]
    fw = [[-1e9] * (m + 1) for _ in range(n + 1)]
    bw = [[-1e9] * (m + 1) for _ in range(n + 1)]
    fw[0][0] = bw[n][m] = 0.0
    for i in range(n + 1):
        for j in range(m + 1):
            v = fw[i][j]
            if i:
                v = add(v, fw[i - 1][j] - gap)
            if j:
                v = add(v, fw[i][j - 1] - gap)
            if i and j:
                v = add(v, fw[i - 1][j - 1] + s[i - 1][j - 1])
            fw[i][j] = v
    for i in range(n, -1, -1):
        for j in range(m, -1, -1):
            v = bw[i][j]
            if i < n:
                v = add(v, bw[i + 1][j] - gap)
            if j < m:
                v = add(v, bw[i][j + 1] - gap)
            if i < n and j < m:
                v = add(v, bw[i + 1][j + 1] + s[i][j])
            bw[i][j] = v
    total = fw[n][m]
    out: dict[tuple[int, int], float] = {}
    for i in range(n):
        for j in range(m):
            p = fw[i][j] + s[i][j] + bw[i + 1][j + 1] - total
            if p > -3:
                out[i, j] = min(1.0, math.exp(p))
    return out


def rising(pairs: list[tuple[int, int]]) -> list[tuple[int, int]]:
    """The longest part of pairs (sorted by their first) whose second rises."""
    tails: list[int] = []
    at: list[int] = []
    back: list[int] = []
    for k, (_, b) in enumerate(pairs):
        i = bisect_left(tails, b)
        if i == len(tails):
            tails.append(b)
            at.append(k)
        else:
            tails[i] = b
            at[i] = k
        back.append(at[i - 1] if i else -1)
    out: list[tuple[int, int]] = []
    k = at[-1] if at else -1
    while k >= 0:
        out.append(pairs[k])
        k = back[k]
    return out[::-1]


CELLS = 60000


def between(n: int, m: int, known: list[tuple[int, int]], taken_a: set[int], taken_b: set[int],
            ends: bool = True, reach: int = 40) -> Iterator[tuple[list[int], list[int]]]:
    """What lies between known neighbours: the free indices of both sequences, chain after chain."""
    left = sorted(known)
    first = True
    while left:
        chain = rising(left)
        if len(chain) < (1 if first else 3):
            return
        marks = [(-1, -1), *chain, (n, m)] if first and ends else chain
        for (a, b), (c, d) in zip(marks, marks[1:]):
            if not first and (c - a > reach or d - b > reach):
                continue
            x = [i for i in range(a + 1, c) if i not in taken_a]
            y = [j for j in range(b + 1, d) if j not in taken_b]
            if x and y and len(x) * len(y) <= CELLS:
                yield x, y
        inside = set(chain)
        left = [p for p in left if p not in inside]
        first = False


# --- pairing ------------------------------------------------------------------

class Vote(NamedTuple):
    count: float
    where: int          # from how many functions


class Pairing:
    def __init__(self, a: Exe, b: Exe) -> None:
        self.a, self.b = a, b
        self.fa, self.fb = a.functions, b.functions
        self.order_a, self.order_b = sorted(self.fa), sorted(self.fb)
        self.index_a = {x: i for i, x in enumerate(self.order_a)}
        self.index_b = {x: i for i, x in enumerate(self.order_b)}
        self.to: dict[int, int] = {}
        self.back: dict[int, int] = {}
        self.how: dict[int, str] = {}
        self.vto: dict[int, int] = {}
        self.vback: dict[int, int] = {}
        self.vhow: dict[int, str] = {}
        self.words: dict[int, list[str]] = {}
        self.near: dict[int, int] = {}
        self.slot_users: Counter[int] = Counter()
        self.hand, self.aside = [], []      # aside: what the maps don't have, or a second name of one address
        named: set[int] = set()
        for r in readings():
            if r.pair and (r.kind == "func" and (r.address not in self.fa or r.other not in self.fb)
                           or r.kind == "vtable" and (r.address not in a.vtables or r.other not in b.vtables)
                           or r.kind != "func" and r.other in named):
                self.aside.append(Pair(r.address, r.other, r.kind, "read+folded" if r.other in named else "read", 100))
            else:
                self.hand.append(r)
                named |= {r.other} if r.pair else set()
        self.banned: set[tuple[int, int]] = {(r.address, r.other) for r in self.hand if not r.pair}
        self.folded: dict[int, int] = {}        # a second one of the first game's, for one of Lost Souls'
        self.slot_to: dict[int, int] = {}       # a virtual call's displacement in the big vtables, in each game
        self._ratio: dict[tuple[int, int], float] = {}
        self._aligned: dict[tuple[int, int], list[Aligned]] = {}
        self.shape_a = Counter(tuple(f.shape) for f in self.fa.values())
        self.shape_b = Counter(tuple(f.shape) for f in self.fb.values())
        self.calls_a = {x: {r.to for r in f.refs if r.kind == "f"} for x, f in self.fa.items()}
        self.calls_b = {x: {r.to for r in f.refs if r.kind == "f"} for x, f in self.fb.items()}
        self.callers_a = Counter(t for s in self.calls_a.values() for t in s)
        self.data_a = {x: {r.to for r in f.refs if r.kind == "d"} for x, f in self.fa.items()}
        self.data_b = {x: {r.to for r in f.refs if r.kind == "d"} for x, f in self.fb.items()}
        self.readers_a = Counter(t for s in self.data_a.values() for t in s)
        self.dto: dict[int, dict[int, float]] = {}      # a global: those it stands beside, how often
        self.dback: dict[int, dict[int, float]] = {}
        self.vfor: dict[int, set[int]] = {}             # a paired vtable: the functions that say so
        self.own: dict[int, dict[tuple[int, int], float]] = {}  # each pair's part in that
        self.users_a: Counter[str] = Counter(s for f in self.fa.values() for s in f.strings)
        self.users_b: Counter[str] = Counter(s for f in self.fb.values() for s in f.strings)
        self.renamed: set[tuple[int, int]] = set()      # the pairs aligned by realign
        self.blind = False      # --test: the functions' looks not used
        self.strict = True

    # one pair's score: the log of how much likelier it is to look so if it's true

    def alone(self, x: int, y: int) -> bool:
        """The same bodies, and no other function of either game has their shape. That no other has their
        very bytes isn't enough: where a field moved, the reader of the next one has the bytes now."""
        f, g = self.fa.get(x), self.fb.get(y)
        return (f is not None and g is not None and f.exact() == g.exact() and len(f.shape) >= 14
                and self.shape_a[tuple(f.shape)] == 1 and self.shape_b[tuple(g.shape)] == 1)

    def ratio(self, x: int, y: int) -> float:
        r = self._ratio.get((x, y))
        if r is None:
            r = self._ratio[x, y] = alike(self.fa[x].shape, self.fb[y].shape)
        return r

    def looks(self, x: int, y: int) -> float:
        if self.blind:
            return 0.0
        f, g = self.fa[x], self.fb[y]
        n = len(self.fb)
        if f.exact() == g.exact():
            return min(9.0, math.log(n / self.shape_b[tuple(g.shape)]) + 0.5)
        if f.shape == g.shape:
            return min(8.0, math.log(n / self.shape_b[tuple(g.shape)])) - 1.0
        size = max(len(f.shape), len(g.shape))
        if min(len(f.shape), len(g.shape)) * 2 / (len(f.shape) + len(g.shape)) < 0.5:
            return -7.0
        return max(-7.0, min(8.0, (self.ratio(x, y) - 0.70) * min(size, 60) * 0.4))

    def refs(self, x: int, y: int) -> float:
        """What the two call and name: the same things, or others."""
        s = 0.0
        theirs = self.calls_b[y]
        for t in self.calls_a[x]:
            u = self.to.get(t)
            if u is not None and t != x:
                w = min(3.0, 0.5 * math.log(len(self.fa) / self.callers_a[t]))
                s += w if u in theirs else -w * 0.7
        f, g = self.fa[x].strings, self.fb[y].strings
        for t in f & g:
            s += min(4.0, math.log(len(self.fa) / self.users_a[t]) / 2)
        s -= 1.0 * len(f ^ g)
        return max(-6.0, min(8.0, s))

    def globals(self, x: int, y: int) -> tuple[float, float]:
        """The globals and vtables the two use, for and against, by what the other pairs say of them."""
        own = self.own.get(x, {}) if self.to.get(x) == y else {}
        good = bad = 0.0
        theirs, mine = self.data_b[y], self.data_a[x]
        for here, there, by in ((mine, theirs, self.dto), (theirs, mine, self.dback)):
            for t in here:
                l = by.get(t)
                if not l:
                    continue
                first = here is mine
                v = t if first else self.vback.get(t, -1)
                if v in self.vfor and not self.vfor[v] - {x}:
                    continue        # nobody else says so
                w = {u: c - own.get((t, u) if first else (u, t), 0.0) for u, c in l.items()}
                u = max(w, key=lambda k: w[k])
                if w[u] < 0.7 or w[u] < 0.75 * sum(c for c in w.values() if c > 0.01):
                    continue
                if u in there:
                    if first:
                        good += min(3.0, 0.5 * math.log(len(self.fa) / self.readers_a[t]))
                else:
                    bad += min(2.0, 0.5 * math.log(len(self.fa) / max(1, self.readers_a.get(t if first else u, 1)))) * min(1.5, w[u])
        return min(8.0, good), min(10.0, bad)

    def slots_called(self, x: int, y: int) -> float:
        """Whether the two call the same far slots, by where the paired vtables have them."""
        l, m = self.fa[x].virtual, self.fb[y].virtual
        if len(l) != len(m) or not self.slot_to:
            return 0.0
        known = [(self.slot_to[d], e) for d, e in zip(l, m) if d in self.slot_to]
        good = sum(d == e for d, e in known)
        return min(3.0, 1.0 * good) - min(6.0, 3.0 * (len(known) - good))

    def note_slots(self) -> None:
        count: dict[int, Counter[int]] = defaultdict(Counter)
        for v, w in self.vto.items():
            if len(self.a.vtables[v]) >= 100:
                for i, j, s in self.slots(v, w):
                    if s > 0.98:
                        count[4 * i][4 * j] += 1
        self.slot_to = {}
        for d, l in count.items():
            j, n = l.most_common(1)[0]
            if d >= 0x100 and n >= 3 and n >= 0.95 * sum(l.values()):
                self.slot_to[d] = j

    def trust(self, x: int) -> float:
        """How much a pair's word is worth to others: little if only its place speaks for it."""
        w = self.words.get(x)
        if w is None:
            return 0.4 if self.how.get(x) == "order" else 1.0
        return 0.4 if w == ["order"] or not set(w) - {"data", "vtable"} else 1.0

    def note_globals(self) -> None:
        """What the pairs so far say of the globals and vtables; a vtable's slots have the last word."""
        self.dto, self.dback, self.own = {}, {}, {}
        for x, l in self.votes("d", own=self.own).items():
            for y, w in l.items():
                self.dto.setdefault(x, {})[y] = w.count
                self.dback.setdefault(y, {})[x] = w.count
        self.vfor = {}
        for x, y in self.vto.items():
            # who says so: those that store them, and the slots few others have
            t = set(self.b.vtables[y])
            self.vfor[x] = {f for f, l in self.own.items() if (x, y) in l} | {
                f for f in self.a.vtables[x] if self.slot_users[f] <= 3 and self.to.get(f) in t}
            self.dto[x] = {y: 3.0}
            self.dback[y] = {x: 3.0}

    def score(self, x: int, y: int) -> float:
        if (x, y) in self.banned:
            return -20.0
        s = self.looks(x, y)
        if s <= -7.0 and not self.fa[x].strings & self.fb[y].strings:
            return s
        good, bad = self.globals(x, y)
        return s + self.refs(x, y) + good - bad + self.slots_called(x, y)

    def take(self, x: int, y: int, how: str) -> bool:
        if x in self.to or y in self.back or (x, y) in self.banned:
            return False
        self.to[x] = y
        self.back[y] = x
        self.how[x] = how
        return True

    def drop(self, x: int) -> None:
        y = self.to.pop(x)
        del self.back[y]
        self.how.pop(x, None)

    def aligned(self, x: int, y: int) -> list[Aligned]:
        r = self._aligned.get((x, y))
        if r is None:
            r = self._aligned[x, y] = align(self.fa[x].shape, self.fb[y].shape)
        return r

    def fill(self, k: tuple[int, int], l: list[Aligned]) -> list[Aligned]:
        """What the names kept apart between two aligned stretches, put side by side again if it's otherwise the
        same, line by line: else a wrong pair would hide the very calls that show it."""
        x, y = self.fa[k[0]].shape, self.fb[k[1]].shape
        pairs = [(p.a, p.b) for p in l]
        for (a, b), (c, d) in zip([(-1, -1), *pairs], [*pairs, (len(x), len(y))]):
            if c - a == d - b > 1 and x[a + 1:c] == y[b + 1:d]:
                pairs += [(a + 1 + i, b + 1 + i) for i in range(c - a - 1)]
        return in_runs(sorted(pairs))

    def realign(self) -> int:
        """Where the aligned calls contradict the pairs (a run of alike lines with more in one game, as the
        registrations of the scripts' natives), aligns the two again with each paired function's name in its line."""
        todo: list[tuple[int, int]] = []
        for x, y in self.to.items():
            f, g = self.fa[x], self.fb[y]
            if (x, y) in self.renamed or not f.refs or not g.refs:
                continue
            for p in self.aligned(x, y):
                l, m = f.refs_at(p.a), g.refs_at(p.b)
                if l and m and l[0].kind == m[0].kind == "f" and (
                        self.to.get(l[0].to, m[0].to) != m[0].to or self.back.get(m[0].to, l[0].to) != l[0].to):
                    todo.append((x, y))
                    break
        again = todo + list(self.renamed)
        lines: list[tuple[list[str], list[str]]] = []
        for x, y in again:
            f, g = self.fa[x], self.fb[y]
            s, t = list(f.shape), list(g.shape)
            for r in f.refs:
                if r.to in self.to:
                    s[r.at] += f" {self.to[r.to]:x}"
            for r in g.refs:
                if r.to in self.back:
                    t[r.at] += f" {r.to:x}"
            lines.append((s, t))
        self.renamed.update(todo)
        with multiprocessing.get_context("fork").Pool(min(16, os.cpu_count() or 1)) as pool:
            for k, r in zip(again, pool.starmap(align, lines, chunksize=8)):
                self._aligned[k] = self.fill(k, r)
        return len(todo)

    def prepare(self) -> None:
        """The alignments of the pairs so far, on every processor."""
        todo = [(x, y) for x, y in self.to.items() if (x, y) not in self._aligned]
        if len(todo) < 50:
            return
        global _SHARED
        _SHARED = self
        with multiprocessing.get_context("fork").Pool(min(16, os.cpu_count() or 1)) as pool:
            for p, r in zip(todo, pool.map(_align_one, todo, chunksize=16)):
                self._aligned[p] = r

    # the methods

    def seeds(self) -> None:
        for r in self.hand:
            if r.pair and r.kind == "func":
                self.take(r.address, r.other, "read")
        eb = {f.exact(): y for y, f in self.fb.items()}
        for x, f in self.fa.items():
            if self.alone(x, eb.get(f.exact(), -1)):
                self.take(x, eb[f.exact()], "bytes")
        by: dict[str, tuple[list[int], list[int]]] = defaultdict(lambda: ([], []))
        for side, fs in ((0, self.fa), (1, self.fb)):
            for x, f in fs.items():
                for s in f.strings:
                    by[s][side].append(x)
        votes: Counter[tuple[int, int]] = Counter()
        for p, q in by.values():
            if len(p) == 1 and len(q) == 1:
                votes[p[0], q[0]] += 1
        self.settle({k: 3.0 * min(v, 3) for k, v in votes.items()}, "strings", 5.0)

    def settle(self, found: dict[tuple[int, int], float], how: str, enough: float, margin: float = 3.0) -> int:
        """Takes the candidates whose evidence and looks together are enough, and well above any other's."""
        row: dict[int, list[tuple[float, int]]] = defaultdict(list)
        col: dict[int, list[tuple[float, int]]] = defaultdict(list)
        for (x, y), w in found.items():
            if x in self.to or y in self.back:
                continue
            t = w + self.score(x, y)
            row[x].append((t, y))
            col[y].append((t, x))
        got = 0
        for x, l in row.items():
            l.sort(reverse=True)
            t, y = l[0]
            if t < enough or (len(l) > 1 and l[1][0] > t - margin):
                continue
            c = sorted(col[y], reverse=True)
            if c[0][1] == x and (len(c) < 2 or c[1][0] <= t - margin):
                got += self.take(x, y, how)
        return got

    def votes(self, kinds: str, own: dict[int, dict[tuple[int, int], float]] | None = None) -> dict[int, dict[int, Vote]]:
        """The addresses at aligned instructions of paired functions: who stands beside whom."""
        count: dict[int, dict[int, float]] = defaultdict(lambda: defaultdict(float))
        where: dict[int, dict[int, int]] = defaultdict(lambda: defaultdict(int))
        for x, y in self.to.items():
            f, g = self.fa[x], self.fb[y]
            if not f.refs or not g.refs:
                continue
            beside = {p.a: p for p in self.aligned(x, y)}
            theirs: dict[int, list[Ref]] = defaultdict(list)
            for r in g.refs:
                if r.kind in kinds:
                    theirs[r.at].append(r)
            seen: dict[tuple[int, int], float] = defaultdict(float)
            for i in {r.at for r in f.refs if r.kind in kinds}:
                p = beside.get(i)
                if p is None or p.b not in theirs:
                    continue
                mine = [r for r in f.refs_at(i) if r.kind in kinds]
                if len(mine) != len(theirs[p.b]):
                    continue
                for r, q in zip(mine, theirs[p.b]):
                    seen[r.to, q.to] = max(seen[r.to, q.to], 1.0 if p.run >= 4 else 0.3)
            trust = self.trust(x)
            for k in seen:
                seen[k] *= trust
            if own is not None:
                own[x] = seen
            for (t, u), w in seen.items():
                count[t][u] += w
                where[t][u] += 1
        return {t: {u: Vote(w, where[t][u]) for u, w in l.items()} for t, l in count.items()}

    def by_calls(self) -> dict[tuple[int, int], float]:
        found: dict[tuple[int, int], float] = {}
        v = self.votes("f")
        into: dict[int, float] = defaultdict(float)
        for l in v.values():
            for y, w in l.items():
                into[y] += w.count
        for x, l in v.items():
            total = sum(w.count for w in l.values())
            for y, w in l.items():
                found[x, y] = min(12.0, 2.5 * w.count) * (2 * w.count / max(total, into[y]) - 1)
        # what the calls say of the pairs they don't show, too: that they're others'
        for x, y in self.to.items():
            if (x, y) not in found:
                against = max(sum(w.count for w in v.get(x, {}).values()), into.get(y, 0.0))
                if against:
                    found[x, y] = -min(12.0, 2.5 * against)
        return found

    def by_order(self) -> dict[tuple[int, int], float]:
        """What lies between two paired neighbours, aligned: how sure each pair is."""
        known = [(self.index_a[x], self.index_b[y]) for x, y in self.to.items()]
        out: dict[tuple[int, int], float] = {}
        ta, tb = {i for i, _ in known}, {j for _, j in known}
        for p, q in between(len(self.order_a), len(self.order_b), known, ta, tb):
            xs, ys = [self.order_a[i] for i in p], [self.order_b[j] for j in q]
            for (i, j), s in posterior(len(xs), len(ys), lambda i, j: self.score(xs[i], ys[j]), 3.0).items():
                k = xs[i], ys[j]
                out[k] = max(out.get(k, 0.0), s)
        return out

    def slots(self, v: int, w: int) -> list[tuple[int, int, float]]:
        """The slots of two vtables, aligned: slot, slot, how sure."""
        p, q = self.a.vtables[v], self.b.vtables[w]
        known: list[tuple[int, int]] = []
        at: dict[int, list[int]] = defaultdict(list)
        for j, t in enumerate(q):
            at[t].append(j)
        for i, t in enumerate(p):
            js = at.get(self.to.get(t, -1), [])
            if len(js) == 1 and p.count(t) == 1:
                known.append((i, js[0]))
        chain = rising(known)
        out = [(i, j, 1.0) for i, j in chain]

        def score(i: int, j: int) -> float:
            x, y = p[i], q[j]
            if x in self.to or y in self.back:
                return 4.0 if self.to.get(x) == y else -5.0
            return max(-5.0, self.score(x, y))

        marks = [(-1, -1), *chain, (len(p), len(q))]
        for (a, b), (c, d) in zip(marks, marks[1:]):
            if c - a > 1 and d - b > 1:
                for (i, j), s in posterior(c - a - 1, d - b - 1, lambda i, j: score(a + 1 + i, b + 1 + j), 3.0).items():
                    out.append((a + 1 + i, b + 1 + j, s))
        return sorted(out)

    def by_slots(self) -> dict[tuple[int, int], float]:
        best: dict[tuple[int, int], float] = {}
        times: Counter[tuple[int, int]] = Counter()
        rows: Counter[int] = Counter()
        cols: Counter[int] = Counter()
        for v, w in self.vto.items():
            p, q = self.a.vtables[v], self.b.vtables[w]
            for i, j, s in self.slots(v, w):
                if s >= 0.9:
                    k = p[i], q[j]
                    best[k] = max(best.get(k, 0.0), s)
                    times[k] += 1
                    rows[p[i]] += 1
                    cols[q[j]] += 1
        return {(x, y): min(6.0, 3.0 + 1.0 * n) - 2.0 * (max(rows[x], cols[y]) - n) for (x, y), n in times.items()}

    def pair_vtables(self) -> None:
        """Vtables by the functions that store them, then by their place and their slots."""
        hand = {r.address: r.other for r in self.hand if r.pair and r.kind == "vtable"}
        v = self.votes("d")
        both: dict[tuple[int, int], float] = {}
        for x, l in v.items():
            if x in self.a.vtables:
                for y, w in l.items():
                    if y in self.b.vtables:
                        both[x, y] = w.count
        oa, ob = sorted(self.a.vtables), sorted(self.b.vtables)
        ia, ib = {x: i for i, x in enumerate(oa)}, {x: i for i, x in enumerate(ob)}
        total = {(x, y): min(8.0, 2.5 * w) + 1.5 * self.same_slots(x, y) for (x, y), w in both.items()}

        def beside(x: int, y: int) -> bool:
            return any((u := self.vto.get(oa[i])) is not None and 0 < (ib[u] - ib[y]) * (1 if i > ia[x] else -1) <= 3
                       for i in range(max(0, ia[x] - 2), min(len(oa), ia[x] + 3)) if i != ia[x])

        for again in range(2):      # the second time their neighbours count too
            if again:
                total = {(x, y): t + 4.0 * beside(x, y) for (x, y), t in total.items()}
            self.vto, self.vback = dict(hand), {y: x for x, y in hand.items()}
            self.vhow = {x: "read" for x in hand}
            row: dict[int, list[tuple[float, int]]] = defaultdict(list)
            col: dict[int, list[tuple[float, int]]] = defaultdict(list)
            for (x, y), t in total.items():
                row[x].append((t, y))
                col[y].append((t, x))
            for (x, y), t in sorted(total.items(), key=lambda k: -k[1]):
                rest = max([c for c, u in row[x] if u != y] + [c for c, u in col[y] if u != x], default=-9.0)
                if x not in self.vto and y not in self.vback and t >= 2.0 and t >= rest + 2.0:
                    self.vto[x], self.vback[y], self.vhow[x] = y, x, "stores"
        known = [(ia[x], ib[y]) for x, y in self.vto.items()]
        for p, q in between(len(oa), len(ob), known, {i for i, _ in known}, {j for _, j in known}):
            for (i, j), s in posterior(len(p), len(q), lambda i, j: self.same_slots(oa[p[i]], ob[q[j]]), 3.0).items():
                x, y = oa[p[i]], ob[q[j]]
                if s >= 0.97 and self.same_slots(x, y) > 1.5 and x not in self.vto and y not in self.vback:
                    self.vto[x], self.vback[y], self.vhow[x] = y, x, "slots"

    def sites(self) -> tuple[dict[int, Counter[int]], dict[int, Counter[int]]]:
        """Every aligned call of the paired functions, and every aligned slot of the paired vtables (a function in a
        slot counts once, however many vtables inherit it): whom each game has there, both ways."""
        to: dict[int, Counter[int]] = defaultdict(Counter)
        back: dict[int, Counter[int]] = defaultdict(Counter)
        for x, y in self.to.items():
            f, g = self.fa[x], self.fb[y]
            if not f.refs or not g.refs:
                continue
            for p in self.aligned(x, y):
                l, m = ([r.to for r in h.refs_at(i) if r.kind == "f"] for h, i in ((f, p.a), (g, p.b)))
                if len(l) == len(m) == 1:
                    to[l[0]][m[0]] += 1
                    back[m[0]][l[0]] += 1
        slots = {(self.a.vtables[v][i], self.b.vtables[w][j]) for v, w in self.vto.items() for i, j, s in self.slots(v, w) if s > 0.98}
        for t, u in slots:
            to[t][u] += 1
            back[u][t] += 1
        return to, back

    def between_neighbours(self, x: int, y: int, known: list[tuple[int, int]]) -> int:
        """On how many sides one of the three nearest pairs is as far off in both games, give or take 6."""
        i = bisect_left(known, (x, 0))
        n = 0
        for l in (known[max(0, i - 3):i], [k for k in known[i:i + 4] if k[0] != x][:3]):
            n += any((v > y) == (u > x) and v != y
                     and abs((self.index_b[y] - self.index_b[v]) - (self.index_a[x] - self.index_a[u])) <= 6 for u, v in l)
        return n

    def by_place(self) -> int:
        """Last, functions so changed that their looks spoke against them: most of the calls and slots of one have the
        other in Lost Souls and the other way round, and the neighbours agree, or there are 4 such places. Where the
        callers call a small new function around the old one now, that's the pair: a name is what they call."""
        hand = {(r.address, r.other) for r in self.hand if not r.pair}
        got = 0
        while True:
            self.prepare()
            to, back = self.sites()
            known = sorted(self.to.items())
            new = 0
            for x, l in sorted(to.items()):
                if x in self.to or not l:
                    continue
                y, n = l.most_common(1)[0]
                if (y in self.back or (x, y) in hand or n < 0.6 * sum(l.values()) or n < 0.6 * sum(back[y].values())
                        or back[y].most_common(1)[0][0] != x):
                    continue
                g = self.between_neighbours(x, y, known)
                if not (g == 2 or (g and n >= 2) or n >= 4):
                    continue
                if n < 4 and self.globals(x, y)[0] <= 0.5 and any(
                        z != y and z not in self.back and self.fb[z].shape == self.fb[y].shape
                        for z in self.order_b[max(0, self.index_b[y] - 12):self.index_b[y] + 13]):
                    continue        # one of a row of alike ones: which, the place alone can't tell
                self.banned.discard((x, y))
                if (x, y) not in hand and self.take(x, y, "place"):
                    self.words[x] = ["place"]
                    new += 1
            got += new
            if not new:
                return got

    def last_vtables(self) -> int:
        """At the end, a vtable alone between two paired neighbours in both games, stored at the same place by
        some pair and by none beside another."""
        oa, ob = sorted(self.a.vtables), sorted(self.b.vtables)
        v = self.votes("d")
        got = 0
        for x0, x, x1 in zip(oa, oa[1:], oa[2:]):
            if x in self.vto or x0 not in self.vto or x1 not in self.vto:
                continue
            i = ob.index(self.vto[x0])
            if i + 2 < len(ob) and ob[i + 2] == self.vto[x1] and ob[i + 1] not in self.vback and set(v.get(x, {})) == {ob[i + 1]}:
                y = ob[i + 1]
                self.vto[x], self.vback[y], self.vhow[x] = y, x, "stores"
                got += 1
        return got

    def folds(self) -> int:
        """The first game's functions whose pair another has already: Lost Souls has one copy of a template's
        where the first game has two, or one function for two alike. The callers say so, or the vtables."""
        self.folded = {r.address: r.other for r in self.hand if r.pair and r.kind == "func" and self.to.get(r.address) != r.other}
        calls = self.votes("f")
        slots: dict[int, Counter[int]] = defaultdict(Counter)
        for v, w in self.vto.items():
            for i, j, s in self.slots(v, w):
                slots[self.a.vtables[v][i]][self.b.vtables[w][j]] += s > 0.98
        for x in self.fa:
            if x in self.to or x in self.folded:
                continue
            count = Counter({y: w.count for y, w in calls.get(x, {}).items()}) + slots.get(x, Counter())
            if not count:
                continue
            y, n = count.most_common(1)[0]
            twin = self.back.get(y)
            if twin is None or n < 0.9 or n < 0.9 * sum(count.values()) or (x, y) in {(r.address, r.other) for r in self.hand}:
                continue
            f, g, h = self.fa[x], self.fa[twin], self.fb[y]
            if f.shape == g.shape or f.shape == h.shape or (n >= 2 and alike(f.detail, g.detail) > 0.9):
                self.folded[x] = y
        return len(self.folded)

    def same_slots(self, v: int, w: int) -> float:
        p, q = self.a.vtables[v], self.b.vtables[w]
        n = 0.0
        them = set(q)
        for t in set(p):
            u = self.to.get(t)
            if u is not None:
                rare = min(3.0, 0.5 * math.log(len(self.a.vtables) / self.slot_users[t]) + 0.3)
                n += self.trust(t) * (rare if u in them else -rare)
        return max(-8.0, min(8.0, n - 0.5 * abs(math.log(len(p) / len(q)))))

    def round(self) -> int:
        self.slot_users = Counter(t for v in self.a.vtables.values() for t in set(v))
        self.prepare()
        before = len(self.to)
        self.pair_vtables()
        self.note_globals()
        self.note_slots()
        self.settle(self.by_calls(), "calls", 6.0)
        self.settle(self.by_slots(), "vtable", 6.0)
        # the order is asked when the calls and slots have no more to say, and first only when it's surest
        if len(self.to) - before < 50:
            sure = 0.999 if self.strict else 0.97
            found = {k: self.score(*k) for k, s in self.by_order().items() if s >= sure}
            for (x, y), t in found.items():
                if t > (2.0 if self.strict else -1.0):
                    self.take(x, y, "order")
            self.strict = self.strict and len(self.to) - before >= 50
        return len(self.to) - before

    # what speaks for and against each pair

    def evidence(self, x: int, calls: dict[tuple[int, int], float], slots: dict[tuple[int, int], float],
                 near: dict[int, int]) -> tuple[list[str], float]:
        y = self.to[x]
        f, g = self.fa[x], self.fb[y]
        words: list[str] = []
        t = self.score(x, y)
        if self.alone(x, y):
            words.append("bytes")
            t += 4
        if any(self.users_a[s] == 1 and self.users_b[s] == 1 for s in f.strings & g.strings):
            words.append("strings")
            t += 3
        c = calls.get((x, y))
        if c is not None:
            t += c
            if c > 0:
                words.append("calls")
        if self.globals(x, y)[0] > 0.5:
            words.append("data")
        c = slots.get((x, y))
        if c is not None:
            t += c
            if c > 0:
                words.append("vtable")
        n = near[x]
        t += (-2.0, 1.0, 5.0)[n]
        if n == 2:
            words.append("order")
        return words, t

    def neighbours(self) -> dict[int, int]:
        """2: a pair's neighbours on both sides are near it in both games; 1: on one; 0: on none."""
        known = sorted((self.index_a[x], self.index_b[y]) for x, y in self.to.items())
        out: dict[int, int] = {}
        for k, (i, j) in enumerate(known):
            before = any(0 < j - known[h][1] <= 8 + 2 * (i - known[h][0]) for h in range(max(0, k - 2), k))
            after = any(0 < known[h][1] - j <= 8 + 2 * (known[h][0] - i) for h in range(k + 1, min(len(known), k + 3)))
            out[self.order_a[i]] = before + after
        return out

    def rival(self, x: int, words: list[str]) -> bool:
        """Whether a function without a pair, near one of the two or where the other's neighbours have theirs,
        fits as well."""
        y = self.to[x]
        s = self.score(x, y)
        i, j = self.index_a[x], self.index_b[y]
        if not {"bytes", "strings", "calls"} & set(words):
            f, g = self.fa[x], self.fb[y]
            if f.shape != g.shape and any(
                    k not in self.back and (x, k) not in self.banned and self.fb[k].shape == f.shape and self.score(x, k) > s
                    for k in self.order_b[max(0, j - 4):j + 5]):
                return True
        if (any(k not in self.back and (x, k) not in self.banned and self.score(x, k) > s + 2.5 for k in self.order_b[max(0, j - 12):j + 13])
                or any(k not in self.to and (k, y) not in self.banned and self.score(k, y) > s + 2.5 for k in self.order_a[max(0, i - 12):i + 13])):
            return True
        if self.near.get(x, 2) == 2:
            return False
        for v, w in self.vto.items():
            if self.vfor.get(v, set()) - {x} and x in self.a.vtables[v] and y in self.b.vtables[w]:
                return False        # a vtable that others pair has them in it
        for order, index, other, onto, one, two in (
                (self.order_a, self.index_a, self.order_b, self.to, x, 0), (self.order_b, self.index_b, self.order_a, self.back, y, 1)):
            place = self.index_a if two else self.index_b
            for d in (-4, -3, -2, -1, 1, 2, 3, 4):
                n = index[one] + d
                u = onto.get(order[n]) if 0 <= n < len(order) else None
                if u is None:
                    continue
                for k in other[place[u] + 1:place[u] - d + 4] if d < 0 else other[max(0, place[u] - d - 3):place[u]]:
                    pair = (x, k) if not two else (k, y)
                    paired = self.to if two else self.back
                    if pair == (x, y) or pair in self.banned or (k in paired and self.near.get(k if two else paired[k], 2)):
                        continue
                    # what the globals say may rest on this very pair, so it's left out
                    if self.looks(*pair) + self.refs(*pair) > self.looks(x, y) + self.refs(x, y) - 1.0:
                        return True
        return False

    def audit(self, least: float = 5.0) -> int:
        self.prepare()
        self.pair_vtables()
        self.note_globals()
        self.note_slots()
        calls, slots, near = self.by_calls(), self.by_slots(), self.neighbours()
        self.near = near
        bad: list[int] = []
        read = {(r.address, r.other) for r in self.hand if r.pair}
        to = self.sites()[0]
        self.words = {}
        for x in self.to:
            words, t = self.evidence(x, calls, slots, near)
            if (x, self.to[x]) in read:
                self.words[x] = ["read", *words]
                continue
            # callers that go elsewhere now: another version of it took over, or it's the wrong one
            astray = calls.get((x, self.to[x]), 0.0) <= -1.0 and to[x][self.to[x]] < 3 and not {"bytes", "strings"} & set(words)
            if astray and self.fa[x].shape != self.fb[self.to[x]].shape:
                bad.append(x)
            elif t < least or not words or self.rival(x, words):
                bad.append(x)
            else:
                self.words[x] = words
        for x in bad:
            self.banned.add((x, self.to[x]))
            self.drop(x)
        return len(bad)

    def seeds_only(self) -> None:
        self.to, self.back, self.how = {}, {}, {}
        self.seeds()

    def run(self, verbose: bool = True, seeded: bool = False) -> None:
        def say(s: str) -> None:
            if verbose:
                print("pairs:", s, flush=True)
        if not seeded:
            self.seeds()
        say(f"{len(self.to)} seeds {dict(Counter(self.how.values()))}")
        for _ in range(6):
            for _ in range(30):
                n = self.round()
                say(f"+{n}: {len(self.to)} functions, {len(self.vto)} vtables {dict(Counter(self.how.values()))}")
                if n < 3 and not self.strict:
                    break
            m = self.realign()
            n = self.audit()
            say(f"{m} aligned again, {n} dropped")
            if not n and not m:
                break
        say(f"{self.by_place()} functions more by their place alone")
        self.pair_vtables()
        say(f"{self.last_vtables()} vtables more, {self.folds()} functions folded into another's pair")


_SHARED: Pairing | None = None


def _align_one(p: tuple[int, int]) -> list[Aligned]:
    assert _SHARED is not None
    return align(_SHARED.fa[p[0]].shape, _SHARED.fb[p[1]].shape)


# --- the files ----------------------------------------------------------------

class Pair(NamedTuple):
    address: int
    other: int
    kind: str
    how: str
    alike: int


HEAD = """\
# Generated by tools/pair.py (make pairs; docs/LOSTSOULS.md, "The pairs"). Don't edit: run it again.
# {what}
# Columns: address	Lost Souls' address	kind	how	alike
"""
WHAT = """\
Which {} of the first game is which of Lost Souls: one line per pair, sorted.
# how, for a func: everything that says so, the strongest first: bytes (the same body, a shape found once in
# each game), strings (they alone use a string), calls (the same place in paired callers), data (they use the same globals), vtable (the same
# slot of paired vtables), order (between the same neighbours); place (it looks another,
# but its callers or vtables have this one there, and its neighbours agree: rewritten, so read it); read (by hand, pairs-read.tsv, whatever else
# speaks for it); folded: Lost Souls' function is another line's too, as the first game has two of it. For a vtable: stores (the same place in
# paired functions), slots (its place among the others, and its slots).
# alike, for a func: the instructions' likeness in percent, 100 the same but for the addresses; for a
# vtable: the slots of the first game's that have their pair in it."""
WHAT_DATA = """\
Which global, constant or string of the first game is which of Lost Souls: one line per pair, sorted.
# how: read (by hand, pairs-read.tsv), operands (the same place in paired functions), text (a string, the same in both),
# between (as far from the pairs on both sides, in both games, and named by a pair of functions, though not at the same place).
# alike, for operands: the share of the places that agree, in percent; else 100."""


def data_pairs(p: Pairing) -> list[Pair]:
    """The globals and constants at aligned instructions of paired functions, and the strings that are the same."""
    a, b = p.a, p.b
    votes = p.votes("d")
    hand = {r.address: r.other for r in p.hand if r.pair and r.kind == "data"}
    no = {(r.address, r.other) for r in p.hand if not r.pair}
    aside = {r.address for r in p.aside}
    into: dict[int, float] = defaultdict(float)
    for l in votes.values():
        for y, w in l.items():
            into[y] += w.count
    found: list[tuple[int, int, float, float]] = []
    for x, l in votes.items():
        y, w = max(l.items(), key=lambda k: k[1].count)
        share = w.count / max(into[y], sum(q.count for q in l.values()))
        if (x, y) in no or x in aside or x in hand or y in hand.values():
            continue
        if x == y or x in a.vtables or y in b.vtables or w.count < 0.9 or share < (0.6 if w.count >= 3 else 0.75):
            continue        # x == y: a number that only looks like an address
        if (x < a.writable) != (y < b.writable):
            continue
        if x < a.writable and a.image[x - a.base:x - a.base + 4] != b.image[y - b.base:y - b.base + 4] and (w.count < 2 or share < 1):
            continue        # another constant now, not this one elsewhere
        found.append((x, y, w.count, share))
    line = set(rising(sorted((x, y) for x, y, _, _ in found)))
    out = [Pair(x, y, "data", "operands", round(100 * share)) for x, y, n, share in found if n >= 2 or (x, y) in line]
    mine, theirs = texts(a), texts(b)
    out += [Pair(x, theirs[t], "data", "text", 100) for t, x in mine.items() if t in theirs and x not in hand and x not in aside]
    out += [Pair(x, y, "data", "read", 100) for x, y in hand.items()]
    out += [r for r in p.aside if r.kind == "data"]
    out += in_step(p, {r.address: r.other for r in out} | p.vto)
    return sorted(out)


def in_step(p: Pairing, known: dict[int, int]) -> list[Pair]:
    """The globals and constants the code names, without a pair yet, between two pairs as far apart in both games,
    and named by a pair of functions that way too."""
    users_a: dict[int, set[int]] = defaultdict(set)
    users_b: dict[int, set[int]] = defaultdict(set)
    for h, users in ((p.fa, users_a), (p.fb, users_b)):
        for u, f in h.items():
            for r in f.refs:
                if r.kind in "ds":
                    users[r.to].add(u)
    taken = set(known.values())
    votes = p.votes("d")
    no = {(r.address, r.other) for r in p.hand if not r.pair}
    at = sorted(known)
    out: list[Pair] = []
    for x in sorted(users_a.keys() - known.keys()):
        i = bisect_left(at, x)
        if 0 < i < len(at) and at[i] - at[i - 1] <= 0x200 and known[at[i]] - known[at[i - 1]] == at[i] - at[i - 1]:
            y = x + known[at[i - 1]] - at[i - 1]
            c, d = (int.from_bytes(e.image[t - e.base:t - e.base + 4], "little") for e, t in ((p.a, x), (p.b, y)))
            if x < p.a.writable and c != d and not (p.a.base <= c < p.a.end and p.b.base <= d < p.b.end):
                continue        # other constants
            if {p.to.get(u) for u in users_a[x]} & users_b.get(y, set()) and y in votes.get(x, {y: None}) and y not in taken and (x, y) not in no:
                out.append(Pair(x, y, "data", "between", 100))
    return out


class Elsewhere(NamedTuple):
    caller: int         # a function's or a vtable's address
    other: int
    address: int
    now: int
    kind: str
    places: int


WHAT_ELSEWHERE = """\
# Generated by tools/pair.py (make pairs; docs/LOSTSOULS.md, "The pairs"). Don't edit: run it again.
# Where a paired function names something else in Lost Souls than its names' pairs say, or a name without a
# pair: a function split in two (one for texts of bytes, one for UTF-16), a copy of it, a wrapper around it.
# What it names there goes before pairs.tsv and pairs-data.tsv. Not here: a place where it names what is
# another's pair, as the code itself changed there. Sorted.
# Columns: the caller (a function, or a vtable by its slots)	Lost Souls' caller	what it names	what Lost Souls' names there	kind	places
"""


def elsewhere(p: Pairing, data: dict[int, int]) -> list[Elsewhere]:
    """What the pairs' own aligned lines say against the other pairs, where the lines around them agree too."""
    count: Counter[tuple[int, int, int, int, str]] = Counter()
    right: Counter[tuple[int, int]] = Counter()
    known = p.back.keys() | p.vback.keys() | set(data.values())
    for x, y in p.to.items():
        f, g = p.fa[x], p.fb[y]
        same = f.shape == g.shape
        names: set[int] = set()
        for t in p.aligned(x, y):
            l, m = f.refs_at(t.a), g.refs_at(t.b)
            if len(l) != 1 or len(m) != 1 or l[0].kind != m[0].kind or l[0].kind not in "fd" or not (same or t.run >= 4):
                continue
            u, v = l[0].to, m[0].to
            func = l[0].kind == "f"
            if not func and u == v:
                continue
            now = p.to.get(u, p.folded.get(u)) if func else p.vto.get(u, data.get(u))
            if now == v:
                right[x, u] += 1
            # else other code, or the lines askew: Lost Souls' may name the pair a few lines on
            elif now is None or (v not in known and (same or now not in (names := names or {r.to for r in g.refs}))):
                count[x, y, u, v, "func" if func else "data"] += 1
    for v, w in p.vto.items():
        for i, j, s in p.slots(v, w):
            t, u = p.a.vtables[v][i], p.b.vtables[w][j]
            if s > 0.98 and p.to.get(t, p.folded.get(t)) != u:
                count[v, w, t, u, "func"] += 1
    # a caller's own lines may be paired askew: one that names the pair as often there isn't told
    return sorted(Elsewhere(*k, n) for k, n in count.items() if n > right[k[0], k[2]])


def texts(e: Exe) -> dict[str, int]:
    """The strings the functions use, each found at one address."""
    at: dict[str, set[int]] = defaultdict(set)
    for f in e.functions.values():
        for r in f.refs:
            if r.kind == "s":
                at[e.string(r.to) or ""].add(r.to)
    return {t: next(iter(l)) for t, l in at.items() if len(l) == 1}


def write(p: Pairing) -> list[Pair]:
    rows = [Pair(x, y, "func", "+".join(p.words[x]), percent(p.fa[x], p.fb[y])) for x, y in p.to.items()]
    rows += [Pair(x, y, "func", "read+folded" if any(r[:2] == (x, y) for r in p.hand) else "folded", percent(p.fa[x], p.fb[y])) for x, y in p.folded.items()]
    for x, y in p.vto.items():
        s, t = p.a.vtables[x], p.b.vtables[y]
        rows.append(Pair(x, y, "vtable", p.vhow[x], round(100 * common([p.to.get(k, -k) for k in s], t) / len(s))))
    rows = sorted(rows + [r for r in p.aside if r.kind != "data"])
    data = data_pairs(p)
    for path, what, l in ((OUT, WHAT.format("function and vtable"), rows), (OUT_DATA, WHAT_DATA, data)):
        path.write_text(HEAD.format(what=what) + "".join(f"{r.address:08x}\t{r.other:08x}\t{r.kind}\t{r.how}\t{r.alike}\n" for r in l))
    away = elsewhere(p, {r.address: r.other for r in data})
    OUT_ELSEWHERE.write_text(WHAT_ELSEWHERE + "".join(
        f"{r.caller:08x}\t{r.other:08x}\t{r.address:08x}\t{r.now:08x}\t{r.kind}\t{r.places}\n" for r in away))
    print(f"pairs: {len(away)} names that stand for something else in one caller", flush=True)
    return rows + data


def read(path: Path = OUT, errors: list[str] | None = None) -> list[Pair]:
    """The pairs of a file; what's malformed goes in errors, or stops here."""
    out: list[Pair] = []
    err: list[str] = [] if errors is None else errors
    games = game.GAMES["e2150"], game.GAMES["lostsouls"]
    back: dict[int, int] = {}
    for i, raw in enumerate(path.read_text().splitlines(), 1):
        if not raw.strip() or raw.startswith("#"):
            continue
        c = raw.split("\t")
        where = f"{path.name}:{i}"
        if len(c) != 5 or not all(re.fullmatch(r"[0-9a-f]{8}", x) for x in c[:2]) or not c[4].isdigit():
            err.append(f"{where}: want two addresses, kind, how, percent, tab-separated")
            continue
        r = Pair(int(c[0], 16), int(c[1], 16), c[2], c[3], int(c[4]))
        if r.kind not in KINDS or not set(r.how.split("+")) <= set(HOWS[r.kind]):
            err.append(f"{where}: {r.kind} by {r.how}: not one of {HOWS.get(r.kind, KINDS)}")
        if r.alike > 100:
            err.append(f"{where}: {r.alike}%")
        for g, x in zip(games, (r.address, r.other)):
            lo, hi = g.text if r.kind == "func" else (g.text[1], g.image[1])
            if not lo <= x < hi:
                err.append(f"{where}: {x:08x} isn't in {g.exe}'s {'code' if r.kind == 'func' else 'data'}")
        if out and r.address <= out[-1].address:
            err.append(f"{where}: not sorted, or a second pair of {r.address:08x}")
        if r.other in back and "folded" not in r.how:
            err.append(f"{where}: {r.other:08x} also on line {back[r.other]}")
        if "folded" not in r.how:
            back[r.other] = i
        out.append(r)
    if errors is None and err:
        raise SystemExit("\n".join(err))
    return out


def natives(g: game.Game) -> tuple[dict[int, int], dict[int, str]]:
    """The scripts' natives (make script-bindings): the first registration of each, and the name it reports."""
    first: dict[int, int] = {}
    name: dict[int, str] = {}
    with open(g.build / "map" / "script_bindings.tsv", newline="") as fh:
        for r in csv.DictReader(fh, delimiter="\t"):
            if r["native"]:
                first.setdefault(int(r["native"], 16), int(r["index"]))
                name[int(r["native"], 16)] = r["reported"]
    return first, name


def symbols() -> int:
    """The first game's names into config/lostsouls/symbols.tsv, through the pairs. An address in a name becomes
    the one it's paired with, and a native's number its registration's; what's there already stays."""
    here, there = game.GAMES["e2150"].config / "symbols.tsv", game.GAMES["lostsouls"].config / "symbols.tsv"
    pairs = {r.address: r for r in read() + read(OUT_DATA)}
    index, reports = natives(game.GAMES["lostsouls"])
    index_first, _ = natives(game.GAMES["e2150"])
    overloads = Counter(reports.values())
    lines = there.read_text().splitlines()
    head = [l for l in lines if l.startswith("#")]
    # what an earlier run wrote is written again
    rows = {int(l[:8], 16): l for l in lines if l and not l.startswith("#") and "\tpaired with " not in l}
    names = {l.split("\t")[2] for l in rows.values()}
    left: Counter[str] = Counter()
    for l in here.read_text().splitlines():
        if not l or l.startswith("#"):
            continue
        c = l.split("\t")
        a, name = int(c[0], 16), c[2]
        r = pairs.get(a)
        if r is None:
            left["without a pair"] += 1
            continue
        if r.other in rows:
            left["named already"] += 1
            continue
        inside = [int(x, 16) for x in re.findall(r"(?<=_)[0-9a-f]{8}(?![0-9a-f])", name)]
        if any(x not in pairs for x in inside):
            left["after something without a pair"] += 1
            continue
        for x in inside:
            name = name.replace(f"{x:08x}", f"{pairs[x].other:08x}")
        if a in index_first and name.endswith(f"_{index_first[a]}"):
            if r.other not in index or overloads[reports[r.other]] < 2:
                left["a native's number, not an overload's now"] += 1
                continue
            name = f"{name[:name.rindex('_')]}_{index[r.other]}"
        if name in names:
            left["whose name is taken"] += 1
            continue
        names.add(name)
        rows[r.other] = f"{r.other:08x}\t{c[1]}\t{name}\tpaired with {a:08x} ({r.how}), whose evidence is in config/symbols.tsv"
    there.write_text("\n".join(head + [rows[a] for a in sorted(rows)]) + "\n")
    print(f"pairs: {there.relative_to(game.ROOT)}: {len(rows)} names; not taken over: " + ", ".join(f"{n} {k}" for k, n in left.items()))
    return 0


def check() -> int:
    err: list[str] = []
    readings(err)
    n = [len(read(path, err)) for path in (OUT, OUT_DATA)]
    away = [l for l in OUT_ELSEWHERE.read_text().splitlines() if not l.startswith("#")]
    err += [f"{OUT_ELSEWHERE.name}: malformed: {l}" for l in away if not re.fullmatch(r"([0-9a-f]{8}\t){4}(func|data)\t\d+", l)]
    if away != sorted(away):
        err.append(f"{OUT_ELSEWHERE.name}: not sorted")
    for e in err:
        print(e, file=sys.stderr)
    print(f"pairs: {n[0]} functions and vtables, {n[1]} data" + (f"; {len(err)} errors" if err else ": ok"))
    return 1 if err else 0


def load_both() -> tuple[Exe, Exe]:
    with multiprocessing.get_context("fork").Pool(2) as pool:
        a, b = pool.map(Exe, ["e2150", "lostsouls"])
    return a, b


def load() -> Pairing:
    return Pairing(*load_both())


def test(p: Pairing) -> None:
    """Holds pairs that bytes or strings give back from the other methods, and counts what those find."""
    strong = sorted(x for x, w in p.words.items() if {"bytes", "strings"} & set(w))
    rng = random.Random(1)
    rng.shuffle(strong)
    whole, back, how = dict(p.to), dict(p.back), dict(p.how)
    count: Counter[tuple[str, str]] = Counter()
    folds = 10
    for k in range(folds):
        out = strong[k::folds]
        for x in out:
            p.drop(x)
        p.realign()
        for blind in (False, True):
            p.blind = blind
            p.pair_vtables()
            p.note_globals()
            order = {q: 10 * (s - 0.5) if s >= 0.97 else -99.0 for q, s in p.by_order().items()}
            for name, found, enough in (("calls", p.by_calls(), 6.0), ("vtable", p.by_slots(), 6.0), ("order", order, 0.0)):
                row: dict[int, list[tuple[float, int]]] = defaultdict(list)
                for (x, y), w in found.items():
                    if x not in p.to and y not in p.back:
                        t = w if name == "order" else w + p.score(x, y)
                        if t >= (enough if not blind else 2.4 if name == "calls" else 2.9):
                            row[x].append((t, y))
                for x in out:
                    l = sorted(row.get(x, []), reverse=True)
                    if not l or (len(l) > 1 and l[1][0] > l[0][0] - (2.4 if blind else 3.0)):
                        r = "none"
                    else:
                        r = "same" if l[0][1] == whole[x] else "other"
                        if r == "other":
                            print(f"pairs: test: {name}{' blind' if blind else ''}: {x:08x} {whole[x]:08x} but {l[0][1]:08x}")
                    count[name + (" blind" if blind else ""), r] += 1
        p.blind = False
        p.to, p.back, p.how = dict(whole), dict(back), dict(how)
    p.pair_vtables()
    for name in sorted({n for n, _ in count}):
        same, other, none = (count[name, r] for r in ("same", "other", "none"))
        print(f"pairs: test: {name}: {same} same, {other} other ({100 * other / max(1, same + other):.2f}%), {none} none")


def test_texts(p: Pairing) -> None:
    """Pairs strings by their places alone, their texts masked, and counts how often the texts are the same."""
    votes: dict[tuple[int, int], int] = Counter()
    for x, y in p.to.items():
        f, g = p.fa[x], p.fb[y]
        if f.strings and g.strings:
            hide = [[re.sub(r"S:.*", "A", t, flags=re.S) for t in h.shape] for h in (f, g)]
            for k in align(*hide):
                l, m = f.refs_at(k.a), g.refs_at(k.b)
                if k.run >= 4 and len(l) == len(m) == 1 and l[0].kind == m[0].kind == "s":
                    votes[l[0].to, m[0].to] += 1
    rows: Counter[int] = Counter()
    cols: Counter[int] = Counter()
    for (x, y), n in votes.items():
        rows[x] += n
        cols[y] += n
    same = [p.a.string(x) == p.b.string(y) for (x, y), n in votes.items() if n >= 0.75 * max(rows[x], cols[y])]
    print(f"pairs: test: operands, on strings with their texts masked: {sum(same)} the same text, {len(same) - sum(same)} another")


def test_halves(p: Pairing) -> None:
    """The whole pairing again from each half of the seeds alone."""
    p.seeds_only()
    seeds = sorted(p.to.items())
    random.Random(1).shuffle(seeds)
    got: list[dict[int, int]] = []
    for k in range(2):
        q = Pairing(p.a, p.b)
        q._ratio = p._ratio
        q._aligned = {k: l for k, l in p._aligned.items() if k not in p.renamed}
        for x, y in seeds[k::2]:
            q.take(x, y, "bytes")
        q.run(verbose=False, seeded=True)
        got.append(q.to)
    one, two = got
    both = one.keys() & two.keys()
    other = sorted(x for x in both if one[x] != two[x])
    print(f"pairs: test: from each half of the {len(seeds)} seeds: {len(one)} and {len(two)} functions, {len(both)} in both, "
          f"{len(other)} paired differently: {' '.join(f'{x:08x}' for x in other[:20])}")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--test", action="store_true")
    ap.add_argument("--symbols", action="store_true")
    ap.add_argument("--check", action="store_true")
    args = ap.parse_args()
    if args.symbols:
        sys.exit(symbols())
    if args.check:
        sys.exit(check())
    p = load()
    p.run()
    rows = write(p)
    print("pairs:", ", ".join(f"{n} {k}" for k, n in Counter(r.kind for r in rows).items()))
    if args.test:
        test(p)
        test_texts(p)
        test_halves(p)


if __name__ == "__main__":
    main()
