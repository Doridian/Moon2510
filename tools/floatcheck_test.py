#!/usr/bin/env python3
"""tools/floatcheck.py on made-up functions (make floats-test): each order and
rounding planted must be listed, and what's the same number must not. It needs
the venv, but neither the game nor VC6."""
from __future__ import annotations

import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import floatcheck  # noqa: E402

HALF = 0x758000                 # a constant, 0.5f
A, B, C, D, OUT = (0x9FD000 + 4 * n for n in range(5))     # variables


def d(n: int) -> str:
    return (n & 0xFFFFFFFF).to_bytes(4, "little").hex()


def fld(at: int) -> str:
    return "d905" + d(at)


def fild(at: int) -> str:
    return "db05" + d(at)


def fadd(at: int) -> str:
    return "d805" + d(at)


def fsub(at: int) -> str:
    return "d825" + d(at)


def fmul(at: int) -> str:
    return "d80d" + d(at)


def fdiv(at: int) -> str:
    return "d835" + d(at)


FADDP, FXCH, FCHS, POP = "dec1", "d9c9", "d9e0", "ddd8"
SPILL = "d95dfc" + "d945fc"             # fstp dword [ebp - 4]; fld dword [ebp - 4]
SPILL_WIDE = "dd5df8" + "dd45f8"        # the same as a double
MEMBER = "d84004"                       # fadd dword [eax + 4], of who knows what object
STORE = "d91d" + d(OUT)
RET = "c3"
IF_ELSE = "7408"                        # je over 8 bytes


def side(code: str) -> floatcheck.Side:
    def names(off: int, val: int, branch: bool) -> str | None:
        return f"{val:08x}" if branch or 0x750000 <= val < 0xA00000 else None

    def constant(off: int, val: int, n: int) -> bytes | None:
        return struct.pack("<f", 0.5) if val == HALF and n == 4 else None
    return floatcheck.read(bytes.fromhex(code), 0x1000, names, constant)


# what it is, the original, ours, the kinds that must be listed
CASES: list[tuple[str, str, str, set[str]]] = [
    ("the same", fld(A) + fadd(B) + STORE + RET, fld(A) + fadd(B) + STORE + RET, set()),
    ("one added to the other", fld(A) + fadd(B) + STORE + RET, fld(B) + fadd(A) + STORE + RET, set()),
    ("another order", fld(A) + fadd(B) + fadd(C) + STORE + RET, fld(A) + fadd(C) + fadd(B) + STORE + RET, {"order"}),
    ("by the stack, the same", fld(A) + fadd(B) + fadd(C) + STORE + RET,
     fld(C) + fld(A) + fadd(B) + FADDP + STORE + RET, set()),
    ("terms that can't be told apart", fld(A) + MEMBER + MEMBER + STORE + RET, fld(A) + MEMBER + MEMBER + STORE + RET, {"untold"}),
    ("a product's order", fld(A) + fmul(B) + fmul(C) + STORE + RET, fld(B) + fmul(C) + fmul(A) + STORE + RET, {"order"}),
    ("rounded on its way", fld(A) + fadd(B) + fadd(C) + STORE + RET, fld(A) + fadd(B) + SPILL + fadd(C) + STORE + RET, {"round"}),
    ("put away as a double", fld(A) + fadd(B) + fadd(C) + STORE + RET,
     fld(A) + fadd(B) + SPILL_WIDE + fadd(C) + STORE + RET, set()),
    ("a variable put away as a float", fld(A) + fadd(B) + STORE + RET, fld(A) + SPILL + fadd(B) + STORE + RET, set()),
    ("an integer rounded", fild(A) + fmul(HALF) + fmul(B) + STORE + RET,
     fild(A) + fmul(HALF) + SPILL + fmul(B) + STORE + RET, set()),
    ("less one, or plus less it", fld(A) + fsub(B) + fadd(C) + STORE + RET,
     fld(B) + FCHS + fadd(A) + fadd(C) + STORE + RET, set()),
    ("the sign outside", fld(A) + fmul(B) + FCHS + STORE + RET, fld(A) + FCHS + fmul(B) + STORE + RET, set()),
    ("divided, or times the half", fld(A) + fdiv(HALF) + STORE + RET, fld(A) + fadd(A) + STORE + RET, set()),
    ("another term", fld(A) + fadd(B) + STORE + RET, fld(A) + fadd(D) + STORE + RET, {"only"}),
    ("in one of two ways", fld(C) + IF_ELSE + POP + fld(A) + fadd(B) + fadd(D) + STORE + RET,
     fld(C) + IF_ELSE + POP + fld(A) + fadd(B) + fadd(D) + STORE + RET, set()),
    ("in one of two ways, another order", fld(A) + "7406" + fadd(B) + fadd(C) + STORE + RET,
     fld(A) + "7406" + fadd(C) + fadd(B) + STORE + RET, {"order"}),
]


def main() -> int:
    wrong = 0
    for what, original, ours, expected in CASES:
        found = {x.kind for x in floatcheck.compared(0x401000, "F", "made up", side(original), side(ours))}
        if found != expected:
            wrong += 1
            print(f"floatcheck_test: {what}: listed {sorted(found) or 'nothing'}, not {sorted(expected) or 'nothing'}")
    print(f"floatcheck_test: {len(CASES)} pairs, {wrong} wrong")
    return 1 if wrong else 0


if __name__ == "__main__":
    sys.exit(main())
