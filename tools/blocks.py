#!/usr/bin/env python3
"""The blocks of our equivalents that no run of equivcheck reached, to be read
against the original's (docs/HOOK.md, "Reading what no run reached").

  blocks.py show NAME|ADDRESS   runs the function for a while, then shows what no
                                run came to: each hole in the original, and the
                                one of ours that corresponds, side by side
  blocks.py read NAME WHO FOUND [--only ORIGINAL|OURS]
                                they've been read (by whom, and what was found):
                                a row of config/lostsouls/blocks-read.tsv, good
                                for this code of ours only
  blocks.py list [FROM TO]      the table's functions with blocks that neither
                                ran nor were read, by address
  blocks.py check               every row's well-formed, and whose code has
                                changed since: those need reading again
  blocks.py take FILE...        what equivcheck --blocks printed elsewhere, or
                                another tree's unreached.tsv, into this one's

What was reached is in build/lostsouls/equivcheck/unreached.tsv, which equivcheck
adds to on each run: name, code (tools/hooktable.py's hash of ours), verdict,
runs that ended, and the blocks not reached, as "1a-3c,50|1e-40": offsets from
the function's start in the original | in ours. A range covers every block that
starts in it; 50>75 is the way from one block to another where runs came to both,
but never went from the first to the second: a wrong turn there shows nowhere
else; ? is where an older equivcheck didn't look at the ways. Runs of the same
code add up. The rows of blocks-read.tsv have
the blocks in the same form.
"""
from __future__ import annotations

import argparse
import difflib
import re
import sys
from collections import Counter
from collections.abc import Iterable
from dataclasses import dataclass, field
from pathlib import Path

from capstone import x86

sys.path.insert(0, str(Path(__file__).resolve().parent))
import equivcheck  # noqa: E402
import fcompare  # noqa: E402
import game  # noqa: E402
import names  # noqa: E402
import hook  # noqa: E402
import hooktable  # noqa: E402
import x86flow  # noqa: E402
from emu import IMAGE, ITSELF, OURS, Input, mix  # noqa: E402

READ = game.CONFIG / "blocks-read.tsv"
HEAD = """\
# Blocks of the table's equivalents that no run of equivcheck reached, read against the original by somebody
# (tools/blocks.py read; docs/HOOK.md, "Reading what no run reached"). Good for the code with this hash only.
# blocks: offsets in the original's function|in ours; 1a-3c is every block that starts there, 50>75 the way from
# one that was reached to another.
# Columns: address\tname\tcode\tblocks\twho\tfound
"""
WIDTH = 62
Edge = tuple[int, int]          # a block that was reached, one it leads to that wasn't


# --- the files ----------------------------------------------------------------------

@dataclass
class Row:
    addr: str
    name: str
    code: str
    blocks: str
    who: str
    found: str


def rows() -> list[Row]:
    out = []
    for n, line in enumerate(READ.read_text().splitlines() if READ.exists() else [], 1):
        if not line.strip() or line.startswith("#"):
            continue
        c = line.split("\t")
        part = r"(-|[0-9a-f]+([->][0-9a-f]+)?(,[0-9a-f]+([->][0-9a-f]+)?)*)"
        if len(c) != 6 or not all(x.strip() for x in c) or not re.fullmatch("[0-9a-f]{8}", c[0]) \
                or not re.fullmatch(part + r"\|" + part, c[3]):
            raise SystemExit(f"blocks: {READ.name}:{n}: not address, name, code, blocks, who, found")
        out.append(Row(*c))
    if twice := [k for k, n in Counter(r.name for r in out).items() if n > 1]:
        raise SystemExit(f"blocks: {READ.name}: more than one row for {', '.join(twice)}")
    return out


def reached() -> dict[str, tuple[str, str, int, str]]:
    """{name: (code, verdict, runs, the blocks not reached)}"""
    path = equivcheck.OUT / "unreached.tsv"
    got = (line.split("\t") for line in (path.read_text().splitlines() if path.exists() else []))
    return {c[0]: (c[1], c[2], int(c[3]), c[4]) for c in got}


def left(missing: str, read: str) -> tuple[list[str], list[str]]:
    """Where a range not reached starts that isn't within one that was read,
    and the ways not taken from or to no such block: the original's, ours."""
    out: tuple[list[str], list[str]] = [], []
    for k, (m, r) in enumerate(zip(missing.split("|"), read.split("|"))):
        was = equivcheck.ranges(r)
        out[k].extend(f"{p:x}" for p, q in equivcheck.ranges(m) if not any(a <= p and q <= b for a, b in was))
        out[k].extend(f"{b:x}>{t:x}" for b, t in equivcheck.ways_of(m) if (b, t) not in equivcheck.ways_of(r)
                      and not any(p <= x <= q for x in (b, t) for p, q in was))
        out[k].extend("?" for part in m.split(",") if part == "?")
    return out


def covered(code: dict[str, str]) -> dict[str, tuple[bool, str]]:
    """For each of these functions, {name: its code's hash}, that equivcheck
    ran as it's now, or as it was before by same.tsv: whether every block was run or read, and the ones neither
    (its row's code is another's: all that weren't run)."""
    read = {(r.name, r.code): r.blocks for r in rows()}
    out = {}
    for name, (h, _, _, missing) in reached().items():
        if name in code and h in hooktable.versions(name, code[name]):
            some = left(missing, read.get((name, h), "-|-"))
            out[name] = not any(some), "|".join(",".join(x) or "-" for x in some)
    return out


def write_rows(all_: Iterable[Row]) -> None:
    READ.write_text(HEAD + "".join("\t".join((r.addr, r.name, r.code, r.blocks, r.who, r.found)) + "\n"
                                   for r in sorted(all_, key=lambda r: (r.addr, r.name))))


def cmd_read(name: str, who: str, found: str, only: str | None) -> int:
    addr, name, _, obj, _ = one(name)
    code = equivcheck.codes(obj)[name]
    if not found.strip() or "\t" in who + found:
        raise SystemExit("blocks: say what was found (\"the same\", or what differs and why it doesn't matter)")
    got = reached().get(name)
    if only is None and (got is None or got[0] != code):
        raise SystemExit(f"blocks: {name} hasn't been run as it's compiled now: blocks.py show {name}, and read that")
    blocks = only or (got[3] if got else "-|-")
    kept = rows()
    for r in kept:
        if r.name == name and r.code == code:       # more of the same: both hold
            a, b = r.blocks.split("|"), blocks.split("|")
            blocks = "|".join(",".join(dict.fromkeys(x for x in f"{p},{q}".split(",") if x != "-")) or "-"
                              for p, q in zip(a, b))
            if r.found != found:
                found = f"{r.found}; {found}"
            who = r.who if r.who == who else f"{r.who}, {who}"
    write_rows([r for r in kept if r.name != name] + [Row(f"{addr:08x}", name, code, blocks, who, found)])
    rows()
    return 0


def cmd_check() -> int:
    got = rows()
    if not any((hook.OBJ / "src").glob("*.obj")):
        print(f"blocks: {len(got)} rows, well-formed; no objects to tell whether their code's the same")
        return 0
    where = equivcheck.objects()
    table = {name: at for at, name, _ in hook.load_table()}
    bad = 0
    for r in got:
        now = equivcheck.codes(where[r.name]).get(r.name) if r.name in where else None
        at = table.get(r.name)
        why = "isn't in src/" if now is None else "has changed since it was read: read it again" if r.code not in hooktable.versions(r.name, now) \
            else f"is at {at:08x}, not {r.addr}" if at is not None and f"{at:08x}" != r.addr else ""
        if why:
            print(f"{r.addr}  {r.name} {why} ({r.who})")
            bad += 1
    print(f"blocks: {len(got)} rows, {bad} to be looked at")
    return 1 if bad else 0


def cmd_list(first: int, last: int) -> int:
    where = equivcheck.objects()
    rows_ = [(at, name) for at, name, status in hook.load_table() if status == "equiv" and first <= at < last]
    state = covered({name: equivcheck.codes(where[name])[name] for _, name in rows_ if name in where})
    count: Counter[str] = Counter()
    for at, name in rows_:
        if name not in state:
            count["not run as they're compiled now"] += 1
        elif state[name][0]:
            count["all run or read"] += 1
        else:
            count["to be read"] += 1
            print(f"{at:08x}  {name}  {state[name][1]}")
    print("blocks: " + ", ".join(f"{n} {k}" for k, n in count.most_common()))
    return 0


def cmd_take(files: list[str]) -> int:
    lines = []
    for f in files:
        for line in Path(f).read_text(errors="replace").splitlines():
            if line.startswith("blocks\t"):         # from before it looked at the ways: they aren't known
                lines.append(line.removeprefix("blocks\t").replace("|", ",?|") + ",?")
            elif line.startswith("unreached\t") or Path(f).name == "unreached.tsv":
                lines.append(line.removeprefix("unreached\t"))
    good = [line for line in lines if line.count("\t") == 4 and line.split("\t")[1]]
    print(f"blocks: {equivcheck.add_reached(good)} of {len(lines)} lines taken")
    return 0


def one(what: str) -> tuple[int, str, str, Path, int]:
    got = equivcheck.pick(argparse.Namespace(function=[what], obj=None, status=None, sample=None, runs=0))
    if len(got) != 1:
        raise SystemExit(f"blocks: {what} is more than one: {', '.join(g[1] for g in got)}")
    return got[0]


# --- side by side -------------------------------------------------------------------

@dataclass
class Hole:
    """Blocks of one side that no run reached and that hang together."""
    blocks: list[int]
    ways: list[Edge]            # into it
    does: Counter[str] = field(default_factory=Counter)


class Version:
    """One side of a function: its flow, what was reached, and by which inputs."""

    def __init__(self, case: equivcheck.Case, side: int, seen: set[int], untaken: list[Edge]) -> None:
        self.untaken = untaken
        self.case = case
        self.ours = side == 1
        self.side = case.two if side else case.one
        self.flow = self.side.flow
        self.seen = (seen | case.dead[side]) & set(self.flow.leaders)
        self.runs: dict[int, set[int]] = {}     # a block: the inputs that got there
        self.holes = self._holes()

    def _holes(self) -> list[Hole]:
        f = self.flow
        missing = [b for b in f.leaders if b not in self.seen]
        group = {b: b for b in missing}

        def root(b: int) -> int:
            while group[b] != b:
                b = group[b]
            return b

        for b in missing:
            for t in f.succ.get(f.last(b), []):
                if t in group:
                    group[root(b)] = root(t)
        out: dict[int, Hole] = {}
        for b in missing:
            h = out.setdefault(root(b), Hole([], []))
            h.blocks.append(b)
            h.does.update(self.does(b))
        for b in f.leaders:
            if b in self.seen:
                for t in f.succ.get(f.last(b), []):
                    if t in group:
                        out[root(t)].ways.append((b, t))
        return list(out.values())

    # what an instruction says, whatever registers it uses and wherever its version has things

    def place(self, v: int, size: int = 0) -> str | None:
        """An address: a function's, a variable's, or what a constant is."""
        if v == ITSELF:
            return "itself"
        if OURS[0] <= v < OURS[1] or self.case.orig.image.fixed[0] <= v < self.case.orig.image.fixed[1] \
                or IMAGE[0] <= v < IMAGE[1] and size == 0 and v & ~3 not in self.case.orig.image.variables \
                and self.case.orig.text[1] <= v:
            data = self.case.ours.item(v) if OURS[0] <= v < OURS[1] else self.case.orig.read(v, 64)
            slot = self.case.orig.image.slots.get(v)
            if slot is not None:
                return self.case.orig.image.stub_names.get(slot, f"{v:x}")
            if size:
                return f"={data[:size][::-1].hex()}"
            text = data.split(b"\0")[0]
            wide = data[::2].split(b"\0")[0] if len(data) > 3 and data[1] == 0 == data[3] else b""
            for x in (text, wide):
                if len(x) > 1 and all(9 <= c < 127 for c in x):
                    return repr(x[:24].decode("ascii"))
            return "''" if data[:1] == b"\0" else f"={data[:8].hex()}"
        if IMAGE[0] <= v < IMAGE[1]:
            name = self.case.ours.symbols.get(v)
            return fcompare.plain(name) if name and v < self.case.orig.text[1] else f"{v:x}"
        return None

    def operand(self, i: x86flow.Ins, op: x86flow.Operand, plain: bool) -> str:
        def reg(r: int) -> str:
            return "r" if plain else x86flow.reg_name(r)

        if op.type == x86.X86_OP_REG:
            return reg(op.reg) if op.reg not in (x86.X86_REG_CL,) else "cl"
        if op.type == x86.X86_OP_IMM:
            v = op.imm & 0xFFFFFFFF
            return self.place(v) or (f"{v:x}" if v < 0xFFFFF000 else f"-{2 ** 32 - v:x}")
        m = op.mem
        disp = m.disp & 0xFFFFFFFF
        size = {1: "byte ", 2: "word ", 8: "qword "}.get(op.size, "")
        if m.base in (x86.X86_REG_EBP, x86.X86_REG_ESP) and not m.index and IMAGE[0] > disp or disp >= 0xFFFFF000 \
                and m.base == x86.X86_REG_EBP:
            arg = m.base == x86.X86_REG_EBP and 8 <= disp < 0x100
            return f"{size}[arg{(disp - 8) // 4}]" if arg else f"{size}[local]" if plain \
                else f"{size}[{x86flow.reg_name(m.base)}{m.disp:+x}]"
        parts = [reg(m.base)] if m.base else []
        if m.index:
            parts.append(reg(m.index) + (f"*{m.scale}" if m.scale > 1 else ""))
        if plain:
            parts.sort()
        there = self.place(disp, op.size if i.name.startswith("f") else 0 if i.name in ("call", "jmp") or m.index else 0) \
            if IMAGE[0] <= disp < IMAGE[1] or OURS[0] <= disp < OURS[1] else None
        if there and there[:1] in "='" and not i.name.startswith("f"):
            there = f"{disp:x}" if disp < OURS[0] else there
        if there:
            parts.append(there)
        elif m.disp:
            parts.append(f"{m.disp:x}" if m.disp > 0 else f"-{-m.disp:x}")
        return f"{size}[{'+'.join(parts)}]"

    def text(self, i: x86flow.Ins, plain: bool) -> str:
        if i.name.startswith("j") and (t := i.target()) is not None:
            if t in self.flow.ins:
                return i.name if plain else f"{i.name} +{t - self.flow.entry:x}"
        return f"{i.name} " + ", ".join(self.operand(i, op, plain) for op in i.ops)

    def does(self, b: int) -> Counter[str]:
        """What tells a block from others: calls, what's compared and stored, numbers, variables."""
        out: Counter[str] = Counter()
        for i in self.flow.body(b):
            if i.name == "call":
                out["call " + self.operand(i, i.ops[0], True)] += 1
                continue
            for n, op in enumerate(i.ops):
                if op.type == x86.X86_OP_IMM and not i.name.startswith("j") and i.name not in ("add", "sub", "shl") \
                        and not (i.ops[0].type == x86.X86_OP_REG and i.ops[0].reg == x86.X86_REG_ESP):
                    out[self.operand(i, op, True)] += 1
                elif op.type == x86.X86_OP_MEM and i.name != "lea":
                    s = self.operand(i, op, True)
                    if "[local]" not in s and "[arg" not in s:
                        out[("store " if n == 0 and i.name in ("mov", "and", "or", "add", "sub", "inc", "dec", "fst", "fstp")
                             else "") + s] += 1
        return out

    def condition(self, way: Edge) -> list[x86flow.Ins]:
        """What the block that leads to a hole decides by: its last instructions."""
        body = self.flow.body(way[0])
        for k in range(len(body) - 1, -1, -1):
            if body[k].name in equivcheck.SETTERS:
                return body[max(0, k - 2):]
        return body[-3:]


def alike(a: Counter[str], b: Counter[str]) -> float:
    whole = sum((a | b).values())
    return sum((a & b).values()) / whole if whole else 0


def same_runs(one_: Version, two: Version, a: int, b: int) -> float:
    x, y = one_.runs.get(a, set()), two.runs.get(b, set())
    return len(x & y) / len(x | y) if x | y else 0


def pair_holes(one_: Version, two: Version) -> list[tuple[list[Hole], list[Hole]]]:
    """The original's holes with ours that correspond: led to from blocks that
    the same runs came to, doing the same, about as far along."""
    def along(v: Version, h: Hole) -> float:
        return v.flow.leaders.index(h.blocks[0]) / len(v.flow.leaders)

    scores = []
    for n, h in enumerate(one_.holes):
        for m, g in enumerate(two.holes):
            way = max((same_runs(one_, two, a, b) for a, _ in h.ways for b, _ in g.ways), default=0.0)
            does = alike(h.does, g.does) if h.does or g.does else 0.5
            scores.append((2 * way + 3 * does - abs(along(one_, h) - along(two, g)), n, m))
    groups: list[tuple[list[Hole], list[Hole]]] = []
    of: tuple[dict[int, int], dict[int, int]] = {}, {}
    for score, n, m in sorted(scores, key=lambda s: (-s[0], s[1], s[2])):
        if n not in of[0] and m not in of[1] and score > 1.2:
            of[0][n] = of[1][m] = len(groups)
            groups.append(([one_.holes[n]], [two.holes[m]]))
        elif score > 2.5 and (n in of[0]) != (m in of[1]):
            # one side's in two parts, where a block between them was reached
            k = of[0][n] if n in of[0] else of[1][m]
            groups[k][0 if n not in of[0] else 1].append(one_.holes[n] if n not in of[0] else two.holes[m])
            of[0][n] = of[1][m] = k
    groups += [([h], []) for n, h in enumerate(one_.holes) if n not in of[0]]
    groups += [([], [g]) for m, g in enumerate(two.holes) if m not in of[1]]
    return sorted(groups, key=lambda g: (g[0][0].blocks[0] if g[0] else IMAGE[1], g[1][0].blocks[0] if g[1] else 0))


def in_order(one_: Version, two: Version, a: list[int], b: list[int]) -> list[int]:
    """Our blocks in the order of the original's they're most like."""
    place: dict[int, float] = {}
    free = list(a)
    does = {x: one_.does(x) for x in a}
    for y in b:
        mine = two.does(y)
        best = max(free, key=lambda x: alike(does[x], mine), default=None)
        if mine and best is not None and alike(does[best], mine) > 0.5:
            place[y] = a.index(best)
            free.remove(best)
    last = -0.5
    for y in b:         # the others stay behind the one before them
        last = place[y] if y in place else last + 0.001
        place[y] = last
    return sorted(b, key=lambda y: place[y])


def beside(one_: Version, two: Version, a: list[int], b: list[int], whole: bool) -> list[str]:
    def lines(v: Version, blocks: list[int]) -> list[tuple[str, str]]:
        return [(v.text(i, True), f"{f'+{i.addr - v.flow.entry:x}' if n == 0 else '':7}{v.text(i, False)}")
                for x in blocks for n, i in enumerate(v.flow.body(x)) if i.name != "nop"]

    x, y = lines(one_, a), lines(two, in_order(one_, two, a, b))
    out = []

    def put(left_: str, mark: str, right: str) -> None:
        out.append(f"  {left_[:WIDTH]:{WIDTH}} {mark} {right[:WIDTH]}".rstrip())

    for how, i, j, k, m in difflib.SequenceMatcher(None, [p for p, _ in x], [p for p, _ in y], False).get_opcodes():
        if how == "equal":
            for n in range(j - i):
                if whole or j - i <= 8 or n < 3 or n >= j - i - 3:
                    put(x[i + n][1], " ", y[k + n][1])
                elif n == 3:
                    put(f"       ... {j - i - 6} more the same but for registers", " ", "")
        else:
            for n in range(max(j - i, m - k)):
                put(x[i + n][1] if i + n < j else "", "|", y[k + n][1] if k + n < m else "")
    return out


# --- run with a jump turned -----------------------------------------------------------

def by_force(case: equivcheck.Case, s: equivcheck.Search, one_: Version, two: Version,
             pair: tuple[list[Hole], list[Hole]]) -> str:
    """What the two do when both are made to go into the hole, from where
    runs came to the jump before it: a hint, since the state isn't one that
    leads there. What's in there is compared; what leads there isn't."""
    ways = [(same_runs(one_, two, a[0], b[0]), a, b) for h in pair[0] for a in h.ways for g in pair[1] for b in g.ways
            if len(one_.flow.succ[one_.flow.last(a[0])]) > 1 and len(two.flow.succ[two.flow.last(b[0])]) > 1]
    best: tuple[int, str] | None = None
    inside = any(b not in v.seen for v, k in ((one_, 0), (two, 1)) for h in pair[k] for b in h.blocks)
    into = {b for h in pair[0] for b in h.blocks}, {b for h in pair[1] for b in h.blocks}
    for like, a, b in sorted(ways, reverse=True)[:4]:
        if like < 0.3 and best:
            break
        case.one.force((one_.flow.last(a[0]), a[1]))
        case.two.force((two.flow.last(b[0]), b[1]))
        try:
            t = equivcheck.Search(case, 120, seed=s.seed)
            starts = s.reach.get((0, a[0]), []) + s.reach.get((1, b[0]), [])
            for n in range(24 if inside else 10):
                if not starts or sum(f[1] for f in t.found.values() if not f[0].soft) > 3:
                    break
                inp: Input = starts[n % len(starts)]
                t.tryout(inp if n < len(starts) else inp.but(seed=mix(inp.seed, n), small=n % 3))
            for side, x, want in t.frontiers() if inside else ():
                if want in into[side] and not t.done():
                    t.steer(side, x, want, 0)
        finally:
            case.one.force()
            case.two.force()
        ended = t.n - t.skipped - t.junk + (t.stopped[0] - t.reached[0] != set())
        ran = t.seen()[0] & into[0], t.seen()[1] & into[1]
        hard = [f for f in t.found.values() if not f[0].soft]
        if not ended or not ran[0] and not ran[1]:
            continue
        worst = sum(f[1] for f in hard)
        how = f"both made to go in there (+{one_.flow.last(a[0]) - one_.flow.entry:x}, " \
              f"+{two.flow.last(b[0]) - two.flow.entry:x}): " \
              + (f"{worst} of {ended} runs differ: {hard[0][0].text}" if hard else f"the same in {ended} runs") \
              + (f"; {len(ran[0])} of {len(into[0])} and {len(ran[1])} of {len(into[1])} blocks run so"
                 if inside else "")
        if best is None or worst < best[0]:
            best = worst, how
        if not hard:
            break
    return best[1] if best else "no run ended with both made to go in there"


def pair_ways(one_: Version, two: Version) -> list[tuple[Edge | None, Edge | None]]:
    """The ways the original never took, with ours: from blocks the same runs
    came to, by the same condition, to blocks that do the same."""
    def tells(v: Version, w: Edge) -> Counter[str]:
        turned = v.flow.ins[v.flow.last(w[0])].end == w[1]
        return Counter([v.text(i, True) for i in v.condition(w)] + [f"goes on: {turned}"])

    scores = [(2 * same_runs(one_, two, a[0], b[0]) + same_runs(one_, two, a[1], b[1]) + alike(tells(one_, a), tells(two, b))
               + alike(one_.does(a[1]), two.does(b[1])), a, b) for a in one_.untaken for b in two.untaken]
    out: list[tuple[Edge | None, Edge | None]] = []
    for score, a, b in sorted(scores, key=lambda s: (-s[0], s[1], s[2])):
        if score > 2.2 and not any(a == x or b == y for x, y in out):
            out.append((a, b))
    out += [(a, None) for a in one_.untaken if not any(a == x for x, _ in out)]
    out += [(None, b) for b in two.untaken if not any(b == y for _, y in out)]
    return sorted(out, key=lambda p: (p[0] or (IMAGE[1], 0), p[1] or (0, 0)))


def cmd_show(what: str, minutes: float, runs: int, whole: bool) -> int:
    addr, name, status, obj, _ = one(what)
    equivcheck.LONGEST = 60 * minutes
    settled: list[tuple[equivcheck.Case, equivcheck.Search]] = []
    res = equivcheck.examine(equivcheck.original(), addr, name, status, obj, runs, settled)
    res.code = equivcheck.codes(obj)[name]
    equivcheck.show(res)
    if not settled:
        return 1
    equivcheck.add_reached([equivcheck.block_line(res)])
    case, s = settled[0]
    before = reached().get(name)
    seen, untaken = s.seen(), s.untaken()
    if before and before[0] == res.code:        # and what other runs of the same code reached
        for side, part in enumerate(before[3].split("|")):
            f = (case.one, case.two)[side].flow
            out = equivcheck.ranges(part)
            seen[side].update(b for b in f.leaders if not any(p <= b - f.entry <= q for p, q in out))
            untaken[side][:] = [(b + f.entry, t + f.entry) for b, t in equivcheck.ways_of(part)]
    print("\n".join(sides(case, s, seen, untaken, whole)))
    return 0


def sides(case: equivcheck.Case, s: equivcheck.Search, seen: tuple[set[int], set[int]],
          untaken: tuple[list[Edge], list[Edge]], whole: bool) -> list[str]:
    """What cmd_show prints of a function that has been run."""
    one_, two = (Version(case, k, seen[k], untaken[k]) for k in (0, 1))
    if not any((one_.holes, two.holes, *untaken)):
        return ["every block of both was reached, by every way"]
    inputs = list({id(i): i for i in [*s.corpus, *(i for _, i in s.deepest.values())]}.values())[:120]
    for n, inp in enumerate(inputs):
        try:
            o, w, _ = case.first(inp)
            u = case._go(case.two, w)
        except equivcheck.Limit:
            break
        for v, t in ((one_, o), (two, u)):
            for b in t.blocks:
                v.runs.setdefault(b, set()).add(n)
    out = [f"the original's {sum(len(h.blocks) for h in one_.holes)} blocks and ours {sum(len(h.blocks) for h in two.holes)}"
           " that no run reached. Equal lines may differ in registers and in where locals are;"
           " | marks the others. Offsets are from each function's start."]
    n = 0

    def decides(v: Version, way: Edge) -> str:
        last = v.flow.last(way[0])
        goes = "always" if len(v.flow.succ[last]) < 2 else "not taken" if way[1] == v.flow.ins[last].end else "taken"
        return f"  {'ours' if v.ours else 'the original'} goes there from +{way[0] - v.flow.entry:x}: " \
               + "; ".join(v.text(i, False) for i in v.condition(way)) + f" ({goes})"

    for n, pair in enumerate(pair_holes(one_, two), 1):
        a, b = ([x for h in hs for x in h.blocks] for hs in pair)
        out.append(f"\n--- {n}: " + ("only the original has this" if not b else "only ours has this" if not a else
                                     f"the original's +{a[0] - one_.flow.entry:x} ({len(a)}), ours +{b[0] - two.flow.entry:x} ({len(b)})"))
        for v, hs in ((one_, pair[0]), (two, pair[1])):
            out += [decides(v, w) for w in [w for h in hs for w in h.ways][:4]]
        if a and b:
            x, y = (sum((h.does for h in hs), Counter()) for hs in pair)
            for who, more in (("the original", x - y), ("ours", y - x)):
                if more:
                    out.append(f"  only {who} has: " + ", ".join(f"{k}{f' ({c})' if c > 1 else ''}"
                                                               for k, c in sorted(more.items())[:14]))
            out.append("  " + by_force(case, s, one_, two, pair))
        out += beside(one_, two, a, b, whole)
    for n, (p, q) in enumerate(pair_ways(one_, two), n + 1):
        out.append(f"\n--- {n}: a way no run took, though runs came to both its ends: "
                   + ", ".join(f"{who} +{w[0] - v.flow.entry:x} to +{w[1] - v.flow.entry:x}"
                               for who, v, w in (("the original's", one_, p), ("ours", two, q)) if w)
                   + ("" if p and q else " (the other has none like it)"))
        out += [decides(v, w) for v, w in ((one_, p), (two, q)) if w]
        if p and q:
            out.append("  " + by_force(case, s, one_, two, ([Hole([p[1]], [p])], [Hole([q[1]], [q])])))
        there = beside(one_, two, [p[1]] if p else [], [q[1]] if q else [], whole)
        out += there[:6] + (["         ..."] if len(there) > 6 else [])
    return out


def main() -> int:
    if len(sys.argv) > 1 and sys.argv[1] not in ("show", "read", "list", "check", "take", "-h", "--help"):
        sys.argv.insert(1, "show")
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("show")
    p.add_argument("name", type=names.old)
    p.add_argument("--minutes", type=float, default=1, help="how long to run it first (1)")
    p.add_argument("--runs", type=int, default=600)
    p.add_argument("--all", action="store_true", help="long stretches of equal lines too")
    p = sub.add_parser("read")
    p.add_argument("name", type=names.old)
    p.add_argument("who")
    p.add_argument("found")
    p.add_argument("--only", help="these blocks, not all that no run reached")
    p = sub.add_parser("list")
    p.add_argument("range", nargs="*", type=lambda t: int(t, 16))
    sub.add_parser("check")
    p = sub.add_parser("take")
    p.add_argument("files", nargs="+")
    args = ap.parse_args()
    if game.THIS is game.FIRST:
        raise SystemExit("blocks: MOON_GAME=lostsouls")
    match args.cmd:
        case "show":
            return cmd_show(args.name, args.minutes, args.runs, args.all)
        case "read":
            return cmd_read(args.name, args.who, args.found, args.only)
        case "list":
            return cmd_list(*(args.range + [0, 0xFFFFFFFF][len(args.range):]))
        case "take":
            return cmd_take(args.files)
    return cmd_check()


if __name__ == "__main__":
    sys.exit(main())
