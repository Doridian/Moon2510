#!/usr/bin/env python3
"""Where the original's globals have their parts in the port
(docs/PORT.md, "Linking"): port.py link asks.

The executable's data has 4-byte addresses, and so has every place counted in
it: a global that another one lies in, a field that starts with a value. The
same declaration compiled for i386, as the original has it, and for the port, read from both objects'
debugging information by gdb, tells where each part goes.
"""
from __future__ import annotations

import json
import subprocess
import sys
from collections.abc import Callable
from pathlib import Path
from typing import Any, NamedTuple

NUMBER, ADDRESS, ARRAY, PARTS, UNION = range(5)


class Part(NamedTuple):
    """Bytes that stay together, or an address."""
    at32: int
    at64: int
    size: int                   # in 32 bits
    address: bool
    of: list[list[Any]] | None = None   # what an address is one of: its parts, [place, size, address or not]


class Layout(NamedTuple):
    size32: int
    size64: int
    parts: list[Part]           # by at32
    wrong: str | None           # what doesn't agree
    array: bool                 # whether the whole is one


def same(a: list[Any], b: list[Any]) -> bool:
    """Whether two trees have the same bytes, and no address."""
    if a[0] != b[0] or a[0] == ADDRESS:
        return False
    if a[0] == NUMBER:
        return bool(a[1] == b[1])
    if a[0] == ARRAY:
        return bool(a[1] == b[1] and same(a[2], b[2]))
    return bool(a[1] == b[1] and len(a[2]) == len(b[2])
                and all(x[0] == y[0] and same(x[1], y[1]) for x, y in zip(a[2], b[2], strict=True)))


def size_of(tree: list[Any], word: int) -> int:
    if tree[0] == ADDRESS:
        return word
    if tree[0] == ARRAY:
        return int(tree[1] or 0) * size_of(tree[2], word)
    return int(tree[1])


def lay_out(a: list[Any], b: list[Any], room: int) -> Layout:
    """The parts of a global from its trees at 32 and 64 bits; one whose
    array has no given length fills the room."""
    if a[0] == ARRAY and a[1] is None:
        count = max(1, room // max(1, size_of(a[2], 4)))
        a, b = [ARRAY, count, a[2]], [ARRAY, count, b[2]]
    parts: list[Part] = []
    wrong: list[str] = []

    def walk(a: list[Any], b: list[Any], at32: int, at64: int) -> None:
        if a[0] != b[0]:
            wrong.append(f"+{at32:#x} is of two kinds")
        elif a[0] == ADDRESS:
            parts.append(Part(at32, at64, 4, True, b[1]))
        elif same(a, b):
            parts.append(Part(at32, at64, size_of(a, 4), False))
        elif a[0] == NUMBER:
            wrong.append(f"+{at32:#x} is {a[1]} bytes and {b[1]}")
        elif a[0] == ARRAY:
            one32, one64 = size_of(a[2], 4), size_of(b[2], 8)
            for i in range(a[1]):
                walk(a[2], b[2], at32 + i * one32, at64 + i * one64)
        elif a[0] == PARTS:
            if len(a[2]) != len(b[2]):
                wrong.append(f"+{at32:#x} has other fields")
            for (x, one), (y, other) in zip(a[2], b[2], strict=False):
                walk(one, other, at32 + x, at64 + y)
        else:
            # The member with an address, which a value that is one is for;
            # else the largest
            i = next((i for i, (_, m) in enumerate(a[2]) if m[0] == ADDRESS), None)
            if i is None:
                i = max(range(len(a[2])), key=lambda i: size_of(a[2][i][1], 4))
            walk(a[2][i][1], b[2][i][1], at32, at64)

    walk(a, b, 0, 0)
    return Layout(size_of(a, 4), size_of(b, 8), sorted(parts), "; ".join(wrong[:3]) or None,
                  a[0] == ARRAY)


def place(layout: Layout, offset: int) -> int | None:
    """Where the byte at an offset goes, or None where nothing is."""
    low, high = 0, len(layout.parts)
    while low < high:
        middle = (low + high) // 2
        if layout.parts[middle].at32 <= offset:
            low = middle + 1
        else:
            high = middle
    if low:
        p = layout.parts[low - 1]
        if offset == p.at32 or not p.address and offset < p.at32 + p.size:
            return p.at64 + offset - p.at32
    return layout.size64 if offset == layout.size32 else None


def trees(objects: dict[Path, list[str]], classes: list[str]) -> dict[Path, dict[str, list[Any]]]:
    """The types of objects' variables `type_of_NAME`, which point at them,
    and those of the classes, each from the first object that has it."""
    asked = json.dumps([{str(p): names for p, names in objects.items()}, classes])
    r = subprocess.run(["gdb", "-nx", "-batch", "-x", __file__], input=asked, capture_output=True, text=True)
    line = next((line for line in r.stdout.splitlines() if line.startswith("{")), None)
    if line is None:
        raise RuntimeError(f"gdb: {r.stderr[:500]}")
    return {Path(p): found for p, found in json.loads(line).items()}


def inside_gdb() -> None:
    import gdb  # ty: ignore[import-not-found]
    made: dict[str, list[Any]] = {}
    shapes: dict[str, list[list[Any]] | None] = {}

    def shape(t: Any) -> list[list[Any]] | None:
        """What an address is one of, flat; None for a function's or a type
        that isn't declared here."""
        t = t.strip_typedefs().unqualified()
        key = str(t.tag or "")
        if key in shapes:
            return shapes[key]
        found: list[list[Any]] = []

        def walk(t: Any, at: int) -> None:
            t = t.strip_typedefs()
            if t.code in (gdb.TYPE_CODE_STRUCT, gdb.TYPE_CODE_UNION):
                for f in t.fields():
                    if hasattr(f, "bitpos"):
                        walk(f.type, at + f.bitpos // 8)
            elif t.code == gdb.TYPE_CODE_ARRAY:
                one = t.target()
                for i in range(min(64, t.sizeof // max(1, one.sizeof))):
                    walk(one, at + i * one.sizeof)
            else:
                found.append([at, t.sizeof, t.code in (gdb.TYPE_CODE_PTR, gdb.TYPE_CODE_REF)])

        if t.code not in (gdb.TYPE_CODE_FUNC, gdb.TYPE_CODE_METHOD, gdb.TYPE_CODE_VOID):
            walk(t, 0)
        if key:
            shapes[key] = found or None
        return found or None

    def tree(t: Any) -> list[Any]:
        t = t.strip_typedefs().unqualified()
        if t.code in (gdb.TYPE_CODE_PTR, gdb.TYPE_CODE_REF, gdb.TYPE_CODE_RVALUE_REF):
            return [ADDRESS, shape(t.target())]
        if t.code == gdb.TYPE_CODE_ARRAY:
            element = tree(t.target())
            try:
                first, last = t.range()
                count = last - first + 1 if t.sizeof else None
            except gdb.error:
                count = None
            return [ARRAY, count, element]
        if t.code not in (gdb.TYPE_CODE_STRUCT, gdb.TYPE_CODE_UNION):
            return [NUMBER, t.sizeof]
        key = str(t.tag or "")
        if key and key in made:
            return made[key]
        fields = [[f.bitpos // 8, tree(f.type)] for f in t.fields()
                  if hasattr(f, "bitpos") and not f.artificial or f.name and f.name.startswith("_vptr")]
        fields = [f for f in fields if f[1][0] != PARTS or f[1][2]]
        bits = {f[0]: f for f in fields}        # bit fields share theirs
        kind = UNION if t.code == gdb.TYPE_CODE_UNION else PARTS
        result = [kind, t.sizeof, fields if kind == UNION else [bits[k] for k in sorted(bits)]]
        if key:
            made[key] = result
        return result

    out: dict[str, dict[str, list[Any]]] = {}
    objects, classes = json.loads(sys.stdin.read())
    for path, names in objects.items():
        made.clear()
        shapes.clear()
        gdb.execute(f"file {path}", to_string=True)
        found = out[path] = {}
        for name in names:
            symbol = gdb.lookup_global_symbol(f"type_of_{name}")
            if symbol is not None:
                found[name] = tree(symbol.type.target())
        for name in list(classes):
            try:
                t = gdb.lookup_type(name).strip_typedefs()
            except gdb.error:
                continue
            if t.sizeof > 1:
                found["class " + name] = tree(t)
                classes.remove(name)
    print(json.dumps(out))


def layouts(files: dict[Path, list[str]], compile_probe: Callable[[Path, list[str], bool], Path | None],
            room: Callable[[str], int], classes: list[str]) -> dict[str, Layout]:
    """compile_probe(file, globals, as the original has them) makes an object with their types.
    Each global's, by the files that use it, and each class's, as "class
    NAME". Where files declare a global differently, the largest."""
    from concurrent.futures import ThreadPoolExecutor

    import game     # (not at the top: gdb runs this file too)
    with ThreadPoolExecutor(game.JOBS) as pool:
        pairs = list(pool.map(lambda f: (compile_probe(f, files[f], True), compile_probe(f, files[f], False)), files))
    wanted: dict[Path, list[str]] = {}
    for (source, names), pair in zip(files.items(), pairs, strict=True):
        for obj in pair:
            if obj is None:
                raise RuntimeError(f"{source.name}: its globals' types don't compile")
            wanted[obj] = names
    # gdb by parts: it reads one object after the other. Those for 32 bits
    # and for 64 apart, for the classes
    each = [{o: wanted[o] for o in objects[i::4] if o is not None} for objects in zip(*pairs, strict=True)
            for i in range(4)]
    found: dict[Path, dict[str, list[Any]]] = {}
    with ThreadPoolExecutor(min(8, game.JOBS)) as pool:
        for part in pool.map(lambda e: trees(e, classes), each):
            found |= part
    made: dict[str, Layout] = {}
    for names, (a, b) in zip(files.values(), pairs, strict=True):
        assert a is not None and b is not None
        for name in names:
            if name in found[a] and name in found[b]:
                layout = lay_out(found[a][name], found[b][name], room(name))
                if name not in made or layout.size32 > made[name].size32:
                    made[name] = layout
    sides = [{name: t for o in objects if o in found for name, t in found[o].items() if name.startswith("class ")}
             for objects in zip(*pairs, strict=True)]
    for name in sides[0].keys() & sides[1].keys():
        made[name] = lay_out(sides[0][name], sides[1][name], 0)
    return made


if __name__ == "__main__":
    inside_gdb()
