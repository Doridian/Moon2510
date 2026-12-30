//! A short, broken wake for one observed step. Each crest has a white
//! ridge and fades to blue at its edges without a particle simulation.
use super::Canvas;
use crate::display::facing::TRAIL_TICKS;

pub(super) fn draw(c: &mut Canvas, from: [f32; 2], to: [f32; 2], size: f32, age: f32) {
    let life = age / f32::from(TRAIL_TICKS);
    let [dx, dy] = [to[0] - from[0], to[1] - from[1]];
    let length = dx.hypot(dy);
    if age <= 0. || !(0.0..1.).contains(&life) || size <= 0. || length == 0. {
        return;
    }
    let normal = [-dy / length, dx / length];
    let diagonal = dx != 0. && dy != 0.;
    let thickness = 0.056 + 0.024 * life;
    for side in [-1., 1.] {
        let point = |t: f32, offset: f32| {
            // Follow the stern. Break the foam between cells so a diagonal
            // step cannot paint either of the two unsighted side tiles.
            let along = t - 0.18;
            let spread = 0.08 + 0.13 * (1. - t) + 0.105 * life;
            let mut span = spread + offset;
            if diagonal {
                let room = 0.4 - (along - along.round()).abs();
                // Taper the whole crest to retain the bright rim.
                span *= (room * std::f32::consts::SQRT_2 / (spread + thickness)).min(1.);
            }
            let out = side * span * size;
            [
                from[0] + dx * along + normal[0] * out,
                from[1] + dy * along + normal[1] * out,
            ]
        };
        // Each interval stays on one side of the tile boundary. Stagger
        // the little glints so the two arms don't read as parallel rails.
        for (start, end, strength) in [(0., 0.36, 0.82), (0.41, 0.56, 0.56), (0.79, 1., 1.)] {
            if age <= start {
                break;
            }
            let tip = age.min(end);
            let fraction = (tip - start) / (end - start);
            let mid = start + (tip - start) * (0.5 + 0.085 * side);
            let width = thickness * strength * fraction;
            let ridge = point(mid, width * 0.15);
            let rim = [
                point(start, 0.),
                point(mid, width),
                point(tip, 0.),
                point(mid, -width),
            ];
            let alpha = 0.88 * strength * (1. - life) * fraction;
            for i in 0..4 {
                let first = c.vertices.len();
                c.tri(ridge, rim[i], rim[(i + 1) % 4], 0x83cde9);
                let tri = &mut c.vertices[first..];
                tri[0].color = [0.87, 0.97, 1., alpha];
                tri[1].color[3] = 0.;
                tri[2].color[3] = 0.;
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn foam_follows_the_stern_then_spreads_and_fades() {
        let mut c = Canvas::new(1200, 740);
        let mut sample = |age| {
            c.vertices.clear();
            draw(&mut c, [600., 370.], [700., 370.], 100., age);
            c.vertices
                .iter()
                .fold([0f32; 3], |[front, spread, peak], v| {
                    [
                        front.max(v.pos[0] * 600.),
                        spread.max(v.pos[1].abs()),
                        peak.max(v.color[3]),
                    ]
                })
        };
        let early = sample(0.25);
        let fresh = sample(1.);
        let old = sample(f32::from(TRAIL_TICKS) - 1.);
        assert!(early[0] > 0. && early[0] < 25. && fresh[0] > 75.);
        assert!(old[1] > fresh[1]);
        assert!(old[2] > 0. && old[2] < fresh[2] * 0.25);
    }

    #[test]
    fn every_crest_fits_in_one_of_the_two_visible_tiles() {
        let mut c = Canvas::new(1200, 740);
        let from = [600., 370.];
        for dx in [-96., 0., 96.] {
            for dy in [-96., 0., 96.] {
                let to = [from[0] + dx, from[1] + dy];
                for age in [0., 0.33, 0.9, 1., 4., 7.99, f32::from(TRAIL_TICKS)] {
                    c.vertices.clear();
                    draw(&mut c, from, to, 96., age);
                    if from == to || age == 0. || age >= f32::from(TRAIL_TICKS) {
                        assert!(c.vertices.is_empty());
                        continue;
                    }
                    assert!((1..=72).contains(&c.vertices.len()));
                    for tri in c.vertices.as_chunks::<3>().0 {
                        assert!([from, to].iter().any(|[x, y]| tri.iter().all(|v| {
                            let u = (v.pos[0] + 1.) * 600.;
                            let w = (1. - v.pos[1]) * 370.;
                            (u - x).abs().max((w - y).abs()) <= 96. * 0.4 + 0.001
                        })));
                    }
                }
            }
        }
    }
}
