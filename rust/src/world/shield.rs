//! CActive::own_fit_shield, recharge and own_take_shot (src/unitbase.cpp).
//! The firing pass skips recharge on electronically disabled vehicles.
use super::Unit;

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

    pub(super) fn valid_charge(&self, tick: u64, peak_temperature: u16) -> bool {
        let Some(s) = self.combat.shield else {
            return self.charge == 0 && self.shield_ticks == 0;
        };
        // A hull can remain warmer than its surroundings after dusk.
        // Only heat above the climate's peak proves a shield breach.
        let breached = self.temperature > peak_temperature || self.electronic_damage > 0;
        let restored = if breached {
            u64::from(self.charge) * u64::from(s.period)
        } else {
            0
        };
        if self.charge == s.capacity {
            self.shield_ticks == 0 && (!breached || tick > restored)
        } else {
            // The first possible hit is on tick one. Each point restored
            // after a breach and the unfinished recharge share this budget.
            self.charge < s.capacity
                && (1..=s.period).contains(&self.shield_ticks)
                && tick > restored + u64::from(s.period - self.shield_ticks)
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

    #[cfg(test)]
    fn take_hit(&mut self, amount: u16, harm: u8) {
        self.take_volley(amount, harm, 1);
    }

    /// One gun, equal rounds, no recharge between projectiles.
    pub(super) fn take_volley(&mut self, total: u16, harm: u8, rounds: u16) {
        // Quake falloff can round to zero. A full shield must retain
        // a zero timer unless the blast actually spent charge.
        let amount = self.penetration(total, harm);
        if amount == 0 {
            return;
        }
        self.damage_hull(amount, total, harm, rounds);
    }

    pub(super) fn penetration(&mut self, mut amount: u16, harm: u8) -> u16 {
        if amount == 0 {
            return 0;
        }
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
                return 0;
            }
        }
        amount
    }

    fn damage_hull(&mut self, mut amount: u16, total: u16, harm: u8, rounds: u16) {
        // PlacedObject::take_hit applies armor only to damage that got through.
        if harm & 1 == 0 {
            let scale = u32::from(100 - self.armor());
            let armored = |hit: u16| (u32::from(hit) * scale / 100) as u16;
            amount = if rounds == 1 || amount == 0 {
                armored(amount)
            } else {
                // Absorption leaves at most one partial hit followed by
                // intact rounds. Armor rounds down separately on each.
                // Both terms together are bounded by the original total.
                let hit = total / rounds;
                armored(amount % hit) + (amount / hit) * armored(hit)
            };
        }
        self.hp = self.hp.saturating_sub(amount);
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::land::Land;
    use crate::world::{Combat, Command, Player, Pos, UnitId, Weapon, World};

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
            effect: crate::world::Effect::Direct,
            burst_hold: None,
            magazine: None,
            damage: 2,
            rounds: 1,
            range: 2.into(),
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
        unit.take_volley(0, 4, 1); // quake fringe
        assert!(unit.valid_charge(1, 0));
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
    fn installed_anti_air_damage_uses_per_projectile_rounding() {
        let (w, _, id) = duel();
        let mut unit = w.unit(id).unwrap().clone();
        unit.combat.max_hp = 500;
        unit.hp = 500;
        unit.combat.armor = 25;
        unit.combat.shield = Some(Shield {
            capacity: 100,
            period: 3,
        });
        unit.charge = 100;
        // EDWAA1 passes the charge and delivers floor(25 * 0.75) four times.
        unit.take_volley(100, 2, 4);
        assert_eq!((unit.hp, unit.charge, unit.shield_ticks), (428, 100, 0));
        // UCSCAA2's first round spends 100 charge and penetrates for 10.
        // The second deals 110. Both ignore armor.
        unit.take_volley(220, 5, 2);
        assert_eq!((unit.hp, unit.charge, unit.shield_ticks), (308, 0, 3));
    }

    #[test]
    fn grouped_hits_match_repeated_hits_including_partial_shield_and_overkill() {
        let (w, _, id) = duel();
        let mut victim = w.unit(id).unwrap().clone();
        victim.combat.max_hp = u16::MAX;
        for (hit, rounds) in [(1, 3), (3, 4), (25, 4), (110, 2), (257, 255), (1, u16::MAX)] {
            for armor in [0, 1, 25, 50, 99, 100] {
                victim.combat.armor = armor;
                for harm in 0..8 {
                    for charge in [None, Some(0), Some(1), Some(hit), Some(hit + 1), Some(500)] {
                        victim.combat.shield = charge.map(|_| Shield {
                            capacity: 500,
                            period: 8,
                        });
                        victim.charge = charge.unwrap_or(0);
                        victim.shield_ticks = if matches!(charge, Some(0..500)) { 3 } else { 0 };
                        victim.hp = if armor == 1 { 2 } else { u16::MAX };
                        let mut actual = victim.clone();
                        actual.take_volley(hit * rounds, harm, rounds);
                        let mut expected = victim.clone();
                        for _ in 0..rounds {
                            expected.take_hit(hit, harm);
                        }
                        assert_eq!(
                            (actual.hp, actual.charge, actual.shield_ticks),
                            (expected.hp, expected.charge, expected.shield_ticks),
                            "{rounds} x {hit}, harm {harm}, armor {armor}, charge {charge:?}"
                        );
                    }
                }
            }
        }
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
    fn residual_daylight_heat_does_not_imply_a_shield_breach() {
        let mut w = World::new(Land::flat(16, 16).unwrap().with_climate(6), 0);
        let profile = Combat {
            max_temperature: 345,
            shield: Some(Shield {
                capacity: 2000,
                period: 3,
            }),
            ..Combat::STOCK
        };
        let id = w
            .spawn_profile(Player(0), Pos { x: 2, y: 1 }, profile, 100)
            .unwrap();
        let restore = |w: &World| World::restore(w.land().clone(), &w.snapshot());
        let mut w = restore(&w).unwrap();
        w.tick = (184 - 96) * 64 - 1;
        w.step().unwrap();
        assert_eq!(w.ambient_temperature(345), 139);
        assert_eq!(w.units[&id].temperature(), Some((145, 345)));
        assert_eq!(w.units[&id].shield(), Some((2000, 2000)));
        let mut w = restore(&w).unwrap();
        // Even the first possible breach could not restore 2000 points yet.
        let mut forged = w.clone();
        forged.units.get_mut(&id).unwrap().temperature += 1;
        assert!(restore(&forged).is_err());
        w.units.get_mut(&id).unwrap().take_hit(1, 5);
        assert!(restore(&w).is_ok());
    }

    #[test]
    fn breach_budget_includes_the_current_recharge_period() {
        let (mut w, _, target) = duel();
        let u = w.units.get_mut(&target).unwrap();
        u.temperature = 145;
        u.electronic_damage = 1;
        u.charge = 1;
        u.shield_ticks = 2;
        // One point needs three ticks, then one more has elapsed.
        assert!(!u.valid_charge(4, 145));
        assert!(u.valid_charge(5, 145));
        u.electronic_damage = 0;
        assert!(u.valid_charge(4, 145));
        assert!(!u.valid_charge(4, 144));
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
