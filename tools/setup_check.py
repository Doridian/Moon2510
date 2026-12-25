#!/usr/bin/env python3
"""The checks of a network game's setup messages (port/runtime/setupcheck.cpp),
with good messages and changed ones (port/tests/setup/).

  setup_check.py [--runs N] [--first N] [--cxx g++] [--bits 64]
"""
from __future__ import annotations

import argparse
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import port  # noqa: E402
from turns_check import SANITIZE  # noqa: E402


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--runs", type=int, default=5000)
    ap.add_argument("--first", type=int, default=0)
    ap.add_argument("--cxx", default="g++")
    ap.add_argument("--bits", type=int, choices=(32, 64), default=64)
    args = ap.parse_args()
    program = port.ROOT / "build" / "turns" / f"setup-{Path(args.cxx).name}-{args.bits}"
    program.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(["nice", "-n", "10", args.cxx, *port.flags(args.cxx, args.bits), "-O1", "-g", *SANITIZE,
                    str(port.PORT / "tests" / "setup" / "main.cpp"), str(port.PORT / "runtime" / "setupcheck.cpp"),
                    "-lz", "-o", str(program)], check=True)
    return subprocess.run([str(program), str(args.first), str(args.runs)], check=False).returncode


if __name__ == "__main__":
    sys.exit(main())
