//! Surface harvesting from src/harvester.cpp. The first vehicle design takes
//! one load per visit. Cargo survives a change of orders, so it alone decides
//! whether the next leg is to the deposit or to a friendly unloading point.
use super::{CARGO_CAPACITY, Error, Order, Pos, Role, Unit, World};

impl Unit {
    pub fn cargo(&self) -> u8 {
        match self.role {
            Role::Vehicle { cargo, .. } => cargo,
            Role::Factory(_) => 0,
        }
    }
}

impl World {
    /// The shared level is immutable. Only visited deposits need overrides.
    pub fn resources(&self, at: Pos) -> u8 {
        self.remaining
            .get(&at)
            .copied()
            .unwrap_or_else(|| self.land.point(at.x, at.y).map_or(0, |p| p.resources))
    }

    pub(super) fn validate_harvest(&self, unit: &Unit, at: Pos) -> Result<(), Error> {
        if !self.standable(at) {
            return Err(Error::Blocked);
        }
        // A stopped vehicle may still need to deliver a deposit's final load.
        if self.resources(at) == 0 && (unit.cargo() == 0 || !self.remaining.contains_key(&at)) {
            return Err(Error::NoResources);
        }
        if !self
            .units()
            .any(|u| u.player == unit.player && u.is_factory())
        {
            return Err(Error::NoFactory);
        }
        Ok(())
    }

    pub(super) fn factories(&self) -> [Vec<Pos>; 16] {
        let mut positions = [const { Vec::new() }; 16];
        for unit in self.units().filter(|unit| unit.is_factory()) {
            positions[usize::from(unit.player.0)].push(unit.pos);
        }
        positions
    }

    pub(super) fn tick_harvest(&mut self) {
        if !self.units().any(|u| matches!(u.order(), Order::Harvest(_))) {
            return;
        }
        let factories = self.factories();
        for unit in self.units.values_mut() {
            let Role::Vehicle { cargo, order, .. } = &mut unit.role else {
                continue;
            };
            let Order::Harvest(at) = *order else { continue };
            let slot = usize::from(unit.player.0);
            if factories[slot].is_empty() {
                *order = Order::Idle;
            } else if *cargo != 0 {
                if factories[slot].iter().any(|p| p.distance(unit.pos) <= 1) {
                    // At most 256 × 256 × 255 credits can come off one map.
                    let delivered = u32::from(std::mem::take(cargo));
                    self.income[slot] += delivered;
                    self.credits[slot] += delivered;
                }
            } else if unit.pos == at {
                let left = self.remaining.entry(at).or_insert_with(|| {
                    self.land
                        .point(at.x, at.y)
                        .expect("occupied tile")
                        .resources
                });
                *cargo = (*left).min(CARGO_CAPACITY);
                *left -= *cargo;
            }
        }
        // The last load may have been taken by a later ID in this same tick.
        for unit in self.units.values_mut() {
            if let Role::Vehicle {
                cargo: 0, order, ..
            } = &mut unit.role
                && matches!(*order, Order::Harvest(at) if self.remaining.get(&at) == Some(&0))
            {
                *order = Order::Idle;
            }
        }
    }
}
