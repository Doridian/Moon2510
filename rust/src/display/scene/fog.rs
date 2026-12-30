//! Feather the visible side of a fog boundary using only the viewer's sight.
use super::{Canvas, INK, Layer, Player, Pos, Visibility, World};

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
    if !w.fog_enabled() || !inside(at) || !w.visible_on(player, layer, at) {
        return;
    }

    let [x, y] = origin;
    let corners = [[x, y], [x + size, y], [x + size, y + size], [x, y + size]];
    let width = (size * 0.32).min(14.);
    for (i, (dx, dy)) in [(0, -1), (1, 0), (0, 1), (-1, 0)].into_iter().enumerate() {
        let (Some(x), Some(y)) = (at.x.checked_add_signed(dx), at.y.checked_add_signed(dy)) else {
            continue;
        };
        let neighbor = Pos { x, y };
        if !inside(neighbor) {
            continue;
        }
        let alpha = match Visibility::on(w, player, layer, neighbor) {
            Visibility::Visible => continue,
            Visibility::Explored => 0.14,
            Visibility::Unseen => 0.25,
        };
        // Walk the perimeter clockwise. Fade towards the interior so no
        // triangle touches a pixel in the neighboring cell.
        let inset = |[x, y]: [f32; 2]| [x - f32::from(dx) * width, y - f32::from(dy) * width];
        let a = corners[i];
        let b = corners[(i + 1) % 4];
        let start = c.vertices.len();
        c.tri(a, b, inset(b), INK);
        c.tri(a, inset(b), inset(a), INK);
        for (v, opacity) in c.vertices[start..]
            .iter_mut()
            .zip([alpha, alpha, 0., alpha, 0., 0.])
        {
            v.color[3] = opacity;
        }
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
                assert!((depth - if inner { 12.8 } else { 0. }).abs() < 0.001);
                assert!((along - if far { 40. } else { 0. }).abs() < 0.001);
                assert_eq!(v.color[3], if inner { 0. } else { 0.25 });
                ends[2 * usize::from(inner) + usize::from(far)] = true;
            }
            assert_eq!(ends, [true; 4]);
        }
    }

    #[test]
    fn retreat_softens_the_shadow_and_leaves_explored_ground_untouched() {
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
        let explored = surface(&w, 19);
        assert_eq!(explored.len(), 6);
        assert!(0. < explored[0].color[3] && explored[0].color[3] < unseen[0].color[3]);
        assert_eq!(w.snapshot(), before);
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
