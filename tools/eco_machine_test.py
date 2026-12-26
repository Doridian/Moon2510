#!/usr/bin/env python3
"""tools/eco_machine_test.c built and run: the scripts' machine of the port
(port/runtime/eco_machine.h) with code of ours, whole, damaged and at random.
Needs nothing of the game's.

It's run with the compiler's checks for memory and arithmetic, and as a 32-bit
program, where the processor runs the same instructions; a compiler that has
one of the two not says so, and only that one is left out.
"""
from __future__ import annotations

import os
import subprocess
import sys
import tempfile
from pathlib import Path

SOURCE = Path(__file__).resolve().parent / "eco_machine_test.c"
WAYS = {
    "with the compiler's checks": ["-g", "-fsanitize=address,undefined", "-fno-sanitize-recover=all"],
    "beside the processor": ["-m32"],
}


def builds(cc: str, flags: list[str], source: Path, out: Path) -> str:
    """The compiler's complaint, or nothing."""
    r = subprocess.run([cc, "-O1", "-Wall", "-Wextra", *flags, str(source), "-o", str(out)],
                       capture_output=True, text=True, check=False)
    return r.stdout + r.stderr if r.returncode else ""


def main() -> int:
    cc = os.environ.get("CC", "cc")
    ran = failed = 0
    with tempfile.TemporaryDirectory() as d:
        empty = Path(d) / "empty.c"
        empty.write_text("#include <stdio.h>\nint main(void) { return 0; }\n")
        for way, flags in WAYS.items():
            if builds(cc, flags, empty, Path(d) / "empty"):
                print(f"eco_machine_test: not run {way}: {cc} {' '.join(flags)} makes no program here")
                continue
            exe = Path(d) / "test"
            if text := builds(cc, flags, SOURCE, exe):
                print(f"eco_machine_test: doesn't build {way}:\n{text}", file=sys.stderr)
                failed += 1
                continue
            r = subprocess.run([str(exe), *sys.argv[1:]], capture_output=True, text=True, check=False)
            ran += 1
            lines = (r.stdout + r.stderr).strip().splitlines()
            if r.returncode:
                failed += 1
                print(f"eco_machine_test: {way}:\n" + "\n".join(lines[:40]), file=sys.stderr)
            else:
                print(f"eco_machine_test: {way}: {'; '.join(lines)}")
    if not ran:
        print("eco_machine_test: no way of it ran", file=sys.stderr)
    return 1 if failed or not ran else 0


if __name__ == "__main__":
    sys.exit(main())
