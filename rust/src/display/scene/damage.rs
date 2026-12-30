//! Smoke is reconstructed from the visible frame. There are no particles
//! left behind when a unit goes out of sight or the viewer seeks a replay.
use super::Canvas;
use moon2510::world::Unit;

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

fn wisp(c: &mut Canvas, center: [f32; 2], radius: f32, age: f32, opacity: f32) {
    // Dark soot near the breach disperses into lighter ash.
    let gray = 0.1 + 0.68 * age;
    let tint = |alpha| [gray, gray + 0.025, gray + 0.035, alpha];
    lobe(c, center, radius, tint(opacity), tint(0.));
}

pub(super) fn burst(c: &mut Canvas, [x, y]: [f32; 2], size: f32, age: u8) {
    if age >= 10 {
        return;
    }
    let t = f32::from(age) / 10.;
    let s = size.min(96.);
    let close = size >= 20.;
    // Smoke rolls out behind the flash and follows the same breeze as
    // damaged hulls. Keep only the central puff on distant symbols.
    let drift = [x - s * 0.11 * t, y - s * 0.20 * t];
    let r = s * (0.14 + 0.22 * t);
    let opacity = (1. - t) * 0.85;
    wisp(c, drift, r, t, opacity);
    if close {
        for [dx, dy] in [[-0.59, -0.19], [0.72, 0.17]] {
            let at = [drift[0] + dx * r, drift[1] + dy * r];
            wisp(c, at, r * 0.57, t * 0.78, opacity);
        }
    }
    // A white-hot flash opens quickly, then cools to a small orange core.
    if age < 7 {
        let heat = 1. - f32::from(age) / 7.;
        let radius = s * (0.22 + 1.5 * t).min(0.56) * heat;
        lobe(
            c,
            [x, y],
            radius,
            [1., 0.33 + 0.67 * heat, heat * heat, heat],
            [1., 0.16, 0.01, 0.],
        );
    }
    if !close || age >= 9 {
        return;
    }
    // Hot fragments decelerate outwards and arc down. One triangle
    // per spark, with a tapered, cooler tail pointing back to the blast.
    let travel = s * (0.16 + 0.30 * t * (2. - t));
    let length = s * (0.14 - 0.12 * t);
    let width = (s * 0.023 * (1. - t)).max(0.5);
    for [dx, dy] in [
        [-0.94, -0.24],
        [-0.42, -0.85],
        [0.22, -1.],
        [0.88, -0.52],
        [0.77, 0.41],
        [-0.54, 0.57],
    ] {
        let [u, v] = [x + dx * travel, y + dy * travel + s * 0.15 * t * t];
        let start = c.vertices.len();
        c.tri(
            [u - dy * width, v + dx * width],
            [u + dy * width, v - dx * width],
            [u - dx * length, v - dy * length],
            0,
        );
        let head = [1., 0.91 - t * 0.56, 0.54 * (1. - t), 1. - t];
        c.vertices[start].color = head;
        c.vertices[start + 1].color = head;
        c.vertices[start + 2].color = [1., 0.20, 0., 0.];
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
