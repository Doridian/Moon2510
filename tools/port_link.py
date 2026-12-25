#!/usr/bin/env python3
"""The native build linked (docs/PORT.md, "Linking"): port.py link calls it.

What the objects of src/, port/runtime/ and port/platform/ leave undefined
is written as assembly into build/<game>/port/<cxx>-<bits>/tables/, from the
names' addresses and the player's executable:

  data.s      the original's globals, each with the size src/ declares, all
              zero; one that lies in another is an alias into it
  load.s      what to copy into them from the executable when the port
              starts: places and sizes, never the bytes; and which words of
              them are addresses, with what they become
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
import struct
import subprocess
from collections.abc import Collection
from pathlib import Path
from typing import NamedTuple

import capstone
import fcompare
import game
import hook
import names
import port_layout

FUNCTION_NAME = re.compile(r"(?:^|::)(?:thunk_)?(?:LS|FUN|LSFUN)_[0-9a-f]{8}(?:_s\d+)?$")
NOT_NAMES = re.compile(r"_ZTV|_ZTI|_ZTS|_ZGV")

# Pairs (one global, another kept apart from it that it reaches into) that do no harm
OVERLAPS_READ = {
    # of the ids only the last is read, and it lies behind all three
    ("LSDAT_00776274", "DAT_00757544"),
    ("LSDAT_00776274", "LSDAT_00776328"),
    ("LSDAT_00776274", "DAT_0075759c"),
}


class LinkError(Exception):
    pass


class Entry(NamedTuple):
    """A global of the original's."""
    address: int
    size: int
    symbol: str


class Call(NamedTuple):
    """A call of a function with constants."""
    function: int
    on: int | None              # the object's address
    arguments: list[int]


class Stores(NamedTuple):
    """What a start-up function nobody has written stores."""
    words: dict[int, int]       # {global: a constant}
    shares: dict[int, int]      # {global: the global whose text it shares}
    calls: list[Call]           # functions of ours to call, after that


class Start(NamedTuple):
    """A function called before WinMain: ours, or what it stores, or neither."""
    address: int
    symbol: str | None
    stores: Stores | None


def demangled(symbols: list[str]) -> dict[str, str]:
    """{a symbol: what it names, by address names}"""
    lines = subprocess.run(["c++filt"], input="\n".join(symbols), capture_output=True, text=True, check=True).stdout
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


class Original:
    """The executable, and the names' places in it."""

    def __init__(self) -> None:
        self.exe = fcompare.Exe()
        self.pe = self.exe.pe
        self.base: int = self.pe.OPTIONAL_HEADER.ImageBase
        self.end: int = self.base + self.pe.OPTIONAL_HEADER.SizeOfImage
        _, self.imports, self.named = hook.original_addresses()
        self.slots = hook.vtable_slots()
        for line in (game.MAP / "vtables.tsv").read_text().splitlines()[1:]:
            c = line.split("\t")
            self.slots.setdefault(int(c[0], 16), int(c[1]))

    def place(self, name: str) -> int | None:
        """The address of a plain name of src/'s."""
        found = hook.resolve("_" + name, {}, self.named) if re.fullmatch(r"[\w:]+", name) else None
        if found is None and "::" in name:
            found = game.named(name.rsplit("::", 1)[1])
        return found

    def is_code(self, address: int) -> bool:
        return self.base + 0x1000 <= address < self.exe.code_end

    def read(self, address: int, size: int) -> bytes:
        """The bytes the program finds there when it starts: 0 past what the file has."""
        for s in self.pe.sections:
            offset = address - self.base - (s.VirtualAddress or 0)
            if 0 <= offset < max(s.Misc_VirtualSize or 0, s.SizeOfRawData or 0):
                return s.get_data()[offset:s.SizeOfRawData][:size].ljust(size, b"\0")
        return bytes(size)

    def starts_as_zero(self, address: int) -> bool:
        """Whether it's in the part of a section the file has nothing for."""
        return any((s.SizeOfRawData or 0) <= address - self.base - (s.VirtualAddress or 0) < (s.Misc_VirtualSize or 0)
                   for s in self.pe.sections)

    def words(self, address: int, count: int) -> list[int]:
        return list(struct.unpack(f"<{count}I", self.read(address, 4 * count)))

    def table(self, address: int) -> list[int]:
        """A vtable's slots."""
        count = self.slots.get(address)
        if count is None:
            count = 0
            while count < 512 and self.is_code(self.words(address + 4 * count, 1)[0]):
                count += 1
        return self.words(address, count)

    def string_at(self, address: int, after_global: bool = False) -> int | None:
        """The size of a text that starts there, after another's end or a
        global's (after_global)."""
        import port
        if address % 4 or not self.exe.code_end <= address < self.end \
                or not after_global and self.read(address - 1, 1) != b"\0" or not any(self.read(address, 2)):
            return None
        return port.text_size(self.read(address, 0x1000))


# --- the start-up functions --------------------------------------------------------

def startup_table(original: Original) -> list[int]:
    """The functions the C runtime's start calls before main: the longest of the ranges
    _initterm is given (push end; push begin; call)."""
    text = original.pe.sections[0].get_data()
    best: list[int] = []
    for m in re.finditer(rb"\x68(....)\x68(....)\xe8", text, re.S):
        end, begin = struct.unpack("<I", m[1])[0], struct.unpack("<I", m[2])[0]
        if original.exe.code_end <= begin < end < original.end and (end - begin) % 4 == 0 and end - begin < 0x4000:
            words = original.words(begin, (end - begin) // 4)
            if all(w == 0 or original.is_code(w) for w in words) and len(words) > len(best):
                best = words
    return [w for w in best if w]


def what_it_stores(original: Original, address: int, at_exit: int | None, ours: Collection[int]) -> Stores | None:
    """What a function stores that does nothing else than store constants, share a text that is there already
    (its count one more), call functions of ours with constants and ask for another function to be called at
    the exit; None for one that does more."""
    machine = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    machine.detail = True
    x86 = capstone.x86
    registers: dict[int, int] = {}
    held: dict[int, int] = {}           # registers with a global's value: which
    made = Stores({}, {}, [])
    pushed: list[int | None] = []
    counted: set[int] = set()
    counts: dict[int, tuple[int, int]] = {}     # registers with a text's count: whose, and how many more
    frame = {x86.X86_REG_ESP, x86.X86_REG_EBP}
    zero = False
    at = address
    for _ in range(4096):
        i = next(machine.disasm(original.read(at, 16), at), None)
        if i is None:
            return None
        ops = i.operands
        at += i.size

        def place(op: capstone.x86.X86Op) -> int | None:
            if op.mem.index:
                return None
            if not op.mem.base:
                return op.mem.disp & 0xffffffff
            return registers[op.mem.base] + op.mem.disp if op.mem.base in registers else None

        def value(op: capstone.x86.X86Op) -> int | None:
            return op.imm & 0xffffffff if op.type == x86.X86_OP_IMM else registers.get(op.reg)

        if i.mnemonic == "ret":
            return made if counted == set(made.shares.values()) else None
        if i.mnemonic in ("call", "jmp") and ops[0].type == x86.X86_OP_IMM and ops[0].imm in ours \
                and ops[0].imm != at_exit:
            arguments = [p for p in reversed(pushed) if p is not None]
            if len(arguments) != len(pushed):
                return None
            made.calls.append(Call(ops[0].imm, registers.get(x86.X86_REG_ECX), arguments))
            if i.mnemonic == "jmp":
                return made if counted == set(made.shares.values()) else None
            pushed.clear()
            registers.clear()
            held.clear()
        elif i.mnemonic == "jmp" and ops[0].type == x86.X86_OP_IMM:
            at = ops[0].imm
        elif i.mnemonic == "jne" and not zero:
            at = ops[0].imm
        elif i.mnemonic == "push":
            pushed.append(value(ops[0]) if ops[0].type != x86.X86_OP_MEM else None)
        elif i.mnemonic in ("nop", "pop", "jne"):
            pass
        elif i.mnemonic == "call" and ops[0].type == x86.X86_OP_IMM and ops[0].imm == at_exit:
            pushed.clear()
        elif i.mnemonic == "xor" and ops[0].type == ops[1].type == x86.X86_OP_REG and ops[0].reg == ops[1].reg:
            registers[ops[0].reg] = 0
            if ops[0].reg == x86.X86_REG_EAX:
                registers[x86.X86_REG_AX] = 0
        elif i.mnemonic in ("add", "mov") and ops[0].type == x86.X86_OP_REG and ops[0].reg in frame:
            pass                                # the stack's frame
        elif i.mnemonic == "mov" and ops[0].type == x86.X86_OP_MEM and ops[0].mem.base == x86.X86_REG_ESP \
                and not ops[0].mem.disp:
            pushed = [value(ops[1])]            # Intel's compiler puts an argument there
        elif i.mnemonic == "inc" and ops[0].type == x86.X86_OP_REG and ops[0].reg in counts:
            counts[ops[0].reg] = (counts[ops[0].reg][0], counts[ops[0].reg][1] + 1)
        elif i.mnemonic in ("add", "dec") and ops[0].type == x86.X86_OP_REG and ops[0].reg in registers:
            by = -1 if i.mnemonic == "dec" else value(ops[1])
            if by is None:
                return None
            registers[ops[0].reg] = registers[ops[0].reg] + by & 0xffffffff
            zero = registers[ops[0].reg] == 0
        elif i.mnemonic == "inc" and ops[0].type == x86.X86_OP_MEM and ops[0].mem.base in held:
            counted.add(held[ops[0].mem.base])
        elif i.mnemonic == "mov" and ops[0].type == x86.X86_OP_REG:
            registers.pop(ops[0].reg, None)
            held.pop(ops[0].reg, None)
            counts.pop(ops[0].reg, None)
            if ops[1].type == x86.X86_OP_MEM and ops[1].mem.base in held and not ops[1].mem.disp:
                counts[ops[0].reg] = (held[ops[1].mem.base], 0)
            elif ops[1].type == x86.X86_OP_MEM:
                source = place(ops[1])
                if source is None or ops[1].size != 4:
                    return None
                held[ops[0].reg] = source
            else:
                word = value(ops[1])
                if word is None:
                    return None
                registers[ops[0].reg] = word
        elif i.mnemonic == "mov":
            if ops[0].mem.base in held and not ops[0].mem.disp and ops[1].type == x86.X86_OP_REG \
                    and counts.get(ops[1].reg) == (held[ops[0].mem.base], 1):
                counted.add(held[ops[0].mem.base])
                continue
            to = place(ops[0])
            if to is None:
                return None
            if ops[1].type == x86.X86_OP_REG and ops[1].reg in held:
                made.shares[to] = held[ops[1].reg]
                continue
            word = value(ops[1])
            if word is None or ops[0].size != 4 and word:
                return None
            made.words[to & ~3 if not word else to] = word
        else:
            return None
    return None


# --- the tables --------------------------------------------------------------------

def field_given(original: Original, address: int) -> tuple[int, int, bool] | None:
    """Of a function that only gives a field of its object back: the field's
    offset, its size and whether it's signed."""
    code = original.read(address, 12)
    for bytes_, size, signed in ((b"\x8b", 4, False), (b"\x66\x8b", 2, False), (b"\x8a", 1, False),
                                 (b"\x0f\xb7", 2, False), (b"\x0f\xb6", 1, False),
                                 (b"\x0f\xbf", 2, True), (b"\x0f\xbe", 1, True)):
        rest = code.removeprefix(bytes_)
        if rest == code:
            continue
        if rest[0] == 0x41 and rest[2] == 0xc3:
            return rest[1], size, signed
        if rest[0] == 0x81 and rest[5] == 0xc3:
            return struct.unpack_from("<I", rest, 1)[0], size, signed
    return None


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
    def __init__(self, cxx: str, bits: int, objects: Path, sizes: dict[str, int], defined: list[str],
                 fastcall: set[str], pointers: set[str], numbers: set[str], layouts: dict[str, port_layout.Layout]) -> None:
        self.cxx, self.bits, self.objects = cxx, bits, objects
        self.out = objects / "tables"
        self.out.mkdir(exist_ok=True)
        self.original = Original()
        self.word = ".long" if bits == 32 else ".quad"
        self.size = bits // 8
        self.statics = static_members()
        # by their addresses
        self.tables = {names.old(name) for f in (game.ROOT / "src").iterdir() if f.suffix in (".h", ".cpp")
                       for name in re.findall(r'^extern "C" const Vftable (\w+);', f.read_text(), re.M)}
        self.fastcall = fastcall        # C names whose first argument is an object, as a member's is
        self.numbers = numbers          # and those that hold no address
        self.pointers = pointers        # globals src/ declares as pointers
        self.sizes = sizes              # as the original has them, with addresses of 4 bytes
        self.layouts = layouts          # and where their parts go, for 64 bits
        self.notes: dict[str, list[str]] = {}
        self.ours: dict[int, list[str]] = {}
        self.plain = demangled(defined)
        for symbol in defined:
            if NOT_NAMES.match(symbol):
                continue
            place = self.original.place(bare(self.plain[symbol]))
            if place is not None:
                self.ours.setdefault(place, []).append(symbol)
        self.vtables: dict[str, int] = {}   # symbol: address
        self.thunks: dict[str, str] = {}    # thunk: the function
        self.aliases: dict[str, str] = {}
        self.stubs: dict[str, str] = {}     # symbol: what it says
        self.globals: dict[str, int] = {}
        self.unplaced: set[str] = set()
        self.readers: dict[str, str] = {}   # functions that give a field, and how
        self.texts: dict[int, int] = {}     # texts only a table points at
        self.variables: set[int] = set()    # words only a table points at
        self.starts: list[Start] = []
        self.objects_of_starts: set[int] = set()
        # The compiler's own tables, which lack the overrides, give way to
        # the original's: a constructor of the compiler's stores them
        for symbol in defined:
            if symbol.startswith("_ZTV"):
                address = game.named(self.plain[symbol].removeprefix("vtable for "))
                if address is not None and address >= self.original.exe.code_end:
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
        return name in self.fastcall or self.member(symbol) and name not in self.statics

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
        """For 64 bits, a function that only gives a field, read where the
        class it's called for has it: the original's linker kept one for all
        the classes that have one at that offset. Its name, or None for
        another function."""
        if self.bits == 32:
            return None
        if found := field_given(self.original, address):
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
            self.readers[made] = (f"movq {place}(%rdi), %rax" if whole else f"movl {place}(%rdi), %eax" if size == 4 else
                                  f"mov{'s' if signed else 'z'}{'w' if size == 2 else 'b'}l {place}(%rdi), %eax")
            return made
        return None

    def vtable_symbol(self, address: int) -> str:
        for symbol, a in self.vtables.items():
            if a == address and not symbol.startswith("_ZTV"):
                return symbol
        symbol = f"moon_vtable_{address:08x}"
        self.vtables[symbol] = address
        return symbol

    def take(self, undefined: set[str]) -> None:
        """Finds a place for each undefined name."""
        plain = demangled(sorted(undefined))
        for symbol in sorted(undefined, key=by_address):
            name = plain[symbol]
            short = bare(name)
            if symbol.startswith("_ZTV"):
                address = game.named(short.removeprefix("vtable for "))
                if address is not None and address >= self.original.exe.code_end:
                    self.vtables[symbol] = address
                else:
                    self.stubs[symbol] = name
                continue
            address = self.original.place(short)
            if address is not None and (short.endswith("::vftable") or short in self.tables):
                self.vtables[symbol] = address
            elif short.endswith("::vftable"):
                self.vtables[symbol] = 0
                self.note("vtables without an address here", short)
            elif address is None:
                if re.search(r"(^|::)(LS)?DAT_[0-9a-f]{8}$", short):
                    self.globals[symbol] = 0
                    self.unplaced.add(symbol)
                    self.note("globals without an address here", short)
                else:
                    self.stubs[symbol] = name
            elif self.original.is_code(address):
                if address in self.ours:
                    self.plain.setdefault(symbol, name)
                    self.aliases[symbol] = (self.reader(symbol, address) if self.member(symbol) else None) \
                        or self.function(address, self.takes_object(symbol))
                else:
                    self.stubs[symbol] = f"{name} ({address:08x})"
            elif address >= self.original.exe.code_end:
                self.globals[symbol] = address
            else:
                self.stubs[symbol] = name

    # --- writing them

    def section(self, name: str, kind: str = "aw") -> str:
        """kind: aw data, bss, a constants (the vtables: the original's are read-only too), ax code."""
        of = {"aw": "data", "bss": "bss", "a": "rodata", "ax": "text"}[kind]
        flags = '"aw",@nobits' if kind == "bss" else f'"{kind}",@progbits'
        return f".section .{of}.{name},{flags}"

    def write_vtables(self) -> None:
        lines: list[str] = []
        done: set[str] = set()
        while todo := sorted(set(self.vtables) - done, key=by_address):
            for symbol in todo:
                done.add(symbol)
                address = self.vtables[symbol]
                if not address:
                    stub = f"moon_no_{symbol}"
                    self.stubs[stub] = f"a slot of {demangled([symbol])[symbol]}, which has no address here"
                    lines += [self.section(symbol, "a"), ".balign 8", f".globl {symbol}", f"{symbol}:"]
                    lines += [f"{self.word} {stub}"] * 400
                    continue
                slots = self.original.table(address)
                lines += [self.section(symbol, "a"), ".balign 8", f".globl {symbol}"]
                head = [f"{self.word} 0, 0"] if symbol.startswith("_ZTV") else []
                lines += [f"{symbol}:", *head]
                lines += [f"{self.word} {self.reader(symbol, a) or self.function(a, True, f'slot {i} of {address:08x}: {a:08x}')}"
                          for i, a in enumerate(slots)]
                if not slots:
                    self.note("vtables without a slot", f"{address:08x} {symbol}")
        (self.out / "vtables.s").write_text("\n".join(lines) + "\n")

    def entries(self) -> list[Entry]:
        """The globals by address, each with a size."""
        placed = sorted(((a, s) for s, a in self.globals.items() if s not in self.unplaced),
                        key=lambda e: (e[0], by_address(e[1])))
        found: list[Entry] = []
        for i, (address, symbol) in enumerate(placed):
            size = self.sizes.get(symbol)
            if size is None:
                text = None
                if self.original.read(address, 1) != b"\0":
                    import port
                    text = port.text_size(self.original.read(address, 0x1000))
                after = next((a for a, _ in placed[i + 1:] if a > address), address + 4)
                size = text or min(after - address, 0x40000)
                if text is None:
                    self.note("globals whose size is only where the next one is", f"{address:08x} {size} {symbol}")
            found.append(Entry(address, size, symbol))
        return sorted(found, key=lambda e: (e.address, -e.size))

    def at(self, e: Entry, offset: int) -> int:
        """Where a byte of a global is in ours."""
        if self.bits == 32:
            return offset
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
        """data.s and load.s. A word that's an address makes the thing it's
        the address of a name too, so the loading is worked out first."""
        while True:
            entries = self.entries()
            before = (len(self.texts), len(self.vtables))
            loads, addresses = self.loads(entries)
            if (len(self.texts), len(self.vtables)) == before:
                break
        data = [self.section("moon_unplaced", "bss"), ".balign 16"]
        for symbol in sorted(self.unplaced, key=by_address):
            data += [".balign 16", f".globl {symbol}", f"{symbol}:", f".skip {self.sizes.get(symbol, 64) * self.size // 4}"]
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
                if self.bits == 64 and self.wants_16(e) and (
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
            aligned = 16 if self.bits == 64 and self.reach(e, entries) >= 16 else min(16, max(4, e.address & -e.address))
            shift = self.shift(e, entries)
            data += [self.section(e.symbol, "bss"), f".balign {aligned}", *([f".skip {shift}"] if shift else []),
                     f".globl {e.symbol}", f"{e.symbol}:", f".skip {max(self.reach(e, entries), 1)}"]
        for address, size in sorted(self.texts.items()):
            name = f"moon_text_{address:08x}"
            data += [self.section(name, "bss"), ".balign 4", f".globl {name}", f"{name}:", f".skip {size}"]
        for address in sorted(self.variables):
            name = f"moon_word_{address:08x}"
            data += [self.section(name, "bss"), ".balign 8", f".globl {name}", f"{name}:", f".skip {self.size}"]
        for address in sorted(self.objects_of_starts):
            name = f"moon_object_{address:08x}"
            data += [self.section(name, "bss"), ".balign 8", f".globl {name}", f"{name}:", f".skip {64 * self.size}"]
        (self.out / "data.s").write_text("\n".join(data) + "\n")
        load = [".data", ".balign 8", ".globl moon_loads", "moon_loads:"]
        load += [f"{self.word} {name}, {address:#x}, {size}" for name, address, size in loads]
        load += [f"{self.word} 0, 0, 0", ".globl moon_addresses", "moon_addresses:"]
        load += [f"{self.word} {name} + {offset}, {target}" for name, offset, target in addresses]
        load += [f"{self.word} 0, 0", ".globl moon_vtables", "moon_vtables:"]
        head = 2 * self.bits // 8       # past the two words before gcc's table
        load += [f"{self.word} {symbol} + {head if symbol.startswith('_ZTV') else 0}, {address:#x}"
                 for symbol, address in sorted(self.vtables.items(), key=lambda e: by_address(e[0])) if address]
        load += [f"{self.word} 0, 0"]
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
        if self.bits == 32 or layout is None or layout.array:
            return 0
        inside = {-self.at(owner, e.address - owner.address) % 16 for e in entries
                  if owner.address < e.address and e.address + e.size <= owner.address + owner.size and self.wants_16(e)}
        return inside.pop() if len(inside) == 1 else 0

    def check_alias(self, owner: Entry, e: Entry) -> None:
        """Whether a global that lies in another has its addresses where the
        other has them."""
        layout = self.layouts.get(e.symbol)
        if self.bits == 32 or layout is None:
            return
        start = e.address - owner.address
        for p in layout.parts:
            if start + p.at32 >= owner.size:
                break
            if self.at(owner, start + p.at32) != self.at(owner, start) + p.at64:
                self.note("aliases that lie otherwise in 64 bits", f"{e.symbol}+{p.at32:#x} in {owner.symbol}+{start:#x}")
                break

    def target(self, word: int, entries: list[Entry]) -> str | None:
        """What a word that may be an address is the address of."""
        if self.original.is_code(word):
            if word in self.ours:
                return self.function(word, False)
            if word in self.original.exe.sizes:
                return self.function(word, False, f"{word:08x}, from a table")
            return None
        if word in self.original.slots:
            return self.vtable_symbol(word)
        for e in entries:
            if e.address == word:
                return e.symbol
        for e in entries:
            if e.address < word < e.address + e.size and e.size > 4:
                return self.named(e, word - e.address)
        size = self.original.string_at(word, any(e.address + e.size == word for e in entries))
        if size is not None:
            self.texts[word] = size
            return f"moon_text_{word:08x}"
        if word % 4 == 0 and self.original.starts_as_zero(word):
            self.variables.add(word)
            return f"moon_word_{word:08x}"
        return None

    def object_at(self, address: int, entries: list[Entry]) -> str:
        """A global by its address; one nobody names gets room of its own."""
        for e in entries:
            if e.address <= address < e.address + max(e.size, 1):
                return self.named(e, address - e.address)
        self.objects_of_starts.add(address)
        return f"moon_object_{address:08x}"

    def loads(self, entries: list[Entry]) -> tuple[list[tuple[str, int, int]], list[tuple[str, int, str]]]:
        loads: list[tuple[str, int, int]] = []
        addresses: list[tuple[str, int, str]] = []
        for e in entries:
            data = self.original.read(e.address, e.size)
            if not any(data):
                continue
            if self.bits == 64 and e.symbol in self.layouts:
                self.load_parts(e, data, entries, loads, addresses)
                continue
            loads.append((e.symbol, e.address, e.size))
            import port
            if e.symbol not in self.pointers and port.text_size(data) == e.size:
                continue
            if e.symbol in self.numbers:
                continue
            for offset in range(-e.address % 4, e.size - 3, 4):
                word = struct.unpack_from("<I", data, offset)[0]
                if not self.original.base + 0x1000 <= word < self.original.end:
                    continue
                target = self.target(word, entries)
                if target is None:
                    self.note("words that could be addresses, taken as numbers", f"{e.symbol}+{offset:#x} {word:08x}")
                else:
                    addresses.append((e.symbol, offset, target))
        for start in self.starts:
            for address, word in (start.stores.words if start.stores else {}).items():
                inside = next((e for e in entries if e.address <= address < e.address + e.size), None)
                if word == 0 or inside is None:
                    continue
                target = self.target(word, entries) if word > self.original.base else f"{word:#x}"
                if target is None:
                    self.note("words a start-up function stores, not known", f"{address:08x} {word:08x}")
                else:
                    addresses.append((inside.symbol, self.at(inside, address - inside.address), target))
            for call in start.stores.calls if start.stores else []:
                if call.on is not None:
                    self.object_at(call.on, entries)
                for a in call.arguments:
                    if self.original.base + 0x1000 <= a < self.original.end:
                        self.target(a, entries)     # it may be a text to load
        loads += [(f"moon_text_{a:08x}", a, size) for a, size in sorted(self.texts.items())]
        return loads, addresses

    def load_parts(self, e: Entry, data: bytes, entries: list[Entry], loads: list[tuple[str, int, int]],
                   addresses: list[tuple[str, int, str]]) -> None:
        """What a global starts with, part by part: numbers copied, addresses made ours."""
        for p in self.layouts[e.symbol].parts:
            piece = data[p.at32:p.at32 + p.size]
            if not any(piece):
                continue
            if not p.address:
                loads.append((f"{e.symbol} + {p.at64}", e.address + p.at32, len(piece)))
                for offset in range(-(e.address + p.at32) % 4, len(piece) - 3, 4):
                    word = struct.unpack_from("<I", piece, offset)[0]
                    if self.original.base + 0x1000 <= word < self.original.end and word % 4 == 0:
                        self.note("words that could be addresses, taken as numbers",
                                  f"{e.symbol}+{p.at32 + offset:#x} {word:08x}")
                continue
            word = struct.unpack("<I", piece.ljust(4, b"\0"))[0]
            target = self.target(word, entries) if self.original.base + 0x1000 <= word < self.original.end else None
            if target is None:
                self.note("addresses that start as a number", f"{e.symbol}+{p.at32:#x} {word:08x}")
            # -1 is a handle that's none (INVALID_HANDLE_VALUE), at any width
            addresses.append((e.symbol, p.at64, target or str(word - (word >> 31 << 32))))

    def find_starts(self) -> None:
        at_exit = self.original.place("FUN_0071e4c5")
        for address in startup_table(self.original):
            symbol = self.function(address, False) if address in self.ours else None
            stores = None if symbol else what_it_stores(self.original, address, at_exit, self.ours)
            self.starts.append(Start(address, symbol, stores))
            if symbol is None and stores is None:
                self.note("start-up functions nobody has written", f"{address:08x}")

    def write_starts(self) -> None:
        lines = [".data", ".balign 8", ".globl moon_starts", "moon_starts:"]
        code = [".text"]
        entries = self.entries()
        known = {address: symbol for symbol, address in self.globals.items()}
        for start in self.starts:
            if start.symbol is not None or start.stores is None:
                lines.append(f"{self.word} {start.symbol or 0}, {start.address:#x}")
            else:
                names = [(known[to], known[of]) for to, of in start.stores.shares.items() if to in known and of in known]
                if names or start.stores.calls:
                    name = f"moon_start_{start.address:08x}"
                    lines.append(f"{self.word} {name}, {start.address:#x}")
                    code += [f"{name}:"]
                    for to, of in names:
                        code += [f"movl {of}, %eax", f"movl %eax, {to}", "incl (%eax)"] if self.bits == 32 else \
                            [f"movq {of}(%rip), %rax", f"movq %rax, {to}(%rip)", "incl (%rax)"]
                    for call in start.stores.calls:
                        function = self.function(call.function, call.on is not None)
                        given = [self.object_at(call.on, entries)] if call.on is not None else []
                        given += [(self.target(a, entries) if a > self.original.base else None) or f"{a:#x}"
                                  for a in call.arguments]
                        if self.bits == 32:
                            code += [f"pushl ${g}" for g in reversed(given)]
                            code += [f"call {function}", f"addl ${4 * len(given)}, %esp"]
                        else:
                            code += ["subq $8, %rsp"]
                            code += [f"movabsq ${g}, {r}" for g, r in zip(given, ("%rdi", "%rsi", "%rdx", "%rcx"), strict=False)]
                            code += [f"call {function}", "addq $8, %rsp"]
                    code += ["ret"]
        lines.append(f"{self.word} 0, 0")
        digest = next(line.split()[0] for line in game.THIS.sums.read_text().splitlines()
                      if line.endswith("  " + game.EXE.name))
        lines += [".globl moon_executable", f'moon_executable: .asciz "{game.EXE.name}"',
                  ".globl moon_executable_sha1", f'moon_executable_sha1: .asciz "{digest}"']
        (self.out / "startup.s").write_text("\n".join(lines + code) + "\n")

    def write_stubs(self) -> None:
        # At even addresses: an odd one in a pointer to a member function is
        # a slot's place in the table
        lines: list[str] = []
        for symbol, target in sorted(self.aliases.items(), key=lambda e: by_address(e[0])):
            lines += [self.section(symbol, "ax"), ".balign 16", f".globl {symbol}", f"{symbol}: jmp {target}"]
        for name, how in sorted(self.readers.items()):
            lines += [self.section(name, "ax"), ".balign 16", f".globl {name}", f"{name}: {how}", "ret"]
        for thunk, target in sorted(self.thunks.items(), key=lambda e: by_address(e[0])):
            lines += [self.section(thunk, "ax"), ".balign 16", f".globl {thunk}", f"{thunk}:"]
            if self.bits == 32:     # eight words of arguments again, without the object
                lines += ["pushl 36(%esp)"] * 8 + [f"call {target}", "addl $32, %esp", "ret"]
            else:
                lines += [f"movq %{b}, %{a}" for a, b in
                          (("rdi", "rsi"), ("rsi", "rdx"), ("rdx", "rcx"), ("rcx", "r8"), ("r8", "r9"))]
                lines += [f"jmp {target}"]
        for symbol, say in sorted(self.stubs.items(), key=lambda e: by_address(e[0])):
            text = say.replace("\\", "\\\\").replace('"', '\\"')
            lines += [self.section(symbol, "ax"), ".balign 16", f".globl {symbol}", f"{symbol}:"]
            lines += ["pushl $1f", "call moon_missing", "addl $4, %esp"] if self.bits == 32 else \
                ["subq $8, %rsp", "leaq 1f(%rip), %rdi", "call moon_missing", "addq $8, %rsp"]
            lines += ["xorl %eax, %eax", "ret"]
            lines += [f'1: .asciz "{text}"']
        (self.out / "stubs.s").write_text("\n".join(lines) + "\n")

    def write_all(self) -> list[Path]:
        self.write_vtables()
        self.write_data()
        self.write_vtables()        # the tables that data points at
        self.write_starts()
        self.write_stubs()
        note = '\n.section .note.GNU-stack,"",@progbits\n'
        made: list[Path] = []
        for name in ("vtables", "data", "load", "startup", "stubs"):
            source = self.out / f"{name}.s"
            source.write_text(source.read_text() + note)
            obj = self.out / f"{name}.o"
            r = subprocess.run([self.cxx, f"-m{self.bits}", "-c", str(source), "-o", str(obj)],
                               capture_output=True, text=True)
            if r.returncode:
                raise LinkError(r.stderr[:2000])
            made.append(obj)
        return made

    def link(self, objs: list[Path], libraries: list[str], program: Path) -> None:
        self.find_starts()
        tables = self.write_all()
        for _ in range(20):
            r = subprocess.run([self.cxx, f"-m{self.bits}", "-no-pie", "-Wl,--gc-sections", "-Wl,--no-demangle",
                                "-Wl,--warn-unresolved-symbols", *map(str, objs), *map(str, tables), *libraries,
                                "-o", str(program)], capture_output=True, text=True)
            undefined = set(re.findall(r"undefined reference to [`']([^']+)'", r.stderr))
            if r.returncode:
                errors = [line for line in r.stderr.splitlines() if "undefined reference" not in line
                          and "in function" not in line]
                raise LinkError("\n".join(errors[:30]))
            if not undefined:
                break
            self.take(undefined)
            tables = self.write_all()
        else:
            raise LinkError(f"still undefined: {' '.join(sorted(undefined)[:20])}")
        (self.out / "notes.txt").write_text("".join(
            f"{kind} ({len(texts)}):\n" + "".join(f"  {t}\n" for t in texts) for kind, texts in self.notes.items()))
        (self.out / "stubs.txt").write_text("".join(f"{say}\n" for say in sorted(set(self.stubs.values()))))
