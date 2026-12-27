#!/usr/bin/env python3
"""tools/pictures.py with packs of tiny pictures made here, good ones and one for each thing that
can be wrong, against textures that are made up too. Needs nothing of the game's, but a C++
compiler and zlib's headers; where those aren't, it says so, and fails only in CI."""
from __future__ import annotations

import os
import struct
import subprocess
import sys
import tempfile
from collections.abc import Callable
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pictures  # noqa: E402
import tex  # noqa: E402

Pixel = tuple[int, int, int, int]
Paint = Callable[[float, float], Pixel]         # by the place in the original's image, in its pixels
Pack = dict[str, bytes]
SIDE = 32
CLEAR, GOLD, BLUE = (0, 0, 0, 0), (220, 170, 60, 255), (30, 60, 200, 255)


def disc(radius: float, colour: Pixel = GOLD, behind: float | None = None) -> Paint:
    """A disc in the middle, its edge a pixel of a picture 4 times as large wide; behind: the shade that's mixed into the edge."""
    def paint(x: float, y: float) -> Pixel:
        share = min(max((radius - ((x - SIDE / 2) ** 2 + (y - SIDE / 2) ** 2) ** 0.5) * 4 + 0.5, 0), 1)
        red, green, blue = (int(c if behind is None else c * share + behind * (1 - share)) for c in colour[:3])
        return red, green, blue, round(255 * share)
    return paint


def flat(colour: Pixel, other: Pixel | None = None, until: float = 0) -> Paint:
    """One colour, or another in the columns up to `until`."""
    return lambda x, y: other if other and x < until else colour


def pixels(paint: Paint, scale: float, across: int = 1, down: int = 1, high: int = SIDE) -> tuple[int, int, bytes]:
    width, height = int(SIDE * scale * across), int(high * scale * down)
    return width, height, b"".join(struct.pack("4B", *paint((x + 0.5) / scale % SIDE, (y + 0.5) / scale % SIDE)) for y in range(height) for x in range(width))


def png(paint: Paint, scale: float = 4, across: int = 1, down: int = 1, high: int = SIDE) -> bytes:
    return tex.png(*pixels(paint, scale, across, down, high))


def texture(*paints: Paint, alpha: bool = True, colours: int = 1) -> tex.Texture:
    flags = tex.IMAGE | tex.WIDTH | tex.HEIGHT | (0x20 if alpha else 0)
    return tex.Texture(flags, (len(paints) // colours, 1, colours), [tex.Image(flags, tex.RGBA8888, SIDE, SIDE, data=pixels(p, 1)[2]) for p in paints])


PLAYERS = ((200, 30, 30, 255), (30, 200, 30, 255), (30, 30, 200, 255), (200, 200, 30, 255))
STRIPED = [flat(BLUE, colour, 12) for colour in PLAYERS]         # the left has the player's colour
ORIGINALS = {
    "interface\\logo": texture(disc(12)),
    "interface\\tiles": texture(flat(GOLD), flat(BLUE), alpha=False),
    "interface\\cursorsx": texture(disc(12), disc(8)),
    "textures\\side": texture(*STRIPED, alpha=False, colours=4),
}
GOOD: Pack = {
    "Interface/Logo.png": png(disc(12)),
    "One/Interface/tiles_000.png": png(flat(GOLD), 2),
    "One/Interface/tiles_001_4x2.png": png(flat(BLUE), 2, 4, 2),
    "One/Interface/cursorsx_001.png": png(disc(8), 8),           # (the other pointer can stay the game's)
    **{f"Textures/side_{i:03d}.png": png(p, 2) for i, p in enumerate(STRIPED)},
}


def look(pack: Pack, with_game: bool) -> list[pictures.Problem]:
    with tempfile.TemporaryDirectory() as d:
        for name, data in pack.items():
            (Path(d) / name).parent.mkdir(parents=True, exist_ok=True)
            (Path(d) / name).write_bytes(data)
        count, wrong = pictures.check(Path(d), ORIGINALS if with_game else None)
        assert count == sum(name.lower().endswith(".png") for name in pack)
        return wrong


def finds(kind: str, file: str, says: str, pack: Pack, without: Pack | None = None, by_itself: bool | str = False) -> None:
    """That one fault and no other, in a good pack with these put in; by_itself: without the game too, or what's said then."""
    whole = {name: data for name, data in GOOD.items() if name not in (without or {})} | pack
    for with_game in (True, False):
        wrong = look(whole, with_game)
        if with_game or by_itself:
            words = by_itself if isinstance(by_itself, str) and not with_game else says
            assert [(p.kind, p.file) for p in wrong] == [(kind, file)] and words in wrong[0].text, (with_game, kind, wrong)
            assert "\n" not in str(wrong[0]) and "expected" in wrong[0].text
        else:
            assert not wrong, wrong


def names() -> None:
    logo, tile = GOOD["Interface/Logo.png"], png(flat(GOLD), 2)
    finds("name", "logo.png", "no directory", {"logo.png": logo}, by_itself=True)
    finds("name", "a/b/Interface/logo.png", "too deep", {"a/b/Interface/logo.png": logo}, by_itself=True)
    finds("name", "Interface/tiles_1.png", "_001.png", {"Interface/tiles_1.png": tile}, by_itself=True)
    finds("name", "Interface/tiles_001_big.png", "isn't read", {"Interface/tiles_001_big.png": tile}, by_itself=True)
    finds("name", "Interface/tiles_001_0x4.png", "isn't read", {"Interface/tiles_001_0x4.png": tile}, by_itself=True)
    finds("name", "Interface/tiles_001.jpg", "isn't read", {"Interface/tiles_001.jpg": tile}, by_itself=True)
    finds("name", "Menu/GameTitle.png", "come with it", {"Menu/GameTitle.png": tile}, by_itself=True)
    finds("name", "Interface/tile_000.png", "no texture", {"Interface/tile_000.png": tile})
    finds("name", "Interface/tiles_002.png", "no image 2", {"Interface/tiles_002.png": tile})
    finds("name", "Interface/cursorsx.png", "has 2 images", {"Interface/cursorsx.png": png(disc(12))})
    # The number before none, a picture for one image before one for many, what's in no pack before a pack's
    finds("unused", "Interface/Logo.png", "Interface/logo_000.png is taken", {"Interface/logo_000.png": logo}, by_itself=True)
    finds("unused", "One/Interface/tiles_001_4x2.png", "Two/Interface/tiles_001.png is taken", {"Two/Interface/tiles_001.png": png(flat(BLUE), 2)}, by_itself=True)
    finds("unused", "One/Interface/logo.png", "Interface/Logo.png is taken", {"One/Interface/logo.png": logo}, by_itself=True)


def files_and_sizes() -> None:
    logo = GOOD["Interface/Logo.png"]
    finds("read", "Interface/Logo.png", "cut off", {"Interface/Logo.png": logo[:-20]}, by_itself=True)
    finds("read", "Interface/Logo.png", "isn't a PNG", {"Interface/Logo.png": b"BM" + logo}, by_itself=True)
    finds("read", "Interface/Logo.png", "interlaced", {"Interface/Logo.png": interlaced(logo)}, by_itself=True)
    finds("size", "Interface/Logo.png", "3 times", {"Interface/Logo.png": png(disc(12), 3)}, by_itself="powers of two")
    finds("size", "Interface/Logo.png", "0.5 times", {"Interface/Logo.png": png(disc(12), 0.5)})
    finds("size", "Interface/Logo.png", "another shape", {"Interface/Logo.png": png(disc(12), 4, high=SIDE * 2)})
    assert [p.kind for p in look({"Interface/Logo.png": png(flat(BLUE), 1, 65)}, False)] == ["size"]
    assert [p.kind for p in look({"Interface/tiles_001_3x2.png": png(flat(BLUE), 2, 4, 2)}, False)] == ["size"]
    finds("pieces", "One/Interface/tiles_001.png", "expected one size", {"One/Interface/tiles_001.png": png(flat(BLUE), 4)},
          {"One/Interface/tiles_001_4x2.png": b""}, by_itself=True)
    finds("pieces", "One/Interface/tiles_000.png", "001 aren't there", {}, {"One/Interface/tiles_001_4x2.png": b""})


def interlaced(data: bytes) -> bytes:
    import zlib
    header = data[12:28] + b"\1"
    return data[:12] + header + struct.pack(">I", zlib.crc32(header)) + data[33:]


def edges() -> None:
    def put(paint: Paint) -> Pack:
        return {"Interface/Logo.png": png(paint)}
    assert not look(GOOD | put(disc(13.5)), True)               # an outline that's a little off
    finds("opaque", "Interface/Logo.png", "more opaque than", put(disc(15.5)))
    finds("clear", "Interface/Logo.png", "clearer than", put(disc(8)))
    finds("clear", "One/Interface/tiles_001_4x2.png", "within 0,0 to 7,31", {"One/Interface/tiles_001_4x2.png": png(flat(BLUE, CLEAR, 8), 2, 4, 2)})
    finds("fringe", "Interface/Logo.png", "dark fringe", put(disc(12, behind=0)), by_itself=True)
    finds("fringe", "Interface/Logo.png", "light fringe", put(disc(12, BLUE, behind=255)), by_itself=True)
    # The colour of what's quite clear doesn't matter: the port puts the neighbours' there
    white = disc(12)
    assert not look(GOOD | put(lambda x, y: white(x, y) if white(x, y)[3] else (255, 255, 255, 0)), True)


def colours() -> None:
    def put(*paints: Paint) -> Pack:
        return {f"Textures/side_{i:03d}.png": png(p, 2) for i, p in enumerate(paints)}
    first = "Textures/side_000.png"
    finds("colours", first, "the same for all players", put(*(flat(BLUE, colour, 4) for colour in PLAYERS)))
    finds("colours", first, "where the original doesn't", put(*(flat(BLUE, colour, 20) for colour in PLAYERS)))
    swapped = look(GOOD | put(STRIPED[1], STRIPED[0], *STRIPED[2:]), True)
    assert [(p.kind, p.file) for p in swapped] == [("colours", first), ("colours", "Textures/side_001.png")] and "image 001" in swapped[0].text, swapped
    finds("pieces", first, "003 aren't there", {}, {"Textures/side_003.png": b""})


def intended() -> None:
    fault = pictures.Problem("a.png", "clear", "")
    meant = {("a.png", "clear"): "why"}
    assert pictures.but_intended([fault], meant, True) == [] and pictures.but_intended([], meant, False) == []
    assert [p.file for p in pictures.but_intended([], meant, True)] == ["a.png"]
    assert pictures.but_intended([fault], {}, True) == [fault]


def program() -> None:
    """Its lines and its exit code."""
    with tempfile.TemporaryDirectory() as d:
        file = Path(d) / "Interface" / "x_000.png"
        file.parent.mkdir()
        for scale, code in ((2, 0), (3, 1)):
            file.write_bytes(png(flat(GOLD), scale))
            done = subprocess.run([sys.executable, "-I", pictures.__file__, "check", d, "--without-game"], capture_output=True, text=True,
                                  check=False, env=os.environ | {"MOON_QUEUE": "off"})
            assert done.returncode == code and done.stdout.count("\n") == 1 + code, done
            assert not code or done.stdout.startswith("Interface/x_000.png: 96 by 96 "), done


def main() -> int:
    try:
        pictures.library()
    except pictures.Failed as e:
        print(f"pictures-test: not run: {e}")
        return int("CI" in os.environ)
    for with_game in (True, False):
        assert not (wrong := look(GOOD, with_game)), wrong
    for test in (names, files_and_sizes, edges, colours, intended, program):
        test()
    print("pictures-test: good packs pass, and each fault is found")
    return 0


if __name__ == "__main__":
    sys.exit(main())
