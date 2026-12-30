//! A hit lights the rim of the shield. Its last charge breaks the rim
//! into separate arcs that spread away from the hull.
use super::Canvas;
use std::f32::consts::FRAC_1_SQRT_2 as D;

const RIM: [[f32; 2]; 16] = [
    [1., 0.],
    [0.924, 0.383],
    [D, D],
    [0.383, 0.924],
    [0., 1.],
    [-0.383, 0.924],
    [-D, D],
    [-0.924, 0.383],
    [-1., 0.],
    [-0.924, -0.383],
    [-D, -D],
    [-0.383, -0.924],
    [0., -1.],
    [0.383, -0.924],
    [D, -D],
    [0.924, -0.383],
];

pub(super) fn flare(c: &mut Canvas, [x, y]: [f32; 2], size: f32, age: f32, broken: bool) {
    if !(0.0..6.0).contains(&age) || !size.is_finite() || size < 16. {
        return;
    }
    // Reserve both status strips even on a clean replay. The shield sits
    // under the hull bar at row 1 and the progress bar starts on row 29.
    let scale = size / 32.;
    let top = -15. * scale + 2. * (2.4 * scale).clamp(2., 5.) + 2.;
    let bottom = 13. * scale - 1.;
    let y = y + (top + bottom) * 0.5;
    let rx = size * 0.49;
    let ry = (bottom - top) * 0.5;
    let fade = (1. - age / 6.) * (1. - age / 12.);
    let travel = if broken { 0.13 } else { 0.08 };
    let radius = 0.91 - travel * fade;
    let width = (5. / size).clamp(0.09, 0.22);
    let edge = [0.03, 0.56, 1., 0.];
    let row = |i: usize| {
        let [dx, dy] = RIM[i % RIM.len()];
        let point = |r| [x + dx * rx * r, y + dy * ry * r];
        // Bright opposing glints on a continuous shield. On collapse each
        // fragment has a bright tip and a trailing, dimmer end.
        let glint = if broken {
            f32::from(i.is_multiple_of(2))
        } else {
            0.5 - dx * dy
        };
        let crest = [
            0.23 + 0.55 * glint,
            0.9 + 0.09 * glint,
            1.,
            fade * (0.62 + 0.34 * glint),
        ];
        let r = if broken {
            radius - 0.07 * (1. - glint)
        } else {
            radius
        };
        [
            (point(r - width), edge),
            (point(r), crest),
            (point(r + 0.4 * width), edge),
        ]
    };
    for i in (0..RIM.len()).step_by(if broken { 2 } else { 1 }) {
        let [inner, rim, outer] = row(i);
        let [a, b, d] = row(i + 1);
        for [p, q, r] in [[inner, rim, a], [a, rim, b], [rim, outer, b], [b, outer, d]] {
            let start = c.vertices.len();
            c.tri(p.0, q.0, r.0, 0);
            for (v, (_, color)) in c.vertices[start..].iter_mut().zip([p, q, r]) {
                v.color = color;
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn draw(size: f32, age: f32, broken: bool, clean: bool) -> Vec<([f32; 2], [f32; 4])> {
        let mut c = Canvas::new(1200, 740);
        c.no_hud = clean;
        flare(&mut c, [600., 370.], size, age, broken);
        c.vertices
            .into_iter()
            .map(|v| ([600. * v.pos[0], -370. * v.pos[1]], v.color))
            .collect()
    }

    #[test]
    fn flare_stays_between_status_bars_and_fades_on_clean_and_hud_frames() {
        assert!(draw(15., 0., false, false).is_empty());
        for size in [16., 32., 64., 144.] {
            for broken in [false, true] {
                let mut peak = 1.;
                let mut spread = 0.;
                for age in [0., 0.5, 2., 4.5, 5.99] {
                    let vertices = draw(size, age, broken, false);
                    assert_eq!(vertices, draw(size, age, broken, true));
                    let mut alpha = 0f32;
                    let mut radius = 0f32;
                    for ([x, y], [r, g, b, a]) in vertices {
                        let h = (0.075 * size).clamp(2., 5.);
                        assert!(x.abs() < size * 0.5);
                        assert!(y >= -15. * size / 32. + 2. * h + 2.);
                        assert!(y <= 13. * size / 32. - 1.);
                        assert!(r < g && g < b && b <= 1.);
                        assert!((0.0..1.).contains(&a));
                        alpha = alpha.max(a);
                        radius = radius.max(x.abs());
                    }
                    assert!(alpha > 0. && alpha < peak);
                    assert!(radius > spread);
                    peak = alpha;
                    spread = radius;
                }
                for age in [-1., 6., f32::NAN] {
                    assert!(draw(size, age, broken, false).is_empty());
                }
            }
        }
    }

    #[test]
    fn depletion_opens_gaps_in_the_rim() {
        let whole = draw(48., 1., false, false);
        let pieces = draw(48., 1., true, false);
        assert_eq!(whole.len(), 2 * pieces.len());
        assert!(whole.len() <= 192);
        // One seam per sector. Only the intact ring joins across all seams.
        for (ring, joined) in [(&whole, true), (&pieces, false)] {
            let sectors = ring.as_chunks::<12>().0;
            for pair in sectors.windows(2) {
                let touching = pair[0].iter().any(|v| pair[1].contains(v));
                assert_eq!(touching, joined);
            }
        }
    }
}
