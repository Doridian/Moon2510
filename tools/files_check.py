#!/usr/bin/env python3
"""The readers of the game's files, of mods' and of the player's own, given good files and
changed ones (port/tests/files/), with the address and undefined-behaviour sanitizers.

  files_check.py [--runs N] [--first N] [KIND...]
        N changed files of each kind (or of these: wd, wd-packed, msh, tree, tex,
        par, lan, wpk, wav, dat, lnd, mis, png, own-wav), made from small ones that this
        tool writes. None may end the program. The same number gives the same files
  files_check.py --seconds S -j N [--game] ...
        for so long each, N at once, with other files each time (--first)
  files_check.py --game ...
        the game's own files as a beginning too, and its program's data, from
        orig-lostsouls/ (or --install DIR). They're only ever put into build/files/, which git ignores
  files_check.py --game --every --runs 0
        each of the game's files once, unchanged: all have to be taken
  files_check.py --one FILE KIND
        one file, and what's said of it

The program is tools/port.py link --readers, built here first (--built: it's there).
What ends it early is left in build/files/<kind>/faults/, with what the sanitizer says.
"""
from __future__ import annotations

import argparse
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib
from collections.abc import Callable, Iterable, Iterator
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import game  # noqa: E402
import heavy  # noqa: E402
import lan  # noqa: E402
import lnd  # noqa: E402
import mis  # noqa: E402
import msh  # noqa: E402
import par  # noqa: E402
import port  # noqa: E402
import tex  # noqa: E402
import wd  # noqa: E402
import wpk  # noqa: E402

OUT = port.ROOT / "build" / "files"
# The game reads numbers wherever they are in a file, as the original does. Which code a file
# has led to is counted by calls that gcc puts into every block
FLAGS = "-fno-sanitize=alignment,nonnull-attribute,null -fsanitize-coverage=trace-pc"
BUILD = "-files"
LARGEST = 1 << 18               # of the game's files that are taken: smaller ones are read more often
MOST = 60                       # and how many of a kind

# port/tests/files/kinds.cpp has these ids and names
TRIED = struct.pack("<IHH", 0x2510, 1, 2) + bytes(range(3, 11))
TRIED_LAND = struct.pack("<IHH", 0x2510, 2, 2) + bytes(range(3, 11))
TRIED_TILES = struct.pack("<IHH", 0x2510, 3, 2) + bytes(range(3, 11))


def header(value: int, id_: bytes) -> bytes:
    return wd.TAG + bytes([wd.VALUE | wd.ID]) + struct.pack("<I", value) + id_


# --- small files, all ours ----------------------------------------------------------

def made_textures() -> Iterator[bytes]:
    def image(width: int, height: int, mips: int, flags: int, form: int = 0x8888) -> tex.Image:
        im = tex.Image(flags | tex.WIDTH | tex.HEIGHT | tex.MIPS | 2, form, width, height, mips)
        im.data = bytes(i * 7 & 0xff for i in range(im.pixels() * (4 if form == 0x8888 else 1)))
        return im

    yield tex.Texture(im.flags, images=[im]).pack() if (im := image(4, 4, 3, 0x10)) else b""
    yield tex.Texture(im.flags, images=[im]).pack() if (im := image(64, 32, 6, 0)) else b""
    several = [image(2, 2, 1, 0x40) for _ in range(6)]
    flags = several[0].flags
    for bit in tex.COUNTS:
        flags |= bit
    yield tex.Texture(flags, (2, 1, 3), several).pack()
    yield tex.Texture(flags, (3, 2, 1), several).pack()


def made_node(vertices: int, faces: list[tuple[int, int, int]], flags: int, more: int, frames: int, animation: int = 0) -> msh.Node:
    blocks = bytearray()
    for block in range((vertices + 3) // 4):
        lanes = [(block * 4 + lane) for lane in range(4)]
        for field in range(10):
            if field < 8:
                blocks += struct.pack("<4f", *((v * (field + 3) % 5 - 2) / 2.0 for v in lanes))
            elif field == 8:
                blocks += bytes(16)
            else:
                blocks += struct.pack("<8H", *[0xffff] * 8)
    triangles = b"".join(struct.pack("<4H", *f, 1 | (i & 1) << 1) for i, f in enumerate(faces))
    vectors = b"".join(struct.pack("<3f", 1 + i / 4, 1, 1) for i in range(frames))
    turned = b"".join(struct.pack("<16f", *(float(i % 5 == 0) for i in range(16))) for _ in range(frames))
    return msh.Node(vertices, bytes(blocks), flags, b"Textures\\tried.tex", [triangles, vectors, vectors, turned],
                    animation, struct.pack("<3f", 0.5, 0, 0.25), 0, more)


def mesh_header(kind: int, frames: int) -> bytes:
    out = bytearray(msh.HEADER - 8)
    struct.pack_into("<III", out, 0, kind, 0x8000, frames)
    for field, off, form in msh.HEADER_FIELDS:
        if field == "slots":
            struct.pack_into(form, out, msh.header_at(off), *([64, -32, 100, 0x40, 0] * 49))
        elif field in ("points", "spots", "omnis"):
            size = struct.calcsize(form) // 4
            struct.pack_into(f"<{size}f", out, msh.header_at(off), *(0.5 for _ in range(size)))
    return bytes(out)


def made_geometries() -> Iterator[bytes]:
    # (the last number is the levels that are closed at its end: those still open, and the first)
    square = [(0, 1, 2), (2, 1, 3)]
    yield msh.pack(msh.Mesh(mesh_header(0, 0x01010101), 2, [made_node(4, square, msh.NODE_CHILD, 0, 0)]))
    yield msh.pack(msh.Mesh(mesh_header(0, 0x03010102), 3, [
        made_node(4, square, msh.NODE_CHILD, 1, 3), made_node(7, [*square, (4, 5, 6)], msh.NODE_CHILD | msh.NODE_ROTOR, 1, 3),
        made_node(5, [(4, 0, 1)], 1 | msh.NODE_CHILD | msh.NODE_BARREL, 0, 2, 3)]))


def made_trees() -> Iterator[bytes]:
    def tree(effect: int, children: list[msh.Mesh], name: bytes = b"") -> msh.Mesh:
        fixed = bytearray(msh.TREE_FIXED)
        struct.pack_into("<II5i2f", fixed, 0, effect, 1, 0, 4, 2, 2, 3, 0.5, 0.5)
        for at in range(0x24, msh.TREE_FIXED - 3, 4):
            struct.pack_into("<f", fixed, at, 0.75)
        return msh.Mesh(mesh_header(1, 0x04000000), fixed=bytes(fixed), name=name, resource=b"Textures\\tried.tex", children=children)

    yield msh.pack(tree(1, []))
    yield msh.pack(tree(0, [tree(2, []), tree(5, [tree(13, [])])]))
    yield msh.pack(tree(3, [], b"tried"))


def made_parameters() -> Iterator[bytes]:
    def entry(name: bytes, *values: int | bytes) -> par.Entry:
        return par.Entry(name, [0, 1], [int(isinstance(v, bytes)) for v in values], list(values))

    special = par.Group(0, 9, [entry(b"__SPECIAL_UPDATES_FIRST__" if i == 0 else b"SPECIAL%d" % i, b"ONE" if i else b"", 0) for i in range(19)])
    # (kind 1 with the 27 values that the check asks for, and a name of another among them)
    things = par.Group(1, 1, [entry(b"ONE", 1, b"tried", *([0] * 25)), entry(b"TWO", 0x101, b"tried", *([3] * 20), b"ONE", 0, 7)])
    item = par.Item([0, 1, 100, 200, 3, 4], b"RES_ONE", b"text", 2, b"tried", 1, [0])
    yield par.Params(1, par.NO_INDEX, [special, things], par.NO_INDEX, [item, item]).pack()
    yield par.Params(1, par.NO_INDEX, [things, special], par.NO_INDEX, [item, item]).pack()
    # (a name twice, in other case, before those that have to be found all the same)
    twice = par.Group(1, 1, [entry(name, 1, b"tried", *([0] * 25)) for name in (b"ONE", b"one", b"Last")])
    yield par.Params(1, par.NO_INDEX, [twice, special], par.NO_INDEX, [item, item]).pack()


def made_languages() -> Iterator[bytes]:
    yield lan.Table(lan.WIDE, [(b"key", "text".encode("utf-16-le")), (b"other", b""), (b"translateKey", "long text".encode("utf-16-le"))]).pack()
    yield lan.Table(1, [(b"key", b"text"), (b"other", b"more")]).pack()


def made_packs() -> Iterator[bytes]:
    yield wpk.Pack((1, 1, 1), [(100, b"tried.wav"), (50, b"tried.wav"), (20, b"none.wav")]).pack()
    yield wpk.Pack((2, 0, 0), [(100, b"tried.wav"), (50, b"other.wav")]).pack()


def wave(coding: int, channels: int, rate: int, bits: int, data: bytes, *more: bytes) -> bytes:
    form = struct.pack("<HHIIHH", coding, channels, rate, rate * channels * bits // 8, channels * bits // 8, bits)
    parts = b"fmt " + struct.pack("<I", len(form)) + form
    parts += b"".join(more) + b"data" + struct.pack("<I", len(data)) + data
    return b"RIFF" + struct.pack("<I", len(parts) + 4) + b"WAVE" + parts


def made_sounds() -> Iterator[bytes]:
    samples = bytes(range(256))
    yield wave(1, 1, 22050, 16, samples)
    yield wave(1, 1, 22050, 16, samples[:13], b"LIST" + struct.pack("<I", 4) + b"INFO")


def made_own_sounds() -> Iterator[bytes]:
    samples = bytes(range(256))
    for coding, channels, bits in ((1, 1, 16), (1, 2, 24), (1, 2, 8), (1, 1, 32)):
        yield wave(coding, channels, 48000, bits, samples, b"LIST" + struct.pack("<I", 4) + b"INFO")
    yield wave(3, 2, 48000, 32, struct.pack("<8f", *(i / 8 - 0.5 for i in range(8))))


def made_pictures() -> Iterator[bytes]:
    # (rows that aren't deflated are by the program, after they're changed)
    def piece(kind: bytes, data: bytes) -> bytes:
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    for bits, kind, parts, more in ((8, 6, 4, b""), (8, 2, 3, b""), (16, 0, 2, b""), (8, 4, 2, b""),
                                    (4, 3, 1, piece(b"PLTE", bytes(range(48))) + piece(b"tRNS", bytes(range(16)))), (1, 0, 1, b"")):
        across = (9 * bits * (parts if kind != 0 and kind != 3 else 1) + 7) // 8
        rows = b"".join(bytes([y % 5]) + bytes((x * y) & 0xff for x in range(across)) for y in range(7))
        yield (b"\x89PNG\r\n\x1a\n" + piece(b"IHDR", struct.pack(">IIBBBBB", 9, 7, bits, kind, 0, 0, 0)) + more
               + piece(b"IDAT", zlib.compress(rows) if kind == 6 else rows) + piece(b"IEND", b""))


def made_tile_sets() -> Iterator[bytes]:
    keys = [0, 1, 9, 0x40, 0x48, 0x249, 0x1ff, 0x1000]
    yield header(lnd.TD5, TRIED_TILES) + lnd.TileSet(lnd.TD5, False, b"", 1, keys, b"tried", bytes(range(32))).pack()
    yield header(0, TRIED_TILES) + lnd.TileSet(lnd.TD4, True, b"name", 2, keys, b"tried", bytes(range(32))).pack()


def land(magic: int, side: int) -> bytes:
    n = side * side
    made = lnd.Land(magic, magic == lnd.LND3, side, side, 2, b"name", b"tried", TRIED_TILES,
                    b"".join(struct.pack("<H", 0x400 + i % 7) for i in range(n)), bytes([0x40]) * n,
                    bytes(i % 8 for i in range(n)), bytes(n), 0x400, bytes(2 * n))
    return header(magic if magic != lnd.LND3 else 0, TRIED_LAND) + made.pack()


def made_lands() -> Iterator[bytes]:
    yield land(lnd.LND4, 16)
    yield land(lnd.LND3, 32)


def made_missions() -> Iterator[bytes]:
    slots = [mis.Slot(1 | (i % 3 + 1) << 2, 4 + i, 5) if i < 2 else mis.Slot(0, 0xff, 0xff) for i in range(mis.SLOTS)]
    points = [mis.Point(1, 0x0505), mis.Point(9, 0x1f1f)]
    lines = [b"1, 2, 3, 0, 5, 5, 0, 64, 0, 0, 0, 0, 100 ONE # NULL NULL NULL NULL", b"0, 2, 15, 0, 5, 5, 0, 64, 100 TWO # NULL NULL NULL NULL",
             b"bridge ONE 3, 4, 5, 6, 7"]
    n = 32 * 32
    for magic, flag in ((mis.MIS7, 0), (mis.MIS6, 1)):
        m = mis.Mission(magic, magic == mis.MIS6, b"mission", b"tried", TRIED_LAND, 1, 0, 32, 32, 1, slots, flag,
                        mis.Changes(bytes(2 * n), bytes(n), bytes(n), bytes(n), 0, bytes(2 * n)) if flag else None, points, lines)
        yield header(magic if magic != mis.MIS6 else 0, TRIED) + m.pack()


def archive(packed: bool, elsewhere: bool = False) -> bytes:
    flags = wd.VALUE | wd.ID | (wd.COMPRESSED if packed else 0)
    entries = [wd.Entry(b"Textures\\one.tex", wd.COMPRESSED), wd.Entry(b"Levels\\two.lnd", wd.VALUE | wd.ID | wd.NAME, name=b"title", value=lnd.LND4, id=TRIED),
               wd.Entry(b"three.txt", 0)]
    contents: list[bytes | None] = [b"one" * 200, bytes(300), b"three"]
    if elsewhere:                       # (where its place is that of its file among those the index knows: src/index.cpp)
        entries.insert(1, wd.Entry(b"four.txt", wd.ARCHIVE, archive=b"other.wd"))
        contents.insert(1, None)
    return wd.build(wd.Header(flags, None, wd.MAGIC, TRIED_LAND), 1 << 56, entries, contents, zlib.compress)


def in_parts(data: bytes) -> bytes:
    """An archive as port/tests/files/kinds.cpp puts it together (read_packed_archive)."""
    head = zlib.decompressobj()
    plain = head.decompress(data)
    start = len(data) - len(head.unused_data)
    back = struct.unpack("<I", data[-4:])[0]
    directory = zlib.decompress(data[-back:-4])
    return struct.pack("<HH", len(plain), len(directory)) + plain + directory + data[start:-back]


def made_archives() -> Iterator[bytes]:
    yield archive(False)
    yield archive(True)
    yield archive(True, True)


def made_packed_archives() -> Iterator[bytes]:
    yield in_parts(archive(True))
    yield in_parts(archive(True, True))


MADE: dict[str, Callable[[], Iterator[bytes]]] = {
    "wd": made_archives, "wd-packed": made_packed_archives, "msh": made_geometries, "tree": made_trees, "tex": made_textures, "par": made_parameters,
    "lan": made_languages, "wpk": made_packs, "wav": made_sounds, "dat": made_tile_sets, "lnd": made_lands, "mis": made_missions,
    "png": made_pictures, "own-wav": made_own_sounds}


# --- the game's -----------------------------------------------------------------------

def kind_of(entry: wd.Entry, data: bytes) -> tuple[str, bytes] | None:
    """Which reader a file of the game's is for, and what it gets."""
    path = entry.path.lower()
    head = header(entry.value or 0, entry.id or bytes(16))
    if path.endswith(b".msh"):
        return ("tree" if entry.value else "msh"), data
    for ending, kind in ((b".tex", "tex"), (b".par", "par"), (b".lan", "lan"), (b".wpk", "wpk")):
        if path.endswith(ending):
            return kind, data
    if path.endswith(b".wav") and path.startswith(b"wave22"):
        return "wav", data
    if lnd.is_tile_set(entry.path):
        return "dat", head + data
    for ending in (b".lnd", b".mis"):
        if path.endswith(ending):
            return ending[1:].decode(), head + data
    return None


def seeds(kind: str, where: Path) -> None:
    for before in [where, *(OUT / kind).glob("[0-9]*")]:        # (the faults of the last time, too)
        shutil.rmtree(before, ignore_errors=True)
    where.mkdir(parents=True)
    for i, data in enumerate(MADE[kind]()):
        (where / f"made-{i}").write_bytes(data)


def files_in(directory: Path) -> Iterator[tuple[wd.Entry, bytes]]:
    """The members of the archives in a directory, such as a mod's, and its loose files."""
    for path in sorted(p for p in directory.rglob("*") if p.is_file()):
        data = path.read_bytes()
        if path.suffix.lower() == ".wd":
            try:
                archive = wd.parse(data, str(path))
            except wd.FormatError as why:
                print(f"files: left out: {why}")
                continue
            for entry in archive.entries:
                if (member := archive.member(entry)) is not None:
                    yield entry, member
        else:
            name = str(path.relative_to(directory)).replace("/", "\\").encode("latin-1", "replace")
            yield wd.Entry(name, 0, 0, len(data), len(data)), data


def seeds_of(files: Iterable[tuple[wd.Entry, bytes]], called: str, kinds: list[str], every: bool) -> None:
    """The game's files, or others, beside those made: of each kind some, of all sizes, or every one."""
    found: dict[str, list[bytes]] = {}
    for entry, data in files:
        got = kind_of(entry, data)
        if got and got[0] in kinds and (every or len(got[1]) <= LARGEST):
            found.setdefault(got[0], []).append(got[1])
    for kind, all_of_it in found.items():
        all_of_it.sort(key=len)
        for i, data in enumerate(all_of_it if every else all_of_it[::max(1, len(all_of_it) // MOST)]):
            (OUT / kind / "seeds" / f"{called}-{i}").write_bytes(data)


# --- running it -----------------------------------------------------------------------

def program() -> Path:
    return port.OUT / f"g++-address-undefined{BUILD}" / "moon2510-readers"


def build() -> bool:
    env = {**os.environ, "MOON_BUILD": BUILD, "MOON_CXXFLAGS": FLAGS}
    return not subprocess.run([sys.executable, "-I", str(port.ROOT / "tools" / "port.py"), "link", "--readers", "--net", "none", "--window", "headless",
                               "--sanitize", "address,undefined"], env=env, check=False).returncode


def options() -> dict[str, str]:
    # (memory that can't be had is null, as without the sanitizer; so much at once is a size that was believed)
    return {**os.environ, "ASAN_OPTIONS": "detect_leaks=0:allocator_may_return_null=1:max_allocation_size_mb=1024:handle_abort=1:handle_segv=2:handle_sigfpe=2:handle_sigbus=2:detect_stack_use_after_return=0",
            "UBSAN_OPTIONS": "halt_on_error=1:print_stacktrace=1"}


def place(said: str) -> str:
    """Where a fault is: what the sanitizer says it is, and the first functions of ours."""
    what = re.search(r"runtime error: (.*)|ERROR: AddressSanitizer: ([\w-]+)|(signal 14)", said)
    named = next((g for g in what.groups() if g), "?") if what else said.splitlines()[0] if said else "?"
    named = "takes too long" if named == "signal 14" else re.sub(r"-?\d+|0x[0-9a-f]+", "N", named)
    ours = re.findall(r"#\d+ 0x[0-9a-f]+ in (.+?) (?:\./)?((?:src|port)/\S+?:\d+)", said)
    return f"{named} | " + " < ".join(f"{name.split('(')[0]} {file}" for name, file in ours[:4])


def tell_faults(kind: str) -> int:
    found: dict[str, list[Path]] = {}
    for said in sorted((OUT / kind).glob("*/faults/*.txt")):
        found.setdefault(place(said.read_text(errors="replace")), []).append(said.with_suffix(""))
    for where, files in sorted(found.items(), key=lambda f: -len(f[1])):
        smallest = min(files, key=lambda f: f.stat().st_size)
        print(f"  {kind}: {len(files)} times: {where}\n      {smallest.relative_to(port.ROOT)}")
    return len(found)


def run(kind: str, part: int, args: argparse.Namespace) -> tuple[int, str]:
    left = OUT / kind / str(part)
    shutil.rmtree(left, ignore_errors=True)
    left.mkdir(parents=True)
    # (what's written while it reads is in memory, where there's such a place)
    memory = "/dev/shm" if os.access("/dev/shm", os.W_OK) else None
    with tempfile.TemporaryDirectory(prefix="moon-files-", dir=memory) as directory:
        words = ["nice", "-n", "10", str(program()), kind, directory, "--seeds", str(OUT / kind / "seeds")]
        words += ["--first", str(args.first + part * 1000000000 // max(1, args.jobs))]
        words += ["--seconds", str(args.seconds)] if args.seconds else ["--runs", str(args.runs)]
        words += ["--install", str(args.install)] if args.game else ["--parameters", str(OUT / "parameters")]
        if args.keep:
            (OUT / kind / "kept").mkdir(exist_ok=True)
            words += ["--keep", str(OUT / kind / "kept")]
        done = subprocess.run(words, env=options(), capture_output=True, text=True, errors="replace", check=False)
        if (Path(directory) / "faults").is_dir():
            shutil.copytree(Path(directory) / "faults", left / "faults")
    said = [line for line in done.stdout.splitlines() if line.startswith(f"{kind}: ")]
    return done.returncode if said else 1, "\n".join(said[:20]) if said else f"{kind}: ended with {done.returncode}: {(done.stdout + done.stderr)[:1500]}"


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("kinds", nargs="*", metavar="KIND")
    ap.add_argument("--runs", type=int, default=6000, help="changed files of each kind")
    ap.add_argument("--first", type=int, default=0)
    ap.add_argument("--seconds", type=float, default=0)
    ap.add_argument("-j", "--jobs", type=int, default=2)
    ap.add_argument("--each", type=int, default=1, help="programs for each kind, with other files each")
    ap.add_argument("--game", action="store_true")
    ap.add_argument("--every", action="store_true", help="with --game or --from: each file there, instead of some of each kind (--runs 0: they alone)")
    ap.add_argument("--from", type=Path, dest="others", metavar="DIR", help="files to begin with, too: a mod's, in archives or loose")
    ap.add_argument("--install", type=Path, default=game.ORIG)
    ap.add_argument("--keep", action="store_true", help="files that led somewhere new are kept, and taken the next time")
    ap.add_argument("--built", action="store_true")
    ap.add_argument("--one", type=Path)
    args = ap.parse_args()
    if unknown := set(args.kinds) - set(MADE):
        ap.error(f"no such kind: {' '.join(sorted(unknown))}")
    kinds = args.kinds or list(MADE)
    if not args.built and not build():
        return 1
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "parameters").write_bytes(next(made_parameters()))       # those that maps are read with, without the game's
    if args.one:
        with tempfile.TemporaryDirectory(prefix="moon-files-") as directory:
            return subprocess.run([str(program()), kinds[0], directory, "--one", str(args.one),
                                   *(["--install", str(args.install)] if args.game else ["--parameters", str(OUT / "parameters")])],
                                  env=options(), check=False).returncode
    heavy.take("files-check", args.jobs)
    for kind in kinds:
        seeds(kind, OUT / kind / "seeds")
        for i, kept in enumerate(sorted((OUT / kind / "kept").glob("*")) if args.keep else []):
            shutil.copy(kept, OUT / kind / "seeds" / f"kept-{i}")
    if args.game:
        seeds_of(((e, data) for _, e, data in wd.members(lambda p: not p.lower().endswith(b".wd"))), "game", kinds, args.every)
    if args.others:
        seeds_of(files_in(args.others), "other", kinds, args.every)
    jobs = [(kind, part) for part in range(args.each) for kind in kinds]
    failed = 0
    with ThreadPoolExecutor(args.jobs) as pool:
        for code, said in pool.map(lambda job: run(*job, args), jobs):
            print(said, flush=True)
            failed |= code
    faults = sum(tell_faults(kind) for kind in kinds)
    print(f"files: {faults} faults" if faults else "files: every one was read or refused" if not failed else "files: failed")
    return int(bool(faults or failed))


if __name__ == "__main__":
    sys.exit(main())
