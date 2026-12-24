#!/usr/bin/env python3
"""Two versions of a function of ours shown to do the same: as it was at some
commit, and as it is now (docs/HOOK.md, "Two versions of ours").

  samecheck.py [--base COMMIT] [NAME|ADDRESS ...]
                    these functions, or each one whose compiled code isn't the
                    commit's (HEAD's if none is named)
  samecheck.py --base COMMIT --keep WHO FOUND NAME
                    the same, and its row in config/lostsouls/same.tsv: the
                    proof of the code it had holds for the code it has. FOUND
                    is what reading showed of the blocks the run lists
  samecheck.py --base COMMIT --plant N NAME ...
                    the tool itself tried: N mistakes in each, one at a time
  samecheck.py check
                    same.tsv's rows are well-formed, and whose code has changed

Both versions run in equivcheck's emulator, on the inputs its search finds, the
code of the commit in the original's place. Both come from one compiler and
nearly the same source, so more is asked than against the original: the same
calls with the same arguments in the same order, memory outside the frame the
same at each call and at the end, its bytes stored in the same order in
between, the same result to the last bit. A function that's called in one
version and in line in the other is run, ours, in both.

What no run comes to is looked at in another way: a jump that no run took one
way is found in both versions by what it compares, run after run; if both ask
the same, both are made to go there, and what they do then is compared. What's
left after that is listed, to be read.
"""
from __future__ import annotations

import argparse
import concurrent.futures
import copy
import dataclasses
import difflib
import re
import struct
import subprocess
import sys
import time
from collections import Counter, defaultdict
from collections.abc import Iterable, Iterator
from dataclasses import dataclass, field
from pathlib import Path

from capstone import x86

sys.path.insert(0, str(Path(__file__).resolve().parent))
import blocks  # noqa: E402
import equivcheck  # noqa: E402
import fcompare  # noqa: E402
import game  # noqa: E402
import hook  # noqa: E402
import hooktable  # noqa: E402
import x86dead  # noqa: E402
import x86flow  # noqa: E402
from emu import CELL, CODES, FLOAT, GLOBAL, HEAP, IMAGE, ITSELF, M32, OURS, UNKNOWN, World, Callee, Key, Kind, Input, Layout, Limit, Side, Trace, Wild, in_frame, mix  # noqa: E402
from equivcheck import CantRun, Case, Difference, Loaded, Original, Search  # noqa: E402

ROOT = fcompare.ROOT
OUT = game.THIS.build / "samecheck"
SECOND = OURS[0] + 0x101000         # where the version as it is now is put
Way = tuple[int, int]
Values = tuple[int, ...]


# --- the two versions ---------------------------------------------------------------

def joined(main: x86flow.Flow, helpers: list[x86flow.Flow]) -> x86flow.Flow:
    """A function's flow with those of its file's own functions that it calls:
    their blocks count, and are looked for, like its own."""
    f = copy.copy(main)
    for part in ("ins", "succ", "tables", "block_of_end", "takes", "pushed"):
        setattr(f, part, {k: v for g in (main, *helpers) for k, v in getattr(g, part).items()})
    f.leaders = sorted(a for g in (main, *helpers) for a in g.leaders)
    return f


def variable(name: str) -> bool:
    """Whether a symbol of the object's own is a variable, not a constant the compiler made."""
    return not name.startswith(("$SG", "$T", "??_C", "__real", "??_7", "$L"))


@dataclass
class Twins(Case):
    """A function of ours as it was (side one) and as it is (side two)."""
    was: Path = Path()
    old_name: str = ""
    patch: tuple[int, bytes] | None = None      # a mistake planted in ours: where from its start, what

    def __post_init__(self) -> None:
        self.orig.flow(self.addr)
        hints = equivcheck.load_hints().get(self.addr, equivcheck.Hints())
        self.run_real = self.run_real | hints.run
        self.results = {**hints.returns, **self.results}
        self.defined = [{a for f in equivcheck.coff(p).functions()
                         if (a := hook.resolve(f.name, self.orig.imports, self.orig.named)) is not None and a != self.addr}
                        for p in (self.was, self.obj)]
        self.reordered: list[tuple[str, Input]] = []        # stores in another order: where, on which input
        self.free = 0           # numbers that more() made any number
        self.kept: dict[tuple[Kind, int], int] = {}         # what one version keeps over a call, by the callee
        self.repeated: list[tuple[str, Input]] = []         # and what only one stores, to no effect
        own = frozenset(self.run_real & (self.defined[0] | self.defined[1]))
        self.old = Loaded(self.orig, self.was, self.old_name or self.name, own)
        self.ours = Loaded(self.orig, self.obj, self.name, own, SECOND)
        if self.patch:
            at, new = self.ours.entry + self.patch[0], self.patch[1]
            self.ours.code = [(a, b[:at - a] + new + b[at - a + len(new):]) if a <= at < a + len(b) else (a, b)
                              for a, b in self.ours.code]
        self.run_real = self.run_real - own
        self.run_ours = set(own)
        self.pair_statics()
        self.build()

    def again(self, run: set[int], results: dict[int | str, str],
              takes: tuple[dict[int, int], dict[int, int]]) -> Twins:
        return Twins(self.orig, self.addr, self.name, self.obj, run | self.run_ours, results, takes,
                     was=self.was, old_name=self.old_name, patch=self.patch)

    def sites_of(self, target: int) -> tuple[int, int]:
        """How many calls to target each version has."""
        a, b = (sum(i.name in ("call", "jmp") and i.target() == target for i in s.flow.ins.values()) for s in (self.one, self.two))
        return a, b

    def may_run(self, target: int) -> bool:
        """Only what's in our own file, and there in line in one version."""
        a, b = self.sites_of(target)
        return a != b and target in self.defined[0] | self.defined[1]

    def pair_statics(self) -> None:
        """The two versions' own variables by their names; those the compiler
        numbers (a static's guard) by their order. Both are put at one made-up
        address behind the executable's data."""
        def variables(v: Loaded) -> dict[str, tuple[int, int]]:
            code = {v.sections[n] for n in v.sections} & {a for a, _ in v.text}
            out: dict[str, tuple[int, int]] = {}
            count: Counter[str] = Counter()
            for key in sorted({key for _, key, _ in v.own}):
                name = v.names.get(key, "")
                if v.sections[key[0]] in code or not variable(name):
                    continue
                if not name or name.startswith("."):
                    raise CantRun("a variable of its file's that has no name in the object")
                plain = hooktable.NUMBERED.sub(lambda m: m[0][:2], name)
                if plain != name:
                    count[plain] += 1
                    plain += f"#{count[plain]}"
                out[plain] = key
            return out

        old, now = variables(self.old), variables(self.ours)
        at = IMAGE[1] - 0x8000
        places: tuple[dict[tuple[int, int], int], dict[tuple[int, int], int]] = {}, {}
        for name in sorted(old | now):
            if (name in old) != (name in now) and "#" in name:
                raise CantRun(f"only one version has the static {name}")
            for v, keys, where in ((self.old, old, places[0]), (self.ours, now, places[1])):
                if name in keys:
                    where[keys[name]] = at
            both = [v.item(v.sections[k[name][0]] + k[name][1]) for v, k in ((self.old, old), (self.ours, now)) if name in k]
            if len(both) == 2 and both[0].rstrip(b"\0") != both[1].rstrip(b"\0"):
                raise CantRun(f"{name} starts with other contents")
            at += max(map(len, both)) + 0x4F & ~0xF
        self.old.bind(places[0])
        self.ours.bind(places[1])
        self.shared = {at: name for name in old for at in [places[0][old[name]]]}
        self.contents = {places[0][k]: self.old.item(self.old.sections[k[0]] + k[1]) for k in old.values()
                         if k[0] not in self.old.zero}

    def flows(self, v: Loaded) -> tuple[x86flow.Flow, list[x86flow.Flow]]:
        """A version's flow, and those of what comes with it."""
        o = self.orig

        def known(call: x86flow.Ins) -> int | None:
            t = call.target()
            if t == ITSELF:
                return o.takes(self.addr)
            if t is not None and OURS[0] <= t < OURS[1]:
                lo, hi = v.span(t) or (t, t)
                return x86flow.Flow(v.read, t, lambda a: lo <= a < hi).rets()
            return o.known(call)

        out: list[x86flow.Flow] = []
        for lo, hi in sorted(v.text, key=lambda t: not t[0] <= v.entry < t[1]):
            f = x86flow.Flow(v.read, v.entry if lo <= v.entry < hi else lo, lambda a, lo=lo, hi=hi: lo <= a < hi)
            f.solve(known, o.chkstk, o.methods)
            o.declared(f)
            out.append(f)
        return out[0], out[1:]

    def build(self) -> None:
        o = self.orig
        self.layout = Layout()
        self.ours.symbols = {**self.old.symbols, **self.ours.symbols}
        self.run_real = self.run_real | {a for a, s in self.ours.symbols.items()
                                         if equivcheck.copies_plain(s) and o.text[0] <= a < o.text[1]}
        real = sorted(o.run | self.run_real)
        real_flows = [o.flow(a) for a in real]
        real_code = [(a, o.read(a, o.end(a) - a)) for a in real]
        o.image.starts |= {a for a in self.ours.symbols if o.text[0] <= a < o.text[1]}
        both = []
        for v, takes in zip((self.old, self.ours), self.takes):
            f, helpers = self.flows(v)
            f.takes.update(takes)
            for g in (f, *helpers):
                if g.bad:
                    raise CantRun(g.bad)
            both.append((f, helpers))
        self.callees: dict[int, Callee] = {}
        (f1, h1), (f2, h2) = both
        self.layout.constants = equivcheck.numbers(set().union(*(g.constants() for g in (f1, *h1, f2, *h2))), o.image)
        self.one, self.two = (
            Side(name, self.layout, o.image, [*real_code, *v.code], [f, *real_flows, *h], self.callee,
                 v.dword, o.writes, o.bounded, o.spares)
            for name, v, f, h in (("the commit's", self.old, f1, h1), ("ours", self.ours, f2, h2)))
        for s, (f, h) in zip((self.one, self.two), both):
            s.flow = joined(f, h)
            o.sites(s)
        self.known(f1, f2)
        gone = [[x86dead.Dead(g) for g in (f, *h)] for f, h in both]
        self.dead = set().union(*(d.blocks() for d in gone[0])), set().union(*(d.blocks() for d in gone[1]))
        self.dead_ways = set().union(*(d.ways() for d in gone[0])), set().union(*(d.ways() for d in gone[1]))
        self.total = (len(self.one.flow.leaders) - len(self.dead[0]), len(self.two.flow.leaders) - len(self.dead[1]))

    def callee(self, target: int) -> Callee:
        """As equivcheck has it, but every bit of an argument counts that the
        callee's declaration has, whether the callee looks at it or not."""
        new = target not in self.callees
        c = super().callee(target)
        sym = self.ours.symbol if target == ITSELF else self.ours.symbols.get(target)
        if new and sym and c.masks is not None and (m := equivcheck.mangled(sym)):
            wide = equivcheck.masks_of(m[1], m[0] == "hidden")
            c = self.callees[target] = dataclasses.replace(c, masks={**c.masks, **{k: v for k, v in wide.items() if k in c.masks}})
        return c

    # --- judging ------------------------------------------------------------------

    def same(self, a: int, b: int) -> bool:
        """The same value; or a place in each one's frame, or two constants of the same bytes."""
        ours = [OURS[0] <= v < OURS[1] for v in (a, b)]
        if all(ours):
            x, y = self.old.item(a), self.ours.item(b)
            return x.rstrip(b"\0") == y.rstrip(b"\0") and (bool(x) and bool(y) or a - self.old.entry == b - self.ours.entry)
        return a == b or in_frame(a) and in_frame(b)

    def shown(self, v: int, ours: bool = False) -> str:
        if OURS[0] <= v < OURS[1]:
            text = (self.ours if v >= SECOND else self.old).item(v).split(b"\0")[0]
            return f"{v:08x} ({text[:50]!r})"
        return super().shown(v, ours)

    def compare(self, o: Trace, u: Trace, junk: list[Trace]) -> Difference | None:
        d = super().compare(o, u, junk)
        if d and d.soft and (d.rounding or d.what == "memory"):     # one compiler, one source: to the last bit
            d.soft = False
        return d

    def check(self, inp: Input) -> tuple[str, Trace, Trace | None, Difference | None, Input]:
        got, o, u, d, inp = super().check(inp)
        for _ in range(8):
            if not (got == "differs" and inp.change and u is not None and self.kept_over(o, u, inp)):
                break
            got, o, u, d, inp = super().check(inp)
        if got == "ok" and u is not None:
            self.in_order(o, u, inp)
        return got, o, u, d, inp

    def more(self, s: Search) -> None:
        """Every bit of what's read both ways: the search finds a way to each
        block with numbers that are mostly small, and what's worked out from
        them there may come to nothing in both versions. So on each input that
        came to something new, all numbers that don't change its way are made
        any number, then each its complement."""
        if s.limit <= equivcheck.SETTLING:
            return
        until = time.process_time() + equivcheck.LONGEST / 4
        kinds = self.layout.kinds

        def way(inp: Input) -> tuple[frozenset[int], tuple[int, ...], Trace, World] | None:
            try:
                w = self.world(inp)
                t = self._go(self.one, w)
            except (Limit, Wild):
                return None
            return (frozenset(t.blocks), tuple(c.target for c in t.calls), t, w) if t.status == "ok" else None

        for n, inp in enumerate(list(s.corpus)):
            if time.process_time() > until or s.full or sum(f[1] for f in s.found.values()) > 60:
                return
            try:
                _, _, inp = self.first(inp)
            except Limit:
                return
            was = way(inp)
            if was is None:
                continue
            _, _, t, w = was
            fresh: dict[Key, int] = {}
            for k, path in t.paths.items():
                kind = kinds.get(path, UNKNOWN)
                r = mix(s.seed, n, 31, *k)
                if kind == UNKNOWN and not HEAP[0] <= w.values.get(k, 0) < CODES + 0x10000:
                    fresh[k] = r
                elif kind == FLOAT:
                    fresh[k] = struct.unpack("<I", struct.pack("<f", (r % 200001 - 100000) / 64))[0]
            free: dict[Key, int] = {}
            parts = [list(fresh)]
            for _ in range(60):
                if not parts:
                    break
                part = parts.pop()
                now = way(inp.but(set={**inp.set, **free, **{k: fresh[k] for k in part}})) if part else None
                if now is not None and now[:2] == was[:2]:
                    free.update((k, fresh[k]) for k in part)
                elif len(part) > 1:
                    parts += [part[:len(part) // 2], part[len(part) // 2:]]
            self.free += len(free)
            if free:
                s.tryout(inp.but(set={**inp.set, **free}))
                s.tryout(inp.but(set={**inp.set, **{k: v if kinds.get(t.paths[k]) == FLOAT else ~v & M32 for k, v in free.items()}}))

    def kept_over(self, o: Trace, u: Trace, inp: Input) -> bool:
        """Where the two differ only since a call changed something that one
        version loads again after it and the other has kept: which call, which
        cell. From then on that callee doesn't change it, so that what comes
        after is compared too; whether it may is asked in what's told."""
        if super().check(inp.but(change=False))[0] == "differs":
            return False
        had = set(self.layout.steady)
        changed = {(t.paths[k], t.calls[k[2] - 1].target): None for t in (o, u) for k in t.reads
                   if k[0] == CELL and 0 < k[2] <= len(t.calls)}
        some = [c for c in changed if c not in had]
        self.layout.steady |= set(some)
        if not some or super().check(inp)[0] == "differs":
            self.layout.steady = had
            return False
        parts = [some]          # as few as do it: halves left out while it stays so
        while parts:
            part = parts.pop()
            self.layout.steady -= set(part)
            if super().check(inp)[0] == "differs":
                self.layout.steady |= set(part)
                if len(part) > 1:
                    parts += [part[:len(part) // 2], part[len(part) // 2:]]
        for c in self.layout.steady - had:
            self.kept[c] = self.kept.get(c, 0) + 1
        return True

    def may_change(self, kind: Kind, target: int) -> str:
        """Whether a callee, or what it calls, has a store that may be to
        such a cell: by the address, or by the offset in an object. Empty if
        it has none."""
        o = self.orig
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

    def in_order(self, o: Trace, u: Trace, inp: Input) -> None:
        """Whether the bytes outside the frame were stored in the same order
        between two calls: memory is the same by then either way."""
        def by_call(t: Trace) -> dict[int, list[tuple[int, int]]]:
            out: dict[int, list[tuple[int, int]]] = defaultdict(list)
            for call, a, v, mask in t.order:
                out[call] += [(a + k, v >> 8 * k & 0xFF) for k in range(4) if mask >> 8 * k & 0xFF]
            return out

        x, y = by_call(o), by_call(u)
        for call in sorted(x.keys() | y.keys()):
            p, q = x[call], y[call]
            if p == q:
                continue
            at = next((a for (a, v), (b, w) in zip(p, q) if a != b or v != w and not OURS[0] <= v < OURS[1]),
                      (p + q)[min(len(p), len(q), len(p + q) - 1)][0])
            where = f"{self.layout.path(self.layout.kind_of(at & ~3))} after call {call}"
            into = self.reordered if len(p) == len(q) and {a for a, _ in p} == {a for a, _ in q} else self.repeated
            if len(into) < 500:
                into.append((where, inp))
            return


# --- what decides a jump ------------------------------------------------------------------

JUMPS = {"ja": "a", "jae": "ae", "jb": "b", "jbe": "be", "je": "e", "jne": "ne", "jg": "g", "jge": "ge", "jl": "l",
         "jle": "le", "js": "s", "jns": "ns", "jo": "o", "jno": "no", "jp": "p", "jnp": "np"}


def goes(jump: str, setter: str, width: int, a: int, b: int) -> bool | None:
    """Whether a jump after such an instruction on a and b is taken; None if that isn't known."""
    bits = 8 * width
    m, top = (1 << bits) - 1, 1 << bits - 1
    a, b = a & m, b & m
    carry: bool | None = False
    over: bool | None = False
    if setter in ("cmp", "sub"):
        r = a - b & m
        carry, over = a < b, bool((a ^ b) & (a ^ r) & top)
    elif setter in ("test", "and"):
        r = a & b
    elif setter == "or":
        r = a | b
    elif setter == "xor":
        r = a ^ b
    elif setter == "add":
        r = a + b & m
        carry, over = a + b > m, bool(~(a ^ b) & (a ^ r) & top)
    elif setter in ("dec", "inc"):
        r = a + (1 if setter == "inc" else -1) & m
        carry, over = None, r == (top if setter == "inc" else top - 1)
    elif setter == "neg":
        r = -a & m
        carry, over = a != 0, a == top
    elif setter in ("shr", "sar", "shl"):
        n = b & 31
        if not n:
            return None
        r = (a >> n if setter == "shr" else (a - (a & top) * 2) >> n if setter == "sar" else a << n) & m
        carry = over = None
    else:
        return None
    zero, sign = r == 0, bool(r & top)
    kind = JUMPS.get(jump)
    if kind is None:
        return None
    no = kind.startswith("n") and kind != "ne" or kind in ("ne", "ae", "ge", "a", "g")
    base = {"a": "be", "ae": "b", "ne": "e", "g": "le", "ge": "l", "ns": "s", "no": "o", "np": "p"}.get(kind, kind)
    if base == "b":
        got = carry
    elif base == "be":
        got = True if zero else carry
    elif base == "e":
        got = zero
    elif base == "s":
        got = sign
    elif base == "o":
        got = over
    elif base == "p":
        got = bin(r & 0xFF).count("1") % 2 == 0
    else:
        got = None if over is None else sign != over or base == "le" and zero
    return None if got is None else got != no


@dataclass
class Jump:
    """A block's end that goes more than one way, and what it asks."""
    at: int
    setter: x86flow.Ins | None
    name: str
    targets: list[int]          # not taken, taken; of a table, all
    table: bool = False

    def constant(self, k: int) -> bool:
        return self.setter is not None and k < len(self.setter.ops) and self.setter.ops[k].type == x86.X86_OP_IMM

    def one(self) -> bool:
        """Whether it asks about one value: test eax, eax; dec eax."""
        s = self.setter
        return s is None or len(s.ops) < 2 or s.ops[0].type == s.ops[1].type == x86.X86_OP_REG and s.ops[0].reg == s.ops[1].reg

    def takes(self, a: int, b: int) -> bool | None:
        s = self.setter
        return goes(self.name, s.name, s.ops[0].size or 4, a, b) if s else None


APART = "they ask about different values"
# calls by then, a, b, and the cells a and b were last read from (empty: none has that value)
Event = tuple[int, int, int, tuple[str, str]]


class Asked:
    """What each jump of the two versions asked on the same runs, side by side."""

    def __init__(self, case: Twins, s: Search) -> None:
        self.case = case
        self.search = s
        self.jumps: tuple[dict[int, Jump], dict[int, Jump]] = {}, {}
        for side, into in zip((case.one, case.two), self.jumps):
            f = side.flow
            for b in f.leaders:
                end = f.last(b)
                i = f.ins[end]
                if len(f.succ.get(end, [])) < 2:
                    continue
                if end in f.tables:
                    into[end] = Jump(end, None, "table", f.tables[end], True)
                else:
                    into[end] = Jump(end, s.setter(f, b, end), i.name, [i.end, i.target() or 0])
        self.pairs: dict[tuple[int, int], list[tuple[Event, Event]]] = defaultdict(list)
        self.votes: Counter[tuple[int, int]] = Counter()
        self.count: tuple[Counter[int], Counter[int]] = Counter(), Counter()
        self.runs = 0

    def events(self, k: int, go: object) -> list[tuple[int, Event]]:
        """The jumps one side came to in the run that go() does."""
        side = (self.case.one, self.case.two)[k]
        jumps = self.jumps[k]
        setters: dict[int, list[int]] = defaultdict(list)
        for j in jumps.values():
            if j.setter:
                setters[j.setter.addr].append(j.at)
        held: dict[int, tuple[int, int, tuple[str, str]]] = {}

        def read_from(v: int) -> str:
            values = side.world.values
            return next((side.layout.path(side.trace.paths[k]) for k in side.trace.reads[:-60:-1] if values.get(k) == v), "")
        out: list[tuple[int, Event]] = []

        def told(addr: int) -> None:
            if addr in setters:
                i = side.flow.ins[addr]
                v = [side._operand(op) for op in i.ops[:2]]
                a, b = v[0] if v else 0, v[1] if len(v) > 1 else 0
                what = a, b, (read_from(a), read_from(b))
                for at in setters[addr]:
                    held[at] = what
            j = jumps.get(addr)
            if j and len(out) < 4000:
                if j.table:
                    a = side._operand_index(side.flow.ins[addr])
                    out.append((addr, (side.ncalls, a, a, ("", ""))))
                else:
                    out.append((addr, (side.ncalls, *held.get(addr, (0, 0, ("", ""))))))

        side.watch({*jumps, *setters}, told)
        try:
            assert callable(go)
            go()
        finally:
            side.watch(())
        return out

    def run(self, inputs: Iterable[Input], until: float) -> None:
        """Run both on these, and put side by side what their jumps asked."""
        case = self.case
        for inp in inputs:
            if time.process_time() > until:
                return
            try:
                _, w, mended = case.first(inp)
                worlds = [w]
                if case.unmended.status != "ok" and mended.set != inp.set:
                    worlds.append(case.world(inp))      # as far as it goes: some blocks are come to only so
                for w in worlds:
                    a = self.events(0, lambda w=w: case._go(case.one, w))
                    b = self.events(1, lambda w=w: case._go(case.two, w))
                    self.runs += 1
                    for side, some in ((0, a), (1, b)):
                        self.count[side].update(at for at, _ in some)
                    self.beside(a, b)
            except (Limit, Wild):
                continue

    def key(self, side: int, at: int, e: Event) -> tuple[object, ...]:
        j = self.jumps[side][at]
        if j.table:
            return "table", e[1]
        if j.setter is None:
            return ("?",)
        if j.one():
            return (e[1],)
        return tuple(sorted(v for k, v in enumerate(e[1:3]) if not j.constant(k)))

    def beside(self, a: list[tuple[int, Event]], b: list[tuple[int, Event]]) -> None:
        """The two runs' jumps in order, those that ask about the same values together."""
        calls = sorted({e[0] for _, e in a} | {e[0] for _, e in b})
        for n in calls:
            p, q = ([x for x in some if x[1][0] == n] for some in (a, b))
            if len(p) * len(q) > 400000:
                continue
            x, y = [self.key(0, *e) for e in p], [self.key(1, *e) for e in q]
            for how, i, j, k, m in difflib.SequenceMatcher(None, x, y, False).get_opcodes():
                if how == "equal" or how == "replace" and j - i == m - k:
                    for d in range(j - i):
                        pair = p[i + d][0], q[k + d][0]
                        self.votes[pair] += 1
                        if len(self.pairs[pair]) < 400:
                            self.pairs[pair].append((p[i + d][1], q[k + d][1]))

    def partners(self, side: int, at: int) -> list[int]:
        """The other version's jumps that mostly stand beside this one."""
        mine = [(pair[1 - side], n) for pair, n in self.votes.items() if pair[side] == at]
        top = max((n for _, n in mine), default=0)
        return [o for o, n in mine if n * 4 >= top or n * 2 >= self.count[1 - side][o]]

    def ask_alike(self, a: int, b: int) -> tuple[bool | None, str]:
        """Whether the jumps at a (as it was) and b (as it is) ask the same:
        True, or False if the one goes where the other doesn't; None if that
        isn't shown, or they don't, and why."""
        j, k = self.jumps[0][a], self.jumps[1][b]
        some = self.pairs[a, b]
        if j.table or k.table:
            if not (j.table and k.table and len(j.targets) == len(k.targets)):
                return None, "one goes by a table, the other doesn't, or by one of another length"
            seen = {e[1] for e, _ in some if e[1] < len(j.targets)}
            if any(e[1] != f[1] for e, f in some):
                return None, "their tables are asked for other places"
            if self.bytes_of(0, a) != self.bytes_of(1, b):
                return None, "their tables of bytes differ"
            return (True, f"{len(seen)} places") if len(seen) > 1 or len(j.targets) < 3 else (None, "asked for one place only")
        if j.setter is None or k.setter is None:
            return None, "what decides isn't in sight"
        best: tuple[bool | None, str] = None, APART
        if not some:
            return None, "never beside each other"
        for order in ((0, 1), (1, 0)):
            got = self.by_values(j, k, [((e[1], e[2]), (f[1], f[2])) for e, f in some], [(e[3], f[3]) for e, f in some], order)
            if got[0] is None:
                if got[1] and best[0] is None and (best[1] == APART or got[1] != APART):
                    best = got
                continue
            if best[0] is not None and best[0] != got[0]:
                return None, "only equal values were compared"
            best = got
        return best

    def by_values(self, j: Jump, k: Jump, some: list[tuple[Values, Values]], cells: list[tuple[tuple[str, str], tuple[str, str]]],
                  order: Values) -> tuple[bool | None, str]:
        """Whether they ask the same if the one's first value is the other's order[0]."""
        assert j.setter and k.setter
        x = 1 if j.one() else 2
        y = 1 if k.one() else 2
        if x == y == 1 and order != (0, 1):
            return None, ""
        shared: list[tuple[int, int]] = []          # which value of the one is which of the other
        for p in range(x):
            q = order[p] if y == 2 else 0
            if y == 1 and x == 2 and p != order[0]:
                continue
            if x == 1 and y == 2:
                q = order[0]
            if not (j.constant(p) and k.constant(q)) and all(e[p] == f[q] for e, f in some):
                shared.append((p, q))
        # one that isn't the other's has to be the same number throughout
        fixed: tuple[dict[int, int], dict[int, int]] = {}, {}
        for side, n, at in ((0, x, 0), (1, y, 1)):
            for p in range(n):
                if p not in (s[at] for s in shared):
                    values = {(e, f)[side][p] for e, f in some}
                    if len(values) > 1:
                        return None, APART
                    fixed[side][p] = values.pop()
        seen = max((len({e[p] for e, _ in some}) for p, _ in shared), default=0)
        if not shared:
            return None, APART
        width = min(j.setter.ops[0].size or 4, k.setter.ops[0].size or 4)
        m = (1 << 8 * width) - 1
        near = {0, 1, 2, m, m >> 1, (m >> 1) + 1, 0x40, 0x80, 0xFF}
        near |= {v + d for side in fixed for v in side.values() for d in (-1, 0, 1)}
        near |= {v for e, _ in some[:60] for v in e[:x]}
        near |= {1 << n for n in range(8 * width)} | {v & -v for v in near}
        grid = sorted({v & m for v in near})
        same = other = True
        pairs = [(v,) for v in grid] if len(shared) == 1 else [(v, w) for v in grid[:70] for w in grid[:70]]
        for values in pairs:
            a, b = dict(fixed[0]), dict(fixed[1])
            for (p, q), v in zip(shared, values):
                a[p], b[q] = v, v
            r = j.takes(a[0], a.get(1, a[0] if x == 1 and len(j.setter.ops) > 1 else 0))
            t = k.takes(b[0], b.get(1, b[0] if y == 1 and len(k.setter.ops) > 1 else 0))
            if r is None or t is None:
                return None, f"what {j.setter.name} and {j.name} make of it isn't known"
            same &= r == t
            other &= r != t
        if not same and not other:
            return None, f"other questions: {j.setter.text}; {j.name} against {k.setter.text}; {k.name}"
        if seen < 2:            # it may be another variable, but if it was read from the same cell
            if all((e[p] and e[p] == f[q]) or j.constant(p) or k.constant(q) for e, f in cells for p, q in shared):
                return same, f"what's in {cells[0][0][shared[0][0]]}"
            return None, "asked about one value only"
        return same, f"{seen} values"

    def bytes_of(self, side: int, at: int) -> bytes:
        """The bytes that make a table's index of a number, as far as the bound before them."""
        s = (self.case.one, self.case.two)[side]
        v = (self.case.old, self.case.ours)[side]
        f = s.flow
        b = f.block(at)
        for i in reversed(f.body(b)):
            for op in i.ops:
                if i.addr != at and op.type == x86.X86_OP_MEM and op.size == 1 and OURS[0] <= op.mem.disp < OURS[1]:
                    bound = self.search.setter(f, b, at)
                    n = bound.ops[1].imm + 1 if bound and len(bound.ops) > 1 and bound.ops[1].type == x86.X86_OP_IMM else 0
                    return v.read(op.mem.disp, n) if 0 < n < 0x400 else b"?"
        return b""


# --- where no run came ----------------------------------------------------------------

@dataclass
class Forced:
    """What was compared with jumps turned."""
    blocks: tuple[set[int], set[int]] = field(default_factory=lambda: (set(), set()))
    ways: tuple[set[Way], set[Way]] = field(default_factory=lambda: (set(), set()))
    why: dict[tuple[int, Way], str] = field(default_factory=dict)       # (side, a way): why it wasn't
    found: list[str] = field(default_factory=list)
    turned: int = 0


class Turner:
    """Makes both versions go where no run went, jump by jump."""

    def __init__(self, case: Twins, s: Search, until: float) -> None:
        self.case, self.s, self.until = case, s, until
        self.asked = Asked(case, s)
        self.out = Forced()
        self.each = until
        self.reach = {k: list(v) for k, v in s.reach.items()}
        self.tried: set[tuple[tuple[Way, ...], tuple[Way, ...]]] = set()

    def open_ways(self) -> list[tuple[int, Way]]:
        """(side, a way out of a block that was come to), not taken yet, those into new blocks first."""
        out = []
        for side, s in ((0, self.case.one), (1, self.case.two)):
            f = s.flow
            seen = self.s.seen()[side] | self.out.blocks[side]
            gone = self.s.ways[side] | self.s.stopped_ways[side] | self.case.dead_ways[side] | self.out.ways[side]
            out += [(t in seen, side, (b, t)) for b in f.leaders if b in seen and len(f.succ.get(f.last(b), [])) > 1
                    for t in f.succ[f.last(b)] if (b, t) not in gone and t not in self.case.dead[side]]
        return [(side, way) for _, side, way in sorted(out)]

    def go(self) -> Forced:
        case, s = self.case, self.s
        if not self.open_ways():
            return self.out
        inputs = list({id(i): i for i in [*s.corpus, *(i for _, i in s.deepest.values()),
                                          *(i for v in s.reach.values() for i in v[:1])]}.values())[:300]
        now = time.process_time()
        self.asked.run(inputs, now + (self.until - now) / 6)
        self.asked.run([i.but(seed=mix(i.seed, 91, n), small=n % 3) for n, i in enumerate(inputs[:150])], now + (self.until - now) / 4)
        under: dict[tuple[int, int], tuple[tuple[Way, ...], tuple[Way, ...]]] = {}      # (side, block): what had it come to
        for _ in range(12):
            progress = False
            todo = self.open_ways()
            for n, (side, way) in enumerate(todo):
                now = time.process_time()
                if now > self.until:
                    break
                self.each = now + max(1.0, 2 * (self.until - now) / (len(todo) - n))    # none takes the others' time
                if way in self.out.ways[side]:
                    continue
                progress |= self.turn(side, way, under)
            if not progress:
                break
        return self.out

    def turn(self, side: int, way: Way, under: dict[tuple[int, int], tuple[tuple[Way, ...], tuple[Way, ...]]]) -> bool:
        """Both made to go this way of one version's: whether that showed anything new."""
        case, asked = self.case, self.asked
        f = (case.one, case.two)[side].flow
        at = f.last(way[0])
        key = side, way
        partners = asked.partners(side, at)
        if not partners:
            self.out.why[key] = "no jump of the other version asks this"
            return False
        before = under.get((side, way[0]), ((), ()))
        starts = self.reach.get((side, way[0]), [])
        ways: list[Way] = []
        why = ""
        for p in partners:
            pair = (at, p) if side == 0 else (p, at)
            got, told = asked.ask_alike(*pair)
            if got is None and told in ("asked about one value only", "only equal values were compared", "asked for one place only"):
                self.vary(side, way[0], before, starts)
                got, told = asked.ask_alike(*pair)
            if got is None:
                why = why or f"beside +{p - (case.two, case.one)[side].flow.entry:x}: {told}"
                continue
            mine, other = asked.jumps[side][at], asked.jumps[1 - side][p]
            if mine.table:
                ways += [(p, t) for n, t in enumerate(other.targets) if mine.targets[n] == way[1]][:1]
            else:
                k = mine.targets.index(way[1])
                ways.append((p, other.targets[k if got else 1 - k]))
        if not ways:
            self.out.why[key] = why
            return False
        # one jump of the other's may stand for several of this one's (an object let
        # go of in line here and there, by shared code there): all go the same way
        same_: dict[int, int] = {at: way[1]}
        for p, to in ways:
            other = asked.jumps[1 - side][p]
            for q in asked.partners(1 - side, p):
                got, _ = asked.ask_alike(*((q, p) if side == 0 else (p, q)))
                also = asked.jumps[side][q]
                if q not in same_ and got is not None and not also.table and not other.table:
                    k = other.targets.index(to)
                    same_[q] = also.targets[k if got else 1 - k]
        mine_, theirs = tuple(same_.items()), tuple(ways)
        new = (mine_, theirs) if side == 0 else (theirs, mine_)
        turned = tuple(tuple(dict([*b, *n]).items()) for b, n in zip(before, new))
        pair_ = turned[0], turned[1]
        if pair_ in self.tried:
            return False
        self.tried.add(pair_)
        g = (case.two, case.one)[side].flow
        for p, _ in ways:
            starts = starts + self.reach.get((1 - side, g.block(p)), [])
        t = self.forced_run(pair_, starts)
        hard = [d for (how, _, _), (d, _, _) in t.found.items() if not d.soft]
        if hard:
            told = f"made to go there they differ: {hard[0].text}"
            self.out.why[key] = told
            if not any(x.startswith(told) for x in self.out.found):
                at_ = [", ".join(f"+{b - v.flow.entry:x} to +{t_ - v.flow.entry:x}" for b, t_ in w)
                       for v, w in zip((case.one, case.two), new)]
                self.out.found.append(f"{told} (the old one's jump at {at_[0]}, the new one's at {at_[1]})")
            return False
        seen, took = t.seen(), (t.ways[0] | t.stopped_ways[0], t.ways[1] | t.stopped_ways[1])
        if way not in took[side]:
            self.out.why[key] = "no run got through with both made to go there" + (f" ({t.stops.most_common(1)[0][0]})" if t.stops else "")
            return False
        self.out.turned += 1
        fresh = False
        for k in (0, 1):
            old = self.s.seen()[k] | self.out.blocks[k]
            for b in seen[k] - old:
                under[k, b] = pair_
                self.reach[k, b] = t.reach.get((k, b), [])[:4] or starts[:4]
                fresh = True
            self.out.blocks[k].update(seen[k])
            self.out.ways[k].update(took[k])
        if fresh:       # what its jumps ask
            self.under(pair_, lambda: asked.run(
                list({id(i): i for v in t.reach.values() for i in v[:2]}.values())[:40]
                + [i.but(seed=mix(i.seed, 92, n)) for n, i in enumerate(starts[:20])], self.until))
        return True

    def under(self, turned: tuple[tuple[Way, ...], tuple[Way, ...]], do: object) -> None:
        self.case.one.force(*turned[0])
        self.case.two.force(*turned[1])
        try:
            assert callable(do)
            do()
        finally:
            self.case.one.force()
            self.case.two.force()

    def vary(self, side: int, block: int, before: tuple[tuple[Way, ...], tuple[Way, ...]], starts: list[Input]) -> None:
        """Have a jump asked about other values: what they came from changed."""
        case, s = self.case, self.s
        v = (case.one, case.two)[side]
        ins = s.setter(v.flow, block, v.flow.last(block))

        def go() -> None:
            some: list[Input] = []
            for inp in starts[:3]:
                v.set_probe(ins)
                try:
                    o, w, inp = case.first(inp)
                    t = case._go(v, w) if side else o
                except (Limit, Wild):
                    continue
                finally:
                    v.set_probe(None)
                for n, (key, value) in enumerate(s.guesses(v, ins, t, w, v.flow.last(block), 1)):
                    if n >= 16:
                        break
                    some.append(inp.but(set={**inp.set, key: value}))
            self.asked.run(some, self.until)

        self.under(before, go)

    def forced_run(self, turned: tuple[tuple[Way, ...], tuple[Way, ...]], starts: list[Input]) -> Search:
        case = self.case
        t = Search(case, 160, seed=self.s.seed, until=min(self.until, self.each))
        t.taught = self.s.taught

        def go() -> None:
            for n in range(20):
                if not starts or sum(f[1] for f in t.found.values() if not f[0].soft) > 3 or t.done():
                    break
                inp = starts[n % len(starts)]
                t.tryout(inp if n < len(starts) else inp.but(seed=mix(inp.seed, n), small=n % 3,
                                                          change=n % 5 == 4, clobber=n % 5 == 3))
            for round_ in (0, 1):
                for side, block, want in t.frontiers():
                    old = self.s.seen()[side] | self.out.blocks[side]
                    if t.done() or sum(f[1] for f in t.found.values() if not f[0].soft) > 3:
                        return
                    if want not in old or (block, want) not in self.s.ways[side] | self.out.ways[side] and block not in old:
                        t.steer(side, block, want, round_)

        self.under(turned, go)
        return t


# --- a function ---------------------------------------------------------------------

@dataclass
class Told:
    """What's known of two versions once they've run."""
    addr: int
    name: str
    verdict: str = ""
    code: tuple[str, str] = ("", "")
    ran: str = ""
    reached: tuple[int, int] = (0, 0)
    turned: tuple[int, int] = (0, 0)
    dead: tuple[int, int] = (0, 0)
    total: tuple[int, int] = (0, 0)
    left: str = "-|-"
    kept: int = 0
    notes: list[str] = field(default_factory=list)
    listing: list[str] = field(default_factory=list)
    seconds: float = 0

    def line(self) -> str:
        a, b = ((r, f, n - r - f, n) for r, f, n in zip(self.reached, self.turned, self.total))
        return f"{self.verdict:12} {self.addr:08x} {self.name}: {self.ran}; blocks run, made to run, left, all: " \
               f"{'/'.join(map(str, a))} as it was, {'/'.join(map(str, b))} as it is"


SAYS = (("the original's", "the old one's"), ("the original", "the old one"), ("original:", "old:"), ("ours:", "new:"),
        ("Ours", "The new one"), ("ours", "the new one"))


def ours_said(text: str) -> str:
    """equivcheck's words for the two sides, as they're here."""
    for a, b in SAYS:
        text = re.sub(rf"\b{re.escape(a)}", b, text)
    return text


def compare(orig: Original, addr: int, name: str, was: Path, now: Path, runs: int, minutes: float,
            old_name: str = "", listing: bool = True, patch: tuple[int, bytes] | None = None) -> Told:
    began = time.process_time()
    equivcheck.LONGEST = 60 * minutes
    out = Told(addr, name)
    settled: list[tuple[Case, Search]] = []
    res = equivcheck.examine(orig, addr, name, "equiv", now, runs, settled,
                             start=lambda: Twins(orig, addr, name, now, was=was, old_name=old_name, patch=patch))
    if not settled or res.verdict == "not run":
        out.verdict, out.notes = "not run", [ours_said(n) for n in res.notes]
        return out
    case, s = settled[0]
    assert isinstance(case, Twins)
    hard = [f"{d.what}, {n} times: {text}" for how, d, n, text in res.found if not how and not d.soft]
    soft = [f"{how or 'soft'}: {d.text} ({n} times)" for how, d, n, _ in res.found if how or d.soft]
    out.ran = f"{res.runs - res.skipped - res.junk} of {res.runs} runs"
    out.notes += [ours_said(n) for n in res.notes if not n.startswith(("a call or a store", "only in blocks", f"{len(case.dead[0])} of"))
                  and "ways not taken" not in n]
    forced = Forced() if hard else Turner(case, s, time.process_time() + 60 * minutes).go()
    seen = s.seen()
    sides_ = (case.one, case.two)
    leaders = [set(v.flow.leaders) - d for v, d in zip(sides_, case.dead)]
    r = [seen[k] & leaders[k] for k in (0, 1)]
    m = [forced.blocks[k] & leaders[k] - r[k] for k in (0, 1)]
    out.reached, out.turned, out.dead = (len(r[0]), len(r[1])), (len(m[0]), len(m[1])), (len(case.dead[0]), len(case.dead[1]))
    out.total = len(leaders[0]), len(leaders[1])
    missing = [sorted(leaders[k] - r[k] - m[k]) for k in (0, 1)]
    ways: list[list[Way]] = [[], []]
    for k, v in enumerate(sides_):
        f, had = v.flow, r[k] | m[k]
        gone = s.ways[k] | s.stopped_ways[k] | case.dead_ways[k] | forced.ways[k]
        ways[k] = [(b, t) for b in f.leaders if b in had and len(f.succ.get(f.last(b), [])) > 1
                   for t in f.succ[f.last(b)] if t in had and (b, t) not in gone]
    out.left = "|".join((equivcheck.spans([b - v.flow.entry for b in missing[k]],
                                          [b - v.flow.entry for b in v.flow.leaders if b not in missing[k]])
                         + "".join(f",{b - v.flow.entry:x}>{t - v.flow.entry:x}" for b, t in ways[k])).removeprefix("-,")
                        for k, v in enumerate(sides_))
    for what, some in (("stored in another order between two calls", case.reordered),
                       ("stored by one of them only, to no effect by the next call", case.repeated)):
        if some:
            places = Counter(w for w, _ in some)
            out.notes.append(f"{what}, in {len(some)} runs: {', '.join(w for w, _ in places.most_common(3))}")
    kept = []
    for (kind, target), n in sorted(case.kept.items(), key=lambda k: -k[1]):
        if may := case.may_change(kind, target):
            kept.append(f"{case.layout.path(kind)} over {case.target(target)} ({may})")
        else:
            out.kept += 1
    if out.kept:
        out.notes.append(f"{out.kept} times one version keeps what the other loads again after a call that has no store to it")
    out.notes += [f"one version keeps what the other loads again after a call: {k}: can that change it?" for k in kept[:12]]
    if case.run_ours:
        out.notes.append("run in both, called in one and in line in the other: " + " ".join(f"{a:08x}" for a in sorted(case.run_ours)))
    out.notes += [f"differs, but perhaps not for a caller: {ours_said(x)}" for x in soft[:4]]
    out.notes += [f"made to go where no run goes: {ours_said(x)}" for x in forced.found[:4]]
    if hard:
        out.verdict = "differs"
        out.listing = [ours_said(x) for x in hard[:3]]
    elif any(missing) or any(ways):
        out.verdict = "same, read"
        if listing:
            out.listing = beside(case, s, forced, (r[0] | m[0], r[1] | m[1]), (ways[0], ways[1]))
    else:
        out.verdict = "same"
    if not hard and (soft or kept or case.reordered or case.repeated):
        out.verdict = "same, but" if out.verdict == "same" else "same, but read"
    case.close()
    out.seconds = time.process_time() - began
    return out


def beside(case: Twins, s: Search, forced: Forced, had: tuple[set[int], set[int]], ways: tuple[list[Way], list[Way]]) -> list[str]:
    """What's left to be read, both versions side by side."""
    one_, two = (blocks.Version(case, k, had[k], ways[k]) for k in (0, 1))
    for (side, b), some in s.reach.items():
        (one_, two)[side].runs[b] = {id(i) for i in some}
    out: list[str] = []

    def why(v: blocks.Version, k: int, way: Way) -> str:
        return f"  {'the new one' if k else 'the old one'} goes there from +{way[0] - v.flow.entry:x}: " \
               + "; ".join(v.text(i, False) for i in v.condition(way)) + f" ({forced.why.get((k, way), 'not tried')})"

    for a, b in blocks.pair_holes(one_, two):
        x, y = ([n for h in hs for n in h.blocks] for hs in (a, b))
        out.append("\n--- " + ("only the old one has this" if not y else "only the new one has this" if not x else
                               f"the old one's +{x[0] - one_.flow.entry:x} ({len(x)}), the new one's +{y[0] - two.flow.entry:x} ({len(y)})"))
        for k, (v, hs) in enumerate(((one_, a), (two, b))):
            out += [why(v, k, w) for h in hs for w in h.ways[:4]]
        out += blocks.beside(one_, two, x, y, False)
    for k, v in enumerate((one_, two)):
        for w in ways[k]:
            out.append(f"\n--- a way between blocks that were run, to +{w[1] - v.flow.entry:x}")
            out.append(why(v, k, w))
    return out


# --- the versions' objects ------------------------------------------------------------

def git(*args: str) -> bytes:
    return subprocess.run(["git", *args], cwd=ROOT, capture_output=True, check=True).stdout


def base_src(commit: str) -> Path:
    """src/ as it was at a commit, under build/."""
    at = OUT / commit[:12] / "src"
    if not (at / ".whole").exists():
        at.mkdir(parents=True, exist_ok=True)
        subprocess.run(["tar", "-x", "--strip-components=1", "-C", str(at)], input=git("archive", commit, "src"), check=True)
        (at / ".whole").touch()
    return at


def base_object(commit: str, stem: str) -> Path | None:
    cpp = base_src(commit) / f"{stem}.cpp"
    obj = OUT / commit[:12] / "obj" / f"{stem}.obj"
    if not cpp.exists():
        return None
    if not obj.exists():
        obj.parent.mkdir(exist_ok=True)
        hook.compile_to(cpp, hook.GAME_FLAGS, obj)
    return obj


def changed_files(commit: str) -> list[str]:
    """The .cpp files that aren't the commit's, or include something that isn't."""
    changed = {Path(p).name for p in git("diff", "--name-only", commit, "--", "src").decode().split()}
    changed |= {Path(p).name for p in git("ls-files", "-o", "--exclude-standard", "src").decode().split()}
    includes = {p.name: set(re.findall(r'#include "(\w+\.h)"', p.read_text())) for p in (ROOT / "src").glob("*.*")}
    while more := {n for n, some in includes.items() if some & changed} - changed:
        changed |= more
    return sorted(Path(n).stem for n in changed if n.endswith(".cpp") and (ROOT / "src" / n).exists())


def base_objects(commit: str, stems: Iterable[str]) -> dict[str, Path]:
    base_src(commit)  # once, before the pool's threads all want it
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        some = list(stems)
        return {n: p for n, p in zip(some, pool.map(lambda n: base_object(commit, n), some)) if p}


Job = tuple[int, str, Path, Path, int, float]


def ready() -> None:
    sys.setrecursionlimit(10000)


def work(job: Job) -> Told:
    addr, name, was, now, runs, minutes = job
    try:
        out = compare(equivcheck.original(), addr, name, was, now, runs, minutes)
    except Exception as e:
        import traceback
        out = Told(addr, name, "not run", notes=[f"the tool failed: {e!r}", traceback.format_exc()])
    out.code = equivcheck.codes(was).get(name, ""), equivcheck.codes(now).get(name, "")
    return out


def jobs_for(commit: str, wanted: list[str], runs: int, minutes: float, was: Path | None = None) -> Iterator[Job]:
    """What's to be compared: these functions, or all whose code has changed.
    was: a directory with the objects as they were, where there's no git or VC6."""
    def objects_of(stems: Iterable[str]) -> dict[str, Path]:
        return base_objects(commit, stems) if was is None else {n: p for n in stems if (p := was / f"{n}.obj").exists()}

    where = equivcheck.objects()
    rows = {name: (at, status) for at, name, status in hook.load_table()}
    if wanted:
        picked = [blocks.one(w) for w in wanted]
        names_ = {name: addr for addr, name, *_ in picked}
        old = objects_of({where[n].stem for n in names_})
    else:
        old = objects_of(changed_files(commit) if was is None else sorted(p.stem for p in was.glob("*.obj")))
        names_ = {}
        for obj in old.values():
            now = game.THIS.build / "hook" / "obj" / "src" / obj.name
            before, after = equivcheck.codes(obj), equivcheck.codes(now)
            names_.update({n: rows[n][0] for n, h in after.items() if n in before and before[n] != h and n in rows})
            for n in sorted((after.keys() - before.keys()) & rows.keys()):
                print(f"samecheck: {n} isn't in {obj.stem} at the commit: not looked at")
    for name, addr in names_.items():
        stem = where[name].stem
        if stem not in old or name not in equivcheck.codes(old[stem]):
            print(f"samecheck: {name} isn't in {stem}.cpp at {commit[:12]}")
        elif rows.get(name, (0, ""))[1] == "match":
            print(f"samecheck: {name} is in the table as a match: it has to stay one (fcompare.py)")
        else:
            yield addr, name, old[stem], where[name], runs, minutes


# --- mistakes planted -------------------------------------------------------------------

def broken(job: tuple[Job, str, str, int, bytes]) -> tuple[str, str, str, str]:
    (addr, name, was, now, runs, minutes), kind, text, at, code = job
    try:
        t = compare(equivcheck.original(), addr, name, was, now, runs, minutes, listing=False, patch=(at, code))
    except Exception as e:
        return name, kind, text, f"the tool failed: {e!r}"
    said = t.listing[0].split("\n")[0] if t.verdict == "differs" else next((n for n in t.notes if "made to go" in n or "stored" in n), "")
    return name, kind, text, f"{t.verdict}: {said}"


def plant(todo: list[Job], count: int, workers: int) -> int:
    """Each function with one mistake at a time put into its compiled code."""
    jobs = []
    for job in todo:
        addr, name, was, now, *_ = job
        case = Twins(equivcheck.original(), addr, name, now, was=was)
        lo, hi = case.ours.span(case.ours.entry) or (0, 0)
        some = sorted((b for b in equivcheck.breaks(case) if lo <= b[1].addr < hi), key=lambda b: mix(addr, b[1].addr, len(b[0]), 7))
        kinds: Counter[str] = Counter()
        for kind, i, code in some:
            if kinds[kind] * 5 < count + 4 and sum(kinds.values()) < count:
                kinds[kind] += 1
                jobs.append((job, kind, f"+{i.addr - case.ours.entry:x} {i.text}", i.addr - case.ours.entry, code))
        case.close()
    noticed = 0
    with concurrent.futures.ProcessPoolExecutor(min(workers, len(jobs)) or 1, initializer=ready) as pool:
        for name, kind, text, said in pool.map(broken, jobs):
            noticed += said.startswith("differs")
            print(f"{name}  {kind}: {text}: {said[:300]}", flush=True)
    print(f"samecheck: {noticed} of {len(jobs)} found")
    return 0


# --- the rows -----------------------------------------------------------------------

SAME = hooktable.SAME
HEAD = """\
# Functions of ours whose compiled code changed and that do what they did (tools/samecheck.py; docs/HOOK.md, "Two
# versions of ours"): whatever proves the code before proves this one.
# Columns: address\tname\tcode\tthe code before\twhat was compared\twho\twhat reading showed
"""


def keep(t: Told, who: str, found: str) -> None:
    if not t.verdict.startswith("same") or not t.code[1]:
        raise SystemExit(f"samecheck: {t.name}: {t.verdict}: no row for that")
    if t.verdict != "same" and not found.strip():
        raise SystemExit(f"samecheck: {t.name}: {t.verdict}: say what reading showed")
    old = [line for line in SAME.read_text().splitlines() if line and not line.startswith("#")] if SAME.exists() else []
    a = f"{t.ran}; of {t.total[0]} blocks and {t.total[1]} run {t.reached[0]} and {t.reached[1]}, made to run {t.turned[0]} and {t.turned[1]}" \
        + (f"; read {t.left}" if t.left != "-|-" else "")
    row = "\t".join((f"{t.addr:08x}", t.name, t.code[1], t.code[0], a, who, found or "nothing to read"))
    rows = [line for line in old if line.split("\t")[1:4] != [t.name, t.code[1], t.code[0]]] + [row]
    SAME.write_text(HEAD + "\n".join(sorted(rows)) + "\n")


def cmd_check() -> int:
    bad = 0
    lines = [line for line in SAME.read_text().splitlines() if line and not line.startswith("#")] if SAME.exists() else []
    objects = any((hook.OBJ / "src").glob("*.obj"))
    where = equivcheck.objects() if objects else {}
    last: dict[str, set[str]] = defaultdict(set)
    for n, line in enumerate(lines, 1):
        c = line.split("\t")
        if len(c) != 7 or not all(x.strip() for x in c) or not re.fullmatch("[0-9a-f]{8}", c[0]) \
                or not all(re.fullmatch("[0-9a-f]{16}", x) for x in c[2:4]):
            raise SystemExit(f"samecheck: {SAME.name}: row {n}: not address, name, code, code before, compared, who, found")
        last[c[1]].add(c[2])
    for name, codes in last.items() if objects else ():
        now = equivcheck.codes(where[name]).get(name) if name in where else None
        if now not in codes:
            print(f"samecheck: {name} " + ("isn't in src/" if now is None else "has changed since: compare it again"))
            bad += 1
    print(f"samecheck: {len(lines)} rows, {bad} to be looked at")
    return 1 if bad else 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("function", nargs="*")
    ap.add_argument("--base", default="HEAD")
    ap.add_argument("--was", type=Path, metavar="DIR", help="the objects as they were, instead of a commit's")
    ap.add_argument("--runs", type=int, default=3000)
    ap.add_argument("--minutes", type=float, default=4, help="the processor's, for the runs, and as much again for the turned jumps")
    ap.add_argument("-j", "--jobs", type=int, default=4)
    ap.add_argument("-v", action="store_true", help="what's left to be read, side by side")
    ap.add_argument("--keep", nargs=2, metavar=("WHO", "FOUND"))
    ap.add_argument("--plant", type=int, metavar="N")
    args = ap.parse_args()
    if args.function == ["check"]:
        return cmd_check()
    commit = git("rev-parse", args.base + "^{commit}").decode().strip() if args.was is None else str(args.was)
    todo = list(jobs_for(commit, args.function, args.runs, args.minutes, args.was))
    if args.plant:
        return plant(todo, args.plant, args.jobs)
    if not todo:
        print(f"samecheck: no function in the table has other code than at {commit[:12]}")
    OUT.mkdir(parents=True, exist_ok=True)
    verdicts: Counter[str] = Counter()
    with concurrent.futures.ProcessPoolExecutor(min(args.jobs, len(todo)) or 1, initializer=ready) as pool:
        for t in pool.map(work, todo):
            verdicts[t.verdict] += 1
            print(t.line())
            print("".join(f"    {n}\n" for n in t.notes), end="")
            text = "\n".join([t.line(), *t.notes, f"left: {t.left}", *t.listing])
            (OUT / f"{t.addr:08x}.txt").write_text(text + "\n")
            if args.v or t.verdict == "differs":
                print("\n".join(t.listing))
            elif t.listing:
                print(f"    to be read: {(OUT / f'{t.addr:08x}.txt').relative_to(ROOT)}")
            if args.keep:
                keep(t, *args.keep)
            sys.stdout.flush()
    print("samecheck: " + ", ".join(f"{n} {v}" for v, n in verdicts.most_common()))
    return 1 if verdicts["differs"] or verdicts["not run"] else 0


if __name__ == "__main__":
    sys.exit(main())
