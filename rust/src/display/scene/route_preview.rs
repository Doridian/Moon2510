//! The start belongs to the selected vehicle and the end to the order
//! reticle. Point each intermediate tile toward the next departure.
use super::{ATTACK_MOVE, Advance, Canvas, INK, PATROL, Pos, View};

impl View {
    pub(super) fn draw_route_preview(
        &self,
        c: &mut Canvas,
        from: Pos,
        steps: &[Pos],
        mode: Advance,
    ) {
        if c.no_hud || steps.len() < 2 {
            return;
        }
        let color = match mode {
            Advance::AttackMove => ATTACK_MOVE,
            Advance::Patrol => PATROL,
        };
        let radius = (self.size * 0.24).clamp(3., 10.);
        // Keep the whole glyph clear of the HUD, including diagonal tips.
        let (top, bottom, width) = (c.board_top(), c.board_bottom(), c.w);
        let dock_top = c.dock.map(|_| c.h - 200.);
        let fits = |[x, y]: [f32; 2], r: f32| {
            x > r
                && x < width - r
                && y > top + r
                && y < bottom - r
                && self.minimap.as_ref().is_none_or(|m| {
                    if let Some(map_top) = dock_top {
                        return x - r >= 168. || y + r < map_top;
                    }
                    let [left, base] = m.lower_left();
                    x + r < left || y - r > base
                })
        };
        let mut previous = from;
        for (i, &next) in steps.iter().enumerate() {
            let [x, y] = self.center(previous);
            let [a, b] = self.center(next);
            previous = next;
            let len = (a - x).hypot(b - y);
            if len == 0. {
                continue;
            }
            let (u, v) = ((a - x) / len, (b - y) / len);
            let point = |d: f32, side: f32| [x + d * u - side * v, y + d * v + side * u];
            if i != 0 && fits([x, y], radius + 1.) {
                for (r, ink) in [(radius, INK), (radius * 0.70, color)] {
                    for side in [-0.74, 0.74] {
                        c.tri(
                            point(r, 0.),
                            point(-0.65 * r, side * r),
                            point(-0.1 * r, 0.),
                            ink,
                        );
                    }
                }
            }
            // At overview zoom the arrows alone describe the path. At
            // closer zoom add short dashes to connect them through turns.
            let start = if i == 0 { len * 0.5 } else { radius + 2. };
            let end = if i + 1 == steps.len() {
                len * 0.5
            } else {
                radius + 2.
            };
            let gap = len - start - end;
            if gap < 6. {
                continue;
            }
            let count = (gap / 23.).ceil() as usize;
            let spacing = gap / count as f32;
            let half = spacing * 0.34;
            for n in 0..count {
                let mid = start + (n as f32 + 0.5) * spacing;
                if fits(point(mid, 0.), half + 2.) {
                    for (r, stroke, ink) in [(half, 3.6, INK), (half - 0.8, 1.8, color)] {
                        c.line(point(mid - r, 0.), point(mid + r, 0.), stroke, ink);
                    }
                }
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::super::Camera;
    use super::*;
    use moon2510::{
        land::Land,
        world::{Player, World},
    };

    #[test]
    fn a_turn_points_out_of_the_middle_tile_in_the_order_color() {
        let world = World::new(Land::flat(96, 96).unwrap(), 1);
        let mut c = Canvas::new(1200, 740);
        let mut camera = Camera::new(&world, Player(0));
        camera.zoom = 0.4;
        let view = camera.view(&c, &world);
        let from = Pos { x: 47, y: 48 };
        let turn = Pos { x: 48, y: 48 };
        let goal = Pos { x: 48, y: 47 };
        view.draw_route_preview(&mut c, from, &[turn], Advance::Patrol);
        assert!(c.vertices.is_empty());
        for (mode, color) in [
            (Advance::AttackMove, ATTACK_MOVE),
            (Advance::Patrol, PATROL),
        ] {
            c.vertices.clear();
            view.draw_route_preview(&mut c, from, &[turn, goal], mode);
            let [cx, cy] = view.center(turn);
            let rgb = [16_u32, 8, 0].map(|s| ((color >> s) & 255) as f32 / 255.);
            assert!(c.vertices.iter().any(|v| v.color[..3] == rgb));
            assert!(c.vertices.iter().any(|v| v.color[..3] != rgb));
            for v in &c.vertices {
                let x = (1. + v.pos[0]) * c.w / 2.;
                let y = (1. - v.pos[1]) * c.h / 2.;
                assert!((x - cx).abs().max((y - cy).abs()) < view.size * 0.5);
                if y < cy {
                    assert!((x - cx).abs() < 0.01, "tip must point north");
                }
            }
        }
    }

    #[test]
    fn preview_stays_inside_board_when_route_crosses_minimap_and_viewport() {
        let world = World::new(Land::flat(96, 96).unwrap(), 1);
        let mut c = Canvas::new(1200, 740);
        let mut camera = Camera::new(&world, Player(0));
        camera.focus = [48.5, 48.5];
        let view = camera.view(&c, &world);
        assert!(view.over_minimap(view.center(Pos { x: 70, y: 39 })));
        let steps: Vec<_> = (1..96).map(|x| Pos { x, y: 39 }).collect();
        view.draw_route_preview(&mut c, Pos { x: 0, y: 39 }, &steps, Advance::AttackMove);
        assert!(!c.vertices.is_empty());
        for v in &c.vertices {
            assert!(view.on_board(&c, [(1. + v.pos[0]) * c.w / 2., (1. - v.pos[1]) * c.h / 2.]));
        }
    }
}
