//! Local presentation only. The map turns clockwise about the focus before
//! the camera pitch used by the model shader. A tile is one unit on each axis.
use super::{Camera, Canvas, Layer, Player, View, World, heightfield::Heightfield};
use crate::display::facing::Facing;

const SIN: f32 = 0.70016196;
const COS: f32 = 0.7139841;

// Map and camera both use positive Y down. Share one pair of trigonometric
// values across the terrain vertices, pointer rays and shadow direction.
struct Rotation {
    sin: f32,
    cos: f32,
}

impl Rotation {
    fn new(yaw: f32) -> Self {
        let (sin, cos) = yaw.sin_cos();
        Self { sin, cos }
    }

    fn to_camera(&self, [x, y]: [f32; 2]) -> [f32; 2] {
        [self.cos * x - self.sin * y, self.sin * x + self.cos * y]
    }

    fn to_world(&self, [x, y]: [f32; 2]) -> [f32; 2] {
        [self.cos * x + self.sin * y, self.cos * y - self.sin * x]
    }
}

pub(super) struct Projection {
    pub(super) yaw: f32,
    rotation: Rotation,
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
        yaw: f32,
    ) -> Self {
        let rotation = Rotation::new(yaw);
        let center = [0.5 * c.w, 0.5 * (c.board_top() + c.board_bottom())];
        let focal = c.h * 1.38;
        let distance = focal / size;
        // Extend the visible rectangle at the far plane. Keep extra rows
        // around all edges for cliffs, tall objects and near-plane picking.
        let half = 0.5 * (c.board_bottom() - c.board_top());
        let far = half / (size * (SIN - COS * half / focal));
        let near = half / (size * (SIN + COS * half / focal));
        let wide = center[0] / focal * (distance + COS * far);
        // The far edge reaches farther from the focus than the near one.
        // Rotate all four corners of the padded footprint back onto the map.
        let [x, y] = focus;
        let [mut left, mut top, mut right, mut bottom] = [x, y, x, y];
        for u in [-wide - 6., wide + 6.] {
            for v in [-far - 8., near + 8.] {
                let [dx, dy] = rotation.to_world([u, v]);
                left = left.min(x + dx);
                top = top.min(y + dy);
                right = right.max(x + dx);
                bottom = bottom.max(y + dy);
            }
        }
        let bounds = [
            (left.floor() as u16).min(world.land().width()),
            (top.floor() as u16).min(world.land().height()),
            (right.ceil() as u16).min(world.land().width()),
            (bottom.ceil() as u16).min(world.land().height()),
        ];
        let heights = Heightfield::new(world, player, bounds);
        let ground = heights.sample(focus);
        Self {
            yaw,
            rotation,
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
        let [dx, dy] = self
            .rotation
            .to_camera([x - self.focus[0], y - self.focus[1]]);
        let dz = self.heights.sample(at) - self.ground;
        let depth = (self.distance - COS * dy - SIN * dz).max(0.25 * self.distance);
        let scale = self.focal / depth;
        (
            [
                self.center[0] + scale * dx,
                self.center[1] + scale * (SIN * dy - COS * dz),
            ],
            scale,
        )
    }

    fn pointer_ray(&self, [x, y]: [f32; 2]) -> ([f32; 2], [f32; 2], f32) {
        let u = (x - self.center[0]) / self.focal;
        let v = (y - self.center[1]) / self.focal;
        let vertical = (SIN + v * COS).max(0.1);
        let origin = self.rotation.to_world([0., COS * self.distance]);
        let direction = self.rotation.to_world([u, SIN * v - COS]);
        (origin, direction, vertical)
    }

    /// Solve the pointer ray backwards from a fixed surface point. Moving
    /// the focus also lifts or lowers the camera on uneven terrain.
    pub(super) fn focus_for(&self, cursor: [f32; 2], point: [f32; 2]) -> Option<[f32; 2]> {
        let [left, top, right, bottom] = self.bounds.map(f32::from);
        let cached = |[x, y]: [f32; 2]| (left..=right).contains(&x) && (top..=bottom).contains(&y);
        if !cached(point) {
            return None;
        }
        let ([ox, oy], [dx, dy], vertical) = self.pointer_ray(cursor);
        let height = self.heights.sample(point);
        let focus_at = |z: f32| {
            let depth = (z + SIN * self.distance - height) / vertical;
            [point[0] - ox - dx * depth, point[1] - oy - dy * depth]
        };
        // Try the current elevation first. On a slope bisect the range of
        // possible corner heights in tiles, using only the visible cache.
        let (mut low, mut high) = (0., f32::from(u16::MAX) / 256.);
        let mut z = self.ground;
        for _ in 0..26 {
            let focus = focus_at(z);
            let delta = self.heights.sample(focus) - z;
            if delta.abs() < 0.000002 {
                break;
            }
            if delta > 0. {
                low = z;
            } else {
                high = z;
            }
            z = 0.5 * (low + high);
        }
        let focus = focus_at(z);
        cached(focus).then_some(focus)
    }

    fn unproject(&self, [x, y]: [f32; 2]) -> [f32; 2] {
        // Intersect the pointer ray with the actual visible surface. March
        // from the eye toward the far edge, refining the nearest crossing.
        let ([ox, oy], [dx, dy], vertical) = self.pointer_ray([x, y]);
        let u = (x - self.center[0]) / self.focal;
        let ray = |depth: f32| {
            let xy = [
                self.focus[0] + ox + dx * depth,
                self.focus[1] + oy + dy * depth,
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

impl Camera {
    /// Right and down in camera tiles, converted to a map displacement.
    pub(in crate::display) fn camera_delta(&self, delta: [f32; 2]) -> [f32; 2] {
        if self.perspective && self.layer == Layer::Surface {
            Rotation::new(self.yaw).to_world(delta)
        } else {
            delta
        }
    }
}

impl View {
    pub(in crate::display) fn yaw(&self) -> f32 {
        self.projection.as_ref().map_or(0., |p| p.yaw)
    }

    /// A pose measured on the map, as this board has to draw it. The camera's
    /// turn is added later.
    pub(in crate::display) fn facing(&self, facing: Facing) -> Facing {
        if self.projection.is_some() {
            facing
        } else {
            facing.overhead()
        }
    }

    pub(super) fn camera_delta(&self, delta: [f32; 2]) -> [f32; 2] {
        self.projection
            .as_ref()
            .map_or(delta, |p| p.rotation.to_world(delta))
    }

    pub(in crate::display) fn project_at(&self, [x, y]: [f32; 2]) -> ([f32; 2], f32) {
        if let Some(p) = &self.projection {
            return p.project([x, y]);
        }
        ([self.x + x * self.size, self.y + y * self.size], self.size)
    }

    // Keep stacked symbols above/below one another in camera space.
    // Moving a quarter tile before projection keeps both clickable,
    // including on the foreshortened far side of the board.
    pub(super) fn tile_symbol(
        &self,
        tile: moon2510::world::Pos,
        offset: f32,
        scale: f32,
    ) -> ([f32; 2], f32) {
        let [dx, dy] = self.camera_delta([0., offset]);
        let (center, size) =
            self.project_at([f32::from(tile.x) + 0.5 + dx, f32::from(tile.y) + 0.5 + dy]);
        (center, size * scale)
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
        c.placements.yaw = projection.yaw;
        c.placements.surface = first..c.vertices.len();
        // Terrain lighting used map coordinates. Models and shadows are
        // drawn after projection and need the same sun in camera space.
        let [x, y, z] = c.placements.light.direction;
        let [x, y] = projection.rotation.to_camera([x, y]);
        c.placements.light.direction = [x, y, z];
        self.project_map_vertices(c, first);
    }

    // Ground marks use the terrain projection without extending the terrain
    // depth pass or rotating the camera-space sun a second time.
    pub(super) fn project_map_vertices(&self, c: &mut Canvas, first: usize) {
        let Some(projection) = &self.projection else {
            return;
        };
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

#[cfg(test)]
mod tests {
    use super::*;
    use moon2510::{land::Land, world::Pos};
    use std::f32::consts::{FRAC_PI_2, FRAC_PI_4, PI};

    fn close(actual: [f32; 2], expected: [f32; 2]) {
        for (a, b) in actual.into_iter().zip(expected) {
            assert!((a - b).abs() < 0.001, "{actual:?} != {expected:?}");
        }
    }

    #[test]
    fn far_stack_centers_pick_the_occupied_tile_and_match_impact_positions() {
        use crate::display::facing::Flash;
        let w = World::new(Land::flat(64, 64).unwrap(), 12);
        let c = Canvas::new(1200, 740);
        let mut camera = Camera::new(&w, Player(0));
        camera.perspective = true;
        let tile = Pos { x: 32, y: 32 };
        for yaw in [0., FRAC_PI_4, FRAC_PI_2, PI] {
            camera.yaw = yaw;
            let [dx, dy] = camera.camera_delta([0., 6.]);
            let v = camera.focused(&c, &w, [32.5 + dx, 32.5 + dy]);
            for offset in [-0.25, 0.25] {
                let (at, size) = v.tile_symbol(tile, offset, 0.5);
                assert_eq!(v.pick(&c, &w, at), Some(tile));
                assert!((at[1] - v.center(tile)[1]) * offset > 0.);
                assert!(size < v.size * 0.5);
                assert_eq!(
                    v.impact_symbol(&Flash {
                        tile,
                        age: 0,
                        kind: (),
                        offset,
                        scale: 0.5
                    }),
                    (at, size)
                );
            }
        }
    }

    #[test]
    fn camera_rotation_projects_the_same_tracks_and_wakes_as_the_terrain() -> crate::Result<()> {
        use crate::display::tests::client;
        use moon2510::world::Command;
        let viewer = Player(0);
        let from = Pos { x: 12, y: 7 };
        let to = Pos { x: 13, y: 7 };
        for ship in [false, true] {
            let mut world = if ship {
                crate::terminal::ship_fixture()?.world().clone()
            } else {
                let mut w = World::new(Land::flat(32, 32)?, 1);
                w.spawn(viewer, from)?;
                w
            };
            let unit = world.unit_at(from).unwrap().id();
            world.issue(viewer, Command::Move { unit, to })?;
            let mut app = client();
            app.headings = Default::default();
            app.headings.observe(&world, viewer, Layer::Surface);
            for _ in 0..32 {
                world.step()?;
                app.headings.observe(&world, viewer, Layer::Surface);
                if world.unit(unit).unwrap().pos() == to {
                    break;
                }
            }
            app.phase = 1.;
            app.camera.perspective = true;
            app.camera.layer = Layer::Surface;
            for yaw in [FRAC_PI_4, FRAC_PI_2, PI] {
                app.camera.yaw = yaw;
                let mut c = Canvas::new(1200, 740);
                let mut view = app.camera.focused(&c, &world, [13., 7.5]);
                view.project_ground(&mut c, 0);
                let light = c.placements.light.direction;
                app.ground_marks(&mut c, &view, &world, viewer);
                assert!(!c.vertices.is_empty(), "ship={ship}, yaw={yaw}");
                assert_eq!(light, c.placements.light.direction);
                assert_eq!(c.placements.surface, 0..0);
                let mut flat = Canvas::new(1200, 740);
                let lens = view.projection.take();
                view.x = 600. - 13. * view.size;
                view.y = 370. - 7.5 * view.size;
                app.ground_marks(&mut flat, &view, &world, viewer);
                assert_eq!(flat.vertices.len(), c.vertices.len());
                let pixel = |p: [f32; 2]| [(1. + p[0]) * 600., (1. - p[1]) * 370.];
                for (a, b) in flat.vertices.iter().zip(&c.vertices) {
                    let at = view.map_at(pixel(a.pos));
                    let (xy, size) = lens.as_ref().unwrap().project(at);
                    close(pixel(b.pos), xy);
                    assert!((b.depth_ratio - view.size / size).abs() < 0.001);
                    assert_eq!(a.color, b.color);
                }
            }
        }
        Ok(())
    }

    #[test]
    fn clockwise_yaw_turns_map_east_down_and_camera_right_north() {
        let w = World::new(Land::flat(64, 64).unwrap(), 12);
        let mut camera = Camera::new(&w, Player(0));
        camera.yaw = FRAC_PI_2;
        let c = Canvas::new(1200, 740);
        for (perspective, layer) in [(false, Layer::Surface), (true, Layer::Tunnel)] {
            camera.perspective = perspective;
            camera.layer = layer;
            assert_eq!(camera.view(&c, &w).yaw(), 0.);
            assert_eq!(camera.camera_delta([2., 3.]), [2., 3.]);
        }
        camera.layer = Layer::Surface;
        camera.perspective = true;
        let view = camera.view(&c, &w);
        assert_eq!(view.yaw(), FRAC_PI_2);
        close(camera.camera_delta([1., 0.]), [0., -1.]);
        close(camera.camera_delta([0., 1.]), [1., 0.]);
        let ([x, y], size) = view.project_at([32., 32.]);
        close(view.project_at([32., 31.]).0, [x + size, y]);
        let ([east_x, east_y], east_size) = view.project_at([33., 32.]);
        close([east_x, east_y], [x, y + SIN * east_size]);
        assert!(east_size > size);
    }

    #[test]
    fn rotated_frustum_includes_far_corners_and_round_trips_picking() {
        let w = World::new(Land::flat(256, 256).unwrap(), 12);
        let mut c = Canvas::new(2560, 1080);
        c.no_hud = true;
        for yaw in [0., FRAC_PI_2, PI, -FRAC_PI_4, 2.2] {
            let p = Projection::new(&c, &w, Player(0), [128., 128.], 32., yaw);
            assert_eq!(p.focus_for(p.center, [0., 0.]), None);
            assert_eq!(p.focus_for([c.w * 10., c.h * 0.5], p.focus), None);
            let [left, top, right, bottom] = p.bounds.map(f32::from);
            for x in [0., c.w * 0.5, c.w] {
                for y in [0., c.h * 0.5, c.h] {
                    let at = p.unproject([x, y]);
                    assert!((left..right).contains(&at[0]));
                    assert!((top..bottom).contains(&at[1]));
                    let ([px, py], _) = p.project(at);
                    assert!((px - x).abs() < 0.01 && (py - y).abs() < 0.01);
                }
            }
        }
    }

    #[test]
    fn rotated_ray_finds_raised_ground_and_the_light_turns_with_the_mesh() {
        let mut w = World::new(Land::basin(), 12);
        w.spawn(Player(0), Pos { x: 10, y: 10 }).unwrap();
        let mut camera = Camera::new(&w, Player(0));
        camera.perspective = true;
        camera.yaw = -FRAC_PI_4;
        let mut c = Canvas::new(1200, 740);
        let view = camera.view(&c, &w);
        let at = [11.25, 12.5];
        let projection = view.projection.as_ref().unwrap();
        assert!(projection.heights.sample(at) > projection.ground);
        close(view.map_at(view.project_at(at).0), at);
        c.placements.light.direction = [0.8, 0., 0.6];
        c.rect(0., 0., 1., 1., 0);
        let first = c.vertices.len();
        c.rect(
            view.x + at[0] * view.size,
            view.y + at[1] * view.size,
            view.size,
            view.size,
            0,
        );
        view.project_ground(&mut c, first);
        assert_eq!(c.placements.surface, first..first + 6);
        assert_eq!(c.placements.yaw, camera.yaw);
        let [x, y, z] = c.placements.light.direction;
        close([x, y], [0.8 * FRAC_PI_4.cos(), -0.8 * FRAC_PI_4.sin()]);
        assert_eq!(z, 0.6);
        let [x, y] = c.vertices[first].pos;
        close(
            [(1. + x) * c.w * 0.5, (1. - y) * c.h * 0.5],
            view.project_at(at).0,
        );
    }
}
