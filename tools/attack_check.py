#!/usr/bin/env python3
"""What a player of a network game can do to the others by messages that no program of
ours sends (port/tests/attacks/, docs/NETPLAY.md, "What's checked").

  attack_check.py [NAME...] [--cxx g++] [--bits 64] [--plain] [--story]
        each attack on the turns' queue, over the made-up network of
        port/tests/turns: fails for each that still works
"""
from __future__ import annotations

import argparse
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import port  # noqa: E402
import turns_check  # noqa: E402

ATTACKS = port.PORT / "tests" / "attacks"


def build(cxx: str, bits: int, sanitize: bool) -> Path:
    out = port.ROOT / "build" / "turns" / f"attacks-{Path(cxx).name}-{bits}{'' if sanitize else '-plain'}"
    out.mkdir(parents=True, exist_ok=True)
    checks = turns_check.SANITIZE if sanitize else []
    sources = [*(port.ROOT / "src" / f"{n}.cpp" for n in (*turns_check.QUEUE, *turns_check.UNDER)),
               *(port.PORT / "runtime" / f"{n}.cpp" for n in ("arrays", "turncheck", "worldcheck", "turnsframe")),
               turns_check.TEST / "machine.cpp", ATTACKS / "main.cpp"]

    def one(source: Path) -> Path:
        obj = out / f"{source.parent.name}.{source.stem}.o"
        kept = ['-DKEPT=__attribute__((section("machine")))'] if source.stem in ("worldcheck", "turnsframe") else []
        subprocess.run(["nice", "-n", "10", cxx, *port.flags(cxx, bits), "-O1", "-g", "-w", *checks, *kept,
                        *(["-msse2", "-mfpmath=sse"] if bits == 32 else []), "-c", str(source), "-o", str(obj)], check=True)
        return obj

    with ThreadPoolExecutor(3) as pool:
        objects = list(pool.map(one, sources))
    program = out / "attacks"
    subprocess.run([cxx, f"-m{bits}", *checks, "-Wl,--gc-sections", *map(str, objects), "-o", str(program)], check=True)
    return program


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("names", nargs="*", default=["all"])
    ap.add_argument("--cxx", default="g++")
    ap.add_argument("--bits", type=int, choices=(32, 64), default=64)
    ap.add_argument("--plain", action="store_true", help="without the sanitizers, for how long things take")
    ap.add_argument("--story", action="store_true")
    args = ap.parse_args()
    program = build(args.cxx, args.bits, not args.plain)
    bad = 0
    for name in args.names:
        bad |= subprocess.run(["nice", "-n", "10", str(program), name, *(["--story"] if args.story else [])], check=False,
                              env={"ASAN_OPTIONS": "detect_leaks=0", "UBSAN_OPTIONS": "halt_on_error=1"}).returncode
    return bad


if __name__ == "__main__":
    sys.exit(main())
