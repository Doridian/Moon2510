"""LC mobile, emplacement and aircraft weapons. Dimensions are local to the firing rig."""

from __future__ import annotations

import math
import struct
from dataclasses import replace

import unit_lc as lc
from unit_geometry import Part, Vec, casing, cross, rect, rod, shell, socket, sub

COMMON = ("CH1", "CH2", "SR1", "SR2", "SR3", "MR1", "MR2", "MR3", "AA1", "SL1", "SL2", "SS1", "SS2", "HL1", "HL2", "HS1", "HS2")
SPECIAL = ("EQ1", "EQ2", "HC1", "HERO", "AC1", "AC2", "AR1", "AR2", "AMR1", "AMR2", "AS1", "AS2", "UFO1", "AN1")
WEAPONS = tuple(prefix + key for prefix in ("LCC", "LCW") for key in COMMON if prefix + key not in lc.WEAPONS) + tuple("LCW" + k for k in SPECIAL) + ("LCCART",)
GREEN = "LCPRISM"
STEEL = "LCSTEEL"
SONIC = "LCCHIME"
# Nickel spine, recessed channels and rolled gold lip on both sides of each vane.
PADDLE = 12
PADDLE_UV = [(0.0, 0.0), (1.0, 0.25), (1.0, 0.75), (0.0, 1.0)]


def team() -> Part:
    return Part("SideColor", 1, inset=0.39)


def ribbed(p: Part, front: int) -> None:
    """Armoured nose projecting in front of the triangular pedestal."""
    p.loft(rect(-7, front, 47, 1), [(37, -37, 72), (front - 6, -29, 37), (front - 6, 29, 37), (37, 37, 72)], [0, 2, 0, 5], 0, 1)
    for j in range(4):
        x = 58 + j * (front - 70) / 4
        z = 72 - (x - 37) * 35 / (front - 43)
        casing(p, (x - 9, x + 9, 28, z - 4), (x - 6, x + 6, 24, z + 5), 0, 2, floor=None)


def paired_gun() -> tuple[Part, Part]:
    # Duplicate the approved recoil tube on the opposite side. Its centre
    # is offset by the node translation, hence the unequal local offsets.
    base, g = lc.chaingun()
    casing(base, (-36, 39, 13, 16), (-25, 27, 11, 56), 0, 2, 46)
    rod(base, (1, 40, 44), (1, 58, 44), 18, 7, 15, 8, 0)

    offset = len(g.vertices)
    for v in g.vertices[:]:
        x, y, z = v.position
        nx, ny, nz = v.normal
        g.vertices.append(replace(v, position=(x - 0.008, 0.028 - y, z - 0.003), normal=(nx, -ny, nz)))
    for a, b, c, flags in struct.iter_unpack("<4H", bytes(g.faces)):
        g.faces += struct.pack("<4H", a + offset, c + offset, b + offset, flags)
    return base, g


def pod(
    p: Part,
    back: int,
    front: int,
    y: float,
    z: float,
    w: float,
    h: float,
    *,
    double: bool = False,
    angle: float = 0,
    wide: bool = False,
    closed_inner: bool = False,
) -> None:
    """A tapered cassette. The inner tube of the canted pair sits higher."""
    start = len(p.vertices)

    def ring(x: float, scale: float) -> list[Vec]:
        top = w * scale
        bottom = top * (0.92 if double else 0.48)
        return [
            (x, y - bottom, z - h * scale),
            (x, y + bottom, z - h * scale),
            (x, y + top, z + h * scale - 4),
            (x, y + top - 4, z + h * scale),
            (x, y - top + 4, z + h * scale),
            (x, y - top, z + h * scale - 4),
        ]

    rear = 0.98 if double or wide else 0.61
    a = ring(back, rear)
    uv: list[tuple[float, float]] = [(0.12, 1), (0.88, 1), (1, 0.07), (0.94, 0), (0.06, 0), (0, 0.07)]
    p.face(8, a, (-1, 0, 0), uv)
    band = back + (front - back) * (0.24 if double else 0.31)
    span = (front - back) * 0.19
    for x, t, extra in [(band, 8, 0), (band + 4, 1, 0.06), (band + span, 7, 0.06), (band + span + 7, 9, 0), (front - 7, 8, 0)]:
        b = ring(x, rear + (1 - rear) * (x - back) / (front - back) + extra)
        for i, n in enumerate([(0, 0, -1), (0, 1, 0), (0, 1, 1), (0, 0, 1), (0, -1, 1), (0, -1, 0)]):
            j = (i + 1) % 6
            if double and i == 3 and t == 8:
                mid = ((a[3][0] + a[4][0]) / 2, (a[3][1] + a[4][1]) / 2, (a[3][2] + a[4][2]) / 2)
                tip = ((b[3][0] + b[4][0]) / 2, (b[3][1] + b[4][1]) / 2, (b[3][2] + b[4][2]) / 2)
                p.face(8, [a[i], b[i], tip, mid], n)
                p.face(8, [mid, tip, b[j], a[j]], n)
            else:
                p.face(t if i in (1, 3, 5) else 0, [a[i], b[i], b[j], a[j]], n)
        a = b
    p.face(10 if not double else 8, a, (1, 0, 0), uv)
    for dy in (-w * 0.49, w * 0.49) if double else (0.0,):
        axis = z if double else z + h * 0.32
        radius = min(h * 0.78, w * 0.39 if double else w * 0.62)
        if closed_inner and dy * y < 0:
            rod(p, (front - 7, y + dy, axis), (front, y + dy, axis), radius, 7, radius * 0.9, 8, 5)
        else:
            socket(p, (front - 6.8, y + dy, axis), 1, radius, 6.8, 0, 1, 11, 8)
        socket(p, (back - 0.2, y + dy * rear, z), -1, radius * 0.67 * rear, 3, 7, 1, 11, 6)
    if angle:
        c, s = math.cos(angle), math.sin(angle)
        for v in p.vertices[start:]:
            x, u, r = v.position
            nx, ny, nz = v.normal
            u -= y / 1000
            r -= z / 1000
            v.position = x, y / 1000 + c * u - s * r, z / 1000 + c * r + s * u
            v.normal = nx, c * ny - s * nz, c * nz + s * ny


def rockets(key: str, fixed: bool) -> tuple[Part, ...]:
    p, b = Part(GREEN), Part(GREEN)
    level = int(key[-1])
    if key == "SR1":
        base, rounds = lc.launcher()
        socket(rounds, (-106, 0, 18), -1, 18, 9, 7, 1, 11, 10)
        return base, rounds
    if key.startswith("SR"):
        lc.pedestal(p)
        if level == 3:
            casing(p, (-100, 92, 53, 24), (-87, 80, 46, 90), 5, 6)
        else:
            casing(p, (-48, 22, 40, 38), (-38, 4, 34, 95), 0, 2)
        rod(p, (-22, -88, 60), (-22, 88, 60), 16, 7, cap=1, start_cap=1)
        for s in (-1, 1):
            pod(b, -104, 167, 93 * s, 7 if level == 2 else 14, 41, 53)
    elif key == "AA1" and fixed:
        casing(p, (-62, 77, 106, 0), (-42, 44, 59, 195), 8, 7)
        p.loft([(-62, -93, 190), (125, 0, 190), (-62, 93, 190)], [(-31, -56, 251), (65, 0, 251), (-31, 56, 251)], [0] * 3, 6, 1)
        rod(p, (-3, -102, 219), (-3, 102, 219), 16, 7, cap=0, start_cap=0)
        for s in (-1, 1):
            pod(b, -220, 275, 104 * s, 6, 41, 41, wide=True)
    else:
        x = (-23, 2, -26)[level - 1]
        if level == 1:
            for s in (-1, 1):
                casing(p, (-50, 67, 26, 0), (-44, 37, 18, 100), 8, 0, 71 * s, 1)
            rod(p, (x, -90, 59), (x, 90, 59), 14, 7, cap=1, start_cap=1)
            pod(b, -41, 265, 0, 0, 73, 33, double=True)
        else:
            if fixed:
                for s in (-1, 1):
                    casing(p, (x - 32, x + 94, 28, 0), (x - 18, x + 72, 18, 95), 8, 0, 165 * s, 1)
            casing(p, (x - 32, x + 150, 52, 0), (x - 18, x + 72, 36, 100), 8, 0)
            rod(p, (x, -98, 58), (x, 98, 58), 19, 7, cap=0, start_cap=0)
            for s in (-1, 1):
                pod(b, -36, 269, s * 99, 37 if level == 2 else 42, 73, 33, double=True, angle=-s * 0.43)
    return p, b


def resonator(p: Part, hub: Vec, axis: Vec, across: Vec, reach: float) -> None:
    """Three equal paddles at 120 degrees in the tilted plane of the emitter."""
    normal = cross(axis, across)
    cx, cy, cz = hub

    def point(a: float, r: float, w: float, h: float) -> Vec:
        u = r * math.cos(a) - w * math.sin(a)
        v = r * math.sin(a) + w * math.cos(a)
        return (
            cx + axis[0] * u + across[0] * v + normal[0] * h,
            cy + axis[1] * u + across[1] * v + normal[1] * h,
            cz + axis[2] * u + across[2] * v + normal[2] * h,
        )

    # The inner edges of all three trapezoids form a single triangular hub.
    radius = reach * 0.19
    half = math.sqrt(3) * radius
    for h in (-4, 4):
        p.face(8, [point(i * math.tau / 3, radius, half, h) for i in range(3)], (0, 0, h * normal[2]), [(0, 0), (1, 0), (0.5, 1)])
    for i in range(3):
        a = i * math.tau / 3
        for h in (-4, 4):
            p.face(
                PADDLE,
                [point(a, radius, -half, h), point(a, reach, -half * 0.5, h), point(a, reach, half * 0.5, h), point(a, radius, half, h)],
                (0, 0, h * normal[2]),
                PADDLE_UV,
            )
        for k in (-1, 1):
            p.face(
                14,
                [point(a, radius, k * half, -4), point(a, reach, k * half * 0.5, -4), point(a, reach, k * half * 0.5, 4), point(a, radius, k * half, 4)],
                sub(point(a, 0, k, 0), hub),
            )
        p.face(14, [point(a, reach, w * half * 0.5, h) for w, h in [(-1, -4), (1, -4), (1, 4), (-1, 4)]], sub(point(a, 1, 0, 0), hub))


def vane(p: Part, side: int, a: Vec, b: Vec, c: Vec, d: Vec, start: float = 0, end: float = 1) -> None:
    """Folded resonator. The two edges taper independently around the silver centre."""

    face = [(x, side * y, z) for x, y, z in (a, c, d, b)]
    under = [(x, y, z - 6) for x, y, z in face]

    # Follow one rib over the hinge. Sample across the flared blade to
    # keep the centre stripe straight as the width of the metal changes.
    def section(left: Vec, right: Vec, t: float) -> Vec:
        dx, dy, dz = sub(right, left)
        return left[0] + t * dx, left[1] + t * dy, left[2] + t * dz

    for (root_l, tip_l, tip_r, root_r), h in [(face, 1), (under, -1)]:
        for lo, hi in ((0, 0.3), (0.3, 0.7), (0.7, 1)):
            points = [section(root_l, root_r, lo), section(tip_l, tip_r, lo), section(tip_l, tip_r, hi), section(root_l, root_r, hi)]
            uv = [(u, 0.5 + (t - 0.5) * (1 - u * 0.5)) for u, t in ((start, lo), (end, lo), (end, hi), (start, hi))]
            p.face(PADDLE, points, (0, 0, h), uv)
    for j, (x, y, _) in enumerate(face):
        if (j == 1 and end < 1) or (j == 3 and start > 0):
            continue
        k = (j + 1) % 4
        nx, ny = face[k][1] - y, x - face[k][0]
        other = face[(j + 2) % 4]
        sign = -1 if (other[0] - x) * nx + (other[1] - y) * ny > 0 else 1
        p.face(14, [under[j], under[k], face[k], face[j]], (sign * nx, sign * ny, 0))


def fork(p: Part, side: int, base: list[Vec], tip: Vec) -> None:
    # The feet lie on the sloped side of the housing, not on the horizontal floor.
    a, b, c = [(x, y * side, z) for x, y, z in base]
    x, y, z = tip
    top = [(x + 0.055 * (u - x), y * side + 0.055 * (v - y * side), z + 0.055 * (w - z)) for u, v, w in (a, b, c)]
    for j, (start, end, inside) in enumerate(((a, b, c), (b, c, a), (c, a, b))):
        n = (start[0] - inside[0], start[1] - inside[1], start[2] - inside[2])
        edge = [start, end, top[(j + 1) % 3], top[j]]
        if j == 1:
            # Carry the gold cutting edge around the front of both forks.
            u, v, w = start
            x1, y1, z1 = end
            m = (u + 0.48 * (x1 - u), v + 0.48 * (y1 - v), w + 0.48 * (z1 - w))
            p.face(14, [start, m, top[2], top[1]], n)
            p.face(2, [m, end, top[2]], n, [(0, 1), (1, 1), (0, 0)])
        else:
            p.face(14, edge, n)
    p.face(14, top, (0, side, 1), [(0, 1), (1, 1), (0.5, 0)])


def emitters(key: str) -> tuple[Part, ...]:
    p = Part("LCWAVE" if key.startswith("HL") else SONIC)
    two = key.endswith("2")
    if key.startswith("SS"):
        lc.pedestal(p, wall=5)
        if two:
            ribbed(p, 184)
        b = Part(SONIC)
        casing(b, (-60, 19, 40, 44), (-43, 9, 30, 76), 0, 5, floor=1)
        for s in (-1, 1):
            # Two hinged fins per side. The outboard blade flares into a wide paddle.
            vane(b, s, (-41, 10, 85), (-30, 40, 87), (-97, 33, 68), (-89, 59, 69), end=0.32)
            vane(b, s, (-97, 33, 68), (-89, 59, 69), (-234, 58, 38), (-225, 92, 40), start=0.32)
            vane(b, s, (-25, 36, 77), (23, 31, 72), (-54, 81, 62), (13, 122, 49), end=0.44)
            vane(b, s, (-54, 81, 62), (13, 122, 49), (-149, 130, 16), (-41, 195, -3), start=0.44)
            rod(b, (-54, 81 * s, 60), (13, 122 * s, 47), 6, 0, 5, 6, 2, start_cap=2)
        return p, b
    sonic = key.startswith("HS")
    shift = -60 if sonic and two else 0
    front = 251 if sonic else 277 if two else 234
    if sonic:
        bottom = [(-146, -118, shift + 6), (-16, -156, shift + 6), (front, 0, shift + 6), (-16, 156, shift + 6), (-146, 118, shift + 6)]
        top = [(-124, -84, shift + 66), (-12, -112, shift + 64), (180, 0, shift + 64), (-12, 112, shift + 64), (-124, 84, shift + 66)]
    else:
        bottom = [(-152, 0, 3), (-59, -170, 0), (front, 0, 0), (-59, 170, 0)]
        top = [(-127, 0, 65), (-54, -121, 64), (155, 0, 64), (-54, 121, 64)]
    p.loft(bottom, top, [5] * len(top), 15, 1)
    rod(p, (0, 0, shift + 64), (0, 0, shift + 69), 70, 1, 66, 8, 2)
    rod(p, (0, 0, shift + 69), (0, 0, shift + 71), 51, 0, 47, 8, 7)
    if two:
        casing(p, (-154, -106, 60, shift + 7), (-130, -95, 40, shift + 59), 6, 7, floor=1)
    if sonic and two:
        # The upgrade swaps the two long dorsal strips for a third triad,
        # pitched up at the nose to clear the side emitters.
        height = 51
        rod(p, (-51, 0, 5), (-51, 0, height - 1), 28, 1, 22, 6, 7)
        resonator(p, (-50, 0, height), (0.97, 0, math.sqrt(1 - 0.97**2)), (0, 1, 0), 116)
    for side in (-1, 1):
        if sonic:
            p.origin = (0, 0, shift)
            # The diamond at the shoulder feeds a single triangular skirt.
            casing(p, (-119, 94, 31, 55), (-104, 71, 20, 73), 0, 7, side * 49, 1)
            if not two:
                rod(p, (-99, 54 * side, 83), (48, 35 * side, 121), 11, 1, 8, 6, 7)
                # A long dorsal blade sits above each outward-tilted triad.
                vane(p, side, (-128, 41, 92), (-118, 96, 92), (71, 20, 131), (76, 47, 131))
            rod(p, (36, 52 * side, 65), (81, 111 * side, 64), 15, 7, 11, 6)
            tilt = math.radians(31)
            cant = math.radians(16)
            axis = (-math.cos(cant), side * math.sin(tilt) * math.sin(cant), math.cos(tilt) * math.sin(cant))
            resonator(p, (81, 111 * side, 64), axis, (0, side * math.cos(tilt), -math.sin(tilt)), 121)
            p.origin = (0, 0, 0)
        else:
            fork(p, side, [(-33, 149, 2), (27, 118, 2), (-16, 105, 49)], (97, 222, 66))
            fork(p, side, [(110, 68, 2), (167, 36, 2), (124, 26, 48)], (146, 147, 41))
    return (p,)


def airborne(key: str) -> tuple[Part, ...]:
    two = key.endswith("2")
    p = Part(SONIC if key.startswith("AS") else GREEN)
    if key.startswith("AC"):
        for y, z in [(23, 1), (-31, 16)] if two else [(74, -8)]:
            rod(p, (-64, y, z + 28), (147, y, z + 4), 16, 12, 12, 9, start_cap=1)
            rod(p, (147, y, z + 4), (169, y, z), 12, 0, 19, 10)
            socket(p, (169, y, z), 1, 19, 27, 7, 1, 11, 10)
        casing(p, (-64, -22, 53, -8 if two else -22), (-65, -8, 52, 46 if two else 31), 0, 8, 0 if two else 32, floor=1)
        if two:
            casing(p, (-64, -27, 19, 28), (-66, -17, 16, 58), 0, 0, -37, floor=1)
    elif key.startswith("AR"):
        for x, y in [(64, 27), (88, -39)] if two else [(76, 0)]:
            pod(p, x - 206, x, y, -7, 29, 38)
    elif key.startswith("AMR"):
        for s in (-1, 1):
            start = len(p.vertices)
            pod(p, -53, 176, 321 * s, -43, 56, 26, double=True, angle=s * 0.19, closed_inner=not two)
            for v in p.vertices[start:]:
                x, y, z = v.position
                v.position = x, y + s * (0.077 * x - 0.005), z - 0.096 * x + 0.006
    elif key.startswith("AS"):
        for s in (-1, 1):
            if two:
                # Two inclined triads per wing. The two long outer rails run
                # back to the airframe, independent of the vibrating panels.
                for x, y, yaw in [(-45, 226, math.pi), (150, 113, -math.pi / 3)]:
                    c, sn = math.cos(yaw), math.sin(yaw)
                    resonator(p, (x, s * y, -69), (0.8 * c, 0.8 * s * sn, -0.6), (-sn, s * c, 0), 125)
                vane(p, s, (15, 198, 0), (41, 188, 0), (71, 394, -40), (124, 375, -40))
                vane(p, s, (75, 169, 0), (97, 151, 0), (195, 334, -40), (238, 297, -40))
            else:
                # Each three-way plate hangs from its raised inboard tip.
                # The original has a single inclined plane on either side.
                yaw = math.radians(235)
                c, sn = math.cos(yaw), math.sin(yaw)
                resonator(p, (94, s * 233, -57), (0.695 * c, s * 0.695 * sn, math.sqrt(1 - 0.695**2)), (-sn, s * c, 0), 127)
    elif key == "AA1":
        p.loft([(-69, -107, -71), (120, 0, -36), (-69, 107, -71)], [(-38, -56, 1), (74, 0, 1), (-38, 56, 1)], [0] * 3, 6, 1)
        casing(p, (-161, 162, 37, -91), (-113, 159, 30, -30), 0, 6, floor=1)
        socket(p, (163, 0, -60), 1, 32, 48, 0, 1, 11, 8)
    elif key == "AN1":
        # LC counterpart to the ED twin interceptor cassette.
        shell(p, [(81, 40, 0, 16), (150, 52, 0, 46), (163, 50, 0, 45)], 0, 5, 1, 1, -54)
        for cy in (-76, -32):
            socket(p, (164, cy, 22), 1, 18, 16, 7, 1, 11, 8)
            socket(p, (80, cy, 8), -1, 8, 10, 7, 1, 11, 6)
            rod(p, (95, cy, 16), (147, cy, 41), 6, 12, 8, 6, 2)
        rod(p, (89, -54, 16), (159, -54, 47), 4, 2, 4, 6, 1)
    elif key == "UFO1":
        # Hidden weapon root. The alien hull carries the visible emitter.
        p = Part("LCALIEN")
        p.loft([(47, -64, 70), (79, -10, 5), (47, 44, 70)], [(42, -65, 78), (75, -10, 15), (42, 45, 78)], [1, 1, 7], 0, 1)
    return (p,)


def fang_link(triangular: bool) -> Part:
    """Fixed transverse coupling, independent of the moving optical assembly."""
    p = Part("LCFANG")
    if triangular:
        # A wide flat foot and a raised ridge tie the two end bearings together.
        profile = [(-22, -15), (34, -15), (2, 34)]
        for j, (x, z) in enumerate(profile):
            u, w = profile[(j + 1) % 3]
            p.face((1, 3, 0)[j], [(x, -81, z), (x, 81, z), (u, 81, w), (u, -81, w)], (x + u, 0, z + w))
        for side in (-1, 1):
            p.face(7, [(x, side * 81, z) for x, z in profile], (0, side, 0), [(0, 1), (1, 1), (0.5, 0)])
    else:
        rod(p, (0, -83, 0), (0, 83, 0), 18, 7, 18, 10)
        rod(p, (0, -33, 0), (0, 33, 0), 21, 0, 21, 10, 1, start_cap=1)
    for s in (-1, 1):
        rod(p, (0, 64 * s, 0), (0, 82 * s, 0), 25, 0, 26, 10, 7, start_cap=7)
        rod(p, (0, 81 * s, 0), (0, 94 * s, 0), 23, 7, 20, 10, 2)
        rod(p, (0, 34 * s, 0), (0, 41 * s, 0), 23, 2, 23, 8, 0, start_cap=0)
    return p


def special(key: str) -> tuple[Part, ...]:
    p, b = Part(GREEN), Part(GREEN)
    if key.startswith("EQ"):
        big = key.endswith("2")
        width = 162 if big else 136
        h = 288 if big else 243
        if big:
            # The rear shoulder is full width. Both side fairings rake
            # inward until they meet the taper of the forward casting.
            p.loft(
                [(-272, -162, 1), (195, -121, 1), (195, 121, 1), (-272, 162, 1)],
                [(-271, -133, 167), (195, -100, 155), (195, 100, 155), (-271, 133, 167)],
                [12, 0, 12, 12],
                0,
                1,
            )
            for side in (-1, 1):
                low = [(-150, 142 * side, 2), (-1, 117 * side, 2), (-1, 226 * side, 2), (-150, 226 * side, 2)]
                high = [(-116, 62 * side, 197), (-1, 59 * side, 229), (-1, 185 * side, 229), (-116, 185 * side, 197)]
                p.loft(low[::side], high[::side], [12, 0, 12, 0], 5, 1)
        else:
            casing(p, (-272, 194, width, 0), (-244, 175, width - 24, h * 0.56), 12, 6)
            for s in (-1, 1):
                casing(p, (-150, 0, 48, 1), (-133, -4, 36, h * 0.76), 12, 0, s * (width + 9))
        casing(p, (-190, 168, 67, 102), (-150, 145, 55, h - 12), 0, 8)
        socket(p, (156, 0, h - 65), 1, 43, 14, 7, 1, 11)
        casing(p, (-151, 118, 47, h - 14), (-139, 104, 42, h), 0, 9, floor=1)
        if big:
            rod(p, (110, -3, 225), (286, -3, 225), 17, 7, 17, 10, 2)
            rod(p, (139, -3, 225), (162, -3, 225), 23, 0, 23, 10, 7)
            casing(b, (86, 166, 33, 57), (95, 157, 23, 131), 0, 7, -31, 1)
            rod(b, (85, -31, 132), (169, -31, 132), 23, 7, 23, 10, 1, start_cap=1)
        else:
            rod(p, (115, 0, 163), (277, 0, 163), 9, 9, cap=0)
        rod(b, (-8, -28, 4), (189, -28, 4), 53, 7, 47, 10, 7, start_cap=0)
        rod(b, (85, -28, 5), (167 if big else 118, -28, 5), 88 if big else 68, 0, cap=8, start_cap=8)
        return p, b
    if key == "HERO":
        p, b = fang_link(True), Part("LCFANG")
        casing(b, (-44, 95, 50, -21), (-52, 51, 29, 36), 0, 2, 123)
        rod(b, (54, 119, 0), (83, 119, 18), 29, 1, 26, 12, 14)
        # Three longitudinal ridges with a pinched waist on the projector.
        prev: list[Vec] = []
        for x, outer, peak, inner in [
            (-70, (-190, -30), (-81, 53), (-59, 9)),
            (70, (-156, -21), (-99, 22), (-88, -1)),
            (152, (-147, -23), (-79, 40), (-64, 7)),
            (185, (-133, -17), (-98, 15), (-91, -2)),
        ]:
            row: list[Vec] = [(x, *outer), (x, *peak), (x, *inner)]
            if prev:
                for t, n in enumerate([(0, -1, 1), (0, 1, 1), (0, 0, -1)]):
                    k = (t + 1) % 3
                    b.face((3, 0, 1)[t], [prev[t], row[t], row[k], prev[k]], n)
            else:
                b.face(1, row, (-1, 0, 0), [(0, 1), (0.5, 0), (1, 1)])
            prev = row
        b.face(7, prev, (1, 0, 0), [(0, 1), (0.5, 0), (1, 1)])
        socket(b, (186, -109, 0), 1, 7, 4, 7, 1, 11)
        return p, b
    if key == "ART":
        p, b, q = Part("LCWING"), Part("LCWING"), team()
        # The team panels are the long walls of the tapered foot. Share
        # their corners with the roof and end caps so no daylight shows.
        foot = [(-37, -232, 2), (502, -168, 2), (502, 168, 2), (-37, 232, 2)]
        lip = [(18, -185, 124), (446, -134, 124), (446, 134, 124), (18, 185, 124)]
        p.face(6, lip, (0, 0, 1))
        p.face(1, foot, (0, 0, -1))
        for i, normal in enumerate([(0, -1, 0), (1, 0, 0), (0, 1, 0), (-1, 0, 0)]):
            j = (i + 1) % 4
            wall = p if i % 2 else q
            wall.face(0, [foot[i], foot[j], lip[j], lip[i]], normal)
        # A single sloping battery cradle surrounds the foot of the ram.
        # Leave the front open for the chrome actuator on the centre line.
        casing(p, (-118, 73, 95, 67), (75, 144, 79, 354), 6, 5, floor=1)
        casing(p, (-102, 36, 96, 98), (17, 86, 85, 280), 0, 3, floor=1)
        rod(p, (410, 0, 48), (277, 0, 575), 21, 2, 17, 8, 7)
        rod(p, (410, 0, 48), (346, 0, 302), 30, 7, 26, 8, 0, start_cap=1)
        for side in (-1, 1):
            y = side * 82
            rod(p, (75, y, 74), (347, y, 551), 23, 7, 20, 8, 0)
            rod(p, (38, y, 115), (270, y, 594), 25, 0, 23, 8, 7)
            rod(p, (78, y - side * 22, 108), (78, y + side * 22, 108), 32, 7, 32, 8, 2, start_cap=2)
        # The sloped guide block straddles the sliding barrel below its pivot.
        casing(p, (161, 254, 85, 350), (263, 358, 87, 554), 0, 7, floor=1)
        casing(p, (185, 276, 88, 394), (208, 299, 89, 440), 7, 0, floor=1)
        rod(p, (280, -99, 579), (280, 99, 579), 37, 7, 37, 10, 1, start_cap=1)
        rod(b, (-259, 0, -439), (198, 0, 412), 34, 0, 30, 10, 1, start_cap=1)
        rod(b, (144, 0, 305), (230, 0, 458), 48, 7, 43, 10, 1, start_cap=0)
        return p, b, q
    p, b, t = Part("LCJADE"), Part("LCJADE"), Part("LCJADE")
    rod(p, (0, 0, 0), (0, 0, 24), 69, 7, cap=0, start_cap=1)
    casing(b, (-110, 243, 131, 2), (-152, 222, 75, 105), 0, 3)
    casing(b, (186, 377, 107, 10), (180, 327, 68, 87), 0, 2)
    for side in (-1, 1):
        casing(b, (-72, 178, 29, 78), (-64, 163, 22, 112), 0, 6, side * 67, 1)
        casing(b, (-92, 87, 14, 84), (-80, 75, 11, 115), 1, 13, side * 44, 1)
    rod(t, (-512, 0, 0), (504, 0, 0), 33, 2, 27, 10, 1, start_cap=1)
    # Recoil shroud follows the breech and leaves the team disc exposed.
    rod(t, (-510, 0, 0), (-372, 0, 0), 40, 0, 40, 10, 7, start_cap=7)
    rod(t, (-390, 0, 0), (-357, 0, 0), 43, 7, 34, 10, 1)
    rod(t, (289, 0, 0), (459, 0, 0), 39, 0, 35, 10, 7, start_cap=7)
    socket(t, (504.1, 0, 0), 1, 27, 9, 0, 1, 11)
    end, flags = team(), team()
    end.disc(0, (-513, 0, 0), 32, 0, -1, 8)
    for s in (-1, 1):
        flags.face(0, [(-84, 80 * s, 137), (-74, 110 * s, 87), (113, 80 * s, 82)], (0, s, 1), [(0, 0), (0, 1), (1, 0.5)])
    return p, b, t, end, flags


def parts(name: str) -> tuple[Part, ...]:
    fixed = name.startswith("LCC")
    key = name[3:]
    if key in ("CH1", "CH2"):
        result = lc.chaingun() if key == "CH1" else paired_gun()
    elif key.startswith("SL"):
        result = lc.prism()
        if key == "SL2":
            ribbed(result[0], 196)
    elif key.startswith(("SR", "MR")) or (fixed and key == "AA1"):
        result = rockets(key, fixed)
    elif key.startswith(("SS", "HS", "HL")):
        result = emitters(key)
    elif key != "ART" and key.startswith(("AC", "AR", "AS", "AMR", "AA", "AN", "UFO")):
        result = airborne(key)
    else:
        result = special(key)
    if fixed and key not in ("AA1", "ART") and not key.startswith(("SS", "HS")):
        for p in result:
            p.texture = Part(STEEL).texture
    return result
