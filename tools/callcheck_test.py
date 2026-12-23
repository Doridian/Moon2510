#!/usr/bin/env python3
"""tools/callcheck.py on made-up functions (make calls-test): each error
planted must be listed, and what a compiler may do must not. It needs the
venv, but neither the game nor VC6."""
from __future__ import annotations

import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import callcheck  # noqa: E402

NAMES = {"open": 0x9000, "shut": 0x9100, "tell": 0x9200, "wrap": 0x9300, "leaf": 0x9400, "both": 0x9500, "hold": 0x9600}


def assemble(source: str, base: int = 0x1000) -> callcheck.Calls:
    """The calls of a few lines: `call NAME`, `slot N` (a virtual call), `if
    LABEL` and `else LABEL` (je, jmp), `LABEL:`, `field N` (one stored),
    `tail NAME` (jumped to) and `ret`."""
    code, labels, fixes = bytearray(), {}, []
    for line in (s.strip() for s in source.replace(": ", ":;").split(";")):
        op, _, arg = line.partition(" ")
        if line.endswith(":"):
            labels[line[:-1]] = len(code)
        elif op in ("call", "tail"):
            code += b"\xe8" if op == "call" else b"\xe9"
            code += struct.pack("<i", NAMES[arg] - (base + len(code) + 4))
        elif op == "slot":
            code += b"\x8b\x01\xff\x90" + struct.pack("<i", int(arg, 0))        # mov eax, [ecx]; call [eax + n]
        elif op in ("if", "else"):
            code += b"\x0f\x84" if op == "if" else b"\xe9"
            fixes.append((len(code), arg))
            code += bytes(4)
        elif op == "field":
            code += b"\x89\x86" + struct.pack("<i", int(arg, 0))                # mov [esi + n], eax
        elif op == "ret":
            code += b"\xc3"
        elif line:
            raise ValueError(line)
    for at, label in fixes:
        struct.pack_into("<i", code, at, labels[label] - at - 4)
    image = bytes(code)
    names = {a: n for n, a in NAMES.items()}
    out = callcheck.read_calls(lambda a, n: image[a - base:a - base + n], base, lambda v: base <= v < base + len(image),
                               lambda v, _: names.get(v, f"{v:#x}"))
    assert out is not None, source
    return out


BODIES = {"wrap": "call open; call shut; ret", "both": "call wrap; call tell; ret", "hold": "call open; ret",
          "leaf": "field 0x44; field 0x48; field 0x4c; ret"}
PLAIN = "call open; if out; call tell; slot 0x18; out: call shut; ret"

# what it is, the original, ours, what must be listed
CASES: list[tuple[str, str, str, dict[str, int]]] = [
    ("the same", PLAIN, PLAIN, {}),
    ("one call too many", PLAIN, "call open; if out; call tell; call tell; slot 0x18; out: call shut; ret", {"tell": -1}),
    ("one missing, another left", "call tell; call open; call tell; ret", "call tell; call open; ret", {"tell": 1}),
    ("the only one missing", PLAIN, "call open; if out; slot 0x18; out: call shut; ret", {"tell": 1}),
    ("one that the original doesn't have", PLAIN, PLAIN.replace("ret", "call both; ret"), {"both": -1}),
    ("another callee", PLAIN, PLAIN.replace("tell", "open"), {"tell": 1, "open": -1}),
    ("another slot", PLAIN, PLAIN.replace("0x18", "0x1c"), {"slot 0x18": 1, "slot 0x1c": -1}),
    ("a virtual call missing", PLAIN, PLAIN.replace("slot 0x18;", ""), {"slot 0x18": 1}),
    ("a jump to one at the end missing", "call open; tail shut", "call open; ret", {"shut": 1}),
    ("one missing beside one in line", "call both; call tell; call open; ret", "call open; call shut; call tell; call open; ret",
     {"tell": 1}),
    ("a leaf missing whose fields nothing uses", "call open; call leaf; ret", "call open; field 0x80; ret", {"leaf": 1}),
    ("a slot's call direct, to a function that isn't in it", "slot 0x20; ret", "call shut; ret", {"slot 0x20": 1, "shut": -1}),
    ("equal ends joined", "call open; if a; call tell; call shut; ret; a: call tell; call shut; ret",
     "call open; if a; a: call tell; call shut; ret", {}),
    ("an end repeated", "if a; call open; a: call shut; ret", "if a; call open; call shut; ret; a: call shut; ret", {}),
    ("one in line in ours", "call wrap; call tell; ret", "call open; call shut; call tell; ret", {}),
    ("one in line in the original", "call open; call shut; call tell; ret", "call wrap; call tell; ret", {}),
    ("two in line, one in the other", "call both; ret", "call open; call shut; call tell; ret", {}),
    ("the same opened to other depths", "call both; call open; ret", "call wrap; call open; call tell; ret", {}),
    ("one in line in each, in turn", "call both; call hold; ret", "call wrap; call tell; call open; ret", {}),
    ("a leaf in line", "call open; call leaf; ret", "call open; field 0x44; field 0x48; field 0x4c; ret", {}),
    ("a slot's call direct", "slot 0x10; call open; ret", "call tell; call open; ret", {}),
]


def main() -> int:
    bodies = {n: assemble(s) for n, s in BODIES.items()}
    slots = {"tell": {"slot 0x10"}, "shut": {"slot 0x10"}}
    wrong = 0
    for what, orig, ours, expected in CASES:
        left, _ = callcheck.differences(assemble(orig), assemble(ours, 0x5000), bodies.get, lambda n: slots.get(n, set()))
        if left != expected:
            wrong += 1
            print(f"callcheck-test: {what}: {left}, not {expected}")
    print(f"callcheck-test: {len(CASES) - wrong} of {len(CASES)} right")
    return 1 if wrong else 0


if __name__ == "__main__":
    sys.exit(main())
