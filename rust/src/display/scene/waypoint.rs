//! Waypoints are annotations on the visible world, independent of planned orders.
#[cfg(test)]
use super::{BOTTOM, TOP};
use super::{Canvas, GOLD, INK, Pos, View};

impl Canvas {
    pub(super) fn waypoint_ring(&mut self, [x, y]: [f32; 2], radius: f32) {
        // Leave the center clear so the arriving vehicle remains visible.
        for (width, color) in [(4., INK), (2., GOLD)] {
            for [a, b] in [[radius, 0.], [0., radius], [-radius, 0.], [0., -radius]] {
                self.line([x + a, y + b], [x - b, y + a], width, color);
            }
        }
    }
}

impl View {
    pub(super) fn waypoint(&self, c: &mut Canvas, at: Pos) {
        let [x, y] = self.center(at);
        if (0. ..c.w).contains(&x)
            && (c.board_top()..c.board_bottom()).contains(&y)
            && !self.over_minimap([x, y])
        {
            let r = (self.size * 0.65).clamp(9., 28.);
            c.waypoint_ring([x, y], r);
            // A pennant distinguishes the goal from a harvest order.
            let base = y - r;
            c.line([x, base], [x, base - 17.], 4., INK);
            c.tri([x, base - 18.], [x + 18., base - 12.], [x, base - 6.], INK);
            c.line([x, base], [x, base - 16.], 2., GOLD);
            c.tri([x, base - 16.], [x + 13., base - 12.], [x, base - 8.], GOLD);
            return;
        }

        // Intersect a ray from the board center with the inset screen edges.
        // If it crosses the overview first, stop just outside its frame.
        let cx = c.w * 0.5;
        let cy = (c.board_top() + c.board_bottom()) * 0.5;
        let dx = x - cx;
        let dy = y - cy;
        let len = dx.hypot(dy);
        let (u, v) = (dx / len, dy / len);
        let margin = 20.;
        let mut distance = ((cx - margin) / u.abs()).min((cy - c.board_top() - margin) / v.abs());
        if c.dock.is_some_and(|dock| dock.map) && u < 0. && v > 0. {
            let entry = ((168. + margin - cx) / u).max((c.h - 200. - margin - cy) / v);
            distance = distance.min(entry);
        }
        if c.dock.is_none()
            && u > 0.
            && v < 0.
            && let Some(map) = &self.minimap
        {
            let [left, bottom] = map.lower_left();
            let entry = ((left - margin - cx) / u).max((bottom + margin - cy) / v);
            distance = distance.min(entry);
        }
        let point = |along: f32, side: f32| {
            [
                cx + (distance + along) * u - side * v,
                cy + (distance + along) * v + side * u,
            ]
        };
        for (size, color) in [(15., INK), (11., GOLD)] {
            for side in [-size, size] {
                c.tri(
                    point(size, 0.),
                    point(-size, side),
                    point(-size * 0.55, 0.),
                    color,
                );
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
    fn offscreen_and_obscured_goals_point_outward_without_overlapping_the_hud() {
        let mut c = Canvas::new(800, 500);
        let world = World::new(Land::flat(96, 96).unwrap(), 1);
        let mut camera = Camera::new(&world, Player(1));
        camera.focus = [48.5, 48.5];
        let view = camera.view(&c, &world);
        let obscured = Pos { x: 70, y: 39 };
        assert!(view.over_minimap(view.center(obscured)));
        let [cx, cy] = view.center(Pos { x: 48, y: 48 });
        for at in [
            obscured,
            Pos { x: 48, y: 0 },
            Pos { x: 48, y: 95 },
            Pos { x: 0, y: 48 },
            Pos { x: 95, y: 48 },
            Pos { x: 95, y: 24 },
        ] {
            c.vertices.clear();
            view.waypoint(&mut c, at);
            let [tx, ty] = view.center(at);
            let (dx, dy) = (tx - cx, ty - cy);
            assert!(!c.vertices.is_empty());
            for vertex in &c.vertices {
                let x = (1. + vertex.pos[0]) * c.w / 2.;
                let y = (1. - vertex.pos[1]) * c.h / 2.;
                assert!((0. ..c.w).contains(&x) && (TOP..c.h - BOTTOM).contains(&y));
                assert!(!view.over_minimap([x, y]));
                assert!((x - cx) * dx + (y - cy) * dy > 0.);
                assert!(((x - cx) * dy - (y - cy) * dx).abs() / dx.hypot(dy) < 16.);
            }
        }
    }
}
