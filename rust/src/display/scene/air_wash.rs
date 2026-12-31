//! Dust lifted off the pad by a starting rotor, takeoff or touchdown.
//! Draw beneath the aircraft and its shadow, without retaining particles.
use super::Canvas;
use crate::display::facing::SIN;
use moon2510::world::FlightPhase;
use std::f32::consts::{FRAC_PI_2, TAU};

const PERIOD: u64 = 36;

pub(super) fn draw(
    c: &mut Canvas,
    [x, y]: [f32; 2],
    size: f32,
    phase: FlightPhase,
    altitude: u8,
    tick: u64,
) {
    if size < 16. {
        return;
    }
    // The wash spreads and dissipates on ascent, gathering close to
    // the hull again on descent. A blocked rotor can spin indefinitely.
    let height = f32::from(altitude.min(8)) / 8.;
    let strength = match phase {
        FlightPhase::Grounded | FlightPhase::Flying => return,
        FlightPhase::SpinUp => 0.48,
        FlightPhase::Rising | FlightPhase::Landing => 0.62 * (1. - 0.9 * height * height),
    };
    let turn = TAU * (tick % PERIOD) as f32 / PERIOD as f32;
    let spread = 0.39 + 0.05 * height;
    let width = (1.5 / size).clamp(0.047, 0.08);
    let light = c.placements.light.ground;
    // Uneven, tapered wisps leave gaps where the surface shows through.
    // The outer edge stays within the one revealed cell even at low zoom.
    for (i, length) in [1.13, 0.63, 0.94, 0.77].into_iter().enumerate() {
        let start = turn + i as f32 * FRAC_PI_2;
        let row = |t: f32| {
            let (dy, dx) = (start + length * t).sin_cos();
            let radius = spread - 0.06 * t;
            let point = |r| [x + size * dx * r, y + size * (0.05 + SIN * dy * r)];
            let fade = 4. * t * (1. - t);
            [
                (point(radius - width), 0.),
                (point(radius), strength * fade),
                (point(radius + 0.55 * width), 0.),
            ]
        };
        let mut previous = row(0.);
        for t in [0.25, 0.5, 0.75, 1.] {
            let next = row(t);
            let [a, b, d] = previous;
            let [e, f, g] = next;
            for [p, q, r] in [[a, b, e], [e, b, f], [b, d, f], [f, d, g]] {
                let first = c.vertices.len();
                c.tri(p.0, q.0, r.0, 0xffefc9);
                for (v, (_, alpha)) in c.vertices[first..].iter_mut().zip([p, q, r]) {
                    for (channel, tint) in v.color[..3].iter_mut().zip(light) {
                        *channel *= tint;
                    }
                    v.color[3] = alpha;
                }
            }
            previous = next;
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use FlightPhase::*;

    #[test]
    fn dust_spreads_and_fades_with_height_and_retraces_an_aborted_landing() {
        let mut c = Canvas::new(1200, 740);
        let mut sample = |phase, altitude, tick| {
            c.vertices.clear();
            draw(&mut c, [600., 370.], 64., phase, altitude, tick);
            c.vertices
                .iter()
                .map(|v| (v.pos, v.color))
                .collect::<Vec<_>>()
        };
        assert!(sample(Grounded, 0, 0).is_empty());
        assert!(sample(Flying, 8, 9).is_empty());
        let spin = sample(SpinUp, 0, 2);
        assert!(!spin.is_empty());
        assert_ne!(spin, sample(SpinUp, 0, 3));
        assert_eq!(spin, sample(SpinUp, 0, PERIOD + 2));
        let low = sample(Rising, 1, 0);
        let high = sample(Rising, 7, 0);
        assert_eq!(low, sample(Landing, 1, 0));
        assert_eq!(high, sample(Landing, 7, 0));
        let extent = |v: &[([f32; 2], [f32; 4])]| {
            v.iter().fold([0f32; 2], |[radius, opacity], (p, color)| {
                [radius.max(p[0].abs()), opacity.max(color[3])]
            })
        };
        let [near, strong] = extent(&low);
        let [far, faint] = extent(&high);
        assert!(near > 0. && far > near && strong > faint && faint > 0.);
    }

    #[test]
    fn wisps_stay_on_the_visible_pad_when_panning_and_zooming() {
        let mut c = Canvas::new(1200, 740);
        draw(&mut c, [600., 370.], 12., Rising, 2, 1);
        assert!(c.vertices.is_empty());
        for tick in (0..PERIOD).chain([u64::MAX]) {
            let mut reference = Vec::new();
            for (pad, size) in [([600., 370.], 22.), ([130., 212.], 22.), ([50., 61.], 88.)] {
                c.vertices.clear();
                draw(&mut c, pad, size, Rising, 8, tick);
                assert!(!c.vertices.is_empty());
                let local = c
                    .vertices
                    .iter()
                    .map(|v| {
                        let x = ((1. + v.pos[0]) * c.w * 0.5 - pad[0]) / size;
                        let y = ((1. - v.pos[1]) * c.h * 0.5 - pad[1]) / size;
                        assert!(x.abs().max(y.abs()) < 0.5);
                        assert!((0.0..=0.62).contains(&v.color[3]));
                        assert_eq!(v.uv, [-1.; 2]);
                        ([x, y], v.color)
                    })
                    .collect::<Vec<_>>();
                if reference.is_empty() {
                    reference = local;
                } else if size == 22. {
                    for ((point, tint), (p, color)) in reference.iter().zip(&local) {
                        assert_eq!(tint, color);
                        assert!((point[0] - p[0]).abs() < 1e-5);
                        assert!((point[1] - p[1]).abs() < 1e-5);
                    }
                }
            }
        }
    }
}
