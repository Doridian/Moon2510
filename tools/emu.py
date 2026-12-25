#!/usr/bin/env python3
"""The emulated world tools/equivcheck.py runs a function in, twice: the
original's and ours, in Unicorn (x86-32), from the same state.

Nothing of the game's memory exists beforehand. A cell (4 bytes) that's read
for the first time gets a value from the input's seed, the same for both
sides because it depends on the cell only. What a cell holds (a pointer, a
code address, a float, a number) is learned from what the original does with
it, and kept in the function's Layout by the path to the cell (this+0x28,
then +0x4), so the next inputs start right. A pointer points at an object of
its own, filled the same way. Calls aren't run: each takes its arguments off
the stack and returns a value from the seed, the same for the same callee's
same call (its first, its second: Side.which), however many calls of others
one side has before it or has inline. The callees in Side.real do run, as the
original's code.
"""
from __future__ import annotations

import gc
import re
import os
import struct
from collections.abc import Callable, Iterable
from dataclasses import dataclass, field

import unicorn
from capstone import x86
from unicorn import x86_const as ux

import game
import x86flow

M32 = 0xFFFFFFFF
Key = tuple[int, int, int]      # what an input's value is of: (CELL, address, which call), (RET, which call, 0), ...
CELL, RET, MADE, REG = range(4)
Kind = tuple[int, int]          # a cell by path: (shape, offset)
HIGH = 15                       # what a call returns in edx, the upper half of 64 bits (Layout.target_shape's what)

IMAGE = (game.THIS.image[0], game.THIS.image[1] + 0xFFFF & ~0xFFFF)
HEAP = (0x21000000, 0x2D000000)
OURS = (0x2D300000, 0x2D500000)
STUBS = (0x2E500000, 0x2E700000)
STACK = (0x2F300000, 0x2F400000)
MADE_UP = (HEAP[0], 0x30000000)     # no plain number is made in here
SLOT, SLOT_BASE = 0x2000, 0x400
TOP = STACK[0] + 0xC0000        # esp at entry: the return address
FRAME = (STACK[0], TOP + 0x1000)
RETURN = STUBS[0]               # where the function returns to
IMPORTS = STUBS[0] + 0x1000
CHAIN = 0xFFFFFFFF                      # fs:[0] on entry
CODES = STUBS[0] + 0x10000
SCRATCH = STACK[0] + 0x100      # for loading and storing st0
ITSELF = STUBS[0] + 0x800       # a function's calls to itself, stood in for as the others
CODE_FLD = STUBS[0] + 0x100
CODE_FSTP = STUBS[0] + 0x110
# imports that only compute, run as code of ours that does the same: __stdcall,
# the length, 0 for a null pointer. (mov ecx, [esp+4]; xor eax, eax; test ecx, ecx;
# jz end; next: cmp [ecx+eax(*2)], 0; jz end; inc eax; jmp next; end: ret 4)
COMPUTED = {"lstrlenA": (STUBS[0] + 0x200, bytes.fromhex("8b4c240433c085c97409803c0100740340ebf7c20400")),
            "lstrlenW": (STUBS[0] + 0x220, bytes.fromhex("8b4c240433c085c9740a66833c4100740340ebf6c20400"))}

UNKNOWN, POINTER, CODE, FLOAT = range(4)
# shapes made beforehand
GLOBAL, ARGS, REGS, RETS, PRESET = 0, 1, 2, 3, 4

# how long a run may be before it counts as endless: blocks, reads and writes,
# cells made; and for a function none of whose runs ended by then
SHORT, LONG = (4000, 15000, 2500), (20000, 60000, 6000)


def mix(*xs: int) -> int:
    """32 well-mixed bits from numbers, the same in every run."""
    h = 0x9E3779B97F4A7C15
    for x in xs:
        h = ((h ^ (x & 0xFFFFFFFFFFFFFFFF)) * 0xBF58476D1CE4E5B9) & 0xFFFFFFFFFFFFFFFF
        h ^= h >> 29
    h = (h * 0x94D049BB133111EB) & 0xFFFFFFFFFFFFFFFF
    return (h ^ h >> 32) & M32


def in_frame(v: int) -> bool:
    return FRAME[0] <= v < FRAME[1]


@dataclass
class Hint:
    """Values a cell is to have (config/equivcheck.tsv)."""
    path: re.Pattern[str]
    values: list[str]       # numbers in hex; |BITS: with those set; @PATH: what's in another cell
    always: bool = False    # in every run, not four of five, whatever the search tries: it never has another


@dataclass
class Hints:
    """What config/equivcheck.tsv says of one function."""
    cells: list[Hint] = field(default_factory=list)
    # by call target, an import by its name, a virtual one by its path: (argument, -1 ecx, None an address; + this; values)
    outputs: dict[int | str, list[tuple[int | None, int, list[int]]]] = field(default_factory=dict)
    unread: dict[int | str, set[tuple[int | None, int]]] = field(default_factory=dict)
    # by call target, a virtual one by its path: {argument: how many bytes there are where it points}
    sizes: dict[int | str, dict[int, int]] = field(default_factory=dict)
    run: set[int] = field(default_factory=set)      # callees to run themselves
    times: int = 0      # so many times the blocks, reads and cells a run may have at most
    # callees (addresses, or a virtual one's path) that return where they were told to write to ("hidden")
    returns: dict[int | str, str] = field(default_factory=dict)


class Layout:
    """What's known of a function's cells, over all its inputs."""

    def __init__(self) -> None:
        self.shapes: dict[Kind, int] = {}
        self.names: list[str] = ["", "arg", "", "ret"]
        self.kinds: dict[Kind, int] = {}
        self.objects: dict[Key, int] = {}
        self.slots: list[int] = []            # shape by heap slot
        self.firsts: list[int] = []           # and the first slot of the object it's in
        self.rooms: dict[int, int] = {}       # shape: how many slots its objects take, if more than one
        self.moved: dict[int, int] = {}       # an object that was too small: the one in its place
        self.grown: int | None = None         # a shape just found too small
        self.codes: dict[Kind, int] = {}
        self.code_kinds: list[Kind] = []
        self.constants: list[int] = [0]
        self.seen: set[Kind] = set()
        self.limits = SHORT
        self.hints: list[Hint] = []
        self.stub_names: dict[int, str] = {}  # the imports' stubs
        # by call target: (argument, -1 ecx, None an address; + this; values)
        self.outputs: dict[int, list[tuple[int | None, int, list[int]]]] = {}
        # of those, by call target, the ones the callee is said not to read before it writes them
        self.unread: dict[int, set[tuple[int | None, int]]] = {}
        # both of virtual ones, by their paths: (what the path has to match, the outputs, those that aren't read)
        self.virtual: list[tuple[re.Pattern[str], list[tuple[int | None, int, list[int]]], set[tuple[int | None, int]]]] = []
        self.met: set[int] = set()              # the made-up targets already looked up there
        self.hinted: dict[Kind, Hint | None] = {}
        self.steady: set[tuple[Kind, int]] = set()      # cells that calls to a target aren't to change

    def hint(self, kind: Kind) -> Hint | None:
        if kind not in self.hinted:
            name = self.path(kind)
            self.hinted[kind] = next((h for h in self.hints if h.path.fullmatch(name)), None)
        return self.hinted[kind]

    def forget(self) -> None:
        """Take back the objects made so far, for inputs that start anew."""
        self.objects.clear()
        self.slots.clear()
        self.firsts.clear()
        self.moved.clear()

    def shape(self, kind: Kind) -> int:
        s = self.shapes.get(kind)
        if s is None:
            s = self.shapes[kind] = len(self.names)
            self.names.append(self.path(kind))
        return s

    def target_shape(self, target: int, what: int) -> int:
        """The shape of what a call to target returns (what 0) or writes
        where its argument number what - 2 points."""
        return self.shape((RETS, target * 16 + what))

    def look_up(self, target: int) -> None:
        """Before outputs and unread are asked for a virtual method: what the hints say of its path."""
        k = (target - CODES) // 16
        if not self.virtual or target in self.met or not 0 <= k < len(self.code_kinds):
            return
        self.met.add(target)
        path = self.path(self.code_kinds[k])
        for pattern, outputs, unread in self.virtual:
            if pattern.fullmatch(path):
                self.outputs.setdefault(target, []).extend(outputs)
                self.unread.setdefault(target, set()).update(unread)

    def path(self, kind: Kind) -> str:
        shape, off = kind
        if shape == GLOBAL:
            return f"[{off:08x}]"
        if shape == ARGS:
            return f"arg{off}"
        if shape == REGS:
            return ("ecx", "edx")[off]
        if shape == RETS:
            what, k = off % 16, (off // 16 - CODES) // 16
            # a call by a pointer: where the pointer is, not the stub made up for it
            target = self.path(self.code_kinds[k]) if 0 <= k < len(self.code_kinds) else \
                self.stub_names.get(off // 16, f"{off // 16:08x}")
            return f"{target}()" + (".high" if what == HIGH else f".out{what - 2}" if what else "")
        return f"[{self.names[shape]}{'+' if off >= 0 else '-'}{abs(off):x}]"

    def kind_of(self, addr: int) -> Kind:
        """The cell at an address, by path."""
        if addr >= HEAP[0]:
            slot = (addr - HEAP[0]) // SLOT
            if slot < len(self.slots):
                return self.slots[slot], addr - (HEAP[0] + self.firsts[slot] * SLOT + SLOT_BASE)
            raise Wild(addr)
        if in_frame(addr):
            return ARGS, (addr - TOP - 4) // 4
        return GLOBAL, addr

    def object(self, key: Key, kind: Kind) -> int:
        a = self.objects.get(key)
        if a is None:
            a = self._made(key, self.shape(kind))
        return a

    def _made(self, key: Key, shape: int) -> int:
        n, first = self.rooms.get(shape, 1), len(self.slots)
        if first + n > (HEAP[1] - HEAP[0]) // SLOT:
            raise Limit("too many objects")
        self.slots += [shape] * n
        self.firsts += [first] * n
        a = self.objects[key] = HEAP[0] + first * SLOT + SLOT_BASE
        return a

    def reach_out(self, base: int, addr: int) -> None:
        """An instruction with a large offset of its own goes from a pointer to
        addr: the pointer's object has to be that large (at most 2 MB)."""
        slot = (base - HEAP[0]) // SLOT
        if not 0 <= slot < len(self.slots):
            return
        shape, first = self.slots[slot], self.firsts[slot]
        n = (addr + 0x100 - HEAP[0]) // SLOT - first + 1
        if self.rooms.get(shape, 1) < n <= 256:
            self.rooms[shape] = n
            self.grown = shape
            raise Wild(addr)

    def grow(self) -> None:
        """Move the objects of the shape found too small to where there's room."""
        shape, self.grown = self.grown, None
        for key, a in list(self.objects.items()):
            if self.slots[(a - HEAP[0]) // SLOT] == shape:
                self.moved[a] = self._made(key, shape)

    def object_at(self, addr: int) -> tuple[int, int]:
        """Where the object that addr is in starts and ends."""
        slot = (addr - HEAP[0]) // SLOT
        first = self.firsts[slot] if 0 <= slot < len(self.firsts) else slot
        n = self.rooms.get(self.slots[slot], 1) if 0 <= slot < len(self.slots) else 1
        return HEAP[0] + first * SLOT, HEAP[0] + (first + n) * SLOT

    def code(self, kind: Kind) -> int:
        a = self.codes.get(kind)
        if a is None:
            a = self.codes[kind] = CODES + 16 * len(self.codes)
            self.code_kinds.append(kind)
        return a


class Limit(Exception):
    pass


class Wild(Exception):
    """An access where nothing is."""

    def __init__(self, addr: int) -> None:
        super().__init__(addr)          # as it was made, so it can cross processes
        self.addr = addr

    def __str__(self) -> str:
        return f"{self.addr:08x}"


@dataclass
class Input:
    """One starting state: a seed, and the values that aren't the seed's."""
    seed: int
    set: dict[Key, int] = field(default_factory=dict)
    small: int = 1          # how much the numbers lean to small ones
    change: int = 0         # the calls change memory; another number, other cells
    clobber: bool = False   # the calls write where their arguments point into the frame
    junk: int = 1

    def but(self, **changes: object) -> Input:
        d: dict[str, object] = {**self.__dict__, "set": dict(self.set), **changes}
        return Input(**d)  # ty: ignore[invalid-argument-type]


FLOATS = [struct.unpack("<I", struct.pack("<f", f))[0]
          for f in (0.0, 1.0, -1.0, 0.5, 2.0, 100.0, -3.25, 0.001, 255.0, 1e6)]


class World:
    """An input's values, each made when first asked for."""

    def __init__(self, layout: Layout, image: Image, inp: Input) -> None:
        self.layout = layout
        self.image = image
        self.inp = inp
        self.values: dict[Key, int] = {}
        self.by_path: dict[str, int] = {}
        self.numbers = bool(os.environ.get("E2150_EQUIV_NUMBERS"))

    def kind(self, key: Key, path: Kind) -> int:
        return self.layout.kinds.get(path, UNKNOWN)

    def value(self, key: Key, path: Kind) -> int:
        v = self.values.get(key)
        if v is None:
            v = self.inp.set.get(key)
            if v is not None and self.layout.hints and (h := self.layout.hint(path)) and h.always:
                v = None                    # not steered away from it either
            if v in self.layout.moved:
                v = self.layout.moved[v]
            elif v is not None and STACK[0] <= v < STACK[1]:
                v &= 0xFFFFF            # only the function itself makes a pointer into its frame
            elif v is None:
                v = self.fresh(key, path)
                if self.layout.hints:
                    v = self.advised(key, path, v)
            elif not any(v + k in self.layout.constants for k in (-1, 0, 1)):
                v = self.not_code(v)
            if self.numbers and v & 0x7FFFFFFF > 0x7F800000:
                v = FLOATS[mix(self.inp.seed, 13, *key) % len(FLOATS)]      # -1 too: it can't be told from a NaN
            self.values[key] = v
            if self.layout.hints:
                self.by_path[self.layout.path(path)] = v
        return v

    def advised(self, key: Key, path: Kind, v: int) -> int:
        """v, or what a hint says instead, but for one seed in five
        (not for what's called: nothing is known of a function made up)."""
        h = self.layout.hint(path)
        if h is None or mix(self.inp.seed, 11) % 5 == 0 and not h.always \
                and not all(v[0] not in "@|" and self.image.text[0] <= int(v, 16) < self.image.text[1] for v in h.values):
            return v
        choice = h.values[mix(self.inp.seed, 12, *key) % len(h.values)]
        if choice.startswith("@"):
            return self.by_path.get(choice[1:], v)
        return v | int(choice[1:], 16) if choice.startswith("|") else int(choice, 16)

    def fresh(self, key: Key, path: Kind) -> int:
        kind = self.layout.kinds.get(path, UNKNOWN)
        r = mix(self.inp.seed, *key)
        if kind == CODE:
            return self.layout.code(path)
        if kind == POINTER:
            return 0 if r % 100 < 8 else self.layout.object(key, path)
        r, q = r % 1000, mix(r, 77)
        if kind == FLOAT:
            return FLOATS[q % len(FLOATS)]
        return self.number(r, q)

    def number(self, r: int, q: int) -> int:
        v = self._number(r, q)
        return v & 0xFFFFF if MADE_UP[0] <= v < MADE_UP[1] else self.not_code(v)

    def not_code(self, v: int) -> int:
        """v, or another number for an address in the code: called, it would
        run in the original, whose own code is there, not in ours, or be a
        function given what it doesn't take."""
        inside = self.image.text[0] <= v < self.image.text[1]
        return v & 0xFFFF if inside else v

    def _number(self, r: int, q: int) -> int:
        s = self.inp.small
        if s == 2:
            r = r * 6 // 10         # only the small ones
        elif s == 0:
            r = 250 + r * 75 // 100
        if r < 200:
            return 0
        if r < 330:
            return 1
        if r < 520:
            return 2 + q % 15
        c = self.layout.constants
        if r < 700:
            return (c[q % len(c)] + (q >> 16) % 3 - 1) & M32
        if r < 740:
            return M32
        if r < 830:
            return 1 << q % 32 | 1 << (q >> 8) % 32
        if r < 890:
            return q & 0xFFFF
        if r < 930:
            return (c[q % len(c)] & 0xFFFF) | (c[(q >> 8) % len(c)] & 0xFFFF) << 16
        if r < 960:
            return (0x7FFFFFFF, 0x80000000, 0x8000, 0xFF)[q % 4]
        return q


class Image:
    """The executable's memory: what of it is fixed, and its imports."""

    def __init__(self, read: Callable[[int, int], bytes], text: tuple[int, int], fixed: tuple[int, int],
                 data: tuple[int, int], imports: dict[int, str], variables: set[int] | None = None,
                 starts: frozenset[int] = frozenset(), constants: tuple[int, int] = (0, 0)) -> None:
        self.text = text
        self.constants = constants          # .data1: the numbers of what Intel's compiler made, only ever read
        self.fixed = fixed                  # .rdata
        self.data = data                    # the initialized part of .data
        self.starts = starts                # where functions start
        self.variables = variables or set()     # .data's dwords that the game changes
        self.hinted: set[int] = set()           # and those the function's hints give values
        self.slots = {a: IMPORTS + 16 * i for i, a in enumerate(sorted(imports))}
        self.stub_names = {IMPORTS + 16 * i: imports[a] for i, a in enumerate(sorted(imports))}
        for a, name in imports.items():
            if name in COMPUTED:
                self.slots[a] = COMPUTED[name][0]
                self.stub_names[COMPUTED[name][0]] = name
        self.bytes = {r[0]: read(r[0], r[1] - r[0]).ljust(r[1] - r[0], b"\0") for r in (text, fixed, data, constants)}

    def through(self, target: int) -> int:
        """The import a call to target reaches: a thunk of the linker's (jmp
        [slot]) is the import, as a call through the slot is."""
        lo, hi = self.text
        if not lo <= target < hi - 6 or self.bytes[lo][target - lo:target - lo + 2] != b"\xff\x25":
            return target
        return self.slots.get(struct.unpack_from("<I", self.bytes[lo], target - lo + 2)[0], target)

    def real(self, addr: int) -> int | None:
        """The dword at addr, if it's the executable's own rather than the
        input's: code, constants, and what .data starts with, but for the
        variables."""
        s = self.slots.get(addr)
        if s is not None:
            return s
        for lo, hi in (self.text, self.fixed, self.data, self.constants):
            if lo <= addr < hi:
                v = int.from_bytes(self.bytes[lo][addr - lo:addr - lo + 4], "little")
                if lo == self.data[0] and (addr & ~3 in self.variables or addr & ~3 in self.hinted) and not self.text[0] <= v < self.text[1]:
                    return None         # but a function's address there stays
                return v
        return None


@dataclass
class Call:
    target: int
    back: int                           # its return address
    ecx: int
    edx: int
    args: tuple[int, ...]               # the 16 dwords above the return address
    points: dict[int, list[tuple[int, int]]]    # argument (-1: ecx) into the frame: (dword, mask written)
    takes: int
    read: int = 0                       # how many reads there were before it


@dataclass
class Trace:
    status: str = "ok"                  # ok, fault, limit
    why: str = ""
    fault: tuple[int, int, bool] = (0, 0, False)    # instruction, address, a fetch
    calls: list[Call] = field(default_factory=list)
    which: list[int] = field(default_factory=list)      # each call by its callee and its how-manieth call: what keys name
    number: dict[int, int] = field(default_factory=dict)    # the same the other way: the call's number, from 1
    parts: set[int] = field(default_factory=set)    # the dwords it stored a byte or a word of
    stores: list[dict[int, int]] = field(default_factory=lambda: [{}])   # by call: {cell: dword then}
    regs: dict[str, int] = field(default_factory=dict)
    st0: int = 0
    reads: list[Key] = field(default_factory=list)
    paths: dict[Key, Kind] = field(default_factory=dict)
    bytes: dict[int, int] = field(default_factory=dict)     # which bytes of a dword it read, by address
    blocks: set[int] = field(default_factory=set)
    ways: set[tuple[int, int]] = field(default_factory=set)     # from a block to the next
    probed: list[tuple[int, int, int]] = field(default_factory=list)     # (a, b, reads by then)
    sites: set[tuple[int, int, bool]] | None = None     # if asked for: (instruction, dword it stored to, all of it)
    order: list[tuple[int, int, int, int]] = field(default_factory=list)    # outside the frame: (calls by then, dword, what, mask)


@dataclass
class Site:
    takes: int | None
    is_float: bool
    ecx_kept: bool = False      # what's in ecx is used after the call, which doesn't touch it
    edx_kept: bool = False


REGISTERS = {x86.X86_REG_EAX: ux.UC_X86_REG_EAX, x86.X86_REG_EBX: ux.UC_X86_REG_EBX,
         x86.X86_REG_ECX: ux.UC_X86_REG_ECX, x86.X86_REG_EDX: ux.UC_X86_REG_EDX,
         x86.X86_REG_ESI: ux.UC_X86_REG_ESI, x86.X86_REG_EDI: ux.UC_X86_REG_EDI,
         x86.X86_REG_EBP: ux.UC_X86_REG_EBP, x86.X86_REG_ESP: ux.UC_X86_REG_ESP}
START = {"ebx": 0xB0B0B0B1, "esi": 0x51515152, "edi": 0xD1D1D1D3, "ebp": 0xBBBBBBB5}
SAVED = {"ebx": ux.UC_X86_REG_EBX, "esi": ux.UC_X86_REG_ESI, "edi": ux.UC_X86_REG_EDI,
         "ebp": ux.UC_X86_REG_EBP}


@dataclass
class Callee:
    """What's known of a function that's called."""
    name: str
    takes: int | None                   # bytes off the stack; None: only its call sites tell
    masks: dict[int, int] | None        # argument: which of its bits count; None: all
    ecx: bool | None                    # it reads ecx on entry; None: not known
    edx: bool = False
    more: bool = False                  # it may read more arguments than its masks say (...)
    result: str = ""                    # its return type, as MSVC mangles it
    reads: dict[int, int] | None = None     # masks before our declaration narrowed them
    sizes: dict[int, int] = field(default_factory=dict)     # argument: how large the one struct it points at is
    quiet: bool = False                 # it stores nothing outside its frame: no memory changes across it
    only_sizes: bool = False            # nothing but what sizes says its arguments point at


class Side:
    """One version of the function, loaded and ready to run."""

    def __init__(self, name: str, layout: Layout, image: Image, code: list[tuple[int, bytes]],
                 flows: list[x86flow.Flow], callee: Callable[[int], Callee],
                 data: Callable[[int], int | None],
                 writes: Callable[[int, int], dict[int, bool]] = lambda target, arg: {},
                 bounded: Callable[[int, int], bool] = lambda target, arg: False,
                 spares: Callable[[int, int], bool] = lambda target, arg: False,
                 short_of: Callable[[int, int, int], bool] = lambda target, arg, off: False) -> None:
        self.spares = spares                # whether it's known to write nothing there
        self.short_of = short_of            # whether it's known to write nothing that far behind it
        self.bounded = bounded              # whether the next argument is the size of what's pointed at
        self.writes = writes                # the offsets a callee writes through an argument, and whether always
        self.name = name
        self.layout = layout
        self.image = image
        self.flows = flows
        self.flow = flows[0]
        self.callee = callee
        self.data = data                    # a dword of ours outside the executable
        self.code = code
        self.pushes: dict[int, int] = {}    # return address: bytes pushed for the call, at most
        self.args_at: dict[int, int] = {}   # return address: bytes a caller takes off after it
        self.sites: dict[int, Site] = {}
        self.floats: set[int] = set()
        self.unordered = False              # with ordered(): whether a comparison came out unordered
        self.order_hooks: list[int] = []
        for f in flows:
            self.floats |= f.float_reads()
            self.pushes.update(f.pushed)
            for i in f.ins.values():
                if i.name == "call":
                    self.sites[i.end] = Site(f.takes.get(i.end), f.returns_float(i.end))
                    after = f.ins.get(i.end)
                    if after and after.name == "add" and after.ops[0].type == x86.X86_OP_REG \
                            and after.ops[0].reg == x86.X86_REG_ESP and after.ops[1].type == x86.X86_OP_IMM:
                        self.args_at[i.end] = after.ops[1].imm
        # instructions that go far from their pointer
        self.far = {i.addr: op for f in flows for i in f.ins.values() for op in i.ops if op.type == x86.X86_OP_MEM
                    and op.mem.base not in (0, x86.X86_REG_EBP, x86.X86_REG_ESP) and SLOT - SLOT_BASE - 0x100 <= op.mem.disp < IMAGE[0]}
        self.probe_hook: int | None = None
        self.watching: list[int] = []
        self.forced: list[tuple[int, bytes]] = []       # jumps made to go one way: their own code
        self.uc = unicorn.Uc(unicorn.UC_ARCH_X86, unicorn.UC_MODE_32)
        self._map()
        self.probe: x86flow.Ins | None = None
        self.spoiled = False

    def _map(self) -> None:
        uc = self.uc
        rw = unicorn.UC_PROT_READ | unicorn.UC_PROT_WRITE
        uc.mem_map(0, 0x1000, rw)       # for fs:[0]; anything else there stops (_low)
        uc.mem_map(IMAGE[0], IMAGE[1] - IMAGE[0], rw)
        text_end = self.image.text[1] + 0xFFF & ~0xFFF
        uc.mem_protect(IMAGE[0], text_end - IMAGE[0], unicorn.UC_PROT_ALL)
        uc.mem_write(IMAGE[0], b"\xF4" * (text_end - IMAGE[0]))
        uc.mem_map(OURS[0], OURS[1] - OURS[0], unicorn.UC_PROT_ALL)
        uc.mem_map(STUBS[0], STUBS[1] - STUBS[0], unicorn.UC_PROT_ALL)
        uc.mem_write(STUBS[0], b"\xF4" * (STUBS[1] - STUBS[0]))
        uc.mem_write(CODE_FLD, b"\xDD\x05" + struct.pack("<I", SCRATCH) + b"\xF4")
        uc.mem_write(CODE_FSTP, b"\xDD\x1D" + struct.pack("<I", SCRATCH) + b"\xF4")
        for at, code in COMPUTED.values():
            uc.mem_write(at, code)
        uc.mem_map(STACK[0], STACK[1] - STACK[0], rw)
        uc.mem_map(HEAP[0], HEAP[1] - HEAP[0], rw)
        for a, b in self.code:
            uc.mem_write(a, b)
        uc.reg_write(ux.UC_X86_REG_FPCW, 0x27F)
        self.clean = uc.context_save()
        uc.hook_add(unicorn.UC_HOOK_MEM_READ, self._on_read)
        uc.hook_add(unicorn.UC_HOOK_MEM_WRITE, self._on_write)
        uc.hook_add(unicorn.UC_HOOK_BLOCK, self._on_block)
        uc.hook_add(unicorn.UC_HOOK_MEM_INVALID, self._on_bad)

    def close(self) -> None:
        """Give the emulator back now: each holds over a gigabyte of
        address space until Python's collector finds it."""
        del self.uc
        gc.collect()

    def patch(self, addr: int, code: bytes) -> None:
        """Other code there, for the tests' broken versions."""
        self.code = [(a, b[:addr - a] + code + b[addr - a + len(code):]) if a <= addr < a + len(b) else (a, b)
                     for a, b in self.code]
        self.uc.mem_write(addr, code)
        self.uc.ctl_remove_cache(addr & ~0xFFF, (addr & ~0xFFF) + 0x2000)

    def force(self, *ways: tuple[int, int]) -> None:
        """Have the jump at each way's first place always go to its second, one
        of the two (or, by a table, more) it can go to; none: as they were."""
        for at, raw in self.forced:
            self.patch(at, raw)
        self.forced = []
        for way in ways:
            ins = self.flow.ins[way[0]]
            self.forced.append((ins.addr, ins.raw))
            to = b"" if way[1] == ins.end else b"\xEB" + struct.pack("b", way[1] - ins.addr - 2) if ins.size < 5 \
                else b"\xE9" + struct.pack("<i", way[1] - ins.addr - 5)
            self.patch(ins.addr, to.ljust(ins.size, b"\x90"))

    # --- memory ---------------------------------------------------------------

    def _dword(self, a: int, log: bool = True) -> int:
        """The dword at a (aligned) as the function would read it now."""
        ncalls = self.ncalls
        if in_frame(a):
            mask = self.fmask.get(a, 0)
            own = self.mem.get(a, 0)
            if mask == M32:
                return own
            if a > TOP and a not in self.rewritten:
                kind = (ARGS, (a - TOP - 4) // 4)
                base = self._input((CELL, a, 0), kind, log)
            else:
                base = self._made(a, log)
            return own & mask | base & ~mask & M32
        at = self.when.get(a, -1)
        call = 0
        if self.inp.change and not OURS[0] <= a < STACK[0]:     # our code's own tables stay as they are
            for i in range(ncalls, max(at, 0), -1):
                which = self.trace.which[i - 1]
                if mix(self.inp.seed, 4 + self.inp.change, which, a) % 100 < 20 and not self._steady(a, i) \
                        and not self.callee(self.trace.calls[i - 1].target).quiet:
                    call = which
                    break
        if at >= 0 and not call:
            return self.mem[a]
        if not call or IMAGE[0] <= a < self.image.fixed[1]:
            v = self.image.real(a)
            if v is not None:
                return v
        elif self.image.real(a) is not None:
            return self.mem[a] if at >= 0 else self.image.real(a) or 0
        if OURS[0] <= a < STACK[0]:
            v = self.data(a)
            if v is None:
                raise Wild(a)
            return v
        if a < self.image.text[0]:
            raise Wild(a)
        return self._input((CELL, a, call), self.layout.kind_of(a), log)

    def _steady(self, a: int, call: int) -> bool:
        """Whether that call isn't to change what's at a."""
        if call <= len(self.trace.calls):
            c = self.trace.calls[call - 1]
            if (info := self.callee(c.target)).only_sizes:
                return not any(j < len(c.args) and 0 <= a + 3 - c.args[j] < size + 3 for j, size in info.sizes.items())
        return bool(self.layout.steady) and call <= len(self.trace.calls) \
            and (self.layout.kind_of(a), self.trace.calls[call - 1].target) in self.layout.steady

    def _made(self, a: int, log: bool) -> int:
        """A frame's dword the function hasn't written: what a call it gave
        the address to left there, or nothing in particular."""
        best = max((p for p, (_, j, target) in self.given.items()
                    if p <= a + 3 and a - p < 0x400 and not self.short_of(target, j, a - p)), default=None)
        junk = mix(self.inp.junk, 9, a)
        if best is None:
            return junk
        call, j, target = self.given[best]
        shape = self.layout.target_shape(target, j + 2)
        if (a - best) % 4 == 0:
            return self._input((MADE, call * 16 + j + 1, a - best), (shape, a - best), log)
        v = 0
        for k in range(4):
            off = a + k - best
            b = junk >> 8 * k & 0xFF if off < 0 else \
                self._input((MADE, call * 16 + j + 1, off & ~3), (shape, off & ~3), log) >> 8 * (off & 3) & 0xFF
            v |= b << 8 * k
        return v

    def _input(self, key: Key, kind: Kind, log: bool) -> int:
        if log:
            if kind in self.layout.seen:
                pass
            elif self.uc.reg_read(ux.UC_X86_REG_EIP) in self.floats:
                self.layout.kinds.setdefault(kind, FLOAT)
            self.layout.seen.add(kind)
            self.trace.reads.append(key)
            self.trace.paths[key] = kind
            if len(self.trace.paths) > self.max_cells:
                raise Limit("cells")
        return self.world.value(key, kind)

    def _low(self, addr: int, size: int) -> None:
        """The first page: only the chain of exception handlers, fs:[0]."""
        eip = self.uc.reg_read(ux.UC_X86_REG_EIP)
        if addr or size != 4 or self.uc.mem_read(eip, 1)[0] != 0x64:
            raise Wild(addr)

    def _on_read(self, uc: unicorn.Uc, access: int, addr: int, size: int, value: int, _: object) -> None:
        try:
            if self.helping:
                return
            self.events += self.weight
            if self.events > self.max_events:
                raise Limit("reads and writes")
            if addr < 0x1000:
                self._low(addr, size)
                return
            if self.far and (op := self.far.get(uc.reg_read(ux.UC_X86_REG_EIP))):
                self.layout.reach_out(uc.reg_read(REGISTERS[op.mem.base]), addr)
            a = addr & ~3
            while a < addr + size:
                old = self.synced.get(a)
                if old is None:
                    n = len(self.trace.reads)
                    try:
                        uc.mem_write(a, self._dword(a).to_bytes(4, "little"))
                    except unicorn.UcError:     # past a region's end: the read stops by itself (_on_bad)
                        return
                    self.synced[a] = self.trace.reads[n:]
                elif old:
                    self.trace.reads += old
                lo, hi = max(addr, a) - a, min(addr + size, a + 4) - a
                self.trace.bytes[a] = self.trace.bytes.get(a, 0) | (1 << hi) - (1 << lo)
                a += 4
        except Exception as e:     # not through Unicorn's C code
            self._stop(e)

    def ordered(self, on: bool) -> None:
        """Have each comparison with what's no number (C0, C2 and C3 all set
        where the code asks for its result) come out equal, and note that
        there was one; or no more."""
        def look(uc: unicorn.Uc, addr: int, size: int, _: object) -> None:
            status = uc.reg_read(ux.UC_X86_REG_FPSW)
            if status & 0x4500 == 0x4500:
                self.unordered = True
                uc.reg_write(ux.UC_X86_REG_FPSW, status & ~0x4500 | 0x4000)

        at = [i.addr for f in self.flows for i in f.ins.values() if i.name == "fnstsw"]
        for h in self.order_hooks:
            self.uc.hook_del(h)
        self.unordered = False
        self.order_hooks = [self.uc.hook_add(unicorn.UC_HOOK_CODE, look, begin=a, end=a) for a in at] if on else []
        for a in at:
            self.uc.ctl_remove_cache(a & ~0xFFF, (a & ~0xFFF) + 0x2000)

    def _on_write(self, uc: unicorn.Uc, access: int, addr: int, size: int, value: int, _: object) -> None:
        try:
            if self.helping:
                return
            self.events += self.weight
            if self.events > self.max_events:
                raise Limit("reads and writes")
            if addr < 0x1000:
                self._low(addr, size)
                return
            if self.far and (op := self.far.get(uc.reg_read(ux.UC_X86_REG_EIP))):
                self.layout.reach_out(uc.reg_read(REGISTERS[op.mem.base]), addr)
            value &= (1 << 8 * size) - 1
            a = addr & ~3
            if a == addr and size == 4:
                self._store(a, value, M32)
                return
            while a < addr + size:
                sh = 8 * (a - addr)
                part = (value >> sh if sh >= 0 else value << -sh) & M32
                m = (1 << 8 * size) - 1
                self._store(a, part, (m >> sh if sh >= 0 else m << -sh) & M32)
                a += 4
        except Exception as e:
            self._stop(e)

    def _store(self, a: int, v: int, mask: int) -> None:
        if a < self.image.fixed[1] or OURS[0] <= a < STACK[0]:
            # the write itself still happens: put back what it hits
            self.spoiled = a < self.image.text[1] or OURS[0] <= a < OURS[1]
            raise Wild(a)
        if in_frame(a):
            old = self.fmask.get(a, 0)
            self.fmask[a] = old | mask
            self.mem[a] = v if mask == M32 else self.mem.get(a, 0) & ~mask & M32 | v & mask
            # its own bytes are in the emulator's memory already
            if old | mask == M32:
                self.synced[a] = []
            else:
                self.synced.pop(a, None)
            return
        if HEAP[0] <= a < HEAP[1] and (a - HEAP[0]) // SLOT >= len(self.layout.slots):
            raise Wild(a)       # no object was made there
        if self.trace.sites is not None:
            self.trace.sites.add((self.uc.reg_read(ux.UC_X86_REG_EIP), a, mask == M32))
        self.trace.order.append((self.ncalls, a, v & mask, mask))
        if mask != M32:
            self.trace.parts.add(a)
            v = self._dword(a, False) & ~mask & M32 | v & mask
            self.synced.pop(a, None)
        else:
            self.synced[a] = []
        self.mem[a] = v
        self.when[a] = self.ncalls
        self.trace.stores[-1][a] = v

    def at(self, a: int, segment: int) -> int:
        """The dword at a just before call number segment (from 0), as this
        side's trace has it."""
        t = self.trace
        own, call = None, 0
        for s in range(min(segment, len(t.stores) - 1), -1, -1):
            if a in t.stores[s]:
                own = (s, t.stores[s][a])
                break
        first = own[0] if own else 0
        if self.inp.change and self.image.real(a) is None and not OURS[0] <= a < STACK[0]:
            for i in range(segment, first, -1):
                if mix(self.inp.seed, 4 + self.inp.change, t.which[i - 1], a) % 100 < 20 and not self._steady(a, i) \
                        and not self.callee(t.calls[i - 1].target).quiet:
                    call = t.which[i - 1]
                    break
        if own and not call:
            return own[1]
        v = self.image.real(a)
        if v is not None:
            return v
        if OURS[0] <= a < OURS[1]:
            return self.data(a) or 0
        return self.world.value((CELL, a, call), self.layout.kind_of(a))

    # --- running --------------------------------------------------------------

    def _stop(self, e: Exception) -> None:
        if self.error is None:
            if isinstance(e, Wild):
                self.bad = (self.uc.reg_read(ux.UC_X86_REG_EIP), e.addr, False)
            self.error = e
        self.uc.emu_stop()

    def _on_block(self, uc: unicorn.Uc, addr: int, size: int, _: object) -> None:
        # each step of a REP is a block again: a big memset isn't a loop without an end (one of
        # its own, however short, is)
        self.weight = 1 / 64 if addr == self.last_block and size <= 4 and self._repeats(addr) else 1
        self.nblocks += self.weight
        self.after.setdefault((self.last_block, addr), self.ncalls)
        self.last_block = addr
        self.trace.blocks.add(addr)
        self.sizes[addr] = size
        self.since.setdefault(addr, self.ncalls)
        if self.nblocks > self.max_blocks:
            self._stop(Limit("blocks"))

    def _repeats(self, addr: int) -> bool:
        got = self.reps.get(addr)
        if got is None:
            code = bytes(self.uc.mem_read(addr, 2))
            got = self.reps[addr] = (code[1] if code[0] == 0x66 else code[0]) in (0xF2, 0xF3)
        return got

    def _on_bad(self, uc: unicorn.Uc, access: int, addr: int, size: int, value: int, _: object) -> bool:
        fetch = access in (unicorn.UC_MEM_FETCH_UNMAPPED, unicorn.UC_MEM_FETCH_PROT)
        self.bad = (uc.reg_read(ux.UC_X86_REG_EIP), addr & M32, fetch)
        return False

    def _on_probe(self, uc: unicorn.Uc, addr: int, size: int, _: object) -> None:
        try:
            if self.probe and len(self.trace.probed) < 12:
                v = [self._operand(op) for op in self.probe.ops[:2]]
                self.trace.probed.append((v[0] if v else 0, v[1] if len(v) > 1 else 0, len(self.trace.reads)))
        except Exception as e:
            self._stop(e)

    def _operand(self, op: x86flow.Operand) -> int:
        if op.type == x86.X86_OP_IMM:
            return op.imm & M32
        if op.type == x86.X86_OP_REG:
            full = x86flow.wide(op.reg)
            if full not in REGISTERS:
                return 0
            v = self.uc.reg_read(REGISTERS[full])
            if op.size == 1 and op.reg in (x86.X86_REG_AH, x86.X86_REG_BH, x86.X86_REG_CH, x86.X86_REG_DH):
                v >>= 8
            return v & (1 << 8 * op.size) - 1
        a = self.address(op)
        lo = self._dword(a & ~3)
        hi = self._dword((a & ~3) + 4) if (a & 3) + op.size > 4 else 0
        return (lo | hi << 32) >> 8 * (a & 3) & (1 << 8 * op.size) - 1

    def _operand_index(self, jump: x86flow.Ins) -> int:
        """The number a jump by a table goes by."""
        return self.uc.reg_read(REGISTERS[jump.ops[0].mem.index])

    def address(self, op: x86flow.Operand) -> int:
        a = op.mem.disp
        if op.mem.base in REGISTERS:
            a += self.uc.reg_read(REGISTERS[op.mem.base])
        if op.mem.index in REGISTERS:
            a += self.uc.reg_read(REGISTERS[op.mem.index]) * op.mem.scale
        return a & M32

    def set_probe(self, ins: x86flow.Ins | None) -> None:
        """Have run() record ins's operands each time it's reached."""
        if self.probe_hook is not None:
            self.uc.hook_del(self.probe_hook)
            self.probe_hook = None
        for i in (self.probe, ins):
            if i:
                self.uc.ctl_remove_cache(i.addr & ~0xFFF, (i.addr & ~0xFFF) + 0x2000)
        self.probe = ins
        if ins:
            self.probe_hook = self.uc.hook_add(unicorn.UC_HOOK_CODE, self._on_probe, begin=ins.addr, end=ins.addr)

    def watch(self, places: Iterable[int], told: Callable[[int], None] | None = None) -> None:
        """Have run() call told with the address of each of these instructions
        before it's run; without it, no longer."""
        def on(uc: unicorn.Uc, addr: int, size: int, _: object) -> None:
            try:
                assert told
                told(addr)
            except Exception as e:
                self._stop(e)

        for h in self.watching:
            self.uc.hook_del(h)
        self.watching = [self.uc.hook_add(unicorn.UC_HOOK_CODE, on, begin=a, end=a) for a in places] if told else []
        self.uc.ctl_flush_tb()

    def _reset(self, world: World) -> Trace:
        self.world = world
        self.inp = world.inp
        self.max_blocks, self.max_events, self.max_cells = self.layout.limits
        if self.name == "ours":      # it may take a little longer than the original did
            self.max_blocks, self.max_events, self.max_cells = (
                2 * self.max_blocks, 2 * self.max_events, 2 * self.max_cells)
        self.trace = Trace()
        self.mem: dict[int, int] = {}
        self.when: dict[int, int] = {}
        self.fmask: dict[int, int] = {}
        self.given: dict[int, tuple[int, int, int]] = {}
        self.rewritten: set[int] = set()        # of its arguments' own cells, those a call wrote to
        self.synced: dict[int, list[Key]] = {}
        self.ncalls = 0
        self.times: dict[int, int] = {}         # by callee: its calls so far
        self.events: float = 0
        self.nblocks: float = 0
        self.weight: float = 1
        self.last_block = 0
        self.sizes: dict[int, int] = {}
        self.since: dict[int, int] = {}         # a block: the calls there were when it was first come to
        self.after: dict[tuple[int, int], int] = {}     # a block and the one after it: the calls there were
        self.reps: dict[int, bool] = {}
        self.error: Exception | None = None
        self.bad: tuple[int, int, bool] | None = None
        self.helping = False
        return self.trace

    def run(self, world: World, regs: dict[int, int], sites: bool = False) -> Trace:
        """Run the function in world, with regs (ecx, edx) on entry."""
        uc = self.uc
        t = self._reset(world)
        t.sites = set() if sites else None
        uc.context_restore(self.clean)
        if self.spoiled:
            self.spoiled = False
            uc.mem_write(IMAGE[0], b"\xF4" * (self.image.text[1] - IMAGE[0]))
            for a, b in self.code:
                uc.mem_write(a, b)
            uc.ctl_flush_tb()
        for r in (ux.UC_X86_REG_EAX, ux.UC_X86_REG_ECX, ux.UC_X86_REG_EDX):
            uc.reg_write(r, regs.get(r, mix(self.inp.junk, 8, r)))
        for n, r in SAVED.items():
            uc.reg_write(r, self.saved(n))
        uc.reg_write(ux.UC_X86_REG_ESP, TOP)
        self.mem[TOP] = RETURN
        self.fmask[TOP] = M32
        uc.mem_write(0, CHAIN.to_bytes(4, "little"))
        eip = self.flow.entry
        try:
            while True:
                try:
                    uc.emu_start(eip, 0xFFFFFFF0)
                except unicorn.UcError as e:
                    if self.error:
                        raise self.error
                    t.status = "fault"
                    t.why = str(e)
                    t.fault = self.bad or (uc.reg_read(ux.UC_X86_REG_EIP), 0, False)
                    return t
                if self.error:
                    raise self.error
                target = uc.reg_read(ux.UC_X86_REG_EIP) - 1
                if target == RETURN and uc.reg_read(ux.UC_X86_REG_ESP) > TOP:
                    break
                # code no pointer was made for: a steered number was called
                k, part = divmod(target - CODES, 16)
                nowhere = target != ITSELF and STUBS[0] <= target < STUBS[1] and target not in self.image.stub_names \
                    and (part or not 0 <= k < len(self.layout.code_kinds))
                if nowhere or not (target in self.image.starts or ITSELF <= target < STACK[0]):
                    self.bad = (target, target, True)
                    raise Wild(target)
                eip = self._call(self.image.through(target))
                if eip == RETURN:
                    break
        except Limit as e:
            t.status, t.why = "limit", str(e)
            return t
        except Wild as e:
            t.status, t.why, t.fault = "fault", str(e), self.bad or (0, e.addr, False)
            return t
        t.regs = {n: uc.reg_read(r) for n, r in SAVED.items()}
        t.regs["fs:[0]"] = int.from_bytes(uc.mem_read(0, 4), "little")
        t.regs["esp"] = uc.reg_read(ux.UC_X86_REG_ESP)
        t.regs["eax"] = uc.reg_read(ux.UC_X86_REG_EAX)
        t.regs["edx"] = uc.reg_read(ux.UC_X86_REG_EDX)
        t.regs["fptag"] = uc.reg_read(ux.UC_X86_REG_FPTAG)
        if t.regs["fptag"] != 0xFFFF:
            t.st0 = self._st0()
        return t

    def saved(self, reg: str) -> int:
        """What the caller has in a register the function must keep."""
        return (START[reg] + 0x01010101 * (self.inp.junk - 1)) & M32

    def _st0(self) -> int:
        self.helping = True
        self.uc.emu_start(CODE_FSTP, 0xFFFFFFF0)
        self.helping = False
        return int.from_bytes(self.uc.mem_read(SCRATCH, 8), "little")

    def _call(self, target: int) -> int:
        """Stand in for a call: note it, and return as it would."""
        uc = self.uc
        esp = uc.reg_read(ux.UC_X86_REG_ESP)
        back = self._dword(esp & ~3, False)
        info = self.callee(target)
        site = self.sites.get(back)
        takes = info.takes
        if takes is None:
            takes = site.takes if site and site.takes is not None else 0
            if back == RETURN:
                takes = self.flow.rets() or 0
        count = takes // 4 or self.count(info, back)
        if esp + 4 * 17 >= STACK[1]:
            raise Limit("stack")
        ecx, edx = uc.reg_read(ux.UC_X86_REG_ECX), uc.reg_read(ux.UC_X86_REG_EDX)
        args = tuple(self._peek(esp + 4 + 4 * k) for k in range(max(count, min(12, count + 4))))
        points: dict[int, list[tuple[int, int]]] = {}
        self.ncalls += 1
        self.times[target] = self.times.get(target, 0) + 1
        n = self.times[target] << 32 | target
        self.trace.which.append(n)
        self.trace.number[n] = self.ncalls
        for j, v in ((-1, ecx), *enumerate(args[:count])):
            if in_frame(v) and v < TOP + 0x100 and v >= esp and not (j == -1 and info.ecx is False):
                points[j] = [self._written(v + 4 * k) for k in range(16)]
        for j, v in ((-1, ecx), *enumerate(args[:min(count, 12)])):
            if j in points:
                self.given[v] = (n, j, target)
                if v & 3 == 0:
                    # an argument's own slot that nothing stored to is mostly passed on as an output; one that
                    # was read before, only if the callee was seen to write there
                    unused = v > TOP and not self.fmask.get(v) and v not in self.rewritten \
                        and ((CELL, v, 0) not in self.trace.paths or 0 in self.writes(target, j))
                    if (self.inp.clobber or unused) and not self.spares(target, j):
                        self.fmask[v] = 0
                        self.rewritten.add(v)
                    # what gives back the place it was told to make something in has made it there
                    if j == 0 and info.result == "hidden":
                        self.fmask[v] = 0
                        self.rewritten.add(v)
                    # what the callee is known to write, it writes: always, or some of the time
                    size = args[j + 1] if self.bounded(target, j) and 0 <= j + 1 < len(args) else M32
                    for off, always in self.writes(target, j).items():
                        # not past the size it's given, nor over the frame's end
                        if off >= size or v < TOP - 4 <= v + off:
                            continue
                        if (self.fmask.get(v + off) or v + off > TOP) and (always or mix(self.inp.seed, 3, n, off) % 10 < 6):
                            self.fmask[v + off] = 0
                            self.rewritten.add(v + off)
        self.layout.look_up(target)
        for arg, at, values in self.layout.outputs.get(target, []):
            # a hint says what it leaves there
            to = at if arg is None else (ecx if arg < 0 else args[arg] if arg < len(args) else 0) + at & M32
            if to & 3 == 0 and (HEAP[0] <= to < HEAP[1] or self.image.fixed[1] <= to < IMAGE[1] or in_frame(to)):
                self.mem[to] = values[mix(self.inp.seed, 12, n, at) % len(values)]
                self.when[to] = self.ncalls
                if in_frame(to):
                    self.fmask[to] = M32
        self.trace.calls.append(Call(target, back, ecx, edx, args, points, takes, len(self.trace.reads)))
        self.trace.stores.append({})
        self.synced.clear()
        kind = (RETS, target * 16)
        if self.inp.set.get((RET, n, 1)) is not None:
            eax = self.inp.set[(RET, n, 1)]
        elif info.result == "this":
            eax = ecx
        elif info.result == "hidden":
            eax = args[0] if args else 0
        else:
            eax = self.world.value((RET, n, 0), kind)
            self.trace.reads.append((RET, n, 0))
            self.trace.paths[(RET, n, 0)] = kind
            if info.result in ("_N", "D", "E"):
                eax = eax & 0xFF | mix(self.inp.junk, 6, n) & 0xFFFFFF00
                if info.result == "_N":
                    eax &= 0xFFFFFF01
            elif info.result in ("F", "G"):
                eax = eax & 0xFFFF | mix(self.inp.junk, 6, n) & 0xFFFF0000
            elif info.result == "X":
                eax = mix(self.inp.junk, 6, n)
        if self.image.stub_names.get(target) in ("LoadStringA", "LoadStringW") and args[3]:
            eax %= args[3]              # never more than its room, the 0 at the end included
        if info.result in ("M", "N") or not info.result and site and site.is_float:
            f = FLOATS[mix(self.inp.seed, 4, n) % len(FLOATS)]
            uc.mem_write(SCRATCH, struct.pack("<d", struct.unpack("<f", struct.pack("<I", f))[0]))
            self.helping = True
            uc.emu_start(CODE_FLD, 0xFFFFFFF0)
            self.helping = False
        uc.reg_write(ux.UC_X86_REG_EAX, eax)
        # what the caller counts on the callee to leave alone (VC6 knows what its own file's functions use)
        if not (site and site.ecx_kept):
            uc.reg_write(ux.UC_X86_REG_ECX, mix(self.inp.junk, 1, n))
        edx = mix(self.inp.junk, 2, n)
        if info.result in ("_J", "_K"):
            high = (RETS, target * 16 + HIGH)
            edx = self.world.value((RET, n, 2), high)
            self.trace.reads.append((RET, n, 2))
            self.trace.paths[(RET, n, 2)] = high
        if not (site and site.edx_kept) or info.result in ("_J", "_K"):
            uc.reg_write(ux.UC_X86_REG_EDX, edx)
        uc.reg_write(ux.UC_X86_REG_ESP, esp + 4 + takes)
        return back

    def count(self, info: Callee, back: int) -> int:
        """How many arguments a __cdecl call has: what its callee reads, or
        what its caller pushed and takes off."""
        there = self.args_at.get(back, 0) // 4
        if self.pushes.get(back):
            there = min(there, self.pushes[back] // 4) or self.pushes[back] // 4
        if info.masks is None:
            # nothing pushed: what lies there are the saved registers
            return there if self.pushes.get(back, 1) else 0
        reads = max(info.masks, default=-1) + 1
        return max(reads, there) if info.more else reads

    def _peek(self, a: int) -> int:
        v = self._written(a)
        return v[0]

    def _written(self, a: int) -> tuple[int, int]:
        """The dword at a, any alignment, and the mask of it that's the
        function's own or its caller's."""
        lo, sh = a & ~3, 8 * (a & 3)
        v, m = self._dword(lo, False), self.fmask.get(lo, 0) if lo <= TOP else M32
        if sh:
            v |= self._dword(lo + 4, False) << 32
            m |= (self.fmask.get(lo + 4, 0) if lo + 4 <= TOP else M32) << 32
        return v >> sh & M32, m >> sh & M32

    def reached(self, before: int | None = None) -> set[int]:
        """The blocks (their leaders) the last run went through; before a
        call, those it came to before that one (from 1)."""
        out: set[int] = set()
        f = self.flow
        for a, size in self.sizes.items():
            if a in f.ins and (before is None or self.since[a] < before):
                out.add(f.block(a))
                out.update(x86flow.between(f.leaders, a, a + size))
        return out

    def went(self, before: int | None = None) -> set[tuple[int, int]]:
        """The ways from block to block the last run took; before as in reached()."""
        f = self.flow
        out: set[tuple[int, int]] = set()
        for (p, a), n in self.after.items():
            if p in f.ins and a in f.ins and p in self.sizes and (before is None or n < before):
                b = f.block(p + self.sizes[p] - 1)
                if a in f.succ.get(f.last(b), []):
                    out.add((b, a))
        for a, size in self.sizes.items():      # and what runs on into the next, one block to the emulator
            if a in f.ins and (before is None or self.since[a] < before):
                line = [f.block(a), *x86flow.between(f.leaders, a + 1, a + size)]
                out.update((b, t) for b, t in zip(line, line[1:]) if t in f.succ.get(f.last(b), []))
        return out
