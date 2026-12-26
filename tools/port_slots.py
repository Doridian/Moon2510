"""The slots our classes declare against the functions the original's vtables
have there (docs/PORT.md, "Vtables").

The port's vtables are the original's, with our function for each address
(tools/port_link.py), so nothing but this notices a slot declared with a
number where the function takes an address, or with fewer arguments than it
has. The first cuts the address: the original's had 32 bits.

  port.py slots [--cxx clang++]
        build/lostsouls/port/slots.tsv: file, class, slot, address, what's
        wrong, the declaration, the function. 1 if there are any.

What counts: "cut" (a slot that the table ends before), "count" (another number of arguments), "kind" (an address where
the other has a number, or a structure), and "class" (the function's class
isn't among the bases of the vtable's: a body the linker shared between
classes, right only as long as their layouts agree), "points" (an object's
address taken for that of something laid out otherwise in 64 bits: `int *` for
a class with an address in it) and "result" (a number
given back where the slot has an address, or the other way round, or nothing:
only in slots whose result a virtual call looks at, tools/port_width.py). A
function that looks at nothing it's given is fine whatever a slot says.

Of the shared bodies only those are listed whose object isn't laid out alike
in both classes (`alike`): each field the original's code looks at has to be in
the same place in 64 bits, an address in both or in neither, and of things laid
out alike. One that only gives a field back isn't used: the linker
makes one for the class (port_link.py's `reader`).
"""
from __future__ import annotations

import re
import subprocess
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from typing import NamedTuple

import capstone
import names
import port
import port_facts
import port_layout
import port_link
import port_width


class Layout(NamedTuple):
    slots: list[str]        # the declarations
    bases: set[str]         # the class and its bases


class Wrong(NamedTuple):
    file: str
    name: str
    slot: int
    address: int
    why: str
    declared: str
    function: str


def layouts_in(cxx: str, file: str, classes: list[str]) -> dict[str, Layout]:
    """Each class's slots as clang lays them out, in a file that declares it."""
    probe = port.objects(cxx) / f"{file}.slots.cpp"
    text = [f'#include "{port.ROOT / "src" / file}.cpp"']
    text += [f"namespace moon_slots {{ struct D{i} : ::{names.shown(c)} {{ D{i}(); }}; D{i}::D{i}() {{}} }}"
             for i, c in enumerate(classes)]
    probe.write_text("\n".join(text) + "\n")
    out = subprocess.run([cxx, *port.flags(cxx), "-w", "-ferror-limit=0", "-Xclang", "-fdump-vtable-layouts",
                          "-Xclang", "-fdump-record-layouts", "-c", str(probe), "-o", "/dev/null"],
                         capture_output=True, text=True).stdout
    out = names.names().old_text(out)
    bases: dict[int, set[str]] = {}
    for m in re.finditer(r"\| struct moon_slots::D(\d+)\n(.*?)\n\n", out, re.S):
        bases[int(m[1])] = set(
            re.findall(r"\| +(?:class|struct) ([\w:<>, ]+?) \((?:primary )?base\)", m[2]))
    found: dict[str, Layout] = {}
    for m in re.finditer(r"Vtable for 'moon_slots::D(\d+)' \(\d+ entries\)\.\n(.*?)\n\n", out, re.S):
        slots = [s for s in re.findall(r"^\s*\d+ \| (.*)$", m[2], re.M)
                 if "(" in s and "offset_to_top" not in s and not s.endswith(" RTTI")]
        found[classes[int(m[1])]] = Layout(slots, bases.get(int(m[1]), set()))
    return found


def arguments(name: str) -> list[str]:
    """The types between a declaration's last brackets."""
    m = re.search(r"\((.*)\)(?: const)?(?: \[.*\])?$", name)
    found: list[str] = []
    depth, start = 0, 0
    inside = m[1] if m else ""
    for i, c in enumerate(inside + ","):
        depth += (c in "(<") - (c in ")>")
        if c == "," and not depth:
            found.append(inside[start:i].strip())
            start = i + 1
    return [a for a in found if a and a != "void"]


def kind(argument: str) -> str:
    if "*" in argument or "&" in argument:
        return "address"
    return "number" if re.fullmatch(r"(?:unsigned |signed )?(?:char|short|int|long|long long|bool|wchar_t|unsigned|BYTE|WORD|DWORD|UINT|LONG|BOOL|WCHAR|CHAR)",
                                    argument) else argument


def pointee(argument: str) -> str | None:
    """What an address given is of, as the layouts name it; None for a number,
    or an address of an address."""
    if len(re.findall(r"[*&]", argument)) != 1:
        return None
    return re.sub(r"\b(?:const|class|struct|enum) ?|\s*[*&].*", "", argument).strip()


def points(declared: str, function: str, classes: dict[str, port_layout.Layout]) -> bool:
    """Whether a slot is given a class's object that the function takes for
    something else, which in 64 bits lies otherwise: numbers, where the class
    has an address, or a class with its fields in other places."""
    one, other = pointee(declared), pointee(function)
    if one is None or other is None or one == other or "void" in (one, other):
        return False
    a, b = (classes.get(f"class {x}") for x in (one, other))
    if a and b:
        together = min(a.size32, b.size32)
        return [(p.at32, p.at64, p.address) for p in a.parts if p.at32 < together and p.address] != \
            [(p.at32, p.at64, p.address) for p in b.parts if p.at32 < together and p.address]
    there = a or b
    return there is not None and there.size32 != there.size64 and kind(other if a else one) == "number"


def owner(member: str) -> str:
    return member.split("(")[0].rsplit("::", 1)[0]


def blind(original: port_facts.Original, address: int) -> bool:
    """Whether a function looks at nothing it's given: it's a constant or
    nothing, and the return."""
    machine = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    for i in machine.disasm(original.read(address, 24), address):
        if i.mnemonic == "ret":
            return True
        constant = i.mnemonic in ("mov", "or") and re.fullmatch(r"(?:eax|al), (?:-?\d+|0x[0-9a-f]+)", i.op_str)
        frame = (i.mnemonic, i.op_str) in (("push", "ebp"), ("mov", "ebp, esp"), ("pop", "ebp"))
        if not (constant or frame or i.mnemonic in ("xor", "sub") and len(set(i.op_str.split(", "))) == 1):
            return False
    return False


def looked_at(original: port_facts.Original, address: int) -> set[int]:
    """The offsets a function reads or writes in the object it's called on, as
    far as its registers and locals hold it; not what it calls does there."""
    machine = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    holds, found, end = {"ecx"}, set(), address
    for i in machine.disasm(original.read(address, 0x1000), address):
        for base, offset in re.findall(r"\[(e\w\w)(?: \+ (0x[0-9a-f]+|\d+))?\]", i.op_str):
            if base in holds and i.mnemonic != "lea":
                found.add(int(offset or "0", 0))
        to, _, value = (a.split("ptr ")[-1] for a in i.op_str.partition(", "))
        if i.mnemonic == "call":
            holds -= {"eax", "ecx", "edx"}
        elif i.mnemonic == "mov" and value in holds:
            holds.add(to)
        elif i.mnemonic not in ("cmp", "test", "push", "ret"):
            holds.discard(to)
        if i.mnemonic[0] == "j" and i.op_str.startswith("0x"):
            end = max(end, int(i.op_str, 16))
        if i.mnemonic in ("ret", "jmp") and i.address >= end:
            break
    return found


def alike(one: port_layout.Layout | None, other: port_layout.Layout | None, offsets: set[int]) -> bool:
    """Whether two classes have the same at each of the offsets, in 64 bits."""
    def there(layout: port_layout.Layout, offset: int) -> object:
        part = next((p for p in reversed(layout.parts) if p.at32 <= offset), None)
        return port_layout.place(layout, offset), part and (part.address, part.of)
    return one is not None and other is not None and all(there(one, o) == there(other, o) for o in offsets)


def results() -> dict[str, str]:
    """What the functions of src/'s classes give back, by CLASS::NAME: an
    address or not. A type's own words, before the name."""
    found: dict[str, str] = {}
    for f in sorted((port.ROOT / "src").iterdir()):
        within = ""
        for line in f.read_text().splitlines() if f.suffix in (".h", ".cpp") else ():
            if m := re.match(r"(?:class|struct) (?:__declspec\(\w+\) )?(\w+)", line):
                within = m[1]
            elif within and (m := re.match(r"\s+((?:[\w:<>]+ )+[*&]*)(?:__\w+ )*(\w+)\([^;]*\)(?: const)?;", line)):
                found[names.old(f"{within}::{m[2]}")] = kind(re.sub(r"\b(?:virtual|static|__\w+|const|class|struct) ?", "", m[1]).strip())
    return found


def check(cxx: str) -> tuple[list[Wrong], int]:
    """The slots that are wrong, and how many were looked at."""
    original = port_facts.Original()
    out = port.objects(cxx)
    users: dict[str, list[str]] = {}
    ours: dict[int, list[str]] = {}
    symbols: dict[str, str] = {}
    known = port.blocked()
    for source in sorted((port.ROOT / "src").glob("*.cpp")):
        if source.name in known:
            continue
        for how, symbol in port.nm(port.object_of(out, source)):
            symbols[symbol] = symbols.get(symbol, "U") if how == "U" else how
            if symbol.endswith("7vftableE"):
                users.setdefault(symbol, []).append(source.stem)
    plain = port_link.demangled(sorted(symbols))
    for symbol, how in symbols.items():
        if how in "TtWV" and not port_link.NOT_NAMES.match(symbol):
            place = original.place(port_link.bare(plain[symbol]))
            if place is not None:
                ours.setdefault(place, []).append(plain[symbol])
    wanted: dict[str, list[str]] = {}
    for symbol, files in users.items():
        wanted.setdefault(files[0], []).append(plain[symbol].removesuffix("::vftable"))
    layouts: dict[str, Layout] = {}
    home: dict[str, str] = {}
    with ThreadPoolExecutor(8) as pool:
        for file, found in zip(wanted, pool.map(lambda w: layouts_in(cxx, *w), wanted.items()), strict=True):
            layouts.update(found)
            home.update(dict.fromkeys(found, file))
    wrong: list[Wrong] = []
    looked = 0
    gives = results()
    read = {names.old(a) for kind_, _, _, a, _, _ in port_width.read(port_width.sources())[0] if kind_ == "result"}
    classes = port.layouts_of(cxx, {f.stem: [] for f in (port.ROOT / "src").glob("*.cpp") if f.name not in known}, {},
                              {owner(m) for found in ours.values() for m in found if "::" in m.split("(")[0]} | set(layouts))
    tables = port_facts.tables()
    for name, layout in sorted(layouts.items()):
        address = original.place(f"{name}::vftable")
        if address is None:
            continue
        table = port_facts.whole_table(tables, address) or original.table(address)
        if len(table) < len(layout.slots):
            wrong.append(Wrong(home[name], name, len(table), 0, "cut", layout.slots[len(table)], "none: the table ends before it"))
        for i, (function, declared) in enumerate(zip(table, layout.slots, strict=False)):
            members = [f for f in ours.get(function, []) if "::" in f.split("(")[0]]
            if not members:
                continue            # a C function: its symbol has no types to look at
            looked += 1
            if blind(original, function) or original.field_given(function):
                continue
            returned = kind(re.sub(r"\b(?:const|class|struct) ?", "", declared.split("(")[0].rsplit(" ", 1)[0] +
                                   re.sub(r"\w.*", "", declared.split("(")[0].rsplit(" ", 1)[-1])).strip())
            for m in members:
                given_back = gives.get(m.split("(")[0], returned)
                if given_back != returned and re.findall(r"[\w:]+", declared.split("(")[0])[-1] in read:
                    wrong.append(Wrong(home[name], name, i, function, "result", declared, f"{gives[m.split('(')[0]]} {m}"))
            given = [kind(a) for a in arguments(declared)]
            reasons = {m: "count" if len(arguments(m)) != len(given) else
                       "kind" if [kind(a) for a in arguments(m)] != given else
                       "points" if any(points(a, b, classes) for a, b in
                                       zip(arguments(declared), arguments(m), strict=True)) else
                       "class" if owner(m) not in layout.bases else "" for m in members}
            if "" not in reasons.values():
                fields = looked_at(original, function)
                if any(why == "class" and alike(classes.get(f"class {owner(m)}"), classes.get(f"class {name}"), fields)
                       for m, why in reasons.items()):
                    continue
                member = min(members, key=lambda m: ("class", "points", "kind", "count").index(reasons[m]))
                wrong.append(Wrong(home[name], name, i, function, reasons[member], declared, member))
    return wrong, looked


def write(path: Path, wrong: list[Wrong]) -> None:
    path.write_text("".join(f"{w.file}\t{w.name}\t{w.slot}\t{w.address:08x}\t{w.why}\t{w.declared}\t{w.function}\n"
                            for w in sorted(wrong)))
