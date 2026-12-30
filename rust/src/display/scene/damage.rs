//! Smoke is reconstructed from the visible frame. There are no particles
//! left behind when a unit goes out of sight or the viewer seeks a replay.
use super::Canvas;
use moon2510::world::{Beam, ProjectileKind, Unit};

// Soft, slightly flattened lobes. Interpolate alpha to zero at the perimeter.
fn lobe(c: &mut Canvas, center: [f32; 2], radius: f32, core: [f32; 4], edge: [f32; 4]) {
    let rim = [
        [1., 0.],
        [0.4, -0.8],
        [-0.5, -0.83],
        [-1., 0.],
        [-0.4, 0.72],
        [0.5, 0.8],
        [1., 0.],
    ]
    .map(|[x, y]| [center[0] + radius * x, center[1] + radius * y]);
    let start = c.vertices.len();
    for pair in rim.windows(2) {
        c.tri(center, pair[0], pair[1], 0);
    }
    for triangle in c.vertices[start..].as_chunks_mut::<3>().0 {
        triangle[0].color = core;
        triangle[1].color = edge;
        triangle[2].color = edge;
    }
}

/// The charred ground stays within one observed tile. Rotate the spray
/// of fragments by tile so neighboring hits do not leave identical marks.
pub(super) fn scorch(
    c: &mut Canvas,
    tile: moon2510::world::Pos,
    [x, y]: [f32; 2],
    size: f32,
    age: f32,
) {
    let life = f32::from(crate::display::facing::SCORCH_TICKS);
    if size < 16. || !(0.0..life).contains(&age) {
        return;
    }
    let fade = ((life - age) / (life * 0.65)).min(1.);
    let ash = |a| [0.08, 0.056, 0.044, fade * a];
    lobe(c, [x, y], size * 0.48, ash(0.88), ash(0.));
    if size < 32. {
        return;
    }
    // A few narrow streaks, pale chips and a darker charred center.
    // Distances are fractions of the footprint, independent of zoom.
    let seed = (u32::from(tile.x) * 13 + u32::from(tile.y) * 29) % 64;
    let angle = seed as f32 * std::f32::consts::TAU / 64.;
    for i in 0..9 {
        let (v, u) = (angle + i as f32 * 2.4).sin_cos();
        let point = |d: f32, side: f32| {
            [
                x + size * (d * u - side * v),
                y + size * (d * v + side * u) * 0.8,
            ]
        };
        let extent = 0.24 + 0.025 * ((seed + i * 7) % 9) as f32;
        let start = c.vertices.len();
        c.tri(point(0.03, -0.05), point(0.09, 0.065), point(extent, 0.), 0);
        for (vertex, alpha) in c.vertices[start..].iter_mut().zip([0.58, 0.68, 0.]) {
            vertex.color = ash(alpha);
        }
        if size >= 60. {
            let d = extent - 0.07;
            let start = c.vertices.len();
            c.tri(
                point(d, 0.),
                point(d + 0.044, 0.01),
                point(d + 0.022, -0.031),
                0,
            );
            for vertex in &mut c.vertices[start..] {
                vertex.color = ash(0.84);
            }
            c.vertices[start].color = [0.7, 0.52, 0.32, fade * 0.76];
        }
    }
    lobe(c, [x, y], size * 0.23, ash(0.77), ash(0.));
}

fn wisp(c: &mut Canvas, center: [f32; 2], radius: f32, age: f32, opacity: f32) {
    // Dark soot near the breach disperses into lighter ash.
    let gray = 0.1 + 0.68 * age;
    let tint = |alpha| [gray, gray + 0.025, gray + 0.035, alpha];
    lobe(c, center, radius, tint(opacity), tint(0.));
}

/// Fade the light on the struck tile over the next three ticks. No
/// direction or stack information survives the original tracer.
pub(super) fn afterglow(c: &mut Canvas, center: [f32; 2], size: f32, age: f32, beam: Option<Beam>) {
    if !(1.0..4.0).contains(&age) {
        return;
    }
    let life = (4. - age) / 3.;
    let radius = size.min(96.) * (0.48 - 0.15 * life);
    let halo = 0.62 * life;
    let core = 0.78 * life * life;
    let [glow, rim, hot, edge] = match beam {
        None => [
            [1., 0.26, 0.03, halo],
            [1., 0.12, 0., 0.],
            [1., 0.94, 0.55, core],
            [1., 0.52, 0.06, 0.],
        ],
        Some(Beam::Electric) => [
            [0.04, 0.64, 1., halo],
            [0.05, 0.18, 1., 0.],
            [0.52, 1., 1., core],
            [0.06, 0.88, 1., 0.],
        ],
        Some(Beam::Thermal) => [
            [1., 0.06, 0.01, halo],
            [0.85, 0.01, 0., 0.],
            [1., 0.53, 0.12, core],
            [1., 0.17, 0.01, 0.],
        ],
    };
    lobe(c, center, radius, glow, rim);
    lobe(c, center, radius * 0.58, hot, edge);
}

/// Keep the projectile's color and silhouette for a quarter second.
/// A brief glow leaves the hull visible as the sparks move outward.
pub(super) fn impact(
    c: &mut Canvas,
    center @ [x, y]: [f32; 2],
    size: f32,
    kind: ProjectileKind,
    age: f32,
) {
    if !(0.0..5.0).contains(&age) {
        return;
    }
    let (glow, hot, rays, width) = match kind {
        ProjectileKind::Ion => (
            [0.46, 0.26, 1.],
            [0.76, 1., 1.],
            [[-1., 0.], [0., -0.66], [1., 0.], [0., 0.66]],
            0.022,
        ),
        ProjectileKind::Plasma => (
            [1., 0.14, 0.36],
            [1., 0.96, 0.55],
            [[-0.73, -0.55], [0.73, -0.55], [0.73, 0.55], [-0.73, 0.55]],
            0.05,
        ),
        ProjectileKind::Rocket => (
            [1., 0.41, 0.06],
            [1., 0.89, 0.62],
            [[-0.98, -0.18], [-0.33, -0.65], [0.75, -0.4], [0.91, 0.31]],
            0.03,
        ),
    };
    let t = age / 5.;
    let fade = 1. - t;
    let s = size.min(72.);
    let [r, g, b] = glow;
    let edge = [r, g, b, 0.];
    let core = [
        r + (hot[0] - r) * fade,
        g + (hot[1] - g) * fade,
        b + (hot[2] - b) * fade,
        0.74 * fade * fade,
    ];
    lobe(c, center, s * (0.17 + 0.11 * t), core, edge);
    if size < 16. {
        return;
    }

    // Keep the sparks below the shield strip and above the queue.
    let travel = s * (0.13 + 0.2 * t * (2. - t));
    let length = s * (0.04 + 0.08 * fade);
    let width = (s * width).clamp(0.8, 2.6);
    let drop = if kind == ProjectileKind::Rocket {
        s * 0.09 * t * t
    } else {
        0.
    };
    for [dx, dy] in rays {
        let u = x + travel * dx;
        let v = y + travel * dy + drop;
        let start = c.vertices.len();
        c.tri(
            [u - dy * width, v + dx * width],
            [u + dy * width, v - dx * width],
            [u - dx * length, v - dy * length],
            0,
        );
        let head = [hot[0], hot[1], hot[2], 0.9 * fade];
        c.vertices[start].color = head;
        c.vertices[start + 1].color = head;
        c.vertices[start + 2].color = edge;
    }
}

// Use the terrain flash's radial falloff to layer a few small puffs without
// increasing the triangle budget when many units disappear together.
fn puff(c: &mut Canvas, [x, y]: [f32; 2], r: f32, color: [f32; 4]) {
    let start = c.vertices.len();
    c.rect(x - r, y - r, 2. * r, 2. * r, 0);
    let corners = [[0., -3.], [1., -3.], [1., -2.], [0., -2.]];
    for (v, i) in c.vertices[start..].iter_mut().zip([0, 1, 2, 0, 2, 3]) {
        v.uv = corners[i];
        v.color = color;
    }
}

pub(super) fn burst(c: &mut Canvas, [x, y]: [f32; 2], size: f32, age: u8) {
    if age >= 10 {
        return;
    }
    let t = f32::from(age) / 10.;
    let s = size.min(96.);
    let close = size >= 20.;
    // Firelit soot rolls upward, cooling to blue-gray as it disperses.
    let drift = [x - s * 0.11 * t, y - s * 0.19 * t];
    let r = s * (0.15 + 0.17 * t);
    let opacity = (1. - t) * 0.85;
    let soot = [0.29 + 0.22 * t, 0.16 + 0.43 * t, 0.12 + 0.52 * t, opacity];
    puff(c, drift, r, soot);
    if close {
        for [dx, dy] in [[-0.57, -0.36], [0.76, 0.15]] {
            let at = [drift[0] + dx * r, drift[1] + dy * r];
            puff(c, at, r * 0.64, soot.map(|v| v * 0.8));
        }
    }
    // The core flashes white first. A second tongue of flame rises behind
    // the sharper front edge before both collapse into the smoke.
    if age < 7 {
        let heat = 1. - f32::from(age) / 7.;
        let radius = s * (0.28 + 1.6 * t).min(0.6) * heat;
        puff(c, [x, y], radius * 1.13, [1., 0.16, 0.01, heat]);
        if close {
            let flare = [x - radius * 0.43, y - radius * 0.51 - s * t * 0.14];
            puff(
                c,
                flare,
                radius * 0.51,
                [1., 0.12 + 0.48 * heat, 0.04, heat],
            );
        }
        let core = [x + radius * 0.12, y - s * t * 0.08];
        lobe(
            c,
            core,
            radius * 0.78,
            [1., 0.23 + 0.75 * heat, 0.23 * heat, heat],
            [1., 0.15, 0., 0.24 * heat],
        );
        puff(c, core, radius * 0.57, [1., heat, heat * heat, heat]);
    }
    if !close || age >= 9 {
        return;
    }
    // Each shard's tail follows its previous position, turning with the
    // arc as the fragment falls back down through the smoke.
    let flight = f32::from(age) / 9.;
    let width = (s * (0.025 - 0.014 * flight)).max(0.45);
    for [dx, dy] in [
        [-0.96, -0.45],
        [-0.46, -1.03],
        [0.24, -0.82],
        [0.95, -0.34],
        [0.66, 0.25],
        [-0.54, 0.18],
    ] {
        let point = |a: f32| {
            [
                x + s * dx * (0.15 + 0.32 * a * (2. - a)),
                y + s * (dy * (0.14 + 0.48 * a) + 0.28 * a * a),
            ]
        };
        let [u, v] = point(flight);
        let tail = point(flight - 0.17);
        let (du, dv) = (u - tail[0], v - tail[1]);
        let scale = width / du.hypot(dv).max(0.001);
        let a = [u - dv * scale, v + du * scale];
        let b = [u + dv * scale, v - du * scale];
        let tip = [u + du * scale, v + dv * scale];
        let start = c.vertices.len();
        c.tri(a, b, tail, 0);
        c.tri(a, b, tip, 0);
        let life = 1. - flight;
        for vertex in &mut c.vertices[start..] {
            vertex.color = [1., 0.28 + 0.68 * life, 0.58 * life, life];
        }
        c.vertices[start + 2].color = [1., 0.13, 0., 0.];
        c.vertices[start + 5].color = [0.5 + 0.5 * life, 0.24 * life, 0.03, life];
    }
}

pub(super) fn smoke(c: &mut Canvas, unit: &Unit, [x, y]: [f32; 2], size: f32, tick: u64) {
    // Match the red hull bar. Distant symbols already show health.
    if size < 24. || unit.hp() == 0 || unit.is_dormant() {
        return;
    }
    let health = f32::from(unit.hp()) / f32::from(unit.max_hp());
    if health >= 0.33 {
        return;
    }
    // One puff every eight ticks. The plume rises first, then bends left
    // in a common breeze, clear of the health strip and team marking.
    let phase = tick % 32 + 13 * u64::from(unit.id().get());
    for i in 0..4 {
        let age = ((phase + 8 * i) % 32) as f32 / 32.;
        let curl = if i % 2 == 0 { 0.02 } else { -0.02 };
        let dx = -0.16 - 0.16 * age * age + curl * (4. * age * (1. - age));
        let dy = 0.075 - 0.295 * age;
        let radius = size * (0.056 + 0.08 * age);
        let fade = (age * 6.).min(1.) * (1. - age);
        wisp(
            c,
            [x + dx * size, y + dy * size],
            radius,
            age,
            fade * (0.96 - health),
        );
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use moon2510::{
        land::Land,
        world::{Command, Player, Pos, World},
    };

    fn draw(u: &Unit, size: f32, tick: u64) -> Vec<([f32; 2], [f32; 4])> {
        let mut c = Canvas::new(1200, 740);
        smoke(&mut c, u, [600., 370.], size, tick);
        c.vertices.into_iter().map(|v| (v.pos, v.color)).collect()
    }

    #[test]
    fn scorch_fades_inside_the_known_cell_and_stays_fixed_when_redrawn() {
        let paint = |size, age, x| {
            let mut c = Canvas::new(1200, 740);
            scorch(&mut c, Pos { x, y: 9 }, [600., 370.], size, age);
            c.vertices
                .into_iter()
                .map(|v| {
                    assert!((v.pos[0] * 600.).abs() < size * 0.5);
                    assert!((v.pos[1] * 370.).abs() < size * 0.5);
                    assert!((0.0..=1.).contains(&v.color[3]));
                    (v.pos, v.color)
                })
                .collect::<Vec<_>>()
        };
        assert!(paint(15., 1., 1).is_empty());
        for size in [16., 40., 120.] {
            let early = paint(size, 11., 5);
            assert!(!early.is_empty());
            assert_eq!(early, paint(size, 11., 5));
            let late = paint(size, 59.5, 5);
            assert_eq!(late.len(), early.len());
            for ((a, old), (b, new)) in early.iter().zip(late) {
                assert_eq!(*a, b);
                assert!(new[3] <= old[3] * 0.02);
            }
            assert!(paint(size, 60., 5).is_empty());
        }
        assert_ne!(paint(80., 5., 1), paint(80., 5., 2));
    }

    #[test]
    fn direct_light_fades_in_place_and_never_spills_outside_the_tile() {
        for size in [8., 64., 144.] {
            let mut last = 1.;
            for age in [1., 1.5, 2., 3.75, 4.] {
                let mut c = Canvas::new(1200, 740);
                afterglow(&mut c, [600., 370.], size, age, None);
                assert_eq!(c.vertices.is_empty(), age == 4.);
                for v in &c.vertices {
                    assert!((v.pos[0] * 600.).abs() < size * 0.5);
                    assert!((v.pos[1] * 370.).abs() < size * 0.5);
                }
                let alpha = c.vertices.iter().map(|v| v.color[3]).fold(0., f32::max);
                assert!(alpha < last);
                last = alpha;
            }
        }
    }

    #[test]
    fn beams_tint_the_same_short_lived_halo_and_core() {
        for age in [0., 1., 2.5, 3.75, 4.] {
            let [ordinary, electric, thermal] = [None, Some(Beam::Electric), Some(Beam::Thermal)]
                .map(|beam| {
                    let mut c = Canvas::new(1200, 740);
                    afterglow(&mut c, [600., 370.], 32., age, beam);
                    c.vertices
                });
            for shot in [&ordinary, &electric, &thermal] {
                assert_eq!(shot.len(), if (1.0..4.0).contains(&age) { 36 } else { 0 });
                for (v, original) in shot.iter().zip(&ordinary) {
                    assert_eq!((v.pos, v.color[3]), (original.pos, original.color[3]));
                }
            }
            if !ordinary.is_empty() {
                assert_eq!(&ordinary[0].color[..3], &[1., 0.26, 0.03]);
                assert_eq!(&ordinary[18].color[..3], &[1., 0.94, 0.55]);
                for i in [0, 18] {
                    let [r, g, b, _] = electric[i].color;
                    assert!(r < g && g <= b);
                    let [r, g, b, _] = thermal[i].color;
                    assert!(r > g && g > b && g < ordinary[i].color[1]);
                }
            }
        }
    }

    #[test]
    fn impact_fades_between_ticks_without_covering_status_strips() {
        let mut c = Canvas::new(1200, 740);
        for kind in [
            ProjectileKind::Plasma,
            ProjectileKind::Ion,
            ProjectileKind::Rocket,
        ] {
            for size in [8., 16., 32., 144.] {
                let mut peak = 1.;
                for step in 0..20 {
                    c.vertices.clear();
                    impact(&mut c, [600., 370.], size, kind, step as f32 * 0.25);
                    assert_eq!(c.vertices.len(), if size < 16. { 18 } else { 30 });
                    let mut alpha = 0_f32;
                    for v in &c.vertices {
                        assert!((v.pos[0] * 600.).abs() < size * 0.36);
                        assert!((v.pos[1] * 370.).abs() < size * 0.25);
                        assert!(v.color.iter().all(|ch| (0.0..=1.0).contains(ch)));
                        alpha = alpha.max(v.color[3]);
                    }
                    assert!(0. < alpha && alpha < peak);
                    peak = alpha;
                }
                assert!(peak < 0.05);
                c.vertices.clear();
                for age in [-0.1, 5., 8., f32::INFINITY, f32::NAN] {
                    impact(&mut c, [600., 370.], size, kind, age);
                }
                assert!(c.vertices.is_empty());
            }
        }
    }

    #[test]
    fn impact_retains_projectile_tints_and_replays_fractional_age() {
        let draw = |kind| {
            let mut c = Canvas::new(1200, 740);
            impact(&mut c, [190., 210.], 48., kind, 1.5);
            c.vertices
                .into_iter()
                .map(|v| (v.pos, v.color))
                .collect::<Vec<_>>()
        };
        let ion = draw(ProjectileKind::Ion);
        let plasma = draw(ProjectileKind::Plasma);
        let rocket = draw(ProjectileKind::Rocket);
        assert_eq!(ion, draw(ProjectileKind::Ion));
        assert!(ion[0].1[2] > ion[0].1[0]);
        assert!(plasma[0].1[0] > plasma[0].1[2]);
        assert!(rocket[0].1[1] > plasma[0].1[1]);
    }

    #[test]
    fn burst_flashes_then_fades_within_its_symbol_over_ten_ticks() {
        for size in [9., 32., 144.] {
            let mut c = Canvas::new(1200, 740);
            for age in (0..=10).chain([u8::MAX]) {
                c.vertices.clear();
                burst(&mut c, [600., 370.], size, age);
                if age >= 10 {
                    assert!(c.vertices.is_empty());
                    continue;
                }
                let budget = if size < 20. { 36 } else { 90 };
                assert!(c.vertices.len() <= budget);
                let mut peak = 0f32;
                for v in &c.vertices {
                    assert!((v.pos[0] * 600.).abs() < size * 0.5);
                    assert!((v.pos[1] * 370.).abs() < size * 0.5);
                    assert!(v.color.iter().all(|x| (0.0..=1.0).contains(x)));
                    peak = peak.max(v.color[3]);
                }
                assert!(peak > 0.);
                if age == 0 {
                    assert!(c.vertices.iter().any(|v| v.color == [1.; 4]));
                } else if age == 9 {
                    assert!(peak < 0.1);
                }
            }
        }
    }

    #[test]
    fn ejecta_arc_back_down_before_only_cool_smoke_remains() {
        let render = |age| {
            let mut c = Canvas::new(1200, 740);
            burst(&mut c, [600., 370.], 72., age);
            c.vertices
        };
        // Follow the midpoint of the leftmost fragment's tapered tail.
        // Clip-space Y increases upward.
        let shard = |age| {
            render(age)
                .as_chunks::<3>()
                .0
                .iter()
                .filter(|[_, _, tail]| tail.color[3] == 0.)
                .map(|[a, b, _]| [(a.pos[0] + b.pos[0]) * 0.5, (a.pos[1] + b.pos[1]) * 0.5])
                .min_by(|a, b| a[0].total_cmp(&b[0]))
                .unwrap()
        };
        let [start, high, end] = [0, 4, 8].map(shard);
        assert!(start[0] > high[0] && high[0] > end[0]);
        assert!(start[1] < high[1] && high[1] > end[1]);
        assert_eq!(high, shard(4));
        assert!(
            render(9)
                .iter()
                .all(|v| v.uv[1] <= -2. && v.color[2] > v.color[0])
        );
    }

    #[test]
    fn only_critical_hulls_smoke_at_close_zoom() -> crate::Result<()> {
        for building in [false, true] {
            let mut w = World::new(Land::flat(32, 32)?, 12);
            let unit = w.spawn(Player(0), Pos { x: 10, y: 10 })?;
            let at = Pos { x: 12, y: 10 };
            let target = if building {
                w.spawn_factory(Player(1), at)?
            } else {
                w.spawn(Player(1), at)?
            };
            w.issue(Player(0), Command::Attack { unit, target })?;
            for _ in 0..64 {
                let u = w.unit(target).unwrap();
                if u32::from(u.hp()) * 100 < u32::from(u.max_hp()) * 33 {
                    break;
                }
                assert!(draw(u, 48., w.tick()).is_empty());
                w.step()?;
            }
            let u = w.unit(target).unwrap();
            assert!(draw(u, 16., w.tick()).is_empty());
            let frame = draw(u, 48., w.tick());
            assert!(frame.iter().any(|(_, color)| color[3] > 0.3));
            assert_eq!(frame, draw(u, 48., w.tick()));
            assert_ne!(frame, draw(u, 48., w.tick() + 1));
            // The upper health strip, lower queue and neighbouring
            // tiles remain unobscured even across the animation wrap.
            for tick in u64::MAX - 31..=u64::MAX {
                for ([x, y], _) in draw(u, 48., tick) {
                    assert!((x * 600.).abs() < 24.);
                    assert!((y * 370.).abs() < 16.);
                }
            }
        }
        Ok(())
    }
}
