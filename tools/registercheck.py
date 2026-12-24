#!/usr/bin/env python3
"""ScriptNatives_RegisterAll, ours beside the original's: the same calls with
the same arguments in the same order (make register-check).

It's one straight run of some 5,000 calls (docs/SCRIPTS.md, "Registration"),
too long for equivcheck's search, and it has nothing to search: it takes no
argument, and only a failed allocation would send it another way. So both
codes run in an emulator with every callee answered here: the allocator gives
a new block each time, the others give back the object they're called on, as
the originals do. They run again with every allocation failing, with every
second one and with the ones between, which takes both through what's done
then. What's compared, in order: each callee, the object
and the arguments (an allocation by its number, a text by its characters, a
local's address by what it holds), and each write to the game's globals.

  --list      the original's calls, one a line
"""
from __future__ import annotations

import argparse
import os
import struct
import sys
from collections.abc import Callable
from typing import TYPE_CHECKING

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import emu  # noqa: E402
import equivcheck  # noqa: E402
import fcompare  # noqa: E402
import game  # noqa: E402
import hook  # noqa: E402

if TYPE_CHECKING:
    from unicorn import Uc

NAME = "ScriptNatives_RegisterAll"
OBJ = "scriptregister.obj"
ALLOCATE = "FUN_006f32e0"
SET_SIZE = "FUN_0063b4f0"       # the array's: its size is written, as the callers read it
# The constructors that take a 0-terminated list: the caller pops, as many as it pushed
LISTS = {"FUN_006cdba0": 2, "FUN_006d1010": 2, "FUN_006d13b0": 4}
# The other callees, thiscall, with the arguments they pop
CALLEES = {"FUN_006d0250": 1, "FUN_006ed670": 2, "FUN_006ee9c0": 2, "LS_007050b0": 1,
           "FUN_006ee630": 1, "FUN_006ee6e0": 1, "FUN_006ee790": 1, "LS_007051c0": 1,
           "LS_007051d0": 0, "LS_007051e0": 0, "FUN_00462c20": 0, "FUN_006cde90": 0,
           SET_SIZE: 3}
STACK, HEAP, ELEMENTS, STOP = 0x10000000, 0x40000000, 0x50000000, 0x60000000
BLOCK = 0x100                   # the room for each block given: more than any asks for

Event = tuple[object, ...]

# Which allocations fail, by number, in each run
FAILING: dict[str, Callable[[int], bool]] = {
    "no allocation failing": lambda i: False, "every allocation failing": lambda i: True,
    "every second failing": lambda i: i % 2 == 0, "the others failing": lambda i: i % 2 == 1}


def page(address: int) -> int:
    return address & ~0xFFF


def run(entry: int, code: list[tuple[int, bytes]], orig: equivcheck.Original,
        addresses: dict[int, str], fails: Callable[[int], bool]) -> list[Event]:
    import unicorn
    from unicorn import x86_const as x

    uc = unicorn.Uc(unicorn.UC_ARCH_X86, unicorn.UC_MODE_32)
    lo, hi = game.THIS.image
    uc.mem_map(lo, page(hi - lo + 0xFFF))
    for at, data in code:
        start, end = page(at), page(at + len(data) + 0xFFF)
        for p in range(start, end, 0x1000):
            if not lo <= p < hi:
                try:
                    uc.mem_map(p, 0x1000)
                except unicorn.UcError:
                    pass                # two sections on one page
        uc.mem_write(at, data)
    uc.mem_map(STACK, 0x100000)
    uc.mem_map(HEAP, 0x1000000)
    uc.mem_map(ELEMENTS, 0x10000)
    uc.mem_map(STOP, 0x1000)
    events: list[Event] = []
    blocks = 0

    def dword(at: int) -> int:
        return struct.unpack("<I", bytes(uc.mem_read(at, 4)))[0]

    def shown(v: int) -> object:
        """A value as it can be compared between the two."""
        if HEAP <= v < HEAP + 0x1000000:
            return f"block {(v - HEAP) // BLOCK}+{v % BLOCK:x}"
        if STACK <= v < STACK + 0x100000:
            return ("a local with", shown(dword(v)))
        if v in addresses:
            return addresses[v]
        for at, data in code:
            if at <= v < at + len(data) and at != entry:
                return ("text", data[v - at:].split(b"\0")[0])
        if lo <= v < hi and orig.text[1] <= v:
            raw = orig.read(v, 64).split(b"\0")[0]
            if v in orig.exe.sizes or not all(0x20 <= c < 0x7F for c in raw):
                return f"{v:08x}"
            return ("text", raw) if not uc.mem_read(v, 1)[0] or raw else f"{v:08x}"
        return f"{v:x}"

    def step(uc: Uc, at: int, size: int, _: object) -> None:
        nonlocal blocks
        if bytes(uc.mem_read(at, 1)) != b"\xE8":
            return
        target = (at + 5 + dword(at + 1)) & emu.M32
        name = addresses.get(target)
        esp, ecx = uc.reg_read(x.UC_X86_REG_ESP), uc.reg_read(x.UC_X86_REG_ECX)
        assert isinstance(esp, int) and isinstance(ecx, int)
        popped = 0
        if name == ALLOCATE:
            result = 0 if fails(blocks) else HEAP + blocks * BLOCK
            blocks += 1
            events.append((name, shown(result), dword(esp)))
        elif name in LISTS:
            args = [dword(esp + 4 * i) for i in range(LISTS[name] + 1)]
            while args[-1]:
                args.append(dword(esp + 4 * len(args)))
            result = args[0]
            events.append((name, *map(shown, args)))
        elif name in CALLEES:
            popped = CALLEES[name]
            args = [dword(esp + 4 * i) for i in range(popped)]
            result = ecx
            events.append((name, shown(ecx), *map(shown, args)))
            if name == SET_SIZE:
                uc.mem_write(ecx + 8, struct.pack("<I", args[0]))
        else:
            raise SystemExit(f"registercheck: an unexpected call at {at:08x}: {name or f'{target:08x}'}")
        for reg, value in ((x.UC_X86_REG_EAX, result), (x.UC_X86_REG_ECX, 0xCCCCCCCC),
                           (x.UC_X86_REG_EDX, 0xCCCCCCCC), (x.UC_X86_REG_ESP, esp + 4 * popped),
                           (x.UC_X86_REG_EIP, at + 5)):
            uc.reg_write(reg, value)

    def write(uc: Uc, access: int, at: int, size: int, value: int, _: object) -> None:
        if not STACK <= at < STACK + 0x100000:
            events.append(("write", shown(at) if at >= HEAP else f"{at:08x}", size, shown(value & emu.M32)))

    types = game.named("DAT_00a66cf8")
    assert types is not None
    uc.mem_write(types + 4, struct.pack("<I", ELEMENTS))
    uc.hook_add(unicorn.UC_HOOK_CODE, step)
    uc.hook_add(unicorn.UC_HOOK_MEM_WRITE, write)
    esp = STACK + 0xF0000
    uc.mem_write(esp, struct.pack("<I", STOP))
    uc.reg_write(x.UC_X86_REG_ESP, esp)
    uc.reg_write(x.UC_X86_REG_EBP, esp + 0x100)
    uc.emu_start(entry, STOP)
    if uc.reg_read(x.UC_X86_REG_ESP) != esp + 4:
        raise SystemExit("registercheck: the stack isn't as it was")
    return events


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--list", action="store_true")
    args = ap.parse_args()
    orig = equivcheck.Original()
    entry = orig.named[NAME]
    addresses: dict[int, str] = {}
    named: Callable[[str], int | None] = game.named
    for name in (ALLOCATE, *LISTS, *CALLEES):
        at = named(name)
        if at is None:
            raise SystemExit(f"registercheck: no address for {name} (config/{game.NAME}/pairs.tsv)")
        addresses[at] = name
    lo, hi = orig.text
    code = [(entry, orig.read(entry, orig.exe.sizes[entry]))]
    if args.list:
        for e in run(entry, code, orig, addresses, FAILING["no allocation failing"]):
            print(*e)
        return 0
    loaded = equivcheck.Loaded(orig, hook.OBJ / "src" / OBJ, NAME)
    for which, fails in FAILING.items():
        theirs = run(entry, code, orig, addresses, fails)
        ours = run(loaded.entry, loaded.code, orig, addresses, fails)
        calls = sum(e[0] != "write" for e in theirs)
        natives = sum(e[0] == "FUN_006d13b0" for e in theirs)
        for i, (a, b) in enumerate(zip(theirs, ours)):
            if a != b:
                print(f"registercheck: with {which}, number {i} differs:\n  the original's {a}\n  ours           {b}")
                return 1
        if len(theirs) != len(ours):
            print(f"registercheck: with {which}, {len(theirs)} calls and writes in the original, {len(ours)} in ours")
            return 1
        print(f"registercheck: with {which}, the same {calls} calls ({natives} natives) "
              f"and {len(theirs) - calls} writes, in order")
    return 0


if __name__ == "__main__":
    sys.exit(main())
