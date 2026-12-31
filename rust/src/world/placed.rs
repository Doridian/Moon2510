//! Factory products frozen from the map owner's first deployed factory.
//! Design IDs belong to a local parameter catalog. The simulation uses
//! only the resolved profile even if the last factory has been destroyed.
use super::*;

// Give each faction enough to order its starting vehicle once.
pub(super) const STARTING_FUNDS: u32 = 600;

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub(crate) struct PlacedProduct {
    pub side: u8,
    pub ids: [u32; 2],
    pub product: Product,
    pub dual: bool,
    pub repair: u16,
}

#[derive(Clone, Debug, Eq, PartialEq)]
pub(super) struct PlacedProducts {
    pub opening: u32,
    pub by_slot: BTreeMap<u8, PlacedProduct>,
}

impl PlacedProduct {
    pub(crate) fn demand(self) -> u16 {
        if self.side == 3 { 100 } else { 50 }
    }

    pub(super) fn valid(self) -> bool {
        let combat = self.product.combat;
        (1..=3).contains(&self.side)
            && self.ids[0] != self.ids[1]
            && self.ids.iter().all(|&id| id != 0 && id != u32::MAX)
            && design::ground_product(self.product)
            && self.product.price <= i32::MAX as u32
            && combat.valid(false)
            && (!self.dual || combat.valid_shared_gun())
            && self.repair <= combat.max_hp
    }

    pub(super) fn matches(self, u: &Unit) -> bool {
        matches!(
            u.role,
            Role::Vehicle {
                kind: VehicleKind::Profiled,
                ..
            }
        ) && u.layer == Layer::Surface
            && !u.is_aircraft()
            && u.combat == self.product.combat
            && u.air.weapon
                == if self.dual {
                    AirWeapon::Shared
                } else {
                    AirWeapon::None
                }
            && u.self_repair == self.repair
            && u.linked_guns == 1
    }
}

impl World {
    /// Rated load of a profiled public factory, even when switched off.
    pub fn placed_factory_demand(&self, id: UnitId) -> Option<u16> {
        let u = self.unit(id).filter(|u| u.is_factory())?;
        Some(self.placed_product(u.player)?.demand())
    }

    // A lack of power this tick is not enough to prove a draw. An
    // owner can turn other factories off, or wait for the next sunrise.
    pub(super) fn can_power_factory(&self, unit: &Unit) -> bool {
        let Some(load) = self.placed_factory_demand(unit.id) else {
            return self.powered(unit.id);
        };
        if self.placed_faction(unit.player) == Some(3) {
            self.can_power_lc_load(unit.player, load)
        } else {
            self.potential_grid_power(Some(unit.id)).contains(&unit.id)
        }
    }

    pub fn placed_design(&self, owner: Player) -> Option<[u32; 2]> {
        Some(self.placed_product(owner)?.ids)
    }
    pub fn placed_faction(&self, owner: Player) -> Option<u8> {
        Some(self.placed_product(owner)?.side)
    }
    pub fn placed_aa(&self, owner: Player) -> Option<bool> {
        Some(self.placed_product(owner)?.dual)
    }

    pub(super) fn placed_product(&self, owner: Player) -> Option<PlacedProduct> {
        self.placed_products
            .as_ref()?
            .by_slot
            .get(&owner.0)
            .copied()
    }

    pub(crate) fn set_placed_products(
        &mut self,
        by_slot: BTreeMap<u8, PlacedProduct>,
    ) -> Result<(), Error> {
        if self.tick != 0
            || self.placed_products.is_some()
            || self
                .units()
                .any(|u| u.production().is_some_and(|(n, _)| n != 0))
            || self.players().any(|p| self.credits(p) != STARTING_CREDITS)
        {
            return Err(Error::InvalidProfile);
        }
        self.placed_products = Some(Box::new(PlacedProducts {
            opening: self.last_id,
            by_slot,
        }));
        if self.validate_placed_products().is_err() {
            self.placed_products = None;
            return Err(Error::InvalidProfile);
        }
        for p in self.players().collect::<Vec<_>>() {
            self.credits[usize::from(p.0)] = STARTING_FUNDS;
        }
        Ok(())
    }

    pub(super) fn validate_placed_products(&self) -> Result<(), Error> {
        let Some(table) = &self.placed_products else {
            return Ok(());
        };
        if !self.generic_skirmish()
            || self.tunnels_enabled()
            || self.script_placement
            || self.recipe.is_some()
            || self.factory_design.is_some()
            || table.by_slot.is_empty()
            || table.opening < self.participants.count_ones()
            || table.opening > self.last_id
            || self.tick == 0 && table.opening != self.last_id
        {
            return Err(Error::InvalidSnapshot);
        }
        // Missing factories still need distinct IDs in the opening roster.
        let mut missing: BTreeSet<_> = table.by_slot.keys().copied().collect();
        for (&slot, &profile) in &table.by_slot {
            if Player(slot)
                .bit()
                .map_or(true, |bit| self.participants & bit == 0)
                || !profile.valid()
            {
                return Err(Error::InvalidSnapshot);
            }
        }
        let mut survivors = 0;
        // On the earliest possible launch tick the factory must still be
        // alive. Producers launch once in ID order after movement and combat.
        // Consume possible parents in order so one cannot explain two exits.
        let mut factories = self.units().filter(|u| u.is_factory());
        for unit in self.units() {
            if unit.id.get() <= table.opening {
                survivors += 1;
                if unit.is_factory() {
                    if !table.by_slot.get(&unit.player.0).is_some_and(|p| {
                        crate::parameters::valid_factory_shape(p.side, unit.footprint())
                    }) {
                        return Err(Error::InvalidSnapshot);
                    }
                    missing.remove(&unit.player.0);
                }
            } else {
                let design = self
                    .placed_product(unit.player)
                    .ok_or(Error::InvalidSnapshot)?;
                let first = self.first_vehicle_fire_tick(unit);
                if self.tick < u64::from(design.product.ticks)
                    || !design.matches(unit)
                    || self.tick < first
                        && (unit.hp != unit.combat.max_hp
                            || unit.travel_progress != 0
                            || unit.electronic_damage != 0
                            || unit.independent_damage != 0
                            || unit.cargo() != 0
                            || !self.standable(unit.pos)
                            || !factories.any(|f| {
                                f.player == unit.player
                                    && production::exits(f.footprint(), f.pos)
                                        .any(|p| p == unit.pos)
                            })
                            || unit.reload_ticks() != 0
                            || unit
                                .combat
                                .magazine()
                                .is_some_and(|m| unit.rounds != m.capacity))
                {
                    return Err(Error::InvalidSnapshot);
                }
            }
        }
        if table.opening - survivors < missing.len() as u32 {
            return Err(Error::InvalidSnapshot);
        }
        Ok(())
    }
}
