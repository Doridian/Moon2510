//! External ammunition on skirmish vehicles and defenses. Barrels of the
//! same type always fire together. EDBHT also carries two dual-purpose
//! guns that can fire independently of the ground-only cannon.
use super::*;

#[cfg(test)]
mod tests;
#[cfg(test)]
mod vehicle_tests;
#[cfg(test)]
pub(in crate::world) use vehicle_tests::linked_fixture;

const FLANK_CAPACITY: u8 = 200;

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub(super) struct Belt {
    pub(super) capacity: u8,
    pub(super) remaining: u8,
}

impl Belt {
    pub(super) fn full(capacity: u8) -> Self {
        Self {
            capacity,
            remaining: capacity,
        }
    }

    pub(super) fn spent(self) -> u64 {
        u64::from(self.capacity.saturating_sub(self.remaining))
    }
}

impl Unit {
    /// Rounds left and starting capacity per barrel for external ammunition.
    pub fn placed_ammo(&self) -> Option<(u16, u16)> {
        self.belt
            .map(|b| (u16::from(b.remaining), u16::from(b.capacity)))
    }

    /// Per-gun rounds and capacity for the two synchronized EDBHT chain guns.
    pub fn flank_ammo(&self) -> Option<(u16, u16)> {
        (self.grid_kind() == Some(GridKind::EdHeavy))
            .then_some((self.flank_rounds.into(), FLANK_CAPACITY.into()))
    }

    pub(super) fn belt_empty(&self) -> bool {
        self.flank_rounds == 0 && self.belt.is_some_and(|b| b.remaining == 0)
    }

    fn default_belt(&self) -> Option<u8> {
        match (&self.role, self.combat.weapon?.effect) {
            (Role::Building(Building::Tower, _), Effect::Traced) => Some(200),
            (Role::Grid(site, _), Effect::Traced) if site.kind.guns() != 0 => {
                Some(if site.kind.ed() { 100 } else { 200 })
            }
            (Role::Lc(site, _), effect) if site.guns != 0 => match effect {
                Effect::Traced => Some(200),
                Effect::PointRocket(RocketKind::Updated) => Some(90),
                Effect::PointRocket(RocketKind::Original) => Some(100),
                _ => None,
            },
            _ => None,
        }
    }

    pub(super) fn load_placed_belt(&mut self) {
        self.belt = self.default_belt().map(Belt::full);
        if self.grid_kind() == Some(GridKind::EdHeavy) {
            self.flank_rounds = FLANK_CAPACITY;
        }
    }

    fn accepts_belt(&self, capacity: u8) -> bool {
        self.default_belt() == Some(capacity)
            || matches!(&self.role, Role::Lc(site, _) if site.guns != 0)
                && matches!(
                    self.combat.weapon.map(|w| w.effect),
                    Some(Effect::PointRocket(
                        RocketKind::Updated | RocketKind::Original
                    ))
                )
                && matches!(capacity, 90 | 100)
    }

    // The snapshot carries the resolved weapon, not a PAR identifier.
    // Restrict optional opening belts to the supported mount combinations.
    // The original roster binds the exact hull and the presence of a belt.
    fn accepts_vehicle_belt(&self, capacity: u8) -> bool {
        let Some(gun) = self.combat.weapon else {
            return false;
        };
        if !matches!(
            self.role,
            Role::Vehicle {
                kind: VehicleKind::Profiled,
                ..
            }
        ) || self.layer != Layer::Surface
            || self.is_aircraft()
            || gun.magazine.is_some()
            || gun.burst_hold != Some(0)
            || gun.harm != 2
        {
            return false;
        }
        match (self.combat.travel, self.air.weapon, gun.effect) {
            // UCSWTSC2 has the same weapon profile in both revisions.
            (Travel::Vehicle { .. }, AirWeapon::None, Effect::Traced) => {
                self.linked_guns == 1
                    && matches!(capacity, 120 | 200)
                    && gun.range == 6.into()
                    && (gun.damage, gun.rounds, gun.delay) == (60, 2, 26)
            }
            (travel, AirWeapon::Shared, Effect::PointRocket(kind)) if gun.range == 8.into() => {
                use RocketKind::{Original, Updated};
                match travel {
                    // UCSWTSR1 and UCSWSSR1 share the same belt size.
                    Travel::Vehicle { .. } => {
                        self.linked_guns == 1
                            && capacity == 50
                            && matches!(
                                (kind, gun.damage, gun.rounds, gun.delay),
                                (Original, 40, 2, 40)
                                    | (Updated, 40, 2, 32)
                                    | (Original, 20, 1, 20)
                                    | (Updated, 20, 1, 13)
                            )
                    }
                    // LCWSR3 on a single hovercraft mount or four linked mounts.
                    Travel::Amphibious { .. } => {
                        matches!(self.linked_guns, 1 | 4)
                            && (gun.damage, gun.rounds, gun.delay) == (40, 2, 18)
                            && matches!((kind, capacity), (Original, 110) | (Updated, 100))
                    }
                    _ => false,
                }
            }
            _ => false,
        }
    }
}

impl World {
    fn supports_placed_belts(&self) -> bool {
        self.generic_skirmish()
            && !self.script_placement
            && self.recipe.is_none()
            && !self.tunnels_enabled()
    }

    pub(crate) fn set_placed_belt(&mut self, id: UnitId, capacity: u8) -> Result<(), Error> {
        let placed = self.supports_placed_belts();
        let unit = self.units.get_mut(&id).ok_or(Error::UnknownUnit)?;
        if self.tick != 0
            || !placed
            || !(unit.belt.is_some() && unit.accepts_belt(capacity)
                || unit.accepts_vehicle_belt(capacity))
        {
            return Err(Error::InvalidProfile);
        }
        unit.belt = Some(Belt::full(capacity));
        Ok(())
    }

    fn valid_vehicle_belt(&self, u: &Unit, belt: Belt) -> bool {
        let Some(gun) = u.combat.weapon else {
            return false;
        };
        // Each mount fires and receives whole volleys. Linked launchers
        // share one flight path and can kill only one target per launch.
        if belt.remaining > belt.capacity
            || !u16::from(belt.remaining).is_multiple_of(gun.rounds)
            || !self
                .delivered_rounds(u.id)
                .0
                .is_multiple_of(u64::from(gun.rounds))
        {
            return false;
        }
        let Some(spent) = self.primary_shots(u) else {
            return false;
        };
        if u64::from(u.kills()) > spent {
            return false;
        }
        if spent == 0 {
            return u.reload_ticks() == 0;
        }
        // Promotion shortens future cooldowns. A previous shot can
        // still have the longer reload it received before promotion.
        let delay = u.fire_delay();
        let earliest = u128::from(self.first_vehicle_fire_tick(u))
            + u128::from(spent - 1) * u128::from(delay)
            + u128::from(delay.saturating_sub(u.reload_ticks()));
        u.reload_ticks() <= u.fire_delay_at(0) && u128::from(self.tick) >= earliest
    }

    pub(super) fn valid_placed_belt(&self, u: &Unit) -> bool {
        if let Some(products) = &self.placed_products
            && u.id.get() > products.opening
            && !self.placed_courier(u.id)
        {
            let Some(capacity) = self.placed_capacity(u.player) else {
                return u.belt.is_none();
            };
            let Some(belt) = u.belt else { return false };
            return belt.capacity == capacity && self.valid_vehicle_belt(u, belt);
        }
        let placed = self.supports_placed_belts();
        let Some(belt) = u.belt else {
            return !placed || u.default_belt().is_none();
        };
        if placed && u.accepts_vehicle_belt(belt.capacity) {
            return self.valid_vehicle_belt(u, belt);
        }
        if !placed || !u.accepts_belt(belt.capacity) || belt.remaining > belt.capacity {
            return false;
        }
        // Before the flanks run dry, every shot also spends a chain-gun
        // round. Aircraft alone can account for any excess flank use.
        let primary = self.primary_shots(u).expect("fixed magazine");
        let spent = if let Some((left, capacity)) = u.flank_ammo() {
            let Some(used) = capacity.checked_sub(left) else {
                return false;
            };
            let twins = u64::from(used).saturating_add(self.delivered_rounds(u.id).1);
            if twins < primary.min(u64::from(capacity)) {
                return false;
            }
            primary.max(twins)
        } else {
            primary
        };
        let reload = u.reload_ticks();
        if spent == 0 {
            return reload == 0;
        }
        // Fixed weapons never promote. A shot sets the full mechanical
        // delay and at most one tick elapses per step, even after losing
        // the target or the grid. A zero timer includes a whole delay.
        let delay = u.fire_delay();
        reload <= delay
            && u128::from(self.tick)
                >= 1 + u128::from(spent - 1) * u128::from(delay) + u128::from(delay - reload)
    }
}
