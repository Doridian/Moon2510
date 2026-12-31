"""Articulated tools, radial equipment, standards and base installations."""

import math

import unit_ed_fleet
from unit_geometry import Part, Vec, casing, rod, shell, sub
from unit_lc_carriers import blade

SUPPORT = ("LCSOB1", "LCSOB2", "LCSREG1", "LCSREG3", "LCSSHR1", "LCSSHR2", "LCSBC1", "LCSUT", "LCCSB", "NEACTFLC", "UCSCBAN", "UCSWBAN", "LCCSD")


def radial(name: str) -> tuple[Part]:
    p = Part("LCREG" if "REG" in name else "LCORBIT")
    if "REG" in name:

        def ring(r: int, z: int) -> list[Vec]:
            return [(r * math.sin(i * math.pi / 3), -r * math.cos(i * math.pi / 3), z) for i in range(6)]

        a = ring(133, -187)
        for r, h, t in [
            (143, -155, 2 if name.endswith("3") else 0),
            (137, -143, 1),
            (73, -80, 5 if name.endswith("3") else 9),
            (44, -55, 7),
            (12, -19, 1),
            (4, -11, 0),
        ]:
            b = ring(r, h)
            p.loft(a, b, [t] * 6, 1 if r == 4 else None, 1 if h == -155 else None)
            a = b
        return (p,)
    detector = "OB" in name
    if detector:
        rod(p, (0, 0, -54), (0, 0, -32), 21, 0, 12, 6, 2, start_cap=1)
    else:
        rod(p, (0, 0, -76), (0, 0, -33), 44, 1, 34, 6, 8, start_cap=0)
    for i in range(3):
        a = math.tau * i / 3

        def at(x: float, y: float, z: float, angle: float = a) -> Vec:
            return (x * math.cos(angle) - y * math.sin(angle), x * math.sin(angle) + y * math.cos(angle), z)

        if detector:
            blade(p, 1, 2, [at(2, 0, -33), at(126, -43, -87), at(200, 0, -64), at(126, 43, -87)], 8)
            if name.endswith("2"):
                blade(p, 1, 0, [at(4, 8, -43), at(116, 57, -84), at(76, 131, -73), at(-9, 131, -88)], 6)
        else:
            for x, y, h, r, z, t in [(25, 92, -33, 28, -85, 2), (92, 203, -85, 61, -162, 6), (203, 282, -162, 52, -207, 7)]:
                p.loft(
                    [at(x, -r, h - 27), at(y, -r, z - 21), at(y, r, z - 21), at(x, r, h - 27)],
                    [at(x, -r * 0.75, h), at(y, -r * 0.85, z), at(y, r * 0.85, z), at(x, r * 0.75, h)],
                    [0, 1, 0, 1],
                    t,
                    1,
                )
            # Each skirt folds back toward the hub as it splays sideways.
            first = len(p.vertices)
            for side in (-1, 1):
                blade(p, side, 9, [(30, 17, -41), (275, 41, -219), (98, 82, -184)], 8, 0)
                blade(p, side, 6, [(30, 17, -41), (98, 82, -184), (71, 41, -163)], 8, 1)
            for v in p.vertices[first:]:
                x0, y0, z0 = v.position
                v.position = at(x0, y0, z0)
                v.normal = at(*v.normal)
            if name.endswith("2"):
                rod(p, at(85, 0, -86), at(225, 0, 67), 31, 0, 3, 6, 2)
    return (p,)


def grabber() -> tuple[Part, ...]:
    p, a, b = Part("LCMOON"), Part("LCMOON"), Part("LCMOON")
    # Forked cradle. Leave clearance through the centre for the folding boom.
    casing(p, (-147, -66, 52, -9), (-135, -76, 43, 27), 0, 6, floor=1)
    for side in (-1, 1):
        blade(p, side, 5, [(-137, 38, 32), (120, 39, 32), (121, 55, 32), (-89, 138, 32)], 41, 0)
        blade(p, side, 2, [(-145, 30, 31), (-82, 49, 31), (-89, 138, 32), (-148, 51, 32)], 39, 0)
        rod(p, (-76, side * 36, 13), (-76, side * 78, 13), 20, 1, 19, 8, 6)
    rod(p, (-76, 0, 26), (-76, 0, 38), 56, 0, 51, 8, 6)
    shell(a, [(-33, 44, -4, 43), (3, 44, -4, 66), (198, 44, -4, 66), (236, 39, -4, 46)], 0, 5, 1, 1)
    rod(a, (3, -49, 23), (3, 48, 23), 22, 1, 22, 8, 2, start_cap=2)
    shell(b, [(-8, 26, -13, 21), (148, 40, -16, 26), (224, 8, -17, 1)], 0, 2, 1, 1, 10)

    def jaw(s: int) -> tuple[Part, Part]:
        link, end = Part("LCMOON"), Part("LCMOON")
        rod(link, (-32, 4 * s, 0), (39, 115 * s, 0), 16, 0, 14, 6, 1, start_cap=1)
        rod(end, (-9, 31 * s, -19), (-9, 31 * s, 17), 31, 0, 29, 8, 6, start_cap=1)
        blade(end, s, 2, [(-23, 12, 17), (116, -54, 15), (128, -27, 15), (7, 53, 17)], 33)
        return link, end

    return p, *jaw(1), a, b, *jaw(-1)


def hook() -> tuple[Part, ...]:
    p, b, q = Part("LCDIGGER"), Part("LCDIGGER"), Part("LCTALON")
    rod(p, (0, 0, 8), (0, 0, 19), 12, 7, 9, 6, 0, start_cap=1)
    rod(b, (0, 0, -6), (0, 0, 150), 24, 7, 23, 8, 1, start_cap=1)
    rod(q, (0, 0, -4), (0, 0, 204), 32, 4, 29, 8, 7, start_cap=1)
    casing(q, (-160, 159, 86, -19), (-154, 154, 82, 14), 7, 9, floor=5)
    for x in (-82, 82):
        casing(q, (x - 59, x + 59, 60, -24), (x - 64, x + 64, 63, -17), 7, 5, floor=12)
    for s in (-1, 1):
        for x in (-85, 85):
            blade(q, s, 12, [(x - 74, 72, 16), (x + 74, 72, 16), (x + 42, 228, -51), (x - 42, 228, -51)], 22, 12)
    return p, b, q


def banner(name: str) -> tuple[Part, ...]:
    p = Part("LCARRAY")
    flag = name == "NEACTFLC"
    large = name == "UCSCBAN"
    if not flag:
        # A broader triangular foot supports the rotating octagonal banner.
        end = 91 if large else 32
        p.loft([(-111, 0, -7), (end, -76, -7), (end, 75, -7)], [(-12, 0, 16), (11, -10, 16), (11, 9, 16)], [7] * 3, 2, 1)
        rod(p, (2, -1, 10), (2, -1, 55), 14, 7, 9, 8, 2, start_cap=1)
        rod(p, (2, -1, 51), (2, -1, 323 if large else 223), 5 if large else 9, 2, 4, 8, 7)
    else:
        p.loft([(-111, 0, 4), (36, -79, 4), (36, 79, 4)], [(-23, 0, 44), (17, -16, 44), (17, 16, 44)], [0] * 3, 7, 1)
        rod(p, (0, 0, 42), (0, 0, 956), 11, 7, 4, 8, 2)
        _, *panels = unit_ed_fleet.flag()
        for q in panels:
            q.texture = Part("NEABANERLC", 1).texture
        return p, *panels
    if large:
        q = Part("Banner", 1)
        rim = [(-110, -38), (-63, -115), (63, -115), (110, -38), (110, 38), (63, 115), (-63, 115), (-110, 38)]
        for side in (-1, 1):
            q.face(0, [(x, 6 * side - 1, z) for x, z in rim], (0, side, 0), [(0.5 + x / 220, 0.5 - z / 230) for x, z in rim])
        for (x, z), (xx, zz) in zip(rim, rim[1:] + rim[:1]):
            q.face(0, [(x, -7, z), (xx, -7, zz), (xx, 5, zz), (x, 5, z)], (zz - z, 0, x - xx))
        return p, q
    panels = []
    for index in range(3):
        q = Part("Banner", 1, inset=0.38)
        # Alternate the shear at the three animated seams.
        for j in range(2):
            a, b = (0, 9) if index == 1 else (9, 0)
            lo, hi = a + (b - a) * j / 2, a + (b - a) * (j + 1) / 2
            for side in (-1, 1):
                q.face(
                    0,
                    [(-27 * j, 3 * j, -172 + lo), (-27 * j - 27, 3 - 3 * j, -172 + hi), (-27 * j - 27, 3 - 3 * j, -47 + hi), (-27 * j, 3 * j, -47 + lo)],
                    (0, side, 0),
                )
        panels.append(q)
    return p, *panels


def solar() -> tuple[Part, ...]:
    p = Part("LCSOLAR")
    # The leaves pivot on the ends of two solid triangular hinge plates.
    for side in (-1, 1):
        a, b, c = (-7, side * 13, 161), (167, side * 13, 16), (96, side * 116, 106)
        foot = (5, 64 * side, -2)
        for x0, x1, x2, inside, tile in [(a, b, c, foot, 12), (a, foot, c, b, 12), (b, c, foot, a, 12), (a, b, foot, c, 1)]:
            p.face(tile, [x0, x1, x2], sub(x0, inside), [(0, 1), (1, 1), (0.5, 0)])
        rod(p, a, b, 8, 7, 8, 6, 0, start_cap=0)
        for x, z in [(30, 141), (141, 48)]:
            rod(p, (x, 0, z), (x, side * 59, z), 12, 7, 12, 8, 2)
            rod(p, (x, side * 47, z), (x, side * 63, z), 16, 0, 13.5, 8, 7)
    rod(p, (-38, 0, 21), (34, 0, -40), 23, 7, 23, 6, 2, start_cap=2)
    rod(p, (5, -63, -2), (5, 63, -2), 22, 0, 22, 8, 7, start_cap=7)
    wings = []
    for s in (-1, 1):
        q = Part("LCSOLAR")
        for j in range(4):
            u = j / 4
            w = (j + 1) / 4

            def point(t: float, y: float, f: float, side: int = s) -> Vec:
                return (-213 + 447 * t + 479 * f, side * y, 232 + 42 * t - 406 * f)

            for side in (-1, 1):
                y = 8 + side * 7
                if j:
                    q.face(5, [point(u, y, 0), point(w, y, 0), point(0, y, w), point(0, y, u)], (0, s * side, 0))
                else:
                    q.face(5, [point(0, y, 0), point(w, y, 0), point(0, y, w)], (0, s * side, 0), [(0, 0), (1, 0), (0, 1)])
        for start, end in [((-213, 8 * s, 232), (234, 8 * s, 274)), ((234, 8 * s, 274), (266, 8 * s, -174)), ((266, 8 * s, -174), (-213, 8 * s, 232))]:
            rod(q, start, end, 8, 7, 8, 5)
        wings.append(q)
    return p, *wings


def array() -> tuple[Part, ...]:
    p = Part("LCSPIRE")
    # Faceted flared tower cut back to the rear, with a thin forward lance.
    rod(p, (-22, 0, 0), (-107, 0, 477), 445, 0, 306, 10, 0, start_cap=1)
    rod(p, (-107, 0, 475), (-135, 0, 609), 308, 0, 239, 10, 7)

    # Facet the mast so each panel carries a full-height recessed channel.
    def mast(z: float) -> list[Vec]:
        t = (z - 607) / 711
        radius = 216 - 113 * t
        return [(-135 + 30 * t + radius * math.cos(i * math.pi / 4), radius * math.sin(i * math.pi / 4), z) for i in range(8)]

    p.loft(mast(607), mast(1318), [0, 3] * 4, 1, 1)
    for z, r in [(640, 220), (969, 167), (1208, 129)]:
        x = -135 + 30 * (z - 607) / 711
        rod(p, (x, 0, z), (x, 0, z + 24), r, 4, r - 4, 8, 7, start_cap=1)
    # A broad cowl spans the three receivers beneath the lance.
    casing(p, (-214, 85, 153, 1252), (-205, 122, 211, 1418), 0, 7, floor=1)
    casing(p, (-220, 127, 222, 1402), (-61, 66, 96, 1605), 0, 7, floor=1)
    for side in (-1, 1):
        blade(p, side, 0, [(-238, 69, 1419), (-61, 65, 1606), (36, 215, 1564), (-109, 317, 1457)], 76, 7)
        blade(p, side, 3, [(-208, 105, 1442), (-73, 91, 1592), (8, 209, 1559), (-108, 288, 1464)], 18, 0)
    casing(p, (-256, 81, 84, 1407), (-30, 45, 76, 1654), 0, 8, floor=1)
    rod(p, (14, 0, 1548), (744, 0, 2235), 69, 7, 3, 7, 2)
    for s in (-1, 1):
        rod(p, (-72, 53 * s, 1310), (328, 271 * s, 1692), 66, 0, 5, 6, 7)
        rod(p, (40, 33 * s, 1434), (570, 74 * s, 1620), 44, 0, 4, 6, 7)
        for j in range(3):
            x = -270 + 165 * j
            rod(p, (x, s * (392 - abs(x) * 0.39), 16), (x * 0.54 - 65, s * (261 - abs(x) * 0.22), 475), 35, 0, 18, 6, 7)
    glow = Part("LCLS", 1, inset=0)
    for i in (-1, 0, 1):
        angle = i * math.pi / 4

        def at(x: float, y: float, z: float, a: float = angle) -> Vec:
            return (-x * math.cos(a) + y * math.sin(a), x * math.sin(a) + y * math.cos(a), z)

        def bank(x: float, h: float, depth: float, w: float, rise: float, tile: int) -> None:
            low = [at(x + depth, -w, h), at(x - depth, -w, h), at(x - depth, w, h), at(x + depth, w, h)]
            top = [
                at(x + depth * 0.85, -w * 0.8, h + rise),
                at(x - depth * 0.85, -w * 0.8, h + rise),
                at(x - depth * 0.85, w * 0.8, h + rise),
                at(x + depth * 0.85, w * 0.8, h + rise),
            ]
            p.loft(low, top, [0, 7, 0, 3], tile, 1)

        # The lower outriggers terminate in three canted rectangular collectors.
        bank(520, 367, 374, 111, 133, 0)
        bank(540, 478, 368, 87, 80, 7)
        for side in (-1, 1):
            rod(p, at(269, side * 84, 167), at(886, side * 122, 485), 54, 0, 39, 6, 7)
            rod(p, at(248, side * 65, 518), at(918, side * 65, 581), 19, 4, 16, 6, 7)
        bank(937, 459, 252, 240, 103, 3)
        bank(888, 553, 181, 162, 79, 6)
        for s in (-1, 1):
            rod(p, at(650, 182 * s, 528), at(1142, 190 * s, 585), 31, 0, 30, 6, 7, start_cap=1)
            for j in range(3):
                x = 772 + 144 * j
                rod(p, at(x, 189 * s, 579), at(x, 195 * s, 615), 36, 0, 28, 6, 7)
        # In the deployed pose each folded beam rises at 45 degrees.
        # The two side nodes have slightly different translations in the rig.
        origin = {-1: (-253, -278, 1097), 0: (-462, 2, 1091), 1: (-253, 280, 1088)}[i]

        def ray(t: float, centre: Vec = origin, a: float = angle) -> Vec:
            x, y, z = centre
            return x + t * math.cos(a), y - t * math.sin(a), z + t

        # Enclose the joint from below and seat both collars on the beam axis.
        bank(881 if i == 0 else 806, 571, 124, 114, 142, 3)
        rod(p, at(901 if i == 0 else 820, 0, 620), ray(-317), 120, 0, 106, 8, 7, start_cap=1)
        rod(p, ray(-355), ray(-206), 116, 6, 97, 10, 1, start_cap=1)
        rod(p, ray(-226), ray(-184), 103, 0, 83, 10, 8, start_cap=7)
        rod(p, ray(330), ray(206), 114, 6, 97, 10, 1, start_cap=1)
        rod(p, ray(226), ray(184), 103, 0, 83, 10, 8, start_cap=7)
        # Follow the tapered housing. The light runs along the outside
        # of the tube and stays clear of the moving beam in its bore.
        lens = []
        for along, offset, width in [(-334, 84, -48), (-334, 84, 48), (-254, 77, 48), (-254, 77, -48)]:
            x, y, z = ray(along)
            dx, dy, _ = at(offset, width, 0)
            lens.append((x + dx, y + dy, z + offset))
        glow.face(0, lens, (0, 0, 1), [(0.084, 0.935), (0.084, 0.638), (0.38, 0.638), (0.38, 0.935)])
    glow.face(
        0,
        [(-251, -53, 1420), (-251, 53, 1420), (-181, 53, 1496), (-181, -53, 1496)],
        (-1, 0, 1),
        [(0.084, 0.935), (0.084, 0.638), (0.38, 0.638), (0.38, 0.935)],
    )
    effects = []
    # At frames 21 and 71 the rig raises these nodes into their sockets.
    # Map each folded sheet onto its own stripe in the animated atlas.
    for i in (1, -1, 0):
        q = Part("LCSDI", 1, inset=0)
        c = math.sqrt(0.5) if i else 1
        sn = c * i
        u, du = (0.127, 0.11) if i else (0.377, 0.128)
        for side in (-1, 1):
            edge = []
            for t, j in [(-1, 0), (-1, side), (1, side), (1, 0)]:
                along = 199 * t - (24 if j else 0)
                edge.append((c * along + sn * j * 65, -sn * along + c * j * 65, 199 * t + (24 if j else 0)))
            q.face(0, edge, (0, 0, 1), [(u, 0.005), (u + du * side, 0.005), (u + du * side, 0.99), (u, 0.99)])
        effects.append(q)
    return p, *effects, glow


def parts(name: str) -> tuple[Part, ...]:
    if name in ("UCSCBAN", "UCSWBAN", "NEACTFLC"):
        return banner(name)
    build = {"LCSBC1": grabber, "LCSUT": hook, "LCCSB": solar, "LCCSD": array}.get(name)
    return build() if build else radial(name)
