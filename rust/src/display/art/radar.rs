//! Close-up command bunker. Only the rooftop antenna rotates.
use super::{INK, Sprite, shade};
use std::f32::consts::TAU;

const SWEEP: u64 = 160;

impl Sprite<'_> {
    pub(super) fn command_base(&mut self, color: u32, tick: u64) {
        let light = shade(color, 40);
        let dark = shade(color, -72);

        // Sloping armored shoulders, inset running lights and a heavy sill.
        self.box_at(3, 25, 26, 3, INK);
        self.box_at(1, 18, 30, 9, INK);
        self.box_at(5, 12, 22, 7, INK);
        self.face([1, 18], [5, 12], [5, 18], INK);
        self.face([31, 18], [27, 12], [27, 18], INK);
        self.face([2, 18], [6, 13], [9, 18], 0x90aab3);
        self.face([30, 18], [26, 13], [23, 18], 0x516777);
        for x in [2, 25] {
            self.box_at(x, 18, 5, 8, dark);
            self.box_at(x, 18, 4, 5, color);
            self.box_at(x, 18, 4, 1, light);
            self.box_at(x + 1, 24, 3, 2, INK);
            self.box_at(x + 1, 24, 2, 1, 0xffca61);
        }

        // Projecting roof lip and a recessed strip of blue glass. The
        // angled reflection runs across the panes behind the mullions.
        self.box_at(6, 15, 20, 3, INK);
        self.box_at(8, 11, 16, 5, INK);
        self.face([6, 15], [8, 11], [8, 15], INK);
        self.face([26, 15], [24, 11], [24, 15], INK);
        self.box_at(9, 12, 14, 3, 0x8298a1);
        self.face([7, 15], [9, 12], [9, 15], 0xacbec2);
        self.face([25, 15], [23, 12], [23, 15], 0x536673);
        self.box_at(7, 15, 18, 2, color);
        self.box_at(7, 15, 12, 1, light);
        self.box_at(8, 18, 16, 4, 0x214259);
        self.box_at(8, 19, 16, 3, 0x397998);
        self.face([8, 19], [18, 19], [8, 22], 0x83d4e7);
        self.face([20, 19], [24, 19], [17, 22], 0x69b5d3);
        for x in [12, 19] {
            self.box_at(x, 18, 1, 4, INK);
        }
        for x in [8, 20] {
            self.box_at(x, 23, 4, 3, dark);
            self.box_at(x, 23, 4, 2, color);
        }
        self.box_at(13, 23, 6, 3, 0x405362);
        self.box_at(13, 23, 6, 1, 0x859aa5);
        self.box_at(15, 24, 1, 2, INK);
        self.box_at(12, 26, 8, 1, 0x71818b);

        self.box_at(12, 12, 8, 2, INK);
        self.box_at(14, 10, 4, 3, 0x42596a);
        self.box_at(14, 11, 1, 2, 0xbad0d4);
        self.dish(color, tick);
    }

    fn dish(&mut self, color: u32, tick: u64) {
        let sweep = ((tick % SWEEP) as f32 * (TAU / SWEEP as f32)).sin();
        let [x, y] = self.origin;
        let scale = self.scale;
        let point = |u: f32, v: f32| [x + u * scale, y + v * scale];
        // The dish pivots about its foot. Tilt the projected rim toward
        // the feed horn and foreshorten the bowl as it turns away.
        let rim: [_; 12] = std::array::from_fn(|i| {
            let (s, c) = (i as f32 * (TAU / 12.)).sin_cos();
            let u = 6.9 * c - 0.65 * sweep * s;
            let v = 2.2 * sweep * c + (2.85 - 0.75 * sweep * sweep) * s;
            (u, v)
        });
        let center = 16. + 1.8 * sweep;
        // Dark silhouette, lower casing, polished lip, then concave panels.
        for (hub, radius, steel) in [
            (point(16., 13.4), 1.10, INK),
            (point(16., 12.9), 1., 0x526b79),
            (point(center, 8.), 1., 0xe6f1ee),
            (point(center, 9.), 0.81, 0x92b1be),
        ] {
            let edge = |(u, v): (f32, f32)| point(center + radius * u, 8.1 + radius * v);
            for (i, &p) in rim.iter().enumerate() {
                let q = rim[(i + 1) % rim.len()];
                let tint = if radius < 1. {
                    shade(steel, (p.1 * 14. - p.0 * 3.) as i32)
                } else {
                    steel
                };
                self.canvas.tri(hub, edge(p), edge(q), tint);
            }
        }
        let feed = point(16. + 6.1 * sweep, 4.4);
        for (width, tint) in [(1.05, INK), (0.48, 0xc8d9d9)] {
            for i in [2, 4] {
                let (u, v) = rim[i];
                self.canvas
                    .line(point(center + u, 8.1 + v), feed, width * scale, tint);
            }
        }
        let [fx, fy] = feed;
        self.canvas.rect(
            fx - 1.75 * scale,
            fy - 1.3 * scale,
            3.5 * scale,
            2.6 * scale,
            INK,
        );
        self.canvas.rect(
            fx - 1.2 * scale,
            fy - 0.75 * scale,
            2.4 * scale,
            1.5 * scale,
            color,
        );
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::Canvas;

    fn render(tick: u64, scale: f32) -> Canvas {
        let mut c = Canvas::new(1200, 740);
        Sprite {
            canvas: &mut c,
            origin: [100., 100.],
            scale,
        }
        .command_base(0x48e6f4, tick);
        c
    }

    #[test]
    fn sweep_keeps_team_color_and_clears_the_status_bars() {
        for scale in [1.5, 3., 10.] {
            for tick in 0..SWEEP {
                let c = render(tick, scale);
                assert!(c.vertices.len() < 650);
                assert!(
                    c.vertices
                        .iter()
                        .any(|v| v.color == [72. / 255., 230. / 255., 244. / 255., 1.])
                );
                for v in &c.vertices {
                    let x = ((v.pos[0] + 1.) * c.w * 0.5 - 100.) / scale;
                    let y = ((1. - v.pos[1]) * c.h * 0.5 - 100.) / scale;
                    assert!((0.999..=31.001).contains(&x), "{tick} {x}");
                    assert!((2.999..=28.001).contains(&y), "{tick} {y}");
                }
            }
        }
    }

    #[test]
    fn dish_sweeps_both_ways_and_repeats_at_large_ticks() {
        let frame = |tick| {
            render(tick, 3.)
                .vertices
                .into_iter()
                .map(|v| (v.pos, v.color))
                .collect::<Vec<_>>()
        };
        assert_ne!(frame(0), frame(SWEEP / 4));
        assert_ne!(frame(SWEEP / 4), frame(3 * SWEEP / 4));
        assert_eq!(frame(0), frame(SWEEP));
        assert_eq!(frame(u64::MAX), frame(u64::MAX - SWEEP));
    }
}
