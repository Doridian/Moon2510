#!/usr/bin/env python3
"""Count unit meshes by role in a replacement pack. See art/README.md.

With -v, list the parameter names sharing each mesh, the number of nodes,
vertex and face counts before and after, and the original textures. Only the geometry and
its compatibility are checked here. Run models.py check on the final pack.
"""

from __future__ import annotations

import argparse
import sys
from collections import defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import game  # noqa: E402
import models  # noqa: E402
import msh  # noqa: E402
import par  # noqa: E402
import review_models  # noqa: E402
import wd  # noqa: E402

PARAMETERS = r"Parameters\EARTH2150.par"
ROLES = {1: "hull", 2: "weapon", 6: "equipment"}
SIDES = {1: "UCS", 2: "ED", 3: "LC"}


def roster(params: par.Params) -> dict[str, dict[str, set[str]]]:
    """Role -> mesh -> owners. Word 12 names a wreck record, not its mesh."""
    objects = {e.name.upper(): e for g in params.groups if g.b not in par.DATA_TYPES for e in g.entries}
    result: dict[str, dict[str, set[str]]] = {role: defaultdict(set) for role in (*ROLES.values(), "wreck")}

    def name(entry: par.Entry) -> str:
        mesh = entry.values[1]
        if not isinstance(mesh, bytes) or not mesh:
            raise par.FormatError(f"{entry.name!r}: no mesh name")
        return mesh.decode("latin-1").upper()

    for group in params.groups:
        if group.b not in ROLES:
            continue
        for entry in group.entries:
            owner = f"{SIDES.get(group.a, group.a)}/{entry.name.decode('latin-1')}"
            result[ROLES[group.b]][name(entry)].add(owner)
            wreck = entry.values[12]
            if wreck:
                if not isinstance(wreck, bytes) or wreck.upper() not in objects:
                    raise par.FormatError(f"{entry.name!r}: unknown wreck {wreck!r}")
                result["wreck"][name(objects[wreck.upper()])].add(owner)
    return result


def vertices(mesh: msh.Mesh) -> int:
    return sum(node.vertices for node in mesh.nodes)


def faces(mesh: msh.Mesh) -> int:
    return sum(len(node.arrays[0]) // msh.ARRAYS[0] for node in mesh.nodes)


def report(root: Path, pack: Path, verbose: bool) -> int:
    source = review_models.Game(root)
    data = source.read(PARAMETERS)
    if not data:
        raise par.FormatError(f"no {PARAMETERS} under {root} (make import or use --root)")
    files: dict[str, Path] = {}
    for file in (pack / "meshes").iterdir():
        if file.suffix.lower() == ".msh":
            key = file.stem.upper()
            if key in files:
                raise msh.FormatError(f"ambiguous mesh name {key} in {pack}")
            files[key] = file
    wrong = 0
    if verbose:
        print("role\tmesh\tstatus\tnodes\toriginal_vertices\tnew_vertices\toriginal_faces\tnew_faces\ttextures\tused_by")
    for role, entries in roster(par.parse(data)).items():
        count = 0
        for name, owners in sorted(entries.items()):
            original = source.read(f"meshes\\{name}.msh")
            if not original:
                raise msh.FormatError(f"missing installed mesh {name}")
            base = msh.parse(original, name)
            status, corners, after = "missing", "-", "-"
            if name in files:
                candidate = files[name].read_bytes()
                mesh = msh.parse(candidate, str(files[name]))
                faults = list(models.against(mesh, base))
                if candidate == original or not faces(mesh):
                    faults.append("original or empty mesh")
                corners, after = str(vertices(mesh)), str(faces(mesh))
                if faults:
                    print(f"{name}: {', '.join(faults)}", file=sys.stderr)
                    status = "invalid"
                    wrong += 1
                else:
                    status = "present"
                    count += 1
            if verbose:
                print(
                    role,
                    name,
                    status,
                    len(base.nodes),
                    vertices(base),
                    corners,
                    faces(base),
                    after,
                    ",".join(sorted(models.textures_of(base))),
                    ",".join(sorted(owners)),
                    sep="\t",
                )
        print(f"{role}: {count}/{len(entries)} distinct meshes", file=sys.stderr if verbose else sys.stdout)
    return int(wrong != 0)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=game.ORIG, help="game directory containing WDFiles")
    parser.add_argument("--pack", type=Path, default=models.MODELS, help="directory containing meshes (default art/models)")
    parser.add_argument("-v", "--verbose", action="store_true", help="write the roster as TSV to standard output")
    args = parser.parse_args()
    try:
        return report(args.root, args.pack, args.verbose)
    except (OSError, msh.FormatError, wd.FormatError, par.FormatError) as error:
        print(f"unit models: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
