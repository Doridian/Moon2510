//! Ground skirmishes. Commands take effect in the order committed by the host.
//! Each tick moves vehicles, resolves one simultaneous volley, removes casualties,
//! then transfers ore and finishes vehicles due from surviving factories.

mod ammo;
mod belt;
use belt::Belt;
#[cfg(test)]
mod island_tests;
mod islands;
pub(crate) use ammo::Magazine;
mod conquest;
pub(crate) use conquest::ConquestKit;
mod construction;
mod grid;
pub use grid::GridKind;
pub(crate) use grid::GridSite;
#[cfg(test)]
mod tower_test;
pub use construction::{Building, FactoryProfile, PlantLoad, PowerGrid};
pub(crate) use construction::{Plan, Product, Recipe};
mod defense;
mod defense_air;
mod delivery;
mod design;
mod placed;
mod public_supply;
#[cfg(test)]
pub(crate) use design::tests::{builder_params, split_builder_opening, wide_split_opening};
pub(crate) use placed::PlacedProduct;
use placed::PlacedProducts;
pub(crate) use public_supply::CourierDesign;
#[cfg(test)]
mod destruction_tests;
mod economy;
mod electronics;
mod projectile;
pub use projectile::{ProjectileImpact, ProjectileKind, ProjectilePoint, ProjectileSegment};
mod teams;
mod thermal;
pub(crate) use electronics::Electronics;
mod ed1;
mod ed10;
mod ed2;
mod ed3;
mod ed4;
mod ed5;
mod ed6;
mod ed7;
mod ed8;
mod ed9;
mod passage;
#[cfg(test)]
mod promotion_tests;
mod salvage;
mod self_repair;
mod supply;
mod veterancy;
pub(crate) use ed3::Ed3Kit;
pub(crate) use supply::{COURIER_PRICE, COURIER_TICKS};
mod air;
use air::AirDefense;
pub(crate) use air::AirWeapon;
mod flight;
use flight::Flight;
pub use flight::FlightPhase;
mod firing;
use firing::FireCheck;
mod air_roster;
mod harvest;
mod lc;
mod lc10;
mod lc3;
mod lc4;
mod lc5;
mod lc6;
mod lc7;
mod lc8;
mod lc9;
pub(crate) use lc::LcSite;
pub(crate) use lc7::OrbitPlan;
pub use lc7::Orbital;
pub(crate) use lc9::Golan;
pub(crate) use lc10::Relief;
mod outpost;
mod path;
mod planning;
pub use path::RoutePreview;
pub use planning::OrderPreview;
mod range;
pub(crate) use range::WeaponRange;
mod production;
mod quake;
mod relay;
mod report;
mod route;
pub use report::SkirmishResult;
pub use route::MAX_WAYPOINTS;
use route::Route;
mod scout;
mod sell;
#[cfg(test)]
mod sell_draw_tests;
mod shaft;
mod shield;
pub(crate) use shield::Shield;
mod screen;
#[cfg(test)]
mod screen_test;
mod siege;
mod sites;
#[cfg(test)]
mod slope_test;
mod snapshot;
mod tile_travel;
#[cfg(test)]
mod tile_travel_test;
pub use tile_travel::{TileTerrain, TileTravel};
mod travel;
pub(crate) use travel::{Domain, Travel};
mod tunnels;
mod tutorial_ed3;
mod tutorial_ucs;
#[cfg(test)]
mod ucs10;
mod ucs5;
mod ucs6;
mod ucs7;
mod ucs8;
mod ucs9;
use crate::mission::Layer;
pub(crate) use tutorial_ed3::tutorial_ed3_exit;
mod vision;

use crate::land::Land;
use crate::mesh::Footprint;
use production::{Production, STARTING_CREDITS};
use std::collections::{BTreeMap, BTreeSet};
use std::fmt;
use std::num::NonZeroU32;
use std::sync::Arc;

pub const CARGO_CAPACITY: u8 = 100;
/// Transport::own_give_command limits cash independently of vehicle space.
pub const CARGO_CAPACITY_CREDITS: u32 = 5000;
/// Inter-level travel time, excluding vertical animations.
pub const CARGO_TRAVEL_TICKS: u16 = 60;
const TRAVEL: u64 = CARGO_TRAVEL_TICKS as u64;
pub const VEHICLE_COST: u32 = production::PRICE;
pub const BUILD_TICKS: u16 = production::BUILD_TICKS;
pub const QUEUE_LIMIT: u8 = production::QUEUE_LIMIT;
pub const TICKS_PER_SECOND: u32 = 20;
const VEHICLE_HP: u16 = 100;
const FACTORY_HP: u16 = 200;
const RANGE: u16 = 3;
const RELOAD: u8 = 5;

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct Player(pub u8);

impl Player {
    // The 16 slots of g_players. Keep validation here for both spawn and load.
    fn bit(self) -> Result<u16, Error> {
        1u16.checked_shl(u32::from(self.0))
            .ok_or(Error::InvalidPlayer)
    }
}

/// Map coordinates including the border. Only the interior can hold units.
#[derive(Clone, Copy, Debug, Eq, Ord, PartialEq, PartialOrd)]
pub struct Pos {
    pub x: u16,
    pub y: u16,
}

impl Pos {
    // Chebyshev distance in tiles, independent of terrain timing.
    pub(crate) fn distance(self, other: Pos) -> u16 {
        self.x.abs_diff(other.x).max(self.y.abs_diff(other.y))
    }
}

/// A visible obstruction between the gunner and the ordered target.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum FireObstruction {
    Friendly(Pos),
    Terrain(Pos),
}

/// Monotonic, never recycled. A delayed order cannot select a replacement unit.
#[derive(Clone, Copy, Debug, Eq, PartialEq, Ord, PartialOrd)]
pub struct UnitId(NonZeroU32);

impl UnitId {
    pub fn new(id: u32) -> Option<Self> {
        NonZeroU32::new(id).map(Self)
    }

    pub fn get(self) -> u32 {
        self.0.get()
    }
}

/// Presentation-only location and occupied slot at the moment of destruction.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct Destruction {
    pub id: UnitId,
    pub layer: Layer,
    pub tile: Pos,
    pub airborne: bool,
}

#[derive(Clone, Copy, Debug)]
struct ShotActors {
    layer: Layer,
    source: UnitId,
    target: Option<UnitId>,
    beam: Option<Beam>,
}

/// Player orders applied in deterministic slot and sequence order.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Command {
    /// Set the destination for future launches, or clear it with None.
    Rally {
        unit: UnitId,
        to: Option<Pos>,
    },
    /// Begin or cancel a delayed sale of a completed skirmish building.
    Sell {
        unit: UnitId,
        enabled: bool,
    },
    /// Request power for one completed building, or release its allocation.
    Power {
        unit: UnitId,
        enabled: bool,
    },
    /// Suspend automatic purchases and launches for the issuing player.
    PauseProduction {
        paused: bool,
    },
    /// Let idle armed ground and naval vehicles fire without pursuing.
    GuardIdle {
        enabled: bool,
    },
    Give {
        to: Player,
        amount: u32,
    },
    Orbit {
        building: Orbital,
        at: Pos,
    },
    Shaft {
        unit: UnitId,
        at: Pos,
    },
    Enter {
        unit: UnitId,
        to: Pos,
    },
    Stop {
        unit: UnitId,
    },
    Move {
        unit: UnitId,
        to: Pos,
    },
    /// Append a movement destination without interrupting the active leg.
    Waypoint {
        unit: UnitId,
        to: Pos,
    },
    /// Advance, engage visible hostiles in range and guard the destination.
    AttackMove {
        unit: UnitId,
        to: Pos,
    },
    /// Travel between the current position at acceptance and a waypoint.
    Patrol {
        unit: UnitId,
        to: Pos,
    },
    Attack {
        unit: UnitId,
        target: UnitId,
    },
    Dispatch {
        unit: UnitId,
    },
    Produce {
        unit: UnitId,
    },
    /// Change the product of an idle factory in a two-design builder match.
    FactoryDesign {
        unit: UnitId,
        alternate: bool,
    },
    /// Automatically buy one item whenever a powered skirmish queue empties.
    RepeatProduction {
        unit: UnitId,
        enabled: bool,
    },
    /// Refund the last paid skirmish queue entry, even if power is lost.
    CancelProduction {
        unit: UnitId,
    },
    /// Reclaim the prepaid site while the builder is still working on it.
    CancelConstruction {
        unit: UnitId,
    },
    ProduceCourier {
        unit: UnitId,
    },
    Construct {
        unit: UnitId,
        at: Pos,
        building: Building,
    },
    Harvest {
        unit: UnitId,
        at: Pos,
    },
}

// Once on the unit there's only the destination or target to keep.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
enum Order {
    Enter(Pos),
    Idle,
    Move(Pos),
    Route(Route),
    AttackMove(Pos),
    Patrol { to: Pos, back: Pos },
    // Scripted reinforcements can approach a blocked destination.
    Rally(Pos),
    Attack(UnitId),
    Harvest(Pos),
}

/// Only vehicles created without a profile use the arena's random gun.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum VehicleKind {
    Arena,
    Profiled,
    Carrier,
}

#[derive(Clone, Debug)]
enum Role {
    Vehicle {
        kind: VehicleKind,
        reload: u8,
        cargo: u8,
        order: Order,
    },
    Producer(Building, Production, Footprint),
    Lc(LcSite, lc::PlantState),
    Grid(GridSite, u8),
    Outpost {
        dormant: bool,
        footprint: crate::mesh::Footprint,
    },
    Building(Building, Footprint),
    Builder {
        order: Order,
        site: Option<(Building, Pos, u16, Footprint)>,
    },
}

impl Role {
    fn max_hp(&self) -> u16 {
        match self {
            Self::Vehicle { .. } | Self::Builder { .. } => VEHICLE_HP,
            Self::Grid(..)
            | Self::Lc(..)
            | Self::Producer(..)
            | Self::Building(..)
            | Self::Outpost { .. } => FACTORY_HP,
        }
    }
}

/// Resolved at deployment. Saves do not depend on table indices or an
/// installed parameter archive. Only arena units have an implicit gun.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub(crate) struct Combat {
    pub max_hp: u16,
    pub max_temperature: u16,
    pub armor: u8,
    pub sight: u8,
    pub travel: Travel,
    pub shield: Option<Shield>,
    pub electronics: Option<Electronics>,
    pub weapon: Option<Weapon>,
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub(crate) struct Weapon {
    /// Unmitigated total, split equally among the projectiles in one volley.
    pub damage: u16,
    pub rounds: u16,
    pub range: WeaponRange,
    pub delay: u8,
    /// Imported weapons poll after this many sustained-shot ticks.
    /// None keeps the synthetic per-tick checks.
    pub burst_hold: Option<u8>,
    pub effect: Effect,
    pub magazine: Option<Magazine>,
    /// Low three harm_kinds bits from AmmunitionValues.
    pub harm: u8,
}

#[cfg(test)]
impl Weapon {
    pub(crate) fn test_gun() -> Self {
        Self {
            damage: 25,
            rounds: 1,
            range: 3.into(),
            delay: 5,
            harm: 2,
            effect: crate::world::Effect::Direct,
            burst_hold: None,
            magazine: None,
        }
    }
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Beam {
    Electric,
    Thermal,
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub(crate) enum IonSpeed {
    Original,
    Updated,
}

impl IonSpeed {
    fn units(self) -> u32 {
        match self {
            Self::Original => 64,
            Self::Updated => 80,
        }
    }
}

/// The selected round fixes both its travel time and damage handling.
/// Keep this on the projectile even after the launcher is destroyed.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub(crate) enum RocketKind {
    Original,
    Updated,
    Heavy,
}

impl RocketKind {
    fn speed(self) -> u32 {
        match self {
            Self::Original => 40,
            Self::Updated => 60,
            Self::Heavy => 55,
        }
    }

    fn harm(self) -> u8 {
        match self {
            Self::Original | Self::Updated => 2,
            Self::Heavy => 3,
        }
    }

    fn accepts(self, rounds: u16, air: bool) -> bool {
        match self {
            Self::Original | Self::Updated => (1..=4).contains(&rounds),
            Self::Heavy => rounds == 1 && !air,
        }
    }
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub(crate) enum Effect {
    Direct,
    // Firing kind 4. In skirmishes a surface volley can meet cover.
    Traced,
    Beam(Beam),
    Ion(IonSpeed),
    Plasma,
    UfoPlasma,
    AirPlasma,
    GuidedAir,
    PointRocket(RocketKind),
}

impl Effect {
    fn air_only(self) -> bool {
        matches!(self, Self::AirPlasma | Self::GuidedAir)
    }

    // Paired scripted guns still resolve rockets immediately.
    fn projectile(self, skirmish: bool) -> bool {
        (skirmish && matches!(self, Self::PointRocket(_) | Self::GuidedAir))
            || matches!(
                self,
                Self::Ion(_) | Self::Plasma | Self::AirPlasma | Self::UfoPlasma
            )
    }
}

struct Volley {
    source: UnitId,
    effect: Effect,
    target: UnitId,
    damage: u16,
    rounds: u16,
    harm: u8,
}

impl Combat {
    const STOCK: Self = Self {
        max_hp: VEHICLE_HP,
        armor: 0,
        sight: 2,
        travel: Travel::Instant,
        max_temperature: 0,
        electronics: None,
        shield: None,
        weapon: None,
    };

    // Recipes and scripted arrivals deploy on dry land or in tunnels.
    fn valid(self, factory: bool) -> bool {
        !matches!(self.travel, Travel::Ship { .. }) && self.valid_placed(factory)
    }

    fn valid_placed(self, factory: bool) -> bool {
        self.max_hp != 0
            && self.armor <= 100
            && self.sight <= 31
            && self.travel.valid()
            && self.shield.is_none_or(Shield::valid)
            && self.electronics.is_none_or(Electronics::valid)
            && self
                .weapon
                .is_none_or(|w| !factory && !w.effect.air_only() && w.valid())
    }
}

impl Weapon {
    fn valid(self) -> bool {
        self.damage > 0
            && self.rounds > 0
            && self.damage.is_multiple_of(self.rounds)
            && self.range.half_tiles() > 0
            && (!self.range.scaled() || self.effect == Effect::Direct)
            && self.delay > 0
            && self
                .burst_hold
                .is_none_or(|n| n <= self.delay && n <= Self::MAX_HOLD)
            && self.valid_harm()
            && self.magazine.is_none_or(Magazine::valid)
    }
}

#[derive(Clone, Debug)]
pub struct Unit {
    kills: u16,
    tower_reload: u8,
    belt: Option<Belt>,
    flank_rounds: u8,
    linked_guns: u8,
    self_repair: u16,
    power_off: bool,
    sell_ticks: u8,
    layer: Layer,
    id: UnitId,
    player: Player,
    pos: Pos,
    hp: u16,
    charge: u16,
    shield_ticks: u8,
    temperature: u16,
    cooling: u8,
    electronic_damage: u16,
    // Electronics damage no longer backed by missing hull HP, from
    // ion strikes or subsequent hull repair. Included in electronic_damage.
    independent_damage: u16,
    rounds: u16,
    ammo_ticks: u16,
    travel_progress: u16,
    flight: Option<Flight>,
    air: AirDefense,
    check: Option<FireCheck>,
    combat: Combat,
    role: Role,
}

impl Unit {
    fn equip(&mut self, combat: Combat, floor: u16) {
        if let Role::Vehicle { kind, .. } = &mut self.role
            && *kind == VehicleKind::Arena
        {
            *kind = VehicleKind::Profiled;
        }
        self.combat = combat;
        self.hp = combat.max_hp;
        self.charge = combat.shield.map_or(0, |s| s.capacity);
        self.shield_ticks = 0;
        self.temperature = floor;
        self.cooling = 0;
        self.electronic_damage = 0;
        self.independent_damage = 0;
        self.rounds = combat.magazine().map_or(0, |m| m.capacity);
        self.ammo_ticks = 0;
    }

    fn equip_initial(&mut self, combat: Combat, percent: u8, floor: u16) {
        self.equip(combat, floor);
        // A live placement with a low percentage still has one hit point.
        self.hp = ((u32::from(combat.max_hp) * u32::from(percent) / 100) as u16).max(1);
    }

    pub fn max_hp(&self) -> u16 {
        self.veteran_max_hp()
    }

    pub fn armor(&self) -> u8 {
        self.combat.armor
    }

    /// Daylight sight radius in cells of four by four tiles, including rank.
    pub fn sight(&self) -> u8 {
        self.combat.sight + u8::from(self.rank() >= 4)
    }

    pub fn range(&self) -> u16 {
        if !self.can_attack_ground() {
            0
        } else {
            self.weapon_range().tiles()
        }
    }

    /// Delay for the next launch. A shot fired before promotion can still
    /// have a longer remaining reload.
    pub fn fire_delay(&self) -> u8 {
        self.fire_delay_at(self.rank())
    }

    fn fire_delay_at(&self, rank: u8) -> u8 {
        if !self.can_attack_ground() {
            0
        } else {
            self.combat.weapon.map_or(RELOAD, |w| w.at_rank(rank).delay)
        }
    }

    /// Number of identical primary mounts sharing a firing cycle.
    /// Ammunition and damage describe a single mount.
    pub fn linked_guns(&self) -> u8 {
        self.linked_guns
    }

    fn accepts_linked_guns(&self, count: u8) -> bool {
        (2..=4).contains(&count)
            && matches!(
                self.role,
                Role::Vehicle {
                    kind: VehicleKind::Profiled,
                    ..
                }
            )
            && self
                .combat
                .weapon
                .is_some_and(|w| matches!(w.effect, Effect::Beam(_) | Effect::PointRocket(_)))
    }

    /// Fixed damage per mount before armor. Arena vehicles roll each shot.
    pub fn weapon_damage(&self) -> Option<u16> {
        self.combat.weapon.map(|w| w.at_rank(self.rank()).damage)
    }

    /// Compare the deployed vehicle designs for selection. Skirmish saves
    /// retain resolved profiles in place of chassis and attachment IDs.
    /// The caller filters by owner, layer and visibility.
    pub fn same_vehicle_type(&self, other: &Self) -> bool {
        let same_role = match (&self.role, &other.role) {
            (Role::Vehicle { kind: a, .. }, Role::Vehicle { kind: b, .. }) => a == b,
            (Role::Builder { .. }, Role::Builder { .. }) => true,
            _ => false,
        };
        same_role
            && self.combat == other.combat
            && self.self_repair == other.self_repair
            && self.linked_guns == other.linked_guns
            && self.air.weapon == other.air.weapon
            && self.flight.map(|f| f.rotor) == other.flight.map(|f| f.rotor)
    }

    pub fn is_carrier(&self) -> bool {
        matches!(
            self.role,
            Role::Vehicle {
                kind: VehicleKind::Carrier,
                ..
            }
        )
    }

    pub fn is_factory(&self) -> bool {
        matches!(self.role, Role::Producer(Building::Factory, ..)) || self.lc_kind() == Some(33)
    }

    fn order(&self) -> Order {
        match self.role {
            Role::Vehicle { order, .. } | Role::Builder { order, .. } => order,
            Role::Grid(..)
            | Role::Lc(..)
            | Role::Producer(..)
            | Role::Building(..)
            | Role::Outpost { .. } => Order::Idle,
        }
    }

    /// Current vehicle order, including the original deposit on a return trip.
    /// Factories expose their queue through `production` instead.
    pub fn command(&self) -> Option<Command> {
        let unit = self.id;
        if let Some((building, at, _)) = self.construction() {
            return Some(Command::Construct { unit, at, building });
        }
        match self.order() {
            Order::Idle => None,
            Order::Enter(to) => Some(Command::Enter { unit, to }),
            Order::Move(to) | Order::Rally(to) => Some(Command::Move { unit, to }),
            Order::Route(route) => Some(Command::Move {
                unit,
                to: route.destination(),
            }),
            Order::AttackMove(to) => Some(Command::AttackMove { unit, to }),
            Order::Patrol { to, .. } => Some(Command::Patrol { unit, to }),
            Order::Attack(target) => Some(Command::Attack { unit, target }),
            Order::Harvest(at) => Some(Command::Harvest { unit, at }),
        }
    }

    pub fn id(&self) -> UnitId {
        self.id
    }

    pub fn player(&self) -> Player {
        self.player
    }

    pub fn pos(&self) -> Pos {
        self.pos
    }

    pub fn hp(&self) -> u16 {
        self.hp
    }
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Error {
    InvalidPlayer,
    InvalidInitialHp,
    InvalidProfile,
    InvalidTeams,
    InvalidGift,
    InvalidVisionSetup,
    InvalidTutorialCredits,
    Blocked,
    UnscoutedSite,
    Occupied,
    UnknownUnit,
    WrongOwner,
    WrongUnitType,
    InsufficientCredits,
    QueueFull,
    QueueEmpty,
    NoFactory,
    NoRefinery,
    NoPower,
    Busy,
    NoResources,
    FriendlyTarget,
    Finished,
    UnitIdsExhausted,
    TicksExhausted,
    UnsupportedSnapshot,
    InvalidSnapshot,
}

impl fmt::Display for Error {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(match self {
            Self::InvalidInitialHp => "initial health must be 1 to 100 percent at tick zero",
            Self::InvalidProfile => "invalid combat profile",
            Self::InvalidGift => "give a positive amount to a surviving teammate",
            Self::InvalidTeams => {
                "expected one team ID from 0 to 15 per skirmish slot and at least two sides"
            }
            Self::InvalidVisionSetup => "fog must be initialized at the start of the match",
            Self::InvalidTutorialCredits => {
                "tutorial credits require untouched starting wallets for players 0 and 1"
            }
            Self::InvalidPlayer => "player outside the 16 slots",
            Self::Blocked => "position outside dry playable terrain",
            Self::UnscoutedSite => "scout the entire building site first",
            Self::Occupied => "position already occupied",
            Self::UnknownUnit => "unit does not exist",
            Self::WrongUnitType => "this unit cannot execute the requested command",
            Self::InsufficientCredits => "insufficient credits for production",
            Self::WrongOwner => "player does not own this unit",
            Self::FriendlyTarget => "cannot attack a friendly unit",
            Self::QueueEmpty => "no active order to cancel",
            Self::QueueFull => "order queue is full",
            Self::NoPower => "production requires power",
            Self::Busy => "builder is busy or building already exists",
            Self::NoRefinery => "a friendly refinery is required",
            Self::NoFactory => "no friendly factory to unload at",
            Self::NoResources => "no resources to collect here",
            Self::Finished => "skirmish has ended",
            Self::UnitIdsExhausted => "unit IDs exhausted",
            Self::TicksExhausted => "tick counter exhausted",
            Self::UnsupportedSnapshot => "unsupported world snapshot version",
            Self::InvalidSnapshot => "invalid world snapshot",
        })
    }
}

impl std::error::Error for Error {}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
enum Scenario {
    Skirmish,
    TutorialEd,
    Passage,
    TutorialUcs,
    Salvage,
    TutorialEd3,
    Ucs,
    Builders,
    InstalledBuilders,
    UcsDefense,
    UcsConquest,
    Ed1,
    Ed2,
    Ed3,
    Ed4,
    Ed5,
    Ed6,
    Ed7,
    Ed8,
    Ed9,
    Ed10,
    Lc,
    Lc3,
    Lc4,
    Lc5,
    Lc6,
}

/// Opening assignment and subsequent production choices for installed builders.
/// Both recipes share building plans, power limits and the carrier.
#[derive(Clone, Debug)]
struct Split {
    slots: u16,
    original: Recipe,
    flipped: u16,
    alternate: [production::Ledger; 16],
    // Alternate launches survive here until both tank and last shot are gone.
    vehicles: BTreeMap<UnitId, Player>,
}

impl Split {
    fn new(slots: u16, original: Recipe) -> Self {
        Self {
            slots,
            original,
            flipped: 0,
            alternate: Default::default(),
            vehicles: BTreeMap::new(),
        }
    }
}

#[derive(Clone, Debug)]
pub struct World {
    land: Arc<Land>,
    script_placement: bool,
    islands: Arc<std::sync::OnceLock<islands::Islands>>,
    vision: vision::Vision,
    tick: u64,
    random: u32,
    last_id: u32,
    credits: [u32; 16],
    scenario: Scenario,
    training: Option<tutorial_ucs::Training>,
    freight: Option<tutorial_ed3::Freight>,
    reinforcements: Option<[Combat; 3]>,
    defense_air: Option<defense_air::Cover>,
    defender: Option<Product>,
    lc_kit: Option<lc::LcKit>,
    wing: Option<air_roster::Wing>,
    ucs_sortie: Option<(UnitId, u8)>,
    escort: Option<ed3::Escort>,
    opening: Option<ed4::Opening>,
    defection: Option<ed5::Defection>,
    demolition: Option<ed6::Ed6>,
    dam: Option<ed7::Dam>,
    supply: Option<supply::Supply>,
    rcc: Option<ed8::CommandCenters>,
    salvage: Option<salvage::Salvage>,
    passage: Option<passage::Passage>,
    radar: Option<ed9::Radar>,
    finale: Option<ed10::Finale>,
    convoy: Option<siege::Convoy>,
    fleet: Option<ucs7::Fleet>,
    vanguard: Option<ucs8::Vanguard>,
    coalition: Option<ucs9::Coalition>,
    rescue: Option<ucs6::Rescue>,
    raid: Option<lc4::Lc4>,
    pact: Option<lc5::Lc5>,
    orbit: Option<lc7::Lc7>,
    invasion: Option<lc8::Invasion>,
    golan: Option<lc9::Golan>,
    relief: Option<lc10::Relief>,
    extract: Option<lc6::Lc6>,
    rebellion: Option<ucs5::Rebellion>,
    kit: Option<ConquestKit>,
    landing: Option<Plan>,
    tower: Option<Plan>,
    // Index into BUILDER_FUNDS. Zero in every other scenario.
    funds: u8,
    shipment: Option<relay::Shipment>,
    constructor_id: Option<UnitId>,
    recipe: Option<Recipe>,
    split: Option<Box<Split>>,
    factory_design: Option<[u32; 2]>,
    placed_products: Option<Box<PlacedProducts>>,
    factory_aa: bool,
    accounts: Box<[construction::Account; 16]>,
    ed_sales: BTreeMap<UnitId, economy::Refinery>,
    ed_transfers: BTreeMap<UnitId, economy::Transfer>,
    ed_mines: BTreeMap<UnitId, economy::Mine>,
    ed_losses: economy::Losses,
    income: [u32; 16],
    remaining: BTreeMap<Pos, u8>,
    teams: Option<teams::Teams>,
    production_paused: u16,
    guard_idle: u16,
    participants: u16, // includes eliminated players, even after a save
    units: BTreeMap<UnitId, Unit>,
    projectiles: Vec<projectile::Shot>,
    projectile_impacts: Vec<ProjectileImpact>,
    shots: Vec<(Pos, Pos)>,
    underground_shots: Vec<(Pos, Pos)>,
    // One transient record per direct shot, in emission order across both layers.
    shot_sources: Vec<ShotActors>,
    destructions: Vec<Destruction>,
    shaft: Option<shaft::Shaft>,
    quake: Option<quake::Quake>,
    scout_wave: Option<scout::ScoutWave>,
    gates: BTreeSet<Pos>,
}

/// What each side can start an installed builder match with. The amounts
/// are those of the installed game types. The first is the default.
pub const BUILDER_FUNDS: [u32; 6] = [20_000, 5_000, 10_000, 30_000, 50_000, 100_000];

impl World {
    pub fn new(land: Land, seed: u64) -> Self {
        Self {
            land: Arc::new(land),
            script_placement: false,
            islands: Arc::default(),
            vision: vision::Vision::default(),
            tick: 0,
            random: (seed ^ (seed >> 32)) as u32,
            last_id: 0,
            credits: [0; 16],
            scenario: Scenario::Skirmish,
            training: None,
            freight: None,
            reinforcements: None,
            defense_air: None,
            defender: None,
            lc_kit: None,
            wing: None,
            ucs_sortie: None,
            escort: None,
            opening: None,
            defection: None,
            demolition: None,
            dam: None,
            supply: None,
            rcc: None,
            salvage: None,
            passage: None,
            radar: None,
            finale: None,
            convoy: None,
            rebellion: None,
            fleet: None,
            vanguard: None,
            coalition: None,
            rescue: None,
            raid: None,
            pact: None,
            orbit: None,
            invasion: None,
            golan: None,
            relief: None,
            extract: None,
            kit: None,
            landing: None,
            tower: None,
            funds: 0,
            shipment: None,
            constructor_id: None,
            recipe: None,
            split: None,
            factory_design: None,
            placed_products: None,
            factory_aa: false,
            accounts: Box::new([construction::Account::default(); 16]),
            ed_sales: BTreeMap::new(),
            ed_transfers: BTreeMap::new(),
            ed_mines: BTreeMap::new(),
            ed_losses: economy::Losses::default(),
            income: [0; 16],
            remaining: BTreeMap::new(),
            teams: None,
            production_paused: 0,
            guard_idle: 0,
            participants: 0,
            units: BTreeMap::new(),
            projectiles: Vec::new(),
            projectile_impacts: Vec::new(),
            shots: Vec::new(),
            underground_shots: Vec::new(),
            shot_sources: Vec::new(),
            destructions: Vec::new(),
            shaft: None,
            quake: None,
            scout_wave: None,
            gates: BTreeSet::new(),
        }
    }

    /// Fixed scripted spawns can occupy cliffs. During placement the
    /// scenario tag is still Skirmish. Use the same terrain as the
    /// eventual campaign instead of discarding units before the tag is set.
    pub(crate) fn for_script(land: Land, seed: u64) -> Self {
        let mut world = Self::new(land, seed);
        world.script_placement = true;
        world
    }

    /// The raw campaign roster can round-trip as a world. It still needs
    /// an objective and scenario before it can be used in a session.
    pub(crate) fn unbound_script(&self) -> bool {
        self.script_placement && self.generic_skirmish()
    }

    fn enforces_relief(&self) -> bool {
        self.builder_skirmish() || self.generic_skirmish() && !self.script_placement
    }

    pub(crate) fn armed_count(&self, player: Player) -> i32 {
        self.units()
            .filter(|u| {
                u.player == player
                    && u.building().is_none()
                    && !u.is_builder()
                    && !u.is_carrier()
                    && u.weapon_damage().is_some()
            })
            .count() as i32
    }

    pub fn random_state(&self) -> u32 {
        self.random
    }

    fn next_random(state: &mut u32) -> u16 {
        *state = state.wrapping_mul(214013).wrapping_add(2531011);
        ((*state >> 16) & 0x7fff) as u16
    }

    pub(crate) fn draw_random(&mut self) -> u16 {
        Self::next_random(&mut self.random)
    }

    pub fn land(&self) -> &Land {
        &self.land
    }

    pub fn tick(&self) -> u64 {
        self.tick
    }

    pub(crate) fn set_tutorial_credits(&mut self) -> Result<(), Error> {
        if self.tick != 0
            || self.scenario != Scenario::Skirmish
            || self.production_paused != 0
            || self.guard_idle != 0
            || self.participants != 3
            || self.credits[..2] != [STARTING_CREDITS; 2]
        {
            return Err(Error::InvalidTutorialCredits);
        }
        self.scenario = Scenario::TutorialEd;
        self.credits[0] = self.starting_credits(0);
        self.credits[1] = self.starting_credits(1);
        Ok(())
    }

    pub(crate) fn tutorial_credits(&self) -> bool {
        self.scenario == Scenario::TutorialEd
    }

    pub(crate) fn set_ucs(&mut self) -> Result<(), Error> {
        if self.production_paused != 0 || self.guard_idle != 0 {
            return Err(Error::WrongUnitType);
        }
        self.scenario = Scenario::Ucs;
        self.register_air_roster()?;
        self.validate_air_roster(self.last_id)
    }

    /// A player may set this before building a factory or after losing one.
    pub fn can_pause_production(&self, player: Player) -> bool {
        self.skirmish_participant(player)
    }

    fn skirmish_participant(&self, player: Player) -> bool {
        (self.generic_skirmish() || self.builder_skirmish())
            && player.bit().is_ok_and(|bit| self.participants & bit != 0)
    }

    pub fn builder_skirmish(&self) -> bool {
        matches!(
            self.scenario,
            Scenario::Builders | Scenario::InstalledBuilders
        )
    }

    pub(crate) fn is_ucs(&self) -> bool {
        matches!(
            self.scenario,
            Scenario::TutorialUcs | Scenario::Ucs | Scenario::UcsDefense | Scenario::UcsConquest
        )
    }

    pub(crate) fn has_issued(&self, id: UnitId) -> bool {
        id.get() <= self.last_id
    }

    pub fn income(&self, player: Player) -> u32 {
        self.income.get(usize::from(player.0)).copied().unwrap_or(0)
    }

    pub(crate) fn starting_credits(&self, slot: usize) -> u32 {
        let base = match (self.scenario, slot) {
            (Scenario::Skirmish, _) if self.placed_products.is_some() => placed::STARTING_FUNDS,
            (Scenario::Builders, _) => 1_500,
            (Scenario::InstalledBuilders, _) => BUILDER_FUNDS[usize::from(self.funds)],
            (Scenario::UcsDefense, 0) => {
                if self.tick >= 40_000 {
                    200_000
                } else {
                    0
                }
            }
            (Scenario::UcsDefense, 1) => 4_000,
            (Scenario::UcsConquest, slot) if self.ucs10() => [9999999, 40000, 500000, 500000]
                .get(slot)
                .copied()
                .unwrap_or_default(),
            (Scenario::UcsConquest, slot) if self.ucs9() => [9999999, 20000, 500000]
                .get(slot)
                .copied()
                .unwrap_or_default(),
            (Scenario::UcsConquest, slot) if self.ucs8() => {
                [9999999, 20000, 150000, 0].get(slot).copied().unwrap_or(0)
            }
            (Scenario::UcsConquest, 0) if self.ucs6() => 50_000,
            (Scenario::UcsConquest, 1) if self.ucs6() => 20_000,
            (Scenario::UcsConquest, 3) if self.ucs6() => 0,
            (Scenario::UcsConquest, 1) if self.ucs7() => {
                5000 + self.ucs7_cargo() - self.ucs7_in_transit()
            }
            (Scenario::UcsConquest, 2) if self.ucs5() || self.ucs6() || self.ucs7() => 100_000,
            (Scenario::UcsConquest, 0) => 100_000,
            (Scenario::UcsConquest | Scenario::Ed1, 1) => 15_000,
            (Scenario::Ed1, 0) => 60_000,
            (Scenario::Ed2 | Scenario::Ed9, 0) => 50_000,
            (Scenario::Ed2, 1) => 16_000,
            (Scenario::Ed4 | Scenario::Ed5 | Scenario::Ed6 | Scenario::Ed8, 0) => 500_000,
            (Scenario::Ed9, 1) => 18_000,
            (Scenario::Ed10, 0) => 900_000,
            (Scenario::Ed10, 1) => 5000,
            (Scenario::Ed8 | Scenario::Ed9, 2) => 0,
            (Scenario::Ed5 | Scenario::Ed8, 1) => 10_000,
            (Scenario::Ed5 | Scenario::Ed6, 2) => 200_000,
            (Scenario::Ed4, 1) => 15_000 + self.ed4_cargo() - self.ed4_in_transit(),
            (Scenario::Ed6, 1) => 15_000,
            (Scenario::Ed3, 0) => 100_000,
            (Scenario::Ed3, 1) => 5000,
            (Scenario::Ed7, 1) => 10000,
            (Scenario::Ed7, _) => 0,
            (Scenario::Ed3, _) => 0,
            (Scenario::Lc, slot) if self.lc10() => {
                if self.tick == 0 {
                    0
                } else if slot == 0 {
                    999999
                } else if slot == 1 {
                    5000
                } else {
                    0
                }
            }
            (Scenario::Lc, slot) if self.lc9() => {
                if self.tick == 0 {
                    0
                } else if slot == 0 {
                    600000
                } else if slot == 1 {
                    2000
                } else {
                    0
                }
            }
            (Scenario::Lc, slot) if self.lc8() => {
                if slot == 1 && self.tick > 0 {
                    10000
                } else {
                    0
                }
            }
            (Scenario::Lc, slot) if self.tutorial_lc() => match slot {
                0 if self.tick > 0 => 10000,
                1 if self.tick > 0 => 20000,
                _ => 0,
            },
            (Scenario::Lc, slot) if self.lc7() => {
                [120000, 30000, 300000].get(slot).copied().unwrap_or(0)
            }
            (Scenario::Lc6, 0) if self.tick > 0 => 40_000,
            (Scenario::Lc6, 1) if self.tick > 0 => 10_000,
            (Scenario::Lc6, _) => 0,
            (Scenario::Lc5, 0) if self.tick > 0 => 80_000,
            (Scenario::Lc5, 1) if self.tick > 0 => 5000,
            (Scenario::Lc5, 2) if self.tick > 0 => 40_000,
            (Scenario::Lc5, _) => 0,
            (Scenario::Lc4, 0) if self.tick > 0 => 4000,
            (Scenario::Lc4, 1) if self.tick > 0 => 2000,
            (Scenario::Lc4, _) => 0,
            (Scenario::Lc3, 0) if self.tick > 0 => 20_000,
            (Scenario::Lc, 0) if self.tick > 0 && self.lc2() => 20_000,
            (Scenario::Lc, 1) if self.tick > 0 && self.lc2() => 2000,
            (Scenario::Lc | Scenario::Lc3, 1) if self.tick > 0 => 3000,
            (Scenario::Lc | Scenario::Lc3, _) => 0,
            (Scenario::TutorialUcs, 1) => 20000 + self.training.map_or(0, |t| t.assistance),
            (Scenario::TutorialUcs, 0) => 20000,
            (Scenario::Salvage, _) => 0,
            (Scenario::TutorialEd3, 1) => 10000,
            (Scenario::TutorialEd, 0) => 0,
            (Scenario::TutorialEd | Scenario::Passage, 1) => 20_000,
            _ => STARTING_CREDITS,
        };
        if slot == 1 {
            base + (self.pad_cargo() - self.pad_in_transit())
        } else {
            base
        }
    }

    /// Presentation only. Firing and impact tiles in shooter ID order for
    /// the last completed tick, including shots from units destroyed in it.
    /// Snapshots omit these events, so a restored world starts with none.
    pub fn shots(&self) -> &[(Pos, Pos)] {
        &self.shots
    }

    /// Last tick's direct shots in [`Self::shots_on`] order. Capture the
    /// firing mount's beam type before casualties. Apply fog at both ends.
    pub fn visual_shots(
        &self,
        layer: Layer,
    ) -> impl Iterator<Item = (Pos, Pos, Option<Beam>)> + '_ {
        self.visual_shots_with_source(layer)
            .map(|(_, from, to, beam)| (from, to, beam))
    }

    /// Use the ID recorded when the gun fired. A launch can refill a
    /// destroyed unit's tile before the renderer sees the completed tick.
    /// Check visibility at both ends before drawing or aiming a weapon.
    pub fn visual_shots_with_source(
        &self,
        layer: Layer,
    ) -> impl Iterator<Item = (UnitId, Pos, Pos, Option<Beam>)> + '_ {
        self.visual_shots_with_targets(layer)
            .map(|(id, _, from, to, beam)| (id, from, to, beam))
    }

    /// Presentation only. The actual intercept can differ from the order.
    /// Area attacks have no individual target. Check fog at both ends.
    #[doc(hidden)]
    pub fn visual_shots_with_targets(
        &self,
        layer: Layer,
    ) -> impl Iterator<Item = (UnitId, Option<UnitId>, Pos, Pos, Option<Beam>)> + '_ {
        self.shot_sources
            .iter()
            .filter(move |shot| shot.layer == layer)
            .zip(self.shots_on(layer))
            .map(|(shot, &(from, to))| (shot.source, shot.target, from, to, shot.beam))
    }

    /// Combat deaths on the last tick in unit ID order, with the occupied
    /// layer, final anchor and airborne flag. Apply fog at presentation time.
    /// These events exclude building sales and are omitted from snapshots.
    pub fn destructions(&self) -> &[Destruction] {
        &self.destructions
    }

    /// Participants in slot order, including eliminated players.
    pub fn players(&self) -> impl Iterator<Item = Player> {
        (0..16)
            .filter(|i| (self.participants >> i) & 1 != 0)
            .map(Player)
    }

    pub fn unit(&self, id: UnitId) -> Option<&Unit> {
        self.units.get(&id)
    }

    pub fn units(&self) -> impl Iterator<Item = &Unit> {
        self.units.values()
    }

    /// Static terrain check. An installed bridge can span flooded terrain.
    pub fn standable(&self, pos: Pos) -> bool {
        let border = self.land.border();
        (border..self.land.width() - border).contains(&pos.x)
            && (border..self.land.height() - border).contains(&pos.y)
            && self.land.point(pos.x, pos.y).is_some_and(|p| {
                p.height >= p.water && (!self.enforces_relief() || !self.land.cliff(pos.x, pos.y))
                    || self.passage_bridge(pos)
                    || self.land.bridge(pos.x, pos.y).is_some()
            })
    }

    // Reserve capacity, not specific numbers. IDs are assigned in the order
    // vehicles actually emerge. Destroying a factory frees its reservations.
    fn spare_ids(&self) -> Option<u32> {
        let pending: u32 = self
            .units()
            .map(|u| {
                u.production()
                    .map_or(u32::from(u.construction().is_some()), |(q, _)| u32::from(q))
            })
            .sum();
        // Leave room for non-cancellable arrivals.
        let reserved = self.ucs6_pending_arrivals()
            + self.ucs7_pending()
            + u32::from(self.ed4_carriers_in_transit())
            + u32::from(self.pad_carriers_in_transit())
            + self.orbiting().count() as u32;
        (u32::MAX - self.last_id)
            .checked_sub(pending)?
            .checked_sub(reserved)
    }

    fn require_spare_id(&self) -> Result<(), Error> {
        match self.spare_ids() {
            None | Some(0) => Err(Error::UnitIdsExhausted),
            Some(_) => Ok(()),
        }
    }

    pub fn spawn(&mut self, player: Player, at: Pos) -> Result<UnitId, Error> {
        self.require_spare_id()?;
        if self.placed_products.is_some()
            || self.lc()
            || self.tutorial_ed1()
            || self.tutorial_ed2()
            || self.ed_campaign()
            || self.ucs6()
            || self.ucs7()
            || self.ucs8()
            || self.coalition.is_some()
            || self.recipe_for(player).is_some()
        {
            return Err(Error::WrongUnitType);
        }
        // At tick zero, only a prefix of the deployment may be present.
        // In particular, a later factory can still break an apparent draw.
        if self.tick != 0 && self.finished() {
            return Err(Error::Finished);
        }
        let id = self.place_vehicle(player, at, false)?;
        self.refresh_vision();
        Ok(id)
    }

    pub(crate) fn can_place_combat(&self, combat: Combat, at: Pos) -> bool {
        self.traversable(combat.travel.domain(Layer::Surface), at)
    }

    /// Admit the hull before assigning an ID. A ship cannot be placed as
    /// a default ground vehicle and then retrofitted with its water speeds.
    pub(crate) fn spawn_profile(
        &mut self,
        player: Player,
        at: Pos,
        combat: Combat,
        percent: u8,
    ) -> Result<UnitId, Error> {
        if self.tick != 0 || self.scenario != Scenario::Skirmish || self.recipe.is_some() {
            return Err(Error::InvalidProfile);
        }
        if !(1..=100).contains(&percent) {
            return Err(Error::InvalidInitialHp);
        }
        if !combat.valid_placed(false) {
            return Err(Error::InvalidProfile);
        }
        self.require_spare_id()?;
        let role = Role::Vehicle {
            kind: VehicleKind::Profiled,
            reload: 0,
            cargo: 0,
            order: Order::Idle,
        };
        let id = self.place_with_travel(player, at, role, Layer::Surface, combat.travel)?;
        let floor = self.ambient_temperature(combat.max_temperature);
        self.units
            .get_mut(&id)
            .expect("new vehicle")
            .equip_initial(combat, percent, floor);
        self.refresh_vision();
        Ok(id)
    }

    pub(crate) fn spawn_tower(
        &mut self,
        player: Player,
        at: Pos,
        combat: Combat,
        percent: u8,
    ) -> Result<UnitId, Error> {
        if self.tick != 0
            || !self.generic_skirmish()
            || self.script_placement
            || self.recipe.is_some()
            || self.tunnels_enabled()
            || !combat.valid_tower()
            || self.land.bridge(at.x, at.y).is_some()
        {
            return Err(Error::InvalidProfile);
        }
        if !(1..=100).contains(&percent) {
            return Err(Error::InvalidInitialHp);
        }
        self.require_spare_id()?;
        let id = self.place(
            player,
            at,
            Role::Building(Building::Tower, Footprint::SINGLE),
        )?;
        let floor = self.ambient_temperature(combat.max_temperature);
        let tower = self.units.get_mut(&id).expect("new tower");
        tower.equip_initial(combat, percent, floor);
        tower.load_placed_belt();
        tower.air.weapon = AirWeapon::Shared;
        self.refresh_vision();
        Ok(id)
    }

    fn placed_tower(&self, unit: &Unit) -> bool {
        self.generic_skirmish()
            && !self.script_placement
            && self.recipe.is_none()
            && !self.tunnels_enabled()
            && matches!(unit.role, Role::Building(Building::Tower, _))
            && unit.combat.valid_tower()
            && unit.air.weapon == AirWeapon::Shared
    }

    fn place_vehicle(&mut self, player: Player, at: Pos, carrier: bool) -> Result<UnitId, Error> {
        self.place(
            player,
            at,
            Role::Vehicle {
                kind: if carrier {
                    VehicleKind::Carrier
                } else {
                    VehicleKind::Arena
                },
                reload: 0,
                cargo: 0,
                order: Order::Idle,
            },
        )
    }

    fn place(&mut self, player: Player, at: Pos, role: Role) -> Result<UnitId, Error> {
        self.place_on(player, at, role, Layer::Surface)
    }
    fn place_on(
        &mut self,
        player: Player,
        at: Pos,
        role: Role,
        layer: Layer,
    ) -> Result<UnitId, Error> {
        self.place_with_travel(player, at, role, layer, Travel::Instant)
    }

    fn place_with_travel(
        &mut self,
        player: Player,
        at: Pos,
        role: Role,
        layer: Layer,
        travel: Travel,
    ) -> Result<UnitId, Error> {
        let bit = player.bit()?;
        if (self.builder_skirmish() || self.has_teams()) && self.participants & bit == 0
            || matches!(
                self.scenario,
                Scenario::TutorialEd
                    | Scenario::TutorialUcs
                    | Scenario::Ucs
                    | Scenario::UcsDefense
                    | Scenario::UcsConquest
                    | Scenario::Ed1
                    | Scenario::Ed2
                    | Scenario::Ed3
                    | Scenario::Ed4
                    | Scenario::Ed5
                    | Scenario::Ed6
                    | Scenario::Ed7
                    | Scenario::Ed8
                    | Scenario::Ed9
                    | Scenario::Ed10
                    | Scenario::Lc
                    | Scenario::Lc3
                    | Scenario::Lc4
                    | Scenario::Lc5
                    | Scenario::Lc6
            ) && player.0
                > if self.ucs6() || self.ucs8() || self.ucs10() {
                    3
                } else if self.ucs5()
                    || self.ucs9()
                    || self.ucs7()
                    || self.ed5()
                    || self.ed6()
                    || self.ed7()
                    || self.lc_scripted_side()
                {
                    2
                } else {
                    1
                }
        {
            return Err(Error::InvalidPlayer);
        }
        if layer == Layer::Surface {
            self.check_placement(at, &role, travel.domain(layer))?;
        } else if !self.standable_on(layer, at) {
            return Err(Error::Blocked);
        } else if self.unit_at_on(layer, at).is_some() {
            return Err(Error::Occupied);
        }
        let id = self
            .last_id
            .checked_add(1)
            .and_then(UnitId::new)
            .ok_or(Error::UnitIdsExhausted)?;
        self.last_id = id.get();
        if self.participants & bit == 0 {
            self.credits[usize::from(player.0)] = STARTING_CREDITS;
            self.participants |= bit;
        }
        self.units.insert(
            id,
            Unit {
                kills: 0,
                tower_reload: 0,
                belt: None,
                flank_rounds: 0,
                linked_guns: 1,
                self_repair: 0,
                power_off: false,
                sell_ticks: 0,
                layer,
                id,
                player,
                pos: at,
                hp: role.max_hp(),
                charge: 0,
                shield_ticks: 0,
                temperature: 0,
                cooling: 0,
                electronic_damage: 0,
                independent_damage: 0,
                rounds: 0,
                ammo_ticks: 0,
                travel_progress: 0,
                air: AirDefense::default(),
                flight: None,
                check: None,
                combat: Combat {
                    max_hp: role.max_hp(),
                    ..Combat::STOCK
                },
                role,
            },
        );
        Ok(id)
    }

    pub(crate) fn set_linked_guns(&mut self, id: UnitId, count: u8) -> Result<(), Error> {
        if self.tick != 0 || !self.generic_skirmish() {
            return Err(Error::InvalidProfile);
        }
        let unit = self.units.get_mut(&id).ok_or(Error::UnknownUnit)?;
        if !unit.accepts_linked_guns(count) {
            return Err(Error::InvalidProfile);
        }
        unit.linked_guns = count;
        Ok(())
    }

    pub(crate) fn set_initial_profile(
        &mut self,
        unit: UnitId,
        combat: Combat,
        percent: u8,
    ) -> Result<(), Error> {
        if self.tick != 0
            || self.builder_skirmish()
            || self.ed_campaign()
            || self.lc()
            || !(1..=100).contains(&percent)
        {
            return Err(Error::InvalidInitialHp);
        }
        let floor = self.ambient_temperature(combat.max_temperature);
        let placed = self.units.get_mut(&unit).ok_or(Error::UnknownUnit)?;
        if !combat.valid(!matches!(
            placed.role,
            Role::Vehicle { .. } | Role::Lc(..) | Role::Grid(..)
        )) || placed.building().is_some() && combat.travel != Travel::Instant
            || matches!(placed.role,Role::Lc(site,_) if !site.valid(combat))
            || matches!(placed.role,Role::Grid(site,_) if !site.valid(combat))
        {
            return Err(Error::InvalidProfile);
        }
        if placed.is_ship()
            || (placed.linked_guns != 1 || placed.self_repair != 0) && placed.combat != combat
        {
            return Err(Error::InvalidProfile);
        }
        placed.equip_initial(combat, percent, floor);
        self.refresh_vision();
        Ok(())
    }

    #[cfg(test)]
    fn set_initial_hp(&mut self, unit: UnitId, percent: u8) -> Result<(), Error> {
        let profile = self.unit(unit).ok_or(Error::UnknownUnit)?.combat;
        self.set_initial_profile(unit, profile, percent)
    }

    /// Ground and naval combatants can keep a route during combat. Aircraft
    /// have their own landing orders, and builders and carriers never fire.
    pub fn can_attack_move(&self, id: UnitId) -> bool {
        self.unit(id)
            .is_some_and(|unit| self.eligible_to_advance(unit))
    }

    fn eligible_to_advance(&self, unit: &Unit) -> bool {
        (self.generic_skirmish() || self.builder_skirmish())
            && matches!(unit.role, Role::Vehicle { .. })
            && !unit.is_aircraft()
            && !unit.is_carrier()
            && (unit.can_attack_ground() || unit.anti_air_damage().is_some())
    }

    fn validate_order(&self, unit: &Unit, order: Order) -> Result<(), Error> {
        self.validate_with_sight(unit, order, None)
    }

    fn validate_with_sight(
        &self,
        unit: &Unit,
        order: Order,
        sight: Option<&World>,
    ) -> Result<(), Error> {
        let destination = |to| planning::provisional(sight, unit, to) || self.can_stand(unit, to);
        if self.tutorial_ed2()
            && order != Order::Idle
            && (unit.player != Player(1) || !matches!(order, Order::Move(_) | Order::Attack(_)))
        {
            return Err(Error::WrongUnitType);
        }
        match order {
            Order::Attack(target)
                if unit.is_builder()
                    || unit.is_carrier()
                    || (self.tutorial_ucs()
                        || self.conquest()
                        || self.ed_campaign()
                        || self.lc())
                        && unit.weapon_damage().is_none()
                        && unit.anti_air_damage().is_none()
                        && !self.lc4_can_capture(unit, target) =>
            {
                Err(Error::WrongUnitType)
            }
            Order::Harvest(_)
                if unit.layer == Layer::Tunnel
                    || (self.tutorial_ucs() || self.timed_ed_economy())
                        && unit.player != Player(1)
                    || unit.is_ship()
                    || unit.is_aircraft()
                    || unit.is_builder()
                    || self.conquest()
                        && (!(self.siege()
                            || self.ucs5()
                            || self.ucs6()
                            || self.ucs7()
                            || self.ucs8()
                            || self.coalition.is_some())
                            || unit.player != Player(1)
                            || self.siege_escort(unit.id).is_some())
                    || self.ed3()
                    || self.lc()
                    || (self.recipe_for(unit.player).is_some() && !unit.is_carrier()) =>
            {
                Err(Error::WrongUnitType)
            }
            Order::Rally(to) if self.ed7() && !self.ed7_can_rally(unit, to) => {
                Err(Error::WrongUnitType)
            }
            Order::Rally(to) if self.ed10() && !self.ed10_can_rally(unit, to) => {
                Err(Error::WrongUnitType)
            }
            Order::Rally(to) if self.ed9() && !self.ed9_can_rally(unit, to) => {
                Err(Error::WrongUnitType)
            }
            Order::Rally(to) if self.ed8() && !self.ed8_can_rally(unit, to) => {
                Err(Error::WrongUnitType)
            }
            Order::Rally(to) if self.ed6() && !self.ed6_can_rally(unit, to) => {
                Err(Error::WrongUnitType)
            }
            Order::Attack(target) if self.lc9_is_ion(unit.id) && self.lc9_hq() != Some(target) => {
                Err(Error::WrongUnitType)
            }
            Order::Rally(to) if self.lc10() && !self.lc10_rally_valid(unit, to) => {
                Err(Error::WrongUnitType)
            }
            Order::Rally(to) if self.lc9() && !self.lc9_rally_valid(unit, to) => {
                Err(Error::WrongUnitType)
            }
            Order::Rally(to) if self.lc8() && !self.lc8_rally_valid(unit, to) => {
                Err(Error::WrongUnitType)
            }
            Order::Rally(to) if self.lc7() && !self.lc7_can_rally(unit, to) => {
                Err(Error::WrongUnitType)
            }
            Order::Rally(to) if self.lc6() && !self.lc6_can_rally(unit, to) => {
                Err(Error::WrongUnitType)
            }
            Order::Rally(to) if self.lc5() && !self.lc5_can_rally(unit, to) => {
                Err(Error::WrongUnitType)
            }
            Order::Rally(to) if self.lc4() && !self.lc4_can_rally(unit, to) => {
                Err(Error::WrongUnitType)
            }
            Order::Rally(to) if self.coalition.is_some() && !self.ucs9_can_rally(unit, to) => {
                Err(Error::WrongUnitType)
            }
            Order::Rally(to) if self.ucs8() && !self.ucs8_can_rally(unit, to) => {
                Err(Error::WrongUnitType)
            }
            Order::Rally(to) if self.ucs7() && !self.ucs7_can_rally(unit, to) => {
                Err(Error::WrongUnitType)
            }
            Order::Rally(to) if self.ucs6() && !self.ucs6_can_rally(unit, to) => {
                Err(Error::WrongUnitType)
            }
            Order::Rally(_) if self.ucs5() && !self.ucs5_can_rally(unit) => {
                Err(Error::WrongUnitType)
            }
            Order::Rally(_)
                if !self.ucs5()
                    && !self.ucs7()
                    && !self.ucs8()
                    && self.coalition.is_none()
                    && !self.ucs6()
                    && !self.ed6()
                    && !self.ed7()
                    && !self.ed8()
                    && !self.ed9()
                    && !self.ed10()
                    && !self.lc_scripted_side()
                    && (unit.player != Player(0)
                        || self.lc3()
                        || (self.ed_campaign() || self.lc2() || self.siege())
                            && unit.combat.weapon.is_none()
                        || self.ed3() && !self.ed3_arrival(unit).is_some_and(|n| n >= 3)
                        || !self.lc()
                            && !self.ed3()
                            && !self.ed4()
                            && !self.ed5()
                            && !self.siege()
                            && self
                                .reinforcements
                                .is_none_or(|p| !p.contains(&unit.combat))) =>
            {
                Err(Error::WrongUnitType)
            }
            Order::Enter(_)
                if self.tutorial_ed1()
                    && unit.layer == Layer::Tunnel
                    && self.passage_done() < 4 =>
            {
                Err(Error::Blocked)
            }
            Order::Enter(to) if !self.gates.contains(&to) || !unit.can_enter() => {
                Err(Error::Blocked)
            }
            Order::AttackMove(_) | Order::Patrol { .. } if !self.eligible_to_advance(unit) => {
                Err(Error::WrongUnitType)
            }
            Order::Patrol { to, back }
                if to == back
                    || to == unit.pos
                    || !destination(to)
                    || !self.can_stand(unit, back) =>
            {
                Err(Error::Blocked)
            }
            Order::Move(to) | Order::Rally(to) | Order::AttackMove(to) if !destination(to) => {
                Err(Error::Blocked)
            }
            Order::Route(route) => self.validate_route(unit, route, destination),
            Order::Harvest(at) => sight.unwrap_or(self).validate_harvest(
                unit,
                at,
                planning::provisional(sight, unit, at),
            ),
            Order::Attack(target) => {
                // A target can leave view or die between the displayed tick
                // and the boundary. Only execution consults that later state.
                let shown = sight.unwrap_or(self);
                let enemy = shown.unit(target).ok_or(Error::UnknownUnit)?;
                if unit.layer != enemy.layer || !shown.visible_unit(unit.player, enemy) {
                    return Err(Error::UnknownUnit);
                }
                if self.tutorial_ed2() {
                    return self
                        .salvage_action(unit, enemy)
                        .then_some(())
                        .ok_or(Error::WrongUnitType);
                }
                if !self.hostile(unit.player, enemy.player) {
                    return Err(Error::FriendlyTarget);
                }
                if !unit.can_attack(enemy) && !self.lc4_can_capture(unit, target) {
                    return Err(Error::WrongUnitType);
                }
                Ok(())
            }
            _ => Ok(()),
        }
    }

    /// Rejecting a command leaves the previous one in effect.
    pub fn issue(&mut self, player: Player, command: Command) -> Result<(), Error> {
        self.issue_with_sight(player, command, None)
    }

    fn issue_with_sight(
        &mut self,
        player: Player,
        command: Command,
        sight: Option<&World>,
    ) -> Result<(), Error> {
        if self.finished() {
            return Err(Error::Finished);
        }
        if self.tutorial_ed2() {
            if player != Player(1) {
                return Err(Error::WrongOwner);
            }
            if let Command::Produce { unit } = command {
                return self.salvage_sell(unit);
            }
        }
        if self.tutorial_ed1()
            && !matches!(
                command,
                Command::Stop { .. }
                    | Command::Move { .. }
                    | Command::Enter { .. }
                    | Command::Shaft { .. }
            )
        {
            return Err(Error::WrongUnitType);
        }
        if self.ucs6() && player == ucs6::TRUCKS
            || (self.lc_scripted_side() || self.lc7()) && player == Player(2)
        {
            return Err(Error::WrongUnitType);
        }
        if self.ed7() && self.tick < 878 || self.ed10() && player == Player(1) && self.tick < 1324 {
            return Err(Error::Busy);
        }
        let (id, order) = match command {
            Command::FactoryDesign { unit, alternate } => {
                return self.set_factory_choice(player, unit, alternate);
            }
            Command::RepeatProduction { unit, enabled } => {
                return self.set_repeat_production(player, unit, enabled);
            }
            Command::CancelProduction { unit } => return self.cancel_production(player, unit),
            Command::CancelConstruction { unit } => return self.cancel_construction(player, unit),
            Command::Rally { unit, to } => return self.set_rally(player, unit, to, sight),
            Command::GuardIdle { enabled } => return self.set_guard_idle(player, enabled),
            Command::PauseProduction { paused } => {
                return self.set_production_paused(player, paused);
            }
            Command::Sell { unit, enabled } => return self.set_sale(player, unit, enabled),
            Command::Power { unit, enabled } => return self.set_power(player, unit, enabled),
            Command::Give { to, amount } => return self.give(player, to, amount),
            Command::Orbit { building, at } => return self.orbit_order(player, building, at),
            Command::Dispatch { unit } => return self.dispatch(player, unit),
            Command::Shaft { unit, at } => return self.start_shaft(player, unit, at),
            Command::Construct { unit, at, building } => {
                return self.construct(player, unit, building, at);
            }
            Command::Produce { unit } if self.lc4() => return self.lc4_produce(player, unit),
            Command::Produce { unit } => return self.queue_vehicle(player, unit),
            Command::ProduceCourier { unit } => return self.queue_courier(player, unit),
            Command::Harvest { at, .. } if !sight.unwrap_or(self).visible(player, at) => {
                return Err(Error::NoResources);
            }
            Command::Harvest { unit, at } => (unit, Order::Harvest(at)),
            Command::Stop { unit } => (unit, Order::Idle),
            Command::Enter { unit, to } => (unit, Order::Enter(to)),
            Command::Move { unit, to } => (unit, Order::Move(to)),
            Command::Waypoint { unit, to } => (unit, self.waypoint_order(player, unit, to)?),
            Command::AttackMove { unit, to } => (unit, Order::AttackMove(to)),
            Command::Patrol { unit, to } => {
                let back = self.unit(unit).ok_or(Error::UnknownUnit)?.pos;
                (unit, Order::Patrol { to, back })
            }
            Command::Attack { unit, target } => (unit, Order::Attack(target)),
        };
        let unit = self.unit(id).ok_or(Error::UnknownUnit)?;
        if self.lc10_scripted(id) {
            return Err(Error::WrongUnitType);
        }
        if unit.player != player {
            return Err(Error::WrongOwner);
        }
        if unit.construction().is_some()
            || self.shaft_busy(id)
            || self.quake_gun(id)
            || self.lc4_fixed(unit)
        {
            return Err(Error::Busy);
        }
        if unit.building().is_some() {
            return Err(Error::WrongUnitType);
        }
        self.validate_with_sight(unit, order, sight)?;
        if unit.order() != order {
            self.redirect_transfer(id);
        }
        self.lc4_redirect(id, order);
        if self.tutorial_ed2() {
            self.salvage_redirect(id, order);
        }
        let unit = self.units.get_mut(&id).ok_or(Error::UnknownUnit)?;
        let (Role::Vehicle { order: active, .. } | Role::Builder { order: active, .. }) =
            &mut unit.role
        else {
            return Err(Error::WrongUnitType);
        };
        if order == Order::Idle {
            unit.travel_progress = 0;
        }
        if *active != order {
            *active = order;
            unit.interrupt_fire();
        }
        if order != Order::Idle {
            self.cancel_service(id);
        }
        Ok(())
    }

    /// Only contested skirmishes can end. A draw requires that the remaining
    /// units and production cannot inflict lethal damage.
    pub fn finished(&self) -> bool {
        if self.tutorial_ed2()
            || self.lc()
            || self.is_ucs()
            || self.ed_campaign()
            || self.participants.count_ones() < 2
        {
            return false;
        }
        if self.winner().is_some() {
            return true;
        }
        // A dead launcher may still have a lethal volley on the way.
        if self.projectiles.iter().any(projectile::Shot::lethal) {
            return false;
        }
        if self.builder_skirmish() {
            return !self.units().any(|u| {
                u.weapon_damage().is_some()
                    && !u.ion_weapon()
                    && !u.electronics_permanent()
                    && (!matches!(u.role, Role::Building(Building::Tower, _))
                        || self.tower_can_engage(u))
            }) && !self.sale_can_eliminate_side()
                && !self.players().any(|player| self.can_arm(player));
        }
        if self.separated_by_water() {
            return true;
        }
        if self.units().any(|u| u.building().is_none()) {
            return self.generic_skirmish() && self.aviation_stalemate();
        }
        // Fixed defenses can finish the battle even with no mobile
        // units and no credits left for a new factory order.
        let mut grid = None;
        if self.generic_skirmish()
            && self.units().any(|u| {
                (u.building() == Some(Building::Tower)
                    || u.grid_kind().is_some_and(|k| k.guns() != 0)
                        && grid
                            .get_or_insert_with(|| self.potential_grid_power(None))
                            .contains(&u.id)
                    || u.lc_guns() != 0 && self.can_power_lc_tower(u))
                    && self.tower_can_engage(u)
            })
        {
            return false;
        }
        // Only immobile bases remain. An obstructed exit can never clear
        // unless some other base can deploy a vehicle first.
        let occupied: BTreeSet<_> = self.units().flat_map(Unit::reserved_tiles).collect();
        let spare = self.potential_spare_id();
        !self.units().any(|unit| {
            let Some((queued, _)) = self.combat_production(unit) else {
                return false;
            };
            if !self.can_power_factory(unit)
                || queued == 0
                    && (!spare
                        || self.potential_credits(unit.player)
                            < u64::from(self.vehicle_cost(unit.id)))
            {
                return false;
            }
            production::exits(unit.footprint(), unit.pos)
                .any(|exit| self.standable(exit) && !occupied.contains(&exit))
        })
    }

    /// In a team game return the lowest surviving slot on the winning
    /// side. Use winning_team() for the team number.
    pub fn winner(&self) -> Option<Player> {
        if self.lc() || self.is_ucs() || self.ed_campaign() || self.participants.count_ones() < 2 {
            return None;
        }
        let player = self.units().next()?.player;
        let side = self.team_mask(player);
        if self.projectiles.iter().any(|s| s.threatens(side)) {
            return None;
        }
        if self.has_teams() {
            return self
                .units()
                .map(Unit::player)
                .try_fold(player, |lowest, slot| {
                    if side & slot.bit().ok()? == 0 {
                        return None;
                    }
                    Some(Player(lowest.0.min(slot.0)))
                });
        }
        self.units()
            .all(|unit| unit.player == player)
            .then_some(player)
    }

    /// A terminal mission event may occur in the middle of a network turn.
    /// Pad the turn without moving a vehicle away from the mission exit.
    pub(crate) fn advance_clock(&mut self) -> Result<(), Error> {
        self.increment_clock()?;
        self.projectiles.clear();
        self.refresh_temperature();
        Ok(())
    }

    fn increment_clock(&mut self) -> Result<(), Error> {
        let night = self.night();
        self.tick = self.tick.checked_add(1).ok_or(Error::TicksExhausted)?;
        // Update before pathfinding. This also covers mission turn padding
        // where the clock advances without another movement or firing pass.
        if night != self.night() {
            self.refresh_vision();
        }
        if let Some(d) = &mut self.finale {
            d.building_lost = false;
        }
        if let Some(d) = &mut self.demolition {
            d.losses = (false, false);
        }
        if let Some(d) = &mut self.defection {
            d.losses = (false, false);
        }
        if let Some(f) = &mut self.fleet {
            f.losses = (false, false);
        }
        if let Some(r) = &mut self.rescue {
            r.losses = (false, false);
        }
        if let Some(r) = &mut self.raid {
            r.losses = (false, false);
        }
        if let Some(p) = &mut self.pact {
            p.loss = false;
        }
        self.shots.clear();
        self.underground_shots.clear();
        self.shot_sources.clear();
        self.projectile_impacts.clear();
        self.destructions.clear();
        if self.lc() && !self.lc7() && self.tick == 1 {
            self.credits[0] = self.starting_credits(0);
            self.credits[1] = self.starting_credits(1);
            if self.lc5() {
                self.credits[2] = self.starting_credits(2);
            }
        }
        if self.scenario == Scenario::UcsDefense && self.tick == 40_000 {
            // The LC attackers have no surface production or harvesting.
            self.credits[0] = self.starting_credits(0);
        }
        Ok(())
    }

    /// Keep consuming ticks after victory so peers can finish the same turn.
    pub fn step(&mut self) -> Result<(), Error> {
        // Weather changes after the last shot, including on a phase boundary.
        let light = self.ambient_temperature(345);
        self.increment_clock()?;
        if !self.finished() {
            if self.lc5() {
                self.tick_lc5();
            }
            let destination = self.transporter().and_then(|u| {
                if let Order::Move(at) = u.order() {
                    Some(at)
                } else {
                    None
                }
            });
            for unit in self.units.values_mut() {
                unit.cool(light);
                unit.recover_electronics();
            }
            self.move_and_supply();
            self.deliver_ammo();
            if self.tutorial_ed1() {
                self.tick_passage(destination);
            }
            if self.fog_enabled() {
                self.refresh_vision();
            }
            if self.tutorial_ed2() {
                self.tick_salvage()
            } else {
                self.fire();
            }
            self.tick_shaft();
            if self.ed3() {
                self.tick_repairs();
            } else if !self.lc_outposts() {
                if self.lc() {
                    self.tick_lc_mines();
                } else {
                    self.tick_harvest();
                }
                if !self.finished() {
                    self.tick_construction();
                    self.tick_factories();
                    if self.has_orbit() {
                        self.tick_orbit();
                    }
                }
            }
        }
        if self.ed4() {
            self.tick_ed4_cargo();
        } else if self.ucs7() {
            self.tick_ucs7_cargo();
        } else if self.shipment.is_some() {
            self.tick_pad_cargo()?;
        }
        self.refresh_temperature();
        if !self.projectiles.is_empty() && self.finished() {
            self.projectiles.clear();
        }
        self.prune_factory_vehicles();
        self.refresh_vision();
        Ok(())
    }

    // Use the production exit convention in place of a mesh landing socket.
    // Check after movement, casualties, construction and vehicle launches.
    fn unloading_tile(&self, pad: UnitId, reserve_sites: bool) -> Option<Pos> {
        let unit = self.unit(pad)?;
        production::exits(unit.footprint(), unit.pos).find(|&at| {
            self.standable(at)
                && !self.units().any(|u| {
                    !u.airborne()
                        && u.layer == Layer::Surface
                        && (u.occupies(at)
                            || reserve_sites && u.construction_tiles().any(|p| p == at))
                })
        })
    }

    fn fire(&mut self) {
        for unit in self.units.values_mut() {
            if !unit.electronics_offline() {
                unit.recharge();
                unit.refill_ammo();
            }
        }
        let mut hits = Vec::new();
        let mut shooters = BTreeSet::new();
        let mut flanks_only = BTreeSet::new();
        self.tick_quake(&mut hits, &mut shooters);
        self.advance_projectiles(&mut hits);
        if let Some(m) = &mut self.golan {
            m.recover();
        }
        self.lc4_bomb(&mut hits, &mut shooters);
        let mut auxiliary_shots = BTreeSet::new();
        let mut checks = BTreeMap::new();
        let powered = if self.generic_skirmish() {
            let mut sites = self.placed_lc_power();
            sites.extend(self.grid_power());
            Some(sites)
        } else {
            (self.scenario == Scenario::Lc && self.tick >= 94).then(|| self.lc_power().0)
        };
        for (&id, unit) in &self.units {
            if unit.electronics_offline() || unit.belt_empty() {
                continue;
            }
            let (target, from, guns) = match unit.role {
                Role::Vehicle {
                    order: Order::Attack(target),
                    ..
                } => (target, unit.pos, 1),
                _ if self.seeks_targets(unit)
                    || matches!(unit.role, Role::Building(Building::Tower, _)) =>
                {
                    let Some(target) = self.advance_target(unit) else {
                        continue;
                    };
                    (target, unit.pos, 1)
                }
                Role::Grid(site, _)
                    if site.kind.guns() > 0
                        && powered.as_ref().is_some_and(|p| p.contains(&id)) =>
                {
                    let Some(target) = self.advance_target(unit) else {
                        continue;
                    };
                    (
                        target,
                        unit.closest_tile(self.units[&target].pos),
                        site.kind.guns(),
                    )
                }
                Role::Lc(site, _)
                    if site.guns > 0 && powered.as_ref().is_some_and(|p| p.contains(&id)) =>
                {
                    if self.generic_skirmish() {
                        let Some(target) = self.advance_target(unit) else {
                            continue;
                        };
                        let from = unit.closest_tile(self.units[&target].pos);
                        // A shared rocket path retains the number of launchers.
                        let guns = if unit
                            .combat
                            .weapon
                            .is_some_and(|gun| gun.effect.projectile(true))
                        {
                            1
                        } else {
                            site.guns
                        };
                        (target, from, guns)
                    } else {
                        let Some((target, from)) = self.lc_target(unit) else {
                            continue;
                        };
                        (target, from, site.guns)
                    }
                }
                _ => continue,
            };
            if self.lc4_can_capture(unit, target) {
                continue;
            }
            let enemy = &self.units[&target];
            let impact = enemy.closest_tile(from);
            if (unit.is_aircraft() && !unit.in_flight()) || !unit.can_attack(enemy) {
                continue;
            }
            if !unit.range_against(enemy).includes(from, impact) {
                if let Some(check) = self.chase_check(unit, enemy) {
                    checks.insert(id, check);
                }
                continue;
            }
            let auxiliary = unit.air.separate().filter(|_| enemy.airborne());
            let supplied = self
                .supply
                .as_ref()
                .is_none_or(|d| !d.dry(unit, auxiliary.is_some()));
            let (fire, check) = unit.check_fire(target, auxiliary, supplied);
            if let Some(check) = check {
                checks.insert(id, check);
            }
            let weapon = auxiliary.or(unit.combat.weapon);
            let (damage, rounds, harm) =
                if let Some(beam) = weapon.filter(|gun| matches!(gun.effect, Effect::Beam(_))) {
                    let pulse = beam.beam_damage(check);
                    if pulse == 0 && !fire {
                        continue;
                    }
                    (pulse, beam.rounds, beam.harm)
                } else if !fire {
                    continue;
                } else if let Some(weapon) = weapon {
                    let gun = weapon.at_rank(unit.rank());
                    (gun.damage, gun.rounds, gun.harm)
                } else {
                    // Random() in src/natives_mission.cpp. One draw per arena shot.
                    debug_assert!(unit.arena_gun());
                    (24 + Self::next_random(&mut self.random) % 8, 1, 2)
                };
            // Keep the ordered target for aim and retry timing. Only a
            // successful launch can spend ammunition or restart reload.
            let (target, impact) = if self.traces_surface(unit, enemy) {
                match self.first_contact(unit, from, impact) {
                    Some(screen::Contact::Unit(hit, at))
                        if self.hostile(unit.player, hit.player) =>
                    {
                        (hit.id, at)
                    }
                    Some(_) => {
                        // A blocked launch starts only the failed check.
                        // Leaving the full beam hold here would generate
                        // unpaid pulses after the lane clears. Once
                        // launched, cover blocks just the current pulse.
                        if fire
                            && weapon.is_some_and(|w| matches!(w.effect, Effect::Beam(_)))
                            && let Some(retry) = unit.check_fire(target, auxiliary, false).1
                        {
                            checks.insert(id, retry);
                        }
                        continue;
                    }
                    None => (target, impact),
                }
            } else {
                (target, impact)
            };
            // Identical integral mounts share aim and recharge, but shields
            // and armor absorb each hit separately.
            let effect = weapon.map_or(Effect::Direct, |w| w.effect);
            // A rocket path carries its own mount count until impact.
            // Beams deliver one independent hit per mount on every pulse.
            let guns = if auxiliary.is_none() && matches!(effect, Effect::Beam(_)) {
                guns * unit.linked_guns
            } else {
                guns
            };
            // Resolve each tube against armor separately. Remember which
            // mounts fired before the casualty pass removes their targets.
            let heavy = unit.grid_kind() == Some(GridKind::EdHeavy);
            if heavy && (enemy.airborne() || unit.belt.is_some_and(|b| b.remaining == 0)) {
                flanks_only.insert(id);
            }
            for slot in 0..guns {
                let damage = match slot {
                    0 if heavy && flanks_only.contains(&id) => continue,
                    0 => damage,
                    _ if heavy && unit.flank_rounds == 0 => continue,
                    _ if heavy => grid::FLANK_DAMAGE,
                    _ => damage,
                };
                if let Some(m) = self.golan.as_mut().filter(|m| m.hits_hq(id, target)) {
                    m.strike(damage);
                } else if let Some(gun) = weapon.filter(|w| {
                    w.effect
                        .projectile(self.generic_skirmish() || self.builder_skirmish())
                }) {
                    self.projectiles
                        .push(projectile::Shot::launch(unit, from, impact, gun, enemy));
                    continue;
                } else {
                    hits.push(Volley {
                        source: id,
                        effect,
                        target,
                        damage,
                        rounds,
                        harm,
                    });
                }
                let shots = match unit.layer {
                    Layer::Tunnel => &mut self.underground_shots,
                    Layer::Surface => &mut self.shots,
                };
                let beam = match effect {
                    Effect::Beam(kind) => Some(kind),
                    _ => None,
                };
                self.shot_sources.push(ShotActors {
                    layer: unit.layer,
                    source: id,
                    target: Some(target),
                    beam,
                });
                shots.push((from, impact));
            }
            // Follow-up pulses do not spend ammunition or restart reload.
            if !fire {
                continue;
            }
            if auxiliary.is_some() {
                auxiliary_shots.insert(id);
            } else {
                shooters.insert(id);
            }
        }
        // Commit all shots before casualties. Resolve expanding waves first,
        // then conventional hits in shooter ID order for armor and shields.
        let mut electrical = Vec::new();
        let had_hits = !hits.is_empty();
        let mut kills = Vec::new();
        let promotions = self.generic_skirmish() || self.builder_skirmish();
        for hit in hits {
            let target = self.units.get_mut(&hit.target).expect("live volley target");
            if matches!(hit.effect, Effect::Ion(_)) {
                let penetrating = target.penetration(hit.damage, 5);
                if penetrating != 0 {
                    electrical.push((hit.target, penetrating.saturating_mul(10), hit.effect));
                }
                continue;
            }
            let alive = target.hp != 0;
            if hit.effect == Effect::Beam(Beam::Thermal) && target.combat.max_temperature != 0 {
                target.take_heat(hit.damage);
            } else {
                if hit.effect == Effect::Beam(Beam::Electric) && hit.damage > target.charge {
                    electrical.push((hit.target, hit.damage - target.charge, hit.effect));
                }
                target.take_volley(hit.damage, hit.harm, hit.rounds);
            }
            if promotions && alive && target.hp == 0 {
                kills.push((hit.source, target.player));
            }
        }
        // Several volleys can hit the same hull. Record it once, before
        // completed sales use the same casualty cleanup as combat.
        if had_hits {
            self.destructions
                .extend(
                    self.units
                        .values()
                        .filter(|u| u.hp == 0)
                        .map(|u| Destruction {
                            id: u.id,
                            layer: u.layer,
                            tile: u.pos,
                            airborne: u.airborne(),
                        }),
                );
        }
        // Combat on the final countdown tick can still prevent a sale.
        self.tick_sales();
        let mut dead = BTreeSet::new();
        let timed = self.timed_ed_economy();
        self.units.retain(|id, unit| {
            if unit.hp == 0 {
                if timed && unit.player == Player(1) {
                    match unit.building() {
                        Some(Building::Refinery) => {
                            self.ed_losses.refinery(self.ed_sales.remove(id))
                        }
                        Some(Building::Mine) => self.ed_losses.mine(self.ed_mines.remove(id)),
                        _ => {}
                    }
                }
                if let Some(m) = &mut self.relief {
                    m.remove(unit);
                }
                if let Some(m) = &mut self.golan {
                    m.remove(*id);
                }
                if let Some((kind, _, _)) = unit.construction() {
                    self.accounts[usize::from(unit.player.0)].cancelled = Some(kind);
                }
                if let Some(d) = &mut self.demolition {
                    d.losses.0 |= unit.building().is_none();
                    d.losses.1 |= unit.building().is_some();
                }
                if let Some(d) = &mut self.finale {
                    d.building_lost |= unit.building().is_some();
                }
                if let Some(d) = &mut self.defection {
                    d.losses.0 |= unit.building().is_none();
                    d.losses.1 |= unit.building().is_some();
                }
                if let Some(f) = &mut self.fleet {
                    f.losses.0 |= unit.building().is_none();
                    f.losses.1 |= unit.building().is_some();
                }
                if let Some(r) = &mut self.rescue {
                    r.losses.0 |= unit.building().is_none();
                    r.losses.1 |= unit.building().is_some();
                }
                if let Some(r) = &mut self.raid {
                    r.losses.0 |= unit.building().is_none();
                    r.losses.1 |= unit.building().is_some();
                }
                if let Some(p) = &mut self.pact {
                    p.loss |= unit.building().is_some();
                }
                if let Some(orbit) = &mut self.orbit {
                    orbit.waves.remove(id);
                }
                if let Some(d) = &mut self.supply {
                    d.remove(*id);
                }
                if let Some(products) = &mut self.placed_products {
                    products.couriers.remove(id);
                    products.deliveries.remove(*id);
                }
                dead.insert(*id);
                return false;
            }
            if unit.electronics_offline() {
                return true;
            }
            unit.check = checks.remove(id);
            unit.air.tick(auxiliary_shots.contains(id), unit.rank());
            let fired = shooters.contains(id);
            if let Some(d) = &mut self.supply {
                if fired {
                    d.debit(unit, false);
                }
                if auxiliary_shots.contains(id) {
                    d.debit(unit, true);
                }
            }
            if fired {
                unit.spend_ammo(!flanks_only.contains(id));
            }
            let delay = unit.fire_delay();
            let reload = match &mut unit.role {
                Role::Vehicle { reload, .. }
                | Role::Grid(_, reload)
                | Role::Lc(_, lc::PlantState { reload, .. }) => reload,
                // Switching off drops aim but does not reset the mechanical timer.
                Role::Building(Building::Tower, _) => &mut unit.tower_reload,
                _ => return true,
            };
            *reload = if fired {
                delay
            } else {
                reload.saturating_sub(1)
            };
            true
        });
        // Award the first lethal hit exactly once, only after simultaneous
        // damage. A dead launcher cannot be promoted by a later impact.
        for (source, victim) in kills {
            if let Some(shooter) = self.unit(source)
                && self.hostile(shooter.player, victim)
                && shooter.can_earn_kills()
            {
                self.units
                    .get_mut(&source)
                    .expect("surviving shooter")
                    .credit_kill();
            }
        }
        // All launches on this tick spend ammunition before a new
        // disability can stop either gun, independent of shooter ID.
        for (id, damage, effect) in electrical {
            // The scripted tunnel guns bind their reload to a moving
            // blast front. They use their own clock.
            if !self.quake_gun(id)
                && let Some(unit) = self.units.get_mut(&id)
            {
                if matches!(effect, Effect::Ion(_)) {
                    unit.ion_hit(damage);
                } else {
                    unit.electric_hit(damage);
                }
            }
        }
        self.clear_dead_targets(&dead);
    }

    fn clear_dead_targets(&mut self, dead: &BTreeSet<UnitId>) {
        self.ed_transfers
            .retain(|id, t| !dead.contains(id) && !dead.contains(&t.site));
        // Clear every reference to a destroyed target before the tick is visible.
        for unit in self.units.values_mut() {
            if unit.check.is_some_and(|c| dead.contains(&c.target)) {
                unit.check = None;
            }
            if let Role::Vehicle { order, .. } = &mut unit.role
                && matches!(*order, Order::Attack(target) if dead.contains(&target))
            {
                *order = Order::Idle;
                unit.travel_progress = 0;
            }
        }
    }
}

#[cfg(test)]
pub(crate) mod tests;

#[cfg(test)]
mod travel_test;

#[cfg(test)]
mod abort_tests;
#[cfg(test)]
mod advance_fire_tests;
#[cfg(test)]
mod advance_tests;
#[cfg(test)]
mod guard_tests;
#[cfg(test)]
mod patrol_tests;
#[cfg(test)]
mod waypoint_tests;
