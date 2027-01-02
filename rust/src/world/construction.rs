//! The scenario controls which types of structures can be repeated.
//! A site reserves its footprint and one future ID until completion or builder loss.
use super::*;

/// Ground vehicle stats shared by the design catalog and the saved factory recipe.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct FactoryProfile {
    pub hp: u16,
    pub armor: u16,
    pub range_half_tiles: u16,
    /// Unmitigated damage across all rounds in a volley.
    pub damage: u16,
    pub rounds: u16,
    /// Nominal firing delay in simulation ticks.
    pub delay: u8,
    pub effect: &'static str,
}

impl FactoryProfile {
    pub(crate) fn from_combat(combat: Combat) -> Option<Self> {
        let weapon = combat.weapon?;
        let effect = match weapon.effect {
            Effect::Direct | Effect::Traced => "DIRECT",
            Effect::Beam(Beam::Electric) => "ELECTRIC",
            Effect::Beam(Beam::Thermal) => "HEAT",
            Effect::Ion(_) => "ION",
            Effect::PointRocket(_) => "ROCKET",
            Effect::Plasma | Effect::UfoPlasma => "PLASMA",
            Effect::AirPlasma | Effect::GuidedAir => return None,
        };
        Some(Self {
            hp: combat.max_hp,
            armor: u16::from(combat.armor),
            range_half_tiles: weapon.range.half_tiles(),
            damage: weapon.damage,
            rounds: weapon.rounds,
            delay: weapon.delay,
            effect,
        })
    }

    /// Nominal tile range before the firing tolerance is applied.
    pub fn range_text(&self) -> String {
        let tiles = self.range_half_tiles / 2;
        if self.range_half_tiles.is_multiple_of(2) {
            tiles.to_string()
        } else {
            format!("{tiles}.5")
        }
    }
}

/// Current allocations for one player in a builder skirmish.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct PowerGrid {
    pub reach: u16,
    /// Output of each enabled plant.
    pub capacity: u16,
    pub plants: Vec<PlantLoad>,
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct PlantLoad {
    pub id: UnitId,
    pub at: Pos,
    pub spare: u16,
    /// Powered consumers in allocation order.
    pub consumers: Vec<UnitId>,
}

impl PowerGrid {
    pub fn covers(&self, from: Pos, to: Pos) -> bool {
        checked_power_distance(from, to).is_some_and(|distance| distance <= self.reach)
    }

    /// Predict the source for one additional consumer after existing loads.
    pub fn supply_at(&self, at: Pos, demand: u16) -> Option<UnitId> {
        self.plants
            .iter()
            .filter(|plant| plant.spare >= demand && self.covers(plant.at, at))
            .min_by_key(|plant| (power_distance(plant.at, at), plant.id))
            .map(|plant| plant.id)
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Building {
    PowerPlant = 0,
    Factory = 1,
    Base = 2,
    Mine = 3,
    Refinery = 4,
    LandingZone = 5,
    Harbor = 6,
    Tower = 7,
}

impl Building {
    // Stable snapshot tags. Optional plans follow the five standard slots.
    pub(super) const WITH_PAD: [Self; 8] = [
        Self::PowerPlant,
        Self::Factory,
        Self::Base,
        Self::Mine,
        Self::Refinery,
        Self::LandingZone,
        Self::Harbor,
        Self::Tower,
    ];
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
            Self::LandingZone => 29,
            Self::Harbor => 7,
            Self::Tower => 0,
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(crate) struct Plan {
    pub footprint: Footprint,
    pub combat: Combat,
    pub price: u32,
    pub ticks: u16,
    pub demand: u16,
}

impl Plan {
    pub(crate) fn valid_tower(self) -> bool {
        self.demand == 0
            && self.footprint == Footprint::SINGLE
            && (1..=i32::MAX as u32).contains(&self.price)
            && self.ticks > 0
            && self.combat.valid_tower()
    }
}

impl Combat {
    pub(crate) fn valid_tower(self) -> bool {
        self.valid(false)
            && self.travel == Travel::Instant
            && self.valid_shared_gun()
            && matches!(
                self.weapon,
                Some(Weapon {
                    effect: Effect::Traced,
                    burst_hold: Some(0),
                    rounds: 1,
                    magazine: None,
                    harm: 2,
                    ..
                })
            )
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(crate) struct Product {
    pub combat: Combat,
    pub price: u32,
    pub ticks: u16,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(crate) struct Recipe {
    pub buildings: [Plan; Building::ALL.len()],
    pub vehicle: Product,
    pub carrier: Product,
    pub capacity: u16,
    pub reach: u16,
}

impl Recipe {
    // Bind the optional mission-only slot to its plan before indexing the
    // ledger. Never pass a decoded pad tag to the five-slot recipe.
    pub(super) fn plans(self, landing: Option<Plan>) -> impl Iterator<Item = (Building, Plan)> {
        Building::WITH_PAD
            .into_iter()
            .zip(self.buildings.into_iter().chain(landing))
    }

    pub(crate) fn plan(&self, kind: Building) -> Plan {
        *self
            .buildings
            .get(kind as usize)
            .expect("standard recipe kind")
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
    pub(super) building_orders: [u32; Building::WITH_PAD.len()],
    pub(super) sold: [u32; Building::WITH_PAD.len()],
    pub(super) production: [production::Ledger; 2],
    // A player starts with one builder and can lose at most one site.
    pub(super) cancelled: Option<Building>,
}

impl Unit {
    pub fn is_harbor(&self) -> bool {
        matches!(self.role, Role::Producer(Building::Harbor, ..))
    }

    pub fn building(&self) -> Option<Building> {
        match self.role {
            Role::Producer(kind, ..) | Role::Building(kind, _) => Some(kind),
            Role::Outpost { .. } | Role::Grid(..) => Some(Building::Base),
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
            Role::Builder { site, .. } => site.map(|(kind, at, left, _)| (kind, at, left)),
            _ => None,
        }
    }
}

mod funding;
#[cfg(test)]
mod switch_test;
#[cfg(test)]
mod wide_test;

impl Scenario {
    pub(super) fn accepts_builders(self, participants: u16) -> bool {
        match self {
            Self::Builders => matches!(participants, 3 | 7 | 15),
            // Count low bits directly so a full lobby never shifts by 16.
            Self::InstalledBuilders => {
                participants >= 3 && participants.trailing_ones() == participants.count_ones()
            }
            _ => false,
        }
    }
}

impl World {
    pub(crate) fn set_tower(&mut self, plan: Option<Plan>) -> Result<(), Error> {
        if self.scenario != Scenario::InstalledBuilders
            || self.tick != 0
            || self.tower.is_some()
            || plan.is_some_and(|p| !p.valid_tower())
        {
            return Err(Error::InvalidProfile);
        }
        self.tower = plan;
        Ok(())
    }

    /// Change the opening balance of a match that has not started.
    pub(crate) fn set_builder_funds(&mut self, credits: u32) -> Result<(), Error> {
        let index = BUILDER_FUNDS.iter().position(|&n| n == credits);
        let (Some(index), 0, Scenario::InstalledBuilders) = (index, self.tick, self.scenario)
        else {
            return Err(Error::InvalidProfile);
        };
        let before = self.starting_credits(0);
        let count = self.participants.count_ones() as usize;
        if self.credits[..count].iter().any(|&n| n != before) {
            return Err(Error::InvalidProfile);
        }
        self.funds = index as u8;
        self.credits[..count].fill(credits);
        Ok(())
    }

    /// The opening balance of an installed builder match.
    pub fn builder_funds(&self) -> Option<u32> {
        (self.scenario == Scenario::InstalledBuilders).then(|| self.starting_credits(0))
    }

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
            || !scenario.accepts_builders(self.participants)
            || self.units.len() != self.participants.count_ones() as usize
            || self.units().any(|u| {
                u.combat != Combat::STOCK
                    || u.hp != Combat::STOCK.max_hp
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

    pub(super) fn allow_landing(&mut self, plan: Plan) -> std::io::Result<()> {
        if self.tick != 0
            || self.scenario != Scenario::Skirmish
            || self.landing.is_some()
            || plan != SURFACE_PAD
        {
            return Err(crate::session::invalid("invalid landing zone setup"));
        }
        self.landing = Some(plan);
        Ok(())
    }

    pub(crate) fn allow_ed_pad(&mut self, plan: Plan) -> std::io::Result<()> {
        self.allow_landing(plan)
    }

    pub(super) fn supports_ed_pad(&self) -> bool {
        matches!(
            self.scenario,
            Scenario::Ed2
                | Scenario::Ed5
                | Scenario::Ed6
                | Scenario::Ed8
                | Scenario::Ed9
                | Scenario::Ed10
        )
    }

    pub(super) fn built_pad(&self) -> Option<UnitId> {
        self.landing?;
        self.units()
            .find(|u| u.player == Player(1) && u.building() == Some(Building::LandingZone))
            .map(Unit::id)
    }

    /// The live, player-built pad. ED4's supplied outpost stays separate.
    pub fn ed_pad(&self) -> Option<UnitId> {
        if !self.supports_ed_pad() {
            return None;
        }
        self.built_pad()
    }

    // Completed purchases and imported carriers consume IDs permanently.
    // Neither belongs in counts of scripted waves.
    pub(super) fn ed_paid_completions(&self) -> Result<u64, Error> {
        let mut n = self.accounts[1]
            .production
            .iter()
            .map(|ledger| u64::from(ledger.launched))
            .sum::<u64>();
        for kind in Building::WITH_PAD {
            n += u64::from(
                self.completed_buildings(Player(1), kind)
                    .ok_or(Error::InvalidSnapshot)?,
            );
        }
        Ok(n + u64::from(self.pad_unloaded()) + u64::from(self.courier_ledger().launched))
    }

    pub(super) fn order_slots(&self) -> impl Iterator<Item = Building> + Clone + use<> {
        Building::ALL
            .into_iter()
            .chain((self.landing.is_some() || self.ucs7()).then_some(Building::LandingZone))
            .chain(self.ucs7().then_some(Building::Harbor))
            .chain(self.tower.map(|_| Building::Tower))
    }

    pub(super) fn plan(&self, kind: Building) -> Option<Plan> {
        if kind == Building::Tower {
            return self.tower;
        }
        if kind == Building::Harbor {
            return Some(self.fleet.as_ref()?.harbor);
        }
        if kind == Building::LandingZone {
            return self
                .landing
                .filter(|_| self.conquest() || self.supports_ed_pad());
        }
        if let Some(t) = self.freight {
            return (kind == Building::Base).then_some(t.plan);
        }
        if let Some(kit) = self.kit {
            return kit.plan(kind);
        }
        if !self.training_unlocked(kind) {
            return None;
        }
        self.recipe.as_ref()?.buildings.get(kind as usize).copied()
    }

    pub fn construction_cost(&self, building: Building) -> Option<u32> {
        Some(self.plan(building)?.price)
    }

    pub fn construction_ticks(&self, building: Building) -> Option<u16> {
        Some(self.plan(building)?.ticks)
    }

    pub fn construction_demand(&self, kind: Building) -> Option<u16> {
        Some(self.plan(kind)?.demand)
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
            .checked_sub(u32::from(pending) + u32::from(account.cancelled == Some(kind)))?
            .checked_sub(
                self.training
                    .and_then(|s| s.abandoned.get(kind as usize).copied())
                    .unwrap_or(0),
            )
    }

    pub(crate) fn recipe_for(&self, player: Player) -> Option<&Recipe> {
        let owner = self.factory_owner_bit(player)?;
        self.original_recipe_for(owner).or(self.recipe.as_ref())
    }

    // The account totals include both designs. Recover the original orders
    // independently of which product is selected at the time of the save.
    pub(super) fn factory_ledgers(
        &self,
        player: Player,
        recipe: &Recipe,
    ) -> Result<[(Product, production::Ledger); 2], Error> {
        let slot = usize::from(player.0);
        let total = self
            .accounts
            .get(slot)
            .ok_or(Error::InvalidSnapshot)?
            .production[0];
        let Some(split) = &self.split else {
            return Ok([
                (recipe.vehicle, total),
                (recipe.vehicle, production::Ledger::default()),
            ]);
        };
        let alternate = *split.alternate.get(slot).ok_or(Error::InvalidSnapshot)?;
        let original = production::Ledger {
            paid: total
                .paid
                .checked_sub(alternate.paid)
                .ok_or(Error::InvalidSnapshot)?,
            launched: total
                .launched
                .checked_sub(alternate.launched)
                .ok_or(Error::InvalidSnapshot)?,
        };
        let selected = self.recipe.as_ref().ok_or(Error::InvalidSnapshot)?;
        Ok([
            (split.original.vehicle, original),
            (selected.vehicle, alternate),
        ])
    }

    pub(super) fn production_plan(&self, id: UnitId) -> Option<Product> {
        let unit = self.unit(id)?;
        if self.is_airfield(id) {
            return Some(self.placed_courier_design(id)?.product);
        }
        if unit.is_factory()
            && let Some(placed) = self.placed_product(unit.player)
        {
            return Some(placed.product);
        }
        if unit.is_harbor() {
            return Some(self.fleet.as_ref()?.boat);
        }
        if let Some(f) = &self.fleet
            && Some(id) == self.ucs7_airfield()
        {
            return Some(f.bomber);
        }
        if let Some(kit) = self.kit
            && unit.player == Player(1)
            && unit.is_factory()
        {
            return Some(kit.vehicle);
        }
        if (self.is_defense() || self.scenario == Scenario::Lc) && unit.player == Player(1) {
            return self.defender;
        }
        Some(
            self.recipe_for(unit.player)?
                .product(unit.building() == Some(Building::Base)),
        )
    }

    pub fn factory_profile(&self, viewer: Player, factory: UnitId) -> Option<FactoryProfile> {
        let unit = self.unit(factory)?;
        if unit.player != viewer
            || !unit.is_factory()
            || self.scenario != Scenario::InstalledBuilders && self.placed_products.is_none()
        {
            return None;
        }
        FactoryProfile::from_combat(self.production_plan(factory)?.combat)
    }

    pub fn vehicle_ticks(&self, producer: UnitId) -> u16 {
        if self.lc4_lz() == Some(producer) {
            return super::lc4::LC4_TICKS;
        }
        self.production_plan(producer)
            .map_or(BUILD_TICKS, |p| p.ticks)
    }

    pub fn vehicle_cost(&self, producer: UnitId) -> u32 {
        if self.lc4_lz() == Some(producer) {
            return super::lc4::LC4_COST;
        }
        self.production_plan(producer)
            .map_or(VEHICLE_COST, |p| p.price)
    }

    pub(super) fn switchable_building(&self, id: UnitId) -> Option<&Unit> {
        if self.placed_factory_demand(id).is_some()
            || self.generic_skirmish() && self.unit(id).is_some_and(Unit::is_supply_center)
        {
            return self.unit(id);
        }
        if !self.builder_skirmish() {
            return None;
        }
        self.unit(id).filter(|u| {
            matches!(u.role, Role::Building(kind, _) | Role::Producer(kind, ..)
                if Building::ALL.contains(&kind) || kind == Building::Tower && self.tower.is_some())
        })
    }

    /// Builder sites, deployed factories and supply centers have a switch.
    pub fn can_switch_power(&self, id: UnitId) -> bool {
        self.switchable_building(id).is_some()
    }

    /// The owner's setting survives a blackout. Use [`Self::powered`] to
    /// check whether the building actually receives power.
    pub fn power_enabled(&self, id: UnitId) -> bool {
        self.switchable_building(id).is_some_and(|u| !u.power_off)
    }

    pub(super) fn set_power(
        &mut self,
        player: Player,
        id: UnitId,
        enabled: bool,
    ) -> Result<(), Error> {
        let switchable = self.can_switch_power(id);
        let unit = self.units.get_mut(&id).ok_or(Error::UnknownUnit)?;
        if unit.player != player {
            return Err(Error::WrongOwner);
        }
        if !switchable {
            return Err(Error::WrongUnitType);
        }
        unit.power_off = !enabled;
        if !enabled {
            unit.check = None;
        }
        Ok(())
    }

    /// Bot takeover restores all placed factories in ID order.
    /// Builder skirmishes have at most one plant.
    /// Bring it back before planning any new load. Reconnecting a
    /// low-ID consumer without spare capacity could stall a paid factory.
    pub(crate) fn restore_power_orders(&self, player: Player) -> Vec<Command> {
        let mut sites: Vec<_> = self
            .units()
            .filter(|u| u.player == player && u.power_off)
            .collect();
        if sites.is_empty() {
            return Vec::new();
        }
        let on = |u: &Unit| Command::Power {
            unit: u.id,
            enabled: true,
        };
        if self.generic_skirmish() {
            return sites
                .into_iter()
                .filter(|u| self.placed_factory_demand(u.id).is_some())
                .map(on)
                .collect();
        }
        if let Some(plant) = sites.iter().find(|u| u.is_power_plant()) {
            return vec![on(plant)];
        }
        let mut spare = self.spare_power(player).unwrap_or(0);
        sites.sort_by_key(|u| (!u.production().is_some_and(|(n, _)| n > 0), u.id));
        sites
            .into_iter()
            .filter_map(|u| {
                spare = spare.checked_sub(self.power_demand(u)?)?;
                Some(on(u))
            })
            .collect()
    }

    pub fn powered(&self, id: UnitId) -> bool {
        if self.lc_outposts() {
            return false;
        }
        let Some(unit) = self.unit(id).filter(|u| u.building().is_some()) else {
            return false;
        };
        if self.lc() {
            return self.lc_power().0.contains(&id);
        }
        if self.placed_factory_demand(id).is_some() {
            return !unit.power_off
                && match self.placed_faction(unit.player) {
                    Some(1 | 2) => self.grid_power().contains(&id),
                    Some(3) => self.lc_grid_for(unit.player).0.contains(&id),
                    _ => false,
                };
        }
        if unit.grid_kind().is_some() {
            return self.grid_power().contains(&id);
        }
        if self.generic_skirmish() && unit.lc_kind().is_some() {
            return self.lc_grid_for(unit.player).0.contains(&id);
        }
        if unit.building() == Some(Building::Tower) {
            return !unit.power_off;
        }
        if unit.building() == Some(Building::LandingZone)
            || self.tutorial_ed3()
            || !self.has_account(unit.player)
        {
            return true;
        }
        let mut powered = false;
        self.power_grid(unit.player, |u, _, _| powered |= u.id == id);
        powered
    }

    // Every consumer competes for the same ED grid, including factories
    // and depots. Collect only the sites needed by the harvest tick.
    pub(super) fn powered_economy_sites(&self, player: Player) -> BTreeSet<UnitId> {
        let mut sites = BTreeSet::new();
        self.power_grid(player, |u, _, _| {
            if matches!(u.building(), Some(Building::Mine | Building::Refinery)) {
                sites.insert(u.id);
            }
        });
        sites
    }

    pub fn spare_power(&self, player: Player) -> Option<u16> {
        if self.lc_outposts() {
            return None;
        }
        if self.lc() {
            return (player == Player(1)).then(|| self.lc_power().1);
        }
        if self.generic_skirmish()
            && (self.placed_faction(player) == Some(3)
                || self
                    .units()
                    .any(|u| u.player == player && u.lc_kind().is_some()))
        {
            return Some(self.lc_grid_for(player).1);
        }
        self.has_account(player)
            .then(|| self.power_grid(player, |_, _, _| {}))
    }

    /// Only enabled plants belonging to this player supply buildings.
    /// An empty grid still describes the player's construction plans.
    pub fn builder_power(&self, player: Player) -> Option<PowerGrid> {
        if !self.builder_skirmish() {
            return None;
        }
        let recipe = self.recipe_for(player)?;
        let mut plants: Vec<_> = self
            .units()
            .filter(|u| u.player == player && !u.power_off && u.is_power_plant())
            .map(|u| PlantLoad {
                id: u.id,
                at: u.pos,
                spare: recipe.capacity,
                consumers: Vec::new(),
            })
            .collect();
        self.power_grid(player, |unit, source, spare| {
            if !unit.is_power_plant() {
                let load = plants
                    .iter_mut()
                    .find(|p| p.id == source)
                    .expect("enabled plant supplying this player");
                load.spare = spare;
                load.consumers.push(unit.id);
            }
        });
        Some(PowerGrid {
            reach: recipe.reach,
            capacity: recipe.capacity,
            plants,
        })
    }

    // EDBAB is a supplied outpost, not a buildable base. Both installed
    // openings check the power cost against the selected parameters.
    pub(crate) const DEPOT_DEMAND: u16 = 50;

    fn power_demand(&self, unit: &Unit) -> Option<u16> {
        if unit.is_outpost() {
            return self.is_supply_depot(unit.id).then_some(Self::DEPOT_DEMAND);
        }
        let building = unit.building()?;
        if building == Building::Tower {
            return Some(0);
        }
        // ED releases the mine's power allocation after the final pickup.
        if self.timed_ed_economy()
            && building == Building::Mine
            && !self.ed_mines.contains_key(&unit.id)
            && self.mine_deposit(unit.pos).is_none()
        {
            return Some(0);
        }
        // UCSBAB and UCSBFA both consume 50 in the campaign parameters.
        let kind = if self.ucs7() && building == Building::Base {
            Building::Factory
        } else {
            building
        };
        Some(self.plan(kind)?.demand)
    }

    // Consumers draw from the nearest plant with room in ascending unit ID order.
    // Visit each powered unit with its source and that plant's remaining supply.
    fn power_grid(&self, player: Player, mut visit: impl FnMut(&Unit, UnitId, u16)) -> u16 {
        let (capacity, reach) = if let Some(kit) = self.kit {
            (kit.capacity, kit.reach)
        } else if let Some(recipe) = self.recipe_for(player) {
            (recipe.capacity, recipe.reach)
        } else {
            return 0;
        };
        let enabled = || self.units().filter(|u| u.player == player && !u.power_off);
        let mut plants = enabled()
            .filter(|u| u.is_power_plant())
            .map(|u| (u, capacity));
        // The common single-plant grid needs no heap storage.
        let Some(mut first) = plants.next() else {
            return 0;
        };
        let mut others: Vec<_> = plants.collect();
        for unit in enabled().filter(|u| u.building() != Some(Building::Tower)) {
            let Some(demand) = self.power_demand(unit) else {
                continue;
            };
            if let Some((plant, spare)) = std::iter::once(&mut first)
                .chain(&mut others)
                .filter(|(plant, spare)| {
                    demand <= *spare && power_distance(plant.pos, unit.pos) <= reach
                })
                .min_by_key(|(plant, _)| (power_distance(plant.pos, unit.pos), plant.id))
            {
                *spare -= demand;
                visit(unit, plant.id, *spare);
            }
        }
        others
            .into_iter()
            .fold(first.1, |sum, (_, n)| sum.saturating_add(n))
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
        let plan = self.plan(building).ok_or(Error::InvalidProfile)?;
        if self.ucs6() {
            self.reserve_ucs6_space(plan.footprint.offsets().count())?;
        }
        let unit = self.units.get_mut(&id).ok_or(Error::UnknownUnit)?;
        let credits = &mut self.credits[usize::from(player.0)];
        *credits = credits
            .checked_sub(plan.price)
            .ok_or(Error::InsufficientCredits)?;
        self.accounts[usize::from(player.0)].building_orders[building as usize] += 1;
        unit.travel_progress = 0;
        unit.role = Role::Builder {
            order: Order::Idle,
            site: Some((building, at, plan.ticks, plan.footprint)),
        };
        Ok(())
    }

    /// Only unfinished sites in a construction skirmish can be withdrawn.
    /// The payment was made at placement, regardless of progress.
    pub fn construction_refund(&self, id: UnitId) -> Option<u32> {
        if !self.builder_skirmish() {
            return None;
        }
        let (kind, _, _) = self.unit(id)?.construction()?;
        self.construction_cost(kind)
    }

    pub(super) fn cancel_construction(&mut self, player: Player, id: UnitId) -> Result<(), Error> {
        let builder = self.unit(id).ok_or(Error::UnknownUnit)?;
        if builder.player != player {
            return Err(Error::WrongOwner);
        }
        if !self.builder_skirmish() || !builder.is_builder() {
            return Err(Error::WrongUnitType);
        }
        let (kind, _, _) = builder.construction().ok_or(Error::QueueEmpty)?;
        let refund = self.construction_cost(kind).ok_or(Error::InvalidSnapshot)?;
        let slot = usize::from(player.0);
        let balance = self.credits[slot]
            .checked_add(refund)
            .ok_or(Error::InvalidSnapshot)?;
        let paid = &mut self.accounts[slot].building_orders[kind as usize];
        let remaining = paid.checked_sub(1).ok_or(Error::InvalidSnapshot)?;
        // Construction reserves the footprint and a future ID through
        // the site itself. No ID has been issued and no building was lost.
        let unit = self.units.get_mut(&id).ok_or(Error::UnknownUnit)?;
        unit.role = Role::Builder {
            order: Order::Idle,
            site: None,
        };
        *paid = remaining;
        self.credits[slot] = balance;
        Ok(())
    }

    pub(super) fn tick_construction(&mut self) {
        if !self.tutorial_ed3() && self.recipe.is_none() && self.kit.is_none() {
            return;
        }
        let mut completed = Vec::new();
        for unit in self.units.values_mut() {
            if let Role::Builder { site, .. } = &mut unit.role
                && let Some((kind, at, left, footprint)) = site
            {
                *left -= 1;
                if *left == 0 {
                    completed.push((unit.player, *kind, *at, *footprint));
                    *site = None;
                }
            }
        }
        // Allocate IDs in ascending builder ID, independently of issue order.
        for (player, kind, at, footprint) in completed {
            let role = match kind {
                Building::Factory | Building::Base | Building::Harbor => {
                    Role::Producer(kind, Production::default(), footprint)
                }
                _ => Role::Building(kind, footprint),
            };
            let id = self.place(player, at, role).expect("reserved site and ID");
            self.apply_production_profile(id, self.plan(kind).expect("validated site").combat);
            if kind == Building::Tower {
                self.units.get_mut(&id).expect("new tower").air.weapon = AirWeapon::Shared;
            }
            if let Some(t) = &mut self.freight {
                t.built = self.tick;
            }
        }
    }

    pub(super) fn apply_production_profile(&mut self, id: UnitId, combat: Combat) {
        let floor = self.temperature_before_refresh(combat.max_temperature);
        self.equip_at(id, combat, floor);
    }

    pub(super) fn apply_profile(&mut self, id: UnitId, combat: Combat) {
        self.equip_at(id, combat, self.ambient_temperature(combat.max_temperature));
    }

    fn equip_at(&mut self, id: UnitId, combat: Combat, floor: u16) {
        let unit = self.units.get_mut(&id).expect("newly placed unit");
        unit.equip(combat, floor);
    }

    // Without a fixed mine, overestimate the builder's choices rather than
    // declaring a draw while a movable builder can reach another deposit.
    pub(super) fn possible_ore(&self, mine: Option<Pos>) -> u64 {
        self.ore_tiles(mine)
            .map(|at| u64::from(self.resources(at)))
            .sum()
    }

    fn ore_tiles(&self, mine: Option<Pos>) -> impl Iterator<Item = Pos> {
        let bounds = |center: Option<u16>, size: u16| match center {
            None => 0..size,
            Some(n) => {
                n.saturating_sub(harvest::MINE_REACH)..(n + harvest::MINE_REACH + 1).min(size)
            }
        };
        let xs = bounds(mine.map(|p| p.x), self.land.width());
        let ys = bounds(mine.map(|p| p.y), self.land.height());
        ys.flat_map(move |y| xs.clone().map(move |x| Pos { x, y }))
            .filter(|&at| self.standable(at))
    }

    pub(super) fn validate_construction(&self, deaths: u32) -> Result<(), Error> {
        if let Some(landing) = self.landing
            && !self.conquest()
            && (!self.supports_ed_pad() || self.recipe.is_none() || landing != SURFACE_PAD)
        {
            return Err(Error::InvalidSnapshot);
        }
        if self.tutorial_ed2() {
            return self.validate_salvage();
        }
        if self.tutorial_ed3() {
            return self.validate_freight();
        }
        if self.ed3() {
            return self.validate_ed3();
        }
        if self.lc6() {
            return self.validate_lc6();
        }
        if self.lc5() {
            return self.validate_lc5();
        }
        if self.lc4() {
            return self.validate_lc4();
        }
        if self.lc3() {
            return self.validate_lc3();
        }
        if self.lc() {
            return self.validate_lc(deaths);
        }
        if self
            .units()
            .any(|u| u.lc_kind().is_some() && !self.placed_lc_site(u))
        {
            return Err(Error::InvalidSnapshot);
        }
        if let Some(kit) = self.kit {
            return self.validate_conquest(kit);
        }
        if self.ed_campaign() {
            if self.ed4() {
                self.validate_opening()?;
            } else if self.ed5() {
                self.validate_ed5()?;
            } else if self.ed6() {
                self.validate_ed6()?;
            } else if self.ed7() {
                self.validate_ed7()?;
            } else if self.ed8() {
                self.validate_ed8()?;
            } else if self.ed9() {
                self.validate_ed9()?;
            } else if self.ed10() {
                self.validate_ed10()?;
            }
            if self.ed2() {
                self.validate_ed2_air()?;
            }
            if self.constructor_id.is_some_and(|id| {
                self.tick == 0
                    && !self.ed6()
                    && !self.ed7()
                    && !self.ed10()
                    && !self.ed8()
                    && (!(self.ed2() || self.ed4()) || self.last_id != id.get())
                    || !self.has_issued(id)
                    || self
                        .unit(id)
                        .is_some_and(|u| u.player != Player(1) || !u.is_builder())
            }) {
                return Err(Error::InvalidSnapshot);
            }
            if self.constructor_id.is_none()
                && (self.accounts[1].building_orders != [0; Building::WITH_PAD.len()]
                    || self.accounts[1].cancelled.is_some())
            {
                return Err(Error::InvalidSnapshot);
            }
        } else if self.tutorial_ucs() {
            self.validate_training()?;
        } else if self
            .units()
            .any(|u| u.is_outpost() && !self.placed_lc_site(u) && !self.placed_grid_site(u))
        {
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
        let mut buildings = [0u32; Building::WITH_PAD.len()];
        let mut construction_ticks = 0u64;
        let mut site_ticks = [0u64; Building::WITH_PAD.len()];
        let mut tower_sales = Vec::new();
        let mut preplaced = [0u32; Building::WITH_PAD.len()];
        let mut queues = [(0u32, 0u64); 2];
        let mut live_factory = [0u32; 2];
        let mut live_carriers = 0u32;
        let mut queued_couriers = 0u32;
        let mut live_couriers = 0u32;
        let shared_base = player == Player(1) && (self.ed7() || self.ed10());
        let recipe = self.recipe_for(player);
        let factory = recipe
            .map(|r| self.factory_ledgers(player, r))
            .transpose()?;
        for unit in self.units().filter(|u| u.player == player) {
            if let Some((queued, remaining)) = unit.production() {
                let base = unit.building() == Some(Building::Base);
                let courier = self.courier_queued(unit.id);
                if self.is_airfield(unit.id)
                    && (self.repeat_production(unit.id) || queued != 0 && !courier)
                {
                    return Err(Error::InvalidSnapshot);
                }
                let ticks = if courier {
                    if queued != 1 || self.repeat_production(unit.id) {
                        return Err(Error::InvalidSnapshot);
                    }
                    if shared_base && base {
                        queued_couriers += 1;
                        supply::COURIER_TICKS
                    } else {
                        self.placed_courier_design(unit.id)
                            .ok_or(Error::InvalidSnapshot)?
                            .product
                            .ticks
                    }
                } else {
                    self.vehicle_ticks(unit.id)
                };
                let elapsed = if shared_base && base {
                    self.courier_work_ticks()
                } else {
                    self.tick
                };
                if remaining > ticks || queued > 0 && u64::from(ticks - remaining) > elapsed {
                    return Err(Error::InvalidSnapshot);
                }
                if queued > 0 {
                    // Orders are paid separately but use the same production time.
                    let queue = &mut queues[usize::from(base)];
                    if !courier {
                        queue.0 += u32::from(queued);
                    }
                    queue.1 += u64::from(ticks - remaining);
                }
            }
            if self.ed_campaign() {
                if self.ed9() && unit.id.get() <= 336
                    || self.ed10() && (22..=580).contains(&unit.id.get())
                    || self
                        .demolition
                        .as_ref()
                        .is_some_and(|d| d.free_unit(unit.id))
                    || self.dam.as_ref().is_some_and(|d| d.free_unit(unit.id))
                    || self.rcc.as_ref().is_some_and(|d| d.free_unit(unit.id))
                {
                    continue;
                }
                if self
                    .finale
                    .as_ref()
                    .is_some_and(|f| f.shape(unit.id).is_some())
                    || self
                        .rcc
                        .as_ref()
                        .is_some_and(|d| d.shape(unit.id).is_some())
                    || self.opening.is_some_and(|s| s.shape(unit.id).is_some())
                    || self
                        .demolition
                        .as_ref()
                        .is_some_and(|d| d.shape(unit.id).is_some())
                    || self
                        .dam
                        .as_ref()
                        .is_some_and(|d| d.shape(unit.id).is_some())
                {
                    if !unit.is_outpost() {
                        preplaced[unit.building().ok_or(Error::InvalidSnapshot)? as usize] += 1;
                    }
                    continue;
                }
                // ED6 also has static human walls. Built facilities must
                // retain the producer and plan mask.
                if unit.is_outpost() {
                    if !(player == Player(0)
                        || self.ed5() && player == Player(2)
                        || self.ed6()
                        || self.ed7()
                        || self.ed8())
                        || unit.is_dormant()
                        || self.constructor_id.is_some_and(|id| unit.id >= id)
                    {
                        return Err(Error::InvalidSnapshot);
                    }
                    continue;
                }
                // All ED vehicles preceding the constructor were
                // deployed by the script. Only later ones cost credits.
                if player != Player(1) || self.constructor_id.is_none_or(|id| unit.id < id) {
                    let soldier = matches!(
                        unit.role,
                        Role::Vehicle {
                            kind: VehicleKind::Arena | VehicleKind::Profiled,
                            cargo: 0,
                            ..
                        }
                    ) && (unit.combat.weapon.is_some()
                        || (self.ed5() || self.ed6() || self.ed8()) && player != Player(1)
                        || (self.ed2() || self.ed4())
                            && player == Player(0)
                            && self.constructor_id.is_some_and(|id| unit.id < id));
                    if !soldier {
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
            if self.tutorial_ucs() && player == Player(0) {
                continue;
            }
            let Some(r) = recipe else {
                if unit.is_carrier()
                    || unit.is_builder() && self.shaft_builder() != Some(unit.id)
                    || unit.building().is_some()
                        && !unit.is_factory()
                        && !self.placed_tower(unit)
                        && !self.placed_lc_site(unit)
                        && !self.placed_grid_site(unit)
                {
                    return Err(Error::InvalidSnapshot);
                }
                continue;
            };
            if self.builder_skirmish()
                && (unit.is_builder() != (unit.id.get() <= self.participants.count_ones())
                    || unit.is_builder()
                        && (unit.combat != Combat::STOCK
                            || self.tick == 0 && unit.hp != Combat::STOCK.max_hp))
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
                    let total = self.plan(kind).ok_or(Error::InvalidSnapshot)?.ticks;
                    if unit.order() != Order::Idle || !(1..=total).contains(&remaining) {
                        return Err(Error::InvalidSnapshot);
                    }
                    let elapsed = u64::from(total - remaining);
                    construction_ticks += elapsed;
                    site_ticks[kind as usize] += elapsed;
                }
            } else if let Some(kind) = unit.building() {
                buildings[kind as usize] += 1;
                if let Some(left) = unit.sale_ticks() {
                    let elapsed = sell::SALE_TICKS
                        .checked_sub(left)
                        .ok_or(Error::InvalidSnapshot)?;
                    if kind == Building::Tower {
                        tower_sales.push(elapsed);
                    } else {
                        site_ticks[kind as usize] += u64::from(elapsed);
                    }
                }
                if unit.combat != self.plan(kind).ok_or(Error::InvalidSnapshot)?.combat {
                    return Err(Error::InvalidSnapshot);
                }
            } else if self.paid_courier(unit.id) {
                // Supply validation binds the helicopter profile and flight state.
                live_couriers += 1;
            } else if unit.is_carrier() {
                if unit.combat != r.carrier.combat {
                    return Err(Error::InvalidSnapshot);
                }
                live_carriers += 1;
            } else {
                let design = usize::from(self.alternate_vehicle(unit.id));
                let product = factory.as_ref().ok_or(Error::InvalidSnapshot)?[design].0;
                if unit.combat != product.combat || unit.cargo() != 0 {
                    return Err(Error::InvalidSnapshot);
                }
                live_factory[design] += 1;
            }
        }
        let Some(r) = recipe else { return Ok(0) };
        let account = &self.accounts[usize::from(player.0)];
        if builder && account.cancelled.is_some() {
            return Err(Error::InvalidSnapshot);
        }
        let mut lost = u64::from(
            !builder && (!(self.ed1() || self.ed5() || self.ed9()) || self.has_constructor()),
        );
        if let Some(s) = self.training {
            lost += u64::from(s.replaced);
        }
        let mut completed = [0; Building::WITH_PAD.len()];
        for (kind, plan) in r
            .plans(self.landing)
            .chain(self.tower.map(|p| (Building::Tower, p)))
        {
            let i = kind as usize;
            let count = self
                .completed_buildings(player, kind)
                .ok_or(Error::InvalidSnapshot)?;
            let supplied = match kind {
                Building::LandingZone | Building::Harbor | Building::Tower => 0,
                Building::Base if self.ed4() => 2,
                Building::PowerPlant if self.ed4() => 1,
                _ if self.ed8() => ed8::supplied(kind),
                _ if self.ed6() => ed6::Ed6::supplied(kind),
                _ if self.ed7() => ed7::supplied(kind),
                _ if self.ed10() => ed10::supplied(kind),
                _ => 0,
            };
            completed[i] = count.checked_add(supplied).ok_or(Error::InvalidSnapshot)?;
            // A replacement base can only be built after both original
            // bases fall. Never charge a new facility to a missing map ID.
            if buildings[i] > count
                || !self.can_repeat(kind) && (buildings[i] > 1 || preplaced[i] != 0 && count > 0)
            {
                return Err(Error::InvalidSnapshot);
            }
            buildings[i] += preplaced[i];
            let removed = completed[i]
                .checked_sub(buildings[i])
                .ok_or(Error::InvalidSnapshot)?;
            lost += u64::from(removed);
            let setup = u64::from(count) * u64::from(plan.ticks);
            construction_ticks += setup;
            if self.builder_skirmish() {
                let sold = account.sold[i];
                if sold > removed {
                    return Err(Error::InvalidSnapshot);
                }
                if kind == Building::Tower {
                    // Sales can overlap. Match the oldest sale to the
                    // earliest possible completion by our sole builder.
                    tower_sales.sort_unstable_by(|a, b| b.cmp(a));
                    let mut built = u64::from(sold) * u64::from(plan.ticks);
                    if sold > 0 && built + u64::from(sell::SALE_TICKS) > self.tick {
                        return Err(Error::InvalidSnapshot);
                    }
                    for &elapsed in &tower_sales {
                        built += u64::from(plan.ticks);
                        if built + u64::from(elapsed) > self.tick {
                            return Err(Error::InvalidSnapshot);
                        }
                    }
                    continue;
                }
                // Replacing an industrial building requires the prior
                // sale to finish before starting the next site.
                site_ticks[i] += setup + u64::from(sold) * u64::from(sell::SALE_TICKS);
                if site_ticks[i] > self.tick {
                    return Err(Error::InvalidSnapshot);
                }
            }
        }
        if construction_ticks > self.tick {
            return Err(Error::InvalidSnapshot);
        }
        let live = [live_factory.iter().sum(), live_carriers];
        for (i, kind) in [Building::Factory, Building::Base].into_iter().enumerate() {
            let ledger = account.production[i];
            let (queued, progress) = queues[i];
            let cancelled = ledger
                .paid
                .checked_sub(ledger.launched)
                .and_then(|n| n.checked_sub(queued))
                .ok_or(Error::InvalidSnapshot)?;
            // Sold producers consumed IDs but always had an empty queue.
            let destroyed = (completed[kind as usize] - buildings[kind as usize])
                .checked_sub(account.sold[kind as usize])
                .ok_or(Error::InvalidSnapshot)?;
            // Imported vehicles count toward surviving units and casualties,
            // but never consume a factory slot or a purchase.
            let supplied = if kind == Building::Base {
                self.imported_carriers()
            } else {
                0
            };
            let total = u64::from(ledger.launched) + u64::from(supplied);
            lost += total
                .checked_sub(u64::from(live[i]))
                .ok_or(Error::InvalidSnapshot)?;
            let ticks = r.product(kind == Building::Base).ticks;
            let setup = u128::from(r.plan(kind).ticks);
            if shared_base && kind == Building::Base {
                let courier = self.courier_ledger();
                let cancelled_couriers = courier
                    .paid
                    .checked_sub(courier.launched)
                    .and_then(|n| n.checked_sub(queued_couriers))
                    .ok_or(Error::InvalidSnapshot)?;
                lost += u64::from(
                    courier
                        .launched
                        .checked_sub(live_couriers)
                        .ok_or(Error::InvalidSnapshot)?,
                );
                let free = if self.ed7() {
                    ed7::supplied(kind)
                } else {
                    ed10::supplied(kind)
                };
                // Bases are replaced serially after the previous ones fall.
                let built = completed[kind as usize] - free;
                let elapsed = u128::from(self.courier_work_ticks())
                    .checked_sub(u128::from(built) * setup)
                    .ok_or(Error::InvalidSnapshot)?;
                if !base_queues_fit(destroyed, cancelled, cancelled_couriers)
                    || !base_work_fits(
                        free,
                        elapsed,
                        ticks,
                        ledger.launched,
                        courier.launched,
                        progress,
                    )
                {
                    return Err(Error::InvalidSnapshot);
                }
                continue;
            }
            if cancelled > destroyed.saturating_mul(u32::from(production::QUEUE_LIMIT)) {
                return Err(Error::InvalidSnapshot);
            }
            let launched_work = if kind == Building::Factory && self.split.is_some() {
                split_factory_work(
                    factory.ok_or(Error::InvalidSnapshot)?,
                    self.factory_choice(player).ok_or(Error::InvalidSnapshot)?,
                    live_factory,
                    queued,
                    destroyed,
                )?
            } else {
                u128::from(ledger.launched) * u128::from(ticks)
            };
            let work = launched_work + u128::from(progress);
            let now = u128::from(self.tick);
            if self.builder_skirmish() && work + u128::from(site_ticks[kind as usize]) > now {
                return Err(Error::InvalidSnapshot);
            }
            let capacity = if self.ed6() || self.ed7() || self.ed8() || self.ed10() {
                let free = u128::from(if self.ed7() {
                    ed7::supplied(kind)
                } else if self.ed10() {
                    ed10::supplied(kind)
                } else if self.ed8() {
                    ed8::supplied(kind)
                } else {
                    ed6::Ed6::supplied(kind)
                });
                let paid = u128::from(completed[kind as usize]) - free;
                (free + paid) * now - paid * (paid + 1) * setup / 2
            } else if self.ed4() || self.ed5() && kind == Building::Factory {
                // Free bases can work from tick zero. Paid factories can
                // start no earlier than setup, 2*setup, ..., count*setup.
                // Use wide arithmetic even for forged counts and dates.
                if kind == Building::Base {
                    now * 2
                } else {
                    let count = u128::from(completed[kind as usize]);
                    let power = if self.ed5() {
                        u128::from(r.plan(Building::PowerPlant).ticks)
                    } else {
                        0
                    };
                    (count * now - count * (count + 1) * setup / 2).saturating_sub(count * power)
                }
            } else {
                // In builder skirmishes a completed producer can have repeat
                // enabled while waiting for its first plant. Construction
                // finishes before the automatic purchase and countdown, so
                // that plant's completion tick can do one tick of work.
                let setup = setup + u128::from(r.plan(Building::PowerPlant).ticks);
                (now + u128::from(self.builder_skirmish())).saturating_sub(setup)
            };
            if ledger.paid != 0
                && (completed[kind as usize] == 0
                    || completed[Building::PowerPlant as usize] == 0
                    || work > capacity)
            {
                return Err(Error::InvalidSnapshot);
            }
        }
        Ok(lost)
    }
}

// A factory can switch only when empty. Each lost queue therefore belongs
// to one product, even if combining both would fit under the queue limit.
fn split_factory_work(
    products: [(Product, production::Ledger); 2],
    alternate: bool,
    live: [u32; 2],
    queued: u32,
    mut destroyed: u32,
) -> Result<u128, Error> {
    let mut work = 0;
    for (design, (product, ledger)) in products.into_iter().enumerate() {
        if live[design] > ledger.launched {
            return Err(Error::InvalidSnapshot);
        }
        let active = if design == usize::from(alternate) {
            queued
        } else {
            0
        };
        let cancelled = ledger
            .paid
            .checked_sub(ledger.launched)
            .and_then(|n| n.checked_sub(active))
            .ok_or(Error::InvalidSnapshot)?;
        destroyed = destroyed
            .checked_sub(cancelled.div_ceil(u32::from(production::QUEUE_LIMIT)))
            .ok_or(Error::InvalidSnapshot)?;
        work += u128::from(ledger.launched) * u128::from(product.ticks);
    }
    Ok(work)
}

// A lost base can cancel several haulers or a single courier. A single
// destruction must never explain missing orders on both ledgers.
fn base_queues_fit(destroyed: u32, haulers: u32, couriers: u32) -> bool {
    destroyed
        .checked_sub(couriers)
        .is_some_and(|n| haulers.div_ceil(u32::from(production::QUEUE_LIMIT)) <= n)
}

// Both products consume the same powered ticks. An individual order
// cannot be split across bases, even when the total work would fit.
fn base_work_fits(
    bases: u32,
    elapsed: u128,
    hauler_ticks: u16,
    haulers: u32,
    couriers: u32,
    progress: u64,
) -> bool {
    let bases = u128::from(bases);
    let haulers = u128::from(haulers);
    let couriers = u128::from(couriers);
    let hauler_ticks = u128::from(hauler_ticks);
    let courier_ticks = u128::from(supply::COURIER_TICKS);
    let max_haulers = elapsed / hauler_ticks;
    let max_couriers = elapsed / courier_ticks;
    if haulers > bases * max_haulers
        || couriers > bases * max_couriers
        || haulers * hauler_ticks + couriers * courier_ticks + u128::from(progress)
            > bases * elapsed
    {
        return false;
    }
    // Before a base could finish both products, each fleet must have
    // come from a disjoint set of bases. Empty fleets need no producers.
    elapsed >= hauler_ticks + courier_ticks
        || haulers.div_ceil(max_haulers.max(1)) + couriers.div_ceil(max_couriers.max(1)) <= bases
}

// Building power distance in src/building.cpp.
fn power_distance(a: Pos, b: Pos) -> u16 {
    checked_power_distance(a, b).expect("power distance fits on a map")
}

// UI queries can pass coordinates outside the bounded simulation map.
fn checked_power_distance(a: Pos, b: Pos) -> Option<u16> {
    let dx = a.x.abs_diff(b.x);
    let dy = a.y.abs_diff(b.y);
    dx.max(dy).checked_add(dx.min(dy) / 2)
}

// Both EDBLZ and UCSBLZ have this profile in the supported campaign data.
pub(super) const SURFACE_PAD: Plan = Plan {
    price: 500,
    ticks: 500,
    demand: 0,
    footprint: Footprint::SINGLE,
    combat: Combat {
        max_hp: 300,
        armor: 0,
        sight: 2,
        max_temperature: 10_000,
        electronics: None,
        shield: None,
        weapon: None,
        travel: Travel::Instant,
    },
};

#[cfg(test)]
mod tests {
    use super::*;

    const RED: Player = Player(0);
    const GOLD: Player = Player(2);

    #[test]
    fn factory_profile_keeps_the_ground_weapon_and_exact_range() {
        use crate::parameters::{Parameters, tests::ed_fixture};
        use crate::research::{Mode, Queue};

        let params = Parameters::parse(&ed_fixture()).unwrap();
        let queue = Queue::new(2, Mode::Skirmish).unwrap();
        let design = params.ground_design(&queue, "hull", "gun").unwrap();
        let profile = design.factory_profile();
        assert_eq!(
            profile,
            FactoryProfile {
                hp: 150,
                armor: 0,
                range_half_tiles: 10,
                damage: 18,
                rounds: 1,
                delay: 7,
                effect: "DIRECT",
            }
        );
        let mut combat = design.product.combat;
        for (half, expected) in [(1, "0.5"), (20, "10"), (21, "10.5"), (510, "255")] {
            combat.weapon.as_mut().unwrap().range = WeaponRange::from_half_tiles(half).unwrap();
            let profile = FactoryProfile::from_combat(combat).unwrap();
            assert_eq!(profile.range_text(), expected);
        }
        for effect in [Effect::AirPlasma, Effect::GuidedAir] {
            combat.weapon.as_mut().unwrap().effect = effect;
            assert_eq!(FactoryProfile::from_combat(combat), None);
        }
        combat.weapon = None;
        assert_eq!(FactoryProfile::from_combat(combat), None);
    }

    fn build(w: &mut World, player: Player, building: Building, x: u16, y: u16) {
        let unit = w
            .units()
            .find(|u| u.player == player && u.is_builder())
            .unwrap()
            .id();
        w.issue(
            player,
            Command::Construct {
                unit,
                building,
                at: Pos { x, y },
            },
        )
        .unwrap();
        w.step().unwrap();
        w.step().unwrap();
    }

    fn allied_miners(land: Land, price: u32) -> World {
        use Building::*;
        let mut w = World::new(land, 7);
        w.spawn(RED, Pos { x: 9, y: 4 }).unwrap();
        w.spawn(Player(1), Pos { x: 14, y: 14 }).unwrap();
        w.spawn(GOLD, Pos { x: 4, y: 4 }).unwrap();
        let mut r = crate::world::tests::builder_recipe();
        r.vehicle.price = price;
        w.set_builders(r).unwrap();
        w.set_teams(&[0, 1, 0]).unwrap();
        build(&mut w, RED, PowerPlant, 10, 4);
        build(&mut w, RED, Base, 8, 4);
        build(&mut w, RED, Factory, 9, 3);
        build(&mut w, GOLD, PowerPlant, 3, 4);
        build(&mut w, GOLD, Base, 5, 4);
        build(&mut w, GOLD, Mine, 5, 3);
        build(&mut w, GOLD, Refinery, 5, 5);
        w
    }

    #[test]
    fn repeat_can_work_on_the_tick_the_first_plant_completes() {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        w.spawn(RED, Pos { x: 4, y: 4 }).unwrap();
        w.spawn(Player(1), Pos { x: 12, y: 12 }).unwrap();
        w.set_builders(crate::world::tests::builder_recipe())
            .unwrap();
        build(&mut w, RED, Building::Base, 5, 4);
        let unit = w.unit_at(Pos { x: 5, y: 4 }).unwrap().id();
        w.issue(
            RED,
            Command::RepeatProduction {
                unit,
                enabled: true,
            },
        )
        .unwrap();
        build(&mut w, RED, Building::PowerPlant, 3, 4);
        assert_eq!(w.unit(unit).unwrap().production(), Some((1, 1)));
        let mut restored = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        let mut forged = restored.clone();
        let base = forged.units.get_mut(&unit).unwrap();
        let (_, queue) = base.producer_mut().unwrap();
        queue.remaining = 0;
        assert!(World::restore(forged.land().clone(), &forged.snapshot()).is_err());
        w.step().unwrap();
        restored.step().unwrap();
        assert_eq!(w.snapshot(), restored.snapshot());
        assert!(restored.units().any(Unit::is_carrier));
    }

    fn power(unit: UnitId, enabled: bool) -> Command {
        Command::Power { unit, enabled }
    }

    #[test]
    fn builder_power_reports_only_the_owners_enabled_sites() {
        use Building::*;
        let land = Land::flat(16, 16).unwrap();
        assert_eq!(World::new(land.clone(), 7).builder_power(RED), None);
        let mut w = allied_miners(land, 450);
        let saved = w.snapshot();
        let [plant, base, factory] = [PowerPlant, Base, Factory].map(|kind| {
            w.units()
                .find(|u| u.player == RED && u.building() == Some(kind))
                .unwrap()
                .id()
        });
        let grid = w.builder_power(RED).unwrap();
        assert_eq!((grid.reach, grid.capacity), (4, 80));
        assert_eq!(
            grid.plants,
            [PlantLoad {
                id: plant,
                at: Pos { x: 10, y: 4 },
                spare: 40,
                consumers: vec![base, factory],
            }]
        );
        assert!(w.builder_power(Player(1)).unwrap().plants.is_empty());
        assert_eq!(w.snapshot(), saved);
        w.issue(RED, power(base, false)).unwrap();
        let grid = w.builder_power(RED).unwrap();
        assert_eq!(grid.plants[0].consumers, [factory]);
        assert_eq!(grid.plants[0].spare, 50);
        w.issue(RED, power(plant, false)).unwrap();
        assert!(w.builder_power(RED).unwrap().plants.is_empty());
        assert!(!w.powered(factory));
        assert_eq!(w.builder_power(GOLD).unwrap().plants.len(), 1);
    }

    #[test]
    fn placement_predicts_nearest_available_supply_and_id_ties() {
        use Building::*;
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        w.spawn(RED, Pos { x: 4, y: 4 }).unwrap();
        w.spawn(Player(1), Pos { x: 12, y: 12 }).unwrap();
        let mut recipe = crate::world::tests::builder_recipe();
        recipe.capacity = 30;
        w.set_builders(recipe).unwrap();
        assert_eq!(w.builder_power(GOLD), None);
        assert_eq!(w.construction_demand(PowerPlant), Some(0));
        assert_eq!(w.construction_demand(Harbor), None);
        let demand = w.construction_demand(Factory).unwrap();
        let at = |x, y| Pos { x, y };
        build(&mut w, RED, PowerPlant, 3, 4);
        let first = w.unit_at(at(3, 4)).unwrap().id();
        // The normal builder limit is one plant. Exercise the shared
        // allocator with a second source without changing that limit.
        let second = w
            .place(RED, at(5, 4), Role::Building(PowerPlant, Footprint::SINGLE))
            .unwrap();
        let grid = w.builder_power(RED).unwrap();
        assert!(grid.covers(at(3, 4), at(6, 6)));
        assert!(!grid.covers(at(3, 4), at(6, 8)));
        assert_eq!(grid.supply_at(at(u16::MAX, u16::MAX), demand), None);
        assert_eq!(grid.supply_at(at(5, 3), demand), Some(second));
        assert_eq!(
            grid.supply_at(at(4, 3), w.construction_demand(Base).unwrap()),
            Some(first)
        );
        build(&mut w, RED, Base, 4, 3);
        assert_eq!(
            w.builder_power(RED).unwrap().supply_at(at(3, 3), demand),
            Some(second)
        );
        build(&mut w, RED, Factory, 3, 3);
        let grid = w.builder_power(RED).unwrap();
        assert_eq!(
            grid.plants[0].consumers,
            [w.unit_at(at(4, 3)).unwrap().id()]
        );
        assert_eq!(
            grid.plants[1].consumers,
            [w.unit_at(at(3, 3)).unwrap().id()]
        );
        assert_eq!(grid.plants[0].spare, 20);
        assert_eq!(grid.plants[1].spare, 0);
        assert_eq!(grid.supply_at(at(5, 3), demand), None);
    }

    #[test]
    fn bot_restarts_the_plant_without_displacing_a_paid_queue() {
        use Building::*;
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        w.spawn(RED, Pos { x: 4, y: 4 }).unwrap();
        w.spawn(Player(1), Pos { x: 12, y: 12 }).unwrap();
        let mut recipe = crate::world::tests::builder_recipe();
        recipe.capacity = 30;
        w.set_builders(recipe).unwrap();
        build(&mut w, RED, PowerPlant, 3, 4);
        build(&mut w, RED, Base, 5, 4);
        build(&mut w, RED, Factory, 4, 3);
        let [plant, base, factory] = [PowerPlant, Base, Factory]
            .map(|kind| w.units().find(|u| u.building() == Some(kind)).unwrap().id());
        w.issue(RED, power(base, false)).unwrap();
        w.issue(RED, Command::Produce { unit: factory }).unwrap();
        w.issue(RED, power(plant, false)).unwrap();
        w.issue(RED, Command::PauseProduction { paused: true })
            .unwrap();
        let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        for _ in 0..2 {
            let orders = crate::skirmish::bot(&w, RED);
            assert!(!orders.contains(&power(base, true)));
            for cmd in orders {
                w.issue(RED, cmd).unwrap();
            }
            assert!(w.powered(factory));
            w.step().unwrap();
        }
        assert_eq!(w.unit(factory).unwrap().production(), Some((0, 0)));
        assert!(!w.power_enabled(base));
    }

    #[test]
    fn switching_consumers_reallocates_capacity_in_id_order_and_keeps_paid_work() {
        use Building::*;
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        w.spawn(RED, Pos { x: 4, y: 4 }).unwrap();
        w.spawn(Player(1), Pos { x: 12, y: 12 }).unwrap();
        let mut recipe = crate::world::tests::builder_recipe();
        recipe.vehicle.price = 450;
        recipe.capacity = 40;
        w.set_builders(recipe).unwrap();
        for (kind, x, y) in [
            (PowerPlant, 3, 4),
            (Base, 5, 4),
            (Factory, 4, 3),
            (Mine, 5, 3),
            (Refinery, 5, 5),
        ] {
            build(&mut w, RED, kind, x, y);
        }
        let [plant, base, factory, mine, refinery] = [PowerPlant, Base, Factory, Mine, Refinery]
            .map(|kind| w.units().find(|u| u.building() == Some(kind)).unwrap().id());
        assert!(
            [plant, base, factory, mine, refinery]
                .into_iter()
                .all(|id| w.can_switch_power(id) && w.power_enabled(id))
        );
        // The first two consumers use 10 + 30. The mine and refinery
        // request 15 + 25 from the same plant.
        assert!(w.powered(base) && w.powered(factory));
        assert_eq!(w.spare_power(RED), Some(0));
        assert!(w.powered_economy_sites(RED).is_empty());
        let buy = Command::Produce { unit: factory };
        w.issue(RED, buy).unwrap();
        w.step().unwrap();
        let paid = w.credits(RED);
        w.issue(RED, power(factory, false)).unwrap();
        assert!(!w.power_enabled(factory) && !w.powered(factory));
        assert_eq!(w.issue(RED, buy), Err(Error::NoPower));
        assert_eq!(w.spare_power(RED), Some(15));
        assert_eq!(w.powered_economy_sites(RED), BTreeSet::from([mine]));
        w.issue(RED, power(base, false)).unwrap();
        assert_eq!(
            w.powered_economy_sites(RED),
            BTreeSet::from([mine, refinery])
        );
        w.step().unwrap();
        assert_eq!(w.unit(factory).unwrap().production(), Some((1, 1)));

        w.issue(RED, power(plant, false)).unwrap();
        w.issue(RED, power(factory, true)).unwrap();
        let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert!(!w.power_enabled(plant) && !w.powered(plant));
        assert!(!w.power_enabled(base));
        assert!(w.power_enabled(factory) && !w.powered(factory));
        assert!(w.powered_economy_sites(RED).is_empty());
        assert_eq!(w.spare_power(RED), Some(0));
        w.step().unwrap();
        assert_eq!(w.unit(factory).unwrap().production(), Some((1, 1)));
        w.issue(RED, power(plant, true)).unwrap();
        assert!(w.powered(plant) && w.powered(factory));
        assert_eq!(w.spare_power(RED), Some(10));
        assert!(w.powered_economy_sites(RED).is_empty());
        w.step().unwrap();
        assert_eq!(w.unit(factory).unwrap().production(), Some((0, 0)));
        assert_eq!(w.credits(RED), paid);
        assert!(
            w.units()
                .any(|u| u.player == RED && u.weapon_damage().is_some())
        );
    }

    #[test]
    fn disabled_ore_sites_keep_the_last_allied_vehicle_reachable() {
        let mut w = allied_miners(Land::flat(16, 16).unwrap().with_deposit(6, 3, 100), 2350);
        let [plant, base, mine, refinery] =
            [(10, 4), (5, 4), (5, 3), (5, 5)].map(|(x, y)| w.unit_at(Pos { x, y }).unwrap().id());
        w.issue(GOLD, Command::Produce { unit: base }).unwrap();
        w.step().unwrap();
        w.step().unwrap();
        let unit = w.units().find(|u| u.is_carrier()).unwrap().id();
        let at = w.unit(mine).unwrap().pos();
        w.issue(GOLD, Command::Harvest { unit, at }).unwrap();
        w.issue(GOLD, power(mine, false)).unwrap();
        w.issue(GOLD, power(refinery, false)).unwrap();
        assert_eq!(w.spare_power(GOLD), Some(70));
        assert_eq!(w.spare_power(RED), Some(40));
        w.issue(RED, power(plant, false)).unwrap();
        assert_eq!(w.spare_power(RED), Some(0));
        assert!(w.powered(base));
        w.step().unwrap();
        assert_eq!(w.unit(unit).unwrap().cargo(), 0);
        assert_eq!(w.potential_credits(RED), 2250);
        assert!(w.can_arm(RED));
        assert!(!w.finished());
        w.issue(GOLD, power(mine, true)).unwrap();
        w.step().unwrap();
        assert_eq!(w.unit(unit).unwrap().cargo(), 100);
        let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        w.step().unwrap();
        assert_eq!(w.unit(unit).unwrap().cargo(), 100);
        assert_eq!(w.income(GOLD), 0);
        w.issue(GOLD, power(refinery, true)).unwrap();
        w.step().unwrap();
        assert_eq!(w.income(GOLD), 100);
        assert_eq!(w.potential_credits(RED), 2350);
        assert!(!w.finished());
    }

    #[test]
    fn only_the_owner_can_switch_completed_builder_skirmish_buildings() {
        let mut arena = World::new(Land::flat(16, 16).unwrap(), 12);
        let factory = arena.spawn_factory(RED, Pos { x: 2, y: 2 }).unwrap();
        assert!(!arena.can_switch_power(factory) && !arena.power_enabled(factory));
        assert!(arena.powered(factory));
        assert_eq!(
            arena.issue(RED, power(factory, false)),
            Err(Error::WrongUnitType)
        );

        let mut w = allied_miners(Land::flat(16, 16).unwrap(), 1050);
        let unit = w.unit_at(Pos { x: 4, y: 4 }).unwrap().id();
        let base = w.unit_at(Pos { x: 5, y: 4 }).unwrap().id();
        w.issue(
            GOLD,
            Command::Construct {
                unit,
                building: Building::Factory,
                at: Pos { x: 4, y: 3 },
            },
        )
        .unwrap();
        w.step().unwrap();
        assert!(!w.can_switch_power(unit) && !w.power_enabled(unit));
        let before = w.snapshot();
        assert_eq!(w.issue(GOLD, power(unit, false)), Err(Error::WrongUnitType));
        assert_eq!(w.issue(RED, power(base, false)), Err(Error::WrongOwner));
        assert_eq!(
            w.issue(GOLD, power(UnitId::new(999).unwrap(), false)),
            Err(Error::UnknownUnit)
        );
        assert_eq!(w.snapshot(), before);
        w.issue(GOLD, power(base, false)).unwrap();
        let off = w.snapshot();
        w.issue(GOLD, power(base, false)).unwrap();
        assert_eq!(w.snapshot(), off);
        w.issue(GOLD, power(base, true)).unwrap();
        assert_eq!(w.snapshot(), before);
    }

    fn sell_spare_sites(w: &mut World) {
        let sites: Vec<_> = w
            .units()
            .filter_map(|u| {
                let kind = u.building()?;
                (u.player == GOLD || u.player == RED && kind == Building::Base)
                    .then_some((u.player, u.id))
            })
            .collect();
        assert_eq!(sites.len(), 5);
        for (player, unit) in sites {
            w.issue(
                player,
                Command::Sell {
                    unit,
                    enabled: true,
                },
            )
            .unwrap();
        }
        for _ in 0..sell::SALE_TICKS {
            assert!(!w.finished());
            w.step().unwrap();
        }
        World::restore(w.land().clone(), &w.snapshot()).unwrap();
    }

    #[test]
    fn pending_construction_can_pay_for_the_last_allied_vehicle() {
        // After the factory, supporting buildings and both bases, these
        // allies have 2300 credits plus 250 from selling five sites.
        let mut w = allied_miners(Land::flat(16, 16).unwrap(), 2550);
        let unit = w
            .units()
            .find(|u| u.player == GOLD && u.is_builder())
            .unwrap()
            .id();
        w.issue(
            GOLD,
            Command::Construct {
                unit,
                building: Building::Factory,
                at: Pos { x: 4, y: 3 },
            },
        )
        .unwrap();
        w.step().unwrap();
        assert_eq!(w.construction_refund(unit), Some(100));
        assert_eq!(w.potential_credits(RED), 2300);
        assert!(w.can_arm(RED));
        // GOLD cannot count both the free factory and its reimbursement.
        assert!(!w.can_arm(GOLD));
        let mut completed = w.clone();
        completed.step().unwrap();
        assert!(completed.finished());
        assert_eq!(completed.potential_credits(RED), 2200);
        let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert!(!w.finished());
        w.issue(GOLD, Command::CancelConstruction { unit }).unwrap();
        sell_spare_sites(&mut w);
        w.issue(
            GOLD,
            Command::Give {
                to: RED,
                amount: u32::MAX,
            },
        )
        .unwrap();
        let factory = w.unit_at(Pos { x: 9, y: 3 }).unwrap().id();
        w.issue(RED, Command::Produce { unit: factory }).unwrap();
        assert_eq!(w.credits(RED), 0);
        w.step().unwrap();
        w.step().unwrap();
        assert!(
            w.units()
                .any(|u| u.player == RED && u.weapon_damage().is_some())
        );
        World::restore(w.land().clone(), &w.snapshot()).unwrap();
    }

    #[test]
    fn ally_without_builder_or_factory_can_still_finance_the_last_vehicle() {
        let mut w = allied_miners(Land::flat(16, 16).unwrap().with_deposit(6, 3, 100), 2600);
        assert_eq!((w.credits(RED), w.credits(GOLD)), (1200, 1100));
        assert!(w.can_arm(RED));
        assert!(!w.can_arm(GOLD));
        w.units.retain(|_, u| u.player != GOLD || !u.is_builder());
        let base = w.unit_at(Pos { x: 5, y: 4 }).unwrap().id();
        w.issue(GOLD, Command::Produce { unit: base }).unwrap();
        let mut short = w.clone();
        short.land = Arc::new(short.land().clone().with_deposit(6, 3, 99));
        assert!(short.finished()); // Can't both refund the carrier and haul with it.
        assert!(!w.finished());
        w.step().unwrap();
        w.step().unwrap();
        let carrier = w.units().find(|u| u.is_carrier()).unwrap().id();
        w.issue(
            GOLD,
            Command::Harvest {
                unit: carrier,
                at: Pos { x: 5, y: 3 },
            },
        )
        .unwrap();
        w.step().unwrap();
        assert_eq!(w.unit(carrier).unwrap().cargo(), 100);
        let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert!(!w.finished());
        let mut lost = w.clone();
        lost.units.remove(&carrier);
        assert!(lost.finished());
        w.step().unwrap();
        sell_spare_sites(&mut w);
        w.issue(
            GOLD,
            Command::Give {
                to: RED,
                amount: u32::MAX,
            },
        )
        .unwrap();
        assert_eq!(w.credits(RED), 2600);
        let factory = w.unit_at(Pos { x: 9, y: 3 }).unwrap().id();
        w.issue(RED, Command::Produce { unit: factory }).unwrap();
        w.step().unwrap();
        w.step().unwrap();
        assert!(
            w.units()
                .any(|u| u.player == RED && u.weapon_damage().is_some())
        );
    }

    #[test]
    fn two_routes_pay_for_both_carriers_and_count_a_shared_deposit_once() {
        let land = Land::flat(16, 16)
            .unwrap()
            .with_deposit(3, 3, 100)
            .with_deposit(6, 3, 100)
            .with_deposit(12, 3, 100);
        let mut w = allied_miners(land, 2650);
        build(&mut w, RED, Building::Mine, 8, 3);
        build(&mut w, RED, Building::Refinery, 8, 5);
        // Seven spare sites pay 350. Together both routes can earn
        // 300 from the three deposits after spending 50 per carrier.
        assert_eq!(w.potential_credits(RED), 2100);
        assert!(w.can_arm(RED));
        w.land = Arc::new(w.land().clone().with_deposit(6, 3, 99));
        assert!(w.finished());
    }

    #[test]
    fn economy_sites_match_individual_power_checks_through_blackouts() {
        let mut w = ed7::tests::start().world().clone();
        let human = Player(1);
        w.land = Arc::new(w.land().clone().with_deposit(1, 3, 8));
        w.recipe.as_mut().unwrap().capacity = 45;
        let [a, b, factory, mine, other_mine, refinery, other_refinery] =
            [1, 2, 25, 54, 55, 61, 62].map(|n| UnitId::new(n).unwrap());
        let sites = [mine, other_mine, refinery, other_refinery];
        w.units
            .retain(|&id, _| [a, b, factory].contains(&id) || sites.contains(&id));
        let check = |w: &World, expected: &[UnitId], spare| {
            let powered = w.powered_economy_sites(human);
            assert_eq!(powered, expected.iter().copied().collect());
            assert_eq!(w.spare_power(human), Some(spare));
            for id in sites {
                assert_eq!(powered.contains(&id), w.powered(id));
            }
        };
        // The earlier factory draws 30. Each mine needs 15, leaving
        // room for only the first 25-unit refinery on the second plant.
        check(&w, &[mine, other_mine, refinery], 5);
        w.units.remove(&b);
        check(&w, &[mine], 0);
        w.units.remove(&a);
        check(&w, &[], 0);
    }

    #[test]
    fn depot_shares_power_with_earlier_consumers() {
        let mut w = ed7::tests::start().world().clone();
        let human = Player(1);
        let depot = w.supply_depots()[0];
        let ordinary = UnitId::new(66).unwrap();
        let plant = UnitId::new(1).unwrap();
        let factory = UnitId::new(25).unwrap();
        w.units
            .retain(|&id, _| [plant, factory, depot, ordinary].contains(&id));
        let recipe = w.recipe.as_mut().unwrap();
        recipe.capacity = 50;
        assert!(w.powered(factory));
        assert_eq!(w.spare_power(human), Some(20));
        assert!(!w.powered(depot));

        w.units.remove(&factory);
        assert!(w.powered(depot));
        assert_eq!(w.spare_power(human), Some(0));
        w.units.remove(&depot);
        assert!(!w.powered(ordinary));
        assert_eq!(w.spare_power(human), Some(50));
    }

    #[test]
    #[ignore = "set MOON_WD to installed WDFiles"]
    fn installed_depot_power_and_blackout() -> std::io::Result<()> {
        use crate::{archive::Archive, session::Session};

        let wd = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&wd))?;
        let params = data.parameters()?;
        let human = Player(1);
        for (slot, count, spare) in [(7, 1, 2800), (10, 2, 850)] {
            let (m, land) = data.mission(&format!("!ds_edmission{slot}"))?;
            let game = if slot == 7 {
                Session::ed7(land, &m, &params, &data, 12)?
            } else {
                Session::ed10(land, &m, &params, &data, 12)?
            };
            let mut w = game.world().clone();
            let depots = w.supply_depots();
            assert_eq!(depots.len(), count);
            assert_eq!(w.spare_power(human), Some(spare));
            for &id in &depots {
                assert!(w.powered(id), "ED{slot} depot {id:?}");
                let mut absent = w.clone();
                absent.units.remove(&id);
                assert_eq!(absent.spare_power(human), Some(spare + 50));
            }
            w.units.retain(|_, u| !u.is_power_plant());
            assert_eq!(w.spare_power(human), Some(0));
            for id in depots {
                assert!(w.unit(id).is_some());
                assert!(!w.powered(id));
            }
        }
        Ok(())
    }

    #[test]
    fn mixed_base_orders_share_work_and_losses() {
        assert!(base_work_fits(1, 1000, 700, 1, 1, 0));
        assert!(!base_work_fits(1, 999, 700, 1, 1, 0));
        assert!(!base_work_fits(1, 1000, 700, 1, 1, 1));
        assert!(!base_work_fits(4, 299, 700, 0, 1, 0));
        assert!(base_work_fits(4, 300, 700, 0, 4, 0));
        assert!(!base_work_fits(4, 800, 700, 4, 1, 0));
        assert!(base_work_fits(4, 800, 700, 3, 2, 0));
        assert!(base_queues_fit(2, 5, 1));
        assert!(!base_queues_fit(1, 1, 1));
        assert!(!base_queues_fit(2, 6, 1));
        assert!(!base_queues_fit(1, 0, u32::MAX));
    }
}

#[cfg(test)]
mod relocation_tests;

#[cfg(test)]
mod relocation_interchange;
