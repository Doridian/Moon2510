"""UCS ships and small mounts. Dimensions are local to each rig node."""

from unit_geometry import Part, Vec, casing, rect, rod, shell, socket, sub
from unit_ucs import PLATE, SHADE, IRON, HATCH, STEEL, DARK, BRASS, BAND, HUB, COLLAR, TRIM, PORT, team, strut, plasma
import unit_ucs_expansion as expansion

NEW_LABELS = {
    "UCSUBS1": "Hydra",
    "UCSUBS2": "Hydra II",
    "UCSUBS3": "Hydra III",
    "UCSUSM1": "Orca",
    "UCSUSM2": "Orca II",
    "UCSWSCH1": "20 mm Chaingun · Small",
    "UCSWSCH2": "20 mm Double Chaingun · Small",
    "UCSWSMR1": "Heavy Rocket Launcher · Small",
    "UCSWSMR2": "Twin Heavy Rocket Launcher · Small",
    "UCSWSSP1": "Plasma Cannon · Small",
    "UCSWSSP2": "Twin Plasma Cannon · Small",
    "UCSWSSR1": "Rocket Launcher · Small",
    "UCSWSSR2": "Double Rocket Launcher · Small",
    "UCSWSSR3": "Triple Rocket Launcher · Small",
}
LABELS = expansion.LABELS | NEW_LABELS
BUILT = expansion.BUILT + tuple(NEW_LABELS)
DEEP = expansion.DEEP.union(NEW_LABELS)
REVISED = ("UCSU4L2", "UCSU4L3", "UCSUSS1", "UCSUSS2", "UCSWTSC1", "UCSWTSC2", "UCSWBHP3")
PENDING = REVISED + tuple(NEW_LABELS)
ASSEMBLIES = (
    "UCSU4L2+UCSWDSR2+UCSWDSR2",
    "UCSU4L3+UCSWDSR3+UCSWDSR3",
    "UCSUSS1+UCSWTCH2",
    "UCSUSS2+UCSWTSC1",
    "UCSUML3+UCSWTSC2",
    "UCSUHL3+UCSWBHP3",
    "UCSUBS1+UCSWSMR2",
    "UCSUBS2+UCSWSMR1+UCSWSSR3",
    "UCSUBS3+UCSWSMR2+UCSWSCH2+UCSWSSP1",
    "UCSUBL1+UCSWBHP3+UCSWSMR1",
    "UCSUBL2+UCSWBHC1+UCSWSCH2",
    "UCSUSS1+UCSWSCH1",
    "UCSUSS2+UCSWSSP2",
    "UCSUBS2+UCSWSSR1+UCSWSSR2",
)


def hydra(level: int) -> tuple[Part, ...]:
    ship, radar, paint = Part("UAERO"), Part("UAERO"), team()
    # The low aft well runs up a short painted ramp. A second gun seat
    # drops slightly into the foredeck on the two later ships.
    fore = 162 if level == 1 else 136
    stations = [
        (-1013, 212, 323, 28, 323, 83),
        (-923, 232, 331, 28, 331, 83),
        (-396, 307, 375, 28, 375, 83),
        (-343, 307, 375, 28, 375, 162),
        (204, 305, 375, 28, 344, 162),
        (856, 302, 375, 28, 310, 162),
        (960, 282, 358, 27, 291, fore),
        (1280, 137, 264, 23, 180, fore),
        (1428, 76, 218, 21, 120, 140),
        (1810, 28, 73, -83, 43, -40),
        (2000, 2, 4, -131, 2, -129),
    ]
    previous: list[Vec] = []
    ends: list[tuple[float, float]] = [(0.19, 1), (0.81, 1), (1, 0.42), (0.92, 0), (0.08, 0), (0, 0.42)]
    for x, keel, w, z, a, h in stations:
        ring: list[Vec] = [(x, -keel, -134), (x, keel, -134), (x, w, z), (x, a, h), (x, -a, h), (x, -w, z)]
        if not previous:
            ship.face(SHADE, ring, (-1, 0, 0), ends)
        else:
            for i, tile in enumerate((IRON, IRON, PLATE, TRIM, PLATE, IRON)):
                j = (i + 1) % 6
                _, dy, dz = sub(ring[j], ring[i])
                panel = paint if (i == 3 and x == -343) or i in (1, 5) else ship
                panel.face(0 if panel is paint else tile, [previous[i], ring[i], ring[j], previous[j]], (0, dz, -dy))
        previous = ring
    ship.face(IRON, previous, (1, 0, 0), ends)
    casing(ship, (-928, -491, 177, 81), (-914, -503, 162, 101), SHADE, HATCH, -12)
    rod(ship, (-676, -17, 100), (-676, -17, 109), 146, IRON, 139, 12, HUB)
    for s in (-1, 1):
        ship.box(-941, -482, 211 * s, 245 * s, 82, 93, IRON, STEEL)
        for x in (-896, -539):
            rod(ship, (x, 229 * s, 90), (x, 229 * s, 118), 14, IRON, 18, 6, STEEL)
        ship.box(-287, 173, s * 267, s * 299, 160, 173, SHADE, BAND)
    if level >= 2:
        rod(ship, (1112, 20, 135), (1112, 20, 143), 146, IRON, 135, 12, HUB)
    # The aft mast is offset to port and rakes back all the way to the whip.
    casing(ship, (-263, 26, 140, 156), (-222, 26, 140, 313), PLATE, HATCH, -75)
    casing(ship, (-222, 26, 140, 311), (-236, -140, 98, 634), TRIM, IRON, -75)
    casing(ship, (-236, -140, 98, 633), (-254, -187, 63, 738), SHADE, STEEL, -75)
    ship.face(DARK, [(1, -180, 367), (1, 30, 367), (-15, 29, 400), (-15, -179, 400)], (1, 0, 1))
    rod(ship, (-222, -75, 734), (-222, -75, 1012), 21, IRON, 12, 6, STEEL)
    rod(ship, (-222, -75, 740), (-222, -75, 795), 26, COLLAR, 20, 6, STEEL)
    stop = 186 if level == 3 else 366
    ship.box(-155, stop, 113, 238, 161, 202, PLATE, BAND)
    ship.box(63, stop, -218, 6, 161, 198, SHADE, PORT)
    # The whole forward tower steps back to clear the high third socket.
    shift = -273 if level == 3 else 0
    casing(ship, (474 + shift, 848, 327, 160), (474 + shift, 847, 258, 312), PLATE, HATCH)
    if level == 3:
        rod(ship, (667, 20, 311), (667, 20, 316), 120, IRON, 112, 10, HUB)
    ship.origin = (shift, 0, 0)
    casing(ship, (519, 775, 122, 307), (550, 767, 110, 391), SHADE, PLATE, 85)
    ship.box(550, 817, -45, 218, 388, 424, STEEL, TRIM)
    casing(ship, (577, 750, 84, 423), (584, 723, 68, 638), PLATE, HATCH, 85)
    casing(ship, (686, 765, 41, 456), (718, 803, 52, 575), SHADE, TRIM, 85)
    ship.box(581, 733, 17, 153, 632, 655, IRON, STEEL)
    casing(ship, (590, 709, 53, 655), (606, 667, 41, 781), PLATE, HATCH, 85)
    ship.face(DARK, [(702, 44, 685), (702, 126, 685), (694, 125, 709), (694, 45, 709)], (1, 0, 1))
    ship.box(514, 693, -240, 2, 307, 350, IRON, TRIM)
    ship.origin = (0, 0, 0)
    x = 331 if level == 3 else 591
    rod(ship, (x, -142, 349), (x, -142, 356), 42, IRON, 36, 8, HUB)
    # Keep the radar entirely in its rotating frame.
    rod(radar, (0, 0, 0), (0, 0, 97), 9, STEEL, 5, 6, IRON)
    for s in (-1, 1):
        strut(radar, (0, 0, 67), (15, 74 * s, 71), (5, 25), (4, 16), TRIM, IRON)
    return ship, radar, paint


def orca(upgrade: bool) -> tuple[Part, ...]:
    p = Part("USLATE")
    drop = 29 if upgrade else 0
    p.origin = (0, 0, -drop)
    # The submerged hull is offset vertically from the original pivot.
    shell(
        p,
        [
            (-503, 96, -160, -120),
            (-449, 103, -164, -86),
            (-208, 133, -189, -86),
            (143, 166, -211, -86),
            (329, 182, -209, -86),
            (413, 173, -204, -97),
            (456, 152, -194, -102),
            (488, 104, -179, -131),
            (503, 29, -169, -151),
        ],
        PLATE,
        TRIM,
        IRON,
    )
    # Angled ballast fairings surrounding the centre section.
    front = 210 if upgrade else 143
    for side in (-1, 1):
        y = side * 124
        shell(
            p, [(-137 if upgrade else -92, 57, -192, -105), (front - 33, 69, -208, -83 if upgrade else -105), (front, 58, -184, -103)], SHADE, BAND, STEEL, y=y
        )
        p.box(-54, 83, side * 120, side * 153, -109, -97, IRON, HATCH)
    # Stern rudder and the additional lower diving planes on Orca II.
    casing(p, (-452, -390, 12, -314), (-481, -371, 21, -138), SHADE, TRIM)
    if upgrade:
        casing(p, (-447, -406, 108, -262), (-448, -405, 108, -256), STEEL, BAND)
    for y in (-52, 52):
        socket(p, (-502, y, -139), -1, 19, 8, STEEL, IRON, DARK)
    p.origin = (0, 0, 0)
    top = 80 if upgrade else 76
    for s in (-1, 1):
        p.loft(rect(-162, -14, 36, -99 - drop, s * 56), rect(-190, -59, 6, top, s * 25), [PLATE, TRIM, PLATE, TRIM], STEEL, IRON)
        strut(p, (-171, s * 33, top - 17), (-147, s * 92, -91 - drop), (7, 6), (10, 8), IRON, STEEL)
    for s in (-1, 1):
        z = 28 if upgrade else 24
        cap = [(-226, 0, z + 13), (-73, 0, z + 13), (-108, s * 221, z + 6), (-191, s * 221, z + 6)]
        if s < 0:
            cap.reverse()
        p.loft([(x, y, 2 * z - h) for x, y, h in cap], cap, [STEEL, IRON, STEEL, IRON], TRIM, SHADE)
    return (p,)


def cheek(p: Part, inner: int, outer: int, top: int, heavy: bool = False) -> None:
    """Tapered cheek of a gun cradle. Leave the inner face vertical."""
    s = 1 if outer > inner else -1
    rear, front, back, nose = (-179, 138, -130, 89) if heavy else (-92, 90, -43, 41)
    edge = outer - s * (23 if heavy else 26)
    low = [(rear, inner, 0), (front, inner, 0), (front, outer, 0), (rear, outer, 0)]
    high = [(back, inner, top), (nose, inner, top - 10), (nose, edge, top - 10), (back, edge, top)]
    if s < 0:
        low.reverse()
        high.reverse()
    p.loft(low, high, [IRON, STEEL, TRIM, STEEL] if s > 0 else [TRIM, STEEL, IRON, STEEL], BAND, IRON)


def small_chain(twin: bool) -> tuple[Part, ...]:
    p, b = Part("UBORE"), Part("UBORE")
    left, right = (-119, 99) if twin else (-68, 51)
    cheek(p, left, -202 if twin else -146, 113)
    cheek(p, right, 191 if twin else 134, 113)
    rod(p, (-4, left, 78), (-4, right, 78), 17, STEEL, sides=6)
    for y in (-12, -114) if twin else (0,):
        end = 229 if twin else 213
        casing(b, (-67 if twin else -84, end - 124, 37, -21), (-48, end - 124, 25, 38), BRASS, HATCH, y)
        rod(b, (end - 126, y, 0), (end - 13, y, 0), 14, STEEL, 10, 8)
        rod(b, (end - 125, y, 0), (end - 97, y, 0), 19, COLLAR, 16, 8, IRON)
        socket(b, (end - 14, y, 0), 1, 13, 14, IRON, STEEL, DARK)
    return p, b


def small_plasma(twin: bool) -> tuple[Part, ...]:
    p, b, mark = Part("UBORE"), Part("UBORE"), team()
    if twin:
        casing(p, (-118, 147, 51, 47), (-53, 79, 51, 142), PLATE, BAND, -5)
        mark.face(0, [(148, -56, 47), (148, 46, 47), (80, 46, 142), (80, -56, 142)], (1, 0, 1))
        rod(p, (14, -94, 102), (14, 83, 102), 13, STEEL, sides=6)
    else:
        casing(p, (-98, 127, 42, 34), (-72, 100, 42, 96), TRIM, HATCH, -6)
        for s in (-1, 1):
            low = [(-70, s * 34 - 6, 34), (92, s * 34 - 6, 34), (66, s * 119 - 6, 34), (-35, s * 119 - 6, 34)]
            high = [(-46, s * 34 - 6, 87), (63, s * 34 - 6, 87), (39, s * 95 - 6, 75), (-11, s * 95 - 6, 75)]
            mark.face(0, [low[2], low[3], high[3], high[2]], (0, s, 1))
            for j in (1, 3):
                k = (j + 1) % 4
                p.face(STEEL, [low[j], low[k], high[k], high[j]], (1 if j == 1 else -1, s, 0))
            p.face(BAND, high, (0, 0, 1))
            p.face(IRON, low, (0, 0, -1))
    rod(p, (0, 0, 0), (0, 0, 48), 56, IRON, 49, 8, start_cap=HUB)
    for y in (-98, -315) if twin else (-3,):
        h = 17 if twin else 12
        casing(b, (-62, 104, 45, h - 26), (-41, 104, 29, h + 45), BRASS, HATCH, y)
        rod(b, (-140, y, h), (161, y, h), 13, COLLAR, sides=6, start_cap=IRON)
        plasma(b, y, h, 161, 344 if twin else 350, 39)
    return p, b, mark


def small_rockets(level: int) -> tuple[Part, ...]:
    p, b = Part("UBORE"), Part("UBORE")
    right = 57 if level == 1 else 93
    cheek(p, right, right + 61, 96)
    p.loft(rect(-145, 148, 42, 1, -104), [(-67, -143, 114), (70, -143, 103), (70, -62, 103), (-67, -62, 114)], [TRIM, STEEL, IRON, STEEL], BAND, IRON)
    rod(p, (-4, -167 if level == 3 else -65, 75), (-4, right, 75), 11, STEEL, sides=6)
    if level == 1:
        expansion.pod(b, -112, 115, 0, 14, 36, 32, 1, 1)
    else:
        expansion.pod(b, -112, 115, 15, 14, 65, 32, 2, 1)
        if level == 3:
            expansion.pod(b, -112, 115, -188, 14, 33, 32, 1, 1)
    return p, b


def triple_tube(p: Part, twin: bool) -> None:
    # Three openings in a triangular cassette, with three steel bindings.
    profile = [(-68, -86), (68, -86), (100, -31), (32, 86), (-32, 86), (-100, -31)]
    uv: list[tuple[float, float]] = [(0.16, 1), (0.84, 1), (1, 0.68), (0.66, 0), (0.34, 0), (0, 0.68)]
    z = 0 if twin else 14
    prev: list[Vec] = []
    for x, r in [
        (-201, 1),
        (-145, 1),
        (-141, 1.035),
        (-123, 1.035),
        (-119, 1),
        (-12, 1),
        (-8, 1.035),
        (10, 1.035),
        (14, 1),
        (120, 1),
        (124, 1.035),
        (142, 1.035),
        (146, 1),
        (193, 1),
    ]:
        ring: list[Vec] = [(x, y * r, z + h * r) for y, h in profile]
        if not prev:
            p.face(SHADE, ring, (-1, 0, 0), uv)
        else:
            for i in range(6):
                j = (i + 1) % 6
                _, dy, dz = sub(ring[j], ring[i])
                p.face(STEEL if r > 1 else BRASS, [prev[i], ring[i], ring[j], prev[j]], (0, dz, -dy))
        prev = ring
    p.face(IRON, prev, (1, 0, 0), uv)
    for y, h in ((-51, -40), (51, -40), (0, 44)):
        socket(p, (192, y, z + h), 1, 38, 10, BRASS, IRON, DARK, 8)


def heavy_rockets(twin: bool) -> tuple[Part, ...]:
    p, slide = Part("UBORE"), Part("UBORE")
    if twin:
        casing(p, (-180, 138, 96, 0), (-130, 89, 23, 167), BRASS, TRIM)
        strut(slide, (12, 2, 121), (429, 2, 121), (22, 31), (22, 31), SHADE, STEEL)
        for x in (18, 418):
            rod(slide, (x, -105, 125), (x, 107, 125), 25, STEEL, sides=6, cap=HUB, start_cap=HUB)
            strut(slide, (x, 2, 20), (x, 2, 170), (16, 10), (23, 16), PLATE, BAND)
    else:
        cheek(p, -133, -197, 172, True)
        cheek(p, 137, 207, 172, True)
        rod(p, (-4, -134, 82), (-4, 139, 82), 17, STEEL, sides=6)
        slide.box(-226, 230, -27, 27, 5, 33, IRON, BAND)
        for x in (-226, 231):
            casing(slide, (x - 19, x + 19, 52, 1), (x - 12, x + 12, 24, 106), PLATE, STEEL)
    pods = []
    for _ in range(2 if twin else 1):
        case = Part("UBORE")
        triple_tube(case, twin)
        pods.append(case)
    return p, slide, *pods


def parts(name: str) -> tuple[Part, ...]:
    if name in expansion.BUILT:
        return expansion.parts(name)
    if name not in NEW_LABELS:
        raise ValueError(name)
    level = int(name[-1])
    match name[4:-1]:
        case "BS":
            return hydra(level)
        case "SM":
            return orca(level == 2)
        case "SCH":
            return small_chain(level == 2)
        case "SSP":
            return small_plasma(level == 2)
        case "SSR":
            return small_rockets(level)
        case "SMR":
            return heavy_rockets(level == 2)
        case _:
            raise ValueError(name)
