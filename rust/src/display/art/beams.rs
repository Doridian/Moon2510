//! One visible pulse. No interpolation between hits, no delayed targeting.
use super::Canvas;
use moon2510::world::Beam;

pub(super) fn draw(
    c: &mut Canvas,
    from: [f32; 2],
    to: [f32; 2],
    width: f32,
    kind: Beam,
    tick: u64,
) {
    let mut glow = |w, tint, alpha| {
        let start = c.vertices.len();
        c.line(from, to, width * w, tint);
        for v in &mut c.vertices[start..] {
            v.color[3] = alpha;
        }
    };
    if kind == Beam::Thermal {
        glow(5., 0xfe280f, 0.18);
        glow(2.6, 0xff4922, 0.78);
        glow(1.45, 0xff9824, 1.);
        glow(0.62, 0xffffd8, 1.);
        return;
    }
    let [dx, dy] = [to[0] - from[0], to[1] - from[1]];
    let length = dx.hypot(dy);
    if length < 0.001 {
        return;
    }
    glow(4.5, 0x426bff, 0.25);
    // The number of bends is bounded even for a shot across a large map.
    // The same tick has the same bends after a pan or a replay jump.
    let count = (length / (width * 4.)).round().clamp(2., 28.) as usize;
    const SHAPE: [f32; 11] = [
        0.48, -0.73, 0.21, -0.34, 0.98, -0.41, 0.84, 0.13, -0.96, 0.23, -0.4,
    ];
    let point = |i: usize| {
        if i == 0 {
            return from;
        }
        if i == count {
            return to;
        }
        let t = i as f32 / count as f32;
        let d = SHAPE[(i + (tick % SHAPE.len() as u64) as usize) % SHAPE.len()]
            * (width * 1.45).min(length * 0.14)
            / length;
        [from[0] + t * dx - d * dy, from[1] + t * dy + d * dx]
    };
    for (multiplier, color) in [(1.8, 0x309dfe), (0.75, 0xe0ffff)] {
        let mut p = from;
        for i in 1..=count {
            let q = point(i);
            c.line(p, q, width * multiplier, color);
            p = q;
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn electric_arcs_have_bounded_detail_and_thermal_pulses_are_straight() {
        let sample = |kind, tick| {
            let mut c = Canvas::new(1200, 740);
            draw(&mut c, [-200., 70.], [2000., 170.], 2., kind, tick);
            assert!(c.vertices.len() <= 6 + 28 * 12);
            c.vertices
                .into_iter()
                .map(|v| (v.pos, v.color))
                .collect::<Vec<_>>()
        };
        let arc = sample(Beam::Electric, 1);
        assert_eq!(arc, sample(Beam::Electric, 1));
        assert_ne!(arc, sample(Beam::Electric, 6));
        let heat = sample(Beam::Thermal, 1);
        assert_eq!(heat.len(), 24);
        assert_eq!(heat, sample(Beam::Thermal, 6));
        assert_ne!(heat, arc);
    }

    #[test]
    fn vertical_beams_only_show_the_hit_on_the_tile() {
        for beam in [Beam::Electric, Beam::Thermal] {
            let mut c = Canvas::new(1200, 740);
            super::super::shot(
                &mut c,
                [600., 370.],
                [600., 370.],
                48.,
                Some([680., 450.]),
                Some((beam, 5)),
            );
            assert_eq!(c.vertices.len(), 18);
            assert!(
                c.vertices
                    .iter()
                    .all(|v| v.pos[0].abs() * 600. <= 13. && v.pos[1].abs() * 370. <= 13.)
            );
        }
    }
}
