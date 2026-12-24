"""The slots our classes declare against the functions the original's vtables
have there (docs/PORT.md, "Vtables").

The port's vtables are the original's, with our function for each address
(tools/port_link.py), so nothing but this notices a slot declared with a
number where the function takes an address, or with fewer arguments than it
has. On 32 bits the first does no harm; on 64 bits it cuts the address.

  port.py slots [--cxx clang++] [--bits 32]
        build/<game>/port/slots.tsv: file, class, slot, address, what's
        wrong, the declaration, the function. 1 if there are any.

What counts: "count" (another number of arguments), "kind" (an address where
the other has a number, or a structure), and "class" (the function's class
isn't among the bases of the vtable's: a body the linker shared between
classes, right only as long as their layouts agree). A function that looks
at nothing it's given is fine whatever a slot says.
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
import port_link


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


def layouts_in(cxx: str, bits: int, file: str, classes: list[str]) -> dict[str, Layout]:
    """Each class's slots as clang lays them out, in a file that declares it."""
    probe = port.objects(cxx, bits) / f"{file}.slots.cpp"
    text = [f'#include "{port.ROOT / "src" / file}.cpp"']
    text += [f"namespace moon_slots {{ struct D{i} : ::{names.shown(c)} {{ D{i}(); }}; D{i}::D{i}() {{}} }}"
             for i, c in enumerate(classes)]
    probe.write_text("\n".join(text) + "\n")
    out = subprocess.run([cxx, *port.flags(cxx, bits), "-w", "-ferror-limit=0", "-Xclang", "-fdump-vtable-layouts",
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


def blind(original: port_link.Original, address: int) -> bool:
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


def check(cxx: str, bits: int) -> tuple[list[Wrong], int]:
    """The slots that are wrong, and how many were looked at."""
    original = port_link.Original()
    out = port.objects(cxx, bits)
    users: dict[str, list[str]] = {}
    ours: dict[int, list[str]] = {}
    symbols: dict[str, str] = {}
    known = port.blocked(bits)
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
        for file, found in zip(wanted, pool.map(lambda w: layouts_in(cxx, bits, *w), wanted.items()), strict=True):
            layouts.update(found)
            home.update(dict.fromkeys(found, file))
    wrong: list[Wrong] = []
    looked = 0
    for name, layout in sorted(layouts.items()):
        address = original.place(f"{name}::vftable")
        if address is None:
            continue
        for i, (function, declared) in enumerate(zip(original.table(address), layout.slots, strict=False)):
            members = [f for f in ours.get(function, []) if "::" in f.split("(")[0]]
            if not members:
                continue            # a C function: its symbol has no types to look at
            looked += 1
            if blind(original, function):
                continue
            given = [kind(a) for a in arguments(declared)]
            reasons = {m: "count" if len(arguments(m)) != len(given) else
                       "kind" if [kind(a) for a in arguments(m)] != given else
                       "class" if m.split("(")[0].rsplit("::", 1)[0] not in layout.bases else "" for m in members}
            if "" not in reasons.values():
                member = min(members, key=lambda m: ("class", "kind", "count").index(reasons[m]))
                wrong.append(Wrong(home[name], name, i, function, reasons[member], declared, member))
    return wrong, looked


def write(path: Path, wrong: list[Wrong]) -> None:
    path.write_text("".join(f"{w.file}\t{w.name}\t{w.slot}\t{w.address:08x}\t{w.why}\t{w.declared}\t{w.function}\n"
                            for w in sorted(wrong)))
