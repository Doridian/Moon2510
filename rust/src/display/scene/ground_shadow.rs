//! A feathered contact shadow for the fallback chassis. Keep the whole
//! silhouette inside the drawn cell, even with the sun at the horizon.
use super::{Canvas, art};

pub(super) fn draw(c: &mut Canvas, [x, y]: [f32; 2], size: f32, heading: f32, carrier: bool) {
    if size < 16. {
        return;
    }
    let light = c.placements.light;
    let x = x - light.direction[0] * 0.065 * size;
    let y = y + (0.032 - light.direction[1] * 0.049) * size;
    let opacity = 0.22 + 0.43 * light.sun[0];
    let [dx, dy] = art::projected_step(size, heading);
    // Haulers have a longer wheelbase and narrower tires than the tracks.
    let [front, side, shoulder, axle] = if carrier {
        [0.395, 0.244, 0.311, 0.126]
    } else {
        [0.355, 0.304, 0.255, 0.190]
    };
    let corners = [
        [front, axle],
        [shoulder, side],
        [-shoulder, side],
        [-front, axle],
        [-front, -axle],
        [-shoulder, -side],
        [shoulder, -side],
        [front, -axle],
    ]
    .map(|[forward, right]| {
        let u = dx * forward - dy * right;
        let v = dy * forward + dx * right;
        [[x + u * 0.81, y + v * 0.81], [x + u, y + v]]
    });
    for i in 0..corners.len() {
        let [a, b] = corners[i];
        let [d, e] = corners[(i + 1) % corners.len()];
        let start = c.vertices.len();
        c.tri([x, y], a, d, 0x030810);
        c.tri(a, b, d, 0x030810);
        c.tri(d, b, e, 0x030810);
        for (v, weight) in c.vertices[start..]
            .iter_mut()
            .zip([1., 1., 1., 1., 0., 1., 1., 0., 0.])
        {
            v.color[3] = opacity * weight;
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::light::Light;
    use std::f32::consts::TAU;

    #[test]
    fn wheels_and_tracks_fit_on_one_tile_throughout_the_light_cycle() {
        let mut c = Canvas::new(1200, 740);
        draw(&mut c, [600., 370.], 15., 0., false);
        assert!(c.vertices.is_empty());
        for carrier in [true, false] {
            for phase in (0..=255).step_by(8) {
                c.placements.light = Light::phase(phase);
                for i in 0..32 {
                    c.vertices.clear();
                    draw(&mut c, [600., 370.], 96., i as f32 * TAU / 32., carrier);
                    assert_eq!(c.vertices.len(), 72);
                    for v in &c.vertices {
                        assert!((v.pos[0] * 600.).abs() < 48.);
                        assert!((v.pos[1] * 370.).abs() < 48.);
                        assert!((0.0..0.51).contains(&v.color[3]));
                    }
                    let center = &c.vertices[0];
                    assert!(center.color[3] > 0.3);
                    assert_eq!(c.vertices[4].color[3], 0.);
                    assert!(
                        (center.pos[0] * 600. + 96. * 0.065 * c.placements.light.direction[0])
                            .abs()
                            < 0.001
                    );
                }
            }
        }
    }
}
