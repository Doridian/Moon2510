//! Wheel ruts and tread impressions left by observed one-cell steps.
use super::Canvas;
use crate::display::facing::TRAIL_TICKS;

pub(super) fn draw(
    c: &mut Canvas,
    [x, y]: [f32; 2],
    to: [f32; 2],
    size: f32,
    carrier: bool,
    age: f32,
) {
    let lifetime = f32::from(TRAIL_TICKS);
    let (dx, dy) = (to[0] - x, to[1] - y);
    let length = dx.hypot(dy);
    if age <= 0. || age >= lifetime || size <= 0. || length < 0.001 {
        return;
    }
    // Match the axles of the procedural chassis. Offsets are perpendicular
    // to travel even when a diagonal step covers more than one tile width.
    let (axle, width) = if carrier { (6., 2.4) } else { (6.5, 4.) };
    let point = |t: f32, side: f32| {
        let offset = side * size / (32. * length);
        [x + dx * t - dy * offset, y + dy * t + dx * offset]
    };
    let traveled = age.min(1.);
    // A new segment starts with the same opacity as the previous one's
    // tip. Its last impression disappears exactly at the retention limit.
    let fade = |t: f32| (1. - (age - t) / (lifetime - 1.)).max(0.);
    let mut stamp = |start: f32, end: f32, breadth: f32, opacity: f32| {
        let end = end.min(traveled);
        if end <= start {
            return;
        }
        let a = opacity * fade(start);
        let b = opacity * fade(end);
        for center in [-axle, axle] {
            let [left, right] = [center - breadth * 0.5, center + breadth * 0.5];
            let [p, q] = [point(start, left), point(start, right)];
            let [r, s] = [point(end, left), point(end, right)];
            let first = c.vertices.len();
            c.tri(p, q, r, 0x0b0e0d);
            c.tri(r, q, s, 0x0b0e0d);
            for (vertex, alpha) in c.vertices[first..].iter_mut().zip([a, a, b, b, a, b]) {
                vertex.color[3] = alpha;
            }
        }
    };
    stamp(0., 1., width, 0.18);
    if size >= 48. {
        // Fixed pitch per complete step keeps the pattern anchored to the
        // ground as the leading edge advances, including on diagonals.
        let count = if length > size * 1.2 { 11 } else { 8 };
        let detail = 0.14 * ((size - 44.) / 20.).min(1.);
        for i in 0..count {
            let start = (i as f32 + 0.28) / count as f32;
            stamp(start, start + 0.44 / count as f32, width * 1.14, detail);
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn paired_tracks_stay_behind_the_chassis_in_each_direction() {
        let mut c = Canvas::new(1200, 740);
        for (dx, dy) in [(1_f32, 0_f32), (0., -1.), (-1., 1.), (1., -1.)] {
            for size in [22., 32., 64., 112.] {
                let to = [600. + size * dx, 370. + size * dy];
                let len = dx.hypot(dy);
                for carrier in [false, true] {
                    c.vertices.clear();
                    draw(&mut c, [600., 370.], to, size, carrier, 0.5);
                    if size < 48. {
                        assert_eq!(c.vertices.len(), 12);
                    } else {
                        assert!((24..=84).contains(&c.vertices.len()));
                    }
                    let mut sides = [false; 2];
                    let mut outer = 0_f32;
                    for v in &c.vertices {
                        let [x, y] = [v.pos[0] * 600., -v.pos[1] * 370.];
                        let along = (x * dx + y * dy) / len;
                        let across = (y * dx - x * dy) / (len * size);
                        assert!(along >= -0.001 && along <= len * size * 0.5 + 0.001);
                        assert!(across.abs() > 0.12);
                        sides[usize::from(across > 0.)] = true;
                        outer = outer.max(across.abs());
                    }
                    assert_eq!(sides, [true; 2]);
                    assert_eq!(outer < 0.24, carrier);
                }
            }
        }
    }

    #[test]
    fn prints_join_without_an_opacity_step_and_fade_completely() {
        let mut c = Canvas::new(1200, 740);
        let paint = |c: &mut Canvas, age| {
            c.vertices.clear();
            draw(c, [600., 370.], [632., 370.], 32., false, age);
        };
        paint(&mut c, 0.);
        assert!(c.vertices.is_empty());
        let mut previous = 0.18;
        for age in 1..TRAIL_TICKS {
            paint(&mut c, f32::from(age));
            let start = c.vertices[0].color[3];
            let end = c.vertices[2].color[3];
            assert_eq!(previous, end);
            assert!(start < end);
            previous = start;
        }
        paint(&mut c, f32::from(TRAIL_TICKS));
        assert!(c.vertices.is_empty());
    }
}
