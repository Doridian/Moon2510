//! Each participating builder can maintain one building of each supported kind.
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
                    && plan.combat.travel == Travel::Instant
                    && prices.contains(&plan.price)
                    && plan.ticks > 0
                    && plan.demand <= self.capacity
                    && (plan.demand == 0) == (kind == Building::PowerPlant)
            })
    }
}

#[derive(Clone, Copy, Debug, Default)]
pub(super) struct Account {
    pub(super) building_orders: [u32; Building::ALL.len()],
    pub(super) production: [production::Ledger; 2],
    // A player starts with one builder and can lose at most one site.
    pub(super) cancelled: Option<Building>,
}

const STOCK: Combat = Combat {
    max_hp: VEHICLE_HP,
    armor: 0,
    sight: 2,
    travel: Travel::Instant,
    shield: None,
    weapon: None,
};

impl Unit {
    pub fn building(&self) -> Option<Building> {
        match self.role {
            Role::Producer(kind, _) | Role::Building(kind) => Some(kind),
            Role::Outpost { .. } => Some(Building::Base),
            Role::Lc(site, _) => Some(match site.kind {
                33 => Building::Factory,
                2 => Building::PowerPlant,
                31 => Building::Mine,
                _ => Building::Base,
            }),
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
    pub(crate) fn set_installed_builders(&mut self, recipe: Recipe) -> Result<(), Error> {
        self.start_builders(recipe, Scenario::InstalledBuilders)
    }

    /// Convert the complete, contiguous initial deployment in one operation.
    pub(crate) fn set_builders(&mut self, recipe: Recipe) -> Result<(), Error> {
        self.start_builders(recipe, Scenario::Builders)
    }

    fn start_builders(&mut self, recipe: Recipe, scenario: Scenario) -> Result<(), Error> {
        if self.tick != 0
            || self.scenario != Scenario::Skirmish
            || self.recipe.is_some()
            || !recipe.valid()
            || !matches!(self.participants, 3 | 7 | 15)
            || self.units.len() != self.participants.count_ones() as usize
            || self.units().any(|u| {
                u.combat != STOCK
                    || u.hp != STOCK.max_hp
                    || !matches!(
                        u.role,
                        Role::Vehicle {
                            order: Order::Idle,
                            ..
                        }
                    )
            })
        {
            return Err(Error::InvalidProfile);
        }
        self.scenario = scenario;
        self.recipe = Some(recipe);
        let count = self.units.len();
        let credits = self.starting_credits(0);
        self.credits[..count].fill(credits);
        for unit in self.units.values_mut() {
            unit.role = Role::Builder {
                order: Order::Idle,
                site: None,
            };
        }
        Ok(())
    }

    pub(crate) fn set_construction(
        &mut self,
        builder: UnitId,
        recipe: Recipe,
    ) -> Result<(), Error> {
        if self.tick != 0
            || self.is_ucs()
            || self.participants != 3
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

    fn plan(&self, kind: Building) -> Option<Plan> {
        if let Some(kit) = self.kit {
            return kit.plan(kind);
        }
        Some(self.recipe.as_ref()?.plan(kind))
    }

    pub fn construction_cost(&self, building: Building) -> Option<u32> {
        Some(self.plan(building)?.price)
    }

    pub fn construction_ticks(&self, building: Building) -> Option<u16> {
        Some(self.plan(building)?.ticks)
    }

    // ED lesson validation is always relative to the human player.
    pub(crate) fn ordered_building(&self, kind: Building) -> bool {
        self.completed_buildings(Player(1), kind)
            .is_some_and(|n| n > 0)
    }

    pub(crate) fn completed_buildings(&self, player: Player, kind: Building) -> Option<u32> {
        let account = self.accounts.get(usize::from(player.0))?;
        let pending = self.units().any(|u| {
            u.player == player
                && u.construction()
                    .is_some_and(|(building, _, _)| building == kind)
        });
        account.building_orders[kind as usize]
            .checked_sub(u32::from(pending) + u32::from(account.cancelled == Some(kind)))
    }

    pub(crate) fn recipe_for(&self, player: Player) -> Option<&Recipe> {
        self.recipe.as_ref().filter(|_| {
            if self.builder_skirmish() {
                player.bit().is_ok_and(|bit| self.participants & bit != 0)
            } else {
                player == Player(1)
            }
        })
    }

    pub(super) fn production_plan(&self, id: UnitId) -> Option<Product> {
        let unit = self.unit(id)?;
        if let Some(kit) = self.kit
            && unit.player == Player(1)
            && unit.is_factory()
        {
            return Some(kit.vehicle);
        }
        if (self.is_defense() || self.lc()) && unit.player == Player(1) {
            return self.defender;
        }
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
        if self.lc() {
            return self.lc_power().0.contains(&id);
        }
        !self.has_account(unit.player) || self.power_grid(unit.player, Some(id)).0
    }

    pub fn spare_power(&self, player: Player) -> Option<u16> {
        if self.lc() {
            return (player == Player(1)).then(|| self.lc_power().1);
        }
        self.has_account(player)
            .then(|| self.power_grid(player, None).1)
    }

    // A single plant supplies in-range consumers in ascending unit ID order.
    // Return whether the requested building has power and the remaining supply.
    fn power_grid(&self, player: Player, query: Option<UnitId>) -> (bool, u16) {
        let Some(plant) = self
            .units()
            .find(|u| u.player == player && u.is_power_plant())
        else {
            return (false, 0);
        };
        let (mut spare, reach) = if let Some(kit) = self.kit {
            (kit.capacity, kit.reach)
        } else if let Some(recipe) = self.recipe_for(player) {
            (recipe.capacity, recipe.reach)
        } else {
            return (false, 0);
        };
        let mut powered = false;
        for unit in self.units().filter(|u| u.player == player) {
            let Some(building) = unit.building() else {
                continue;
            };
            let Some(Plan { demand, .. }) = self.plan(building) else {
                continue;
            };
            if power_distance(plant.pos, unit.pos) <= reach && demand <= spare {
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
        if !builder.is_builder()
            || !self.has_account(builder.player)
            || self.plan(building).is_none()
        {
            return Err(Error::WrongUnitType);
        }
        if builder.pos.distance(at) != 1 || !self.standable(at) {
            return Err(Error::Blocked);
        }
        if self.units().any(|u| {
            u.occupies(at)
                || u.id != builder.id && u.construction().is_some_and(|(_, site, _)| site == at)
        }) {
            return Err(Error::Occupied);
        }
        if !(self.conquest() && building == Building::Factory)
            && self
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
        self.accounts[usize::from(player.0)].building_orders[building as usize] += 1;
        unit.travel_progress = 0;
        unit.role = Role::Builder {
            order: Order::Idle,
            site: Some((building, at, ticks)),
        };
        Ok(())
    }

    pub(super) fn tick_construction(&mut self) {
        if self.recipe.is_none() && self.kit.is_none() {
            return;
        }
        let mut completed = Vec::new();
        for unit in self.units.values_mut() {
            if let Role::Builder { site, .. } = &mut unit.role
                && let Some((kind, at, left)) = site
            {
                *left -= 1;
                if *left == 0 {
                    completed.push((unit.player, *kind, *at));
                    *site = None;
                }
            }
        }
        // Allocate IDs in ascending builder ID, independently of issue order.
        for (player, kind, at) in completed {
            let role = match kind {
                Building::Factory | Building::Base => Role::Producer(kind, Production::default()),
                _ => Role::Building(kind),
            };
            let id = self.place(player, at, role).expect("reserved site and ID");
            self.apply_profile(id, self.plan(kind).expect("validated site").combat);
        }
    }

    pub(super) fn apply_profile(&mut self, id: UnitId, combat: Combat) {
        let unit = self.units.get_mut(&id).expect("newly placed unit");
        unit.equip(combat);
    }

    // Without armed vehicles, a builder or carrier alone cannot win.
    // Count paid sites and queues, and allow future earnings if the player
    // can afford a working transport route. Never assume future casualties
    // will unblock a door or reconnect a stranded factory.
    pub(super) fn can_arm(&self, player: Player) -> bool {
        use Building::*;
        let Some(r) = self.recipe_for(player) else {
            return false;
        };
        let mut positions = [None; Building::ALL.len()];
        let mut builder = false;
        let mut carrier = false;
        let mut cargo = 0u64;
        let mut queued = false;
        for u in self.units().filter(|u| u.player == player) {
            builder |= u.is_builder();
            carrier |= u.is_carrier();
            cargo += u64::from(u.cargo());
            if let Some((kind, at, _)) = u.construction() {
                positions[kind as usize] = Some(at);
            }
            if let Some(kind) = u.building() {
                positions[kind as usize] = Some(u.pos);
                if u.production().is_some_and(|(q, _)| q != 0) {
                    queued |= kind == Factory;
                    carrier |= kind == Base;
                }
            }
        }
        let at = |kind: Building| positions[kind as usize];
        let missing = |kind: Building| {
            if at(kind).is_none() {
                u64::from(r.plan(kind).price)
            } else {
                0
            }
        };
        let reachable = |kind: Building| match (at(PowerPlant), at(kind)) {
            (Some(source), Some(dest)) => power_distance(source, dest) <= r.reach,
            _ => builder,
        };
        if !reachable(Factory) {
            return false;
        }
        if let Some(pos) = at(Factory)
            && !path::DIRECTIONS.into_iter().any(|(dx, dy)| {
                let (Some(x), Some(y)) =
                    (pos.x.checked_add_signed(dx), pos.y.checked_add_signed(dy))
                else {
                    return false;
                };
                let exit = Pos { x, y };
                self.standable(exit)
                    && !self
                        .units()
                        .any(|u| u.occupies(exit) && u.building().is_some())
            })
        {
            return false;
        }
        let needed = missing(Factory)
            + if queued {
                0
            } else {
                u64::from(r.vehicle.price)
            };
        let Some(funds) = u64::from(self.credits(player)).checked_sub(missing(PowerPlant)) else {
            return false;
        };
        if funds >= needed {
            return true;
        }
        if !reachable(Refinery) || !carrier && !reachable(Base) || at(Mine).is_none() && !builder {
            return false;
        }
        let transport = missing(Mine)
            + missing(Refinery)
            + if carrier {
                0
            } else {
                missing(Base) + u64::from(r.carrier.price)
            };
        if transport > funds {
            return false;
        }
        let available = funds - transport + cargo;
        available >= needed || reachable(Mine) && available + self.possible_ore(at(Mine)) >= needed
    }

    // Without a fixed mine, overestimate the builder's choices rather than
    // declaring a draw while a movable builder can reach another deposit.
    fn possible_ore(&self, mine: Option<Pos>) -> u64 {
        let bounds = |center: Option<u16>, size: u16| match center {
            None => 0..size,
            Some(n) => {
                n.saturating_sub(harvest::MINE_REACH)..(n + harvest::MINE_REACH + 1).min(size)
            }
        };
        let xs = bounds(mine.map(|p| p.x), self.land.width());
        let ys = bounds(mine.map(|p| p.y), self.land.height());
        ys.flat_map(|y| xs.clone().map(move |x| Pos { x, y }))
            .filter(|&at| self.standable(at))
            .map(|at| u64::from(self.resources(at)))
            .sum()
    }

    pub(super) fn validate_construction(&self, deaths: u32) -> Result<(), Error> {
        if self.lc() {
            return self.validate_lc(deaths);
        }
        if self.units().any(|u| u.lc_kind().is_some()) {
            return Err(Error::InvalidSnapshot);
        }
        if let Some(kit) = self.kit {
            return self.validate_conquest(kit);
        }
        if self.ed_campaign() {
            if self.ed2() && !self.has_constructor() {
                return Err(Error::InvalidSnapshot);
            }
            if self.constructor_id.is_some_and(|id| {
                self.tick == 0 && (!self.ed2() || self.last_id != id.get())
                    || !self.has_issued(id)
                    || self
                        .unit(id)
                        .is_some_and(|u| u.player != Player(1) || !u.is_builder())
            }) {
                return Err(Error::InvalidSnapshot);
            }
            if self.constructor_id.is_none()
                && (self.accounts[1].building_orders != [0; 5]
                    || self.accounts[1].cancelled.is_some())
            {
                return Err(Error::InvalidSnapshot);
            }
        } else if self.units().any(Unit::is_outpost) {
            return Err(Error::InvalidSnapshot);
        }
        let mut lost = 0u64;
        for player in self.players() {
            lost += self.validate_player(player)?;
        }
        if lost > u64::from(deaths) || self.builder_skirmish() && lost != u64::from(deaths) {
            return Err(Error::InvalidSnapshot);
        }
        Ok(())
    }

    fn validate_player(&self, player: Player) -> Result<u64, Error> {
        let mut builder = false;
        let mut buildings = [0u32; Building::ALL.len()];
        let mut construction_ticks = 0u64;
        let mut queues = [(0, 0); 2];
        let mut live = [0u32; 2];
        let recipe = self.recipe_for(player);
        for unit in self.units().filter(|u| u.player == player) {
            if let Some((queued, remaining)) = unit.production() {
                let ticks = self.vehicle_ticks(unit.id);
                if remaining > ticks || queued > 0 && u64::from(ticks - remaining) > self.tick {
                    return Err(Error::InvalidSnapshot);
                }
            }
            if self.ed_campaign() {
                // All ED vehicles preceding the constructor were
                // deployed by the script. Only later ones cost credits.
                if player == Player(0) || self.constructor_id.is_none_or(|id| unit.id < id) {
                    let soldier = matches!(
                        unit.role,
                        Role::Vehicle {
                            carrier: false,
                            cargo: 0,
                            ..
                        }
                    ) && (unit.combat.weapon.is_some()
                        || self.ed2()
                            && player == Player(0)
                            && self.constructor_id.is_some_and(|id| unit.id < id));
                    if !(soldier || player == Player(0) && unit.is_outpost() && !unit.is_dormant())
                    {
                        return Err(Error::InvalidSnapshot);
                    }
                    continue;
                }
                if unit.is_builder() != (self.constructor_id == Some(unit.id))
                    || self.ed1()
                        && unit.is_builder()
                        && self
                            .reinforcements
                            .is_none_or(|p| !unit.matches_combat(p[2]))
                {
                    return Err(Error::InvalidSnapshot);
                }
            }
            let Some(r) = recipe else {
                if unit.is_carrier()
                    || unit.is_builder()
                    || unit.building().is_some() && !unit.is_factory()
                {
                    return Err(Error::InvalidSnapshot);
                }
                continue;
            };
            if self.builder_skirmish()
                && (unit.is_builder() != (unit.id.get() <= self.participants.count_ones())
                    || unit.is_builder()
                        && (unit.combat != STOCK || self.tick == 0 && unit.hp != STOCK.max_hp))
            {
                return Err(Error::InvalidSnapshot);
            }
            if unit.is_builder() {
                if builder {
                    return Err(Error::InvalidSnapshot);
                }
                builder = true;
                if let Some((kind, at, remaining)) = unit.construction() {
                    self.check_site(unit, kind, at)
                        .map_err(|_| Error::InvalidSnapshot)?;
                    let total = r.plan(kind).ticks;
                    if unit.order() != Order::Idle || !(1..=total).contains(&remaining) {
                        return Err(Error::InvalidSnapshot);
                    }
                    construction_ticks += u64::from(total - remaining);
                }
            } else if let Some(kind) = unit.building() {
                buildings[kind as usize] += 1;
                if unit.combat != r.plan(kind).combat {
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
        let Some(r) = recipe else { return Ok(0) };
        let account = &self.accounts[usize::from(player.0)];
        if builder && account.cancelled.is_some() {
            return Err(Error::InvalidSnapshot);
        }
        let mut lost = u64::from(!builder && (!self.ed1() || self.has_constructor()));
        let mut completed = [0; Building::ALL.len()];
        for kind in Building::ALL {
            let i = kind as usize;
            let count = self
                .completed_buildings(player, kind)
                .ok_or(Error::InvalidSnapshot)?;
            if buildings[i] > 1 || buildings[i] > count {
                return Err(Error::InvalidSnapshot);
            }
            lost += u64::from(count - buildings[i]);
            construction_ticks += u64::from(count) * u64::from(r.plan(kind).ticks);
            completed[i] = count;
        }
        if construction_ticks > self.tick {
            return Err(Error::InvalidSnapshot);
        }
        for (i, kind) in [Building::Factory, Building::Base].into_iter().enumerate() {
            let ledger = account.production[i];
            let (queued, remaining) = queues[i];
            let cancelled = ledger
                .paid
                .checked_sub(ledger.launched)
                .and_then(|n| n.checked_sub(u32::from(queued)))
                .ok_or(Error::InvalidSnapshot)?;
            let destroyed = completed[kind as usize] - buildings[kind as usize];
            if ledger.launched < live[i]
                || cancelled > destroyed.saturating_mul(u32::from(production::QUEUE_LIMIT))
            {
                return Err(Error::InvalidSnapshot);
            }
            lost += u64::from(ledger.launched - live[i]);
            let ticks = r.product(kind == Building::Base).ticks;
            let progress = if queued > 0 { ticks - remaining } else { 0 };
            let earliest = u64::from(r.plan(Building::PowerPlant).ticks)
                + u64::from(r.plan(kind).ticks)
                + u64::from(ledger.launched) * u64::from(ticks)
                + u64::from(progress);
            if ledger.paid != 0
                && (completed[kind as usize] == 0
                    || completed[Building::PowerPlant as usize] == 0
                    || earliest > self.tick)
            {
                return Err(Error::InvalidSnapshot);
            }
        }
        Ok(lost)
    }
}

// Building power distance in src/building.cpp.
fn power_distance(a: Pos, b: Pos) -> u16 {
    let dx = a.x.abs_diff(b.x);
    let dy = a.y.abs_diff(b.y);
    dx.max(dy) + dx.min(dy) / 2
}
