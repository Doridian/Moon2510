#!/usr/bin/env python3
"""The RegisterGoal_* natives, ours beside the original's, one family of 126
that differ in their arguments' types alone (make goal-check).

equivcheck reaches little of most of them: what they format goes through
strings it doesn't make up. Here both codes run in an emulator on the same
made-up missions and arguments, and what they call is answered here: the
strings' functions, the formatting, the goals' array, the report. What's
compared: each call with what its arguments hold, in order, what's left of
every string, the mission and its goals, and the registers a caller keeps.

  goalcheck.py [--runs N] [-v] [NAME...]      by default 400 runs of each
"""
from __future__ import annotations

import argparse
import os
import random
import re
import struct
import sys
from typing import TYPE_CHECKING

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import equivcheck  # noqa: E402
import game  # noqa: E402
import names  # noqa: E402
import hook  # noqa: E402

if TYPE_CHECKING:
    from unicorn import Uc

OBJ = "natives_goals.obj"
STACK, HEAP, STOP = 0x10000000, 0x40000000, 0x60000000
HEAP_SIZE = 0x20000
M32 = 0xFFFFFFFF
HEADER = 12                     # a string's: uses, room, length
MISSION, GOALS, GOAL_COUNT = 0x80, 0x54, 0x58
# What they call: the name or the original's address, and the arguments it pops
FORMAT, NUMBER, REPORT, FREE = 0x716520, 0x736E3C, 0x6E44C0, 0x735D24
MAKE, ROOM, NARROW, GROW = 0x715FF0, 0x7160C0, 0x717CD0, 0x5C11A0
LENGTH = 0x7461F0               # lstrlenW's import
EMPTY = 0x77ADE0                # the empty string all share
POPS = {FORMAT: 0, NUMBER: 0, REPORT: 0, FREE: 0, MAKE: 4, ROOM: 4, NARROW: 4, GROW: 12}


class Stuck(Exception):
    pass


def types_of(source: str) -> dict[str, str]:
    """{name: its arguments after the format: n(umber) or t(ext)}"""
    out = {}
    for name, args in re.findall(r"(RegisterGoal_\d+)\(([^)]*)\)", source):
        out[name] = "".join("n" if re.match(r"\s*int ", a) else "t" for a in args.split(",")[3:])
    return out


class Machine:
    def __init__(self, orig: equivcheck.Original, name: str, loaded: equivcheck.Loaded | None, seed: int) -> None:
        import unicorn
        from unicorn import x86_const as x
        self.x, self.orig, self.fill = x, orig, seed * 37 & 0xFF
        self.entry = loaded.entry if loaded else orig.named[name]
        self.uc = uc = unicorn.Uc(unicorn.UC_ARCH_X86, unicorn.UC_MODE_32)
        code = loaded.code if loaded else [(self.entry, orig.read(self.entry, orig.exe.sizes[self.entry]))]
        lo, hi = game.THIS.image
        uc.mem_map(lo, hi - lo + 0xFFF & ~0xFFF)
        self.spans: list[tuple[int, int]] = []
        for at, data in code:
            for p in range(at & ~0xFFF, at + len(data), 0x1000):
                if not lo <= p < hi:
                    try:
                        uc.mem_map(p, 0x1000)
                    except unicorn.UcError:
                        pass            # two sections on one page
            uc.mem_write(at, data)
            self.spans.append((at, at + len(data)))
        uc.mem_map(STACK, 0x20000)
        uc.mem_write(STACK, bytes([self.fill]) * 0x20000)
        uc.mem_map(HEAP, HEAP_SIZE)
        uc.mem_map(STOP, 0x1000)
        self.next = HEAP
        self.events: list[tuple[object, ...]] = []
        self.blocks: set[int] = set()
        self.error = ""
        uc.mem_write(LENGTH, struct.pack("<I", STOP + 0x10))
        uc.hook_add(unicorn.UC_HOOK_CODE, self.step)
        uc.hook_add(unicorn.UC_HOOK_BLOCK, lambda uc, at, size, _: self.blocks.add(at))

    # memory: blocks one after the other, numbered the same on both sides
    def dword(self, at: int) -> int:
        return struct.unpack("<I", bytes(self.uc.mem_read(at, 4)))[0]

    def put(self, at: int, *values: int) -> None:
        self.uc.mem_write(at, struct.pack(f"<{len(values)}I", *(v & M32 for v in values)))

    def give(self, data: bytes, room: int = 0) -> int:
        at, size = self.next, max(len(data), room)
        self.next += size + 0x1F & ~0xF
        if self.next > HEAP + HEAP_SIZE:
            raise Stuck("no memory left")
        self.uc.mem_write(at, data + bytes([self.fill ^ 0x55]) * (size - len(data)))
        return at

    def string(self, chars: str, uses: int = 1, room: int = 0, wide: bool = True) -> int:
        data = (chars + "\0").encode("utf-16-le" if wide else "latin-1", "replace")
        room = max(room, len(chars))
        return self.give(struct.pack("<3I", uses, room, len(chars)) + data, HEADER + (room + 1) * (2 if wide else 1))

    def chars(self, at: int, wide: bool = True) -> str:
        """The characters at an address, up to their 0."""
        step, out = 2 if wide else 1, b""
        while (c := bytes(self.uc.mem_read(at, step))) != bytes(step):
            out += c
            at += step
            if len(out) > 400:
                raise Stuck("a text without an end")
        return out.decode("utf-16-le" if wide else "latin-1", "replace")

    # what's called
    def step(self, uc: Uc, at: int, size: int, _: object) -> None:
        try:
            if at == STOP:
                uc.emu_stop()
            elif at == STOP + 0x10:
                self.answer(LENGTH)
            elif at in POPS:
                self.answer(at)
            elif not any(a <= at < b for a, b in self.spans):
                raise Stuck(f"goes to {at:08x}")
        except Exception as e:                  # none may leave through the emulator
            self.error = f"{type(e).__name__}: {e}"
            uc.emu_stop()

    def answer(self, what: int) -> None:
        x, uc = self.x, self.uc
        esp, this = uc.reg_read(x.UC_X86_REG_ESP), uc.reg_read(x.UC_X86_REG_ECX)
        assert isinstance(esp, int) and isinstance(this, int)

        def arg(i: int) -> int:
            return self.dword(esp + 4 + 4 * i)
        result, pops = 0, POPS.get(what, 4)
        if what == LENGTH:
            text = self.chars(arg(0))
            result = len(text)
            self.events.append(("length", text))
        elif what == NUMBER:
            value = arg(0) - (arg(0) >> 31 << 32)
            if arg(2) != 10:
                raise Stuck("a number not in decimal")
            uc.mem_write(arg(1), (str(value) + "\0").encode("utf-16-le"))
            result = arg(1)
            self.events.append(("number", value))
        elif what == FORMAT:
            old = self.dword(arg(0))
            texts, i = [self.chars(arg(1), wide=False)], 2
            while arg(i):
                texts.append(self.chars(arg(i)))
                i += 1
            self.events.append(("format", old, self.dword(old), *texts))
            self.put(old, self.dword(old) - 1)
            self.put(arg(0), self.string(self.formatted, self.uses, wide=True))
        elif what == MAKE:
            self.events.append(("make", arg(0)))
            made = self.string("", 1, arg(0))
            self.put(this, made)
            result = this
        elif what == ROOM:
            old = self.dword(this)
            self.events.append(("room", old, arg(0)))
            text = self.chars(old + HEADER)
            self.put(old, self.dword(old) - 1)
            self.put(this, self.string(text, 1, arg(0)))
            result = this
        elif what == NARROW:
            text = self.chars(self.dword(this) + HEADER)
            self.events.append(("narrow", text))
            self.put(arg(0), self.string(text, self.narrow_uses, wide=False))
            result = arg(0)
        elif what == GROW:
            count, was, goals = arg(0), self.dword(this + 8), self.dword(this + 4)
            self.events.append(("grow", this, count, arg(1), arg(2)))
            if not 0 <= count < 0x100:
                raise Stuck(f"an array of {count}")
            if count != was:
                kept = bytes(uc.mem_read(goals, min(count, was) * 12))
                new = self.give(kept, count * 12)
                for i in range(was, count):
                    self.put(new + 12 * i, 0)   # the text's constructor; the rest is unset
                self.put(this + 4, new, count)
        elif what == REPORT:
            self.events.append(("report", arg(0), arg(1), arg(2), self.chars(arg(3), wide=False)))
        elif what == FREE:
            self.events.append(("free", arg(0), self.dword(arg(0))))
        back = self.dword(esp)
        for reg, value in ((x.UC_X86_REG_EAX, result), (x.UC_X86_REG_ECX, 0xCCCCCCCC),
                           (x.UC_X86_REG_EDX, 0xCCCCCCCC), (x.UC_X86_REG_ESP, esp + 4 + pops),
                           (x.UC_X86_REG_EIP, back)):
            uc.reg_write(reg, value)

    def run(self, r: random.Random, types: str) -> dict[str, object]:
        """One made-up call: r has to be as it was for the other side."""
        x, uc = self.x, self.uc

        def text() -> str:
            return "".join(r.choice("abc Жé") for _ in range(r.choice((0, 1, 2, 3, 7, 30))))
        self.formatted, self.uses, self.narrow_uses = text(), r.choice((1, 1, 2)), r.choice((1, 1, 2))
        self.put(EMPTY, self.string("", r.choice((1, 5))))
        count = r.choice((0, 0, 1, 3, 6))
        goals = b""
        for _ in range(count):
            # none, its own (with room or not), or one that others use
            old = 0 if r.random() < 0.3 else self.string(text(), r.choice((1, 1, 2)), r.choice((0, 0, 8, 40)))
            goals += struct.pack("<3I", old, r.getrandbits(32), r.getrandbits(32))
        mission = 0 if r.random() < 0.15 else self.give(r.randbytes(MISSION))
        array = self.give(goals)
        if mission:
            self.put(mission + GOALS, array, count)
        goal = r.choice((-1, -5, 0, 0, 1, 2, 5, 6, 9))
        args = [mission, goal, 0 if r.random() < 0.05 else self.give(b"a format\0")]
        for t in types:
            value = r.choice((0, 1, -1, 12, -2**31, 2**31 - 1, r.randrange(-10**6, 10**6)))
            args.append(value if t == "n" else self.give((text() + "\0").encode("utf-16-le")))
        esp = STACK + 0x1F000
        self.put(esp, STOP, *args)
        kept = (x.UC_X86_REG_EBX, x.UC_X86_REG_ESI, x.UC_X86_REG_EDI, x.UC_X86_REG_EBP)
        for i, reg in enumerate(kept):
            uc.reg_write(reg, 0x71000001 + i)
        uc.reg_write(x.UC_X86_REG_ESP, esp)
        try:
            uc.emu_start(self.entry, 0xFFFFFFFF, count=200000)
        except Exception as e:                  # unicorn's: a wild read or write
            self.error = self.error or str(e)
        if not self.error and uc.reg_read(x.UC_X86_REG_EIP) != STOP:
            self.error = "doesn't end"
        return {"error": self.error, "calls": self.events, "heap": bytes(uc.mem_read(HEAP, HEAP_SIZE)),
                "stack": uc.reg_read(x.UC_X86_REG_ESP) - esp,
                "kept": [uc.reg_read(k) for k in kept]}


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("name", nargs="*", type=names.old)
    ap.add_argument("--runs", type=int, default=400)
    ap.add_argument("-v", "--verbose", action="store_true")
    args = ap.parse_args()
    if game.THIS is game.FIRST:
        raise SystemExit("goalcheck: MOON_GAME=lostsouls: its addresses are Lost Souls'")
    orig = equivcheck.Original()
    types = types_of(names.source(game.ROOT / "src" / OBJ.replace(".obj", ".cpp")))
    bad = stopped = 0
    least = (1.0, "")
    for name in args.name or types:
        loaded = equivcheck.Loaded(orig, hook.OBJ / "src" / OBJ, name)
        seen: set[int] = set()
        said = ""
        for n in range(args.runs):
            sides = [Machine(orig, name, which, n) for which in (None, loaded)]
            a, b = (m.run(random.Random(f"{name} {n}"), types[name]) for m in sides)
            seen |= sides[0].blocks
            if a["error"]:
                stopped += 1
                said = said or f"run {n}: the original stops: {a['error']}"
            elif a != b:
                bad += 1
                what = [k for k in a if a[k] != b[k]]
                first = next((f": {p} for {q}" for p, q in zip(b["calls"], a["calls"]) if p != q), "") \
                    if isinstance(a["calls"], list) and isinstance(b["calls"], list) else ""
                said = f"run {n}: ours differs in {', '.join(what)}{first} {b['error']}"
                break
        leaders = set(orig.flow(orig.named[name]).leaders)
        part = len(leaders & seen) / len(leaders)
        least = min(least, (part, name))
        if said or args.verbose:
            print(f"goalcheck: {name}: {len(leaders & seen)} of {len(leaders)} blocks; {said}"
                  + "; not run: " + " ".join(f"{b:08x}" for b in sorted(leaders - seen)))
    print(f"goalcheck: {len(args.name or types)} natives, {args.runs} runs each: {bad} differ, "
          f"{stopped} runs stopped in the original; the least of the blocks run {least[0]:.0%} ({least[1]})")
    return 1 if bad or stopped else 0


if __name__ == "__main__":
    sys.exit(main())
