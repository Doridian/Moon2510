//! Autonomous weapons from src/weapon.cpp. One simulated volley spends
//! ammunition_to_wait_for rounds. External resupply is not simulated.
use super::{Combat, Unit};

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub(crate) struct Magazine {
    pub capacity: u16,
    pub cost: u16,
    /// Weapon::own_tick refills one round on the tick *after* shot_ticks reaches zero.
    pub period: u16,
}

impl Magazine {
    pub(super) fn valid(self) -> bool {
        (1..=self.capacity).contains(&self.cost) && self.period != 0
    }
}

impl Combat {
    pub(super) fn magazine(self) -> Option<Magazine> {
        self.weapon?.magazine
    }
}

impl Unit {
    /// Remaining rounds and capacity for a self-replenishing weapon.
    pub fn ammo(&self) -> Option<(u16, u16)> {
        self.combat.magazine().map(|m| (self.rounds, m.capacity))
    }

    /// Ticks to the next round, zero when full or unequipped.
    pub fn ammo_timer(&self) -> u16 {
        self.ammo_ticks
    }

    pub(super) fn valid_ammo(&self, tick: u64) -> bool {
        Magazine::valid_state(self.combat.magazine(), self.rounds, self.ammo_ticks, tick)
    }

    pub(super) fn has_ammo(&self) -> bool {
        self.combat.magazine().is_none_or(|m| self.rounds >= m.cost)
    }

    pub(super) fn spend_ammo(&mut self) {
        if let Some(m) = self.combat.magazine() {
            m.spend(&mut self.rounds, &mut self.ammo_ticks);
        }
    }

    pub(super) fn refill_ammo(&mut self) {
        if let Some(m) = self.combat.magazine() {
            m.refill(&mut self.rounds, &mut self.ammo_ticks);
        }
        if let Some(m) = self.air.separate().and_then(|w| w.magazine) {
            m.refill(&mut self.air.rounds, &mut self.air.ammo_ticks);
        }
    }
}

impl Magazine {
    pub(super) fn valid_state(
        magazine: Option<Self>,
        rounds: u16,
        ammo_ticks: u16,
        tick: u64,
    ) -> bool {
        let Some(m) = magazine else {
            return rounds == 0 && ammo_ticks == 0;
        };
        if rounds == m.capacity {
            ammo_ticks == 0
        } else {
            rounds < m.capacity
                && (1..=m.period).contains(&ammo_ticks)
                && tick > u64::from(m.period - ammo_ticks)
        }
    }

    // An ongoing burst proves a launch happened exactly this many
    // ticks ago. Spending adds cost * period ticks to a running refill.
    // Each subsequent tick removes one until the magazine fills.
    pub(super) fn covers_burst(self, rounds: u16, ticks: u16, age: u8) -> bool {
        let period = u64::from(self.period);
        let age = u64::from(age);
        let minimum = u64::from(self.cost) * period;
        if rounds == self.capacity {
            return age >= minimum;
        }
        let pending = u64::from(self.capacity.saturating_sub(rounds).saturating_sub(1)) * period
            + u64::from(ticks);
        (minimum..=u64::from(self.capacity) * period).contains(&(pending + age))
    }

    pub(super) fn spend(self, rounds: &mut u16, ticks: &mut u16) {
        *rounds -= self.cost;
        // A new shot never restarts a refill already in progress.
        if *ticks == 0 {
            *ticks = self.period;
        }
    }

    fn refill(self, rounds: &mut u16, ticks: &mut u16) {
        if *ticks != 0 {
            *ticks -= 1;
            if *ticks == 0 {
                *rounds += 1;
                if *rounds < self.capacity {
                    *ticks = self.period;
                }
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::land::Land;
    use crate::world::{Command, Player, Pos, UnitId, Weapon, World};

    fn duel(capacity: u16, cost: u16, period: u16, delay: u8) -> (World, UnitId) {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 0);
        let unit = w.spawn(Player(0), Pos { x: 1, y: 1 }).unwrap();
        let target = w.spawn(Player(1), Pos { x: 2, y: 1 }).unwrap();
        let mut combat = w.unit(unit).unwrap().combat;
        combat.weapon = Some(Weapon {
            rounds: 1,
            effect: crate::world::Effect::Direct,
            burst_hold: None,
            damage: 1,
            range: 2.into(),
            delay,
            harm: 1,
            magazine: Some(Magazine {
                capacity,
                cost,
                period,
            }),
        });
        w.set_initial_profile(unit, combat, 100).unwrap();
        w.issue(Player(0), Command::Attack { unit, target })
            .unwrap();
        (w, unit)
    }

    #[test]
    fn single_round_artillery_waits_for_both_timers() {
        for (period, delay, interval) in [(101, 20, 101), (2, 5, 5)] {
            let (mut world, id) = duel(1, 1, period, delay);
            assert_eq!(world.unit(id).unwrap().ammo(), Some((1, 1)));
            for tick in 1..=2 * interval + 1 {
                world.step().unwrap();
                assert_eq!(world.shots().len(), usize::from((tick - 1) % interval == 0));
                let shooter = world.unit(id).unwrap();
                let left = period.saturating_sub((tick - 1) % interval);
                assert_eq!(shooter.ammo_timer(), left);
                assert_eq!(shooter.ammo(), Some((u16::from(left == 0), 1)));
            }
        }
    }

    #[test]
    fn burst_does_not_postpone_partial_refill_and_idle_reaches_full() {
        let (mut world, id) = duel(4, 2, 3, 1);
        // Shots 1 and 2 spend all four rounds. Rounds return on ticks
        // 4 and 7, so the next complete volley fires on tick 7.
        for tick in 1..=19 {
            let mut resumed = World::restore(world.land().clone(), &world.snapshot()).unwrap();
            world.step().unwrap();
            resumed.step().unwrap();
            assert_eq!(world.snapshot(), resumed.snapshot());
            assert_eq!(world.shots().len(), usize::from(matches!(tick, 1 | 2 | 7)));
            if tick == 7 {
                world.issue(Player(0), Command::Stop { unit: id }).unwrap();
            }
        }
        let shooter = world.unit(id).unwrap();
        assert_eq!(shooter.ammo(), Some((4, 4)));
        assert_eq!(shooter.ammo_timer(), 0);
    }

    #[test]
    fn reject_impossible_magazine_checkpoints() {
        let (mut world, id) = duel(4, 2, 3, 1);
        let invalid = |w: &World, capacity, cost, period, rounds, ticks| {
            let mut forged = w.clone();
            let unit = forged.units.get_mut(&id).unwrap();
            unit.combat.weapon.as_mut().unwrap().magazine = Some(Magazine {
                capacity,
                cost,
                period,
            });
            unit.rounds = rounds;
            unit.ammo_ticks = ticks;
            assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
        };
        invalid(&world, 4, 2, 3, 2, 3);
        world.step().unwrap();
        for (capacity, cost, period) in [(0, 1, 3), (4, 0, 3), (4, 5, 3), (4, 2, 0)] {
            invalid(&world, capacity, cost, period, capacity, 0);
        }
        for (rounds, ticks) in [(2, 0), (2, 4), (4, 3), (5, 0), (2, 2)] {
            invalid(&world, 4, 2, 3, rounds, ticks);
        }
    }
}
