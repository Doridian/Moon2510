//! External ammunition on fixed skirmish defenses. All barrels in one
//! emplacement have identical stores and always fire together. Keep the
//! count per barrel so a shared anti-air shot uses the same belt as a
//! ground shot. The two supported maps have no placed delivery aircraft.
use super::*;

#[cfg(test)]
mod tests;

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
    /// Rounds left and starting capacity per barrel on a fixed defense.
    pub fn placed_ammo(&self) -> Option<(u16, u16)> {
        self.belt
            .map(|b| (u16::from(b.remaining), u16::from(b.capacity)))
    }

    pub(super) fn belt_empty(&self) -> bool {
        self.belt.is_some_and(|b| b.remaining == 0)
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
}

impl World {
    pub(crate) fn set_placed_belt(&mut self, id: UnitId, capacity: u8) -> Result<(), Error> {
        let unit = self.units.get_mut(&id).ok_or(Error::UnknownUnit)?;
        if self.tick != 0 || unit.belt.is_none() || !unit.accepts_belt(capacity) {
            return Err(Error::InvalidProfile);
        }
        unit.belt = Some(Belt::full(capacity));
        Ok(())
    }

    pub(super) fn valid_placed_belt(&self, u: &Unit) -> bool {
        let placed = self.generic_skirmish()
            && !self.script_placement
            && self.recipe.is_none()
            && !self.tunnels_enabled()
            && u.default_belt().is_some();
        let Some(belt) = u.belt else { return !placed };
        if !placed || !u.accepts_belt(belt.capacity) || belt.remaining > belt.capacity {
            return false;
        }
        let spent = belt.spent();
        let reload = u.reload_ticks();
        if spent == 0 {
            return reload == 0;
        }
        // Fixed weapons never promote. A shot sets the full mechanical
        // delay and at most one tick elapses per step, even after losing
        // the target or the grid. A zero timer includes a whole delay.
        let delay = u.fire_delay();
        reload <= delay
            && self.tick >= 1 + (spent - 1) * u64::from(delay) + u64::from(delay - reload)
    }
}
