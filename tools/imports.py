#!/usr/bin/env python3
"""What the game asks of Windows: each import, and which functions use it.

  tools/imports.py                  each library's functions, how often used and where
  tools/imports.py NAME..           these only: regular expressions of the function's name
                                    or the library's; each user with its file in src/
  tools/imports.py --region crt     users in a region of the map's other than the game's

Read from the executable: every place in its code where the address of an import's slot
stands (call [slot], mov reg, [slot]), and every call or jump to a thunk (jmp [slot]).
A user is written as src/ names it, with its file, or as the map does with a - if it
isn't written. Code the map has no function for is named after where it begins, CODE_. All of it goes to build/map/imports.tsv. $MOON_GAME chooses the game;
needs make import and make map. docs/PLATFORM.md is written from this.
"""
from __future__ import annotations

import argparse
import re
import sys
from bisect import bisect_right
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
import game  # noqa: E402
import names  # noqa: E402

OUT = game.MAP / "imports.tsv"
# a function's body begun: its last name, its arguments, an initialiser's or const
BODY = re.compile(r"^(?![ \t#/}])[^;{}#]*?\b((?:\w+::)?~?\w+_[0-9a-f]{8}(?:_s\d+)?)\("
                  r"[^;{}]*?\)[^;{}()]*(?::[^;{}]*)?\{", re.M)


class Use(NamedTuple):
    dll: str
    function: str
    user: int                   # the function it's in
    sites: int
    region: str
    name: str                   # ours, or the map's
    file: str                   # in src/, or -


def written() -> dict[int, tuple[str, str]]:
    """The functions of src/: address -> name, file."""
    out: dict[int, tuple[str, str]] = {}
    for path in sorted((game.ROOT / "src").glob("*.cpp")):
        for m in BODY.finditer(names.source(path)):
            at = game.named(m.group(1))
            if at is not None:
                out.setdefault(at, (m.group(1), path.name))
    return out


def uses() -> list[Use]:
    import pefile
    pe = pefile.PE(str(game.EXE), fast_load=True)
    pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
    slots: dict[int, tuple[str, str]] = {}
    for dll in getattr(pe, "DIRECTORY_ENTRY_IMPORT", []):
        library = dll.dll.decode().lower().removesuffix(".dll")
        for i in dll.imports:
            slots[i.address] = (library, i.name.decode() if i.name else f"ordinal {i.ordinal}")
    starts: list[int] = []
    functions: list[tuple[int, str, str]] = []
    for line in (game.MAP / "functions.tsv").read_text().splitlines()[1:]:
        c = line.split("\t")
        starts.append(int(c[0], 16))
        functions.append((int(c[1]), c[2], c[3]))
    low, high = game.THIS.text
    code = pe.get_data(low - pe.OPTIONAL_HEADER.ImageBase, high - low)
    found: dict[tuple[int, int], int] = {}      # (slot, where the user starts) -> sites
    thunks: dict[int, int] = {}

    def add(slot: int, at: int) -> None:
        n = bisect_right(starts, at) - 1
        if n < 0:
            return
        user = starts[n]
        end = user + functions[n][0]
        if at >= end:               # after the function: code of none
            user = end
            while code[user - low] in (0x90, 0xcc):
                user += 1
        found[slot, user] = found.get((slot, user), 0) + 1

    # an instruction with a slot's address in it: ff 15 a call, ff 25 a jump,
    # a1 and 8b with a register a load
    for m in re.finditer(rb"(?s)(?=(\xff\x15|\xff\x25|\xa1|\x8b[\x05\x0d\x15\x1d\x25\x2d\x35\x3d])(.{4}))", code):
        slot = int.from_bytes(m.group(2), "little")
        if slot not in slots:
            continue
        if m.group(1) == b"\xff\x25":
            thunks[low + m.start()] = slot
        else:
            add(slot, low + m.start())
    for m in re.finditer(rb"(?s)(?=[\xe8\xe9](.{4}))", code):
        at = low + m.start()
        to = at + 5 + int.from_bytes(m.group(1), "little", signed=True)
        if to in thunks:
            add(thunks[to], at)

    ours = written()
    out: list[Use] = []
    for (slot, user), sites in found.items():
        n = bisect_right(starts, user) - 1
        _, region, name = functions[n]
        if starts[n] != user:
            name = f"CODE_{user:08x}"
        name, file = ours.get(user, (name, "-"))
        out.append(Use(*slots[slot], user, sites, region, name, file))
    return sorted(out)


def main() -> int:
    ap = argparse.ArgumentParser(description=(__doc__ or "").split("\n\n")[0])
    ap.add_argument("names", nargs="*", help="regular expressions of functions or libraries")
    ap.add_argument("--region", default="game", help="the users' region (game); all for every one")
    args = ap.parse_args()
    if not game.EXE.exists():
        print("imports: " + game.missing(), file=sys.stderr)
        return 1
    if not (game.MAP / "functions.tsv").exists():
        print("imports: no map: make map first", file=sys.stderr)
        return 1
    all_uses = uses()
    OUT.write_text("dll\tfunction\tuser\tsites\tregion\tname\tfile\n" + "".join(
        f"{u.dll}\t{u.function}\t{u.user:08x}\t{u.sites}\t{u.region}\t{u.name}\t{u.file}\n"
        for u in all_uses))
    kept = [u for u in all_uses if args.region in ("all", u.region)]
    if args.names:
        wanted = re.compile("|".join(f"(?:{n})" for n in args.names), re.I)
        kept = [u for u in kept if wanted.fullmatch(u.function) or wanted.fullmatch(u.dll)]
    by: dict[tuple[str, str], list[Use]] = {}
    for u in kept:
        by.setdefault((u.dll, u.function), []).append(u)
    last = ""
    for (dll, function), users in by.items():
        if dll != last:
            print(f"{dll}:")
            last = dll
        if args.names:
            print(f"  {function}")
            for u in users:
                print(f"    {u.user:08x}  {u.name:<44} {u.file}" + (f"  x{u.sites}" if u.sites > 1 else ""))
        else:
            files = sorted({u.file for u in users} - {"-"})
            left = sum(u.file == "-" for u in users)
            print(f"  {function:<32} {len(users):4}  {' '.join(files)}"
                  + (f" ({left} not written)" if left else ""))
    print(f"imports: {len(by)} functions of {len({d for d, _ in by})} libraries, "
          f"{len({u.user for u in kept})} users; {OUT.relative_to(game.ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
