#!/usr/bin/env python3
"""tools/latecheck.py on made-up functions (make late-test): a field read on
the other side of a call must be found, and what a compiler does with calls and
ends that are alike must not. It needs the venv, but neither the game nor VC6."""
from __future__ import annotations

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import latecheck  # noqa: E402
import x86flow  # noqa: E402

BASE = 0x1000
CALLEE, OTHER = 0x5000, 0x6000

Part = str | tuple[str, int]        # code in hex, or a call or a jump to a place


def load(field: int, register: int = 0) -> str:
    return f"8b{0x46 + register * 8:02x}{field:02x}"      # mov eax (ecx, edx), [esi + field]


def push(n: int) -> str:
    return f"6a{n:02x}"


CALL, CALL_OTHER = ("e8", CALLEE), ("e8", OTHER)
BY_SLOT = "ff9098000000"            # call [eax + 98h]
IF = "85d274"                       # test edx, edx; je, with how far
RET = "c3"


def code(*parts: Part) -> bytes:
    out = b""
    for p in parts:
        if isinstance(p, str):
            out += bytes.fromhex(p)
        else:
            out += bytes.fromhex(p[0]) + (p[1] - BASE - len(out) - 5 & 0xFFFFFFFF).to_bytes(4, "little")
    return out


def calls(at: bytes) -> list[latecheck.Call]:
    return latecheck.calls(x86flow.Flow(lambda a, n: at[a - BASE:a - BASE + n], BASE, lambda a: BASE <= a < BASE + len(at)))


def found(original: bytes, ours: bytes) -> set[str]:
    out = set()
    for x, y in latecheck.pairs(calls(original), calls(ours)):
        out |= {f"later +{d:x}" for d in latecheck.late(x, y)} | {f"earlier +{d:x}" for d in latecheck.late(y, x)}
    return out


# what it is, the original, ours, what must be found
CASES: list[tuple[str, bytes, bytes, set[str]]] = [
    ("the same", code(load(0x24), CALL, load(0x28), RET), code(load(0x24), CALL, load(0x28), RET), set()),
    ("read later", code(load(0x24), CALL, RET), code(CALL, load(0x24), RET), {"later +24"}),
    ("read earlier", code(CALL, load(0x24), RET), code(load(0x24), CALL, RET), {"earlier +24"}),
    ("another register", code(load(0x24), CALL, RET), code(load(0x24, 1), CALL, RET), set()),
    ("over a method", code(load(0x24, 1), BY_SLOT, RET), code(BY_SLOT, load(0x24, 1), RET), {"later +24"}),
    ("read again after it by both", code(load(0x24), CALL, load(0x24), RET), code(load(0x24), CALL, load(0x24), RET), set()),
    # one way's call and end, joined by a compiler: ours has the call twice
    ("two calls of one",
     code(IF, "04", push(1), "eb02", push(2), CALL, load(0x24), RET),
     code(IF, "0b", push(1), CALL, load(0x24), RET, push(2), CALL, load(0x24), RET), set()),
    ("two calls of one, and read later",
     code(load(0x28), IF, "04", push(1), "eb02", push(2), CALL, load(0x24), RET),
     code(IF, "0e", push(1), CALL, load(0x28), load(0x24), RET, push(2), CALL, load(0x28), load(0x24), RET), {"later +28"}),
    # a call more, before or behind: by order alone, the wrong one would go with the original's only one
    ("the right one of two, the first",
     code(load(0x20), push(7), CALL, load(0x24), RET),
     code(load(0x20), push(7), CALL, load(0x24), push(5), CALL, load(0x20), RET), set()),
    ("the right one of two",
     code(load(0x20), push(7), CALL, load(0x24), RET),
     code(load(0x24), push(5), CALL, load(0x20), push(7), CALL, load(0x24), RET), set()),
    ("the right one of two, and read later",
     code(load(0x20), load(0x2C), push(7), CALL, load(0x24), RET),
     code(load(0x24), push(5), CALL, load(0x20), push(7), CALL, load(0x24), load(0x2C), RET), {"later +2c"}),
    # only after a way in or out, where straight code ends
    ("read later on one way",
     code(load(0x24), CALL, IF, "03", load(0x28), RET),
     code(CALL, IF, "06", load(0x24), load(0x28), RET), {"later +24"}),
    ("another call between", code(load(0x24), CALL_OTHER, CALL, RET), code(CALL_OTHER, load(0x24), CALL, RET), {"later +24"}),
]


def main() -> int:
    bad = 0
    for what, original, ours, want in CASES:
        got = found(original, ours)
        if got != want:
            bad += 1
            print(f"latecheck_test: {what}: {sorted(got)}, not {sorted(want)}")
    print(f"latecheck_test: {len(CASES) - bad} of {len(CASES)} as they must be")
    return bool(bad)


if __name__ == "__main__":
    sys.exit(main())
