//! Stationary sustained fire, Weapon::fire_when_ready and
//! Weapon::look_at_target_again (src/weapon.cpp). While aiming at a target
//! skip ten ticks after each check, even a failed ammunition or reload check.
//! Turret alignment and projectile flight remain instantaneous.
use super::{Order, Role, Unit, UnitId, Weapon, World};

#[cfg(test)]
mod beam_test;

const SKIP: u8 = 10;
const ELECTRIC_HOLD: u8 = 9;

impl Weapon {
    pub(crate) const MAX_HOLD: u8 = u8::MAX - SKIP;

    pub(super) fn valid_harm(self) -> bool {
        self.harm <= 7
            && (!self.electric_beam || self.harm == 5 && self.burst_hold == Some(ELECTRIC_HOLD))
    }

    // Shot::tick_as_beam, src/shot.cpp. Split each projectile, then
    // combine the rounds. The last frame pays only the rounding remainder.
    // A failed firing check starts at SKIP and cannot produce a pulse.
    pub(super) fn beam_damage(self, check: Option<FireCheck>) -> u16 {
        let Some(c) = check else { return 0 };
        let per_round = self.damage / self.rounds;
        let pulse = match SKIP + ELECTRIC_HOLD - c.skip {
            0 | 5 => per_round / 2,
            7 => per_round % 2,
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
}

impl Unit {
    /// Mechanical countdown. It decrements before the next firing check.
    pub fn reload_ticks(&self) -> u8 {
        match &self.role {
            Role::Vehicle { reload, .. } => *reload,
            Role::Lc(_, state) => state.reload,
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
            return (
                false,
                (c.skip > 1).then_some(FireCheck {
                    target,
                    separate,
                    skip: c.skip - 1,
                }),
            );
        }
        let skip = SKIP + if ready { hold } else { 0 };
        (
            ready,
            Some(FireCheck {
                target,
                separate,
                skip,
            }),
        )
    }
}

impl World {
    pub(super) fn valid_fire_check(&self, u: &Unit) -> bool {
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
            Role::Lc(..) => 94,
            _ => return false,
        };
        if !(1..=SKIP + hold).contains(&check.skip) {
            return false;
        }
        let age = if check.skip > SKIP {
            let elapsed = SKIP + hold - check.skip;
            let (rounds, timer) = if check.separate {
                (u.air.rounds, u.air.ammo_ticks)
            } else {
                (u.rounds, u.ammo_ticks)
            };
            if weapon.delay.checked_sub(elapsed) != Some(reload)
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
            elapsed
        };
        self.tick >= start + u64::from(age)
            && (!u.is_aircraft() || u.in_flight())
            && check.separate == (target.airborne() && u.air.separate().is_some())
            && target.layer == u.layer
            && target.player != u.player
            && self.visible_unit(u.player, target)
            && u.reaches_target_from(u.closest_tile(target.pos), target)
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
            electric_beam: false,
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
