#!/usr/bin/env python3
"""Texts written with the characters that mean something in them, and back
(src/coded.cpp), by ours and by the original's code, compared.

    codedcheck.py [--runs N]        texts made at random, with each choice
"""
from __future__ import annotations

import argparse
import os
import random
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import equivcheck  # noqa: E402
import indexcheck  # noqa: E402

BYTES, WIDE = "FUN_00698820", "LS_006b0230"
EMPTY_WIDE = 0x77ADE0


class Machine(indexcheck.Machine):
    table = {BYTES: "coded", WIDE: "coded"}
    prefix = ""

    def win_lstrlenW(self, at: int) -> int:
        n = 0
        while self.uc.mem_read(at + 2 * n, 2) != b"\0\0":
            n += 1
        return n

    def coded(self, name: str, text: bytes, what: int) -> tuple[bytes, int]:
        """What it gives, and how many blocks are left."""
        before = len(self.live)
        out = self.give(b"\0\0\0")
        self.call(name, 0, out, self.give(text + b"\0"), what)
        made = self.dword(out)
        width = 2 if name == WIDE else 1
        size = self.dword(made + 8) * width
        return bytes(self.uc.mem_read(made, 4)) + bytes(self.uc.mem_read(made + 8, 4 + size + width)), \
            len(self.live) - before


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--runs", type=int, default=2000)
    args = ap.parse_args()
    orig = equivcheck.Original()
    r = random.Random(1)
    sides: list[Machine] = []
    bad = 0
    for n in range(args.runs):
        if n % 200 == 0:
            sides = [Machine(orig, ours, {}) for ours in (False, True)]
            for m in sides:
                empty = m.give(struct.pack("<IIIH", 100000, 0, 0, 0))
                m.uc.mem_write(EMPTY_WIDE, struct.pack("<I", empty))
        name = r.choice((BYTES, WIDE))
        text = "".join(r.choice('<<%%""019afAFgz :') for _ in range(r.randrange(24)))
        data = text.encode("utf-16-le" if name == WIDE else "latin-1")
        what = r.randrange(8)
        given = [m.coded(name, data, what) for m in sides]
        if given[0] != given[1]:
            bad += 1
            if bad <= 5:
                print(f"codedcheck: {name}({text!r}, {what}): the original's {given[0]}, ours {given[1]}")
    print(f"codedcheck: {args.runs} texts, {bad} differ")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
