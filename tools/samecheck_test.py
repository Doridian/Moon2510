#!/usr/bin/env python3
"""samecheck.py's reading of a jump's question against the processor's own
answer, in the emulator: each jump after each instruction that sets what it
asks, on numbers at the edges (make samecheck-test; neither the game nor VC6).
What the whole tool finds of mistakes planted in functions is in docs/HOOK.md."""
from __future__ import annotations

import struct
import sys
from pathlib import Path
from types import SimpleNamespace
from typing import Any

import unicorn
from unicorn import x86_const as ux

sys.path.insert(0, str(Path(__file__).resolve().parent))
import samecheck  # noqa: E402

CODES = {"o": 0, "no": 1, "b": 2, "ae": 3, "e": 4, "ne": 5, "be": 6, "a": 7, "s": 8, "ns": 9, "p": 10, "np": 11,
         "l": 12, "ge": 13, "le": 14, "g": 15}
# on eax and ecx, or eax alone: its bytes for 32 and for 8 bits
SETTERS = {"cmp": (b"\x39\xc8", b"\x38\xc8"), "sub": (b"\x29\xc8", b"\x28\xc8"), "test": (b"\x85\xc8", b"\x84\xc8"),
           "and": (b"\x21\xc8", b"\x20\xc8"), "or": (b"\x09\xc8", b"\x08\xc8"), "xor": (b"\x31\xc8", b"\x30\xc8"),
           "add": (b"\x01\xc8", b"\x00\xc8"), "dec": (b"\x48", b"\xfe\xc8"), "inc": (b"\x40", b"\xfe\xc0"),
           "neg": (b"\xf7\xd8", b"\xf6\xd8"), "shr": (b"\xd3\xe8", b"\xd2\xe8"), "sar": (b"\xd3\xf8", b"\xd2\xf8"),
           "shl": (b"\xd3\xe0", b"\xd2\xe0")}
NUMBERS = (0, 1, 2, 5, 0x7F, 0x80, 0x81, 0xFE, 0xFF, 0x100, 0x7FFFFFFF, 0x80000000, 0x80000001, 0xFFFFFFFE, 0xFFFFFFFF)
AT = 0x1000


def calls_away() -> list[str]:
    """A constant of its own that is code (a static's release, given to
    atexit): the same calls from another place are the same, others aren't."""
    def put(at: int, goes: int) -> SimpleNamespace:
        code = b"\x50\xe8" + struct.pack("<I", goes - (at + 6) & 0xFFFFFFFF) + b"\x59\xc3"
        return SimpleNamespace(entry=at - 0x100, away=[at + 2], item=lambda _: code)

    at, there = samecheck.OURS[0] + 0x4000, samecheck.SECOND + 0x4000
    out = []
    for goes, same in ((0x735D24, True), (0x735D28, False)):
        case: Any = SimpleNamespace(old=put(at, 0x735D24), ours=put(there, goes), bytes_at=samecheck.Twins.bytes_at)
        if samecheck.Twins.same(case, at, there) != same:
            out.append(f"code of its own that calls {goes:x} instead of 735d24: not said to be {'the same' if same else 'other code'}")
    return out


def main() -> int:
    uc = unicorn.Uc(unicorn.UC_ARCH_X86, unicorn.UC_MODE_32)
    uc.mem_map(AT, 0x1000)
    checked = unknown = 0
    wrong = calls_away()
    for name, forms in SETTERS.items():
        for width, code in zip((4, 1), forms):
            for jump, kind in samecheck.JUMPS.items():
                # xor ebx, ebx; the setter; j.. over; inc ebx; over:
                run = b"\x31\xdb" + code + struct.pack("BB", 0x70 + CODES[kind], 1) + b"\x43"
                uc.mem_write(AT, run)
                uc.ctl_flush_tb()
                for a in NUMBERS:
                    for b in NUMBERS:
                        said = samecheck.goes(jump, name, width, a, b)
                        if said is None:
                            unknown += 1
                            continue
                        uc.reg_write(ux.UC_X86_REG_EAX, a)
                        uc.reg_write(ux.UC_X86_REG_ECX, b)
                        uc.emu_start(AT, AT + len(run))
                        checked += 1
                        if (uc.reg_read(ux.UC_X86_REG_EBX) == 0) != said:
                            wrong.append(f"{name} ({width} bytes) {a:x}, {b:x}; {jump}: said {said}")
    print("\n".join(wrong[:20]))
    print(f"samecheck-test: {checked} jumps as the processor goes but {len(wrong)}; {unknown} said to be unknown")
    return 1 if wrong or checked < 60000 else 0


if __name__ == "__main__":
    sys.exit(main())
