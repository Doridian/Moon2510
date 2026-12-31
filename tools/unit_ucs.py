"""UCS material study. All dimensions are local to the individual animation nodes."""

from __future__ import annotations

import math

from unit_geometry import Part, Vec, casing, cross, rect, rod, shell, socket, sub

HULLS = ("UCSUSL1", "UCSUHL1", "UCSUML1", "UCSU4L1", "UCSUA11", "UCSUMI1")
GUNS = ("UCSWTCH1", "UCSWTSP1", "UCSWTSG1", "UCSWBHP1", "UCSWDSR1", "UCSWACH1", "UCSWBHC1", "UCSWTSR3")
BUILT = (*HULLS, *GUNS, "NEXUCSUSL1")
LABELS = dict(
    zip(
        BUILT,
        (
            "Tiger",
            "Panther",
            "Spider",
            "Grizzly",
            "Gargoyle",
            "Minelayer",
            "20 mm Chaingun",
            "Plasma Cannon",
            "Grenade Launcher",
            "Heavy Plasma Cannon",
            "Rocket Launcher · Grizzly",
            "20 mm Chaingun · Aircraft",
            "Double Cannon 120 mm",
            "Rocket Launcher upg.2",
            "Tiger wreck",
        ),
        strict=True,
    )
)
ASSEMBLIES = (
    "UCSUSL1+UCSWTCH1",
    "UCSUSL1+UCSWTSP1",
    "UCSUML1+UCSWTSG1",
    "UCSUHL1+UCSWBHP1",
    "UCSU4L1+UCSWDSR1+UCSWDSR1",
    "UCSUA11+UCSWACH1",
    "UCSUHL1+UCSWBHC1",
    "UCSUSL1+UCSWTSR3",
)

# Each finish uses this 4 x 4 layout so the comparison changes only the paint.
PLATE, SHADE, BONE, IRON, HATCH, VENT, STEEL, DARK, BRASS, BAND, TREAD, HUB, EYE, COLLAR, TRIM, PORT = range(16)


def team() -> Part:
    return Part("SideColor", 1)


def strut(p: Part, a: Vec, b: Vec, root: tuple[float, float], tip: tuple[float, float], tile: int, edge: int) -> None:
    """A tapered, four-sided girder. The wider faces run along the pivot axis."""
    axis = sub(b, a)

    def unit(v: Vec) -> Vec:
        length = math.hypot(*v)
        return v[0] / length, v[1] / length, v[2] / length

    side = unit(cross((0, 0, 1) if abs(axis[0]) + abs(axis[1]) > 0 else (1, 0, 0), axis))
    up = unit(cross(axis, side))

    def ring(c: Vec, size: tuple[float, float]) -> list[Vec]:
        pts = []
        for i, j in ((1, 1), (-1, 1), (-1, -1), (1, -1)):
            x, y, z = (w + i * size[0] * s + j * size[1] * u for w, s, u in zip(c, side, up))
            pts.append((x, y, z))
        return pts

    start, end = ring(a, root), ring(b, tip)
    for i, normal in enumerate((up, sub((0, 0, 0), side), sub((0, 0, 0), up), side)):
        j = (i + 1) % 4
        p.face(tile if i % 2 else edge, [start[i], end[i], end[j], start[j]], normal)
    p.face(IRON, start, sub(a, b))
    p.face(edge, end, axis)


def walker(heavy: bool, *, side_lights: bool = False, solid_nose: bool = False) -> tuple[Part, ...]:
    paint = "UBISON" if heavy else "USLATE"
    p = Part(paint)
    if heavy:
        casing(p, (-256, 150, 160, 470), (-294, 214, 144, 635), PLATE, HATCH)
        p.face(TRIM if solid_nose else VENT, [(152, -120, 478), (152, 120, 478), (207, 115, 614), (207, -115, 614)], (1, 0, 0))
        rod(p, (-59, 0, 632), (-59, 0, 638), 110, IRON, 100, 10, HUB)
        for s in (-1, 1):
            p.box(-253, -129, s * 94, s * 130, 632, 639, IRON, VENT)
    else:
        casing(p, (-127, 109, 174, 280), (-158, 154, 188, 390), STEEL, PLATE)
        if side_lights:
            for side in (-1, 1):
                p.face(EYE, [(-124, side * 176, 284), (108, side * 176, 284), (149, side * 189, 386), (-151, side * 189, 386)], (0, side, 0))
        else:
            p.face(EYE, [(111, -158, 285), (111, 158, 285), (153, 165, 386), (153, -165, 386)], (1, 0, 0))
        rod(p, (0, 0, 389), (0, 0, 412), 83, IRON, 80, 8, HUB)
        for s in (-1, 1):
            p.box(-130, -66, s * 100, s * 160, 389, 395, IRON, VENT)
    nodes = [p]
    # The two bipeds use opposite node orders. Knee and ankle centres are
    # in their parent's frame, even when the foot drops below ground.
    for s in (-1, 1) if heavy else (1, -1):
        thigh, shin, foot = Part(paint), Part(paint), Part(paint)
        if heavy:
            strut(thigh, (62, 0, 13), (-290, s * 52, -256), (40, 106), (60, 63), HATCH, SHADE)
            strut(thigh, (-25, s * 58, -33), (-249, s * 109, -224), (15, 45), (14, 30), TRIM, STEEL)
            rod(thigh, (0, -50, 0), (0, 50, 0), 67, IRON, sides=8, cap=HUB, start_cap=HUB)
            strut(shin, (-59, -s * 12, 26), (318, -s * 59, -236), (78, 96), (53, 39), PLATE, TRIM)
            rod(shin, (-7, -s * 55, 101), (335, -s * 78, -185), 22, COLLAR, 13, 6, IRON)
            rod(shin, (0, -89, 0), (0, 89, 0), 63, SHADE, sides=8, cap=HUB, start_cap=HUB)
            bottom = [(-218, s * 129, -59), (-186, -s * 112, -59), (248, -s * 89, -59), (155, s * 103, -59)]
            top = [(-111, s * 66, 70), (-106, -s * 56, 64), (121, -s * 47, 34), (72, s * 53, 37)]
            if s < 0:
                bottom.reverse()
                top.reverse()
            foot.loft(bottom, top, [SHADE, PLATE, BAND, PLATE], HATCH, TREAD)
            rod(foot, (0, -70, 0), (0, 70, 0), 45, IRON, sides=6, cap=HUB, start_cap=HUB)
        else:
            strut(thigh, (114, 0, 54), (-249, 0, -126), (13, 20), (48, 65), STEEL, SHADE)
            rod(thigh, (-249, -63, -122), (-249, 63, -122), 46, IRON, sides=7, cap=HUB, start_cap=HUB)
            strut(shin, (0, 0, 0), (305, 0, -166), (18, 17), (46, 36), STEEL, IRON)
            rod(shin, (46, 0, -44), (205, 0, -178), 13, COLLAR, 17, 5, IRON)
            strut(shin, (204, 0, -174), (244, 0, -132), (21, 14), (40, 22), IRON, STEEL)
            foot.face(BAND, [(-105, 0, 22), (66, s * 64, -11), (66, -s * 116, -11)], (0, 0, 1), [(0, 0.5), (1, 0), (1, 1)])
            strut(foot, (-67, 0, 11), (64, -s * 24, -12), (11, 12), (76, 6), IRON, BAND)
        nodes.extend((thigh, shin, foot))
    return tuple(nodes)


def spider(level: int = 1) -> tuple[Part, ...]:
    base, stripe = Part("USLATE"), team()
    casing(base, (-282, 280, 76, 139), (-298, 296, 94, 159), IRON, BAND, -11)
    rod(base, (0, 0, 158), (0, 0, 194), 99, IRON, 79, 8, HUB)
    rod(base, (0, 0, 88), (0, 0, 144), 54, IRON, sides=6, start_cap=HUB)
    for s in (-1, 1):
        base.box(min(s * 105, s * 285), max(s * 105, s * 285), -52, 30, 159, 165, IRON, SHADE)
        stripe.deck(0, s * 108, s * 281, -49, 27, 166)
    nodes = [base]
    # Alternating tripod frames move independently underneath the deck.
    for s in (1, -1):
        z = -16 if s == 1 else 13
        plate = Part("USLATE")
        corners = [(0, 359 * s, z), (-310, -179 * s, z), (310, -179 * s, z)]
        if s < 0:
            corners.reverse()
        plate.loft([(x, y, h - 7) for x, y, h in corners], corners, [IRON] * 3, BRASS, SHADE)
        for x, y, h in corners:
            tx, ty = -y * 0.064, x * 0.064
            plate.face(
                BAND,
                [(tx * 2, ty * 2, h + 1), (x * 0.91 + tx, y * 0.91 + ty, h + 1), (x * 0.91 - tx, y * 0.91 - ty, h + 1), (-tx * 2, -ty * 2, h + 1)],
                (0, 0, 1),
            )
        nodes.append(plate)
        for x, y in [(0, 1), (-0.866, -0.5), (0.866, -0.5)] if s == 1 else [(-0.866, 0.5), (0.866, 0.5), (0, -1)]:
            p = Part("USLATE")
            knee = 96 if y == -1 else 122
            strut(p, (-10 * x, -10 * y, 4), (x * knee, y * knee, 103), (37, 29), (12, 12), STEEL, SHADE)
            strut(p, (x * knee, y * knee, 106), (x * 193, y * 193, -120), (13, 13), (2, 2), IRON, STEEL)
            rod(p, (x * knee - 17 * y, y * knee + 17 * x, 104), (x * knee + 17 * y, y * knee - 17 * x, 104), 18, IRON, sides=6, cap=HUB, start_cap=HUB)
            if level > 1:
                for band in range(level):
                    a = 0.17 + band * 0.12
                    r = knee + (193 - knee) * a
                    rod(p, (r * x, r * y, 106 - 226 * a), ((r + 4) * x, (r + 4) * y, 94 - 226 * a), 17 - 10 * a, STEEL, sides=6, cap=IRON)
            nodes.append(p)
    return *nodes, stripe


def grizzly_arch(p: Part) -> None:
    """Two hollow cheeks straddle the centre runner throughout its stroke."""
    # The foot rises up to 74 above its local height. Leave the channel
    # open end to end, including the underside, and carry the roof above it.
    for side in (-1, 1):
        low = [(-278, 152 * side, 89), (319, 152 * side, 89), (319, 195 * side, 89), (-278, 195 * side, 89)]
        high = [(-202, 24 * side, 295), (287, 24 * side, 295), (287, 196 * side, 295), (-202, 196 * side, 295)]
        if side < 0:
            low.reverse()
            high.reverse()
        p.loft(low, high, [IRON, PLATE, SHADE, PLATE] if side > 0 else [SHADE, PLATE, IRON, PLATE], None, IRON)
        p.face(BAND, [(320, 152 * side, 89), (320, 174 * side, 89), (288, 46 * side, 295), (288, 24 * side, 295)], (1, 0, 1))
    casing(p, (-202, 287, 227, 295), (-195, 284, 298, 313), SHADE, HATCH)
    # The narrow tongue slides between two guides as the foot drops.
    for side in (-1, 1):
        p.loft(rect(-215, 253, 5, 199, side * 16), rect(-198, 271, 5, 295, side * 16), [IRON] * 4, None, STEEL)


def grizzly(level: int = 1) -> tuple[Part, ...]:
    p, shoes, centre, trim = Part("UBISON"), Part("UBISON"), Part("UBISON"), team()
    if level == 1:
        p.loft(rect(-477, 507, 197, 89), rect(-340, 378, 216, 313), [VENT, IRON, VENT, PORT], HATCH, IRON)
        for side in (-1, 1):
            p.face(PLATE, [(508, side * 143, 89), (508, side * 198, 89), (379, side * 217, 313), (379, side * 18, 313)], (1, 0, 1))
            p.face(BAND, [(509, side * 144, 89), (509, side * 165, 89), (380, side * 41, 313), (380, side * 18, 313)], (1, 0, 1))
            p.box(-292, 315, side * 61, side * 146, 312, 320, SHADE, VENT)
    else:
        grizzly_arch(p)
    # A single bridge carries both launchers and the two coloured ends.
    p.loft(rect(-204, 249, 398, 296), rect(-90, 73, 372, 356), [IRON, BAND, IRON, BAND], HATCH, IRON)
    for side, y in ((1, 272), (-1, -273)):
        trim.face(0, [(-204, side * 399, 296), (249, side * 399, 296), (73, side * 373, 356), (-90, side * 373, 356)], (0, side, 1))
        rod(p, (-18, y, 353), (-18, y, 357), 81, IRON, sides=8, cap=HUB)
        # Two distinct swept runners share the moving outer node. Nothing
        # crosses the channel needed by the counter-travelling third leg.
        sole = [(-361, 198), (385, 198), (237, 399), (-212, 399)]
        neck = [(-187, 198), (214, 198), (207, 232), (-180, 232)]
        if level > 1:
            sole = [(-361, 198), (385, 198), (237, 495), (-212, 420)]
            neck = [(-136, 198), (87, 198), (82, 300), (-128, 300)]
        if side < 0:
            sole.reverse()
            neck.reverse()
        low = [(x, y * side, -62) for x, y in sole]
        edge = [(x, y * side, -41) for x, y in sole]
        top = [(x, y * side, 234 if level == 1 else 216) for x, y in neck]
        shoes.loft(low, edge, [SHADE] * 4, None, TREAD)
        if level > 1:
            # Divide the moving flank itself. An underlying grille used to
            # show through between and across the three non-planar plates.
            for i, tile in enumerate([IRON, PLATE, None, PLATE] if side > 0 else [None, PLATE, IRON, PLATE]):
                if tile is None:
                    continue
                j = (i + 1) % 4
                dx, dy, _ = sub(edge[j], edge[i])
                shoes.face(tile, [edge[i], edge[j], top[j], top[i]], (dy, -dx, 0))
            shoes.face(STEEL, top, (0, 0, 1))

            def cheek(t: float, s: int = side) -> tuple[Vec, Vec]:
                return (-212 + 449 * t, s * (420 + 75 * t), -41), (-128 + 210 * t, s * 300, 216)

            seams = (0, 0.325, 0.342, 0.658, 0.675, 1)
            panels = (BAND, IRON, TRIM, IRON, BAND) if level == 2 else (STEEL, IRON, STEEL, IRON, STEEL)
            for i, tile in enumerate(panels):
                a, b = cheek(seams[i])
                c, d = cheek(seams[i + 1])
                shoes.face(tile, [a, c, d, b], (0, side, 1))
        else:
            shoes.loft(edge, top, [IRON, PLATE, VENT, PLATE] if side > 0 else [VENT, PLATE, IRON, PLATE], STEEL)
            for x in (-131, 138):
                shoes.face(TRIM, [(x - 18, side * 386, -14), (x + 18, side * 386, -14), (x + 18, side * 250, 209), (x - 18, side * 250, 209)], (0, side, 1))

    if level > 1:
        centre.loft(rect(-299, 299, 172, -62), rect(-299, 299, 172, -38), [SHADE] * 4, None, TREAD)
        centre.loft(rect(-299, 299, 172, -38), rect(-149, 149, 22, 122), [BAND, SHADE, BAND, SHADE], IRON)
        centre.box(-148, 148, -10, 10, 121, 218, COLLAR, STEEL)
        return p, shoes, centre, trim

    # The diamond sole carries through the entire turn. A narrow sliding
    # post stays inside the cabin when the sole lifts off the ground.
    def diamond(r: float, z: float) -> list[Vec]:
        return [(r, 0, z), (0, r, z), (-r, 0, z), (0, -r, z)]

    centre.loft(diamond(176, -62), diamond(176, -38), [SHADE] * 4, None, TREAD)
    centre.loft(diamond(176, -38), diamond(46, 161), [BAND] * 4, IRON)
    centre.loft(diamond(46, 161), diamond(31, 236), [STEEL] * 4, IRON)
    return p, shoes, centre, trim


def gargoyle_skin(p: Part, level: int = 1) -> None:
    """Continuous keel, cheeks and roof sharing one ring at each station."""
    # x, belly half-width and height, chine half-width and height, roof half-width and height.
    sections = [
        (-407, 50, 108, 83, 169, 42, 201),
        (-329, 54, 110, 90, 181, 48, 213),
        (-96, 63, 91, 117, 183, 66, 235),
        (135, 76, 78, 152, 181, 78, 258),
        (199, 78, 76, 160, 178, 66, 239),
        (234, 78, 74, 135, 172, 53, 229),
        (295, 68, 86, 94, 161, 43, 167),
        (342, 46, 104, 53, 110, 34, 120),
    ]
    if level == 2:
        sections = [
            (-392, 50, 107, 83, 166, 42, 198),
            (-314, 54, 108, 90, 179, 47, 217),
            (-82, 64, 92, 117, 182, 63, 249),
            (150, 76, 77, 152, 180, 78, 278),
            (214, 78, 74, 160, 176, 65, 260),
            (249, 78, 72, 135, 168, 53, 250),
            (310, 69, 83, 94, 159, 43, 166),
            (357, 46, 102, 53, 108, 34, 118),
        ]
    if level == 3:
        sections = [
            (-437, 53, 105, 86, 163, 44, 198),
            (-352, 56, 108, 98, 177, 50, 215),
            (-98, 69, 78, 126, 181, 67, 252),
            (155, 79, 39, 163, 177, 86, 286),
            (225, 82, 20, 175, 174, 72, 266),
            (263, 85, 15, 140, 170, 56, 254),
            (329, 59, 34, 102, 155, 45, 166),
            (348, 42, 45, 59, 70, 37, 81),
        ]
    previous: list[Vec] = []
    uv: list[tuple[float, float]] = [(0.18, 1), (0.82, 1), (1, 0.45), (0.8, 0), (0.2, 0), (0, 0.45)]
    for x, w, z, a, h, b, roof in sections:
        ring: list[Vec] = [(x, -w, z), (x, w, z), (x, a, h), (x, b, roof), (x, -b, roof), (x, -a, h)]
        if not previous:
            p.face(VENT, ring, (-1, 0, 0), uv)
        else:
            cap = SHADE if x <= 135 or x > 234 else PLATE
            for i, tile in enumerate((IRON, SHADE, PLATE, cap, PLATE, SHADE)):
                j = (i + 1) % 6
                _, dy, dz = sub(ring[j], ring[i])
                p.face(tile, [previous[i], ring[i], ring[j], previous[j]], (0, dz, -dy))
        previous = ring
    p.face(IRON, previous, (1, 0, 0), uv)


def gargoyle_inlay(p: Part, level: int) -> None:
    """Pale keyline around a tapered dorsal panel, then a short nose panel."""
    # Follow every change of slope so the line stays visible at the crest.
    spine = (
        [(-266, 224, 29), (-82, 250, 36), (56, 268, 42), (150, 279, 8), (196, 266, 8), (214, 261, 42), (249, 251, 41), (310, 167, 37), (335, 142, 34)]
        if level == 2
        else [(-300, 224, 29), (-98, 253, 37), (53, 274, 43), (155, 287, 8), (202, 274, 8), (225, 267, 44), (263, 255, 42), (329, 167, 37), (338, 127, 34)]
    )
    for i, ((x, h, w), (xx, hh, ww)) in enumerate(zip(spine, spine[1:])):
        # A thin connecting stripe joins the two framed recesses.
        if 2 <= i <= 4:
            p.face(STEEL, [(x, -8, h + 3), (xx, -8, hh + 3), (xx, 8, hh + 3), (x, 8, h + 3)], (0, 0, 1))
            continue
        p.face(STEEL, [(x, -w, h + 2), (xx, -ww, hh + 2), (xx, ww, hh + 2), (x, w, h + 2)], (0, 0, 1))
        a = 6 if i in (0, 5) else 0
        b = 6 if i in (1, 7) else 0
        slope = (hh - h) / (xx - x)
        start = h + 4 + a * slope
        end = hh + 4 - b * slope
        p.face(IRON, [(x + a, 6 - w, start), (xx - b, 6 - ww, end), (xx - b, ww - 6, end), (x + a, w - 6, start)], (0, 0, 1))


def gargoyle(level: int = 1) -> tuple[Part, ...]:
    p, fins, flame = Part("UAERO"), team(), Part("UCSEN", 1, inset=0)
    gargoyle_skin(p, level)
    # The aircraft crossbars sit aft of the mount origin, at local x=-43.
    if level > 1:
        x, z = (235, 62) if level == 2 else (229, 6)
        casing(p, (x - 26, x + 34, 29, z), (x - 47, x + 63, 46, z + 37), IRON, SHADE)
    dx, reach, spread, fin, tail = ((0, 0, 0, 0, -412), (15, 0, 54, 0, -399), (20, 19, 82, 52, -447))[level - 1]
    if level > 1:
        gargoyle_inlay(p, level)
    else:
        p.face(HATCH, [(144, -53, 257), (144, 53, 257), (228, 39, 233), (228, -39, 233)], (0, 0, 1))
        p.face(SHADE, [(237, -38, 228), (237, 38, 228), (328, 31, 137), (328, -31, 137)], (1, 0, 1))
    for s in (-1, 1):
        # Each wing is one closed hooked plate. Keep the slot between
        # its tip and the raised cheek behind the nose.
        wing: list[Vec] = [
            (x, s * y, 186)
            for x, y in [
                (-329 + dx - reach * 2, 64),
                (-97 + dx, 64),
                (-79 + dx, 161 + reach),
                (189 + dx, 189 + spread),
                (149 + dx, 219 + spread),
                (-158 + dx - reach, 243 + spread),
            ]
        ]
        under = [(x, y, z - 13) for x, y, z in wing]
        for i, a in enumerate(wing):
            j = (i + 1) % len(wing)
            edge_x, dy, _ = sub(wing[j], a)
            p.face(SHADE, [under[i], under[j], wing[j], a], (s * dy, -s * edge_x, 0))
        for section in [wing, under]:
            outside = (0, 0, 1 if section is wing else -1)
            for indices in ((0, 1, 2, 5), (5, 2, 3, 4)):
                p.face(PLATE, [section[i] for i in indices], outside)
        if level == 1:
            p.face(VENT, [(-173, s * 117, 187), (-107, s * 117, 187), (-105, s * 151, 187), (-164, s * 151, 187)], (0, 0, 1))
        # Sloping twin tail planes carry the player colour on both sides.
        top = [(-395, s * 149, 259), (-380, s * 165, 276), (-131, s * 122, 233), (-101, s * 79, 190), (-289, s * 79, 190)]
        if level > 1:
            top = [(x + dx - reach * 2 if x < -200 else x + dx, y * (1.1 if level == 3 else 1), z + fin if z > 200 else z) for x, y, z in top]
        for sign in (-1, 1):
            fins.face(0, top, (0, s * sign, 0), [(0, 0.2), (0.06, 0), (0.86, 0.5), (1, 1), (0.35, 1)])
    p.origin = (dx - 2 * reach, 0, 0)
    p.box(-376, -266, -35, 35, 200, 221, IRON, VENT if level == 1 else BAND)
    p.origin = (0, 0, 0)
    flame.origin = (tail + 412, 0, 0)
    flame.face(
        0, [(-412, -88, 211), (-412, 84, 211), (-421, 84, 107), (-421, -88, 107)], (-1, 0, 0), [(0.001, 0.759), (0.246, 0.759), (0.246, 0.991), (0.001, 0.991)]
    )
    return p, fins, flame


def minelayer(twin: bool = False) -> tuple[Part, ...]:
    p, spindle, vane, skirt = Part("UDUNE"), Part("UDUNE"), Part("UDUNE"), team()
    casing(p, (-296, 211, 174, 68), (-294, 223, 144, 118), IRON, BAND)
    if twin:
        p.origin = (0, 0, -16)
    casing(p, (-122, 223, 118, 116), (-96, 130, 84, 272), PLATE, HATCH)
    p.face(IRON, [(145, -70, 249), (145, 70, 249), (167, 80, 212), (167, -80, 212)], (1, 0, 1))
    p.box(-53, 79, -49, 48, 271, 280, SHADE, PORT)
    if twin:
        p.box(-266, -99, -111, 110, 99, 204, SHADE, TRIM)
        casing(p, (-443, -244, 36, 140), (-415, -240, 33, 220), BAND, PLATE, 4)
        p.origin = (0, 0, 0)
        p.box(-381, -310, -33, 42, 49, 197, IRON, PORT)
        p.box(-366, -325, -64, 72, 50, 197, IRON, STEEL)
    else:
        p.box(-297, -99, -111, 110, 99, 204, VENT, TRIM)
        casing(p, (-471, -289, 44, 139), (-448, -291, 41, 220), HATCH, VENT, -69)
    # Local +X becomes down at frame 20. The motor swings up behind
    # the arm while the stepped cutter descends through the ground.
    for offset in (0, -179) if twin else (0,):
        spindle.origin = (0, offset, 0)
        rod(spindle, (-161, 0, 0), (-147, 0, 0), 27, IRON, 37, 8, start_cap=HUB)
        rod(spindle, (-147, 0, 0), (-53, 0, 0), 37, COLLAR, 42, 8)
        rod(spindle, (-53, 0, 0), (-21, 0, 0), 42, SHADE, 42, 8)
        for x in (-21, 5, 31):
            rod(spindle, (x, 0, 0), (x + 24, 0, 0), 42, STEEL, 30, 8)
            if x != 31:
                rod(spindle, (x + 24, 0, 0), (x + 26, 0, 0), 30, IRON, 42, 8)
        rod(spindle, (55, 0, 0), (78, 0, 0), 30, SHADE, 5, 8, STEEL)
    spindle.origin = (0, 0, 0)
    # The carriage slides down the inboard face of the fixed rear arm.
    if not twin:
        p.box(-421, -341, -39, -22, 47, 207, IRON, VENT)
        p.box(-406, -354, -23, 6, 50, 197, SHADE, STEEL)
    if twin:
        p.origin = (0, 0, -16)
        # A dark vision slit inset under a raised steel brow.
        p.face(DARK, [(151, -63, 241), (151, 63, 241), (162, 65, 224), (162, -65, 224)], (1, 0, 1))
        strut(p, (149, -72, 245), (149, 72, 245), (5, 4), (5, 4), STEEL, TRIM)
    else:
        p.face(VENT, [(149, -60, 244), (149, 60, 244), (166, 66, 217), (166, -66, 217)], (1, 0, 1))
    p.origin = (0, 0, 0)
    strut(p, (197, 0, 110), (330, 0, 94), (91, 9), (12, 8), SHADE, STEEL)
    rod(vane, (0, 0, -49), (0, 0, 35), 7, STEEL, sides=6)
    for side in (-1, 1):
        vane.face(BAND, [(-34 + side * 3, 73, 49), (67 + side * 3, -46, 49), (side * 3, 0, -49)], (side, side, 0), [(0, 0), (1, 0), (0.5, 1)])
    strut(vane, (-34, 73, 45), (67, -46, 45), (5, 5), (5, 5), BAND, STEEL)
    for s in (-1, 1):
        skirt.face(0, [(-309, s * 204, 70), (205, s * 204, 101), (67, s * 204, 184), (-309, s * 204, 116)], (0, s, 0))
        # Individually edged mudguards above the continuous team skirts.
        for i, tile in enumerate((BAND, PLATE if twin else VENT, HATCH, TRIM)):
            x = -309 + 94 * i
            z = 116 + 17 * i
            p.face(tile, [(x, s * 204, z), (x + 94, s * 204, z + 17), (x + 94, s * 104, z + 17), (x, s * 104, z)], (0, 0, 1))
        p.face(TRIM, [(67, s * 204, 184), (205, s * 204, 101), (205, s * 112, 101), (67, s * 112, 184)], (0, 0, 1))
        p.face(PORT, [(-80, s * 117, 136), (55, s * 117, 136), (55, s * 91, 243), (-80, s * 91, 243)], (0, s, 1))
        # Wrap a continuous belt around both idlers. Keep the wheel faces inset.
        y = s * 165
        profile = [(-305, 75), (-247, -2), (-149, -2), (-51, -2), (47, -2), (146, -2), (203, 91), (136, 102), (-238, 91)]
        for (x, z), (xx, zz) in zip(profile, profile[1:] + profile[:1]):
            tile = TREAD if z <= 75 else IRON
            p.face(tile, [(x, y - 37, z), (xx, y - 37, zz), (xx, y + 37, zz), (x, y + 37, z)], (zz - z, 0, x - xx))
        p.face(IRON, [(-247, s * 194, 4), (146, s * 194, 4), (191, s * 194, 90), (-284, s * 194, 74)], (0, s, 0))
        for x in (-239, -146, -52, 42, 135):
            rod(p, (x, s * 129, 47), (x, s * 200, 47), 46, DARK, sides=9, cap=IRON, start_cap=HUB)
            p.disc(HUB, (x, s * 201, 47), 32, 1, s, 9)
    return (p, vane, spindle, skirt) if twin else (p, spindle, vane, skirt)


def chaingun(air: bool, *, twin: bool = False) -> tuple[Part, ...]:
    p = Part("UBORE")
    if air:
        for y in (-165, 165) if twin else (-165,):
            strut(p, (-49, 0 if twin else 18, -2), (-49, y * 154 / 165, -2), (15, 9), (19, 11), BRASS, BRASS)
            rod(p, (-119, y, -3), (21, y, -3), 38, BRASS, 31, 8, IRON, start_cap=HUB)
            for x in (-96, -12):
                rod(p, (x, y, -3), (x + 11, y, -3), 38 if x == -96 else 34, STEEL, cap=IRON)
            rod(p, (16, y, -3), (115, y, -3), 14, IRON, 10)
            socket(p, (114, y, -3), 1, 12, 15, STEEL, DARK, DARK)
        return (p,)
    b, mark = Part("UBORE"), team()
    p.loft(rect(-206, 203, 116, 0, 109), rect(-169, 203, 116, 130, 109), [IRON, EYE, IRON, VENT], HATCH, IRON)
    p.box(53, 145, 64, 160, 130, 135, SHADE, VENT)
    # The outboard magazine has a low, pointed fairing below the sensor.
    for y in (-6, 225):
        p.face(PLATE, [(203, y, 0), (332, 120, 0), (203, 119, 131)], (1, y - 119, 1), [(0, 1), (1, 1), (0.5, 0)])
    p.face(IRON, [(203, -6, 0), (203, 225, 0), (332, 120, 0)], (0, 0, -1), [(0, 0), (0, 1), (1, 0.5)])
    for y in (-8, 226):
        s = 1 if y > 0 else -1
        mark.face(0, [(-206, y, 0), (203, y, 0), (203, y, 130), (-169, y, 130)], (0, s, 0))
    if twin:
        casing(p, (-92, 90, 20, 0), (-43, 41, 11, 107), PLATE, HATCH, -238)
        mark.deck(0, -43, 41, -249, -227, 108)
        rod(p, (0, -238, 78), (0, 0, 78), 17, STEEL, sides=6)
        for y in (-8, -103):
            casing(b, (-67, 80, 34, -20), (-48, 78, 24, 42), BRASS, BAND, y)
            rod(b, (72, y, 0), (215, y, 0), 16, STEEL, 13)
            rod(b, (80, y, 0), (105, y, 0), 20, COLLAR, 18, 8, STEEL)
            socket(b, (214, y, 0), 1, 16, 15, IRON, DARK, DARK)
        return p, b, mark
    casing(p, (-92, 90, 20, 0), (-43, 41, 11, 107), PLATE, HATCH, -176)
    mark.deck(0, -43, 41, -187, -165, 108)
    rod(p, (0, -176, 78), (0, 0, 78), 17, STEEL, sides=6)
    casing(b, (-96, 76, 38, -20), (-75, 70, 22, 35), BRASS, BAND)
    rod(b, (68, 0, 0), (186, 0, 0), 16, STEEL, 13)
    rod(b, (77, 0, 0), (108, 0, 0), 20, COLLAR, 18, 8, STEEL)
    socket(b, (185, 0, 0), 1, 16, 15, IRON, DARK, DARK)
    return p, b, mark


def plasma(p: Part, y: float, z: float, start: float, end: float, r: float) -> None:
    # The UCS emitter reads as a dark needle with two open spans between
    # flared silver cones. The carrier and the rod recoil independently.
    length = end - start
    rod(p, (start, y, z), (end, y, z), r * 0.27, IRON, 1, 6, STEEL)
    for at, scale in ((0, 1), (0.46, 0.66)):
        x = start + length * at
        rod(p, (x, y, z), (x + length * 0.26, y, z), r * scale, IRON, r * 0.1, 6, IRON, start_cap=DARK)
        rod(p, (x - 5, y, z), (x + 3, y, z), r * scale * 1.02, STEEL, r * scale, 6, STEEL, start_cap=DARK)
        rod(p, (x + length * 0.13, y, z), (x + length * 0.155, y, z), r * (scale * 0.5 + 0.093), STEEL, r * (scale * 0.40 + 0.105), 6)


def plasma_gun(heavy: bool, *, twin: bool = False) -> tuple[Part, ...]:
    p, b, mark = Part("UBORE"), Part("UBORE"), team()
    if heavy:
        casing(p, (-296, 296, 234, 0), (-294, 211, 209, 91), PLATE, HATCH)
        p.box(124, 192, -164, 164, 90, 96, SHADE, VENT)
        upper = [(-291, 3, 275), (-16, 3, 229), (-16, 166, 229), (-291, 166, 275)]
        p.loft(rect(-291, 106, 120, 90, 80), upper, [SHADE, VENT, PLATE, HATCH], None)
        mark.face(0, upper, (0, 0, 1))
        rod(p, (-119, -116, 172), (-119, 22, 172), 31, STEEL, sides=6)
        casing(b, (-155, 142, 83, -33), (-155, 142, 63, 48), BRASS, HATCH)
        b.box(-126, 24, -47, 45, 48, 55, IRON, PORT)
        b.box(55, 118, -45, 44, 48, 53, SHADE, VENT)
        b.face(VENT, [(-156, -55, -20), (-156, 55, -20), (-156, 50, 37), (-156, -50, 37)], (-1, 0, 0))
        rod(b, (-211, 5, 1), (203, 5, 1), 26, COLLAR, 27, 6, STEEL, start_cap=IRON)
        plasma(b, 5, 1, 203, 546, 74)
        return p, b, mark
    arm = Part("UBORE")
    # A triangular crown flows straight into a swept prow, flanked by
    # two thin prongs. The dark central inlay follows the forward slope.
    a, bow, crown = (-159, 0, 160), (240, 0, 9), (62, 0, 160)
    for side in (-1, 1):
        tail = (-211, side * 114, 9)
        corner = (101, side * 174, 9)
        shoulder = (62, side * 102, 160)
        p.face(PLATE, [tail, corner, shoulder, a], (0, side, 1))
        p.face(BRASS, [corner, bow, shoulder], (1, side, 1), [(0, 1), (1, 1), (0, 0)])
        p.face(PLATE, [a, shoulder, crown], (0, 0, 1), [(0, 0), (1, 1), (1, 0)])
        p.face(BRASS, [crown, shoulder, bow], (1, 0, 1), [(0, 0), (0, 1), (1, 0)])
    p.face(SHADE, [(-211, -114, 9), (-211, 114, 9), a], (-1, 0, 1), [(0, 1), (1, 1), (0.5, 0)])
    p.face(IRON, [(-211, -114, 9), (101, -174, 9), bow, (101, 174, 9), (-211, 114, 9)], (0, 0, -1), [(0, 0.16), (0.7, 0), (1, 0.5), (0.7, 1), (0, 0.84)])
    p.face(IRON, [(62, -21, 161), (62, 21, 161), (232, 0, 17)], (1, 0, 1), [(0, 0), (0, 1), (1, 0.5)])
    p.box(-152, 62, -21, 21, 159, 174, IRON, HATCH)
    mark.deck(0, -152, 62, -20, 20, 175)
    if not twin:
        p.loft(
            [(-164, 2, 18), (72, 97, 18), (75, 215, 58), (-186, 222, 58)],
            [(-163, 2, 126), (72, 97, 126), (76, 174, 131), (-185, 182, 131)],
            [IRON, PLATE, SHADE, PLATE],
            TRIM,
            IRON,
        )
    for s in (-1, 1):
        strut(p, (74, s * 76, 31), (245, s * 127, 32), (25, 11), (22, 13), BRASS, BAND)
        strut(p, (244, s * 127, 32), (383, s * 72, 17), (22, 13), (3, 2), STEEL, BRASS)
    if twin:
        nodes = [p]
        for side, y, end in ((1, -29, 466), (-1, 25, 458)):
            arm, b = Part("UBORE"), Part("UBORE")
            rod(arm, (-61, 0, 87), (-61, side * 297, 87), 20, IRON, sides=6, cap=STEEL)
            casing(arm, (-144, 15, 54, 72), (-144, 15, 46, 149), BRASS, HATCH, side * 305)
            arm.box(-121, -33, side * 332, side * 270, 149, 154, IRON, VENT)
            rod(b, (end - 601, y, 100), (end - 284, y, 100), 18, COLLAR, sides=6, start_cap=STEEL)
            plasma(b, y, 100, end - 284, end, 57)
            nodes.extend((arm, b))
        return *nodes, mark
    rod(arm, (-61, -293, 87), (-61, 0, 87), 20, IRON, sides=6, cap=STEEL)
    casing(arm, (-144, 15, 54, 72), (-144, 15, 46, 149), BRASS, HATCH, -305)
    arm.box(-121, -33, -332, -270, 149, 154, IRON, VENT)
    rod(b, (-204, -281, 100), (113, -281, 100), 18, COLLAR, sides=6, start_cap=STEEL)
    plasma(b, -281, 100, 113, 397, 57)
    return p, arm, b, mark


def grenades(triple: bool = False) -> tuple[Part, ...]:
    p, b, mark = Part("USLATE"), Part("USLATE"), team()
    # A high, wide rear shoulder falls away to the narrow muzzle end.
    p.loft(
        [(-145, -148, 1), (163, -127, 1), (163, 136, 1), (-145, 157, 1)],
        [(-73, -118, 162), (134, -89, 73), (134, 98, 73), (-73, 127, 162)],
        [PLATE, VENT, PLATE, IRON],
        SHADE,
        IRON,
    )
    # The coloured spine sits above a recessed bronze deck.
    for side in (-1, 1):
        p.face(BRASS, [(-62, 5 + side * 55, 159), (120, 5 + side * 30, 81), (120, 5 + side * 83, 81), (-62, 5 + side * 110, 159)], (1, 0, 1))
        p.face(IRON, [(-23, 5 + side * 44, 173), (49, 5 + side * 57, 150), (31, 5 + side * 57, 106), (-50, 5 + side * 44, 151)], (0, side, 0))
        p.face(SHADE, [(49, 5 + side * 57, 150), (144, 5 + side * 16, 95), (154, 5 + side * 20, 24), (31, 5 + side * 57, 106)], (1, side, 0))
    p.face(PLATE, [(144, -11, 95), (144, 21, 95), (154, 25, 24), (154, -15, 24)], (1, 0, 1))
    p.face(SHADE, [(-50, -39, 151), (-50, 49, 151), (-23, 49, 173), (-23, -39, 173)], (-1, 0, 1))
    for s in (-1, 1):
        y = 5 + s * 66
        casing(p, (-197, -81, 47, 25), (-145, -87, 46, 143), IRON, VENT, y)
        rod(p, (-131, y - 50, 119), (-131, y + 50, 119), 31, IRON, sides=8, cap=HUB, start_cap=HUB)
    mark.face(0, [(-23, -39, 173), (-23, 50, 173), (49, 62, 150), (49, -52, 150)], (0, 0, 1))
    mark.face(0, [(49, -52, 150), (49, 62, 150), (144, 21, 95), (144, -11, 95)], (1, 0, 1))
    # Inclined tubes have their own local bore axis, away from the horizontal.
    if triple:
        for side in (-1, 1):
            y = 5 + side * 213
            rod(p, (0, side * 75, 90), (0, y, 90), 25, IRON, sides=6)
            casing(p, (-77, 71, 44, 9), (-20, 35, 38, 114), SHADE, TRIM, y)
    for y in (-58, -261, 166) if triple else (19, -120):
        b.origin = (125, 0, 1) if triple and y != -58 else (0, 0, 0)

        def at(z: float, offset: float = y) -> Vec:
            return 18 + z * 0.454, offset, z

        rod(b, at(-140), at(-5), 31, IRON, 30, 8, STEEL, start_cap=HUB)
        rod(b, at(-91), at(-42), 32, COLLAR, 32, 8, STEEL)
        rod(b, at(-8), at(102), 22, STEEL, sides=8)
        rod(b, at(91), at(110), 25, IRON, 24, 8)
        # Leave the actual bore open down to its dark liner.
        axis = (0.454, 0, 1)

        def lip(z: float, r: float, t: float) -> Vec:
            x, offset, h = at(z)
            return x + 0.911 * r * math.cos(t), offset + r * math.sin(t), h - 0.414 * r * math.cos(t)

        for i in range(8):
            a = i * math.pi / 4
            c = a + math.pi / 4
            b.face(STEEL, [lip(110, 24, a), lip(110, 24, c), lip(110, 16, c), lip(110, 16, a)], axis)
            b.face(DARK, [lip(110, 16, a), lip(110, 16, c), lip(91, 16, c), lip(91, 16, a)], sub(at(110), lip(110, 16, a)))
        rod(b, at(88), at(91), 17, DARK, sides=8, cap=DARK)
    b.origin = (0, 0, 0)
    return p, b, mark


def double_cannon() -> tuple[Part, ...]:
    p, b, mark = Part("UBORE"), Part("UBORE"), team()
    p.loft(rect(-386, 35, 197, 49, 5), [(-416, -133, 195), (-21, -153, 145), (-21, 163, 145), (-416, 143, 195)], [PLATE, IRON, PLATE, VENT], None, IRON)
    mark.face(0, [(-416, -133, 195), (-21, -153, 145), (-21, 163, 145), (-416, 143, 195)], (0, 0, 1))
    shell(p, [(-311, 211, 66, 236), (-290, 212, 0, 274), (75, 190, 0, 285), (231, 167, 50, 179)], BRASS, HATCH, PLATE)
    for s in (-1, 1):
        casing(p, (-325, 68, 70, 0), (-287, 46, 51, 134), PLATE, VENT, 233 * s)
        p.box(-249, -101, 211 * s, 262 * s, 133, 140, IRON, TRIM)
    p.face(VENT, [(232, -119, 90), (232, 119, 90), (232, 119, 151), (232, -119, 151)], (1, 0, 0))
    rod(p, (-96, 0, 278), (-96, 0, 295), 83, IRON, 73, 10, HUB)
    for y in (-128, -331):
        rod(b, (-96, y, 26), (241, y, 26), 45, BONE, 39, 10)
        rod(b, (138, y, 26), (186, y, 26), 48, COLLAR, 45, 8, STEEL)
        socket(b, (239, y, 26), 1, 44, 40, STEEL, IRON, DARK, 10)
    return p, b, mark


def rockets(grizzly: bool, *, level: int | None = None) -> tuple[Part, ...]:
    p, b, mark = Part("UBORE"), Part("UBORE"), team()
    if grizzly:
        # A lopsided six-sided plinth supports a single canted radiator.
        low = [(-226, -130, 1), (-86, -246, 1), (226, -113, 1), (226, 114, 1), (-86, 246, 1), (-226, 130, 1)]
        high = [(-186, -107, 80), (-86, -195, 45), (149, -93, 80), (149, 94, 80), (-86, 195, 80), (-186, 107, 80)]
        for j in range(6):
            k = (j + 1) % 6
            dx, dy, _ = sub(low[k], low[j])
            target = mark if j in (1, 3) else p
            target.face(0 if target is mark else SHADE, [low[j], low[k], high[k], high[j]], (dy, -dx, 0))
        p.face(HATCH, high, (0, 0, 1), [(0, 0.8), (0.3, 1), (1, 0.75), (1, 0.25), (0.3, 0), (0, 0.2)])
        p.face(IRON, low, (0, 0, -1), [(0, 0.8), (0.3, 1), (1, 0.75), (1, 0.25), (0.3, 0), (0, 0.2)])
        if level is not None:
            casing(p, (-175, 125, 51, 71), (-151, 103, 31, 150), SHADE, TRIM if level == 3 else STEEL)
            for y in (-136, 143):
                p.box(-132, 109, y - 34, y + 34, 70, 91, IRON, STEEL)
            return p, b, mark
        radiator: list[Vec] = [(-171, 17, 198), (108, 17, 198), (104, 78, 150), (-96, 158, 150)]
        p.loft([(x, y, 78) for x, y, _ in radiator], radiator, [IRON, STEEL, STEEL, SHADE], None, IRON)
        p.face(VENT, radiator, (0, 1, 1), [(0, 0), (0, 1), (1, 1), (1, 0)])
        # Recoil runs along the two rails between the pod and the plinth.
        for y in (-84, -29):
            p.box(-136, 115, y - 9, y + 9, 71, 98, IRON, STEEL)
        pods = [(-285, 105, -466, -45)]
    else:
        # The team stripe is on the narrow side bevels of the nose.
        # Keep the broad steel centre and a square front grille.
        height = 169 if level is None else 141
        casing(p, (-202, 36, 155, 0), (-171, 36, 92, height), BRASS, HATCH)
        for side in (-1, 1):
            root = (36, side * 92, height)
            shoulder = (36, side * 156, 0)
            lip = (300, side * 42, 81)
            end = (315, side * 61, 0)
            ridge = (36, side * 124, height / 2)
            chamfer = (307.5, side * 51.5, 40.5)
            mark.face(0, [root, lip, chamfer, ridge], (0, side, 1))
            p.face(BRASS, [ridge, chamfer, end, shoulder], (0, side, 1))
        p.face(STEEL, [(36, -92, height), (300, -42, 81), (300, 42, 81), (36, 92, height)], (1, 0, 1))
        p.face(VENT, [(315, -61, 0), (315, 61, 0), (300, 42, 81), (300, -42, 81)], (1, 0, 1))
        p.face(IRON, [(36, -156, 0), (315, -61, 0), (315, 61, 0), (36, 156, 0)], (0, 0, -1))
        for s in (-1, 1):
            strut(p, (-72, s * 97, 96), (-77, s * 312, 71 if level is None else 52), (103, 12), (43, 11), IRON, TRIM)
        if level is not None:
            return p, b, mark
        pods = [(-173, 125, 294, 32), (-173, 125, -294, 32)]
    for x0, x1, y, z in pods:
        w = 83 if grizzly else 69
        b.loft(rect(x0, x1 - 9, w, z - 66, y), rect(x0, x1 - 9, w, z + 66, y), [BAND, DARK, BAND, VENT], BAND, SHADE)
        for dy in (-w * 0.46, w * 0.46):
            for dz in (-31, 31):
                socket(b, (x1 - 10, y + dy, z + dz), 1, 30, 11, BRASS, IRON, DARK, 6)
    return p, b, mark


def wreck() -> tuple[Part, ...]:
    p = Part("UEMBER")
    casing(p, (-161, 137, 171, 1), (-127, 97, 141, 59), SHADE, HATCH)
    p.face(VENT, [(140, -95, 5), (140, 95, 5), (101, 81, 58), (101, -81, 58)], (1, 0, 0))
    strut(p, (-58, 144, 36), (-260, 148, 191), (49, 30), (34, 34), BAND, IRON)
    rod(p, (-254, 117, 189), (-254, 182, 189), 37, IRON, sides=7, cap=HUB, start_cap=HUB)
    strut(p, (-252, 148, 183), (288, 79, 77), (27, 30), (8, 9), STEEL, SHADE)
    strut(p, (-36, -139, 46), (-143, -488, 41), (38, 23), (54, 28), IRON, TRIM)
    strut(p, (-143, -475, 33), (269, -277, 56), (39, 33), (12, 17), PLATE, SHADE)
    for s in (-1, 1):
        strut(p, (13, 151 * s, 34), (112, 126 * s, 12), (8, 9), (79, 7), IRON, BAND)
    # The ripped cowl lies at an angle across the exposed leg sockets.
    p.face(BAND, [(-120, -126, 61), (-49, -202, 48), (288, -129, 87), (118, -37, 134)], (0, 0, 1))
    p.face(SHADE, [(118, -37, 134), (288, -129, 87), (292, 74, 87), (126, 98, 62)], (1, 0, 1))
    rod(p, (-164, -470, 8), (-164, -470, 77), 39, IRON, sides=7, cap=HUB)
    return (p,)


def parts(name: str) -> tuple[Part, ...]:
    match name:
        case "UCSUSL1" | "UCSUHL1":
            return walker(name == "UCSUHL1")
        case "UCSUML1":
            return spider()
        case "UCSU4L1":
            return grizzly()
        case "UCSUA11":
            return gargoyle()
        case "UCSUMI1":
            return minelayer()
        case "UCSWTCH1" | "UCSWACH1":
            return chaingun(name == "UCSWACH1")
        case "UCSWTSG1":
            return grenades()
        case "UCSWTSP1" | "UCSWBHP1":
            return plasma_gun(name == "UCSWBHP1")
        case "UCSWBHC1":
            return double_cannon()
        case "UCSWDSR1" | "UCSWTSR3":
            return rockets(name == "UCSWDSR1")
        case "NEXUCSUSL1":
            return wreck()
        case _:
            raise ValueError(name)
