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
    let [cx, cy] = view.center(tile);
    let extent = radius * view.size;
    let half = extent.min(view.size * 0.5);
    let edges =
        |center: f32, lo, hi| [-extent, -half, half, extent].map(|d| (center + d).clamp(lo, hi));
    let xs = edges(cx, 0., c.w);
    let ys = edges(cy, c.board_top(), c.board_bottom());
    if xs[0] >= xs[3] || ys[0] >= ys[3] {
        return;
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
    let scale = 0.5 / extent;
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
            for index in [0, 1, 2, 0, 2, 3] {
                let [x, y] = corners[index];
                c.vertices.push(Vertex {
                    depth_ratio: 1.,
                    pos: [2. * x / c.w - 1., 1. - 2. * y / c.h],
                    color,
                    uv: [
                        (0.5 + (x - cx) * scale).clamp(0., 1.),
                        (-2.5 + (y - cy) * scale).clamp(-3., -2.),
                    ],
                });
            }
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
