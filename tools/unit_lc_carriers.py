"""LC carriers, including their separate player colour panels and disabled forms."""

import math

import unit_lc as lc

from unit_geometry import Part, Vec, casing, rod, shell, socket
from unit_lc_weapons import team

HULLS = ("LCULU2", "LCULU3", "LCUHT1", "LCUNH", "LCUHERO") + tuple("LCU" + key + str(level) for key in ("CR", "CU", "FG") for level in (1, 2, 3))
WRECKS = ("NEXLCUCR", "NEXLCUCU", "NEXLCULU")


def blade(p: Part, side: int, tile: int, points: list[Vec], depth: float = 12, rim: int = 1) -> None:
    """Swept plate with a return. Points run from the inner root towards the nose."""
    top = [(x, side * y, z) for x, y, z in points]
    bottom = [(x, y, z - depth) for x, y, z in top]
    uv: list[tuple[float, float]] = [(0, 1), (1, 1), (0, 0)] if len(top) == 3 else [(0, 1), (1, 1), (1, 0), (0, 0)]
    p.face(tile, top, (0, 0, 1), uv)
    p.face(rim, bottom, (0, 0, -1), uv)
    for i, (x, y, z) in enumerate(top):
        j = (i + 1) % len(top)
        p.face(rim, [bottom[i], bottom[j], top[j], top[i]], (side * (top[j][1] - y), side * (x - top[j][0]), 0))


def pad(p: Part, x: float, y: float, z: float, r: float) -> None:
    rod(p, (x, y, z - 13), (x, y, z - 4), r, 1, r * 0.96, 8, 1)
    rod(p, (x, y, z - 4), (x, y, z), r * 0.9, 2, r * 0.82, 8, 8)


def lunar(level: int) -> tuple[Part, Part]:
    p, q = lc.lunar()
    if level == 2:
        # Stepped outer lip follows the shoulder all the way down to the skirt.
        blade(p, -1, 0, [(-119, 178, 101), (38, 203, 98), (40, 279, 21), (-67, 262, 24)], 25, 1)
        blade(p, -1, 4, [(-108, 192, 96), (37, 215, 91), (37, 274, 26), (-67, 257, 31)], 7, 0)
        return p, q
    blade(p, -1, 4, [(-118, 178, 99), (48, 191, 92), (43, 218, 80), (-107, 224, 82)], 18, 0)
    blade(p, -1, 3, [(-108, 204, 82), (40, 203, 86), (9, 279, 55), (-141, 266, 58)], 22, 0)
    blade(q, -1, 0, [(-86, 193, 115), (44, 212, 111), (39, 218, 84), (-91, 203, 87)], 7, 0)
    p.texture = Part("LCVEIL").texture
    for part in (p, q):
        for v in part.vertices:
            x, y, z = v.position
            v.position = x - 0.014, y, z
    blade(p, 1, 3, [(37, 140, 80), (297, 74, 99), (339, 116, 73), (52, 179, 60)], 34, 0)
    blade(p, 1, 3, [(43, 155, 63), (332, 105, 78), (310, 218, 63), (140, 250, 55)], 27, 0)
    blade(p, 1, 5, [(60, 156, 68), (317, 112, 82), (309, 140, 81), (80, 184, 68)], 8)
    return p, q


def crater(level: int) -> tuple[Part, Part]:
    p, q = Part("LCSPEAR"), team()
    last = level == 3
    z = (145, 232, 206)[level - 1]
    h = z - 146
    shell(
        p,
        [
            (-488, 117, 32, 72),
            (-398, 155, 24, 132),
            (-328, 145, 28, 143),
            (-180, 115, 31, 143),
            (57, 86, 44, 138),
            (405, 55, 38, 122 if last else 93),
            (486, 69, 29, 45),
        ],
        0,
        0,
        7,
        1,
    )
    pad(p, (-255, -245, -230)[level - 1], -1 if last else -4, 146, 76)
    # Raised dorsal ridge terminates in a pale split spear.
    tip = 128 if last else 98
    blade(p, 1, 0, [(-154, -77, 146), (57, -59, 149), (57, 59, 149), (-154, 77, 146)], 18)
    blade(p, 1, 12, [(54, -61, 150), (402, -38, tip), (402, 38, tip), (54, 61, 150)], 16)
    for s in (-1, 1):
        blade(p, s, 1, [(-156, 72, 147), (53, 0, 151), (63, 5, 150), (-156, 79, 147)], 6, 0)
        blade(p, s, 2, [(-467, 14, 100), (-420, 13, 136), (-415, 71, 135), (-466, 78, 100)], 19, 0)
        # The open channel separates the long hull from each outboard plane.
        blade(p, s, 0, [(-383, 93, 120), (284, 54, 98), (-138, 275, 60), (-330, 189, 78)], 53, 0)
        blade(p, s, 3, [(-308, 142, 112), (-172, 126, 104), (-151, 255, 74), (-232, 231, 85)], 22, 0)
        blade(p, s, 3, [(-154, 126, 106), (282, 65, 103), (-132, 247, 71)], 21, 0)
        blade(p, s, 0, [(-332, 176, 89), (-156, 158, 86), (-120, 276, 58), (-312, 304, 90)], 44, 0)
        # Shared leading edge of the outboard foil and folded team sail.
        a, b, c = ((-317, 269, 94), (316, 287, 18), (-370, 330, 18)) if last else ((-308, 298, 92), (392, 318, 9), (-366, 365, 9))
        blade(p, s, 0, [a, (-147, 249, 61), b], 11, 0)
        if level == 1:
            blade(q, s, 0, [a, b, c], 8, 0)
        else:
            blade(p, s, 10, [a, b, c], 12, 0)
            if last:
                blade(p, s, 4, [c, b, (144, 493, -54)], 9, 0)
                blade(q, s, 0, [a, (144, 493, -54), c], 8, 0)
            else:
                blade(q, s, 0, [c, b, (202, 433, -70)], 8, 0)
    for part in (p, q):
        for v in part.vertices:
            x, y, r = v.position
            v.position = x, y, r + h / 1000
    return p, q


def crusher(level: int) -> tuple[Part, Part]:
    p, q = Part("LCMAUL"), team()
    shell(p, [(-461, 156, 91, 108), (-352, 204, 65, 194), (-179, 164, 77, 200), (-156, 78, 126, 161)], 0, 6, 7, 1)
    for s in (-1, 1):
        y = s * 212
        casing(p, (-396, -159, 166, 2), (-365, -172, 146, 86), 0, 7, y, 1)
        casing(p, (-365, -166, 122, 75), (-340, -176, 94, 182), 0, 3, y, 1)
        blade(p, s, 3, [(-349, 84, 183), (-161, 87, 183), (-179, 296, 181), (-343, 296, 181)], 30, 2)
        # Each arm is a continuous tapered casting. Its inner wall slopes
        # down into the slot and the outer wall rolls under the painted tip.
        keel = [(-191, 29 * s, 116), (461, 75 * s, 138), (461, 228 * s, 88), (-92, 285 * s, 67)]
        deck = [(-187, 74 * s, 199), (404, 110 * s, 187), (404, 242 * s, 148), (-116, 287 * s, 132)]
        p.loft(keel[::s], deck[::s], [0, 0, 0, 0], 0, 1)
        blade(p, s, 5, [(-138, 100, 197), (-17, 109, 194), (-102, 271, 142)], 12, 0)
        blade(p, s, 2, [(-3, 113, 193), (17, 114, 193), (-59, 271, 143), (-78, 271, 143)], 8, 1)
        blade(p, s, 3, [(38, 120, 191), (190, 128, 189), (218, 253, 149), (-38, 271, 143)], 11, 0)
        # Both shoulders carry weapons. Keep their seats flush with the pivots.
        mx, my, mz = ((-253, 205 if s > 0 else -213, 188), (-256, 210 if s > 0 else -223, 190), (-256, 205 if s > 0 else -222, 184))[level - 1]
        rod(p, (mx, my, mz - 9), (mx, my, mz), 43, 7, 39, 8, 3)
        if level == 1:
            blade(q, s, 0, [(-368, 352, 78), (-167, 354, 78), (-156, 386, 9), (-395, 386, 10)], 9, 0)
            blade(p, s, 4, [(152, 131, 191), (409, 135, 187), (421, 232, 153), (165, 254, 155)], 12)
        else:
            blade(q, s, 0, [(202, 144, 187), (415, 171, 179), (417, 256, 154), (238, 274, 149)], 25, 0)
            blade(q, s, 0, [(415, 171, 179), (452, 147, 154), (452, 247, 126), (417, 256, 154)], 24, 0)
        if level == 3:
            blade(q, s, 0, [(-393, 355, 15), (-167, 365, 18), (-179, 489, -44), (-302, 479, -30)], 7, 0)
    for part in (p, q):
        for v in part.vertices:
            x, y, z = v.position
            if level == 1:
                v.position = x + 0.097, y - 0.012, z + 0.004
            if level == 3:
                v.position = x, y, z + 0.055
    return p, q


def crion() -> tuple[Part, Part]:
    p, q = Part("LCJADE"), team()
    shell(p, [(-495, 142, 79, 97), (-397, 161, 34, 99), (-123, 173, 45, 104), (102, 202, 26, 105), (144, 144, 25, 87)], 0, 0, 7, 1)
    # Broad central equipment bay. The stepped grille spans the split nose.
    pad(p, -328, -1, 103, 74)
    casing(p, (-170, 110, 89, 63), (-156, 90, 68, 121), 0, 6, floor=1)
    casing(p, (89, 442, 112, 25), (134, 396, 92, 107), 0, 5, floor=1)
    for x in (182, 265, 348):
        blade(p, 1, 2, [(x - 9, -64, 109), (x + 9, -64, 109), (x + 9, 64, 109), (x - 9, 64, 109)], 9, 0)
    for s in (-1, 1):
        shell(p, [(-454, 70, 15, 94), (-407, 83, 11, 194), (-301, 76, 21, 179), (-94, 61, 38, 103)], 0, 3, 1, 1, s * 209)
        blade(p, s, 3, [(-411, 156, 199), (-290, 177, 186), (-166, 214, 135), (-390, 268, 193)], 21)
        blade(q, s, 0, [(-417, 256, 196), (-297, 276, 180), (-212, 362, 98), (-472, 327, 129)], 6, 0)
        blade(p, s, 13, [(-244, 107, 113), (-36, 103, 114), (-21, 144, 112), (-196, 148, 120)], 20)
        blade(p, s, 0, [(-270, 135, 94), (62, 99, 125), (142, 264, 28), (-86, 282, 60)], 43, 0)
        blade(p, s, 4, [(-191, 175, 105), (66, 132, 125), (112, 222, 73), (-75, 256, 76)], 18, 0)
        blade(p, s, 3, [(60, 59, 134), (373, 87, 135), (417, 281, 39), (128, 278, 91)], 30, 0)
        blade(p, s, 0, [(118, 143, 106), (494, 144, 132), (447, 341, 31), (139, 268, 92)], 32, 1)
        blade(p, s, 3, [(102, 164, 120), (363, 152, 136), (358, 241, 113), (124, 248, 114)], 19)
        blade(p, s, 4, [(364, 120, 137), (491, 144, 139), (491, 246, 138), (366, 251, 117)], 65, 0)
        for x, y, z in [(-372, 216, 202), (423, 200, 142)]:
            rod(p, (x, s * y, z - 15), (x, s * y, z), 25, 7, 20, 8, 10)
    return p, q


def fang(hero: bool) -> tuple[Part]:
    p = Part("LCNOCT" if hero else "LCHOPE")
    shell(
        p,
        [
            (-247, 46, 27, 104),
            (-168, 82, 27, 151),
            (-84, 102, 28, 139),
            (32, 79, 28, 145),
            (152, 58, 28, 119),
            (232, 41, 28, 76) if hero else (295, 37, 28, 52),
        ],
        0,
        0 if hero else 3,
        7,
        1,
    )
    if hero:
        blade(p, 1, 9, [(166, -35, 120), (240, -34, 76), (240, 34, 76), (166, 35, 120)], 28, 0)
    # Broad swept fairing with two pale forward facets and a dorsal seam.
    shell(p, [(-221, 34, 108, 146), (-176, 53, 115, 183), (-131, 49, 119, 217), (18, 56, 129, 153)], 0, 0, 1, 1)
    for side in (-1, 1):
        blade(p, side, 3, [(-129, 3, 219), (13, 3, 158), (13, 32, 158), (-129, 28, 219)], 7, 1)
        blade(p, side, 1, [(-129, 30, 217), (13, 34, 156), (13, 54, 149), (-129, 49, 191)], 6, 0)
    blade(p, 1, 6, [(-220, -19, 149), (-174, -29, 187), (-174, 29, 187), (-220, 19, 149)], 10)
    for s in (-1, 1):
        # The wing has a deep, nearly vertical leading wall that
        # narrows out to a sharp trailing corner at the tail.
        foot = [(-247, 44 * s, 27), (-71, 130 * s, 27), (-282, 253 * s, 85), (-365, 213 * s, 78)]
        shoulder = [(-219, 36 * s, 75), (-82, 101 * s, 145), (-288, 239 * s, 130), (-356, 213 * s, 93)]
        p.loft(foot[::s], shoulder[::s], [0, 3, 4, 0], 0, 1)
        blade(p, s, 3, [(-278, 191, 135), (-110, 112, 145), (-133, 134, 148), (-265, 219, 139)], 19)
        blade(p, s, 0, [(-216, 34, 145), (-73, 83, 141), (-92, 105, 115), (-232, 56, 59)], 20)
        blade(p, s, 2, [(-339, 195, 104), (-224, 97, 121), (-218, 124, 129), (-312, 213, 120)], 18, 0)
        blade(p, s, 2, [(-323, 171, 99), (-240, 108, 103), (-229, 122, 110), (-311, 194, 110)], 19, 0)
        # The flat inner shoulder breaks into a steep ramp, with the
        # same white slats running down to the squared-off outer lip.
        low = [(147, 40 * s, 27), (365, 39 * s, 27), (365, 218 * s, 0), (147, 137 * s, 0)]
        high = [(147, 40 * s, 134), (265, 40 * s, 134), (265, 137 * s, 107), (147, 137 * s, 107)]
        p.loft(low[::s], high[::s], [0, 6, 0, 0], 0, 1)
        blade(p, s, 0, [(2, 57, 134), (154, 40, 134), (155, 137, 107), (39, 96, 117)], 56, 0)
        blade(p, s, 3, [(155, 52, 136), (237, 52, 136), (233, 108, 119), (155, 122, 115)], 9)
        blade(p, s, 6, [(235, 47, 136), (265, 47, 136), (265, 133, 111), (235, 131, 111)], 9)
        if hero:
            blade(p, s, 3, [(-35, 9, 146), (149, 6, 136), (77, 47, 131)], 10)
            rod(p, (-199, s * 80, 80), (-204, s * 87, 123), 18, 1, 12, 8, 15)
            rod(p, (110, 52 * s, 100), (110, 53 * s, 139), 18, 1, 12, 8, 14)
        else:
            # The blue hull uses yellow chevrons and paired slats.
            blade(p, s, 12, [(-12, 4, 156), (160, 3, 147), (106, 61, 144)], 16, 0)
            blade(p, s, 4, [(-248, 33, 123), (-202, 34, 157), (-205, 71, 123), (-261, 97, 101)], 21, 0)
            blade(p, s, 13, [(-201, 57, 149), (-96, 93, 149), (-107, 120, 142)], 15, 1)
    return (p,)


def heavy_pod(p: Part, side: int, level: int) -> None:
    """Fat Girl's narrow ridge, steep inner cheek and wide outboard skirt."""
    # Distances from the centreline in the original hull. The thin crest
    # and the deep outer return have different tapers around the gun mount.
    # Each row runs from the inner sill over the crest and under the skirt.
    stations = [
        (-144, [(168, 106), (166, 137), (196, 166), (236, 166), (304, 136), (326, 111), (302, 84), (217, 84)]),
        (-82, [(141, 107), (153, 263), (164, 307), (254, 307), (330, 211), (379, 111), (344, 37), (237, 32)]),
        (-15, [(115, 111), (117, 287), (163, 354), (231, 354), (376, 310), (416, 111), (357, 26), (247, 26)]),
        (4, [(116, 116), (118, 283), (166, 357), (231, 357), (389, 328), (416, 111), (357, 24), (242, 24)]),
        (111, [(121, 140), (122, 257), (174, 343), (241, 343), (389, 309), (416, 111), (357, 18), (219, 18)]),
        (310, [(130, 187), (130, 210), (188, 290), (260, 290), (389, 273), (416, 111), (357, 6), (187, 6)]),
        (345, [(131, 174), (131, 202), (190, 269), (274, 269), (359, 243), (416, 111), (357, 4), (183, 4)]),
        (385, [(158, 157), (161, 190), (191, 232), (284, 232), (337, 218), (383, 127), (344, 55), (184, 55)]),
        (433, [(191, 157), (191, 175), (199, 186), (289, 186), (299, 177), (299, 164), (289, 147), (201, 147)]),
    ]
    previous: list[Vec] = []
    for x, section in stations:
        row: list[Vec] = [(x, side * y, z) for y, z in section]
        if previous:
            for j, tile in enumerate((1, 0, 7, 5, 0, 1, 1, 0)):
                k = (j + 1) % len(row)
                _, y, z = row[j]
                _, yy, zz = row[k]
                p.face(tile, [previous[j], row[j], row[k], previous[k]], (0, side * (z - zz), side * (yy - y)))
        if x in (-144, 433):
            p.face(9, row, (x, 0, 0), [(0, 0.78), (0, 0.29), (0.23, 0), (0.69, 0), (0.94, 0.31), (1, 0.72), (0.8, 1), (0.24, 1)])
        previous = row

    # The centre of the mount sits slightly off the crest on either side.
    y = 210 if side > 0 else -213
    casing(p, (-24, 118, 66, 302), (-12, 106, 56, 355), 0, 5, y, 1)
    pad(p, 49, y, 357, 61)
    blade(p, side, 5, [(116, 177, 345), (306, 190, 295), (305, 256, 295), (116, 239, 345)], 10, 7)
    blade(p, side, 5, [(126, 257, 341), (305, 274, 291), (305, 369, 280), (126, 373, 314)], 13, 0)
    blade(p, side, 0, [(315, 194, 291), (399, 205, 223), (395, 294, 217), (317, 343, 284)], 17, 1)
    if level > 1:
        blade(p, side, 6, [(12, 256, 356), (101, 268, 340), (101, 368, 319), (12, 374, 334)], 16, 0)
    if level == 3:
        blade(p, side, 9, [(329, 207, 282), (370, 212, 249), (370, 291, 246), (329, 303, 278)], 13, 0)
    # A raised rim frames each lamp without widening the inner wall.
    rod(p, (238, side * 237, 279), (238, side * 237, 319), 33, 7, 30, 10, 1)
    rod(p, (238, side * 237, 318), (238, side * 237, 324), 24, 1, 21, 10, 15)
    rod(p, (72, side * 380, 233), (72, side * 404, 233), 36, 1, 32, 10, 1)
    rod(p, (72, side * 403, 233), (72, side * 410, 233), 24, 7, 21, 10, 15)
    p.face(9, [(185, side * 412, 174), (280, side * 412, 174), (280, side * 400, 258), (185, side * 400, 258)], (0, side, 0))
    socket(p, (-144, y, 126), -1, 29, 10, 7, 1, 9)
    for x in (20, 76, 132, 188):
        casing(p, (x - 15, x + 16, 11, 88), (x - 11, x + 12, 10, 174), 1, 7, side * 405, 1)


def heavy(level: int) -> tuple[Part, Part]:
    p, q = Part("LCBARGE"), team()
    shell(p, [(-414, 62, 84, 133), (-308, 116, 46, 179), (-149, 93, 51, 226), (-80, 95, 127, 244)], 0, 3, 9, 1)
    # The low connecting deck is visible between the tapered centre
    # cover and each pod. Keep it below the four grille bars.
    p.loft(
        [(24, -171, 144), (309, -171, 144), (309, 171, 144), (24, 171, 144)],
        [(46, -171, 258), (333, -171, 200), (333, 171, 200), (46, 171, 258)],
        [0, 0, 0, 0],
        0,
        1,
    )
    casing(p, (-265, 36, 97, 166), (-253, 48, 46, 297), 0, 5, floor=1)
    blade(p, 1, 9, [(-222, -40, 299), (-129, -40, 299), (-129, 40, 299), (-222, 40, 299)], 9, 1)
    p.loft(
        [(-111, -90, 129), (324, -47, 121), (324, 47, 121), (-111, 90, 129)],
        [(43, -95, 303), (375, -47, 211), (375, 47, 211), (43, 95, 303)],
        [0, 0, 0, 0],
        3,
        1,
    )
    for i in range(4):
        x = 83 + i * 48
        width = 81 - i * 7
        z = 303 - (x - 43) * 92 / 332
        blade(p, 1, 1, [(x - 14, -width, z + 8), (x + 14, -width + 4, z), (x + 14, width - 4, z), (x - 14, width, z + 8)], 12, 7)
    # The stepped cooling blister survives even on c4, which has
    # outboard mounts in place of a central weapon seat.
    casing(p, (-399, -210, 82, 128), (-362, -223, 68, 285), 0, 9, floor=1)
    casing(p, (-362, -223, 68, 281), (-351, -242, 58, 305), 7, 9, floor=1)
    for x in (-331, -301, -271):
        casing(p, (x - 6, x + 6, 56, 300), (x - 5, x + 5, 53, 310), 7, 1, floor=None)
    if level == 2:
        # c3 carries its third mount above the stern bridge.
        casing(p, (-388, -229, 75, 127), (-349, -271, 49, 318), 0, 6, floor=1)
        pad(p, -309, 1, 325, 48)
    for s in (-1, 1):
        heavy_pod(p, s, level)
        # Each tail foot slopes up and aft into the central cooling blister.
        blade(p, s, 0, [(-381, 61, 259), (-234, 61, 262), (-195, 235, 163), (-346, 249, 156)], 92, 0)
        blade(p, s, 5, [(-373, 78, 252), (-243, 78, 255), (-224, 211, 180), (-347, 222, 174)], 14, 7)
        first = len(p.vertices)
        casing(p, (-412, -178, 74, 57), (-382, -229, 68, 168), 6, 3, s * 292, 1)
        casing(p, (-374, -235, 41, 146), (-349, -246, 28, 428 if level == 3 else 451), 0, 7, s * 278, 1)
        casing(q, (-361, -254, 7, 165), (-348, -262, 6, 420), 0, 0, s * 315, 0)
        rod(p, (-307, s * 275, 381), (-307, s * 241, 381), 25, 1, 19, 8, 15)
        # The feet and vertical faces share a mirrored 20 degree yaw.
        angle = s * math.radians(20)
        co, si = math.cos(angle), math.sin(angle)
        for v in p.vertices[first:] + q.vertices[-24:]:
            x, y0, z = v.position
            nx, ny, nz = v.normal
            x += 0.309
            y0 -= 0.274 * s
            v.position = co * x - si * y0 - 0.309, si * x + co * y0 + 0.274 * s, z
            v.normal = co * nx - si * ny, si * nx + co * ny, nz
        if level == 3:
            pad(p, -309, 273 if s > 0 else -274, 435, 39)
    return p, q


def wreck(name: str) -> tuple[Part]:
    body = {"NEXLCULU": lc.lunar, "NEXLCUCR": lambda: crater(1), "NEXLCUCU": lambda: crusher(1)}[name]()[0]
    body.texture = Part("LCASHRAIL" if name.endswith("LU") else "LCASHPLATE").texture
    if name.endswith("LU"):
        # Sheared-off team panels leave bent ribs on both legs.
        blade(body, 1, 6, [(-115, -167, 105), (10, -170, 106), (22, -142, 136), (-97, -137, 129)], 20)
        blade(body, 1, 0, [(142, 17, 140), (316, 50, 130), (330, 88, 105), (189, 75, 122)], 23)
    if name.endswith("CU"):
        body.texture = Part("LCASHMAUL").texture
        blade(body, 1, 1, [(221, 149, 194), (483, 121, 166), (505, 209, 118), (264, 239, 153)], 34)
    scale = 0.8 if name.endswith("CR") else 1
    for v in body.vertices:
        x, y, z = v.position
        # The starboard arm folds down more steeply, leaving a crushed shoulder.
        bend = 0.22 if name.endswith("CU") and y > 0 else 0.11 if name.endswith("CR") else 0.05
        run = max(0.0, x - 0.08)
        v.position = scale * (x + 0.07 * y), scale * (y - 0.05 * x + bend * run), scale * (0.92 * z - 0.08 * y - 0.055 * x - bend * run)
        # The fold changes the tangent plane at the base of the arms.
        nx, ny, nz = v.normal
        nz /= 0.92
        nx += 0.055 * nz
        ny += 0.08 * nz
        shear = bend if run else 0
        dx = (nx + shear * nz - (shear - 0.05) * ny) / (1 - 0.07 * (shear - 0.05))
        dy = ny - 0.07 * dx
        length = math.hypot(dx, dy, nz)
        v.normal = dx / length, dy / length, nz / length
    return (body,)


def parts(name: str) -> tuple[Part, ...]:
    if name in WRECKS:
        return wreck(name)
    if name in ("LCUHERO", "LCUNH"):
        return fang(name == "LCUHERO")
    if name == "LCUHT1":
        return crion()
    return {"LU": lunar, "FG": heavy, "CU": crusher, "CR": crater}[name[3:5]](int(name[-1]))
