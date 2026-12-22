#!/usr/bin/env python3
"""C++ declarations for a class chain's vtable slots, from the executable.

A class in src/ declares its vtable's slots as virtual functions named by
the functions in them (docs/HOOK.md, "The script natives"), and a class
deriving from another declares only the slots after its base's: its own
functions in the base's slots are called through the base's names. For a
deep chain (the units have 363 slots) this writes those declarations:

  tools/vtable.py CLASS ROOT    the classes from ROOT (exclusive) down to
                                CLASS, each with the slots it adds

CLASS and ROOT are vtable addresses; the chain between them follows
config/classes.tsv's base column (MOON_GAME=lostsouls: that game's), with --base VT=BASE for a base the
column has wrong or uncertain (a `?`). A slot's arguments are counted
from its function's `ret N` (__thiscall: the callee pops them), each an
`int` until known, and so is its return value. A function in several of
the chain's slots is named once by its address and again with `_s<slot>`.
The fields aren't written: only what code reads becomes a field.
"""
from __future__ import annotations

import argparse
import os
import struct
import sys
from pathlib import Path

import capstone
import pefile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game  # noqa: E402

EXE = game.EXE
CLASSES = game.CONFIG / "classes.tsv"
PURECALL = game.THIS.purecall       # a slot without a function


class Exe:
    def __init__(self, path: Path) -> None:
        self.pe = pefile.PE(str(path), fast_load=True)
        self.base: int = self.pe.OPTIONAL_HEADER.ImageBase
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)

    def read(self, address: int, size: int) -> bytes:
        return bytes(self.pe.get_data(address - self.base, size))

    def dword(self, address: int) -> int:
        value: int = struct.unpack("<I", self.read(address, 4))[0]
        return value

    def popped(self, address: int) -> int | None:
        """The bytes the function at address pops on return: its first ret's
        operand, or None if no ret comes before code it can't follow."""
        if address == PURECALL:
            return None
        for k, i in enumerate(self.md.disasm(self.read(address, 0x2000), address)):
            if k == 0 and i.mnemonic == "jmp" and i.op_str.startswith("0x"):
                return self.popped(int(i.op_str, 16))     # a thunk
            if i.mnemonic == "ret":
                return int(i.op_str, 16) if i.op_str else 0
            if i.mnemonic == "jmp" and not i.op_str.startswith("0x"):
                return None     # through a table: a switch, or a tail call
        return None


def load_classes() -> dict[int, tuple[int | None, int]]:
    """vtable -> (base or None, slots)."""
    out: dict[int, tuple[int | None, int]] = {}
    for line in CLASSES.read_text().splitlines():
        if line.startswith("#") or not line.strip():
            continue
        c = line.split("\t")
        if not c[0][:1].isdigit():
            continue
        base = c[2].rstrip("?")
        out[int(c[0], 16)] = (int(base, 16) if base not in ("", "-") else None, int(c[3]))
    return out


def chain(target: int, root: int, classes: dict[int, tuple[int | None, int]],
          overrides: dict[int, int]) -> list[int]:
    """The classes from root's child down to target."""
    out = [target]
    while out[-1] != root:
        v = out[-1]
        base = overrides.get(v, classes.get(v, (None, 0))[0])
        if base is None:
            raise SystemExit(f"vtable: {v:08x} has no base on the way to {root:08x} (--base?)")
        out.append(base)
    return list(reversed(out[:-1]))


def declarations(exe: Exe, vt: int, first: int, slots: int, taken: set[str]) -> list[str]:
    lines: list[str] = []
    for slot in range(first, slots):
        fn = exe.dword(vt + 4 * slot)
        name = f"FUN_{fn:08x}"
        if name in taken:
            name = f"{name}_s{slot}"
        taken.add(name)
        popped = exe.popped(fn)
        if popped is None:
            args = "..." if fn != PURECALL else ""
            note = "  // pure" if fn == PURECALL else "  // arguments unknown"
        else:
            args = ", ".join(f"int {chr(ord('a') + k)}" for k in range(popped // 4))
            note = ""
        lines.append(f"    virtual int {name}({'' if args == '...' else args});{note}")
    return lines


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("cls", help="the class's vtable")
    ap.add_argument("root", help="the vtable of the base the chain starts after")
    ap.add_argument("--base", action="append", default=[], metavar="VT=BASE")
    args = ap.parse_args()
    for path in (EXE, CLASSES):
        if not path.exists():
            raise SystemExit(f"vtable: no {path.relative_to(game.ROOT)}")
    classes = load_classes()
    overrides = {int(a, 16): int(b, 16) for a, b in (x.split("=") for x in args.base)}
    exe = Exe(EXE)
    root = int(args.root, 16)
    previous = classes.get(root, (None, 0))[1]
    # the root's slots (and so its bases') keep their names: the same name
    # again would override them instead of adding a slot
    taken = {f"FUN_{exe.dword(root + 4 * s):08x}" for s in range(previous)}
    base_name = f"Class_{root:08x}"
    for vt in chain(int(args.cls, 16), root, classes, overrides):
        slots = classes[vt][1]
        print(f"class Class_{vt:08x} : public {base_name} {{")
        print("public:")
        for line in declarations(exe, vt, previous, slots, taken):
            print(line)
        print("};\n")
        previous, base_name = slots, f"Class_{vt:08x}"
    return 0


if __name__ == "__main__":
    sys.exit(main())
