"""LC flight and utility rigs. Lengths use thousandths of a game unit."""

import math

from unit_geometry import Part, Vec, casing, rod, shell, socket
from unit_lc_carriers import blade, pad
from unit_lc_weapons import team

HULLS = ("LCUME1", "LCUME2", "LCUME3", "LCUSF1", "LCUSF2", "LCUBO1", "LCUBO2", "LCUUT", "LCUUFO", "LCUAS", "LCUTD")
WRECKS = ("NEXUCSUBU1",)


def light(p: Part, row: list[Vec]) -> None:
    p.face(0, row, (-1, 0, 0), [(0.03, 0.51), (0.03, 0.99), (0.22, 0.99), (0.22, 0.51)])


def meteor(level: int) -> tuple[Part, Part, Part]:
    p, b, q = Part("LCMETEOR"), Part("LCLD", 1, inset=0), team()
    shell(p, [(-283, 37, 145, 185), (-202, 94, 128, 184), (-68, 98, 99, 189), (51, 38, 110, 144)], 0, 0, 7, 1)
    blade(p, 1, 3, [(-255, 46, 186), (-67, 43, 191), (-46, 209, 145), (-138, 229, 144)], 24)
    blade(p, 1, 5, [(-190, 65, 189), (-48, 58, 187), (-12, 104, 180), (-216, 139, 174)], 19)
    blade(q, 1, 0, [(-65, 94, 191), (-12, 103, 185), (-42, 214, 143), (-65, 214, 144)], 5, 0)
    # Keep the broad, squared forward plate tucked under its narrow rail.
    blade(p, -1, 0, [(-210, 31, 186), (53, 19, 145), (342, 100, 68), (160, 186, 45)], 28, 5)
    blade(p, -1, 3, [(-146, 65, 161), (47, 55, 140), (156, 184, 46), (-143, 125, 116)], 29, 3)
    blade(p, -1, 3, [(42, 53, 143), (181, 92, 96), (311, 172, 55), (151, 185, 46)], 27, 3)
    blade(p, -1, 5, [(177, 98, 102), (341, 100, 68), (312, 172, 55), (177, 180, 55)], 19, 5)
    blade(p, -1, 3, [(186, 135, 80), (306, 142, 63), (303, 169, 60), (186, 177, 58)], 9)
    blade(p, -1, 4, [(-50, 21, 178), (342, 100, 70), (331, 122, 62), (-50, 51, 163)], 22)
    # The long wing also carries service hatches below its leading edge.
    blade(p, -1, 7, [(-132, 75, 136), (46, 69, 109), (39, 123, 75), (-117, 129, 87)], 10, 6)
    blade(p, -1, 7, [(51, 74, 103), (279, 119, 44), (257, 165, 29), (86, 160, 48)], 12, 3)
    blade(p, 1, 7, [(-208, 96, 157), (-79, 79, 158), (-69, 190, 129), (-138, 213, 126)], 9, 5)
    casing(p, (-264, -171, 60, 127), (-252, -194, 54, 189), 0, 6, floor=1)
    if level >= 2:
        # A dropped counterplane joins the short end of the tail under the flash.
        blade(p, -1, 0, [(-281, 45, 152), (-144, 124, 116), (-222, 221, 30), (-297, 173, 66)], 22, 1)
        blade(p, -1, 3, [(-279, 71, 139), (-160, 126, 112), (-215, 206, 45), (-293, 169, 73)], 10, 0)
    if level == 3:
        blade(p, 1, 6, [(-156, 185, 147), (-74, 177, 152), (-71, 267, 78), (-118, 272, 75)], 23)
        blade(p, -1, 5, [(159, 175, 53), (241, 167, 58), (245, 257, -16), (197, 262, -19)], 22)
    if level >= 2:
        # Clear the deeper tail root and keep the light on its diagonal seam.
        b.origin = (-10, -15, 12)
    light(b, [(-55, 37, 48), (70, -40, -13), (55, -37, -48), (-70, 40, 13)])
    return p, b, q


def fighter(two: bool) -> tuple[Part]:
    p = Part("LCSPEAR")
    # The spine, outer wing and tip rails break at different stations.
    # The upgraded plane carries the hardpoints 56 units farther forward.
    tail = (
        [(-371, 94, 39, 84), (-249, 145, 37, 115), (-109, 110, 36, 171), (-5, 112, 37, 172)]
        if two
        else [(-355, 49, 37, 83), (-261, 75, 35, 111), (-170, 85, 34, 171), (-58, 115, 34, 173)]
    )
    nose = (
        [(108, 84, 38, 134), (217, 112, 42, 116), (405, 46, 37, 63), (545, 44, 32, 67), (636, 7, 34, 57)]
        if two
        else [(119, 115, 40, 116), (361, 56, 34, 61), (564, 52, 31, 42)]
    )
    shell(p, [*tail, *nose], 0, 0, 7, 1)
    pad(p, -92 if two else -128, 0, 175, 66)
    begin = -5 if two else -58
    blade(p, 1, 12, [(begin, -58, 177), (210, -44, 122), (210, 44, 122), (begin, 58, 177)], 11)
    blade(p, 1, 4, [(210, -41, 122), (405 if two else 361, -26, 66), (405 if two else 361, 26, 66), (210, 41, 122)], 10, 0)
    for s in (-1, 1):
        if two:
            # A broad delta with a short squared-off rail on each outer corner.
            blade(p, s, 0, [(-362, 34, 84), (-234, 53, 115), (42, 328, 25), (-157, 255, 10)], 24, 1)
            blade(p, s, 3, [(-326, 72, 86), (-241, 70, 114), (-90, 250, 32), (-162, 235, 22)], 14, 0)
            blade(p, s, 6, [(-234, 53, 115), (-10, 112, 121), (116, 328, 25), (42, 328, 25)], 27, 0)
            blade(p, s, 0, [(-10, 112, 121), (217, 112, 116), (116, 328, 25)], 23, 1)
            blade(p, s, 4, [(21, 124, 121), (187, 124, 117), (114, 300, 40)], 11, 0)
            blade(p, s, 3, [(42, 327, 26), (116, 327, 26), (116, 371, 25), (42, 371, 25)], 30, 0)
            blade(p, s, 2, [(114, 341, 22), (190, 341, 22), (190, 359, 22), (114, 359, 22)], 24, 0)
            blade(p, s, 3, [(545, 11, 67), (603, 51, 42), (590, 96, 40), (550, 95, 47)], 16, 7)
        else:
            # Both arms of the V meet the centre block at the wing tip.
            blade(p, s, 0, [(-63, 75, 136), (119, 98, 119), (66, 336, 22), (-10, 336, 22)], 29, 1)
            blade(p, s, 6, [(-57, 96, 133), (105, 104, 121), (65, 327, 30), (-8, 327, 30)], 16, 3)
            blade(p, s, 3, [(-222, 264, 6), (-214, 252, 21), (19, 335, 25), (12, 375, 6)], 15, 0)
            blade(p, s, 3, [(51, 335, 24), (197, 290, 21), (205, 306, 6), (53, 378, 7)], 15, 0)
            blade(p, s, 2, [(-10, 336, 23), (66, 336, 23), (66, 380, 6), (-10, 380, 6)], 28, 0)
        # Attach the weapon socket to the underside at the original hardpoint.
        y = 240 if s > 0 else -230
        x = 74 if two else 18
        rod(p, (x, y, 12), (x, y, 65), 27, 7, 35, 8, 0, start_cap=8)
    return (p,)


def bomber(two: bool) -> tuple[Part, Part, Part]:
    p, b, q = Part("LCTHUNDER"), Part("LCLD", 1, inset=0), team()
    # Arch over the weapon centre. The aft crossmember stays above the opening.
    shell(
        p,
        [
            (-496, 197, 169, 247),
            (-346, 242, 178, 331),
            (-238, 141, 201, 369),
            (-115, 203, 220, 382),
            (168, 129, 202, 404),
            (456, 112, 182, 316),
            (620, 181, 101, 235),
            (735, 146, 55, 204),
            (802, 114, 32, 125),
        ],
        0,
        0,
        7,
        1,
    )
    casing(p, (571, 777, 99, 101), (620, 740, 71, 215), 0, 6, floor=1)
    # The roof slopes through the round cap. Seat the rim above the
    # high edge of the roof so that the whole disc reads from above.
    rod(p, (566, 0, 231), (566, 0, 292), 56, 0, 48, 16, 1)
    rod(p, (566, 0, 292), (566, 0, 298), 38, 7, 34, 16, 2)
    for s in (-1, 1):
        # Broad diagonal webs run from the wing knees along the neck.
        blade(p, s, 0, [(-273, 130, 374), (159, 82, 389), (-65, 206, 319), (-224, 275, 342)], 54, 0)
        blade(p, s, 4, [(-236, 145, 376), (90, 102, 392), (-59, 177, 347), (-212, 221, 348)], 15, 0)
        blade(p, s, 0, [(-292, 123, 370), (-140, 28, 219), (-107, 391, 162), (-254, 506, 109)], 49, 0)
        blade(p, s, 5, [(-291, 202, 374), (-196, 153, 364), (-107, 391, 162), (-174, 364, 296)], 23, 0)
        blade(p, s, 0, [(-421, 270, 314), (-291, 202, 374), (-174, 364, 296), (-298, 487, 202)], 34, 0)
        # Pale slats follow the two bevels at the shoulders of the nose.
        p.face(6, [(620, s * 105, 236), (735, s * 85, 205), (735, s * 147, 162), (620, s * 182, 197)], (0, s, 1))
        blade(p, s, 0, [(-493, 117, 231), (-251, 86, 362), (-227, 248, 324), (-482, 283, 202)], 62, 0)
        blade(p, s, 0, [(-433, 151, 247), (-246, 99, 363), (174, 54, 316), (-190, 210, 278)], 58, 0)
        blade(p, s, 4, [(-534, 236, 196), (-287, 202, 366), (-251, 505, 123), (-537, 398, 143)], 33, 0)
        blade(p, s, 4, [(-468, 225, 282), (-405, 252, 330), (-451, 415, 221), (-518, 389, 178)], 33, 0)
        blade(p, s, 3, [(-372, 256, 350), (-286, 223, 376), (-246, 344, 314), (-345, 391, 277)], 24, 0)
        blade(q, s, 0, [(-538, 397, 132), (-251, 506, 110), (-364, 613, 9), (-493, 564, 14)], 9, 0)
        # Mirrored halves of the dorsal arrow, including the dark central seam.
        blade(p, s, 3, [(-379, 5, 319), (-237, 5, 377), (-241, 118, 369), (-377, 98, 316)], 21)
        blade(p, s, 2, [(-239, 6, 378), (159, 2, 409), (-234, 104, 375)], 15)
        blade(p, s, 0, [(-228, 62, 379), (167, 4, 407), (-227, 120, 369)], 10)
        if two:
            blade(p, s, 4, [(-501, 381, 185), (-416, 420, 182), (-631, 774, 38)], 11)
            blade(p, s, 4, [(-350, 432, 185), (-268, 470, 185), (-423, 696, 103)], 10)
            rod(p, (-398, s * 148, 291), (-360, s * 151, 315), 32, 1, 26, 8, 2)
    # Seat the entire animated exhaust strip on the aft face of the arch.
    shell(p, [(-509, 173, 164, 255), (-484, 183, 172, 260), (-428, 180, 196, 286)], 1, 9, 1, 1)
    w = 168 if two else 202
    light(b, [(-513, w, 258), (-513, -w, 258), (-513, -w, 160), (-513, w, 160)])
    return p, b, q


def gouger() -> tuple[Part, Part, Part]:
    p, b, q = Part("LCDIGGER"), Part("LCDIGGER"), team()
    shell(p, [(-472, 38, 81, 155), (-426, 82, 18, 128), (-393, 213, 0, 142), (-186, 249, 0, 203), (42, 201, 0, 166), (188, 228, 0, 148)], 0, 3, 9, 1)
    for s in (-1, 1):
        blade(p, s, 3, [(-399, 169, 102), (33, 170, 161), (56, 364, 80), (-209, 366, 38)], 38, 0)
        blade(p, s, 0, [(37, 185, 155), (459, 273, 74), (468, 335, 51), (39, 371, 79)], 55, 0)
        blade(p, s, 6, [(124, 234, 137), (386, 270, 88), (402, 315, 73), (143, 297, 124)], 18)
        blade(p, s, 0, [(-402, 163, 100), (-179, 172, 109), (-193, 363, 45), (-393, 294, 41)], 41, 0)
        blade(q, s, 0, [(-393, 295, 36), (-188, 343, 46), (-203, 368, 8), (-392, 302, 7)], 7, 0)
        rod(p, (-384, 129 * s, 218), (-95, 129 * s, 218), 57, 6, 53, 10, 7)
        socket(p, (-385, 129 * s, 218), -1, 57, 28, 7, 1, 11, 10)
        socket(p, (-94, 129 * s, 218), 1, 45, 12, 7, 1, 11)
        rod(p, (-308, 129 * s, 145), (-308, 129 * s, 206), 48, 1, 43, 6)
        rod(b, (-149, 206 * s, 3), (167, 206 * s, 3), 27, 7, 23, 6, 7, start_cap=1)
        rod(b, (-166, 224 * s, -9), (-166, 224 * s, -105), 21, 1, 21, 6, 2)
    # Rear scraper opposes the leading edge on the same rotating tool.
    for j in range(4):
        z = -119 + j * 29
        x = -179 + j * 7
        casing(b, (x, x + 19, 258, z), (x + 7, x + 25, 257, z + 29), 7, 0, floor=1)
    for s in (-1, 1):
        rod(b, (-151, s * 206, 0), (-151, s * 267, 0), 29, 1, 26, 8, 7)
    casing(p, (166, 209, 250, 0), (170, 191, 225, 139), 0, 3, floor=1)
    for i in range(4):
        x = -453 + i * 81
        w = 38 + 16 * i
        casing(p, (x, x + 84, w, 117 + i * 13), (x + 9, x + 78, w - 4, 158 + i * 14), 7, 3, floor=1)
    q.face(0, [(192, -226, 140), (192, 226, 140), (210, 254, 1), (210, -254, 1)], (1, 0, 0))
    # Bent working edge and two cheeks on the moving node.
    for i in range(5):
        z = -116 + 37 * i
        x = 142 + (i - 2) ** 2 * 5
        casing(b, (x - 21, x + 12, 263, z), (x - 16, x + 17, 261, z + 37), 7, 0, floor=1)
    for s in (-1, 1):
        casing(b, (-179, 172, 17, -22), (-105, 156, 14, 42), 0, 7, 266 * s, 1)
        casing(b, (121, 183, 19, -77), (131, 166, 16, 80), 0, 2, 252 * s, 1)
    return p, b, q


def transporter() -> tuple[Part, Part]:
    p, b = Part("LCPORT"), Part("LCLD", 1, inset=0)
    shell(
        p,
        [(-307, 59, 66, 158), (-261, 86, 48, 241), (-106, 186, 12, 217), (42, 195, 2, 193), (249, 151, -32, 165), (381, 165, -44, 113), (582, 44, -78, -2)],
        0,
        0,
        1,
        1,
    )
    p.loft(
        [(-272, -54, 195), (210, -131, 130), (404, 0, 106), (210, 131, 130), (-272, 54, 195)],
        [(-261, -46, 263), (209, -113, 199), (401, 0, 141), (209, 113, 199), (-261, 46, 263)],
        [2] * 5,
        5,
        1,
    )
    # The original nose has a continuous pale outline around a dark
    # tapered centre and a pair of inward-facing cheek marks.
    for s in (-1, 1):
        blade(p, s, 0, [(401, 0, 141), (587, 0, -2), (587, 44, -2), (401, 140, 141)], 32, 0)
        blade(p, s, 0, [(249, 148, 167), (401, 32, 140), (587, 44, -2), (381, 200, 34)], 56, 0)

        def trim(tile: int, points: list[tuple[int, int]], lift: int = 0, side: int = s) -> None:
            blade(p, side, tile, [(x, y, 146 + lift - (x - 401) * 143 / 186) for x, y in points], 6, 0)

        trim(2, [(401, 116), (546, 57), (546, 72), (401, 133)])
        trim(2, [(536, 61), (571, 0), (583, 0), (546, 72)], 2)
        trim(1, [(414, 34), (468, 66), (459, 88), (406, 60)])
        trim(2, [(415, 42), (455, 66), (451, 77), (412, 54)], 3)
        trim(2, [(387, 98), (397, 0), (411, 0), (405, 109)])
        blade(p, s, 2, [(202, 109, 202), (400, 0, 146), (405, 14, 143), (209, 122, 201)], 15, 0)
        blade(p, s, 2, [(-260, 43, 265), (210, 106, 201), (213, 118, 199), (-261, 56, 263)], 18, 0)
        blade(p, s, 0, [(-280, 184, 95), (-163, 135, 130), (-102, 282, 119), (-303, 353, 70)], 74, 0)
        blade(p, s, 3, [(-270, 186, 127), (-166, 151, 160), (-215, 272, 110), (-273, 315, 96)], 27, 0)
        blade(p, s, 0, [(-106, 171, 195), (238, 144, 162), (235, 381, 9), (-41, 552, 1)], 47, 0)
        blade(p, s, 0, [(-51, 526, -4), (150, 506, -31), (144, 546, 51), (2, 562, 86)], 14, 7)
        blade(p, s, 5, [(81, 84, 199), (319, 72, 165), (382, 201, 55), (241, 262, 102)], 61, 0)
        # One shallow ribbed panel follows the sloping wing skin.
        blade(p, s, 6, [(-97, 227, 171), (141, 221, 151), (168, 481, 14), (-39, 516, 26)], 12, 0)
        # The light node sits 18 aft and 260 below the hull. Match the
        # diagonal trailing edge and keep the luminous slit clear of its lip.
        blade(p, s, 1, [(-111, 237, 157), (-86, 237, 157), (-43, 466, 45), (-64, 466, 45)], 57, 1)
        light(b, [(-98, 241 * s, 416), (-52, 461 * s, 308), (-54, 461 * s, 250), (-100, 241 * s, 358)])
    shell(p, [(-301, 59, 166, 230), (-264, 62, 165, 246)], 1, 0, 1, 1)
    light(b, [(-288, 80, 502), (-288, -80, 502), (-294, -80, 426), (-294, 80, 426)])
    return p, b


def mercury() -> tuple[Part, ...]:
    p, a, c, q, b = Part("LCMERCURY"), Part("LCMERCURY"), Part("LCMERCURY"), team(), Part("LCLD", 1, inset=0)
    # The upper spine and lower sponsons taper independently. Each
    # station carries the deep side wall, shelf and raised roof in one skin.
    stations = [
        # x, keel, half beam, shoulder height, ridge half width, roof
        (-483, 136, 89, 161, 63, 176),
        (-423, 150, 118, 195, 86, 222),
        (-312, 144, 224, 261, 148, 307),
        (-223, 131, 204, 243, 124, 291),
        (-97, 125, 177, 224, 103, 268),
        (56, 113, 142, 201, 82, 243),
        (175, 101, 112, 181, 57, 222),
        (214, 97, 105, 168, 54, 181),
        (268, 92, 96, 160, 51, 171),
        (370, 58, 83, 111, 47, 125),
        (498, 18, 64, 43, 40, 64),
    ]
    for s in (-1, 1):
        prev: list[Vec] = []
        for i, (x, keel, width, shelf, ridge, roof) in enumerate(stations):
            row: list[Vec] = [
                (x, 0, keel),
                (x, s * (width - 9), keel),
                (x, s * width, shelf - 12),
                (x, s * (width - 10), shelf),
                (x, s * (ridge + 8), shelf),
                (x, s * ridge, roof),
                (x, 0, roof),
            ]
            if prev:
                for j, (tile, n) in enumerate([(1, (0, 0, -1)), (0, (0, s, 0)), (7, (0, s, 1)), (0, (0, 0, 1)), (1, (0, s, 0)), (0, (0, 0, 1))]):
                    if j == 1 and i == 4:
                        tile = 3
                    if j == 4 and 3 <= i <= 6:
                        tile = 2
                    if j == 5 and i == 7:
                        tile = 11
                    p.face(tile, [prev[j], row[j], row[j + 1], prev[j + 1]], n)
            if i in (0, len(stations) - 1):
                for j in range(1, 6):
                    p.face(11 if i else 9, [row[0], row[j], row[j + 1]], (1 if i else -1, 0, 0), [(0, 1), (1, 1), (0.5, 0)])
            prev = row
        # Raked black windscreen with a narrow, worn frame on each cheek.
        blade(p, s, 7, [(173, 48, 226), (216, 45, 183), (217, 56, 183), (174, 58, 226)], 7, 1)
        blade(p, s, 1, [(211, 0, 188), (229, 0, 183), (229, 52, 183), (211, 54, 188)], 6, 0)
        # Four flush inset plates per side, shrinking toward the nose.
        for i in range(2, 6):
            x, _, _, _, w, z = stations[i]
            x1, _, _, _, w1, z1 = stations[i + 1]
            blade(p, s, 3, [(x + 7, w * 0.55, z + 2), (x1 - 7, w1 * 0.55, z1 + 4), (x1 - 7, w1, z1 + 4), (x + 7, w, z + 2)], 12, 7)
            blade(p, s, 7, [(x + 7, w * 0.59, z + 3), (x + 14, w * 0.59, z + 3), (x + 14, w - 3, z + 3), (x + 7, w - 3, z + 3)], 5, 1)
        # Flared aft engines with a single grille and a narrow light slit.
        base = [(-502, 262 * s, 104), (-484, 89 * s, 142), (-242, 135 * s, 123), (-217, 258 * s, 127), (-312, 334 * s, 91)]
        cap = [(-459, 277 * s, 162), (-424, 117 * s, 228), (-272, 134 * s, 236), (-242, 210 * s, 204), (-344, 321 * s, 154)]
        p.loft(base[::s], cap[::s], [6, 0, 1, 0, 0] if s > 0 else [0, 1, 0, 6, 0], 0, 1)
        blade(p, s, 6, [(-456, 265, 172), (-422, 137, 226), (-376, 153, 218), (-403, 288, 168)], 13, 0)
        blade(p, s, 8, [(-397, 266, 181), (-372, 192, 211), (-306, 196, 209), (-344, 290, 172)], 16, 0)
        # The rear vanes rise, while the much smaller front pair droop.
        blade(p, s, 2, [(-295, 147, 239), (-101, 102, 198), (-153, 234, 334), (-252, 263, 355)], 7, 7)
        blade(p, s, 2, [(60, 127, 185), (249, 72, 135), (218, 173, 69), (133, 198, 92)], 7, 7)
        blade(p, s, 0, [(-424, 0, 226), (-312, 0, 315), (-304, 84, 310), (-420, 57, 224)], 21, 1)
        blade(q, s, 0, [(-388, 0, 257), (-316, 0, 321), (-316, 70, 321), (-388, 40, 257)], 5, 0)
        blade(q, s, 0, [(-316, 0, 321), (-47, 0, 276), (-47, 23, 276), (-316, 70, 321)], 6, 0)
        light(b, [(-481, 68 * s, 155), (-510, 276 * s, 94), (-460, 302 * s, 161), (-432, 94 * s, 222)])
    blade(p, 1, 3, [(273, -42, 175), (349, -34, 139), (349, 34, 139), (273, 42, 175)], 12, 0)
    blade(p, 1, 9, [(422, -34, 98), (492, -33, 68), (492, 33, 68), (422, 34, 98)], 10, 0)
    shell(p, [(-488, 85, 126, 182), (-460, 94, 140, 190)], 1, 9, 1, 1)
    light(b, [(-492, -103, 123), (-492, 103, 123), (-492, 103, 185), (-492, -103, 185)])
    # The telescope nests in the underside without widening the fuselage.
    rod(p, (0, 0, 99), (0, 0, 152), 72, 7, 78, 10, 1, start_cap=8)
    for part, r, lo, hi in [(a, 55, -370, -188), (c, 44, -350, -144)]:
        rod(part, (0, 0, lo), (0, 0, hi), r, 7, r, 8, 1, start_cap=7)
        rod(part, (0, 0, lo), (0, 0, lo + 22), r + 6, 6, r + 6, 8, 0, start_cap=1)
    return p, a, c, q, b


def alien() -> tuple[Part, Part]:
    p, b = Part("LCALIEN"), Part("LCLS", 1, inset=0)
    # A truncated disc with a deep opening between the forward horns.
    last: list[Vec] = []
    for i in range(17):
        a = 0.61 + (math.tau - 1.22) * i / 16
        x, y = math.cos(a), math.sin(a)
        ring: list[Vec] = [
            (39 + 451 * x, 460 * y, 13 if x > 0.5 else 22),
            (39 + 451 * x, 460 * y, 72 - 52 * max(0, x) ** 3),
            (25 + 337 * x, 332 * y, 115 - 67 * max(0, x) ** 3),
            (-64 + 214 * x, 211 * y, 186),
            (-112 + 88 * x, 102 * y, 189),
            (-112 + 74 * x, 91 * y, 34),
        ]
        if last:
            for j, (tile, n) in enumerate([(1, (x, y, 0)), (0, (0, 0, 1)), (5, (0, 0, 1)), (0, (0, 0, 1)), (1, (-x, -y, 0)), (1, (0, 0, -1))]):
                k = (j + 1) % 6
                p.face(tile, [last[j], ring[j], ring[k], last[k]], n)
        if i in (0, 16):
            for j in range(1, 5):
                p.face(7, [ring[0], ring[j], ring[j + 1]], (0, -y, 0), [(1, 1), (1 - j * 0.2, 0), (1 - (j + 1) * 0.2, 0.5)])
        last = ring
    shell(p, [(-347, 40, 94, 167), (-207, 70, 64, 266), (-111, 55, 54, 319), (26, 41, 82, 298)], 0, 0, 11, 1)
    shell(p, [(-124, 115, 39, 144), (23, 97, 38, 212), (185, 114, 14, 129), (221, 156, 13, 24)], 0, 0, 11, 1)
    socket(p, (27, 0, 251), 1, 41, 9, 0, 1, 11, 10)
    for s in (-1, 1):
        # Two distinct slopes meet at the corners of the wide recess.
        blade(p, s, 1, [(135, 88, 151), (221, 156, 23), (240, 266, 75)], 10, 1)
        blade(p, s, 0, [(221, 156, 23), (419, 241, 16), (240, 266, 75)], 10, 1)
        blade(p, s, 11, [(186, -1, 129), (223, -1, 24), (223, 155, 23), (186, 113, 129)], 7)
        shell(p, [(-408, 83, 24, 80), (-340, 111, 26, 88), (-219, 87, 32, 124)], 1, 0, 1, 1, s * 100)
        for y in (55, 106, 157):
            socket(p, (-409, s * y, 51), -1, 23, 12, 7, 1, 11, 8)
        b.face(
            0,
            [(-426, 18 * s, 72), (-426, s * 185, 72), (-423, s * 185, 31), (-423, 18 * s, 31)],
            (-1, 0, 0),
            [(0.11, 0.136), (0.57, 0.136), (0.57, 0.183), (0.11, 0.183)],
        )
    return p, b


def wreck() -> tuple[Part]:
    p = Part("LCASHLIFT")
    # The wreck has one split bucket, a bent beam across the rear and
    # a single standing strut. Only the left bucket tooth stays attached.
    shell(p, [(-561, 201, -7, 58), (-505, 181, 1, 211), (-104, 167, -71, 292), (88, 190, -58, 243), (310, 155, 27, 310), (448, 58, -98, 160)], 0, 3, 7, 1)
    blade(p, 1, 0, [(-518, -171, 225), (-105, -69, 294), (5, 276, 222), (-405, 298, 72)], 53, 1)
    blade(p, 1, 3, [(-344, -267, 72), (181, -213, 162), (310, -161, 310), (-84, -191, 162)], 55, 1)
    blade(p, 1, 5, [(-406, 299, 71), (-382, 147, 86), (162, 246, 84), (-36, 345, 86)], 66, 1)
    blade(p, 1, 0, [(-83, -197, 162), (103, -302, 67), (367, -306, 231), (163, -217, 290)], 64, 1)
    blade(p, 1, 7, [(80, 188, 79), (442, 203, 168), (336, 345, 273), (212, 322, 199)], 51, 1)
    blade(p, 1, 3, [(5, 276, 222), (101, 187, 245), (249, 191, 293), (230, 256, 237)], 62, 1)
    casing(p, (204, 246, 19, 208), (216, 230, 8, 443), 7, 2, 256, 1)
    casing(p, (-46, -11, 32, 174), (-26, -22, 14, 360), 0, 7, -189, 1)
    blade(p, 1, 0, [(331, 213, -80), (432, 209, -12), (442, 203, 168), (349, 177, 243)], 27, 1)
    blade(p, 1, 3, [(392, 112, 69), (495, -47, 49), (518, 91, 69), (497, 125, 99)], 34, 1)
    rod(p, (317, -155, 203), (380, -306, 232), 22, 7, 14, 6, 1, start_cap=1)
    rod(p, (189, 194, 104), (122, 247, -94), 39, 0, 23, 6, 1)
    return (p,)


def parts(name: str) -> tuple[Part, ...]:
    if name.startswith("LCUME"):
        return meteor(int(name[-1]))
    if name.startswith("LCUSF"):
        return fighter(name.endswith("2"))
    if name.startswith("LCUBO"):
        return bomber(name.endswith("2"))
    return {"LCUAS": mercury, "LCUUT": transporter, "LCUTD": gouger, "LCUUFO": alien, "NEXUCSUBU1": wreck}[name]()
