"""ED airframes, salvage armour and cruiser with shared or family-specific paint."""

from __future__ import annotations

from unit_ed_ground import marks
from unit_geometry import Part, Vec, rect, casing, rod, shell

CAMO, PANEL, GLASS, DARK, FINS, FADED, PIPES, STEEL, SAND, OCHRE, IVORY, SOOT, HULL, DECK, WINDOW, RED = range(16)
FIELD = "EDFIELD"


def sweep(radius: int, four: bool, reverse: bool = False) -> Part:
    """The installed material advances in quarter-width steps along U.
    Two and four blade rotors live in different rows on the same sheet.
    """
    p = Part("EDURotor", 1, inset=0)
    v = 0.375 if four else 0.125
    plane = rect(-radius, radius, radius, 0)
    uv = [(0.125 + x * 0.125 / radius, v + y * (-0.125 if reverse else 0.125) / radius) for x, y, _ in plane]
    for s in (-1, 1):
        p.face(0, plane, (0, 0, s), uv)
    return p


def scout(atlas: str = FIELD, *, upgrade: bool = False) -> tuple[Part, ...]:
    """Narrow ridge, wraparound blue canopy, high engine packs and long skids."""
    p, t = Part(atlas), marks()
    # The scout has dark tail ribs, exhaust throats and a recessed engine cover.
    rail, engine, band_tile, fairing = (SAND, DECK, DARK, STEEL) if atlas != FIELD else (CAMO, PANEL, HULL, IVORY)
    # The canopy and lower hull share the chines along either side of the nose.
    casing(p, (-61, 11, 156, 16), (-31, -25, 157, 41), CAMO, FADED)
    for s in (-1, 1):
        chin = (322, s * 74, 181)
        keel = (235, s * 98, 102)
        hip = (-13, s * 123, 62)
        rear = (-185, s * 41, 232)
        crown = (-32, s * 8, 344)
        brow = (254, s * 7, 289)
        mid = (73, s * 71, 210)
        cheek = (247, s * 91, 133)
        p.face(PIPES if atlas != FIELD else CAMO, [rear, hip, mid, crown], (0, s, 0))
        p.face(IVORY if atlas != FIELD else FADED, [hip, keel, cheek, mid], (0, s, 0))
        p.face(CAMO, [mid, cheek, chin], (0, s, 0), [(0, 0), (1, 1), (1, 0)])
        p.face(PANEL, [keel, chin, cheek], (0, s, -0.5), [(0, 0), (1, 1), (0, 1)])
        p.face(CAMO, [crown, mid, chin], (0, s, 0.4), [(0, 0), (0, 1), (1, 1)])
        p.face(GLASS, [crown, brow, chin], (0, s, 1), [(0, 0), (0.87, 0.03), (1, 0.92)])
        rod(p, crown, chin, 3, FADED, sides=5)
        rod(p, brow, chin, 3, HULL, sides=5)
        # Twin longitudinal fairings that were painted onto the original sides.
        rod(p, (-5, s * 82, 165), (237, s * 77, 178), 13, HULL, 10, 6, DARK)
        rod(p, (36, s * 95, 132), (229, s * 86, 140), 12, DARK, 11, 8, DARK)
        rod(p, (42, s * 99, 135), (228, s * 91, 143), 8, fairing, 7, 8, DARK)

        p.face(FINS, [(62, s * 98, 185), (227, s * 84, 190), (219, s * 79, 209), (55, s * 90, 207)], (0, s, 1))
        # The two short engines sit high, just aft of the cockpit.
        shell(p, [(-149, 41, 235, 332), (62, 43, 228, 323), (76, 38, 233, 319)], CAMO, FADED, HULL, y=51 * s)
        rod(p, (-137, s * 52, 278), (-155, s * 52, 281), 28, DARK, 21, 8, SOOT)
        p.face(engine, [(-142, s * 94, 256), (63, s * 95, 250), (64, s * 95, 295), (-142, s * 94, 303)], (0, s, 0))
        t.face(0, [(-149, s * 96, 306), (-109, s * 97, 303), (-109, s * 70, 334), (-149, s * 69, 336)], (0, s, 1))
        t.face(0, [(-109, s * 97, 303), (65, s * 97, 295), (65, s * 71, 327), (-109, s * 70, 334)], (0, s, 1))
        t.face(0, [(-149, 69 * s, 336), (65, 71 * s, 327), (65, 48 * s, 327), (-149, 45 * s, 336)], (0, 0, 1))
        # Box-section runners are much longer than the engine bay.
        casing(p, (-322, 305, 34, -4), (-313, 300, 9, 19), CAMO, FADED, 155 * s)
        rod(p, (-28, 75 * s, 85), (-28, 125 * s, 34), 7, HULL, 6, 5)
        p.box(-62, 10, 146 * s, 164 * s, 11, 24, DARK, STEEL)
        if upgrade:
            # EDUA12 has a short fairing across the belly, below the engines.
            # Its lower lip flares outward but stays inside the landing skids.
            root = [(-122, 0, 125), (-62, 0, 125), (-62, 0, 234), (-182, 0, 234)]
            rim = [(-162, s * 127, 141), (-82, s * 127, 141), (-82, s * 98, 218), (-162, s * 98, 218)]
            outer = [(-158, s * 134, 145), (-86, s * 134, 145), (-86, s * 105, 214), (-158, s * 105, 214)]
            for i, normal in enumerate(((0, 0, -1), (1, 0, 0), (0, 0, 1), (-1, 0, 0))):
                j = (i + 1) % 4
                p.face((HULL, CAMO, FADED, CAMO)[i], [root[i], root[j], rim[j], rim[i]], normal)
                p.face(FADED, [rim[i], rim[j], outer[j], outer[i]], normal)
            p.face(PANEL, outer, (0, s, 0))
    p.face(
        GLASS,
        [(322, -74, 181), (322, 74, 181), (254, 7, 289), (254, -7, 289)],
        (1, 0, 1),
        [(0, 1), (1, 1), (0.55, 0), (0.45, 0)],
    )
    p.face(FADED, [(-32, -8, 344), (254, -7, 289), (254, 7, 289), (-32, 8, 344)], (0, 0, 1))
    for x0, w0, z0, x1, w1, z1 in (
        (-185, 41, 232, -13, 123, 62),
        (-13, 123, 62, 235, 98, 102),
        (235, 98, 102, 322, 74, 181),
    ):
        p.face(CAMO, [(x0, -w0, z0), (x0, w0, z0), (x1, w1, z1), (x1, -w1, z1)], (0, 0, -1))
    p.face(CAMO, [(-185, -41, 232), (-185, 41, 232), (-32, 8, 344), (-32, -8, 344)], (-1, 0, 1))
    # Keep the tail clear of the entire swept disc, even between animation keys.
    shell(p, [(-598, 5, 382, 392), (-484, 13, 342, 376), (-183, 42, 229, 354), (-33, 28, 263, 344)], rail, FADED, CAMO)
    casing(p, (-592, -478, 8, 374), (-623, -550, 5, 437), rail, HULL)
    casing(p, (-623, -550, 5, 437), (-624, -615, 3, 495), PIPES if atlas != FIELD else CAMO, HULL)

    # The bands lean toward the cockpit and follow the three facets of the boom.
    def stripe_edge(x0: float, side: int) -> list[Vec]:
        edge: list[Vec] = []
        for height, width in ((0, 0.64), (0.28, 1), (0.71, 1), (1, 0.58)):
            # Intersect x = x0 + 0.68 * (z - z0) with this tapered edge.
            z0 = 342 - 113 * (x0 + 484) / 301
            slope = (91 * height - 113) / 301
            x = x0 + 0.68 * height * (34 + 91 * (x0 + 484) / 301) / (1 - 0.68 * slope)
            a = (x + 484) / 301
            edge.append((x, side * (width * (13 + 29 * a) + 1), z0 + (x - x0) / 0.68))
        return edge

    for s in (-1, 1):
        for x in (-479, -428, -377, -326, -275):
            left, right = stripe_edge(x, s), stripe_edge(x + 23, s)
            for i in range(3):
                p.face(band_tile, [left[i], right[i], right[i + 1], left[i + 1]], (0, s, i - 1))
    casing(p, (-3, 49, 14, 332), (10, 16, 3, 469), HULL, STEEL)
    rod(p, (0, 0, 329), (0, 0, 404), 21, DARK, 10, 8, STEEL)
    rod(p, (0, 0, 380), (0, 0, 401), 23, HULL, 16, 10, STEEL)
    return p, sweep(500, False), t


def gunship(atlas: str = FIELD, *, upgrade: bool = False) -> tuple[Part, ...]:
    """EDUA21/22. Two panes in the sloping roof, three landing legs and a narrow tail."""
    p, t = Part(atlas), marks()
    alloy, pipe = (STEEL, PIPES) if atlas != FIELD else (IVORY, HULL)
    # Roof edge, widest chine and keel. The side windows follow the same
    # two bays as the roof glass, separated by a substantial painted pillar.
    stations = [
        ((-645, 10, 198), (-652, 20, 177), (-664, 24, 154)),
        ((-521, 13, 198), (-526, 32, 169), (-528, 27, 141)),
        ((-264, 18, 201), (-268, 55, 151), (-272, 38, 114)),
        ((-33, 63, 294), (-39, 130, 157), (-35, 77, 65)),
        ((102, 47, 275), (143, 104, 157), (128, 61, 59)),
        ((190, 37, 263), (248, 82, 157), (236, 48, 55)),
        ((235, 34, 257), (281, 74, 157), (278, 43, 53)),
        ((334, 40, 193), (364, 57, 157), (346, 35, 51)),
    ]
    for i, (a, b) in enumerate(zip(stations, stations[1:])):
        glazed = i in (4, 6)
        (x, w, h), _, (u, r, z) = a
        (nx, nw, nh), _, (nu, nr, nz) = b
        p.face(
            GLASS if glazed else FADED,
            [(x, -w, h), (nx, -nw, nh), (nx, nw, nh), (x, w, h)],
            (0, 0, 1),
            [(0, 0), (0, 1), (1, 1), (1, 0)],
        )
        p.face(CAMO if i < 2 else HULL, [(u, -r, z), (nu, -nr, nz), (nu, nr, nz), (u, r, z)], (0, 0, -1))
        for s in (-1, 1):
            roof, side, keel = [(xx, yy * s, zz) for xx, yy, zz in a]
            top, edge, bottom = [(xx, yy * s, zz) for xx, yy, zz in b]
            if glazed:
                sill = (side[0] - 5, side[1] - 5 * s, 171)
                front = (edge[0] - 6, edge[1] - 5 * s, 171)
                p.face(FADED, [side, edge, front, sill], (0, s, 1))
                p.face(GLASS, [sill, front, top, roof], (0, s, 1), [(0, 1), (1, 1), (1, 0.22), (0, 0.22)])
                rod(p, roof, top, 3, FADED, sides=4)
            else:
                p.face(CAMO, [side, edge, top, roof], (0, s, 1))
            p.face((CAMO, SAND, PANEL, IVORY, CAMO, HULL, pipe)[i], [keel, bottom, edge, side], (0, s, -1))
    for s in (-1, 1):
        chin = (389, 53 * s, 157)
        nose = (363, 34 * s, 50)
        p.face(CAMO, [(334, 40 * s, 193), (364, 57 * s, 157), chin], (0, s, 1), [(0, 0), (0, 1), (1, 1)])
        p.face(PANEL, [(346, 35 * s, 51), nose, chin, (364, 57 * s, 157)], (0, s, 0))
        # The engine shoulders rise to meet the back of the cabin.
        rod(p, (-188, 70 * s, 166), (-48, 104 * s, 211), 14, HULL, 22, 6)
        rod(p, (-48, 104 * s, 211), (96, 90 * s, 210), 22, FADED, 18, 8, DARK)
        p.face(FINS, [(-45, 93 * s, 241), (100, 79 * s, 231), (95, 61 * s, 264), (-42, 75 * s, 271)], (0, s, 1))
        for x in (-14, 25, 64):
            y = 104 - (x + 48) * 14 / 144
            # Only the outer arc of each dark retaining strap is exposed.
            radius = 23 - (x + 14) * 0.027
            for sign in (-1, 1):
                edge = (y + radius * 0.74) * s
                mid = (y + radius) * s
                z = 211 + sign * radius * 0.74
                p.face(DARK, [(x, mid, 211), (x + 10, mid - s, 211), (x + 10, edge - s, z), (x, edge, z)], (0, s, sign))
        rod(p, (-12, 121 * s, 147), (194, 95 * s, 141), 10, HULL, 9, 6, DARK)
        rod(p, (40, 107 * s, 120), (203, 85 * s, 119), 9, alloy, 8, 6, DARK)
        p.face(FINS, [(243, 83 * s, 130), (339, 63 * s, 130), (337, 65 * s, 151), (241, 86 * s, 151)], (0, s, 0))
        # Two splayed rear struts and a single foot below the nose.
        p.loft(rect(-158, -126, 11, -3, 113 * s), rect(-94, -72, 13, 122, 86 * s), [FADED, HULL, FADED, HULL], HULL, HULL)
        p.face(FINS, [(-421, 41 * s, 143), (-301, 53 * s, 131), (-300, 51 * s, 155), (-420, 41 * s, 164)], (0, s, 0))
    p.face(CAMO, [(334, -40, 193), (389, -53, 157), (389, 53, 157), (334, 40, 193)], (1, 0, 1))
    p.face(FADED, [(363, -34, 50), (363, 34, 50), (389, 53, 157), (389, -53, 157)], (1, 0, 0))
    p.face(HULL, [(346, -35, 51), (346, 35, 51), (363, 34, 50), (363, -34, 50)], (0, 0, -1))
    p.face(
        CAMO,
        [(-664, -24, 154), (-664, 24, 154), (-652, 20, 177), (-645, 10, 198), (-645, -10, 198), (-652, -20, 177)],
        (-1, 0, 0),
        [(0, 1), (1, 1), (1, 0.5), (0.8, 0), (0.2, 0), (0, 0.5)],
    )
    casing(p, (318, 351, 10, -3), (294, 323, 14, 79), PANEL, HULL)
    # Swept fin and short crossplane below the red spine.
    p.box(-615, -542, -147, 147, 158, 171, HULL, IVORY)
    # The leading edge breaks toward the rear at the fin tip.
    casing(p, (-640, -514, 7, 195), (-659, -565, 4, 286), CAMO, FADED)
    casing(p, (-659, -565, 4, 286), (-665, -655, 2, 319), FADED, HULL)
    t.face(0, [(-644, -10, 200), (-264, -18, 203), (-264, 18, 203), (-644, 10, 200)], (0, 0, 1))
    casing(p, (-32, 46, 23, 278), (-1, 14, 5, 429), CAMO, DARK)
    rod(p, (0, 0, 290), (0, 0, 402), 17, HULL, 8, 6, alloy)
    if upgrade:
        # The wing slopes down and sweeps forward. Team colour wraps the
        # outboard end and trails back up to the fuselage along the rear edge.
        for s in (-1, 1):
            root = (4, 0, 139)
            rear = (4, s * 249, 76)
            tip = (110, s * 213, 45)
            leading = (193, 0, 108)
            top = [root, rear, tip, leading]
            floor = [(x, y, z - 19) for x, y, z in top]
            p.face(CAMO, top, (0, 0, 1))
            p.face(HULL, floor, (0, 0, -1))
            for i, normal in enumerate(((-1, 0, 0), (0, s, 0), (1, 0, 0))):
                target, tile = (t, 0) if i < 2 else (p, FADED)
                target.face(tile, [floor[i], floor[i + 1], top[i + 1], top[i]], normal)
    return p, sweep(500, False), t


def twin_rotor(atlas: str = FIELD, *, upgrade: bool = False) -> tuple[Part, ...]:
    """EDUA31/32. Outward leaning pylons flank a tall, narrow central fuselage."""
    p, t = Part(atlas), marks()
    lift = 41 if upgrade else 0
    hub = -23 if upgrade else 66
    tail, tip_height = (-507, 354) if upgrade else (-448, 251)
    shoulder = 225 if upgrade else 176
    front = 488 if upgrade else 449
    silver, plate = (STEEL, IVORY) if atlas != FIELD else (IVORY, FADED)
    # The two designs share an upper shell. The long chin and more widely
    # spaced feet of the upgrade sit under it, clear of the glazing.
    p.origin = (0, 0, lift)
    t.origin = (0, 0, lift)

    # In plan the chine narrows from the ends of the engine bays to the chin.
    def chin(x: int, z: int) -> list[Vec]:
        return [(-118, -125, z), (310, -125, z), (x, -107, z), (x, 107, z), (310, 125, z), (-118, 125, z)]

    p.loft(chin(front if upgrade else 378, 44), chin(front, 144), [CAMO, FADED, CAMO, FADED, CAMO, HULL], FADED, HULL)
    p.face(CAMO, [(-164, -45, 334), (114, -45, 334), (114, 45, 334), (-164, 45, 334)], (0, 0, 1))
    p.face(FADED, [(114, -45, 334), (388, -45, 259), (388, 45, 259), (114, 45, 334)], (0, 0, 1))
    p.face(FINS, [(158, -28, 324), (311, -28, 282), (311, 28, 282), (158, 28, 324)], (0, 0, 1))
    p.face(GLASS, [(438, -84, 201), (438, 84, 201), (388, 45, 259), (388, -45, 259)], (1, 0, 1))
    p.face(FADED, [(434, -90, 144), (434, 90, 144), (438, 84, 201), (438, -84, 201)], (1, 0, 0))
    rod(p, (438, -85, 201), (438, 85, 201), 4, HULL, sides=5)
    # The raised gearbox spans the centreline between the two inclined pylons.
    # Its fore/aft position follows the mast pair on the longer aircraft.
    casing(p, (hub - 80, hub + 92, 106, 303), (hub - 33, hub + 45, 78, 383), HULL, CAMO)
    p.face(FADED, [(hub + 92, -99, 305), (hub + 92, 99, 305), (hub + 77, 90, 332), (hub + 77, -90, 332)], (1, 0, 1))
    # The team stripe follows the rising tail on the heavy variant.
    end = tip_height - lift
    t.face(0, [(tail, -28, end), (tail, 28, end), (-164, 45, 334), (-164, -45, 334)], (0, 0, 1))
    p.face(HULL, [(tail + 42, -55, end - 95), (tail + 42, 55, end - 95), (tail, 28, end), (tail, -28, end)], (-1, 0, 0))
    p.face(HULL, [(tail + 42, -55, end - 95), (-164, -90, 154), (-164, 90, 154), (tail + 42, 55, end - 95)], (0, 0, -1))
    p.face(CAMO, [(-164, -90, 154), (-118, -99, 94), (-118, 99, 94), (-164, 90, 154)], (-1, 0, -1))
    for s in (-1, 1):
        rear = (-164, 90 * s, 244)
        ridge = (-164, 45 * s, 334)
        elbow = (114, 90 * s, 244)
        sill = (438, 84 * s, 201)
        post = (388, 45 * s, 259)
        aft = (354, 45 * s, 268)
        corner = (405, 89 * s, 191)
        p.face(CAMO, [rear, elbow, (114, 45 * s, 334), ridge], (0, s, 1))
        p.face(FADED, [elbow, corner, aft, (114, 45 * s, 334)], (0, s, 1))
        p.face(GLASS, [aft, corner, post], (0, s, 1), [(0, 0), (1, 1), (1, 0)])
        p.face(GLASS, [corner, sill, post], (0, s, 1), [(0, 1), (1, 1), (0.4, 0)])
        rod(p, post, sill, 3, FADED, sides=5)
        rod(p, corner, aft, 3, HULL, sides=5)
        p.face(plate, [(-164, s * 90, 154), (114, s * 90, 142), elbow, rear], (0, s, 0))
        p.face(CAMO, [(114, s * 90, 142), (434, s * 90, 144), corner, elbow], (0, s, 0))
        p.face(FADED, [corner, (434, 90 * s, 144), sill], (0, s, 0), [(0, 0), (0, 1), (1, 0)])
        p.face(HULL, [(-164, 90 * s, 154), (-118, 99 * s, 94), (114, 90 * s, 142)], (0, s, -1), [(0, 0), (0.15, 1), (1, 0)])
        # Short tail fins sit across the team wedge, below the mechanical rail.
        tip = (tail, 28 * s, end)
        joint = (tail + 42, 55 * s, end - 95)
        fork = (tail + 36, 55 * s, end - 83)
        p.face(CAMO, [tip, joint, fork], (-1, s, 0), [(0, 0), (0, 1), (1, 0.5)])
        p.face(CAMO, [fork, rear, ridge, tip], (0, s, 1))
        t.face(0, [joint, (-164, 90 * s, 154), rear, fork], (0, s, 0))
        p.box(tail + 74, -297, 45 * s, 117 * s, end - 66, end - 36, HULL, FADED)
        p.face(
            FINS,
            [
                (tail + 76, 118 * s, end - 65),
                (-299, 118 * s, end - 65),
                (-299, 118 * s, end - 37),
                (tail + 76, 118 * s, end - 37),
            ],
            (0, s, 0),
        )
        rod(p, (tail + 53, 53 * s, end - 37), (-172, 79 * s, 265), 9, FADED, 12, 6, DARK)
        # A pair of short recessed slots on each cheek, with a raised
        # lip around the openings. The upper box finishes below the gearbox.
        casing(p, (-222, 156, 27, 227), (-219, 152, 32, 319), CAMO, FADED, 76 * s, floor=HULL)
        for x in (-156, -81, 69):
            p.face(HULL, [(x, 106 * s, 257), (x + 58, 106 * s, 257), (x + 58, 107 * s, 278), (x, 107 * s, 278)], (0, s, 0))
            p.face(
                SOOT,
                [(x + 4, 107 * s, 260), (x + 54, 107 * s, 260), (x + 54, 108 * s, 273), (x + 4, 108 * s, 273)],
                (0, s, 0),
            )
        p.face(PANEL, [(-213, 105 * s, 232), (-181, 105 * s, 232), (-181, 110 * s, 315), (-213, 110 * s, 315)], (0, s, 0))
        rod(p, (-216, 100 * s, 321), (146, 100 * s, 321), 5, HULL, sides=5, cap=silver)
        # Landing side cases flare at the midline and narrow at both ends.
        width = shoulder - 106
        shell(
            p,
            [(-118, width * 0.69, 45, 189), (-35, width, 55, 189), (209, width, 55, 189), (314, width * 0.69, 45, 189)],
            CAMO,
            FADED,
            plate,
            HULL,
            106 * s,
        )
        # Fit the ribbed cover over both facets. The two strips share a
        # texture seam at the shoulder of the octagonal engine housing.
        y = shoulder + 2
        bevel = y - 0.21 * width
        for z0, z1, w0, w1, v0, v1 in ((106, 150, y, y, 1, 0.55), (150, 188, y, bevel, 0.55, 0)):
            p.face(
                FINS,
                [(12, w0 * s, z0), (208, w0 * s, z0), (208, w1 * s, z1), (12, w1 * s, z1)],
                (0, s, 1),
                [(0, v0), (1, v0), (1, v1), (0, v1)],
            )
        rod(p, (9, bevel * s, 188), (211, bevel * s, 188), 6, FADED, 6, 6, silver)
        rod(p, (12, y * s, 106), (208, y * s, 106), 6, DARK, 6, 6, silver)
        # Dark banding wraps the pipes that run under the pylon.
        for x in (72, 141):
            rod(p, (x, y * s, 106), (x + 12, y * s, 106), 8, silver, sides=6)
        p.face(
            OCHRE,
            [
                (228, (shoulder - 3) * s, 101),
                (282, (shoulder - 0.20 * width) * s, 98),
                (282, (shoulder - 0.20 * width) * s, 148),
                (228, (shoulder - 3) * s, 148),
            ],
            (1, s, 0),
        )
        # The shaft end stops below the lower of the two swept discs.
        y = -209 if s < 0 else 194
        p.loft(
            rect(hub - 89, hub + 86, 51, 182, 105 * s),
            rect(hub - 38, hub + 39, 18, 405, y),
            [CAMO, FADED, CAMO, FADED],
            silver,
            HULL,
        )
        rod(p, (hub, y, 396), (hub, y, 419), 18, HULL, 11, 8, silver)
        rod(p, (hub - 82, 130 * s, 191), (hub + 80, 130 * s, 191), 8, silver, 6, 6, DARK)
        # Attach inboard under the cases, with the feet splayed outward.
        foot, spread, root = (-173, 227, 150) if upgrade else (-116, 156, 133)
        p.loft(
            rect(foot - 21, foot + 21, 12, -lift, spread * s),
            rect(-114, -63, 13, 82, root * s),
            [FADED, HULL, FADED, HULL],
            HULL,
            HULL,
        )
    foot = 474 if upgrade else 362
    casing(p, (foot - 24, foot + 21, 12, 3 - lift), (foot - 63, foot - 20, 15, 72), FADED, HULL)
    return t, sweep(624, True, True), sweep(624, True), p


def lifter(atlas: str = FIELD) -> tuple[Part, ...]:
    """Wide, drooped forward sponsons. A waisted spine joins the tail plane."""
    p = Part(atlas)

    def windshield_top(side: int) -> Vec:
        # The upper third of the sloped nose is painted metal below the hatch.
        return 310, 101 * side, 126

    spine, wing, pod, pipe = (WINDOW, IVORY, OCHRE, STEEL) if atlas != FIELD else (CAMO, CAMO, PANEL, IVORY)
    p.face(DARK, [(-418, -68, 26), (-418, 68, 26), (146, 89, 18), (146, -89, 18)], (0, 0, -1))
    p.face(FADED, [(-418, -68, 26), (-418, 68, 26), (-434, 28, 107), (-434, -28, 107)], (-1, 0, 0))
    for x in (-231, -123, -15):
        low = 107 + (x + 434) * 71 / 562
        p.face(FINS, [(x, -19, low + 1), (x + 105, -19, low + 14.3), (x + 105, 19, low + 14.3), (x, 19, low + 1)], (0, 0, 1))
    for s in (-1, 1):
        # Tapered dorsal spine with the cream ribs along its upper edge.
        p.face(spine, [(-418, 68 * s, 26), (146, 89 * s, 18), (128, 58 * s, 178), (-434, 28 * s, 107)], (0, s, 1))
        p.face(FINS, [(-284, 56 * s, 81), (110, 71 * s, 139), (108, 65 * s, 160), (-284, 46 * s, 99)], (0, s, 1))
        rod(p, (-327, 62 * s, 52), (97, 79 * s, 63), 10, DARK, 8, 6)
        rod(p, (-324, 66 * s, 56), (105, 83 * s, 67), 7, pipe, 6, 6)
        # Broken leading edge on the outer third of each wing.
        root = (144, 252 * s, 20)
        tip = (173, 347 * s, -65)
        outer = (279, 347 * s, -65)
        corner = (391, 178 * s, 1)
        lower = (177, 259 * s, -152)
        toe = (349, 153 * s, -152)
        crown = (128, 58 * s, 178)
        brow = (292, 88 * s, 154)
        # The front glass folds around both cheeks, tapering to a point
        # above each wing. Share the sill with the centre pane.
        sill = (347, 127 * s, 69)
        back = (249, 157 * s, 81)
        p.face(CAMO, [crown, root, back, brow], (0, s, 1))
        p.face(CAMO, [root, corner, back], (0, s, 1), [(0, 1), (1, 1), (0.5, 0)])
        top = windshield_top(s)
        aft = (276, 114 * s, 126)
        p.face(GLASS, [back, sill, top, aft], (0, s, 1), [(0, 0.78), (1, 1), (1, 0), (0.64, 0)])
        p.face(CAMO, [aft, top, brow], (0, s, 1), [(0, 1), (1, 1), (0.5, 0)])
        p.face(FADED, [back, corner, sill], (0, s, 1), [(0, 0), (0.8, 1), (1, 0)])
        rod(p, back, sill, 4, HULL, sides=6)
        rod(p, back, brow, 3, HULL, sides=6)
        p.face(FADED, [root, tip, outer, corner], (0, s, 1))
        p.face(pod, [tip, outer, toe, lower], (0, s, -1))
        p.face(CAMO, [root, lower, tip], (-1, s, 0), [(0, 0), (0, 1), (1, 0.5)])
        p.face(FADED, [corner, outer, toe], (1, s, 0), [(0.2, 0), (1, 0.5), (0.4, 1)])
        p.face(CAMO, [lower, root, (144, 0, 20), (177, 0, -152)], (-1, 0, 0))
        p.face(HULL, [(144, 0, 20), root, crown, (128, 0, 178)], (-1, 0, 1))
        p.face(CAMO, [corner, toe, (484, 71 * s, -112), (484, 112 * s, -47)], (1, s, 0))
        rod(p, root, tip, 5, HULL, sides=5)
        p.face(FINS, [(149, 247 * s, 21), (203, 228 * s, 20), (220, 192 * s, 63), (157, 206 * s, 61)], (0, s, 1))
        # Raised wing-root ribs follow the slope from the cab to the break.
        for i in range(3):
            x = 170 + i * 30
            y = 172 - i * 10
            rod(p, (x, y * s, 80), (x + 12, (y + 53) * s, 34), 7, STEEL, 6, 5, HULL)

        p.face(FINS, [(413, 153 * s, -54), (478, 113 * s, -57), (477, 80 * s, -106), (401, 141 * s, -118)], (1, s, 0))
        rod(p, (182, 323 * s, -43), (286, 325 * s, -47), 5, HULL, 4, 6)
        rod(p, (182, 280 * s, -14), (336, 250 * s, -23), 4, HULL, 4, 6)
        # Rear wings slope down from the boom and fold back into the lower keel.
        a, b = (-414, 68 * s, 27), (-285, 68 * s, 27)
        c, d = (-319, 238 * s, -44), (-387, 238 * s, -44)
        e, f = (-341, 9 * s, -115), (-413, 9 * s, -115)
        p.face(wing, [a, b, c, d], (0, 0, 1))
        p.face(FADED, [d, c, e, f], (0, 0, -1))
        p.face(CAMO, [a, d, f], (-1, 0, 0), [(0, 0), (1, 0.5), (0, 1)])
        p.face(PANEL, [b, c, e], (1, 0, 0), [(0, 0), (1, 0.5), (0, 1)])
        p.face(FADED, [(-285, 0, 27), b, e, (-341, 0, -115)], (1, 0, 0))
        p.face(CAMO, [(-414, 0, 27), a, f, (-413, 0, -115)], (-1, 0, 0))
        rod(p, c, d, 5, HULL, sides=5, cap=STEEL)
    p.face(DARK, [(-413, -9, -115), (-413, 9, -115), (-341, 9, -115), (-341, -9, -115)], (0, 0, -1))
    p.face(CAMO, [(-434, -28, 107), (128, -58, 178), (128, 58, 178), (-434, 28, 107)], (0, 0, 1))
    p.face(PANEL, [(150, -43, 176), (281, -43, 157), (281, 43, 157), (150, 43, 176)], (0, 0, 1))
    p.face(FADED, [(128, -58, 178), (292, -88, 154), (292, 88, 154), (128, 58, 178)], (0, 0, 1))
    left, right = windshield_top(-1), windshield_top(1)
    p.face(CAMO, [left, right, (292, 88, 154), (292, -88, 154)], (1, 0, 1))
    p.face(GLASS, [(347, -127, 69), (347, 127, 69), right, left], (1, 0, 1))
    p.face(CAMO, [(391, -178, 1), (391, 178, 1), (347, 127, 69), (347, -127, 69)], (1, 0, 1))
    rod(p, (347, -127, 69), (347, 127, 69), 4, HULL, sides=5)
    p.face(FADED, [(391, -178, 1), (484, -112, -47), (484, 112, -47), (391, 178, 1)], (0, 0, 1))
    p.face(CAMO, [(484, -112, -47), (484, 112, -47), (484, 71, -112), (484, -71, -112)], (1, 0, 0))
    p.face(DARK, [(177, -259, -152), (349, -153, -152), (349, 153, -152), (177, 259, -152)], (0, 0, -1))
    p.face(HULL, [(349, -153, -152), (484, -71, -112), (484, 71, -112), (349, 153, -152)], (0, 0, -1))
    casing(p, (-426, -269, 24, 100), (-496, -433, 10, 293), CAMO, HULL)
    rod(p, (-473, 0, 284), (-500, 0, 307), 15, DARK, 9, 8, STEEL)
    for s in (-1, 1):
        rod(p, (156, s * 42, 177), (243, s * 42, 164), 7, STEEL, 5, 6, HULL)
    rod(p, (187, 0, 162), (188, 0, 240), 29, HULL, 11, 8, STEEL)
    return p, sweep(520, True), sweep(517, True, True)


def salvage(atlas: str = FIELD) -> tuple[Part, Part]:
    """EDUMM31 has two tapered runners and a short peaked centre section."""
    p, t = Part(atlas), marks()
    # EDRELIC has framed buff plates and bare iron on the running gear.
    recovery = atlas != FIELD
    ribs, latch, wheel = (PANEL, GLASS, WINDOW) if recovery else (SAND, IVORY, HULL)

    def ridge(x: float) -> float:
        return 231 - (x + 282) * 54 / 407

    # A shallow bevel around the hull's ridge keeps the two planes readable.
    shell(
        p,
        [(-414, 171, 167, 171), (-363, 172, 100, 194), (-282, 172, 99, 231), (125, 135, 99, 177), (175, 132, 165, 170)],
        OCHRE if recovery else SAND,
        FADED if recovery else IVORY,
        OCHRE,
    )
    for s in (-1, 1):
        # Fold the cheek plates over the chine of the octagonal centre hull.
        def cheek(x: float, level: float, side: int = s) -> Vec:
            width = 172 - (x + 282) * 37 / 407
            inset = max(0.0, level - 0.71) * 0.42 / 0.29
            return x, side * (width * (1 - inset) + 2), 99 + (ridge(x) - 99) * level

        for start, end, tile in (
            (-281, -221, latch),
            (-215, -153, ribs),
            (-148, -102, STEEL),
            (-97, -63, PIPES),
            (-57, 35, CAMO if recovery else SAND),
            (41, 120, IVORY),
        ):
            for low, high in ((0.31, 0.71), (0.71, 0.99)):
                uvs = [
                    (0.0, (0.99 - low) / 0.68),
                    (1.0, (0.99 - low) / 0.68),
                    (1.0, (0.99 - high) / 0.68),
                    (0.0, (0.99 - high) / 0.68),
                ]
                p.face(tile, [cheek(start, low), cheek(end, low), cheek(end, high), cheek(start, high)], (0, s, 0), uvs)

        # The runners are tallest near the front and drop away sharply at the nose.
        y = 214 * s

        def height(x: float) -> float:
            return 101 + (x + 426) * 82 / 650 if x < 224 else 183 - (x - 224) * 82 / 202

        # The dark continuous belt sits under a faceted shoulder, leaving
        # enough of the side wall for the pale rectangular armour panels.
        belt = [(-426, 98), (-354, 0), (353, 0), (426, 98), (224, 181)]
        p.face(SOOT, [(x, y + 68 * s, z) for x, z in belt], (0, s, 0), [(0, 0.5), (0.09, 1), (0.91, 1), (1, 0.5), (0.76, 0)])
        p.face(
            SOOT, [(x, y - 68 * s, z) for x, z in belt], (0, -s, 0), [(0, 0.5), (0.09, 1), (0.91, 1), (1, 0.5), (0.76, 0)]
        )
        for i, (x, z) in enumerate(belt):
            u, h = belt[(i + 1) % len(belt)]
            runs = max(1, round(abs(u - x) / 130))
            for j in range(runs):
                a, b = j / runs, (j + 1) / runs
                xa, za = x + (u - x) * a, z + (h - z) * a
                xb, zb = x + (u - x) * b, z + (h - z) * b
                p.face(DARK, [(xa, y - 68, za), (xa, y + 68, za), (xb, y + 68, zb), (xb, y - 68, zb)], (h - z, 0, x - u))

        # At each end the bevel, side armour and belt share the same tip.
        # Pull the lower corners back above the sloping tread return.
        def shoulder(x: int, side: int, centre: int = y) -> Vec:
            if abs(x) == 426:
                return x, centre + 68 * side, 98
            return x, centre + 69 * side, height(x) - 9

        # Shallow dark channels separate the blocks. A narrow exposed joint
        # breaks up the pale top and side plates near the front of each runner.
        for xa, xb, cover, side_plate in (
            (-426, -237, latch, ribs),
            (-231, -71, CAMO, SAND),
            (-65, 77, DECK, CAMO),
            (83, 148, FINS, OCHRE),
            (154, 223, IVORY, latch),
            (225, 426, CAMO, ribs),
        ):
            za, zb = height(xa), height(xb)
            if not recovery:
                cover = SAND if xa < 0 else IVORY
                side_plate = SAND if xa < 100 else IVORY
            p.face(cover, [(xa, y - 60, za), (xb, y - 60, zb), (xb, y + 60, zb), (xa, y + 60, za)], (0, 0, 1))
            for side in (-1, 1):
                p.face(
                    HULL,
                    [
                        (xa, y + 60 * side, za),
                        (xb, y + 60 * side, zb),
                        shoulder(xb, side),
                        shoulder(xa, side),
                    ],
                    (0, side, 1),
                )
            left, right = max(xa, -387), min(xb, 387)
            p.face(
                side_plate,
                [
                    (left, 283 * s, height(left) * 0.44),
                    (right, 283 * s, height(right) * 0.44),
                    shoulder(xb, s),
                    shoulder(xa, s),
                ],
                (0, s, 0),
                [((left - xa) / (xb - xa), 1), ((right - xa) / (xb - xa), 1), (1, 0), (0, 0)],
            )
        for x in (-426, 426):
            p.face(HULL, [(x, y - 68, 98), (x, y + 68, 98), (x, y + 60, 101), (x, y - 60, 101)], (x, 0, 0))
        # The iron backing is visible between the hubs.
        p.face(STEEL, [(x, 282.5 * s, z) for x, z in ((-352, 6), (343, 6), (343, 53), (-352, 53))], (0, s, 0))
        for x in range(-309, 327, 87):
            p.disc(wheel, (x, 284 * s, 31), 27, 1, s, 8)

        # Keep the team stripe parallel to the skirt and just clear of the hubs.
        edge = 285 * s
        t.face(0, [(-413, 166 * s, 105), (-151, 166 * s, 138), (-151, edge, 138), (-413, edge, 105)], (0, 0, 1))
        t.face(0, [(-413, edge, 105), (-151, edge, 138), (-360, edge, 39)], (0, s, 0), [(0, 0), (1, 0), (0.2, 1)])
        # Pale shoulders flank the tapering engine cover.
        p.face(
            latch,
            [(-276, 42 * s, 233), (32, 80 * s, ridge(32) + 3), (32, 84 * s, ridge(32) + 3), (-276, 99 * s, 233)],
            (0, 0, 1),
        )
        rod(p, (-274, 38 * s, ridge(-274) + 4), (33, 79 * s, ridge(33) + 4), 4, STEEL, sides=6)
        rod(p, (-270, 99 * s, 232), (112, 81 * s, 181), 5, HULL, 5, 6, DARK)
        p.face(IVORY, [(-402, 105 * s, 179), (-291, 102 * s, 230), (-291, 32 * s, 230), (-402, 27 * s, 179)], (-0.4, 0, 1))
        p.face(
            RED if recovery else HULL,
            [(-383, 93 * s, 190), (-320, 93 * s, 219), (-320, 48 * s, 219), (-383, 44 * s, 190)],
            (-0.4, 0, 1),
        )
    for a, b, wa, wb, tile in (
        (-281, -115, 37, 59, STEEL),
        (-114, 33, 59, 79, SAND),
        (37, 123, 78, 52, CAMO if recovery else SAND),
    ):
        p.face(
            tile, [(a, -wa, ridge(a) + 4), (b, -wb, ridge(b) + 4), (b, wb, ridge(b) + 4), (a, wa, ridge(a) + 4)], (0, 0, 1)
        )
    for x, z in ((-224, 228), (-158, 220)):
        rod(p, (x, 0, z - 14), (x, 0, z + 5), 24, STEEL, 21, 12, SOOT)
        p.disc(SOOT, (x, 0, z + 6), 17, 2, 1)
    return p, t


def cruiser(atlas: str = FIELD, *, early: bool = False) -> tuple[Part, Part, Part]:
    p, t, dish = Part(atlas), marks(), Part(atlas)

    # The ship sheet has overlapping plates, salt marks and separate gun foundations.
    ship = atlas != FIELD
    deck = FADED if ship else DECK

    def paint_flank(start: int) -> None:
        # Project one uninterrupted weathered steel surface along both sides.
        for vertex in p.vertices[start:]:
            x, _, z = vertex.position
            vertex.uv = p.tile_uv(STEEL, ((x + 1.253) / 2.863, 0.25 + (0.172 - z) / 1.1))

    # Fine bow and clipped stern. The sheer rises at the forward barbette.
    def hull_line(rear: int, a: int, b: int, c: int, d: int, tip: int, w: int, z: int) -> list[Vec]:
        edge = [
            (rear, round(0.31 * w), z),
            (a, round(0.71 * w), z),
            (b, round(0.8 * w), z),
            (c, w, z),
            (d, round(0.43 * w), z),
            (tip, 4, z),
        ]
        return [(x, -y, h) for x, y, h in edge] + list(reversed(edge))

    keel = hull_line(-1181, -1046, -531, 661, 1061, 1213, 253, -177)
    line = hull_line(-1226, -1046, -531, 661, 1215, 1416, 306, -37)
    rail = hull_line(-1253, -1048, -524, 661, 1335, 1610, 365, 130)
    rail = [(x, y, 111 if x < -1100 else 172 if x >= 661 else z) for x, y, z in rail]
    p.loft(keel, line, [RED] * 12, None, RED)
    flank = len(p.vertices)
    p.loft(line, rail, [HULL] * 12, None)
    if ship:
        paint_flank(flank)
    for i in range(5):
        p.face(deck, [rail[i], rail[i + 1], rail[-2 - i], rail[-1 - i]], (0, 0, 1))
    # Flush gun foundations with concentric paint and a low steel coaming.
    for x, z, r in ((-878, 130, 94), (1094, 172, 87), (621, 282, 81)):
        foundation = len(p.vertices)
        rod(p, (x, 0, z - 5), (x, 0, z + 1), r, HULL, cap=HULL, sides=12)
        p.disc(DARK, (x, 0, z + 2), r * 0.78, 2, 1, 12)
        p.disc(HULL, (x, 0, z + 3), r * 0.72, 2, 1, 12)
        p.disc(IVORY if ship else DECK, (x, 0, z + 4), r * 0.47, 2, 1, 12)
        if ship:
            # Share a single full-size set of concentric rings across the stepped caps.
            for vertex in p.vertices[foundation:]:
                if vertex.normal[2] > 0.99:
                    u, v, _ = vertex.position
                    vertex.uv = p.tile_uv(IVORY, (0.5 + (u * 1000 - x) / (2 * r), 0.5 - v * 1000 / (2 * r)))
    p.box(-1151, -1056, -56, 56, 117, 133, DARK, OCHRE if ship else deck)
    p.box(1211, 1301, -52, 52, 170, 183, DARK, OCHRE if ship else deck)
    # After battery step, two raised shoulders with the red U between them.
    casing(p, (-699, -252, 201, 124), (-575, -269, 200, 236), GLASS if ship else HULL, deck)
    p.face(DARK, [(-650, -89, 169), (-650, 89, 169), (-612, 89, 201), (-612, -89, 201)], (-1, 0, 1))
    p.box(-556, -461, -182, 182, 235, 239, HULL, HULL)
    t.deck(0, -575, -493, -190, 197, 240)
    t.deck(0, -494, -398, -50, 50, 240)
    for s in (-1, 1):
        p.box(-484, -359, 50 * s, 126 * s, 234, 284, HULL, deck)
        t.deck(0, -494, -408, 124 * s, 197 * s, 240)
        p.box(-423, -363, 136 * s, 182 * s, 236, 252, HULL, HULL)

    # The deckhouse roof climbs about five degrees from the aft mast to the bridge.
    # Its walls flare at the foot and widen towards the bow.
    def roof(x: float) -> float:
        return 345 + (x + 290) * 64 / 730

    def wall(x: float, z: float, side: int, offset: float = 0) -> Vec:
        half = 288 + (x + 512) * 0.032 - (z - 129) * 0.336
        return x, side * (half + offset), z

    corners = [(-512, -290, -1), (525, 440, -1), (525, 440, 1), (-512, -290, 1)]
    p.loft(
        [wall(base, 129, side) for base, _, side in corners],
        [wall(top, roof(top), side) for _, top, side in corners],
        [FADED if ship else HULL] * 4,
        deck,
        DARK,
    )
    casing(p, (364, 884, 204, 151), (374, 783, 202, 233), HULL, deck)
    p.box(317, 811, -112, 112, 230, 279, HULL, HULL)
    for s in (-1, 1):
        t.deck(0, 485, 783, 111 * s, 201 * s, 235)
        t.face(0, [(484, 113 * s, 233), (811, 113 * s, 233), (811, 113 * s, 280), (484, 113 * s, 280)], (0, s, 0))
        # Break up the ports with pipes and fittings below the forward bridge.
        for x, finish in zip((-311, -119, 73, 265), (PANEL, GLASS, PANEL, PIPES), strict=True):
            p.face(
                finish if ship else WINDOW,
                [wall(u, roof(u) - drop, s, 2) for u, drop in ((x, 122), (x + 179, 122), (x + 179, 61), (x, 61))],
                (0, s, 0.3),
            )
        flank = len(p.vertices)
        for x in (-492, -213, 66, 345):
            width = 288 + (x + 524) * 55 / 1185
            p.face(
                HULL,
                [
                    (x, width * s, 5),
                    (x + 273, (width + 13) * s, 5),
                    (x + 273, (width + 18) * s, 123),
                    (x, (width + 5) * s, 123),
                ],
                (0, s, 0),
            )

        if ship:
            paint_flank(flank)
        rod(p, (-987, 250 * s, 129), (-674, 278 * s, 129), 5, HULL, sides=6)
        for x in (-243, -62, 119, 300):
            rod(p, wall(x, 149, s, 4), wall(x, roof(x) - 16, s, 4), 7, HULL, 5, 6)
        for x, w, z in ((-1037, 199, 129), (-772, 211, 129), (845, 242, 173), (1278, 117, 173)):
            rod(p, (x, w * s, z - 3), (x, w * s, z + 18), 10, DARK, 13, 5, HULL)
        for x0, x1, w, z in ((-1010, -719, 231, 129), (568, 811, 308, 174)):
            for x in (x0, (x0 + x1) // 2, x1):
                rod(p, (x, w * s, 129), (x, w * s, z + 22), 3, HULL, sides=5)
            rod(p, (x0, w * s, z + 22), (x1, w * s, z + 22), 4, HULL, sides=5)
    casing(p, (324, 456, 245, 341), (312, 496, 270, 445), WINDOW, deck)
    p.box(306, 489, -268, 268, 414, 427, DARK, DARK)
    p.box(297, 502, -274, 274, 444, 452, DARK, HULL)
    casing(p, (91, 335, 104, 341), (111, 327, 102, 457), HULL, deck)
    casing(p, (111, 325, 101, 454), (85, 295, 65, 517), HULL, deck)
    p.box(119, 209, -53, 53, 517, 524, DARK, deck)
    p.box(214, 303, -64, 64, 515, 545, HULL, HULL)
    # Small fore radar turns on the installed node. The tall aft radar has
    # two separate platforms, a flared head and a needle aerial.
    rod(dish, (0, 0, -87), (0, 0, 23), 9, DARK, 6, 8, HULL)
    for s in (-1, 1):
        pts: list[Vec] = [(0, 0, -40), (43, 137 * s, -17), (42, 137 * s, 21), (0, 0, 32)]
        dish.face(HULL, pts, (1, 0, 0))
        dish.face(DARK, pts, (-1, 0, 0))
        rod(dish, pts[2], pts[3], 4, HULL, sides=5)
    casing(p, (-283, -103, 81, 332), (-252, -148, 74, 503), HULL, HULL)
    p.box(-175, -76, -139, 139, 433, 466, DARK, deck)
    casing(p, (-330, -146, 78, 496), (-318, -144, 44, 558), HULL, deck)
    casing(p, (-222, -154, 46, 550), (-207, -164, 21, 637), HULL, HULL)
    casing(p, (-241, -151, 57, 593), (-258, -137, 79, 639), HULL, deck)
    p.box(-265, -130, -80, 80, 627, 642, DARK, deck)
    p.box(-259, -134, -76, 76, 639, 675, WINDOW, HULL)
    rod(p, (-184, 0, 674), (-184, 0, 978), 11, DARK, 6, 8, STEEL)
    p.box(-207, -161, -82, 82, 801, 827, HULL, DARK)
    # Low coaming between the towers follows the incline without sinking into it.
    p.loft(rect(-192, 12, 53, 342), [(x, y, roof(x) + 11) for x, y, _ in rect(-192, 12, 53, 0)], [DARK] * 4, deck)
    if early:
        # The first ship carries its recognition bands on the mast ledge,
        # the two lockers on the quarterdeck and the front of the breakwater.
        t = marks()
        for side in (-1, 1):
            # The anchor rests against the raked bow. Follow the two
            # triangles of the chine so its flukes sit against the hull.
            def bow(x: float, z: float, sign: int = side) -> Vec:
                rise = (z + 37) / 209
                if x - 661 < rise * 674:
                    y = 306 + 59 * rise - 208 * (x - 661) / 674
                else:
                    y = 132 + 25 * rise + 174 * (1215 + 120 * rise - x) / 554
                return x, sign * (y + 6), z

            rod(p, bow(1222, 48), bow(1242, 132), 9, DARK, 7, 6, DARK, start_cap=DARK)
            rod(p, bow(1214, 111), bow(1264, 111), 6, DARK, sides=6, cap=DARK, start_cap=DARK)
            rod(p, bow(1241, 128), bow(1244, 142), 12, STEEL, sides=8, cap=DARK)
            for dx in (-1, 1):
                arm = bow(1222 + dx * 36, 62)
                rod(p, bow(1222, 48), arm, 9, DARK, sides=6)
                rod(p, arm, bow(1226 + dx * 46, 85), 14, DARK, 5, 5, DARK, start_cap=DARK)
            t.deck(0, -483, -361, 51 * side, 125 * side, 285)
            p.box(-557, -500, 68 * side, 164 * side, 238, 271, HULL, PANEL)
            t.face(
                0,
                [(313, 113 * side, 233), (810, 113 * side, 233), (810, 113 * side, 280), (313, 113 * side, 280)],
                (0, side, 0),
            )
        t.deck(0, -170, -76, -122, 140, 467)
        p.box(815, 877, -190, 190, 158, 207, HULL, PANEL)
        t.deck(0, 816, 878, -190, 190, 208)
    return p, dish, t
