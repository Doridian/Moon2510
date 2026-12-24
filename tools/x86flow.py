#!/usr/bin/env python3
"""What tools/equivcheck.py reads off a function's code without running it:
its instructions and basic blocks, how many bytes each call it makes takes
off the stack, which calls return a float, and what a callee reads of its
arguments.

The code comes through a read(address, size) function, so the original's
(tools/game.py's executable) and ours (a loaded object) are read alike.
"""
from __future__ import annotations

import bisect
from collections.abc import Callable
from dataclasses import dataclass, field

import capstone
from capstone import x86

Read = Callable[[int, int], bytes]
Operand = x86.X86Op

FLOAT_PUSH = ("fld", "fild", "fldz", "fld1", "fldpi", "fldl2e", "fldlg2", "fldln2", "fldl2t")
FLOAT_POP = {"fstp": 1, "fistp": 1, "fcomp": 1, "fcompp": 2, "faddp": 1, "fsubp": 1, "fsubrp": 1,
             "fmulp": 1, "fdivp": 1, "fdivrp": 1, "ficomp": 1, "fucomp": 1, "fucompp": 2}
SAVED = (x86.X86_REG_EBX, x86.X86_REG_ESI, x86.X86_REG_EDI)

_md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
_md_lite = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
_md.detail = True


class Ins:
    """One instruction, with only what the callers here use."""
    __slots__ = ("addr", "size", "name", "ops", "raw", "reads", "writes", "disp_offset", "disp_size",
                 "imm_offset", "imm_size", "text")

    def __init__(self, i: capstone.CsInsn) -> None:
        self.addr: int = i.address
        self.size: int = i.size
        self.name: str = i.mnemonic
        self.ops = list(i.operands)
        self.raw = bytes(i.bytes)
        reads, writes = i.regs_access()
        self.reads = frozenset(wide(r) for r in reads)
        self.writes = frozenset(wide(r) for r in writes)
        self.disp_offset: int = i.disp_offset
        self.disp_size: int = i.disp_size
        self.imm_offset: int = i.imm_offset
        self.imm_size: int = i.imm_size
        self.text: str = f"{i.mnemonic} {i.op_str}".strip()

    @property
    def end(self) -> int:
        return self.addr + self.size

    def addresses(self) -> list[tuple[int, int]]:
        """[(offset in it, value)] of its 4-byte operands, but for a direct
        call's or jump's: addresses, if they lie where something is."""
        out: list[tuple[int, int]] = []
        if self.name == "call" or self.name.startswith("j"):
            return out
        for at, size in ((self.disp_offset, self.disp_size), (self.imm_offset, self.imm_size)):
            if at and size == 4:
                out.append((at, int.from_bytes(self.raw[at:at + 4], "little")))
        return out

    def target(self) -> int | None:
        """Where a direct call or jump goes."""
        if self.ops and self.ops[0].type == x86.X86_OP_IMM:
            return self.ops[0].imm & 0xFFFFFFFF
        return None


_WIDE: dict[int, int] = {}
for _full, _parts in ((x86.X86_REG_EAX, (x86.X86_REG_AX, x86.X86_REG_AL, x86.X86_REG_AH)),
                      (x86.X86_REG_EBX, (x86.X86_REG_BX, x86.X86_REG_BL, x86.X86_REG_BH)),
                      (x86.X86_REG_ECX, (x86.X86_REG_CX, x86.X86_REG_CL, x86.X86_REG_CH)),
                      (x86.X86_REG_EDX, (x86.X86_REG_DX, x86.X86_REG_DL, x86.X86_REG_DH)),
                      (x86.X86_REG_ESI, (x86.X86_REG_SI,)), (x86.X86_REG_EDI, (x86.X86_REG_DI,)),
                      (x86.X86_REG_EBP, (x86.X86_REG_BP,)), (x86.X86_REG_ESP, (x86.X86_REG_SP,))):
    for _p in _parts:
        _WIDE[_p] = _full


def reg_name(reg: int) -> str:
    return _md.reg_name(reg) or "?"


def wide(reg: int) -> int:
    """The 32-bit register reg is part of."""
    return _WIDE.get(reg, reg)


def boundaries(code: bytes, addr: int) -> set[int]:
    """Where the instructions of code start, decoded one after the other
    (tables between them are met too: decoding falls in step again)."""
    out: set[int] = set()
    k = 0
    while k < len(code):
        for a, size, _, _ in _md_lite.disasm_lite(code[k:], addr + k):
            out.add(a)
            k = a + size - addr
        k += 1
    return out


def between(sorted_addrs: list[int], lo: int, hi: int) -> list[int]:
    return sorted_addrs[bisect.bisect_left(sorted_addrs, lo):bisect.bisect_left(sorted_addrs, hi)]


def decode(read: Read, addr: int) -> Ins | None:
    for i in _md.disasm(read(addr, 16), addr, 1):
        return Ins(i)
    return None


class Expr:
    """A stack depth: a constant less what some calls (by return address)
    took off, each times a count."""
    __slots__ = ("const", "sites")

    def __init__(self, const: int = 0, sites: dict[int, int] | None = None) -> None:
        self.const = const
        self.sites = sites or {}

    def add(self, n: int) -> Expr:
        return Expr(self.const + n, self.sites)

    def take(self, site: int) -> Expr:
        s = dict(self.sites)
        s[site] = s.get(site, 0) + 1
        return Expr(self.const, s)

    def minus(self, o: Expr) -> Expr:
        s = dict(self.sites)
        for k, v in o.sites.items():
            s[k] = s.get(k, 0) - v
        return Expr(self.const - o.const, {k: v for k, v in s.items() if v})


@dataclass
class State:
    depth: Expr
    frame: Expr | None = None                       # the depth when ebp was set to esp
    saved: dict[int, Expr] = field(default_factory=dict)   # register: depth just before its push
    changed: frozenset[int] = frozenset()           # callee-saved registers written so far
    pushed: int = 0                                 # bytes pushed that no call has taken yet


class Flow:
    """The control flow of the function at entry, whose code is what
    inside() says."""

    def __init__(self, read: Read, entry: int, inside: Callable[[int], bool]) -> None:
        self.read = read
        self.entry = entry
        self.inside = inside
        self.ins: dict[int, Ins] = {}
        self.succ: dict[int, list[int]] = {}         # block's last instruction: where it goes
        self.leaders: list[int] = []
        self.tables: dict[int, list[int]] = {}       # an indexed jump: its targets, by index
        self.bad: str | None = None
        self._discover()
        self.block_of_end = {self.last(b): b for b in self.leaders}
        self.takes: dict[int, int] = {}              # indirect call's return address: bytes it takes
        self.other_takes: list[dict[int, int]] = []  # other solutions, likeliest first
        self.pushed: dict[int, int] = {}             # a call's return address: bytes pushed for it, at most
        self.arg_depth: dict[tuple[int, int], int] = {}     # (instruction, operand): the depth it reaches

    # --- blocks ---------------------------------------------------------------

    def _table(self, ins: Ins) -> list[int]:
        m = ins.ops[0].mem
        if not m.index or m.scale != 4 or m.base:
            return []
        t = m.disp & 0xFFFFFFFF
        out: list[int] = []
        for k in range(1024):
            v = int.from_bytes(self.read(t + 4 * k, 4), "little")
            if not self.inside(v):
                break
            out.append(v)
        return out

    def _discover(self) -> None:
        leaders = {self.entry}
        work = [self.entry]
        while work:
            a = work.pop()
            while a not in self.ins:
                i = decode(self.read, a) if self.inside(a) else None
                if i is None:
                    self.bad = self.bad or f"code runs out at {a:08x}"
                    break
                self.ins[a] = i
                if i.name.startswith("j") or i.name in ("loop", "loope", "loopne"):
                    out: list[int] = []
                    t = i.target()
                    if t is not None:
                        if self.inside(t):
                            out.append(t)
                    elif i.ops[0].type == x86.X86_OP_MEM:
                        self.tables[a] = self._table(i)
                        out += self.tables[a]
                    if i.name != "jmp":
                        out.append(i.end)
                    self.succ[a] = list(dict.fromkeys(out))
                    leaders.update(out)
                    work += out
                    break
                if i.name.startswith("ret") or i.name in ("hlt", "int3", "ud2"):
                    self.succ[a] = []
                    break
                a = i.end
        # A table ends where the next one starts, which _table can't know: its
        # entries read as this one's would lead where this jump never goes
        at = {a: self.ins[a].ops[0].mem.disp & 0xFFFFFFFF for a, targets in self.tables.items() if targets}
        for a, table in at.items():
            following = min((t for t in at.values() if t > table), default=table + 4 * 1024)
            self.tables[a] = self.tables[a][:(following - table) // 4]
            self.succ[a] = list(dict.fromkeys(self.tables[a]))
        self.leaders = sorted(leaders & set(self.ins))
        starts = set(self.leaders)
        for a, i in self.ins.items():
            if a not in self.succ and i.end in starts:
                self.succ[a] = [i.end]
        for a, out in self.succ.items():
            self.succ[a] = [t for t in out if t in self.ins]

    def last(self, block: int) -> int:
        a = block
        while a not in self.succ and self.ins[a].end in self.ins:
            a = self.ins[a].end
        return a

    def block(self, addr: int) -> int:
        """The leader of the block addr is in."""
        return self.leaders[max(0, bisect.bisect_right(self.leaders, addr) - 1)]

    def body(self, block: int) -> list[Ins]:
        out: list[Ins] = []
        a = block
        while a in self.ins:
            out.append(self.ins[a])
            if a in self.succ:
                break
            a = self.ins[a].end
        return out

    def unavoidable(self, sites: set[int]) -> bool:
        """Whether every way from the entry to a return passes one of the
        instructions at sites."""
        seen: set[int] = set()
        work = [self.entry]
        while work:
            a = work.pop()
            if a in seen or a in sites or a not in self.ins:
                continue
            seen.add(a)
            i = self.ins[a]
            if i.name.startswith("ret") or i.name == "jmp" and not self.succ.get(a):
                return False
            work += self.succ[a] if a in self.succ else [i.end]
        return True

    def rets(self) -> int | None:
        """What the function's own returns take off, or None if it has none."""
        for i in self.ins.values():
            if i.name.startswith("ret"):
                return (i.ops[0].imm & 0xFFFF) if i.ops else 0
        return None

    # --- the stack ------------------------------------------------------------

    def solve(self, known: Callable[[Ins], int | None], chkstk: Callable[[Ins], bool],
              methods: Callable[[int], frozenset[int]] = lambda disp: frozenset()) -> None:
        """Find what each call whose callee isn't known takes off the stack:
        the depths where paths meet, at a saved register's pop and at the
        return must agree. known(call) gives what the known ones take,
        methods(offset) what the methods at that offset of any virtual table
        do: another number is the last to be tried."""
        if self.entry not in self.ins:
            return
        states: dict[int, State] = {}
        eqs: list[Expr] = []
        guess: dict[int, int] = {}
        short: dict[int, int] = {}          # a block: what its calls take that it didn't push
        last: dict[int, tuple[int, int]] = {}       # a block: its last guessed call, what it pushed since
        room: dict[int, int] = {}
        work: list[tuple[int, State]] = [(self.entry, State(Expr()))]
        refs: list[tuple[int, int, Expr]] = []
        while work:
            b, st = work.pop()
            if b in states:
                eqs.append(st.depth.minus(states[b].depth))
                continue
            states[b] = st
            depth, frame, saved, changed = st.depth, st.frame, dict(st.saved), st.changed
            framed = 0                  # where the frame is set up, past its instruction
            unknown: list[int] = []     # the calls in it whose pops are guessed
            here = 0                    # what's pushed in it, less what's taken
            pushed = st.pushed          # an argument may be pushed before a branch
            for i in self.body(b):
                for oi, op in enumerate(i.ops):
                    if op.type != x86.X86_OP_MEM or op.mem.segment:
                        continue
                    if op.mem.base == x86.X86_REG_EBP and frame is not None:
                        refs.append((i.addr, oi, frame.add(-op.mem.disp)))
                    elif op.mem.base == x86.X86_REG_ESP:
                        refs.append((i.addr, oi, depth.add(-op.mem.disp)))
                op0 = i.ops[0] if i.ops else None
                if i.name == "push":
                    if op0 and op0.type == x86.X86_OP_REG and op0.reg in SAVED \
                            and op0.reg not in saved and op0.reg not in changed:
                        saved[op0.reg] = depth
                        pushed = -4         # it and what's below aren't arguments
                    depth = depth.add(4)
                    if i.addr != framed or i.raw != b"\x51":
                        pushed += 4
                        here += 4
                elif i.name == "pop":
                    depth = depth.add(-4)
                    if op0 and op0.type == x86.X86_OP_REG and op0.reg in saved:
                        eqs.append(depth.minus(saved[op0.reg]))
                    elif op0 and op0.type == x86.X86_OP_REG and op0.reg == x86.X86_REG_EBP:
                        frame = None
                    pushed = max(0, pushed - 4)
                elif i.name == "leave":
                    if frame is not None:
                        depth = frame.add(-4)
                    frame = None
                elif i.name == "call":
                    self.pushed[i.end] = pushed
                    n = known(i)
                    if chkstk(i):
                        eax = next((p.ops[1].imm for p in reversed(self.body(b))
                                    if p.addr < i.addr and p.name == "mov" and p.ops[0].type == x86.X86_OP_REG
                                    and p.ops[0].reg == x86.X86_REG_EAX and p.ops[1].type == x86.X86_OP_IMM), 0)
                        depth = depth.add(eax)
                    elif n is None:
                        guess[i.end] = pushed
                        base = max([0, *(s.const + 4 for s in saved.values() if not s.sites)])
                        room[i.end] = max(pushed, depth.const - base)
                        depth = depth.take(i.end)
                        pushed = 0
                        unknown.append(i.end)
                        here = 0
                    else:
                        depth = depth.add(-n)
                        # what it takes and wasn't pushed since was there under the last guessed call's own
                        for site in reversed(unknown):
                            if n > pushed:
                                left = min(guess[site], n - pushed)
                                guess[site] -= left
                                pushed += left
                        pushed = max(0, pushed - n)
                        here -= n
                        if not unknown and here < 0:
                            short[b] = max(short.get(b, 0), -here)
                elif i.name.startswith("ret"):
                    eqs.append(depth)
                elif op0 is not None and op0.type == x86.X86_OP_REG and op0.reg == x86.X86_REG_ESP:
                    op1 = i.ops[1] if len(i.ops) > 1 else None
                    if i.name in ("sub", "add") and op1 and op1.type == x86.X86_OP_IMM:
                        depth = depth.add(op1.imm if i.name == "sub" else -op1.imm)
                        if i.name == "add":
                            pushed = max(0, pushed - op1.imm)
                    elif i.name == "mov" and frame is not None:
                        depth = frame
                    elif i.name == "lea" and op1 and op1.mem.base == x86.X86_REG_EBP and frame is not None:
                        depth = frame.add(-op1.mem.disp)
                    elif i.name == "lea" and op1 and op1.mem.base == x86.X86_REG_ESP:
                        depth = depth.add(-op1.mem.disp)
                elif i.name == "mov" and op0 is not None and op0.type == x86.X86_OP_REG \
                        and op0.reg == x86.X86_REG_EBP and i.ops[1].type == x86.X86_OP_REG \
                        and i.ops[1].reg == x86.X86_REG_ESP:
                    frame = depth
                    pushed = 0          # ebp's own; push ecx next makes room for a local
                    framed = i.end
                changed |= i.writes & set(SAVED) if i.name != "pop" else frozenset()
                if i.addr in self.succ:
                    break
            for s in self.succ.get(self.last(b), []):
                work.append((s, State(depth, frame, saved, changed, max(0, pushed))))
            if unknown:
                last[b] = unknown[-1], max(0, pushed)
        # the same where the known call is in the next block
        for b, (site, pushed) in last.items():
            need = max((short.get(s, 0) for s in self.succ.get(self.last(b), [])), default=0)
            if need > pushed:
                guess[site] = max(0, guess[site] - (need - pushed))
        slots = {i.end: frozenset({guess[i.end]}) if self.this_pushed(i) else methods(i.ops[0].mem.disp) for i in self.ins.values()
                 if i.name == "call" and i.end in guess and i.ops[0].type == x86.X86_OP_MEM and i.ops[0].mem.base}
        self._settle(eqs, guess, room, slots)
        # one slot of a virtual table mostly is one method, or its overrides: what most
        # of the calls through it take is the better guess for the others
        by_slot: dict[int, list[int]] = {}
        for i in self.ins.values():
            if i.name == "call" and i.end in guess and i.ops[0].type == x86.X86_OP_MEM and i.ops[0].mem.base:
                by_slot.setdefault(i.ops[0].mem.disp, []).append(i.end)
        better = dict(guess)
        for sites in by_slot.values():
            taken = [self.takes.get(s, 0) for s in sites]
            most = max(set(taken), key=lambda n: (taken.count(n), -n))
            if taken.count(most) * 2 > len(taken) > taken.count(most):
                better.update(dict.fromkeys(sites, most))
        if better != guess:
            first, others = self.takes, self.other_takes
            self.takes, self.other_takes = {}, []
            self._settle(eqs, better, room, slots)
            if self.takes != first:
                self.other_takes = [first, *self.other_takes]
            else:
                self.other_takes = others
        # not one by which a single slot takes this here and that there, if there's a way without
        def unlike(takes: dict[int, int]) -> int:
            return sum(len({takes.get(s, 0) for s in sites}) - 1 for sites in by_slot.values())
        usual = unlike(self.takes)
        self.other_takes = [o for o in self.other_takes if unlike(o) <= usual]
        for addr, oi, e in refs:
            d = e.const - sum(c * self.takes.get(s, 0) for s, c in e.sites.items())
            self.arg_depth[(addr, oi)] = d

    def this_pushed(self, call: Ins) -> bool:
        """Whether a call through a table pushes the object last, as COM's
        methods want it: it takes what was pushed, whatever the game's own
        methods at that offset do. In ecx too, it may be one of the game's
        that's given itself, but what's pushed is the better guess there."""
        table = call.ops[0].mem.base
        before = [i for i in self.ins.values() if call.addr - 40 <= i.addr < call.addr]
        before.sort(key=lambda i: -i.addr)
        pushed = 0
        for i in before:
            if i.addr in self.leaders and not pushed or i.name == "call" or i.name.startswith("j"):
                return False
            if i.name == "push" and not pushed:
                if i.ops[0].type != x86.X86_OP_REG:
                    return False
                pushed = i.ops[0].reg
                if pushed == table:
                    return False
            elif i.name == "mov" and i.ops[0].type == x86.X86_OP_REG and i.ops[0].reg == table:
                op = i.ops[1]
                return bool(pushed) and op.type == x86.X86_OP_MEM and op.mem.base == pushed \
                    and not op.mem.disp and not op.mem.index
            elif x86.X86_REG_ECX in i.writes and table != x86.X86_REG_ECX and pushed != x86.X86_REG_ECX \
                    or pushed and pushed in i.writes:
                return False            # a this of its own
        return False

    def _settle(self, eqs: list[Expr], guess: dict[int, int], room: dict[int, int],
                slots: dict[int, frozenset[int]]) -> None:
        # each equation: const = sum(count * taken)
        rows: list[tuple[dict[int, int], int]] = []
        seen: set[tuple[tuple[tuple[int, int], ...], int]] = set()
        for e in eqs:
            if e.sites:
                key = (tuple(sorted(e.sites.items())), e.const)
                if key not in seen:
                    seen.add(key)
                    rows.append((dict(e.sites), e.const))
        done: dict[int, int] = {}
        changed = True
        while changed:
            changed = False
            rest: list[tuple[dict[int, int], int]] = []
            for sites, const in rows:
                const -= sum(c * done[s] for s, c in sites.items() if s in done)
                sites = {s: c for s, c in sites.items() if s not in done}
                if len(sites) == 1:
                    (s, c), = sites.items()
                    if const % c == 0 and 0 <= const // c <= 256:
                        done[s] = const // c
                        changed = True
                elif sites:
                    rest.append((sites, const))
            rows = rest
        # the rest in groups that share an equation, the likeliest values first
        options: list[list[dict[int, int]]] = []
        left = [s for s in guess if s not in done]
        while left:
            group = {left[0]}
            grown = True
            while grown:
                grown = False
                for sites, _ in rows:
                    if group & sites.keys() and not sites.keys() <= group:
                        group |= sites.keys()
                        grown = True
            left = [s for s in left if s not in group]
            options.append(self._group(sorted(group), [r for r in rows if group & r[0].keys()], guess, room, slots))
        best = dict(done)
        for o in options:
            best.update(o[0])
        self.takes = best
        for o in options:
            for alt in o[1:6]:
                self.other_takes.append({**best, **alt})

    @staticmethod
    def _group(group: list[int], rows: list[tuple[dict[int, int], int]], guess: dict[int, int],
               room: dict[int, int], slots: dict[int, frozenset[int]]) -> list[dict[int, int]]:
        def far(s: int, n: int) -> int:
            can = slots.get(s)
            return abs(n - guess.get(s, 0)) + (1000 if can and n not in can else 0)

        ranges: list[list[int]] = []
        for s in group:
            g = guess.get(s, 0)
            top = min(64, max(g, room.get(s, 0)))
            ranges.append(sorted(range(0, top + 4, 4), key=lambda n, s=s: (far(s, n), n)))
        if not rows:
            return [dict(zip(group, (r[0] for r in ranges)))] \
                + [{s: n} for s, r in zip(group, ranges) for n in r[1:3]]
        found: list[tuple[int, dict[int, int]]] = []
        # depth first over the group, an equation checked once all its calls are set
        budget = [60000]
        value: dict[int, int] = {}
        strict = True
        order = {s: k for k, s in enumerate(group)}
        ready: list[list[tuple[dict[int, int], int]]] = [[] for _ in group]
        for r in rows:
            ready[max(order[s] for s in r[0])].append(r)

        def go(k: int, cost: int) -> None:
            if budget[0] <= 0 or (len(found) >= 40):
                return
            if k == len(group):
                found.append((cost, dict(value)))
                return
            for n in ranges[k]:
                if strict and far(group[k], n) >= 1000:
                    break
                budget[0] -= 1
                value[group[k]] = n
                if all(sum(c * value[s] for s, c in sites.items()) == const for sites, const in ready[k]):
                    go(k + 1, cost + far(group[k], n))
            value.pop(group[k], None)

        for strict in (True, False):    # the methods' own numbers alone, if they do
            budget[0] = 60000
            value.clear()
            go(0, 0)
            if found:
                break
        else:
            return [{s: r[0] for s, r in zip(group, ranges)}]
        found.sort(key=lambda f: f[0])
        return [f[1] for f in found]

    # --- floats ---------------------------------------------------------------

    def returns_float(self, after: int) -> bool:
        """Whether what follows a call takes a float off the x87 stack that
        only the call can have left there."""
        depth = 0
        a = after
        for _ in range(40):
            i = self.ins.get(a)
            if i is None or i.name == "call" or i.name.startswith(("j", "ret")):
                return False
            if i.name in FLOAT_PUSH:
                depth += 1
            elif i.name.startswith("f") and i.name not in ("fnstsw", "fnstcw", "fldcw", "fstsw", "fstcw",
                                                           "fwait", "fninit"):
                if depth <= 0:
                    return True
                depth -= FLOAT_POP.get(i.name, 0)
            a = i.end
        return False

    def float_reads(self, size: int = 4) -> set[int]:
        """The instructions that read a float of 4 bytes, or a double, from memory."""
        return {i.addr for i in self.ins.values()
                if i.name in ("fld", "fadd", "fsub", "fsubr", "fmul", "fdiv", "fdivr", "fcom", "fcomp")
                and i.ops and i.ops[0].type == x86.X86_OP_MEM and i.ops[0].size == size}

    def constants(self) -> set[int]:
        """The numbers the code compares or combines values with."""
        out: set[int] = set()
        for i in self.ins.values():
            if i.name in ("cmp", "sub", "add", "and", "or", "test", "xor", "mov", "push", "imul"):
                for op in i.ops:
                    if op.type == x86.X86_OP_IMM:
                        out.add(op.imm & 0xFFFFFFFF)
        return out

    def varargs(self) -> bool:
        """Whether it takes the address of an argument past which it may read
        more (va_start), as a __cdecl function."""
        return any(self.ins[a].name == "lea" and -depth - 4 >= 4 for (a, _), depth in self.arg_depth.items())

    # --- as a callee ------------------------------------------------------------

    def read_after(self, at: int, reg: int) -> bool:
        """Whether what's in reg at an instruction is read on some path before
        it's set, a push that only makes room for a local apart."""
        seen: set[int] = set()
        work = [at]
        while work:
            a = work.pop()
            while a in self.ins and a not in seen:
                seen.add(a)
                i = self.ins[a]
                if i.name == "call" or i.name.startswith("ret") or i.name == "push" and i.ops[0].type == x86.X86_OP_REG:
                    break
                same = len(i.ops) == 2 and i.ops[0].type == i.ops[1].type == x86.X86_OP_REG and i.ops[0].reg == i.ops[1].reg
                fixed = i.name in ("or", "and") and i.ops[1].type == x86.X86_OP_IMM and i.ops[0].type == x86.X86_OP_REG \
                    and i.ops[1].imm & 0xFFFFFFFF == (0xFFFFFFFF if i.name == "or" else 0)
                if reg in i.reads and not (same and i.name in ("xor", "sub")) and not (fixed and wide(i.ops[0].reg) == reg):
                    return True
                if reg in i.writes:
                    break
                if a in self.succ:
                    work += self.succ[a]
                    break
                a = i.end
        return False

    def reads_first(self, reg: int) -> bool:
        return self.fate(reg) == "read"

    def passed_on(self, reg: int) -> set[int]:
        """The functions called, by address, with reg's value on entry still
        in it on some path."""
        out: set[int] = set()
        self.fate(reg, to=out)
        return out

    def fate(self, reg: int, room: bool = True, to: set[int] | None = None) -> str:
        """What becomes of reg's value on entry: "read" on some path before
        it's written, "kept" to a return on some, or neither (""). With
        room, a push of it just after the frame is set up only makes room
        for a local (VC6's push ecx). The calls it's still there at are added
        to to."""
        kept = ""
        seen: set[int] = set()
        work = [self.entry]
        while work:
            b = work.pop()
            if b in seen:
                continue
            seen.add(b)
            ended = False
            for n, i in enumerate(self.body(b)):
                if i.name == "push" and i.ops[0].type == x86.X86_OP_REG and wide(i.ops[0].reg) == reg \
                        and room and b == self.entry and n <= 5:
                    continue
                if i.name in ("xor", "sub", "sbb") and len(i.ops) == 2 and i.ops[0].type == x86.X86_OP_REG \
                        and i.ops[1].type == x86.X86_OP_REG and i.ops[0].reg == i.ops[1].reg:
                    if wide(i.ops[0].reg) == reg:
                        ended = True
                        break
                    continue
                if i.name in ("or", "and") and i.ops[0].type == x86.X86_OP_REG and i.ops[1].type == x86.X86_OP_IMM \
                        and i.ops[1].imm & 0xFFFFFFFF == (0xFFFFFFFF if i.name == "or" else 0) \
                        and i.ops[0].reg == reg:
                    ended = True      # set to -1 or 0, whatever it was
                    break
                if i.name.startswith("ret"):
                    kept = "kept"
                if i.name == "call":
                    if i.ops and (i.ops[0].type == x86.X86_OP_REG and i.ops[0].reg == reg
                                  or i.ops[0].type == x86.X86_OP_MEM and reg in (i.ops[0].mem.base, i.ops[0].mem.index)):
                        return "read"
                    target = i.target()
                    if to is not None and target is not None:
                        to.add(target)
                    ended = True      # passed on at most: not certain
                    break
                if reg in i.reads:
                    return "read"
                if reg in i.writes:
                    ended = True
                    break
            if not ended:
                work += self.succ.get(self.last(b), [])
        return kept

    def arg_masks(self, takes: int) -> dict[int, int]:
        """{argument's number: mask of its bytes read}, from the frame's or
        the stack's accesses above the return address (after solve())."""
        out: dict[int, int] = {}
        for (addr, oi), depth in self.arg_depth.items():
            off = -depth - 4     # from the first argument
            if off < 0 or off > 0x200:
                continue
            i = self.ins[addr]
            op = i.ops[oi]
            if i.name == "lea" or op.mem.index:
                # its address is taken: how far it reads isn't known
                for k in range(off // 4, max(off // 4 + 1, takes // 4)):
                    out[k] = 0xFFFFFFFF
                continue
            if i.name == "mov" and oi == 0:
                continue
            for b in range(off, off + op.size):
                out[b // 4] = out.get(b // 4, 0) | 0xFF << 8 * (b % 4)
        return out
