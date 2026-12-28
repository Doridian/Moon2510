#!/usr/bin/env python3
"""A pack of larger pictures looked through before anybody plays with it (art/README.md,
"Checking a pack"): whether the port takes each one, and whether it fits what it replaces.

  pictures.py check [DIR] [--intended FILE] [--without-game]
        every picture under DIR, a player's directory Pictures or one pack in it (default:
        art/pictures/, make pictures-check). A line for each thing that's wrong: the file, what
        it is, what's expected. Exit code 1 if there's any.

By itself: names and directories that the port looks for; files that it reads; sizes that halve
down to the original's; pieces of one picture in one size; edges with black or white mixed in.
With the game here (make import) also: the original is there; its shape, 1, 2, 4 or 8 times as
large; clear and opaque where it is; the players' colours where it has them, and nowhere else.

What's meant to be otherwise is in FILE, a line each: the picture, the kind of fault (the word
in brackets), the reason, with tabs between. For art/pictures/ that's art/intended.tsv.

The pixels are looked at by tools/pictures.cpp, with the port's own reader: it takes a C++ compiler
($CXX, else g++ or clang++) and zlib's headers.
"""
from __future__ import annotations

import argparse
import ctypes
import functools
import hashlib
import os
import re
import shutil
import struct
import subprocess
import sys
from collections import Counter, defaultdict
from collections.abc import Callable, Iterable, Sequence
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
import game  # noqa: E402
import heavy  # noqa: E402
import tex  # noqa: E402
import wd  # noqa: E402

PICTURES = game.ROOT / "art" / "pictures"
INTENDED = game.ROOT / "art" / "intended.tsv"
SOURCES = (game.ROOT / "tools" / "pictures.cpp", game.ROOT / "port" / "platform" / "png.cpp", game.ROOT / "port" / "platform" / "png.h")
THREADS = 4

FOLDERS = ("interface", "textures", "terrains", "banners")      # where the game's textures are
OTHER_PICTURES = (".jpg", ".jpeg", ".bmp", ".tga", ".gif", ".webp", ".tif", ".tiff", ".dds", ".pcx", ".tex")
OURS_ALONE = "menu/gametitle.png"       # port/runtime/background.cpp takes it, from the port's own pictures only
LARGEST_FILE = 64 << 20                 # port/render/larger.cpp's
SCALES = (1, 2, 4, 8)                   # others don't halve down to the original's pixels (render::make_levels)
LARGEST_IMAGE = 256 * SCALES[-1]        # the game's largest images are 256 wide
ODD_SIZES = (r"interface\defbanner", r"interface\sidecols")     # the only ones whose sides aren't powers of two
OWN_NUMBER = re.compile(r"textures\\pysht_\d")          # textures with a number in their own names
HAS_ALPHA = 0x70                        # an image's flags (port/render/renderer.cpp, has_alpha)

# Measured in the finished pictures of art/pictures/ (art/README.md)
MOST_OFF = 0.005                        # of the pixels may be clear or opaque where the original isn't
MOST_MIXED = 0.6                        # of an edge's pixels may look like mixed with black or white
LEAST_EDGE = 64                         # pixels, or there's too little of an edge to tell
NEAR = 2                                # pixels of the original that a place may be off, as in pictures.cpp
TOLD_APART = 24                         # of 255: from there on two colours count as different

# The images whose parts make one control in its states, by the game's table of its windows'
# looks; the others of these textures have nothing to do with each other
LOOK = ((0, 1, 2, 3, 4, 5, 6, 7), (9, 10), (11, 27), (13, 14, 18, 19), (15, 24), (16, 17), (20, 21), (22, 23))
SHARED_LOOK = ((6, 7), (9, 10), (11, 27), (13, 14), (15, 25), (16, 17), (18, 19), (20, 21), (22, 23))
LOOSE = re.compile(r"interface\\(dial(32|64)|cursors)|textures\\symbolic$|banners\\")


class Failed(Exception):
    """The check can't be made."""


class Problem(NamedTuple):
    file: str
    kind: str
    text: str

    def __str__(self) -> str:
        return f"{self.file}: {self.text} [{self.kind}]"


class Piece(NamedTuple):
    """What a picture is for, by its name."""
    file: str
    texture: str                        # interface\dial32ucs
    index: int
    numbered: bool
    across: int = 1
    down: int = 1

    def rank(self) -> tuple[int, bool, str]:
        """Of several for one image the port takes the lowest (file_for in port/render/larger.cpp)."""
        form = 0 if self.numbered and "x" not in self.file.lower().rsplit("_", 1)[1] else 2 if self.numbered else 1
        return form, self.file.lower().split("/")[0] not in FOLDERS, self.file.lower()


class Seen(ctypes.Structure):
    """tools/pictures.cpp's Pictured."""
    _fields_ = [("width", ctypes.c_int32), ("height", ctypes.c_int32), ("compared", ctypes.c_int32),
                ("clear", ctypes.c_int32), ("opaque", ctypes.c_int32),
                ("clear_box", ctypes.c_int32 * 4), ("opaque_box", ctypes.c_int32 * 4),
                ("dark_edge", ctypes.c_int32), ("dark_mixed", ctypes.c_int32),
                ("light_edge", ctypes.c_int32), ("light_mixed", ctypes.c_int32)]


class Looked(NamedTuple):
    piece: Piece
    seen: Seen
    means: Sequence[int]                # in the original's size, where it's asked for

    def image(self) -> tuple[int, int]:
        """The size of one image in it."""
        return self.seen.width // self.piece.across, self.seen.height // self.piece.down


Originals = dict[str, tex.Texture]


# --- names -----------------------------------------------------------------------

def read_name(file: str, known: Callable[[str], bool] | None = None) -> Piece | Problem:
    """What the port takes a file for. known: whether the game has a texture of that name."""
    parts = file.lower().split("/")
    at = next((i for i, part in enumerate(parts[:-1]) if part in FOLDERS), None)
    if at is None:
        return Problem(file, "name", "in no directory of the game's textures; expected " + ", ".join(f.capitalize() for f in FOLDERS) + " above it")
    if at > 1:
        return Problem(file, "name", f"too deep for the port; expected {parts[at].capitalize()} in Pictures itself or one directory further down")
    texture = "\\".join(parts[at:]).removesuffix(".png")
    if known(texture) if known else OWN_NUMBER.fullmatch(texture):
        return Piece(file, texture, 0, False)
    if m := re.fullmatch(r"(.+?)_(\d{3})(?:_(\d{1,2})x(\d{1,2}))?", texture):
        across, down = int(m[3] or 1), int(m[4] or 1)
        if across and down:
            return Piece(file, m[1], int(m[2]), True, across, down)
    if m := re.fullmatch(r"(.+)_(\d{3})_[^\\]*", texture):
        return Problem(file, "name", f"what follows the image's number isn't read; expected _{m[2]}.png, or _{m[2]}_32x4.png with 1 to 99 across and down")
    if m := re.fullmatch(r"(.+)_(\d+)(_\d+x\d+)?", texture):
        return Problem(file, "name", f"the image's number is read with three digits only; expected _{int(m[2]):03d}{m[3] or ''}.png")
    return Piece(file, texture, 0, False)


def find(directory: Path) -> tuple[list[str], list[Problem]]:
    """The PNG files under a directory, and other pictures, which the port doesn't read."""
    files, wrong = [], []
    for at, _, names in os.walk(directory):
        for name in names:
            file = (Path(at) / name).relative_to(directory).as_posix()
            ending = Path(name).suffix.lower()
            if ending == ".png":
                files.append(file)
            elif ending in OTHER_PICTURES:
                wrong.append(Problem(file, "name", f"a {ending} file, which isn't read; expected .png"))
    return sorted(files), wrong


def named(files: Iterable[str], originals: Originals | None, ours: bool) -> tuple[list[Piece], list[Problem]]:
    """What each is for; those that the port wouldn't take aren't among them."""
    pieces: dict[tuple[str, int], list[Piece]] = defaultdict(list)
    wrong = []
    for file in files:
        if file.lower() == OURS_ALONE:
            if not ours:
                wrong.append(Problem(file, "name", "the port takes this one only from the pictures that come with it; expected none in a pack"))
            continue
        piece = read_name(file, originals.__contains__ if originals is not None else None)
        if isinstance(piece, Piece) and originals is not None:
            count = len(originals[piece.texture].images) if piece.texture in originals else 0
            if not count:
                piece = Problem(file, "name", f"the game has no texture {piece.texture}.tex; expected the name of one of its own")
            elif piece.index >= count:
                piece = Problem(file, "name", f"{piece.texture}.tex has no image {piece.index}; expected 000 to {count - 1:03d}")
            elif not piece.numbered and count > 1:
                piece = Problem(file, "name", f"{piece.texture}.tex has {count} images; expected the number of one, 000 to {count - 1:03d}")
        if isinstance(piece, Problem):
            wrong.append(piece)
        else:
            pieces[piece.texture, piece.index].append(piece)
    taken = []
    for same in pieces.values():
        first, *others = sorted(same, key=Piece.rank)
        taken.append(first)
        wrong += [Problem(p.file, "unused", f"never shown, as {first.file} is taken for the same image; expected one of the two") for p in others]
    return taken, wrong


# --- one picture -----------------------------------------------------------------

def compiled(sources: Sequence[Path], kind: Sequence[str]) -> Path:
    """A tool's C++, the first of these, with what it takes of the port, compiled if it isn't yet."""
    cxx = os.environ.get("CXX") or next((c for c in ("g++", "clang++", "c++") if shutil.which(c)), None)
    if not cxx:
        raise Failed("no C++ compiler here ($CXX, g++ or clang++)")
    words = [*cxx.split(), "-std=gnu++17", "-O2", "-Wall", "-Wextra", *kind, *(str(f) for f in sources if f.suffix == ".cpp"), "-lz"]
    made_of = hashlib.sha256(" ".join(words).encode() + b"".join(f.read_bytes() for f in sources)).hexdigest()[:16]
    out = game.ROOT / "build" / "pictures" / made_of
    if not out.exists():
        out.parent.mkdir(parents=True, exist_ok=True)
        part = out.with_name(f"{made_of}.{os.getpid()}")
        done = subprocess.run([*words, "-o", str(part)], capture_output=True, text=True, check=False)
        if done.returncode:
            raise Failed(f"tools/{sources[0].name} doesn't compile here (it takes zlib's headers):\n{done.stderr[-2000:]}")
        part.replace(out)
    return out


@functools.cache
def library() -> ctypes.CDLL:
    """tools/pictures.cpp."""
    made = ctypes.CDLL(str(compiled(SOURCES, ("-shared", "-fPIC"))))
    made.look_at_picture.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_char_p, *[ctypes.c_int] * 4,
                                     ctypes.c_void_p, ctypes.POINTER(Seen), ctypes.c_char_p, ctypes.c_size_t]
    return made


def plain(image: tex.Image) -> bytes:
    """An image's pixels as they're shown: opaque where its flags say nothing of alpha."""
    pixels = bytearray(image.data[:4 * image.width * image.height])
    if not image.flags & HAS_ALPHA:
        pixels[3::4] = b"\xff" * (len(pixels) // 4)
    return bytes(pixels)


def look(directory: Path, piece: Piece, texture: tex.Texture | None) -> Looked | Problem:
    path = directory / piece.file
    if path.stat().st_size > LARGEST_FILE:
        return Problem(piece.file, "read", f"{path.stat().st_size >> 20} MB large; expected {LARGEST_FILE >> 20} at most")
    data = path.read_bytes()
    seen, why = Seen(), ctypes.create_string_buffer(200)
    image = texture.images[piece.index] if texture else None
    means = None
    if texture and image and texture.counts[2] > 1:
        means = (ctypes.c_uint32 * (image.width * piece.across * image.height * piece.down))()
    size = (image.width, image.height) if image else (0, 0)
    if not library().look_at_picture(data, len(data), plain(image) if image else None, *size, piece.across, piece.down,
                                     means, ctypes.byref(seen), why, len(why)):
        return Problem(piece.file, "read", f"the port can't use it: {why.value.decode()}; expected a whole PNG file, not interlaced, 8192 pixels a side at most")
    return Looked(piece, seen, tuple(means) if means is not None and seen.compared else ())


def times(count: int, what: str) -> str:
    return f"{count} {what}" + ("" if count == 1 else "s")


def wrong_size(it: Looked, image: tex.Image | None) -> str | None:
    piece, (width, height) = it.piece, (it.seen.width, it.seen.height)
    if image is None:
        if width % piece.across or height % piece.down:
            return f"{width} by {height} can't be {piece.across} images across and {piece.down} down; expected a multiple of that"
        sides = it.image()
        if max(sides) > LARGEST_IMAGE:
            return f"{sides[0]} by {sides[1]} an image; expected {LARGEST_IMAGE} at most, {SCALES[-1]} times the game's largest"
        if piece.texture not in ODD_SIZES and any(side & side - 1 for side in sides):
            return f"{sides[0]} by {sides[1]} an image; expected powers of two, as the game's own are, 1, 2, 4 or 8 times as large"
        return None
    wide, high = image.width * piece.across, image.height * piece.down
    of = f"{wide} by {high}" + (f" ({piece.across} by {piece.down} of {image.width} by {image.height})" if piece.across * piece.down > 1 else "")
    if width * high != height * wide:
        return f"{width} by {height}, another shape than the original's; expected {of}, or 2, 4 or 8 times that"
    if width not in [wide * scale for scale in SCALES]:
        return f"{width} by {height} is {width / wide:.4g} times the original's size; expected {of}, or 2, 4 or 8 times that"
    return None


def one(it: Looked, image: tex.Image | None) -> list[Problem]:
    """What's wrong with a picture by itself."""
    file, seen, out = it.piece.file, it.seen, []
    if why := wrong_size(it, image):
        out.append(Problem(file, "size", why))
    if image and seen.compared:
        count = image.width * image.height * it.piece.across * it.piece.down
        for kind, number, box, more, was in (("clear", seen.clear, seen.clear_box, "clearer", "opaque"),
                                             ("opaque", seen.opaque, seen.opaque_box, "more opaque", "clear")):
            if number > MOST_OFF * count:
                out.append(Problem(file, kind, f"{more} than the original by half or more in {100 * number / count:.1f}% of it, within {box[0]},{box[1]} to "
                                               f"{box[2]},{box[3]} of the original's image; expected as {was} as that ({100 * MOST_OFF:g}% at most)"))
    for shade, other, mixed, edge in (("dark", "black", seen.dark_mixed, seen.dark_edge), ("light", "white", seen.light_mixed, seen.light_edge)):
        if edge >= LEAST_EDGE and mixed > MOST_MIXED * edge:
            out.append(Problem(file, "fringe", f"a {shade} fringe: {other} is mixed into {100 * mixed / edge:.0f}% of its edges' pixels; "
                                               "expected the picture's own colour up to the edge, only less opaque"))
    return out


# --- several together --------------------------------------------------------------

def beside(texture: str, index: int) -> tuple[int, ...] | None:
    """The images that make one picture with this one; () for all of the texture, None for none."""
    if m := re.fullmatch(r"interface\\dial32(\w*)", texture):
        return next((group for group in (LOOK if m[1] else SHARED_LOOK) if index in group), None)
    return None if LOOSE.match(texture) else ()


def by(size: tuple[int, int]) -> str:
    return f"{size[0]} by {size[1]}"


def pieces_together(looked: Iterable[Looked], originals: Originals | None) -> list[Problem]:
    """Pieces of one picture (tiles, an animation's images, a control's states) in more than one size,
    or some of them left to the game's own."""
    groups: dict[tuple[str, tuple[int, ...]], list[Looked]] = defaultdict(list)
    for it in looked:
        if (group := beside(it.piece.texture, it.piece.index)) is not None:
            groups[it.piece.texture, group].append(it)
    out = []
    for (texture, group), its in groups.items():
        its.sort(key=lambda it: it.piece.index)
        usual, count = Counter(it.image() for it in its).most_common(1)[0]
        out += [Problem(it.piece.file, "pieces", f"{by(it.image())} an image, but {times(count, 'piece')} of the same picture {'is' if count == 1 else 'are'} {by(usual)}; "
                                                 "expected one size for all") for it in its if it.image() != usual]
        if originals is None:
            continue
        images = originals[texture].images
        there = {it.piece.index for it in its}
        missing = [i for i in group or range(len(images)) if i < len(images) and i not in there]
        if missing and usual != (images[0].width, images[0].height):
            some = ", ".join(f"{i:03d}" for i in missing[:6]) + (", ..." if len(missing) > 6 else "")
            out.append(Problem(its[0].piece.file, "pieces", f"of the same picture {some} aren't there, and the game's own are shown beside it; "
                                                            f"expected all {len(group or images)}"))
    return out


Colour = tuple[int, int, int]


def colour(pixel: int) -> Colour:
    return pixel & 0xff, pixel >> 8 & 0xff, pixel >> 16 & 0xff


def apart(one_: Colour, other: Colour) -> int:
    return max(abs(a - b) for a, b in zip(one_, other))


def changing(images: Sequence[Sequence[Colour]]) -> set[int]:
    """The places that aren't the same in all of them."""
    return {i for i, first in enumerate(images[0]) if any(apart(first, image[i]) > TOLD_APART for image in images[1:])}


def average(image: Sequence[Colour], places: Iterable[int]) -> Colour:
    of = [image[i] for i in places]
    return (sum(c[0] for c in of) // len(of), sum(c[1] for c in of) // len(of), sum(c[2] for c in of) // len(of))


def players_colours(looked: Iterable[Looked], originals: Originals) -> list[Problem]:
    """A texture's third count is the players' colours: so many images one after the other are the same but for
    those (Texture::image, src/mesh.h). The places that differ from colour to colour have to be the original's."""
    sets: dict[tuple[str, int], dict[int, Looked]] = defaultdict(dict)
    for it in looked:
        if it.means:
            count = originals[it.piece.texture].counts[2]
            sets[it.piece.texture, it.piece.index // count * count][it.piece.index % count] = it
    out = []
    for (texture, first), its in sets.items():
        images = originals[texture].images
        width, height = images[first].width, images[first].height
        own = {n: [colour(p) for (p,) in struct.iter_unpack("<I", plain(images[first + n]))] for n in range(originals[texture].counts[2])}
        new = {n: [colour(it.means[y * width * it.piece.across + x]) for y in range(height) for x in range(width)] for n, it in its.items()}
        if len(its) < 2:
            continue                    # (the others are the game's own: pieces_together tells of them)
        file = its[min(its)].piece.file
        was, now = changing([own[n] for n in new]), changing(list(new.values()))

        def near(place: int, wide: int = width, high: int = height) -> list[int]:
            x, y = place % wide, place // wide
            return [b * wide + a for b in range(max(y - NEAR, 0), min(y + NEAR, high - 1) + 1) for a in range(max(x - NEAR, 0), min(x + NEAR, wide - 1) + 1)]

        lost = sum(1 for p in was - now if all(q in was for q in near(p)))
        more = sum(1 for p in now - was if not any(q in was for q in near(p)))
        for number, text in ((lost, "the same for all players in {} of it, where the original has their colours; expected those there"),
                             (more, "takes the players' colours in {} of it, where the original doesn't; expected the same for all there")):
            if number > MOST_OFF * width * height:
                out.append(Problem(file, "colours", text.format(f"{100 * number / (width * height):.1f}%")))
        both = was & now
        meant = {n: average(image, both) for n, image in own.items()} if both else {}
        for n, image in new.items() if both else ():
            has = average(image, both)
            closest = min(meant, key=lambda k: apart(has, meant[k]))
            if apart(has, meant[n]) - apart(has, meant[closest]) > TOLD_APART:
                out.append(Problem(its[n].piece.file, "colours", f"in the colour of image {first + closest:03d}; expected that of the original's {first + n:03d}"))
    return out


# --- a pack --------------------------------------------------------------------------

def textures(files: Iterable[str]) -> Originals:
    """The game's textures that these could be for."""
    names = {re.sub(r"_\d+(_\d+x\d+)?$", "", Path(f).stem.lower()) for f in files} | {Path(f).stem.lower() for f in files}
    out = {}
    for where, entry, data in wd.loaded(lambda p: p.lower().endswith(b".tex") and p.lower().rsplit(b"\\", 1)[-1][:-4].decode("latin-1") in names):
        name = entry.path.decode("latin-1").lower().removesuffix(".tex")
        out[name] = tex.parse(data, f"{where}:{name}")
    return out


def read_intended(path: Path) -> dict[tuple[str, str], str]:
    out = {}
    for number, line in enumerate(path.read_text().splitlines(), 1):
        if line and not line.startswith("#"):
            fields = line.split("\t")
            if len(fields) != 3 or not all(f.strip() for f in fields):
                raise Failed(f"{path}:{number}: expected the picture, the kind of fault and the reason, with tabs between")
            out[fields[0], fields[1]] = fields[2]
    return out


def check(directory: Path, originals: Originals | None, ours: bool = False) -> tuple[int, list[Problem]]:
    """How many pictures there are, and all that's wrong with them."""
    files, wrong = find(directory)
    pieces, more = named(files, originals, ours)
    wrong += more
    library()
    with ThreadPoolExecutor(max(1, min(THREADS, game.JOBS))) as pool:
        found = list(pool.map(lambda p: look(directory, p, originals[p.texture] if originals is not None else None), pieces))
    looked = [it for it in found if isinstance(it, Looked)]
    wrong += [it for it in found if isinstance(it, Problem)]
    for it in looked:
        wrong += one(it, originals[it.piece.texture].images[it.piece.index] if originals is not None else None)
    wrong += pieces_together(looked, originals)
    if originals is not None:
        wrong += players_colours(looked, originals)
    return len(files), sorted(wrong)


NEEDS_GAME = ("clear", "opaque", "colours")


def but_intended(wrong: Iterable[Problem], intended: dict[tuple[str, str], str], with_game: bool) -> list[Problem]:
    """Without what's meant to be so; and with what's said to be, but isn't."""
    wrong = list(wrong)
    there = {(p.file, p.kind) for p in wrong}
    return [p for p in wrong if (p.file, p.kind) not in intended] + [
        Problem(file, kind, "isn't so any more; expected no line for it among what's intended")
        for file, kind in intended if (file, kind) not in there and (with_game or kind not in NEEDS_GAME)]


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("check")
    s.add_argument("directory", nargs="?", type=Path, default=PICTURES)
    s.add_argument("--intended", type=Path, help="what's meant to be otherwise")
    s.add_argument("--without-game", action="store_true", help="don't compare with the originals, though they're here")
    args = ap.parse_args()
    directory = args.directory.resolve()
    if not directory.is_dir():
        raise SystemExit(f"pictures: no directory {args.directory}")
    ours = directory == PICTURES
    try:
        intended = read_intended(args.intended or INTENDED) if args.intended or ours else {}
        with heavy.turn("pictures", THREADS):
            originals = textures(find(directory)[0]) if game.EXE.exists() and not args.without_game else None
            count, wrong = check(directory, originals, ours)
    except (Failed, OSError, tex.FormatError, wd.FormatError) as e:
        raise SystemExit(f"pictures: {e}") from e
    left = but_intended(wrong, intended, originals is not None)
    for problem in left:
        print(problem)
    how = "compared with the game's" if originals is not None else "not compared with the game's, which " + ("wasn't asked for" if args.without_game else "aren't here (make import)")
    print(f"pictures: {times(count, 'picture')}, {how}: {times(len(left), 'fault') if left else 'nothing wrong'}"
          + (f", {len(intended)} intended" if intended and originals is not None else ""))
    if not count:
        raise SystemExit(f"pictures: no PNG files in {args.directory}")
    return bool(left)


if __name__ == "__main__":
    sys.exit(main())
