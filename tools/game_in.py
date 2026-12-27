#!/usr/bin/env python3
"""Whether anything of the player's game is in a file or directory that's to be passed on.

  game_in.py PATH...     every run of 32 bytes or more that's also in the executable's
                         sections, and every text of 12 characters or more that's also one
                         of the executable's or the language file's, in 8 or 16 bits a
                         character. An AppImage and a zip are unpacked first.

Runs of a few different bytes, or that count up evenly, are nobody's. Texts that src/ and
port/ have in their code, names and formats that the game's files go by, are public there
and only counted, and so are the names of Windows' functions, and what KNOWN explains. Each other hit is for a person to look
at: it's told with where it is in both, and the end is 1. --all tells the counted ones too.
"""
from __future__ import annotations

import argparse
import re
import subprocess
import sys
import tempfile
import zipfile
from collections.abc import Iterator
from pathlib import Path
from typing import NamedTuple

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parent))
import game  # noqa: E402

RUN = 32
STEP = 8                        # the executable's places that are looked up
KEY = RUN - STEP + 1            # so long that each run has one of them in it whole
TEXT = 12

# Places in Lost Souls whose bytes others have too, and why
KNOWN = {
    range(0x00457180, 0x004571E0): "functions that only give back 8, 9, 10 and so on",
    range(0x0075AD80, 0x0075AF80): "deflate's lengths and distances (zlib's; SDL has them for PNG)",
    range(0x0075B0C0, 0x0075B5C0): "deflate's fixed codes (zlib's, which the program for Windows has in it)",
    range(0x0075B5C0, 0x0075B7C0): "deflate's codes of distances (the same)",
    range(0x0075B7C0, 0x0075B8F0): "deflate's codes of lengths (the same)",
    range(0x0075B8F0, 0x0075B940): "MPEG-1's bit rates",
    range(0x0075BE30, 0x0075BE70): "the C library's names of the months",
    range(0x00768180, 0x007681C0): "small numbers in order",
    range(0x007758A0, 0x007758C0): "the processors' makers, as the processor says them",
    range(0x00776300, 0x00777800): "zlib's texts and tables",
}


class Hit(NamedTuple):
    where: int                  # in the file
    address: int                # in the game
    data: bytes


def trivial(data: bytes) -> bool:
    """Zeros, a pattern of a few bytes, or numbers that go up by the same."""
    if len(set(data)) <= 4:
        return True
    for width in (1, 2, 4, 8):
        words = [int.from_bytes(data[i:i + width], "little") for i in range(0, len(data) - width + 1, width)]
        if len({b - a for a, b in zip(words, words[1:], strict=False)}) <= 1:
            return True
    return False


class Sections:
    def __init__(self, path: Path) -> None:
        pe = pefile.PE(str(path), fast_load=True)
        base = pe.OPTIONAL_HEADER.ImageBase
        self.parts = [(base + s.VirtualAddress, s.get_data()) for s in pe.sections
                      if getattr(s, "Name").rstrip(b"\0") in (b".text", b".rdata", b".data")]
        self.keys: dict[bytes, tuple[int, int]] = {}
        for n, (_, data) in enumerate(self.parts):
            for i in range(0, len(data) - KEY + 1, STEP):
                key = data[i:i + KEY]
                if len(set(key)) > 2:
                    self.keys.setdefault(key, (n, i))

    def runs(self, data: bytes) -> Iterator[Hit]:
        at, keys = 0, self.keys
        while at <= len(data) - KEY:
            found = keys.get(data[at:at + KEY])
            if found is None:
                at += 1
                continue
            base, part = self.parts[found[0]]
            start, there, end = at, found[1], at + KEY
            while start and there and data[start - 1] == part[there - 1]:
                start, there = start - 1, there - 1
            while end < len(data) and there + end - start < len(part) and data[end] == part[there + end - start]:
                end += 1
            if end - start >= RUN and not trivial(data[start:end]):
                yield Hit(start, base + there, data[start:end])
            at = max(at + 1, end - KEY + 1)

    def texts(self) -> set[bytes]:
        return {t for _, data in self.parts for t in texts_in(data)}

    def why(self, text: bytes) -> str | None:
        """KNOWN's reason for a text that's only in such a place."""
        places = [base + at for base, data in self.parts if (at := data.find(text)) >= 0]
        return why_known(places[0]) if places else None


def of_windows() -> bytes:
    """Names of Windows' that the game asks for as well: whoever calls it has them. And OpenGL's,
    which SDL has for Windows."""
    pe = pefile.PE(str(game.EXE))
    imports = getattr(pe, "DIRECTORY_ENTRY_IMPORT")
    names = [one.dll for one in imports] + [f.name for one in imports for f in one.imports if f.name]
    return b"\n".join([*names, b"opengl32.dll", b"glGetIntegerv"])


def why_known(address: int) -> str | None:
    return next((why for place, why in KNOWN.items() if address in place), None)


def public() -> bytes:
    """Our sources, the texts in them as the compiler has them."""
    code = "\n".join(f.read_text() for d in ("src", "port") for f in sorted((game.ROOT / d).rglob("*"))
                     if f.suffix in (".h", ".cpp"))
    joined = re.sub(r'"\s*\n\s*L?"', "", code)
    return joined.replace('\\"', '"').replace("\\\\", "\\").encode()


def only_texts_of(data: bytes, ours: bytes) -> bool:
    """Whether a run is texts of our sources, or parts of them, and zeros."""
    for one in (data, data[::2], data[1::2]):
        rest = data.replace(b"\0", b"")
        parts = [t for t in one.split(b"\0") if t]
        if len(b"".join(parts)) == len(rest) and all(t in ours for t in parts):
            return True
    return False


def texts_in(data: bytes) -> set[bytes]:
    """The texts of a file, those of 16 bits a character as if they had 8."""
    narrow = re.findall(rb"[\x20-\x7e]{%d,}" % TEXT, data)
    wide = [t[::2] for t in re.findall(rb"(?:[\x20-\x7e]\0){%d,}" % TEXT, data)]
    return {t.strip() for t in narrow + wide if len(t.strip()) >= TEXT and len(set(t)) > 2}


def files_of(path: Path, to: Path) -> Iterator[Path]:
    if path.suffix == ".AppImage":
        yield path                              # as it is, too: what isn't packed
        subprocess.run([path.resolve(), "--appimage-extract"], cwd=to, check=True, stdout=subprocess.DEVNULL)
        path = to / "squashfs-root"
    if path.suffix == ".zip":
        yield path
        with zipfile.ZipFile(path) as packed:
            packed.extractall(to / "zip")
        path = to / "zip"
    yield from (sorted(f for f in path.rglob("*") if f.is_file() and not f.is_symlink()) if path.is_dir() else [path])


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("path", type=Path, nargs="+")
    parser.add_argument("--all", action="store_true")
    args = parser.parse_args()
    ours = public() + b"\n" + of_windows()
    sections = Sections(game.EXE)
    known = sections.texts()
    for file in game.ORIG.rglob("*"):
        if file.suffix.lower() == ".lan":
            known |= texts_in(file.read_bytes())
    count = 0
    with tempfile.TemporaryDirectory() as made:
        for path in args.path:
            for file in files_of(path, Path(made)):
                data = file.read_bytes()
                hits = [(why_known(h.address) or only_texts_of(h.data, ours),
                         f"{h.where:#x}: {len(h.data)} bytes of {h.address:08x}: {h.data[:48]!r}") for h in sections.runs(data)]
                hits += [(sections.why(t) or t in ours, f"text {t[:100]!r}") for t in sorted(texts_in(data) & known)]
                new = [line for explained, line in hits if not explained]
                count += len(new)
                print(f"game_in: {file.name}: {len(data)} bytes, {len(hits) - len(new)} public, {len(new)} to look at")
                for line in [line for _, line in hits] if args.all else new:
                    print(f"  {line}")
    return int(count > 0)


if __name__ == "__main__":
    sys.exit(main())
