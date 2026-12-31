#!/usr/bin/env python3
"""Render installed meshes in six views, or compare a local rebuild at the same scale.
Use HULL+GUN or HULL+GUN+GUN to populate consecutive mounts. Output stays in scratch/art/rebuild/.
"""

from __future__ import annotations

import argparse
import functools
import re
import struct
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import game  # noqa: E402
import msh  # noqa: E402
import pictures  # noqa: E402
import review_models  # noqa: E402
import tex  # noqa: E402
import wd  # noqa: E402

HERE = game.ROOT / "scratch/art/rebuild"
SOURCES = [game.ROOT / p for p in ("tools/unit_views.cpp", "port/platform/png.cpp", "port/platform/png.h")]


def assembly(source: review_models.Game, design: str, pack: Path | None, damage: bool, frame: int = 255) -> bytes:
    if not re.fullmatch(r"[A-Z0-9_-]+(?:\+[A-Z0-9_-]+){0,4}", design):
        raise msh.FormatError(f"expected MESH or HULL with up to four +GUN mounts, got {design!r}")
    local = {p.name.lower(): p for p in (pack / "Textures").glob("*.png")} if pack else {}

    @functools.cache
    def paint(key: str, replaced: bool) -> bytes:
        if replaced:
            # Player swatches are independent of damage. Use the last
            # available damage state on both two- and four-state sheets.
            state = 1 if key in ("sidecolor", "sidecolorb") else 3 if damage and f"{key}_003.png" in local else int(damage)
            path = local.get(f"{key}_{state:03}.png") or local.get(f"{key}_000.png") or local.get(f"{key}.png")
            if path:
                return path.read_bytes()
        if key == "banner":
            key = "sidecolor"
        data = source.read(f"Textures\\{key}.tex")
        if not data:
            raise tex.FormatError(f"missing texture {key}")
        material = tex.parse(data, key)
        index = 1 if material.counts[2] == 16 else 0
        image = material.images[index]
        if image.format != tex.RGBA8888:
            raise tex.FormatError(f"unsupported texture {key}")
        return tex.png(image.width, image.height, pictures.plain(image))

    offset = [0.0, 0.0, 0.0]
    nodes = []
    changed = False
    mounts: list[float] = []
    for slot, name in enumerate(design.split("+")):
        if slot:
            offset = mounts[3 * (slot - 1) : 3 * slot]
            if len(offset) != 3 or (slot > 1 and not any(offset)):
                raise msh.FormatError(f"missing mount {slot} on {design}")
        file = pack / "meshes" / f"{name}.msh" if pack else None
        if file and file.is_file():
            changed = replaced = True
            raw = file.read_bytes()
        else:
            replaced = False
            raw = source.read(f"meshes\\{name}.msh")
        if not raw:
            raise msh.FormatError(f"no mesh {name} in {source.root}")
        mesh = msh.parse(raw, name)
        for node, matrix in zip(mesh.nodes, msh.node_matrices(mesh, frame), strict=True):
            if not node.arrays[0]:
                continue
            png = paint(review_models.texture_name(node), replaced)
            data = bytearray(struct.pack("<3I", len(png), node.vertices, len(node.arrays[0]) // 8))
            data += png
            for i in range(node.vertices):
                vertex = node.vertex(i)
                position = [sum(vertex.position[k] * matrix[k * 4 + j] for k in range(3)) + matrix[12 + j] + offset[j] for j in range(3)]
                normal = [sum(vertex.normal[k] * matrix[k * 4 + j] for k in range(3)) for j in range(3)]
                data += struct.pack("<8f", *position, *normal, *vertex.uv)
            data += node.arrays[0]
            nodes.append(data)
        if slot == 0:
            mounts = list(mesh.field("points"))
    if not nodes or (pack and not changed):
        raise msh.FormatError(f"no drawable {'replacement ' if pack else ''}mesh for {design}")
    return struct.pack("<I", len(nodes)) + b"".join(nodes)


def render(tool: Path, data: bytes, compare: bool = False) -> bytes:
    run = subprocess.run([tool, "compare"] if compare else [tool], input=data, capture_output=True, check=False)
    if run.returncode or len(run.stdout) != 1440 * 1170 * 4:
        raise pictures.Failed("renderer failed to read mesh or paint")
    return run.stdout


def silhouettes(tool: Path, pair: bytes) -> tuple[bytes, list[float]]:
    """Return the six mask overlays and per-view intersection over union."""
    run = subprocess.run([tool, "silhouette"], input=pair, capture_output=True, check=False)
    if run.returncode or len(run.stdout) != 1440 * 1170 * 4 or len(run.stderr.splitlines()) != 6:
        raise pictures.Failed("could not render silhouette masks")
    scores = []
    for line in run.stderr.splitlines():
        common, missing, extra = map(int, line.split())
        scores.append(common / max(1, common + missing + extra))
    return run.stdout, scores


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("design", nargs="+", metavar="MESH")
    parser.add_argument("--root", type=Path, default=game.ORIG, help="game directory containing WDFiles")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--new", action="store_true", help="six views of the local rebuild")
    mode.add_argument("--compare", action="store_true", help="three paired views with the local rebuild on the right")
    mode.add_argument("--silhouette", action="store_true", help="overlay original (orange) and rebuilt (cyan) outlines")
    parser.add_argument("--frame", type=int, help="animation frame, default last")
    parser.add_argument("--pack", type=Path, default=HERE / "models", help="pack containing meshes/ and Textures/")
    parser.add_argument("--damage", action="store_true", help="use the damaged paint on rebuilt parts")
    args = parser.parse_args()
    if args.frame is not None and args.frame < 0:
        parser.error("--frame must be nonnegative")
    frame = 255 if args.frame is None else args.frame
    if args.damage and not (args.new or args.compare):
        parser.error("--damage needs --new or --compare")
    failed = False
    try:
        source = review_models.Game(args.root.resolve())
        tool = pictures.compiled(SOURCES, ())
        HERE.mkdir(parents=True, exist_ok=True)
        for design in args.design:
            design = design.upper()
            try:
                data = b"" if args.new else assembly(source, design, None, False, frame)
                if args.new or args.compare or args.silhouette:
                    data += assembly(source, design, args.pack, args.damage, frame)
                if args.silhouette:
                    rgba, scores = silhouettes(tool, data)
                    print(design, "overlap", *(f"{v:.1%}" for v in scores))
                    suffix = "silhouette"
                else:
                    rgba = render(tool, data, args.compare)
                    suffix = "compare" if args.compare else "new" if args.new else "ref"
                if args.frame is not None:
                    suffix += f"-f{frame}"
                if args.damage:
                    suffix += "-damage"
                path = HERE / f"{design}-{suffix}.png"
                path.write_bytes(tex.png(1440, 1170, rgba))
                print(path, flush=True)
            except (msh.FormatError, tex.FormatError, wd.FormatError, pictures.Failed) as error:
                print(f"{design}: {error}", file=sys.stderr)
                failed = True
    except (OSError, pictures.Failed) as error:
        print(f"unit views: {error}", file=sys.stderr)
        return 1
    return int(failed)


if __name__ == "__main__":
    sys.exit(main())
