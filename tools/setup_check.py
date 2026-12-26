#!/usr/bin/env python3
"""The checks of a network game's messages, with good ones and changed ones
(port/tests/setup/): the setup's (port/runtime/setupcheck.cpp) and the turns'
(port/runtime/turncheck.cpp).

  setup_check.py [--runs N] [--first N] [--cxx g++]
"""
from __future__ import annotations

import argparse
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import heavy  # noqa: E402
import port  # noqa: E402
from turns_check import SANITIZE  # noqa: E402


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--runs", type=int, default=5000, help="of the setup's; four times as many of the turns'")
    ap.add_argument("--first", type=int, default=0)
    ap.add_argument("--cxx", default="g++")
    args = ap.parse_args()
    heavy.take("setup-check", 1)
    bad = 0
    for test, checked, runs in (("main", "setupcheck", args.runs), ("turnparts", "turncheck", 4 * args.runs)):
        program = port.ROOT / "build" / "turns" / f"{checked}-{Path(args.cxx).name}"
        program.parent.mkdir(parents=True, exist_ok=True)
        subprocess.run(["nice", "-n", "10", args.cxx, *port.flags(args.cxx), "-O1", "-g", "-w", *SANITIZE,
                        str(port.PORT / "tests" / "setup" / f"{test}.cpp"), str(port.PORT / "runtime" / f"{checked}.cpp"),
                        "-lz", "-o", str(program)], check=True)
        bad |= subprocess.run([str(program), str(args.first), str(runs)], check=False).returncode
    return bad


if __name__ == "__main__":
    sys.exit(main())
