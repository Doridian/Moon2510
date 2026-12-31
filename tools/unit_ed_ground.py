"""ED wheels, transports and engineering vehicles. Distances in thousandths of a tile."""

from __future__ import annotations

from pathlib import Path

import msh
from unit_geometry import Part, Vec, casing, rect, rod
from unit_ed import (
    ATLAS,
    PAINT,
    PLATE,
    DOOR,
    DARK,
    VENT,
    RIBS,
    HATCH,
    STEEL,
    WHEEL,
    DRIVE,
    BLADE,
    STRIPE,
    MESH,
    BIN,
    belt,
    medium_tracks,
    bearing,
    deck_socket,
)

GLASS = [(0.02, 0.56), (0.98, 0.56), (0.98, 0.39), (0.02, 0.39)]
TRANSPORTS = ("EDUMW1", "EDUMW2", "EDUMW3", "EDUHW1", "EDUHW2", "EDUOH1", "NEXEDUMW", "NEXEDUHW")


def marks() -> Part:
    return Part("SideColor", 1)


def wheel(body: Part, x: int, s: int, r: int = 68, y: int = 119, z: int = 70) -> None:
    # Axle, rubber tread and outboard metal hub. The flats meet the ground.
    rod(body, (x, (y - 51) * s, z), (x, (y + 30) * s, z), r, DARK, sides=12, cap=WHEEL)
    body.disc(DRIVE, (x, (y + 31) * s, z), r * 0.34, 1, s, 8)


def radar(large: bool = False, z: int = 0) -> Part:
    dish = Part(ATLAS)
    dish.origin = (0, 0, z)
    rod(dish, (0, 0, -3), (0, 0, 49), 10, STEEL, 6)
    span = 133 if large else 93
    for s in (-1, 1):
        pts: list[Vec] = [(2, 0, 26), (18, s * span, 30), (37, s * span, 79), (18, 0, 75)]
        dish.face(MESH, pts, (1, 0, -0.3))
        dish.face(DARK, pts, (-1, 0, 0.3))
        rod(dish, pts[2], pts[3], 3, STEEL, sides=5)
    rod(dish, (9, 0, 46), (60, 0, 39), 4, STEEL, 7, 6, DARK)
    return dish


def carrier(level: int, wreck: bool = False, spy: bool = False) -> tuple[Part, Part]:
    body, team = Part("EDSCRAP" if wreck else ATLAS), marks()
    high = 263 if level == 1 else 271
    half = 182 if level == 1 else 189
    rear = -382 if level == 1 else -394
    nose = 352 if wreck else -rear

    # Pinched prow, recessed lower tub and sloping side walls.
    def plan(a: int, b: int, c: int, w: int, z: int) -> list[Vec]:
        return [(a, -w, z), (b, -w, z), (c, -66, z), (c, 66, z), (b, w, z), (a, w, z)]

    waist = plan(rear + 38, 270, nose, half, 153)
    body.loft(plan(rear + 74, 217, nose - 126, 127, 47), waist, [DARK, STEEL, PLATE, STEEL, DARK, VENT], None, DARK)
    roof = plan(rear, 201, 241, 98, high)
    if wreck:
        roof[0] = (-360, -78, 186)
        roof[1] = (169, -82, 245)
        roof[4] = (158, 87, 211)
    body.loft(waist, roof, [PAINT, RIBS, PLATE, RIBS, PAINT, BIN], PAINT)
    for s in (-1, 1):
        for x in (-234, 158) if level == 1 else (-246, -43, 158):
            wheel(body, x, s, 65 if wreck else 69, 132, 66 if wreck else 70)
        if wreck:
            # Two door leaves on the crushed stern, one buckled out of true.
            body.face(DOOR, [(-322, 2 * s, 78), (-325, 103 * s, 87), (-367, 79 * s, 202), (-360, 2 * s, 192)], (-1, 0, 0))
            body.face(
                PLATE, [(-346, 183 * s, 152), (-184, 183 * s, 152), (-162, 128 * s, 212), (-335, 127 * s, 201)], (0, s, 1)
            )
            continue

        def panel(p: Part, tile: int, x0: int, x1: int, z0: int, z1: int, side: int = s) -> None:
            def at(along: int, z: int) -> Vec:
                return (along, side * (half + 2 - (z - 153) * (half - 98) / (high - 153)), z)

            p.face(tile, [at(x0, z0), at(x1, z0), at(x1, z1), at(x0, z1)], (0, side, 1))

        if level == 1:
            panel(team, 0, -181, -14, 198, 263)
            panel(body, RIBS, -328, -196, 167, 251)
            panel(body, VENT, 6, 148, 167, 249)
        else:
            panel(team, 0, -64 if level == 3 else -51, 207, 249, high)
            for x in (-327, -221, -115):
                panel(body, PLATE, x, x + 99, 160, 245)
            panel(body, RIBS, -6, 184, 161, 239)
        body.deck(DOOR, -115, 76, 6 * s, 89 * s, high + 1)
        body.deck(STEEL, 129, 215, 9 * s, 84 * s, high + 1)
        body.face(
            MESH, [(nose * 0.82, s * 2, 211), (nose * 0.82, s * 57, 211), (271, s * 57, 244), (271, s * 2, 244)], (1, 0, 1)
        )
    if wreck:
        body.face(RIBS, [(-315, -74, 201), (-113, -69, 221), (-121, 76, 258), (-329, 81, 262)], (0, 0, 1))
        rod(body, (-302, -62, 201), (-29, -81, 229), 11, STEEL, 8, 7, DARK)
    if not wreck:
        body.box(-311, -152, -76, 76, high - 1, high + 6, DARK, STEEL)
        body.deck(HATCH, 83, 128, -23, 23, high + 1)
        if level == 3 and not spy:
            body.box(-137, 79, -22, 22, high, high + 8, STEEL, VENT)
    return body, team


def amphibious(level: int, wreck: bool = False, *, atlas: str = ATLAS) -> tuple[Part, Part]:
    body, team = Part("EDSCRAP" if wreck else atlas), marks()
    metal = STEEL if atlas != ATLAS else PLATE
    top = [(-373, -195, 203), (616, -195, 203), (616, 195, 203), (-373, 195, 203)]
    if level == 2:
        top = rect(-373, 616, 196, 209)
    if wreck:
        top[0] = (-355, -181, 188)
        top[2] = (556, 144, 161)
    body.loft(
        rect(-373, 440, 196 if level == 2 else 195, 61),
        top,
        [PAINT, STEEL, PAINT, PLATE if not wreck else DARK],
        PAINT,
        DARK,
    )
    for s in (-1, 1):
        belt(body, s, 135, 269, [(-350, 88), (-291, 0), (210, 0), (267, 88)])
        for x in range(-262, 211, 78):
            body.disc(WHEEL, (x, 265 * s, 44), 34, 1, s, 8)
        body.box(-350, 271, 187 * s, 279 * s, 79, 145, PLATE, DARK)
        for x in range(-348, 252, 120):
            body.face(
                metal, [(x, s * 280, 83), (x + 118, s * 280, 83), (x + 118, s * 280, 144), (x, s * 280, 144)], (0, s, 0)
            )
        if not wreck:
            # Flush triangular return from the outside of the track to the bow.
            start, end = (270, 279 * s, 76), (416, 195 * s, 76)
            body.face(metal, [start, end, (416, 195 * s, 151), (270, 279 * s, 151)], (1, s, 0))
            body.face(
                PAINT, [(270, 195 * s, 151), (270, 279 * s, 151), (416, 195 * s, 151)], (0, 0, 1), [(0, 0), (0, 1), (1, 0)]
            )
            body.face(DARK, [start, end, (270, 195 * s, 76)], (0, 0, -1), [(0, 1), (1, 0), (0, 0)])
        else:
            body.box(267, 387, 187 * s, 259 * s, 79, 145, BLADE, STEEL)
        if level == 2:
            body.box(-347, 271, 195 * s, 279 * s, 143, 150, STEEL, PAINT)
            team.deck(0, -346, 273, 196 * s, 279 * s, 151)
            team.face(0, [(-352, 198 * s, 150), (-162, 198 * s, 150), (-162, 198 * s, 203), (-352, 198 * s, 203)], (0, s, 0))
            rod(body, (-352, 159 * s, 142), (-410, 159 * s, 218), 16, STEEL, 13, 8, DARK)
            for x in (-325, -183, -41, 101, 243, 385):
                body.face(
                    metal,
                    [(x, 197 * s, 155), (x + 134, 197 * s, 155), (x + 134, 197 * s, 205), (x, 197 * s, 205)],
                    (0, s, 0),
                )
            body.deck(RIBS, -344, -201, 16 * s, 149 * s, 210)
            body.deck(PLATE, -191, -83, 23 * s, 143 * s, 210)
            body.deck(metal, 207, 359, 12 * s, 129 * s, 210)
            body.deck(metal, 378, 469, 9 * s, 120 * s, 210)
            body.deck(metal, 479, 571, 9 * s, 120 * s, 210)
            rod(body, (-349, s * 168, 211), (593, s * 168, 211), 4, STEEL, sides=6, cap=DARK)
        elif not wreck:
            team.deck(0, -348, 276, 192 * s, 278 * s, 146)
            team.face(0, [(-351, 196 * s, 146), (-162, 196 * s, 146), (-162, 196 * s, 203), (-351, 196 * s, 203)], (0, s, 0))
            rod(body, (-352, 146 * s, 136), (-414, 146 * s, 218), 14, STEEL, 12, 8, DARK)
            # Pair the service covers at the stern. Keep the centre of the
            # weapon seat clear and continue the narrow rails to the prow.
            body.deck(BIN, -345, -214, 11 * s, 114 * s, 204)
            body.deck(RIBS, -209, -122, 11 * s, 114 * s, 204)
            body.deck(PLATE, -345, -124, 119 * s, 170 * s, 204)
            body.deck(PLATE, -113, 165, 112 * s, 170 * s, 204)
            body.deck(STEEL, -105, 153, 127 * s, 135 * s, 205)
            body.deck(PLATE, 107, 165, 6 * s, 105 * s, 204)
            body.face(
                PLATE, [(-160, s * 196, 148), (245, s * 196, 148), (245, s * 196, 201), (-160, s * 196, 201)], (0, s, 0)
            )
            for x in (-111, 66, 239, 455):
                body.face(
                    STEEL,
                    [(x, s * 197, 152), (x + 17, s * 197, 152), (x + 33, s * 197, 199), (x + 16, s * 197, 199)],
                    (0, s, 0),
                )
            rod(body, (-351, s * 179, 204), (599, s * 179, 204), 5, STEEL, sides=6, cap=DARK, start_cap=DARK)
            body.deck(DOOR, 171, 281, 9 * s, 115 * s, 204)
            body.deck(PLATE, 287, 371, 9 * s, 115 * s, 204)
            body.deck(PLATE, 171, 371, 118 * s, 170 * s, 204)
            body.deck(RIBS, 380, 562, 9 * s, 170 * s, 204)
    if wreck:
        body.face(PLATE, [(-333, -142, 194), (-109, -114, 221), (-134, 113, 236), (-336, 139, 207)], (0, 0, 1))
        body.face(RIBS, [(156, -149, 191), (473, -140, 175), (548, 96, 209), (173, 103, 226)], (0, 0, 1))
        rod(body, (-340, 163, 187), (145, 116, 205), 9, STEEL, 5, 6, DARK)
    if level == 2:
        # The shallow belly rides just above the inner edges of the tracks.
        body.box(-292, 237, -152, 152, 39, 64, DARK, PAINT)
        bearing(body, 3, 0, 209, 216, 86)
        body.box(382, 464, -105, -23, 209, 214, PLATE, HATCH)
    elif not wreck:
        deck_socket(body, 3, 0, 203, 216, 103, (-373, 616, -195, 195), shallow=True)
        body.box(393, 477, -124, -40, 204, 208, STEEL, HATCH)
    return body, team


def observer() -> tuple[Part, ...]:
    body, team = Part("EDWORN"), marks()
    casing(body, (-352, 322, 167, 54), (-352, 399, 167, 163), PLATE, PAINT)
    casing(body, (98, 399, 196, 161), (134, 367, 177, 222), PLATE, PAINT)
    for sign in (-1, 1):
        medium_tracks(body, sign, 272)
        body.box(-332, 307, 161 * sign, 275 * sign, 115, 128, DARK, PLATE)
        for x in (-315, -192, -69, 54, 177):
            body.deck(PLATE, x, x + 116, 170 * sign, 267 * sign, 129)
        body.deck(RIBS, -326, -190, 9 * sign, 110 * sign, 164)
        body.deck(DOOR, -180, -89, 9 * sign, 100 * sign, 164)
        team.deck(0, -352, 97, 119 * sign, 167 * sign, 165)
        team.face(
            0, [(-353, 168 * sign, 60), (98, 168 * sign, 60), (98, 168 * sign, 163), (-353, 168 * sign, 163)], (0, sign, 0)
        )
        for x in (151, 260):
            body.face(
                MESH,
                [(x, 189 * sign, 186), (x + 85, 189 * sign, 186), (x + 85, 183 * sign, 207), (x, 183 * sign, 207)],
                (0, sign, 1),
                GLASS,
            )
        body.face(
            MESH,
            [(388, sign * 23, 186), (388, sign * 139, 186), (377, sign * 139, 207), (377, sign * 23, 207)],
            (1, 0, 1),
            GLASS,
        )
    body.deck(DOOR, 171, 253, 57, 139, 223)
    body.deck(PLATE, 260, 349, 55, 142, 223)
    deck_socket(body, 0, 0, 163, 175, 76, (-352, 399, -167, 167), shallow=True)
    return body, radar(), team


def parts(name: str, *, atlas: str = ATLAS) -> tuple[Part, ...]:
    if name.startswith("EDUMW"):
        return wheeled_carrier(int(name[-1]), atlas)
    if name.startswith("EDUHW"):
        return amphibious(int(name[-1]), atlas="EDHEAVY" if name == "EDUHW1" else atlas)
    if name == "EDUOH1":
        return observer()
    if name == "NEXEDUMW":
        return (carrier(1, True)[0],)
    if name == "NEXEDUHW":
        return (amphibious(1, True)[0],)
    if name in ("EDUBT1", "EDUBT2"):
        return tractor(int(name[-1]))
    if name == "NEXEDUBT":
        return (tractor(1, True)[0],)
    if name in ("EDUBU1", "NEXEDUBU"):
        return builder_wreck() if name == "NEXEDUBU" else builder()
    if name in ("EDUMI1", "EDUMI2", "NEXEDUMI"):
        return miner(name.endswith("2"), name.startswith("NEX"))
    if name == "EDUSPY":
        return spy()
    if name == "EDUSTEALTH":
        return stealth()
    raise ValueError(name)


INDUSTRY = ("EDUBT1", "EDUBT2", "EDUBU1", "EDUMI1", "EDUMI2", "EDUSPY", "EDUSTEALTH", "NEXEDUBT", "NEXEDUBU", "NEXEDUMI")


def crawler(body: Part, x: int, span: int, width: int, height: int, count: int) -> None:
    for s in (-1, 1):
        end = x + span
        belt(body, s, width - 100, width, [(x - 58, height), (x, 0), (end, 0), (end + 58, height)])
        for i in range(count):
            r = height / 2 - 10
            cx = x + r + (span - 2 * r) * i / (count - 1)
            body.disc(DRIVE if i in (0, count - 1) else WHEEL, (cx, (width - 4) * s, height / 2), r, 1, s, 8)


def tractor_panels(body: Part, top: int) -> None:
    # Armoured shutters with narrow inset glazing. The three adjacent
    # ribs follow the rake of the cab, independently of the lower bow.
    body.face(MESH, [(-91, -245, 207), (-91, -107, 207), (-114, -107, 265), (-114, -245, 265)], (1, 0, 1))
    for y in (-84, -57, -30):
        body.face(STEEL, [(-92, y, 211), (-92, y + 14, 211), (-112, y + 24, 260), (-112, y + 10, 260)], (1, 0, 1))
    body.face(MESH, [(-381, -285, 217), (-207, -285, 217), (-207, -266, 268), (-381, -266, 268)], (0, -1, 1))
    body.face(RIBS, [(-455, -207, 207), (-455, -48, 207), (-433, -48, 265), (-433, -207, 265)], (-1, 0, 1))
    body.face(VENT, [(438, -47, 68), (438, 47, 68), (394, 47, 143), (394, -47, 143)], (1, 0, 1))
    for side in (-1, 1):
        body.face(
            MESH, [(419, 66 * side, 103), (419, 252 * side, 103), (384, 252 * side, 163), (384, 66 * side, 163)], (1, 0, 1)
        )
        for x, end, tile in [(-420, -259, DOOR), (-113, 31, PLATE), (210, 369, MESH)]:
            body.face(
                tile,
                [(x, 296 * side, 91), (end, 296 * side, 91), (end, 296 * side, 166), (x, 296 * side, 166)],
                (0, side, 0),
            )
        for x in (80, 121, 162):
            body.face(
                STEEL,
                [(x, 297 * side, 99), (x + 20, 297 * side, 99), (x - 7, 297 * side, 161), (x - 27, 297 * side, 161)],
                (0, side, 0),
            )
        # Two short exhaust banks and the end fittings flank the tow point.
        body.box(-471, -459, 72 * side, 205 * side, 89, 152, PLATE, STEEL)
        body.face(
            VENT,
            [(-472, 84 * side, 98), (-472, 193 * side, 98), (-472, 193 * side, 142), (-472, 84 * side, 142)],
            (-1, 0, 0),
        )
        body.box(-476, -456, 229 * side, 269 * side, 96, 158, STEEL, PLATE)
    body.box(-476, -458, -59, 59, 136, 175, STEEL, PLATE)
    body.box(-480, -452, -28, 28, 79, 110, DARK, STEEL)
    # Raised service panels trace the same dogleg around the gun socket.
    body.box(-88, 22, -140, -15, 181, 190, STEEL, PLATE)
    body.deck(DOOR, -84, 18, -136, -19, 191)
    body.box(38, 298, -155, -45, 182, 187, STEEL, PAINT)
    body.deck(RIBS, 47, 140, -147, -52, 188)
    body.deck(BIN, 151, 289, -147, -52, 188)
    body.box(58, 283, -23, 0, 182, 191, STEEL, PLATE)
    body.box(286, 333, -53, 216, 182, 189, PLATE, RIBS)
    body.box(-429, -363, 17, 245, 182, 199, STEEL, PLATE)
    body.box(-363, 347, 252, 278, 183, 196, STEEL, PLATE)
    for x0 in (35, 171, 261):
        body.box(x0, x0 + 76, 224, 285, 183, 203, STEEL, PLATE)
    body.deck(RIBS, -411, -154, -237, -175, top + 1)
    body.deck(PLATE, -411, -154, -172, -92, top + 1)


def tractor(level: int, wreck: bool = False) -> tuple[Part, Part]:
    body, team = Part("EDSCRAP" if wreck else "EDHEAVY"), marks()
    crawler(body, -349, 635, 284, 72, 8)
    casing(body, (-461, 438, 295, 66), (-461, 369, 295, 183), PLATE, PAINT)
    # A raised rear housing on the left half of the broad chassis.
    top = 244 if wreck else 286
    casing(body, (-461, -83, 157, 182), (-422, -124, 119, top), PAINT, PLATE, -138)
    if wreck:
        body.deck(DOOR, -380, -284, -199, -103, top + 1)
        for y in (-246, -117):
            body.face(MESH, [(-91, y, 208), (-91, y + 90, 208), (-111, y + 90, 253), (-111, y, 253)], (1, 0, 1), GLASS)
        body.face(MESH, [(-392, -289, 204), (-176, -289, 204), (-176, -275, 241), (-392, -275, 241)], (0, -1, 1), GLASS)
    else:
        tractor_panels(body, top)
    for side in (-1, 1):
        if wreck:
            body.face(
                MESH,
                [(421, 54 * side, 98), (421, 255 * side, 98), (391, 255 * side, 149), (391, 54 * side, 149)],
                (1, 0, 1),
                GLASS,
            )
            for x in (-435, -226, -17, 192):
                body.face(
                    RIBS,
                    [(x, 296 * side, 80), (x + 180, 296 * side, 80), (x + 180, 296 * side, 160), (x, 296 * side, 160)],
                    (0, side, 0),
                )
        if side == 1 or level == 2:
            casing(body, (-335, 223, 13, 51), (-279, 164, 12, 223), BLADE, STEEL, 328 * side)
            body.box(-202, 119, 287 * side, 329 * side, 117, 144, STEEL, PLATE)
            if not wreck:
                team.face(
                    0,
                    [(227, 343 * side, 74), (416, 343 * side, 74), (387, 343 * side, 108), (210, 343 * side, 108)],
                    (0, side, 0),
                )
                body.box(208, 418, 291 * side, 342 * side, 72, 109, DARK, PLATE)
    body.deck(BIN, -423, -245, 71, 245, 184)
    body.deck(RIBS, -240, -107, 62, 245, 184)
    if wreck:
        body.deck(DOOR, -61, 53, -132, -18, 184)
        body.face(BLADE, [(-365, 480, 2), (164, 669, 8), (95, 786, 22), (-398, 620, 66)], (0, 0, 1))
        body.box(-165, 64, -333, -289, 6, 79, DARK, STEEL)
    else:
        team.deck(0, 9, 344, -276, -188, 185)
        x, y, z = (166, 177, 188) if level == 1 else (148, 115, 195)
        deck_socket(body, x, y, 183, z, 81, (-461, 369, -295, 295), shallow=level == 2)
    return body, team


def builder(atlas: str = ATLAS) -> tuple[Part, ...]:
    """EDUBU1. The arm tips carry a rotating pair of opposed digging blades."""
    body, arms, head, slide = (Part(atlas) for _ in range(4))
    team = marks()
    crawler(body, -321, 664, 318, 82, 7)
    body.loft(
        rect(-408, 433, 323, 73),
        [(-414, -337, 96), (439, -381, 96), (439, 381, 96), (-414, 337, 96)],
        [STEEL, STEEL, STEEL, STEEL],
        PAINT,
        DARK,
    )

    # Side elevation of a solid plate, extruded transversely. The outline
    # runs anticlockwise in x,z and the materials follow the four edges.
    def plate(part: Part, outline: list[tuple[float, float]], y: float, half: float, side: int, edges: list[int]) -> None:
        left = [(x, y - half, z) for x, z in outline]
        right = [(x, y + half, z) for x, z in outline]
        part.face(side, left, (0, -1, 0))
        part.face(side, right, (0, 1, 0))
        for i, (x, z) in enumerate(outline):
            j = (i + 1) % 4
            nx, nz = outline[j]
            part.face(edges[i], [left[i], right[i], right[j], left[j]], (nz - z, 0, x - nx))

    # Set the scoop behind the cutting edge. The lift arms run outside it.
    plate(body, [(-16, 96), (428, 96), (292, 233), (113, 197)], 0, 230, PLATE, [DARK, RIBS, PLATE, PAINT])
    waist = rect(-419, 131, 207, 178)
    body.loft(rect(-403, 180, 221, 96), waist, [PAINT, PLATE, PAINT, DARK], None)
    roof = [(-449, -180, 339), (34, -65, 339), (34, 65, 339), (-449, 180, 339)]
    body.face(PAINT, roof, (0, 0, 1))
    body.face(DARK, [waist[0], waist[3], roof[3], roof[0]], (-1, 0, 0))

    # Three windows wrap around the upper cab. Build the surrounding armour
    # up to the frames, including the long sloping wall behind each window.
    def panel(a: Vec, b: Vec, c: Vec, d: Vec, out: Vec, side: bool) -> None:
        def at(u: float, v: float) -> Vec:
            def coord(i: int) -> float:
                return (1 - v) * (a[i] * (1 - u) + b[i] * u) + v * (d[i] * (1 - u) + c[i] * u)

            return coord(0), coord(1), coord(2)

        def fill(tile: int, u: float, w: float, low: float, high: float) -> None:
            body.face(tile, [at(u, low), at(w, low), at(w, high), at(u, high)], out)

        left, right = (0.78, 0.97) if side else (0.14, 0.86)
        if side:
            for tile, u, v in [(BIN, 0, 0.25), (PLATE, 0.25, 0.52), (DOOR, 0.52, 0.72)]:
                fill(tile, u, v, 0, 0.53)
                fill(PLATE, u, v, 0.53, 1)
            fill(STEEL, 0.72, 0.735, 0, 1)
        fill(PLATE, 0.735 if side else 0, left, 0, 1)
        fill(PLATE, right, 1, 0, 1)
        fill(PAINT, left, right, 0, 0.56)
        fill(STEEL, left, right, 0.56, 0.63)
        fill(DARK, left, right, 0.63, 0.83)
        fill(STEEL, left, right, 0.83, 0.89)
        fill(PLATE, left, right, 0.89, 1)

    panel(waist[1], waist[2], roof[2], roof[1], (1, 0, 1), False)
    panel(waist[0], waist[1], roof[1], roof[0], (0, -1, 1), True)
    panel(waist[3], waist[2], roof[2], roof[3], (0, 1, 1), True)
    # Overhanging engine cowl and two short stacks behind the roof marking.
    casing(body, (-454, -319, 149, 335), (-507, -358, 124, 397), PLATE, PAINT)
    team.face(0, [(-317, -146, 340), (33, -61, 340), (33, 61, 340), (-317, 146, 340)], (0, 0, 1))

    # The rotating node's local blade radius is inclined about 15.5 degrees.
    def radial(r: float, h: float) -> tuple[float, float]:
        return 0.964 * r - 0.267 * h, 0.267 * r + 0.964 * h

    for s in (-1, 1):
        casing(body, (-435, -391, 21, 380), (-427, -399, 15, 452), STEEL, DARK, 110 * s)
        body.deck(PLATE, -386, -281, 243 * s, 321 * s, 97)
        body.deck(RIBS, -268, -101, 246 * s, 324 * s, 97)
        body.deck(PLATE, -90, 93, 247 * s, 326 * s, 97)

        # Keep the stripe on the planar sill below the sloping side armour.
        team.face(0, [(-397, 213 * s, 153), (-83, 213 * s, 153), (-83, 210 * s, 169), (-397, 210 * s, 169)], (0, s, 1))
        for x in (-395, -247, -99):
            body.face(
                PLATE, [(x, 221 * s, 106), (x + 144, 221 * s, 106), (x + 144, 214 * s, 145), (x, 214 * s, 145)], (0, s, 1)
            )

        # The root and distal pins sit on opposite ends of each boom.
        # Keep the centre of the head open, including while the blades spin.
        rod(body, (261, 218 * s, 167), (261, 303 * s, 167), 43, STEEL, 39, 10, DRIVE)
        centre = 257.55 + s * 275
        plate(arms, [(-642, 226), (-11, -35), (9, 23), (-616, 267)], centre, 14, PLATE, [DARK, STEEL, PAINT, STEEL])
        rod(arms, (-615, 257.55 + s * 232, 243), (-615, centre + s * 19, 243), 23, STEEL, 22, 8, DARK, start_cap=STEEL)

        # Both side straps turn with the blades, independently of the lift.
        plate(
            head,
            [radial(-267, -19), radial(267, -19), radial(267, 19), radial(-267, 19)],
            s * 241,
            6,
            STEEL,
            [DARK, STEEL, DARK, STEEL],
        )
        plate(
            head,
            [radial(r * s, h * s) for r, h in [(258, -138), (272, -138), (272, 159), (258, 159)]],
            0,
            238,
            STEEL,
            [STEEL, BLADE, STEEL, BLADE],
        )
        plate(
            head,
            [radial(r * s, h * s) for r, h in [(251, 148), (276, 148), (276, 164), (251, 164)]],
            0,
            239,
            DARK,
            [DARK, STEEL, STEEL, STEEL],
        )

    # The wedge starts extending before the head is clear. Leave room
    # for the trailing cutting edge on frames 104–106.
    plate(slide, [(-302, -73), (224, 40), (224, 49), (-302, 49)], 0, 106, STEEL, [DARK, DARK, STEEL, PLATE])
    slide.face(STEEL, [(-303, -82, -49), (-303, 82, -49), (-303, 82, 39), (-303, -82, 39)], (-1, 0, 0))
    return body, arms, head, slide, team


def builder_wreck() -> tuple[Part, ...]:
    p = Part("EDSCRAP")
    crawler(p, -354, 625, 295, 100, 7)
    casing(p, (-451, 375, 303, 84), (-431, 311, 272, 146), PLATE, RIBS)
    casing(p, (-499, -18, 205, 138), (-416, -63, 147, 256), PAINT, VENT)
    casing(p, (381, 445, 380, 12), (237, 276, 361, 173), BLADE, STEEL)
    for s in (-1, 1):
        p.box(-292, 298, 221 * s, 281 * s, 139, 172, STEEL, PLATE)
        rod(p, (252, 189 * s, 166), (252, 293 * s, 166), 54, DARK, 49, 10, DRIVE)
    for s in (-1, 1):
        rod(p, (253, 246 * s, 153), (-702, 486 * s, 14), 33, STEEL, 23, 6, STEEL)
        p.face(BLADE, [(-955, 624 * s, 7), (-484, 527 * s, 19), (-304, 816 * s, 12), (-897, 869 * s, 45)], (0, 0, 1))
    # Folded side straps stay with the fallen blades. The loose slide is a wedge.
    for sy in (-1, 1):
        rod(p, (-703, 486 * sy, 14), (-371, 812 * sy, 44), 15, DARK, 11, 6, STEEL, start_cap=DARK)
        rod(p, (-703, 486 * sy, 14), (-968, 619 * sy, 33), 16, STEEL, 11, 6, DARK, start_cap=STEEL)
        p.loft(rect(-926, -312, 8, 6, 829 * sy), rect(-883, -353, 7, 86, 853 * sy), [BLADE, STEEL, PLATE, DARK], STEEL, DARK)
    p.loft(rect(-928, -791, 107, 8), rect(-940, -448, 106, 106), [STEEL, PLATE, DARK, RIBS], STEEL, DARK)
    casing(p, (-431, -286, 122, 233), (-471, -337, 93, 346), PLATE, PAINT)
    return (p,)


def miner(twin: bool, wreck: bool = False) -> tuple[Part, ...]:
    p, t = Part("EDSCRAP" if wreck else "EDHEAVY"), marks()
    crawler(p, -204, 443, 204, 73, 6)
    casing(p, (-304, 291, 147, 57), (-304, 257, 112, 188 if not wreck else 158), PAINT, PLATE)
    for s in (-1, 1):
        for x in range(-302, 317, 104):
            p.box(x, x + 102, 116 * s, 215 * s, 83, 120, STEEL, PLATE)
        p.deck(RIBS, 71, 224, 9 * s, 102 * s, 189 if not wreck else 159)
        p.deck(DOOR, -263, -167, 7 * s, 103 * s, 189 if not wreck else 159)
        casing(p, (-446, -240, 47, 119), (-418, -301, 36, 199), STEEL, PLATE, 86 * s)
    # Two distinct slopes lead down to the black detector aperture.
    p.loft(rect(257, 445, 76, 66), rect(248, 382, 73, 148), [PLATE, STEEL, PLATE, DARK], None, DARK)
    for s in (-1, 1):
        p.face(PLATE, [(254, 158 * s, 28), (446, 72 * s, 78), (382, 72 * s, 148), (257, 112 * s, 188)], (0, s, 0))
        p.face(PAINT, [(254, 158 * s, 28), (446, 72 * s, 78), (446, 0, 78), (254, 0, 28)], (0, 0, -1))
    if wreck:
        rod(p, (-326, 87, 142), (-630, 191, 23), 57, STEEL, 22, 8, DARK)
        return (p,)
    t.face(0, [(257, -112, 189), (382, -72, 149), (382, 72, 149), (257, 112, 189)], (1, 0, 1))
    # A metal shield and narrow sight interrupt the team-coloured slope.
    p.face(STEEL, [(382, -72, 149), (447, -72, 78), (447, 72, 78), (382, 72, 149)], (1, 0, 1))
    p.face(RIBS, [(428, -62, 101), (445, -62, 82), (445, 62, 82), (428, 62, 101)], (1, 0, 1))
    for s in (-1, 1):
        p.deck(STEEL, -285, 238, 104 * s, 111 * s, 190)
        p.deck(PLATE, -130, 53, 84 * s, 101 * s, 190)
        p.face(RIBS, [(-411, 128 * s, 143), (-299, 128 * s, 143), (-319, 123 * s, 186), (-403, 123 * s, 186)], (0, s, 0))
        for x, tile in [(-277, PLATE), (-146, BIN), (-15, PLATE), (116, MESH)]:
            p.face(tile, [(x, s * 132, 121), (x + 125, s * 132, 121), (x + 125, s * 115, 185), (x, s * 115, 185)], (0, s, 0))
        for x in range(-300, 300, 104):
            p.face(PLATE, [(x, s * 216, 85), (x + 98, s * 216, 85), (x + 98, s * 216, 117), (x, s * 216, 117)], (0, s, 0))
    p.face(MESH, [(423, -60, 107), (423, 60, 107), (402, 60, 131), (402, -60, 131)], (1, 0, 1), GLASS)
    deck_socket(p, -40, 0, 188, 201, 75, (-304, 257, -112, 112), shallow=True)
    heads = []
    for _ in range(2 if twin else 1):
        q = Part("EDHEAVY")
        # The single cutter rig is offset in y. The boom swings around
        # that axis, so a local correction holds through the whole stroke.
        if not twin:
            q.origin = (0, -35, 0)
        # Common octagonal rings keep the back of each tooth closed. Only
        # the two ends of the entire spindle need caps.
        rod(q, (66, 0, 0), (-53, 0, 0), 39, RIBS, 42, 8, start_cap=DARK)
        for x in (-53, -79, -105):
            rod(q, (x, 0, 0), (x - 24, 0, 0), 42, STEEL, 30, 8)
            if x != -105:
                rod(q, (x - 24, 0, 0), (x - 26, 0, 0), 30, DARK, 42, 8)
        rod(q, (-129, 0, 0), (-161, 0, 0), 30, DARK, 5, 8, STEEL)
        heads.append(q)
    effect = Part("EDLaser", 1)
    for s in (-1, 1):
        effect.face(0, [(-21, 0, 0), (448, 0, -51), (448, 0, -64), (-21, 0, -8)], (0, s, 0))
    return p, *heads, effect, t


def spy() -> tuple[Part, ...]:
    body, team = wheeled_carrier(3)
    casing(body, (-281, -101, 99, 270), (-255, -120, 69, 338), PLATE, RIBS, 20)
    for x, y, z in [(-87, -82, 588), (-21, -154, 534)]:
        rod(body, (x, y, 178), (x, y, z), 5, DARK, 2, 6, STEEL)
    casing(body, (-258, 68, 38, 144), (-212, 48, 29, 245), PLATE, STEEL, 161)
    body.box(-276, 9, -205, -154, 153, 203, STEEL, RIBS)
    for s in (-1, 1):
        rod(body, (301, s * 113, 126), (355, s * 118, 117), 12, STEEL, 6, 6, DARK)
    # The offset probe projects past the hull on one side of the nose.
    casing(body, (215, 376, 24, 125), (236, 367, 32, 163), STEEL, PLATE, 162)
    body.loft(rect(351, 419, 35, 109, 162), rect(342, 370, 35, 151, 162), [PLATE, STEEL, PLATE, DARK], RIBS, DARK)
    body.face(DARK, [(413, 137, 117), (413, 187, 117), (384, 187, 142), (384, 137, 142)], (1, 0, 1))
    spindle = Part(ATLAS)
    rod(spindle, (0, 0, -1), (0, 0, 54), 9, STEEL, cap=DARK)
    screen = Part(ATLAS)
    for s in (-1, 1):
        screen.face(MESH, [(3, -94, 23), (3, 94, 23), (28, 94, 80), (28, -94, 80)], (s, 0, -s * 0.4))
    return body, spindle, screen, radar(), team


def shadow_rim() -> Part:
    """Seat the remastered UCS shadow tower crown on the sloping ED glacis."""
    path = Path(__file__).resolve().parents[1] / "art/models/meshes/UCSBSH.msh"
    tower = msh.parse(path.read_bytes(), str(path)).nodes[0]
    rim = Part("UCSBSHN", 1, inset=0)
    # The flared octagonal rim is below the aerial, above the tower shaft.
    # Keep its UVs, rotating the axis onto the normal of the front armour.
    for i, j, k, _ in tower.faces():
        tri = [tower.vertex(t) for t in (i, j, k)]
        if not 1.25 < max(v.position[2] for v in tri) < 1.33:
            continue
        vertices = []
        for v in tri:
            x, y, h = v.position
            z = h - 1.316
            vertices.append((169 + 210 * (0.8 * x + 0.6 * z), 210 * y, 248 + 210 * (0.8 * z - 0.6 * x)))
        nx, ny, nz = tri[0].normal
        rim.face(0, vertices, (0.8 * nx + 0.6 * nz, ny, 0.8 * nz - 0.6 * nx), [v.uv for v in tri])
    return rim


def stealth() -> tuple[Part, ...]:
    p = Part("EDTRACK")
    crawler(p, -244, 464, 171, 83, 7)

    # Continuous folded armour. Each level uses the same side stations
    # so the sponsons return into the rear bulkhead without an open seam.
    def band(stations: list[tuple[int, int, int]]) -> list[Vec]:
        return [(x, -y, z) for x, y, z in stations] + list(reversed(stations))

    bottom = band([(-299, 141, 38), (-92, 168, 38), (82, 168, 38), (277, 141, 38)])
    sill = band([(-296, 172, 87), (-92, 224, 87), (82, 224, 87), (297, 173, 87)])
    crease = band([(-360, 174, 252), (-92, 204, 200), (82, 225, 162), (312, 141, 136)])
    roof = band([(-296, 140, 285), (-92, 140, 285), (82, 140, 285), (281, 129, 157)])
    p.loft(bottom, sill, [STEEL] * 8, None, DARK)
    p.loft(sill, crease, [PLATE, PAINT, PLATE, STEEL, PLATE, PAINT, PLATE, STEEL], None)
    p.loft(crease, roof, [PAINT, PLATE, PAINT, PLATE, PAINT, PLATE, PAINT, PLATE], None)
    p.deck(PAINT, -296, 82, -140, 140, 285)
    p.face(PLATE, [roof[2], roof[3], roof[4], roof[5]], (1, 0, 1))
    for side in (-1, 1):
        p.deck(PLATE, -264, -67, side * 15, side * 113, 286)
        p.deck(RIBS, -59, 48, side * 18, side * 113, 286)
        rod(p, (-354, side * 175, 249), (78, side * 225, 163), 5, STEEL, cap=DARK, start_cap=DARK)
    p.face(DARK, [(299, -82, 147), (299, 82, 147), (270, 82, 167), (270, -82, 167)], (1, 0, 1))
    dome = Part("UCSSH", 1)
    rod(dome, (159, 0, 232), (182, 0, 266), 71, 0, 58, 12, 0, start_cap=0)
    rod(dome, (182, 0, 266), (194, 0, 282), 58, 0, 23, 12, 0)
    return p, dome, shadow_rim()


def wheeled_carrier(level: int, atlas: str = ATLAS) -> tuple[Part, Part]:
    """EDUMW. Arch returns join the sloped side armour to the recessed tub."""
    p, t = Part(atlas), marks()
    short = level == 1
    axles = (-233, 156) if short else (-241, -38, 163)
    opening = (
        ((-73, 40), (-73, 77), (-52, 116), (-28, 134), (28, 134), (52, 116), (73, 77), (73, 40))
        if level == 3
        else ((-73, 40), (-73, 88), (-32, 134), (32, 134), (73, 88), (73, 40))
    )
    stern, rear, nose, prow, bow = (-306, -344, 244, 234, 382) if short else (-316, -355, 252, 241, 394)
    sill, beltline, roof, half, chin = (129, 151, 263, 183, 62) if short else (133, 156, 271, 189, 64)
    waist: list[Vec] = [
        (rear, -half, beltline),
        (prow, -half, beltline),
        (bow, -chin, beltline),
        (bow, chin, beltline),
        (prow, half, beltline),
        (rear, half, beltline),
    ]
    top: list[Vec] = [
        (-bow, -99, roof),
        (nose - 21, -99, roof),
        (nose, -83, roof),
        (nose, 83, roof),
        (nose - 21, 99, roof),
        (-bow, 99, roof),
    ]
    p.loft(waist, top, [PAINT, PLATE, PAINT, PLATE, PAINT, PLATE], PAINT)
    casing(p, (stern, nose - 3, 101, 40), (rear, prow - 23, 121, beltline), DARK, PAINT)
    casing(p, (stern, stern + 8, sill + 1, 40), (rear, rear + 9, half, beltline), STEEL, PLATE)
    # The forward plate ends at the break in the prow, leaving the front
    # wheels exposed below the corners.
    p.face(STEEL, [(nose, -sill, 40), (nose, sill, 40), (bow, chin, beltline), (bow, -chin, beltline)], (1, 0, -1))
    for s in (-1, 1):

        def recess(x: float, z: float, sign: int = s) -> Vec:
            return x, sign * (sill + (z - 40) * (half - sill) / (beltline - 40)), z

        def side(x: float, z: float, sign: int = s) -> Vec:
            return x, sign * (half + 2 - (z - beltline) * (half - 99) / (roof - beltline)), z

        p.face(
            PAINT,
            [(bow, s * chin, beltline), (prow, s * half, beltline), (nose, s * sill, 40)],
            (1, s, -1),
            [(1, 0), (0, 0), (0, 1)],
        )
        # Cut each well into the lower wall. The tyre lies inside the lip.
        last: Vec = recess(stern, 40)
        for cx in axles:
            arch = [recess(cx + x, z) for x, z in opening]
            a, b = arch[0][0], arch[-1][0]
            left = rear if cx == axles[0] else last[0]
            if last == arch[0]:
                p.face(PAINT, [last, recess(a, beltline), recess(left, beltline)], (0, s, -1), [(1, 1), (1, 0), (0, 0)])
            else:
                p.face(PAINT, [last, arch[0], recess(a, beltline), recess(left, beltline)], (0, s, -1))
                if level < 3:
                    p.face(DARK, [last, arch[0], (a, 101 * s, 40), (last[0], 101 * s, 40)], (0, 0, -1))
            for u, v in zip(arch, arch[1:]):
                x, _, z = u
                nx, _, nz = v
                if nx != x:
                    strip = [u, v, recess(nx, beltline), recess(x, beltline)]
                    uv = None if level == 3 else [((px - a) / (b - a), (beltline - pz) / 72) for px, _, pz in strip]
                    p.face(PLATE, strip, (0, s, -1), uv)
                p.face(DARK, [u, v, (nx, 101 * s, nz), (x, 101 * s, z)], (nz - z, 0, x - nx))
            last = recess(b, 40)
            rod(p, (cx, 92 * s, 63), (cx, 140 * s, 63), 63, DARK, sides=10, cap=WHEEL, start_cap=DARK if level < 3 else None)
            if level == 3:
                p.disc(STEEL, (cx, 141 * s, 63), 17, 1, s, 8)
        p.face(PAINT, [last, recess(nose, 40), recess(prow, beltline), recess(last[0], beltline)], (0, s, -1))
        if level < 3:
            p.face(DARK, [last, recess(nose, 40), (nose, 101 * s, 40), (last[0], 101 * s, 40)], (0, 0, -1))
        if short:
            t.face(0, [side(-181, 198), side(-14, 198), side(-14, 263), side(-181, 263)], (0, s, 1))
            p.face(RIBS, [side(-325, 161), side(-195, 161), side(-195, 252), side(-325, 252)], (0, s, 1))
            p.face(PLATE, [side(3, 161), side(154, 161), side(154, 251), side(3, 251)], (0, s, 1))
        else:
            for x in (-341, -244, -147):
                p.face(
                    STRIPE if atlas != ATLAS else PLATE,
                    [side(x, 161), side(x + 91, 161), side(x + 91, 261), side(x, 261)],
                    (0, s, 1),
                )
            p.face(RIBS, [side(-41, 161), side(183, 161), side(183, 235), side(-41, 235)], (0, s, 1))
            start = -64 if level == 3 else -51
            t.face(0, [side(start, 249), side(207, 249), side(207, 273), side(start, 273)], (0, s, 1))
        if level < 3:
            # A short recessed slot below the shoulder, clear of the team band.
            slot = [(x, y + s, z) for x, y, z in (side(42, 177), side(109, 177), side(109, 204), side(42, 204))]
            p.face(VENT, slot, (0, s, 1))
        p.deck(PLATE, 22, 111, s * 8, s * 88, roof + 1)
        p.deck(DOOR, 129, 219, s * 5, s * 95, roof + 1)
        p.deck(RIBS, -117, 11, s * 8, s * 89, roof + 1)
        if level == 3:
            p.face(MESH, [(301, s * 2, 233), (301, s * 44, 233), (286, s * 44, 246), (286, s * 2, 246)], (1, 0, 1))
        else:
            x0 = nose + 2 + 38 * (bow - nose) / (roof - beltline)
            x1 = nose + 2 + 25 * (bow - nose) / (roof - beltline)
            p.face(
                MESH,
                [(x0, s * 2, roof - 38), (x0, s * 44, roof - 38), (x1, s * 44, roof - 25), (x1, s * 2, roof - 25)],
                (1, 0, 1),
            )
    # Split hinged access ramp across the kink in the stern.
    for a, b, z, h, w in ((stern - 9, rear - 1, 62, beltline, 97), (rear - 1, -bow + 5, beltline, roof - 21, 97)):
        for sign in (-1, 1):
            # One continuous door per side across both planes of the ramp.
            uv = None
            if level < 3 or atlas != ATLAS:
                low, high = (1.0, 0.5) if z == 62 else (0.5, 0.0)
                uv = [(0.0, low), (1.0, low), (1.0, high), (0.0, high)]
            p.face(DOOR, [(a, sign * w, z), (a, 0, z), (b, 0, h), (b, sign * w, h)], (-1, 0, 0), uv)
        for s in (-1, 1):
            rod(p, (a, s * w, z), (b, s * w, h), 5, STEEL, sides=6 if level == 3 else 4)
    rod(p, (stern - 10, -108, 65), (stern - 10, 108, 65), 7, DARK, cap=STEEL, start_cap=STEEL if level < 3 else None)
    if level == 3:
        bearing(p, -229, 0, roof, 277, 63)
    else:
        deck_socket(p, -229, 0, roof, 277, 63, (-bow, nose, -99, 99))
    return p, t
