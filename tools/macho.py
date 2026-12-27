"""What GNU's tools do to an object for the port's link and Apple's don't
(docs/PORT.md, "On a Mac"): a Mach-O object's symbols weakened, as objcopy
--weaken-symbol does it, and its calls sent elsewhere, as ld's --wrap does.
"""
from __future__ import annotations

import struct
from collections.abc import Iterable
from pathlib import Path

MAGIC_64 = 0xfeedfacf
LC_SYMTAB = 2
N_STAB, N_TYPE, N_EXT = 0xe0, 0x0e, 0x01
N_WEAK_REF, N_WEAK_DEF = 0x40, 0x80
HEADER, NLIST = 32, struct.Struct("<IBBHQ")


def symbol_table(data: bytes) -> int | None:
    """Where an object's load command for its symbols is."""
    magic, _, _, _, commands = struct.unpack_from("<5I", data)
    if magic != MAGIC_64:
        raise ValueError("not a Mach-O object of 64 bits")
    at = HEADER
    for _ in range(commands):
        command, size = struct.unpack_from("<2I", data, at)
        if command == LC_SYMTAB:
            return at
        at += size
    return None


def may_be_absent(data: bytes) -> set[str]:
    """The names an object uses if somebody has them (__attribute__((weak))), as C has them. GNU's
    linker leaves the others 0 by itself, Apple's wants to be told of each (-U)."""
    at = symbol_table(data)
    if at is None:
        return set()
    symbols, count, texts, _ = struct.unpack_from("<4I", data, at + 8)
    found = set()
    for i in range(count):
        text, kind, _, about, _ = NLIST.unpack_from(data, symbols + i * NLIST.size)
        if not kind & N_STAB and not kind & N_TYPE and about & N_WEAK_REF:
            found.add(data[texts + text:data.index(b"\0", texts + text)].decode().removeprefix("_"))
    return found


def changed(data: bytes, weak: str = "", wrapped: Iterable[str] = ()) -> bytes:
    """The object with each defined name that starts with `weak` weak, and what it
    calls of `wrapped` (names as C has them) called __wrap_NAME there, __real_NAME the name itself."""
    at = symbol_table(data)
    if at is None:
        return data
    symbols, count, texts, texts_size = struct.unpack_from("<4I", data, at + 8)
    if texts + texts_size != len(data):
        raise ValueError("something follows the names, which can't grow then")
    # (a name given by asm("...") has no _ before it)
    calls = {f"_{name}": f"___wrap_{name}" for name in wrapped}
    ways_back = {f"{under}__real_{name}": f"_{name}" for name in wrapped for under in ("", "_")}
    given = {f"__wrap_{name}": f"___wrap_{name}" for name in wrapped}
    out, more = bytearray(data), bytearray()
    for i in range(count):
        place = symbols + i * NLIST.size
        text, kind, section, about, value = NLIST.unpack_from(data, place)
        if kind & N_STAB or not kind & N_EXT:
            continue
        start = texts + text
        name = data[start:data.index(b"\0", start)].decode()
        is_defined = bool(kind & N_TYPE)
        if is_defined and weak and name.startswith(f"_{weak}"):
            about |= N_WEAK_DEF
        if new := given.get(name) if is_defined else {**calls, **ways_back}.get(name):
            text = texts_size + len(more)
            more += new.encode() + b"\0"
        NLIST.pack_into(out, place, text, kind, section, about, value)
    struct.pack_into("<I", out, at + 20, texts_size + len(more))
    return bytes(out + more)


def change(source: Path, to: Path, weak: str = "", wrapped: Iterable[str] = ()) -> None:
    to.write_bytes(changed(source.read_bytes(), weak, wrapped))
