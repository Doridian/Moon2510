"""ED weapons. Moving parts are drawn in their own recoil or elevation frame."""

from __future__ import annotations

import math
import msh
from unit_geometry import Part, Vec, socket, casing, rect, rod, shell
from unit_ed import PAINT, PLATE, DOOR, DARK, RIBS, HATCH, STEEL, MESH, BIN, guns

RED, PORT, GLASS, PIPES, SILVER = range(8, 13)
ARMS = "EDARMS"
SHARED = (
    "AA1",
    "ART",
    "CH1",
    "CH2",
    "HI1",
    "HI2",
    "HL1",
    "HL2",
    "HL3",
    "MR1",
    "MR2",
    "MR3",
    "SI1",
    "SI2",
    "SL1",
    "SL2",
    "SL3",
    "SR1",
    "SR2",
    "SR3",
)
AIRBORNE = ("AB1", "AB2", "AC1", "AC2", "AMR1", "AMR2", "AN1", "AR1", "AR2")
WEAPONS = (
    *(p + key for p in ("EDC", "EDW") for key in SHARED),
    *("EDW" + key for key in AIRBORNE),
    "EDCCA1",
    "EDCCA2",
    "EDCHC1",
    "EDCHC2",
    "EDWSR1AB",
    "EDWSR2AB",
    "EDWHR",
    "EDWHR1",
    "EDWEQ1",
    "EDWEQ2",
    "EDWMM21",
    "EDWMM31",
    "EDWMM41",
    "EDWMM42",
    "NEXEDW1",
    "NEXEDW2",
    "NEXEDWHI",
    "NEXEDWMR",
    "NEXEDWSI",
)


def muzzles(rig: msh.Mesh, count: int) -> list[Vec]:
    slots = rig.field("slots")
    tips: list[Vec] = []
    for i in range(20, 20 + 5 * count, 5):
        x, y, z = (v * 1000 / msh.FIXED for v in slots[i : i + 3])
        if slots[i] == -32768:
            raise msh.FormatError("missing weapon muzzle")
        tips.append((x, y, z))
    return tips


def foot(p: Part, w: int, h: int, x: int = 0) -> None:
    # The low carriage has a wide skirt. The raised type has an offset neck.
    casing(p, (-w, w, w, 0), (-w + 9, w - 9, w - 9, 7), STEEL, PLATE)
    casing(p, (-w + 6, w - 6, w - 6, 6), (x - 17, x + 15, w * 0.28, h - 5), PAINT, PLATE)
    rod(p, (x, -w * 0.54, h - 3), (x, w * 0.54, h - 3), 10, DARK, cap=PLATE, start_cap=PLATE)


def quad(tips: list[Vec], raised: bool) -> tuple[Part, ...]:
    base, b, axle = Part("EDWORN"), Part("EDTWIN"), Part("EDHEAVY")
    high = 160 if raised else 105
    casing(base, (-148, -32, 54, -6), (-121, -35, 54, high), RIBS, PLATE)
    low = [(-92, -96, 4), (111, -139, 4), (111, 139, 4), (-92, 96, 4)]
    top = [(-57, -96, 129), (67, -139, 144), (67, 139, 144), (-57, 96, 129)]
    base.loft(low, top, [PLATE, PAINT, PLATE, STEEL], PAINT, DARK)
    base.face(PLATE, [(108, -77, 16), (108, 77, 16), (88, 70, 80), (88, -70, 80)], (1, 0, 1))
    for sy in (-1, 1):
        base.face(RIBS, [(-52, sy * 6, 131), (62, sy * 6, 145), (62, sy * 125, 145), (-52, sy * 85, 131)], (0, 0, 1))
        casing(base, (-34, 61, 14, 49), (-29, 42, 11, 113), STEEL, PLATE, sy * 120)
        rod(base, (3, sy * 121, 74), (3, sy * 151, 74), 21, STEEL, 18, 8, PLATE)
        axle.box(-21, 16, 149 * sy, 187 * sy, -13, 58, PLATE, STEEL)
        axle.disc(STEEL, (-3, 188 * sy, 22), 16, 1, sy, 8)
    rod(axle, (-3, -175, 22), (-3, 175, 22), 16, DARK, cap=STEEL, start_cap=STEEL)
    for x, y, z in tips:
        rod(b, (-33, y, z), (x, y, z), 12, 8, 8, 8, 3, start_cap=7)
        rod(b, (x - 67, y, z), (x - 23, y, z), 18, 9, 16, 8, 7, start_cap=7)
        rod(b, (x - 12, y, z), (x, y, z), 10, 10, 10, 8, 3)
    return base, b, axle


def chaingun(p: Part, tips: list[Vec], rear: int) -> None:
    for x, y, z in tips:
        end = x * 0.23
        casing(p, (rear, end, 21, z - 32), (rear + 14, end - 4, 18, z + 21), PLATE, PAINT, y)
        p.deck(PLATE, rear + 24, rear + 60, y - 14, y + 14, z + 22)
        p.box(rear + 54, rear + 78, y - 22, y + 22, z - 29, z + 23, STEEL, RIBS)
        rod(p, (end - 8, y, z), (end + 12, y, z), 16, DARK, 14, 8, STEEL)
        rod(p, (end - 6, y, z), (x - 17, y, z), 14, SILVER, 7, 8)
        rod(p, (x - 19, y, z), (x, y, z), 9, STEEL, 8, 8, PORT)
    pivot = min(v[2] for v in tips) - 12
    span = max(abs(v[1]) for v in tips) + 22
    rod(p, (0, -span, pivot), (0, span, pivot), 13, STEEL, cap=PLATE, start_cap=PLATE)


def laser_mount(base: Part, moving: Part, tips: list[Vec], heavy: bool, raised: bool) -> None:
    count = len(tips)
    if not heavy and raised and count == 1:
        # EDCSL1 has its own approved yoke.
        foot(base, 77, 83, 31)
        w, z = 48, 39
        shell(
            moving,
            [(-161, w * 0.49, z - 13, z + 13), (-74, w * 0.63, z - 26, z + 25), (-22, w * 0.81, z - 30, z + 35)],
            PAINT,
            PLATE,
            STEEL,
        )
        casing(moving, (-35, 33, w, z - 39), (-32, 29, w - 9, z + 37), PLATE, PAINT)
        moving.deck(STEEL, -24, 16, -w * 0.54, w * 0.54, z + 38)
        for side in (-1, 1):
            moving.box(-35, 32, side * (w - 15), side * w, z - 36, z + 41, PLATE, RIBS)
    elif not heavy:
        foot(base, 77 if raised else 55, 83 if raised else 33, 31 if raised else 0)
        w, z = (48, 39) if count == 1 else (127, 35)
        shell(
            moving,
            [(-161, w * 0.35, z - 11, z + 16), (-88, w * 0.50, z - 20, z + 21), (-28, w * 0.71, z - 26, z + 30)],
            PAINT,
            PLATE,
            STEEL,
        )
        # Both the front and the sides converge. Keep the compound rake
        # visible by following it with the armour instead of square cheeks.
        bot = [(-34, -w, z - 41), (32, -w * 0.88, z - 36), (32, w * 0.88, z - 36), (-34, w, z - 41)]
        top = [(-34, -w * 0.75, z + 41), (32, -w * 0.65, z + 36), (32, w * 0.65, z + 36), (-34, w * 0.75, z + 41)]
        moving.loft(bot, top, [PLATE, DARK, PLATE, STEEL], PAINT, DARK)
        for sy in (-1, 1):
            moving.face(
                PLATE,
                [
                    (-32, sy * w, z - 36),
                    (30, sy * (w * 0.88), z - 30),
                    (30, sy * (w * 0.69), z + 30),
                    (-32, sy * (w * 0.79), z + 34),
                ],
                (0, sy, 0.2),
            )
            moving.face(
                RIBS,
                [(-29, sy * 3, z + 42), (25, sy * 3, z + 38), (25, sy * w * 0.56, z + 38), (-29, sy * w * 0.67, z + 42)],
                (0, 0, 1),
            )
    elif count == 1 and not raised:
        # Offset single laser. The rear flare and short right cheek are
        # asymmetric because the entire barrel sits outboard on the left.
        low = [(-242, -132, 5), (-12, -232, 5), (133, -93, 5), (133, 156, 5), (-12, 161, 5), (-242, 49, 5)]
        high = [(-218, -111, 112), (-12, -185, 112), (133, -63, 110), (133, 125, 110), (-12, 113, 112), (-218, 32, 112)]
        base.loft(low, high, [PLATE, STEEL, PLATE, RIBS, PLATE, STEEL], PAINT, DARK)
        base.loft(rect(111, 246, 132, 4, 31), rect(122, 212, 66, 106, 31), [PLATE, RIBS, PLATE, STEEL], PLATE, DARK)
        base.deck(RIBS, -159, -59, -102, 36, 113)
        base.deck(PLATE, -35, 81, -78, 71, 114)
        rod(base, (-18, -164, 70), (34, -164, 70), 28, STEEL, 23, 10, DARK)
    else:
        # Transverse armoured saddle over two tapering fore and aft wedges.
        w = 195 if count == 1 else 233
        rear, front, floor, h = (-178, 130, 3, 182) if raised else (-280, 225, 20, 134)
        low = [(rear, -76, floor), (-59, -154, floor), (-59, 154, floor), (rear, 76, floor)]
        top = [(rear + 24, -64, h - 15), (-59, -129, h - 14), (-59, 129, h - 14), (rear + 24, 64, h - 15)]
        base.loft(low, top, [PLATE, STEEL, PLATE, RIBS], PAINT, DARK)
        base.deck(PLATE, rear + 41, -70, -54, 54, h - 13)
        casing(base, (-60, 83, w, 69 if raised else 20), (-59, 82, w - 56, h), PLATE, PAINT)
        base.loft(
            [(74, -103, floor), (front, -82, floor + 11), (front, 82, floor + 11), (74, 103, floor)],
            [(74, -79, h - 21), (front, -42, h - 37), (front, 42, h - 37), (74, 79, h - 21)],
            [PLATE, RIBS, PLATE, STEEL],
            PAINT,
            DARK,
        )
        for sy in (-1, 1):
            base.deck(PLATE, -49, 67, sy * 8, sy * (w - 69), h + 1)
            base.face(
                PLATE,
                [(85, sy * 5, h - 21), (front - 8, sy * 5, h - 34), (front - 8, sy * 36, h - 34), (85, sy * 65, h - 21)],
                (1, 0, 1),
            )
        for _, y, z in tips:
            rod(
                base,
                (72, y + 10, (115 if raised else 66) + z),
                (88, y + 10, (115 if raised else 66) + z),
                21,
                STEEL,
                18,
                8,
                DARK,
            )
    for x, y, z in tips:
        hot = x * (0.83 if heavy else 0.65)
        r = 16 if count < 4 else 13
        rod(moving, (0, y, z), (hot, y, z), r, STEEL, 10, 8)
        rod(moving, (21, y, z), (46, y, z), r + 4, PLATE, r + 1, 8, SILVER, start_cap=DARK)
        rod(moving, (hot - 14, y, z), (hot, y, z), 12, DARK, cap=SILVER)
        rod(moving, (hot, y, z), (x, y, z), 10, RED, 8, 8, RED)


def ion(base: Part, moving: Part, tip: Vec, heavy: bool, twin: bool, raised: bool, wreck: bool = False) -> None:
    x, y, z = tip
    if heavy:
        # The centre of the emitter sits below a ridge, between two bevelled banks.
        # Both upgrades use the same outer armour. The muzzle slot changes height.
        front = 199 if raised else 323
        if wreck:
            front = 318
        rear = front - 382
        floor = 0 if raised else 46
        crown = 377 if raised else 274
        axis = (218 if raised else 139) if not wreck else 127
        # Keep the aft indicators and the forward cooling ribs on the same
        # ends of the casing when viewed from either side.
        end = front - 54
        low, lip = rect(rear, end, 106, floor), rect(rear, end, 167, axis + 40)
        for i, sy in ((0, -1), (3, 1)):
            j = i - sy
            base.face(0, [low[i], low[j], lip[j], lip[i]], (0, sy, -0.4))
        base.face(11, [low[1], low[2], lip[2], lip[1]], (1, 0, 0))
        base.face(11, [low[3], low[0], lip[0], lip[3]], (-1, 0, 0))
        if raised or wreck:
            base.face(3, low, (0, 0, -1))
        else:
            # Taper the underside into the carrier's existing turntable at
            # local x=0. A second bearing here would sit ahead of the pivot.
            base.loft(rect(-38, 71, 60, 0), low, [14, 14, 14, 14], None, 3)
        base.loft(lip, rect(rear, end, 121, crown - 42), [1, 11, 1, 11], 1)
        socket(base, (end + 0.3, 0, axis), 1, 82, 54, 12, 3, 9, 12)
        for sy in (-1, 1):
            # Slanted banks run outwards from the spine. The ends rise inwards
            # too, preserving the triangular notch down the centre.
            low = [
                (rear + 34, sy * 17, crown - 45),
                (front - 23, sy * 17, crown - 45),
                (front - 23, sy * 156, axis + 41),
                (rear + 34, sy * 156, axis + 41),
            ]
            high = [
                (rear + 79, sy * 60, crown + 8),
                (front - 62, sy * 60, crown + 8),
                (front - 62, sy * 150, crown - 27),
                (rear + 79, sy * 150, crown - 27),
            ]
            if sy < 0:
                low.reverse()
                high.reverse()
            # Reversing the winding swaps the outer wall across the two banks.
            sides = [7, 13, 4, 13] if sy > 0 else [4, 13, 7, 13]
            base.loft(low, high, sides, 2 if sy > 0 else 15, 7)
            casing(
                base,
                (front - 82, front - 25, 22, axis - 57),
                (front - 88, front - 16, 34, axis + 48),
                6,
                1,
                sy * 111,
            )
        casing(base, (rear, front - 39, 22, crown - 49), (rear + 14, front - 57, 14, crown - 7), 7, 10)
        for cy in (-83, 83) if twin else (0,):
            tail = rear - (304 if twin or wreck else 390)
            height = axis + (166 if wreck else 28)
            offset = 76 if wreck else cy
            start = (rear + 18, cy, axis + 22)
            stop = (tail + 100, offset, height)
            rod(moving, start, stop, 51, 8, 49, 10, 3)
            # The broken rod bends upwards and sideways into its counterweight.
            shell(
                moving,
                [
                    (tail, 46, height + 20 if wreck else height - 48, height + (78 if wreck else 5)),
                    (tail + 102, 80, height - 65, height + 63),
                    (tail + 128, 72, height - 64, height + 51),
                ],
                13,
                5,
                7,
                y=offset,
            )
    else:
        foot(base, 77 if raised else 55, 52 if raised else 33, 48 if raised else 0)
        w = 68 if twin else 45
        rear = x - 188
        shell(
            moving,
            [(rear, w - 5, z - 34, z + 33), (rear + 20, w, z - 39, z + 39), (x - 18, w, z - 39, z + 39)],
            PAINT,
            PLATE,
            STEEL,
        )
        rod(moving, (rear, 0, z), (rear - 30, 0, z), 30, STEEL, 7, 8, DARK, start_cap=STEEL)
        for sy in (-1, 1):
            # Recessed blue channel with a rib between its two panes and a
            # smaller return on the rear fairing. Keep the glass inside its bezel.
            for start, length in [(rear + 34, 34), (rear + 78, 46)]:
                moving.box(start, start + length, sy * (w - 3), sy * (w + 3), z - 15, z + 16, STEEL, PLATE)
                for j in range(2):
                    u = start + 4 + j * (length - 6) / 2
                    moving.face(
                        2 if not wreck else DARK,
                        [
                            (u, (w + 4) * sy, z - 10),
                            (u + length / 2 - 5, (w + 4) * sy, z - 10),
                            (u + length / 2 - 5, (w + 4) * sy, z + 11),
                            (u, (w + 4) * sy, z + 11),
                        ],
                        (0, sy, 0),
                        [(0, 0.85), (0.9, 0.85), (0.9, 0.05), (0, 0.05)],
                    )
        for cy in (-29, 29) if twin else (0,):
            socket(moving, (x - 17, cy, z), 1, 26 if twin else 32, 17, STEEL, DARK, DARK if wreck else 11)
        moving.deck(RIBS, rear + 22, rear + 139, -w * 0.54, w * 0.54, z + 40)
        if not wreck:
            rod(moving, (rear - 5, 0, z), (rear - 21, 0, z), 27, 2, 16, 8, STEEL, start_cap=STEEL)
            for cy in (-15, 15):
                moving.deck(2, rear + 35, rear + 71, cy - 5, cy + 5, z + 41)


def pod(p: Part, x: float, y: float, z: float, length: int, w: int, h: int, tubes: list[tuple[float, float]]) -> None:
    """A magazine under two steel bands. Each socket has its own recessed bore."""
    a = x - length + 11
    shell(
        p,
        [
            (a, w, z - h, z + h),
            (x - 8, w, z - h, z + h),
        ],
        PLATE,
        PAINT,
        STEEL,
        y=y,
    )
    for u in (a + length * 0.21, a + length * 0.72):
        casing(p, (u, u + length * 0.068, w + 1, z - h - 1), (u, u + length * 0.068, w + 1, z + h + 1), STEEL, SILVER, y)
    for dy, dz in tubes:
        radius = min(22, h - 7)
        socket(p, (x - 7.8, dy, dz), 1, radius, 7.8, STEEL, DARK, PORT, 6)
        socket(p, (a - 0.2, dy, dz), -1, radius * 0.76, 10.8, SILVER, DARK, PORT, 6)


def short_rockets(tips: list[Vec], level: int, raised: bool, broad: bool) -> tuple[Part, ...]:
    p, b = Part("EDWORN"), Part(ARMS)
    if broad:

        def outline(z: int, k: int) -> list[Vec]:
            return [
                (-192 + k, -134 + k, z),
                (39, -168 + k, z),
                (192 - k, -39, z),
                (192 - k, 39, z),
                (39, 168 - k, z),
                (-192 + k, 134 - k, z),
            ]

        p.loft(outline(6, 0), outline(67, 22), [RIBS, PLATE, STEEL, PLATE, RIBS, BIN], PAINT, DARK)
        rod(p, (0, 0, 0), (0, 0, 9), 59, DARK, cap=PLATE, start_cap=STEEL)
        p.deck(DOOR, -133, -52, -39, 42, 68)
        for sy in (1,) if level == 1 else (-1, 1):
            # The pivot runs through local z=0 on the moving part.
            z0 = 79 if level == 2 else 77
            casing(p, (-103, 11, 31, 49), (-68, -22, 23, z0 - 1), STEEL, PLATE, sy * 133)
            rod(p, (-45, sy * 94, z0), (-45, sy * 128, z0), 20, PLATE, 17, 8, DARK, start_cap=STEEL)
            pivot_y = 0 if sy > 0 else -301
            rod(b, (0, pivot_y - 36, 0), (0, pivot_y + 36, 0), 15, STEEL, cap=PLATE, start_cap=PLATE)
        for s in (-1, 1):
            p.deck(PLATE, -43, 76, s * 12, s * 112, 68)
    else:
        foot(p, 87 if raised else 55, 67 if raised else 51)
        if not raised:
            # The saddle reaches into the coupling at rest, even on the
            # off-axis second launcher. Its pivot is just aft of centre.
            casing(p, (-42, 44, 78, 24), (-12, 25, 48, 69 if level == 1 else 71), PLATE, STEEL)
        else:
            casing(p, (-47, 64, 59, 30), (-26, 33, 45, 68), PLATE, STEEL)
    count = 1 if level == 1 or broad else 2
    for i in range(0, len(tips), count):
        row = tips[i : i + count]
        sockets = [(y, z) for _, y, z in row]
        if level == 3:
            sockets.extend((y, z - 63) for _, y, z in row)
        centre = sum(y for _, y, _ in row) / count
        if not raised and not broad and level == 2:
            centre += 14
        pod(
            b,
            max(x for x, _, _ in row),
            centre,
            row[0][2] - (31 if level == 3 else 0),
            189,
            76 if not broad and not raised and level == 2 else 31 * count,
            62 if level == 3 else 31,
            sockets,
        )
    if broad:
        return p, b
    low, high = min(y for _, y, _ in tips), max(y for _, y, _ in tips)
    height = 46 if level == 3 else 26
    rod(b, (0, low, height), (0, high, height), 20, STEEL, cap=DARK, start_cap=DARK)
    centre_y = 83 if not raised and level == 2 else (low + high) / 2
    casing(b, (-27, 28, 34, 2), (-21, 22, 31, height + 17), PLATE, RIBS, centre_y)
    if raised and level > 1:
        joint = Part(ARMS)
        casing(joint, (-61, 54, 63, 0), (-45, 42, 56, 92 if level == 3 else 51), PLATE, RIBS, (low + high) / 2)
        return p, b, joint
    return p, b


def long_rockets(base: Part, b: Part, tips: list[Vec], raised: bool, wreck: bool = False) -> None:
    w = (60, 82, 111)[len(tips) - 1]
    x, _, z = tips[0]
    if raised:
        width = 166 if w == 111 else 118
        casing(base, (-89, 102, width, 0), (-76, 87, width - 21, 128 if w == 111 else 95), RIBS, PLATE)
    else:
        for s in (-1, 1):
            if len(tips) == 3 or wreck:
                casing(base, (-164, 203, 38, 9), (-153, 174, 34, 65), PLATE, DOOR, s * 151)
            else:
                casing(base, (-164, 203, 53, 9), (-153, 174, 48, 65), PLATE, DOOR, s * 137)
                casing(base, (-97, 151, 34, 32), (-88, 144, 31, 62), STEEL, PLATE, s * 87)
        if not wreck:
            base.box(-149, -67, -122, 122, 4, 27, STEEL, RIBS)
    # The first mobile launcher has a firing point beyond the lip of the tube.
    end = min(x, 414)
    if not raised and not wreck:
        casing(base, (-146, 112, 132, 8), (-130, 103, 127, 42), STEEL, PLATE)
    if raised:
        rod(base, (0, -width, 101), (0, width, 101), 29, STEEL, cap=PLATE, start_cap=PLATE)
    a = end - 450
    if raised:
        for sign in (-1, 1):
            casing(base, (-83, 101, 18, 17), (-71, 73, 14, 121), PLATE, STEEL, sign * (width - 7))
            rod(base, (19, sign * (width - 15), 82), (19, sign * (width + 17), 82), 33, STEEL, 26, 10, PLATE)
        for _, dy, _ in tips:
            socket(b, (a - 0.2, dy, z - 16), -1, 21, 11, STEEL, DARK, PORT)
    elif not wreck and len(tips) < 3:
        for _, dy, _ in tips:
            socket(b, (a - 0.2, dy, z - 16), -1, 21, 11, STEEL, DARK, PORT)
    shell(
        b, [(a, w * 0.85, z - 42, z + 10), (end - 62, w, z - 42, z + 52), (end - 6, w, z - 42, z + 52)], PLATE, SILVER, STEEL
    )
    for side in (-1, 1):
        b.face(
            PLATE,
            [
                (a + 14, side * (w * 0.87), z - 17),
                (end - 64, side * (w + 1), z - 17),
                (end - 64, side * (w + 1), z + 18),
                (a + 14, side * (w * 0.87), z - 8),
            ],
            (0, side, 0),
        )
    for u in (a + 61, a + 223):
        top = z + 10 + (u - a) * 42 / 388
        b.box(u, u + 22, -w, w, z - 40, top + 4, STEEL, RIBS)
    for _, y, h in tips:
        rod(b, (end - 16, y, h), (end, y, h), 31, STEEL, 28, 10, DARK)
        b.disc(MESH if wreck else PORT, (end + 1, y, h), 21, 0, 1, 10)


def airborne(key: str, tips: list[Vec]) -> Part:
    p = Part(ARMS)
    if key.startswith("AB"):
        w, h = (124, -142) if key == "AB1" else (163, -171)
        casing(p, (-w + 19, w - 19, w - 22, h), (-w, w, w, -51), RIBS, PLATE)
        for s in (-1, 1):
            p.box(-w + 9, w - 9, s * 7, s * (w - 8), -53, -48, DARK, BIN)
            p.face(PLATE, rect(-w + 32, w - 32, w * 0.32, h - 1, s * w * 0.42), (0, 0, -1))
        for x in (-w * 0.55, w * 0.52):
            p.box(x - 6, x + 6, -w, w, -53, -46, STEEL, SILVER)
        p.box(-w, w, -5, 5, -52, -45, DARK, STEEL)
    elif key == "AN1":
        # Flush twin interceptor cassette with the original triangular side profile.
        shell(p, [(84, 41, 0, 14), (164, 52, 0, 45)], PLATE, STEEL, DARK, y=-54)
        for cy in (-76, -32):
            socket(p, (164.2, cy, 21), 1, 17, 15, STEEL, DARK, PORT, 6)
            socket(p, (83.8, cy, 7), -1, 7, 14, STEEL, DARK, PORT, 6)
            p.face(RIBS, [(109, cy - 17, 25), (159, cy - 17, 45), (159, cy + 17, 45), (109, cy + 17, 25)], (-1, 0, 1))
        rod(p, (116, -54, 23), (166, -54, 47), 4, SILVER, 3, 6, DARK, start_cap=STEEL)
    elif key.startswith("AC"):
        chaingun(p, tips, -113)
        if len(tips) == 1:
            rod(p, (-12, 0, -8), (-12, -159, -8), 12, STEEL, cap=PLATE, start_cap=PLATE)
    elif key.startswith("AMR"):
        for s in (-1, 1):
            wing = [(-81, 0, 16), (86, 0, 16), (42, s * 407, -53), (-78, s * 407, -53)]
            p.loft([(x, y, z - 12) for x, y, z in wing], wing, [STEEL] * 4, RIBS, PLATE)
            row = [(y, z) for _, y, z in tips if y * s > 0]
            pod(p, 134, sum(y for y, _ in row) / len(row), -90, 263, 47 * len(row), 46, row)
    else:
        rod(p, (0, -146, 0), (0, 146, 0), 13, STEEL, cap=PLATE, start_cap=PLATE)
        for s in (-1, 1):
            row = [(y, z) for _, y, z in tips if y * s > 0]
            pod(p, 98, sum(y for y, _ in row) / len(row), 0, 191, 31 * len(row), 31, row)
    return p


def artillery(tips: list[Vec], raised: bool) -> tuple[Part, ...]:
    p, b = Part("EDHEAVY"), Part(ARMS)
    # Splayed side cradles beside a shorter central breech.
    if raised:
        casing(p, (-340, 324, 306, 3), (-262, 241, 247, 104), PLATE, PAINT)
        casing(p, (-272, 257, 176, 102), (-204, 204, 148, 151), STEEL, RIBS)
        for side in (-1, 1):
            casing(p, (-221, 271, 59, 55), (-172, 194, 46, 185), PLATE, DOOR, 244 * side)
            rod(p, (124, side * 152, 144), (124, side * 301, 144), 36, STEEL, cap=PLATE, start_cap=STEEL)
    else:
        casing(p, (-171, 167, 128, 2), (-178, 171, 135, 28), STEEL, PLATE)
        casing(p, (-221, 210, 155, 26), (-162, 178, 132, 74), PLATE, PAINT)
        casing(p, (-174, 75, 117, 62), (-131, 45, 91, 139), PAINT, PLATE)
        p.deck(DOOR, -106, -32, -38, 36, 140)
    for x, y, z in tips:
        # These elevate diagonally in the rest pose.
        rod(b, (0, y, 0), (x, y, z), 46 if raised else 22, STEEL, 51 if raised else 19, 10, PORT)
        rod(b, (x * 0.08, y, z * 0.08), (x * 0.41, y, z * 0.41), 61 if raised else 30, PLATE, cap=DARK)
        rod(b, (x * 0.9, y, z * 0.9), (x * 0.97, y, z * 0.97), 57 if raised else 25, DARK, cap=STEEL)
    if raised:
        t = Part("SideColor", 1)
        p.box(-278, -185, -194, 194, 102, 153, PLATE, PAINT)
        t.deck(0, -275, -192, -191, 191, 154)
        return t, b, p
    for s in (-1, 1):
        p.box(-109, 57, 112 * s, 144 * s, 91, 106, DARK, BIN)
        rod(p, (56, 107 * s, 98), (92, 107 * s, 136), 11, STEEL, cap=PLATE)
    p.loft(
        [(-255, -63, 30), (-117, -108, 30), (-117, 108, 30), (-255, 63, 30)],
        [(-231, -53, 83), (-118, -91, 83), (-118, 91, 83), (-231, 53, 83)],
        [STEEL] * 4,
        RIBS,
        DARK,
    )
    return p, b


def seismic(second: bool) -> tuple[Part, ...]:
    p, b = Part("EDHEAVY"), Part("EDHEAVY")
    back = -272 if second else -225
    end = 189 if second else 134
    casing(p, (back, 104, 142, 0), (back + (0 if second else 62), 81, 116, 120), PLATE, PLATE)
    for s in (-1, 1):
        p.loft(
            [(-104, 68 * s, 0), (166, 68 * s, 0), (192, 149 * s, 0), (-104, 149 * s, 0)][::s],
            [(-91, 74 * s, 148), (118, 74 * s, 148), (146, 133 * s, 148), (-91, 133 * s, 148)][::s],
            [RIBS, PLATE, RIBS, STEEL],
            PLATE,
            DARK,
        )
        casing(p, (-73, -32, 19, 56), (-68, -40, 14, 277 if second else 330), PLATE, STEEL, 155 * s)
        p.box(-75, -32, 134 * s, 176 * s, 228, 241, STEEL, PLATE)
        p.box(-106, 46, 149 * s, 156 * s, 26, 107, RIBS, PLATE)
        rod(p, (92, 109 * s, 91), (177, 109 * s, 91), 29, STEEL, cap=PLATE)
        rod(p, (176, 109 * s, 91), (197, 109 * s, 91), 21, DARK, cap=MESH)
        rod(p, (-53, 155 * s, 157), (-53, 155 * s, 268), 9, DARK, cap=STEEL)
    casing(p, (-146, 151, 77, 122), (-145, 126, 63, 219), PLATE, PLATE)
    rod(b, (-7, -28, 4), (end, -28, 4), 61, DARK, sides=10, cap=MESH, start_cap=STEEL)
    rod(b, (57, -28, 4), (86, -28, 4), 74, STEEL, sides=10, cap=PLATE, start_cap=PLATE)
    # Guide bracket travels with the hammer and encloses the stationary rail.
    casing(b, (63, 116, 24, 56), (84, 113, 18, 98), STEEL, PLATE, -28)
    rod(b, (81, -28, 80), (118, -28, 80), 23, STEEL, cap=PLATE, start_cap=PLATE)
    rod(b, (end - 18, -28, 4), (end + 2, -28, 4), 66, STEEL, 61, 10, MESH, start_cap=STEEL)
    rod(b, (end + 2, -28, 4), (end + 4, -28, 4), 36, DARK, cap=DARK)
    rod(p, (123, 0, 173), (431 if second else 357, 0, 173), 12, STEEL, 9, cap=DARK)
    # Upper longitudinal braces and the dangling paired hammer weights.
    for sy in (-1, 1):
        rod(p, (-102, sy * 71, 219), (123, sy * 71, 219), 13, STEEL, cap=PLATE, start_cap=PLATE)
        casing(p, (35, 131, 8, 177), (46, 97, 6, 242), STEEL, RIBS, sy * 48)
    for dx in [0, 101] if second else [0]:
        rod(b, (-2 + dx, -28, 4), (20 + dx, -28, 4), 69, DARK, cap=STEEL, start_cap=STEEL)
    return p, b


def silo() -> tuple[Part, ...]:
    p, ramp = Part("EDWORN"), Part(ARMS)
    casing(p, (-139, 200, 122, 32), (-126, 179, 105, 95), RIBS, PLATE)
    casing(ramp, (-2, 409, 51, -4), (3, 408, 51, 16), STEEL, PLATE)
    for s in (-1, 1):
        rod(ramp, (0, s * 48, 14), (401, s * 48, 14), 7, SILVER)
    ramp.loft(rect(2, 14, 46, -179), rect(7, 147, 46, -4), [PLATE] * 4, STEEL, DARK)
    for s in (-1, 1):
        rod(p, (-112, 41 * s, 94), (-112, 80 * s, 94), 28, DARK, cap=HATCH)
        rod(ramp, (4, 33 * s, -65), (143, 33 * s, -4), 10, SILVER, 6, 8, DARK)
        p.box(-64, 143, s * 77, s * 109, 90, 98, STEEL, PLATE)
    for x in range(22, 397, 31):
        ramp.box(x, x + 14, -49, 49, 15, 21, DARK, STEEL)
    braces = []
    for d in (-1, 1):
        q = Part(ARMS)
        for x in (-139 * d, 187 * d):
            rod(q, (x, 0, 0), (x, 0, 71), 14, STEEL)
            rod(q, (x, 0, 71), (x, -26 * d, 138), 13, PLATE, 9, cap=SILVER)
        braces.append(q)
    return p, ramp, *braces


def missiles() -> Part:
    p = Part(ARMS)
    for x in (-20, 20):
        rod(p, (x, 0, 6), (x, 0, -1), 10, STEEL, 8, 8, PORT)
        rod(p, (x, 0, 46), (x, 0, 54), 10, DARK, cap=STEEL)
        rod(p, (x, 0, 0), (x, 0, 52), 9, PAINT, start_cap=STEEL)
        rod(p, (x, 0, 52), (x, 0, 124), 9, SILVER, 8, 8, RED)
        rod(p, (x, 0, 124), (x, 0, 169), 8, RED, 0.4, 8, RED)
        # Each cruciform-looking silhouette is actually three swept fins.
        for i in range(3):
            angle = 2 * math.pi * i / 3 + (math.pi if x < 0 else 0)
            c, s = math.cos(angle), math.sin(angle)

            def blade(z: float, span: float, c: float = c, s: float = s, x: float = x) -> list[Vec]:
                return [(x + c * r - s * t, s * r + c * t, z) for r, t in [(6, -1), (span, -1), (span, 1), (6, 1)]]

            p.loft(blade(3, 22), blade(37, 10), [PLATE, STEEL, PLATE, STEEL], SILVER, STEEL)
    return p


def scrap_gun(key: str, tips: list[Vec]) -> tuple[Part, ...]:
    p = Part("EDRELIC")
    if key == "MM31":
        b = Part("EDRELIC")
        p.loft(rect(-72, 194, 127, -18), [(-41, -98, 63), (159, -79, 17), (159, 79, 17), (-41, 98, 63)], [7, 4, 7, 4], 0, 11)
        p.box(-46, 17, -141, 141, 52, 65, 7, 1)
        for x, y, z in tips:
            shell(b, [(-18, 60, z - 38, z + 36), (x - 16, 60, z - 38, z + 44)], 1, 2, 7, y=y)
            for xx in (9, x - 67):
                casing(b, (xx, xx + 13, 61, z - 39), (xx, xx + 13, 61, z + 45), 7, 5, y)
            for offset in (-26, 26):
                socket(b, (x - 15.8, y + offset, z), 1, 24, 15.8, 7, 11, 11)
                socket(b, (-18.2, y + offset, z), -1, 16, 8, 7, 11, 11, 6)
        return p, b
    if key == "MM21":
        p.loft(rect(-126, 185, 125, -8), [(-98, -91, 86), (78, -78, 48), (78, 78, 48), (-98, 91, 86)], [1, 0, 1, 7], 0, 11)
        p.face(7, [(-78, -46, 83), (43, -46, 57), (43, 46, 57), (-78, 46, 83)], (1, 0, 1))
        rod(p, (-71, -88, 64), (-71, 88, 64), 19, 7, cap=4, start_cap=4)
        # The firing point stays fixed while the breech drops into the wedge.
        x, y, z = tips[0]
        rod(p, (34, 0, 28), (149, 0, 44), 32, 1, 26, 8, 7)
        rod(p, (74, 0, 34), (x, y, z), 23, 7, 19, 10, 11)
        rod(p, (x - 57, y, z - 8), (x, y, z), 23, 7, 22, 8, 11)
    else:
        shell(
            p, [(-191, 104, -6, 32), (-133, 155, -8, 81), (46, 149, -6, 78), (161, 84, -6, 56), (231, 46, -6, 26)], 0, 7, 4
        )
        for side in (-1, 1):
            p.face(2, [(-125, side * 6, 83), (37, side * 6, 80), (37, side * 81, 80), (-125, side * 86, 83)], (0, 0, 1))
            p.face(1, [(46, side * 9, 80), (160, side * 9, 58), (160, side * 46, 58), (46, side * 84, 80)], (1, 0, 1))
            rod(p, (-101, side * 135, 56), (81, side * 108, 54), 13, 7, 10, 8, 11, start_cap=7)
        for x, y, z in tips:
            rod(p, (66, y, z), (x, y, z), 23, 7, 18, 10, 11)
            rod(p, (x - 41, y, z), (x, y, z), 22, 7, 21, 8, 11)
            rod(p, (82, y, z), (208, y, z), 31, 4, 24, 8, 7)
    return (p,)


def wreck(key: str) -> tuple[Part, ...]:
    pivot, p, b = Part("EDSCRAP"), Part("EDSCRAP"), Part("EDSCRAP")
    pivot.deck(DARK, -7, 7, -7, 7, 0)
    if key == "NEXEDWHI":
        p = Part("EDIONX")
        ion(p, p, (337, 0, 156), True, False, False, True)
    elif key == "NEXEDWMR":
        long_rockets(b, p, [(225, 0, -5)], False, True)
        p.loft(
            rect(-144, 133, 42, 6),
            [(-114, -39, 51), (198, -55, 12), (153, 17, 17), (-159, 62, 77)],
            [DARK, STEEL, PLATE, RIBS],
            PAINT,
        )
        rod(b, (-144, 146, 51), (-91, -103, 6), 11, STEEL, 7, 7, DARK)
        return pivot, p, b
    elif key == "NEXEDWSI":
        ion(b, p, (94, 0, 0), False, False, False, True)
        rod(p, (32, 32, 4), (91, 41, -14), 12, STEEL, 8, 6, DARK)
        return pivot, p, b
    elif key == "NEXEDW1":
        shell(p, [(-155, 88, -39, 3), (-64, 123, -26, 46), (152, 53, -31, -4)], STEEL, PLATE, DARK)
        p.loft(
            rect(-116, 76, 81, -7),
            [(-92, -83, 26), (39, -48, 12), (58, 66, 38), (-92, 76, 49)],
            [STEEL, DARK, PLATE, DARK],
            PAINT,
        )
        rod(p, (-153, -26, -14), (-67, 96, 43), 21, STEEL, 13, 7, DARK, start_cap=MESH)
        p.face(PLATE, [(-112, -117, -22), (137, -53, -18), (58, -96, 23), (-92, -112, 12)], (0, -1, 1))
    else:
        shell(p, [(-282, 26, -55, -51), (41, 185, -41, 67), (166, 131, -38, 48)], PLATE, RIBS, DARK)
        rod(p, (-214, 22, -43), (166, -91, 21), 14, STEEL, 23, cap=MESH, start_cap=DARK)
        p.loft(
            rect(-123, 92, 55, -52, -92),
            [(-91, -231, 17), (86, -171, 43), (122, -93, 62), (-160, -92, 6)],
            [PLATE, STEEL, DARK, PAINT],
            RIBS,
            DARK,
        )
        rod(p, (-66, -154, 23), (143, -90, 54), 11, DARK, 21, 7, STEEL, start_cap=DARK)
    return pivot, p


def parts(name: str, rig: msh.Mesh) -> tuple[Part, ...]:
    if name.startswith("NEX"):
        return wreck(name)
    raised = name.startswith("EDC")
    key = name[3:]
    level = int(key[-1]) if key[-1].isdigit() else 1
    p, b = Part(ARMS), Part(ARMS)
    if key[:2] in ("CA", "HC", "HL", "SL", "CH", "MR", "SI"):
        p = Part("EDWORN")
    if key in AIRBORNE:
        n = level * 2 if key.startswith(("AMR", "AR")) else level if key.startswith("AC") else 1
        return (airborne(key, muzzles(rig, n)),)
    if key == "AA1":
        return quad(muzzles(rig, 4), raised)
    if key == "ART":
        return artillery(muzzles(rig, 2), raised)
    if key == "HR":
        return (missiles(),)
    if key == "HR1":
        return silo()
    if key.startswith("MM"):
        return scrap_gun(key, muzzles(rig, 2 if key in ("MM31", "MM42") else 1))
    if key.startswith("EQ"):
        return seismic(level == 2)
    if key.startswith("SR"):
        broad = key.endswith("AB")
        level = int(key[2])
        return short_rockets(muzzles(rig, level if broad else min(4, level * 2)), level, raised, broad)
    family = key[:2]
    if family == "HI":
        alloy = "EDIONC" if raised else "EDION"
        p, b = Part(alloy), Part(alloy)
    elif family == "SI":
        b = Part("EDSCOUT")
    if family == "MR":
        long_rockets(p, b, muzzles(rig, level), raised)
    elif family in ("HI", "SI"):
        ion(p, b, muzzles(rig, 1)[0], family == "HI", level == 2, raised)
    elif family in ("HL", "SL"):
        laser_mount(p, b, muzzles(rig, 4 if key == "HL3" else level), family == "HL", raised)
    elif family == "CH":
        foot(p, 69 if raised else 55, 76 if raised and level == 2 else 51, -31 if raised else 0)
        chaingun(b, muzzles(rig, level), -113 if raised else -131)
    elif family in ("CA", "HC"):
        heavy = family == "HC"
        w, h = ((130, 141) if level == 1 else (162, 157)) if heavy else (96, 95)
        rear, front = ((-109, 154) if level == 1 else (-141, 197)) if heavy else (-97, 118)
        # Front and rear sections have different crown heights. The single
        # light gun sits off-axis in its local frame but centred after recoil.
        top_z = h - 26 if not heavy else h - 13
        low = [
            (rear, -w, 0),
            (front * 0.54, -w, 0),
            (front, -w * 0.43, 0),
            (front, w * 0.43, 0),
            (front * 0.54, w, 0),
            (rear, w, 0),
        ]
        top = [
            (rear + 28, -w * 0.78, h),
            (front * 0.44, -w * 0.78, h - 21),
            (front - 18, -w * 0.33, top_z),
            (front - 18, w * 0.33, top_z),
            (front * 0.44, w * 0.78, h - 21),
            (rear + 28, w * 0.78, h),
        ]
        p.loft(low, top, [RIBS, PLATE, STEEL, PLATE, RIBS, BIN], None, DARK)
        p.face(PLATE, [top[0], top[1], top[4], top[5]], (0, 0, 1))
        p.face(PAINT, [top[1], top[2], top[3], top[4]], (0, 0, 1))
        for sy in (-1, 1):
            p.face(
                PLATE,
                [
                    (rear + 34, sy * 4, h + 1),
                    (front * 0.44, sy * 4, h - 20),
                    (front * 0.44, sy * w * 0.67, h - 20),
                    (rear + 34, sy * w * 0.67, h + 1),
                ],
                (0, 0, 1),
            )
        if heavy:
            casing(p, (rear - 7, 3, w * 0.49, h - 45), (rear - 3, -37, w * 0.27, h + 25), PLATE, DOOR)
            casing(p, (38, front + 9, w * 0.59, 56), (41, front - 27, w * 0.35, h - 6), STEEL, PLATE)
            for sy in (-1, 1):
                casing(p, (front - 68, front + 8, 13, 55), (front - 60, front - 25, 11, h - 6), RIBS, PLATE, sy * w * 0.5)
        tips = muzzles(rig, level)
        if key == "CA1":
            rod(b, (-90, tips[0][1], 0), (0, tips[0][1], 0), 21, STEEL, cap=DARK, start_cap=DARK)
        guns(b, tips, heavy)
    else:
        raise msh.FormatError(f"unknown weapon {name}")
    return p, b
