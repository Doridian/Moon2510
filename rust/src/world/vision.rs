//! Each vision cell spans 4 by 4 tiles on one layer. A sighting sets every
//! allied player's bit in the cell. Only permanent exploration needs saving.
use super::{Error, Layer, Order, Player, Pos, Role, Unit, World};

#[derive(Clone, Debug, Default)]
pub(super) struct Vision {
    fog: bool,
    now: Vec<u16>,
    seen: Vec<u16>,
}

const CELL: u16 = 4;

#[cfg(test)]
mod promotion_tests;

fn reveal(cells: &mut [u16], width: u16, height: u16, unit: &Unit, night: bool, mask: u16) {
    if unit.is_dormant() {
        return;
    }
    let x = unit.pos.x / CELL;
    let y = unit.pos.y / CELL;
    let mut r = if unit.layer == Layer::Tunnel {
        1
    } else {
        // Include the current rank before the night penalty. The opening
        // profile keeps its original sight across promotions and saves.
        u16::from(unit.sight())
    };
    if night && r > 1 {
        r -= 1;
    }
    // Radius one includes the diagonals. Larger radii use the closed disk.
    for row in y.saturating_sub(r)..=(y + r).min(height - 1) {
        let dy = row.abs_diff(y);
        for col in x.saturating_sub(r)..=(x + r).min(width - 1) {
            let dx = col.abs_diff(x);
            if r == 1 || dx * dx + dy * dy <= r * r {
                cells[usize::from(row * width + col)] |= mask;
            }
        }
    }
}

impl World {
    /// Non-editor games begin at 0x1800. A day is 256 phases of 64 ticks
    /// each. Reduce before adding the offset even for a maximum saved tick.
    pub fn day_phase(&self) -> u8 {
        ((self.tick >> 6) as u8).wrapping_add(96)
    }

    pub fn night(&self) -> bool {
        !(81..195).contains(&self.day_phase())
    }

    /// Clear skies, matching the integer ramps in PlayerPart::light_of_day.
    pub fn solar_percent(&self) -> u8 {
        match u16::from(self.day_phase()) {
            h @ 71..=95 => ((h - 70) * 100 / 25) as u8,
            96..=180 => 100,
            h @ 181..=210 => ((210 - h) * 100 / 30) as u8,
            _ => 0,
        }
    }

    /// Hull heat floor from Level::daylight_now and CActive::own_set_up.
    /// Weather refreshes daylight once per four phases (256 ticks).
    pub fn ambient_temperature(&self, limit: u16) -> u16 {
        self.temperature_at(self.day_phase(), limit)
    }

    // The clock already advanced when a factory finishes or a transporter
    // unloads. The previous weather still applies until all objects tick.
    pub(super) fn temperature_before_refresh(&self, limit: u16) -> u16 {
        let phase = ((self.tick.saturating_sub(1) >> 6) as u8).wrapping_add(96);
        self.temperature_at(phase, limit)
    }

    pub(super) fn peak_temperature(&self, limit: u16) -> u16 {
        self.temperature_at(96, limit)
    }

    fn temperature_at(&self, phase: u8, limit: u16) -> u16 {
        // Night and day values in terrain type order, from g_light_of_tile_sets.
        const LIGHT: [(i32, i32); 8] = [
            (-45, -27),
            (-5, 5),
            (5, 12),
            (15, 30),
            (30, 55),
            (55, 75),
            (60, 100),
            (-45, 0),
        ];
        let Some(climate) = self.land().climate() else {
            return 0;
        };
        let (night, day) = LIGHT[usize::from(climate)];
        // Interpolate the temperature directly. Scaling solar_percent
        // would round twice on the ramps.
        let light = match i32::from(phase & !3) {
            h @ 71..=95 => night + (day - night) * (h - 70) / 25,
            96..=180 => day,
            h @ 181..=210 => night + (day - night) * (210 - h) / 30,
            _ => night,
        };
        ((light + 45) * i32::from(limit) / 345) as u16
    }

    /// Side length of a square sight cell in map tiles on either layer.
    pub const VISION_CELL_TILES: u16 = CELL;

    pub fn fog_enabled(&self) -> bool {
        self.vision.fog
    }

    pub fn tracks_exploration(&self) -> bool {
        !self.vision.seen.is_empty()
    }

    fn cell_count(&self) -> usize {
        self.plane_size() * if self.tunnels_enabled() { 2 } else { 1 }
    }
    fn plane_size(&self) -> usize {
        usize::from(self.land.width().div_ceil(CELL))
            * usize::from(self.land.height().div_ceil(CELL))
    }

    fn sees(&self, player: Player, layer: Layer, at: Pos, cells: &[u16]) -> bool {
        let Ok(bit) = player.bit() else { return false };
        if at.x >= self.land.width() || at.y >= self.land.height() || self.participants & bit == 0 {
            return false;
        }
        let index = (at.y / CELL) * self.land.width().div_ceil(CELL) + at.x / CELL;
        let offset = if layer == Layer::Tunnel {
            if !self.tunnels_enabled() {
                return false;
            }
            self.plane_size()
        } else {
            0
        };
        cells.is_empty() || cells[usize::from(index) + offset] & bit != 0
    }

    pub fn visible(&self, player: Player, at: Pos) -> bool {
        self.visible_on(player, Layer::Surface, at)
    }
    pub fn visible_on(&self, player: Player, layer: Layer, at: Pos) -> bool {
        self.sees(
            player,
            layer,
            at,
            if self.vision.fog {
                &self.vision.now
            } else {
                &[]
            },
        )
    }

    pub fn explored(&self, player: Player, at: Pos) -> bool {
        self.explored_on(player, Layer::Surface, at)
    }
    pub fn explored_on(&self, player: Player, layer: Layer, at: Pos) -> bool {
        self.sees(player, layer, at, &self.vision.seen)
    }

    pub fn visible_units(&self, viewer: Player) -> impl Iterator<Item = &Unit> {
        self.units()
            .filter(move |unit| self.visible_unit(viewer, unit))
    }

    pub fn enable_fog(&mut self) -> Result<(), Error> {
        self.start_exploration(true)
    }

    pub(crate) fn start_exploration(&mut self, fog: bool) -> Result<(), Error> {
        if self.tick != 0 {
            return Err(Error::InvalidVisionSetup);
        }
        self.vision.fog |= fog;
        let count = self.cell_count();
        self.vision.seen.resize(count, 0);
        self.refresh_vision();
        Ok(())
    }

    // ShowArea records explored cells, independent of live unit sight.
    pub(crate) fn show_ed_area(&mut self, at: Pos, radius: u16) {
        self.show_player_area(at, radius);
    }

    pub(crate) fn show_lc_area(&mut self, at: Pos, radius: u16) {
        self.show_player_area(at, radius);
    }

    pub(crate) fn show_player_area(&mut self, at: Pos, radius: u16) {
        let mask = self.team_mask(Player(1));
        let width = self.land.width().div_ceil(CELL);
        let x = at.x / CELL;
        let y = at.y / CELL;
        let reach = radius.div_ceil(CELL);
        for row in y.saturating_sub(reach)..=(y + reach).min(self.land.height().div_ceil(CELL) - 1)
        {
            for col in x.saturating_sub(reach)..=(x + reach).min(width - 1) {
                let dx = x.abs_diff(col);
                let dy = y.abs_diff(row);
                if dx.max(dy) + dx.min(dy) / 2 <= reach {
                    self.vision.seen[usize::from(row * width + col)] |= mask;
                }
            }
        }
    }

    fn current_vision(&mut self) {
        let width = self.land.width().div_ceil(CELL);
        let height = self.land.height().div_ceil(CELL);
        self.vision.now.resize(self.cell_count(), 0);
        self.vision.now.fill(0);
        let night = self.night();
        let plane = self.plane_size();
        for unit in self.units.values() {
            let offset = if unit.layer == Layer::Tunnel {
                plane
            } else {
                0
            };
            let mask = self.team_mask(unit.player);
            reveal(
                &mut self.vision.now[offset..],
                width,
                height,
                unit,
                night,
                mask,
            );
        }
    }

    pub(super) fn refresh_vision(&mut self) {
        if !self.tracks_exploration() {
            return;
        }
        self.current_vision();
        // Setup may replace a provisional profile with a shorter sight range.
        if self.tick == 0 {
            self.vision.seen.fill(0);
        }
        for (known, visible) in self.vision.seen.iter_mut().zip(&self.vision.now) {
            *known |= visible;
        }
        if !self.vision.fog {
            return;
        }
        // An old attack order must not keep tracking a target behind the fog.
        let mut lost = Vec::new();
        for unit in self.units() {
            // A new launch can reveal a dry deposit after harvesting.
            // Cancel on that same frame so a save is always restorable.
            if let Order::Harvest(at) = unit.order()
                && (!unit.is_carrier() || self.tutorial_ucs())
                && unit.cargo() == 0
                && self.remaining.get(&at) == Some(&0)
                && self.visible(unit.player, at)
            {
                lost.push(unit.id);
                continue;
            }
            let target = match unit.order() {
                Order::Attack(id) => Some(id),
                _ => unit.check.map(|c| c.target),
            };
            if let Some(id) = target
                && !self
                    .unit(id)
                    .is_some_and(|target| self.visible_unit(unit.player, target))
            {
                lost.push(unit.id);
            }
        }
        for id in lost {
            if let Some(unit) = self.units.get_mut(&id) {
                unit.check = None;
                if let Role::Vehicle { order, .. } = &mut unit.role
                    && matches!(order, Order::Attack(_) | Order::Harvest(_))
                {
                    *order = Order::Idle;
                    unit.travel_progress = 0;
                }
            }
        }
    }

    pub(super) fn write_vision(&self, bytes: &mut Vec<u8>) {
        bytes.push(if self.vision.fog {
            2
        } else {
            u8::from(self.tracks_exploration())
        });
        for mask in &self.vision.seen {
            bytes.extend(mask.to_le_bytes());
        }
    }

    pub(super) fn read_vision(&mut self, input: &mut &[u8]) -> Result<(), Error> {
        let (&mode, rest) = input.split_first().ok_or(Error::InvalidSnapshot)?;
        *input = rest;
        self.vision.fog = match mode {
            0 if !self.tutorial_ucs()
                && !self.lc8()
                && !self.has_orbit()
                && !self.lc_outposts()
                && !self.ed3()
                && !self.ed5()
                && !self.tunnels_enabled() =>
            {
                return Ok(());
            }
            1 if self.tunnels_enabled()
                || self.tutorial_credits()
                || self.tutorial_ucs()
                || self.conquest()
                || self.ed_campaign()
                || self.lc8()
                || self.has_orbit()
                || self.lc_outposts() =>
            {
                false
            }
            2 => true,
            _ => return Err(Error::InvalidSnapshot),
        };
        let (masks, rest) = input
            .split_at_checked(self.cell_count() * 2)
            .ok_or(Error::InvalidSnapshot)?;
        *input = rest;
        self.current_vision();
        // An ally can lose sight of a cell, but never its shared history.
        let mut teams = Vec::new();
        for player in self.players() {
            let team = self.team_mask(player);
            if team.count_ones() > 1 && !teams.contains(&team) {
                teams.push(team);
            }
        }
        for (&bytes, &visible) in masks.as_chunks::<2>().0.iter().zip(&self.vision.now) {
            let mask = u16::from_le_bytes(bytes);
            if mask & !self.participants != 0
                || mask & visible != visible
                || self.tick == 0 && mask != visible
                || teams
                    .iter()
                    .any(|&team| mask & team != 0 && mask & team != team)
            {
                return Err(Error::InvalidSnapshot);
            }
            self.vision.seen.push(mask);
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::land::Land;
    use crate::world::Command;

    const A: Player = Player(0);
    const B: Player = Player(15);

    fn setup() -> World {
        let mut world = World::new(Land::flat(32, 32).unwrap(), 12);
        world.spawn(A, Pos { x: 12, y: 12 }).unwrap();
        world.spawn(B, Pos { x: 31, y: 31 }).unwrap();
        world.enable_fog().unwrap();
        world
    }

    #[test]
    fn solar_ramps_and_night_boundaries_repeat_without_overflow() {
        let mut w = setup();
        for (phase, sunlight, dark) in [
            (70, 0, true),
            (71, 4, true),
            (80, 40, true),
            (81, 44, false),
            (94, 96, false),
            (95, 100, false),
            (180, 100, false),
            (181, 96, false),
            (194, 53, false),
            (195, 50, true),
            (209, 3, true),
            (210, 0, true),
            (255, 0, true),
            (0, 0, true),
        ] {
            let start = u64::from(u8::wrapping_sub(phase, 96)) * 64;
            for offset in [0, 63, 16384, u64::MAX - 16383] {
                w.tick = start + offset;
                assert_eq!(
                    (w.day_phase(), w.solar_percent(), w.night()),
                    (phase, sunlight, dark)
                );
            }
        }
        w.tick = u64::MAX;
        assert_eq!(w.day_phase(), 95);
    }

    #[test]
    fn ambient_temperature_uses_night_and_day_limits_for_each_climate() {
        let flat = Land::flat(16, 16).unwrap();
        assert_eq!(
            World::new(flat.clone(), 12).ambient_temperature(u16::MAX),
            0
        );
        for (class, (night, day)) in [
            (0, 18),
            (40, 50),
            (50, 57),
            (60, 75),
            (75, 100),
            (100, 120),
            (105, 145),
            (0, 45),
        ]
        .into_iter()
        .enumerate()
        {
            let mut w = World::new(flat.clone().with_climate(class as u8), 12);
            assert_eq!(w.ambient_temperature(345), day);
            assert_eq!(w.ambient_temperature(0), 0);
            w.tick = 8192;
            assert_eq!(w.ambient_temperature(345), night);
        }
    }

    #[test]
    fn ambient_temperature_changes_only_at_weather_steps_and_wraps() {
        let mut w = World::new(Land::flat(16, 16).unwrap().with_climate(6), 12);
        for (phase, heat) in [
            (68, 105),
            (72, 108),
            (76, 114),
            (92, 140),
            (96, 145),
            (180, 145),
            (184, 139),
            (188, 134),
            (208, 107),
            (212, 105),
        ] {
            let start = u64::from(u8::wrapping_sub(phase, 96)) * 64;
            for offset in [0, 255, 16384] {
                w.tick = start + offset;
                assert_eq!(w.ambient_temperature(345), heat, "tick {}", w.tick);
            }
        }
        w.tick = u64::MAX;
        assert_eq!(w.ambient_temperature(u16::MAX), 26_593);
        w.tick = 0;
        assert_eq!(w.ambient_temperature(u16::MAX), 27_543);
        // Summer at this step gains 15 * 26 / 30 = 13 degrees over
        // the night minimum. Using the rounded 86% solar value gives 12.
        let mut summer = World::new(Land::flat(16, 16).unwrap().with_climate(3), 12);
        summer.tick = (184 - 96) * 64;
        assert_eq!(summer.solar_percent(), 86);
        assert_eq!(summer.ambient_temperature(345), 73);
    }

    #[test]
    fn dusk_cancels_live_attack_before_another_step() {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
        let from = Pos { x: 12, y: 12 };
        let to = Pos { x: 20, y: 12 };
        let unit = w.spawn(A, from).unwrap();
        let target = w.spawn(B, to).unwrap();
        let mut profile = w.unit(target).unwrap().combat;
        profile.sight = 1;
        w.set_initial_profile(target, profile, 100).unwrap();
        w.enable_fog().unwrap();
        w.tick = 6335;
        w.issue(A, Command::Attack { unit, target }).unwrap();
        let mut other = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        w.step().unwrap();
        other.step().unwrap();
        assert_eq!(w.snapshot(), other.snapshot());
        assert_eq!(w.unit(unit).unwrap().pos(), from);
        assert_eq!(w.unit(unit).unwrap().command(), None);
        assert!(w.explored(A, to));
        assert!(!w.visible(A, to));
        assert!(w.visible(B, Pos { x: 16, y: 8 }));
        assert_eq!(
            World::restore(w.land().clone(), &w.snapshot())
                .unwrap()
                .snapshot(),
            w.snapshot()
        );
    }

    #[test]
    fn daylight_cells_use_a_disk_and_include_radius_one_diagonals() {
        let mut w = setup();
        assert!(w.visible(A, Pos { x: 23, y: 12 }));
        assert!(!w.visible(A, Pos { x: 20, y: 16 }));
        assert!(!w.visible(A, Pos { x: 24, y: 12 }));
        assert!(w.visible(B, Pos { x: 31, y: 31 }));
        assert!(!w.visible(Player(16), Pos { x: 0, y: 0 }));
        assert!(!w.visible(A, Pos { x: 32, y: 0 }));
        let actor = w.units().next().unwrap();
        let mut combat = actor.combat;
        combat.sight = 1;
        w.set_initial_profile(actor.id(), combat, 100).unwrap();
        assert!(w.visible(A, Pos { x: 19, y: 19 }));
        assert!(!w.explored(A, Pos { x: 20, y: 12 }));
        assert_eq!(
            World::restore(w.land().clone(), &w.snapshot())
                .unwrap()
                .snapshot(),
            w.snapshot()
        );
    }

    #[test]
    fn forged_discovery_bits_and_missing_current_sight_are_rejected() {
        let w = setup();
        let bytes = w.snapshot();
        let first = bytes.len() - w.cell_count() * 2;
        for (index, bit) in [(first, 1), (first, 8), (bytes.len() - 1, 128)] {
            let mut forged = bytes.clone();
            forged[index] ^= bit;
            assert!(World::restore(w.land().clone(), &forged).is_err());
        }
        assert!(World::restore(w.land().clone(), &bytes[..bytes.len() - 1]).is_err());
    }

    #[test]
    fn team_exploration_survives_crossing_and_restore_on_each_layer() {
        let mut w = World::new(crate::interchange::tunnel_land(), 12);
        let gate = Pos { x: 24, y: 14 };
        let home = Pos { x: 4, ..gate };
        let ally = Player(1);
        let enemy = Player(2);
        w.setup_tunnels(&[gate]).unwrap();
        w.spawn(A, home).unwrap();
        let unit = w.spawn_tunnel(ally, gate).unwrap();
        w.spawn(enemy, Pos { x: 31, y: 31 }).unwrap();
        w.enable_fog().unwrap();
        assert!(!w.explored_on(A, Layer::Tunnel, gate));
        assert!(!w.visible(ally, home));
        w.set_teams(&[0, 0, 1]).unwrap();
        assert!(w.visible(ally, home));
        assert!(w.visible_on(A, Layer::Tunnel, gate));
        assert!(!w.explored(A, gate));

        for (from, to, offset) in [
            (Layer::Tunnel, Layer::Surface, w.plane_size()),
            (Layer::Surface, Layer::Tunnel, 0),
        ] {
            w.issue(ally, Command::Enter { unit, to: gate }).unwrap();
            w.step().unwrap();
            let bytes = w.snapshot();
            w = World::restore(w.land().clone(), &bytes).unwrap();
            assert_eq!(w.snapshot(), bytes);
            for viewer in [A, ally] {
                assert!(w.visible_on(viewer, to, gate));
                assert!(!w.visible_on(viewer, from, gate));
                assert!(w.explored_on(viewer, from, gate));
            }
            assert!(!w.explored_on(enemy, from, gate));
            assert!(!w.explored_on(enemy, to, gate));

            // The old layer is out of sight. Only allied history can
            // distinguish a missing exploration bit from an unvisited tile.
            let cell = gate.y / CELL * w.land.width().div_ceil(CELL) + gate.x / CELL;
            let index = bytes.len() - w.cell_count() * 2 + (offset + usize::from(cell)) * 2;
            for bit in [1, 2] {
                let mut forged = bytes.clone();
                forged[index] ^= bit;
                assert!(World::restore(w.land().clone(), &forged).is_err());
            }
        }
    }

    #[test]
    fn allied_spotter_enables_attack_only_while_target_is_visible() {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 19);
        let enemy = Player(1);
        let at = Pos { x: 27, y: 8 };
        let unit = w.spawn(A, Pos { x: 0, ..at }).unwrap();
        let target = w.spawn(enemy, at).unwrap();
        w.spawn(Player(2), Pos { x: 16, ..at }).unwrap();
        w.set_teams(&[0, 1, 0]).unwrap();
        w.enable_fog().unwrap();
        let attack = Command::Attack { unit, target };
        w.issue(A, attack).unwrap();
        w.issue(
            enemy,
            Command::Move {
                unit: target,
                to: Pos { x: 28, ..at },
            },
        )
        .unwrap();
        w.step().unwrap();
        assert_eq!(w.unit(unit).unwrap().command(), None);
        assert_eq!(w.issue(A, attack), Err(Error::UnknownUnit));
        assert!(w.explored(A, at));
        assert!(!w.explored(A, w.unit(target).unwrap().pos()));
    }

    #[test]
    fn moving_out_of_sight_stops_pursuit_and_prevents_retargeting() {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 19);
        let unit = w.spawn(A, Pos { x: 8, y: 8 }).unwrap();
        let previous = Pos { x: 19, y: 8 };
        let target = w.spawn(B, previous).unwrap();
        w.enable_fog().unwrap();
        let attack = Command::Attack { unit, target };
        w.issue(A, attack).unwrap();
        w.issue(
            B,
            Command::Move {
                unit: target,
                to: Pos { x: 28, y: 8 },
            },
        )
        .unwrap();
        w.step().unwrap();
        assert_eq!(w.unit(unit).unwrap().command(), None);
        assert_eq!(w.issue(A, attack), Err(Error::UnknownUnit));
        assert_eq!(w.visible_units(A).count(), 1);
        assert!(w.explored(A, previous));
        assert!(!w.explored(A, w.unit(target).unwrap().pos()));
        assert_eq!(w.enable_fog(), Err(Error::InvalidVisionSetup));
        let bytes = w.snapshot();
        assert_eq!(
            World::restore(w.land().clone(), &bytes).unwrap().snapshot(),
            bytes
        );
    }
}
