#!/usr/bin/env python3
"""tools/constcheck.py on made-up functions (make consts-test): each error
planted must be listed, and what a compiler may do must not. It needs the
venv, but neither the game nor VC6."""
from __future__ import annotations

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import constcheck  # noqa: E402

VARIABLE = 0x900000             # what's from here on is an address, what's below it a number
CALLEE = 0x5000


def d(n: int) -> str:
    return (n & 0xFFFFFFFF).to_bytes(4, "little").hex()


# instructions, by what they do to an object in esi
LOAD = "8b86" + d(0x4C)                 # mov eax, [esi + 4ch]
TEST = "f6464c10"                       # test byte [esi + 4ch], 10h
TEST_HIGH = "f6464d10"                  # test byte [esi + 4dh], 10h
SHIFTED = LOAD + "c1e808" + "2410"      # mov eax, [esi + 4ch]; shr eax, 8; and al, 10h
BY_REGISTER = "b210" + "84564c"         # mov dl, 10h; test [esi + 4ch], dl
IF = "7400"                             # je
LESS, UP_TO = "7c00", "7e00"            # jl, jle
IF_AWAY = "85d2" + "740f"               # test edx, edx; je to what's behind the jmp
RET = "c3"


def kind(n: int) -> str:
    return "83be" + d(0xFC) + f"{n:02x}"        # cmp dword [esi + 0fch], n


def call(to: int, at: int) -> str:
    return "e8" + d(to - at - 5)


def use(at: int) -> str:
    return "a1" + d(at)                 # mov eax, [variable]


def side(code: str, base: int = 0x1000) -> constcheck.Side:
    def names(off: int, val: int, branch: bool) -> str | None:
        return f"{val:08x}" if branch or VARIABLE <= val < 0xA00000 else None
    return constcheck.read(bytes.fromhex(code), base, names, lambda off, val, n: None)


# what it is, the original, ours, what must be listed
CASES: list[tuple[str, str, str, set[str]]] = [
    ("the same", TEST + IF + RET, TEST + IF + RET, set()),
    ("a test lacks", TEST + IF + LOAD + RET, LOAD + RET, {"missing bits:+4c&10"}),
    ("a test too many", LOAD + RET, TEST + IF + LOAD + RET, {"extra bits:+4c&10"}),
    ("another bit", TEST + IF + RET, "f6464c20" + IF + RET, {"missing bits:+4c&10", "extra bits:+4c&20"}),
    ("a byte's bit, or the dword's shifted down", TEST_HIGH + IF + RET, SHIFTED + IF + RET, set()),
    ("the mask in a register", TEST + IF + RET, BY_REGISTER + IF + RET, set()),
    ("bits tested together", TEST + IF + TEST_HIGH + IF + RET, "f7464c" + d(0x1010) + IF + RET, set()),
    ("one bit less among them", "f7464c" + d(0x1010) + IF + RET, TEST + IF + RET, {"missing bits:+4c&1010"}),
    ("a bit less that's set besides", "f6464c41" + IF + "804e4c40" + RET, "f6464c01" + IF + "804e4c40" + RET,
     {"missing tested:+4c&40"}),
    ("a mask's bits tested one by one", "f6464c41" + IF + "804e4c40" + RET, "f6464c01" + IF + "f6464c40" + IF + "804e4c40" + RET, set()),
    ("bits only cleared, two ways", "80664cbf" + RET, "83664cbf" + RET, set()),
    # mov [ebp-4], eax with eax & 1fffh of the variable; jmp over: mov ecx, [ebp-4]; and ecx, 1fffh: not the variable's
    ("what a local holds isn't carried past a jump",
     IF_AWAY + use(VARIABLE) + "25" + d(0x1FFF) + "8945fc" + "eb09" + "8b4dfc" + "81e1" + d(0x1FFF) + RET,
     IF_AWAY + use(VARIABLE) + "25" + d(0x1FFF) + "8945fc" + "eb03" + "8b4dfc" + RET, set()),
    ("a kind lacks", kind(8) + IF + kind(0x11) + IF + RET, kind(8) + IF + RET, {"missing told:+fc=11"}),
    ("another kind", kind(8) + IF + RET, kind(0x18) + IF + RET, {"missing told:+fc=8", "extra told:+fc=18"}),
    ("less than 5, at most 4", kind(5) + LESS + RET, kind(4) + UP_TO + RET, set()),
    ("told apart once more", kind(8) + IF + kind(8) + IF + RET, kind(8) + IF + RET, {"count told:+fc=8"}),
    ("a field lacks", LOAD + "8b86" + d(0x25C) + RET, LOAD + RET, {"missing field:+25c"}),
    ("a field by a moved pointer", "8b86" + d(0x25C) + RET, "81c6" + d(0x200) + "8b465c" + RET, set()),
    ("a variable lacks", use(VARIABLE + 0x100) + RET, RET, {"missing global:00900100"}),
    ("another variable", use(VARIABLE + 0x100) + RET, use(VARIABLE + 0x8100) + RET,
     {"missing global:00900100", "extra global:00908100"}),
    ("inline there, called here", TEST + IF + RET, call(CALLEE, 0x1000) + RET, set()),
    ("called on both sides, but not the test besides", TEST + IF + call(CALLEE, 0x1006) + RET, call(CALLEE, 0x1000) + RET,
     {"missing bits:+4c&10", "missing field:+4c"}),
]


def main() -> int:
    callees = {f"{CALLEE:08x}": side(TEST + IF + RET, CALLEE)}
    wrong = 0
    for what, there, here, wanted in CASES:
        found = {f"{x.way} {x.item}" for x in constcheck.compared(0x1000, "made up", "", side(there), side(here), callees.get)
                 if x.weak in ("", "called too")}
        if found != wanted:
            wrong += 1
            print(f"constcheck-test: {what}: {', '.join(sorted(found)) or 'nothing'}, not {', '.join(sorted(wanted)) or 'nothing'}")
    print(f"constcheck-test: {len(CASES) - wrong} of {len(CASES)} cases as they should be")
    return 1 if wrong else 0


if __name__ == "__main__":
    sys.exit(main())
