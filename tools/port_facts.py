#!/usr/bin/env python3
"""What the port's link knows of the original's layout (docs/PORT.md,
"Linking"): our functions' places, from config/ alone, so that the port is
built where the game isn't.

  port_facts.py make    the tables written anew from the player's executable,
                        after make import, make map and make classes
  port_facts.py check   whether they're what the executable says, and no
                        vtable its code stores is missing, cut or run together
  port_facts.py form    only whether they're whole, fit classes.tsv and have
                        every slot that src/'s classes declare (CI: needs no
                        executable, but g++)

  port-slots.tsv    which function stands in which slot of a class's vtable,
                    where it isn't the base class's
  port-starts.tsv   the functions the C runtime calls before WinMain, in order,
                    and those that only a global points at
  port-fields.tsv   the functions that only give a field of their object back

Each is of addresses, offsets and sizes, as config/classes.tsv and
functions.tsv are. Nothing in them is a value, a text or code of the game's:
those the port reads from the player's executable as it starts
(port/runtime/places.cpp). Before a row of another kind goes in, read
CLAUDE.md, "Nothing of the game".
"""
from __future__ import annotations

import argparse
import bisect
import re
import shutil
import struct
import subprocess
import sys
import tempfile
from collections.abc import Iterable
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
import game  # noqa: E402
import names  # noqa: E402
import symbols  # noqa: E402

SLOTS = game.CONFIG / "port-slots.tsv"
STARTS = game.CONFIG / "port-starts.tsv"
FIELDS = game.CONFIG / "port-fields.tsv"

ADDRESS = re.compile(r"[0-9a-f]{8}")
FIELD_KINDS = {"u32": (4, False), "u16": (2, False), "u8": (1, False), "s16": (2, True), "s8": (1, True)}

HEADS = {
    SLOTS: """\
# Which function stands in which slot of a vtable, by their addresses (tools/port_facts.py;
# docs/PORT.md, "Linking"). For a class of classes.tsv only the slots it adds or overrides,
# as many as its `new` column says; the others are its base's. For any other vtable all.
# Generated: make port-facts.
# Columns: vtable	slot	function
""",
    STARTS: """\
# Our functions that nothing in the code calls (tools/port_facts.py; docs/PORT.md, "Linking").
# start: the C runtime calls it before WinMain, in the order they have here, which is the
# linker's; pointed: a global starts with its address.
# Generated: make port-facts.
# Columns: function	how
""",
    FIELDS: """\
# The functions that do nothing but give a field of their object back (tools/port_facts.py;
# docs/PORT.md, "Linking"). The linker kept one for all classes with a field of that size at
# that offset; in 64 bits the offsets differ, so the port has one for each class.
# Generated: make port-facts.
# Columns: function	offset	field (its bits; u: the rest of the result is 0, s: the sign's)
""",
}


class FactsError(Exception):
    pass


class Field(NamedTuple):
    offset: int
    size: int
    signed: bool


class Class(NamedTuple):
    """A row of config/classes.tsv."""
    base: int | None
    slots: int
    new: int


def classes() -> dict[int, Class]:
    found: dict[int, Class] = {}
    for line in (game.CONFIG / "classes.tsv").read_text().splitlines():
        c = line.split("\t")
        if ADDRESS.fullmatch(c[0]):
            base = c[2].rstrip("?")
            found[int(c[0], 16)] = Class(int(base, 16) if ADDRESS.fullmatch(base) else None, int(c[3]), int(c[4]))
    return found


def rows(path: Path) -> list[list[str]]:
    if not path.exists():
        raise FactsError(f"no {path.relative_to(game.ROOT)}: make port-facts writes it, where the game is")
    return [line.split("\t") for line in path.read_text().splitlines() if line and line[0] != "#"]


# --- what the link reads -------------------------------------------------------------

def tables() -> dict[int, list[int]]:
    """{a vtable: the function in each of its slots}"""
    own: dict[int, dict[int, int]] = {}
    for vtable, slot, function in rows(SLOTS):
        own.setdefault(int(vtable, 16), {})[int(slot)] = int(function, 16)
    known = classes()
    made: dict[int, list[int]] = {}

    def table(vtable: int) -> list[int]:
        if vtable not in made:
            here, of = own.get(vtable, {}), known.get(vtable)
            if of is not None and len(here) != of.new:
                raise FactsError(f"{vtable:08x} has {of.new} slots of its own in classes.tsv, {len(here)} in "
                                 f"{SLOTS.name}: make port-facts")
            count = of.slots if of else len(here)
            slots = dict(enumerate(table(of.base)[:count] if of and of.base else [])) | here
            if sorted(slots) != list(range(count)):
                raise FactsError(f"{vtable:08x}: not each of its {count} slots has a function: make port-facts")
            made[vtable] = [slots[i] for i in range(count)]
        return made[vtable]

    return {vtable: table(vtable) for vtable in sorted(own.keys() | known.keys())}


def starts() -> tuple[list[int], list[int]]:
    """The functions called before WinMain, in order, and those a global points at."""
    found = rows(STARTS)
    return [int(f, 16) for f, how in found if how == "start"], [int(f, 16) for f, how in found if how == "pointed"]


def fields() -> dict[int, Field]:
    """{a function: the field it gives}"""
    return {int(f, 16): Field(int(offset, 0), *FIELD_KINDS[kind]) for f, offset, kind in rows(FIELDS)}


class Places:
    """Where src/'s names are in the original, as config/ says."""

    def __init__(self) -> None:
        self.names = symbols.addresses()
        self.code_end = game.TEXT[1]
        self.base, self.end = game.IMAGE

    def place(self, name: str) -> int | None:
        """The address of a plain name of src/'s."""
        found = None
        if re.fullmatch(r"[\w:]+", name):
            found = self.names.get(name)
            if found is None and (a := game.named(name)) is not None and self.base <= a < self.end:
                found = a
        if found is None and "::" in name:
            found = game.named(name.rsplit("::", 1)[1])
        return found

    def is_code(self, address: int) -> bool:
        return game.TEXT[0] <= address < self.code_end

    def filled(self, address: int) -> int:
        """How many bytes of data the executable's file has from there on: the rest starts as zero."""
        return next((end - address for start, end in game.FILLED if start <= address < end), 0)


def whole_table(found: dict[int, list[int]], address: int) -> list[int] | None:
    """The table at an address, or the one it's a slot of: a class whose first slot is
    another's can be named by the first of its own (WeatherEffect)."""
    return found.get(address) or next((slots for start, slots in found.items()
                                       if start < address < start + 4 * len(slots)), None)


def declared() -> dict[str, int]:
    """{a class of src/'s headers: how many slots it declares, its bases' with them}, as
    g++ lays them out."""
    import port
    headers = [f'#include "{f}"' for f in sorted((game.ROOT / "src").glob("*.h"))]
    with tempfile.TemporaryDirectory() as directory:
        probe = Path(directory) / "all.cpp"
        probe.write_text("\n".join(["#include <windows.h>", *headers]) + "\n")
        # (some headers are never in one file together and say so here: the classes come out all the same)
        said = subprocess.run(["g++", *port.flags("g++"), "-w", "-fdump-lang-class", "-fsyntax-only", str(probe)],
                              cwd=directory, capture_output=True, text=True, check=False).stderr
        dumps = list(Path(directory).glob("*.class"))
        text = dumps[0].read_text() if dumps else ""
    found: dict[str, int] = {}
    for m in re.finditer(r"^Vtable for ([\w:]+)\n.*: \d+ entries\n((?:.+\n)*)", text, re.M):
        found[m[1]] = sum(("::" in line or "__cxa_pure" in line) and "_ZTI" not in line for line in m[2].splitlines())
    if len(found) < 200:
        raise FactsError(f"g++ told of {len(found)} classes in src/'s headers only:\n" + "\n".join(said.splitlines()[:5]))
    return found


def cut_tables() -> list[str]:
    """The classes that declare slots their table hasn't got: a call of one, or of a slot
    that's in no table, would go anywhere."""
    places, found = Places(), tables()
    classes_of_ours = declared()
    wrong = []
    for name, count in sorted(classes_of_ours.items()):
        address = places.place(f"{name}::vftable")
        if address is None or address < places.code_end:
            continue            # (none of the original's, or a name taken from its constructor)
        slots = whole_table(found, address)
        if slots is None or len(slots) < count:
            wrong.append(f"{name} declares {count} slots, its vtable at {address:08x} has {len(slots or [])}")
    return wrong


# --- what the executable says --------------------------------------------------------

class Original(Places):
    """The player's executable, for the tools that look into it. The link doesn't."""

    def __init__(self) -> None:
        super().__init__()
        import exe
        self.exe = exe.Exe()
        self.pe = self.exe.pe
        self.known = classes()
        self.sections = [(self.base + (s.VirtualAddress or 0), max(s.Misc_VirtualSize or 0, s.SizeOfRawData or 0),
                          s.get_data()[:s.SizeOfRawData]) for s in self.pe.sections]

    def read(self, address: int, size: int) -> bytes:
        """The bytes the program finds there when it starts: 0 past what the file has."""
        for start, room, data in self.sections:
            if 0 <= address - start < room:
                return data[address - start:address - start + size].ljust(size, b"\0")
        return bytes(size)

    def words(self, address: int, count: int) -> list[int]:
        return list(struct.unpack(f"<{count}I", self.read(address, 4 * count)))

    def table(self, address: int, end: int | None = None) -> list[int]:
        """A vtable's slots; one that isn't in classes.tsv has them as far as
        there are functions, or to the end."""
        if address in self.known:
            return self.words(address, self.known[address].slots)
        count = 0
        while count < 512 and address + 4 * count != end and self.is_code(self.words(address + 4 * count, 1)[0]):
            count += 1
        return self.words(address, count)

    def is_taken(self, address: int) -> bool:
        """Whether the code takes an address, as what makes an object does its vtable's. A
        class of ours can also be named by a slot within another's vtable: such an address is
        only called through (call [address])."""
        text = self.pe.sections[0].get_data()
        return any(text[m.start() - 2:m.start()] != b"\xff\x15"
                   for m in re.finditer(re.escape(struct.pack("<I", address)), text))

    def stored_tables(self) -> dict[int, set[int]]:
        """{a vtable: where}: what the code stores as an object's first word (mov [x], table)
        that starts with a function."""
        section = self.pe.sections[0]
        text = section.get_data()
        start = self.base + (section.VirtualAddress or 0)
        found: dict[int, set[int]] = {}
        for m in re.finditer(rb"\xc7[\x00-\x07\x40-\x47\x80-\x87]", text):
            mode = text[m.start() + 1]
            at = m.end() + (mode & 7 == 4) + (4 if mode in (5, *range(0x80, 0x88)) else mode >> 6)
            word = int.from_bytes(text[at:at + 4], "little")
            if self.code_end <= word < self.end and word % 4 == 0 and self.is_code(self.words(word, 1)[0]):
                found.setdefault(word, set()).add(start + m.start())
        return found

    def field_given(self, address: int) -> Field | None:
        """Of a function that only gives a field of its object back: which."""
        code = self.read(address, 12)
        for start, size, signed in ((b"\x8b", 4, False), (b"\x66\x8b", 2, False), (b"\x8a", 1, False),
                                    (b"\x0f\xb7", 2, False), (b"\x0f\xb6", 1, False),
                                    (b"\x0f\xbf", 2, True), (b"\x0f\xbe", 1, True)):
            rest = code.removeprefix(start)
            if rest == code:
                continue
            if rest[0] == 0x41 and rest[2] == 0xc3:
                return Field(rest[1], size, signed)
            if rest[0] == 0x81 and rest[5] == 0xc3:
                return Field(struct.unpack_from("<I", rest, 1)[0], size, signed)
        return None

    def startup_table(self) -> list[int]:
        """The functions the C runtime's start calls before main: the longest of the ranges
        _initterm is given (push end; push begin; call)."""
        text = self.pe.sections[0].get_data()
        best: list[int] = []
        for m in re.finditer(rb"\x68(....)\x68(....)\xe8", text, re.S):
            end, begin = struct.unpack("<I", m[1])[0], struct.unpack("<I", m[2])[0]
            if self.code_end <= begin < end < self.end and (end - begin) % 4 == 0 and end - begin < 0x4000:
                words = self.words(begin, (end - begin) // 4)
                if all(w == 0 or self.is_code(w) for w in words) and len(words) > len(best):
                    best = words
        return [w for w in best if w]


def _source() -> str:
    """src/ with address names, whatever things are called there by now."""
    return "\n".join(names.source(f) for f in sorted((game.ROOT / "src").iterdir()) if f.suffix in (".h", ".cpp"))


def vtables_of_ours(original: Original) -> set[int]:
    """The vtables src/ names that classes.tsv doesn't have."""
    text = _source()
    ours = [f"{name}::vftable" for name in re.findall(r"^(?:class|struct) (?:__declspec\(\w+\) )?(\w+)", text, re.M)]
    ours += re.findall(r'^extern "C" const Vftable (\w+);', text, re.M)
    ours += [f"{name}::vftable" for name in set(re.findall(r"\bClass_[0-9a-f]{8}\b", text))]     # (a macro's)
    found = {a for name in ours if (a := original.place(name)) is not None and a >= original.code_end}
    return {a for a in found - original.known.keys() if original.is_taken(a)}


def pointed_functions(original: Original) -> list[int]:
    """The functions of ours whose address a global of src/'s starts with."""
    text = _source()
    found: set[int] = set()
    for name in sorted(set(re.findall(r"^extern .*\((?:__\w+ )?\*(?:const )?(\w+)(?:\[\w*\])*\)\(", text, re.M))):
        at = original.place(name)
        if at is not None and original.filled(at) and original.is_code(word := original.words(at, 1)[0]):
            found.add(word)
    return sorted(found)


def facts(original: Original) -> dict[Path, str]:
    """The tables as they should be."""
    others = vtables_of_ours(original)
    everything = sorted(original.known.keys() | others)
    after = dict(zip(everything, [*everything[1:], None], strict=True))
    slots: list[str] = []
    functions = set(original.exe.sizes)
    for vtable in everything:
        table = original.table(vtable, after[vtable])
        functions.update(table)
        base = original.known[vtable].base if vtable in original.known else None
        inherited = original.table(base) if base else []
        slots += [f"{vtable:08x}\t{i}\t{function:08x}" for i, function in enumerate(table)
                  if i >= len(inherited) or inherited[i] != function]
    kinds = {of: name for name, of in FIELD_KINDS.items()}
    given = [f"{function:08x}\t{field.offset:#x}\t{kinds[field.size, field.signed]}" for function in sorted(functions)
             if (field := original.field_given(function))]
    first = [f"{function:08x}\tstart" for function in original.startup_table()]
    first += [f"{function:08x}\tpointed" for function in pointed_functions(original)]
    return {path: HEADS[path] + "".join(f"{line}\n" for line in lines)
            for path, lines in ((SLOTS, slots), (STARTS, first), (FIELDS, given))}


def odd_tables(original: Original) -> list[str]:
    """Where the tables aren't those the code stores: one of our functions stores one that
    isn't there, or one ends before the functions do or runs on into the next."""
    found, stored = tables(), original.stored_tables()
    here = set(re.findall(r"\w+", _source()))       # (functions.tsv also has those that src/ had once)
    rows = [line.split("\t") for line in (game.CONFIG / "functions.tsv").read_text().splitlines() if ADDRESS.match(line)]
    ours = sorted(int(row[0], 16) for row in rows if not here.isdisjoint(row[1].split("::")))
    inside = {f: f + original.exe.sizes.get(f, 0) for f in ours}
    wrong = []
    for table in sorted(stored.keys() - found.keys()):
        for at in sorted(stored[table]):
            f = ours[bisect.bisect(ours, at) - 1]
            if f <= at < inside[f]:
                wrong.append(f"{table:08x}, stored by {f:08x}, isn't in the tables")
    for table, slots in found.items():
        end = table + 4 * len(slots)
        if within := [t for t in stored if table < t < end]:
            wrong.append(f"{table:08x} runs on over {min(within):08x}")
        elif end not in stored and end not in found and original.is_code(original.words(end, 1)[0]):
            wrong.append(f"{table:08x} has {len(slots)} slots, and a function follows")
    return wrong


def filled(original: Original) -> tuple[tuple[int, int], ...]:
    """What game.py's `filled` should be: the data the file has, up to what starts as zero."""
    found: list[tuple[int, int]] = []
    resources = original.pe.OPTIONAL_HEADER.DATA_DIRECTORY[2].VirtualAddress
    for s in original.pe.sections[1:]:
        if s.VirtualAddress == resources:
            continue
        start = original.base + (s.VirtualAddress or 0)
        end = start + (s.SizeOfRawData or 0)
        if found and found[-1][1] == start:
            start = found.pop()[0]
        found.append((start, end))
    return tuple(found)


def differences(old: Iterable[str], new: Iterable[str]) -> str:
    before, after = set(old), set(new)
    some = [f"  not in the executable: {line}" for line in sorted(before - after)[:3]]
    some += [f"  missing: {line}" for line in sorted(after - before)[:3]]
    return "\n".join(some or ["  the order"])


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("command", choices=("make", "check", "form"))
    command = parser.parse_args().command
    if command == "form":
        try:
            print(f"port-facts: {len(tables())} vtables, {len(starts()[0])} functions before WinMain, "
                  f"{len(fields())} that give a field: ok")
            if shutil.which("g++") is None:
                print("port-facts: the slots src/ declares NOT CHECKED against them: no g++")
            elif wrong := cut_tables():
                print("\n".join(f"port-facts: {line}" for line in wrong))
                return 1
        except (FactsError, KeyError, ValueError) as e:
            print(f"port-facts: {e}")
            return 1
        return 0
    if not game.EXE.exists():
        print(f"port-facts: {game.missing()}")
        return 1
    original = Original()
    if not original.exe.sizes:          # (which functions there are is the map's: with fewer, fewer give a field)
        print("port-facts: no build/lostsouls/map/: make map")
        return 1
    bad = 0
    if filled(original) != game.FILLED:
        print("port-facts: tools/game.py's `filled` should be "
              + ", ".join(f"({a:#010x}, {b:#010x})" for a, b in filled(original)))
        bad += 1
    for path, text in facts(original).items():
        old = path.read_text() if path.exists() else ""
        if command == "make":
            path.write_text(text)
        elif old != text:
            print(f"port-facts: {path.relative_to(game.ROOT)} isn't what the executable says: make port-facts\n"
                  + differences(old.splitlines(), text.splitlines()))
            bad += 1
        print(f"port-facts: {path.name}: {sum(line[0] != '#' for line in text.splitlines())} rows, {len(text)} bytes")
    for line in odd_tables(original):
        print(f"port-facts: {line}")
        bad += 1
    return bad > 0


if __name__ == "__main__":
    sys.exit(main())
