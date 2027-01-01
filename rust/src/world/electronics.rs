//! Electrical damage on profiled ground combat vehicles (unitbase.cpp).
use super::*;

#[cfg(test)]
mod ion_test;
#[cfg(test)]
mod tests;

const SATURATED: u16 = 1024;

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub(crate) struct Electronics {
    pub threshold: u16,
    pub recovers: bool,
}

impl Electronics {
    pub(super) fn valid(self) -> bool {
        self.threshold < SATURATED
    }
}

impl Unit {
    /// Ion projectiles damage electronics without damaging hull HP.
    pub fn ion_weapon(&self) -> bool {
        self.combat
            .weapon
            .is_some_and(|gun| matches!(gun.effect, Effect::Ion(_)))
    }

    /// Whether automatic fire should spend a round on this target. C++ guns
    /// on buildings skip disabled units (Weapon::look_for_target). Rust
    /// skips everything an ion gun cannot shut down, such as buildings.
    /// An ordered attack remains the player's choice.
    pub(crate) fn worth_firing_at(&self, target: &Unit) -> bool {
        target.airborne()
            || !self.ion_weapon()
            || target.electronics().is_some() && !target.electronics_offline()
    }

    pub(super) fn ion_hit(&mut self, damage: u16) {
        let previous = self.electronic_damage;
        self.electric_hit(damage);
        // Attribute only the new points, including on a saturated hull.
        self.independent_damage += self.electronic_damage - previous;
    }

    /// Accumulated damage and the last level at which the vehicle works.
    pub fn electronics(&self) -> Option<(u16, u16)> {
        let spec = self.combat.electronics?;
        (self.flight.is_none()
            && (self.combat.weapon.is_some() || self.anti_air_damage().is_some())
            && matches!(
                self.role,
                Role::Vehicle {
                    kind: VehicleKind::Profiled,
                    ..
                }
            ))
        .then_some((self.electronic_damage, spec.threshold))
    }

    pub fn electronics_offline(&self) -> bool {
        self.electronic_damage != 0 && self.electronics().is_some_and(|(n, limit)| n > limit)
    }

    pub fn electronics_permanent(&self) -> bool {
        self.electronic_damage == SATURATED && self.combat.electronics.is_some_and(|e| !e.recovers)
    }

    pub(super) fn recover_electronics(&mut self) {
        if self.electronic_damage != 0 && !self.electronics_permanent() {
            self.electronic_damage -= 1;
            // Retire independent damage first. The remaining conventional
            // electrical damage is still bounded by actual hull damage.
            self.independent_damage = self.independent_damage.saturating_sub(1);
        }
    }

    pub(super) fn electric_hit(&mut self, damage: u16) {
        if self.electronics().is_some() {
            self.electronic_damage = self.electronic_damage.saturating_add(damage).min(SATURATED);
            if self.electronics_offline() {
                self.check = None;
            }
        }
    }

    pub(super) fn valid_electronics(&self, tick: u64) -> bool {
        // A shot launched on tick one cannot move before tick two.
        if self.independent_damage > self.electronic_damage
            || self.independent_damage > 0 && tick < 2
        {
            return false;
        }
        self.electronic_damage == 0
            || tick != 0
                && self.electronics().is_some()
                && self.electronic_damage <= SATURATED
                // Ion hits and actual repairs account for any excess.
                && self.electronic_damage - self.independent_damage <= self.max_hp().saturating_sub(self.hp)
                && (!self.electronics_offline() || self.check.is_none() && self.charge == 0)
    }
}
