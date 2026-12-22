#!/usr/bin/env python3
"""The game's compiled scripts, .eco (docs/FORMATS.md): parse, disassemble, count.

  eco.py dis FILE.eco                 the code, with its relocations, strings and natives
  eco.py info FILE.eco                the blocks and their sizes
  eco.py natives [-o OUT.tsv]         every native's call sites across all scripts
  eco.py kinds                        the kinds of script, and per kind the states,
                                      events and slots the scripts fill, with their
                                      arguments
  eco.py check                        every script of the game's files parsed and
                                      written again byte for byte, and what
                                      docs/SCRIPTS.md says about entering them
                                      checked against each (make eco-check)

A script is i386 machine code with relocation tables. It calls the game's
natives by their registration index (docs/SCRIPTS.md). `dis` and `natives`
name a native by its index, its address (from build/map/script_bindings.tsv,
`make script-bindings`) and its name where config/symbols.tsv has one.

`natives` and `check` read the scripts straight out of the archives in
the game's files (tools/wd.py). Like everything from the game, what they print
stays out of the repository.
"""
from __future__ import annotations

import argparse
import os
import struct
import sys
from collections import Counter, defaultdict
from dataclasses import dataclass, field
from pathlib import Path
from typing import TypedDict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game  # noqa: E402
import symbols  # noqa: E402
import wd  # noqa: E402

MAGIC = 0x004F4345   # "ECO\0", compared by the reader at 0x6d0520
# The only version the reader accepts, and the files' ending: the layout is the same in both games
# (Lost Souls' reader is 0x6e6a20)
VERSION, ENDING = {"e2150": (1, ".eco"), "lostsouls": (2, ".ecomp")}[game.NAME]
CALL = 0xE8          # call rel32: every native call site
PROLOGUE = b"\x55\x89\xe5"  # push ebp; mov ebp, esp: the start of every entry point


class FormatError(Exception):
    pass


# The kinds of script, by their numbers of handler slots and events
# (docs/SCRIPTS.md, "Entering a script"). Missions and game types have the
# same shape; a mission level runs either. Lost Souls' campaigns have an event
# more and its units 14 commands more.
KINDS = {(3, 0): "aiplayer", (3, 19): "campaign", (10, 22): "mission",
         (125, 9): "unit", (125, 0): "unit"} if game.NAME == "e2150" else {
         (3, 0): "aiplayer", (3, 20): "campaign", (10, 22): "mission",
         (139, 9): "unit", (139, 0): "unit"}

# The arguments the engine passes to each event, after the variables
EVENT_ARGS = {
    "campaign": ({0: 1, 1: 2, 2: 3, **{i: 0 for i in range(3, 11)}, **{i: 4 for i in range(11, 19)}}
                 if game.NAME == "e2150" else   # Lost Souls': 0x5733c0, 0x574240, 0x574b40
                 {0: 1, 1: 2, 2: 2, 3: 3, **{i: 0 for i in range(4, 12)}, **{i: 4 for i in range(12, 20)}}),
    "mission": {**{i: 0 for i in range(10)}, 10: 2, 11: 1, 12: 1, 13: 0, **{i: 4 for i in range(14, 22)}},
    "unit": {0: 0, 1: 1, 2: 1, 3: 2, 4: 2, 5: 1, 6: 0, 7: 0, 8: 0},
}
# ... and to the slots whose callers are known: 0 releases, 1 reads or writes
# the variables; the game types' 4 to 9 get the option chosen
SLOT_ARGS = {
    "aiplayer": {0: 0, 1: 0},
    "campaign": {0: 0, 1: 0},
    "mission": {0: 0, 1: 0, 2: 0, 3: 0, **{i: 1 for i in range(4, 10)}},
    "unit": {0: 0, 1: 0, 3: 0, 4: 0},
}


def kind(s: Script) -> str | None:
    return KINDS.get((len(s.handlers), len(s.table)))


def slot_label(k: str | None, i: int) -> str:
    if i == 0:
        return "slot_0 (release)"
    if i == 1:
        return "slot_1 (serialize)"
    if k == "unit" and i >= 5:
        return f"slot_{i} (command {i})"
    return f"slot_{i}"


@dataclass
class Handler:
    """One 20-byte slot of the handler table. Only `code` is relocated (0x6cfc00)."""
    code: int          # offset into the code, 0 for an empty slot
    value: int         # offset of its descriptor in the strings block, or 0
    rest: tuple[int, ...] = (0, 0, 0)  # always 0 in the install


@dataclass
class Script:
    header: int                                    # the variables' size in bytes, kept at +0xc0
    strings: bytes = b""                           # NUL-terminated strings, addressed by offset
    string_relocs: list[int] = field(default_factory=list)   # code offsets of imm32s that get the strings' base added
    native_relocs: list[tuple[int, int]] = field(default_factory=list)   # (code offset of a call's rel32, native index)
    entries: list[int] = field(default_factory=list)          # the states: code offsets, all relocated
    handlers: list[Handler] = field(default_factory=list)         # Handler per slot
    table: list[int] = field(default_factory=list)            # the events: code offsets, relocated where non-zero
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


def load_natives() -> dict[int, tuple[int, int, str, str | None]]:
    """Registration index -> (native address, flag, types, name or None), if make script-bindings has run."""
    tsv = game.MAP / "script_bindings.tsv"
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
        k = kind(s)
        for i, off in enumerate(s.entries):
            labels[off].append(f"state_{i}")
        for i, h in enumerate(s.handlers):
            if h.code:
                desc = f" (descriptor at {h.value:#x})" if h.value else ""
                labels[h.code].append(slot_label(k, i) + desc)
        for i, off in enumerate(s.table):
            if off:
                n = EVENT_ARGS.get(k, {}).get(i)
                labels[off].append(f"event_{i}" + ("" if n is None else f" ({n} args)"))
        calls = {off - 1: idx for off, idx in s.native_relocs}
        strs = set(s.string_relocs)
        print(f"; {p}: a {k or 'unknown kind of'} script, {s.header} bytes of variables, {len(s.code)} bytes of code")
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
    for arc, path, data in wd.files(ENDING):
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


def ret_args(code: bytes, off: int) -> int | None:
    """The arguments a function pops, after the variables (its first ret)."""
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    for ins in md.disasm(code[off:], off):
        if ins.mnemonic == "ret":
            return (int(ins.op_str, 0) if ins.op_str else 0) // 4 - 1
    return None


def saved_words(s: Script) -> int:
    """The words slot 1 hands the stream: one `lea eax, [esi + n]` each."""
    import capstone
    import re
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    n = 0
    for ins in md.disasm(s.code[s.handlers[1].code:], s.handlers[1].code):
        if ins.mnemonic == "ret":
            break
        if ins.mnemonic == "lea" and re.match(r"eax, \[esi(?: \+ (0x[0-9a-f]+|\d+))?\]$", ins.op_str):
            n += 1
    return n


def check_entering(s: Script, what: str) -> str:
    """docs/SCRIPTS.md's account of entering a script, against one script."""
    k = kind(s)
    if k is None:
        raise FormatError(f"{what}: {len(s.handlers)} slots and {len(s.table)} events, no known kind")
    for i, off in enumerate(s.entries):
        if ret_args(s.code, off) != 0:
            raise FormatError(f"{what}: state {i} takes arguments")
    for i, off in enumerate(s.table):
        if off and ret_args(s.code, off) != EVENT_ARGS.get(k, {}).get(i):
            raise FormatError(f"{what}: event {i} takes {ret_args(s.code, off)} arguments")
    for i, h in enumerate(s.handlers):
        want = SLOT_ARGS[k].get(i)
        if h.code and want is not None and ret_args(s.code, h.code) != want:
            raise FormatError(f"{what}: slot {i} takes {ret_args(s.code, h.code)} arguments")
        if h.value and h.value + 0x14 > len(s.strings):
            raise FormatError(f"{what}: slot {i}'s descriptor outside the strings")
    if not s.handlers[1].code or saved_words(s) * 4 != s.header:
        raise FormatError(f"{what}: slot 1 doesn't save the {s.header} bytes of variables")
    return k


class KindTally(TypedDict):
    """cmd_kinds' counts for one kind: scripts, states, each event's and slot's arguments."""
    n: int
    states: Counter[int]
    events: defaultdict[int, Counter[int | None]]
    slots: defaultdict[int, Counter[int | None]]


def cmd_kinds(args: argparse.Namespace) -> None:
    seen: defaultdict[str, KindTally] = defaultdict(
        lambda: KindTally(n=0, states=Counter(), events=defaultdict(Counter), slots=defaultdict(Counter)))
    for arc, path, data in wd.files(ENDING):
        s = parse(data, path)
        k = seen[kind(s) or f"{len(s.handlers)} slots, {len(s.table)} events"]
        k["n"] += 1
        k["states"][len(s.entries)] += 1
        for i, off in enumerate(s.table):
            if off:
                k["events"][i][ret_args(s.code, off)] += 1
        for i, h in enumerate(s.handlers):
            if h.code:
                k["slots"][i][ret_args(s.code, h.code)] += 1
    for name, k in sorted(seen.items()):
        print(f"{name}: {k['n']} scripts, states {dict(sorted(k['states'].items()))}")
        for what in ("events", "slots"):
            for i, c in sorted(k[what].items()):
                counts = ", ".join(f"{a} args in {n}" for a, n in sorted(c.items()))
                print(f"  {what[:-1]} {i}: {counts}")


def cmd_check(args: argparse.Namespace) -> None:
    n = 0
    kinds: Counter[str] = Counter()
    for arc, path, data in wd.files(ENDING):
        s = parse(data, f"{arc}:{path}")
        validate(s, f"{arc}:{path}")
        if s.pack() != data:
            raise SystemExit(f"eco-check: {arc}:{path} doesn't write back byte for byte")
        bad = [e for e in s.entries if s.code[e:e + 3] != PROLOGUE]
        if bad:
            raise SystemExit(f"eco-check: {arc}:{path}: entries without a prologue at {bad}")
        kinds[check_entering(s, f"{arc}:{path}")] += 1
        n += 1
    if not n:
        raise SystemExit("eco-check: no scripts (make import first)")
    print(f"eco-check: {n} scripts parse, relocate inside their code, start each entry with a prologue, "
          "and write back byte for byte")
    print("eco-check: " + ", ".join(f"{c} {k}" for k, c in sorted(kinds.items())) + " scripts, each "
          "with its kind's arguments to its states, events and slots, and slot 1 saving its variables")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    for name in ("dis", "info"):
        s = sub.add_parser(name)
        s.add_argument("files", nargs="+")
    s = sub.add_parser("natives")
    s.add_argument("-o", "--output")
    sub.add_parser("kinds")
    sub.add_parser("check")
    args = ap.parse_args()
    try:
        {"dis": cmd_dis, "info": cmd_info, "natives": cmd_natives, "kinds": cmd_kinds,
         "check": cmd_check}[args.cmd](args)
    except (FormatError, wd.FormatError) as e:
        raise SystemExit(f"eco: {e}")


if __name__ == "__main__":
    main()
