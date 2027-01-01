//! Sustained fire, Weapon::fire_when_ready and
//! Weapon::look_at_target_again (src/weapon.cpp). While aiming at a target
//! skip ten ticks after each check, even a failed ammunition or reload check.
//! Turret alignment is instantaneous. The world advances shots separately.
use super::{
    Beam, Building, Effect, Error, Order, Player, Role, Unit, UnitId, Weapon, WeaponRange, World,
    veterancy::earliest_kills,
};

#[cfg(test)]
mod beam_interchange;
#[cfg(test)]
mod beam_test;
#[cfg(test)]
mod chase_test;
#[cfg(test)]
mod tower_test;

pub(super) const SKIP: u8 = 10;

impl Beam {
    fn firing_hold(self) -> u8 {
        match self {
            Self::Electric => 9,
            Self::Thermal => 21,
        }
    }
}

impl Weapon {
    pub(crate) const MAX_HOLD: u8 = u8::MAX - SKIP;

    pub(super) fn valid_harm(self) -> bool {
        match self.effect {
            Effect::Direct => self.harm <= 7,
            Effect::Traced => {
                self.harm <= 7
                    && self.burst_hold == Some(0)
                    && self.range.half_tiles().is_multiple_of(2)
            }
            Effect::GuidedAir => {
                self.harm == 2
                    && self.rounds == 1
                    && self.burst_hold == Some(0)
                    && self.range.half_tiles().is_multiple_of(2)
            }
            Effect::PointRocket(kind) => {
                self.harm == kind.harm()
                    && kind.accepts(self.rounds, false)
                    && self.damage.is_multiple_of(self.rounds)
                    && self.burst_hold == Some(0)
                    && self.range.half_tiles().is_multiple_of(2)
            }
            Effect::UfoPlasma => {
                self.harm == 3
                    && self.rounds == 2
                    && self.damage.is_multiple_of(2)
                    && self.burst_hold == Some(0)
            }
            Effect::Plasma | Effect::AirPlasma => {
                self.harm == 5
                    && (1..=2).contains(&self.rounds)
                    && self.damage.is_multiple_of(self.rounds)
                    && self.burst_hold == Some(0)
            }
            Effect::Ion(_) => self.harm == 5 && self.rounds == 1 && self.burst_hold == Some(0),
            Effect::Beam(beam) => self.harm == 5 && self.burst_hold == Some(beam.firing_hold()),
        }
    }

    // Shot::tick_as_beam, src/shot.cpp. Split each projectile, then
    // combine the rounds. The last frame pays the entire unpaid balance.
    // A failed firing check starts at SKIP and cannot produce a pulse.
    pub(super) fn beam_damage(self, check: Option<FireCheck>) -> u16 {
        let (Effect::Beam(beam), Some(c)) = (self.effect, check) else {
            return 0;
        };
        let Some(age) = (SKIP + beam.firing_hold()).checked_sub(c.skip) else {
            return 0;
        };
        let per_round = self.at_rank(c.rank).damage / self.rounds;
        let pulse = match (beam, age) {
            (Beam::Electric, 0 | 5) => per_round / 2,
            (Beam::Electric, 7) => per_round % 2,
            (Beam::Thermal, 0 | 5 | 10 | 15) => per_round / 5,
            (Beam::Thermal, 19) => per_round - 4 * (per_round / 5),
            _ => 0,
        };
        pulse * self.rounds
    }
}

#[derive(Clone, Copy, Debug)]
pub(super) struct FireCheck {
    pub target: UnitId,
    pub separate: bool,
    pub skip: u8,
    // Freeze the launch rank until the hold expires. A pulse may earn a
    // promotion while the remaining pulses still owe the original damage.
    pub rank: u8,
}

impl FireCheck {
    fn after_tick(self) -> Option<Self> {
        let skip = self.skip - 1;
        (skip > 0).then_some(Self {
            skip,
            rank: if skip > SKIP { self.rank } else { 0 },
            ..self
        })
    }
}

impl Unit {
    /// Replacing an order ends a live beam without restarting the reload
    /// (Weapon::clear_target and Weapon::set_target_object). The launch
    /// countdown included the full hold in anticipation of normal completion.
    /// Remove that hold once, preserving the elapsed base reload and ammo.
    pub(super) fn interrupt_fire(&mut self) {
        let Some(check) = self.check.take().filter(|c| c.skip > SKIP) else {
            return;
        };
        let (gun, reload) = if check.separate {
            (self.air.separate(), &mut self.air.reload)
        } else if let Role::Vehicle { reload, .. } = &mut self.role {
            (self.combat.weapon, reload)
        } else {
            return;
        };
        if let Some(Effect::Beam(beam)) = gun.map(|gun| gun.effect) {
            *reload = reload.saturating_sub(beam.firing_hold());
        }
    }

    pub(crate) fn thermal_weapon(&self) -> bool {
        self.combat
            .weapon
            .is_some_and(|w| w.effect == Effect::Beam(Beam::Thermal))
    }

    /// Changing orders now would discard at least one damaging pulse.
    pub(crate) fn sustaining_beam(&self) -> bool {
        let Some(check) = self.check else {
            return false;
        };
        let gun = if check.separate {
            self.air.separate()
        } else {
            self.combat.weapon
        };
        let Some(weapon) = gun else { return false };
        let Effect::Beam(beam) = weapon.effect else {
            return false;
        };
        let per_round = weapon.at_rank(check.rank).damage / weapon.rounds;
        let last = match beam {
            Beam::Electric if per_round.is_multiple_of(2) => 5,
            Beam::Electric => 7,
            Beam::Thermal => 19,
        };
        check.skip > SKIP + beam.firing_hold() - last
    }

    /// Mechanical countdown. It decrements before the next firing check.
    pub fn reload_ticks(&self) -> u8 {
        match &self.role {
            Role::Vehicle { reload, .. } | Role::Grid(_, reload) => *reload,
            Role::Lc(_, state) => state.reload,
            Role::Building(Building::Tower, _) => self.tower_reload,
            _ => 0,
        }
    }

    /// Number of ticks this weapon skips before testing its current target.
    pub fn fire_check_ticks(&self) -> u8 {
        self.check.map_or(0, |c| c.skip)
    }

    pub(super) fn check_fire(
        &self,
        target: UnitId,
        auxiliary: Option<Weapon>,
        supplied: bool,
    ) -> (bool, Option<FireCheck>) {
        let separate = auxiliary.is_some();
        let ready = supplied
            && if let Some(w) = auxiliary {
                self.air.reload <= 1 && w.magazine.is_none_or(|m| self.air.rounds >= m.cost)
            } else {
                self.reload_ticks() <= 1 && self.has_ammo()
            };
        let Some(hold) = auxiliary.or(self.combat.weapon).and_then(|w| w.burst_hold) else {
            return (ready, None);
        };
        if let Some(c) = self
            .check
            .filter(|c| c.target == target && c.separate == separate)
        {
            return (false, c.after_tick());
        }
        let skip = SKIP + if ready { hold } else { 0 };
        (
            ready,
            Some(FireCheck {
                target,
                separate,
                skip,
                rank: if skip > SKIP { self.rank() } else { 0 },
            }),
        )
    }
}

impl World {
    // A mobile enemy can enter the firing lane later. If only structures
    // remain, a tower with no possible shot must not prevent a draw.
    pub(super) fn tower_can_engage(&self, tower: &Unit) -> bool {
        if tower.belt_empty() && !self.can_resupply(tower) {
            return false;
        }
        self.units().any(|target| {
            if !self.hostile(tower.player, target.player) {
                return false;
            }
            if target.building().is_none() {
                return true;
            }
            let from = tower.closest_tile(target.pos);
            if !tower.reaches_target_from(from, target)
                // Daylight or a friendly scout could reveal a fixed target.
                || !self.visible_unit(tower.player, target)
                    && !self.night()
                    && !self.units().any(|u| u.building().is_none())
            {
                return false;
            }
            if !self.traces_surface(tower, target) {
                return true;
            }
            // A friendly obstruction can move or be sold. Continue
            // tracing through it so a ridge behind it still blocks.
            match self.contact_if(tower, from, target.closest_tile(from), |hit| {
                self.hostile(tower.player, hit.player)
                    || hit.building().is_some() && self.sale_price(hit.id).is_none()
            }) {
                None => true,
                Some(super::screen::Contact::Terrain(_)) => false,
                Some(super::screen::Contact::Unit(hit, _)) => {
                    self.hostile(tower.player, hit.player)
                }
            }
        })
    }

    // Weapon::fire_when_ready counts down before testing range. A visible
    // retreat cannot restart a pending check on the same explicit target.
    // An active burst still ends immediately and a chase never starts a check.
    pub(super) fn chase_check(&self, unit: &Unit, target: &Unit) -> Option<FireCheck> {
        let check = unit.check?;
        if check.skip > SKIP
            || !(self.generic_skirmish() || self.builder_skirmish())
            || unit.order() != Order::Attack(check.target)
            || check.target != target.id
            || check.separate != (target.airborne() && unit.air.separate().is_some())
        {
            return None;
        }
        check.after_tick()
    }

    pub fn can_guard_idle(&self, player: Player) -> bool {
        self.skirmish_participant(player)
    }

    /// An owner's standing order also applies to future reinforcements.
    pub fn guard_idle(&self, player: Player) -> bool {
        player.bit().is_ok_and(|bit| self.guard_idle & bit != 0)
    }

    pub(super) fn set_guard_idle(&mut self, player: Player, enabled: bool) -> Result<(), Error> {
        let bit = player.bit()?;
        if self.participants & bit == 0 {
            return Err(Error::InvalidPlayer);
        }
        if !self.can_guard_idle(player) {
            return Err(Error::WrongUnitType);
        }
        if enabled {
            self.guard_idle |= bit;
        } else if self.guard_idle & bit != 0 {
            self.guard_idle &= !bit;
            // An explicit hold, patrol or attack keeps its current aim.
            // Interrupting an automatic beam removes its remaining pulses.
            for unit in self.units.values_mut() {
                if unit.player == player
                    && matches!(
                        unit.role,
                        Role::Vehicle {
                            order: Order::Idle,
                            ..
                        }
                    )
                {
                    unit.interrupt_fire();
                }
            }
        }
        Ok(())
    }

    pub(super) fn seeks_targets(&self, u: &Unit) -> bool {
        match u.role {
            Role::Vehicle {
                order: Order::AttackMove(_) | Order::Patrol { .. },
                ..
            } => true,
            Role::Vehicle {
                order: Order::Idle, ..
            } => self.guard_idle(u.player) && self.eligible_to_advance(u),
            _ => false,
        }
    }

    // Evaluate again after movement and visibility refresh. No target ID
    // travels with the route, so an unseen or retreating unit cannot pull
    // a column away from its destination. Preserve a valid firing cycle.
    pub(crate) fn advance_target(&self, unit: &Unit) -> Option<UnitId> {
        // Nothing left to fire is no reason to stop for a target.
        if unit.power_off || unit.sell_ticks != 0 || unit.belt_empty() {
            return None;
        }
        let in_range = |target: &Unit| {
            target.layer == unit.layer
                && self.hostile(unit.player, target.player)
                && unit.can_attack(target)
                && unit.worth_firing_at(target)
                && !(target.airborne() && unit.flank_ammo().is_some_and(|(left, _)| left == 0))
                && unit.reaches_target_from(unit.closest_tile(target.pos), target)
                && self.visible_unit(unit.player, target)
                && self.visible_cover(unit, target).is_none()
        };
        if let Some(check) = unit.check
            && let Some(target) = self.unit(check.target)
            && in_range(target)
            && check.separate == (target.airborne() && unit.air.separate().is_some())
        {
            return Some(check.target);
        }
        self.units()
            .filter(|target| in_range(target))
            .min_by_key(|target| {
                let from = unit.closest_tile(target.pos);
                let at = target.closest_tile(from);
                (WeaponRange::half_distance(from, at), target.id)
            })
            .map(Unit::id)
    }

    // A nonfull magazine proves a launch even after Stop clears the check.
    // Interrupting a beam can remove its hold once, leaving the base reload
    // to count down from the earliest possible firing tick.
    fn valid_beam_reload(&self, u: &Unit) -> bool {
        let first = self.first_vehicle_fire_tick(u);
        let valid = |gun: Weapon, rounds: u16, reload: u8| {
            let Effect::Beam(beam) = gun.effect else {
                return true;
            };
            // The launch rank is discarded on interruption. At least one
            // earned rank must allow this reload at the current tick.
            gun.magazine.is_none_or(|m| rounds == m.capacity)
                || (0..=u.rank()).any(|rank| {
                    let base = gun.at_rank(rank).delay.saturating_sub(beam.firing_hold());
                    earliest_kills(rank).is_some_and(|kills| {
                        self.tick
                            >= first + u64::from(kills) + u64::from(base.saturating_sub(reload))
                    })
                })
        };
        u.combat
            .weapon
            .is_none_or(|w| valid(w, u.rounds, u.reload_ticks()))
            && u.air
                .separate()
                .is_none_or(|w| valid(w, u.air.rounds, u.air.reload))
    }

    pub(super) fn valid_fire_check(&self, u: &Unit, built: u64) -> bool {
        let tower_start = if matches!(u.role, Role::Building(Building::Tower, _)) {
            // Construction finishes after firing. Even a cancelled check
            // cannot leave a reload older than the first possible shot.
            let first = built + 1;
            if let Some(left) = u.sale_ticks() {
                let Some(elapsed) = super::sell::SALE_TICKS.checked_sub(left) else {
                    return false;
                };
                if self.tick < built + u64::from(elapsed)
                    || u.tower_reload != 0
                        && u.tower_reload > u.fire_delay().saturating_sub(elapsed)
                {
                    return false;
                }
            }
            let delay = u.fire_delay();
            if u.tower_reload > delay
                || u.tower_reload != 0
                    && self.tick < first + u64::from(delay - u.tower_reload)
                || u.check.is_some() && (u.power_off || u.sell_ticks != 0)
                // Without fog, automatic aim skips every blocked lane.
                // A fresh check either fired or was still reloading.
                || u.check.is_some() && !self.fog_enabled() && u.tower_reload == 0
                    && (self.tick < first + u64::from(delay) || u.fire_check_ticks() == SKIP)
            {
                return false;
            }
            first
        } else if u.tower_reload != 0 {
            return false;
        } else {
            0
        };
        let skirmish = self.generic_skirmish() || self.builder_skirmish();
        if skirmish && !self.valid_beam_reload(u) {
            return false;
        }
        let Some(check) = u.check else { return true };
        let (gun, reload) = if check.separate {
            (u.air.separate(), u.air.reload)
        } else {
            (u.combat.weapon, u.reload_ticks())
        };
        let Some(weapon) = gun else {
            return false;
        };
        let Some(hold) = weapon.burst_hold else {
            return false;
        };
        let Some(target) = self.unit(check.target) else {
            return false;
        };
        let start = match u.role {
            Role::Vehicle {
                order: Order::Attack(id),
                ..
            } if id == check.target => self.first_vehicle_fire_tick(u),
            _ if self.seeks_targets(u)
                && self.hostile(u.player, target.player)
                && u.can_attack(target) =>
            {
                self.first_vehicle_fire_tick(u)
            }
            Role::Building(Building::Tower, _)
                if self.hostile(u.player, target.player) && u.can_attack(target) =>
            {
                tower_start
            }
            Role::Lc(..) | Role::Grid(..) if self.generic_skirmish() => {
                if !self.hostile(u.player, target.player) || !u.can_attack(target) {
                    return false;
                }
                1
            }
            Role::Lc(..) => 94,
            _ => return false,
        };
        if !(1..=SKIP + hold).contains(&check.skip)
            || check.rank != 0 && (!skirmish || check.skip <= SKIP || check.rank > u.rank())
        {
            return false;
        }
        // Kills resolve after launches. No shot can spend a promotion
        // earned on the same tick, even when the first pulse earns it.
        let Some(kills) = earliest_kills(check.rank) else {
            return false;
        };
        let min_age = if check.skip > SKIP {
            let elapsed = SKIP + hold - check.skip;
            let (rounds, timer) = if check.separate {
                (u.air.rounds, u.air.ammo_ticks)
            } else {
                (u.rounds, u.ammo_ticks)
            };
            if weapon.at_rank(check.rank).delay.checked_sub(elapsed) != Some(reload)
                || weapon
                    .magazine
                    .is_some_and(|m| !m.covers_burst(rounds, timer, elapsed))
            {
                return false;
            }
            elapsed
        } else {
            // With a sustained gun a ten-tick check can only be a
            // failed launch (reload already advanced) or the tail of
            // an older burst. It cannot carry a fresh full reload.
            let elapsed = SKIP - check.skip;
            if reload > weapon.delay.saturating_sub(elapsed + u8::from(hold != 0)) {
                return false;
            }
            // A friendly can screen the first ground beam. It leaves
            // the magazine full and reload at zero. The blocker may
            // have moved or died since then, even on the same tick.
            let screened = reload == 0
                && !check.separate
                && weapon.magazine.is_none_or(|m| m.capacity == u.rounds)
                // A shared target may have taken off during the retry.
                && u.layer == super::Layer::Surface
                && !u.is_aircraft()
                && matches!(weapon.effect, Effect::Beam(_));
            elapsed + u8::from(skirmish && hold != 0 && !screened)
        };
        // An out-of-range check must already have counted down at least
        // once. Only the target could move on the first tick after the
        // check. Each later tick can add at most two diagonal steps.
        let chasing = || {
            if !skirmish
                || u.order() != Order::Attack(check.target)
                || check.skip >= SKIP
                || target.building().is_some()
            {
                return false;
            }
            let steps = 2 * u32::from(SKIP - check.skip) - 1;
            let reach = weapon.range.at_rank(u.rank()).half_tiles();
            WeaponRange::half_distance(u.pos, target.pos) <= u32::from(reach) + 1 + 3 * steps
        };
        self.tick >= start + u64::from(kills) + u64::from(min_age)
            && (!u.is_aircraft() || u.in_flight())
            && check.separate == (target.airborne() && u.air.separate().is_some())
            && target.layer == u.layer
            && target.player != u.player
            && self.visible_unit(u.player, target)
            && (u.reaches_target_from(u.closest_tile(target.pos), target) || chasing())
    }
}

#[cfg(test)]
mod tests {
    use crate::land::Land;
    use crate::world::*;

    fn duel(delay: u8, hold: u8, period: u16) -> (World, UnitId, UnitId) {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 0);
        let unit = w.spawn(Player(0), Pos { x: 3, y: 3 }).unwrap();
        let target = w.spawn(Player(1), Pos { x: 4, y: 3 }).unwrap();
        let mut c = w.unit(unit).unwrap().combat;
        c.weapon = Some(Weapon {
            rounds: 1,
            damage: 1,
            range: 8.into(),
            delay,
            harm: 2,
            effect: crate::world::Effect::Direct,
            burst_hold: Some(hold),
            magazine: (period > 0).then_some(Magazine {
                capacity: 1,
                cost: 1,
                period,
            }),
        });
        w.set_initial_profile(unit, c, 100).unwrap();
        w.issue(Player(0), Command::Attack { unit, target })
            .unwrap();
        (w, unit, target)
    }

    fn beam_weapon(beam: Beam, hold: u8) -> Weapon {
        Weapon {
            effect: crate::world::Effect::Beam(beam),
            burst_hold: Some(hold),
            delay: 30,
            harm: 5,
            damage: 146,
            rounds: 2,
            ..Weapon::test_gun()
        }
    }

    #[test]
    fn traced_fire_requires_an_unheld_whole_tile_mount() {
        let gun = Weapon {
            effect: Effect::Traced,
            burst_hold: Some(0),
            ..Weapon::test_gun()
        };
        for harm in 0..=7 {
            assert!(Weapon { harm, ..gun }.valid_harm());
        }
        for burst_hold in [None, Some(1)] {
            assert!(!Weapon { burst_hold, ..gun }.valid_harm());
        }
        assert!(!Weapon { harm: 8, ..gun }.valid_harm());
        let range = WeaponRange::from_half_tiles(3).unwrap();
        assert!(!Weapon { range, ..gun }.valid_harm());
    }

    #[test]
    fn beam_harm_and_hold_must_match_the_effect() {
        for (beam, hold, other) in [(Beam::Electric, 9, 21), (Beam::Thermal, 21, 9)] {
            let gun = beam_weapon(beam, hold);
            assert!(gun.valid_harm());
            for burst_hold in [None, Some(hold - 1), Some(hold + 1), Some(other)] {
                assert!(!Weapon { burst_hold, ..gun }.valid_harm());
            }
            for harm in [0, 4, 6, 7, 13] {
                assert!(!Weapon { harm, ..gun }.valid_harm());
            }
            let ordinary = Weapon {
                effect: crate::world::Effect::Direct,
                ..gun
            };
            assert!(ordinary.valid_harm());
            assert_eq!(pulse(ordinary, 10 + hold), 0);
        }
    }

    fn pulse(gun: Weapon, skip: u8) -> u16 {
        gun.beam_damage(Some(FireCheck {
            target: UnitId::new(1).unwrap(),
            separate: false,
            skip,
            rank: 0,
        }))
    }

    #[test]
    fn paired_beams_round_each_projectile_and_pay_the_balance_on_the_last_frame() {
        let electric = beam_weapon(Beam::Electric, 9);
        let thermal = beam_weapon(Beam::Thermal, 21);
        // Each projectile deals 73. Include the idle tail and all ten
        // countdown values possible after a failed firing check.
        for age in 0..=19 {
            let expected = match age {
                0 | 5 => 72,
                7 => 2,
                _ => 0,
            };
            assert_eq!(pulse(electric, 19 - age), expected);
        }
        for age in 0..=31 {
            let expected = match age {
                0 | 5 | 10 | 15 => 28,
                19 => 34,
                _ => 0,
            };
            assert_eq!(pulse(thermal, 31 - age), expected);
        }
    }

    #[test]
    fn beam_pulses_conserve_damage_even_when_the_first_pulse_rounds_to_zero() {
        for (beam, hold) in [(Beam::Electric, 9), (Beam::Thermal, 21)] {
            for (damage, rounds) in [
                (1, 1),
                (8, 2),
                (146, 2),
                (u16::MAX, 1),
                (u16::MAX, u16::MAX),
            ] {
                let gun = Weapon {
                    damage,
                    rounds,
                    ..beam_weapon(beam, hold)
                };
                assert_eq!(gun.beam_damage(None), 0);
                assert_eq!(pulse(gun, 11 + hold), 0);
                let total: u32 = (1..=10 + hold)
                    .map(|skip| u32::from(pulse(gun, skip)))
                    .sum();
                assert_eq!(total, u32::from(damage));
            }
        }
    }

    #[test]
    fn reload_ammunition_and_sustained_shots_have_independent_timers() {
        for (delay, hold, period, interval) in [
            (5, 0, 0, 11),
            (18, 0, 0, 22),
            (26, 0, 0, 33),
            (20, 0, 101, 110),
            (21, 9, 0, 31),
            (21, 21, 0, 32),
        ] {
            let (mut w, unit, target) = duel(delay, hold, period);
            for t in 1..=2 * interval + 1 {
                // Reissuing an active attack neither speeds up nor postpones it.
                w.issue(Player(0), Command::Attack { unit, target })
                    .unwrap();
                let mut copy = World::restore(w.land().clone(), &w.snapshot()).unwrap();
                w.step().unwrap();
                copy.step().unwrap();
                assert_eq!(w.snapshot(), copy.snapshot());
                assert_eq!(w.shots().len(), usize::from((t - 1) % interval == 0));
                let shooter = w.unit(unit).unwrap();
                assert_eq!(
                    shooter.reload_ticks(),
                    delay.saturating_sub((t - 1) % interval)
                );
                if t == 1 {
                    assert_eq!(shooter.fire_check_ticks(), 10 + hold);
                }
            }
        }
    }

    #[test]
    fn stop_and_new_targets_clear_the_check_but_keep_the_reload() {
        let (mut w, unit, target) = duel(5, 0, 0);
        let other = w.spawn(Player(1), Pos { x: 5, y: 3 }).unwrap();
        w.step().unwrap();
        w.issue(
            Player(0),
            Command::Attack {
                unit,
                target: other,
            },
        )
        .unwrap();
        assert_eq!(w.unit(unit).unwrap().fire_check_ticks(), 0);
        w.step().unwrap();
        assert!(w.shots().is_empty());
        assert_eq!(w.unit(unit).unwrap().fire_check_ticks(), 10);
        w.issue(Player(0), Command::Stop { unit }).unwrap();
        assert_eq!(w.unit(unit).unwrap().fire_check_ticks(), 0);
        assert_eq!(w.unit(unit).unwrap().reload_ticks(), 4);
        for _ in 0..3 {
            w.step().unwrap();
        }
        w.issue(Player(0), Command::Attack { unit, target })
            .unwrap();
        w.step().unwrap();
        assert_eq!(w.shots().len(), 1);
    }

    #[test]
    fn lost_sight_or_death_drops_check_and_forged_targets_are_rejected() {
        let (mut w, unit, target) = duel(8, 0, 0);
        w.units.get_mut(&unit).unwrap().combat.sight = 1;
        w.enable_fog().unwrap();
        w.step().unwrap();
        for (id, skip) in [
            (unit, 10),
            (target, 11),
            (target, 9),
            (UnitId::new(9).unwrap(), 10),
        ] {
            let mut bad = w.clone();
            bad.units.get_mut(&unit).unwrap().check = Some(FireCheck {
                target: id,
                separate: false,
                skip,
                rank: 0,
            });
            assert!(World::restore(w.land().clone(), &bad.snapshot()).is_err());
        }
        w.issue(
            Player(1),
            Command::Move {
                unit: target,
                to: Pos { x: 10, y: 3 },
            },
        )
        .unwrap();
        for _ in 0..4 {
            w.step().unwrap();
        }
        assert_eq!(w.unit(unit).unwrap().command(), None);
        assert_eq!(w.unit(unit).unwrap().fire_check_ticks(), 0);
        World::restore(w.land().clone(), &w.snapshot()).unwrap();

        let (mut w, unit, target) = duel(8, 0, 0);
        w.units.get_mut(&target).unwrap().hp = 1;
        w.step().unwrap();
        assert!(w.unit(target).is_none());
        assert_eq!(w.unit(unit).unwrap().fire_check_ticks(), 0);
        World::restore(w.land().clone(), &w.snapshot()).unwrap();
    }
}
