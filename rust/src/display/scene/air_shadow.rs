//! Aircraft shadows use the moving ground position, independently of hull lift.
use super::{Canvas, View};
use crate::display::facing::SIN;

// Nose to tail: distance forward, half-span and density at the spine.
// The narrow waist separates the swept wing from the tailplane.
const SECTIONS: [[f32; 3]; 8] = [
    [0.44, 0.018, 0.],
    [0.31, 0.070, 0.9],
    [0.15, 0.102, 1.],
    [-0.105, 0.434, 1.],
    [-0.148, 0.416, 0.8],
    [-0.198, 0.084, 0.9],
    [-0.314, 0.191, 0.8],
    [-0.389, 0.104, 0.],
];

impl View {
    pub(super) fn air_ground(
        &self,
        c: &Canvas,
        [x, y]: [f32; 2],
        altitude: u8,
    ) -> Option<[f32; 2]> {
        // The lifted, smaller aircraft can leave the viewport while its
        // shadow still crosses the edge. Preserve the interpolated offset.
        let ground = [x, y + f32::from(altitude) / 64. * self.size];
        self.symbol_visible(c, (ground, self.size))
            .then_some(ground)
    }

    pub(super) fn air_shadow(&self, c: &mut Canvas, center: [f32; 2], altitude: u8, heading: f32) {
        if let Some(ground) = self.air_ground(c, center, altitude) {
            draw(c, ground, self.size, altitude, heading);
        }
    }
}

fn draw(c: &mut Canvas, [x, y]: [f32; 2], size: f32, altitude: u8, heading: f32) {
    if altitude == 0 {
        return;
    }
    let height = f32::from(altitude.min(8)) / 8.;
    let light = c.placements.light;
    let opacity = (0.22 + 0.48 * light.sun[0]) * (1. - 0.22 * height);
    // Offset away from the sun and toward the bottom of the tile so the
    // gap below the rising aircraft remains visible on the tactical grid.
    let x = x - size * 0.055 * height * light.direction[0];
    let y = y + size * (0.05 + 0.15 * height);
    let scale = size * (0.92 - 0.08 * height);
    let (east, north) = heading.sin_cos();
    let rows = SECTIONS.map(|[forward, span, density]| {
        [-span, 0., span].map(|right| {
            let pos = [
                x + scale * (east * forward + north * right),
                y + scale * SIN * (east * right - north * forward),
            ];
            (pos, if right == 0. { density * opacity } else { 0. })
        })
    });
    // Share the spine and feather to transparent at the silhouette.
    // Mirror the diagonals so both wing roots have the same falloff.
    for pair in rows.windows(2) {
        let [left, mid, right] = pair[0];
        let [l, m, r] = pair[1];
        for [a, b, d] in [[left, mid, l], [l, mid, m], [mid, right, r], [mid, r, m]] {
            let start = c.vertices.len();
            c.tri(a.0, b.0, d.0, 0x030810);
            for (v, (_, alpha)) in c.vertices[start..].iter_mut().zip([a, b, d]) {
                v.color[3] = alpha;
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::light::Light;
    use crate::display::scene::{Layer, TOP};
    use std::f32::consts::{FRAC_PI_2, TAU};

    #[test]
    fn shadow_stays_visible_as_the_plane_crosses_the_top_edge() {
        let mut c = Canvas::new(1200, 740);
        let view = View {
            x: 0.,
            y: 0.,
            size: 88.,
            minimap: None,
            offsets: Default::default(),
            survivors: Default::default(),
            layer: Layer::Surface,
        };
        // Cruise lifts the center 11 pixels from y=40 and shrinks the
        // aircraft to 66 pixels. The tail of its shadow still reaches y=74.
        let plane = [600., 29.];
        assert!(!view.symbol_visible(&c, (plane, 66.)));
        assert_eq!(view.air_ground(&c, plane, 8), Some([600., 40.]));
        view.air_shadow(&mut c, plane, 8, 0.);
        assert!(
            c.vertices
                .iter()
                .any(|v| v.color[3] > 0. && (1. - v.pos[1]) * c.h * 0.5 > TOP)
        );
        c.vertices.clear();
        assert_eq!(view.air_ground(&c, [600., 8.], 8), None);
        view.air_shadow(&mut c, [600., 8.], 8, 0.);
        assert!(c.vertices.is_empty());

        // Preserve both sub-tile offsets while climbing between cells.
        for h in 1..=8 {
            let plane = [642.25, 216.5 - f32::from(h) * 1.375];
            assert_eq!(view.air_ground(&c, plane, h), Some([642.25, 216.5]));
        }
    }

    #[test]
    fn airborne_silhouette_stays_in_its_tile_at_every_heading() {
        let mut c = Canvas::new(1200, 740);
        draw(&mut c, [600., 370.], 64., 0, 0.);
        assert!(c.vertices.is_empty());
        for size in [7., 22., 144.] {
            for altitude in 1..=8 {
                for step in 0..32 {
                    c.vertices.clear();
                    c.placements.light = Light::phase(step * 8);
                    draw(
                        &mut c,
                        [600., 370.],
                        size,
                        altitude,
                        f32::from(step) * TAU / 32.,
                    );
                    assert_eq!(c.vertices.len(), 84);
                    assert!(c.vertices.iter().any(|v| v.color[3] > 0.2));
                    for v in &c.vertices {
                        assert!((v.pos[0] * 600.).abs() < size * 0.5);
                        assert!((v.pos[1] * 370.).abs() < size * 0.5);
                        assert!((0.0..0.55).contains(&v.color[3]));
                        assert_eq!(v.uv, [-1.; 2]);
                    }
                    for tri in c.vertices.as_chunks::<3>().0 {
                        assert!(tri.iter().any(|v| v.color[3] == 0.));
                        let [[x, y], [u, v], [a, b]] = tri.each_ref().map(|p| p.pos);
                        assert!((u - x) * (b - y) < (v - y) * (a - x));
                    }
                }
            }
        }
    }

    #[test]
    fn nose_turns_clockwise_and_cruise_is_lower_and_fainter() {
        let sample = |altitude, heading, phase| {
            let mut c = Canvas::new(1200, 740);
            c.placements.light = Light::phase(phase);
            draw(&mut c, [600., 370.], 100., altitude, heading);
            let nose = c.vertices[1].pos;
            let peak = c.vertices.iter().map(|v| v.color[3]).fold(0., f32::max);
            ([nose[0] * 600., -nose[1] * 370.], peak)
        };
        let (low, dark) = sample(1, 0., 128);
        let (north, high) = sample(8, 0., 128);
        let (east, _) = sample(8, FRAC_PI_2, 128);
        assert!(low[1] < north[1] && north[1] < 0.);
        assert!(north[0].abs() < 1. && east[0] > 30. && east[1] > 15.);
        assert!(dark > high && high > sample(8, 0., 0).1);
    }
}
