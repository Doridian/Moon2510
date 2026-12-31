#!/usr/bin/env python3
"""Render the ED unit pack as a local, searchable gallery of comparisons."""

from __future__ import annotations

import argparse
import json
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import game  # noqa: E402
import msh  # noqa: E402
import par  # noqa: E402
import pictures  # noqa: E402
import review  # noqa: E402
import review_models  # noqa: E402
import tex  # noqa: E402
import unit_models  # noqa: E402
import unit_pack  # noqa: E402
import unit_views  # noqa: E402
import wd  # noqa: E402

# First-mount studies, kept separate from the count of individual meshes.
ASSEMBLIES = (
    "EDUST1+EDWCA1",
    "EDUST2+EDWCA1",
    "EDUST3+EDWCA2",
    "EDUMT1+EDWCA1",
    "EDUMT2+EDWCA2",
    "EDUMT3+EDWCA2",
    "EDUHT1+EDWHC1",
    "EDUHT2+EDWHC2",
    "EDUHT3+EDWHC2",
    "EDUMW1+EDWSL1",
    "EDUMW2+EDWSL2",
    "EDUMW3+EDWSL3",
    "EDUHW2+EDWMR3",
    "EDUMM21+EDWMM21",
    "EDUMM31+EDWMM31",
    "EDUMM41+EDWMM42",
    "EDUA31+EDWAMR2",
    "EDUBS2+EDWHC2",
)


def gallery(root: Path, *, selected_paint: bool = False) -> Path:
    game_data = review_models.Game(root)
    pack = unit_views.HERE / "models"
    target = unit_views.HERE / "ed"
    if selected_paint:
        pack = unit_views.HERE / "selected" / "models"
        target /= "selected"
    target.mkdir(exist_ok=True, parents=True)
    data = game_data.read(unit_models.PARAMETERS)
    if not data:
        raise par.FormatError("missing unit parameters")
    roles = {name: "assembly" for name in ASSEMBLIES}
    counts: dict[str, tuple[int, int]] = {}
    for role, entries in unit_models.roster(par.parse(data)).items():
        for name, owners in sorted(entries.items()):
            if not any(owner.startswith("ED/") for owner in owners):
                continue
            original = game_data.read(f"meshes\\{name}.msh")
            if not original:
                raise msh.FormatError(f"missing installed mesh {name}")
            new = (pack / "meshes" / f"{name}.msh").read_bytes()
            counts[name] = (unit_models.vertices(msh.parse(original)), unit_models.vertices(msh.parse(new)))
            roles[name] = role

    tool = pictures.compiled(unit_views.SOURCES, ())

    def draw(name: str) -> tuple[str, str, int, int]:
        role = roles[name]
        before = unit_views.assembly(game_data, name, None, False)
        after = unit_views.assembly(game_data, name, pack, False)

        def save(suffix: str, rgba: bytes, w: int = 1440, h: int = 1170) -> None:
            path = target / f"{name}{suffix}.png"
            tmp = path.with_suffix(".tmp")
            tmp.write_bytes(tex.png(w, h, rgba))
            tmp.replace(path)

        compare = unit_views.render(tool, before + after, True)
        save("-compare", compare)
        # Use the top-right oblique of the paired sheet for the grid.
        row = 1440 * 4
        save("", b"".join(compare[i + row // 2 : i + row] for i in range(0, 390 * row, row)), 720, 390)
        save("-ref", unit_views.render(tool, before))
        save("-new", unit_views.render(tool, after))
        if role != "wreck":
            damage = unit_views.assembly(game_data, name, pack, True)
            save("-new-damage", unit_views.render(tool, damage))
        a, b = (sum(values) for values in zip(*(counts[key] for key in name.split("+")), strict=True))
        return name, role, a, b

    with ThreadPoolExecutor(max_workers=4) as pool:
        items = list(pool.map(draw, roles))
    template = Path(__file__).with_suffix(".html").read_text()
    page = target / "index.html"
    study = sorted(unit_pack.FAMILY_PAINT) if selected_paint else []
    queue = review.Review(pack.parent / "review").items() if selected_paint else []
    revisions = [item["id"] for item in queue]
    page.write_text(
        template.replace("ITEM_DATA", json.dumps(items))
        .replace("PAINT_STUDY", json.dumps(study))
        .replace("REVIEW_IDS", json.dumps(revisions))
    )
    return page


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=game.ORIG, help="game directory containing WDFiles")
    parser.add_argument("--selected-paint", action="store_true", help="render the selected pack into ed/selected/")
    args = parser.parse_args()
    try:
        print(gallery(args.root.resolve(), selected_paint=args.selected_paint))
    except (OSError, msh.FormatError, par.FormatError, wd.FormatError, tex.FormatError, pictures.Failed) as error:
        print(f"unit gallery: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
