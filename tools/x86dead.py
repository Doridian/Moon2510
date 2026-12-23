#!/usr/bin/env python3
"""Which blocks of a function no state can lead to, for tools/equivcheck.py.

VC6 leaves many behind: an inlined destructor asks a pointer that the lines
before have just set to null, an inlined SetSize(0) whether 0 is more than 0.
No run comes to them, and nothing there can matter.

It follows what's known of each register and memory cell over all paths at once:
a number, a range, or the same as another. Where a branch can only go one way,
the other isn't followed. Whatever isn't certain is unknown: a call may have
changed all memory but the locals nothing points at, and a store through one
pointer all that another points at. The saved registers outlast a call.

  x86dead.py ADDRESS...    a function's of the original (offsets)
"""
from __future__ import annotations

import sys
from collections import defaultdict
from dataclasses import dataclass, field
from pathlib import Path

from capstone import x86

sys.path.insert(0, str(Path(__file__).resolve().parent))
import x86flow  # noqa: E402

M32 = 0xFFFFFFFF
LO, HI = -(1 << 31), (1 << 31) - 1
Id = tuple[object, ...]             # a value nobody knows, by where it came from
Val = tuple[Id | None, int]         # it + a number; None: the number itself, signed
Cell = tuple[Id | None, int, int]   # what's at a value: (its id, its number, bytes)
Loc = tuple[object, ...]            # ("r", register) or ("m", *cell)
Flags = tuple[str, Val, Val]        # "cmp": a against b; "res": a is the result (b unused)
FRAME: Id = ("frame",)
REGS = (x86.X86_REG_EAX, x86.X86_REG_EBX, x86.X86_REG_ECX, x86.X86_REG_EDX, x86.X86_REG_ESI, x86.X86_REG_EDI,
        x86.X86_REG_EBP)
CLOBBERED = (x86.X86_REG_EAX, x86.X86_REG_ECX, x86.X86_REG_EDX)
VISITS = 60                         # of a block, before it's given up; past WIDEN a range only grows to the end
WIDEN = 6
# what neither stores nor sets a flag nor a register but those capstone names
HARMLESS = ("nop", "wait", "cld", "push", "cdq", "sahf", "fnstsw", "fnstcw", "fldcw", "leave", "pop")


def signed(v: int) -> int:
    v &= M32
    return v - (1 << 32) if v > HI else v


@dataclass
class Fact:
    lo: int = LO
    hi: int = HI
    ne: frozenset[int] = frozenset()

    def tight(self) -> Fact | None:
        """Without the ends it can't be; None if nothing's left."""
        lo, hi = self.lo, self.hi
        while lo in self.ne and lo <= hi:
            lo += 1
        while hi in self.ne and lo <= hi:
            hi -= 1
        return Fact(lo, hi, frozenset(x for x in self.ne if lo < x < hi)) if lo <= hi else None


@dataclass
class State:
    at: dict[Loc, Val] = field(default_factory=dict)
    facts: dict[Id, Fact] = field(default_factory=dict)
    flags: Flags | None = None

    def copy(self) -> State:
        return State(dict(self.at), dict(self.facts), self.flags)

    def range(self, v: Val) -> Fact:
        base, off = v
        if base is None:
            return Fact(off, off)
        f = self.facts.get(base, Fact())
        if off == 0:
            return f
        ne = frozenset(signed(x + off) for x in f.ne)
        if LO <= f.lo + off and f.hi + off <= HI:
            return Fact(f.lo + off, f.hi + off, ne)
        return Fact(ne=ne)

    def plain(self, v: Val) -> Val:
        """v, or its number if only one is left."""
        f = self.range(v)
        return (None, f.lo) if v[0] is not None and f.lo == f.hi else v

    def limit(self, v: Val, to: Fact) -> bool:
        """v is within `to` too; False if it can't be."""
        old = self.range(v)
        new = Fact(max(old.lo, to.lo), min(old.hi, to.hi), old.ne | to.ne).tight()
        if new is None:
            return False
        base, off = v
        if base is not None:
            known = self.facts.get(base, Fact())
            if off == 0 or LO <= known.lo + off and known.hi + off <= HI:
                self.facts[base] = Fact(new.lo - off, new.hi - off, frozenset(x - off for x in new.ne))
            elif new.lo == new.hi:
                self.facts[base] = Fact(signed(new.lo - off), signed(new.lo - off))
            else:
                self.facts[base] = Fact(known.lo, known.hi, known.ne | {signed(x - off) for x in to.ne})
        return True

    def forget(self, base: Id) -> None:
        """base is about to be another value: what still has the old one."""
        for loc, (b, off) in list(self.at.items()):
            if loc[0] == "m" and loc[1] == base:
                del self.at[loc]
            elif b == base:
                old: Id = ("old", base, loc)
                if base in self.facts:
                    self.facts[old] = self.facts[base]
                self.at[loc] = old, off
        self.facts.pop(base, None)
        if self.flags and base in (self.flags[1][0], self.flags[2][0]):
            self.flags = None


class Dead:
    """The blocks of a flow that can be come to, and with `why`, the branches
    that go only one way."""

    def __init__(self, flow: x86flow.Flow) -> None:
        self.flow = flow
        self.state: dict[int, State] = {}
        self.out: dict[tuple[int, int], State] = {}     # by edge
        self.visits: dict[int, int] = defaultdict(int)
        self.gave_up = False
        # locals whose address goes somewhere: from the lowest up, they may change at any call or store
        self.escapes = min((i.ops[1].mem.disp for i in flow.ins.values() if i.name == "lea" and
                            i.ops[1].mem.base == x86.X86_REG_EBP), default=1 << 31)
        if any(i.name in ("mov", "add", "sub", "push") and len(i.ops) and i.ops[-1].type == x86.X86_OP_REG
               and i.ops[-1].reg == x86.X86_REG_EBP and i.addr != flow.entry and i.name != "push"
               for i in flow.ins.values()):
            self.escapes = LO
        self._solve()

    def blocks(self) -> set[int]:
        """Those no path leads to."""
        return set() if self.gave_up else set(self.flow.leaders) - set(self.state)

    def _solve(self) -> None:
        f = self.flow
        first = State()
        for r in REGS:
            first.at[("r", r)] = (("in", r), 0)
        self.out[(0, f.entry)] = first
        into: dict[int, list[int]] = defaultdict(list)
        into[f.entry].append(0)
        work = [f.entry]
        while work:
            work.sort(reverse=True)
            b = work.pop()
            self.visits[b] += 1
            if self.visits[b] > VISITS:
                self.gave_up = True
                return
            s = self._join(b, [self.out[(p, b)] for p in into[b]])
            old = self.state.get(b)
            if old is not None and old == s:
                continue
            self.state[b] = s.copy()
            for t, after in self._run(b, s):
                if b not in into[t]:
                    into[t].append(b)
                elif self.out.get((b, t)) == after:
                    continue
                self.out[(b, t)] = after
                if t not in work:
                    work.append(t)

    def _join(self, b: int, states: list[State]) -> State:
        """What's true of all."""
        s = State()
        groups: dict[tuple[Val, ...], Id] = {}
        for loc in sorted(states[0].at, key=repr):
            if any(loc not in x.at for x in states):
                continue
            # a cell by an address that's another one in the next round
            if loc[0] == "m" and isinstance(loc[1], tuple) and loc[1][:2] == ("at", b):
                continue
            vals = tuple(x.at[loc] for x in states)
            mine = vals[0][0] is not None and vals[0][0][:2] == ("at", b)
            if len(set(vals)) == 1 and not mine:
                s.at[loc] = vals[0]
                continue
            new = groups.get(vals)
            if new is None:
                new = groups[vals] = ("at", b, loc)
                got = [x.range(v) for x, v in zip(states, vals)]
                self._fact(s, b, new, got)
            s.at[loc] = new, 0
        for base in {v[0] for v in s.at.values()} - set(s.facts) - {None}:
            assert base is not None
            if base[:2] != ("at", b):
                self._fact(s, b, base, [x.facts.get(base, Fact()) for x in states])
        if len({x.flags for x in states}) == 1 and (g := states[0].flags) \
                and all(v[0] is None or v[0][:2] != ("at", b) for v in g[1:]):
            s.flags = g
        return s

    def _fact(self, s: State, b: int, base: Id, got: list[Fact]) -> None:
        lo, hi = min(g.lo for g in got), max(g.hi for g in got)
        old = self.state.get(b)
        if self.visits[b] > WIDEN and old is not None and base in old.facts:
            lo = LO if lo < old.facts[base].lo else lo
            hi = HI if hi > old.facts[base].hi else hi
        elif self.visits[b] > WIDEN and old is not None:
            lo, hi = LO, HI
        ne = frozenset(x for g in got for x in g.ne if all(x in h.ne or not h.lo <= x <= h.hi for h in got))
        if (lo, hi) != (LO, HI) or ne:
            s.facts[base] = Fact(lo, hi, ne if len(ne) <= 8 else frozenset())

    # --- instructions -------------------------------------------------------------------

    def _new(self, s: State, i: x86flow.Ins, what: object = 0, fact: Fact | None = None) -> Val:
        base: Id = ("ins", i.addr, what)
        s.forget(base)
        if fact:
            s.facts[base] = fact
        return base, 0

    def _reg(self, s: State, reg: int) -> Val | None:
        return s.at.get(("r", reg))

    def _address(self, s: State, op: x86flow.Operand) -> Val | None:
        m = op.mem
        if m.segment:
            return None
        total: Val = (None, signed(m.disp))
        for r, k in ((m.base, 1), (m.index, m.scale)):
            if not r:
                continue
            v = self._reg(s, r)
            if v is None:
                return None
            v = s.plain(v)
            if v[0] is None:
                total = total[0], signed(total[1] + v[1] * k)
            elif total[0] is None and k == 1:
                total = v[0], signed(v[1] + total[1])
            else:
                return None
        return total

    def _get(self, s: State, i: x86flow.Ins, op: x86flow.Operand) -> Val:
        """An operand's value; one of a byte or a word as what's there, unsigned."""
        if op.type == x86.X86_OP_IMM:
            return None, signed(op.imm) if op.size == 4 else op.imm & (1 << 8 * op.size) - 1
        small = Fact(0, (1 << 8 * op.size) - 1) if op.size < 4 else None
        if op.type == x86.X86_OP_REG:
            v = self._reg(s, op.reg)
            if v is not None:
                return s.plain(v)
            v = self._reg(s, x86flow.wide(op.reg))
            if v is not None and s.plain(v)[0] is None and op.reg not in (x86.X86_REG_AH, x86.X86_REG_BH,
                                                                          x86.X86_REG_CH, x86.X86_REG_DH) and small:
                return None, s.plain(v)[1] & small.hi
            return self._new(s, i, op.reg, small)
        at = self._address(s, op)
        if at is None:
            return self._new(s, i, "mem", small)
        cell: Loc = ("m", *at, op.size)
        if cell not in s.at:
            v = self._new(s, i, "mem", small)
            if at[0] is None or at[0] != v[0]:
                s.at[cell] = v
            return v
        return s.plain(s.at[cell])

    def _put(self, s: State, i: x86flow.Ins, op: x86flow.Operand, v: Val | None) -> None:
        if op.type == x86.X86_OP_REG:
            wide = x86flow.wide(op.reg)
            if op.size == 4:
                s.at[("r", wide)] = v if v is not None else self._new(s, i, ("to", wide))
            elif ("r", wide) in s.at:
                s.at[("r", wide)] = self._new(s, i, ("to", wide))
            return
        if op.type != x86.X86_OP_MEM:
            return
        at = self._address(s, op)
        self._stored(s, at, op.size)
        if at is not None and v is not None and (op.size == 4 or v[0] is None):
            s.at[("m", *at, op.size)] = v if op.size == 4 else (None, v[1] & (1 << 8 * op.size) - 1)

    def _stored(self, s: State, at: Val | None, size: int) -> None:
        """Take back what a store there may have changed."""
        for loc in [x for x in s.at if x[0] == "m"]:
            _, base, off, width = loc
            assert isinstance(off, int) and isinstance(width, int)
            if at is not None and base == at[0]:
                if not (off + width <= at[1] or at[1] + size <= off):
                    del s.at[loc]
            elif base == FRAME:
                if off + width > self.escapes:
                    del s.at[loc]
            elif at is None or at[0] != FRAME or self.escapes < 1 << 31:
                del s.at[loc]

    def _step(self, s: State, i: x86flow.Ins) -> None:
        name, ops = i.name, i.ops
        flags: Flags | None = None
        keeps = name in ("mov", "lea", "movzx", "movsx", "push", "pop", "not", "nop", "cdq") or name.startswith("f")
        if name == "mov" and len(ops) == 2 and ops[0].type != x86.X86_OP_INVALID:
            if ops[1].type == x86.X86_OP_REG and ops[1].reg == x86.X86_REG_ESP and ops[0].reg == x86.X86_REG_EBP:
                s.at[("r", x86.X86_REG_EBP)] = FRAME, 0
                for loc in [x for x in s.at if x[0] == "m" and x[1] == FRAME]:
                    del s.at[loc]
            elif ops[0].type == x86.X86_OP_MEM or ops[0].size == 4:
                self._put(s, i, ops[0], self._get(s, i, ops[1]))
            else:
                self._put(s, i, ops[0], None)
        elif name in ("movzx", "movsx"):
            v = self._get(s, i, ops[1])
            half = 1 << 8 * ops[1].size - 1
            if name == "movsx" and s.range(v).hi >= half:
                v = (None, v[1] - 2 * half) if v[0] is None else self._new(s, i, "sx", Fact(-half, half - 1))
            self._put(s, i, ops[0], v if ops[0].size == 4 else None)
        elif name == "lea":
            self._put(s, i, ops[0], self._address(s, ops[1]))
        elif name in ("cmp", "test") and ops[0].size == ops[1].size:
            a, b = self._get(s, i, ops[0]), self._get(s, i, ops[1])
            if name == "cmp":
                if ops[0].size == 4:
                    flags = "cmp", a, b
                elif a[0] is not None and s.range(a).lo >= 0 and s.range(b).lo >= 0:
                    flags = "small", a, b       # as numbers without a sign
                elif a[0] is None and b[0] is None:
                    flags = "small", a, b
            elif a == b and (ops[0].type == ops[1].type == x86.X86_OP_REG and ops[0].reg == ops[1].reg):
                flags = ("cmp" if ops[0].size == 4 else "small"), a, (None, 0)
            elif a[0] is None and b[0] is None:
                flags = "res" if ops[0].size == 4 else "small", (None, signed(a[1] & b[1])), (None, 0)
            else:
                for x, y in ((a, b), (b, a)):
                    # some bits of a number that's 0
                    if x[0] is None and x[1] == 0:
                        flags = "small", (None, 0), (None, 0)
        elif name in ("add", "sub", "inc", "dec") and ops[0].size == 4:
            a = self._get(s, i, ops[0])
            b = self._get(s, i, ops[1]) if len(ops) > 1 else (None, 1)
            v: Val | None = None
            if name in ("sub", "dec") and a[0] is not None and a[0] == b[0]:
                v = None, signed(a[1] - b[1])
            elif b[0] is None:
                v = a[0], signed(a[1] + (-b[1] if name in ("sub", "dec") else b[1]))
            elif a[0] is None and name == "add":
                v = b[0], signed(b[1] + a[1])
            if ops[0].type == x86.X86_OP_REG and ops[0].reg == x86.X86_REG_ESP:
                v = None
            else:
                self._put(s, i, ops[0], v)
            if v is not None:
                flags = "res", v, (None, 0)
        elif name in ("xor", "sub") and len(ops) == 2 and ops[0].type == ops[1].type == x86.X86_OP_REG \
                and ops[0].reg == ops[1].reg and ops[0].size == 4:
            self._put(s, i, ops[0], (None, 0))
            flags = "res", (None, 0), (None, 0)
        elif name in ("and", "or", "xor", "shl", "sal", "shr", "sar", "imul", "neg") and ops[0].size == 4 and len(ops) < 3:
            a = self._get(s, i, ops[0])
            b = self._get(s, i, ops[1]) if len(ops) > 1 else (None, 0)
            v = None
            x, y = s.range(a), s.range(b)
            if a[0] is None and b[0] is None:
                n, m = a[1], b[1]
                v = None, signed({"and": n & m, "or": n | m, "xor": n ^ m, "shl": n << (m & 31), "sal": n << (m & 31),
                                  "shr": (n & M32) >> (m & 31), "sar": n >> (m & 31), "imul": n * m, "neg": -n}[name])
            elif name == "and" and (x.lo >= 0 or y.lo >= 0):
                v = self._new(s, i, "of", Fact(0, min(z.hi for z in (x, y) if z.lo >= 0)))
            elif name == "or" and -1 in (a[1] if a[0] is None else 0, b[1] if b[0] is None else 0):
                v = None, -1
            elif name in ("sar", "shr") and b[0] is None and x.lo >= 0:
                v = self._new(s, i, "of", Fact(x.lo >> (b[1] & 31), x.hi >> (b[1] & 31)))
            elif name == "or" and ops[0].type == ops[1].type == x86.X86_OP_REG and ops[0].reg == ops[1].reg:
                v = a
            self._put(s, i, ops[0], v)
            if name != "neg" and (v := self._reg(s, ops[0].reg) if ops[0].type == x86.X86_OP_REG else v) \
                    and (name in ("and", "or", "xor") or b[0] is None and b[1] & 31):
                flags = "res", v, (None, 0)
        elif name == "call":
            for loc in [x for x in s.at if x[0] == "m"]:
                off, width = loc[2], loc[3]
                assert isinstance(off, int) and isinstance(width, int)
                if loc[1] != FRAME or off + width > self.escapes:
                    del s.at[loc]
            for r in CLOBBERED:
                s.at[("r", r)] = self._new(s, i, ("to", r))
        elif name.startswith("j") or name in ("ret", "retn"):
            return
        else:
            wrote = [op for op in ops if op.type == x86.X86_OP_MEM]
            if name.startswith("rep") or name[:4] in ("stos", "movs") or name not in HARMLESS and wrote \
                    and not (name.startswith("f") and not name.startswith(("fst", "fist"))) \
                    or name not in HARMLESS and not wrote and not name.startswith(("f", "set", "sbb", "adc", "mul", "div",
                                                                                 "idiv", "imul", "not", "neg", "bsw", "xchg",
                                                                                 "add", "sub", "inc", "dec", "and", "or", "xor",
                                                                                 "sh", "sa", "ro", "rc", "scas", "cmps", "lods",
                                                                                 "std", "bt", "bs", "cwd", "cbw", "test", "cmp")):
                if name.startswith(("fst", "fist")) and wrote:
                    self._stored(s, self._address(s, wrote[0]), wrote[0].size)
                else:
                    self._stored(s, None, 0)
            for r in {x86flow.wide(r) for r in i.writes} & set(REGS):
                s.at[("r", r)] = self._new(s, i, ("to", r))
            if name == "leave":
                s.at[("r", x86.X86_REG_EBP)] = self._new(s, i, "leave")
        if not keeps:
            s.flags = flags

    # --- branches -------------------------------------------------------------------------

    def _run(self, b: int, s: State) -> list[tuple[int, State]]:
        f = self.flow
        body = f.body(b)
        for i in body:
            self._step(s, i)
        last = body[-1]
        to = f.succ.get(last.addr, [])
        if last.addr in f.tables:
            v = self._reg(s, last.ops[0].mem.index) if last.ops[0].type == x86.X86_OP_MEM else None
            if v is not None:
                r = s.range(v)
                to = [t for n, t in enumerate(f.tables[last.addr]) if r.lo <= n <= r.hi and n not in r.ne and t in f.ins]
            return [(t, s.copy()) for t in dict.fromkeys(to)]
        if len(to) < 2 or not s.flags or not last.name.startswith("j"):
            return [(t, s.copy()) for t in to]
        out = []
        there = last.target()
        for t in to:
            x = s.copy()
            if self._goes(x, last.name, t == there):
                out.append((t, x))
        return out

    def _goes(self, s: State, jump: str, taken: bool) -> bool:
        """Whether the jump can go that way; what follows from it is put into s."""
        turned = {"je": "jne", "jl": "jge", "jg": "jle", "jb": "jae", "ja": "jbe", "js": "jns"}
        turned |= {v: k for k, v in turned.items()}
        if jump not in turned or s.flags is None:
            return True
        how = jump if taken else turned[jump]
        kind, a, b = s.flags
        a, b = s.plain(a), s.plain(b)
        if how in ("js", "jns"):
            if kind == "small" or kind == "cmp" and b != (None, 0):
                return True
            how = "jl" if how == "js" else "jge"
        elif kind == "res" and how not in ("je", "jne"):
            return True             # the overflow's in it too
        if kind == "small" and how in ("jl", "jge", "jg", "jle"):
            return True
        x, y = s.range(a), s.range(b)
        if how in ("jb", "jae", "ja", "jbe"):
            if x.lo < 0 or y.lo < 0:
                # below a number that isn't negative: it isn't either
                if how in ("jb", "jbe") and y.lo >= 0:
                    return s.limit(a, Fact(0, y.hi - (how == "jb")))
                return True
            how = {"jb": "jl", "jae": "jge", "ja": "jg", "jbe": "jle"}[how]
        if a[0] == b[0] and a[0] is not None:
            if how in ("je", "jne"):
                return (a[1] == b[1]) == (how == "je")
            return a[1] != b[1] or how in ("jge", "jle")        # another number may be past the largest
        if how == "je":
            return s.limit(a, y) and s.limit(b, s.range(a))
        if how == "jne":
            return (x.lo != x.hi or s.limit(b, Fact(ne=frozenset((x.lo,))))) \
                and (y.lo != y.hi or s.limit(a, Fact(ne=frozenset((y.lo,)))))
        if how in ("jl", "jle"):
            k = how == "jl"
            return y.hi - k >= LO and s.limit(a, Fact(hi=y.hi - k)) and x.lo + k <= HI and s.limit(b, Fact(lo=x.lo + k))
        k = how == "jg"
        return y.lo + k <= HI and s.limit(a, Fact(lo=y.lo + k)) and x.hi - k >= LO and s.limit(b, Fact(hi=x.hi - k))


def dead(flow: x86flow.Flow) -> set[int]:
    return Dead(flow).blocks()


if __name__ == "__main__":
    import equivcheck
    for a in sys.argv[1:]:
        at = int(a, 16)
        print(a, " ".join(f"+{b - at:x}" for b in sorted(dead(equivcheck.original().flow(at)))) or "none")
