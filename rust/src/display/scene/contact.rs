//! A short, local minimap pulse. Caller handles visibility and clipping.
use super::{Canvas, INK};
use std::f32::consts::TAU;

const CORAL: u32 = 0xff8068;

pub(super) fn ping(c: &mut Canvas, [x, y]: [f32; 2], age: u64) {
    if age >= 60 {
        return;
    }
    let t = age as f32 / 60.;
    let spread = t * (2. - t);
    let scale = ((60 - age) as f32 / 10.).min(1.);
    let start = c.vertices.len();
    let rays: [_; 24] = std::array::from_fn(|i| (i as f32 * (TAU / 24.)).sin_cos());
    let point = |i: usize, r: f32| {
        let (sin, cos) = rays[i % rays.len()];
        [x + cos * r * scale, y + sin * r * scale]
    };

    // Leave the contact itself visible. The outer wave breaks into four
    // arcs so nearby terrain and markers show through as it expands.
    for (radius, broken) in [(3.4 + 2.2 * spread, false), (7. + 4.4 * spread, true)] {
        for i in 0..rays.len() {
            if broken && matches!(i % 6, 0 | 5) {
                continue;
            }
            // Adjacent bands avoid blending a translucent stroke into its
            // own outline or doubling the opacity at segment boundaries.
            for (lo, hi, color) in [(-1.35, -0.67, INK), (-0.67, 0.67, CORAL), (0.67, 1.35, INK)] {
                let a = point(i, radius + lo);
                let b = point(i, radius + hi);
                let d = point(i + 1, radius + lo);
                let e = point(i + 1, radius + hi);
                c.tri(a, b, e, color);
                c.tri(a, e, d, color);
            }
        }
    }
    for v in &mut c.vertices[start..] {
        v.color[3] = 1. - t * t;
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn rings_expand_within_the_minimap_budget_then_fade_away() {
        let mut c = Canvas::new(1200, 740);
        let center = [1093.5, 145.25];
        let mut previous = 0.;
        let mut opacity = 1.;
        for age in 0..60 {
            c.vertices.clear();
            ping(&mut c, center, age);
            let mut extent = 0_f32;
            for v in &c.vertices {
                let dx = (v.pos[0] + 1.) * c.w * 0.5 - center[0];
                let dy = (1. - v.pos[1]) * c.h * 0.5 - center[1];
                let radius = dx.hypot(dy);
                assert!((0.0..13.).contains(&radius));
                if age <= 50 {
                    assert!(radius > 2.);
                }
                extent = extent.max(radius);
                assert!(v.color[3] > 0. && v.color[3] <= opacity);
            }
            if age <= 50 {
                assert!(extent > previous);
            } else {
                assert!(extent < previous);
            }
            previous = extent;
            opacity = c.vertices[0].color[3];
        }
        assert!(previous < 1.3 && opacity < 0.04);
        c.vertices.clear();
        for age in [60, 61, u64::MAX] {
            ping(&mut c, center, age);
        }
        assert!(c.vertices.is_empty());
    }

    #[test]
    fn coral_and_outline_leave_the_underlying_frame_alone() {
        let mut c = Canvas::new(1200, 740);
        c.rect(0., 0., c.w, c.h, 0xffffff);
        let first = c.vertices.len();
        ping(&mut c, [900., 180.], 30);
        assert!(c.vertices[..first].iter().all(|v| v.color == [1.; 4]));
        for rgb in [CORAL, INK] {
            let color = [16_u32, 8, 0].map(|shift| ((rgb >> shift) & 255) as f32 / 255.);
            assert!(c.vertices[first..].iter().any(|v| v.color[..3] == color));
        }
        assert!(c.vertices[first..].iter().all(|v| v.color[3] == 0.75));
    }
}
