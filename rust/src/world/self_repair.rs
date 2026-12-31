//! Automatic repairs on generic placements, independent of repair vehicles.
use super::{Building, Error, Role, Unit, UnitId, VehicleKind, World};

impl Unit {
    /// Hull points restored on each stationary 16-tick repair pulse.
    pub fn self_repair(&self) -> u16 {
        self.self_repair
    }

    pub(super) fn accepts_repair(&self, rate: u16) -> bool {
        // Placed solar sites, supply centers and defenses agree across
        // the installed catalogs. Other grid buildings do not repair.
        if matches!(self.role, Role::Lc(..)) {
            return rate == 1;
        }
        // Promotion increases repair headroom, never the installed rate.
        (1..=self.combat.max_hp).contains(&rate)
            && matches!(
                self.role,
                Role::Vehicle {
                    kind: VehicleKind::Profiled,
                    ..
                } | Role::Producer(Building::Factory, ..)
            )
    }
}

impl World {
    pub(crate) fn set_self_repair(&mut self, id: UnitId, rate: u16) -> Result<(), Error> {
        if self.tick != 0 || !self.generic_skirmish() {
            return Err(Error::InvalidProfile);
        }
        let unit = self.units.get_mut(&id).ok_or(Error::UnknownUnit)?;
        if !unit.accepts_repair(rate) {
            return Err(Error::InvalidProfile);
        }
        unit.self_repair = rate;
        Ok(())
    }

    pub(super) fn move_and_repair(&mut self) {
        if !self.tick.is_multiple_of(16) || !self.generic_skirmish() {
            self.move_units();
            return;
        }
        // Movement can finish on this tick and clear both the order and
        // progress. Record only damaged candidates before resolving it.
        // CActive::tick_working_building repairs switched-off buildings
        // on the same clock as powered buildings.
        let waiting: Vec<_> = self
            .units()
            .filter(|u| {
                u.self_repair != 0
                    && u.hp < u.max_hp()
                    && u.travel_progress == 0
                    && !u.electronics_offline()
            })
            .map(|u| (u.id, u.layer, u.pos, u.flight))
            .collect();
        self.move_units();
        for (id, layer, at, flight) in waiting {
            if let Some(u) = self.units.get_mut(&id)
                && u.travel_progress == 0
                && u.pos == at
                && u.layer == layer
                && u.flight == flight
            {
                u.hp = u.hp.saturating_add(u.self_repair).min(u.max_hp());
                // A repair restores only hull HP. Preserve the exact excess
                // of electrical damage over the remaining hull damage.
                let excess = u.electronic_damage.saturating_sub(u.max_hp() - u.hp);
                u.independent_damage = u.independent_damage.max(excess);
            }
        }
    }
}
