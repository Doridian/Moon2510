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
    pub capacity: Option<u8>,
}

// Retain the original producer and net purchases after destruction.
// A lost factory forfeits its queue, including work already performed.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub(super) struct FactoryOrders {
    pub owner: Player,
    pub paid: u32,
    pub launched: u32,
    pub courier: Option<CourierDesign>,
    pub courier_paid: u32,
    pub courier_launched: u32,
}

#[derive(Clone, Debug, Eq, PartialEq)]
pub(super) struct PlacedProducts {
    pub orders: BTreeMap<UnitId, FactoryOrders>,
    pub couriers: BTreeMap<UnitId, (UnitId, u64)>,
    pub deliveries: delivery::Deliveries,
    pub opening: u32,
    pub by_slot: BTreeMap<u8, PlacedProduct>,
}

impl PlacedProducts {
    pub(super) fn same_opening(&self, other: &Self) -> bool {
        self.opening == other.opening
            && self.by_slot == other.by_slot
            && self
                .orders
                .iter()
                .map(|(id, o)| (id, o.owner, o.courier))
                .eq(other.orders.iter().map(|(id, o)| (id, o.owner, o.courier)))
    }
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
            && self.capacity.is_none_or(|n| {
                n == (if self.side == 2 { 60 } else { 100 })
                    && combat.weapon.is_some_and(|w| {
                        w.rounds == 1 && w.effect == Effect::Traced && w.magazine.is_none()
                    })
            })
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
            && u.belt.map(|b| b.capacity) == self.capacity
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
    pub fn placed_capacity(&self, owner: Player) -> Option<u8> {
        self.placed_product(owner)?.capacity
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
            couriers: BTreeMap::new(),
            deliveries: delivery::Deliveries::default(),
            orders: self
                .units()
                .filter(|u| u.is_factory())
                .map(|u| {
                    (
                        u.id,
                        FactoryOrders {
                            owner: u.player,
                            paid: 0,
                            launched: 0,
                            courier: None,
                            courier_paid: 0,
                            courier_launched: 0,
                        },
                    )
                })
                .collect(),
            by_slot,
        }));
        if self.validate_placed_setup(true).is_err() {
            self.placed_products = None;
            return Err(Error::InvalidProfile);
        }
        for p in self.players().collect::<Vec<_>>() {
            self.credits[usize::from(p.0)] = STARTING_FUNDS;
        }
        Ok(())
    }

    pub(super) fn validate_placed_products(&self) -> Result<(), Error> {
        self.validate_placed_setup(false)
    }

    fn validate_placed_setup(&self, setting_up: bool) -> Result<(), Error> {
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
        let mut owners = 0u16;
        for (&id, record) in &table.orders {
            let owner = record.owner;
            if id.get() > table.opening
                || !table.by_slot.contains_key(&owner.0)
                || self
                    .unit(id)
                    .map_or(self.tick == 0, |u| !u.is_factory() || u.player != owner)
            {
                return Err(Error::InvalidSnapshot);
            }
            owners |= owner.bit().map_err(|_| Error::InvalidSnapshot)?;
        }
        if owners.count_ones() as usize != table.by_slot.len() {
            return Err(Error::InvalidSnapshot);
        }
        for (&slot, &profile) in &table.by_slot {
            if Player(slot)
                .bit()
                .map_or(true, |bit| self.participants & bit == 0)
                || !profile.valid()
            {
                return Err(Error::InvalidSnapshot);
            }
        }
        let mut occupied = table.orders.len();
        let mut unaccounted = self.participants & !owners;
        // On the earliest possible launch tick the factory must still be
        // alive. Producers launch once in ID order after movement and combat.
        // Consume possible parents in order so one cannot explain two exits.
        let mut factories = self.units().filter(|u| u.is_factory());
        for unit in self.units() {
            if unit.id.get() <= table.opening {
                if unit.is_factory() {
                    if !table.orders.contains_key(&unit.id)
                        || !table.by_slot.get(&unit.player.0).is_some_and(|p| {
                            let base =
                                crate::parameters::valid_airfield_shape(p.side, unit.footprint());
                            if self.is_airfield(unit.id) {
                                base && unit.combat.max_hp == if p.side == 2 { 3000 } else { 3600 }
                                    && unit.combat.armor == 0
                                    && unit.combat.sight == 2
                                    && matches!(unit.combat.max_temperature, 25000 | 30000)
                                    && unit.self_repair == 0
                            } else {
                                crate::parameters::valid_factory_shape(p.side, unit.footprint())
                                    || setting_up && base
                            }
                        })
                    {
                        return Err(Error::InvalidSnapshot);
                    }
                } else {
                    occupied += 1;
                    unaccounted &= !(1 << unit.player.0);
                }
            } else if self.placed_courier(unit.id) {
                if !self.valid_placed_courier(unit) {
                    return Err(Error::InvalidSnapshot);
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
                                    && table.orders.get(&f.id).is_some_and(|o| o.launched != 0)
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
        if occupied + unaccounted.count_ones() as usize > table.opening as usize {
            return Err(Error::InvalidSnapshot);
        }
        Ok(())
    }
}
