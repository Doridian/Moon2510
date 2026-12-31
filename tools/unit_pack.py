#!/usr/bin/env python3
"""Build a local draft model pack from the player's files, including the
port's existing artwork. The result is derived game data. Keep it in scratch/.
"""

from __future__ import annotations

import argparse
import hashlib
import shutil
import sys
import tempfile
from dataclasses import replace
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import game  # noqa: E402
import models  # noqa: E402
import msh  # noqa: E402
import par  # noqa: E402
import pictures  # noqa: E402
import review  # noqa: E402
import review_models  # noqa: E402
import tex  # noqa: E402
import unit_ed_equipment  # noqa: E402
import unit_ed_weapons  # noqa: E402
import unit_ed_air  # noqa: E402
import unit_ed_field  # noqa: E402
import unit_ed_fleet  # noqa: E402
import unit_ed_ground  # noqa: E402
import unit_ed  # noqa: E402
from unit_geometry import Part  # noqa: E402
import unit_lc  # noqa: E402
import unit_lc_roster as lunar  # noqa: E402
import unit_models  # noqa: E402
import unit_ucs  # noqa: E402
import unit_ucs_expansion as expansion  # noqa: E402
import unit_ucs_fleet as fleet  # noqa: E402
import wd  # noqa: E402

DRAFT = game.ROOT / "scratch" / "art" / "rebuild"
MATERIALS = game.ROOT / "art" / "unit-materials"
PAINT_SIZE = 256
LIGHT = ("EDUST1", "EDUST2", "EDUST3")
MEDIUM = ("EDUMT1", "EDUMT2", "EDUMT3")
HEAVY = ("EDUHT1", "EDUHT2", "EDUHT3")
GUNS = ("EDWCA1", "EDWCA2", "EDWHC1", "EDWHC2")
BUILT = (
    *unit_ed_equipment.EQUIPMENT,
    *unit_ed_weapons.WEAPONS,
    *unit_ed_fleet.NAVAL,
    *unit_ed_air.AIR,
    *unit_ed_ground.TRANSPORTS,
    *unit_ed_ground.INDUSTRY,
    *LIGHT,
    *MEDIUM,
    *HEAVY,
    *GUNS,
    "EDUFAKE1",
    "EDUFAKE2",
    "EDUFAKE3",
    "NEXEDUST",
    "NEXEDUMT",
    "NEXEDUHT",
    "NEXEDWCA",
    "NEXEDWHC",
)


# The paint study follows the material families in the installed units.
FAMILY_PAINT = {
    "EDUA11": "EDSCOUT",
    "EDUA12": "EDSCOUT",
    "EDUA21": "EDSCOUT",
    "EDUA22": "EDSCOUT",
    "EDUA31": "EDDUAL",
    "EDUA32": "EDDUAL",
    "EDUA41": "EDTANDEM",
    "EDUA42": "EDTANDEM",
    "EDUAS": "EDSCOUT",
    "EDUOBS": "EDSCOUT",
    "EDUUT": "EDLIFT",
    "EDUBS2": "EDCRUIS",
    "EDUMM31": "EDRELIC",
    "EDUMW1": "EDMEDIUM",
    "EDUMW2": "EDMEDIUM",
    "EDUMW3": "EDMEDIUM",
    "EDUMT1": "EDWORN",
    "EDUMT2": "EDWORN",
    "EDUMT3": "EDMEDIUM",
    "EDUHW2": "EDHEAVY",
    "EDUHT1": "EDHEAVY",
    "EDUHT2": "EDHEAVY",
    "EDUHT3": "EDHEAVY",
    "EDWCA1": "EDTWIN",
    "EDWCA2": "EDTWIN",
    "EDWHC1": "EDTWIN",
    "EDWHC2": "EDTWIN",
}

# Family sheets selected in review. EDUMT3, the wheeled carriers and
# the single cannons retain shared paint even when a related model differs.
SELECTED_PAINT = frozenset(
    {
        "EDUA11",
        "EDUA12",
        "EDUA21",
        "EDUA22",
        "EDUA31",
        "EDUA32",
        "EDUA41",
        "EDUA42",
        "EDUOBS",
        "EDUAS",
        "EDUUT",
        "EDUBS2",
        "EDUMM31",
        "EDUMT1",
        "EDUMT2",
        "EDUHW2",
        "EDUHT1",
        "EDUHT2",
        "EDUHT3",
        "EDWHC2",
    }
)


def parts(name: str, rig: msh.Mesh, *, family_paint: bool = False) -> tuple[Part, ...]:
    if name in lunar.CUSTOM or name in fleet.BUILT:
        shapes = fleet.parts(name) if name in fleet.BUILT else lunar.parts(name)
        if family_paint:
            for shape in shapes:
                if shape.grid > 1:
                    shape.texture = shape.texture.removesuffix(b".tex") + b"B.tex"
        return shapes
    atlas = FAMILY_PAINT.get(name) if family_paint else None
    if name in unit_ed_equipment.EQUIPMENT:
        return unit_ed_equipment.parts(name)
    if name in unit_ed_weapons.WEAPONS:
        return unit_ed_weapons.parts(name, rig)
    if name in unit_ed_fleet.NAVAL:
        return unit_ed_fleet.parts(name, atlas=atlas or unit_ed_field.FIELD)
    if name in unit_ed_air.AIR:
        return unit_ed_air.parts(name, atlas=atlas or unit_ed_field.FIELD)
    if name in unit_ed_ground.TRANSPORTS or name in unit_ed_ground.INDUSTRY:
        return unit_ed_ground.parts(name, atlas=atlas or unit_ed.ATLAS)
    if name in LIGHT:
        return unit_ed.light(LIGHT.index(name) + 1)
    if name in MEDIUM:
        return unit_ed.medium(MEDIUM.index(name) + 1, atlas=atlas or unit_ed.ATLAS)
    if name in HEAVY:
        return unit_ed.heavy(HEAVY.index(name) + 1, atlas=atlas or unit_ed.ATLAS)
    if name == "EDUFAKE3":
        return unit_ed.heavy_decoy()
    if name == "NEXEDUHT":
        return (unit_ed.heavy_wreck(),)
    if name == "EDUFAKE2":
        return unit_ed.medium_decoy()
    if name == "NEXEDUMT":
        return (unit_ed.medium_wreck(),)
    if name == "NEXEDWHC":
        return unit_ed.heavy_gun_wreck()
    if name in GUNS:
        tips = unit_ed_weapons.muzzles(rig, int(name[-1]))
        cannon = unit_ed.heavy_cannon if name.startswith("EDWHC") else unit_ed.cannon
        return cannon(tips, atlas=atlas or unit_ed.ATLAS)
    if name == "EDUFAKE1":
        return unit_ed.decoy()
    if name == "NEXEDUST":
        return (unit_ed.broken_hull(),)
    if name == "NEXEDWCA":
        return unit_ed.broken_gun()
    raise msh.FormatError(f"no authored model for {name}")


def build(root: Path, target: Path, *, family_models: frozenset[str] = frozenset(), roster: tuple[str, ...] = BUILT) -> None:
    source = review_models.Game(root)
    shutil.copytree(models.MODELS, target)
    sums = {line.split()[1]: line.split()[0] for line in models.SUMS.read_text().splitlines()}
    used: set[str] = set()
    for name in roster:
        file = target / "meshes" / f"{name}.msh"
        raw = source.read(f"meshes\\{file.name}")
        if not raw:
            raise wd.FormatError(f"no {file.name} under {root} (make import or use --root)")
        base = msh.parse(raw, name)
        shapes = parts(name, base, family_paint=name in family_models)
        if len(shapes) != len(base.nodes):
            raise msh.FormatError(f"{name}: unexpected node count")
        nodes = [part.node(node) for part, node in zip(shapes, base.nodes, strict=True)]
        result = replace(base, nodes=nodes)
        used.update(models.textures_of(result))
        file.write_bytes(msh.pack(result))
        sums[file.name] = hashlib.sha1(raw).hexdigest()
        print(f"{name}: {unit_models.vertices(base)} -> {unit_models.vertices(result)} vertices, {unit_models.faces(result)} faces")
    for key, images in models.of_textures(MATERIALS).items():
        if key.lower() in used:
            for image in images:
                models.shrunk(image, target / "Textures" / image.name, PAINT_SIZE)
    if "neabanerlc" in used:
        # Use the remastered interface insignia across the five animated strips.
        models.run("flag-cloth", game.ROOT / "art/pictures/LC/Interface/logolc_000.png", target / "Textures/NEABANERLC_000.png")
    if "neabanered" in used:
        # Retain the installed insignia across the five animated panels.
        data = source.read(r"Textures\neabanered.tex")
        if not data:
            raise wd.FormatError("missing flag insignia")
        image = tex.parse(data, "neabanered").images[0]
        if image.format != tex.RGBA8888:
            raise msh.FormatError("unexpected flag texture format")
        with tempfile.TemporaryDirectory(dir=target) as tmp:
            original = Path(tmp) / "flag.png"
            original.write_bytes(tex.png(image.width, image.height, pictures.plain(image)))
            models.run("double-opaque", original, target / "Textures" / "NEABANERED_000.png")
    with (target / "textures.tsv").open("a") as notes:
        for key in sorted(used & {"ucsen", "edurotor", "edlaser", "neabanered", "banner", "ucssh", "lcld", "lcls", "lcsdi", "neabanerlc"}):
            notes.write(f"{key}\tgame\n")
    (target / "game.sha1").write_text("".join(f"{digest}  {name}\n" for name, digest in sorted(sums.items())))


def review_index(pack: Path, roster: tuple[str, ...] = BUILT) -> dict[str, Path]:
    index = review_models.model_files(pack)
    # The page uses the small texture headers to choose damage images.
    notes = models.noted(pack / "textures.tsv")
    # The stealth vehicle also uses the remastered UCS tower material.
    # Build headers for every local sheet referenced by this roster.
    used = {t for name in roster for t in models.textures_of(msh.parse((pack / "meshes" / f"{name}.msh").read_bytes()))}
    for name, files in models.of_textures(pack / "Textures").items():
        if name.lower() not in used or notes.get(name.lower()) == "game":
            continue
        flat = pack.parent / f"{name}.tex"
        models.small(files, flat, int(notes.get(name.lower(), "0"), 0))
        index[flat.name.lower()] = flat
    return index


def prepare_review(
    pack: Path,
    *,
    family_paint: bool = False,
    lc: bool = False,
    lc_all: bool = False,
    ucs: bool = False,
    ucs_expansion: bool = False,
    ucs_fleet: bool = False,
    only: frozenset[str] | None = None,
) -> None:
    page = review.Review(pack.parent / "review")
    data = page.models.game.read(unit_models.PARAMETERS)
    if not data:
        raise par.FormatError("missing unit parameters")
    roster = expansion.BUILT if ucs_expansion else unit_ucs.BUILT if ucs else lunar.BUILT if lc_all else unit_lc.BUILT if lc else BUILT
    if ucs_fleet:
        roster = fleet.BUILT
        if only is None:
            only = frozenset(fleet.PENDING)
    if ucs_expansion and only is None:
        only = frozenset(expansion.PENDING)
    if lc_all:
        lc = True
        if only is None:
            only = frozenset(lunar.PENDING)
    index = review_index(pack, roster)
    baseline = None
    if lc or ucs:
        baseline = review_index(pack.parent / "broad" / "models", roster)
    elif family_paint:
        baseline = review_index(DRAFT / "models")
    labels = expansion.LABELS if ucs_expansion else unit_ucs.LABELS if ucs else lunar.LABELS if lc else {}
    refit = None
    if ucs_fleet:
        labels = fleet.LABELS
        prior = DRAFT / "ucs-refit" / "models"
        if prior.is_dir():
            refit = review_index(prior, fleet.REVISED)
    items = []
    previous = {item["id"]: item for item in page.items()}
    included = set()
    for role, names in unit_models.roster(par.parse(data)).items():
        for name, owners in sorted(names.items()):
            if name not in (FAMILY_PAINT if family_paint else roster):
                continue
            if only is not None and name not in only:
                continue
            included.add(name)
            kept = review_models.keep_model(name, index, page.at / "models")
            if not kept:
                raise msh.FormatError(f"missing {name}")
            new = {"1": str(kept.relative_to(page.at))}
            revising = refit is not None and name in fleet.REVISED
            compare = refit if revising else baseline
            if compare is not None:
                shared = review_models.keep_model(name, compare, page.at / "models")
                if not shared:
                    raise msh.FormatError("build the standard pack before comparing family paint")
                new = {"1": str(shared.relative_to(page.at)), "2": new["1"]}
            if name in previous and previous[name]["views"][0]["new"] == new:
                continue
            sides = sorted({owner.split("/")[0] for owner in owners})
            items.append(
                {
                    "id": name,
                    "name": name,
                    "about": labels.get(name, ", ".join(sorted(owners))),
                    "group": f"{'/'.join(sides)} {role}",
                    **(
                        {
                            "versions": [
                                {"id": "1", "label": "Approved" if name == "UCSU4L2" else "Previous", "old": True},
                                {"id": "2", "label": "Alternative" if name == "UCSU4L2" else "Revision"},
                            ]
                        }
                        if revising
                        else {
                            "versions": [
                                {"id": "1", "label": "A · Broad panels"},
                                {"id": "2", "label": "B · Deeper seams"},
                            ]
                            if lc or ucs
                            else [
                                {"id": "1", "label": "Shared paint", "old": True},
                                {"id": "2", "label": "Family paint"},
                            ]
                        }
                        if compare is not None
                        else {}
                    ),
                    "views": [{"id": "model", "kind": "model", "label": "In 3D", "original": review_models.GAME + name, "new": new}],
                }
            )
    if only is not None and (missing := only - included):
        raise msh.FormatError(f"outside this review: {', '.join(sorted(missing))}")
    if items and (wrong := page.add(items)):
        raise msh.FormatError(wrong)
    print(f"{len(items)} new comparisons in {page.at}")


def install(draft: Path, roster: tuple[str, ...], selected: frozenset[str]) -> Path:
    draft.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=draft) as tmp:
        pack = Path(tmp) / "models"
        build(game.ORIG, pack, family_models=selected, roster=roster)
        if models.check(False, pack):
            raise msh.FormatError("pack validation failed")
        target = draft / "models"
        if target.exists():
            backup = Path(tmp) / "previous"
            target.rename(backup)
            try:
                pack.rename(target)
            except OSError:
                backup.rename(target)
                raise
        else:
            pack.rename(target)
    return target


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=game.ORIG, help="game directory containing WDFiles")
    parser.add_argument("--review", action="store_true", help="also queue the models for tools/review.py")
    parser.add_argument("--review-only", type=Path, help="queue only mesh IDs from a whitespace-separated file")
    paint = parser.add_mutually_exclusive_group()
    paint.add_argument(
        "--family-paint",
        action="store_true",
        help="build the paint comparisons in a separate pack and review under paint/",
    )
    paint.add_argument("--combined", action="store_true", help="build all current unit designs together under combined/")
    paint.add_argument("--selected-paint", action="store_true", help="build the mix of shared and family paint under selected/")
    paint.add_argument("--ucs-fleet", action="store_true", help="build the UCS fleet, small mounts and revisions under ucs-fleet/")
    paint.add_argument("--ucs-expansion", action="store_true", help="build the UCS expansion with the approved study finishes and review only new models")
    paint.add_argument("--ucs", action="store_true", help="build both UCS study packs under ucs/")
    paint.add_argument("--lc", action="store_true", help="build both Lunar Corporation study packs under lc/")
    paint.add_argument("--lc-all", action="store_true", help="build the full LC roster and compare new designs under lc-all/")
    args = parser.parse_args()
    if args.combined and (args.review or args.review_only):
        parser.error("use the individual faction packs for review")
    draft, selected = DRAFT, frozenset[str]()
    if args.lc_all:
        draft, selected = DRAFT / "lc-all", lunar.DEEP.union(lunar.PENDING)
    elif args.ucs_fleet:
        draft, selected = DRAFT / "ucs-fleet", fleet.DEEP
    elif args.ucs_expansion:
        draft, selected = DRAFT / "ucs-expansion", expansion.DEEP
    elif args.ucs:
        draft, selected = DRAFT / "ucs", frozenset(unit_ucs.BUILT)
    elif args.lc:
        draft, selected = DRAFT / "lc", frozenset(unit_lc.BUILT)
    elif args.family_paint:
        draft, selected = DRAFT / "paint", frozenset(FAMILY_PAINT)
    elif args.selected_paint:
        draft, selected = DRAFT / "selected", SELECTED_PAINT
    try:
        only = None
        if args.review_only:
            only = frozenset(args.review_only.read_text().upper().split())
            if not only:
                raise msh.FormatError("empty review list")
        game.ORIG = args.root.resolve()
        roster = expansion.BUILT if args.ucs_expansion else unit_ucs.BUILT if args.ucs else lunar.BUILT if args.lc_all else unit_lc.BUILT if args.lc else BUILT
        if args.combined:
            draft = DRAFT / "combined"
            roster = tuple(dict.fromkeys(BUILT + lunar.BUILT + fleet.BUILT))
            selected = SELECTED_PAINT.union(lunar.DEEP, lunar.PENDING, fleet.DEEP)
        if args.ucs_fleet:
            roster = fleet.BUILT
        if args.lc_all:
            install(draft / "broad", roster, lunar.DEEP)
        elif args.lc or args.ucs:
            install(draft / "broad", roster, frozenset())
        target = install(draft, roster, selected)
        print(f"Local pack: {target}")
        if args.review or only is not None:
            prepare_review(
                target,
                family_paint=args.family_paint,
                lc=args.lc,
                lc_all=args.lc_all,
                ucs=args.ucs,
                ucs_expansion=args.ucs_expansion,
                ucs_fleet=args.ucs_fleet,
                only=only,
            )

    except (OSError, wd.FormatError, msh.FormatError, par.FormatError, tex.FormatError, pictures.Failed) as error:
        print(f"unit pack: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
