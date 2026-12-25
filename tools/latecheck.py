#!/usr/bin/env python3
"""Fields that ours reads after a call where the original reads them before it, or the other way round.

  latecheck.py [NAME...]        the candidates by function; with names, the code beside each too
  latecheck.py --status match   of another status than equiv's (config/lostsouls/hooks.tsv)
  latecheck.py --again          fields that both read before a call, and only one looks up again after it

A value read on the other side of a call is another value when the call
changes it, and an emulator's run only shows that with an input on which it
does. This finds such places without running anything: beside each call that
both versions make, the fields that one loads before it and the other only
after it, if the callee may store at such an offset. It looks along straight
code, back and on to the next call or to where ways part or meet, leaving out
what both load on both sides further on; and along all ways to the calls
before and after. Of several calls to one callee it sets those side by side
that have the most alike about them, as a compiler joins the ends of ways that
are alike. It looks at an offset, not at whose field it is, so some of what
it lists is nothing (a local's release in another place, a value both keep,
another base for the same address), and each is to be read. What it doesn't
list is not proven. tools/latecheck_test.py tries it (make late-test).

--again looks along every way to the next calls, and back along all to the
start: a state that the call may have moved on, which one side asks about
again while the other goes by what it had (a switch on it, say). Only where
the callee itself, or a method at the slot, stores at the offset, and not at
the first few (SMALL), which every list and reference has.

Virtual calls are looked up in the map objects' and the windows' classes.
Lost Souls only, for its class table.
"""

from __future__ import annotations

import argparse
import functools
import itertools
import struct
import sys
from collections import Counter, defaultdict
from collections.abc import Iterator
from pathlib import Path

from capstone import x86

sys.path.insert(0, str(Path(__file__).resolve().parent))
import emu  # noqa: E402
import equivcheck  # noqa: E402
import fcompare  # noqa: E402
import names  # noqa: E402
import x86flow  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
CONFIG = ROOT / "config" / "lostsouls"
FAMILIES = ("007463d4", "0075a2f8")     # the vtables of what's on the map (the root of units, buildings and shots) and of windows
FRAME = (x86.X86_REG_ESP, x86.X86_REG_EBP)
M32 = 0xFFFFFFFF
FIELD = -1                              # an object's, of no kind in particular
SMALL = 0x18                            # below it: a list's count and elements, a reference count, a name
FAR = 60                                # instructions looked at on each side of a call

Key = tuple[str, int]                   # d: the callee; v: a virtual call's slot; r: by a register; o: our own code


class Call:
    """A call, and the displacements of what's loaded before and after it."""

    def __init__(self, ins: x86flow.Ins, before: set[int], after: set[int],
                 ever: set[int], last: set[int], next_: set[int], consts: set[int]) -> None:
        self.ins, self.before, self.after = ins, before, after      # along straight code
        self.ever = ever                                            # along any way to it
        self.last, self.next = last, next_                          # and along any from the calls before, and to those after it
        self.consts = consts                                        # small numbers pushed for it, along straight code

    def key(self, ours: bool) -> Key:
        t = self.ins.target()
        if t is not None:
            return ("o", 0) if ours and emu.OURS[0] <= t < emu.STUBS[0] else ("d", t)
        op = self.ins.ops[0] if self.ins.ops else None
        return ("v", op.mem.disp & M32) if op is not None and op.type == x86.X86_OP_MEM else ("r", 0)


def loads(i: x86flow.Ins) -> Iterator[int]:
    if i.name in ("lea", "call"):
        return
    for k, op in enumerate(i.ops):
        if op.type == x86.X86_OP_MEM and op.mem.base not in FRAME and not (op.mem.index and op.mem.disp == 0) \
                and (k or i.name in ("push", "cmp", "test", "fld", "fild")):
            yield op.mem.disp & M32


def calls(f: x86flow.Flow) -> list[Call]:
    ins = sorted(f.ins.values(), key=lambda i: i.addr)
    after = {i.addr: f.succ[i.addr] if i.addr in f.succ
             else [i.end] if i.end in f.ins and i.name not in ("ret", "jmp") else [] for i in ins}
    before: dict[int, list[int]] = defaultdict(list)
    for a, to in after.items():
        for t in to:
            before[t].append(a)

    def along(p: int, back: bool) -> set[int]:
        out: set[int] = set()
        for _ in range(FAR):
            to = before[p] if back else after.get(p, [])
            if len(to) != 1 or not back and len(before[to[0]]) > 1:
                break
            p = to[0]
            if f.ins[p].name == "call":
                break
            out.update(loads(f.ins[p]))
        return out

    def anywhere(p: int, to: dict[int, list[int]], past_calls: bool) -> set[int]:
        out: set[int] = set()
        seen: set[int] = set()
        left = list(to.get(p, []))
        while left:
            a = left.pop()
            if a in seen or a not in f.ins:
                continue
            seen.add(a)
            if past_calls or f.ins[a].name != "call":
                out.update(loads(f.ins[a]))
                left += to.get(a, [])
        return out

    def pushed(p: int) -> set[int]:
        out: set[int] = set()
        for _ in range(FAR):
            if len(before[p]) != 1 or f.ins[before[p][0]].name == "call":
                break
            p = before[p][0]
            if f.ins[p].name == "push" and f.ins[p].ops[0].type == x86.X86_OP_IMM and 0 <= f.ins[p].ops[0].imm < 1 << 16:
                out.add(f.ins[p].ops[0].imm)
        return out

    return [Call(i, along(i.addr, True), along(i.addr, False), anywhere(i.addr, before, True),
                 anywhere(i.addr, before, False), anywhere(i.addr, after, False), pushed(i.addr)) for i in ins if i.name == "call"]


class Callees:
    """What a call may store at."""

    def __init__(self) -> None:
        self.orig = equivcheck.original()
        rows = {r[0]: r for r in (line.split("\t") for line in (CONFIG / "classes.tsv").read_text().splitlines())
                if len(r) > 3 and len(r[0]) == 8}
        self.slots: dict[str, list[tuple[int, int]]] = defaultdict(list)    # by root: vtables, how many slots
        for v in rows:
            root = v
            for _ in range(30):
                base = rows[root][2].strip("?")
                if base not in rows or base == root:
                    break
                root = base
            self.slots[root].append((int(v, 16), int(rows[v][3] or 0)))

    @functools.cache
    def may(self, target: int, disp: int) -> bool:
        kind = (emu.GLOBAL if disp >= emu.IMAGE[0] else FIELD, disp)
        return not self.orig.quiet(target) and bool(self.orig.may_change(kind, target))

    @functools.cache
    def stores(self, key: Key, disp: int) -> str:
        """Which callee stores at that displacement itself."""
        kind, t = key
        them = [t] if kind == "d" else sorted(self.methods(t)) if kind == "v" else []
        cell = (emu.GLOBAL if disp >= emu.IMAGE[0] else FIELD, disp)
        some = [m for m in them if self.may(m, disp) and "stores" in self.orig.may_change(cell, m)]
        return "" if not some else f"{t:08x}" if kind == "d" else f"slot +{t:x}, {some[0]:08x} and {len(some) - 1} more"

    @functools.cache
    def methods(self, slot: int) -> frozenset[int]:
        return frozenset(struct.unpack("<I", self.orig.read(v + slot, 4))[0]
                         for r in FAMILIES for v, n in self.slots[r] if n * 4 > slot)

    def why(self, key: Key, disp: int) -> str:
        """Which callee may store at that displacement; nothing if none may."""
        kind, t = key
        if kind == "d":
            return f"{t:08x}" if self.may(t, disp) else ""
        if kind == "v":
            n = sum(self.may(m, disp) for m in self.methods(t))
            return f"slot +{t:x}, {n} of {len(self.methods(t))} methods" if n else ""
        return "a register" if kind == "r" else ""


def late(x: Call, y: Call) -> set[int]:
    """What x's side loads before its call and y's only after it. Along straight code, but for what both load on both
    sides of it, further on or where ways meet; and along all the ways there are to the calls before and after."""
    return (x.before - x.after) & (y.after - y.before) - (x.last & x.next & y.last & y.next) \
        | (x.last - x.next) & (y.next - y.last)


def alike(x: Call, y: Call) -> float:
    """How much two calls have around them in common: 0 to 1."""
    both = [(x.last, y.last), (x.next, y.next), (x.consts, y.consts)]
    return sum(len(p & q) / len(p | q) if p | q else 1 for p, q in both) / len(both)


def pairs(one: list[Call], two: list[Call]) -> list[tuple[Call, Call]]:
    """The calls of both, side by side: the same callee, in the same order, and of several ways to do it the one where
    what's around them is most alike. Where ways end alike a compiler makes one call of two, so the number of calls to
    a callee doesn't tell which is which."""
    k1, k2 = [c.key(False) for c in one], [c.key(True) for c in two]
    best = [[0.0] * (len(two) + 1) for _ in range(len(one) + 1)]
    for n in range(len(one) - 1, -1, -1):
        for m in range(len(two) - 1, -1, -1):
            skip = max(best[n + 1][m], best[n][m + 1])
            best[n][m] = max(skip, best[n + 1][m + 1] + 0.5 + alike(one[n], two[m])) if k1[n] == k2[m] else skip
    out = []
    n = m = 0
    while n < len(one) and m < len(two):
        if best[n][m] == best[n + 1][m]:
            n += 1
        elif best[n][m] == best[n][m + 1]:
            m += 1
        else:
            out.append((one[n], two[m]))
            n, m = n + 1, m + 1
    return out


def beside(a: x86flow.Flow, b: x86flow.Flow, at: tuple[int, int], symbols: dict[int, str]) -> list[str]:
    """The code around a call of each, side by side."""
    sides = []
    for f, x in zip((a, b), at):
        ins = sorted(f.ins.values(), key=lambda i: i.addr)
        k = next(n for n, i in enumerate(ins) if i.addr == x)
        sides.append([f"{'>' if i.addr == x else ' '}{i.addr - f.entry:x} {i.text.replace('dword ptr ', '')} "
                      f"{fcompare.plain(symbols.get(i.target() or 0, ''))[:30] if i.name == 'call' else ''}"
                      for i in ins[max(0, k - 11):k + 9]])
    return [f"      {x[:62]:62} | {y[:70]}" for x, y in itertools.zip_longest(*sides, fillvalue="")]


def candidates(callees: Callees, address: int, name: str, obj: Path, code: bool, again: bool) -> list[str]:
    orig = callees.orig
    ours = equivcheck.Loaded(orig, obj, name)
    a = orig.flow(address)
    b = x86flow.Flow(ours.read, ours.entry, lambda x: any(lo <= x < hi for lo, hi in ours.text))
    one, two = calls(a), calls(b)
    out: list[str] = []
    for x, y in pairs(one, two):
        found = [(how, d) for how, ds in (("later", late(x, y)), ("earlier", late(y, x))) for d in sorted(ds)]
        told = [f"   +{x.ins.addr - address:x} | +{y.ins.addr - ours.entry:x}: ours reads +{d:x} {how}, over {why}"
                for how, d in found if (why := callees.why(x.key(False), d))]
        if again:
            both = x.ever & y.ever
            told = [f"   +{x.ins.addr - address:x} | +{y.ins.addr - ours.entry:x}: only {who} reads +{d:x} again, over {why}"
                    for who, ds in (("the original", x.next - y.next), ("ours", y.next - x.next)) for d in sorted(ds & both)
                    if SMALL <= d < 1 << 31 and (why := callees.stores(x.key(False), d))]
        out += told
        if told and code:
            out += [*beside(a, b, (x.ins.addr, y.ins.addr), ours.symbols), ""]
    return out


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("name", nargs="*", type=names.old)
    p.add_argument("--status", default="equiv")
    p.add_argument("--again", action="store_true")
    args = p.parse_args()
    objects = equivcheck.objects()
    callees = Callees()
    count: Counter[str] = Counter()
    for line in (CONFIG / "hooks.tsv").read_text().splitlines():
        row = line.split("\t")
        if len(row) < 3 or row[1] not in objects or row[2] != args.status and not args.name:
            continue
        if args.name and row[1] not in args.name and row[0] not in {n.removeprefix("0x").zfill(8) for n in args.name}:
            continue
        count["functions"] += 1
        try:
            found = candidates(callees, int(row[0], 16), row[1], objects[row[1]], bool(args.name), args.again)
        except (equivcheck.CantRun, KeyError) as e:
            print(f"{row[0]} {row[1]}: not compared: {e}", file=sys.stderr)
            count["not compared"] += 1
            continue
        if found:
            count["found"] += 1
            print(row[0], row[1])
            print("\n".join(dict.fromkeys(found)) if not args.name else "\n".join(found))
    print(f"latecheck: {count['found']} of {count['functions']} functions to be read, {count['not compared']} not compared")
    return 0


if __name__ == "__main__":
    sys.exit(main())
