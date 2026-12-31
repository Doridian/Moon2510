"""ED surface ships, submerged hulls and the four rust-painted chassis."""

from __future__ import annotations

import unit_ed_field
from unit_ed_ground import marks
from unit_geometry import Part, Vec, casing, rect, rod, shell

FLEET = ("EDUBS1", "EDUBS2", "EDUSS1", "EDUSS2", "EDUSS3", "EDUSM1", "EDUSM2")
RUST = ("EDUMM11", "EDUMM21", "EDUMM31", "EDUMM41")
NAVAL = (*FLEET, *RUST, "NEACTFED")
PAINT, PLATE, DOOR, DARK, VENT, RIBS, HATCH, WINDOWS, RED, SCREW, DECK, PORTS, STEEL, RING, MESH, BIN = range(16)


def patrol(level: int) -> tuple[Part, Part]:
    p, t = Part("EDCRUIS"), marks()
    # Use the same warm marine steel and antifouling paint as the cruiser.
    hull, plate, deck, red, ports, steel, black = 12, 0, 5, 15, 1, 7, 3
    w, h, keel = ((158, 194, -60), (176, 209, -74), (211, 242, -74))[level - 1]

    # Two chines, a triangular foredeck and a falling sheer at the bow.
    def layer(factor: float, z: int, tip: int) -> list[Vec]:
        edge = [(-497, 0.70), (-331, 0.9), (-127, 1), (181, 0.87), (342, 0.55), (tip, 0.015)]
        half = [(x, factor * w * y, z) for x, y in edge]
        return [(x, -y, z) for x, y, z in half] + list(reversed(half))

    water = layer(0.92, 26, 455)
    rim = layer(1, 57, 497)
    p.loft(layer(0.26, keel, 351), water, [red] * 12, None, red)
    p.loft(water, rim, [hull] * 12, None)
    cap = [(x, y, 93 if x < 300 else 76 if x < 420 else 64) for x, y, _ in layer(0.89, 93, 478)]
    p.loft(rim, cap, [hull] * 12, deck)
    casing(p, (-495, -119, w * 0.69, 91), (-463, -265, w * 0.43, h - 8), plate, deck)
    # The transom has a stepped shoulder and two stern gear housings.
    casing(p, (-495, -359, w * 0.58, 94), (-463, -355, w * 0.4, h - 1), hull, plate)
    p.deck(plate, -444, -356, -w * 0.36, w * 0.36, h)
    p.face(
        ports,
        [(-494, -w * 0.44, 106), (-494, w * 0.44, 106), (-472, w * 0.36, h - 16), (-472, -w * 0.36, h - 16)],
        (-1, 0, 1),
    )
    t.deck(0, -345, -272, -w * 0.43, w * 0.43, h - 7)
    for side in (-1, 1):

        def bridge(x: int, v: float, sign: int = side) -> Vec:
            return x, sign * (w * (0.69 - 0.26 * v) + 1), 91 + (h - 99) * v

        p.face(ports, [bridge(-443, 0.28), bridge(-260, 0.28), bridge(-271, 0.86), bridge(-443, 0.86)], (0, side, 1))
        p.face(steel, [bridge(-454, 0.21), bridge(-246, 0.21), bridge(-251, 0.28), bridge(-454, 0.28)], (0, side, 1))
        casing(p, (-496, -426, 16, 76), (-486, -425, 14, 117), hull, plate, side * w * 0.61)
        p.box(-501, -492, side * w * 0.14, side * w * 0.46, 47, 76, steel, plate)

        # Twin narrow bands run down the shoulders, leaving the centre free.
        def band(x: int, y: float, z: float, sign: int = side) -> Vec:
            return x, y * sign, z

        t.face(
            0,
            [
                band(-65, w * 0.38, 96),
                band(-65, w * 0.57, 96),
                band(-159, w * 0.51, 96 + (h - 102) * 0.47),
                band(-159, w * 0.37, 96 + (h - 102) * 0.47),
            ],
            (1, 0, 1),
        )
        p.face(
            plate, [band(-66, 0, 95), band(-66, w * 0.58, 95), band(-266, w * 0.44, h - 7), band(-266, 0, h - 7)], (1, 0, 1)
        )
        p.face(
            plate,
            [band(-266, w * 0.44, 92), band(-66, w * 0.58, 92), band(-66, w * 0.58, 95), band(-266, w * 0.44, h - 7)],
            (0, side, 0),
        )
        p.face(black, [band(-66, 0, 92), band(-66, w * 0.58, 92), band(-66, w * 0.58, 95), band(-66, 0, 95)], (1, 0, 0))
        p.deck(2, -104, 152, 41 * side, w * 0.67 * side, 94)
        p.face(
            2,
            [(184, side * 8, 94), (340, side * 8, 77), (340, side * w * 0.36, 77), (184, side * w * 0.57, 94)],
            (0, 0, 1),
        )
        rod(p, (-432, 48 * side, -13), (-493, 48 * side, -13), 19, steel, cap=6)
    for x in (-44, 38, 120):
        p.deck(plate, x, x + 70, -31, 31, 95)
    rod(p, (46, -7, 93), (46, -7, 99), 49, steel, 42, 12, deck)
    return p, t


def submarine(second: bool) -> tuple[Part]:
    p = Part("EDTRACK")
    # Broad flattened bow, narrow tail, a high transverse plane attached
    # to two separate fins and an asymmetric pair of lower skegs.
    tail, tip, z = (-564, 552, -209) if second else (-503, 503, -217)
    span = 289 if second else 260
    height = -103 if second else -122
    mid = -102 if second else -124
    shell(
        p,
        [
            (tail, 91 if second else 81, z - 30, z - 3),
            (tail + 15, 103 if second else 95, z - 38, z + 10),
            (tail + 58, 109 if second else 100, z - 44, z + 39),
            (-237, 124, z - 66, z + 49),
            (-99, 127, z - 74, z + 63),
            (tip - 170, 127, z - 76, z + 72),
            (tip - 69, 111, z - 65, z + 61),
            (tip - 19, 66, z - 44, z + 34),
            (tip, 21, z - 19, z + 9),
        ],
        0,
        1,
        7,
    )
    for sign in (-1, 1):
        # Splayed fins rake aft on the first boat and forward on the second.
        lower = rect(-185 if second else -162, -18, 38, z + 17, sign * (66 if second else 60))
        upper = rect(-130 if second else -190, -25 if second else -59, 20, -15, sign * (138 if second else 124))
        p.loft(lower, upper, [0, 5, 0, 5], 5)
        # The outer shoulders have rolled edges. Round off their ends in
        # plan as well as section, leaving the centreline free for the keel.
        width = 74 if second else 54
        shell(
            p,
            [
                (-178, width * 0.38, z - 43, z - 12),
                (-115, width * 0.96, z - 60, z + 1),
                (-73, width, z - 65, z + 7),
                (94, width * 0.91, z - 63, z + 5),
                (142, width * 0.79, z - 57, z),
                (161, width * 0.42, z - 46, z - 14),
            ],
            0,
            1,
            7,
            y=sign * (157 if second else 136),
        )
        y = sign * (157 if second else 136)
        p.face(5, [(-74, y - 24, z + 8), (94, y - 24, z + 6), (94, y + 24, z + 6), (-74, y + 24, z + 8)], (0, 0, 1))
        # Riveted covers follow the spine and stay below the fin roots.
        for x0, x1 in ((-53, 71), (74, 181), (184, tip - 176)):
            z0, z1 = (z + 64 + (x + 99) * 9 / (tip - 71) for x in (x0, x1))
            p.face(1, [(x0, sign * 4, z0), (x1, sign * 4, z1), (x1, sign * 66, z1), (x0, sign * 66, z0)], (0, 0, 1))
        # The forward cheek narrows into the rounded nose. Give its seam
        # a raised edge and seat the fairing against the curved side.
        rod(p, (168, 126 * sign, z + 9), (tip - 170, 126 * sign, z + 9), 5, 7, sides=6, start_cap=7)
        rod(p, (tip - 170, 126 * sign, z + 9), (tip - 70, 110 * sign, z + 5), 5, 7, 3, 6, 7)
        casing(p, (mid - 52, mid + 53, 28, height - 1), (mid - 45, mid + 47, 21, height + 17), 7, 1, sign * (span - 34))
        rod(p, (tip - 98, sign * 64, z - 29), (tip - 24, sign * 48, z - 15), 16, 7, 10, 8, 3)

    for sign in (-1, 1):
        root = 66 if second else 5
        edge = [
            (mid - 108, 0, height - 6),
            (mid + 108, 0, height - 6),
            (mid + 70, sign * span, height),
            (mid - 70, sign * span, height),
        ]
        cap = [
            (mid - 108, 0, height + root + 13),
            (mid + 108, 0, height + 13 + (6 if second else 5)),
            (mid + 70, sign * span, height + 13),
            (mid - 70, sign * span, height + 13),
        ]
        if sign < 0:
            edge.reverse()
            cap.reverse()
        p.loft(edge, cap, [1, 0, 7, 0], 1, 7)
    # Swept ventral fins are clear of the twin sail supports.
    for x in [-491] if second else [-523, 218]:
        low = -349 if second else (-406 if x < 0 else -455)
        casing(p, (x - 62, x + 4, 9, low), (x + 39, x + 134, 17, z - 18), 0, 7)
    if second:
        casing(p, (-463, -278, 20, z), (-351, -282, 9, -63), 1, 0)
    else:
        casing(p, (mid - 114, mid + 103, 22, height), (mid - 109, mid + 99, 16, height + 23), 5, 0)
    return (p,)


def scavenger(series: int) -> tuple[Part, Part]:
    p, t = Part("EDRELIC" if series == 4 else "EDRUST"), marks()
    if series == 1:
        shell(
            p,
            [
                (-490, 208, 63, 305),
                (-259, 231, 56, 284),
                (170, 184, 61, 220),
                (275, 192, 24, 204),
                (438, 153, 36, 127),
                (515, 75, 45, 71),
            ],
            7,
            7,
            3,
        )
        for sign in (-1, 1):
            for x in (-356, 302):
                rod(p, (x, 53 * sign, 53), (x, 142 * sign, 53), 53, 3, sides=10, cap=8, start_cap=3)
            shell(p, [(-467, 52, 8, 229), (-271, 59, 6, 214), (-205, 45, 42, 178)], 7, 1, 7, y=sign * 169)
            p.face(
                3, [(270, sign * 29, 208), (430, sign * 22, 135), (430, sign * 110, 135), (270, sign * 131, 208)], (1, 0, 1)
            )
            p.face(
                7,
                [(-237, 231 * sign, 122), (161, 188 * sign, 109), (161, 188 * sign, 172), (-237, 231 * sign, 211)],
                (0, sign, 0),
            )
            rod(p, (-220, 230 * sign, 193), (157, 188 * sign, 161), 8, 3, 7, 6, 12)
            for x in (286, 328, 370):
                y = 192 - (x - 275) * 39 / 163
                z = 148 - (x - 275) * 0.31
                rod(p, (x, y * sign, z), (x + 28, (y - 5) * sign, z - 62), 10, 7, 8, 6, 3)
            p.face(
                7,
                [(-466, sign * 217, 55), (-272, sign * 229, 68), (-272, sign * 229, 155), (-466, sign * 223, 160)],
                (0, sign, 0),
            )
            p.face(0, [(-492, 0, 98), (-492, sign * 187, 98), (-492, sign * 187, 226), (-492, 0, 226)], (-1, 0, 0))
            p.face(
                12, [(297, sign * 24, 202), (416, sign * 21, 148), (416, sign * 91, 148), (297, sign * 102, 202)], (1, 0, 1)
            )
        # Flush transverse corrugations continue the slope of the roof.
        for x0 in (-205, -82, 41):
            z0 = 286 - (x0 + 259) * 64 / 429
            p.face(12, [(x0, -103, z0), (x0 + 118, -103, z0 - 17.6), (x0 + 118, 103, z0 - 17.6), (x0, 103, z0)], (0, 0, 1))
        p.face(0, [(-491, -134, 188), (-491, 134, 188), (-491, 114, 306), (-491, -114, 306)], (-1, 0, 0))
        t.face(0, [(-495, -89, 312), (-264, -59, 287), (-264, 59, 287), (-495, 89, 312)], (0, 0, 1))
        t.face(0, [(-506, -48, 233), (-506, 48, 233), (-495, 89, 312), (-495, -89, 312)], (-1, 0, 1))
        p.face(3, [(475, -62, 93), (489, -61, 86), (489, 61, 86), (475, 62, 93)], (1, 0, 1))
    elif series == 2:
        shell(
            p,
            [
                (-490, 208, 64, 88),
                (-64, 193, 55, 131),
                (76, 204, 49, 178),
                (281, 220, 33, 191),
                (365, 203, 26, 185),
                (463, 174, 27, 89),
                (491, 151, 38, 69),
            ],
            1,
            7,
            7,
        )
        for sign in (-1, 1):
            p.box(-437, 296, 143 * sign, 194 * sign, 21, 83, 3, 7)
            for x in range(-397, 289, 99):
                rod(p, (x, 117 * sign, 47), (x, 209 * sign, 47), 45, 3, sides=10, cap=8)
            p.face(
                12,
                [(-470, sign * 29, 93), (-257, sign * 26, 115), (-257, sign * 156, 115), (-470, sign * 157, 93)],
                (0, 0, 1),
            )
            # Follow both creases of the sloping return up to the cross band.
            t.face(
                0,
                [(-489, sign * 209, 82), (-64, sign * 194, 110), (-64, sign * 113, 132)],
                (0, sign, 1),
                [(0, 0), (1, 0), (1, 1)],
            )
            t.face(
                0,
                [(-64, sign * 194, 110), (76, sign * 205, 142), (76, sign * 119, 179), (-64, sign * 113, 132)],
                (0, sign, 1),
            )
            p.face(
                15, [(302, sign * 13, 193), (368, sign * 11, 188), (368, sign * 119, 188), (302, sign * 128, 193)], (0, 0, 1)
            )
            # Two framed ports on the raked nose. The outer corners
            # return under the shoulders, clear of the centre seam.
            p.face(
                7, [(392, 9 * sign, 162), (446, 9 * sign, 109), (446, 108 * sign, 109), (392, 111 * sign, 162)], (1, 0, 1)
            )
            p.face(
                3, [(408, 23 * sign, 148), (427, 23 * sign, 129), (427, 99 * sign, 129), (408, 99 * sign, 148)], (1, 0, 1)
            )
            rod(p, (379, 108 * sign, 174), (455, 95 * sign, 99), 6, 7, cap=12)
            for x in (-285, -182, -79):
                z = 90 + (x + 490) * 0.101
                p.face(
                    1,
                    [(x, 76 * sign, z), (x + 79, 76 * sign, z + 8), (x + 79, 113 * sign, z + 8), (x, 113 * sign, z)],
                    (0, 0, 1),
                )
        t.face(0, [(39, -116, 167), (76, -119, 179), (76, 119, 179), (39, 116, 167)], (0, 0, 1))
        p.box(99, 214, -53, 53, 180, 195, 7, 1)
        rod(p, (-189, 0, 110), (-189, 0, 130), 62, 3, 45, 10, 7)
    else:
        shell(
            p,
            [(-470, 98, 85, 162), (-363, 159, 52, 240), (57, 158, 61, 219), (288, 153, 77, 197), (470, 133, 94, 136)],
            8,
            7,
            4,
        )
        for sign in (-1, 1):
            y = sign * 193
            shell(
                p,
                [(-398, 67, 71, 186), (-385, 66, 34, 209), (-149, 63, 1, 174), (152, 64, 3, 177), (304, 58, 62, 140)],
                9,
                1,
                12,
                y=y,
            )
            t.face(0, [(-385, y - 39, 210), (-149, y - 37, 175), (-149, y + 37, 175), (-385, y + 39, 210)], (0, 0, 1))
            for edge in (-1, 1):
                t.face(
                    0,
                    [
                        (-385, y + edge * 39, 210),
                        (-149, y + edge * 37, 175),
                        (-149, y + edge * 64, 125),
                        (-385, y + edge * 67, 159),
                    ],
                    (0, edge, 1),
                )
            t.face(
                0,
                [(-385, sign * 260, 82), (-149, sign * 257, 125), (-385, sign * 260, 159)],
                (0, sign, 0),
                [(0, 0), (1, 0), (0, 1)],
            )
            p.box(146, 282, y - 53, y + 53, 98, 171, 7, 2)
            p.face(
                7,
                [(155, sign * 258, 54), (302, sign * 252, 85), (302, sign * 252, 114), (155, sign * 258, 123)],
                (0, sign, 0),
            )
            p.face(1, [(-143, y - 37, 176), (139, y - 37, 179), (139, y + 37, 179), (-143, y + 37, 176)], (0, 0, 1))
            p.face(4, [(289, sign * 6, 199), (466, sign * 6, 139), (466, sign * 76, 139), (289, sign * 86, 199)], (1, 0, 1))
        rod(p, (-227, 0, 208), (-227, 0, 249), 83, 7, 66, 10, 8)
    return p, t


def flag() -> tuple[Part, ...]:
    post = Part("EDNAVY")
    post.loft(
        [(-241, 0, 9), (116, -209, 9), (116, 209, 9)],
        [(-46, 0, 103), (23, -40, 103), (23, 40, 103)],
        [STEEL] * 3,
        PLATE,
        DARK,
    )
    rod(post, (0, 0, 79), (0, 0, 953), 15, STEEL, 8, 10, PLATE)
    for z in (315, 676):
        rod(post, (0, 0, z - 7), (0, 0, z + 7), 17, DARK, cap=STEEL)
    panels = []
    # The five segments have separate transforms. Sample consecutive slices
    # of the installed faction insignia across the individual hinges.
    for width, rise, right, left in (
        (146, -12, 1, 0.718),
        (128, 13, 0.718, 0.467),
        (114, 21, 0.467, 0.243),
        (81, 14, 0.243, 0.086),
        (47, 17, 0.086, 0),
    ):
        panel = Part("NEABANERED", 1, inset=0)
        for j in range(2):
            x0, x1 = -width * j / 2, -width * (j + 1) / 2
            u0, u1 = right + (left - right) * j / 2, right + (left - right) * (j + 1) / 2
            y0 = rise * j / 2 + j * 2
            y1 = rise * (j + 1) / 2 + (1 - j) * 2
            points = [(x0, y0, -171), (x1, y1, -171), (x1, y1, 190), (x0, y0, 190)]
            for sign in (-1, 1):
                panel.face(0, points, (0, sign, 0), [(u0, 1), (u1, 1), (u1, 0), (u0, 0)])
        panels.append(panel)
    return post, *panels


def parts(name: str, *, atlas: str = unit_ed_field.FIELD) -> tuple[Part, ...]:
    if name == "EDUBS2":
        return unit_ed_field.cruiser(atlas)
    if name == "EDUMM31":
        return unit_ed_field.salvage(atlas)
    if name in FLEET[:2]:
        return unit_ed_field.cruiser("EDCRUIS", early=True)
    if name in FLEET[2:5]:
        return patrol(int(name[-1]))
    if name in FLEET[5:]:
        return submarine(name.endswith("2"))
    if name in RUST:
        return scavenger(int(name[-2]))
    if name == "NEACTFED":
        return flag()
    raise ValueError(name)
