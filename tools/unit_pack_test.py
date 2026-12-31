#!/usr/bin/env python3
"""Unit remaster checks with synthetic geometry, parameters and paint."""

from __future__ import annotations

import math
import struct
import sys
from collections import Counter
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import msh  # noqa: E402
import par  # noqa: E402
import unit_ed  # noqa: E402
import unit_ed_air  # noqa: E402
import unit_ed_equipment  # noqa: E402
import unit_ed_field  # noqa: E402
import unit_ed_ground  # noqa: E402
import unit_ed_weapons  # noqa: E402
import unit_geometry as geo  # noqa: E402
import unit_lc  # noqa: E402
import unit_lc_roster as lunar  # noqa: E402
import unit_lc_weapons  # noqa: E402
import unit_models  # noqa: E402
import unit_pack  # noqa: E402
import unit_ucs  # noqa: E402
import unit_ucs_expansion as expansion  # noqa: E402
import unit_ucs_fleet as fleet  # noqa: E402


def roster() -> None:
    def entry(key: bytes, mesh: bytes, wreck: bytes = b"") -> par.Entry:
        return par.Entry(key, [], [], [0, mesh, *([0] * 10), wreck])

    params = par.Params(
        0,
        0,
        [
            par.Group(2, 1, [entry(b"A", b"Hull", b"scrap"), entry(b"B", b"HULL")]),
            par.Group(0, 5, [entry(b"SCRAP", b"WRECK")]),
        ],
    )
    found = unit_models.roster(params)
    assert found["hull"] == {"HULL": {"ED/A", "ED/B"}}
    assert found["wreck"] == {"WRECK": {"ED/A"}}


def tracks() -> None:
    # The running surface and outer edge must meet, with matching link spacing.
    for sign in (-1, 1):
        part = geo.Part(unit_ed.ATLAS)
        unit_ed.belt(part, sign, 100, 180, [(0, 0), (400, 0), (400, 80), (0, 80)])
        tread = [v for v in part.vertices if int(v.uv[0] * 4) + 4 * int(v.uv[1] * 4) == unit_ed.TRACK]
        assert len(tread) % 4 == 0
        for i in range(0, len(tread), 4):
            inside, shoe, fold, lip = tread[i : i + 4]
            assert shoe.position == fold.position
            assert sign * inside.position[1] < sign * lip.position[1] < sign * shoe.position[1]
            assert inside.uv[1] == shoe.uv[1] == fold.uv[1] == lip.uv[1]
        # A long run repeats the tile instead of stretching five shoes across it.
        ground = [v.position[0] for v in tread if v.normal[2] == -1 and abs(v.position[1]) == 0.18]
        assert min(ground) == 0 and max(ground) == 0.4
        assert all(0 < b - a < 0.16 for a, b in zip(ground, ground[1:]))


def ground_armour() -> None:
    def tile(v: msh.Vertex) -> int:
        return int(v.uv[0] * 4) + 4 * int(v.uv[1] * 4)

    for cannon in (unit_ed.cannon, unit_ed.heavy_cannon):
        turret, _ = cannon([(350, 0, 0)])
        assert all(tile(v) != unit_ed.VENT for v in turret.vertices if v.normal[2] > 0.5)
        front = [v.position for v in turret.vertices if v.position[0] > 0.15 and tile(v) == unit_ed.STEEL and v.normal[0] > 0.75]
        if cannon is unit_ed.cannon:
            assert max(abs(y) for _, y, _ in front) <= 0.056
        else:
            # The heavy gun's recoil axis sits 66 thousandths above the base.
            heights = [z for x, _, z in front if x > 0.2]
            assert abs((min(heights) + max(heights)) / 2 - 0.066) < 0.001

    # The circular top of each socket must meet the first mount and carry
    # the deck paint. A flat rectangular slab would fail the radius check.
    for name, x, y, z in (
        ("EDUMT1", -135, 69, 179),
        ("EDUMT2", -135, 69, 179),
        ("EDUHT1", -61, 0, 133),
        ("EDUHT2", -56, 0, 120),
        ("EDUMW1", -229, 0, 277),
        ("EDUMW2", -229, 0, 277),
    ):
        body, _ = unit_pack.parts(name, msh.Mesh(bytes(msh.HEADER - 8)))
        seat = [v for v in body.vertices if v.normal[2] == 1 and v.position[2] == z / 1000]
        radii = [math.hypot(a * 1000 - x, b * 1000 - y) for a, b, _ in (v.position for v in seat)]
        assert len(seat) >= 10 and max(radii) - min(radii) < 1e-5, name
        assert all(tile(v) == unit_ed.PAINT for v in seat), name
        if name.startswith(("EDUMT", "EDUHT")):
            assert any(v.position[2] == (z - 4) / 1000 and tile(v) == unit_ed.PAINT for v in body.vertices)

    for level in (1, 2):
        cab, _ = unit_ed.medium(level, atlas="EDWORN")
        glass = [v for v in cab.vertices if tile(v) == unit_ed.MESH]
        assert len(glass) == 4 * (level + 1)
        assert all(0.85 <= v.uv[1] <= 0.9 for v in glass)

    for level, axles in ((1, (-233, 156)), (2, (-241, -38, 163))):
        body, _ = unit_ed_ground.wheeled_carrier(level)
        for s in (-1, 1):
            wheels = [v.position for v in body.vertices if tile(v) == unit_ed.WHEEL and v.normal[1] * s > 0.99]
            assert len(wheels) == 10 * len(axles)
            for cx in axles:
                # Above each tyre there is a gap and a return to the inner tub.
                assert sum(abs(x * 1000 - cx) < 64 for x, _, _ in wheels) == 10
                lip = [y * s for v in body.vertices for x, y, z in [v.position] if abs(x * 1000 - cx) < 40 and z == 0.134 and v.normal[2] < -0.99]
                assert min(lip) < 0.140 < max(lip)
        # Both halves of each door meet at the middle of one texture tile.
        doors = [v for v in body.vertices if v.position[0] < -0.3 and tile(v) == unit_ed.DOOR]
        assert len(doors) == 16
        assert sum(math.isclose(v.uv[1], 0.125) for v in doors) == 8


def salvage_runners() -> None:
    # The skirts must follow the sloping returns, even when seen from underneath.
    hull, _ = unit_ed_field.salvage("EDRELIC")
    outer = [v.position for v in hull.vertices if abs(v.position[1]) >= 0.282]
    for x, _, z in outer:
        ramp = max(0, (-x - 0.354) / 0.072, (x - 0.353) / 0.073)
        assert z >= 0.098 * ramp - 1e-8, (x, z)
    for side in (-1, 1):
        for end in (-1, 1):
            tip = (end * 0.426, side * 0.282, 0.098)
            assert outer.count(tip) >= 5  # Belt, tread, bevel, side plate and end cap.


def rotors() -> None:
    # Each side must sample exactly one frame, including the transparent edges.
    for four, row in ((False, 0.0), (True, 0.25)):
        for reverse in (False, True):
            part = unit_ed_field.sweep(320, four, reverse)
            for side in (-1, 1):
                face = [v for v in part.vertices if v.normal[2] == side]
                assert len(face) == 4
                assert {v.uv for v in face} == {(u, v) for u in (0, 0.25) for v in (row, row + 0.25)}
                assert all((v.uv[1] == row) == ((v.position[1] < 0) != reverse) for v in face)


def airframes() -> None:
    def points(body: geo.Part, tile: int) -> list[geo.Vec]:
        return [v.position for v in body.vertices if int(v.uv[0] * 4) + 4 * int(v.uv[1] * 4) == tile]

    scout, rotor, stripe = unit_ed_air.parts("EDUA11", atlas="EDSCOUT")
    upgraded, blades, marks = unit_ed_air.parts("EDUA12", atlas="EDSCOUT")
    assert blades.vertices == rotor.vertices and marks.vertices == stripe.vertices
    # Only the low, flared housing changes. No wing-mounted weapons on the hull.
    original = {v.position for v in scout.vertices}
    upgrade = {v.position for v in upgraded.vertices}
    assert original < upgrade
    housing = upgrade - original
    assert all(-0.183 <= x <= -0.06 and abs(y) < 0.14 and 0.12 <= z <= 0.235 for x, y, z in housing)
    for side in (-1, 1):
        assert max(side * y for _, y, z in housing if z < 0.16) > max(side * y for _, y, z in housing if z > 0.2)
    bands = points(scout, unit_ed_field.DARK)
    glass = points(unit_ed_field.lifter("EDLIFT")[0], unit_ed_field.GLASS)
    assert max(z for _, _, z in glass) == 0.126
    for side in (-1, 1):
        # On each side the top of each stripe is closer to the cockpit.
        tail = [(x, z) for x, y, z in bands if -0.484 < x < -0.183 and y * side > 0.009 and z > 0.22]
        assert len(tail) == 5 * 3 * 4
        assert len({round(x - 0.68 * z, 5) for x, z in tail}) == 10
        # Glass returns past the brow on both wings and joins the sill.
        assert any(x < 0.27 and side * y > 0.14 for x, y, z in glass)
        assert glass.count((0.347, side * 0.127, 0.069)) == 2
        assert glass.count((0.310, side * 0.101, 0.126)) == 2


def helicopter_pairs() -> None:
    for name in ("EDUA21", "EDUA22", "EDUA31", "EDUA32"):
        parts = unit_ed_air.parts(name, atlas=unit_pack.FAMILY_PAINT[name])
        twin = name.startswith("EDUA3")
        for rotor in parts[1:-1]:
            assert rotor.texture == geo.Part("EDURotor").texture
            assert {abs(v.position[0]) for v in rotor.vertices} == {0.624 if twin else 0.5}
            assert {v.uv[1] for v in rotor.vertices} == ({0.25, 0.5} if twin else {0.0, 0.25})
        if not twin:
            team = [v.position for v in parts[-1].vertices]
            assert max(abs(y) for _, y, _ in team) == (0.249 if name == "EDUA22" else 0.018)
            if name == "EDUA22":
                assert (0.004, 0.0, 0.139) in team
            continue
        # The central housing follows the two rotor mounts on each variant.
        upgrade = name == "EDUA32"
        points = {v.position for v in parts[-1].vertices}
        assert ((-0.056, 0.078, 0.424) if upgrade else (0.033, 0.078, 0.383)) in points
        assert max(z for _, _, z in points) < (0.466 if upgrade else 0.423)
        if upgrade:
            assert max(abs(y) for x, y, z in points if x == -0.114 and z == 0.123) < 0.17
            for sign in (-1, 1):
                assert (0.310, 0.125 * sign, 0.185) in points
                assert (0.488, 0.107 * sign, 0.185) in points


def tandem_and_lift() -> None:
    for name in ("EDUA41", "EDUA42"):
        cabin, main, rear, team = unit_ed_air.parts(name, atlas="EDTANDEM")
        # The painted upper slope and the glass meet at the lower crease.
        glass = [v.position for v in cabin.vertices if int(v.uv[0] * 4) + 4 * int(v.uv[1] * 4) == unit_ed_field.GLASS]
        for side in (-1, 1):
            assert (0.385, side * 0.058, 0.054) in glass
            assert (0.376, side * 0.073, 0.113) in glass
        assert max(z for _, _, z in glass) == 0.119
        assert max(abs(v.position[1]) for v in cabin.vertices) == 0.379
        assert max(abs(v.position[1]) for v in team.vertices) == 0.141
        assert main.vertices == unit_ed_field.sweep(500, True).vertices
        assert rear.vertices == unit_ed_field.sweep(300, True).vertices

    carrier, outer, inner, tail, lift, _ = unit_ed_air.parts("EDUAS", atlas="EDSCOUT")
    # The intake throat sits behind the lip on both sides of the narrow nose.
    shell = {v.position for v in carrier.vertices}
    for side in (-1, 1):
        assert (0.144, 0.145 * side, 0.116) in shell
        assert (0.127, 0.145 * side, 0.116) in shell
    assert max(math.hypot(*v.position[:2]) for v in inner.vertices) < min(math.hypot(*v.position[:2]) for v in outer.vertices)
    # At the end of travel the inner node sits 0.199 tiles below the outer.
    assert max(v.position[2] for v in inner.vertices) - 0.199 > min(v.position[2] for v in outer.vertices)
    assert tail.vertices == unit_ed_field.sweep(300, True).vertices
    assert lift.vertices == unit_ed_field.sweep(600, True).vertices
    body, rotor, fins = unit_ed_air.parts("EDUOBS", atlas="EDSCOUT")
    assert rotor.vertices == unit_ed_field.sweep(312, True).vertices
    assert min(v.position[2] for v in body.vertices) >= 0.061
    assert max(v.position[0] for v in fins.vertices) < -0.29


def cruiser_roof() -> None:
    # At the review pin the roof spans the whole deckhouse between the towers.
    hull, _, _ = unit_ed_field.cruiser()
    panels = [v for v in hull.vertices if v.normal[2] > 0.98 and 0.21 < abs(v.position[1]) < 0.24 and 0.33 < v.position[2] < 0.42]
    assert len(panels) == 4
    for side in (-1, 1):
        aft, fore = sorted(v.position for v in panels if v.position[1] * side > 0)
        rise = (fore[2] - aft[2]) / (fore[0] - aft[0])
        assert 4.8 < math.degrees(math.atan(rise)) < 5.2
        assert 0.383 < aft[2] + (0.175 - aft[0]) * rise < 0.389


def construction_vehicle() -> None:
    _, _, head, slide, team = unit_ed_ground.parts("EDUBU1")
    roof = {v.position for v in team.vertices if v.normal[2] > 0.99}
    for sign in (-1, 1):
        assert (-0.317, sign * 0.146, 0.34) in roof and (0.033, sign * 0.061, 0.34) in roof
        assert any(sign * v.position[1] > 0.2 for v in team.vertices)

    # A transverse axle can have both ends outboard yet block the centre.
    # Each triangle must lie entirely on one strap or on one cutting blade.
    for a, b, c, _ in struct.iter_unpack("<4H", head.faces):
        points = [head.vertices[i].position for i in (a, b, c)]
        assert any(all(sign * y > 0.23 for _, y, _ in points) or all(sign * (0.964 * x + 0.267 * z) > 0.24 for x, _, z in points) for sign in (-1, 1))
    # At frame 106 a longer rear wedge reaches the trailing blade.
    assert min(v.position[0] for v in slide.vertices) >= -0.305


def closed_surface(part: geo.Part) -> None:
    # Weld UV seams by position, including the shoulders of drill teeth.
    edges = Counter()
    for a, b, c, _ in struct.iter_unpack("<4H", part.faces):
        p, q, r = (part.vertices[i].position for i in (a, b, c))
        edges.update([(p, q), (q, r), (r, p)])
    assert edges and all(count == edges[b, a] == 1 for (a, b), count in edges.items())


def drill_surfaces() -> None:
    for twin in (False, True):
        for drill in unit_ed_ground.miner(twin)[1:-2]:
            closed_surface(drill)
    spindle = unit_ucs.minelayer()[1]
    closed_surface(spindle)
    # The rig rotates +X downwards and lowers the pivot to z = 0.056.
    tip = max(v.position[0] for v in spindle.vertices)
    assert tip > 0.056
    assert all(math.hypot(y, z) < 0.006 for x, y, z in (v.position for v in spindle.vertices) if x == tip)


def openings() -> None:
    # An aperture needs both a clear lip and a visible internal wall. A
    # dark decal or a closed cylinder at the same depth must fail.
    def check(part: geo.Part, lip: float, y: float, z: float, sign: int, depth: float) -> None:
        inside = []
        for v in part.vertices:
            x, u, h = v.position
            distance = sign * (lip - x)
            radial = math.hypot(u - y, h - z)
            if abs(distance) < 1e-6:
                assert radial > 0.009
            if radial < 0.065 and (u - y) * v.normal[1] + (h - z) * v.normal[2] < -0.008:
                inside.append(distance)
        assert any(abs(d) < 1e-6 for d in inside)
        assert any(abs(d - depth) < 1e-6 for d in inside)
        for a, b, c, _ in struct.iter_unpack("<4H", part.faces):
            points = [part.vertices[i].position for i in (a, b, c)]
            if all(abs(x - lip) < 1e-6 for x, _, _ in points):
                # The projected triangle must leave the centre outside.
                area = [(u - y) * (w - z) - (v - z) * (t - y) for (_, u, v), (_, t, w) in zip(points, points[1:] + points[:1])]
                assert min(area) < 0 < max(area)

    pod = geo.Part("EDARMS")
    unit_ed_weapons.pod(pod, 94, 0, 31, 189, 31, 31, [(0, 31)])
    check(pod, 0.094, 0, 0.031, 1, 0.0078)
    check(pod, -0.095, 0, 0.031, -1, 0.0108)
    check(unit_lc.launcher()[1], 0.167, 0, 0.031, 1, 0.0047)
    check(unit_lc.chaingun()[1], 0.2383, -0.066, 0.023, 1, 0.004)
    check(lunar.parts("LCCSR1")[1], -0.115, 0, 0.018, -1, 0.009)
    check(lunar.parts("LCWAA1")[0], 0.211, 0, -0.060, 1, 0.048)
    check(lunar.parts("LCWAC1")[0], 0.196, 0.074, -0.008, 1, 0.027)
    check(unit_ucs.parts("UCSWTCH1")[1], 0.200, 0, 0, 1, 0.015)
    twin_120 = unit_ucs.parts("UCSWBHC1")[1]
    for y in (-0.128, -0.331):
        check(twin_120, 0.279, y, 0.026, 1, 0.04)
    launcher = unit_ucs.parts("UCSWTSR3")[1]
    for y in (-0.294, 0.294):
        for offset in (-0.03174, 0.03174):
            for z in (0.001, 0.063):
                check(launcher, 0.126, y + offset, z, 1, 0.011)
    for side in (-1, 1):
        check(lunar.parts("LCUTD")[0], -0.413, side * 0.129, 0.218, -1, 0.028)
    twin = lunar.parts("LCWAC2")[0]
    check(twin, 0.196, 0.023, 0.001, 1, 0.027)
    check(twin, 0.196, -0.031, 0.016, 1, 0.027)
    for raised in (False, True):
        for twin in (False, True):
            base, shaft = geo.Part("EDION"), geo.Part("EDION")
            unit_ed_weapons.ion(base, shaft, (340, 0, 156), True, twin, raised)
            check(base, 0.1993 if raised else 0.3233, 0, 0.218 if raised else 0.139, 1, 0.054)
            if not raised:
                contact = [v.position[0] for v in base.vertices if v.position[2] == 0]
                assert min(contact) < 0 < max(contact)
            assert len([v for v in shaft.vertices if v.uv == shaft.tile_uv(8, (0, 0))]) == 1 + twin
    _, wreck = unit_ed_weapons.wreck("NEXEDWHI")
    assert sum(v.uv == wreck.tile_uv(8, (0, 0)) for v in wreck.vertices) == 1


def surface_depths(part: geo.Part, point: geo.Vec, axis: int) -> list[float]:
    """Intersect a line through point parallel to axis with the mesh."""
    i, j = (axis + 1) % 3, (axis + 2) % 3
    hits = []
    for a, b, c, _ in struct.iter_unpack("<4H", part.faces):
        origin = part.vertices[a].position
        u, v = (geo.sub(part.vertices[k].position, origin) for k in (b, c))
        area = u[i] * v[j] - u[j] * v[i]
        if abs(area) < 1e-12:
            continue
        x, y = point[i] - origin[i], point[j] - origin[j]
        s, t = (x * v[j] - y * v[i]) / area, (y * u[i] - x * u[j]) / area
        if min(s, t, 1 - s - t) >= -1e-8:
            hits.append(origin[axis] + s * u[axis] + t * v[axis])
    return hits


def heavy_spacing() -> None:
    # Original Fat Girl profile from the overhead review pin out to the pod roof.
    for name in ("LCUFG1", "LCUFG2", "LCUFG3"):
        hull = lunar.parts(name)[0]
        for side in (-1, 1):
            for y, height in ((0.1126, 0.229), (0.14, 0.259), (0.18, 0.323)):
                top = max(surface_depths(hull, (0.1887, side * y, 0), 2))
                assert abs(top - height) < 0.003, (name, side, y, top)


def exhausts() -> None:
    # Trace the centre of every luminous strip from directly astern.
    # The transport carries its lights on a translated node.
    for name, count in (("LCUBO1", 1), ("LCUBO2", 1), ("LCUUT", 3), ("LCUAS", 3)):
        hull, *parts = lunar.parts(name)
        (light,) = [p for p in parts if p.texture == geo.Part("LCLD").texture]
        assert len(light.vertices) == count * 4
        for i in range(0, count * 4, 4):
            quad = light.vertices[i : i + 4]
            assert all(v.normal[0] < 0 for v in quad)
            x, y, z = (sum(coords) / 4 for coords in zip(*(v.position for v in quad)))
            if name == "LCUUT":
                x -= 0.0177934
                z -= 0.2597412
            hits = surface_depths(hull, (x, y, z), 0)
            assert hits and 0 < min(hits) - x < 0.04, (name, i, hits, x)


def sonic_materials() -> None:
    names = [name for name, label in lunar.LABELS.items() if "Sonic Cannon" in label]
    assert len(names) == 10
    rig = msh.Mesh(bytes(msh.HEADER - 8))
    reference = geo.Part("LCCHIMEB").texture
    for name in names:
        parts = unit_pack.parts(name, rig, family_paint=True)
        assert all(p.texture == reference for p in parts), name
        faces = {(int(v.uv[0] * 4) + 4 * int(v.uv[1] * 4), v.normal[2] > 0) for p in parts for v in p.vertices}
        assert {(12, True), (12, False)} <= faces, name
        assert any(tile == 14 for tile, _ in faces), name


def sonic_symmetry() -> None:
    # In the plane of the emitter, a third turn maps every painted
    # corner to the same material, even on the underside.
    p = geo.Part(unit_lc_weapons.SONIC)
    axis, across = (0.8, 0, -0.6), (0, 1, 0)
    normal = geo.cross(axis, across)
    unit_lc_weapons.resonator(p, (0, 0, 0), axis, across, 125)

    def corners(turn: float) -> Counter[tuple[int, int, int, int]]:
        c, s = math.cos(turn), math.sin(turn)
        result = Counter()
        for v in p.vertices:
            u, w, h = (geo.dot(v.position, d) for d in (axis, across, normal))
            tile = int(v.uv[0] * 4) + 4 * int(v.uv[1] * 4)
            result[round((u * c - w * s) * 1e6), round((u * s + w * c) * 1e6), round(h * 1e6), tile] += 1
        return result

    assert corners(0) == corners(math.tau / 3)
    assert {h for _, _, h, tile in corners(0) if tile == 14} == {-4000, 4000}


def lunar_study() -> None:
    assert len(set(lunar.BUILT)) == len(lunar.BUILT) == 100
    assert lunar.DEEP <= set(unit_lc.BUILT)
    assert set(lunar.SHARED) <= set(unit_pack.BUILT)
    assert set(unit_lc.STUDY) == set(unit_lc.BUILT)
    for name in unit_lc.HULLS:
        hull, markings = unit_lc.parts(name)
        assert markings.texture == geo.Part("SideColor", 1).texture
        if name in unit_lc.MOONS:
            # Keep the slot between the fork tips open.
            front = max(v.position[0] for v in hull.vertices)
            assert all(abs(v.position[1]) > 0.05 for v in hull.vertices if v.position[0] > front - 0.14)
    assert len(unit_lc.moon_wreck()) == 1
    support = unit_lc.regenerator()[0]
    assert max(v.position[2] for v in support.vertices) < 0
    # The gouger carries both opposing scrapers on one rotating armature.
    _, tool, _ = lunar.parts("LCUTD")
    for end in (-1, 1):
        across = [v.position[1] for v in tool.vertices if v.position[0] * end > 0.125 and v.position[2] < -0.11]
        assert min(across) < -0.25 and max(across) > 0.25
    # The heavy aircraft launcher opens its inboard tubes on upgrade.
    for level, count in ((1, 2), (2, 4)):
        pod = lunar.parts(f"LCWAMR{level}")[0]
        bores = [v for v in pod.vertices if v.position[0] > 0.16 and int(v.uv[0] * 4) + 4 * int(v.uv[1] * 4) == 11]
        assert len(bores) == 8 * count


def attachments() -> None:
    # The installed drill's pivot is 35 thousandths to one side.
    head = unit_ed_ground.miner(False)[1]
    ys = [v.position[1] + 0.035 for v in head.vertices]
    assert abs(min(ys) + max(ys)) < 1e-6
    _, _, rim = unit_ed_ground.stealth()
    assert rim.texture == b"Textures\\UCSBSHN.tex" and rim.vertices
    # At maximum travel the moving stem must still overlap the post.
    _, left, pad, right, other = unit_ed_equipment.grapple()
    for post, jaw in ((left, pad), (right, other)):
        assert max(v.position[2] for v in jaw.vertices) - 0.118 > min(v.position[2] for v in post.vertices)
        assert min(v.position[2] for v in jaw.vertices if abs(v.position[1]) < 0.03) > -0.23


def ucs_revisions() -> None:
    # Both outer feet share one node. No face may bridge their channel.
    _, runners, foot, _ = unit_ucs.grizzly()
    inner = min(abs(v.position[1]) for v in runners.vertices)
    assert max(math.hypot(*v.position[:2]) for v in foot.vertices) < inner
    for a, b, c, _ in struct.iter_unpack("<4H", runners.faces):
        ys = [runners.vertices[i].position[1] for i in (a, b, c)]
        assert min(ys) > 0 or max(ys) < 0
    for side in (-1, 1):
        assert min(v.position[2] for v in runners.vertices if side * v.position[1] > 0) == -0.062

    # Check both cheeks through the nose section at the Gargoyle review pin.
    skin = geo.Part("UAERO")
    unit_ucs.gargoyle_skin(skin)
    closed_surface(skin)
    for side in (-1, 1):
        hits = surface_depths(skin, (0.1648, side * 0.0732, 0), 2)
        assert min(hits) < 0.1461 < max(hits)

    # The light plasma prow tapers continuously into its centre tip.
    prow = unit_ucs.plasma_gun(False)[0]
    for x in (0.10, 0.15, 0.20):
        top = max(surface_depths(prow, (x, 0, 0), 2))
        assert abs(top - (0.009 + (0.240 - x) * 0.151 / 0.178)) < 0.002
    # Keep the high rear shoulder of the grenade deck and the slope beside the pod.
    deck = unit_ucs.grenades()[0]
    assert max(surface_depths(deck, (-0.06, 0.09, 0), 2)) > 0.15
    assert max(surface_depths(deck, (0.12, 0.09, 0), 2)) < 0.09
    radiator = unit_ucs.rockets(True)[0]
    assert max(surface_depths(radiator, (0, 0.025, 0), 2)) > 0.185
    assert max(surface_depths(radiator, (0, 0.108, 0), 2)) < 0.165
    nose, _, stripe = unit_ucs.rockets(False)
    assert not surface_depths(stripe, (0.295, 0, 0), 2)
    assert max(surface_depths(nose, (0.295, 0, 0), 2)) > 0.080


def ucs_expansion() -> None:
    assert not set(expansion.PENDING).intersection(unit_ucs.BUILT)
    assert set(expansion.BUILT) == set(expansion.LABELS)
    assert set(expansion.BUILT) - expansion.DEEP == {"UCSUML1", "UCSUML2", "UCSUML3"}
    mounted = {k for assembly in expansion.ASSEMBLIES for k in assembly.split("+")}
    assert set(expansion.PENDING) - mounted == {"UCSUMI2"}
    assert mounted - set(expansion.BUILT) == {"UCSWSMR1", "UCSWSMR2"}
    for level in (2, 3):
        skin = geo.Part("UAERO")
        unit_ucs.gargoyle_skin(skin, level)
        closed_surface(skin)
        body, outer, centre, _ = unit_ucs.grizzly(level)
        # The centre foot needs a real opening through both ends at the
        # two review pins. The cheek armour must remain on either side.
        for lateral, height in ((0.029, 0.2163), (-0.0214, 0.1858)):
            assert not surface_depths(body, (0, lateral, height), 0)
            assert surface_depths(body, (0, 0.16, height), 0)
        assert max(abs(v.position[1]) for v in centre.vertices) < min(abs(v.position[1]) for v in outer.vertices)
        for a, b, c, _ in struct.iter_unpack("<4H", outer.faces):
            ys = [outer.vertices[i].position[1] for i in (a, b, c)]
            assert min(ys) > 0 or max(ys) < 0
    # The vane precedes the two cutters on the second Minelayer.
    _, vane, spindles, _ = expansion.parts("UCSUMI2")
    closed_surface(spindles)
    tips = [v.position[1:] for v in spindles.vertices if v.position[0] > 0.077]
    for axis in (0, -0.179):
        assert any(math.hypot(y - axis, z) < 0.006 for y, z in tips)
    assert max(v.position[0] for v in vane.vertices) < 0.075

    for name in ("UCSUA21", "UCSUA22", "UCSUA31", "UCSUA32"):
        _, hull, lights = expansion.parts(name)
        for sign in (-1, 1):
            plane = [v.position for v in lights.vertices if v.position[1] * sign > 0]
            assert len(plane) == 4
            x, y, z = (sum(a) / 4 for a in zip(*plane))
            # Light sits inside the nozzle. The lip must project farther aft.
            assert min(surface_depths(hull, (x, y, z), 0)) > x
            for dy in (-0.047, 0.047):
                assert min(surface_depths(hull, (x, y + dy, z), 0)) < x
    for twin in (False, True):
        cover = expansion.cannon(twin)[0]
        for y in (-0.191, 0.182) if twin else (0.107,):
            assert min(surface_depths(cover, (-0.04, y, 0), 2)) > 0.101
    for name, y, w in (("UCSWAMR1", -0.214, 0.047), ("UCSWASR1", -0.179, 0.041)):
        pod = expansion.parts(name)[0]
        for z in (0.001 - w / 2, 0.001 + w / 2):
            inner = max(surface_depths(pod, (0, y + w / 2, z), 0))
            outer = max(surface_depths(pod, (0, y - w / 2, z), 0))
            assert inner > outer + 0.008


def ucs_fleet() -> None:
    assert set(fleet.BUILT) == set(fleet.LABELS)
    assert not set(fleet.NEW_LABELS).intersection(expansion.BUILT)
    mounted = {k for design in fleet.ASSEMBLIES for k in design.split("+")}
    assert mounted <= set(fleet.BUILT)
    assert set(fleet.PENDING) - mounted == {"UCSUSM1", "UCSUSM2"}
    for level in (2, 3):
        shoe = unit_ucs.grizzly(level)[1]
        assert all(int(v.uv[0] * 4) + 4 * int(v.uv[1] * 4) != unit_ucs.VENT for v in shoe.vertices)
    for upgrade in (False, True):
        ship = expansion.shark(upgrade)[0]
        # A line outside the old bridge walls must hit the sloping cheek.
        height = max(surface_depths(ship, (-0.25, 0.10 * (1.2 if upgrade else 1), 0), 2))
        assert 0.11 < height < 0.201
        cover = expansion.cannon(upgrade)[0]
        inner, outer = (0.117, 0.255) if upgrade else (0.047, 0.175)
        assert max(surface_depths(cover, (-0.04, inner, 0), 2)) > max(surface_depths(cover, (-0.04, outer, 0), 2)) + 0.010
        assert surface_depths(cover, (0.064, inner, 0), 2)
        assert not surface_depths(cover, (0.064, outer, 0), 2)
        pods = fleet.heavy_rockets(upgrade)[2:]
        assert len(pods) == 1 + int(upgrade)
        for pod in pods:
            for y, z in ((-0.051, -0.040), (0.051, -0.040), (0, 0.044)):
                axis = z if upgrade else z + 0.014
                centre = max(surface_depths(pod, (0, y, axis), 0))
                lip = max(surface_depths(pod, (0, y + 0.032, axis), 0))
                assert lip > centre + 0.007
    # No spindle on the inboard face at the heavy plasma review pin.
    assert not surface_depths(expansion.heavy_plasma(True)[0], (0, 0.0254, 0.1664), 0)


def ucs_study() -> None:
    assert set(unit_ucs.BUILT) == set(unit_ucs.LABELS)
    assert all(set(design.split("+")) <= set(unit_ucs.BUILT) for design in unit_ucs.ASSEMBLIES)
    for name in unit_ucs.BUILT:
        parts = unit_ucs.parts(name)
        fixed = name in ("UCSUSL1", "UCSUHL1", "UCSWACH1", "NEXUCSUSL1")
        assert sum(p.texture == geo.Part("SideColor").texture for p in parts) == int(not fixed), name
    assert unit_ucs.parts("UCSUA11")[2].texture == geo.Part("UCSEN").texture
    assert len(unit_ucs.parts("UCSUML1")) == 10
    # A vertical ray through the centre of either tilted muzzle must
    # reach the recessed back plate before it touches anything.
    tubes = unit_ucs.parts("UCSWTSG1")[1]
    for y in (0.019, -0.120):
        z = max(surface_depths(tubes, (0.068, y, 0), 2))
        assert 0.085 < z < 0.093


def meshes() -> None:
    assert unit_pack.SELECTED_PAINT <= unit_pack.FAMILY_PAINT.keys() <= set(unit_pack.BUILT)
    # No source vertices. The only dimensions taken from the rig are muzzle slots.
    header = bytearray(msh.HEADER - 8)
    for i, y in enumerate((-12, 12, -45, 45)):
        struct.pack_into("<3h", header, msh.header_at(0x1E0) + 8 * (4 + i), 90, y, 0)
    rig = msh.Mesh(bytes(header))
    base = msh.Node(0, b"", msh.NODE_CHILD, b"", [b"", b"", bytes(12), b""], 1, bytes(12), 0, 0)
    for name in unit_pack.BUILT + lunar.CUSTOM + fleet.BUILT:
        parts = unit_pack.parts(name, rig)
        trial = unit_pack.parts(name, rig, family_paint=True)
        for normal, painted in zip(parts, trial, strict=True):
            assert normal.faces == painted.faces
            if name in lunar.CUSTOM + fleet.BUILT and normal.grid > 1:
                assert painted.texture == normal.texture.removesuffix(b".tex") + b"B.tex"
                assert normal.vertices == painted.vertices
            elif name not in unit_pack.FAMILY_PAINT or normal.grid == 1:
                assert normal.texture == painted.texture and normal.vertices == painted.vertices
            else:
                assert painted.texture == geo.Part(unit_pack.FAMILY_PAINT[name]).texture
            for before, after in zip(normal.vertices, painted.vertices, strict=True):
                assert before.position == after.position and before.normal == after.normal
                assert all(0 <= u <= 1 for u in after.uv)
        for part in parts:
            node = part.node(base)
            assert node.arrays[1:] == base.arrays[1:] and node.flags == base.flags
            for i in range(node.vertices):
                v = node.vertex(i)
                assert all(0 <= u <= 1 for u in v.uv)
                assert abs(math.hypot(*v.normal) - 1) < 1e-6
            for a, b, c, flags in node.faces():
                assert flags in (1, 3) and max(a, b, c) < node.vertices
                p, q, r = (node.vertex(i).position for i in (a, b, c))
                normal = geo.cross(geo.sub(r, p), geo.sub(q, p))
                assert geo.dot(normal, node.vertex(a).normal) > 0, (name, a, b, c)
        if name.startswith(("EDWSL", "EDCSL", "EDWHL", "EDCHL")):
            # A closed emitter at every firing slot, including all four on HL3.
            count = 4 if name.endswith("HL3") else int(name[-1])
            ends = [v.position for v in parts[1].vertices if v.normal[0] > 0.999 and v.position[0] == 90 / 256]
            assert len(ends) == 8 * count
            for y in (-12, 12, -45, 45)[:count]:
                assert sum(abs(math.hypot(t - y / 256, z) - 0.008) < 1e-6 for _, t, z in ends) == 8
        if name in unit_pack.GUNS:
            tips = parts[1].vertices
            for y in [-12, 12][: int(name[-1])]:
                assert any(
                    abs(v.position[0] - 90 / 256) < 1e-6 and abs(v.position[1] - y / 256 - (0.023 if name.startswith("EDWHC") else 0.016)) < 1e-6 for v in tips
                )


if __name__ == "__main__":
    roster()
    tracks()
    ground_armour()
    salvage_runners()
    rotors()
    airframes()
    helicopter_pairs()
    tandem_and_lift()
    cruiser_roof()
    construction_vehicle()
    drill_surfaces()
    openings()
    exhausts()
    attachments()
    heavy_spacing()
    sonic_materials()
    sonic_symmetry()
    lunar_study()
    ucs_study()
    ucs_revisions()
    ucs_expansion()
    ucs_fleet()
    meshes()
    print("unit pack: ok")
