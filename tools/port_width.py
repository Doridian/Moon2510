#!/usr/bin/env python3
"""Places in src/ that count on an address having 4 bytes, by clang's syntax
trees, templates as they're used among them (docs/PORT.md, "64 bits").

  port_width.py [--kind K,...] [FILE.cpp ...]
        each place once, with its kind and the two types:
        cut      an address made a number of 32 bits or less, or the other way,
                 by a cast to another between the two, which no warning sees
        field    a cast between something that holds addresses and something
                 that doesn't: numbers read as an address or an object, or an
                 object read as numbers
        object   between two records whose addresses are at other places
        unknown  between two of which the file has one's name only
        offset   a number of bytes added to an object that holds addresses
        size     memory asked for, cleared, copied or sorted with a size that
                 isn't of the type it's for
        saved    the size of something that holds addresses, or an address
                 itself, given to something that reads or writes a file
        zero     a plain 0, or an object, given for `...`, where an address may
                 be read
        union    an address that shares its place with something else
        abi      a C function declared in one file as it isn't in the one that
                 has it: a number for an address, a class by its bytes or by
                 its place, a result that's cut
        call     a function cast to one that has a number where it has an
                 address, or the other way
        float    not of addresses, and only when it's asked for: how many
                 operations on floats are done before the result is converted
                 to a whole number, compared, widened to a double, stored,
                 given or returned. An x87 keeps a double's precision between
                 them, SSE a float's (docs/PORT.md, "Numbers"). A single one
                 that is stored comes out the same and isn't listed.
        kept     only when it's asked for: a computed value that C++ makes a
                 float where VC6's code goes on with all its bits: by a cast, as
                 the result of a function, or as what's given to one that's
                 compiled in place. src/port.h's KeptFloat says it for both.
        result   only when it's asked for: a virtual call whose result is
                 looked at (tools/port_slots.py asks)

Every place is a question, not a mistake. tools/port_width.cpp reads the
trees; it's built here, with clang's own headers and libraries.
"""
from __future__ import annotations

import argparse
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import port  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
READER = ROOT / "tools" / "port_width.cpp"
KINDS = ["cut", "field", "object", "unknown", "offset", "size", "saved", "zero", "union", "abi", "call"]     # and "float", "kept", "result"
Seen = set[tuple[str, str, int, str, str, str]]


def build() -> Path:
    program = port.OUT / "port_width"
    if not program.exists() or program.stat().st_mtime < READER.stat().st_mtime:
        program.parent.mkdir(parents=True, exist_ok=True)
        subprocess.run(["clang++", "-std=c++20", "-fno-rtti", "-O1", "-w", str(READER), "-o", str(program),
                        "-lclang-cpp", "-lLLVM"], check=True)
    return program


def same_way(declared: str, ours: str) -> bool:
    """Whether a caller that has one declaration can call the other: what comes
    back may be left unread."""
    a, b = declared.split(" (", 1), ours.split(" (", 1)
    return a[1] == b[1] and (a[0] == b[0] or a[0] == "nothing" and not b[0].startswith(("bytes", "place")))


def read(files: list[Path]) -> tuple[Seen, bool]:
    """Every kind's places in some files of src/, and whether each was read whole."""
    program = build()
    resources = subprocess.run(["clang++", "-print-resource-dir"], capture_output=True, text=True, check=True).stdout.strip()
    # (with its evaluation as doubles clang shows no operation on floats)
    flags = [*(f for f in port.flags("clang++", 64) if not f.startswith("-ffp-eval")), "-w", f"-resource-dir={resources}"]
    with ThreadPoolExecutor(8) as pool:
        runs = list(pool.map(lambda f: subprocess.run([str(program), str(f), *flags], capture_output=True, text=True), files))
    seen: Seen = set()
    declared: dict[str, dict[str, tuple[str, int, bool]]] = {}
    whole = True
    for file, run in zip(files, runs, strict=True):
        if run.returncode:
            whole = False
            print(f"{file.name}: not read whole: {run.stderr[:300]}", file=sys.stderr)
        for line in run.stdout.splitlines():
            kind, name, number, a, b, more = line.split("\t")
            if kind == "abi":
                places = declared.setdefault(a, {})
                if b not in places or more:
                    places[b] = (str(Path(name).resolve().relative_to(ROOT)), int(number), bool(more))
                continue
            seen.add((kind, str(Path(name).resolve().relative_to(ROOT)), int(number), a, b, more))
    for ways in declared.values():
        ours = next((w for w, place in ways.items() if place[2]), None)
        for way, (name, number, _) in ways.items():
            if ours and not same_way(way, ours):
                seen.add(("abi", name, number, way, ours, ""))
    return seen, whole


def sources() -> list[Path]:
    out = port.blocked(64)
    return [f for f in sorted((ROOT / "src").glob("*.cpp")) if f.name not in out]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--kind", default=",".join(KINDS))
    parser.add_argument("files", nargs="*")
    args = parser.parse_args()
    seen, whole = read([ROOT / "src" / Path(f).name for f in args.files] or sources())
    for kind, name, number, a, b, more in sorted(seen):
        if kind in args.kind.split(","):
            text = (ROOT / name).read_text().splitlines()[number - 1].strip()
            print(f"{kind}\t{name}:{number}\t{a} -> {b} {more}\t{text}")
    return not whole


if __name__ == "__main__":
    sys.exit(main())
