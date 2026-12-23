#!/usr/bin/env python3
"""Lost Souls' classes beside the first game's (make class-pairs, class-pairs-check).

config/lostsouls/class-pairs.tsv says which class of config/lostsouls/classes.tsv
is which of config/classes.tsv, and what changed between them: the sizes, the
slots added and removed, the slots only one of the two overrides, the base
(docs/LOSTSOULS.md, "The classes"). It's made from both files, both maps
(make map for each game) and the pairs of functions and vtables
(config/lostsouls/pairs.tsv):

1. A pair of classes is spoken for by the pair of their vtables there, by
   the functions that write the vtables (constructors, destructors, deleting
   destructors), by their bases and slots, by the parts of paired classes,
   the vtables their deleting destructors store and the vtables beside theirs; a function paired with another class's speaks
   against. The best pair of both classes is taken.
2. The slots of paired classes are aligned from the root down: a class's own
   slots after those of the nearest base they share, which keep their places. A pair of slots
   counts in every class derived from the two, so an override that's paired
   anywhere fixes the slot for all.

The note column is ours, kept when the file's regenerated.

  tools/class_pairs.py             write the file
  tools/class_pairs.py --check     it agrees with both classes.tsv (CI: no game needed)
  tools/class_pairs.py --against   the vtables and functions pairs.tsv has otherwise
"""
from __future__ import annotations

import argparse
import csv
import os
import sys
from collections import Counter, defaultdict
from collections.abc import Iterable
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game  # noqa: E402

FIRST, LOST = game.GAMES["e2150"], game.GAMES["lostsouls"]
OUT = LOST.config / "class-pairs.tsv"
PAIRS = LOST.config / "pairs.tsv"
OPERATOR_NEW = {"e2150": 0x6F32E0, "lostsouls": 0x70ACA0}       # tools/classes.py --stats finds them
WRITERS = ("ctors", "dtor", "deleting")
# pairs read from the code where the functions' pairs say nothing, or something else
STRINGS = "read: the array of narrow strings (0x5246a0 and 0x525ea0 read one)"
READ: dict[int, tuple[int, str]] = {
    0x72B690: (0x746700, STRINGS),
    0x73D17C: (0x75AC34, STRINGS),
    0x73CD20: (0x75A7B8, "read: 0x6a01a0 and 0x6b75a0 let go of what each entry holds at +0x14; 0075a7a8 has nothing there"),
    0x73CD30: (0x75A7C8, "read: 0x6a0270 and 0x6b7650, the same at +0x2c"),
    0x73CD40: (0x75A7D8, "read: 0x6a03b0 and 0x6b7800, each entry two strings"),
    0x73C830: (0x75A270, "read: the first of the looks' global arrays in both (0x65b970, 0x66d710); deletes its objects"),
    0x73C840: (0x75A280, "read: the second of them (0x65ba20, 0x66d7b0)"),
    0x73C850: (0x75A290, "read: the third (0x65bad0, 0x66d8d0); calls its objects' slot 4"),
}
COLUMNS = ["e2150", "lostsouls", "size", "size_ls", "slots", "slots_ls", "added", "removed", "moved", "overrides",
           "base", "evidence", "note"]
HEADER = """# The first game's classes and Lost Souls' (tools/class_pairs.py; docs/LOSTSOULS.md, "The classes").
# Generated from both classes.tsv, both maps and pairs.tsv: every column but note, which is ours and
# kept. One line per class, by Lost Souls' vtable; "-" where the other game has none.
# e2150, lostsouls: the class's vtable in each; size, size_ls: the object's, where the game
# makes one with `new` (classes.tsv's size can be a derived class's: here the last vtable stored counts);
# slots, slots_ls: the vtable's length; added: Lost Souls' slots that the first game's class lacks
# (its numbers), removed: the first game's that are gone (its numbers), moved: the first game's
# number>Lost Souls'; ^: and the shared base's;
# overrides: slots of that base that only Lost Souls' class overrides (+, its numbers), and those that
# only the first game's does (-, its numbers); base: same; none: neither game shows one;
# ls, e2150: that game's classes.tsv has it, and the other's slots agree; else what it was and is;
# evidence: what speaks for the pair: vtable (pairs.tsv's), read (tools/class_pairs.py, READ), the writers that are paired, base, own
# (paired slots of its own, of how many), the paired class both are the same part of,
# or under (its deleting destructor stores their vtable), beside (1 or 2 of the
# vtables next to it are paired with those next to the other), !: what speaks against it.
"""

Row = dict[str, str]
Slots = list[tuple[int, int]]


class Class(NamedTuple):
    row: Row
    base: int | None
    slots: list[int]        # the functions in its vtable


def read(path: Path) -> list[Row]:
    with open(path, newline="") as fh:
        return list(csv.DictReader((x for x in fh if not x.startswith("#")), delimiter="\t"))


def addresses(cell: str) -> list[int]:
    return [] if cell == "-" else [int(x, 16) for x in cell.rstrip("?").split(",")]


def load(g: game.Game) -> dict[int, Class]:
    tables = g.build / "map" / "vtables.tsv"
    if not tables.exists():
        raise SystemExit(f"class_pairs: {tables} is missing: make map (MOON_GAME={g.project})")
    slots = {int(r["address"], 16): addresses(r["targets"]) for r in read(tables)}
    out: dict[int, Class] = {}
    for r in read(g.config / "classes.tsv"):
        vt = int(r["vtable"], 16)
        base = addresses(r["base"])
        out[vt] = Class(r, base[0] if base else None, slots[vt])
    return out


def made(g: game.Game, classes: dict[int, Class]) -> dict[int, int]:
    """Each class's size where the game makes one: `push N; call new`, then what's stored or called on
    the pointer up to the null check's other branch. The last vtable stored is the class; classes.tsv
    takes the first constructor called, which may be a base's with the rest of the class's inlined."""
    import capstone
    import pefile
    pe = pefile.PE(str(g.orig / g.exe), fast_load=True)
    image, start = bytes(pe.get_memory_mapped_image()), g.image[0]
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.skipdata = True
    new = f"{OPERATOR_NEW[g.project]:#x}"
    builds = {f: vt for vt, c in classes.items() for f in addresses(c.row["ctors"])}
    votes: defaultdict[int, Counter[int]] = defaultdict(Counter)
    for r in read(g.build / "map" / "functions.tsv"):
        if r["region"] != "game":
            continue
        a = int(r["address"], 16)
        last = ("", "")
        size = 0
        kept: set[str] = set()      # where the pointer is: registers and locals; none: no object
        cls = 0
        for _, _, m, ops in md.disasm_lite(image[a - start:a - start + int(r["size"])], a):
            dst, _, src = ops.partition(", ")
            if m == "call" and ops == new:
                if size and cls:
                    votes[cls][size] += 1
                size = int(last[1], 0) if last[0] == "push" and last[1][:1].isdigit() else 0
                kept, cls = {"eax"}, 0
            elif not kept:
                pass
            elif m == "call":
                if "ecx" in kept and not cls and ops.startswith("0x"):
                    cls = builds.get(int(ops, 16), 0)
                kept -= {"eax", "ecx", "edx"}
            elif m in ("jmp", "ret"):
                if m == "jmp" and "ecx" in kept and not cls and ops.startswith("0x"):
                    cls = builds.get(int(ops, 16), 0)       # a constructor called last
                if size and cls:
                    votes[cls][size] += 1
                size, kept, cls = 0, set(), 0
            elif m == "mov" and any(dst == f"dword ptr [{k}]" for k in kept) and src.startswith("0x") \
                    and int(src, 16) in classes:
                cls = int(src, 16)
            elif m == "mov" and src in kept:
                kept.add(dst)
            elif m not in ("push", "test", "cmp"):
                kept.discard(dst)
            last = (m, ops)
        if size and cls:
            votes[cls][size] += 1
    return {vt: c.most_common(1)[0][0] for vt, c in votes.items()}


def ranges(xs: Iterable[int]) -> str:
    runs: list[list[int]] = []
    for x in sorted(xs):
        if runs and x == runs[-1][1] + 1:
            runs[-1][1] = x
        else:
            runs.append([x, x])
    return ",".join(str(a) if a == b else f"{a}-{b}" for a, b in runs)


class Pairing:
    def __init__(self, pairs: Path) -> None:
        self.a, self.b = load(FIRST), load(LOST)
        self.to: dict[int, int] = {}            # functions
        self.vtables: dict[int, int] = {}       # pairs.tsv's
        self.sure: set[int] = set()             # those of both that more than their order or slots say
        for line in pairs.read_text().splitlines():
            if not line.startswith("#"):
                first, lost, kind, how = line.split("\t")[:4]
                if how not in ("order", "slots"):
                    self.sure.add(int(first, 16))
                (self.to if kind == "func" else self.vtables)[int(first, 16)] = int(lost, 16)
        self.back = {y: x for x, y in self.to.items()}
        self.made_a, self.made_b = made(FIRST, self.a), made(LOST, self.b)
        self.size_a, self.size_b = self.sizes(FIRST), self.sizes(LOST)
        self.pair: dict[int, int] = {}
        self.aligned: dict[int, Slots] = {}     # by the first game's class: slot, Lost Souls' slot
        self.moved: dict[int, Slots] = {}       # those of them out of order

    def sizes(self, g: game.Game) -> dict[int, int]:
        return {int(r["address"], 16): int(r["size"]) for r in read(g.build / "map" / "functions.tsv")}

    # --- which class is which

    def writers(self, x: int, y: int) -> tuple[list[str], list[str]]:
        """The writers of the two vtables that are paired, and those paired with another class's."""
        p, q = self.a[x].row, self.b[y].row
        good: list[str] = []
        bad: list[str] = []
        ours = {f: k for k in WRITERS for f in addresses(p[k])}
        theirs = {f: k for k in WRITERS for f in addresses(q[k])}
        for f, k in ours.items():
            if f in self.to:
                (good if self.to[f] in theirs else bad).append(f"{k} {f:08x}")
        bad += [f"{k} {f:08x}" for f, k in theirs.items() if f in self.back and self.back[f] not in ours]
        return good, bad

    def own(self, x: int, y: int) -> tuple[int, int, int]:
        """Of the functions in the vtables and not in the bases': paired, paired elsewhere, and all."""
        def news(c: Class, all_: dict[int, Class]) -> set[int]:
            return set(c.slots) - (set(all_[c.base].slots) if c.base in all_ else set())
        p, q = news(self.a[x], self.a), news(self.b[y], self.b)
        good = sum(self.to.get(f) in q for f in p)
        bad = sum(f in self.to and self.to[f] not in self.b[y].slots for f in p)
        return good, bad, len(p)

    def stored_by_deleting(self, classes: dict[int, Class], x: int) -> list[int]:
        dels = set(addresses(classes[x].row["deleting"]))
        return [z for z, c in classes.items() if z != x and dels & {f for k in ("dtor", "deleting") for f in addresses(c.row[k])}
                and not dels & set(addresses(classes[x].row["dtor"]))]

    def around(self) -> None:
        """What the pairs so far say of the others: the parts of paired classes, one by one where
        there are as many, and the vtables beside paired ones."""
        self.part_of: dict[tuple[int, int], int] = {}
        for x, y in self.pair.items():
            p, q = (c[z].row["parts"].split(",") for c, z in ((self.a, x), (self.b, y)))
            if len(p) == len(q) and p != ["-"] and q != ["-"]:
                for c, d in zip(p, q):
                    self.part_of.setdefault((int(c.split("@")[0], 16), int(d.split("@")[0], 16)), x)
        # the class whose vtable a paired class's deleting destructor stores: the base inlined in it
        self.under: dict[tuple[int, int], int] = {}
        for x, y in self.pair.items():
            zs, ws = self.stored_by_deleting(self.a, x), self.stored_by_deleting(self.b, y)
            if len(zs) == len(ws) == 1:
                self.under.setdefault((zs[0], ws[0]), x)
        self.beside: dict[tuple[int, int], int] = {}
        oa, ob = sorted(self.a), sorted(self.b)
        ib = {y: j for j, y in enumerate(ob)}
        for i, x in enumerate(oa):
            for d in (-1, 1):
                if 0 <= i + d < len(oa) and oa[i + d] in self.pair:
                    j = ib[self.pair[oa[i + d]]] - d
                    if 0 <= j < len(ob):
                        self.beside[x, ob[j]] = self.beside.get((x, ob[j]), 0) + 1

    def score(self, x: int, y: int) -> float:
        good, bad = ([int(w.split()[1], 16) for w in ws] for ws in self.writers(x, y))
        s = sum(2.0 if f in self.sure else 1.0 for f in good)
        s -= sum(1.0 if (f if f in self.to else self.back[f]) in self.sure else 0.5 for f in bad)
        if self.vtables.get(x) == y:
            s += 3.0 if x in self.sure else 1.5
        elif x in self.vtables or y in self.vtables.values():
            s -= 0.5
        g, b, _ = self.own(x, y)
        s += min(3.0, 0.5 * g) - min(3.0, 0.5 * b)
        s += 1.5 * ((x, y) in self.part_of) + 1.5 * ((x, y) in self.under) + 0.5 * self.beside.get((x, y), 0)
        p, q = self.a[x].base, self.b[y].base
        if p is not None and q is not None:
            s += 0.5 if self.pair.get(p, self.vtables.get(p)) == q else -0.5
        return s

    def match(self) -> None:
        near: defaultdict[int, set[int]] = defaultdict(set)     # candidates: a paired writer, slot or vtable
        users: defaultdict[int, set[int]] = defaultdict(set)
        for y, c in self.b.items():
            for f in {*c.slots, *(f for k in WRITERS for f in addresses(c.row[k]))}:
                users[f].add(y)
        for x, c in self.a.items():
            if self.vtables.get(x) in self.b:
                near[x].add(self.vtables[x])
            for f in {*c.slots, *(f for k in WRITERS for f in addresses(c.row[k]))}:
                if f in self.to and len(users[self.to[f]]) <= 8:
                    near[x] |= users[self.to[f]]
        for _ in range(6):
            self.around()
            for x, y in [*self.part_of, *self.under, *self.beside]:
                if x in self.a and y in self.b and len(self.a[x].slots) == len(self.b[y].slots):
                    near[x].add(y)
            found = sorted(((self.score(x, y), x, y) for x, ys in near.items() for y in ys), reverse=True)
            self.pair = {x: y for x, (y, _) in READ.items()}
            taken = set(self.pair.values())
            for s, x, y in found:
                if s >= 1.5 and x not in self.pair and y not in taken:
                    self.pair[x] = y
                    taken.add(y)

    # --- the slots

    def align(self) -> None:
        under: defaultdict[int, list[int]] = defaultdict(list)      # a class and what derives from it, paired
        for x in self.pair:
            for z in [x, *self.bases(x, self.a)]:
                under[z].append(x)

        def slot_score(x: int, y: int, i: int, j: int) -> float:
            """How much the pair speaks for slot i being slot j."""
            f, g = self.a[x].slots[i], self.b[y].slots[j]
            if self.to.get(f) == g:
                return 4.0
            if f in self.to and g in self.back:
                return -3.0
            if f in self.to or g in self.back:
                return -1.0
            n, m = self.size_a.get(f, 0), self.size_b.get(g, 0)
            return 1.0 if min(n, m) * 1.3 >= max(n, m) else 0.0

        def one(x: int) -> Slots:
            if x in self.aligned:
                return self.aligned[x]
            y = self.pair[x]
            p, q = self.a[x], self.b[y]
            known: Slots = []
            self.moved[x] = []
            i0 = j0 = 0
            v = self.shared(x) or self.kin(x)
            if v is not None:
                known = one(v)
                self.moved[x] = list(self.moved[v])
                i0, j0 = len(self.a[v].slots), len(self.b[self.pair[v]].slots)
            n, m = len(p.slots) - i0, len(q.slots) - j0
            # the derived classes whose pairs have the same slots there
            voters = [(z, self.pair[z]) for z in under[x] if self.derives(self.pair[z], y)
                      and len(self.a[z].slots) >= len(p.slots) and len(self.b[self.pair[z]].slots) >= len(q.slots)]
            s = [[0.5 + sum(slot_score(v, w, i0 + i, j0 + j) for v, w in voters) for j in range(m)] for i in range(n)]
            best = [[0.0] * (m + 1) for _ in range(n + 1)]
            for i in range(n - 1, -1, -1):
                for j in range(m - 1, -1, -1):
                    best[i][j] = max(best[i + 1][j + 1] + s[i][j], best[i + 1][j], best[i][j + 1])
            found: Slots = []
            i = j = 0
            while i < n and j < m:
                if best[i][j] == best[i + 1][j + 1] + s[i][j]:
                    found.append((i0 + i, j0 + j))
                    i, j = i + 1, j + 1
                elif best[i][j] == best[i + 1][j]:
                    i += 1
                else:
                    j += 1
            out = list(known)
            i, j = i0, j0
            straight = sum(s[k][k] for k in range(min(n, m)))
            if n == m and straight > best[0][0] - 8.0:      # as many of its own in both: in the same places,
                found = [(i0 + k, j0 + k) for k in range(n)]    # unless more than two pairs say otherwise
            for a, b in [*found, (len(p.slots), len(q.slots))]:
                if a - i == b - j:      # as many between two pairs in both: the same slots, their functions other ones
                    out += zip(range(i, a), range(j, b))
                if a < len(p.slots):
                    out.append((a, b))
                i, j = a + 1, b + 1
            gone = set(range(i0, len(p.slots))) - {i for i, _ in out}
            new = set(range(len(q.slots))) - {j for _, j in out}
            for i in sorted(gone):      # elsewhere, a base's slots too: its functions are paired with those of one of the added
                for j in sorted(new):
                    said = {(f, g) for v, w in voters if (f := self.a[v].slots[i]) in self.to
                            and self.b[w].slots.count(g := self.b[w].slots[j]) <= 2}
                    for_ = sum(self.to[f] == g for f, g in said)
                    if for_ > len(said) - for_:
                        out.append((i, j))
                        self.moved[x].append((i, j))
                        new.discard(j)
                        break
            self.aligned[x] = out
            return out

        for x in self.pair:
            one(x)

    def bases(self, x: int, classes: dict[int, Class]) -> list[int]:
        """The class's bases, nearest first."""
        out: list[int] = []
        z = classes[x].base
        while z is not None and z in classes and z not in out and z != x:
            out.append(z)
            z = classes[z].base
        return out

    def shared(self, x: int) -> int | None:
        """The nearest base (the first game's) whose pair is a base of the class's pair."""
        theirs = self.bases(self.pair[x], self.b)
        return next((z for z in self.bases(x, self.a) if self.pair.get(z) in theirs), None)

    def kin(self, x: int) -> int | None:
        """For a class whose base nothing shows: the root with the most of the same functions in the
        same slots, in both games, its slots standing in for the base's."""
        def same(c: Class, d: Class, size: dict[int, int]) -> int:
            return sum(f == g and size.get(f, 0) > 16 for f, g in zip(c.slots, d.slots))    # `return 0` tells nothing

        p, q = self.a[x], self.b[self.pair[x]]
        found = [(same(p, self.a[z], self.size_a) + same(q, self.b[w], self.size_b), z) for z, w in self.pair.items()
                 if z != x and self.a[z].base is None and self.a[z].row["ctors"] != "-"
                 and 8 < len(self.a[z].slots) <= len(p.slots) and len(self.b[w].slots) <= len(q.slots)
                 and same(p, self.a[z], self.size_a) >= 3 and same(q, self.b[w], self.size_b) >= 3]
        return max(found)[1] if found and self.bases(x, self.a) == [] else None

    def derives(self, y: int, base: int) -> bool:
        return y == base or base in self.bases(y, self.b)

    def base(self, x: int, y: int) -> str:
        """Whether the pair's bases are paired; where they aren't, whether one game's code only shows
        a base further off, or none: then the nearer one, in the other game too, has more of the
        class's functions in the same slots."""
        def like(c: Class, d: Class | None) -> int:
            return sum(f == g for f, g in zip(c.slots, d.slots)) if d is not None else 0

        p, q = self.a[x], self.b[y]
        if p.base is None and q.base is None:
            return "none"
        if p.base is not None and self.pair.get(p.base) == q.base:
            return "same"
        back = {w: z for z, w in self.pair.items()}
        z = back.get(q.base) if q.base is not None else None
        w = self.pair.get(p.base) if p.base is not None else None
        if z is not None and like(p, self.a[z]) > like(p, self.a.get(p.base) if p.base is not None else None):
            return "ls"
        if w is not None and like(q, self.b[w]) > like(q, self.b.get(q.base) if q.base is not None else None):
            return "e2150"
        if z is not None and "?" in p.row["base"]:
            return "ls"
        if w is not None and "?" in q.row["base"]:
            return "e2150"
        return f"{p.row['base']}>{q.row['base']}"

    # --- the rows

    def rows(self, notes: dict[tuple[str, str], str]) -> list[Row]:
        out: list[Row] = []

        def size(sizes: dict[int, int], vt: int | None) -> str:
            return f"{sizes[vt]:#x}" if vt in sizes else "-"

        def add(x: int | None, y: int | None, **more: str) -> None:
            p = self.a[x].row if x is not None else None
            q = self.b[y].row if y is not None else None
            r = dict.fromkeys(COLUMNS, "-")
            if p is not None:
                r |= {"e2150": p["vtable"], "size": size(self.made_a, x), "slots": p["slots"]}
            if q is not None:
                r |= {"lostsouls": q["vtable"], "size_ls": size(self.made_b, y), "slots_ls": q["slots"]}
            r |= more
            r["note"] = notes.get((r["e2150"], r["lostsouls"]), "-")
            out.append(r)

        taken = {y: x for x, y in self.pair.items()}
        for y in sorted(self.b):
            if y not in taken:
                add(None, y)
                continue
            x = taken[y]
            p, q = self.a[x], self.b[y]
            al = self.aligned[x]
            gone = set(range(len(p.slots))) - {i for i, _ in al}
            new = set(range(len(q.slots))) - {j for _, j in al}
            same_base = p.base is not None and self.pair.get(p.base) == q.base or p.base is None and q.base is None
            v = self.shared(x) or self.kin(x)
            kept = self.aligned[v] if v is not None else []
            bp, bq = (self.a[v], self.b[self.pair[v]]) if v is not None else (None, None)
            was_new = set(range(len(bq.slots))) - {j for _, j in kept} if bq is not None else set()
            was_gone = set(range(len(bp.slots))) - {i for i, _ in kept} if bp is not None else set()
            was_moved = self.moved[v] if v is not None else []

            def after(inherited: bool, own: str) -> str:
                return ",".join(filter(None, ("^" if inherited else "", own))) or "-"

            added = after(bool(was_new & new), ranges(new - was_new))
            removed = after(bool(was_gone & gone), ranges(gone - was_gone))
            moved = after(bool(was_moved), ",".join(f"{i}>{j}" for i, j in self.moved[x] if (i, j) not in was_moved))
            over: list[str] = []
            if bp is not None and bq is not None:
                ours = {i for i, _ in al if i < len(bp.slots) and p.slots[i] != bp.slots[i]}
                theirs = {j for _, j in al if j < len(bq.slots) and q.slots[j] != bq.slots[j]}
                here = ranges(j for i, j in al if j in theirs and i not in ours)
                there = ranges(i for i, j in al if i in ours and j not in theirs)
                over = [f"{sign}{x}" for sign, xs in (("+", here), ("-", there)) if xs for x in xs.split(",")]
            good, bad = self.writers(x, y)
            g, b, n = self.own(x, y)
            ev = [READ[x][1]] if x in READ else []
            ev += ["vtable"] if self.vtables.get(x) == y else []
            ev += good
            ev += ["base"] if same_base and p.base is not None else []
            ev += [f"own {g}/{n}"] if n and g else []
            ev += [f"part of {self.part_of[x, y]:08x}"] if (x, y) in self.part_of else []
            ev += [f"under {self.under[x, y]:08x}"] if (x, y) in self.under else []
            ev += [f"beside {self.beside[x, y]}"] if (x, y) in self.beside else []
            ev += [f"!{w}" for w in bad]
            ev += [f"!vtable {self.vtables[x]:08x}"] if self.vtables.get(x, y) != y else []
            add(x, y, added=added, removed=removed, moved=moved, overrides=",".join(over) or "-",
                base=self.base(x, y), evidence="; ".join(ev) or "-")
        for x in sorted(set(self.a) - set(self.pair)):
            add(x, None)
        return out


def check() -> int:
    """The file against both classes.tsv: every class once, as long as there."""
    bad: list[str] = []
    a = {r["vtable"]: r for r in read(FIRST.config / "classes.tsv")}
    b = {r["vtable"]: r for r in read(LOST.config / "classes.tsv")}
    rows = read(OUT)
    for key, classes, end in (("e2150", a, ""), ("lostsouls", b, "_ls")):
        listed = [r[key] for r in rows if r[key] != "-"]
        for v in sorted({v for v in listed if listed.count(v) > 1}):
            bad.append(f"{key} {v} is there twice")
        for v in sorted(set(listed) ^ set(classes)):
            bad.append(f"{key} {v} is in only one of the files")
        for r in rows:
            c = classes.get(r[key])
            if c is not None and c["slots"] != r["slots" + end]:
                bad.append(f"{key} {r[key]}: its slots aren't classes.tsv's")
    for r in rows:
        if any(r[c] is None or r[c] == "" for c in COLUMNS):
            bad.append(f"{r['e2150']} {r['lostsouls']}: an empty column")
    for line in bad:
        print("class_pairs:", line, file=sys.stderr)
    if not bad:
        print(f"class-pairs: ok ({sum(r['e2150'] != '-' and r['lostsouls'] != '-' for r in rows)} pairs)")
    return 1 if bad else 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--against", action="store_true")
    ap.add_argument("--pairs", type=Path, default=PAIRS, help="another pairs.tsv")
    ap.add_argument("-o", type=Path, default=OUT, help="write there instead")
    args = ap.parse_args()
    if args.check:
        return check()
    if not args.pairs.exists():
        raise SystemExit(f"class_pairs: {args.pairs} is missing: make pairs")
    p = Pairing(args.pairs)
    p.match()
    p.align()
    if args.against:
        for x, y in sorted(p.pair.items()):
            if p.vtables.get(x) != y:
                was = f"{p.vtables[x]:08x}" if x in p.vtables else "-"
                print(f"vtable\t{x:08x}\t{y:08x}\t{was}\t{'; '.join(p.writers(x, y)[0]) or 'own slots'}")
            for w in p.writers(x, y)[1]:
                print(f"writer\t{x:08x}\t{y:08x}\t{w}")
        return 0
    notes = {(r["e2150"], r["lostsouls"]): r["note"] for r in read(OUT)} if OUT.exists() else {}
    rows = p.rows(notes)
    lost = {k: v for k, v in notes.items() if v != "-" and k not in {(r["e2150"], r["lostsouls"]) for r in rows}}
    for k, v in lost.items():
        print(f"class_pairs: the note of {' '.join(k)} has no line now: {v}", file=sys.stderr)
    args.o.write_text(HEADER + "\t".join(COLUMNS) + "\n" + "".join("\t".join(r[c] for c in COLUMNS) + "\n" for r in rows))
    both = [r for r in rows if r["e2150"] != "-" and r["lostsouls"] != "-"]
    print(f"class-pairs: {len(both)} pairs, {sum(r['e2150'] == '-' for r in rows)} new, "
          f"{sum(r['lostsouls'] == '-' for r in rows)} gone; {sum('!' in r['evidence'] for r in both)} with something "
          f"against them; bases: {', '.join(f'{k} {n}' for k, n in Counter(r['base'] for r in both).most_common())}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
