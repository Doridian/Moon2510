#!/usr/bin/env python3
"""The notes tools/hooktable.py writes (make hooktable-test): only a reason that
says registers and order, and no more, may go, and none may be cut off. It needs
the venv, but neither the game nor VC6."""
from __future__ import annotations

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hooktable  # noqa: E402

REASONS = [         # as noted, the check that proves it, as the table has it
    ("registers and order", "", ""),
    ("registers or order only", "", ""),
    ("other registers", "", ""),
    ("the same work in other registers or order", "", ""),
    ("the same calls, constants and addresses, in other registers and another order", "", ""),
    ("the same operations and offsets; registers and the order of instructions", "",
     "the same operations and offsets"),
    ("the same work in other instructions (only there: none; only ours: none)", "", ""),
    ("the same work in other instructions (only there: mov 0x0; only ours: none)", "", "only there mov 0x0"),
    ("the same work in other instructions (only there: none; only ours: mov 0x1; ret 0x4)", "",
     "only ours mov 0x1; ret 0x4"),
    ("the compiler has the same otherwise (LS cmp 0x4; ours add 0x4; st 32:[0])", "",
     "only there cmp 0x4, only ours add 0x4; st 32:[0]"),
    ("the compiler has the same otherwise (ours ld 8:[0xb1])", "", "only ours ld 8:[0xb1]"),
    ("the compiler has the same otherwise (LS " + "push 0x0; " * 9 + "ret)", "", "other instructions"),
    ("the same work in other instructions (only there: " + "add 0x10 x6; " * 9 + "mov 0x0 x9", "", "other instructions"),
    ("the same work, its registers and order otherwise", "", ""),
    ("the same work, its instructions, registers or order otherwise", "", "instructions or order"),
    ("base and index swapped in addresses, the rest the same (grow_goals); goal-check: 400 calls; 25 of 26 blocks", "goal-check",
     "base and index swapped"),
    ("registers and order; frames-check: 125 frames", "", "frames-check: 125 frames"),
    # what says more than that stays
    ("registers, a saturating max as a branch", "", "registers, a saturating max as a branch"),
    ("other registers and stack slots", "", "other registers and stack slots"),
    ("order, and a test of a pointer the original leaves out", "",
     "order, and a test of a pointer the original leaves out"),
    ("registers and order; NaN takes the other way", "", "NaN takes the other way"),
    ("the same work, its instructions, registers ...", "", "the same work, its instructions, registers ..."),
    ("see src", "", "see src"),
]
# Two pieces of code, and whether registers, the stack and the order are all that differs
CODE = [
    ("8b4508 03c1 c3", "8b5508 03d1 8bc2 c3", True),            # eax for edx, moved at the end
    ("85c0 7402 03c1 c3", "85c0 7501 c3 03c1 c3", False),       # a second way out
    ("3bc1 7c02 33c0", "3bc8 7f02 33c0", True),                 # compared the other way round
    ("83c008 c3", "83c00c c3", False),                          # another number
    ("8b4108 c3", "8b410c c3", False),                          # another field
    ("33c0 c3", "b800000000 c3", False),
]
TABLE = """\
# a comment
00401000	a	equiv	see src; agrees: 9 of 10 runs, 100%
00401010	b	equiv	an arm repeated; its ends shared; agrees, but 936/939, 98%
00401020	c	equiv	agrees, part 9/10, 70%
00401030	d	equiv	read: ecx at a call that doesn't take it
00401040	e	equiv	a loop unrolled; hand-check
00401050	f	equiv	read by wr4: whole, beside the original
00401060	g	match
""".splitlines()


def main() -> int:
    bad = 0
    for why, by, wanted in REASONS:
        got = hooktable.reason(why, by)
        if got != wanted:
            bad += 1
            print(f"hooktable-test: {why!r} gives {got!r}, not {wanted!r}")
        if hooktable.reason(got, by) != got:
            bad += 1
            print(f"hooktable-test: {got!r}, written, gives {hooktable.reason(got, by)!r} the next time")
    found = hooktable.noted(TABLE)
    if found != (want := {"a": "see src", "b": "an arm repeated; its ends shared", "e": "a loop unrolled"}):
        bad += 1
        print(f"hooktable-test: the table's reasons: {found}, not {want}")
    if (got := hooktable.result("agrees, but", "936 of 939 runs, 98% of the blocks")) != "agrees, but 936/939, 98%":
        bad += 1
        print(f"hooktable-test: the verdict: {got!r}")
    # what's in the table is written again as it is
    for once in {hooktable.reason(*r[:-1]) for r in REASONS} | {hooktable.reason("only there <DAT_1>;<DAT_2>")}:
        if hooktable.reason(once) != once:
            bad += 1
            print(f"hooktable-test: {once!r} is written again as {hooktable.reason(once)!r}")
    for a, b, same in CODE:
        there, ours = (hooktable.forms(bytes.fromhex(x), lambda off: False) for x in (a, b))
        if (there == ours) != same:
            bad += 1
            print(f"hooktable-test: {a} and {b}: {there - ours} there, {ours - there} in ours")
    print(f"hooktable-test: {len(REASONS)} reasons, {len(CODE)} pieces of code, a table and a verdict, " + (f"{bad} wrong" if bad else "ok"))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
