//! One ED builder can maintain one building of each supported kind.
//! A site reserves one tile and one future ID until completion or builder loss.
use super::*;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Building {
    PowerPlant = 0,
    Factory = 1,
    Base = 2,
    Mine = 3,
    Refinery = 4,
}

impl Building {
    // Recipe and order slots, also used by the world snapshot.
    pub(crate) const ALL: [Self; 5] = [
        Self::PowerPlant,
        Self::Factory,
        Self::Base,
        Self::Mine,
        Self::Refinery,
    ];

    /// Building purpose (parameter field 31), used by ECO mission scripts.
    pub fn kind(self) -> i32 {
        match self {
            Self::PowerPlant => 1,
            Self::Base => 5,
            Self::Factory => 6,
            Self::Mine => 9,
            Self::Refinery => 10,
        }
    }
}

#[derive(Clone, Copy, Debug)]
pub(crate) struct Plan {
    pub combat: Combat,
    pub price: u32,
    pub ticks: u16,
    pub demand: u16,
}

#[derive(Clone, Copy, Debug)]
pub(crate) struct Product {
    pub combat: Combat,
    pub price: u32,
    pub ticks: u16,
}

#[derive(Clone, Copy, Debug)]
pub(crate) struct Recipe {
    pub buildings: [Plan; Building::ALL.len()],
    pub vehicle: Product,
    pub carrier: Product,
    pub capacity: u16,
    pub reach: u16,
}

impl Recipe {
    pub(crate) fn plan(&self, kind: Building) -> Plan {
        self.buildings[kind as usize]
    }

    pub(super) fn product(&self, carrier: bool) -> Product {
        if carrier { self.carrier } else { self.vehicle }
    }

    pub(crate) fn valid(&self) -> bool {
        let prices = 1..=i32::MAX as u32;
        self.vehicle.combat.weapon.is_some()
            && self.carrier.combat.weapon.is_none()
            && [self.vehicle, self.carrier].into_iter().all(|product| {
                product.combat.valid(false) && prices.contains(&product.price) && product.ticks > 0
            })
            && self.reach > 0
            && Building::ALL.into_iter().all(|kind| {
                let plan = self.plan(kind);
                plan.combat.valid(true)
                    && prices.contains(&plan.price)
                    && plan.ticks > 0
                    && plan.demand <= self.capacity
                    && (plan.demand == 0) == (kind == Building::PowerPlant)
            })
    }
}

impl Unit {
    pub fn building(&self) -> Option<Building> {
        match self.role {
            Role::Producer(kind, _) | Role::Building(kind) => Some(kind),
            _ => None,
        }
    }

    pub fn is_power_plant(&self) -> bool {
        self.building() == Some(Building::PowerPlant)
    }

    pub fn is_builder(&self) -> bool {
        matches!(self.role, Role::Builder { .. })
    }

    pub fn construction(&self) -> Option<(Building, Pos, u16)> {
        match self.role {
            Role::Builder { site, .. } => site,
            _ => None,
        }
    }
}

impl World {
    pub(crate) fn set_construction(
        &mut self,
        builder: UnitId,
        recipe: Recipe,
    ) -> Result<(), Error> {
        if self.tick != 0
            || self.recipe.is_some()
            || !recipe.valid()
            || self
                .units()
                .any(|u| u.player == Player(1) && u.id != builder)
        {
            return Err(Error::InvalidProfile);
        }
        let unit = self.units.get_mut(&builder).ok_or(Error::UnknownUnit)?;
        if unit.player != Player(1)
            || unit.combat.weapon.is_some()
            || !matches!(
                unit.role,
                Role::Vehicle {
                    order: Order::Idle,
                    ..
                }
            )
        {
            return Err(Error::WrongUnitType);
        }
        unit.role = Role::Builder {
            order: Order::Idle,
            site: None,
        };
        self.recipe = Some(recipe);
        Ok(())
    }

    pub fn construction_cost(&self, building: Building) -> Option<u32> {
        Some(self.recipe.as_ref()?.plan(building).price)
    }

    pub fn construction_ticks(&self, building: Building) -> Option<u16> {
        Some(self.recipe.as_ref()?.plan(building).ticks)
    }

    // Necessary for a completed lesson even after the building is destroyed.
    // A lost builder can also leave a paid order without a surviving site.
    pub(crate) fn ordered_building(&self, kind: Building) -> bool {
        let pending = self.units().any(|u| {
            u.construction()
                .is_some_and(|(building, _, _)| building == kind)
        });
        self.building_orders[kind as usize] > u32::from(pending)
    }

    pub(crate) fn recipe_for(&self, player: Player) -> Option<&Recipe> {
        self.recipe.as_ref().filter(|_| player == Player(1))
    }

    fn production_plan(&self, id: UnitId) -> Option<Product> {
        let unit = self.unit(id)?;
        Some(
            self.recipe_for(unit.player)?
                .product(unit.building() == Some(Building::Base)),
        )
    }

    pub fn vehicle_ticks(&self, producer: UnitId) -> u16 {
        self.production_plan(producer)
            .map_or(BUILD_TICKS, |p| p.ticks)
    }

    pub fn vehicle_cost(&self, producer: UnitId) -> u32 {
        self.production_plan(producer)
            .map_or(VEHICLE_COST, |p| p.price)
    }

    pub fn powered(&self, id: UnitId) -> bool {
        let Some(unit) = self.unit(id).filter(|u| u.building().is_some()) else {
            return false;
        };
        self.recipe_for(unit.player)
            .is_none_or(|recipe| self.power_grid(unit.player, recipe, Some(id)).0)
    }

    pub fn spare_power(&self, player: Player) -> Option<u16> {
        Some(self.power_grid(player, self.recipe_for(player)?, None).1)
    }

    // A single plant supplies in-range consumers in ascending unit ID order.
    // Return whether the requested building has power and the remaining supply.
    fn power_grid(&self, player: Player, recipe: &Recipe, query: Option<UnitId>) -> (bool, u16) {
        let Some(plant) = self
            .units()
            .find(|u| u.player == player && u.is_power_plant())
        else {
            return (false, 0);
        };
        let mut spare = recipe.capacity;
        let mut powered = false;
        for unit in self.units().filter(|u| u.player == player) {
            let Some(building) = unit.building() else {
                continue;
            };
            // Building power distance in src/building.cpp.
            let dx = plant.pos.x.abs_diff(unit.pos.x);
            let dy = plant.pos.y.abs_diff(unit.pos.y);
            let demand = recipe.plan(building).demand;
            if dx.max(dy) + dx.min(dy) / 2 <= recipe.reach && demand <= spare {
                spare -= demand;
                powered |= query == Some(unit.id);
            }
        }
        (powered, spare)
    }

    pub(super) fn check_site(
        &self,
        builder: &Unit,
        building: Building,
        at: Pos,
    ) -> Result<(), Error> {
        if !builder.is_builder() || self.recipe_for(builder.player).is_none() {
            return Err(Error::WrongUnitType);
        }
        if builder.pos.distance(at) != 1 || !self.standable(at) {
            return Err(Error::Blocked);
        }
        if self.units().any(|u| u.pos == at) {
            return Err(Error::Occupied);
        }
        if self
            .units()
            .any(|u| u.player == builder.player && u.building() == Some(building))
        {
            return Err(Error::Busy);
        }
        Ok(())
    }

    pub(super) fn construct(
        &mut self,
        player: Player,
        id: UnitId,
        building: Building,
        at: Pos,
    ) -> Result<(), Error> {
        let unit = self.unit(id).ok_or(Error::UnknownUnit)?;
        if unit.player != player {
            return Err(Error::WrongOwner);
        }
        if unit.construction().is_some() {
            return Err(Error::Busy);
        }
        self.check_site(unit, building, at)?;
        self.require_spare_id()?;
        let price = self
            .construction_cost(building)
            .ok_or(Error::InvalidProfile)?;
        let ticks = self
            .construction_ticks(building)
            .ok_or(Error::InvalidProfile)?;
        let unit = self.units.get_mut(&id).ok_or(Error::UnknownUnit)?;
        let credits = &mut self.credits[usize::from(player.0)];
        *credits = credits
            .checked_sub(price)
            .ok_or(Error::InsufficientCredits)?;
        self.building_orders[building as usize] += 1;
        unit.role = Role::Builder {
            order: Order::Idle,
            site: Some((building, at, ticks)),
        };
        Ok(())
    }

    pub(super) fn tick_construction(&mut self) {
        let Some(recipe) = self.recipe else { return };
        let Some(builder) = self.units.values_mut().find(|u| u.construction().is_some()) else {
            return;
        };
        let Role::Builder { site, .. } = &mut builder.role else {
            unreachable!()
        };
        let (building, at, left) = site.as_mut().expect("selected active construction site");
        *left -= 1;
        if *left > 0 {
            return;
        }
        let combat = recipe.plan(*building).combat;
        let role = match *building {
            kind @ (Building::Factory | Building::Base) => {
                Role::Producer(kind, Production::default())
            }
            kind => Role::Building(kind),
        };
        let (player, at) = (builder.player, *at);
        *site = None;
        let id = self.place(player, at, role).expect("reserved site and ID");
        self.apply_profile(id, combat);
    }

    pub(super) fn apply_profile(&mut self, id: UnitId, combat: Combat) {
        let unit = self.units.get_mut(&id).expect("newly placed unit");
        unit.hp = combat.max_hp;
        unit.combat = combat;
    }

    pub(super) fn validate_construction(&self, deaths: u32) -> Result<(), Error> {
        let mut builders = 0;
        let mut buildings = [0; Building::ALL.len()];
        // A single builder constructs sequentially. The two production
        // queues may overlap one another and further construction.
        let mut construction_ticks = 0u64;
        let mut queues = [(0, 0); 2];
        let mut live = [0u32; 2];
        for unit in self.units() {
            if let Some((queued, remaining)) = unit.production() {
                let ticks = self.vehicle_ticks(unit.id);
                if remaining > ticks || queued > 0 && u64::from(ticks - remaining) > self.tick {
                    return Err(Error::InvalidSnapshot);
                }
            }
            let Some(r) = self.recipe_for(unit.player) else {
                if unit.is_carrier()
                    || matches!(
                        unit.role,
                        Role::Producer(Building::Base, _)
                            | Role::Building(_)
                            | Role::Builder { .. }
                    )
                {
                    return Err(Error::InvalidSnapshot);
                }
                continue;
            };
            if unit.is_builder() {
                builders += 1;
                if builders > 1 {
                    return Err(Error::InvalidSnapshot);
                }
                if let Some((kind, at, remaining)) = unit.construction() {
                    self.check_site(unit, kind, at)
                        .map_err(|_| Error::InvalidSnapshot)?;
                    let total = self
                        .construction_ticks(kind)
                        .ok_or(Error::InvalidSnapshot)?;
                    if unit.order() != Order::Idle || !(1..=total).contains(&remaining) {
                        return Err(Error::InvalidSnapshot);
                    }
                    construction_ticks += u64::from(total - remaining);
                    buildings[kind as usize] += 1;
                }
            } else if let Some(kind) = unit.building() {
                let plan = r.plan(kind);
                buildings[kind as usize] += 1;
                construction_ticks += u64::from(plan.ticks);
                if unit.combat != plan.combat {
                    return Err(Error::InvalidSnapshot);
                }
                if let Some(queue) = unit.production() {
                    queues[usize::from(kind == Building::Base)] = queue;
                }
            } else {
                if unit.combat != r.product(unit.is_carrier()).combat
                    || (!unit.is_carrier() && unit.cargo() != 0)
                {
                    return Err(Error::InvalidSnapshot);
                }
                live[usize::from(unit.is_carrier())] += 1;
            }
        }
        let mut lost = 0u64;
        for (count, orders) in buildings.into_iter().zip(self.building_orders) {
            if count > 1 || count > orders {
                return Err(Error::InvalidSnapshot);
            }
            // A lost site consumes a builder death, a lost building its own.
            lost += u64::from(orders - count);
        }
        if let Some(r) = self.recipe {
            if self.participants & 2 == 0
                || builders == 0 && deaths == 0
                || construction_ticks > self.tick
            {
                return Err(Error::InvalidSnapshot);
            }
            for (i, kind) in [Building::Factory, Building::Base].into_iter().enumerate() {
                let ledger = self.production[i];
                let (queued, remaining) = queues[i];
                let cancelled = ledger
                    .paid
                    .checked_sub(ledger.launched)
                    .and_then(|n| n.checked_sub(u32::from(queued)))
                    .ok_or(Error::InvalidSnapshot)?;
                let destroyed = self.building_orders[kind as usize] - buildings[kind as usize];
                if ledger.launched < live[i]
                    || cancelled > destroyed.saturating_mul(u32::from(production::QUEUE_LIMIT))
                {
                    return Err(Error::InvalidSnapshot);
                }
                lost += u64::from(ledger.launched - live[i]);
                // Every paid vehicle requires both buildings. Include the
                // queue head's progress, even while waiting for an exit.
                let ticks = r.product(kind == Building::Base).ticks;
                let progress = if queued > 0 { ticks - remaining } else { 0 };
                let earliest = u64::from(r.plan(Building::PowerPlant).ticks)
                    + u64::from(r.plan(kind).ticks)
                    + u64::from(ledger.launched) * u64::from(ticks)
                    + u64::from(progress);
                if ledger.paid != 0
                    && (!self.ordered_building(kind)
                        || !self.ordered_building(Building::PowerPlant)
                        || earliest > self.tick)
                {
                    return Err(Error::InvalidSnapshot);
                }
            }
        }
        if lost > u64::from(deaths) {
            return Err(Error::InvalidSnapshot);
        }
        Ok(())
    }
}
