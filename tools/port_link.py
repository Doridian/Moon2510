#!/usr/bin/env python3
"""The native build linked (docs/PORT.md, "Linking"): port.py link calls it.

What the objects of src/, port/runtime/ and port/platform/ leave undefined
is written as assembly into build/lostsouls/port/<cxx>/tables/, from the
names' addresses and what config/ says of the original's layout
(tools/port_facts.py). It never looks at the player's executable: what's in
that the program reads as it starts (port/runtime/places.cpp).

  data.s      the original's globals, each with the size src/ declares, all
              zero; one that lies in another is an alias into it
  load.s      what to copy into them from the executable when the port
              starts: places and sizes, never the bytes; which words of
              them are addresses; and what's ours at which address
  vtables.s   each class's table: our function at the address the original's
              slot has
  startup.s   the functions the C runtime calls before WinMain, in order
  stubs.s     a function for each name nobody defines, which says the name
              and stops

The linker says what is undefined; giving it a table's functions makes more
undefined, so it's asked until nothing new comes.
"""
from __future__ import annotations

import functools
import re
import subprocess
from pathlib import Path
from typing import NamedTuple

import game
import mac
import macho
import names
import port_facts
import port_layout
import windows

FUNCTION_NAME = re.compile(r"(?:^|::)(?:thunk_)?FUN_[0-9a-f]{8}(?:_s\d+)?(?:_twin\d*)?$")
STARTS_LEFT_OUT = game.ROOT / "port" / "starts-left-out.tsv"
NOT_NAMES = re.compile(r"_ZTV|_ZTI|_ZTS|_ZGV")

# Pairs (one global, another kept apart from it that it reaches into) that do no harm
OVERLAPS_READ = {
    # of the ids only the last is read, and it lies behind all three
    ("DAT_00776274", "DAT_00776324"),
    ("DAT_00776274", "DAT_00776328"),
    ("DAT_00776274", "DAT_0077632c"),
}


WORD = ".quad"          # an address, in the tables
SIZE = 8                # and its bytes


class LinkError(Exception):
    pass


class Linux:
    """What the tables need of a system's assembler, calls and linker: ELF, and the
    System V calls, whose first arguments are in rdi, rsi, rdx, rcx, r8 and r9."""
    first = "rdi"
    sections = {"aw": ("data", '"aw",@progbits'), "bss": ("bss", '"aw",@nobits'), "a": ("rodata", '"a",@progbits'),
                "ax": ("text", '"ax",@progbits')}
    between = "."                       # a section's kind and what's in it
    end = '\n.section .note.GNU-stack,"",@progbits\n'      # (no code on the stack)
    # A stub's room on the stack for its call
    room = 8
    link = ("-no-pie", "-Wl,--gc-sections", "-Wl,--no-demangle", "-Wl,--warn-unresolved-symbols")

    @staticmethod
    def without_object(name: str, target: str) -> list[str]:
        """A function that calls another with its own arguments but the first."""
        return [f"{name}:", *(f"movq %{b}, %{a}" for a, b in
                              (("rdi", "rsi"), ("rsi", "rdx"), ("rdx", "rcx"), ("rcx", "r8"), ("r8", "r9"))), f"jmp {target}"]

    @staticmethod
    def jump(target: str) -> str:
        return f"jmp {target}"

    @classmethod
    def reads(cls, place: int, size: int, signed: bool) -> str:
        """The field of 1, 2, 4 or 8 bytes at a place in the first argument, given back."""
        field = f"{place}(%{cls.first})"
        return f"movq {field}, %rax" if size == 8 else f"movl {field}, %eax" if size == 4 else \
            f"mov{'s' if signed else 'z'}{'w' if size == 2 else 'b'}l {field}, %eax"

    @classmethod
    def says(cls) -> list[str]:
        """A stub's code: moon_missing called with the text at 1."""
        return [f"subq ${cls.room}, %rsp", f"leaq 1f(%rip), %{cls.first}", "call moon_missing", f"addq ${cls.room}, %rsp",
                "xorl %eax, %eax", "ret"]

    @staticmethod
    def written(text: str) -> str:
        """A table as the system's assembler takes it."""
        return text

    @staticmethod
    def undefined(said: str) -> set[str]:
        """The names that the linker says nobody has defined."""
        return {gnu or llvm for gnu, llvm in re.findall(r"undefined reference to [`']([^']+)'|undefined symbol: (\S+)", said)}


class Windows(Linux):
    """COFF, and Windows' calls: the first four arguments are in rcx, rdx, r8 and r9, or by
    the same places in xmm0 to xmm3, the others on the stack, behind room for those four."""
    first = "rcx"
    sections = {"aw": ("data", '"dw"'), "bss": ("bss", '"bw"'), "a": ("rdata", '"dr"'), "ax": ("text", '"xr"')}
    between = "$"
    end = "\n"
    room = 40
    link = Linux.link[1:]
    ON_STACK = 8                        # arguments passed on there: more than any function has

    @staticmethod
    def without_object(name: str, target: str) -> list[str]:
        # The fifth argument becomes the fourth and leaves the stack, so this can't end
        # in a jump: it makes a call of its own, and says how to go back through it
        frame = 32 + 8 * Windows.ON_STACK + 8
        given = frame + 8 + 32          # the fifth argument
        passed = [line for i in range(Windows.ON_STACK) for line in
                  (f"movq {given + 8 + 8 * i}(%rsp), %rax", f"movq %rax, {32 + 8 * i}(%rsp)")]
        return [f".seh_proc {name}", f"{name}:", f"subq ${frame}, %rsp", f".seh_stackalloc {frame}", ".seh_endprologue", *passed,
                "movq %rdx, %rcx", "movq %r8, %rdx", "movq %r9, %r8", f"movq {given}(%rsp), %r9",
                "movaps %xmm1, %xmm0", "movaps %xmm2, %xmm1", "movaps %xmm3, %xmm2", f"movsd {given}(%rsp), %xmm3",
                f"call {target}", f"addq ${frame}, %rsp", "ret", ".seh_endproc"]


class Mac(Linux):
    """Mach-O, and the calls of 64-bit ARM, whose first arguments are in x0 to x7."""
    # ELF's sections as Mach-O has them. The tables aren't cut into pieces there (no
    # .subsections_via_symbols): a global stays beside what lies in it
    sections = {"aw": ("__DATA", "__data"), "bss": ("__DATA", "__bss,zerofill"), "a": ("__DATA", "__const"),
                "ax": ("__TEXT", "__text,regular,pure_instructions")}
    end = "\n"
    link = ("-Wl,-dead_strip", "-Wl,--no-demangle")
    NAME = re.compile(r"(?<![\w.$])[A-Za-z_$][\w.$]*")

    @staticmethod
    def without_object(name: str, target: str) -> list[str]:
        return [f"{name}:", *(f"mov x{n}, x{n + 1}" for n in range(7)), f"b {target}"]

    @staticmethod
    def jump(target: str) -> str:
        return f"b {target}"

    @classmethod
    def reads(cls, place: int, size: int, signed: bool) -> str:
        load = {8: "ldr x0", 4: "ldr w0", 2: "ldrsh w0" if signed else "ldrh w0"}.get(size, "ldrsb w0" if signed else "ldrb w0")
        return f"{load}, [x0, #{place}]"

    @classmethod
    def says(cls) -> list[str]:
        return ["stp x29, x30, [sp, #-16]!", "mov x29, sp", "adr x0, 1f", "bl moon_missing",
                "ldp x29, x30, [sp], #16", "mov x0, #0", "ret"]

    @staticmethod
    def written(text: str) -> str:
        """C's names have a _ before them there."""
        def named(words: str) -> str:
            return Mac.NAME.sub(r"_\g<0>", words)

        def one(line: str) -> str:
            label, colon, rest = line.partition(":") if re.match(r"[A-Za-z_$][\w$.]*:", line) else ("", "", line)
            rest = rest.strip()
            if m := re.match(r"(\.globl|\.set|\.quad|bl?) (.*)", rest):
                rest = f"{m[1]} {named(m[2])}"
            return f"{named(label)}{colon} {rest}".strip()
        return "\n".join(map(one, text.splitlines())) + "\n"

    @staticmethod
    def undefined(said: str) -> set[str]:
        return set(re.findall(r'^\s+"_([^"]+)", referenced from', said, re.M))


# What a program may be without, and asks for by a weak declaration: never a stub's
MAY_BE_ABSENT = {"moon_harness_start"}


def system_of(cxx: str) -> type[Linux]:
    """The system a compiler makes programs for."""
    return Windows if windows.made_by(cxx) else Mac if mac.HERE else Linux


class Entry(NamedTuple):
    """A global of the original's."""
    address: int
    size: int
    symbol: str


def demangled(symbols: list[str]) -> dict[str, str]:
    """{a symbol: what it names, by address names}"""
    lines = subprocess.run(["c++filt", *mac.AS_ON_LINUX], input="\n".join(symbols), capture_output=True, text=True, check=True).stdout
    return dict(zip(symbols, map(names.names().old_text, lines.splitlines())))


@functools.cache
def by_address(symbol: str) -> str:
    """What symbols are put in order by: of several at one address the first
    is taken, whatever src/ calls them."""
    return names.old_elf(names.names(), symbol)


def bare(name: str) -> str:
    """A demangled name without its arguments and the templates' in it."""
    depth, out = 0, ""
    for c in name:
        if c == "(" and depth == 0:
            break
        depth += (c == "<") - (c == ">")
        if depth == 0 and c != ">":
            out += c
    return out


def static_members() -> set[str]:
    """The functions src/ declares static in a class. One can fill a slot, whose
    caller gives it an object first: VC6 leaves that in a register."""
    found: set[str] = set()
    for f in sorted((game.ROOT / "src").iterdir()):
        if f.suffix not in (".h", ".cpp"):
            continue
        within = ""
        for line in f.read_text().splitlines():
            if m := re.match(r"(?:class|struct) (?:__declspec\(\w+\) )?(\w+)", line):
                within = m[1]
            elif within and (m := re.match(r"\s+static [^=(]*?\b(\w+)\(", line)):
                found.add(names.old(f"{within}::{m[1]}"))
    return found


class Linker:
    def __init__(self, cxx: str, objects: Path, sizes: dict[str, int], defined: list[str],
                 object_first: set[str], layouts: dict[str, port_layout.Layout]) -> None:
        self.cxx, self.objects = cxx, objects
        self.system = system_of(cxx)
        self.out = objects / "tables"
        self.out.mkdir(exist_ok=True)
        self.places = port_facts.Places()
        self.slots = port_facts.tables()
        self.starts, self.pointed = port_facts.starts()
        self.left_out = {int(c[0], 16): [int(a, 16) for a in c[1].split() if a != "-"]
                         for c in port_facts.rows(STARTS_LEFT_OUT)}
        self.fields = port_facts.fields()
        self.statics = static_members()
        # by their addresses
        self.tables = {names.old(name) for f in (game.ROOT / "src").iterdir() if f.suffix in (".h", ".cpp")
                       for name in re.findall(r'^extern "C" const Vftable (\w+);', f.read_text(), re.M)}
        self.object_first = object_first   # C names whose first argument is an object, as a member's is
        self.sizes = sizes              # as the original has them, with addresses of 4 bytes
        self.layouts = layouts          # and their parts, with where those go in the port
        self.notes: dict[str, list[str]] = {}
        self.ours: dict[int, list[str]] = {}
        self.plain = demangled(defined)
        for symbol in defined:
            if NOT_NAMES.match(symbol):
                continue
            place = self.places.place(bare(self.plain[symbol]))
            if place is not None:
                self.ours.setdefault(place, []).append(symbol)
        self.vtables: dict[str, int] = {}   # symbol: address
        self.thunks: dict[str, str] = {}    # thunk: the function
        self.aliases: dict[str, str] = {}
        self.stubs: dict[str, str] = {}     # symbol: what it says
        self.globals: dict[str, int] = {}
        self.unplaced: set[str] = set()
        self.readers: dict[str, str] = {}   # functions that give a field, and how
        # The compiler's own tables, which lack the overrides, give way to
        # the original's: a constructor of the compiler's stores them
        for symbol in defined:
            if symbol.startswith("_ZTV"):
                address = game.named(self.plain[symbol].removeprefix("vtable for "))
                if address is not None and address >= self.places.code_end:
                    self.vtables[symbol] = address

    def note(self, kind: str, text: str) -> None:
        found = self.notes.setdefault(kind, [])
        if text not in found:
            found.append(text)

    @staticmethod
    def member(symbol: str) -> bool:
        return symbol.startswith("_ZN")

    def takes_object(self, symbol: str) -> bool:
        """Whether a function's first argument is the object it's called on."""
        name = bare(self.plain.get(symbol, symbol))
        return name in self.object_first or self.member(symbol) and name not in self.statics

    def function(self, address: int, member: bool, say: str | None = None) -> str:
        """Our function at an address, for a caller that gives an object
        first or doesn't; a stub's name if there's none."""
        found = self.ours.get(address, [])
        same = [s for s in found if self.takes_object(s) == member]
        if same:
            return sorted(same, key=lambda s: (s.startswith("_ZTh"), by_address(s)))[0]
        if found and member:
            thunk = f"moon_without_object_{found[0]}"
            self.thunks[thunk] = found[0]
            return thunk
        if found:
            self.note("called without its object", f"{address:08x} {self.plain[found[0]]}")
            return found[0]
        stub = f"moon_unwritten_{address:08x}"
        self.stubs[stub] = say or f"{address:08x}"
        return stub

    def reader(self, symbol: str, address: int) -> str | None:
        """A function that only gives a field, read where the class it's
        called for has it: the original's linker kept one for all
        the classes that have one at that offset. Its name, or None for
        another function."""
        if found := self.fields.get(address):
            offset, size, signed = found
            name = bare(self.plain.get(symbol) or demangled([symbol])[symbol])
            owner = name.removeprefix("vtable for ").rsplit("::", 1)[0]
            layout = self.layouts.get(f"class {owner}")
            place = port_layout.place(layout, offset) if layout else None
            if layout is None or place is None:
                self.note("fields read by a function of another class, not found", f"{owner}+{offset:#x} {address:08x}")
                return None
            whole = any(p.at32 == offset and p.address for p in layout.parts)
            made = f"moon_read_{re.sub(r'[^A-Za-z0-9_]', '_', owner)}_{offset:x}"
            self.readers[made] = self.system.reads(place, 8 if whole else size, signed)
            return made
        return None

    def take(self, undefined: set[str]) -> None:
        """Finds a place for each undefined name."""
        plain = demangled(sorted(undefined))
        for symbol in sorted(undefined, key=by_address):
            name = plain[symbol]
            short = bare(name)
            if symbol.startswith("_ZTV"):
                address = game.named(short.removeprefix("vtable for "))
                if address is not None and address >= self.places.code_end:
                    self.vtables[symbol] = address
                else:
                    self.stubs[symbol] = name
                continue
            address = self.places.place(short)
            if address is not None and (short.endswith("::vftable") or short in self.tables):
                self.vtables[symbol] = address
            elif short.endswith("::vftable"):
                self.vtables[symbol] = 0
                self.note("vtables without an address here", short)
            elif address is None:
                if re.search(r"(^|::)DAT_[0-9a-f]{8}$", short):
                    self.globals[symbol] = 0
                    self.unplaced.add(symbol)
                    self.note("globals without an address here", short)
                else:
                    self.stubs[symbol] = name
            elif self.places.is_code(address):
                if address in self.ours:
                    self.plain.setdefault(symbol, name)
                    self.aliases[symbol] = (self.reader(symbol, address) if self.member(symbol) else None) \
                        or self.function(address, self.takes_object(symbol))
                else:
                    self.stubs[symbol] = f"{name} ({address:08x})"
            elif address >= self.places.code_end:
                self.globals[symbol] = address
            else:
                self.stubs[symbol] = name

    # --- writing them

    def section(self, name: str, kind: str = "aw") -> str:
        """kind: aw data, bss, a constants (the vtables: the original's are read-only too), ax code."""
        of, flags = self.system.sections[kind]
        if self.system is Mac:          # (all of a kind in one)
            return f".section {of},{flags}"
        return f".section .{of}{self.system.between}{name},{flags}"

    def write_vtables(self) -> None:
        lines: list[str] = []
        for symbol, address in sorted(self.vtables.items(), key=lambda e: by_address(e[0])):
            lines += [self.section(symbol, "a"), ".balign 8", f".globl {symbol}"]
            if not address:
                stub = f"moon_no_{symbol}"
                self.stubs[stub] = f"a slot of {demangled([symbol])[symbol]}, which has no address here"
                lines += [f"{symbol}:"] + [f"{WORD} {stub}"] * 400
                continue
            slots = port_facts.whole_table(self.slots, address)
            if slots is None:
                raise LinkError(f"{demangled([symbol])[symbol]}, at {address:08x}, isn't in classes.tsv or "
                                f"{port_facts.SLOTS.name}: make port-facts, where the game is")
            head = [f"{WORD} 0, 0"] if symbol.startswith("_ZTV") else []
            lines += [f"{symbol}:", *head]
            lines += [f"{WORD} {self.reader(symbol, a) or self.function(a, True, f'slot {i} of {address:08x}: {a:08x}')}"
                      for i, a in enumerate(slots)]
        (self.out / "vtables.s").write_text("\n".join(lines) + "\n")

    def entries(self) -> list[Entry]:
        """The globals by address, each with a size."""
        placed = sorted(((a, s) for s, a in self.globals.items() if s not in self.unplaced),
                        key=lambda e: (e[0], by_address(e[1])))
        found: list[Entry] = []
        for i, (address, symbol) in enumerate(placed):
            size = self.sizes.get(symbol)
            if size is None:        # (a text's, mostly: up to the next is its room too)
                after = next((a for a, _ in placed[i + 1:] if a > address), address + 4)
                size = min(after - address, 0x40000)
            found.append(Entry(address, size, symbol))
        return sorted(found, key=lambda e: (e.address, -e.size))

    def at(self, e: Entry, offset: int) -> int:
        """Where a byte of a global is in ours."""
        layout = self.layouts.get(e.symbol)
        found = port_layout.place(layout, offset) if layout else offset
        if found is None:
            self.note("places in a global with nothing there in 64 bits", f"{e.symbol}+{offset:#x}")
            return offset
        return found

    def room(self, e: Entry) -> int:
        """How large it is in ours."""
        layout = self.layouts.get(e.symbol)
        return max(e.size, layout.size64) if layout else e.size

    def named(self, e: Entry, offset: int) -> str:
        place = self.at(e, offset)
        return f"{e.symbol} + {place}" if place else e.symbol

    def write_data(self) -> None:
        """data.s and load.s."""
        entries = self.entries()
        data = [self.section("moon_unplaced", "bss"), ".balign 16"]
        for symbol in sorted(self.unplaced, key=by_address):
            data += [".balign 16", f".globl {symbol}", f"{symbol}:", f".skip {self.sizes.get(symbol, 64) * SIZE // 4}"]
        owner: Entry | None = None
        across, across_end = "", 0      # an alias that ends behind its owner, and where
        for e in entries:
            if owner is not None and e.address < owner.address + owner.size:
                over = e.address + e.size - owner.address - owner.size
                if over > 0:
                    self.note("globals that lie across another's end", f"{e.symbol} {over} bytes after {owner.symbol}")
                    across, across_end = max((across, across_end), (e.symbol, e.address + e.size), key=lambda a: a[1])
                    # Two things, then: the original's code counts from before the second (its loops do),
                    # and no place inside the first is right for the second's alignment too
                    data += [self.section(e.symbol, "bss"), ".balign 16", f".globl {e.symbol}", f"{e.symbol}:",
                             f".skip {self.room(e)}"]
                    continue
                data += [f".globl {e.symbol}", f".set {e.symbol}, {owner.symbol} + {self.at(owner, e.address - owner.address)}"]
                self.check_alias(owner, e)
                if self.wants_16(e) and (
                        self.at(owner, e.address - owner.address) + self.shift(owner, entries)) % 16:
                    self.note("arrays of 16 bytes or more in another global that aren't at 16", f"{e.symbol} in {owner.symbol}")
                self.note("aliases", f"{e.symbol} = {owner.symbol} + {e.address - owner.address:#x}")
                continue
            owner = e
            if e.address < across_end:
                # Ours has two things where the original has one: what's written to one isn't in the other
                if (names.old(across), names.old(e.symbol)) not in OVERLAPS_READ:
                    raise LinkError(f"{across} reaches into {e.symbol}, which is kept apart from it: "
                                    f"use {e.symbol} for that part, or add the pair to OVERLAPS_READ")
                self.note("globals kept apart from one that reaches into them", f"{e.symbol}, {across}")
            # On x86-64 the compilers count on an array of 16 bytes or more being at 16
            aligned = 16 if self.reach(e, entries) >= 16 else min(16, max(4, e.address & -e.address))
            shift = self.shift(e, entries)
            data += [self.section(e.symbol, "bss"), f".balign {aligned}", *([f".skip {shift}"] if shift else []),
                     f".globl {e.symbol}", f"{e.symbol}:", f".skip {max(self.reach(e, entries), 1)}"]
        (self.out / "data.s").write_text("\n".join(data) + "\n")
        self.write_loads(entries)

    def write_loads(self, entries: list[Entry]) -> None:
        """load.s: what port/runtime/places.cpp does with the player's executable."""
        loads: list[tuple[str, int, int]] = []          # numbers: where to, from which address, how many bytes
        addresses: list[tuple[str, int]] = []           # an address: where it goes, where the original has it
        ours: list[tuple[int, int, str]] = []           # what's at which address, and how far it lies as there
        for e in entries:
            layout = self.layouts.get(e.symbol)
            if layout is None:
                self.note("globals whose type isn't found, taken as numbers", f"{e.address:08x} {e.symbol}")
            parts = layout.parts if layout else [port_layout.Part(0, 0, e.size, False)]
            is_same = layout is None or layout.size32 == layout.size64
            ours.append((e.address, max(e.size, 1) if is_same else 1, e.symbol))
            for p in parts:
                size = min(p.size, e.size - p.at32, self.places.filled(e.address + p.at32))
                if size <= 0:
                    continue
                if p.address:
                    addresses.append((f"{e.symbol} + {p.at64}", e.address + p.at32))
                else:
                    loads.append((f"{e.symbol} + {p.at64}", e.address + p.at32, size))
        ours += [(address, 1, self.function(address, False)) for address in self.pointed]
        head = 2 * SIZE            # past the two words before gcc's table
        vtables = [(f"{symbol} + {head if symbol.startswith('_ZTV') else 0}", address) for symbol, address in
                   sorted(self.vtables.items(), key=lambda e: by_address(e[0])) if address]
        ours += [(address, 1, symbol) for symbol, address in vtables]
        load = [".data", ".balign 8", ".globl moon_loads", "moon_loads:"]
        load += [f"{WORD} {to}, {address:#x}, {size}" for to, address, size in loads]
        load += [f"{WORD} 0, 0, 0", ".globl moon_addresses", "moon_addresses:"]
        load += [f"{WORD} {to}, {address:#x}" for to, address in addresses]
        load += [f"{WORD} 0, 0", ".globl moon_ours", "moon_ours:"]
        load += [f"{WORD} {symbol}, {address:#x}, {size}" for address, size, symbol in ours]
        load += [f"{WORD} 0, 0, 0", ".globl moon_vtables", "moon_vtables:"]
        load += [f"{WORD} {symbol}, {address:#x}" for symbol, address in vtables]
        load += [f"{WORD} 0, 0"]
        (self.out / "load.s").write_text("\n".join(load) + "\n")

    def reach(self, owner: Entry, entries: list[Entry]) -> int:
        """Its size, with the aliases that reach past its end."""
        end = owner.address + owner.size
        return max([self.room(owner), *(self.at(owner, e.address - owner.address) + self.room(e)
                                        for e in entries if owner.address < e.address < end)])

    def wants_16(self, e: Entry) -> bool:
        layout = self.layouts.get(e.symbol)
        return self.room(e) >= 16 and (layout is None or layout.array)

    def shift(self, owner: Entry, entries: list[Entry]) -> int:
        """How far past a place at 16 it goes, for an array in it to be at 16:
        the compilers count on that of an array, not of what it's in."""
        layout = self.layouts.get(owner.symbol)
        if layout is None or layout.array:
            return 0
        inside = {-self.at(owner, e.address - owner.address) % 16 for e in entries
                  if owner.address < e.address and e.address + e.size <= owner.address + owner.size and self.wants_16(e)}
        return inside.pop() if len(inside) == 1 else 0

    def check_alias(self, owner: Entry, e: Entry) -> None:
        """Whether a global that lies in another has its addresses where the
        other has them."""
        layout = self.layouts.get(e.symbol)
        if layout is None:
            return
        start = e.address - owner.address
        for p in layout.parts:
            if start + p.at32 >= owner.size:
                break
            if self.at(owner, start + p.at32) != self.at(owner, start) + p.at64:
                self.note("aliases that lie otherwise in 64 bits", f"{e.symbol}+{p.at32:#x} in {owner.symbol}+{start:#x}")
                break

    def write_starts(self) -> None:
        lines = [".data", ".balign 8", ".globl moon_starts", "moon_starts:"]
        entries = self.entries()
        for address in self.starts:
            if address in self.ours:
                lines.append(f"{WORD} {self.function(address, False)}")
                continue
            if address not in self.left_out:
                raise LinkError(f"nobody has written {address:08x}, which is called before WinMain, "
                                f"and {STARTS_LEFT_OUT.name} doesn't say why")
            for made in self.left_out[address]:
                if used := next((e.symbol for e in entries if e.address <= made < e.address + e.size), None):
                    raise LinkError(f"{used} is used, and what makes it, {address:08x}, is left out: write it in "
                                    f"port/runtime/unwritten.cpp and take it out of {STARTS_LEFT_OUT.name}")
        lines.append(f"{WORD} 0")
        digest = next(line.split()[0] for line in game.SUMS.read_text().splitlines()
                      if line.endswith("  " + game.EXE.name))
        lines += [".globl moon_executable", f'moon_executable: .asciz "{game.EXE.name}"',
                  ".globl moon_executable_sha1", f'moon_executable_sha1: .asciz "{digest}"']
        (self.out / "startup.s").write_text("\n".join(lines) + "\n")

    def write_stubs(self) -> None:
        # At even addresses: an odd one in a pointer to a member function is
        # a slot's place in the table
        lines: list[str] = []
        for symbol, target in sorted(self.aliases.items(), key=lambda e: by_address(e[0])):
            lines += [self.section(symbol, "ax"), ".balign 16", f".globl {symbol}", f"{symbol}:", self.system.jump(target)]
        for name, how in sorted(self.readers.items()):
            lines += [self.section(name, "ax"), ".balign 16", f".globl {name}", f"{name}: {how}", "ret"]
        for thunk, target in sorted(self.thunks.items(), key=lambda e: by_address(e[0])):
            lines += [self.section(thunk, "ax"), ".balign 16", f".globl {thunk}", *self.system.without_object(thunk, target)]
        for symbol, say in sorted(self.stubs.items(), key=lambda e: by_address(e[0])):
            text = say.replace("\\", "\\\\").replace('"', '\\"')
            lines += [self.section(symbol, "ax"), ".balign 16", f".globl {symbol}", f"{symbol}:"]
            lines += [*self.system.says(), f'1: .asciz "{text}"']
        (self.out / "stubs.s").write_text("\n".join(lines) + "\n")

    def write_all(self) -> list[Path]:
        self.write_vtables()
        self.write_data()
        self.write_starts()
        self.write_stubs()
        made: list[Path] = []
        for name in ("vtables", "data", "load", "startup", "stubs"):
            source = self.out / f"{name}.s"
            source.write_text(self.system.written(source.read_text() + self.system.end))
            obj = self.out / f"{name}.o"
            r = subprocess.run([self.cxx, "-c", str(source), "-o", str(obj)],
                               capture_output=True, text=True)
            if r.returncode:
                raise LinkError(r.stderr[:2000])
            made.append(obj)
        return made

    def link(self, objs: list[Path], libraries: list[str], program: Path) -> None:
        tables = self.write_all()
        absent = sorted(set().union(*(macho.may_be_absent(o.read_bytes()) for o in objs))) if self.system is Mac else []
        for _ in range(20):
            r = subprocess.run([self.cxx, *self.system.link, *(f"-Wl,-U,_{name}" for name in absent), *map(str, objs), *map(str, tables), *libraries,
                                "-o", str(program)], capture_output=True, text=True)
            undefined = self.system.undefined(r.stderr)
            if r.returncode and not (undefined and self.system is Mac):     # (whose linker stops there, and names all)
                # (for Windows it fails for what's undefined, too, and names it all the same)
                errors = [line for line in r.stderr.splitlines() if "undefined reference" not in line
                          and "in function" not in line and "ld returned 1 exit status" not in line]
                if errors or not undefined:
                    raise LinkError("\n".join(errors[:30]) or r.stderr[:2000])
            if not undefined:
                break
            if refused := undefined & MAY_BE_ABSENT:
                # (the linker for Windows does so when two objects declare one weak: a stub in its place
                # would be there for whoever asks, and end the program)
                raise LinkError(f"{' '.join(refused)}: weak in more than one object, so missing for the linker; declare it in one")
            self.take(undefined)
            tables = self.write_all()
        else:
            raise LinkError(f"still undefined: {' '.join(sorted(undefined)[:20])}")
        (self.out / "notes.txt").write_text("".join(
            f"{kind} ({len(texts)}):\n" + "".join(f"  {t}\n" for t in texts) for kind, texts in self.notes.items()))
        (self.out / "stubs.txt").write_text("".join(f"{say}\n" for say in sorted(set(self.stubs.values()))))
