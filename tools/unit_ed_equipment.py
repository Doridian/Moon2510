"""ED support equipment. Each joint keeps its local origin and animation."""

from __future__ import annotations

from unit_geometry import Part, Vec, casing, rect, rod, shell
from unit_ed import ATLAS, PLATE, PAINT, STEEL, DARK, HATCH, DOOR, MESH, RIBS

EQUIPMENT = (
    "EDCBAN",
    "EDWBAN",
    "EDCRA1",
    "EDCRA2",
    "EDCRA3",
    "EDSACA",
    "EDSBC1",
    "EDSCA",
    "EDSRE1",
    "EDSRE2",
    "EDSSC1",
    "EDSSC2",
    "EDSSC3",
    "EDSUT",
)


def banner(large: bool) -> tuple[Part, ...]:
    p = Part("EDWORN")
    if large:
        p.loft(
            [(-87, 0, 0), (64, -57, 0), (64, 57, 0)], [(-9, 0, 74), (27, -14, 74), (27, 14, 74)], [PLATE] * 3, STEEL, DARK
        )
        rod(p, (13, 0, 74), (13, 0, 88), 19, STEEL, 16, 8, PLATE)
        rod(p, (13, 0, 72), (13, 0, 710), 14, STEEL, 3, cap=PLATE)
        panels = [(-93, 0, -29, 238, 0), (-93, 0, -28, 239, 0), (-94, 0, -30, 237, 0)]
    else:
        p.loft(
            [(-49, -57, -6), (115, 0, -6), (-49, 57, -6)],
            [(-18, -13, 61), (28, 0, 61), (-18, 13, 61)],
            [PLATE] * 3,
            STEEL,
            DARK,
        )
        rod(p, (0, 0, 54), (-14, 0, 71), 11, STEEL, cap=PLATE)
        rod(p, (1, 0, 50), (-115, 0, 184), 7, STEEL, 3, cap=PLATE)
        panels = [(-33, 0, -14, 80, 0), (-34, 0, -66, 28, 0), (-55, 0, -42, 48, 39), (-34, 35, -14, 75, -60)]
    cloth = []
    for i, (left, right, low, high, rake) in enumerate(panels):
        q = Part("Banner", 1, inset=0)
        # The small pennant has a fixed triangular panel beside the mast.
        start = (i if large else (i + 1) % 4) / len(panels)
        for j in range(2):
            points: list[Vec] = []
            uv = []
            for k, v in ((j, 1), (j + 1, 1), (j + 1, 0), (j, 0)):
                t = k / 2
                x = right + (left - right) * t
                if i == 3:
                    x -= 60 * (1 - v) * (1 - t)
                elif i == 2:
                    x += rake * t * v
                points.append((x, 2 if k == 1 else k * 0.5, low + (high - low) * (1 - v)))
                uv.append((start + t / len(panels), float(v)))
            for side in (-1, 1):
                q.face(0, points, (0, side, 0), uv)
        cloth.append(q)
    return p, *cloth


def array(level: int) -> tuple[Part, ...]:
    """Open lattice reflector, bent at the two outer supports."""
    net, feed = Part("EDHEAVY"), Part("EDWORN")
    h = (432, 458, 500)[level - 1]
    span = (467, 476, 481)[level - 1]
    bend = (113, 141, 172)[level - 1]
    stations = [(bend, -span), (bend * 0.31, -span * 0.5), (6, 0), (bend * 0.31, span * 0.5), (bend, span)]
    for (x, y), (u, v) in zip(stations, stations[1:]):
        if level == 3:
            mid = ((x + u) / 2, (y + v) / 2)
            rod(net, (*mid, 0), (*mid, h), 10, STEEL, sides=6, cap=STEEL, start_cap=STEEL)
        for i in range(5):
            z = 7 + (h - 16) * i / 4
            rod(net, (x, y, z), (u, v, z), 11, DARK, sides=5)
    for x, y in stations:
        rod(net, (x, y, 0), (x, y, h), 12, STEEL, sides=6, cap=STEEL, start_cap=STEEL)
    if level == 3:
        t = Part("SideColorB", 1)
        feed.loft(rect(-32, 52, 93, 0), rect(-59, 59, 135, 171), [PLATE] * 4, None, STEEL)
        feed.loft(rect(-59, 59, 135, 171), rect(-59, 59, 135, 342), [RIBS] * 4, None)
        feed.loft(rect(-59, 59, 135, 342), rect(-32, 52, 93, 513), [PLATE] * 4, STEEL)
        rod(t, (48, 0, 261), (204, 0, 261), 96, 0, sides=10, cap=0)
        rod(feed, (198, 0, 261), (571, 0, 261), 36, STEEL, 27)
        casing(feed, (524, 612, 73, 192), (532, 606, 65, 329), PLATE, RIBS)
        rod(feed, (403, 0, 261), (432, 0, 261), 41, STEEL, cap=PLATE)
        return feed, t, net
    for y in (0,) if level == 1 else (-72, 72):
        casing(feed, (0, 182, 42, 143), (0, 82, 35, 307), PLATE, RIBS, y)
        shell(feed, [(12, 39, 141, 192), (324, 37, 141, 192), (395, 46, 141, 241)], PAINT, STEEL, PLATE, y=y)
        rod(feed, (272, y, 167), (313, y, 167), 32, STEEL, 34, 8, PLATE, start_cap=DARK)
    return net, feed


def scanner(level: int) -> tuple[Part, ...]:
    atlas = "EDHEAVY" if level == 1 else ATLAS
    p, main, top = Part(atlas), Part(atlas), Part(atlas)
    casing(p, (-41, 39, 46, 0), (-29, 27, 33, 28), STEEL, PLATE)
    for dish, z, w, r in [(main, 93, 139, 55)] + ([(top, 183, 64, 24)] if level == 3 else []):
        # Frame rails and a rear spine carry the curved panels.
        for s in (-1, 1):
            end = (24, s * w, z - r * 0.65)
            tip = (20, s * w, z + r * 0.67)
            rod(dish, (1, 0, z - r), end, 2.4, STEEL, sides=5)
            rod(dish, (1, 0, z + r), tip, 2.4, STEEL, sides=5)
            rod(dish, (0, 0, z), (22, s * w, z), 3, DARK, sides=6)
            rod(dish, (-3, 0, z - r * 0.51), (17, s * w * 0.74, z), 2, STEEL, sides=5)
        rod(dish, (0, 0, 8 if dish is main else 139), (0, 0, z + r), 5, STEEL, cap=STEEL)
        for s in (-1, 1):
            panel: list[Vec] = [(1, 0, z - r), (24, s * w, z - r * 0.65), (20, s * w, z + r * 0.67), (1, 0, z + r)]
            dish.face(RIBS, panel, (1, 0, 0))
            dish.face(MESH, panel, (-1, 0, 0))
            rod(dish, panel[1], panel[2], 2, STEEL, sides=5)
        length = 72 if level > 1 and dish is main else 36
        for offset in (-24, 24) if length > 36 else (0,):
            dish.box(length - 9, length + 3, -9, 9, z + offset - 8, z + offset + 8, STEEL, PLATE)
            rod(dish, (0, 0, z + offset), (length, 0, z + offset), 4, STEEL, 7, 6, DARK)
    rod(p, (0, 0, 27), (0, 0, 33), 22, DARK, cap=STEEL)
    if level == 1:
        for sy in (-1, 1):
            rod(main, (10, sy * 67, 48), (9, sy * 67, 138), 3, STEEL, cap=PLATE, start_cap=DARK)
        rod(main, (-6, 0, 27), (8, 0, 27), 12, PLATE, cap=STEEL, start_cap=STEEL)
    return (p, main, top) if level == 3 else (p, main)


def claw() -> tuple[Part, ...]:
    p, head, arm, tip, clamp = [Part("EDWORN") for _ in range(5)]
    casing(p, (-85, 146, 122, 3), (-69, 8, 76, 153), RIBS, PLATE)
    rod(p, (-36, -73, 141), (-36, 73, 141), 54, STEEL, cap=HATCH, start_cap=HATCH)
    rod(head, (0, 0, -96), (0, 0, 106), 73, PLATE, 63, 10, PLATE, start_cap=STEEL)
    rod(head, (0, 0, 44), (0, 0, 82), 78, STEEL, cap=RIBS, start_cap=STEEL)
    for s in (-1, 1):
        rod(p, (-44, 65 * s, 140), (-44, 84 * s, 140), 31, STEEL, 26, 10, HATCH)
        rod(head, (0, 66 * s, -73), (0, 66 * s, 89), 12, DARK, 10, 8, STEEL, start_cap=STEEL)
        rod(arm, (0, s * 22, -87), (0, s * 22, 85), 6, STEEL, 5, 6, DARK, start_cap=STEEL)
    rod(head, (0, 0, -51), (0, 0, -28), 87, PLATE, 73, 10, STEEL, start_cap=STEEL)
    for z in (-81, -52):
        rod(head, (0, 0, z), (0, 0, z + 8), 80, STEEL, cap=PLATE, start_cap=DARK)
    for q, r in ((arm, 23), (tip, 17)):
        rod(q, (0, 0, -99), (0, 0, 118), r, STEEL, r - 3, 8, DARK, start_cap=STEEL)
        rod(q, (0, 0, 77), (0, 0, 101), r + 2, PLATE, cap=DARK, start_cap=STEEL)
    rod(clamp, (0, 0, -18), (0, 0, 51), 7, DARK, 3, 6, STEEL, start_cap=STEEL)
    jaws = []
    for s in (-1, 1):
        jaw = Part("EDWORN")
        rod(jaw, (0, 0, 0), (s * 11, 0, 48), 13, PLATE, 7, 6, STEEL, start_cap=STEEL)
        rod(jaw, (s * 11, 0, 46), (0, 0, 74), 8, STEEL, 2, 6, DARK, start_cap=STEEL)
        jaws.append(jaw)
    return p, head, arm, tip, clamp, *jaws


def repair(twin: bool) -> tuple[Part, ...]:
    hub, p, cover, outer, inner = [Part("EDWORN") for _ in range(5)]
    hub.deck(STEEL, -27, 27, -28, 28, 56)
    casing(p, (-159, 134, 135, 3), (-89, 74, 73, 157), RIBS, PLATE)
    casing(p, (-109, 91, 93, 92), (-89, 79, 76, 121), STEEL, PLATE)
    cover.box(-112, 176, -121 if twin else -42, 121 if twin else 42, 38 if twin else 4, 117, PLATE, RIBS)
    casing(cover, (-75, 92, 39, 116), (-61, 81, 32, 143 if twin else 128), STEEL, PLATE)
    for side in (-1, 1):
        rail = side * (106 if twin else 32)
        rod(cover, (-98, rail, 116), (168, rail, 116), 9, STEEL, cap=PLATE, start_cap=DARK)
        rod(cover, (126, rail, 116), (151, rail, 116), 12, DARK, cap=STEEL)
    w, h, end = (67, 33, 339) if twin else (29, 47, 291)
    shell(outer, [(0, w, -h, h), (end, w, -h, h)], STEEL, RIBS, STEEL)
    shell(inner, [(0, w * 0.78, -h * 0.8, h * 0.8), (end + 31, w * 0.78, -h * 0.8, h * 0.8)], PLATE, DOOR, PLATE)
    for s in (-1, 1):
        rod(outer, (5, w * s, 0), (end, w * s, 0), 9, DARK, cap=STEEL)
        p.box(-62, 40, 94 * s, 109 * s, 87, 107, STEEL, DOOR)
    parts = [hub, p, cover, outer, inner]
    for radius in (84, 93) if twin else (55,):
        shaft = Part("EDWORN")
        rod(shaft, (0, 0, 0), (0, 0, 73), 9, STEEL, cap=DARK)
        parts.append(shaft)
        for s in (-1, 1):
            jaw = Part("EDWORN")
            rod(jaw, (0, 0, 0), (s * radius, 0, -23), 6, STEEL, 4, 6)
            rod(jaw, (s * radius, 0, -23), (s * (radius - 18), 0, -78), 5, DARK, 2, 6, STEEL)
            parts.append(jaw)
    return tuple(parts)


def lifter() -> tuple[Part, ...]:
    hub, rack = Part("EDWORN"), Part("EDWORN")
    hub.box(-32, 29, -118, -89, -153, -132, STEEL, PLATE)
    casing(rack, (-269, 205, 159, -153), (-269, 205, 159, -131), STEEL, RIBS)
    rack.deck(DARK, -256, 193, -31, 31, -130)
    for x in range(-245, 190, 36):
        rack.deck(STEEL, x, x + 18, -32, 32, -129)
    clamps = []
    for s in (-1, 1):
        p = Part("EDWORN")
        for x in (-328, 79):
            rod(p, (x, -s * 37, -24), (x, -s * 37, -5), 17, DARK, cap=STEEL)
            casing(p, (x - 24, x + 24, 12, -179), (x - 28, x + 28, 17, -87), PLATE, STEEL, -14 * s)
            casing(p, (x - 27, x + 27, 14, -89), (x - 29, x + 29, 17, -23), PLATE, STEEL, -12 * s)
            rod(p, (x - 26, -s * 14, -88), (x + 26, -s * 14, -88), 18, DARK, cap=STEEL, start_cap=STEEL)
            rod(p, (x, 0, -172), (x, -s * 58, -173), 12, STEEL, 8, 6, DARK)
            rod(p, (x, 0, -37), (x, -s * 54, -16), 11, STEEL, cap=PLATE)
        clamps.append(p)
    return hub, rack, *clamps


def rails() -> tuple[Part, ...]:
    p, frame, slide = Part("EDWORN"), Part("EDWORN"), Part("EDWORN")
    for s in (-1, 1):
        p.box(-451, 96, 148 * s, 193 * s, -54, -4, PLATE, RIBS)
        for x in (-430, -160, 34):
            p.box(x, x + 26, 142 * s, 198 * s, -57, -1, STEEL, RIBS)
        # The slide runs 55 below the column origin. Keep the rail
        # within its sleeve from the stowed pose through full extension.
        y = 167 * s + 16
        casing(frame, (-33, 14, 13, -239), (-33, 14, 13, 1), RIBS, STEEL, y)
        casing(frame, (-462, -19, 21, -158), (-462, -19, 21, -120), PLATE, STEEL, y)
        for z in (-225, -124, -38):
            casing(frame, (-38, 20, 16, z), (-38, 20, 16, z + 10), STEEL, PLATE, y)
        casing(slide, (-546, -111, 12, -97), (-546, -111, 12, -69), PLATE, STEEL, 167 * s)
        rod(slide, (-522, 167 * s, -83), (-548, 167 * s, -83), 14, STEEL, cap=DARK)
        rod(slide, (-515, 167 * s, -68), (-117, 167 * s, -68), 5, DARK, cap=STEEL, start_cap=STEEL)
    return p, frame, slide


def grapple() -> tuple[Part, ...]:
    pivot = Part("EDWORN")
    pivot.deck(STEEL, -192, -175, -8, 8, -201)
    parts = [pivot]
    for x, sign in ((-183, -1), (-238, 1)):
        post, foot = Part("EDHEAVY"), Part("EDHEAVY")
        # A telescoping stem on each moving jaw stays inside the
        # fixed beam when it descends. The three flat pads turn down
        # around the load, leaving the centre clear.
        casing(post, (x - 25, x + 25, 26, -210), (x - 25, x + 25, 26, -8), RIBS, STEEL)
        casing(post, (x - 29, x + 29, 29, -207), (x - 29, x + 29, 29, -187), STEEL, PLATE)
        casing(foot, (x - 19, x + 19, 19, -208), (x - 19, x + 19, 19, -4), STEEL, DARK)
        casing(foot, (x - 81, x + 81, 81, -222), (x - 86, x + 86, 86, -197), STEEL, PLATE)
        for direction in (0, 1, -1):

            def pad(z: float, tip: float, direction: int = direction, x: int = x, sign: int = sign) -> list[Vec]:
                result = []
                dx, dy = (sign, 0) if direction == 0 else (0, direction)
                for length, w, height in [(76, -84, z), (229, -42, tip), (229, 42, tip), (76, 84, z)]:
                    result.append((x + dx * length - dy * w, dy * length + dx * w, height))
                return result

            foot.loft(pad(-222, -278), pad(-198, -265), [STEEL, DARK, STEEL, PLATE], RIBS, STEEL)
        parts.extend((post, foot))
    return tuple(parts)


def parts(name: str) -> tuple[Part, ...]:
    if name.endswith("BAN"):
        return banner(name == "EDCBAN")
    if name.startswith("EDCRA"):
        return array(int(name[-1]))
    if name.startswith("EDSSC"):
        return scanner(int(name[-1]))
    if name.startswith("EDSRE"):
        return repair(name == "EDSRE2")
    return {"EDSACA": lifter, "EDSBC1": claw, "EDSCA": rails, "EDSUT": grapple}[name]()
