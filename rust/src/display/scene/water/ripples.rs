//! Sparse, map-anchored wavelets. Each tile draws its own portion of a
//! crest, including any tails reaching in from the adjacent open water.
use super::{Canvas, Pos, TAU, vertex};

fn samples(x: u16, y: u16) -> impl FnMut() -> f32 {
    // Mix both coordinates before taking successive samples. A linear
    // seed alone produces conspicuous rows of regularly spaced glints.
    let mut bits = u32::from(x) | (u32::from(y) << 16);
    bits = (bits ^ (bits >> 16)).wrapping_mul(0x7feb_352d);
    bits = (bits ^ (bits >> 15)).wrapping_mul(0x846c_a68b);
    move || {
        bits = bits.wrapping_mul(1664525).wrapping_add(1013904223);
        (bits >> 16) as f32 / 65536.
    }
}

pub(super) fn draw(
    c: &mut Canvas,
    at: Pos,
    [x, y]: [f32; 2],
    size: f32,
    phase: f32,
    [west, east]: [bool; 2],
) {
    for (dx, enabled) in [(-1, west), (0, true), (1, east)] {
        if !enabled {
            continue;
        }
        let Some(source) = at.x.checked_add_signed(dx) else {
            continue;
        };
        let mut sample = samples(source, at.y);
        let coverage = sample();
        let count = usize::from(coverage > 0.28) + usize::from(coverage > 0.78);
        for _ in 0..count {
            let u = 0.055 + 0.89 * sample();
            let drift = (sample() * TAU + phase * 23.).sin();
            let v = 0.085 + 0.83 * sample() + 0.024 * drift;
            let tilt = (sample() - 0.5) * 0.085;
            let bend = (sample() - 0.5) * 0.041;
            let width = (size * (0.012 + 0.009 * sample())).clamp(0.6, 1.55);
            let alpha = 0.11 + 0.056 * drift + 0.045 * sample();
            for (sign, open) in [(-1., west), (1., east)] {
                let mut tip = u + sign * (0.18 + 0.44 * sample());
                if dx == 0 && !open {
                    tip = tip.clamp(0.015, 0.985);
                }
                // Use source coordinates throughout so both cells agree
                // exactly on the height, thickness and opacity at the seam.
                let left = -f32::from(dx);
                let start = u.clamp(left, left + 1.);
                let end = tip.clamp(left, left + 1.);
                if start == end {
                    continue;
                }
                let edge = |p: f32| {
                    let weight = 1. - (p - u) / (tip - u);
                    let h = v + (p - u) * tilt + (p - u).abs() * bend;
                    let color = [0.58, 0.87, 0.87, alpha * weight];
                    let point =
                        |side: f32| [x + (p - left) * size, y + h * size + side * width * weight];
                    (point(-1.), point(1.), color)
                };
                let (a, b, base) = edge(start);
                let (d, e, tail) = edge(end);
                vertex(c, a, base);
                vertex(c, b, base);
                vertex(c, d, tail);
                if end != tip {
                    vertex(c, b, base);
                    vertex(c, e, tail);
                    vertex(c, d, tail);
                }
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn shared_wave_profiles_match_and_open_water_stays_sparse() {
        let mut a = Canvas::new(1200, 740);
        let mut b = Canvas::new(1200, 740);
        let seam = 2. * 160. / a.w - 1.;
        let profile = |c: &Canvas| {
            let mut points = c
                .vertices
                .iter()
                .filter(|v| v.pos[0] == seam)
                .map(|v| (v.pos[1], v.color))
                .collect::<Vec<_>>();
            points.sort_by(|a, b| a.0.total_cmp(&b.0));
            points.dedup();
            points
        };
        let mut crossings = 0;
        let mut empty = 0;
        let mut cost = 0;
        for x in 1..=128 {
            a.vertices.clear();
            b.vertices.clear();
            draw(&mut a, Pos { x, y: 7 }, [96., 50.], 64., 1.3, [true; 2]);
            draw(
                &mut b,
                Pos { x: x + 1, y: 7 },
                [160., 50.],
                64.,
                1.3,
                [true; 2],
            );
            let edge = profile(&a);
            assert_eq!(edge, profile(&b));
            crossings += usize::from(!edge.is_empty());
            empty += usize::from(a.vertices.is_empty());
            // At most two centers and four incoming tails.
            assert!(a.vertices.len() <= 36);
            cost += a.vertices.len();
        }
        assert!((32..112).contains(&crossings));
        assert!(empty > 0);
        assert!(cost < 128 * 15);
    }

    #[test]
    fn banks_and_fog_get_complete_tapered_crests_with_no_spill() {
        let mut c = Canvas::new(1200, 740);
        let mut animated = false;
        for size in [16., 46., 320.] {
            for x in 0..64 {
                let at = Pos { x, y: 3 };
                c.vertices.clear();
                draw(&mut c, at, [80., 100.], size, 0., [false; 2]);
                let before = c.vertices.first().map(|v| v.pos);
                c.vertices.clear();
                draw(&mut c, at, [80., 100.], size, 0.1, [false; 2]);
                animated |= before != c.vertices.first().map(|v| v.pos);
                assert!(c.vertices.len() <= 12);
                for triangle in c.vertices.as_chunks::<3>().0 {
                    assert_eq!(triangle[2].color[3], 0.);
                    for v in triangle {
                        let dx = (v.pos[0] + 1.) * c.w * 0.5 - 80.;
                        let dy = (1. - v.pos[1]) * c.h * 0.5 - 100.;
                        assert!(dx > 0. && dx < size && dy > 0. && dy < size);
                        assert!((0.0..0.22).contains(&v.color[3]));
                    }
                }
            }
        }
        assert!(animated);
    }
}
