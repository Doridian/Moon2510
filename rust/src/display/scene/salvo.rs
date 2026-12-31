//! Several rockets can share one confirmed path. Keep their formation
//! local to that segment, without reconstructing a launcher or target.
use super::{Canvas, ProjectileKind, ProjectileSegment, View};

/// Return false to retain the single projectile glyph. The caller only
/// supplies moving segments that survived the current and prior sight tests.
/// Tail and head are fractional map coordinates. Size is pixels per tile
/// at the projected head, used only for the detail cutoff and radius cap.
pub(super) fn draw(
    c: &mut Canvas,
    view: &View,
    shot: ProjectileSegment,
    tail: [f32; 2],
    head: [f32; 2],
    size: f32,
) -> bool {
    let count = usize::from(shot.rockets);
    if shot.kind != ProjectileKind::Rocket || !(2..=8).contains(&count) || size < 20. {
        return false;
    }
    let [dx, dy] = [head[0] - tail[0], head[1] - tail[1]];
    let length = dx.hypot(dy);
    if length * size < 0.001 {
        return false;
    }
    let (u, v) = (dx / length, dy / length);

    // moving_shot checks both side cells of a diagonal step. Only that
    // rectangle is known, even when a rocket runs along a fog boundary.
    let from = shot.previous.tile;
    let to = shot.current.tile;
    if from.x.abs_diff(to.x) > 1 || from.y.abs_diff(to.y) > 1 {
        return false;
    }
    let inside = |&[x, y]: &[f32; 2]| {
        x > f32::from(from.x.min(to.x))
            && x < f32::from(from.x.max(to.x)) + 1.
            && y > f32::from(from.y.min(to.y))
            && y < f32::from(from.y.max(to.y)) + 1.
    };

    // At most four abreast. Offset the second rank by half a lane to
    // keep its white tips clear of the front rank's orange exhaust.
    let front = if count <= 4 { count } else { count.div_ceil(2) };
    let r = (size / 22.).min(2.5) / size * if count == 2 { 1.65 } else { 1.2 };
    let mut darts = [[[0.; 2]; 4]; 8];
    let darts = &mut darts[..count];
    for (i, dart) in darts.iter_mut().enumerate() {
        let rear = i >= front;
        let width = if rear { count - front } else { front };
        let column = (i % front) as f32 - (width - 1) as f32 * 0.5;
        let shift = if front * 2 == count {
            if rear { 0.25 } else { -0.25 }
        } else {
            0.
        };
        let lane = (column + shift) * 2.8;
        let lag = if rear { 3.2 } else { 0. } + 0.55 * column.abs() + 0.65 * (i % 2) as f32;
        let point = |along: f32, across: f32| {
            let x = along - lag * r;
            let y = (lane + across) * r;
            [head[0] + x * u - y * v, head[1] + x * v + y * u]
        };
        *dart = [
            point(-length.max(3. * r), 0.),
            point(1.5 * r, 0.),
            point(-r, 1.),
            point(-r, -1.),
        ];
        if !dart.iter().all(inside) {
            return false;
        }
        // Test the entire formation in map space. A screen-aligned box
        // around the endpoints can include an unseen tile after rotation.
        *dart = dart.map(|at| view.project_at(at).0);
    }
    for &[tail, _, left, right] in darts.iter() {
        let first = c.vertices.len();
        c.tri(tail, right, left, 0xff701b);
        c.vertices[first].color[3] = 0.;
    }
    for &[_, nose, left, right] in darts.iter() {
        c.tri(nose, left, right, 0xff931f);
        let core = |p: [f32; 2]| {
            std::array::from_fn(|i| p[i] * 0.65 + (nose[i] + left[i] + right[i]) * (0.35 / 3.))
        };
        c.tri(core(nose), core(left), core(right), 0xfff4d8);
    }
    true
}

#[cfg(test)]
mod tests {
    use super::super::Camera;
    use super::*;
    use crate::terminal::tunnel_fixture;
    use moon2510::{
        land::Land,
        mission::Layer,
        world::{Player, Pos, ProjectilePoint, World},
    };

    const VIEWER: Player = Player(0);
    const TILE: Pos = Pos { x: 10, y: 6 };
    type Sample = Vec<([f32; 2], [f32; 4])>;

    fn shot(rockets: u8) -> ProjectileSegment {
        ProjectileSegment {
            layer: Layer::Tunnel,
            previous: ProjectilePoint {
                tile: TILE,
                fraction: [32768; 2],
            },
            current: ProjectilePoint {
                tile: TILE,
                fraction: [49152, 32768],
            },
            kind: ProjectileKind::Rocket,
            rockets,
        }
    }

    fn render(w: &World, size: f32, trail: ProjectileSegment, phase: f32) -> Sample {
        let mut c = Canvas::new(1200, 740);
        let view = View {
            projection: None,
            layer: Layer::Tunnel,
            x: 600. - 10.5 * size,
            y: 370. - 6.5 * size,
            size,
            minimap: None,
            offsets: Default::default(),
            survivors: Default::default(),
        };
        view.projectile_trail(&mut c, w, VIEWER, trail, phase);
        c.vertices
            .into_iter()
            .map(|v| ([v.pos[0] * 600., -v.pos[1] * 370.], v.color))
            .collect()
    }

    #[test]
    fn camera_turns_fractional_motion_and_interpolates_across_tile_boundaries() {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
        w.spawn(VIEWER, TILE).unwrap();
        let mut camera = Camera::new(&w, VIEWER);
        camera.perspective = true;
        for degrees in [0_f32, 45., 90., 180.] {
            camera.yaw = degrees.to_radians();
            let v = camera.view(&Canvas::new(1200, 740), &w);
            for kind in [
                ProjectileKind::Ion,
                ProjectileKind::Plasma,
                ProjectileKind::Rocket,
            ] {
                let mut trail = ProjectileSegment {
                    layer: Layer::Surface,
                    kind,
                    ..shot(1)
                };
                for (from, to) in [(10.5, 10.75), (10.875, 11.125)] {
                    let point = |x: f32| ProjectilePoint {
                        tile: Pos {
                            x: x as u16,
                            ..TILE
                        },
                        fraction: [(x.fract() * 65536.) as u16, 32768],
                    };
                    trail.previous = point(from);
                    trail.current = point(to);
                    for phase in [0.5, 1.] {
                        let mut c = Canvas::new(1200, 740);
                        v.projectile_trail(&mut c, &w, VIEWER, trail, phase);
                        // The two far corners of the streak straddle the head.
                        let a = c.vertices[1].pos;
                        let b = c.vertices[2].pos;
                        let [x, y] = v.project_at([from + phase * (to - from), 6.5]).0;
                        assert!(((2. + a[0] + b[0]) * c.w * 0.25 - x).abs() < 0.001);
                        assert!(((2. - a[1] - b[1]) * c.h * 0.25 - y).abs() < 0.001);
                    }
                }
            }
        }
    }

    #[test]
    fn rotated_salvo_stays_inside_known_ground_and_hides_first_sight_bearing() {
        let mut w = World::new(Land::flat(48, 48).unwrap(), 12);
        w.spawn(VIEWER, Pos { x: 12, y: 12 }).unwrap();
        w.enable_fog().unwrap();
        let edge = (13..48)
            .find(|&x| !w.visible(VIEWER, Pos { x, y: 13 }))
            .unwrap();
        let tile = Pos { x: edge - 1, y: 13 };
        let mut camera = Camera::new(&w, VIEWER);
        camera.perspective = true;
        camera.zoom = 0.5;
        camera.focus = [f32::from(edge) - 0.5, 13.5];
        for degrees in [45_f32, 90., 180.] {
            camera.yaw = degrees.to_radians();
            let v = camera.view(&Canvas::new(1200, 740), &w);
            let draw = |trail| {
                let mut c = Canvas::new(1200, 740);
                v.projectile_trail(&mut c, &w, VIEWER, trail, 1.);
                c.vertices
                    .iter()
                    .map(|p| {
                        let pos = [(1. + p.pos[0]) * c.w * 0.5, (1. - p.pos[1]) * c.h * 0.5];
                        (v.map_at(pos), p.color)
                    })
                    .collect::<Sample>()
            };
            let mut trail = ProjectileSegment {
                layer: Layer::Surface,
                ..shot(8)
            };
            trail.previous.tile = tile;
            trail.current.tile = tile;
            let salvo = draw(trail);
            assert_eq!(salvo.len(), 8 * 9);
            for ([x, y], _) in salvo {
                assert!((f32::from(tile.x)..f32::from(edge)).contains(&x));
                assert!((13. ..14.).contains(&y));
            }
            // The outside lane of a pass near the eastern edge would
            // extend into fog. Suppress the entire formation instead.
            trail.previous.fraction = [62000, 32768];
            trail.current.fraction = [62000, 49152];
            assert_eq!(
                draw(trail),
                draw(ProjectileSegment {
                    rockets: 1,
                    ..trail
                })
            );
            trail.previous.tile.x = edge;
            let first = draw(trail);
            trail.current.fraction = [32768; 2];
            trail.previous = trail.current;
            assert!(!first.is_empty());
            assert_eq!(first, draw(trail));
        }
    }

    #[test]
    fn tracked_rockets_have_distinct_parallel_tips_and_follow_the_visible_fraction() {
        let w = tunnel_fixture();
        let core = [255_f32, 244., 216.].map(|n| n / 255.);
        for size in [22., 44., 96.] {
            for count in 2..=8 {
                let mut trail = shot(count);
                let east = render(&w, size, trail, 1.);
                let mut tips: Vec<[f32; 2]> = Vec::new();
                for tri in east.as_chunks::<3>().0 {
                    if tri[0].1[..3] != core {
                        continue;
                    }
                    let [nose, left, right] = tri.each_ref().map(|v| v.0);
                    assert!(nose[0] > left[0] && (left[0] - right[0]).abs() < 0.001);
                    assert!((nose[1] - (left[1] + right[1]) * 0.5).abs() < 0.001);
                    for &[x, y] in &tips {
                        assert!((nose[0] - x).hypot(nose[1] - y) > 1.);
                    }
                    tips.push(nose);
                }
                assert_eq!(tips.len(), usize::from(count));
                assert!(
                    east.iter()
                        .all(|([x, y], _)| x.abs().max(y.abs()) < size * 0.5)
                );
                let halfway = render(&w, size, trail, 0.5);
                trail.current.fraction[0] = 40960;
                assert_eq!(halfway, render(&w, size, trail, 1.));
                trail.current.fraction = [32768, 49152];
                let south = render(&w, size, trail, 1.);
                assert_eq!(east.len(), south.len());
                for (([x, y], rgb), ([a, b], color)) in east.iter().zip(&south) {
                    assert_eq!(rgb, color);
                    assert!((x - b).abs() < 0.001 && (y + a).abs() < 0.001);
                }
            }
        }
    }

    #[test]
    fn untracked_fog_edge_or_small_salvos_keep_the_original_marker() {
        let w = tunnel_fixture();
        let single = |trail: ProjectileSegment, size, phase| {
            let marker = render(
                &w,
                size,
                ProjectileSegment {
                    rockets: 1,
                    ..trail
                },
                phase,
            );
            assert_eq!(render(&w, size, trail, phase), marker);
            marker
        };
        let mut trail = shot(8);
        single(trail, 19., 1.);
        single(trail, 22., 0.);
        single(shot(9), 22., 1.);
        for kind in [ProjectileKind::Ion, ProjectileKind::Plasma] {
            single(ProjectileSegment { kind, ..trail }, 22., 1.);
        }
        // Headings suppresses the previous location on first sight.
        trail.previous = trail.current;
        let launch = single(trail, 22., 1.);
        trail.previous.tile.x = 12;
        assert_eq!(single(trail, 22., 1.), launch);
        trail.current.tile.x = 12;
        assert!(render(&w, 22., trail, 1.).is_empty());
        // A vertical pass near x=12 would put only the outer lanes into
        // fog. Don't emit a partial formation before reverting to one tip.
        trail.previous = ProjectilePoint {
            tile: Pos { x: 11, y: 6 },
            fraction: [50000, 32768],
        };
        trail.current = ProjectilePoint {
            fraction: [50000, 49152],
            ..trail.previous
        };
        let edge = single(trail, 22., 1.);
        assert!(!edge.is_empty() && edge.iter().all(|(p, _)| p[0] < 33.));
    }

    #[test]
    fn a_visible_diagonal_crossing_fits_the_four_sighted_cells() {
        let w = tunnel_fixture();
        let mut trail = shot(8);
        trail.previous.fraction = [57344; 2];
        trail.current = ProjectilePoint {
            tile: Pos { x: 11, y: 7 },
            fraction: [8192; 2],
        };
        let diagonal = render(&w, 22., trail, 1.);
        assert_ne!(
            diagonal,
            render(
                &w,
                22.,
                ProjectileSegment {
                    rockets: 1,
                    ..trail
                },
                1.
            )
        );
        assert!(
            diagonal
                .iter()
                .all(|(p, _)| p.iter().all(|v| (-11. ..33.).contains(v)))
        );
    }
}
