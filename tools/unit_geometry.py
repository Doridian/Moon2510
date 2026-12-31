"""Author geometry in thousandths of a tile, with +x forward and +z up.
A Part replaces exactly one node. Only the rig comes from the game.
"""

from __future__ import annotations

import math
import struct
from collections.abc import Sequence
from dataclasses import replace

import msh

Vec = tuple[float, float, float]
UV = tuple[float, float]


def sub(a: Vec, b: Vec) -> Vec:
    return a[0] - b[0], a[1] - b[1], a[2] - b[2]


def cross(a: Vec, b: Vec) -> Vec:
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def dot(a: Vec, b: Vec) -> float:
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def blocks(vertices: list[msh.Vertex]) -> bytes:
    """Four lanes per block, with the reader's normal and position caches."""
    if len(vertices) > 65535:
        raise msh.FormatError("too many vertices for a unit node")
    data = bytearray(((len(vertices) + 3) // 4) * msh.VERTEX_BLOCK)
    normals: dict[Vec, int] = {}
    positions: dict[Vec, int] = {}
    for i, vertex in enumerate(vertices):
        block, lane = i // 4 * msh.VERTEX_BLOCK, i % 4
        for k, value in enumerate((*vertex.position, *vertex.normal, *vertex.uv)):
            struct.pack_into("<f", data, block + k * 16 + lane * 4, value)
        for offset, cache, key in ((0x90, normals, vertex.normal), (0x98, positions, vertex.position)):
            previous = cache.setdefault(key, i)
            struct.pack_into("<H", data, block + offset + lane * 2, previous if previous != i else 0xFFFF)
    return bytes(data)


class Part:
    def __init__(self, material: str, grid: int = 4, *, inset: float = 0.018) -> None:
        self.texture = f"Textures\\{material}.tex".encode()
        self.grid = grid
        self.inset = inset
        self.vertices: list[msh.Vertex] = []
        self.faces = bytearray()
        self.origin: Vec = (0, 0, 0)

    def node(self, rig: msh.Node) -> msh.Node:
        if not self.faces:
            raise msh.FormatError("empty part")
        return replace(
            rig,
            vertices=len(self.vertices),
            texture=self.texture,
            blocks=blocks(self.vertices),
            arrays=[bytes(self.faces), *rig.arrays[1:]],
        )

    def tile_uv(self, tile: int, uv: UV) -> UV:
        u, v = uv
        pad = self.inset
        width = 1 - 2 * pad
        return ((tile % self.grid + pad + width * u) / self.grid, (tile // self.grid + pad + width * v) / self.grid)

    def vertex(self, tile: int, point: Vec, direction: Vec, uv: UV) -> int:
        x, y, z = (p + o for p, o in zip(point, self.origin))
        at = self.tile_uv(tile, uv)
        self.vertices.append(msh.Vertex((x / 1000, y / 1000, z / 1000), direction, at, 0, 65535, 65535))
        return len(self.vertices) - 1

    def face(self, tile: int, points: Sequence[Vec], outside: Vec, uv: list[UV] | None = None) -> None:
        """Convex polygon with automatic clockwise winding and a small bleed margin."""
        if uv is None:
            uv = [(0, 1), (1, 1), (1, 0), (0, 0)]
        a, b, c = points[:3]
        normal = cross(sub(c, a), sub(b, a))
        flip = dot(normal, outside) < 0
        length = math.hypot(*normal) * (-1 if flip else 1)
        if not length or not 0 <= tile < self.grid**2:
            raise ValueError(f"invalid face {tile}: {points}")
        nx, ny, nz = normal
        direction = (nx / length, ny / length, nz / length)
        first = len(self.vertices)
        for point, at in zip(points, uv, strict=True):
            self.vertex(tile, point, direction, at)
        for i in range(1, len(points) - 1):
            j = first + i
            self.faces += struct.pack("<4H", first, j + int(flip), j + int(not flip), 3 if direction[2] > 0.5 else 1)

    def deck(self, tile: int, x0: float, x1: float, y0: float, y1: float, z: float) -> None:
        self.face(tile, [(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)], (0, 0, 1))

    def loft(
        self, bottom: Sequence[Vec], top: Sequence[Vec], sides: list[int], roof: int | None, floor: int | None = None
    ) -> None:
        """Sections run anticlockwise around the z axis, starting at the rear left."""
        for i, tile in enumerate(sides):
            j = (i + 1) % len(bottom)
            dx, dy, _ = sub(bottom[j], bottom[i])
            self.face(tile, [bottom[i], bottom[j], top[j], top[i]], (dy, -dx, 0))
        for ring, tile, up in ((top, roof, 1), (bottom, floor, -1)):
            if tile is None:
                continue
            xs, ys, _ = zip(*ring)
            uv = [((x - min(xs)) / (max(xs) - min(xs)), (max(ys) - y) / (max(ys) - min(ys))) for x, y, _ in ring]
            self.face(tile, ring, (0, 0, up), uv)

    def box(self, x0: float, x1: float, y0: float, y1: float, z0: float, z1: float, side: int, roof: int) -> None:
        y0, y1 = sorted((y0, y1))
        low, high = ([(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)] for z in (z0, z1))
        self.loft(low, high, [side] * 4, roof)

    def disc(self, tile: int, centre: Vec, radius: float, axis: int, sign: int, count: int = 10) -> None:
        points, uv = [], []
        for i in range(count):
            t = math.tau * i / count
            a, b = math.cos(t), math.sin(t)
            offset = [0.0, 0.0, 0.0]
            offset[(axis + 1) % 3], offset[(axis + 2) % 3] = radius * a, radius * b
            x, y, z = (c + d for c, d in zip(centre, offset))
            points.append((x, y, z))
            uv.append((0.5 + 0.5 * a, 0.5 - 0.5 * b))
        self.face(tile, points, ((sign, 0, 0), (0, sign, 0), (0, 0, sign))[axis], uv)


def rect(x0: float, x1: float, half: float, z: float, y: float = 0) -> list[Vec]:
    return [(x0, y - half, z), (x1, y - half, z), (x1, y + half, z), (x0, y + half, z)]


def casing(
    part: Part,
    base: tuple[float, float, float, float],
    cap: tuple[float, float, float, float],
    wall: int,
    roof: int,
    y: float = 0,
    floor: int | None = 3,
) -> None:
    """A sloped housing. Sections give the rear, front, half-width and height."""
    part.loft(rect(*base, y), rect(*cap, y), [wall] * 4, roof, floor)


def rod(
    part: Part,
    start: Vec,
    end: Vec,
    radius: float,
    tile: int,
    tip: float | None = None,
    sides: int = 8,
    cap: int | None = None,
    *,
    start_cap: int | None = None,
) -> None:
    """Tapered strut or barrel, with shared vertices around each end."""
    direction = sub(end, start)
    size = math.hypot(*direction)

    def unit(v: Vec) -> Vec:
        x, y, z = v
        n = math.hypot(x, y, z)
        return x / n, y / n, z / n

    axis = unit(direction)
    a = unit(cross(axis, (0, 0, 1) if abs(axis[2]) < 0.9 else (1, 0, 0)))
    b = cross(axis, a)
    tip = radius if tip is None else tip
    first = len(part.vertices)
    ring: list[Vec] = []
    base: list[Vec] = []
    uv: list[UV] = []
    for i in range(sides + 1):
        t = math.tau * (i % sides) / sides
        c, s = math.cos(t), math.sin(t)
        rx, ry, rz = (c * h + s * k for h, k in zip(a, b))
        slope = (radius - tip) / size
        normal = unit((rx + axis[0] * slope, ry + axis[1] * slope, rz + axis[2] * slope))
        for j, (centre, r) in enumerate(((start, radius), (end, tip))):
            x, y, z = centre
            point = (x + rx * r, y + ry * r, z + rz * r)
            part.vertex(tile, point, normal, (j, i / sides))
            if not j and i < sides and start_cap is not None:
                base.append(point)
            if j and i < sides:
                ring.append(point)
                uv.append((0.5 + 0.5 * c, 0.5 - 0.5 * s))
        if i:
            q = first + 2 * (i - 1)
            flags = 3 if normal[2] > 0.5 else 1
            part.faces += struct.pack("<8H", q, q + 1, q + 3, flags, q, q + 3, q + 2, flags)
    if cap is not None:
        part.face(cap, ring, axis, uv)
    if start_cap is not None:
        part.face(start_cap, base, (-axis[0], -axis[1], -axis[2]), uv)


def shell(
    part: Part,
    sections: Sequence[tuple[float, float, float, float]],
    tile: int,
    roof: int,
    nose: int,
    floor: int = 3,
    y: float = 0,
) -> None:
    """Octagonal cross sections along +x, given as x, half-width, bottom and top."""
    previous: list[Vec] = []
    uv: list[UV] = [(0.18, 1), (0.82, 1), (1, 0.72), (1, 0.29), (0.79, 0), (0.21, 0), (0, 0.29), (0, 0.72)]
    for x, w, z, h in sections:
        ring = [(x, y + (2 * u - 1) * w, z + (1 - v) * (h - z)) for u, v in uv]
        if not previous:
            part.face(tile, ring, (-1, 0, 0), uv)
        else:
            for i, material in enumerate((floor, tile, tile, tile, roof, tile, tile, tile)):
                j = (i + 1) % 8
                _, dy, dz = sub(ring[j], ring[i])
                part.face(material, [previous[i], ring[i], ring[j], previous[j]], (0, dz, -dy))
        previous = ring
    part.face(nose, previous, (1, 0, 0), uv)


def socket(
    p: Part, centre: Vec, sign: int, radius: float, depth: float, rim: int, inner: int, back: int, sides: int = 8
) -> None:
    """Hollow collar on an x-facing surface. The centre is the bottom of the recess."""
    x, y, z = centre
    # Four profile rings and one hard edge inside the lip. Smooth the outer
    # bevel by sharing its rim normals. Winding reverses for rear exhausts.
    first = len(p.vertices)
    for dx, r, tile, nx, nr in [
        (0.0, 1.0, rim, 0.0, 1.0),
        (depth, 0.94, rim, 0.8, 0.6),
        (depth, 0.72, rim, 1.0, 0.0),
        (depth, 0.72, inner, 0.0, -1.0),
        (0.0, 0.72, inner, 0.0, -1.0),
    ]:
        for i in range(sides):
            angle = math.tau * i / sides
            c, s = math.cos(angle), math.sin(angle)
            p.vertex(
                tile,
                (x + sign * dx, y + r * radius * c, z + r * radius * s),
                (sign * nx, nr * c, nr * s),
                (0.5 + 0.49 * r * c, 0.5 + 0.49 * r * s),
            )
    for ring in (0, 1, 3):
        start = first + ring * sides
        for i in range(sides):
            a, b = start + i, start + (i + 1) % sides
            if sign < 0:
                a, b = b, a
            p.faces += struct.pack("<8H", a, a + sides, b + sides, 1, a, b + sides, b, 1)
    p.disc(back, centre, radius * 0.72, 0, sign, sides)
