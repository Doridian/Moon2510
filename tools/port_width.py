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
        saved    a sizeof that differs between 32 and 64 bits, given to
                 something that reads or writes a file
        zero     a plain 0, or an object, given for `...`, where an address may
                 be read
        union    an address that shares its place with something else
        call     a function cast to one that has a number where it has an
                 address, or the other way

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
KINDS = ["cut", "field", "object", "unknown", "offset", "size", "saved", "zero", "union", "call"]


def build() -> Path:
    program = port.OUT / "port_width"
    if not program.exists() or program.stat().st_mtime < READER.stat().st_mtime:
        program.parent.mkdir(parents=True, exist_ok=True)
        subprocess.run(["clang++", "-std=c++20", "-fno-rtti", "-O1", "-w", str(READER), "-o", str(program),
                        "-lclang-cpp", "-lLLVM"], check=True)
    return program


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--kind", default=",".join(KINDS))
    parser.add_argument("files", nargs="*")
    args = parser.parse_args()
    program = build()
    resources = subprocess.run(["clang++", "-print-resource-dir"], capture_output=True, text=True, check=True).stdout.strip()
    flags = [*port.flags("clang++", 64), "-w", f"-resource-dir={resources}"]
    out = port.blocked(64)
    files = [ROOT / "src" / Path(f).name for f in args.files] or [
        f for f in sorted((ROOT / "src").glob("*.cpp")) if f.name not in out]
    with ThreadPoolExecutor(8) as pool:
        runs = list(pool.map(lambda f: subprocess.run([str(program), str(f), *flags], capture_output=True, text=True), files))
    seen: set[tuple[str, str, int, str, str, str]] = set()
    bad = 0
    for file, run in zip(files, runs, strict=True):
        if run.returncode:
            bad += 1
            print(f"{file.name}: not read whole: {run.stderr[:300]}", file=sys.stderr)
        for line in run.stdout.splitlines():
            kind, name, number, a, b, more = line.split("\t")
            seen.add((kind, str(Path(name).resolve().relative_to(ROOT)), int(number), a, b, more))
    for kind, name, number, a, b, more in sorted(seen):
        if kind in args.kind.split(","):
            text = (ROOT / name).read_text().splitlines()[number - 1].strip()
            print(f"{kind}\t{name}:{number}\t{a} -> {b} {more}\t{text}")
    return bad != 0


if __name__ == "__main__":
    sys.exit(main())
