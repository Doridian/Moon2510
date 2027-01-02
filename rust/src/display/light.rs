//! Presentation light follows the visible game tick. None of the rendering
//! math below affects sight, solar generation or the session clock.
use super::Canvas;
use moon2510::world::{Player, World};
use std::f32::consts::TAU;

#[derive(Debug, Clone, Copy, PartialEq)]
pub(super) struct Light {
    pub direction: [f32; 3],
    pub ambient: [f32; 3],
    pub sun: [f32; 3],
    pub ground: [f32; 3],
}

impl Default for Light {
    fn default() -> Self {
        Self::phase(128)
    }
}

impl Light {
    // scenelight.cpp uses a single neutral ambient light underground.
    // Keep small models readable on the tactical view's dark tunnel floor.
    pub fn tunnel() -> Self {
        Self {
            direction: [0., 0., 1.],
            ambient: [0.72; 3],
            sun: [0.; 3],
            ground: [1.; 3],
        }
    }

    pub fn phase(hour: u8) -> Self {
        // Six 86-step keys in scenelight.cpp, sampled once per game phase.
        let time = (usize::from(hour) * 64 + 43) * 516 / 16384;
        let i = time / 86;
        let t = (time % 86) as f32 / 86.;
        let mix = |colors: [[f32; 3]; 6]| -> [f32; 3] {
            let (a, b) = (colors[i], colors[(i + 1) % 6]);
            std::array::from_fn(|j| a[j] + (b[j] - a[j]) * t)
        };
        let angle = TAU * time as f32 / 516.;
        let x = angle.sin();
        let y = -angle.cos() * (35. * TAU / 256.).sin();
        let z = (1. - x * x - y * y).max(0.).sqrt();
        // Adapt the terrainlight.cpp colors for small models. Keep silhouettes
        // legible against blue night terrain, even on the unlit side.
        let night = [0.35, 0.42, 0.55];
        let day = [0.55; 3];
        let ambient = mix([
            night,
            night,
            [0.49, 0.47, 0.51],
            day,
            day,
            [0.54, 0.42, 0.39],
        ]);
        let sun = mix([
            [0.25, 0.28, 0.36],
            [0.25, 0.28, 0.36],
            [0.49, 0.46, 0.42],
            [0.65, 0.65, 0.55],
            [0.65, 0.65, 0.55],
            [0.65, 0.4, 0.35],
        ]);
        let dark = [0.43, 0.57, 0.83];
        let ground = mix([
            dark,
            dark,
            [0.91, 0.84, 0.85],
            [1.; 3],
            [1.; 3],
            [0.93, 0.62, 0.52],
        ]);
        Self {
            direction: [x, y, z],
            ambient,
            sun,
            ground,
        }
    }
}

// set_looks in scenemeshes.cpp adds red ambient in the last quarter.
// Like the thermal readout, heat is private even when fog is disabled.
pub(super) fn heat_glow(owner: Player, viewer: Player, temperature: Option<(u16, u16)>) -> f32 {
    let Some((heat, limit)) = temperature else {
        return 0.;
    };
    let quarter = limit >> 2;
    if owner != viewer || quarter == 0 || heat > limit || limit - heat >= quarter {
        return 0.;
    }
    f32::from(heat - 3 * quarter) / f32::from(quarter)
}

#[cfg(test)]
pub(super) fn resources(world: &World, player: Player) -> String {
    let grid = crate::terminal::placed_grid(world, player);
    let (mut line, detail) = resource_rows(world, player, grid.as_ref());
    line.push_str(&detail);
    line
}

/// The hour as the C++ corner clock shows it, in half hours. Games begin
/// at nine and a day has 16,384 ticks.
pub(super) fn clock(tick: u64) -> String {
    let halves = (tick % 16384 + 0x1800) % 16384 * 48 / 16384;
    let (hour, minute) = (halves / 2, halves % 2 * 30);
    let half = if hour < 12 { "AM" } else { "PM" };
    let hour = if hour > 12 { hour - 12 } else { hour };
    format!("{hour:02}:{minute:02} {half}")
}

pub(super) fn resource_rows(
    world: &World,
    player: Player,
    grid: Option<&crate::terminal::PlacedGrid>,
) -> (String, String) {
    let time = if world.night() { "NIGHT" } else { "DAY" };
    let mut main = format!("{time}  P{}  {}CR", player.0, world.credits(player));
    let mut line = String::new();
    if let Some(team) = world.team(player) {
        main.push_str(&format!("  TEAM {team}"));
        line.push_str("  + ALLY");
    }
    if world.fog_enabled() {
        line.push_str("  FOG");
    }
    if let Some(power) = world.spare_power(player) {
        // spare_power is private to the grid owner. Keep storage behind
        // the same check, even when enemy buildings are in sight.
        let battery = if world.lc() {
            Some(world.lc_energy())
        } else {
            crate::terminal::placed_solar(world, player)
        };
        if let Some((energy, capacity)) = battery {
            line.push_str(&format!("  +{power} PWR  SUN {}%", world.solar_percent()));
            if let Some(percent) = (energy * 100).checked_div(capacity) {
                line.push_str(&format!("  BAT {percent}%"));
            }
        } else {
            line.push_str(&format!("  {power} SPARE POWER"));
        }
    }
    if let Some(grid) = grid
        && grid.guns != 0
    {
        line.push_str(&format!("  GRID {}/{} GUNS", grid.active, grid.guns));
    }
    (main, line)
}

impl Canvas {
    pub(super) fn light_icon(&mut self, world: &World, top: f32) {
        let (x, y) = (253., top + 6.);
        let disc = |c: &mut Canvas, [x, y]: [f32; 2], r: f32, color: u32| {
            for i in 0..12 {
                let point = |k: i32| {
                    let (s, cos) = (k as f32 * TAU / 12.).sin_cos();
                    [x + r * cos, y + r * s]
                };
                c.tri([x, y], point(i), point(i + 1), color);
            }
        };
        if world.night() {
            disc(self, [x, y], 9., 0xadcaff);
            disc(self, [x + 4., y - 3.], 8., super::scene::INK);
        } else {
            disc(self, [x, y], 5., super::scene::GOLD);
            for i in 0..8 {
                let (s, c) = (i as f32 * TAU / 8.).sin_cos();
                self.line(
                    [x + 7. * c, y + 7. * s],
                    [x + 10. * c, y + 10. * s],
                    1.8,
                    super::scene::GOLD,
                );
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn clock_starts_at_nine_and_wraps_after_a_day() {
        // The first two are what the C++ game shows at its ticks 6200 and 6600,
        // which are ticks 55 and 455 of the match.
        for (tick, text) in [
            (55, "09:00 AM"),
            (455, "09:30 AM"),
            (2048, "12:00 PM"),
            (2731, "01:00 PM"),
            (10_240, "00:00 AM"),
            (16_384, "09:00 AM"),
        ] {
            assert_eq!(clock(tick), text, "{tick}");
        }
    }

    #[test]
    fn heat_glow_is_private_and_uses_the_last_integer_quarter() {
        let owner = Player(0);
        let glow = |heat, limit| heat_glow(owner, owner, Some((heat, limit)));
        assert_eq!(heat_glow(owner, owner, None), 0.);
        assert_eq!(heat_glow(owner, Player(1), Some((100, 100))), 0.);
        assert_eq!(glow(0, 0), 0.);
        assert_eq!(glow(3, 3), 0.);
        assert_eq!(glow(76, 101), 0.);
        assert_eq!(glow(77, 101), 2. / 25.);
        assert_eq!(glow(100, 100), 1.);
        assert_eq!(glow(101, 100), 0.);
    }

    #[test]
    fn sun_and_ground_wrap_smoothly_and_keep_night_legible() {
        let noon = Light::default();
        let midnight = Light::phase(0);
        assert!(midnight.ground[0] < noon.ground[0] * 0.5);
        assert!(midnight.ground[2] > midnight.ground[0]);
        for h in 0..=u8::MAX {
            let a = Light::phase(h);
            let b = Light::phase(h.wrapping_add(1));
            assert!((a.direction.iter().map(|v| v * v).sum::<f32>() - 1.).abs() < 1.0e-4);
            assert!(a.ambient.iter().all(|v| *v >= 0.34));
            for (u, v) in a.ground.into_iter().zip(b.ground) {
                assert!((u - v).abs() < 0.02 && (0.4..=1.).contains(&u));
            }
        }
    }
}
