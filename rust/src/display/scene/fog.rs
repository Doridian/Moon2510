//! Feather known terrain up to the sight boundary. Never sample hidden terrain.
use super::{Canvas, Layer, Player, Pos, UNSEEN, Visibility, World};

const DARK: f32 = 0.94;

pub(super) fn edge(
    c: &mut Canvas,
    w: &World,
    player: Player,
    layer: Layer,
    at: Pos,
    origin: [f32; 2],
    size: f32,
) {
    let land = w.land();
    let border = land.border();
    let inside = |p: Pos| {
        (border..land.width() - border).contains(&p.x)
            && (border..land.height() - border).contains(&p.y)
    };
    if !w.fog_enabled() || !inside(at) {
        return;
    }
    let here = Visibility::on(w, player, layer, at);
    if here == Visibility::Unseen {
        return;
    }
    let opacity = |dx, dy| {
        let (Some(x), Some(y)) = (at.x.checked_add_signed(dx), at.y.checked_add_signed(dy)) else {
            return 0.;
        };
        // A diagonal that crosses only one side is already covered by
        // that side's strip. Most tiles require no new sight queries.
        let same_cell =
            |a: u16, b: u16| a / World::VISION_CELL_TILES == b / World::VISION_CELL_TILES;
        if dx != 0 && same_cell(x, at.x) || dy != 0 && same_cell(y, at.y) {
            return 0.;
        }
        let neighbor = Pos { x, y };
        if !inside(neighbor) {
            return 0.;
        }
        match Visibility::on(w, player, layer, neighbor) {
            Visibility::Unseen => DARK,
            Visibility::Explored if here == Visibility::Visible => 0.5,
            _ => 0.,
        }
    };
    let [x, y] = origin;
    let corners = [[x, y], [x + size, y], [x + size, y + size], [x, y + size]];
    let width = size * 0.85;
    let sides = [(0, -1), (1, 0), (0, 1), (-1, 0)];
    let fade = sides.map(|(dx, dy)| opacity(dx, dy));
    for (i, (dx, dy)) in sides.into_iter().enumerate() {
        let alpha = fade[i];
        if alpha == 0. {
            continue;
        }
        // Walk the perimeter clockwise. Fade towards the interior so no
        // triangle touches a pixel in the neighboring cell.
        let inset = |[x, y]: [f32; 2]| [x - f32::from(dx) * width, y - f32::from(dy) * width];
        let a = corners[i];
        let b = corners[(i + 1) % 4];
        let start = c.vertices.len();
        c.tri(a, b, inset(b), UNSEEN);
        c.tri(a, inset(b), inset(a), UNSEEN);
        for (v, opacity) in c.vertices[start..]
            .iter_mut()
            .zip([alpha, alpha, 0., alpha, 0., 0.])
        {
            v.color[3] = opacity;
        }
    }
    // A concave corner touches unseen ground only diagonally. A quarter
    // disk connects the two neighbouring fades without crossing the tile
    // boundary. Cardinal strips already cover convex corners.
    for (i, (dx, dy)) in [(-1, -1), (1, -1), (1, 1), (-1, 1)].into_iter().enumerate() {
        let x_fade = fade[if dx < 0 { 3 } else { 1 }];
        let y_fade = fade[if dy < 0 { 0 } else { 2 }];
        if x_fade == DARK || y_fade == DARK {
            continue;
        }
        let alpha = opacity(dx, dy);
        if alpha <= x_fade || alpha <= y_fade {
            continue;
        }
        corner(
            c,
            corners[i],
            [-f32::from(dx) * width, -f32::from(dy) * width],
            alpha,
        );
    }
}

fn corner(c: &mut Canvas, at @ [x, y]: [f32; 2], [w, h]: [f32; 2], alpha: f32) {
    let mut last = [x + w, y];
    // Unit circle at 22.5 degree intervals.
    for [u, v] in [
        [0.92388, 0.38268],
        [std::f32::consts::FRAC_1_SQRT_2; 2],
        [0.38268, 0.92388],
        [0., 1.],
    ] {
        let next = [x + w * u, y + h * v];
        let start = c.vertices.len();
        c.tri(at, last, next, UNSEEN);
        for (vertex, a) in c.vertices[start..].iter_mut().zip([alpha, 0., 0.]) {
            vertex.color[3] = a;
        }
        last = next;
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use moon2510::{land::Land, world::Command};

    const VIEWER: Player = Player(0);

    fn pos(x: u16, y: u16) -> Pos {
        Pos { x, y }
    }

    fn draw(w: &World, layer: Layer, at: Pos) -> Canvas {
        let mut c = Canvas::new(1200, 740);
        edge(&mut c, w, VIEWER, layer, at, [100., 100.], 40.);
        c
    }

    #[test]
    fn all_four_sides_fade_equally_inside_the_tile() {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
        w.spawn(VIEWER, pos(12, 12)).unwrap();
        w.enable_fog().unwrap();
        for (at, axis, high) in [
            (pos(13, 4), 1, false),
            (pos(23, 13), 0, true),
            (pos(13, 23), 1, true),
            (pos(4, 13), 0, false),
        ] {
            let c = draw(&w, Layer::Surface, at);
            assert_eq!(c.vertices.len(), 6);
            let mut ends = [false; 4];
            for v in &c.vertices {
                let p = [
                    (v.pos[0] + 1.) * c.w * 0.5 - 100.,
                    (1. - v.pos[1]) * c.h * 0.5 - 100.,
                ];
                let depth = if high { 40. - p[axis] } else { p[axis] };
                let along = p[1 - axis];
                let inner = depth > 0.001;
                let far = along > 0.001;
                assert!((depth - if inner { 34. } else { 0. }).abs() < 0.001);
                assert!((along - if far { 40. } else { 0. }).abs() < 0.001);
                assert_eq!(v.color[3], if inner { 0. } else { 0.94 });
                ends[2 * usize::from(inner) + usize::from(far)] = true;
            }
            assert_eq!(ends, [true; 4]);
        }
    }

    #[test]
    fn retreat_softens_the_shadow_and_preserves_remembered_ground() {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
        let unit = w.spawn(VIEWER, pos(12, 12)).unwrap();
        w.spawn(Player(1), pos(31, 31)).unwrap();
        w.enable_fog().unwrap();
        let surface = |w: &World, x| draw(w, Layer::Surface, pos(x, 13)).vertices;
        assert!(surface(&w, 13).is_empty());
        assert!(surface(&w, 24).is_empty());
        let unseen = surface(&w, 23);
        w.issue(
            VIEWER,
            Command::Move {
                unit,
                to: pos(11, 12),
            },
        )
        .unwrap();
        w.step().unwrap();
        let before = w.snapshot();
        assert!(w.explored(VIEWER, pos(20, 13)));
        assert!(!w.visible(VIEWER, pos(20, 13)));
        assert!(surface(&w, 20).is_empty());
        // The retreating unit leaves a remembered outer edge.
        assert!(!w.visible(VIEWER, pos(23, 13)));
        assert_eq!(surface(&w, 23)[0].color[3], DARK);
        let explored = surface(&w, 19);
        assert_eq!(explored.len(), 6);
        assert!(0. < explored[0].color[3] && explored[0].color[3] < unseen[0].color[3]);
        assert_eq!(w.snapshot(), before);
    }

    #[test]
    fn diagonal_fan_fills_the_inside_corner_on_known_ground_only() {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
        w.spawn(VIEWER, pos(12, 12)).unwrap();
        w.enable_fog().unwrap();
        // Sight radius two includes (1,1) and (2,0) cells but not (2,1).
        for (at, dx, dy) in [
            (pos(19, 15), 1, 1),
            (pos(8, 15), -1, 1),
            (pos(19, 12), 1, -1),
            (pos(8, 12), -1, -1),
        ] {
            let corner = [
                if dx > 0 { 140. } else { 100. },
                if dy > 0 { 140. } else { 100. },
            ];
            let hidden = pos(
                at.x.checked_add_signed(dx).unwrap(),
                at.y.checked_add_signed(dy).unwrap(),
            );
            assert!(!w.explored(VIEWER, hidden));
            assert!(draw(&w, Layer::Surface, hidden).vertices.is_empty());
            let c = draw(&w, Layer::Surface, at);
            assert_eq!(c.vertices.len(), 12);
            for v in &c.vertices {
                let x = (v.pos[0] + 1.) * c.w * 0.5;
                let y = (1. - v.pos[1]) * c.h * 0.5;
                assert!((99.999..=140.001).contains(&x) && (99.999..=140.001).contains(&y));
                let distance = (x - corner[0]).hypot(y - corner[1]);
                let expected = if v.color[3] == DARK { 0. } else { 34. };
                assert!((distance - expected).abs() < 0.001);
            }
        }
    }

    #[test]
    fn map_edges_and_sight_on_the_other_plane_cast_no_shadow() {
        let w = crate::terminal::tunnel_fixture();
        for layer in [Layer::Surface, Layer::Tunnel] {
            assert!(w.visible_on(VIEWER, layer, pos(0, 0)));
            assert!(draw(&w, layer, pos(0, 0)).vertices.is_empty());
        }
        let at = pos(11, 6);
        assert!(draw(&w, Layer::Surface, at).vertices.is_empty());
        assert_eq!(draw(&w, Layer::Tunnel, at).vertices.len(), 6);
        assert!(draw(&w, Layer::Tunnel, pos(12, 6)).vertices.is_empty());
    }

    #[test]
    fn hidden_heights_and_nonplayable_borders_do_not_affect_the_gradient() {
        let render = |height: u16| {
            // LND4 with a four-tile border and a hidden cliff at (24, 9).
            let mut bytes = vec![0; 32 + 7 * 32 * 32 + 4];
            bytes[0] = 32;
            bytes[4] = 32;
            bytes[8] = 4;
            let offset = 32 + 2 * (9 * 32 + 24);
            bytes[offset..offset + 2].copy_from_slice(&height.to_le_bytes());
            let mut w = World::new(Land::parse(&bytes, None).unwrap(), 12);
            w.spawn(VIEWER, pos(12, 8)).unwrap();
            w.enable_fog().unwrap();
            assert!(!w.explored(VIEWER, pos(24, 9)));
            assert!(!w.explored(VIEWER, pos(3, 9)));
            assert!(w.visible(VIEWER, pos(4, 9)));
            assert!(draw(&w, Layer::Surface, pos(4, 9)).vertices.is_empty());
            draw(&w, Layer::Surface, pos(23, 9))
                .vertices
                .into_iter()
                .map(|v| (v.pos, v.color))
                .collect::<Vec<_>>()
        };
        let flat = render(0);
        assert_eq!(flat.len(), 6);
        assert_eq!(flat, render(8191));
    }
}
