#!/usr/bin/env python3
"""The classes of src/ that VC6 and g++ -m32 lay out differently (docs/PORT.md).

  port_vc6.py [--jobs N] [-v]

g++ puts an __int64 or a double in a class at 4 bytes, VC6 at 8. Within the port that
does no harm, until the same bytes are read by another declaration: one of the
two that the game has for a thing, a file's, the original's data. So each class
should come out the same from both.

g++'s side is the debugging information of each source compiled for i386, as
tools/port.py's link asks for the original's layout (types_probe). VC6's (tools/vc6.sh) is a file made for each source, with
the source in it and a table of what VC6 says of the sizes and offsets. A field
that only one of the two has (#ifdef PORT) is told as such.
"""
from __future__ import annotations

import argparse
import os
import re
import struct
import subprocess
import sys
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
import port  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
MARK = 0x4C36D005               # before each class's numbers
MISSING = 0xFFFFFFFF
# What may differ: one declaration only, which nothing else's bytes are read by
KNOWN = {
    "GameFont": "an unsigned __int64 array after an odd number of ints; made by its size, read by its fields",
    "ShownFilm": "an __int64, by which VC6 ends it on 8 bytes; one global, zero at the start",
    "Shot": "a pointer to a member function: 8 bytes in g++, 4 in VC6",
    "Building": "a pointer to a member function, as a shot's",
    "MineLayer": "a vehicle's __int64s, by which VC6 ends it on 8 bytes; made by its size there (ROOM_OF)",
    "SupplyVehicle": "a vehicle's __int64s, as a mine layer's",
    "_finddata_t": "the C runtime's, the port's own there (port/include/)",
}


class Field(NamedTuple):
    name: str
    at: int


class Class(NamedTuple):
    name: str
    size: int
    fields: tuple[Field, ...]
    wide: bool                  # it has an __int64 or a double itself


DIE = re.compile(r"^ <([0-9a-f]+)><([0-9a-f]+)>: Abbrev Number: (\d+)(?: \((DW_TAG_\w+)\))?")
ATTRIBUTE = re.compile(r"^    <[0-9a-f]+>\s+(DW_AT_\w+)\s*:\s?(.*)$")
STRING = re.compile(r"^(?:\(\w+\) )?(?:\((?:indirect (?:line )?string, )?offset: \w+\): )?(.*)$")
RECORDS = ("DW_TAG_structure_type", "DW_TAG_class_type", "DW_TAG_union_type")


class Die:
    def __init__(self, at: int, tag: str, parent: Die | None) -> None:
        self.at, self.tag, self.parent = at, tag, parent
        self.values: dict[str, str] = {}
        self.members: list[Die] = []

    def text(self, key: str) -> str:
        value = self.values.get(key, "")
        found = STRING.match(value)
        return (found[1] if found else value).strip()

    def number(self, key: str) -> int | None:
        found = re.match(r"(?:\((?:data\d|sdata|udata|implicit_const)\)\s*)?(0x[0-9a-f]+|\d+)", self.values.get(key, ""))
        return int(found[1], 0) if found else None

    def refers(self) -> int | None:
        found = re.search(r"<0x([0-9a-f]+)>", self.values.get("DW_AT_type", ""))
        return int(found[1], 16) if found else None


def classes_of(obj: Path) -> list[Class]:
    """The classes an object's debugging information has whole."""
    r = subprocess.run(["readelf", "--debug-dump=info", "-W", str(obj)], capture_output=True, text=True, errors="replace")
    dies: dict[int, Die] = {}
    stack: list[Die] = []
    die: Die | None = None
    for line in r.stdout.splitlines():
        if found := DIE.match(line):
            if not found[4]:
                die = None
                continue
            level = int(found[1], 16)
            del stack[level:]
            die = Die(int(found[2], 16), found[4], stack[-1] if stack else None)
            stack.append(die)
            dies[die.at] = die
            if die.parent and die.tag in ("DW_TAG_member",) and die.parent.tag in RECORDS:
                die.parent.members.append(die)
        elif die and (found := ATTRIBUTE.match(line)):
            die.values[found[1]] = found[2]

    def is_wide(at: int | None) -> bool:
        while at is not None and at in dies:
            t = dies[at]
            if t.tag == "DW_TAG_base_type":
                return t.number("DW_AT_byte_size") == 8
            if t.tag not in ("DW_TAG_typedef", "DW_TAG_const_type", "DW_TAG_volatile_type", "DW_TAG_array_type"):
                return False
            at = t.refers()
        return False

    out = []
    for die in dies.values():
        size = die.number("DW_AT_byte_size")
        if die.tag not in RECORDS or "DW_AT_declaration" in die.values or size is None or not die.text("DW_AT_name"):
            continue
        name, above, local = die.text("DW_AT_name"), die.parent, False
        while above and above.tag != "DW_TAG_compile_unit":
            if above.tag not in (*RECORDS, "DW_TAG_namespace") or not above.text("DW_AT_name"):
                local = True
                break
            name = f"{above.text('DW_AT_name')}::{name}"
            above = above.parent
        if local or name.startswith(("std::", "__")):
            continue
        fields = []
        for m in die.members:
            field = m.text("DW_AT_name")
            if not field or field.startswith("_vptr") or "DW_AT_bit_size" in m.values or "DW_AT_external" in m.values:
                continue
            fields.append(Field(field, m.number("DW_AT_data_member_location") or 0))
        out.append(Class(name, size, tuple(fields), any(is_wide(m.refers()) for m in die.members)))
    return out


def probe_text(source: Path, classes: list[Class], without: set[tuple[int, int]]) -> tuple[str, dict[int, tuple[int, int]]]:
    """A file with VC6's numbers of the classes, and which line has which:
    a class's index and its field's, -1 for its size."""
    lines = ["#define private public", "#define protected public", f'#include "{source}"', "#pragma warning(disable: 4311)"]
    places: dict[int, tuple[int, int]] = {}
    for i, c in enumerate(classes):
        if (i, -1) in without:
            continue
        lines += [f"typedef {c.name} Probed{i};", f"extern const unsigned probe_{i}[];", f"const unsigned probe_{i}[] = {{",
                  f"{MARK:#x}, {i}, {len(c.fields)},", f"sizeof(Probed{i}),"]
        for line in (len(lines) - 4, len(lines) - 2, len(lines)):
            places[line] = i, -1
        for k, f in enumerate(c.fields):
            lines.append(f"{MISSING:#x}," if (i, k) in without else f"(unsigned)&((Probed{i} *)0)->{f.name},")
            places[len(lines)] = i, k
        lines.append("0 };")
    return "\n".join(lines) + "\n", places


def vc6_of(source: Path, classes: list[Class], out: Path) -> dict[int, list[int]]:
    """By a class's index its size and its fields' offsets, from VC6."""
    without: set[tuple[int, int]] = set()
    probe, obj = out / f"{source.stem}.cpp", out / f"{source.stem}.obj"
    for _ in range(40):
        text, places = probe_text(source, classes, without)
        probe.write_text(text)
        obj.unlink(missing_ok=True)
        r = subprocess.run([str(ROOT / "tools" / "vc6.sh"), "/nologo", "/c", "/Oy-", f"/Fo{obj.relative_to(ROOT)}", str(probe.relative_to(ROOT))],      # an absolute one looks like an option
                           capture_output=True, text=True, errors="replace", cwd=ROOT)
        if obj.exists():
            break
        bad = {places[n] for n in map(int, re.findall(rf"{re.escape(probe.name)}\((\d+)\) : (?:fatal )?error", r.stdout, re.I))
               if n in places}
        if not bad - without:
            print(f"port_vc6: {source.name}: VC6 doesn't compile it: {(r.stdout + r.stderr).strip()[-300:]}")
            return {}
        without |= bad
    else:
        return {}
    data = obj.read_bytes()
    found = {}
    at = 0
    while (at := data.find(struct.pack("<I", MARK), at)) >= 0:
        _, i, count = struct.unpack_from("<III", data, at)
        if i < len(classes) and count == len(classes[i].fields):
            found[i] = list(struct.unpack_from(f"<{count + 1}I", data, at + 12))
        at += 4
    return found


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--jobs", type=int, default=4)
    ap.add_argument("-v", action="store_true", help="every field that differs, not the first only")
    args = ap.parse_args()
    out = port.objects("g++", original=True) / "vc6"
    out.mkdir(parents=True, exist_ok=True)
    sources = [s for s in sorted((ROOT / "src").glob("*.cpp")) if s.name not in port.blocked()]

    def ours(source: Path) -> list[Class]:
        obj = port.types_probe("g++", source, [], original=True)
        if obj is None:
            raise SystemExit(f"port_vc6: {source.name} doesn't compile")
        return classes_of(obj)
    with ThreadPoolExecutor(args.jobs) as pool:
        read = dict(zip(sources, pool.map(ours, sources), strict=True))
    # Each class once; the sources with the most new ones first
    left = {(c.name, c.size, c.fields): c for cs in read.values() for c in cs}
    chosen: dict[Path, list[Class]] = {}
    for source in sorted(sources, key=lambda s: -len(read[s])):
        mine = [c for c in read[source] if left.pop((c.name, c.size, c.fields), None)]
        if mine:
            chosen[source] = mine
    os.environ.setdefault("WINEDEBUG", "-all")
    with ThreadPoolExecutor(args.jobs) as pool:
        answers = list(pool.map(lambda s: vc6_of(s, chosen[s], out), chosen))
    compared = wide = 0
    unread: list[str] = []
    bad: dict[str, list[str]] = {}
    for (source, classes), found in zip(chosen.items(), answers, strict=True):
        for i, c in enumerate(classes):
            if i not in found:
                unread.append(c.name)
                continue
            compared += 1
            size, *offsets = found[i]
            if len(offsets) > 1 and not any(offsets):       # VC6 writes some when the program starts: a reference's class
                compared -= 1
                unread.append(c.name)
                continue
            wide += c.wide
            what = [f"{f.name} at {f.at:#x}, VC6's at {at:#x}" for f, at in zip(c.fields, offsets, strict=True)
                    if at not in (f.at, MISSING)]
            only = [f.name for f, at in zip(c.fields, offsets, strict=True) if at == MISSING]
            if size != c.size:
                what.insert(0, f"{c.size:#x} bytes, VC6's {size:#x}")
            if what:
                shown = what if args.v else what[:2] + ([f"and {len(what) - 2} more"] if len(what) > 2 else [])
                bad[c.name] = [f"{c.name} ({source.name}){' [int64 or double]' if c.wide else ''}: " + "; ".join(shown)
                               + (f"; the port's alone: {', '.join(only[:4])}" if only else "")]
    for name in sorted(bad):
        print("\n".join(bad[name]) + (f"\n    known: {KNOWN[name]}" if name in KNOWN else ""))
    grouped = Counter(re.sub(r"<.*", "<>", name) for name in unread)
    print("not measured, VC6 doesn't know them (#ifdef PORT) or gives no constants: "
          + ", ".join(f"{name} ({n})" if n > 1 else name for name, n in grouped.most_common()))
    new = bad.keys() - KNOWN.keys()
    print(f"port_vc6: {compared} classes compared, {wide} with an __int64 or double of their own: {len(bad)} differ,"
          f" {len(new)} of them not known; {len(unread)} not measured")
    return int(bool(new))


if __name__ == "__main__":
    sys.exit(main())
