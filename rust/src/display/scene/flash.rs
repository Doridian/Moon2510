//! Clip a single light footprint to visible terrain, keeping one UV field
//! across every fragment so the falloff stays centered on the event.
use super::{Canvas, Player, Pos, Vertex, View, World};

pub(super) fn draw(
    c: &mut Canvas,
    view: &View,
    world: &World,
    player: Player,
    tile: Pos,
    color: [f32; 4],
    radius: f32,
) {
    if !(radius > 0. && radius <= 1.5) {
        return;
    }
    // Visibility is defined along map axes, even when east points down.
    let cx = f32::from(tile.x) + 0.5;
    let cy = f32::from(tile.y) + 0.5;
    let half = radius.min(0.5);
    let edges = [-radius, -half, half, radius];
    let (mut xs, mut ys) = (edges, edges);
    if view.projection.is_none() {
        let [left, top] = view.map_at([0., c.board_top()]);
        let [right, bottom] = view.map_at([c.w, c.board_bottom()]);
        xs = edges.map(|dx| dx.clamp(left - cx, right - cx));
        ys = edges.map(|dy| dy.clamp(top - cy, bottom - cy));
    }

    let land = world.land();
    let b = land.border();
    let visible = |dx, dy| {
        let (Some(x), Some(y)) = (tile.x.checked_add_signed(dx), tile.y.checked_add_signed(dy))
        else {
            return false;
        };
        (b..land.width() - b).contains(&x)
            && (b..land.height() - b).contains(&y)
            && world.visible_on(player, view.layer, Pos { x, y })
    };
    if !visible(0, 0) {
        return;
    }
    // Gate entire rows and columns by their cardinal neighbor. Even a
    // visible diagonal must not receive light through a hidden corner.
    let columns = [visible(-1, 0), true, visible(1, 0)];
    let scale = 0.5 / radius;
    for (j, dy) in [-1, 0, 1].into_iter().enumerate() {
        let (top, bottom) = (ys[j], ys[j + 1]);
        if top >= bottom || dy != 0 && !visible(0, dy) {
            continue;
        }
        for (i, dx) in [-1, 0, 1].into_iter().enumerate() {
            let (left, right) = (xs[i], xs[i + 1]);
            if left >= right || !columns[i] || dx != 0 && dy != 0 && !visible(dx, dy) {
                continue;
            }
            let corners = [[left, top], [right, top], [right, bottom], [left, bottom]];
            let project = |[dx, dy]: [f32; 2]| {
                let (pos, size) = view.project_at([cx + dx, cy + dy]);
                Sample {
                    pos,
                    depth: view.size / size,
                    uv: [
                        (0.5 + dx * scale).clamp(0., 1.),
                        (-2.5 + dy * scale).clamp(-3., -2.),
                    ],
                }
            };
            let corners = corners.map(project);
            if view.projection.is_some() {
                // Follow the terrain fan over ridges. A partly visible tile
                // can cross the HUD even when its center is off screen.
                let center = project([(left + right) * 0.5, (top + bottom) * 0.5]);
                for i in 0..4 {
                    triangle(c, [corners[i], corners[(i + 1) % 4], center], color);
                }
            } else {
                for i in [0, 1, 2, 0, 2, 3] {
                    corners[i].emit(c, color);
                }
            }
        }
    }
}

#[derive(Clone, Copy)]
struct Sample {
    pos: [f32; 2],
    depth: f32,
    uv: [f32; 2],
}

impl Sample {
    fn emit(self, c: &mut Canvas, color: [f32; 4]) {
        c.vertices.push(Vertex {
            depth_ratio: self.depth,
            pos: [2. * self.pos[0] / c.w - 1., 1. - 2. * self.pos[1] / c.h],
            color,
            uv: self.uv,
        });
    }

    // Match the GPU's perspective interpolation at a clipped HUD edge.
    fn at_y(self, b: Self, y: f32) -> Self {
        let t = (y - self.pos[1]) / (b.pos[1] - self.pos[1]);
        let a_weight = (1. - t) / self.depth;
        let b_weight = t / b.depth;
        let depth = (a_weight + b_weight).recip();
        Self {
            pos: [self.pos[0] + (b.pos[0] - self.pos[0]) * t, y],
            depth,
            uv: std::array::from_fn(|i| {
                self.uv[i] + (b.uv[i] - self.uv[i]) * (b_weight * depth).clamp(0., 1.)
            }),
        }
    }
}

fn triangle(c: &mut Canvas, points: [Sample; 3], color: [f32; 4]) {
    let (top, bottom) = (c.board_top(), c.board_bottom());
    // Hardware clips the left and right edges. Only the vertical
    // boundaries can have interface panels inside the viewport.
    if points.iter().all(|p| p.pos[0] < 0.)
        || points.iter().all(|p| p.pos[0] > c.w)
        || points.iter().all(|p| p.pos[1] < top)
        || points.iter().all(|p| p.pos[1] > bottom)
    {
        return;
    }
    if points.iter().all(|p| (top..=bottom).contains(&p.pos[1])) {
        for p in points {
            p.emit(c, color);
        }
        return;
    }
    let mut polygon = points.to_vec();
    for (y, above) in [(top, false), (bottom, true)] {
        let Some(mut a) = polygon.last().copied() else {
            return;
        };
        let inside = |p: Sample| if above { p.pos[1] <= y } else { p.pos[1] >= y };
        let mut clipped = Vec::with_capacity(polygon.len() + 1);
        for b in polygon {
            if inside(a) != inside(b) {
                clipped.push(a.at_y(b, y));
            }
            if inside(b) {
                clipped.push(b);
            }
            a = b;
        }
        polygon = clipped;
    }
    for i in 2..polygon.len() {
        for j in [0, i - 1, i] {
            polygon[j].emit(c, color);
        }
    }
}

#[cfg(test)]
mod tests {
    use super::super::{Command, Layer};
    use super::*;
    use moon2510::land::Land;

    const VIEWER: Player = Player(0);
    const LIGHT: [f32; 4] = [1., 0.75, 0.5, 0.4];

    fn p(x: u16, y: u16) -> Pos {
        Pos { x, y }
    }

    fn view() -> View {
        View {
            projection: None,
            layer: Layer::Surface,
            x: 0.,
            y: 100.,
            size: 24.,
            minimap: None,
            offsets: Default::default(),
            survivors: Default::default(),
        }
    }

    fn render(w: &World, v: &View, at: Pos, radius: f32) -> Canvas {
        let mut c = Canvas::new(1200, 740);
        draw(&mut c, v, w, VIEWER, at, LIGHT, radius);
        let [cx, cy] = v.center(at);
        for vertex in &c.vertices {
            let [u, t] = vertex.uv;
            let x = (vertex.pos[0] + 1.) * c.w * 0.5;
            let y = (1. - vertex.pos[1]) * c.h * 0.5;
            assert_eq!(vertex.color, LIGHT);
            assert!((0. ..=1.).contains(&u) && (-3. ..=-2.).contains(&t));
            assert!((x - cx - (u - 0.5) * 2. * radius * v.size).abs() < 0.001);
            assert!((y - cy - (t + 2.5) * 2. * radius * v.size).abs() < 0.001);
        }
        c
    }

    #[test]
    fn viewport_and_map_edges_clip_without_recentering_the_flash() {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
        w.spawn(VIEWER, p(4, 4)).unwrap();
        let mut v = view();
        for (radius, quads) in [(0., 0), (0.25, 1), (0.5, 1), (1.25, 9), (1.5, 9)] {
            assert_eq!(render(&w, &v, p(4, 4), radius).vertices.len(), 6 * quads);
        }
        v.x = 100.;
        assert_eq!(render(&w, &v, p(0, 0), 1.5).vertices.len(), 24);
        v.x = -108.;
        v.y = super::super::TOP - 108.;
        let c = render(&w, &v, p(4, 4), 1.5);
        assert_eq!(c.vertices.len(), 24);
        assert_eq!(c.vertices[0].uv, [0.5, -2.5]);
        assert!(c.vertices.iter().all(|v| v.uv[0] >= 0.5 && v.uv[1] >= -2.5));
        let mut full = Canvas::new(1200, 740);
        full.no_hud = true;
        draw(&mut full, &v, &w, VIEWER, p(4, 4), LIGHT, 1.5);
        assert_eq!(full.vertices.len(), 36);
        assert_eq!(full.vertices[0].uv, [0.5, -3.]);
        v.x -= 36.;
        assert!(render(&w, &v, p(4, 4), 1.5).vertices.is_empty());
    }

    #[test]
    fn the_surface_cannot_light_hidden_tunnel_cells() {
        let w = crate::terminal::tunnel_fixture();
        let mut v = view();
        assert_eq!(render(&w, &v, p(12, 6), 1.5).vertices.len(), 54);
        v.layer = Layer::Tunnel;
        assert!(render(&w, &v, p(12, 6), 1.5).vertices.is_empty());
        assert_eq!(render(&w, &v, p(11, 6), 1.5).vertices.len(), 36);
    }

    #[test]
    fn the_nonplayable_border_remains_dark_even_without_fog() {
        let mut bytes = vec![0; 32 + 7 * 32 * 32 + 4];
        bytes[0] = 32;
        bytes[4] = 32;
        bytes[8] = 4;
        let mut w = World::new(Land::parse(&bytes, None).unwrap(), 12);
        w.spawn(VIEWER, p(6, 6)).unwrap();
        assert!(w.visible(VIEWER, p(3, 4)));
        assert!(render(&w, &view(), p(3, 4), 1.5).vertices.is_empty());
        assert_eq!(render(&w, &view(), p(4, 4), 1.5).vertices.len(), 24);
    }

    #[test]
    fn remembered_center_cannot_light_a_still_visible_neighbor() {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
        let unit = w.spawn(VIEWER, p(12, 12)).unwrap();
        w.spawn(Player(1), p(31, 31)).unwrap();
        w.enable_fog().unwrap();
        let at = p(20, 13);
        assert_eq!(render(&w, &view(), at, 1.5).vertices.len(), 54);
        w.issue(
            VIEWER,
            Command::Move {
                unit,
                to: p(11, 12),
            },
        )
        .unwrap();
        w.step().unwrap();
        assert!(w.explored(VIEWER, at) && !w.visible(VIEWER, at));
        assert!(w.visible(VIEWER, p(19, 13)));
        assert!(render(&w, &view(), at, 1.5).vertices.is_empty());
    }

    #[test]
    fn rotated_light_follows_the_map_and_stops_at_the_fog_edge() {
        let mut w = World::new(Land::flat(48, 48).unwrap(), 12);
        w.spawn(VIEWER, p(12, 12)).unwrap();
        w.enable_fog().unwrap();
        let edge = (13..48).find(|&x| !w.visible(VIEWER, p(x, 13))).unwrap();
        let at = p(edge - 1, 13);
        let edge = f32::from(edge);
        for degrees in [0_f32, 45., 90., 180., 270.] {
            let mut c = Canvas::new(1200, 740);
            let mut v = view();
            v.projection = Some(super::super::projection::Projection::new(
                &c,
                &w,
                VIEWER,
                [edge - 0.5, 13.5],
                v.size,
                degrees.to_radians(),
            ));
            draw(&mut c, &v, &w, VIEWER, at, LIGHT, 1.5);
            assert!(!c.vertices.is_empty());
            let mut reaches_edge = false;
            for vert in &c.vertices {
                let [u, t] = vert.uv;
                let at = [edge - 0.5 + 3. * (u - 0.5), 13.5 + 3. * (t + 2.5)];
                assert!(at[0] <= edge + 0.001);
                reaches_edge |= (at[0] - edge).abs() < 0.001;
                let ([x, y], size) = v.project_at(at);
                assert!(((vert.pos[0] + 1.) * c.w * 0.5 - x).abs() < 0.001);
                assert!(((1. - vert.pos[1]) * c.h * 0.5 - y).abs() < 0.001);
                assert!((vert.depth_ratio - v.size / size).abs() < 0.0001);
            }
            assert!(reaches_edge);
        }
    }

    #[test]
    fn perspective_hud_clipping_keeps_the_original_light_coordinates() {
        let mut w = World::new(Land::flat(64, 64).unwrap(), 12);
        w.spawn(VIEWER, p(32, 32)).unwrap();
        let mut c = Canvas::new(1200, 740);
        let mut v = view();
        v.size = 72.;
        v.projection = Some(super::super::projection::Projection::new(
            &c,
            &w,
            VIEWER,
            [32., 32.],
            v.size,
            0.7,
        ));
        let [x, y] = v.map_at([600., c.board_bottom()]);
        let tile = p(x as u16, y as u16);
        draw(&mut c, &v, &w, VIEWER, tile, LIGHT, 1.5);
        let mut clipped = false;
        for vert in &c.vertices {
            let [u, t] = vert.uv;
            let at = [
                f32::from(tile.x) + 0.5 + 3. * (u - 0.5),
                f32::from(tile.y) + 0.5 + 3. * (t + 2.5),
            ];
            let ([x, y], size) = v.project_at(at);
            assert!(y <= c.board_bottom() + 0.001);
            clipped |= (y - c.board_bottom()).abs() < 0.001;
            assert!(((vert.pos[0] + 1.) * c.w * 0.5 - x).abs() < 0.001);
            assert!(((1. - vert.pos[1]) * c.h * 0.5 - y).abs() < 0.001);
            assert!((vert.depth_ratio - v.size / size).abs() < 0.0001);
        }
        assert!(clipped);
    }

    #[test]
    fn a_visible_diagonal_requires_both_visible_sides() {
        for extra in [None, Some(p(8, 20)), Some(p(20, 8))] {
            let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
            for at in [p(0, 8), p(20, 12)].into_iter().chain(extra) {
                w.spawn(VIEWER, at).unwrap();
            }
            w.enable_fog().unwrap();
            let at = p(11, 11);
            assert!(w.visible(VIEWER, at) && w.visible(VIEWER, p(12, 12)));
            assert!(!w.visible(VIEWER, p(11, 12)) || !w.visible(VIEWER, p(12, 11)));
            let c = render(&w, &view(), at, 1.5);
            assert_eq!(c.vertices.len(), if extra.is_some() { 36 } else { 24 });
            assert!(c.vertices.iter().all(|v| v.uv[0] < 0.7 || v.uv[1] < -2.3));
        }
    }
}
