"""A model as the review page draws it (tools/review.py): a mesh of the game's or a new one's, with its textures.

A model's name is "game:LCBHQ", the game's own mesh out of the player's files, or the path of a .msh, which has its
textures beside it as a player's directory names them (docs/PORT.md, "Pictures of the player's own"): NAME_000.png and on,
one for each image, or NAME.png, and NAME.tex. What isn't there is the game's."""
from __future__ import annotations

import base64
import hashlib
import json
import os
import shutil
import sys
import threading
from collections.abc import Callable
from pathlib import Path
from typing import Any

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import msh  # noqa: E402
import tex  # noqa: E402
import wd  # noqa: E402

GAME = "game:"
# A texture's flags, from its first image's (src/meshflags.h, Texture::find_flags)
CLEAR, UNLIT, BY_QUARTERS, MOVES = 0x70, 0x400, 0x200, 0x100
STATES = 4                              # images of a texture that shows damage


def texture_name(node: msh.Node) -> str:
    return node.texture.decode("latin-1").replace("\\", "/").rpartition("/")[2].rpartition(".")[0].lower()


class Game:
    """The meshes and textures in the player's files, whichever copy the game takes."""

    def __init__(self, root: Path) -> None:
        self.root = root
        self.lock = threading.Lock()
        self.index: dict[str, wd.Source] | None = None
        self.archives: dict[Path, wd.Archive] = {}

    def read(self, path: str) -> bytes | None:
        with self.lock:
            if self.index is None:
                self.index = wd.load_index(self.root).names if self.root.is_dir() else {}
            source = self.index.get(path.lower())
            if source is None:
                return None
            if source.entry is None:
                return wd._loose(source.file, b"")[1]
            if source.file not in self.archives:
                self.archives[source.file] = wd.parse(source.file.read_bytes(), str(source.file))
            return self.archives[source.file].member(source.entry)


class Models:
    """find: where a path of the list's lies (Review.find), None if it isn't one that may be shown."""

    def __init__(self, find: Callable[[str], Path | None], root: Path) -> None:
        self.find = find
        self.game = Game(root)
        self.stamps: dict[str, tuple[object, int]] = {}

    def mesh(self, name: str) -> msh.Mesh | None:
        """The mesh, if there's one of that name that has a shape of its own."""
        if name.startswith(GAME):
            data = self.game.read(f"meshes\\{name.removeprefix(GAME)}.msh")
        else:
            path = self.find(name)
            data = path.read_bytes() if path else None
        mesh = msh.parse(data, name) if data else None
        return mesh if mesh and mesh.kind == msh.GEOMETRY else None

    def beside(self, name: str) -> dict[str, Path]:
        """The pictures and textures that lie with a new mesh, by their names in small letters."""
        path = None if name.startswith(GAME) else self.find(name)
        return {p.name.lower(): p for p in path.parent.iterdir() if p.suffix.lower() in (".png", ".tex")} if path else {}

    def stamp(self, name: str) -> int | None:
        """A number that changes with the model or its textures; None if there is no such model."""
        path = None if name.startswith(GAME) else self.find(name)
        files = [path, *self.beside(name).values()] if path else []
        seen = [(str(p), p.stat().st_mtime_ns) for p in files]
        if name not in self.stamps or self.stamps[name][0] != seen:
            try:
                there = self.mesh(name) is not None
            except (msh.FormatError, wd.FormatError):
                there = False
            made = int.from_bytes(hashlib.sha256(repr(seen).encode()).digest()[:6], "big") if there else 0
            self.stamps[name] = seen, made
        return self.stamps[name][1] or None

    def texture(self, name: str, texture: str) -> tex.Texture | None:
        beside = self.beside(name).get(texture + ".tex")
        data = beside.read_bytes() if beside else self.game.read(f"textures\\{texture}.tex")
        return tex.parse(data, texture) if data else None

    def image(self, name: str, texture: str, number: int) -> bytes | None:
        """One image of a texture as a PNG: the sharp picture if there is one."""
        beside = self.beside(name)
        sharp = beside.get(f"{texture}_{number:03}.png") or (beside.get(texture + ".png") if number == 0 else None)
        if sharp:
            return sharp.read_bytes()
        found = self.texture(name, texture)
        if found is None or not 0 <= number < len(found.images):
            return None
        image = found.images[number]
        return tex.png(image.width, image.height, image.data[:4 * image.width * image.height]) if image.format == tex.RGBA8888 else None

    def everything(self, name: str) -> bytes | None:
        """The mesh as JSON: arrays in base 64, as the file has them but for the corners, which are laid out one after
        the other, eight floats each (place, normal, place in the texture)."""
        mesh = self.mesh(name)
        if mesh is None:
            return None

        def text(data: bytes) -> str:
            return base64.b64encode(data).decode()

        nodes, textures = [], {}
        for node in mesh.nodes:
            corners = bytearray()
            for i in range(node.vertices):
                block, lane = i // 4 * msh.VERTEX_BLOCK, i % 4 * 4
                for part in range(8):
                    at = block + 16 * part + lane
                    corners += node.blocks[at:at + 4]
            texture = texture_name(node)
            nodes.append({"texture": texture, "flags": node.flags, "animation": node.animation, "place": text(node.position),
                          "corners": text(bytes(corners)), "faces": text(node.arrays[0]),
                          "scales": text(node.arrays[1]), "moves": text(node.arrays[2]), "turns": text(node.arrays[3])})
            if texture not in textures:
                found = self.texture(name, texture)
                flags = found.images[0].flags if found else 0
                textures[texture] = {"images": len(found.images) if found else 0, "states": bool(found and found.counts[1] == STATES),
                                     "players": bool(found and found.counts[2] == 16), "clear": bool(flags & CLEAR),
                                     "unlit": bool(flags & UNLIT), "quarters": bool(flags & BY_QUARTERS), "moves": bool(flags & MOVES)}
        footprint = int(mesh.field("footprint")[0])
        cells = [[i % 4, i // 4] for i in range(16) if footprint >> (15 - i) & 1]
        return json.dumps({"frames": [mesh.frame_count(a) for a in range(4)], "nodes": nodes, "textures": textures, "cells": cells}).encode()


def lying_in(folder: Path, name: str, ending: str) -> Path | None:
    """The newest file of that name in a folder or anywhere below it, whatever its letters' case."""
    found = [p for p in folder.rglob("*") if p.suffix.lower() == ending and p.stem.lower() == name.lower()]
    return max(found, key=lambda p: p.stat().st_mtime) if found else None


def keep_model(name: str, folder: Path, to: Path) -> Path | None:
    """A new model's mesh and what it needs of the folder's textures, copied to a directory of their own below to, so that
    what was looked at stays as it was. The mesh's path there; None if the folder has no such mesh."""
    mesh = lying_in(folder, name, ".msh")
    if mesh is None:
        return None
    files = [mesh]
    for texture in sorted({texture_name(node) for node in msh.parse(mesh.read_bytes(), str(mesh)).nodes}):
        flat = lying_in(folder, texture, ".tex")
        sharp = [p for n in range(STATES) if (p := lying_in(folder, f"{texture}_{n:03}", ".png"))] or [lying_in(folder, texture, ".png")]
        files += [p for p in (flat, *sharp) if p]
    seen = hashlib.sha256()
    for path in files:
        seen.update(path.name.encode() + b"\0" + hashlib.sha256(path.read_bytes()).digest())
    kept = to / f"{name.upper()}-{seen.hexdigest()[:10]}"
    if not kept.is_dir():
        new = kept.with_name(f"{kept.name}.new{os.getpid()}")
        new.mkdir(parents=True)
        for path in files:
            shutil.copy2(path, new / path.name)
        new.rename(kept)
    return kept / mesh.name


def about_pin(pin: dict[str, Any]) -> str:
    """Where a pin on a model is, in words."""
    x, y, z = pin["place"]
    seen = pin["camera"]
    return (f"on the part {pin['node']} (texture {pin['texture']}) at x {x:.3f}, y {y:.3f}, z {z:.3f}, seen from {seen['turn']:.0f} degrees, "
            f"{seen['tilt']:.0f} above the ground, texture {pin['state']}, frame {pin['frame']}")
