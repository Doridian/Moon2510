"""UCS upgrades and additional unit families, in each source rig's local axes."""

import unit_ucs as c
from unit_ucs import PLATE, SHADE, BONE, IRON, HATCH, VENT, STEEL, DARK, BRASS, BAND, HUB, EYE, COLLAR, TRIM, PORT, team, strut
from unit_geometry import Part, Vec, casing, rect, rod, shell, socket

NEW_LABELS = {
    "UCSUSL2": "Tiger II",
    "UCSUSL3": "Tiger III",
    "UCSUML2": "Spider II",
    "UCSUML3": "Spider III",
    "UCSUHL2": "Panther II",
    "UCSUHL3": "Panther III",
    "UCSUBL1": "Jaguar",
    "UCSUBL2": "Jaguar II",
    "UCSU4L2": "Grizzly II",
    "UCSU4L3": "Grizzly III",
    "UCSUMI2": "Minelayer II",
    "UCSUA12": "Gargoyle II",
    "UCSUA13": "Gargoyle III",
    "UCSUA21": "Bat",
    "UCSUA22": "Bat II",
    "UCSUA31": "Dragon",
    "UCSUA32": "Dragon II",
    "UCSUSS1": "Shark",
    "UCSUSS2": "Shark II",
    "UCSWTCH2": "20 mm Chaingun upg.1",
    "UCSWTSC1": "Cannon 105mm",
    "UCSWTSC2": "Double Cannon 105mm",
    "UCSWTSG2": "Triple Grenade Launcher",
    "UCSWTSP2": "Plasma Cannon upg.1",
    "UCSWTSR1": "Rocket Launcher",
    "UCSWTSR2": "Rocket Launcher upg.1",
    "UCSWBHC2": "Quad Cannon 120mm",
    "UCSWBHP2": "Heavy Plasma Cannon upg.1",
    "UCSWBHP3": "Heavy Plasma Cannon upg.2",
    "UCSWDSR2": "Rocket Launcher upg.1 · Grizzly",
    "UCSWDSR3": "Rocket Launcher upg.2 · Grizzly",
    "UCSWACH2": "20 mm Double Chaingun · Aircraft",
    "UCSWAMR1": "Heavy Rocket Launcher · Aircraft",
    "UCSWAMR2": "Heavy Rocket Launcher upg.1 · Aircraft",
    "UCSWAP1": "Gargoyle Plasma Cannon · Aircraft",
    "UCSWAP2": "Gargoyle Plasma Cannon m2 · Aircraft",
    "UCSWAPB1": "Bomb Bay · Aircraft",
    "UCSWAPB2": "Bomb Bay upg.1 · Aircraft",
    "UCSWASR1": "Rocket Launcher · Aircraft",
    "UCSWASR2": "Rocket Launcher upg.1 · Aircraft",
}
LABELS = c.LABELS | NEW_LABELS
PENDING = tuple(NEW_LABELS)
BUILT = c.BUILT + PENDING
DEEP = frozenset(n for n in BUILT if not n.startswith("UCSUML"))
ASSEMBLIES = (
    "UCSUSL2+UCSWTSP2",
    "UCSUSL3+UCSWTSR2",
    "UCSUML2+UCSWTSG2",
    "UCSUML3+UCSWTSC2",
    "UCSUHL2+UCSWBHP2",
    "UCSUHL3+UCSWBHC2",
    "UCSUBL1+UCSWBHP3+UCSWSMR1",
    "UCSUBL2+UCSWBHC2+UCSWSMR2",
    "UCSU4L2+UCSWDSR2+UCSWDSR2",
    "UCSU4L3+UCSWDSR3+UCSWDSR3",
    "UCSUA12+UCSWASR2",
    "UCSUA13+UCSWAMR1",
    "UCSUA21+UCSWAPB1",
    "UCSUA22+UCSWAPB2",
    "UCSUA31+UCSWAMR2",
    "UCSUA32+UCSWACH2",
    "UCSUSS1+UCSWTCH2",
    "UCSUSS2+UCSWTSC1",
    "UCSUA12+UCSWAP1",
    "UCSUA13+UCSWAP2",
    "UCSUSL2+UCSWTSR1",
    "UCSUA12+UCSWASR1",
)


def biped(family: str, level: int) -> tuple[Part, ...]:
    p, *legs = c.walker(family != "SL", side_lights=family == "SL", solid_nose=family == "HL" and level == 2)
    if family == "SL":
        for shin in legs[1::3]:
            for i in range(level):
                x = 121 + i * 35
                strut(shin, (x, 0, -0.544 * x), (x + 14, 0, -0.544 * (x + 14)), (22 + 0.09 * x, 20 + 0.063 * x), (23 + 0.09 * x, 21 + 0.063 * x), IRON, IRON)
    elif family == "HL":
        casing(p, (-316, -97, 114, 445), (-333, -120, 131, 568), SHADE, TRIM)
        p.face(VENT, [(-318, -92, 457), (-318, 92, 457), (-332, 92, 553), (-332, -92, 553)], (-1, 0, 0))
        if level == 3:
            casing(p, (-18, 208, 46, 451), (-20, 197, 57, 536), PLATE, HATCH, 63)
            p.face(EYE, [(209, 26, 458), (209, 100, 458), (200, 100, 528), (200, 26, 528)], (1, 0, 0))
    else:
        # Jaguar has two staggered weapon decks and a reversed hip order on II.
        p = Part("UBISON")
        rear, width, roof, bow, w, seat = (-394, 146, 694, 416, 83, -188) if level == 1 else (-426, 203, 704, 435, 114, -203)
        casing(p, (-329, 128, width, 353), (rear, 121, width + 16, 528), SHADE, PLATE)
        casing(p, (rear, 112, width + 15, 509), (rear, -5, width, roof), PLATE, HATCH)
        p.face(TRIM, [(114, -width + 18, 510), (114, width - 18, 510), (-3, width - 21, roof), (-3, -width + 21, roof)], (1, 0, 1))
        p.loft(
            [(-35, -width, 411), (bow, -w, 435), (bow, w, 435), (-35, width, 411)],
            [(-35, -width, 537), (bow, -w, 535), (bow, w, 535), (-35, width, 537)],
            [PLATE, SHADE, PLATE, IRON],
            TRIM,
            IRON,
        )
        rod(p, (seat, 0, roof - 1), (seat, 0, 711 if level == 1 else 727), 129, IRON, 114, 10, HUB)
        rod(p, (286, 0, 535), (286, 0, 549 if level == 1 else 551), w - 3, IRON, w - 7, 10, HUB)
        if level == 2:
            legs = legs[3:] + legs[:3]
            for s, thigh in zip((1, -1), legs[::3], strict=True):
                strut(thigh, (95, 70 * s, 40), (-259, 120 * s, -228), (34, 67), (44, 48), PLATE, BAND)
                rod(thigh, (0, 35 * s, 0), (0, 117 * s, 0), 50, SHADE, 43, 8, HUB)
    return p, *legs


def bomber(dragon: bool, upgrade: bool) -> tuple[Part, ...]:
    stripe, p, fire = team(), Part("UAERO"), Part("UCSEN", 1, inset=0)
    wide = dragon and upgrade
    lift = 25 if wide else 0
    # The broad, continuous leading edge runs from the engine shoulders
    # to the low nose. The coloured dart ends exactly at that edge.
    spine = [(-434, 174, 72, 29, 184), (-335, 171, 70, 40, 229), (-20, 299, 79, 57, 258), (300, 174, 54, 57, 268), (497, 106, 39, 98, 47)]
    for side in (-1, 1):
        for i, ((x, w, z, a, t), (xx, ww, zz, aa, tt)) in enumerate(zip(spine, spine[1:])):
            root = (x, side * a, t + lift)
            end = (xx, side * aa, tt + lift)
            low = (x, side * w, z)
            tip = (xx, side * ww, zz)
            if i == 2:
                point = (497, side * 106, 39)
                stripe.face(0, [root, end, point], (0, side, 1), [(0, 0), (1, 0), (1, 1)])
                p.face(SHADE, [root, point, tip, low], (0, side, 1))
            elif i == 3:
                p.face(SHADE, [root, end, tip], (0, side, 1), [(0, 0), (1, 0), (1, 1)])
            else:
                p.face(SHADE, [root, end, tip, low], (0, side, 1))
            if side == 1:
                p.face(BAND if i < 2 else SHADE, [root, end, (xx, -aa, tt + lift), (x, -a, t + lift)], (0, 0, 1))
                p.face(IRON, [low, tip, (xx, -ww, zz), (x, -w, z)], (0, 0, -1))
        p.face(IRON, [(-434, side * 174, 72), (-434, side * 29, 184 + lift), (-434, 0, 184 + lift), (-434, 0, 72)], (-1, 0, 0))
        # Raised fan casings converge toward the wing roots.
        y = side * 211
        shell(
            p,
            [
                (-493, 75, 79, 191 + lift),
                (-466, 100, 78, 205 + lift),
                (-408, 131, 82, 229 + lift),
                (-304, 131, 80, 229 + lift),
                (-25, 71, 84, 199 + lift),
                (52, 51, 86, 115),
            ],
            PLATE,
            TRIM,
            IRON,
            y=y,
        )
        p.box(-401, -320, y - 37, y + 37, 227 + lift, 234 + lift, IRON, PORT)
        stripe.face(0, [(-304, side * 177, 231 + lift), (-304, side * 255, 231 + lift), (-25, side * 223, 201 + lift), (18, side * 138, 173 + lift)], (0, 0, 1))
        # Keep the light just inside the actual nozzle, centred on its axis.
        z = 135 + lift / 2
        socket(p, (-493, y, z), -1, 57, 26, STEEL, IRON, DARK, 10)
        fire.face(
            0,
            [(-515, y - 74, z + 74), (-515, y + 74, z + 74), (-515, y + 74, z - 74), (-515, y - 74, z - 74)],
            (-1, 0, 0),
            [(0.008, 0.758), (0.242, 0.758), (0.242, 0.992), (0.008, 0.992)],
        )
        if dragon:
            wing = 205 if wide else 170
            strut(p, (184, side * 157, 97), (396, side * wing, 96), (28, 23), (17, 38), TRIM, PLATE)
            strut(p, (396, side * wing, 96), (531, side * (wing - 57), 91), (17, 38), (16, 23), PLATE, TRIM)
        elif upgrade:
            # The inner edge buries into the shoulder. Sweep the free edge
            # out and up, thinning toward the nose and the outer tip.
            panel = [(71, side * 154, 110), (343, side * 101, 85), (321, side * 206, 124), (81, side * 310, 184)]
            if side < 0:
                panel.reverse()
            p.loft([(x, y, z - 12) for x, y, z in panel], panel, [STEEL] * 4, TRIM, SHADE)
            rod(p, (373, side * 65, 71), (575, side * 65, 71), 12, BRASS, 4, 6, STEEL)
    p.face(VENT, [(497, -106, 39), (497, 106, 39), (497, 98, 47 + lift), (497, -98, 47 + lift)], (1, 0, 0))
    p.face(HATCH, [(-303, -36, 235 + lift), (-303, 36, 235 + lift), (-52, 43, 258 + lift), (-52, -43, 258 + lift)], (0, 0, 1))
    # A shallow belly fairing carries the underslung mount.
    if dragon:
        w = 200 if wide else 167
        shell(p, [(161, 99, 47, 142), (287, w, 0, 187), (459, w - 35, 0, 171), (550, 94, 14, 136), (594, 66, 53, 102)], PLATE, HATCH, VENT)
        p.box(393, 471, -62, 62, 167, 183, IRON, VENT)
        stripe.face(0, [(459, -70, -1), (459, 70, -1), (550, 55, 13), (550, -55, 13)], (0, 0, -1))
        stripe.face(0, [(550, -55, 13), (550, 55, 13), (594, 40, 52), (594, -40, 52)], (1, 0, -1))
    else:
        rod(p, (125, 0, 0), (125, 0, 81), 34, IRON, 57, 8, start_cap=HUB)
    return stripe, p, fire


def shark(upgrade: bool) -> tuple[Part, ...]:
    p, stripe = Part("UAERO"), team()
    scale = 1.2 if upgrade else 1
    # Each station has a keel, chine, waterline stripe and a flat deck.
    stations = [
        (-468, 95, 7, 96, 11, 92, 17),
        (-456, 103, 7, 111, 57, 111, 60),
        (-331, 122, 8, 142, 58, 127, 93),
        (-127, 135, 7, 158, 57, 141, 93),
        (181, 117, 7, 124, 57, 122, 93),
        (349, 62, -21, 78, 15, 75, 22),
        (523, 2, -60, 3, -59, 2, -57),
    ]
    previous: list[Vec] = []
    for x, a, b, w, h, r, t in stations:
        ring: list[Vec] = [
            (x, 0, -60 if x != -468 else -18),
            (x, -a * scale, b),
            (x, -w * scale, h),
            (x, -r * scale, t),
            (x, r * scale, t),
            (x, w * scale, h),
            (x, a * scale, b),
        ]
        if previous:
            for j, tile in enumerate((IRON, SHADE, 0, PLATE, 0, SHADE, IRON)):
                if j == 3 and x in (-331, -127):
                    continue  # The aft slopes run all the way to the stripe.
                k = (j + 1) % 7
                target = stripe if j in (2, 4) else p
                target.face(tile, [previous[j], ring[j], ring[k], previous[k]], (0, ring[j][2] - ring[k][2], ring[k][1] - ring[j][1]))
        else:
            p.face(IRON, ring, (-1, 0, 0), [(0.5, 1), (0, 0.4), (0, 0.2), (0.05, 0), (0.95, 0), (1, 0.2), (1, 0.4)])
        previous = ring
    p.face(IRON, previous, (1, 0, 0), [(0.5, 1), (0, 1), (0, 0.4), (0.1, 0), (0.9, 0), (1, 0.4), (1, 1)])
    # Wrap the bridge around the two bends of the gunwale. Share the
    # lower points with the hull so there is no flat ledge beside it.
    rear, shoulder, x, z = (-410, 166, -310, 201) if upgrade else (-358, 117, -278, 174)
    crown = [(-456, 111, 60), (rear, 66, shoulder), (x, 68, z), (x + 90, 76, z - 1), (-127, 141, 93)]
    for i, ((a, w, h), (b, v, t)) in enumerate(zip(crown, crown[1:])):
        surface = stripe if i == 2 else p
        surface.face((PLATE, TRIM, 0, SHADE)[i], [(a, -w * scale, h), (b, -v * scale, t), (b, v * scale, t), (a, w * scale, h)], (0, 0, 1))
    for side in (-1, 1):
        stern, ridge, back, front, deck = [(a, side * w * scale, h) for a, w, h in crown]
        bend = (-331, side * 127 * scale, 93)
        p.face(PLATE, [stern, ridge, back, bend], (0, side, 1))
        p.face(TRIM, [bend, back, front, deck], (0, side, 1))
    rod(p, (46, -7, 92), (46, -7, 104), 86, IRON, 79, 10, HUB)
    for side in (-1, 1):
        p.box(-103, 145, side * 90 * scale, side * 115 * scale, 92, 96, SHADE, STEEL)
    p.face(TRIM, [(191, -87, 91), (191, 87, 91), (298, 51, 46), (298, -51, 46)], (1, 0, 1))
    return p, stripe


def cannon(twin: bool) -> tuple[Part, ...]:
    p, b, mark = Part("UBORE"), Part("UBORE"), team()
    y = 0 if twin else -70
    p.loft(rect(-206, 203, 116, 0, y), rect(-169, 203, 116, 130, y), [IRON, EYE, IRON, VENT], HATCH, IRON)
    p.box(53, 145, y - 48, y + 48, 130, 135, SHADE, TRIM)
    for s in (-1, 1):
        edge = y + s * 117
        mark.face(0, [(-206, edge, 0), (203, edge, 0), (203, edge, 130), (-169, edge, 130)], (0, s, 0))
        p.face(PLATE, [(203, edge, 0), (332, y, 0), (203, y, 131)], (1, s, 1), [(0, 1), (1, 1), (0.5, 0)])
    p.face(IRON, [(203, y - 116, 0), (203, y + 116, 0), (332, y, 0)], (0, 0, -1), [(0, 0), (0, 1), (1, 0.5)])
    for outer in (-274, 274) if twin else (194,):
        casing(p, (-146, 61, 24, 3), (-137, 48, 15, 114), PLATE, BAND, outer)
        mark.deck(0, -137, 48, outer - 15, outer + 15, 115)
        # Fixed shroud spans the breech and clears its highest point (101)
        # even with the barrel fully retracted.
        sign = 1 if outer > 0 else -1
        inside = y + sign * 115
        outside = outer - sign * 15
        cover = [(-156, inside, 130), (69, inside, 130), (43, outside, 114), (-139, outside, 114)]
        if sign < 0:
            cover.reverse()
        p.loft([(x, v, h - 8) for x, v, h in cover], cover, [SHADE] * 4, TRIM, IRON)
        rod(p, (-88, y, 77), (-88, outer, 77), 24, STEEL, sides=6)
    for axis in (12, 385) if twin else (0,):
        casing(b, (-81, 93, 53, -20), (-98, 93, 30, 57), BRASS, HATCH, axis)
        rod(b, (84, axis, 2), (315, axis, 2), 31, BONE, 24, 8)
        rod(b, (101, axis, 2), (144, axis, 2), 34, COLLAR, 32, 8, STEEL)
        socket(b, (314, axis, 2), 1, 29, 23, STEEL, IRON, DARK)
    return p, b, mark


def quad() -> tuple[Part, ...]:
    p, b, mark = c.double_cannon()
    for s, y in ((-1, -544), (1, 85)):
        casing(p, (-328, -70, 62, 6), (-288, -87, 47, 153), PLATE, HATCH, 335 * s)
        mark.deck(0, -288, -87, 335 * s - 45, 335 * s + 45, 154)
        rod(b, (-280, y, 80), (67, y, 80), 47, BONE, 42, 10)
        rod(b, (-99, y, 80), (-37, y, 80), 52, COLLAR, 48, 8, STEEL)
        socket(b, (66, y, 80), 1, 46, 32, STEEL, IRON, DARK, 10)
    return p, b, mark


def heavy_plasma(stacked: bool) -> tuple[Part, ...]:
    p, b, mark = Part("UBORE"), Part("UBORE"), team()
    reach = 290 if stacked else 234
    casing(p, (-296, 296, reach, 0), (-294, 211, reach - 25, 90), PLATE, HATCH, 234 - reach)
    p.box(135, 193, -156, 143, 89, 95, SHADE, STEEL)
    x, y, w = (-250, 114, 52) if stacked else (-291, 1, 65)
    top = [(x, y - w, 273), (x + 276, y - w, 227), (x + 276, y + w, 227), (x, y + w, 273)]
    p.loft(rect(x, x + 395, 90, 88, y), top, [PLATE, TRIM, PLATE, SHADE], None)
    mark.face(0, top, (0, 0, 1))
    # The last upgrade has a single outboard cradle. Both emitters move
    # together around a pivot 370 units to the side of the base.
    rod(p, (-78, 158 if stacked else -186, 158), (-78, 238 if stacked else 186, 158), 31, STEEL, sides=6)
    if stacked:
        strut(b, (-55, -29, -78), (-55, -141, 114), (71, 33), (71, 33), SHADE, STEEL)
    end = 545 if stacked else 584
    for axis, h in ((-29, -78), (-141, 114)) if stacked else ((-185, -5), (185, -5)):
        casing(b, (-155, 142, 70, h - 35), (-155, 142, 54, h + 45), BRASS, HATCH, axis)
        b.box(-121, 22, axis - 43, axis + 43, h + 44, h + 49, IRON, PORT)
        b.box(47, 121, axis - 43, axis + 43, h + 44, h + 49, SHADE, STEEL)
        rod(b, (end - 766, axis, h), (end - 286, axis, h), 24, COLLAR, sides=6, start_cap=IRON)
        c.plasma(b, axis, h, end - 286, end, 67)
    return p, b, mark


def pod(p: Part, start: int, end: int, y: int, z: int, w: int, h: int, columns: int, rows: int, *, close_inner: bool = False) -> None:
    p.loft(rect(start, end - 9, w, z - h, y), rect(start, end - 9, w, z + h, y), [BAND, DARK, BAND, VENT], BAND, SHADE)
    for f in (0.23, 0.79):
        x = start + (end - start) * f
        p.loft(rect(x, x + 9, w + 1, z - h - 1, y), rect(x, x + 9, w + 1, z + h + 1, y), [STEEL, IRON, STEEL, IRON], STEEL, STEEL)
    for i in range(columns):
        for j in range(rows):
            yy = y + w * ((2 * i + 1) / columns - 1)
            zz = z + h * ((2 * j + 1) / rows - 1)
            if close_inner and abs(yy) < abs(y):
                # The inboard pair has solid individually framed blanking plates.
                p.loft(
                    rect(end - 10, end, w / 2 - 1, zz - h / 2 + 1, yy),
                    rect(end - 10, end, w / 2 - 1, zz + h / 2 - 1, yy),
                    [IRON, BRASS, IRON, IRON],
                    IRON,
                    IRON,
                )
                continue
            socket(p, (end - 10, yy, zz), 1, min(w / columns, h / rows) * 0.91, 11, BRASS, IRON, DARK, 6)


def launcher(grizzly: bool, level: int) -> tuple[Part, ...]:
    p, b, mark = c.rockets(grizzly, level=level)
    if grizzly:
        other = Part("UBORE")
        pod(b, -285, 106, -466, -45, 83, 66, 2, 2)
        if level == 2:
            pod(other, -285, 106, 466, -45, 83, 66, 2, 2)
        else:
            # Both pods recoil on the first child. The other child in the
            # original is a single point, retained here as the slide below.
            pod(b, -285, 106, -192, -45, 83, 66, 2, 2)
            other.box(-192, 17, 420, 473, -123, -108, IRON, STEEL)
        return p, b, other, mark
    for side in (-1, 1):
        if level == 1:
            pod(b, -154, 125, 326 * side, 31, 34, 34, 1, 1)
        else:
            pod(b, -173, 125, 294 * side, 31, 69, 34, 2, 1)
    return p, b, mark


def air_rockets(heavy: bool, twin: bool) -> tuple[Part, ...]:
    p = Part("UBORE")
    start, end, y, w = (-149, 143, 214, 47) if heavy else (-131, 123, 179, 41)
    p.box(-61, -25, -y, y if twin else 20, -10, 9, IRON, STEEL)
    for s in (-1, 1) if twin else (-1,):
        pod(p, start, end, y * s, 1, w, w, 2, 2, close_inner=not twin)
    return (p,)


def air_plasma(twin: bool) -> tuple[Part, ...]:
    p = Part("UBORE")
    p.box(-61, -25, -140, 167 if twin else 20, -11, 8, IRON, BRASS)
    nodes = [p]
    for _ in range(2 if twin else 1):
        b = Part("UBORE")
        if not twin:
            b.origin = (102, -312, 31)
        casing(b, (-173, -11, 46, -39), (-153, -11, 29, 39), BRASS, HATCH)
        rod(b, (-242, 0, -10), (2, 0, -10), 14, COLLAR, sides=6, start_cap=IRON)
        for x in (-157, -26):
            rod(b, (x, 0, -10), (x + 12, 0, -10), 42, STEEL, sides=6)
        c.plasma(b, 0, -10, 0, 242, 32)
        nodes.append(b)
    return tuple(nodes)


def bombs(upgrade: bool) -> tuple[Part, ...]:
    p = Part("UBORE")
    x, w, h = (205, 194, 60) if upgrade else (171, 161, 50)
    p.loft(rect(-x + 17, x - 17, w - 16, 42 - h), rect(-x, x, w, 42), [BRASS] * 4, None, IRON)
    p.loft(rect(-x, x, w, 42), rect(-x + 17, x - 17, w - 16, 42 + h), [BRASS] * 4, HATCH)
    for side in (-1, 1):
        y = side * w * 0.51
        p.box(-x + 18, x - 18, y - 11, y + 11, 41 + h, 44 + h, IRON, STEEL)
        p.box(-x + 24, x - 24, side * 5, side * (w - 22), 40 - h, 43 - h, STEEL, DARK)
        for sign in (-1, 1):
            p.face(
                STEEL,
                [(sign * x + sign, y - 11, 42), (sign * x + sign, y + 11, 42), (sign * (x - 16), y + 11, 44 + h), (sign * (x - 16), y - 11, 44 + h)],
                (sign, 0, 1),
            )
    return (p,)


def parts(name: str) -> tuple[Part, ...]:
    if name in c.BUILT:
        return c.parts(name)
    if name not in NEW_LABELS:
        raise ValueError(name)
    level = int(name[-1])
    twin = level == 2
    match name[4:-1]:
        case "SL" | "HL" | "BL":
            return biped(name[4:-1], level)
        case "ML":
            return c.spider(level)
        case "4L":
            return c.grizzly(level)
        case "MI":
            return c.minelayer(True)
        case "A1":
            return c.gargoyle(level)
        case "A2" | "A3":
            return bomber(name[5] == "3", twin)
        case "SS":
            return shark(twin)
        case "TCH" | "ACH":
            return c.chaingun(name[4] == "A", twin=True)
        case "TSC":
            return cannon(twin)
        case "TSG":
            return c.grenades(True)
        case "TSP":
            return c.plasma_gun(False, twin=True)
        case "TSR" | "DSR":
            return launcher(name[4] == "D", level)
        case "BHC":
            return quad()
        case "BHP":
            return heavy_plasma(level == 3)
        case "AMR" | "ASR":
            return air_rockets(name[5] == "M", twin)
        case "AP":
            return air_plasma(twin)
        case "APB":
            return bombs(twin)
        case _:
            raise ValueError(name)
