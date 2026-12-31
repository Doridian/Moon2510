//! Local presentation only. A pinhole camera looks north with the same
//! inclination as the model shader. A map tile is one unit on each axis.
use super::{Canvas, Player, View, World, heightfield::Heightfield};

const SIN: f32 = 0.70016196;
const COS: f32 = 0.7139841;

pub(super) struct Projection {
    center: [f32; 2],
    focus: [f32; 2],
    focal: f32,
    distance: f32,
    heights: Heightfield,
    ground: f32,
    bounds: [u16; 4],
}

impl Projection {
    pub(super) fn new(
        c: &Canvas,
        world: &World,
        player: Player,
        focus: [f32; 2],
        size: f32,
    ) -> Self {
        let center = [0.5 * c.w, 0.5 * (c.board_top() + c.board_bottom())];
        let focal = c.h * 1.38;
        let distance = focal / size;
        // Extend the visible rectangle at the far plane. Keep extra rows
        // around all edges for cliffs, tall objects and near-plane picking.
        let half = 0.5 * (c.board_bottom() - c.board_top());
        let far = half / (size * (SIN - COS * half / focal));
        let near = half / (size * (SIN + COS * half / focal));
        let wide = center[0] / focal * (distance + COS * far);
        let [x, y] = focus;
        let bounds = [
            (x - wide - 6.).floor() as u16,
            (y - far - 8.).floor() as u16,
            ((x + wide + 6.).ceil() as u16).min(world.land().width()),
            ((y + near + 8.).ceil() as u16).min(world.land().height()),
        ];
        let heights = Heightfield::new(world, player, bounds);
        let ground = heights.sample(focus);
        Self {
            center,
            focus,
            focal,
            distance,
            heights,
            ground,
            bounds,
        }
    }

    pub(super) fn params(&self, c: &Canvas) -> [f32; 3] {
        [
            1. - 2. * self.center[1] / c.h,
            self.focal * c.scale,
            c.h * c.scale,
        ]
    }

    fn project(&self, at: [f32; 2]) -> ([f32; 2], f32) {
        let [x, y] = at;
        let dy = y - self.focus[1];
        let dz = self.heights.sample(at) - self.ground;
        let depth = (self.distance - COS * dy - SIN * dz).max(0.25 * self.distance);
        let scale = self.focal / depth;
        (
            [
                self.center[0] + scale * (x - self.focus[0]),
                self.center[1] + scale * (SIN * dy - COS * dz),
            ],
            scale,
        )
    }

    fn unproject(&self, [x, y]: [f32; 2]) -> [f32; 2] {
        let u = (x - self.center[0]) / self.focal;
        let v = (y - self.center[1]) / self.focal;
        let vertical = (SIN + v * COS).max(0.1);
        // Intersect the pointer ray with the actual visible surface. March
        // from the eye toward the far edge, refining the nearest crossing.
        let ray = |depth: f32| {
            let xy = [
                self.focus[0] + u * depth,
                self.focus[1] + COS * self.distance + (SIN * v - COS) * depth,
            ];
            (
                xy,
                self.ground + SIN * self.distance - vertical * depth - self.heights.sample(xy),
            )
        };
        let mut near = 0.;
        let mut far = (self.ground + SIN * self.distance) / vertical + 1.;
        // Bound the work even if a drag leaves an extreme-aspect viewport.
        let step = (0.25 / (1. + u.abs())).max(far / 2048.);
        while near + step < far {
            if ray(near + step).1 <= 0. {
                far = near + step;
                break;
            }
            near += step;
        }
        for _ in 0..16 {
            let mid = (near + far) * 0.5;
            if ray(mid).1 > 0. {
                near = mid;
            } else {
                far = mid;
            }
        }
        ray((near + far) * 0.5).0
    }
}

impl View {
    pub(in crate::display) fn project_at(&self, [x, y]: [f32; 2]) -> ([f32; 2], f32) {
        if let Some(p) = &self.projection {
            return p.project([x, y]);
        }
        ([self.x + x * self.size, self.y + y * self.size], self.size)
    }

    pub(in crate::display) fn map_at(&self, point: [f32; 2]) -> [f32; 2] {
        if let Some(p) = &self.projection {
            return p.unproject(point);
        }
        [
            (point[0] - self.x) / self.size,
            (point[1] - self.y) / self.size,
        ]
    }

    pub(super) fn bounds(&self, c: &Canvas, w: &World) -> [u16; 4] {
        if let Some(p) = &self.projection {
            return p.bounds;
        }
        let [x0, y0] = self.map_at([0., c.board_top()]);
        let [x1, y1] = self.map_at([c.w, c.board_bottom()]);
        [
            x0.floor() as u16,
            y0.floor() as u16,
            (x1.ceil() as u16).min(w.land().width()),
            (y1.ceil() as u16).min(w.land().height()),
        ]
    }

    pub(super) fn project_ground(&self, c: &mut Canvas, first: usize) {
        let Some(projection) = &self.projection else {
            return;
        };
        c.placements.perspective = Some(projection.params(c));
        // These vertices include terrain, shorelines, ore and the explored
        // fog rim. Preserve their material coordinates and shared corners.
        for vertex in &mut c.vertices[first..] {
            let [x, y] = vertex.pos;
            let at = [
                ((x + 1.) * 0.5 * c.w - self.x) / self.size,
                ((1. - y) * 0.5 * c.h - self.y) / self.size,
            ];
            let ([x, y], size) = projection.project(at);
            vertex.depth_ratio = self.size / size;
            vertex.pos = [2. * x / c.w - 1., 1. - 2. * y / c.h];
        }
    }
}
