"""ED helicopter airframes, in the order of the original rotor and sling nodes."""

from __future__ import annotations

import unit_ed_field
from unit_ed_field import CAMO, DARK, FADED, FINS, GLASS, HULL, IVORY, OCHRE, PANEL, PIPES, STEEL, WINDOW, sweep
from unit_ed_ground import marks
from unit_geometry import Part, casing, rod, shell

AIR = ("EDUA11", "EDUA12", "EDUA21", "EDUA22", "EDUA31", "EDUA32", "EDUA41", "EDUA42", "EDUAS", "EDUOBS", "EDUUT")


def heavy_tandem(atlas: str, upgrade: bool) -> tuple[Part, ...]:
    """A low, forward-facing cabin below the big wing. The rear rotor sits on the rising tail."""
    p, t = Part(atlas), marks()
    ribs, bank, access = (IVORY, OCHRE, WINDOW) if atlas != unit_ed_field.FIELD else (PANEL, FINS, FADED)
    # Dorsal ridge, wing root and stepped belly. The fuselage drops at
    # both ends, leaving the centre section clear of the ground.
    bands = [
        ((-322, 21, 314), (-320, 76, 267), (-267, 57, 64)),
        ((-206, 29, 320), (-204, 88, 268), (-194, 68, 89)),
        ((-31, 40, 333), (-33, 114, 246), (-108, 112, 98)),
        ((96, 19, 366), (125, 145, 227), (120, 155, 98)),
        ((220, 82, 297), (217, 141, 206), (176, 172, 98)),
    ]
    for i, (a, b) in enumerate(zip(bands, bands[1:])):
        (x, w, h), _, (u, r, z) = a
        (nx, nw, nh), _, (nu, nr, nz) = b
        p.face(FADED, [(x, -w, h), (nx, -nw, nh), (nx, nw, nh), (x, w, h)], (0, 0, 1))
        p.face(HULL, [(u, -r, z), (nu, -nr, nz), (nu, nr, nz), (u, r, z)], (0, 0, -1))
        for s in (-1, 1):
            roof, side, base = [(xx, s * yy, zz) for xx, yy, zz in a]
            top, edge, bottom = [(xx, s * yy, zz) for xx, yy, zz in b]
            p.face(CAMO, [side, edge, top, roof], (0, s, 1))
            p.face((ribs, FADED, bank, CAMO)[i], [base, bottom, edge, side], (0, s, 0))
    casing(p, (-233, -143, 32, 14), (-271, -108, 72, 122), CAMO, HULL)
    # Long, narrow team marking across the spine, with a shorter transverse
    # stripe across the trailing edge of the small rear stabiliser.
    t.face(0, [(-578, -20, 429), (-322, -21, 314), (-322, 21, 314), (-578, 20, 429)], (0, 0, 1))
    p.face(FADED, [(-628, -20, 405), (-578, -20, 429), (-578, 20, 429), (-628, 20, 405)], (-1, 0, 1))
    p.face(HULL, [(-628, -20, 405), (-628, 20, 405), (-267, 57, 64), (-267, -57, 64)], (-1, 0, -1))
    p.box(-591, -540, -142, 142, 360, 373, FADED, CAMO)
    t.face(0, [(-592, -141, 360), (-592, 141, 360), (-592, 141, 373), (-592, -141, 373)], (-1, 0, 0))
    rod(p, (-592, 0, 409), (-592, 0, 447), 14, HULL, 8, 6, STEEL)
    rod(p, (76, 0, 347), (76, 0, 386), 19, HULL, 11, 8, STEEL)
    for s in (-1, 1):
        p.face(
            CAMO,
            [(-628, 20 * s, 405), (-320, 76 * s, 267), (-322, 21 * s, 314), (-578, 20 * s, 429)],
            (0, s, 1),
        )
        p.face(
            CAMO,
            [(-628, 20 * s, 405), (-267, 57 * s, 64), (-320, 76 * s, 267)],
            (0, s, 0),
            [(0, 0), (1, 1), (1, 0)],
        )
        p.face(ribs, [(-501, 38 * s, 309), (-347, 60 * s, 166), (-349, 74 * s, 259), (-501, 45 * s, 340)], (0, s, 0))
        rod(p, (-493, 46 * s, 344), (-330, 73 * s, 281), 5, HULL, 8, 5, DARK)
        # A tapered wing with an actual upper and lower skin, fine leading
        # edge and separate inboard pipe chase, ribbed cover and tip hatch.
        root, rear, tip, fore = (-150, 0, 199), (-83, 379 * s, 181), (78, 379 * s, 181), (144, 0, 199)
        top = [root, rear, tip, fore]
        low = [(-150, 0, 135), (-83, 379 * s, 153), (78, 379 * s, 153), (144, 0, 135)]
        p.face(CAMO, top, (0, 0, 1))
        p.face(HULL, low, (0, 0, -1))
        for i, (tile, normal) in enumerate(((FADED, (-1, 0, 0)), (FINS, (0, s, 0)), (STEEL, (1, 0, 0)))):
            p.face(tile, [low[i], low[i + 1], top[i + 1], top[i]], normal)
        for y0, y1, w, tile in ((142, 211, 86, PIPES), (217, 288, 87, FINS), (295, 371, 75, access)):
            a0, a1 = 201 - y0 * 18 / 379, 201 - y1 * 18 / 379
            p.face(tile, [(-w, y0 * s, a0), (w, y0 * s, a0), (w, y1 * s, a1), (-w, y1 * s, a1)], (0, 0, 1))
        rod(p, (117, 139 * s, 192), (77, 377 * s, 174), 6, FADED, 5, 6, STEEL)
        rod(p, (-116, 148 * s, 192), (-80, 377 * s, 174), 5, HULL, 4, 6, STEEL)
        rod(p, (-310, 75 * s, 260), (-75, 112 * s, 245), 10, FADED, 9, 6, DARK)
        rod(p, (-217, 86 * s, 233), (-89, 112 * s, 225), 7, STEEL, 7, 5, DARK)
        if upgrade:
            shell(
                p,
                [(-141, 51, 241, 353), (-113, 67, 239, 357), (113, 66, 239, 357), (138, 57, 249, 347)],
                CAMO,
                FADED,
                access,
                HULL,
                107 * s,
            )
            p.face(PANEL, [(-102, 176 * s, 273), (107, 175 * s, 273), (107, 175 * s, 319), (-102, 176 * s, 319)], (0, s, 0))
        else:
            p.face(PIPES, [(-194, 92 * s, 268), (-48, 114 * s, 249), (-48, 69 * s, 310), (-194, 51 * s, 302)], (0, s, 1))
            rod(p, (-193, 65 * s, 303), (83, 72 * s, 305), 11, FADED, 10, 6, DARK)
        # Pointed chin, narrow side lights and a short wraparound windshield.
        brow = (328, 74 * s, 212)
        corner = (376, 73 * s, 113)
        back = (313, 113 * s, 119)
        slope = (350, 74 * s, 166)
        base = (257, 43 * s, -24)
        nose = (385, 58 * s, 54)
        rear = (176, 172 * s, 98)
        cheek = (217, 141 * s, 206)
        high = (220, 82 * s, 297)
        side = (264, 130 * s, 171)
        p.face(CAMO, [cheek, side, brow, high], (1, s, 1))
        p.face(ribs, [rear, back, side, cheek], (0, s, 0))
        p.face(FADED, [back, slope, brow, side], (1, s, 1))
        p.face(CAMO, [back, corner, slope], (1, s, 1), [(0, 1), (1, 1), (0.68, 0)])
        p.face(GLASS, [back, nose, corner], (1, s, 0), [(0, 0.25), (1, 1), (1, 0)])
        p.face(CAMO, [base, nose, back], (1, s, 0), [(0, 1), (1, 1), (0.5, 0)])
        p.face(ribs, [base, back, rear], (0, s, -1), [(0, 1), (1, 0), (0, 0)])
        rod(p, back, corner, 4, HULL, sides=5)
        rod(p, corner, nose, 3, STEEL, sides=5)
    for (x, w, h), (u, r, z), material in (
        ((220, 82, 297), (328, 74, 212), access),
        ((328, 74, 212), (350, 74, 166), FADED),
        ((350, 74, 166), (376, 73, 113), CAMO),
        ((376, 73, 113), (385, 58, 54), GLASS),
        ((385, 58, 54), (257, 43, -24), HULL),
        ((257, 43, -24), (176, 172, 98), HULL),
    ):
        p.face(material, [(u, -r, z), (u, r, z), (x, w, h), (x, -w, h)], (h - z, 0, u - x))
    return p, sweep(500, True), sweep(300, True), t


def observer(atlas: str) -> tuple[Part, ...]:
    """A very shallow delta body and a horizontal team-colour tailplane."""
    p, t = Part(atlas), marks()
    silver = STEEL if atlas != unit_ed_field.FIELD else FADED
    shell(p, [(-386, 6, 62, 76), (-292, 6, 62, 76), (-62, 18, 62, 92)], CAMO, FADED, HULL)
    casing(p, (-386, -295, 5, 75), (-386, -380, 3, 166), PANEL, HULL)
    for s in (-1, 1):
        # The fin and the two red triangular stabilisers share the boom.
        inner = (-385, 5 * s, 76)
        outer = (-385, 82 * s, 69)
        tip = (-348, 82 * s, 69)
        root = (-294, 5 * s, 76)
        top = [inner, outer, tip, root]
        low = [(x, y, z - 5) for x, y, z in top]
        t.face(0, top, (0, 0, 1))
        t.face(0, low, (0, 0, -1))
        for i, axis in enumerate(((-1, 0, 0), (0, s, 0), (1, s, 0))):
            p.face(HULL, [low[i], low[i + 1], top[i + 1], top[i]], axis)
        p.face(IVORY, [(-380, 6 * s, 80), (-311, 6 * s, 80), (-355, 5 * s, 124), (-380, 5 * s, 124)], (0, s, 0))
        aft = (-62, 18 * s, 92)
        belt = (24, 50 * s, 92)
        nose = (126, 18 * s, 93)
        high = (22, 19 * s, 162)
        a = (-62, 18 * s, 62)
        b = (25, 55 * s, 62)
        c = (143, 18 * s, 62)
        p.face(CAMO, [a, b, belt, aft], (0, s, 0))
        p.face(FADED, [b, c, nose, belt], (0, s, 0))
        p.face(PANEL, [aft, belt, high], (0, s, 1), [(0, 1), (1, 1), (0.88, 0)])
        p.face(CAMO, [belt, nose, high], (0, s, 1), [(0, 1), (1, 1), (0.03, 0)])
        rod(p, (33, 50 * s, 82), (105, 27 * s, 82), 5, silver, 4, 5, HULL)
        p.face(FINS, [(34, 53 * s, 66), (89, 36 * s, 66), (87, 33 * s, 89), (35, 48 * s, 89)], (0, s, 0))
        rod(p, (-201, 13 * s, 76), (-82, 18 * s, 83), 4, HULL, 5, 5)
    p.face(FADED, [(-62, -18, 92), (22, -19, 162), (22, 19, 162), (-62, 18, 92)], (-1, 0, 1))
    p.face(CAMO, [(22, -19, 162), (126, -18, 93), (126, 18, 93), (22, 19, 162)], (1, 0, 1))
    p.face(FINS, [(34, -9, 156), (70, -9, 132), (70, 9, 132), (34, 9, 156)], (1, 0, 1))
    p.face(PANEL, [(143, -18, 62), (143, 18, 62), (126, 18, 93), (126, -18, 93)], (1, 0, 1))
    p.face(
        HULL,
        [(-62, -18, 62), (25, -55, 62), (143, -18, 62), (143, 18, 62), (25, 55, 62), (-62, 18, 62)],
        (0, 0, -1),
        [(0, 0.35), (0.44, 0), (1, 0.35), (1, 0.65), (0.44, 1), (0, 0.65)],
    )
    rod(p, (23, 3, 151), (23, 3, 166), 11, DARK, 7, 8, silver)
    return p, sweep(312, True), t


def sling(atlas: str) -> tuple[Part, ...]:
    """Twin lift stages telescope through the belly of the swept-wing carrier."""
    p, t = Part(atlas), marks()
    silver, pipe = (STEEL, PIPES) if atlas != unit_ed_field.FIELD else (FADED, HULL)
    # Narrow aft boom with an upswept fin, wider equipment bay at the root.
    shell(
        p,
        [
            (-592, 10, 216, 222),
            (-510, 23, 137, 221),
            (-361, 103, 147, 227),
            (-239, 109, 22, 273),
            (-104, 111, 19, 307),
            (122, 102, 7, 266),
        ],
        CAMO,
        FADED,
        HULL,
    )
    casing(p, (-531, -484, 8, 206), (-593, -542, 7, 284), FINS, FADED)
    casing(p, (-593, -542, 7, 284), (-634, -628, 4, 328), CAMO, HULL)
    p.box(-580, -506, -127, 127, 201, 214, HULL, FADED)
    rod(p, (-632, 0, 316), (-632, 0, 335), 8, STEEL, 5, 6, silver)
    # A crest sweeps up to the front mast. The colour climbs the centreline.
    ridge = [(-592, 9, 223), (-365, 15, 231), (-240, 21, 276), (-107, 33, 335), (70, 15, 336)]
    for (x, w, z), (u, r, h) in zip(ridge, ridge[1:]):
        t.face(0, [(x, -w, z), (u, -r, h), (u, r, h), (x, w, z)], (0, 0, 1))
        for s in (-1, 1):
            p.face(FADED, [(x, s * w, z), (u, s * r, h), (u, s * (r + 24), h - 41), (x, s * (w + 24), z - 41)], (0, s, 1))
    casing(p, (40, 101, 19, 318), (43, 49, 4, 433), FADED, HULL)
    rod(p, (45, 0, 419), (45, 0, 437), 11, DARK, 8, 6, STEEL)
    # Pentagonal forward bay, with the glass continuing to the front corners.
    casing(p, (115, 375, 59, 0), (93, 410, 79, 102), PANEL, FADED, floor=HULL)
    p.face(GLASS, [(410, -79, 102), (410, 79, 102), (359, 49, 193), (359, -49, 193)], (1, 0, 1))
    rod(p, (410, -79, 102), (410, 79, 102), 4, HULL, sides=5)
    p.face(FADED, [(70, -15, 336), (359, -49, 193), (359, 49, 193), (70, 15, 336)], (1, 0, 1))
    for s in (-1, 1):
        crown = (70, s * 15, 336)
        hip = (142, s * 86, 26)
        shelf = (142, s * 91, 122)
        high = (102, s * 85, 267)
        nose = (410, s * 79, 102)
        brow = (359, s * 49, 193)
        edge = (322, s * 98, 116)
        p.face(CAMO, [high, shelf, edge, brow], (0, s, 1))
        p.face(FADED, [crown, high, brow], (0, s, 1), [(0, 0), (0, 1), (1, 1)])
        p.face(GLASS, [edge, nose, brow], (0, s, 1), [(0, 0.95), (1, 1), (0.3, 0)])
        rod(p, nose, brow, 3, HULL, sides=5)
        p.face(CAMO, [hip, (375, s * 59, 0), edge, shelf], (0, s, 0))
        p.face(FADED, [(375, s * 59, 0), nose, edge], (0, s, 0), [(0, 1), (1, 0), (0, 0)])
        # The shoulders step out abruptly in front of the wing. Let the
        # nose taper behind the two intake lips so their mouths remain open.
        aft = [(-27, s * 82, 39), (-27, s * 116, 39), (-27, s * 120, 119), (-27, s * 80, 119)]
        rim = [(144, s * 88, 26), (144, s * 142, 26), (144, s * 153, 123), (144, s * 88, 123)]
        lip = [(144, s * 96, 34), (144, s * 136, 34), (144, s * 145, 116), (144, s * 96, 116)]
        throat = [(127, y, z) for _, y, z in lip]
        p.face(HULL, aft, (-1, 0, 0))
        for j, direction in enumerate(((0, 0, -1), (0, s, 0), (0, 0, 1), (0, -s, 0))):
            k = (j + 1) % 4
            p.face((HULL, CAMO, FADED, PANEL)[j], [aft[j], aft[k], rim[k], rim[j]], direction)
            p.face(FADED, [rim[j], rim[k], lip[k], lip[j]], (1, 0, 0))
            p.face(HULL, [lip[j], lip[k], throat[k], throat[j]], (0, -direction[1], -direction[2]))
        p.face(DARK, throat, (1, 0, 0))
        p.face(FINS, [(128, 100 * s, 77), (128, 138 * s, 77), (128, 142 * s, 111), (128, 100 * s, 111)], (1, 0, 0))
        rod(p, (-15, 123 * s, 99), (128, 149 * s, 100), 5, FADED, 6, 5, HULL)
        p.face(HULL, [(115, 59 * s, 0), (375, 59 * s, 0), hip], (0, 0, -1), [(0, 0), (1, 0), (0, 1)])
        p.face(PANEL, [(110, 80 * s, 12), hip, shelf, high], (-1, s, 0))
        p.face(FADED, [(-107, 33 * s, 335), (-107, 99 * s, 257), high, crown], (0, s, 1))
        # Swept wing with a raised inboard fairing, pipes and short ribs.
        top = [(-245, 65 * s, 127), (-245, 293 * s, 79), (-73, 259 * s, 99), (7, 68 * s, 148)]
        bottom = [(-245, 65 * s, 26), (-245, 293 * s, 69), (-73, 259 * s, 80), (-10, 68 * s, 35)]
        p.face(CAMO, top, (0, 0, 1))
        p.face(HULL, bottom, (0, 0, -1))
        for i, normal in enumerate(((-1, 0, 0), (0, s, 0), (1, 0, 0))):
            p.face(FADED, [bottom[i], bottom[i + 1], top[i + 1], top[i]], normal)
        p.face(FINS, [(-206, 136 * s, 120), (-111, 136 * s, 131), (-114, 207 * s, 113), (-208, 207 * s, 104)], (0, 0, 1))
        shell(
            p,
            [(-319, 23, 160, 223), (-225, 35, 130, 239), (61, 39, 128, 243), (127, 30, 125, 218)],
            pipe,
            FADED,
            PANEL,
            HULL,
            82 * s,
        )
        rod(p, (-325, 90 * s, 214), (81, 119 * s, 223), 9, FADED, 10, 6, silver)
        rod(p, (-224, 115 * s, 159), (105, 119 * s, 165), 8, HULL, 7, 6, silver)
        p.face(FINS, [(-212, 119 * s, 129), (-83, 124 * s, 130), (-84, 125 * s, 160), (-207, 119 * s, 158)], (0, s, 0))
        p.face(pipe, [(-99, 102 * s, 250), (85, 98 * s, 255), (81, 50 * s, 305), (-103, 57 * s, 303)], (0, s, 1))
        rod(p, (-98, 61 * s, 301), (73, 54 * s, 302), 6, FADED, 5, 6, silver)
    # The inner tube stays inside the outer at full extension. The bottom
    # collar on each stage moves with its original animation node.
    outer, inner = Part(atlas), Part(atlas)
    rod(outer, (0, 0, -84), (0, 0, -297), 52, HULL, 52, 8)
    rod(outer, (0, 0, -274), (0, 0, -297), 55, FADED, 55, 8)
    outer.disc(DARK, (0, 0, -297), 55, 2, -1, 8)
    rod(inner, (0, 0, -75), (0, 0, -277), 41, silver, 41, 8, DARK)
    rod(inner, (0, 0, -248), (0, 0, -279), 44, HULL, 44, 8, STEEL)
    return p, outer, inner, sweep(300, True), sweep(600, True), t


def parts(name: str, *, atlas: str = unit_ed_field.FIELD) -> tuple[Part, ...]:
    if name in ("EDUA11", "EDUA12"):
        return unit_ed_field.scout(atlas, upgrade=name == "EDUA12")
    if name in ("EDUA21", "EDUA22"):
        return unit_ed_field.gunship(atlas, upgrade=name == "EDUA22")
    if name in ("EDUA31", "EDUA32"):
        return unit_ed_field.twin_rotor(atlas, upgrade=name == "EDUA32")
    if name in ("EDUA41", "EDUA42"):
        return heavy_tandem(atlas, name == "EDUA42")
    if name == "EDUAS":
        return sling(atlas)
    if name == "EDUOBS":
        return observer(atlas)
    if name == "EDUUT":
        return unit_ed_field.lifter(atlas)
    raise ValueError(name)
