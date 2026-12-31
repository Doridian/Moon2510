"""Lunar Corporation hovercraft and first-mount weapons."""

from __future__ import annotations

import math
from collections.abc import Sequence

from unit_geometry import Part, Vec, casing, cross, dot, rod, socket, sub

MOONS = ("LCUMO1", "LCUMO2", "LCUMO3")
HULLS = MOONS + ("LCULU1", "LCUOB1")
WEAPONS = ("LCWSL1", "LCWSR1", "LCWCH1")
BUILT = HULLS + WEAPONS + ("LCSREG2", "NEXLCUMO")

FRAME, SEAM, IVORY, COILS, VANES, SPINE, GRILLE, SHADOW, HOT, TAIL, FOIL, TIP = range(12)


def foil(part: Part, tile: int, upper: Sequence[Vec], height: float, rim: int) -> None:
    """Thin swept plate. Mirror the winding with the wing, preserving the UVs."""
    lower = [(x, y, z - height) for x, y, z in upper]
    part.face(tile, upper, (0, 0, 1))
    part.face(rim, lower, (0, 0, -1))
    for i, point in enumerate(upper):
        j = (i + 1) % 4
        x, y, _ = point
        dx, dy = upper[j][0] - x, upper[j][1] - y
        sign = 1 if y > 0 else -1
        part.face(rim, [lower[i], lower[j], upper[j], point], (dy * sign, -dx * sign, 0))


def moon(level: int) -> tuple[Part, Part]:
    body, flags = Part("LCMOON"), Part("SideColor", 1, inset=0.39)
    long = level == 3
    # The second craft shifts the mount relative to the paint. Keep
    # the fork profiles together while laying out the longer third stern.
    shift = ((0, 0, 0), (-87, 0, 5), (9, 0, -2))[level - 1]
    body.origin = flags.origin = shift
    back = -389 if long else -198
    # Centreline roof. The forward end falls away between the two blades.
    stations = [(back + 23, 36, 76), (back + 60, 59, 108)]
    if long:
        stations += [(-193, 67, 103), (-145, 69, 102)]
    stations += [(86, 79, 97), (194, 63, 69), (200, 63, 66)]
    materials = [GRILLE, TAIL, HOT, SPINE, TIP, SEAM] if long else [GRILLE, SPINE, TIP, SEAM]
    rings = [((x, -w, z), (x, w, z), (x, w, z - 17), (x, -w, z - 17)) for x, w, z in stations]
    mw, mz = (76, 99) if long else (73, 100)
    mid = ((16, -mw, mz), (16, mw, mz), (16, mw, mz - 17), (16, -mw, mz - 17))
    for i, (a, b) in enumerate(zip(rings, rings[1:])):
        if materials[i] == SPINE:
            split = (16 - a[0][0]) / (b[0][0] - a[0][0])
            pairs = [(a, mid, 0.0, split), (mid, b, split, 1.0)]
        else:
            pairs = [(a, b, 0.0, 1.0)]
        for rear, front, u0, u1 in pairs:
            body.face(materials[i], [rear[0], front[0], front[1], rear[1]], (0, 0, 1), [(u0, 1), (u1, 1), (u1, 0), (u0, 0)])
            body.face(SHADOW, [rear[3], front[3], front[2], rear[2]], (0, 0, -1))
        # Only the last bevel has exposed sides. The forks share the other edges.
        if i == len(rings) - 2:
            for k, s in ((0, -1), (1, 1)):
                body.face(SEAM, [a[3 - k], b[3 - k], b[k], a[k]], (0, s, 0))
    body.face(GRILLE, rings[0], (-1, 0, 0))
    body.face(SEAM, rings[-1], (1, 0, 0))
    for s in (-1, 1):
        # Inner ridge, knuckle and outer edge. Each fork thins to a
        # slant-cut leading edge. The inside wall follows the open slot.
        sections = [
            (stations[0], (back, 160, 53), (back + 31, 204, 3)),
            (stations[1], (back + 47, 156, 55), (back + 64, 201, 4)),
        ]
        paint = [FRAME]
        if long:
            sections.extend(
                [
                    (stations[2], (-193, 154, 51), (-193, 200, 8)),
                    (stations[3], (-145, 151, 51), (-145, 197, 8)),
                ]
            )
            paint.extend([IVORY, FRAME])
        sections.extend(
            [
                ((16, mw, mz), (12, 157, 53), (16, 188, 11)),
                ((86, 79, 97), (77, 154, 51), (66, 181, 12)),
                ((194, 63, 69), (181, 145, 52), (185, 170, 17)),
                ((278, 63, 66), (266, 140, 51), (278, 160, 21)),
                ((349, 63, 64), (355, 137, 50), (372, 152, 24)),
            ]
        )
        paint.extend([VANES if long else COILS, FRAME, IVORY, FOIL, TIP])
        prev: list[Vec] = []
        for i, (inside, shoulder, edge) in enumerate(sections):
            x, w, h = inside
            u, v, z = shoulder
            a, b, c = edge
            row: list[Vec] = [(x, s * w, h), (u, s * v, z), (a, s * b, c), (a - 3, s * (b - 4), c - 4), (u - 2, s * (v - 2), z - 12), (x, s * w, h - 17)]
            if prev:
                surfaces = [paint[i - 1], FRAME, SEAM, SHADOW, SHADOW, FRAME]
                for j, normal in enumerate([(0, s, 2), (0, s, 1), (0, s, -1), (0, -s, -1), (0, -s, -2), (0, -s, 0)]):
                    if j == 5 and x <= 194:
                        continue
                    k = (j + 1) % 6
                    # Keep one continuous pale inset across the bend in the arm.
                    uv: list[tuple[float, float]] | None = None
                    if j == 0 and paint[i - 1] in (IVORY, FOIL) and x in (194, 278):
                        left, right = (0, 0.57) if x == 194 else (0.57, 1)
                        uv = [(left, 1), (right, 1), (right, 0), (left, 0)]
                        surfaces[0] = FOIL
                    body.face(surfaces[j], [prev[j], row[j], row[k], prev[k]], normal, uv)
            if i in (0, len(sections) - 1):
                for j in (0, 1):
                    body.face(GRILLE if i == 0 else SEAM, [row[j], row[j + 1], row[4 - j], row[5 - j]], (-1 if i == 0 else 1, 0, 0))
            prev = row
        if long:
            foil(body, IVORY, [(-173, 141 * s, 59), (16, 138 * s, 62), (2, 217 * s, 15), (-120, 235 * s, 5)], 5, FRAME)
            rear = [(-357, 151 * s, 52), (-222, 144 * s, 43), (-235, 204 * s, 16), (-314, 215 * s, 15)]
        else:
            rear = [(-186, 154 * s, 50), (20, 152 * s, 43), (0, 240 * s, 4), (-124, 248 * s, -4)]
        foil(flags, 0, rear, 3, 0)
        if level >= 2:
            foil(flags, 0, [(176, 131 * s, 46), (352, 120 * s, 43), (341, 188 * s, 15), (236, 202 * s, 5)], 3, 0)
    return body, flags


def pedestal(p: Part, *, wall: int = 0) -> None:
    # Clipped corners on the triangular foot shared by the two light weapons.
    def ring(x: int, reach: int, w: int, z: int) -> list[Vec]:
        return [(x, -w + 9, z), (x + 8, -w, z), (reach, -6, z), (reach, 6, z), (x + 8, w, z), (x, w - 9, z)]

    # The rear deck slopes under the first mount. Seat the centre of the
    # foot in that slope without dropping the edges through the fins.
    casing(p, (-37, 36, 36, -6), (-41, 41, 40, 1), 1, 1)
    p.loft(ring(-66, 120, 107, 0), ring(-62, 115, 101, 6), [1] * 6, None, 1)
    p.loft(ring(-62, 115, 101, 6), ring(-37, 74, 56, 51), [2, wall, 2, wall, 2, wall], 2)


def optic(p: Part, corners: list[Vec], outside: Vec) -> None:
    """Recess the cyan area behind a raised bevel on each tapered prism."""
    root, tip, far, near = corners

    def at(u: float, v: float, h: float) -> Vec:
        a, b, c, d = (1 - u) * (1 - v), u * (1 - v), u * v, (1 - u) * v

        def axis(i: int) -> float:
            return a * root[i] + b * tip[i] + c * far[i] + d * near[i] + h * outside[i] / math.hypot(*outside)

        return axis(0), axis(1), axis(2)

    prev = corners
    coords = [(0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0)]
    for u, v, h in [(0.08, 0.18, 3.5), (0.115, 0.235, -1.0)]:
        inner = [(u, v), (1 - u, v), (1 - u, 1 - v), (u, 1 - v)]
        points = [at(x, y, h) for x, y in inner]
        for i in range(4):
            j = (i + 1) % 4
            p.face(4, [prev[i], prev[j], points[j], points[i]], outside, [(x, 1 - y) for x, y in (coords[i], coords[j], inner[j], inner[i])])
        prev, coords = points, inner
    p.face(4, prev, outside, [(x, 1 - y) for x, y in coords])


def prism(*, detailed: bool = True) -> tuple[Part]:
    p = Part("LCPRISM")
    pedestal(p)

    # Three tapered prisms. The glowing faces run up the two swept
    # shoulders and both sides of the tall rear fin.
    def blade(root: list[Vec], end: list[Vec], normals: list[Vec], cap: Vec) -> None:
        prev = root
        for t, tiles in [(0.34, [0, 0, 0]), (0.41, [1, 1, 1]), (0.94, [3, 4, 4]), (1, [2, 2, 2])]:
            row = [(x + t * (u - x), y + t * (v - y), z + t * (w - z)) for (x, y, z), (u, v, w) in zip(root, end)]
            for k, outside in enumerate(normals):
                j = (k + 1) % 3
                corners = [prev[k], row[k], row[j], prev[j]]
                if detailed and tiles[k] == 4:
                    optic(p, corners, outside)
                else:
                    p.face(tiles[k], corners, outside)
            prev = row
        p.face(2, end, cap, [(0, 1), (1, 1), (0.5, 0)])

    blade([(-38, -36, 12), (-38, 36, 12), (24, 0, 28)], [(-106, -17, 145), (-106, 17, 145), (-76, 0, 153)], [(-1, 0, 0), (1, 1, 0), (1, -1, 0)], (0, 0, 1))
    for s in (-1, 1):
        blade(
            [(-64, s * 50, 5), (-29, 0, 62), (26, s * 18, 2)],
            [(-1, s * 138, 43), (12, s * 101, 88), (50, s * 108, 43)],
            [(-1, 0, 1), (1, 0, 1), (0, 0, -1)],
            (0, s, 1),
        )
    return (p,)


def launcher() -> tuple[Part, Part]:
    p, pod = Part("LCPRISM"), Part("LCPRISM")
    pedestal(p)
    casing(p, (-102, 90, 53, 24), (-89, 78, 46, 90), 5, 6)
    rod(p, (-23, 33, 58), (-23, 90, 58), 17, 7, 17, 8, 1)

    # The off-centre node translates the bearing into the arm. The shell
    # grows towards the nose, with a steel band around the pivot.
    def ring(x: int, w: int, lo: int, hi: int) -> list[Vec]:
        return [(x, -w * 0.43, lo), (x, w * 0.43, lo), (x, w, hi - 5), (x, w - 4, hi), (x, -w + 4, hi), (x, -w, hi - 5)]

    prev = ring(-105, 24, -18, 42)
    pod.face(8, prev, (-1, 0, 0), [(0.3, 1), (0.7, 1), (1, 0.1), (0.92, 0), (0.08, 0), (0, 0.1)])
    for x, w, lo, hi, tile in [
        (-39, 28, -24, 48, 8),
        (-32, 31, -26, 51, 1),
        (21, 35, -30, 56, 7),
        (32, 35, -31, 56, 9),
        (154, 40, -40, 63, 8),
        (162, 41, -41, 65, 0),
    ]:
        row = ring(x, w, lo, hi)
        for i, n in enumerate([(0, 0, -1), (0, 1, 0), (0, 1, 1), (0, 0, 1), (0, -1, 1), (0, -1, 0)]):
            j = (i + 1) % 6
            pod.face(tile if i in (1, 3, 5) else 0, [prev[i], row[i], row[j], prev[j]], n)
        prev = row
    pod.face(10, prev, (1, 0, 0), [(0.3, 1), (0.7, 1), (1, 0.06), (0.92, 0), (0.08, 0), (0, 0.06)])
    socket(pod, (162.3, 0, 31), 1, 26, 4.7, 8, 1, 11, 10)
    return p, pod


def lunar() -> tuple[Part, Part]:
    p, team = Part("LCLUNAR"), Part("SideColor", 1, inset=0.39)
    # Cross-sections along the rear bridge. The left leg stops short,
    # the other sweeps inwards to form the entire long prow.
    # The sloping rear wall joins the two legs under the mounting pad.
    deck = [(-112, -96, 133), (6, -88, 135), (6, 9, 135), (-112, 17, 133)]
    p.loft([(-140, -96, 82), (16, -74, 92), (16, 12, 94), (-140, 17, 82)], deck, [0, 6, 0, 6], 5, 1)
    p.loft([(-182, -137, 70), (-131, -90, 70), (-131, 32, 70), (-200, 130, 70)], [(-155, -133, 115), deck[0], deck[3], (-175, 140, 107)], [6, 0, 6, 6], 2, 1)
    # Armoured short leg.
    p.loft(
        [(-138, -181, 57), (46, -209, 53), (89, -131, 99), (16, -74, 92), (-140, -96, 82), (-182, -137, 70)],
        [(-120, -178, 101), (38, -203, 98), (74, -132, 141), deck[1], deck[0], (-155, -133, 115)],
        [4, 6, 0, 0, 0, 6],
        2,
        1,
    )
    p.loft([(-200, 130, 70), (-141, 17, 82), (16, 12, 94), (58, 144, 47)], [(-175, 140, 107), deck[3], deck[2], (42, 146, 90)], [0, 0, 6, 0], 3, 1)
    p.loft([(-200, 130, 70), (58, 144, 47), (14, 205, 1), (-137, 195, 6)], [(-175, 140, 107), (42, 146, 90), (6, 199, 46), (-119, 192, 50)], [0, 6, 4, 0], 4, 1)
    # Two silver rails run the full length of the boom.
    prev = [(6, 9, 135), (42, 146, 90), (58, 144, 47), (14, -20, 98)]
    for x, y, w, h in [(75, 8, 130, 133), (148, 7, 119, 130), (225, 7, 103, 127), (312, 6, 86, 125), (348, -16, 99, 93)]:
        row = [(x, y, h), (x + 3, y + w, h - 27), (x + 4, y + w, h - 44), (x, y - 10, h - 23)]
        for j, n in enumerate([(0, 0, 1), (0, 1, 0), (0, 0, -1), (0, -1, 0)]):
            k = (j + 1) % 4
            p.face((3, 0, 1, 2)[j], [prev[j], row[j], row[k], prev[k]], n)
        prev = row
    p.face(6, prev, (1, 0, 0))
    # Close the angled root between the thin leading edge and the deck.
    p.face(0, [deck[2], (14, -20, 98), (58, 144, 47), (42, 146, 90)], (-1, 0, 0))
    # Raised octagonal rim and a shallow bed. The first attachment is
    # slightly behind and to the side of the painted hatch.
    rod(p, (-58, -49, 128), (-58, -49, 135), 42, 1, 41, 8, 1)
    rod(p, (-58, -49, 135), (-58, -49, 137), 36, 2, 34, 8, 5)
    # Lower return under the team panel and the short leg's outer lip.
    foil(p, 0, [(160, 4, 131), (320, 1, 127), (319, 51, 109), (181, 77, 108)], 12, 1)
    foil(p, 0, [(-93, -126, 134), (69, -145, 137), (38, -209, 105), (-91, -190, 109)], 15, 1)
    foil(team, 0, [(-83, -125, 140), (73, -155, 146), (43, -215, 111), (-87, -194, 114)], 10, 0)
    foil(team, 0, [(166, 2, 144), (322, 1, 140), (322, 45, 127), (185, 72, 122)], 18, 0)
    return p, team


def phobos() -> tuple[Part, Part]:
    p, flags = Part("LCORBIT"), Part("SideColor", 1, inset=0.39)

    # Radial arms descend from a faceted three-sided body.
    def hub(r: float, z: float) -> list[Vec]:
        return [(r * math.cos(i * math.tau / 3), r * math.sin(i * math.tau / 3), z) for i in range(3)]

    p.loft(hub(51, 103), hub(72, 174), [0] * 3, None, 1)
    p.loft(hub(72, 174), hub(44, 223), [2] * 3, None)
    p.loft(hub(44, 223), hub(24, 256), [0] * 3, None)
    flags.face(0, hub(24, 256), (0, 0, 1), [(1, 0.5), (0, 0), (0, 1)])
    for angle in (0, math.tau / 3, -math.tau / 3):
        c, s = math.cos(angle), math.sin(angle)

        def point(u: float, v: float, z: float, c: float = c, s: float = s) -> Vec:
            return -u * c - v * s, -u * s + v * c, z

        # A narrow raised spar crosses the broad blade and disappears into
        # it before the dark transverse band. Leave air on both sides of the spar.
        spar = [point(13, -33, 122), point(12, 0, 157), point(13, 33, 122)]
        point_end = [point(159, -9, 68), point(153, 0, 87), point(159, 9, 68)]
        for j, n in enumerate([(s, -c, 1), (-s, c, 1), (0, 0, -1)]):
            k = (j + 1) % 3
            p.face(0, [spar[j], point_end[j], point_end[k], spar[k]], n)
        p.face(2, point_end, (-c, -s, 0), [(0, 1), (0.5, 0), (1, 1)])
        prev = []
        for i, (r, w, h, ridge) in enumerate([(87, 59, 109, 111), (158, 51, 72, 75), (227, 43, 35, 37), (254, 39, 22, 24), (295, 18, 1, 2)]):
            ring = [point(r, -w, h), point(r, 0, ridge), point(r, w, h), point(r, w - 4, h - 5), point(r, -w + 4, h - 5)]
            obj = flags if i == 4 else p
            if prev:
                for j, n in enumerate([(0, 0, 1), (0, 0, 1), (-s, c, 0), (0, 0, -1), (s, -c, 0)]):
                    k = (j + 1) % 5
                    tile = 0 if i == 4 else (5 if i == 3 else 0) if j < 2 else 1
                    obj.face(tile, [prev[j], ring[j], ring[k], prev[k]], n)
            else:
                p.face(1, ring, (c, s, 0), [(0, 0.3), (0.5, 0), (1, 0.3), (0.9, 1), (0.1, 1)])
            prev = ring
        flags.face(0, prev, (-c, -s, 0), [(0, 0.3), (0.5, 0), (1, 0.3), (0.9, 1), (0.1, 1)])
        # Short stabiliser ridges around the equipment pad.
        p.face(1, [point(14, -10, 211), point(14, 10, 211), point(104, 0, 156)], (0, 0, -1), [(0, 1), (0, 0), (1, 0.5)])
        p.face(2, [point(14, -10, 211), point(104, 0, 156), point(13, 0, 233)], (s, -c, 1), [(0, 1), (1, 0.5), (0, 0)])
        p.face(2, [point(14, 10, 211), point(104, 0, 156), point(13, 0, 233)], (-s, c, 1), [(0, 1), (1, 0.5), (0, 0)])
    return p, flags


def regenerator() -> tuple[Part]:
    p = Part("LCORBIT")

    def ring(r: float, z: float) -> list[Vec]:
        return [(r * math.sin(i * math.tau / 6), -r * math.cos(i * math.tau / 6), z) for i in range(6)]

    a = ring(135, -187)
    for radius, z, tile in [(143, -155, 6), (118, -130, 7), (106, -119, 8), (62, -73, 9), (45, -58, 8), (11, -21, 1)]:
        b = ring(radius, z)
        p.loft(a, b, [tile] * 6, 1 if radius == 11 else None, 1 if z == -155 else None)
        a = b
    p.loft(a, ring(3, -11), [1] * 6, 1)
    return (p,)


def chaingun() -> tuple[Part, Part]:
    p, g = Part("LCPRISM"), Part("LCPRISM")
    pedestal(p)
    # Four raised transverse ribs follow the sloping cover. The top plate
    # beneath them is plain so its shadows do not duplicate the ribs.
    p.loft([(-8, -48, 5), (175, -35, 5), (175, 35, 5), (-8, 48, 5)], [(37, -37, 72), (169, -27, 37), (169, 27, 37), (37, 37, 72)], [0, 2, 0, 5], 0)
    for x in (60, 86, 112, 138):
        w = 31 - (x - 37) * 10 / 132

        def section(u: int, rise: float, width: float) -> tuple[Vec, Vec]:
            z = 72 - (u - 37) * 35 / 132 + rise
            return (u, -width, z), (u, width, z)

        a, b = section(x - 9, -1, w)
        d, c = section(x + 9, -1, w)
        e, f = section(x - 6, 6, w - 3)
        h, i = section(x + 6, 6, w - 3)
        p.loft([a, d, c, b], [e, h, i, f], [0, 0, 0, 1], 2)

    # Cheek and trunnion enclose the sliding breech at both ends of travel.
    casing(p, (-36, 39, 13, 16), (-25, 27, 11, 56), 0, 2, -46)
    rod(p, (1, -40, 44), (1, -58, 44), 18, 7, 15, 8, 0)
    rod(g, (0, -9, 0), (0, -67, 20), 16, 7, 17, 7, 1)
    # A stepped sleeve and round heat jacket taper into the triangular
    # muzzle. All sections share the original recoil axis and a single bore.
    start, radius = -42, 22
    for end, tip, tile in [(25, 22, 0), (34, 24, 7), (42, 21, 1), (112, 14, 0), (193, 16, 12), (205, 18, 7)]:
        rod(g, (start, -66, 23), (end, -66, 23), radius, tile, tip, 12, start_cap=1 if start == -42 else None)
        start, radius = end, tip
    # Clip the three corners of the bell so the round jacket stays inside
    # its base. Keep a dark bore behind the face at the firing slot.
    prev = []
    for x, scale in [(201, 0.82), (230, 1.0), (234, 0.94)]:
        ring = [(x, -66 + dy * scale, 23 + dz * scale) for dy, dz in [(-24, -22), (24, -22), (29, -13), (6, 30), (-6, 30), (-29, -13)]]
        if prev:
            for i, a in enumerate(ring):
                j = (i + 1) % 6
                b = ring[j]
                g.face(2 if x == 234 else 0, [prev[i], a, b, prev[j]], (0, b[2] - a[2], a[1] - b[1]))
        else:
            g.face(1, ring, (-1, 0, 0), [(0.1, 1), (0.9, 1), (1, 0.85), (0.6, 0), (0.4, 0), (0, 0.85)])
        prev = ring
    g.face(0, prev, (1, 0, 0), [(0.1, 1), (0.9, 1), (1, 0.85), (0.6, 0), (0.4, 0), (0, 0.85)])
    socket(g, (234.3, -66, 23), 1, 15, 4, 7, 1, 11, 12)
    return p, g


def moon_wreck() -> tuple[Part]:
    body, _ = moon(1)
    # The same buckled chassis is used after every Moon upgrade. Collapse
    # the right shoulder, shear one blade inwards and twist the other out.
    for v in body.vertices:
        x, y, z = v.position
        nose = max(0, (x - 0.10) / 0.27)
        dent = max(0, 1 - abs(x + 0.115) / 0.2) * max(0, 1 - abs(y - 0.05) / 0.15)
        v.position = (x + 0.02 * nose * (1 if y > 0 else -1), y + nose * (0.027 if y < 0 else -0.012), z - 0.041 * dent - 0.023 * nose)
    # Follow the folds with the shading as well as the outline.
    for i in range(0, len(body.vertices), 4):
        a, b, c, _ = body.vertices[i : i + 4]
        normal = cross(sub(c.position, a.position), sub(b.position, a.position))
        scale = math.copysign(math.hypot(*normal), dot(normal, a.normal))
        for v in body.vertices[i : i + 4]:
            v.normal = (normal[0] / scale, normal[1] / scale, normal[2] / scale)
    body.texture = Part("LCASH").texture
    for s in (-1, 1):
        foil(body, 10, [(-185, 154 * s, 45), (29, 151 * s, 31), (18, 204 * s, -2), (-127, 235 * s, -5)], 4, 1)
    return (body,)


def parts(name: str) -> tuple[Part, ...]:
    if name in MOONS:
        return moon(int(name[-1]))
    return {"LCULU1": lunar, "LCUOB1": phobos, "LCWCH1": chaingun, "LCWSL1": prism, "LCWSR1": launcher, "LCSREG2": regenerator, "NEXLCUMO": moon_wreck}[name]()


STUDY = {
    "LCUMO1": "Moon m1 · Modular combat hovercraft",
    "LCUMO2": "Moon m2 · Forward team fins",
    "LCUMO3": "Moon m3 · Extended stern and orange bars",
    "LCULU1": "Lunar m1 · Light scout and equipment carrier",
    "LCUOB1": "Phobos · Airborne observer",
    "LCWCH1": "20 mm Chaingun · Offset recoil",
    "LCWSR1": "Rocket Launcher · Outboard pod",
    "LCWSL1": "Electro-Cannon · Three cyan prisms",
    "LCSREG2": "Regenerator m2 · Support equipment",
    "NEXLCUMO": "Moon wreck · Shared by all three upgrades",
}
