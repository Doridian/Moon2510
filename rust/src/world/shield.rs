//! CActive::own_fit_shield, recharge and own_take_shot (src/unitbase.cpp).
//! Rank-zero volleys are instantaneous here. No electronic disable or
//! equipment auras currently change the rate of recharge.
use super::{Combat, Unit};

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub(crate) struct Shield {
    pub capacity: u16,
    /// Ticks to recover one point, stored as a positive signed byte in C++.
    pub period: u8,
}

impl Shield {
    pub(crate) fn valid(self) -> bool {
        self.capacity != 0 && (1..=127).contains(&self.period)
    }
}

impl Unit {
    /// Remaining points and capacity. A depleted shield is still equipped.
    pub fn shield(&self) -> Option<(u16, u16)> {
        self.combat.shield.map(|s| (self.charge, s.capacity))
    }

    /// Ticks to the next recovered point, zero when full or unequipped.
    pub fn shield_timer(&self) -> u8 {
        self.shield_ticks
    }

    pub(super) fn equip(&mut self, combat: Combat) {
        self.combat = combat;
        self.hp = combat.max_hp;
        self.charge = combat.shield.map_or(0, |s| s.capacity);
        self.shield_ticks = 0;
    }

    pub(super) fn valid_charge(&self, tick: u64) -> bool {
        let Some(s) = self.combat.shield else {
            return self.charge == 0 && self.shield_ticks == 0;
        };
        if self.charge == s.capacity {
            self.shield_ticks == 0
        } else {
            self.charge < s.capacity
                && (1..=s.period).contains(&self.shield_ticks)
                && tick > u64::from(s.period - self.shield_ticks)
        }
    }

    pub(super) fn recharge(&mut self) {
        if let Some(s) = self.combat.shield
            && self.shield_ticks != 0
        {
            self.shield_ticks -= 1;
            if self.shield_ticks == 0 {
                self.charge += 1;
                if self.charge < s.capacity {
                    self.shield_ticks = s.period;
                }
            }
        }
    }

    pub(super) fn take_hit(&mut self, mut amount: u16, harm: u8) {
        if let Some(s) = self.combat.shield
            && self.charge > 0
        {
            if harm & 4 != 0 {
                let absorbed = amount.min(self.charge);
                self.charge -= absorbed;
                amount -= absorbed;
                // Further hits cannot postpone the next recharge.
                if self.shield_ticks == 0 {
                    self.shield_ticks = s.period;
                }
            } else if harm & 2 == 0 {
                return;
            }
        }
        // PlacedObject::take_hit applies armor only to damage that got through.
        if harm & 1 == 0 {
            amount = (u32::from(amount) * u32::from(100 - self.armor()) / 100) as u16;
        }
        self.hp = self.hp.saturating_sub(amount);
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::land::Land;
    use crate::world::{Command, Player, Pos, UnitId, Weapon, World};

    fn duel() -> (World, UnitId, UnitId) {
        let mut world = World::new(Land::flat(16, 16).unwrap(), 0);
        let target = world.spawn(Player(0), Pos { x: 2, y: 1 }).unwrap();
        let shooter = world.spawn(Player(1), Pos { x: 1, y: 1 }).unwrap();
        let mut profile = world.unit(target).unwrap().combat;
        profile.armor = 50;
        profile.shield = Some(Shield {
            capacity: 3,
            period: 3,
        });
        world.set_initial_profile(target, profile, 100).unwrap();
        profile.shield = None;
        profile.weapon = Some(Weapon {
            damage: 2,
            range: 2,
            delay: 1,
            harm: 5,
        });
        world.set_initial_profile(shooter, profile, 100).unwrap();
        world
            .issue(
                Player(1),
                Command::Attack {
                    unit: shooter,
                    target,
                },
            )
            .unwrap();
        (world, shooter, target)
    }

    #[test]
    fn active_shield_filters_before_armor_and_only_drains_on_absorbed_hits() {
        let (world, _, target) = duel();
        let mut unit = world.unit(target).unwrap().clone();
        unit.take_hit(7, 0); // neither pass nor absorb
        unit.take_hit(7, 1);
        assert_eq!(unit.hp(), 100);
        unit.take_hit(7, 2); // pass, rounded down by armor
        unit.take_hit(7, 3); // pass, ignores armor
        assert_eq!(
            (unit.hp(), unit.shield(), unit.shield_timer()),
            (90, Some((3, 3)), 0)
        );
        let mut exact = unit.clone();
        exact.take_hit(3, 5);
        assert_eq!(
            (exact.hp(), exact.shield(), exact.shield_timer()),
            (90, Some((0, 3)), 3)
        );
        exact.take_hit(4, 0); // even a normally blocked hit lands while depleted
        assert_eq!(exact.hp(), 88);
        unit.take_hit(8, 4); // Only the excess five points face armor.
        assert_eq!((unit.hp(), unit.shield()), (88, Some((0, 3))));
    }

    #[test]
    fn mixed_volley_uses_shooter_id_order_even_if_commands_arrive_reversed() {
        let (mut world, first, target) = duel();
        let second = world.spawn(Player(1), Pos { x: 1, y: 2 }).unwrap();
        let mut profile = world.unit(first).unwrap().combat;
        for (unit, harm) in [(second, 4), (first, 5)] {
            let weapon = profile.weapon.as_mut().unwrap();
            weapon.harm = harm;
            weapon.damage = 3;
            world.set_initial_profile(unit, profile, 100).unwrap();
            world
                .issue(Player(1), Command::Attack { unit, target })
                .unwrap();
        }
        world.step().unwrap();
        // The first (armor-piercing) volley exactly drains three points.
        // Armor halves the second shot, leaving one point of hull damage.
        let victim = world.unit(target).unwrap();
        assert_eq!((victim.hp(), victim.shield()), (99, Some((0, 3))));
    }

    #[test]
    fn continuous_fire_does_not_delay_recharge_and_resume_keeps_its_phase() {
        let (mut world, shooter, target) = duel();
        let mut resumed = world.clone();
        for (hp, charge, timer) in [(100, 1, 3), (99, 0, 2), (97, 0, 1), (96, 0, 3)] {
            world.step().unwrap();
            resumed.step().unwrap();
            let victim = world.unit(target).unwrap();
            assert_eq!(
                (victim.hp(), victim.shield(), victim.shield_timer()),
                (hp, Some((charge, 3)), timer)
            );
            assert_eq!(resumed.snapshot(), world.snapshot());
            resumed = World::restore(world.land().clone(), &world.snapshot()).unwrap();
        }
        resumed
            .issue(Player(1), Command::Stop { unit: shooter })
            .unwrap();
        for n in 1..=10 {
            resumed.step().unwrap();
            let victim = resumed.unit(target).unwrap();
            assert_eq!(victim.shield(), Some((n / 3, 3)));
            assert_eq!(victim.shield_timer() == 0, n >= 9);
        }
    }

    #[test]
    fn reject_impossible_shield_checkpoints() {
        let (mut world, _, target) = duel();
        // Corrupt the first unit in memory and test the canonical encoding.
        let rejected = |w: &World, capacity, period, charge, timer| {
            let mut forged = w.clone();
            let u = forged.units.get_mut(&target).unwrap();
            u.combat.shield = Some(Shield { capacity, period });
            u.charge = charge;
            u.shield_ticks = timer;
            assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
        };
        rejected(&world, 3, 3, 2, 3); // hit before first tick
        world.step().unwrap();
        rejected(&world, 0, 3, 0, 0);
        rejected(&world, 3, 0, 3, 0);
        rejected(&world, 3, 128, 3, 0);
        rejected(&world, 3, 3, 4, 0);
        rejected(&world, 3, 3, 3, 1);
        rejected(&world, 3, 3, 1, 0);
        rejected(&world, 3, 3, 1, 4);
        rejected(&world, 3, 3, 1, 2); // too early for a tick of recharge
    }
}
