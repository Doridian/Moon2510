//! A second projection of the same visible tick as the board.
use super::{
    ATTACK_MOVE, Canvas, Command, GOLD, INK, MOVE, MUTED, OrderMarker, PAPER, PATROL, Player, TOP,
    UNSEEN, Unit, UnitId, View, Visibility, World, art, structure_visible,
};
use moon2510::{land::Land, mission::Layer, world::Pos};
use std::collections::{BTreeMap, BTreeSet};

const PAD: f32 = 6.;
const EXTENT: f32 = 168.;
const DOCK_PAD: f32 = 8.;
const DECK: u32 = 0xe1c993;
const ORE: u32 = 0xffb53f;
const CLIFF: u32 = 0xb2a58e;
const LAVA: u32 = 0xd74712;
const MAX_DETAIL_RUNS: usize = 4096;
const MAX_ORDER_MARKERS: usize = 24;
const STRUCTURE_SIZE: f32 = 6.6;

pub(super) struct Minimap {
    x: f32,
    y: f32,
    w: f32,
    h: f32,
    scale: f32,
    dock_top: Option<f32>,
}

#[cfg(test)]
mod cliff_test;
#[cfg(test)]
mod ridge_test;

#[derive(Clone, Copy, PartialEq, Eq)]
enum Paint {
    Ground(u32),
    Detail(u32),
}

impl Paint {
    fn color(self) -> u32 {
        match self {
            Self::Ground(rgb) | Self::Detail(rgb) => rgb,
        }
    }

    fn dim(self) -> Self {
        self.with((self.color() & 0xfefefe) >> 1)
    }

    /// Ground in sight now, leaning to the green C++ paints it with.
    fn lift(self) -> Self {
        let part = |shift: u32, add: u32| (((self.color() >> shift) & 255) * 3 / 2 + add).min(255);
        self.with(part(16, 0) << 16 | part(8, 40) << 8 | part(0, 0))
    }

    fn with(self, rgb: u32) -> Self {
        match self {
            Self::Ground(_) => Self::Ground(rgb),
            Self::Detail(_) => Self::Detail(rgb),
        }
    }
}

fn ground_color(land: &Land, x: u16, y: u16) -> Paint {
    let b = land.border();
    if x < b || y < b || x >= land.width() - b || y >= land.height() - b {
        return Paint::Ground(0x192932);
    }
    let p = land.points()[usize::from(y) * usize::from(land.width()) + usize::from(x)];
    if p.water > p.height {
        return Paint::Detail(if land.is_lava() { LAVA } else { 0x23618c });
    }
    let base = [
        0x394944, 0x586064, 0x474f52, 0x34433e, 0x405b43, 0x675e44, 0x554f42, 0x2c5042,
    ];
    Paint::Ground(base[usize::from(p.terrain & 7)] + u32::from(p.height / 512) * 0x030303)
}

// Keep narrow channels and ridges at tile resolution within each coarse
// sample. All its anchors belong to the same four-tile vision cell.
fn sample(
    [x, y]: [u16; 2],
    step: u16,
    shade: &impl Fn(u16, u16) -> Paint,
    runs: &mut Vec<(u16, u16, u16, u32)>,
) -> u32 {
    let first = shade(x, y);
    if step == 1 || first == Paint::Ground(UNSEEN) {
        return first.color();
    }
    let mut ground = None;
    let start = runs.len();
    for row in y..y + step {
        let mut left = x;
        let mut paint = shade(x, row);
        for col in x + 1..=x + step {
            let end = col == x + step;
            let next = if end { first } else { shade(col, row) };
            if !end && next == paint {
                continue;
            }
            match paint {
                Paint::Ground(rgb) => {
                    ground.get_or_insert(rgb);
                }
                Paint::Detail(rgb) => runs.push((left, row, col - left, rgb)),
            }
            left = col;
            paint = next;
        }
    }
    // Uniform water and cliff blocks need only their background quad.
    if ground.is_none() && runs[start..].iter().all(|r| r.3 == first.color()) {
        runs.truncate(start);
        return first.color();
    }
    let base = ground.unwrap_or(first.color());
    if runs.len() <= MAX_DETAIL_RUNS {
        return base;
    }
    // A checkerboard would otherwise need a rectangle per tile. Blend
    // the remaining samples by area without drawing beyond the fog cell.
    let area = u32::from(step * step);
    let detail = &runs[start..];
    let count: u32 = detail.iter().map(|r| u32::from(r.2)).sum();
    let mut mixed = 0;
    for shift in [0, 8, 16] {
        let channel = |rgb: u32| (rgb >> shift) & 255u32;
        let sum: u32 = detail.iter().map(|r| channel(r.3) * u32::from(r.2)).sum();
        mixed |= ((sum + channel(base) * (area - count)) / area) << shift;
    }
    runs.truncate(start);
    mixed
}

pub(in crate::display) fn preview(c: &mut Canvas, land: &Land, [x, y]: [f32; 2], extent: f32) {
    let scale = extent / f32::from(land.width().max(land.height()));
    let w = f32::from(land.width()) * scale;
    let h = f32::from(land.height()) * scale;
    let map = Minimap {
        x: x - w / 2.,
        y: y - h / 2.,
        w,
        h,
        scale,
        dock_top: None,
    };
    map.draw_ground(c, land, Layer::Surface, |x, y| ground_color(land, x, y));
    map.decks(c, land, |_| Visibility::Visible);
}

impl Minimap {
    pub(super) fn new(c: &Canvas, land: &Land) -> Self {
        let dock_top = c.dock.filter(|dock| dock.map).map(|_| c.h - 200.);
        let extent = if dock_top.is_some() {
            EXTENT - 2. * DOCK_PAD
        } else {
            EXTENT
        };
        let scale = extent / f32::from(land.width().max(land.height()));
        let w = f32::from(land.width()) * scale;
        let h = f32::from(land.height()) * scale;
        let (x, y) = match dock_top {
            Some(top) => ((EXTENT - w) * 0.5, top + (EXTENT - h) * 0.5),
            None => (c.w - 20. - PAD - w, TOP + 12. + PAD),
        };
        Self {
            x,
            y,
            w,
            h,
            scale,
            dock_top,
        }
    }

    pub(super) fn frame_width(&self) -> f32 {
        // Only the floating map needs extra camera travel at the right edge.
        if self.dock_top.is_some() {
            0.
        } else {
            self.w + 2. * PAD
        }
    }

    pub(super) fn lower_left(&self) -> [f32; 2] {
        if let Some(top) = self.dock_top {
            [0., top + EXTENT]
        } else {
            [self.x - PAD, self.y + self.h + PAD]
        }
    }

    pub(super) fn center(&self, p: Pos) -> [f32; 2] {
        [
            self.x + (f32::from(p.x) + 0.5) * self.scale,
            self.y + (f32::from(p.y) + 0.5) * self.scale,
        ]
    }

    pub(super) fn contains(&self, [x, y]: [f32; 2]) -> bool {
        // The whole frame blocks board input. Only the terrain inside can
        // provide a focus, order target or hover reticle.
        if let Some(top) = self.dock_top {
            return (0. ..EXTENT).contains(&x) && (top..top + EXTENT).contains(&y);
        }
        (self.x - PAD..self.x + self.w + PAD).contains(&x)
            && (self.y - PAD..self.y + self.h + PAD).contains(&y)
    }

    pub(super) fn focus(&self, [x, y]: [f32; 2]) -> Option<[f32; 2]> {
        ((self.x..self.x + self.w).contains(&x) && (self.y..self.y + self.h).contains(&y))
            .then_some([(x - self.x) / self.scale, (y - self.y) / self.scale])
    }

    pub(super) fn combat(&self, c: &mut Canvas, at: Pos, age: u64) {
        let first = c.vertices.len();
        super::contact::ping(c, self.center(at), age);
        let left = 2. * (self.x - PAD) / c.w - 1.;
        let right = 2. * (self.x + self.w + PAD) / c.w - 1.;
        let top = 1. - 2. * (self.y - PAD) / c.h;
        let bottom = 1. - 2. * (self.y + self.h + PAD) / c.h;
        for v in &mut c.vertices[first..] {
            v.pos[0] = v.pos[0].clamp(left, right);
            v.pos[1] = v.pos[1].clamp(bottom, top);
        }
    }

    pub(super) fn reticle(&self, c: &mut Canvas, cursor: [f32; 2], land: &Land) {
        let Some([u, v]) = self.focus(cursor) else {
            return;
        };
        // Snap as for a terrain order, keeping camera drags continuous.
        // Neither layer gives feedback about occupants or traversability.
        let [x, y] = self.center(Pos {
            x: (u as u16).min(land.width() - 1),
            y: (v as u16).min(land.height() - 1),
        });
        // Keep the unit or order marker visible in the center and trim the
        // outer ticks to the dark inset of the frame, including at corners.
        for (dx, dy, room) in [
            (-1., 0., x - self.x),
            (1., 0., self.x + self.w - x),
            (0., -1., y - self.y),
            (0., 1., self.y + self.h - y),
        ] {
            let end = (room + PAD - 2.).min(10.);
            if end >= 7. {
                let at = |d: f32| [x + d * dx, y + d * dy];
                c.line(at(4.5), at(end), 3.5, INK);
                c.line(at(5.25), at(end - 0.75), 1.75, GOLD);
            }
        }
    }

    fn terrain(&self, c: &mut Canvas, world: &World, player: Player, layer: Layer) {
        let land = world.land();
        if layer == Layer::Tunnel {
            self.draw_ground(c, land, layer, |x, y| {
                let at = Pos { x, y };
                Paint::Ground(match Visibility::on(world, player, layer, at) {
                    Visibility::Visible => super::tunnels::ground(world, at),
                    Visibility::Explored => (super::tunnels::ground(world, at) & 0xfefefe) >> 1,
                    Visibility::Unseen => UNSEEN,
                })
            });
            return;
        }
        let ground = |x, y| {
            if world.known_cliff(player, Pos { x, y }) {
                Paint::Detail(CLIFF)
            } else {
                ground_color(land, x, y)
            }
        };
        // On a large map the first explored patch is a few pixels under the
        // camera outline. Lift it out of the dark in the small dock map.
        let bright = self.dock_top.is_some() && world.fog_enabled();
        let shade = |x, y| match Visibility::at(world, player, Pos { x, y }) {
            Visibility::Unseen => Paint::Ground(UNSEEN),
            Visibility::Explored if bright => ground(x, y),
            Visibility::Explored => ground(x, y).dim(),
            Visibility::Visible if bright => ground(x, y).lift(),
            Visibility::Visible => ground(x, y),
        };
        self.draw_ground(c, land, layer, shade);
        if world.builder_skirmish() || world.tutorial_ucs() || world.ed_campaign() || world.lc() {
            self.deposits(c, world, player);
        }
        self.decks(c, land, |p| Visibility::at(world, player, p));
    }

    // A coarse terrain sample would either miss a vein or paint the whole
    // block. Only original deposits need a visibility and depletion check.
    fn deposits(&self, c: &mut Canvas, world: &World, player: Player) {
        let land = world.land();
        let rows = land.points().chunks_exact(usize::from(land.width()));
        let b = usize::from(land.border());
        // A single tile can be narrower than one physical pixel.
        let size = self.scale.max(1. / c.scale);
        for (y, row) in rows
            .enumerate()
            .take(usize::from(land.height()) - b)
            .skip(b)
        {
            for (x, point) in row.iter().enumerate().take(row.len() - b).skip(b) {
                if point.resources == 0 || point.water > point.height {
                    continue;
                }
                let at = Pos {
                    x: x as u16,
                    y: y as u16,
                };
                if world.visible(player, at) && world.resources(at) > 0 {
                    let [u, v] = self.center(at);
                    c.rect(u - size * 0.5, v - size * 0.5, size, size, ORE);
                }
            }
        }
    }

    // The ground sampler can skip both lanes on a 256-tile map.
    // Keep the bridge overlay at full map resolution in previews too.
    fn decks(&self, c: &mut Canvas, land: &Land, visibility: impl Fn(Pos) -> Visibility) {
        let b = land.border();
        for tile in land.bridges() {
            let (x, y) = (tile.x, tile.y);
            if x < b || y < b || x >= land.width() - b || y >= land.height() - b {
                continue;
            }
            let color = match visibility(Pos { x, y }) {
                Visibility::Unseen => continue,
                Visibility::Explored => (DECK & 0xfefefe) >> 1,
                Visibility::Visible => DECK,
            };
            c.rect(
                self.x + f32::from(x) * self.scale,
                self.y + f32::from(y) * self.scale,
                self.scale,
                self.scale,
                color,
            );
        }
    }

    fn draw_ground(
        &self,
        c: &mut Canvas,
        land: &Land,
        layer: Layer,
        shade: impl Fn(u16, u16) -> Paint,
    ) {
        // Bound the sampling cost on large levels. Merge equal neighbours
        // along each scanline to avoid drawing a quad for every tile.
        // Keep every sample inside a single four-tile vision cell.
        // Sample every tunnel tile so narrow passages remain connected.
        let step = if layer == Layer::Tunnel {
            1
        } else {
            land.width()
                .max(land.height())
                .div_ceil(96)
                .next_power_of_two()
        };
        let mut runs = Vec::new();
        for y in (0..land.height()).step_by(usize::from(step)) {
            let mut start = 0;
            let mut color = sample([0, y], step, &shade, &mut runs);
            for x in (step..=land.width()).step_by(usize::from(step)) {
                let next = if x == land.width() {
                    u32::MAX
                } else {
                    sample([x, y], step, &shade, &mut runs)
                };
                if next == color {
                    continue;
                }
                c.rect(
                    self.x + f32::from(start) * self.scale,
                    self.y + f32::from(y) * self.scale,
                    f32::from(x - start) * self.scale,
                    f32::from(step) * self.scale,
                    color,
                );
                start = x;
                color = next;
            }
        }
        // Avoid losing a whole channel between pixel centers. Limit any
        // widening to the same sample, never into a neighbouring fog cell.
        let pixel = 1. / c.scale;
        let span = |at: u16, len: u16| {
            let offset = f32::from(at % step) * self.scale;
            let size = f32::from(len) * self.scale;
            let block = f32::from(step) * self.scale;
            let width = size.max(pixel).min(block);
            let left = (offset - (width - size) * 0.5).clamp(0., block - width);
            (f32::from(at - at % step) * self.scale + left, width)
        };
        for (x, y, width, color) in runs {
            let (u, w) = span(x, width);
            let (v, h) = span(y, 1);
            c.rect(self.x + u, self.y + v, w, h, color);
        }
    }

    fn viewport(&self, c: &Canvas, view: &View) -> [f32; 4] {
        let ratio = self.scale / view.size;
        let x = |u: f32| self.x + ((u - view.x) * ratio).clamp(0., self.w);
        let y = |v: f32| self.y + ((v - view.y) * ratio).clamp(0., self.h);
        [x(0.), y(c.board_top()), x(c.w), y(c.board_bottom())]
    }

    // Clip the whole camera footprint. Clamping each corner individually
    // moves the diagonal edges and loses intersections along the map sides.
    fn frustum(&self, corners: [[f32; 2]; 4]) -> Vec<[f32; 2]> {
        let mut points = Vec::with_capacity(8);
        points.extend(corners.map(|[x, y]| [self.x + x * self.scale, self.y + y * self.scale]));
        let mut clipped = Vec::with_capacity(8);
        for (axis, limit, sign) in [
            (0, self.x, 1.),
            (0, self.x + self.w, -1.),
            (1, self.y, 1.),
            (1, self.y + self.h, -1.),
        ] {
            let Some(mut prev) = points.last().copied() else {
                break;
            };
            clipped.clear();
            for &next in &points {
                let a = (prev[axis] - limit) * sign;
                let b = (next[axis] - limit) * sign;
                // A corner on the boundary is included once, on its own.
                if a * b < 0. {
                    let other = 1 - axis;
                    let t = a / (a - b);
                    let mut intersection = prev;
                    intersection[axis] = limit;
                    intersection[other] += t * (next[other] - prev[other]);
                    clipped.push(intersection);
                }
                if b >= 0. {
                    clipped.push(next);
                }
                prev = next;
            }
            std::mem::swap(&mut points, &mut clipped);
        }
        points
    }

    fn draw_viewport(&self, c: &mut Canvas, view: &View) {
        if view.projection.is_some() {
            let (top, bottom) = (c.board_top(), c.board_bottom());
            let corners = [[0., top], [c.w, top], [c.w, bottom], [0., bottom]];
            let points = self.frustum(corners.map(|p| view.map_at(p)));
            let count = points.len();
            if count >= 3 {
                for i in 0..count {
                    c.line(points[i], points[(i + 1) % count], 1.6, PAPER);
                }
                if view.yaw() != 0. {
                    Self::heading(c, &points, view.camera_delta([0., -1.]));
                }
            }
            return;
        }
        let [left, top, right, bottom] = self.viewport(c, view);
        for y in [top, bottom] {
            c.line([left, y], [right, y], 1.6, PAPER);
        }
        for x in [left, right] {
            c.line([x, top], [x, bottom], 1.6, PAPER);
        }
    }

    // The minimap stays north-up. Attach the arrow to the visible front
    // edge even if the original far corners are both outside the map.
    fn heading(c: &mut Canvas, points: &[[f32; 2]], [fx, fy]: [f32; 2]) {
        let n = points.len() as f32;
        let x = points.iter().map(|p| p[0]).sum::<f32>() / n;
        let y = points.iter().map(|p| p[1]).sum::<f32>() / n;
        // Intersect the forward ray from the clipped polygon's center
        // with each segment that crosses its axis.
        let lateral = |p: [f32; 2]| (p[1] - y) * fx - (p[0] - x) * fy;
        let mut front = 0_f32;
        let mut a = points[points.len() - 1];
        for &b in points {
            let (u, v) = (lateral(a), lateral(b));
            if (u < 0.) != (v < 0.) {
                let t = u / (u - v);
                let dx = a[0] + t * (b[0] - a[0]) - x;
                let dy = a[1] + t * (b[1] - a[1]) - y;
                front = front.max(dx * fx + dy * fy);
            }
            a = b;
        }
        // The whole arrow fits the six-pixel frame, including diagonals.
        let at = |along: f32, across: f32| {
            [
                x + (front + along) * fx - across * fy,
                y + (front + along) * fy + across * fx,
            ]
        };
        for (tip, base, half, color) in [(5.5, -2.5, 4.5, INK), (3.6, -1.3, 2.6, GOLD)] {
            c.tri(at(tip, 0.), at(base, half), at(base, -half), color);
        }
    }

    // Use the occupied cells themselves, so a vehicle in a cutout stays
    // visible. At long range the whole visible mask can be smaller than a dot.
    fn structure(
        &self,
        c: &mut Canvas,
        tiles: impl Iterator<Item = Pos>,
        color: u32,
        outline: bool,
    ) {
        // Footprints are 4x4 bit masks. Keep both passes allocation-free.
        let mut cells = [[0.; 2]; 16];
        let mut count = 0;
        let mut left = f32::MAX;
        let mut top = f32::MAX;
        let mut right = f32::MIN;
        let mut bottom = f32::MIN;
        for tile in tiles {
            let [x, y] = self.center(tile);
            cells[count] = [x, y];
            count += 1;
            left = left.min(x);
            top = top.min(y);
            right = right.max(x);
            bottom = bottom.max(y);
        }
        let cells = &cells[..count];
        if cells.is_empty() {
            return;
        }
        let center = [(left + right) * 0.5, (top + bottom) * 0.5];
        let small = (right - left).max(bottom - top) + self.scale < STRUCTURE_SIZE;
        let size = if small { STRUCTURE_SIZE } else { self.scale };
        let face = if small {
            std::slice::from_ref(&center)
        } else {
            cells
        };
        let r = size * 0.5 + if outline { 1.2 } else { 0. };
        for &[x, y] in face {
            c.rect(x - r, y - r, r * 2., r * 2., color);
        }
        if !outline {
            // Put the dark inset on the closest occupied part of an
            // irregular mask. A bounding-box center can be an open exit.
            let inset = (size * 0.2).min(1.5);
            let span = r - inset;
            let nearest = |[x, y]: [f32; 2]| {
                [
                    center[0].clamp(x - span, x + span),
                    center[1].clamp(y - span, y + span),
                ]
            };
            let distance = |[x, y]: [f32; 2]| (x - center[0]).abs() + (y - center[1]).abs();
            if let Some([x, y]) = face
                .iter()
                .copied()
                .map(nearest)
                .min_by(|a, b| distance(*a).total_cmp(&distance(*b)))
            {
                c.rect(x - inset, y - inset, inset * 2., inset * 2., INK);
            }
        }
    }

    pub(super) fn orders(
        &self,
        c: &mut Canvas,
        world: &World,
        player: Player,
        layer: Layer,
        orders: &BTreeMap<UnitId, OrderMarker>,
    ) {
        // Reserve space for new orders first. A formation converging on a
        // few neighbouring tiles needs only one symbol at minimap scale.
        let mut centers: Vec<[f32; 2]> = Vec::new();
        for pending in [true, false] {
            for (&id, marker) in orders {
                let Some(unit) = world.unit(id) else { continue };
                if unit.player() != player
                    || unit.layer() != layer
                    || !world.visible_unit(player, unit)
                {
                    continue;
                }
                // Only player-specified coordinates or own delivery sites.
                // Never inspect a target or the terrain under the fog.
                let (to, color) = match marker.order {
                    Command::Move { to, .. } | Command::Waypoint { to, .. } => (to, MOVE),
                    Command::Patrol { to, .. } => (to, PATROL),
                    Command::AttackMove { to, .. } => (to, ATTACK_MOVE),
                    Command::Rally { to: Some(to), .. } => (to, GOLD),
                    Command::Harvest { at, .. } => (marker.delivery.unwrap_or(at), GOLD),
                    _ => continue,
                };
                let stops = if marker.route.is_empty() {
                    std::slice::from_ref(&to)
                } else {
                    &marker.route[..]
                };
                for (i, &stop) in stops.iter().enumerate() {
                    if pending != (i >= marker.confirmed)
                        || stop.x >= world.land().width()
                        || stop.y >= world.land().height()
                    {
                        continue;
                    }
                    let [x, y] = self.center(stop);
                    if centers
                        .iter()
                        .any(|[a, b]| (x - a).abs() + (y - b).abs() < 9.)
                    {
                        continue;
                    }
                    centers.push([x, y]);
                    let color = if pending && !marker.route.is_empty() {
                        GOLD
                    } else {
                        color
                    };
                    destination(c, [x, y], color, pending);
                    if centers.len() == MAX_ORDER_MARKERS {
                        return;
                    }
                }
            }
        }
    }

    fn marker(
        &self,
        c: &mut Canvas,
        unit: &Unit,
        stack: Option<Pos>,
        radius: f32,
        gap: f32,
        color: u32,
    ) {
        // Use confirmed positions even while the board is animating a move.
        let [x, y] = self.center(stack.unwrap_or_else(|| unit.pos()));
        let (top, height) = if stack.is_none() {
            (y - radius, 2. * radius)
        } else if unit.airborne() {
            (y - radius - gap, radius)
        } else {
            (y + gap, radius)
        };
        c.rect(x - radius, top, 2. * radius, height, color);
    }

    pub(super) fn draw(
        &self,
        c: &mut Canvas,
        world: &World,
        player: Player,
        view: &View,
        stacks: &BTreeSet<Pos>,
        selected: &BTreeSet<UnitId>,
    ) {
        if self.dock_top.is_none() {
            for (pad, color) in [(PAD, MUTED), (PAD - 1.5, INK)] {
                c.rect(
                    self.x - pad,
                    self.y - pad,
                    self.w + 2. * pad,
                    self.h + 2. * pad,
                    color,
                );
            }
        }
        self.terrain(c, world, player, view.layer);
        for gate in world.gates() {
            if Visibility::on(world, player, view.layer, gate) != Visibility::Unseen {
                let [x, y] = self.center(gate);
                c.rect(x - 3., y - 3., 6., 6., INK);
                c.rect(x - 2., y - 2., 4., 4., super::tunnels::ACCESS);
            }
        }
        self.draw_viewport(c, view);
        // Back every selected vehicle before painting any team dots. Even
        // on a corner tile the outer square fits in the frame's padding.
        for (radius, color) in [(PAD, INK), (PAD - 1., PAPER)] {
            for &id in selected {
                let Some(unit) = world.unit(id) else { continue };
                if unit.player() == player
                    && unit.layer() == view.layer
                    && unit.building().is_none()
                    && !world.lc10_scripted(id)
                {
                    self.marker(c, unit, super::stack_tile(unit, stacks), radius, 0., color);
                }
            }
        }
        // Draw outlines first so one vehicle never erases a neighbour.
        for outline in [true, false] {
            for unit in world.visible_units_on(player, view.layer) {
                let stack = super::stack_tile(unit, stacks);
                let color = if outline {
                    if crate::terminal::teammate(world, player, unit.player()) {
                        art::ALLY
                    } else {
                        INK
                    }
                } else if unit.player() == player {
                    super::ed3::highlight(world, unit).unwrap_or_else(|| art::unit_color(unit))
                } else {
                    art::unit_color(unit)
                };
                let building = unit.building().is_some();
                if building && stack.is_none() {
                    let tiles = unit.tiles().filter(|&at| {
                        structure_visible(world, player, unit.player(), view.layer, at)
                    });
                    self.structure(c, tiles, color, outline);
                    continue;
                }
                let size = if building { STRUCTURE_SIZE * 0.5 } else { 2.3 };
                let r = size + if outline { 1.2 } else { 0. };
                // Separate the halves even when both units share a team color.
                self.marker(c, unit, stack, r, if outline { 0. } else { 0.5 }, color);
            }
        }
    }
}

// Leave the center clear for unit dots. Pending orders have an open
// gold lower edge, including when the order itself is a gold rally flag.
fn destination(c: &mut Canvas, [x, y]: [f32; 2], color: u32, pending: bool) {
    for (width, upper, lower) in [
        (3., INK, INK),
        (1.5, color, if pending { GOLD } else { color }),
    ] {
        for dx in [-4., 4.] {
            let side = [x + dx, y];
            c.line(side, [x, y - 4.], width, upper);
            let end = if pending {
                [x + dx * 0.4, y + 2.4]
            } else {
                [x, y + 4.]
            };
            c.line(side, end, width, lower);
        }
    }
}

#[cfg(test)]
mod tests {
    use super::super::{Camera, visible_orders};
    use super::*;
    use moon2510::world::{Player, Pos};

    fn squares(c: &Canvas, rgb: u32) -> Vec<[f32; 3]> {
        let color = [16, 8, 0].map(|shift| ((rgb >> shift) & 255u32) as f32 / 255.);
        c.vertices
            .as_chunks::<6>()
            .0
            .iter()
            .filter(|q| q[0].color[..3] == color)
            .map(|q| {
                let [x, y] = q[0].pos;
                let [u, v] = q[2].pos;
                [
                    (2. + x + u) * c.w * 0.25,
                    (2. - y - v) * c.h * 0.25,
                    (u - x) * c.w * 0.5,
                ]
            })
            .collect()
    }

    #[test]
    fn dock_centers_the_terrain_and_blocks_input_in_the_margins() -> crate::Result<()> {
        for (width, height) in [(32, 16), (16, 32), (256, 256)] {
            let land = Land::flat(width, height)?;
            let mut c = Canvas::new(1200, 900);
            c.dock.get_or_insert_default().map = true;
            let map = Minimap::new(&c, &land);
            assert_eq!(map.frame_width(), 0.);
            assert_eq!(map.lower_left(), [0., 868.]);
            assert_eq!(map.w.max(map.h), 152.);
            assert_eq!(
                map.focus([84., 784.]),
                Some([f32::from(width) / 2., f32::from(height) / 2.])
            );
            for cursor in [
                [0., 700.],
                [167.99, 867.99],
                [map.x - 1., 784.],
                [map.x + map.w, 784.],
                [84., map.y - 1.],
                [84., map.y + map.h],
            ] {
                assert!(map.contains(cursor));
                assert_eq!(map.focus(cursor), None);
                map.reticle(&mut c, cursor, &land);
                assert!(c.vertices.is_empty());
            }
            for cursor in [[168., 784.], [84., 868.], [84., 699.99]] {
                assert!(!map.contains(cursor));
            }
            let last = Pos {
                x: width - 1,
                y: height - 1,
            };
            assert_eq!(
                map.focus(map.center(last)),
                Some([f32::from(width) - 0.5, f32::from(height) - 0.5])
            );
        }
        Ok(())
    }

    #[test]
    fn dock_keeps_terrain_units_and_orders_without_a_second_frame() -> crate::Result<()> {
        let mut c = Canvas::new(1200, 740);
        c.dock.get_or_insert_default().map = true;
        let mut w = World::new(Land::arena(), 1);
        let p = Player(0);
        let unit = w.spawn(p, Pos { x: 0, y: 8 })?;
        let view = Camera::new(&w, p).view(&c, &w);
        let map = Minimap::new(&c, w.land());
        assert_eq!([map.x, map.y, map.w, map.h], [8., 586., 152., 76.]);
        map.draw(&mut c, &w, p, &view, &view.stacks(&w, p), &BTreeSet::new());
        assert!(squares(&c, MUTED).is_empty());
        assert!(!squares(&c, 0x23618c).is_empty());
        assert!(!squares(&c, art::team(p)).is_empty());
        c.vertices.clear();
        let to = Pos { x: 31, y: 8 };
        let orders = visible_orders(&w, p, None, &[Command::Move { unit, to }]);
        map.orders(&mut c, &w, p, Layer::Surface, &orders);
        let mut expected = Canvas::new(1200, 740);
        destination(&mut expected, map.center(to), MOVE, true);
        assert_eq!(c.vertices.len(), expected.vertices.len());
        for (a, b) in c.vertices.iter().zip(&expected.vertices) {
            assert_eq!((a.pos, a.color), (b.pos, b.color));
        }
        Ok(())
    }

    #[test]
    fn reticle_snaps_to_the_order_tile_without_terrain_or_layer_feedback() {
        let arena = Land::arena();
        let tunnels = crate::terminal::tunnel_fixture();
        let mut c = Canvas::new(1200, 740);
        let map = Minimap::new(&c, &arena);
        let [x, y] = map.center(Pos { x: 11, y: 4 });
        let cursor = [x - map.scale * 0.45, y + map.scale * 0.45];
        // Panning retains the precise focus, even within one tile.
        assert_ne!(map.focus(cursor), map.focus([x, y]));
        map.reticle(&mut c, cursor, &arena);
        assert_eq!(squares(&c, GOLD).len(), 4);
        assert_eq!(squares(&c, INK).len(), 4);
        for vertex in &c.vertices {
            let dx = (1. + vertex.pos[0]) * c.w * 0.5 - x;
            let dy = (1. - vertex.pos[1]) * c.h * 0.5 - y;
            assert!((4.49..=10.01).contains(&dx.abs().max(dy.abs())));
        }
        // Deep water and an open tunnel at the same coordinates look alike.
        let mut other = Canvas::new(1200, 740);
        Minimap::new(&other, tunnels.land()).reticle(&mut other, [x, y], tunnels.land());
        assert_eq!(c.vertices.len(), other.vertices.len());
        for (a, b) in c.vertices.iter().zip(&other.vertices) {
            assert_eq!((a.pos, a.color), (b.pos, b.color));
        }
    }

    #[test]
    fn reticle_ignores_the_frame_and_stays_inside_it_at_every_corner() {
        for (w, h) in [(16, 256), (256, 16), (256, 256)] {
            let land = Land::flat(w, h).unwrap();
            let mut c = Canvas::new(800, 500);
            let map = Minimap::new(&c, &land);
            for cursor in [
                [map.x - 1., map.y],
                [map.x, map.y - 1.],
                [map.x + map.w, map.y],
                [map.x, map.y + map.h],
            ] {
                assert!(map.contains(cursor));
                map.reticle(&mut c, cursor, &land);
                assert!(c.vertices.is_empty());
            }
            for x in [map.x, map.x + map.w - 0.01] {
                for y in [map.y, map.y + map.h - 0.01] {
                    c.vertices.clear();
                    map.reticle(&mut c, [x, y], &land);
                    assert!(squares(&c, GOLD).len() >= 2);
                    assert!(c.vertices.iter().all(|v| {
                        map.contains([(v.pos[0] + 1.) * c.w * 0.5, (1. - v.pos[1]) * c.h * 0.5])
                    }));
                }
            }
        }
    }

    #[test]
    fn skirmish_factories_have_a_hollow_badge_even_at_minimum_scale() -> crate::Result<()> {
        let mut w = World::new(Land::flat(256, 256)?, 12);
        let player = Player(0);
        let factory = Pos { x: 5, y: 5 };
        let id = w.spawn_factory(player, factory)?;
        w.spawn(player, Pos { x: 22, y: 22 })?;
        w.spawn_factory(Player(1), Pos { x: 200, y: 200 })?;
        w.enable_fog()?;
        let mut c = Canvas::new(1200, 740);
        let map = Minimap::new(&c, w.land());
        let view = Camera::new(&w, player).view(&c, &w);
        map.draw(&mut c, &w, player, &view, &BTreeSet::new(), &[id].into());
        assert_eq!(squares(&c, PAPER).len(), 4); // viewport only
        let markers = squares(&c, art::team(player));
        assert_eq!(markers.len(), 2);
        assert!((markers[0][2] - STRUCTURE_SIZE).abs() < 0.001);
        assert!(markers[0][2] > markers[1][2]);
        let [x, y] = map.center(factory);
        assert!(squares(&c, INK).iter().any(|[a, b, side]| {
            (a - x).abs() < 0.001 && (b - y).abs() < 0.001 && *side < markers[0][2]
        }));
        assert!(squares(&c, art::team(Player(1))).is_empty());
        Ok(())
    }

    #[test]
    fn irregular_structure_keeps_the_exit_clear_and_clips_to_sighted_tiles() -> crate::Result<()> {
        let mut w = World::new(Land::flat(32, 32)?, 3);
        let player = Player(0);
        let owner = Player(1);
        w.spawn(player, Pos { x: 1, y: 1 })?;
        w.enable_fog()?;
        let mut c = Canvas::new(1200, 740);
        let map = Minimap::new(&c, w.land());
        // Place an L-shaped pad across the current sight boundary.
        let x = (1..32)
            .find(|&x| !w.visible(player, Pos { x, y: 1 }))
            .unwrap();
        let cells = [
            Pos { x: x - 1, y: 1 },
            Pos { x, y: 1 },
            Pos { x: x - 1, y: 2 },
        ];
        let color = art::team(owner);
        map.structure(&mut c, cells.into_iter(), color, false);
        let markers = squares(&c, color);
        assert_eq!(markers.len(), 3);
        for (at, [a, b, size]) in cells.into_iter().zip(markers) {
            let [u, v] = map.center(at);
            assert!((a - u).abs() < 0.001 && (b - v).abs() < 0.001);
            assert!((size - map.scale).abs() < 0.001);
        }
        c.vertices.clear();
        let visible = cells
            .into_iter()
            .filter(|&at| structure_visible(&w, player, owner, Layer::Surface, at));
        map.structure(&mut c, visible, color, false);
        let clipped = squares(&c, color);
        assert_eq!(clipped.len(), 2);
        let boundary = map.x + f32::from(x) * map.scale;
        assert!(
            clipped
                .iter()
                .all(|[a, _, side]| a + side * 0.5 <= boundary + 0.001)
        );
        Ok(())
    }

    fn check_orders(
        world: &World,
        viewer: Player,
        layer: Layer,
        orders: &BTreeMap<UnitId, OrderMarker>,
        expected: &[(Pos, u32, bool)],
    ) {
        let mut actual = Canvas::new(1200, 740);
        let mut reference = Canvas::new(1200, 740);
        let map = Minimap::new(&actual, world.land());
        map.orders(&mut actual, world, viewer, layer, orders);
        for &(pos, color, pending) in expected {
            destination(&mut reference, map.center(pos), color, pending);
        }
        assert_eq!(actual.vertices.len(), reference.vertices.len());
        for (a, b) in actual.vertices.iter().zip(&reference.vertices) {
            assert_eq!((a.pos, a.color), (b.pos, b.color));
        }
    }

    #[test]
    fn pending_route_and_confirmed_stops_are_private_even_over_fog() -> crate::Result<()> {
        let mut w = World::new(Land::flat(64, 64)?, 9);
        let owner = Player(0);
        let unit = w.spawn(owner, Pos { x: 3, y: 3 })?;
        let a = Pos { x: 15, y: 15 };
        let b = Pos { x: 50, y: 50 };
        let target = w.spawn(Player(1), b)?;
        w.enable_fog()?;
        assert!(!w.visible(owner, b));
        w.issue(owner, Command::Move { unit, to: a })?;
        let waypoint = Command::Waypoint { unit, to: b };
        let orders = visible_orders(&w, owner, None, &[waypoint]);
        check_orders(
            &w,
            owner,
            Layer::Surface,
            &orders,
            &[(b, GOLD, true), (a, MOVE, false)],
        );
        check_orders(&w, Player(1), Layer::Surface, &orders, &[]);
        check_orders(&w, owner, Layer::Tunnel, &orders, &[]);
        w.issue(owner, waypoint)?;
        let active = visible_orders(&w, owner, Some(unit), &[]);
        check_orders(
            &w,
            owner,
            Layer::Surface,
            &active,
            &[(a, MOVE, false), (b, MOVE, false)],
        );
        for input in [Command::Stop { unit }, Command::Attack { unit, target }] {
            let orders = visible_orders(&w, owner, Some(unit), &[input]);
            check_orders(&w, owner, Layer::Surface, &orders, &[]);
        }
        // Never look up a target, even if passed a stale combat marker.
        let stale =
            BTreeMap::from([(unit, OrderMarker::pending(Command::Attack { unit, target }))]);
        check_orders(&w, owner, Layer::Surface, &stale, &[]);
        Ok(())
    }

    #[test]
    fn harvest_markers_switch_with_cargo_and_never_guess_an_unloader() -> crate::Result<()> {
        use crate::display::tests::client;
        let owner = Player(0);
        let other = Player(1);
        let source = Pos { x: 3, y: 5 };
        let factory = Pos { x: 1, y: 4 };
        let mut w = World::new(Land::arena(), 9);
        w.spawn_factory(owner, factory)?;
        let unit = w.spawn(owner, source)?;
        w.spawn(other, Pos { x: 6, y: 4 })?;
        w.enable_fog()?;
        let mut app = client();
        app.selected = [unit].into();
        let harvest = Command::Harvest { unit, at: source };
        app.inputs.push(harvest);
        let pending = app.order_markers(&w, owner);
        check_orders(&w, owner, Layer::Surface, &pending, &[(source, GOLD, true)]);
        check_orders(&w, other, Layer::Surface, &pending, &[]);
        check_orders(&w, owner, Layer::Tunnel, &pending, &[]);

        app.inputs.clear();
        w.issue(owner, harvest)?;
        check_orders(
            &w,
            owner,
            Layer::Surface,
            &app.order_markers(&w, owner),
            &[(source, GOLD, false)],
        );
        w.step()?;
        assert!(w.unit(unit).unwrap().cargo() > 0);
        let returning = app.order_markers(&w, owner);
        assert_eq!(returning[&unit].delivery, Some(factory));
        assert_eq!(returning[&unit].order, harvest);
        check_orders(
            &w,
            owner,
            Layer::Surface,
            &returning,
            &[(factory, GOLD, false)],
        );
        check_orders(&w, other, Layer::Surface, &returning, &[]);
        app.inputs.push(Command::Stop { unit });
        check_orders(
            &w,
            owner,
            Layer::Surface,
            &app.order_markers(&w, owner),
            &[],
        );
        app.inputs.clear();
        w.spawn_factory(owner, Pos { x: 3, y: 3 })?;
        let ambiguous = app.order_markers(&w, owner);
        assert_eq!(ambiguous[&unit].delivery, None);
        check_orders(
            &w,
            owner,
            Layer::Surface,
            &ambiguous,
            &[(source, GOLD, false)],
        );
        Ok(())
    }

    #[test]
    fn patrol_and_attack_move_follow_their_units_plane() {
        let w = crate::terminal::tunnel_fixture();
        let owner = Player(0);
        let at = Pos { x: 5, y: 6 };
        let surface = w.unit_at_on(Layer::Surface, at).unwrap().id();
        let tunnel = w.unit_at_on(Layer::Tunnel, at).unwrap().id();
        let a = Pos { x: 8, y: 6 };
        let b = Pos { x: 12, y: 6 };
        let orders = visible_orders(
            &w,
            owner,
            None,
            &[
                Command::AttackMove {
                    unit: surface,
                    to: a,
                },
                Command::Patrol {
                    unit: tunnel,
                    to: b,
                },
            ],
        );
        check_orders(
            &w,
            owner,
            Layer::Surface,
            &orders,
            &[(a, ATTACK_MOVE, true)],
        );
        check_orders(&w, owner, Layer::Tunnel, &orders, &[(b, PATROL, true)]);
    }

    #[test]
    fn rally_preview_confirms_then_clears_without_a_stale_flag() -> crate::Result<()> {
        let mut w = World::new(Land::flat(32, 32)?, 6);
        let owner = Player(0);
        let unit = w.spawn_factory(owner, Pos { x: 3, y: 4 })?;
        let to = Pos { x: 14, y: 10 };
        let rally = Command::Rally { unit, to: Some(to) };
        let check = |w: &World, inputs: &[Command], expected: &[_]| {
            let orders = visible_orders(w, owner, Some(unit), inputs);
            check_orders(w, owner, Layer::Surface, &orders, expected);
        };
        check(&w, &[rally], &[(to, GOLD, true)]);
        w.issue(owner, rally)?;
        check(&w, &[], &[(to, GOLD, false)]);
        check(&w, &[Command::Rally { unit, to: None }], &[]);
        Ok(())
    }

    #[test]
    fn large_formations_share_markers_and_leave_room_for_pending_moves() -> crate::Result<()> {
        let mut w = World::new(Land::flat(64, 64)?, 6);
        let owner = Player(0);
        let mut selected = Vec::new();
        let mut expected = Vec::new();
        for i in 0..30 {
            let unit = w.spawn(owner, Pos { x: i, y: 0 })?;
            let to = Pos {
                x: 5 + (i % 6) * 8,
                y: 5 + (i / 6) * 8,
            };
            w.issue(owner, Command::Move { unit, to })?;
            selected.push(unit);
            expected.push((to, MOVE, false));
        }
        let to = Pos { x: 50, y: 60 };
        let pending = [
            Command::Move {
                unit: selected[28],
                to,
            },
            Command::Move {
                unit: selected[29],
                to: Pos { x: to.x + 1, ..to },
            },
        ];
        let orders = visible_orders(&w, owner, selected, &pending);
        expected.insert(0, (to, MOVE, true));
        check_orders(
            &w,
            owner,
            Layer::Surface,
            &orders,
            &expected[..MAX_ORDER_MARKERS],
        );
        Ok(())
    }

    fn flooded_map(height: u32, wet: impl Fn(usize, usize) -> bool) -> crate::Result<Land> {
        let n = 256 * height as usize;
        let mut bytes = vec![0; 32 + 7 * n + 4];
        bytes[..4].copy_from_slice(&256u32.to_le_bytes());
        bytes[4..8].copy_from_slice(&height.to_le_bytes());
        for i in 0..n {
            if wet(i % 256, i / 256) {
                bytes[32 + 5 * n + 4 + 2 * i] = 64;
            }
        }
        Ok(Land::parse(&bytes, None)?)
    }

    #[test]
    fn narrow_channels_keep_their_banks_and_follow_fog() -> crate::Result<()> {
        // Neither channel touches the top-left sample of its vision cell.
        let land = flooded_map(32, |x, y| {
            (4..8).contains(&y) && matches!(x, 5 | 6 | 221 | 222)
        })?;
        let mut world = World::new(land, 4);
        let player = Player(0);
        let unit = world.spawn(player, Pos { x: 4, y: 10 })?;
        world.spawn(Player(1), Pos { x: 220, y: 10 })?;
        world.enable_fog()?;
        let mut c = Canvas::new(1200, 740);
        let map = Minimap::new(&c, world.land());
        let water = 0x23618c;
        map.terrain(&mut c, &world, player, Layer::Surface);
        let rows = squares(&c, water);
        assert_eq!(rows.len(), 4);
        for [x, y, width] in rows {
            assert!((x - width / 2. - 1009.28125).abs() < 0.001);
            assert!((width - 1.3125).abs() < 0.001);
            let [col, row] = map.focus([x, y]).unwrap();
            assert!((col - 6.).abs() < 0.001 && (4. ..8.).contains(&row));
        }
        world.issue(
            player,
            Command::Move {
                unit,
                to: Pos { x: 44, y: 10 },
            },
        )?;
        for _ in 0..40 {
            world.step()?;
        }
        c.vertices.clear();
        map.terrain(&mut c, &world, player, Layer::Surface);
        assert!(squares(&c, water).is_empty());
        assert_eq!(squares(&c, (water & 0xfefefe) >> 1).len(), 4);
        Ok(())
    }

    #[test]
    fn single_tile_channels_stay_inside_their_cells_at_every_scale() -> crate::Result<()> {
        let land = flooded_map(32, |x, y| matches!((x, y), (4, 4) | (7, 7)))?;
        for (width, height) in [(800, 500), (1200, 740), (2400, 1480)] {
            let mut c = Canvas::new(width, height);
            let map = Minimap::new(&c, &land);
            map.draw_ground(&mut c, &land, Layer::Surface, |x, y| {
                ground_color(&land, x, y)
            });
            let water = squares(&c, 0x23618c);
            assert_eq!(water.len(), 2);
            for [x, y, size] in water {
                assert!((size - map.scale.max(1. / c.scale)).abs() < 0.001);
                for (center, start) in [(x, map.x), (y, map.y)] {
                    assert!(center - size / 2. >= start + 4. * map.scale - 0.001);
                    assert!(center + size / 2. <= start + 8. * map.scale + 0.001);
                }
            }
        }
        Ok(())
    }

    #[test]
    fn fragmented_coastline_has_a_bounded_detail_budget() -> crate::Result<()> {
        let land = flooded_map(256, |x, y| (x + y).is_multiple_of(2))?;
        let mut c = Canvas::new(1200, 740);
        preview(&mut c, &land, [600., 370.], EXTENT);
        assert!(c.vertices.len() <= 6 * (64 * 64 + MAX_DETAIL_RUNS));
        // Half water, half dry. A top-left point sample would show only blue.
        assert!(!squares(&c, 0x2e5568).is_empty());
        Ok(())
    }

    #[test]
    fn isolated_deposits_survive_subsampling_without_painting_the_cell() -> crate::Result<()> {
        // Two deposits in the same 4x4 sample and one outside our vision.
        let mut bytes = vec![0; 32 + 7 * 256 * 32 + 4];
        bytes[..4].copy_from_slice(&256u32.to_le_bytes());
        bytes[4..8].copy_from_slice(&32u32.to_le_bytes());
        for (x, y) in [(4, 4), (5, 5), (222, 5)] {
            bytes[32 + 4 * 256 * 32 + 256 * y + x] = 80;
        }
        let mut w = World::new(Land::parse(&bytes, None)?, 4);
        let owner = Player(0);
        let unit = w.spawn(owner, Pos { x: 4, y: 6 })?;
        w.spawn(Player(1), Pos { x: 222, y: 6 })?;
        w.enable_fog()?;
        let mut c = Canvas::new(1200, 740);
        let map = Minimap::new(&c, w.land());
        map.deposits(&mut c, &w, owner);
        assert_eq!(c.vertices.len(), 12);
        for (quad, tile) in c.vertices.as_chunks::<6>().0.iter().zip([4, 5]) {
            let [x, y] = map.center(Pos { x: tile, y: tile });
            let [x0, y0] = quad[0].pos;
            let [x1, y1] = quad[2].pos;
            assert!(((x1 - x0) * c.w * 0.5 - 1.).abs() < 0.001);
            assert!(((y0 - y1) * c.h * 0.5 - 1.).abs() < 0.001);
            assert!(((2. + x0 + x1) * c.w * 0.25 - x).abs() < 0.001);
            assert!(((2. - y0 - y1) * c.h * 0.25 - y).abs() < 0.001);
        }
        w.issue(
            owner,
            Command::Move {
                unit,
                to: Pos { x: 40, y: 6 },
            },
        )?;
        for _ in 0..40 {
            w.step()?;
        }
        assert!(w.explored(owner, Pos { x: 5, y: 5 }));
        c.vertices.clear();
        map.deposits(&mut c, &w, owner);
        assert!(c.vertices.is_empty());
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed3_bridge_survives_minimap_subsampling() -> crate::Result<()> {
        let data = crate::Archive::open(std::path::Path::new(&std::env::var("MOON_WD")?))?;
        let (_, land) = data.mission("!ds_edmission3")?;
        let mut w = World::new(land, 12);
        let p = Player(1);
        w.spawn(p, Pos { x: 22, y: 197 })?;
        w.spawn(Player(0), Pos { x: 135, y: 97 })?;
        let mut c = Canvas::new(1200, 740);
        let map = Minimap::new(&c, w.land());
        let count = |c: &Canvas| {
            c.vertices
                .as_chunks::<6>()
                .0
                .iter()
                .filter(|v| v[0].color[..3] == [225. / 255., 201. / 255., 147. / 255.])
                .count()
        };
        map.terrain(&mut c, &w, p, Layer::Surface);
        assert_eq!(count(&c), 72);
        w.enable_fog()?;
        c.vertices.clear();
        map.terrain(&mut c, &w, p, Layer::Surface);
        assert_eq!(count(&c), 24);
        Ok(())
    }

    #[test]
    fn explored_surface_does_not_unmask_or_paint_the_lower_map() {
        let world = crate::terminal::tunnel_fixture();
        let mut c = Canvas::new(1200, 740);
        let map = Minimap::new(&c, world.land());
        // Player 1 only has a surface vehicle. Player 0 has one on each plane.
        for (viewer, layer, visible) in [
            (Player(1), Layer::Tunnel, false),
            (Player(1), Layer::Surface, true),
            (Player(0), Layer::Tunnel, true),
        ] {
            c.vertices.clear();
            map.terrain(&mut c, &world, viewer, layer);
            assert_eq!(
                c.vertices.iter().any(|v| v.color != c.vertices[0].color),
                visible
            );
        }
    }

    #[test]
    fn ore_markers_follow_the_viewers_fog() {
        let game = moon2510::skirmish::builders(4, 0)
            .unwrap()
            .with_fog()
            .unwrap();
        let world = game.world();
        let mut c = Canvas::new(1200, 740);
        let map = Minimap::new(&c, world.land());
        map.terrain(&mut c, world, Player(0), Layer::Surface);
        let ore_rows: Vec<_> = c
            .vertices
            .as_chunks::<6>()
            .0
            .iter()
            .filter(|quad| quad[0].color[..3] == [1., 181. / 255., 63. / 255.])
            .collect();
        assert!(!ore_rows.is_empty());
        for row in ore_rows {
            let x = (row[0].pos[0] + 1.) * c.w * 0.5;
            let y = (1. - row[0].pos[1]) * c.h * 0.5;
            let [u, v] = map.focus([x, y]).unwrap();
            let at = Pos {
                x: u.round() as u16,
                y: v.round() as u16,
            };
            assert!(world.visible(Player(0), at) && world.resources(at) > 0);
        }
    }

    #[test]
    fn selection_marks_only_our_confirmed_positions_below_the_team_dots() -> crate::Result<()> {
        let game = crate::terminal::team_fixture()?;
        let world = game.world();
        let player = Player(0);
        let mut c = Canvas::new(1200, 740);
        let map = Minimap::new(&c, world.land());
        let mut view = Camera::new(world, player).view(&c, world);
        // Include allies and both sighted and hidden enemies. Movement on
        // the board is still halfway between two confirmed positions.
        let selected = world.units().map(Unit::id).collect();
        for unit in world.units() {
            view.offsets.insert(unit.id(), [0.5, -0.5]);
        }
        let stacks = view.stacks(world, player);
        map.draw(&mut c, world, player, &view, &stacks, &BTreeSet::new());
        let original = c.vertices.len();
        let dots = squares(&c, art::team(player));
        c.vertices.clear();
        map.draw(&mut c, world, player, &view, &stacks, &selected);
        assert_eq!(c.vertices.len(), original + 2 * 2 * 6);
        assert_eq!(squares(&c, art::team(player)), dots);
        let paper = squares(&c, PAPER);
        assert_eq!(paper.len(), 6); // viewport and two vehicles
        for (y, &[x, v, width]) in [3, 4].into_iter().zip(&paper[4..]) {
            let [u, row] = map.center(Pos { x: 3, y });
            assert!((x - u).abs() < 0.001 && (v - row).abs() < 0.001);
            assert!((width - 10.).abs() < 0.001);
        }
        let rgb = |value: u32| [16, 8, 0].map(|s| ((value >> s) & 255u32) as f32 / 255.);
        let last = c
            .vertices
            .iter()
            .rposition(|v| v.color[..3] == rgb(PAPER))
            .unwrap();
        let first = c
            .vertices
            .iter()
            .position(|v| v.color[..3] == rgb(art::team(player)))
            .unwrap();
        assert!(last < first);
        Ok(())
    }

    #[test]
    fn selection_stays_on_the_selected_units_layer() {
        let world = crate::terminal::tunnel_fixture();
        let player = Player(0);
        let selected = world
            .visible_units_on(player, Layer::Tunnel)
            .map(Unit::id)
            .collect();
        let mut c = Canvas::new(1200, 740);
        let map = Minimap::new(&c, world.land());
        let mut camera = Camera::new(&world, player);
        for (layer, count) in [(Layer::Tunnel, 5), (Layer::Surface, 4)] {
            c.vertices.clear();
            camera.layer = layer;
            let view = camera.view(&c, &world);
            map.draw(
                &mut c,
                &world,
                player,
                &view,
                &view.stacks(&world, player),
                &selected,
            );
            assert_eq!(squares(&c, PAPER).len(), count);
        }
    }

    #[test]
    fn trapezoid_clips_to_map_sides_at_the_actual_intersections() {
        let map = Minimap {
            x: 12.,
            y: 20.,
            w: 100.,
            h: 100.,
            scale: 2.,
            dock_top: None,
        };
        let points = map.frustum([[-10., 0.], [60., 0.], [30., 60.], [20., 60.]]);
        assert_eq!(points.len(), 6);
        for [x, y] in [
            [12., 20.],
            [112., 20.],
            [12., 60.],
            [112., 60.],
            [42., 120.],
            [82., 120.],
        ] {
            assert!(
                points
                    .iter()
                    .any(|&[u, v]| (x - u).abs() < 0.001 && (y - v).abs() < 0.001)
            );
        }
        let outside = map.frustum([[60., 0.], [90., 0.], [80., 30.], [70., 30.]]);
        assert!(outside.is_empty());
    }

    #[test]
    fn perspective_minimap_tracks_the_wider_far_edge_and_clips_at_corners() -> crate::Result<()> {
        let world = World::new(Land::flat(128, 128)?, 0);
        let mut camera = Camera::new(&world, Player(0));
        camera.perspective = true;
        let mut c = Canvas::new(1200, 740);
        let map = Minimap::new(&c, world.land());
        for focus in [[64., 64.], [0.5, 127.5], [127.5, 0.5]] {
            camera.focus = focus;
            let view = camera.view(&c, &world);
            c.vertices.clear();
            map.draw_viewport(&mut c, &view);
            let lines = c.vertices.as_chunks::<6>().0;
            assert!(lines.len() >= 3);
            if focus == [64., 64.] {
                assert_eq!(lines.len(), 4);
                let width = |i: usize| (lines[i][1].pos[0] - lines[i][0].pos[0]).abs();
                assert!(width(0) > width(2));
            }
            for v in &c.vertices {
                let x = (v.pos[0] + 1.) * c.w * 0.5;
                let y = (1. - v.pos[1]) * c.h * 0.5;
                assert!((map.x - 1. ..=map.x + map.w + 1.).contains(&x));
                assert!((map.y - 1. ..=map.y + map.h + 1.).contains(&y));
            }
        }
        Ok(())
    }

    #[test]
    fn rotated_arrow_faces_screen_up_on_the_map_at_quarter_and_eighth_turns() -> crate::Result<()> {
        use std::f32::consts::{FRAC_1_SQRT_2, FRAC_PI_2, FRAC_PI_4};
        let world = World::new(Land::flat(128, 128)?, 0);
        let mut camera = Camera::new(&world, Player(0));
        let mut c = Canvas::new(1200, 740);
        let map = Minimap::new(&c, world.land());
        for (yaw, forward) in [(FRAC_PI_2, [-1., 0.]), (FRAC_PI_4, [-FRAC_1_SQRT_2; 2])] {
            camera.yaw = yaw;
            camera.perspective = true;
            for focus in [[64., 64.], [0.5, 0.5]] {
                camera.focus = focus;
                let view = camera.view(&c, &world);
                c.vertices.clear();
                map.draw_viewport(&mut c, &view);
                let pixel = |[x, y]: [f32; 2]| [(1. + x) * c.w * 0.5, (1. - y) * c.h * 0.5];
                assert!(c.vertices.iter().all(|v| map.contains(pixel(v.pos))));
                let [tip, left, right] = c.vertices.last_chunk::<3>().unwrap();
                let [tip, left, right] = [tip, left, right].map(|v| pixel(v.pos));
                let far = view.map_at([c.w * 0.5, c.board_top()]);
                for axis in 0..2 {
                    let base = (left[axis] + right[axis]) * 0.5;
                    assert!((tip[axis] - base - 4.9 * forward[axis]).abs() < 0.002);
                    if focus == [64., 64.] {
                        let edge = [map.x, map.y][axis] + far[axis] * map.scale;
                        assert!((tip[axis] - edge - 3.6 * forward[axis]).abs() < 0.01);
                    }
                }
            }
            // Overhead mode ignores any stored perspective yaw.
            camera.perspective = false;
            c.vertices.clear();
            let view = camera.view(&c, &world);
            map.draw_viewport(&mut c, &view);
            assert_eq!(c.vertices.len(), 4 * 6);
        }
        Ok(())
    }

    #[test]
    fn minimum_window_clips_the_viewport_and_keeps_corners_reachable() {
        let mut c = Canvas::new(800, 500);
        for (width, height) in [(96, 96), (16, 256), (256, 16), (256, 256)] {
            let mut world = World::new(Land::flat(width, height).unwrap(), 0);
            let corner = Pos { x: width - 1, y: 0 };
            let unit = world.spawn(Player(0), corner).unwrap();
            world
                .spawn(
                    Player(1),
                    Pos {
                        x: 0,
                        y: height - 1,
                    },
                )
                .unwrap();
            let mut camera = Camera::new(&world, Player(0));
            for zoom in [1., 3.] {
                camera.zoom = zoom;
                let view = camera.view(&c, &world);
                assert_eq!(view.pick(&c, &world, view.center(corner)), Some(corner));
                let map = view.minimap.as_ref().unwrap();
                let [l, t, r, b] = map.viewport(&c, &view);
                assert!(l >= map.x && l < r && b > t && b <= map.y + map.h);
                assert_eq!((t, r), (map.y, map.x + map.w));
                c.vertices.clear();
                map.draw(
                    &mut c,
                    &world,
                    Player(0),
                    &view,
                    &view.stacks(&world, Player(0)),
                    &[unit].into(),
                );
                assert_eq!(squares(&c, PAPER).len(), 5);
                assert!(c.vertices.iter().all(|v| {
                    let x = (1. + v.pos[0]) * c.w * 0.5;
                    let y = (1. - v.pos[1]) * c.h * 0.5;
                    (map.x - PAD - 0.001..=map.x + map.w + PAD + 0.001).contains(&x)
                        && (map.y - PAD - 0.001..=map.y + map.h + PAD + 0.001).contains(&y)
                        && (c.board_top()..c.board_bottom()).contains(&y)
                }));
            }
        }
    }

    #[test]
    fn zoomed_arena_draws_water_and_both_teams() {
        let mut c = Canvas::new(1200, 740);
        let mut world = World::new(Land::arena(), 1);
        world.spawn(Player(0), Pos { x: 0, y: 8 }).unwrap();
        world.spawn(Player(1), Pos { x: 31, y: 8 }).unwrap();
        let mut camera = Camera::new(&world, Player(0));
        assert!(camera.view(&c, &world).minimap.is_none());
        camera.zoom = 2.;
        let view = camera.view(&c, &world);
        let map = view.minimap.as_ref().unwrap();
        assert_eq!(map.w, map.h * 2.);
        map.draw(
            &mut c,
            &world,
            Player(0),
            &view,
            &view.stacks(&world, Player(0)),
            &BTreeSet::new(),
        );
        for rgb in [0x23618c, art::team(Player(0)), art::team(Player(1))] {
            let color = [16, 8, 0].map(|shift| ((rgb >> shift) & 255u32) as f32 / 255.);
            assert!(c.vertices.iter().any(|v| v.color[..3] == color));
        }
    }
}

#[test]
fn combat_pulses_stay_inside_minimap_frame_at_map_corners() {
    let mut c = Canvas::new(1200, 740);
    let land = Land::flat(128, 64).unwrap();
    let map = Minimap::new(&c, &land);
    for x in [0, 127] {
        for y in [0, 63] {
            map.combat(&mut c, Pos { x, y }, 40);
        }
    }
    assert!(!c.vertices.is_empty());
    for v in c.vertices {
        let x = (1. + v.pos[0]) * c.w * 0.5;
        let y = (1. - v.pos[1]) * c.h * 0.5;
        assert!((map.x - PAD - 0.001..=map.x + map.w + PAD + 0.001).contains(&x));
        assert!((map.y - PAD - 0.001..=map.y + map.h + PAD + 0.001).contains(&y));
    }
}
