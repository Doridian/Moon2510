//! Public airfields and LC factories make one unarmed supply craft at
//! a time. The campaign workshop has its own unlock and payment rules.
use super::*;

#[cfg(test)]
mod tests;

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub(crate) struct CourierDesign {
    pub product: Product,
    pub rotor: bool,
    pub repair: u16,
    pub side: u8,
    pub room: u16,
}

impl CourierDesign {
    // Freeze the two supported parameter revisions as a compact tag.
    // Validate the decoded PAR against all fields before using that tag.
    pub(super) fn stock(side: u8, updated: bool) -> Self {
        Self {
            side,
            rotor: side == 2,
            room: 500,
            repair: u16::from(side == 3),
            product: Product {
                price: if updated { 800 } else { 400 },
                ticks: 300,
                combat: Combat {
                    max_hp: if updated { 1000 } else { 900 },
                    max_temperature: if side == 2 { 80 } else { 100 },
                    armor: if updated { 25 } else { 0 },
                    sight: if updated { 1 } else { 2 },
                    travel: Travel::vehicle(8),
                    shield: None,
                    electronics: Some(Electronics {
                        threshold: 200,
                        recovers: side == 3,
                    }),
                    weapon: None,
                },
            },
        }
    }
}

impl World {
    pub(crate) fn set_placed_couriers(
        &mut self,
        eligible: BTreeMap<UnitId, CourierDesign>,
    ) -> Result<(), Error> {
        let table = self.placed_products.as_mut().ok_or(Error::InvalidProfile)?;
        if self.tick != 0
            || table
                .orders
                .values()
                .any(|o| o.paid != 0 || o.courier.is_some())
        {
            return Err(Error::InvalidProfile);
        }
        for (&id, &design) in &eligible {
            let record = table.orders.get(&id).ok_or(Error::InvalidProfile)?;
            let side = table.by_slot[&record.owner.0].side;
            if design != CourierDesign::stock(side, design.product.price == 800) {
                return Err(Error::InvalidProfile);
            }
        }
        for (id, design) in eligible {
            table
                .orders
                .get_mut(&id)
                .expect("validated producer")
                .courier = Some(design);
        }
        self.validate_placed_products()
            .map_err(|_| Error::InvalidProfile)
    }

    pub(super) fn placed_courier_design(&self, id: UnitId) -> Option<CourierDesign> {
        self.unit(id)?;
        self.placed_products.as_ref()?.orders.get(&id)?.courier
    }

    /// Dedicated aircraft producer. LC uses its ground queue instead.
    pub fn is_airfield(&self, id: UnitId) -> bool {
        self.placed_courier_design(id).is_some_and(|d| d.side != 3)
    }

    pub fn placed_courier(&self, id: UnitId) -> bool {
        self.placed_products
            .as_ref()
            .is_some_and(|p| p.couriers.contains_key(&id))
    }

    pub(super) fn record_placed_courier(&mut self, producer: UnitId, vehicle: UnitId) {
        self.placed_products
            .as_mut()
            .expect("public courier")
            .couriers
            .insert(vehicle, (producer, self.tick));
    }

    pub(super) fn valid_placed_courier(&self, unit: &Unit) -> bool {
        let Some(table) = &self.placed_products else {
            return false;
        };
        let Some(&(source, birth)) = table.couriers.get(&unit.id) else {
            return false;
        };
        let Some(record) = table.orders.get(&source) else {
            return false;
        };
        let Some(design) = record.courier else {
            return false;
        };
        let Some(age) = self.tick.checked_sub(birth) else {
            return false;
        };
        unit.id.get() > table.opening
            && unit.player == record.owner
            && unit.flight.is_some_and(|f| f.rotor == design.rotor)
            && unit.combat == design.product.combat
            && unit.self_repair == design.repair
            && unit.air.weapon == AirWeapon::None
            && unit.linked_guns == 1
            && age >= unit.minimum_flight_ticks()
            && birth >= u64::from(design.product.ticks)
            && (age != 0
                || (unit.hp == unit.max_hp()
                    && unit.electronic_damage == 0
                    && unit.independent_damage == 0
                    && self.unit(source).is_some_and(|site| {
                        production::exits(site.footprint(), site.pos).any(|p| p == unit.pos)
                    })))
    }
}
