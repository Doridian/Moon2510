//! A single direct hit. Keep the flash attached to the barrel and the
//! bright part of the tracer near the impact, even over a very long range.
use super::Canvas;

pub(super) fn draw(c: &mut Canvas, muzzle: [f32; 2], hit: [f32; 2], width: f32) {
    let [dx, dy] = [hit[0] - muzzle[0], hit[1] - muzzle[1]];
    let length = dx.hypot(dy);
    if length < 0.001 {
        return;
    }
    let (u, v) = (dx / length, dy / length);
    let point = |along: f32, across: f32| {
        [
            muzzle[0] + along * u - across * v,
            muzzle[1] + along * v + across * u,
        ]
    };

    // Keep a hairline of incandescent exhaust between the two flashes.
    let start = c.vertices.len();
    c.tri(
        point(0., width * 0.4),
        point(0., -width * 0.4),
        hit,
        0xffbf67,
    );
    for vertex in &mut c.vertices[start..] {
        vertex.color[3] = 0.24;
    }
    let flare = (width * 2.5).min(length * 0.3);
    c.line(muzzle, point(flare, 0.), width * 1.65, 0xef7128);
    c.tri(
        point(0., width * 0.55),
        point(0., -width * 0.55),
        point(flare * 1.3, 0.),
        0xfff9cc,
    );

    // Interpolate opacity across the two wings of the glow. The white
    // core and amber jacket have shorter, separately tapered tails.
    let trail = (width * 22.).min(length * 0.72);
    for side in [-1., 1.] {
        let start = c.vertices.len();
        c.tri(
            point(length - trail, 0.),
            hit,
            point(length, side * width * 2.6),
            0xff972f,
        );
        c.vertices[start].color[3] = 0.;
        c.vertices[start + 1].color[3] = 0.38;
        c.vertices[start + 2].color[3] = 0.;
    }
    for (reach, radius, tint) in [(1., 0.87, 0xff9735), (0.68, 0.52, 0xfff9cc)] {
        let start = c.vertices.len();
        c.tri(
            point(length - reach * trail, 0.),
            point(length, radius * width),
            point(length, -radius * width),
            tint,
        );
        c.vertices[start].color[3] = 0.12;
    }

    // A fixed asymmetric fan in shot-local coordinates. No clock or random
    // state is needed, and the tips stay within 0.24 tile of the impact.
    for (forward, sideways) in [
        (-1.4, 2.9),
        (-0.7, -3.8),
        (1.3, 3.6),
        (1.9, -2.5),
        (3.6, 1.4),
        (4.1, -0.6),
    ] {
        let offset = width * 0.07;
        let start = c.vertices.len();
        c.tri(
            point(length - sideways * offset, forward * offset),
            point(length + sideways * offset, -forward * offset),
            point(length + forward * width, sideways * width),
            0xffce72,
        );
        c.vertices[start + 2].color[3] = 0.26;
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::art::shot;

    // Measure screen-space offsets from the center of a 1200x740 canvas.
    fn offset(pos: [f32; 2]) -> [f32; 2] {
        [pos[0] * 600., -pos[1] * 370.]
    }

    #[test]
    fn the_taper_and_sparks_rotate_with_the_shot_and_stop_at_a_fixed_radius() {
        let sample = |to| {
            let mut c = Canvas::new(1200, 740);
            draw(&mut c, [600., 370.], to, 2.);
            c.vertices
                .into_iter()
                .map(|v| (v.pos, v.color))
                .collect::<Vec<_>>()
        };
        let east = sample([800., 370.]);
        assert_eq!(east, sample([800., 370.]));
        let south = sample([600., 570.]);
        assert_eq!(east.len(), south.len());
        let mut tips = [0; 2];
        for (&(p, color), &(q, rotated)) in east.iter().zip(&south) {
            let [x, y] = offset(p);
            let [a, b] = offset(q);
            assert_eq!(color, rotated);
            assert!((x - b).abs() < 0.001 && (y + a).abs() < 0.001);
            // No full-bright ribbon through the middle of a long shot.
            assert!(color[3] < 1. || !(8. ..=150.).contains(&x));
            if x > 201. {
                assert!((x - 200.).hypot(y) <= 8.5);
                tips[usize::from(y > 0.)] += 1;
            }
        }
        assert!(tips.iter().all(|&n| n > 0));
        assert!(east.iter().any(|v| v.1[3] == 0.));
        assert!(east.iter().any(|v| (0.1..0.5).contains(&v.1[3])));
        assert_eq!(sample([20000., 370.]).len(), east.len());
        assert!(east.len() <= 48);
        assert!(sample([600., 370.]).is_empty());
    }

    #[test]
    fn kinetic_shots_preserve_barrel_and_impact_centers_at_both_detail_levels() {
        let mut swatch = Canvas::new(1200, 740);
        swatch.rect(0., 0., 1., 1., 0xef7128);
        for size in [12., 31.99, 32., 96.] {
            let mut c = Canvas::new(1200, 740);
            let muzzle = [613., 363.];
            shot(&mut c, [600., 370.], [800., 370.], size, Some(muzzle), None);
            if size < 32. {
                assert_eq!(c.vertices.len(), 48);
            } else {
                assert!((49..=84).contains(&c.vertices.len()));
            }
            let flash: Vec<_> = c
                .vertices
                .iter()
                .filter(|v| v.color == swatch.vertices[0].color)
                .map(|v| offset(v.pos))
                .collect();
            assert_eq!(flash.len(), 6);
            let core = &c.vertices[c.vertices.len() - 6..];
            for axis in 0..2 {
                let start = (flash[0][axis] + flash[4][axis]) * 0.5;
                let end = (offset(core[0].pos)[axis] + offset(core[2].pos)[axis]) * 0.5;
                assert!((start - [13., -7.][axis]).abs() < 0.001);
                assert!((end - [200. - 0.24 * size, 0.][axis]).abs() < 0.001);
            }
        }
    }

    #[test]
    fn same_tile_kinetic_shot_has_only_the_centered_hit() {
        let mut c = Canvas::new(1200, 740);
        let center = [600., 370.];
        shot(&mut c, center, center, 48., Some([650., 420.]), None);
        assert_eq!(c.vertices.len(), 18);
        assert!(
            c.vertices
                .iter()
                .all(|v| offset(v.pos).iter().all(|n| n.abs() <= 13.))
        );
    }
}
