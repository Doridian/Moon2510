#!/usr/bin/env python3
"""The game's compiled scripts, .eco (docs/FORMATS.md): parse, disassemble, count.

  eco.py dis FILE.eco                 the code, with its relocations, strings and natives
  eco.py info FILE.eco                the blocks and their sizes
  eco.py natives [-o OUT.tsv]         every native's call sites across all scripts
  eco.py check                        every script in orig/'s archives parsed and
                                      written again byte for byte (make eco-check)

A script is i386 machine code with relocation tables. It calls the game's
natives by their registration index (docs/SCRIPTS.md). `dis` and `natives`
name a native by its index, its address (from build/map/script_bindings.tsv,
`make script-bindings`) and its name where config/symbols.tsv has one.

`natives` and `check` read the scripts straight out of the archives in
orig/WDFiles (tools/wd.py). Like everything from the game, what they print
stays out of the repository.
"""
from __future__ import annotations

import argparse
import os
import struct
import sys
from collections import Counter, defaultdict
from collections.abc import Iterator
from dataclasses import dataclass, field
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import symbols  # noqa: E402
import wd  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
MAGIC = 0x004F4345   # "ECO\0", compared by the reader at 0x6d0520
VERSION = 1          # the only version the reader accepts
CALL = 0xE8          # call rel32: every native call site
PROLOGUE = b"\x55\x89\xe5"  # push ebp; mov ebp, esp: the start of every entry point


class FormatError(Exception):
    pass


@dataclass
class Handler:
    """One 20-byte slot of the handler table. Only `code` is relocated (0x6cfc00)."""
    code: int          # offset into the code, 0 for an empty slot
    value: int         # meaning not established
    rest: tuple[int, ...] = (0, 0, 0)  # always 0 in the install


@dataclass
class Script:
    header: int                                    # the u32 after the version, kept at +0xc0
    strings: bytes = b""                           # NUL-terminated strings, addressed by offset
    string_relocs: list[int] = field(default_factory=list)   # code offsets of imm32s that get the strings' base added
    native_relocs: list[tuple[int, int]] = field(default_factory=list)   # (code offset of a call's rel32, native index)
    entries: list[int] = field(default_factory=list)          # code offsets, all relocated
    handlers: list[Handler] = field(default_factory=list)         # Handler per slot
    table: list[int] = field(default_factory=list)            # code offsets, relocated where non-zero
    code: bytes = b""

    def pack(self) -> bytes:
        out = bytearray(struct.pack("<III", MAGIC, VERSION, self.header))
        out += struct.pack("<I", len(self.strings)) + self.strings
        out += struct.pack(f"<I{len(self.string_relocs)}I", len(self.string_relocs), *self.string_relocs)
        out += struct.pack("<I", len(self.native_relocs))
        for off, idx in self.native_relocs:
            out += struct.pack("<II", off, idx)
        out += struct.pack(f"<I{len(self.entries)}I", len(self.entries), *self.entries)
        out += struct.pack("<I", len(self.handlers))
        for h in self.handlers:
            out += struct.pack("<5I", h.code, h.value, *h.rest)
        out += struct.pack(f"<I{len(self.table)}I", len(self.table), *self.table)
        out += struct.pack("<I", len(self.code)) + self.code
        return bytes(out)

    def string_at(self, off: int) -> bytes:
        end = self.strings.find(b"\0", off)
        return self.strings[off:end if end >= 0 else len(self.strings)]


def parse(data: bytes, what: str = "script") -> Script:
    """The blocks in the order 0x6d0520 reads them."""
    pos = 0

    def u32() -> int:
        nonlocal pos
        if pos + 4 > len(data):
            raise FormatError(f"{what}: ends at {pos}")
        v = struct.unpack_from("<I", data, pos)[0]
        pos += 4
        return v

    def array(n: int, unit: int) -> bytes:
        nonlocal pos
        if pos + n * unit > len(data):
            raise FormatError(f"{what}: a block runs past the end")
        b = data[pos:pos + n * unit]
        pos += n * unit
        return b

    if u32() != MAGIC:
        raise FormatError(f"{what}: not an .eco file")
    if (v := u32()) != VERSION:
        raise FormatError(f"{what}: version {v}, the reader takes only {VERSION}")
    s = Script(u32())
    s.strings = array(u32(), 1)
    n = u32()
    s.string_relocs = list(struct.unpack(f"<{n}I", array(n, 4)))
    n = u32()
    flat = struct.unpack(f"<{2 * n}I", array(n, 8))
    s.native_relocs = list(zip(flat[::2], flat[1::2]))
    n = u32()
    s.entries = list(struct.unpack(f"<{n}I", array(n, 4)))
    n = u32()
    for i in range(n):
        r = struct.unpack("<5I", array(1, 20))
        s.handlers.append(Handler(r[0], r[1], r[2:]))
    n = u32()
    s.table = list(struct.unpack(f"<{n}I", array(n, 4)))
    s.code = array(u32(), 1)
    if pos != len(data):
        raise FormatError(f"{what}: {len(data) - pos} bytes after the code")
    return s


def validate(s: Script, what: str) -> None:
    """What the loader assumes, checked: every relocation lands inside the code."""
    n = len(s.code)
    for off in s.string_relocs:
        if off + 4 > n:
            raise FormatError(f"{what}: string relocation at {off} outside the code")
        if struct.unpack_from("<I", s.code, off)[0] >= max(len(s.strings), 1):
            raise FormatError(f"{what}: string relocation at {off} points past the strings")
    for off, _ in s.native_relocs:
        if not 1 <= off <= n - 4 or s.code[off - 1] != CALL:
            raise FormatError(f"{what}: native relocation at {off} isn't a call's rel32")
    for off in s.entries + [h.code for h in s.handlers if h.code] + [t for t in s.table if t]:
        if off >= n:
            raise FormatError(f"{what}: code offset {off} outside the code")


def scripts_in_archives() -> Iterator[tuple[str, str, bytes]]:
    """(archive, member path, bytes) for every .eco in orig/WDFiles."""
    for p in sorted((ROOT / "orig" / "WDFiles").glob("*.wd")):
        arc = wd.parse(p.read_bytes(), str(p))
        for e in arc.entries:
            if e.path.lower().endswith(b".eco") and (data := arc.member(e)) is not None:
                yield p.name, e.path.decode("latin-1"), data


def load_natives() -> dict[int, tuple[int, int, str, str | None]]:
    """Registration index -> (native address, flag, types, name or None), if make script-bindings has run."""
    tsv = ROOT / "build" / "map" / "script_bindings.tsv"
    if not tsv.exists():
        return {}
    names = {s.address: s.name for s in symbols.load()}
    out: dict[int, tuple[int, int, str, str | None]] = {}
    for line in tsv.read_text().splitlines()[1:]:
        c = line.split("\t")
        addr = int(c[2], 16)
        out[int(c[0])] = (addr, int(c[3]), c[4], names.get(addr))
    return out


def native_label(idx: int, natives: dict[int, tuple[int, int, str, str | None]]) -> str:
    if idx not in natives:
        return f"native #{idx}"
    addr, flag, types, name = natives[idx]
    args = len(types.split(",")) - 1 if types else 0
    hidden = "" if flag else " +1"
    return f"native #{idx} {name or f'FUN_{addr:08x}'} ({args} args{hidden})"


def cmd_info(args: argparse.Namespace) -> None:
    for p in args.files:
        s = parse(Path(p).read_bytes(), p)
        print(f"{p}: header {s.header}, strings {len(s.strings)} bytes, {len(s.string_relocs)} string relocations, "
              f"{len(s.native_relocs)} native calls, {len(s.entries)} entries, {len(s.handlers)} handler slots "
              f"({sum(1 for h in s.handlers if h.code)} used), table {len(s.table)}, code {len(s.code)} bytes")


def cmd_dis(args: argparse.Namespace) -> None:
    import capstone
    natives = load_natives()
    for p in args.files:
        s = parse(Path(p).read_bytes(), p)
        validate(s, p)
        labels: defaultdict[int, list[str]] = defaultdict(list)
        for i, off in enumerate(s.entries):
            labels[off].append(f"entry_{i}")
        for i, h in enumerate(s.handlers):
            if h.code:
                labels[h.code].append(f"handler_{i} (value {h.value})")
        for i, off in enumerate(s.table):
            if off:
                labels[off].append(f"table_{i}")
        calls = {off - 1: idx for off, idx in s.native_relocs}
        strs = set(s.string_relocs)
        print(f"; {p}: header {s.header}, {len(s.code)} bytes of code")
        md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        md.skipdata = True
        for ins in md.disasm(s.code, 0):
            for lab in labels.get(ins.address, ()):
                print(f"\n{lab}:")
            note = ""
            if ins.address in calls:
                text = f"call    {native_label(calls[ins.address], natives)}"
            else:
                text = f"{ins.mnemonic:7} {ins.op_str}".rstrip()
                for off in range(ins.address, ins.address + ins.size - 3):
                    if off in strs:
                        so = struct.unpack_from("<I", s.code, off)[0]
                        note = f"  ; str_{so:x} {s.string_at(so).decode('latin-1')!r}"
            print(f"  {ins.address:06x}  {ins.bytes.hex():20} {text}{note}")


def cmd_natives(args: argparse.Namespace) -> None:
    natives = load_natives()
    sites: Counter[int] = Counter()
    files: defaultdict[int, set[str]] = defaultdict(set)
    total = 0
    for arc, path, data in scripts_in_archives():
        s = parse(data, path)
        total += 1
        for _, idx in s.native_relocs:
            sites[idx] += 1
            files[idx].add(path.lower())
    lines = ["index\tnative\tname\tflag\tcall_sites\tscripts"]
    for idx in sorted(set(sites) | set(natives)):
        addr, flag, _, name = natives.get(idx, (None, "", "", None))
        lines.append(f"{idx}\t{'' if addr is None else f'{addr:08x}'}\t{name or ''}\t{flag}\t{sites[idx]}\t{len(files[idx])}")
    text = "\n".join(lines) + "\n"
    if args.output:
        Path(args.output).write_text(text)
        used = sum(1 for i in sites)
        print(f"eco: {total} scripts call {used} distinct natives, {sum(sites.values())} call sites; {args.output}")
    else:
        sys.stdout.write(text)


def cmd_check(args: argparse.Namespace) -> None:
    n = 0
    for arc, path, data in scripts_in_archives():
        s = parse(data, f"{arc}:{path}")
        validate(s, f"{arc}:{path}")
        if s.pack() != data:
            raise SystemExit(f"eco-check: {arc}:{path} doesn't write back byte for byte")
        bad = [e for e in s.entries if s.code[e:e + 3] != PROLOGUE]
        if bad:
            raise SystemExit(f"eco-check: {arc}:{path}: entries without a prologue at {bad}")
        n += 1
    if not n:
        raise SystemExit("eco-check: no scripts (make import first)")
    print(f"eco-check: {n} scripts parse, relocate inside their code, start each entry with a prologue, "
          "and write back byte for byte")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    for name in ("dis", "info"):
        s = sub.add_parser(name)
        s.add_argument("files", nargs="+")
    s = sub.add_parser("natives")
    s.add_argument("-o", "--output")
    sub.add_parser("check")
    args = ap.parse_args()
    try:
        {"dis": cmd_dis, "info": cmd_info, "natives": cmd_natives, "check": cmd_check}[args.cmd](args)
    except (FormatError, wd.FormatError) as e:
        raise SystemExit(f"eco: {e}")


if __name__ == "__main__":
    main()
