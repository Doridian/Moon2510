#!/usr/bin/env python3
"""The port's own models, art/models/ (art/README.md, "The models"): checked, and made ready for the game.

  models.py make [--most N]     build/lostsouls/port/share/moon2510/models/, which the port looks in: the
                                meshes, the pictures with no side over N (1024), and for each texture that
                                the game hasn't got a small .tex, which is drawn until its picture has been
                                unpacked. tools/port.py link does it too. Only what has changed is made again
  models.py check [--pack DIR]  each mesh parsed and written back the same, its textures there, the pictures
                                sizes that can be halved, nothing unused; and, with the game here (make
                                import), no file is the game's, and what the simulation reads and what moves
                                is as in the game's mesh of that name (make models-check; -v: how much of
                                each is the original's)
  models.py sums                art/models/game.sha1 written anew: the sha1 of the game's own mesh for each name
                                here, by which tools/guard.py refuses it

The pictures are kept in their full size. art/models/textures.tsv has the textures that are the game's, and those
with flags of their own. It takes a C++ compiler ($CXX, else g++ or clang++) and zlib's headers.
"""
from __future__ import annotations

import argparse
import functools
import hashlib
import json
import os
import re
import shutil
import struct
import subprocess
import sys
from collections import defaultdict
from collections.abc import Iterator
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import game  # noqa: E402
import guard  # noqa: E402
import msh  # noqa: E402
import pictures  # noqa: E402
import tex  # noqa: E402
import wd  # noqa: E402

ROOT = game.ROOT
MODELS = ROOT / "art" / "models"
MESHES, TEXTURES, NOTED = MODELS / "meshes", MODELS / "Textures", MODELS / "textures.tsv"
SUMS = MODELS / "game.sha1"
MADE = ROOT / "build" / "lostsouls" / "port" / "share" / "moon2510" / "models"
SOURCES = tuple(ROOT / f for f in ("tools/models.cpp", "port/platform/png.cpp", "port/render/levels.cpp", "port/platform/png.h", "port/render/larger.h"))
MOST = 1024                 # the longest side of what ships
LARGEST = 4096              # and of what's kept here
THREADS = min(8, os.cpu_count() or 1)
NUMBERED = re.compile(r"(.+)_(\d{3})")
# An image's flags in a .tex: pixels, levels, a width and a height; and the file's: many images
IMAGE, MANY = 0x3000006, 0x43000002


def run(how: str, file: Path, to: Path) -> None:
    """tools/models.cpp. A program, as Python and its compiler may be of two systems (Nix', the container's)."""
    done = subprocess.run([tool(), how, file, to], capture_output=True, text=True, check=False)
    if done.returncode:
        raise pictures.Failed(done.stderr.strip() or f"tools/models.cpp ended with {done.returncode}")


@functools.cache
def tool() -> Path:
    return pictures.compiled(SOURCES, ())


def noted(path: Path = NOTED) -> dict[str, str]:
    """What textures.tsv says of a texture, by its name in small letters: "game", or its flags."""
    lines = path.read_text().splitlines() if path.exists() else []
    return {name.lower(): what for name, what, *_ in (line.split("\t") for line in lines if line and not line.startswith("#"))}


def of_textures(directory: Path = TEXTURES) -> dict[str, list[Path]]:
    """The pictures of each texture, by its name, its images in their order."""
    found: dict[str, list[Path]] = defaultdict(list)
    for file in sorted(directory.glob("*.png")):
        numbered = NUMBERED.fullmatch(file.stem)
        found[numbered[1] if numbered else file.stem].append(file)
    return found


# --- made ready --------------------------------------------------------------------

def shrunk(file: Path, to: Path, most: int) -> None:
    part = to.with_name(f"{to.name}.part")
    run(str(most), file, part)
    part.replace(to)


def small(files: list[Path], to: Path, flags: int) -> None:
    """A .tex of an eighth of each picture, with its levels (docs/FORMATS.md, the textures)."""
    images, part = [], to.with_name(f"{to.name}.part")
    for file in files:
        run("small", file, part)
        data = part.read_bytes()
        images.append(struct.pack("<4I", tex.MAGIC, tex.VERSION, IMAGE | flags, 0x8888) + data)
    many = struct.pack("<4I", tex.MAGIC, tex.VERSION, MANY, len(images)) if len(images) > 1 else b""
    part.write_bytes(many + b"".join(images))
    part.replace(to)


def make(most: int = MOST) -> int:
    """All that's in MADE as it should be; how many files had to be made."""
    if not MODELS.is_dir():
        shutil.rmtree(MADE, ignore_errors=True)
        return 0
    said = noted()
    by = hashlib.sha256(b"".join(f.read_bytes() for f in (*SOURCES, Path(__file__))) + str(most).encode()).hexdigest()
    jobs: list[tuple[Path, list[Path], str]] = [(MADE / "meshes" / f.name, [f], "") for f in sorted(MESHES.glob("*.msh"))]
    for name, files in of_textures().items():
        jobs += [(MADE / "Textures" / f.name, [f], "") for f in files]
        if said.get(name.lower()) != "game":
            jobs.append((MADE / "Textures" / f"{name}.tex", files, said.get(name.lower(), "0")))
    notes = MADE.parent / "models.json"         # what each was made of
    before = json.loads(notes.read_text()) if notes.exists() else {}
    now = {str(to.relative_to(MADE)): [by, flags, *(f"{f.name} {f.stat().st_size} {f.stat().st_mtime_ns}" for f in files)]
           for to, files, flags in jobs}
    for there in [f for f in MADE.rglob("*") if f.is_file() and str(f.relative_to(MADE)) not in now]:
        there.unlink()
    for kind in ("meshes", "Textures"):
        (MADE / kind).mkdir(parents=True, exist_ok=True)

    def one(job: tuple[Path, list[Path], str]) -> int:
        to, files, flags = job
        name = str(to.relative_to(MADE))
        if to.exists() and before.get(name) == now[name]:
            return 0
        if to.suffix == ".msh":
            shutil.copyfile(files[0], to)
        elif to.suffix == ".png":
            shrunk(files[0], to, most)
        else:
            small(files, to, int(flags, 0))
        return 1
    if all(to.exists() and before.get(name) == now[name] for to, name in ((MADE / name, name) for name in now)):
        return 0
    notes.unlink(missing_ok=True)               # (stopped halfway, all is made again)
    tool()                                      # compiled once, before the threads
    with ThreadPoolExecutor(THREADS) as threads:
        made = sum(threads.map(one, jobs))
    notes.write_text(json.dumps(now, indent=0))
    return made


# --- checked -----------------------------------------------------------------------

def textures_of(mesh: msh.Mesh) -> set[str]:
    return {Path(n.texture.decode("latin-1").replace("\\", "/")).stem.lower() for n in mesh.nodes}


def places(mesh: msh.Mesh) -> set[tuple[float, ...]]:
    return {v.position for n in mesh.nodes for v in map(n.vertex, range(n.vertices))}


def against(ours: msh.Mesh, games: msh.Mesh) -> Iterator[str]:
    """What isn't as in the game's that has to be (port/runtime/models.h, moon_model_fault)."""
    if ours.header != games.header:
        yield "its header isn't the original's"
    if len(ours.nodes) != len(games.nodes):
        yield f"{len(ours.nodes)} nodes, the original has {len(games.nodes)}"
        return
    for i, (is_, was) in enumerate(zip(ours.nodes, games.nodes, strict=True)):
        if (is_.flags, is_.barrel) != (was.flags, was.barrel):
            yield f"node {i} isn't of the original's kind"
        if is_.animation != was.animation or [len(a) for a in is_.arrays[1:]] != [len(a) for a in was.arrays[1:]]:
            yield f"node {i} doesn't move as long as the original's"


def in_the_game() -> tuple[dict[str, bytes], set[str]] | None:
    """The game's meshes by name, and its textures' names; None without the game."""
    if not wd.installed():
        return None
    meshes = {Path(path.replace("\\", "/")).stem.lower(): data for _, path, data in wd.files(".msh")}
    # The game constructs the player banners at run time (src/screendraw.cpp).
    return meshes, {"banner"} | {Path(path.replace("\\", "/")).stem.lower() for _, path, _ in wd.files(".tex")}


def sums(meshes: dict[str, bytes], directory: Path = MESHES) -> str:
    """The game's own of the names here, as sha1sum writes them."""
    return "".join(f"{hashlib.sha1(meshes[f.stem.lower()]).hexdigest()}  {f.name}\n"
                   for f in sorted(directory.glob("*.msh")) if f.stem.lower() in meshes)


def check(verbose: bool, pack: Path = MODELS) -> int:
    meshes, textures, notes, hashes = pack / "meshes", pack / "Textures", pack / "textures.tsv", pack / "game.sha1"
    if not meshes.is_dir() or not textures.is_dir():
        print(f"{pack}: expected meshes and Textures directories")
        return 1
    wrong: list[str] = []
    said, ours, used = noted(notes), {name.lower(): files for name, files in of_textures(textures).items()}, set[str]()
    known, the_games = guard.known_hashes(), in_the_game()
    for file in sorted(f for f in pack.rglob("*") if f.is_file()):
        if file not in (notes, hashes) and file.suffix != {meshes: ".msh", textures: ".png"}.get(file.parent):
            wrong.append(f"{file.relative_to(pack)}: only meshes/NAME.msh, Textures/NAME.png, textures.tsv and game.sha1 belong here")
        elif hashlib.sha1(file.read_bytes()).hexdigest() in known:
            wrong.append(f"{file.relative_to(pack)}: a file of the game")
    for file in sorted(meshes.glob("*.msh")):
        name = file.relative_to(pack)
        try:
            data = file.read_bytes()
            mesh = msh.parse(data, str(name))
            if not mesh.nodes or msh.pack(mesh) != data:
                wrong.append(f"{name}: isn't written back the same")
        except msh.FormatError as e:
            wrong.append(f"{name}: {e}")
            continue
        used |= textures_of(mesh)
        wrong += [f"{name}: no picture for its texture {t}, and textures.tsv doesn't say that it's the game's"
                  for t in sorted(textures_of(mesh)) if t not in ours and said.get(t) != "game"]
        if the_games:
            original = the_games[0].get(file.stem.lower())
            if original is None:
                wrong.append(f"{name}: the game has no mesh of this name")
                continue
            if original == data:
                wrong.append(f"{name}: the game's own")
            was = msh.parse(original, str(name))
            wrong += [f"{name}: {what}" for what in against(mesh, was)]
            if verbose:
                here, there = places(mesh), places(was)
                print(f"{name}: {len(here & there)} of its {len(here)} corners' places are the original's, which has {len(there)}")
    for texture, files in ours.items():
        if texture not in used and texture not in said:
            wrong.append(f"Textures/{files[0].name}: no mesh here has this texture")
        if said.get(texture) != "game" and len(files) > 1 and [f.stem[-3:] for f in files] != [f"{i:03d}" for i in range(len(files))]:
            wrong.append(f"Textures/{files[0].name}: its images aren't numbered from 000 on without a gap")
        for file in files:
            head = file.read_bytes()[:26]
            sides = struct.unpack(">2I", head[16:24]) if head.startswith(b"\x89PNG\r\n\x1a\n") else (0, 0)
            if any(s < 8 or s > LARGEST or s & s - 1 for s in sides):
                wrong.append(f"Textures/{file.name}: {sides[0]} by {sides[1]}; expected powers of two from 8 to {LARGEST}")
    if the_games:
        if not hashes.exists() or hashes.read_text() != sums(the_games[0], meshes):
            wrong.append("game.sha1: doesn't fit the meshes here: tools/models.py sums writes it")
        wrong += [f"textures.tsv: the game has no texture {t}" for t, what in said.items() if what == "game" and t not in the_games[1]]
        wrong += [f"Textures/{files[0].name}: the game has a texture of this name, and textures.tsv doesn't say so"
                  for t, files in ours.items() if t in the_games[1] and said.get(t) != "game"]
    print("\n".join(wrong + [f"models: {len(list(meshes.glob('*.msh')))} meshes, {sum(map(len, ours.values()))} pictures, {len(wrong)} things wrong"
                             + ("" if the_games else "; without the game, so not compared with its own")]))
    return bool(wrong)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("command", choices=["make", "check", "sums"])
    ap.add_argument("--most", type=int, default=MOST)
    ap.add_argument("-v", "--verbose", action="store_true")
    ap.add_argument("--pack", type=Path, help="check a local pack instead of art/models")
    ap.add_argument("--root", type=Path, help="check against a game directory containing WDFiles")
    args = ap.parse_args()
    if (args.pack or args.root) and args.command != "check":
        ap.error("--pack and --root apply only to check")
    if args.root:
        game.ORIG = args.root.resolve()
        if not wd.installed():
            ap.error(f"no archives under {game.ORIG}")
    try:
        if args.command == "check":
            return check(args.verbose, args.pack or MODELS)
        if args.command == "sums":
            if not (the_games := in_the_game()):
                raise pictures.Failed("the game isn't here (make import)")
            SUMS.write_text(sums(the_games[0]))
            return 0
        print(f"models: {make(args.most)} files made in {MADE.relative_to(ROOT)}")
    except pictures.Failed as e:
        print(f"models: {e}")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
