"""ED tracked vehicles. Dimensions and fittings are laid out from the six-view sheets.
The turret is a separate mesh. Its barrel node works in recoil-local coordinates.
"""

from __future__ import annotations

import math
import struct

from unit_geometry import Part, Vec, rect, rod

PAINT, PLATE, DOOR, DARK, VENT, RIBS, HATCH, STEEL, WHEEL, DRIVE, TRACK, SUSPENSION, BLADE, STRIPE, MESH, BIN = range(16)
ATLAS = "EDTRACK"


def belt(body: Part, sign: int, inner: int, outer: int, edge: list[tuple[int, int]]) -> None:
    """Wrap the five-link tread tile around a counterclockwise track profile.

    The outboard ends of the links turn in towards the wheel well. Offset
    neighbouring edges to their intersection so the lip meets at each bend.
    """
    inward = []
    for i, (x, z) in enumerate(edge):
        a, b = edge[(i + 1) % len(edge)]
        length = math.hypot(a - x, b - z)
        inward.append(((z - b) / length, (a - x) / length))
    rim = []
    for i, (x, z) in enumerate(edge):
        dx, dz = inward[i - 1]
        nx, nz = inward[i]
        scale = 10 / (1 + dx * nx + dz * nz)
        rim.append((x + scale * (dx + nx), z + scale * (dz + nz)))

    # The tread's hinge strip faces out. The pins must line up with the shoes
    # across the full width of the track, including the sloped end runs.
    for i, (x, z) in enumerate(edge):
        j = (i + 1) % len(edge)
        a, b = edge[j]
        dx, dz = inward[i]
        length = math.hypot(a - x, b - z)
        sections = max(1, round(length / 132))
        span = min(5, max(1, round(length / sections / 26))) / 5
        r, h = rim[i]
        dr, dh = rim[j][0] - r, rim[j][1] - h
        # Mirror alternating tiles along the run so neighbours can share a
        # vertex pair. Keep separate normals at the fold onto the outer lip.
        surface = (-dx, 0, -dz)
        side = (dx / math.sqrt(5), 2 * sign / math.sqrt(5), dz / math.sqrt(5))
        first = len(body.vertices)
        for k in range(sections + 1):
            t = k / sections
            v = span if k % 2 else 0
            px, pz = x + t * (a - x), z + t * (b - z)
            corner = (px, sign * outer, pz)
            lip = (r + t * dr, sign * (outer - 5), h + t * dh)
            body.vertex(TRACK, (px, sign * inner, pz), surface, (0, v))
            body.vertex(TRACK, corner, surface, (1, v))
            body.vertex(TRACK, corner, side, (0.94, v))
            body.vertex(TRACK, lip, side, (0.57, v))
            if k:
                for offset, normal in ((0, surface), (2, side)):
                    base = first + 4 * (k - 1) + offset
                    lo, hi = (base + 1, base) if sign > 0 else (base, base + 1)
                    flags = 3 if normal[2] > 0.5 else 1
                    body.faces += struct.pack("<8H", lo, hi, hi + 4, flags, lo, hi + 4, lo + 4, flags)
    left = min(x for x, z in edge)
    width = max(x for x, z in edge) - left
    height = max(z for x, z in edge)
    for y, d, ring in ((inner, -sign, edge), (outer - 5, sign, rim)):
        body.face(
            DARK, [(x, y * sign, z) for x, z in ring], (0, d, 0), [((x - left) / width, 1 - z / height) for x, z in ring]
        )


def running_gear(body: Part, sign: int) -> None:
    # Six road wheels and two raised sprockets inside the steel belt.
    belt(body, sign, 98, 176, [(-305, 79), (-294, 46), (-220, 0), (224, 0), (307, 45), (325, 79)])
    for x in (-187, -113, -39, 35, 109, 183):
        body.disc(WHEEL, (x, sign * 172, 40), 30, 1, sign, 8)
    for x in (-245, 254):
        body.disc(DRIVE, (x, sign * 172, 50), 19, 1, sign, 8)


def light(level: int) -> tuple[Part, Part]:
    body, markings = Part(ATLAS), Part("SideColor", 1)

    # Low wedge, straight rear engine bay and a separate lower tub.
    def section(rear: int, front: int, width: int, z: int) -> list[Vec]:
        return [(rear, -width, z), (front, -width, z), (front, width, z), (rear, width, z)]

    deck = 131 if level == 1 else 118
    body.loft(section(-245, 245, 99, 22), section(-301, 337, 111, 75), [DARK, STEEL, DARK, VENT], DARK, DARK)
    body.loft(section(-310, 347, 178, 71), section(-305, 184, 175, deck), [PLATE, PAINT, PLATE, VENT], PAINT)
    for s in (-1, 1):
        running_gear(body, s)
        for i in range(5):
            x = -304 + 99 * i
            body.face(
                BIN if i == 0 else PLATE,
                [(x, s * 180, 73), (x + 97, s * 180, 73), (x + 97, s * 177, deck), (x, s * 177, deck)],
                (0, s, 0),
            )
        body.deck(PLATE, -295, 181, 119 * s, 174 * s, deck + 1)
        markings.deck(0, -209, 166, 122 * s, 170 * s, deck + 2)
        body.deck(VENT, -295, -224, 10 * s, 110 * s, deck + 1)
        body.deck(DOOR, 95, 175, 8 * s, 106 * s, deck + 1)

        # inset radiator slats on the glacis
        def slope(x: int, y: int, sign: int = s) -> Vec:
            return (x, y * sign, deck + 1 - (x - 184) * (deck - 71) / 163)

        body.face(RIBS, [slope(314, 18), slope(314, 102), slope(199, 102), slope(199, 18)], (1, 0, 1))
        body.face(VENT, [slope(307, 117), slope(307, 158), slope(213, 158), slope(213, 117)], (1, 0, 1))
        if level >= 2:
            # Outboard applique plates with a steel return at either end.
            def skirt(y: int, z: int, side: int = s) -> list[Vec]:
                lo, hi = sorted((171 * side, y * side))
                return [(-296, lo, z), (-66, lo, z), (-66, hi, z), (-296, hi, z)]

            body.loft(skirt(197, 76), skirt(186, 154), [BLADE, STEEL, BLADE, STEEL], STEEL)
    body.box(-148, 52, -78, 84, deck - 1, deck + 8, DARK, STEEL)
    if level >= 2:
        body.loft(section(-348, -297, 114, 105), section(-310, -265, 110, 161), [STEEL, DARK, STEEL, BLADE], STEEL, DARK)
    if level >= 3:
        body.loft(section(361, 382, 169, 16), section(316, 335, 166, 116), [STEEL, BLADE, STEEL, DARK], STEEL, DARK)
        for s in (-1, 1):
            for y in (86 * s, 103 * s):
                body.face(
                    STEEL, [(283, y, 48), (357, y, 48), (348, y, 76), (283, y, 76)], (0, s if abs(y) == 103 else -s, 0)
                )
            body.deck(DARK, 283, 348, 86 * s, 103 * s, 76)
    return body, markings


def bearing(body: Part, x: int, y: int, deck: int, top: int, r: int) -> None:
    """A low painted seat, with the recessed shaft hidden by the mounted gun."""
    shoulder = min(5, top - deck - 1)
    rod(body, (x, y, deck - 1), (x, y, deck + shoulder), r, PAINT, r - 6, 12, PAINT)
    rod(body, (x, y, deck + shoulder), (x, y, top), r * 0.62, PAINT, r * 0.55, 10, PAINT)


def twin_turret(p: Part) -> None:
    """The roof narrows abruptly just in front of the two barrel roots."""
    bottom: list[Vec] = [(-192, -134, 18), (112, -168, 6), (192, -56, 17), (192, 56, 17), (112, 168, 6), (-192, 134, 18)]
    upper: list[Vec] = [(-184, -106, 59), (99, -132, 65), (167, -44, 60), (167, 44, 60), (99, 132, 65), (-184, 106, 59)]
    # Keep the lower lip and the top armour separate from the recoil node.
    lip = [(x * 0.986, y * 0.984, z + 6) for x, y, z in bottom]
    p.loft(bottom, lip, [DARK] * 6, None, DARK)
    p.loft(lip, upper, [RIBS, PLATE, PAINT, PLATE, RIBS, BIN], None)
    p.loft(upper, [(x * 0.964, y * 0.939, 67) for x, y, _ in upper], [PAINT] * 6, PAINT)
    rod(p, (0, 0, 0), (0, 0, 24), 54, PAINT, 65, 12)
    p.disc(DARK, (0, 0, 0), 54, 2, -1, 12)
    for side in (-1, 1):
        p.deck(PLATE, -159, -64, side * 9, side * 93, 68)
        p.deck(DOOR, -48, 34, side * 12, side * 94, 68)
        p.box(47, 58, side * 25, side * 62, 67, 70, STEEL, PLATE)
        p.deck(PLATE, -62, -51, side * 16, side * 86, 68)
    p.deck(RIBS, 72, 132, -40, 40, 68)


def turret(part: Part, *, service_cover: bool = False) -> None:
    def ring(z: int, inset: int) -> list[Vec]:
        return [
            (-187 + inset, -115 + inset, z),
            (74, -166 + inset, z),
            (180 - inset, -79, z),
            (180 - inset, 79, z),
            (74, 166 - inset, z),
            (-187 + inset, 115 - inset, z),
        ]

    if service_cover:
        # The two cheeks meet the narrow mantlet at different angles.
        foot: list[Vec] = [(-191, -134, 18), (64, -168, 6), (192, -56, 18), (192, 56, 18), (113, 168, 6), (-191, 134, 18)]
        rim: list[Vec] = [(-184, -111, 60), (53, -138, 64), (171, -45, 59), (171, 45, 59), (101, 138, 62), (-184, 111, 60)]
        part.loft(foot, rim, [RIBS, PLATE, STEEL, PLATE, RIBS, BIN], None, DARK)
        part.loft(rim, [(x * 0.97, y * 0.95, 66) for x, y, _ in rim], [PLATE] * 6, PAINT)
        rod(part, (0, 0, 0), (0, 0, 23), 47, PAINT, 57, 10)
        part.disc(DARK, (0, 0, 0), 47, 2, -1, 10)
    else:
        part.loft(ring(0, 0), ring(60, 19), [RIBS, PLATE, STEEL, PLATE, RIBS, VENT], None, DARK)
        part.loft(ring(60, 19), ring(66, 28), [PLATE] * 6, PAINT)
    part.box(-142, -82, -84, 84, 65, 75, DARK, BIN)
    part.box(-58, 37, -91, 4, 65, 74, STEEL, HATCH)
    part.deck(DOOR, -53, 32, 30, 83, 67)
    if service_cover:
        # Short armoured seam in front of the commander's hatch.
        part.deck(PLATE, 48, 111, -71, 72, 67)
        part.box(56, 69, -49, 50, 67, 71, STEEL, PAINT)
    else:
        part.deck(VENT, 53, 89, -64, 66, 67)


def guns(part: Part, muzzles: list[Vec], heavy_bore: bool = False, *, banded: bool = False) -> None:
    count = 10 if heavy_bore else 6
    # The dedicated gun sheet uses row three for unwrapped jackets and muzzle collars.
    jacket, collar = ((9 if heavy_bore else 8), 10) if banded else (PAINT, DARK)
    bore = 23 if heavy_bore else 16
    tube = 16 if heavy_bore else 12
    for x, y, z in muzzles:
        # Share the ring vertices around each turned section. The jacket starts
        # inside the mantlet even at the end of the recoil stroke.
        for tile, profile in (
            (jacket, [(-23, 21), (x * 0.38, 18), (x * 0.41, tube), (x - 43, tube)]),
            (collar, [(x - 43, tube), (x - (5 if heavy_bore else 38), bore), (x, bore)]),
        ):
            first = len(part.vertices)
            for j, (length, radius) in enumerate(profile):
                for i in range(count + 1):
                    t = math.tau * (i % count) / count
                    c, s = math.cos(t), math.sin(t)
                    point = (length, y + radius * c, z + radius * s)
                    part.vertex(tile, point, (0, c, s), (j / (len(profile) - 1), i / count))
                    if i and j:
                        a = first + (j - 1) * (count + 1) + i - 1
                        b = a + count + 1
                        flags = 3 if s > 0 else 1
                        part.faces += struct.pack("<8H", a, b, b + 1, flags, a, b + 1, a + 1, flags)
        part.disc(STEEL, (x, y, z), bore, 0, 1, count)
        part.disc(MESH, (x + 0.15, y, z), bore * 0.64, 0, 1, count)


def cannon(muzzles: list[Vec], *, atlas: str = ATLAS) -> tuple[Part, Part]:
    base, barrels = Part(atlas), Part(atlas)
    if len(muzzles) == 2:
        twin_turret(base)
    else:
        turret(base, service_cover=True)
    guns(barrels, muzzles, banded=atlas != ATLAS)
    return base, barrels


def decoy() -> tuple[Part, Part, Part]:
    body, markings = light(1)
    fixed = Part(ATLAS)
    fixed.origin = (-14, 0, 139)
    turret(fixed)
    fixed.origin = (164, 0, 182)
    guns(fixed, [(360, 0, 0)])
    return body, markings, fixed


def broken_hull() -> Part:
    # The wreck has one twisted hull node, no markings and no gun.
    body = Part("EDSCRAP")
    base: list[Vec] = [(-257, -152, 1), (219, -152, -12), (234, 159, 19), (-277, 166, 3)]
    rail: list[Vec] = [(-332, -180, 84), (347, -122, 30), (333, 173, 106), (-303, 178, 56)]
    body.face(DARK, base, (0, 0, -1))
    body.face(STEEL, [base[1], base[2], rail[2], rail[1]], (1, 0, 0))
    body.face(VENT, [base[3], base[0], rail[0], rail[3]], (-1, 0, 0))
    # Only fragments of the torn belt remain over the suspension.
    for i, j, side in ((0, 1, -1), (3, 2, 1)):

        def along(ring: list[Vec], step: int, left: int = i, right: int = j) -> Vec:
            x, y, z = ring[left]
            a, b, h = ring[right]
            return x + (a - x) * step / 5, y + (b - y) * step / 5, z + (h - z) * step / 5

        for k in range(5):
            links = k not in ((1, 2) if side < 0 else (3,))
            body.face(
                TRACK if links else SUSPENSION,
                [along(base, k), along(base, k + 1), along(rail, k + 1), along(rail, k)],
                (0, side, 0),
                [(0, 0), (0, 1), (1, 1), (1, 0)] if links else None,
            )
    rim = [(-298, -175, 127), (153, -137, 57), (204, 153, 162), (-283, 170, 80)]
    body.loft(rail, rim, [PLATE, PAINT, PLATE, VENT], None)
    pit = [(-145, -84, 66), (46, -67, 52), (53, 95, 73), (-133, 89, 64)]
    for i, tile in enumerate((RIBS, DOOR, PLATE, VENT)):
        j = (i + 1) % 4
        body.face(tile, [rim[i], rim[j], pit[j], pit[i]], (0, 0, 1))
    body.face(SUSPENSION, pit, (0, 0, 1))
    # Split the roof down the former turret race and expose the sheared pivot.
    rod(body, (-38, 2, 53), (-54, 7, 93), 47, DARK, 36, 9, SUSPENSION)
    body.face(PAINT, [(-264, -164, 121), (-122, -81, 74), (-108, 18, 91), (-274, 39, 128)], (0, 0, 1))
    rod(body, (-183, -65, 114), (104, -78, 58), 7, STEEL, 4, 6, DARK)
    return body


def broken_gun() -> tuple[Part, Part]:
    # A sheared mounting pin stays behind as the detached casing tumbles.
    pin, casing = Part("EDSCRAP"), Part("EDSCRAP")
    pin.box(-7, 12, -12, 0, -32, -24, DARK, STEEL)
    turret(casing, service_cover=True)
    rod(casing, (147, 0, 42), (195, -8, 32), 32, DARK, 24, 8, SUSPENSION)
    casing.face(PLATE, [(-134, -73, 70), (-79, -84, 79), (-64, 54, 91), (-174, 52, 68)], (0, 0, 1))
    casing.disc(SUSPENSION, (0, 0, -1), 95, 2, -1)
    return pin, casing


def medium_tracks(body: Part, sign: int, width: int, crushed: bool = False) -> None:
    # Five large wheels with a gap for the centre return roller.
    height = 76 if crushed else 116
    contour = [(-303, height), (-302, height - 40), (-231, 0), (188, 0), (270, height - 41), (270, height)]
    belt(body, sign, 150 if crushed else 102, width, contour)
    y = (width - 4) * sign
    if not crushed:
        # Suspension arms lie behind the return rollers.
        for x in (-218, -110, -2, 106):
            body.face(
                SUSPENSION,
                [
                    (x, y - 0.5 * sign, 25),
                    (x + 108, y - 0.5 * sign, 25),
                    (x + 108, y - 0.5 * sign, 105),
                    (x, y - 0.5 * sign, 105),
                ],
                (0, sign, 0),
                [(0.02, 0.98), (0.95, 0.98), (0.95, 0.02), (0.02, 0.02)],
            )
    for x in (-185, -105, 0, 91, 166):
        body.disc(WHEEL, (x, y, 38 if crushed else 45), 28 if crushed else 35, 1, sign, 8)
    for x in (-260, -50, 232):
        body.disc(DRIVE, (x, y, height - 34), 18 if crushed else 24, 1, sign, 8)


def deck_socket(
    body: Part, x: int, y: int, deck: int, top: int, radius: int, bounds: tuple[int, int, int, int], *, shallow: bool = False
) -> None:
    """Blend the deck into a thin circular lip at the original pivot height."""
    first = len(body.vertices)
    if shallow:
        shoulder = top - 4
        inner = round(radius * 0.55)
        rod(body, (x, y, deck), (x, y, shoulder), radius, PAINT, inner, 12)
        # Ease the outer edge into the surrounding horizontal plate.
        for v in body.vertices[first::2]:
            v.normal = (0, 0, 1)
        rod(body, (x, y, shoulder), (x, y, top), inner, PAINT, inner - 10, 12, PAINT)
    else:
        rod(body, (x, y, deck), (x, y, top), radius, PAINT, radius - 14, 16, PAINT)
    left, right, low, high = bounds
    for v in body.vertices[first:]:
        a, b, _ = v.position
        v.uv = body.tile_uv(PAINT, ((1000 * a - left) / (right - left), (high - 1000 * b) / (high - low)))


def medium(level: int, decoy_mount: bool = False, *, atlas: str = ATLAS) -> tuple[Part, Part]:
    body, stripe = Part(atlas), Part("SideColor", 1)
    width = (216, 242, 275)[level - 1]
    # Offset armoured cab. The main gun pivot sits aft on the other side.
    body.loft(
        [(-333, -163, 57), (321, -163, 57), (321, 163, 57), (-333, 163, 57)],
        [(-333, -163, 112), (399, -163, 112), (399, 163, 112), (-333, 163, 112)],
        [DARK, STEEL, DARK, VENT],
        None,
        DARK,
    )
    body.loft(
        [(-333, -163, 112), (399, -163, 112), (399, 163, 112), (-333, 163, 112)],
        [(-333, -163, 165), (399, -163, 165), (399, 163, 165), (-333, 163, 165)],
        [PAINT, PLATE, PAINT, BIN],
        PAINT,
    )
    # Leave a channel beside the cab for the inboard barrel at rest.
    edge = -22 if level >= 2 else 13
    body.loft(
        [(101, -161, 165), (399, -161, 165), (399, 36, 165), (101, 36, 165)],
        [(139, -138, 223), (366, -138, 223), (366, edge, 223), (139, edge, 223)],
        [DARK, STEEL, PLATE, VENT] if decoy_mount else [PAINT, PLATE, PLATE, PAINT],
        PLATE,
    )
    hatch_edge = -27 if level >= 2 else -5
    body.deck(HATCH, 151, 244 if level == 3 else 266, -120, hatch_edge, 224)
    body.deck(VENT if decoy_mount else PLATE, 274, 351, -120, hatch_edge, 224)
    # The last version has a split observation slit on the driver's side.
    # The family tile includes a painted surround. Crop to the glass so the
    # glazing fills the same opening as the shared mesh tile.
    glass = [(0.02, 0.6), (0.98, 0.6), (0.98, 0.42), (0.02, 0.42)] if atlas == "EDWORN" else None
    for a, b in [(158, 237), (269, 345)] if level == 3 else [(158, 345)]:
        body.face(MESH, [(a, -151, 193), (b, -151, 193), (b, -145, 207), (a, -145, 207)], (0, -1, 1), glass)
    slits = [[(-125, 0)], [(-125, -78), (-66, -22)], [(-125, -72), (-52, 0)]]
    for a, b in slits[level - 1]:
        body.face(MESH, [(383, a, 196), (383, b, 196), (376, b, 208), (376, a, 208)], (1, 0, 1), glass)
    for s in (-1, 1):
        medium_tracks(body, s, width - 3)
        body.box(-330, 298, 160 * s, width * s, 115, 126, STEEL, PAINT)
        for i in range(5):
            x = -329 + 125 * i
            body.deck(PLATE if i != 1 else BIN, x, x + 124, 164 * s, (width - 1) * s, 127)
        body.deck(VENT if decoy_mount else PLATE, -310, -245, 7 * s, 112 * s, 166)
        if s > 0 and level < 3 and not decoy_mount:
            body.deck(RIBS, -77, 84, 6, 106, 166)
        else:
            body.deck(PAINT if level == 3 and s > 0 else DOOR, -226, -107, 8 * s, 112 * s, 166)
            body.deck(RIBS, -94, 84, 6 * s, 106 * s, 166)
        if not decoy_mount or s > 0:
            stripe.deck(0, -297, 395 if s > 0 else 100, 121 * s, 155 * s, 168)
    body.deck(BIN, 126, 353, 46, 111, 166)
    body.face(PLATE if level == 3 else VENT, [(400, -69, 112), (400, 69, 112), (400, 69, 157), (400, -69, 157)], (1, 0, 0))
    if level == 3:
        bearing(body, -135, 69, 166, 179, 51)
    elif decoy_mount:
        body.box(-212, -58, 14, 112, 165, 180, DARK, STEEL)
    else:
        deck_socket(body, -135, 69, 165, 179, 51, (-333, 399, -163, 163), shallow=True)
    return body, stripe


def medium_decoy() -> tuple[Part, Part, Part]:
    body, stripe = medium(1, True)
    pods = Part(ATLAS)
    pods.box(-192, -78, 31, 107, 179, 213, STEEL, DARK)
    pods.box(-155, -115, -15, 146, 212, 232, DARK, STEEL)
    for y in (-15, 146):
        pods.box(-229, -41, y - 32, y + 32, 229, 291, PLATE, RIBS)
        pods.disc(DARK, (-40, y, 260), 26, 0, 1)
        pods.disc(MESH, (-39, y, 260), 18, 0, 1)
    return body, stripe, pods


def medium_wreck() -> Part:
    body = Part("EDSCRAP")
    medium_tracks(body, -1, 213, True)
    medium_tracks(body, 1, 213, True)
    # The crushed track has pulled the front corner down and peeled the deck back.
    rim = [(-221, -150, 97), (399, -163, 86), (399, 163, 143), (-333, 163, 142)]
    body.loft(
        [(-252, -149, 28), (322, -155, 23), (340, 149, 44), (-300, 164, 39)], rim, [DARK, VENT, PLATE, STEEL], None, DARK
    )
    hole = [(-172, -47, 91), (-20, -52, 71), (26, 109, 86), (-212, 101, 91)]
    for i, tile in enumerate((RIBS, PAINT, BIN, PLATE)):
        j = (i + 1) % 4
        body.face(tile, [rim[i], rim[j], hole[j], hole[i]], (0, 0, 1))
    body.face(SUSPENSION, hole, (0, 0, 1))
    body.loft(
        [(100, -157, 77), (397, -163, 81), (399, 35, 107), (98, 40, 78)],
        [(137, -129, 179), (365, -137, 119), (380, 11, 145), (141, 18, 147)],
        [DARK, STEEL, PLATE, VENT],
        RIBS,
    )
    rod(body, (-115, 36, 67), (-89, 24, 94), 37, DARK, 27, 8, SUSPENSION)
    body.face(MESH, [(372, -110, 136), (386, -11, 147), (373, -12, 167), (362, -112, 156)], (1, 0, 1))
    rod(body, (-263, 132, 128), (-36, 193, 89), 8, STEEL, 4, 6, DARK)
    body.face(BLADE, [(-210, -211, 92), (298, -215, 79), (312, -146, 93), (-225, -139, 100)], (0, 0, 1))
    return body


def bogie(body: Part, x: int, sign: int, crushed: bool = False) -> None:
    """One of the four independent track units on the heavy chassis."""
    height = 64 if crushed else 78
    edge = [(x - 174, height), (x - 149, 0), (x + 149, 0), (x + 174, height)]
    belt(body, sign, 176 if crushed else 117, 266, edge)
    for j in range(4):
        body.disc(DRIVE if j == 0 else WHEEL, (x - 114 + j * 76, 262 * sign, height / 2), height / 2 - 10, 1, sign, 8)
    if crushed:
        return
    body.face(
        PLATE,
        [(x - 160, 263 * sign, 57), (x + 160, 263 * sign, 57), (x + 163, 263 * sign, 68), (x - 163, 263 * sign, 68)],
        (0, sign, 0),
    )


def guard(body: Part, s: int, a: int, b: int, z: int) -> None:
    # Guard rises inwards from the outside edge to meet the running board.
    cut = min(66, (b - a) // 6)
    lo, hi = sorted((s * 266, s * 291))
    left, right = sorted((s * 248, s * 270))
    body.loft(
        [(a, lo, 46), (b, lo, 46), (b, hi, 46), (a, hi, 46)],
        [(a + cut, left, z), (b - cut, left, z), (b - cut, right, z), (a + cut, right, z)],
        [BLADE, STEEL, BLADE, STEEL],
        STEEL,
        DARK,
    )


def heavy(level: int, *, atlas: str = ATLAS, decoy_mount: bool = False) -> tuple[Part, Part]:
    body, stripes = Part(atlas), Part("SideColor", 1)
    deck = (119, 98, 100)[level - 1]
    body.loft(
        [(-385, -197, 35), (415, -197, 35), (415, 197, 35), (-385, 197, 35)],
        [(-385, -197, deck), (312, -197, deck), (312, 197, deck), (-385, 197, deck)],
        [PAINT, RIBS, PAINT, VENT],
        PAINT,
        DARK,
    )
    for s in (-1, 1):
        for x in (-180, 174):
            bogie(body, x, s)
            body.box(x - 154, x + 142, 195 * s, 262 * s, 77, 86, STEEL, PLATE)
        if level == 1:
            guard(body, s, -136, 161, 143)
        elif level == 2:
            guard(body, s, -362, 315, 112)
        else:
            guard(body, s, -401, 32, 122)
            guard(body, s, 100, 310, 111)
        stripes.deck(0, -370, 297, 139 * s, 190 * s, deck + 3)
        body.deck(VENT if decoy_mount else PLATE, -370, -264, 5 * s, 127 * s, deck + 1)
        body.deck(BIN, -256, -173, 4 * s, 125 * s, deck + 1)
        body.deck(DOOR, 85, 196, 3 * s, 128 * s, deck + 1)
        body.deck(RIBS, 201, 306, 6 * s, 122 * s, deck + 1)
        body.box(324, 419, s * 112, s * 130, 39, 66, STEEL, DARK)
    # Turntable meets the first mount. The third model has a broader ice blade.
    top = (134, 121, 128)[level - 1]
    if level == 3:
        start = len(body.vertices)
        bearing(body, -55, 0, deck, 127, 86)
        if atlas != ATLAS:
            # Project the deck paint across the socket without restarting
            # the entire pattern on each of its two rings.
            for vertex in body.vertices[start:]:
                x, y, _ = vertex.position
                u, v = (x + 0.385) / 0.697, (0.197 - y) / 0.394
                vertex.uv = body.tile_uv(PAINT, (u, v))
    elif decoy_mount:
        body.box(-162, 53, -109, 109, deck - 1, top, DARK, STEEL)
    else:
        deck_socket(body, -61 if level == 1 else -56, 0, deck, top - 1, 110, (-385, 312, -197, 197), shallow=True)
    w = (224, 199, 265)[level - 1]
    body.loft(
        [(442, -w, 22), (459, -w, 22), (459, w, 22), (442, w, 22)],
        [(316, -189, top + 7), (332, -189, top + 7), (332, 189, top + 7), (316, 189, top + 7)],
        [STEEL, BLADE, STEEL, DARK],
        STEEL,
        STEEL,
    )
    return body, stripes


def heavy_turret(base: Part, twin: bool, *, service_cover: bool = False) -> None:
    base.loft(
        [(-129, -198, 0), (178, -198, 0), (178, 198, 0), (-129, 198, 0)],
        [(-118, -137, 100), (139, -137, 100), (139, 137, 100), (-118, 137, 100)],
        [RIBS, PLATE, RIBS, PLATE if twin or service_cover else VENT],
        PAINT,
        DARK,
    )
    # Angled bustle with a raised central overhang and two side bins.
    base.loft(
        [(-255, -48, 31), (-112, -114, 31), (-112, 114, 31), (-255, 48, 31)],
        [(-233, -32, 84), (-115, -73, 97), (-115, 73, 97), (-233, 32, 84)],
        [DARK, STEEL, DARK, PAINT if twin or service_cover else VENT],
        BIN,
        STEEL,
    )
    for s in (-1, 1):
        base.box(-213, -116, 65 * s, 145 * s, 30, 84, PLATE, BIN)
        base.face(STEEL, [(-213, 65 * s, 30), (-116, 65 * s, 30), (-116, 145 * s, 30), (-213, 145 * s, 30)], (0, 0, -1))
    width = 112 if twin else 77
    # Centre the single barrel in its housing without moving the recoil node.
    low, high = (37, 95) if service_cover and not twin else (25, 90)
    base.loft(
        [(135, -width, low), (263, -width, low), (263, width, low), (135, width, low)],
        [(129, -width + 20, high), (229, -width + 20, high), (229, width - 20, high), (129, width - 20, high)],
        [PLATE, STEEL, PLATE, DARK],
        PLATE,
        DARK,
    )
    if twin:
        # Low service doors, with square frames instead of stretching the
        # circular hatch across a strip of armour.
        for side in (-1, 1):
            base.deck(PLATE, -93, 13, 11 * side, 117 * side, 101)
            base.box(-76, -4, 30 * side, 102 * side, 100, 104, STEEL, DOOR)
            base.deck(RIBS, 33, 117, 12 * side, 113 * side, 101)
            base.deck(PLATE, 14, 23, 28 * side, 91 * side, 101)
        return
    base.deck(HATCH, -90, 26, -124, -5, 101)
    if service_cover:
        base.deck(PLATE, -96, 23, 9, 126, 101)
        base.box(-81, 8, 22, 111, 101, 105, STEEL, DOOR)
        base.deck(RIBS, 35, 119, 10, 126, 101)
    else:
        base.box(-89, 90, 11, 118, 99, 106, DARK, VENT)
    base.deck(DOOR, 35, 119, -126, -10, 101)


def heavy_cannon(muzzles: list[Vec], *, atlas: str = ATLAS) -> tuple[Part, Part]:
    base, barrels = Part(atlas), Part(atlas)
    heavy_turret(base, len(muzzles) == 2, service_cover=True)
    guns(barrels, muzzles, True, banded=atlas != ATLAS)
    return base, barrels


def heavy_decoy() -> tuple[Part, Part, Part]:
    body, stripes = heavy(1, decoy_mount=True)
    fixed = Part(ATLAS)
    fixed.origin = (0, 0, 134)
    heavy_turret(fixed, False)
    fixed.origin = (203, 0, 200)
    guns(fixed, [(361, 0, 0)], True)
    return body, stripes, fixed


def heavy_gun_wreck() -> tuple[Part, Part, Part]:
    pin, base, barrel = Part("EDSCRAP"), Part("EDSCRAP"), Part("EDSCRAP")
    pin.box(-13, -6, 2, 21, 55, 63, DARK, STEEL)
    heavy_turret(base, False, service_cover=True)
    rod(base, (226, 0, 66), (270, 6, 53), 35, STEEL, 28, 10, DARK)
    rod(base, (254, 2, 69), (302, -19, 83), 7, DARK, 4, 6, STEEL)
    base.disc(SUSPENSION, (0, 0, -1), 117, 2, -1)
    # Tear open the top and leave a sheared edge at the broken trunnion.
    base.loft(
        rect(-102, 36, 72, 142),
        [(-87, -52, 195), (19, -67, 219), (23, 49, 176), (-114, 47, 190)],
        [STEEL, BLADE, DARK, STEEL],
        DARK,
    )
    rod(base, (79, 101, 101), (58, 157, 231), 13, DARK, 8, 6, STEEL)
    rod(base, (127, 96, 131), (181, 192, 165), 11, STEEL, 6, 7, DARK)
    # The barrel tumbles around its own centre independently of the casing.
    barrel.origin = (-157, 0, 0)
    guns(barrel, [(337, 0, 0)], True)
    barrel.disc(DARK, (-23, 0, 0), 21, 0, -1)
    return pin, base, barrel


def heavy_wreck() -> Part:
    body = Part("EDSCRAP")
    for s in (-1, 1):
        for x in (-178, 170):
            bogie(body, x, s, True)
    rim = [(-349, -280, 85), (319, -152, 117), (412, 177, 91), (-190, 312, 133)]
    body.loft(
        [(-342, -180, 35), (318, -190, 34), (347, 198, 43), (-308, 197, 32)], rim, [RIBS, STEEL, PLATE, VENT], None, DARK
    )
    hole = [(-145, -95, 82), (25, -86, 65), (57, 81, 57), (-170, 115, 82)]
    for i, tile in enumerate((PLATE, DOOR, BIN, VENT)):
        j = (i + 1) % 4
        body.face(tile, [rim[i], rim[j], hole[j], hole[i]], (0, 0, 1))
    body.face(SUSPENSION, hole, (0, 0, 1))
    rod(body, (-62, 1, 57), (-87, 13, 87), 61, DARK, 44, 10, SUSPENSION)
    for y in (-116, 126):
        rod(body, (-178, y, 108), (-24, y * 0.65, 69), 11, STEEL, 8, 6, DARK)
    # Scattered skirts and a twisted, detached blade.
    body.face(BLADE, [(-104, -470, 47), (168, -347, 41), (123, -269, 119), (-81, -373, 114)], (0, -1, 1))
    body.face(BLADE, [(-67, 357, 6), (52, 398, 4), (-105, 645, 2), (-169, 573, 14)], (0, 0, 1))
    body.face(BLADE, [(395, -191, 23), (584, 296, 7), (428, 332, 136), (254, -142, 163)], (1, 0, 1))
    return body
