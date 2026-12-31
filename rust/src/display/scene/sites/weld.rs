use super::{Canvas, Facing};
use crate::display::{
    Vertex,
    facing::{COS, SIN},
    models::{Model, grounded_bounds, model_point},
};

// Slice the mesh through the middle of the shader's amber band. Follow
// the frontmost segment at the moving torch's X, or its nearest endpoint.
fn seam(model: &Model, progress: f32, target: f32, yaw: Option<f32>) -> Option<[f32; 3]> {
    let (lo, hi) = model
        .vertices
        .iter()
        .fold((f32::INFINITY, f32::NEG_INFINITY), |(lo, hi), v| {
            (lo.min(v[2]), hi.max(v[2]))
        });
    let z = lo + (hi - lo) * (progress - 0.0175).max(progress * 0.5);
    // Rotate before selecting the frontmost seam. A different wall can
    // cover the old torch position after a camera turn.
    let rest = Facing::default();
    let pose = match yaw {
        Some(yaw) => model.instance([0.; 4], rest).rotate(yaw),
        None => model.instance([0.; 4], rest.overhead()),
    };
    let [cx, cy, _, scale] = if yaw.is_some() {
        grounded_bounds(pose.bounds, lo)
    } else {
        model.bounds
    };
    let [sin, cos, ..] = pose.angles;
    let mut best: Option<[f32; 2]> = None;
    let mut distance = f32::INFINITY;
    for [a, b, c] in model.vertices.as_chunks::<3>().0 {
        let (p, q, r) = match (a[2] > z, b[2] > z, c[2] > z) {
            (i, j, k) if i != j && i != k => (a, b, c),
            (i, j, k) if j != i && j != k => (b, a, c),
            (i, _, k) if k != i => (c, a, b),
            _ => continue,
        };
        let cross = |v: &[f32; 11]| {
            let t = (z - p[2]) / (v[2] - p[2]);
            // Fixed buildings use the same heading for hull and attachments.
            let axis = |i: usize| (p[i] + p[i + 8]) * (1. - t) + (v[i] + v[i + 8]) * t;
            let (x, y) = (axis(0), axis(1));
            [
                (x * sin + y * cos - cx) * scale,
                ((y * sin - x * cos) * SIN - z * COS - cy) * scale + 0.09,
            ]
        };
        let ([x0, y0], [x1, y1]) = (cross(q), cross(r));
        let x = target.clamp(x0.min(x1), x0.max(x1));
        let y = if x0 == x1 {
            y0.max(y1)
        } else {
            y0 + (y1 - y0) * ((x - x0) / (x1 - x0))
        };
        let dx = (x - target).abs();
        // Coincident edges can differ by a few ulps after rotation.
        if dx < distance - 0.00001
            || (dx - distance).abs() < 0.00001 && best.is_some_and(|[_, front]| y > front)
        {
            best = Some([x, y]);
            distance = dx;
        }
    }
    best.map(|[x, y]| [x, y, (z - lo) * scale])
}

pub(super) fn draw(
    c: &mut Canvas,
    model: &Model,
    center: [f32; 2],
    size: f32,
    progress: f32,
    tick: u64,
) {
    if size < 44. || progress <= 0. || progress >= 1. {
        return;
    }
    let t = (tick % 56) as f32;
    let perspective = c.placements.perspective.is_some();
    let Some([u, v, elevation]) = seam(
        model,
        progress,
        0.21 * (t * std::f32::consts::TAU / 56.).sin(),
        perspective.then_some(c.placements.yaw),
    ) else {
        return;
    };
    // Flat view fits the entire building inside its pad. In perspective
    // the roof of a tall structure can project above that square.
    let mut radius = (size * 0.11).min(12.);
    if !perspective {
        radius = radius.min(size * (0.5 - u.abs().max(v.abs())));
    }
    if radius < 4. {
        return;
    }
    let Some([x, y]) = model_point(c, center, size, [u, v, elevation]) else {
        return;
    };
    let pulse = 0.84 + 0.16 * (t * 2.4).sin();
    for (r, color) in [
        (radius, [0.22, 0.73, 1., 0.68 * pulse]),
        (radius * 0.46, [0.92, 1., 1., pulse]),
    ] {
        let corners = [[-1., -1.], [1., -1.], [1., 1.], [-1., 1.]];
        for i in [0, 1, 2, 0, 2, 3] {
            let [dx, dy] = corners[i];
            c.vertices.push(Vertex {
                depth_ratio: 1.,
                pos: [2. * (x + r * dx) / c.w - 1., 1. - 2. * (y + r * dy) / c.h],
                uv: [0.5 + dx * 0.5, -2.5 + dy * 0.5],
                color,
            });
        }
    }
    for (delay, drift, lift) in [(0., -0.9, 1.), (2., 0.3, 1.5), (5., 0.82, 1.1)] {
        let age = (t + delay) % 7. / 7.;
        let point = |a: f32| [x + radius * drift * a, y + radius * a * (0.7 * a - lift)];
        let start = c.vertices.len();
        c.line(point(age), point(age + 0.12), 1., 0xffdc89);
        for v in &mut c.vertices[start..] {
            v.color[3] = 1. - age;
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    // Two overlapping fins, each rising to a point at the center.
    fn fins(rest: Facing) -> Model {
        let (s, c) = rest.hull.sin_cos();
        let vertices = [-0.2, 0.1]
            .into_iter()
            .flat_map(|y| {
                [(-0.35, 0.), (0.35, 0.), (0., 0.3)].map(|(x, z)| {
                    let mut v = [0.; 11];
                    v[..3].copy_from_slice(&[x * s - y * c, x * c + y * s, z]);
                    v
                })
            })
            .collect();
        Model {
            vertices,
            bounds: [0., 0., 0., 1.],
            muzzles: vec![],
            damage: Default::default(),
            batches: vec![],
        }
    }

    #[test]
    fn light_tracks_the_front_surface_and_stays_on_a_tapering_roof() {
        for (height, expected_x) in [(0.5, 0.15), (0.75, 0.0875)] {
            let [x, y, z] = seam(
                &fins(Facing::default().overhead()),
                height + 0.0175,
                0.15,
                None,
            )
            .unwrap();
            assert!((x - expected_x).abs() < 0.0001);
            assert!((y - (0.09 + 0.1 * SIN - height * 0.3 * COS)).abs() < 0.0001);
            assert!((z - height * 0.3).abs() < 0.0001);
        }
    }

    #[test]
    fn yaw_selects_the_new_front_wall_before_projecting_the_torch() {
        let model = fins(Facing::default());
        for (yaw, south) in [(0., 0.1), (std::f32::consts::PI, 0.2)] {
            let [x, y, z] = seam(&model, 0.5175, 0.05, Some(yaw)).unwrap();
            assert!((x - 0.05).abs() < 0.0001);
            assert!((y - (south * SIN - 0.15 * COS)).abs() < 0.0001);
            assert!((z - 0.15).abs() < 0.0001);
        }
    }

    #[test]
    fn perspective_light_follows_the_raised_seam_about_the_board_center() {
        let light = |lens| {
            let mut c = Canvas::new(1200, 740);
            c.placements.perspective = lens;
            let rest = Facing::default();
            let model = fins(if lens.is_some() {
                rest
            } else {
                rest.overhead()
            });
            draw(&mut c, &model, [860., 490.], 180., 0.6, 0);
            let [a, b] = [0, 2].map(|i| c.vertices[i].pos);
            [(a[0] + b[0]) * 0.5, (a[1] + b[1]) * 0.5]
        };
        let [x, y] = light(None);
        let [u, v] = light(Some([0.1, 1000., 740.]));
        assert!(u > x);
        // The synthetic hull's origin is already at ground level. Remove
        // the flat status-bar offset before comparing perspective ratios.
        let grounded = y + 2. * 180. * 0.09 / 740.;
        assert!((u / x - (v - 0.1) / (grounded - 0.1)).abs() < 0.0001);
    }

    #[test]
    fn only_close_active_sites_animate_from_the_visible_tick() {
        let render = |size, progress, tick| {
            let mut c = Canvas::new(1200, 740);
            draw(
                &mut c,
                &fins(Facing::default()),
                [600., 370.],
                size,
                progress,
                tick,
            );
            c.vertices
                .iter()
                .map(|v| (v.pos, v.color))
                .collect::<Vec<_>>()
        };
        for (size, progress) in [(24., 0.5), (96., 0.), (96., 1.)] {
            assert!(render(size, progress, 12).is_empty());
        }
        let frame = render(96., 0.5, 12);
        assert!(!frame.is_empty());
        assert_eq!(frame, render(96., 0.5, 12));
        assert_ne!(frame, render(96., 0.5, 13));
        assert!(
            frame
                .iter()
                .all(|([x, y], _)| x.abs() * 600. < 48. && y.abs() * 370. < 48.)
        );
    }
}
