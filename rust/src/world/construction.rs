//! One ED builder can maintain one power plant and one vehicle factory.
//! A site reserves one tile and one future ID until completion or builder loss.
use super::*;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Building {
    PowerPlant = 0,
    Factory = 1,
}

#[derive(Clone, Copy, Debug)]
pub(crate) struct Recipe {
    pub plant: Combat,
    pub factory: Combat,
    pub vehicle: Combat,
    pub plant_price: u32,
    pub factory_price: u32,
    pub vehicle_price: u32,
    pub plant_ticks: u16,
    pub factory_ticks: u16,
    pub vehicle_ticks: u16,
    pub capacity: u16,
    pub demand: u16,
    pub reach: u16,
}

impl Recipe {
    pub(crate) fn valid(self) -> bool {
        self.plant.valid(true)
            && self.factory.valid(true)
            && self.vehicle.valid(false)
            && self.vehicle.weapon.is_some()
            && self.plant_price > 0
            && self.factory_price > 0
            && self.vehicle_price > 0
            && self.plant_ticks > 0
            && self.factory_ticks > 0
            && self.vehicle_ticks > 0
            && self.demand > 0
            && self.capacity >= self.demand
            && self.reach > 0
    }
}

impl Unit {
    pub fn is_power_plant(&self) -> bool {
        matches!(self.role, Role::PowerPlant)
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
        let recipe = self.recipe?;
        Some(match building {
            Building::PowerPlant => recipe.plant_price,
            Building::Factory => recipe.factory_price,
        })
    }

    pub fn construction_ticks(&self, building: Building) -> Option<u16> {
        let recipe = self.recipe?;
        Some(match building {
            Building::PowerPlant => recipe.plant_ticks,
            Building::Factory => recipe.factory_ticks,
        })
    }

    pub(super) fn recipe_for(&self, player: Player) -> Option<Recipe> {
        self.recipe.filter(|_| player == Player(1))
    }

    fn factory_recipe(&self, id: UnitId) -> Option<Recipe> {
        self.recipe_for(self.unit(id)?.player)
    }

    pub fn vehicle_ticks(&self, factory: UnitId) -> u16 {
        self.factory_recipe(factory)
            .map_or(BUILD_TICKS, |r| r.vehicle_ticks)
    }

    pub fn vehicle_cost(&self, factory: UnitId) -> u32 {
        self.factory_recipe(factory)
            .map_or(VEHICLE_COST, |r| r.vehicle_price)
    }

    pub fn powered(&self, id: UnitId) -> bool {
        let Some(factory) = self.unit(id).filter(|u| u.is_factory()) else {
            return false;
        };
        let Some(recipe) = self.recipe_for(factory.player) else {
            return true;
        };
        self.units().any(|plant| {
            // Building power distance in src/building.cpp.
            let dx = plant.pos.x.abs_diff(factory.pos.x);
            let dy = plant.pos.y.abs_diff(factory.pos.y);
            plant.player == factory.player
                && plant.is_power_plant()
                && recipe.capacity >= recipe.demand
                && dx.max(dy) + dx.min(dy) / 2 <= recipe.reach
        })
    }

    pub fn spare_power(&self, player: Player) -> Option<u16> {
        let recipe = self.recipe_for(player)?;
        if !self
            .units()
            .any(|u| u.player == player && u.is_power_plant())
        {
            return Some(0);
        }
        let active = self
            .units()
            .any(|u| u.player == player && u.is_factory() && self.powered(u.id));
        Some(if active {
            recipe.capacity - recipe.demand
        } else {
            recipe.capacity
        })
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
        if self.units().any(|u| {
            u.player == builder.player
                && match building {
                    Building::PowerPlant => u.is_power_plant(),
                    Building::Factory => u.is_factory(),
                }
        }) {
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
        let (role, combat) = match building {
            Building::PowerPlant => (Role::PowerPlant, recipe.plant),
            Building::Factory => (Role::Factory(Production::default()), recipe.factory),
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
        let mut buildings = [0; 2];
        // One builder and one production queue. Lost assets may have cost
        // additional time, but the surviving work cannot have run in parallel
        // with other work of the same kind.
        let mut construction_ticks = 0u64;
        let mut production_ticks = 0u64;
        let mut producing = false;
        for unit in self.units() {
            if let Some((queued, remaining)) = unit.production() {
                let ticks = self.vehicle_ticks(unit.id);
                if remaining > ticks || queued > 0 && u64::from(ticks - remaining) > self.tick {
                    return Err(Error::InvalidSnapshot);
                }
            }
            let Some(r) = self.recipe_for(unit.player) else {
                if unit.is_power_plant() || unit.is_builder() {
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
            } else if unit.is_power_plant() {
                buildings[0] += 1;
                construction_ticks += u64::from(r.plant_ticks);
                if unit.combat != r.plant {
                    return Err(Error::InvalidSnapshot);
                }
            } else if let Some((queued, remaining)) = unit.production() {
                buildings[1] += 1;
                construction_ticks += u64::from(r.factory_ticks);
                if unit.combat != r.factory {
                    return Err(Error::InvalidSnapshot);
                }
                if queued != 0 {
                    producing = true;
                    production_ticks += u64::from(r.vehicle_ticks - remaining);
                }
            } else if unit.combat != r.vehicle {
                return Err(Error::InvalidSnapshot);
            } else {
                production_ticks += u64::from(r.vehicle_ticks);
            }
        }
        if let Some(r) = self.recipe {
            // Progress includes the current queue head. Otherwise a timer
            // could finish before its vehicle can legally appear in a save.
            let first_queue = u64::from(r.plant_ticks) + u64::from(r.factory_ticks);
            if self.participants & 2 == 0
                || builders == 0 && deaths == 0
                || construction_ticks > self.tick
                || (producing || production_ticks != 0)
                    && first_queue + production_ticks > self.tick
            {
                return Err(Error::InvalidSnapshot);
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
        if lost > u64::from(deaths) {
            return Err(Error::InvalidSnapshot);
        }
        Ok(())
    }
}
