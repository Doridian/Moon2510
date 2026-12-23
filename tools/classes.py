#!/usr/bin/env python3
"""Classes from vtables (make classes, make classes-check).

The game has no RTTI, so its classes are found from what MSVC 6's code does
with vtables (docs/CLASSES.md):

1. A vtable is a candidate from build/map/vtables.tsv that some instruction
   stores into an object: `mov [reg+d], VT`, or `mov reg, VT` then
   `mov [reg2+d], reg`. Candidates that are only loaded or called through
   (`call [T+n]`) are tables of function pointers, not vtables.
2. The scalar deleting destructors: functions (vtable slots, or writers of
   vtables) ending `ret 4` that test bit 0 of their argument (`mov al,
   byte ptr [ebp+8]` ... `test al, 1`) and then call operator delete, which
   is what such functions call last most often. The function they call
   before the test is the destructor; one that stores vtables itself has
   the destructor inlined. operator new is what's called last before a
   vtable is stored into eax.
3. Roles. Certain: deleting destructors and the destructors they call are
   destructors; what's called on the pointer `push N; call new` returned is
   a constructor. A constructor stores its bases' vtables first and its own
   last; a destructor stores its own first and its bases' after. Bases from
   the certain writers decide the other writers' roles where the order
   agrees with them; else a writer returning `this` in eax is a
   constructor and one that doesn't a destructor. Each writer's chain then
   votes for bases (also calls to another class's constructor on `this`
   before the own store, or its destructor after). A vote for a
   grandparent (two levels inlined) yields to the parent; candidates that
   aren't related are a conflict, flagged `?` after the base.
   Size: the `push N` before `call new` whose result is constructed.
4. Slots: inherited (same function as the base's slot), overridden, or new.
   Vtables stored at [this+d], d > 0, in a constructor are parts: a second
   base or a member object with its own vtable.

config/classes.tsv (config/lostsouls/classes.tsv for that game, tools/game.py)
is this tool's output, but its name and evidence columns are ours: they're
kept when it's regenerated. Every class is named
`Class_<vtable>` until evidence names it (docs/CLASSES.md, "Naming").

  tools/classes.py            write config/classes.tsv (names kept)
  tools/classes.py --check    the file agrees with the project (CI-free: needs the game)
"""
from __future__ import annotations

import argparse
import os
import sys
from collections import Counter, defaultdict
from collections.abc import Mapping
from pathlib import Path
from typing import TYPE_CHECKING, Literal, NamedTuple, TypedDict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import genv  # noqa: E402
import symbols  # noqa: E402

if TYPE_CHECKING:
    from ghidra.program.model.address import Address
    from ghidra.program.model.listing import Instruction, Program

ROOT = Path(__file__).resolve().parent.parent
OUT = genv.CONFIG / "classes.tsv"
COLUMNS = ["vtable", "name", "base", "slots", "new", "size", "ctors", "dtor", "deleting", "parts", "evidence"]
HEADER = """# The game's classes, from their vtables (tools/classes.py; docs/CLASSES.md).
# Generated: every column but name and evidence, which are ours and kept when
# it's regenerated. Don't edit the other columns: run make classes.
# vtable: the class's vtable; base: its base class's vtable ("-": a root,
# "?": votes for unrelated bases, the most voted shown);
# slots: the vtable's length; new: slots the class adds or overrides;
# size: the object's size where a `new` shows it; ctors, dtor, deleting: its
# constructors, destructor and scalar deleting destructor; parts: vtables a
# constructor stores at [this+d] (second bases or member objects), as VT@+d.
# name: Class_<vtable> until evidence names it; evidence: what the name rests on.
"""


class Store(NamedTuple):
    """A vtable stored at [reg+disp]; this: reg holds `this`."""
    reg: str
    disp: int
    vt: int
    this: bool


class Call(NamedTuple):
    """A call; this: ecx holds `this`."""
    target: int | None
    this: bool


# (instruction address, kind, what)
Event = tuple[int, Literal["store"], Store] | tuple[int, Literal["call"], Call]
Role = Literal["ctor", "dtor"]
Row = dict[str, str]


class Info(TypedDict):
    why: defaultdict[int, list[str]]
    candidates: int
    vtables: int
    rejected: list[int]
    op_new: int | None
    op_delete: int | None
    deleting: int
    conflicts: dict[int, Counter[int]]
    base: dict[int, int]


def h(x: int) -> str:
    return f"{x:08x}"


def analyse(prog: Program) -> tuple[list[Row], Info]:
    from ghidra.program.model.lang import OperandType, Register
    from ghidra.program.model.scalar import Scalar

    lst = prog.getListing()
    fm = prog.getFunctionManager()
    rm = prog.getReferenceManager()
    mem = prog.getMemory()
    sp = prog.getAddressFactory().getDefaultAddressSpace()
    regions = symbols.load_regions()

    cand: dict[int, list[int]] = {}
    for line in (genv.MAP_DIR / "vtables.tsv").read_text().splitlines()[1:]:
        c = line.split("\t")
        cand[int(c[0], 16)] = [int(x, 16) for x in c[3].split(",")]

    def fstart(addr: Address) -> int | None:
        f = fm.getFunctionContaining(addr)
        return f.getEntryPoint().getOffset() if f else None

    # --- 1. every instruction that stores a candidate into memory, per function
    # events[f] = [(ins addr, kind, data)] in address order:
    #   ("store", (base reg name, disp, vt)), ("call", target), ("thisreg", reg)
    stored: set[int] = set()
    writers: defaultdict[int, set[int]] = defaultdict(set)
    funcs: set[int] = set()
    for vt in cand:
        for ref in rm.getReferencesTo(sp.getAddress(vt)):
            f = fstart(ref.getFromAddress())
            if f is not None and symbols.region_of(regions, f) == "game":
                funcs.add(f)

    def mem_operand(ins: Instruction, i: int) -> tuple[str, int] | None:
        """(base register name, displacement) of a [reg+disp] operand, or None."""
        if not (ins.getOperandType(i) & OperandType.DYNAMIC):
            return None
        objs = list(ins.getOpObjects(i))
        regs = [o for o in objs if isinstance(o, Register)]
        scal = [o for o in objs if isinstance(o, Scalar)]
        if len(regs) != 1:
            return None
        return regs[0].getName(), (scal[0].getSignedValue() if scal else 0)

    events: dict[int, list[Event]] = {}
    for f in sorted(funcs):
        fn = fm.getFunctionAt(sp.getAddress(f))
        ev: list[Event] = []
        regval: dict[str, int] = {}  # register -> vtable it holds
        this = {"ECX"}  # registers that hold `this` (ecx at entry, and copies of it)
        for ins in lst.getInstructions(fn.getBody(), True):
            m = ins.getMnemonicString()
            a = ins.getAddress().getOffset()
            if m == "MOV" and ins.getNumOperands() == 2:
                dst = ins.getOpObjects(0)
                src = ins.getOpObjects(1)
                dmem = mem_operand(ins, 0)
                if dmem is None and len(dst) == 1 and isinstance(dst[0], Register):
                    r = dst[0].getName()
                    if len(src) == 1 and isinstance(src[0], Scalar) and (src[0].getUnsignedValue() in cand):
                        regval[r] = src[0].getUnsignedValue()
                    else:
                        regval.pop(r, None)
                    if len(src) == 1 and isinstance(src[0], Register) and src[0].getName() in this:
                        this.add(r)
                    elif r in this and not (len(src) == 1 and isinstance(src[0], Register) and src[0].getName() in this):
                        this.discard(r)
                    continue
                if dmem is not None:
                    vt = None
                    if len(src) == 1 and isinstance(src[0], Scalar) and src[0].getUnsignedValue() in cand:
                        vt = src[0].getUnsignedValue()
                    elif len(src) == 1 and isinstance(src[0], Register) and src[0].getName() in regval:
                        vt = regval[src[0].getName()]
                    if vt is not None:
                        stored.add(vt)
                        ev.append((a, "store", Store(dmem[0], dmem[1], vt, dmem[0] in this)))
                        if dmem[1] == 0:
                            writers[vt].add(f)
                continue
            if m == "CALL":
                t = None
                for ref in ins.getReferencesFrom():
                    if ref.getReferenceType().isCall():
                        t = ref.getToAddress().getOffset()
                # who `this` is for the call: ecx's last setter
                ev.append((a, "call", Call(t, "ECX" in this)))
                # calls clobber eax, ecx, edx
                for r in ("EAX", "ECX", "EDX"):
                    regval.pop(r, None)
                this.discard("ECX")
                this.discard("EAX")
                this.discard("EDX")
                continue
            if m == "LEA":
                dst = ins.getOpObjects(0)
                dmem = mem_operand(ins, 1)
                if len(dst) == 1 and isinstance(dst[0], Register):
                    r = dst[0].getName()
                    regval.pop(r, None)
                    if dmem is not None and dmem[0] in this and dmem[1] == 0:
                        this.add(r)
                    else:
                        this.discard(r)
                continue
            # anything else writing a register forgets what it held
            for i in range(ins.getNumOperands()):
                if ins.getOperandType(i) & OperandType.REGISTER and i == 0:
                    for o in ins.getOpObjects(0):
                        if isinstance(o, Register):
                            regval.pop(o.getName(), None)
                            if m not in ("CMP", "TEST", "PUSH"):
                                this.discard(o.getName())
        events[f] = ev

    vtables = sorted(stored)
    rejected = sorted(set(cand) - stored)

    # --- 2. scalar deleting destructors, operator delete, destructors
    def ins_list(f: int) -> list[Instruction]:
        fn = fm.getFunctionAt(sp.getAddress(f))
        return list(lst.getInstructions(fn.getBody(), True)) if fn else []

    sdd_like: dict[int, tuple[int | None, int | None]] = {}
    last_calls: Counter[int | None] = Counter()
    # every vtable slot, and every function that stores a vtable (a deleting
    # destructor with the destructor inlined stores them itself)
    for slot in sorted({x for vt in vtables for x in cand[vt]} | set(events)):
        if True:
            fn = fm.getFunctionAt(sp.getAddress(slot))
            if fn is None:
                continue
            ins = ins_list(slot)
            texts = [str(i) for i in ins]
            if not any(t == "RET 0x4" for t in texts):
                continue
            # bit 0 of the first stack argument tested: `test byte ptr [ebp+8], 1`
            # (or [esp+N]), or `mov al, byte ptr [ebp+8]` ... `test al, 1`
            arg = ("[EBP + 0x8]", "[ESP + 0x4]", "[ESP + 0x8]", "[ESP + 0xc]", "[ESP + 0x10]")
            flag: list[int] = []
            for k, t in enumerate(texts):
                if not (t.startswith("TEST ") and t.endswith(",0x1")):
                    continue
                if any(x in t for x in arg):
                    flag.append(k)
                    continue
                reg = t[5:].split(",")[0]
                if any(texts[j].startswith(f"MOV {reg},") and any(x in texts[j] for x in arg)
                       for j in range(max(0, k - 4), k)):
                    flag.append(k)
            calls = [(k, i) for k, i in enumerate(ins) if i.getMnemonicString() == "CALL"]
            if not flag or not calls:
                continue
            after = [c for c in calls if c[0] > flag[0]]
            before = [c for c in calls if c[0] < flag[0]]
            if not after:
                continue
            tgt = lambda c: next((r.getToAddress().getOffset() for r in c[1].getReferencesFrom()
                                  if r.getReferenceType().isCall()), None)
            inlined = any(e[1] == "store" and e[2][1] == 0 and e[2][3] for e in events.get(slot, []))
            sdd_like[slot] = (None if inlined or not before else tgt(before[-1]), tgt(after[-1]))
            last_calls[tgt(after[-1])] += 1
    op_delete = last_calls.most_common(1)[0][0] if last_calls else None
    deleting = {s: d for s, (d, last) in sdd_like.items() if last == op_delete}
    dtor_funcs = {d for d in deleting.values() if d is not None}
    # a deleting destructor with the destructor inlined stores the vtable itself
    dtor_funcs |= {s for s in deleting if any(e[1] == "store" for e in events.get(s, []))}

    # MSVC's constructors return `this` in eax; destructors return nothing.
    # A writer no deleting destructor reaches is a destructor if it doesn't.
    def returns_this(f: int) -> bool:
        """eax holds `this` at every return: set from ecx (or a copy of it)
        anywhere before, and not written since (calls clobber it)."""
        texts = [str(i) for i in ins_list(f)]
        this_regs = {"ECX"}
        eax_this = False
        rets = 0
        for t in texts:
            if t.startswith("RET"):
                rets += 1
                if not eax_this:
                    return False
                continue
            op, _, args = t.partition(" ")
            dst = args.split(",")[0] if args else ""
            if op == "MOV" and "," in args and args.split(",")[1] in this_regs and dst in ("EAX",):
                eax_this = True
                continue
            if op == "MOV" and "," in args and args.split(",")[1] in this_regs and dst in ("ESI", "EDI", "EBX"):
                this_regs.add(dst)
                continue
            if op == "CALL":
                eax_this = False
                this_regs.discard("ECX")
                continue
            if dst in ("EAX", "AX", "AL", "AH") and op not in ("CMP", "TEST", "PUSH"):
                eax_this = False
            if dst in this_regs and dst != "ECX" and op not in ("CMP", "TEST", "PUSH"):
                this_regs.discard(dst)
        return rets > 0

    writers_ = sorted(f for f, ev in events.items()
                      if any(e[1] == "store" and e[2][1] == 0 and e[2][3] for e in ev))

    def this_seq(f: int) -> list[int]:
        return [e[2][2] for e in events[f] if e[1] == "store" and e[2][1] == 0 and e[2][3]]

    def call_target(i: Instruction) -> int | None:
        return next((r.getToAddress().getOffset() for r in i.getReferencesFrom()
                     if r.getReferenceType().isCall()), None)

    def resolve(base_votes: Mapping[int, Counter[int]]) -> tuple[dict[int, int], dict[int, Counter[int]]]:
        """Each class's base from its votes. A writer that inlines two levels
        votes for the grandparent too: among a class's candidates, the base is
        the one the others are ancestors of. Ties go to the candidate with a
        known base of its own, then the lower address. A conflict is left only
        where the candidates aren't related (flagged `?` in the file)."""
        base: dict[int, int] = {}
        for vt, votes in base_votes.items():
            ranked = sorted(votes.items(), key=lambda kv: (-kv[1], kv[0] not in base_votes, kv[0]))
            base[vt] = ranked[0][0]

        def ancestors(v: int) -> list[int]:
            seen: list[int] = []
            while v in base and base[v] not in seen and base[v] != v:
                v = base[v]
                seen.append(v)
            return seen

        for _ in range(6):
            changed = False
            for vt, votes in sorted(base_votes.items()):
                cands = sorted(b for b in votes if b != vt)
                best = [c for c in cands if all(o == c or o in ancestors(c) for o in cands)]
                if best and base.get(vt) != best[0] and vt not in ancestors(best[0]):
                    base[vt] = best[0]
                    changed = True
            if not changed:
                break
        conflicts: dict[int, Counter[int]] = {}
        for vt, votes in base_votes.items():
            cands = [b for b in votes if b != vt]
            if len(cands) > 1 and not all(o == base[vt] or o in ancestors(base[vt]) for o in cands):
                conflicts[vt] = votes
        return base, conflicts

    # --- operator new: what's called last before a vtable is stored into eax
    new_votes: Counter[int] = Counter()
    for f, ev in events.items():
        last = None
        for e in ev:
            if e[1] == "call":
                last = e[2][0]
            elif e[1] == "store" and e[2][0] == "EAX" and e[2][1] == 0 and not e[2][3] and last is not None:
                new_votes[last] += 1
    op_new = new_votes.most_common(1)[0][0] if new_votes else None

    # --- objects made by `push N; call new`: stores into the pointer new
    # returned (eax and its copies) are construction, base vtables first; a
    # call on it (ecx) to a writer is a call to a constructor
    sizes: defaultdict[int, Counter[int]] = defaultdict(Counter)
    new_chains: list[tuple[int, int | None, list[int]]] = []  # (call site, size, vtables stored in order)
    new_ctor_calls: list[tuple[int, int | None, int]] = []  # (call site, size, constructor)
    if op_new is not None:
        for ref in rm.getReferencesTo(sp.getAddress(op_new)):
            if not ref.getReferenceType().isCall():
                continue
            ins = lst.getInstructionAt(ref.getFromAddress())
            f = fstart(ref.getFromAddress())
            if ins is None or f is None or symbols.region_of(regions, f) != "game":
                continue
            p = ins.getPrevious()
            o = p.getOpObjects(0) if p is not None and p.getMnemonicString() == "PUSH" else []
            size = o[0].getUnsignedValue() if len(o) == 1 and isinstance(o[0], Scalar) else None
            regs = {"EAX"}
            seq: list[int] = []
            q = ins.getNext()
            for _ in range(40):
                if q is None:
                    break
                m = q.getMnemonicString()
                if m in ("RET", "JMP"):
                    break
                if m == "CALL":
                    tg = call_target(q)
                    if tg == op_new:
                        break
                    if "ECX" in regs and tg in events and not seq:
                        new_ctor_calls.append((ref.getFromAddress().getOffset(), size, tg))
                        break
                    for r in ("EAX", "ECX", "EDX"):
                        regs.discard(r)
                    if not regs:
                        break
                elif m in ("MOV", "LEA"):
                    dmem = mem_operand(q, 0) if m == "MOV" else None
                    src = q.getOpObjects(1)
                    if dmem is not None and dmem[0] in regs and dmem[1] == 0 and len(src) == 1 \
                            and isinstance(src[0], Scalar) and src[0].getUnsignedValue() in stored:
                        seq.append(src[0].getUnsignedValue())
                    elif dmem is None:
                        d = q.getOpObjects(0)
                        if len(d) == 1 and isinstance(d[0], Register):
                            r = d[0].getName()
                            if m == "MOV" and len(src) == 1 and isinstance(src[0], Register) and src[0].getName() in regs:
                                regs.add(r)
                            else:
                                regs.discard(r)
                q = q.getNext()
            if seq:
                new_chains.append((ref.getFromAddress().getOffset(), size, seq))

    # --- roles. Certain: what's called on a new object is a constructor; the
    # deleting destructors and the destructors they call are destructors.
    certain: dict[int, Role] = {}
    for _, _, c in new_ctor_calls:
        certain[c] = "ctor"
    for f in dtor_funcs:
        certain[f] = "dtor"

    def chain_of(seq: list[int], role: Role) -> list[int]:
        return list(dict.fromkeys(seq if role == "dtor" else reversed(seq)))  # most derived first

    def votes_from(roles: Mapping[int, Role], include_new: bool = True) -> defaultdict[int, Counter[int]]:
        votes: defaultdict[int, Counter[int]] = defaultdict(Counter)
        for f, role in roles.items():
            ch = chain_of(this_seq(f), role)
            for d_, b_ in zip(ch, ch[1:]):
                votes[d_][b_] += 1
        if include_new:
            for _, _, seq in new_chains:
                ch = chain_of(seq, "ctor")
                for d_, b_ in zip(ch, ch[1:]):
                    votes[d_][b_] += 1
        return votes

    base_c, _ = resolve(votes_from({f: r for f, r in certain.items() if f in events and this_seq(f)}))

    def anc(v: int, base: dict[int, int]) -> list[int]:
        seen: list[int] = []
        while v in base and base[v] not in seen and base[v] != v:
            v = base[v]
            seen.append(v)
        return seen

    # the others: the order that agrees with the certain bases, else whether
    # it returns `this` (constructors do, destructors don't)
    roles: dict[int, Role] = {}
    how: dict[int, str] = {}
    for f in writers_:
        if f in certain:
            roles[f], how[f] = certain[f], "certain"
            continue
        seq = list(dict.fromkeys(this_seq(f)))
        if len(seq) > 1 and seq[-1] in anc(seq[0], base_c):
            roles[f], how[f] = "dtor", "order"
        elif len(seq) > 1 and seq[0] in anc(seq[-1], base_c):
            roles[f], how[f] = "ctor", "order"
        else:
            roles[f], how[f] = ("ctor" if returns_this(f) else "dtor"), "returns"

    # --- 3. each writer's class and the chain of bases it shows
    own: dict[int, int] = {}  # writer -> its class's vtable
    why: defaultdict[int, list[str]] = defaultdict(list)  # vtable -> the evidence lines, for --explain
    parts: defaultdict[int, set[tuple[int, int]]] = defaultdict(set)
    ctors: defaultdict[int, set[int]] = defaultdict(set)
    dtors: defaultdict[int, set[int]] = defaultdict(set)
    base_votes = votes_from(roles)
    for f in writers_:
        role = roles[f]
        seq = this_seq(f)
        ch = chain_of(seq, role)
        own[f] = ch[0]
        (dtors if role == "dtor" else ctors)[ch[0]].add(f)
        for v_ in ch:
            why[v_].append(f"{h(f)} {role} ({how[f]}) stores [this+0] " + " -> ".join(h(x) for x in seq))
        if role == "ctor":
            for e in events[f]:
                if e[1] == "store" and e[2][3] and e[2][1] > 0:
                    parts[ch[0]].add((e[2][2], e[2][1]))
    for site, size, seq in new_chains:
        ch = chain_of(seq, "ctor")
        if size:
            sizes[ch[0]][size] += 1
        for v_ in ch:
            why[v_].append(f"{h(site)} new({size}) then stores " + " -> ".join(h(x) for x in seq))
    for site, size, c in new_ctor_calls:
        if size and c in own:
            sizes[own[c]][size] += 1
    # and back from every call to a constructor: `push N; call new` just before
    # (the walk forward from new gives up at the null check's branches)
    seen_sites = {site for site, _, _ in new_ctor_calls}
    for c in sorted(f for f, r in roles.items() if r == "ctor"):
        for ref in rm.getReferencesTo(sp.getAddress(c)):
            if not ref.getReferenceType().isCall():
                continue
            p = lst.getInstructionAt(ref.getFromAddress())
            for _ in range(14):
                p = p.getPrevious() if p is not None else None
                if p is None or p.getMnemonicString() == "CALL":
                    break
            if p is None or call_target(p) != op_new or p.getAddress().getOffset() in seen_sites:
                continue
            q = p.getPrevious()
            o = q.getOpObjects(0) if q is not None and q.getMnemonicString() == "PUSH" else []
            if len(o) == 1 and isinstance(o[0], Scalar):
                sizes[own[c]][o[0].getUnsignedValue()] += 1

    # calls on `this` to another class's ctor (before the own store) or dtor (after)
    for f in writers_:
        ev = events[f]
        is_dtor = roles[f] == "dtor"
        own_idx = [k for k, e in enumerate(ev) if e[1] == "store" and e[2][1] == 0 and e[2][3] and e[2][2] == own[f]]
        if not own_idx:
            continue
        pivot = own_idx[0] if not is_dtor else own_idx[-1]
        for k, e in enumerate(ev):
            if e[1] != "call" or not e[2][1] or e[2][0] not in own:
                continue
            g = e[2][0]
            if own[g] == own[f]:
                continue
            if not is_dtor and k < pivot and roles[g] == "ctor":
                base_votes[own[f]][own[g]] += 1
                why[own[f]].append(f"{h(f)} ctor calls ctor {h(g)} of {h(own[g])} on this first")
            if is_dtor and k > pivot and roles[g] == "dtor":
                base_votes[own[f]][own[g]] += 1
                why[own[f]].append(f"{h(f)} dtor calls dtor {h(g)} of {h(own[g])} on this after")

    base, conflicts = resolve(base_votes)

    # --- 4. rows
    rows: list[Row] = []
    for vt in vtables:
        slots = cand[vt]
        b = base.get(vt)
        new = len(slots)
        if b is not None and b in cand:
            bs = cand[b]
            new = sum(1 for i, s in enumerate(slots) if i >= len(bs) or bs[i] != s)
        size = sizes[vt].most_common(1)[0][0] if sizes[vt] else None
        dels = sorted(s for s in deleting if s in slots)
        rows.append({
            "vtable": h(vt),
            "base": (h(b) + ("?" if vt in conflicts else "")) if b is not None else "-",
            "slots": str(len(slots)),
            "new": str(new),
            "size": f"{size:#x}" if size else "-",
            "ctors": ",".join(h(x) for x in sorted(ctors[vt])) or "-",
            "dtor": ",".join(h(x) for x in sorted(dtors[vt])) or "-",
            "deleting": ",".join(h(x) for x in dels) or "-",
            "parts": ",".join(f"{h(p)}@+{d:x}" for p, d in sorted(parts[vt], key=lambda x: (x[1], x[0]))) or "-",
        })
    info = Info(why=why, candidates=len(cand), vtables=len(vtables), rejected=rejected, op_new=op_new,
                op_delete=op_delete, deleting=len(deleting), conflicts=conflicts, base=base)
    return rows, info


def read_existing() -> dict[str, tuple[str, str]]:
    keep: dict[str, tuple[str, str]] = {}
    if OUT.exists():
        for line in OUT.read_text().splitlines():
            if not line or line.startswith("#") or line.startswith("vtable\t"):
                continue
            c = line.split("\t")
            if len(c) == len(COLUMNS):
                keep[c[0]] = (c[1], c[-1])
    return keep


def render(rows: list[Row], keep: dict[str, tuple[str, str]]) -> str:
    out = [HEADER.rstrip("\n"), "\t".join(COLUMNS)]
    for r in rows:
        name, ev = keep.get(r["vtable"], (f"Class_{r['vtable']}", "-"))
        r = dict(r, name=name, evidence=ev)
        out.append("\t".join(r[c] for c in COLUMNS))
    return "\n".join(out) + "\n"


def stats(rows: list[Row], info: Info) -> list[str]:
    by = {r["vtable"]: r for r in rows}
    depth: dict[str, int] = {}

    def d(v: str, seen: tuple[str, ...] = ()) -> int:
        if v in depth:
            return depth[v]
        b = by[v]["base"].rstrip("?")
        depth[v] = 0 if b == "-" or b not in by or b in seen else 1 + d(b, seen + (v,))
        return depth[v]

    for v in by:
        d(v)
    roots = [v for v in by if by[v]["base"] == "-"]
    children = Counter(by[v]["base"].rstrip("?") for v in by if by[v]["base"] != "-")
    lines = [
        f"candidates {info['candidates']}, vtables {info['vtables']} "
        f"(rejected {len(info['rejected'])}: never stored into an object)",
        f"operator new {h(info['op_new']) if info['op_new'] else '?'}, "
        f"operator delete {h(info['op_delete']) if info['op_delete'] else '?'}, "
        f"scalar deleting destructors {info['deleting']}",
        f"roots {len(roots)}, with a base {len(by) - len(roots)}, deepest {max(depth.values(), default=0)}, "
        f"most children: " + ", ".join(f"{k} ({n})" for k, n in children.most_common(5)),
        f"with constructors {sum(1 for r in rows if r['ctors'] != '-')}, "
        f"with a destructor {sum(1 for r in rows if r['dtor'] != '-')}, "
        f"with a size {sum(1 for r in rows if r['size'] != '-')}, "
        f"base votes in conflict {len(info['conflicts'])}",
    ]
    return lines


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--stats", action="store_true", help="print the counts and the conflicts")
    ap.add_argument("--explain", metavar="VTABLE", help="the evidence for one class")
    args = ap.parse_args()
    with genv.Program() as prog:
        rows, info = analyse(prog)
    if args.explain:
        for line in info["why"].get(int(args.explain, 16), ["nothing stores it at [this+0]"]):
            print(line)
        return 0
    keep = read_existing()
    text = render(rows, keep)
    if args.check:
        if not OUT.exists() or OUT.read_text() != text:
            print(f"classes: {OUT.relative_to(ROOT)} doesn't agree with the project: run make classes", file=sys.stderr)
            return 1
        print("classes: ok")
        return 0
    OUT.write_text(text)
    for line in stats(rows, info):
        print("classes:", line)
    if args.stats:
        for vt, votes in sorted(info["conflicts"].items()):
            print(f"classes: base conflict {h(vt)}: " + ", ".join(f"{h(b)} x{n}" for b, n in votes.most_common()))
    print(f"classes: wrote {OUT.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
