//! Object index for mission placements. Follow the two collections in
//! tools/par.py. Skip data groups and fields the current simulation cannot use.
//! All names use the same byte-preserving conversion as the mission reader.
use crate::mesh::Footprint;
use crate::session::{invalid, take};
use crate::world::{
    AirWeapon, Beam, Building, Combat, Effect, Electronics, IonSpeed, Magazine, Plan, Product,
    Recipe, RocketKind, Shield, Travel, Weapon, WeaponRange,
};
use std::{collections::BTreeMap, io, sync::Arc};

mod airfield;
mod grid;
mod lc;
mod production;
pub use production::GroundDesign;
pub(crate) use production::{placed_factory_shape, valid_factory_shape};
mod research;
mod supply;
mod tower;
pub(crate) use airfield::valid_airfield_shape;
pub(crate) use lc::valid_lc_supply_shape;
pub use lc::{LC_DEFENDER, LC_DEFENDER_GUN, LC7_DEFENDER, LC7_GUN, LC8_DEFENDER, LC8_GUN};
pub use research::{DesignKind, DesignStatus, Research};
pub use supply::{ED_COURIER, ED_SUPPLY_CENTER, EdSupply, SupplyAmmo, SupplyLoad};

const BUILDING: u32 = 0x0001_0101;
const VEHICLE: u32 = 0x00c0_0101;
const BUILDER: u32 = 0x02c0_0101;
const WEAPON: u32 = 0x102;
const REPAIR_PART: u32 = 0x202;
const WORKING_MOUNT: u32 = 0x402;
const AMMUNITION: u32 = 0x10401;
// WorkingMount uses the first pair when empty and the second when loaded.
const ED_ARM_FRAMES: [u32; 4] = [0, 24, 25, 48];
// WeaponValues::target_kinds (src/weapon.cpp), distinct from search categories.
const GROUND: u8 = 1;
const AIR: u8 = 2;

// Fixed UCS mission recipes. The graphics client uses the same hull and
// equipment keys to resolve local artwork for post-deployment units.
pub const UCS_DEFENDER: &str = "UCSUHL1";
pub const UCS_DEFENDER_GUN: &str = "UCSWBHP1";
pub const UCS3_GUARD: &str = "UCSUHL3";
pub const UCS3_GUN: &str = "UCSWBMR3";
pub const UCS5_GUARD: &str = "UCSU4L1";
pub const UCS5_GUN: &str = "UCSWDHG1";
pub const UCS7_BOMBER: &str = "UCSUA32";
pub const UCS7_BOMB: &str = "UCSWAPB2";
pub const UCS7_HARBOR: &str = "UCSBWB";
pub const UCS7_SHIP: &str = "UCSUSS1";
pub const UCS7_MISSILE: &str = "UCSWSMR2";
pub const UCS_BUILDER: &str = "UCSUBU1";
pub const UCS_PLANT: &str = "UCSBPP";
pub const UCS_BASE: &str = "UCSBBA";
pub const UCS_REFINERY: &str = "UCSBRF";
pub const UCS_HARVESTER: &str = "UCSUOH1";
pub const UCS_FACTORY: &str = "UCSBFA";
pub const UCS_LANDING: &str = "UCSBLZ";
pub const UCS_TOWER: &str = "UCSBST";
pub const UCS_TOWER_GUN: &str = "UCSCSCH1";
pub const ED_LANDING: &str = "EDBLZ";
pub const ED_TOWER: &str = "EDBST";
pub const ED_TOWER_GUN: &str = "EDCCH1";

/// Construction vehicle awarded by the first ED Lost Souls mission.
pub const ED_BUILDER: &str = "EDUBU1";

/// Same chassis and two fitted weapons as the ED7 opening heavy tanks.
pub const ED7_TANK: &str = "EDUHT3";
pub const ED7_GUN: &str = "EDWHL3";
pub const ED7_ROCKET: &str = "EDWSR3";

/// Scripted reinforcement design. A saved unit keeps only the resolved
/// combat profile, so artwork can be chosen locally when a fit is unique.
#[derive(Clone, Copy, PartialEq, Eq)]
pub struct Raider {
    pub hull: &'static str,
    pub gun: &'static str,
    pub(crate) combat: Combat,
}

impl Raider {
    pub fn matches(self, unit: &crate::world::Unit) -> bool {
        unit.matches_combat(self.combat)
    }
}

pub struct Parameters {
    research: research::Catalog,
    // Data entries reserve their names in the same index (src/paramfile.cpp).
    entries: BTreeMap<String, Option<Object>>,
    // A reference to any entry in a shield group selects the whole table.
    shields: BTreeMap<String, Arc<[Option<ShieldDesign>]>>,
    // PlayerResearch::start_research chooses level zero of each unlocked
    // group. Preserve parameter ID order, independent of localized names.
    ed: Vec<Design>,
    // Campaign reinforcements use a specified design, including components
    // normally gated by research.
    ucs: Vec<Design>,
    lc: Vec<Design>,
    // Only standalone tables lack an archive. Preserve lookup failures
    // alongside valid masks so each recipe requires just its own buildings.
    footprints: Option<BTreeMap<String, io::Result<Footprint>>>,
}

struct Design {
    name: String,
    group: u32,
    price: u32,
    ticks: u32,
    mask: u32,
    demand: u32,
    capacity: u32,
    reach: u32,
    docks: u32,
    loading_ticks: u32,
    sale_ticks: u32,
    small_tower: bool,
    facility: Option<Box<lc::Facility>>,
}

impl Design {
    fn accepts(&self, part: &Self) -> bool {
        production::masks_match(self.mask, part.mask)
    }
}

#[derive(Clone, Copy)]
struct ShieldDesign {
    shield: Shield,
    price: Option<u32>,
}

// src/building.h BuildingValues. Preserve these for installed buildings
// independently of production unlocks. Only base inspection requires them.
#[derive(Clone, Copy, Debug, Default)]
pub(crate) struct BasePower {
    pub purpose: u32,
    pub demand: u16,
    pub carries: u16,
    pub output: u16,
    pub reach: u16,
    pub source_reach: u16,
}

// PlayerPart::make_transport uses a schema-resolved building link to
// create the inter-level craft. This metadata is independent of combat.
#[derive(Clone, Copy, PartialEq, Eq)]
enum TransportPart {
    Pad,
    Shuttle,
}

fn transport_names(side: u32) -> Option<(&'static str, &'static str)> {
    match side {
        1 => Some((UCS_LANDING, "UCSUTA1")),
        2 => Some((ED_LANDING, "EDUTA1")),
        _ => None,
    }
}

struct Object {
    grid_layout: bool,
    transport: Option<TransportPart>,
    supply: Option<supply::Part>,
    power: Option<BasePower>,
    // Cost and duration for reproducing an installed loadout independent
    // of the unlocked first-level designs in a new skirmish.
    production: Option<(u32, u32)>,
    fit_mask: u32,
    side: u32,
    kind: u32,
    mesh: Option<String>,
    sight: u8,
    // src/unitvalues.h, fields 31 (building purpose) and 38 (vehicle movement).
    purpose: Option<u32>,
    moves: Option<u32>,
    stats: Stats,
}

enum ShieldLevel {
    Requested(i32),
    Installed(i8),
}

enum Stats {
    Hull {
        max_hp: u16,
        self_repair: u16,
        armor: u8,
        max_temperature: u16,
        max_electronics: u32,
        recovers: bool,
        travel: Option<Travel>,
        generator: Option<(String, u32)>,
    },
    Repair {
        flags: u32,
        hp: u32,
        electronics: u32,
    },
    WorkingMount([Option<u32>; 4]),
    Mount {
        ammo: String,
        kind: u32,
        targets: u8,
        distance: u32,
        damage: u32,
        loading: u32,
        mode: u32,
        count: u32,
        auto_refill: Option<(u32, u32)>,
    },
    Shot {
        kind: Option<u32>,
        subkind: Option<u32>,
        speed: Option<u32>,
        harms_area: Option<u32>,
        radius: Option<u32>,
        distance: u32,
        damage: u32,
        burst: u32,
        harm: u32,
    },
    Other,
}

struct Reader<'a>(&'a [u8]);
impl<'a> Reader<'a> {
    fn consume(&mut self, n: usize) -> io::Result<&'a [u8]> {
        let (bytes, rest) = self
            .0
            .split_at_checked(n)
            .ok_or_else(|| invalid("short parameter field"))?;
        self.0 = rest;
        Ok(bytes)
    }

    fn word(&mut self) -> io::Result<u32> {
        Ok(u32::from_le_bytes(take(&mut self.0)?))
    }

    fn string(&mut self) -> io::Result<&'a [u8]> {
        let n = self.word()? as usize;
        self.consume(n)
    }

    fn object(
        &mut self,
        group: u32,
        name: &str,
        designs: Option<&mut Vec<Design>>,
        side: u32,
        shields: &mut Vec<Option<ShieldDesign>>,
        unlocked: bool,
    ) -> io::Result<Option<Object>> {
        let kinds = self.string()?;
        let mut values = [None; 66];
        let mut mesh = None;
        let mut reference = None;
        let mut integral = [None; 4];
        let mut plant_link = None;
        let mut transport_link = false;
        for (index, &tag) in kinds.iter().enumerate() {
            if tag != 0 {
                let name = self.string()?;
                if index == 67 {
                    // src/schema.cpp resolves 0x10c into 0x110.
                    transport_link = transport_names(side)
                        .is_some_and(|(_, craft)| name.eq_ignore_ascii_case(craft.as_bytes()));
                } else if index == 1 {
                    mesh = Some(name);
                } else if index == 24 {
                    reference = Some(name);
                } else if index == 54 {
                    plant_link = Some(name);
                } else if matches!(index, 34 | 36 | 38 | 40) {
                    integral[(index - 34) / 2] = Some(name);
                }
            } else {
                let value = self.word()?;
                if let Some(slot) = values.get_mut(index) {
                    *slot = Some(value);
                }
            }
        }
        if group == 7 {
            // Preserve even unusable levels: skipping one would renumber
            // higher shields. Reject a bad entry if a unit requests it.
            shields.push(values[1].zip(values[2]).and_then(|(capacity, period)| {
                let shield = Shield {
                    capacity: capacity.try_into().ok()?,
                    period: period.try_into().ok()?,
                };
                shield.valid().then_some(ShieldDesign {
                    shield,
                    price: values[0],
                })
            }));
        }
        if matches!(group, 7..=10) {
            return Ok(None);
        }
        if kinds.len() < 14 {
            return Err(invalid("short parameter object"));
        }
        let word =
            |i: usize| values[i].ok_or_else(|| invalid(format!("missing numeric parameter {i}")));
        let kind = word(0)?;
        // CActive::own_sight_range and Mount::own_sight_range. The circle
        // table has 32 rows, indexed in cells of four tiles.
        let sight = if kind & VEHICLE == VEHICLE || kind & BUILDING == BUILDING {
            word(21)?
        } else if matches!(kind, WEAPON | REPAIR_PART | WORKING_MOUNT | 0x802 | 0x2002) {
            word(14)?
        } else {
            0
        };
        if sight > 31 {
            return Err(invalid("invalid sight radius"));
        }
        let purpose = values[31];
        let moves = values[38];
        // tools/par.py KIND_SIZES. Derived classes inherit the whole prefix,
        // including the fields beyond those used in a skirmish.
        if kind == WORKING_MOUNT && kinds.len() < 23 {
            return Err(invalid("short working mount"));
        }
        if kind & BUILDING == BUILDING {
            if kinds.len() < 82 {
                return Err(invalid("short building entry"));
            }
            if purpose.is_none() {
                return Err(invalid("building has no purpose"));
            }
        }
        let travel = if kind & VEHICLE == VEHICLE {
            if kinds.len() < 49 {
                return Err(invalid("short vehicle entry"));
            }
            // src/unitvalues.h VALUE_SPEEDS / VALUE_MOVES. The first four
            // speeds cover ordinary ground, pavement, rough ground and shore.
            let flags = word(38)?;
            let domain = (flags >> 3) & 7;
            let time = |n| u16::try_from(n).map_err(|_| invalid("vehicle travel overflow"));
            // Zero disables a depth. LCUTD has the hover class but neither
            // speed, so it uses the ordinary dry profile.
            let (shallow, deep) = if matches!(domain, 1 | 2) {
                (time(word(35)?)?, time(word(36)?)?)
            } else {
                (0, 0)
            };
            let travel = match domain {
                0 | 1 => {
                    let straight = time(word(31)?)?;
                    // Preserve missing overrides. A custom hovercraft may
                    // use either land or shallow-water timing on a shore.
                    let paved = time(word(32)?)?;
                    let shore = time(word(34)?)?;
                    // Rust keeps dry tiles traversable for custom profiles
                    // with an unset rough speed. Water still requires its
                    // own nonzero speed for each depth.
                    let rough = match time(word(33)?)? {
                        0 => straight,
                        ticks => ticks,
                    };
                    if shallow != 0 || deep != 0 {
                        Travel::Amphibious {
                            straight,
                            paved,
                            rough,
                            shore,
                            shallow,
                            deep,
                        }
                    } else {
                        Travel::Vehicle {
                            straight,
                            paved,
                            rough,
                            shore,
                        }
                    }
                }
                2 => Travel::Ship { shallow, deep },
                3..=5 => Travel::vehicle(time(word(37)?)?),
                _ => return Err(invalid("unknown vehicle movement class")),
            };
            if matches!(travel, Travel::Vehicle { straight: 0, .. }) && flags & 0x1000 != 0 {
                // MOVES_PUT_ANYWHERE also marks stationary flags.
                None
            } else if travel.valid() {
                Some(travel)
            } else {
                return Err(invalid("invalid vehicle travel time"));
            }
        } else {
            Some(Travel::Instant)
        };
        // UnitValue, WeaponValues and AmmunitionValues in src/unitvalues.h,
        // src/weapon.h and src/shot.h. Resolve names after all groups load.
        let stats = if kind & VEHICLE == VEHICLE || kind & BUILDING == BUILDING {
            let max_hp = u16::try_from(word(14)?).map_err(|_| invalid("hit points overflow"))?;
            // CActive enables repair only for a positive signed VALUE_REPAIR.
            let repair = (word(15)? as i32).max(0);
            let self_repair = u16::try_from(repair).map_err(|_| invalid("self-repair overflow"))?;
            let armor = word(16)?;
            if max_hp == 0 || armor > 100 {
                return Err(invalid("invalid hit points or armor"));
            }
            Stats::Hull {
                max_hp,
                self_repair: self_repair.min(max_hp),
                armor: armor as u8,
                max_temperature: u16::try_from(word(17)?)
                    .map_err(|_| invalid("maximum temperature overflow"))?,
                max_electronics: word(18)?,
                recovers: word(19)? & 1 != 0,
                travel,
                generator: match reference.filter(|name| !name.is_empty()) {
                    Some(name) if name.len() > 255 || name.contains(&0) => {
                        return Err(invalid("invalid shield group name"));
                    }
                    Some(name) => Some((
                        name.iter()
                            .map(|c| char::from(c.to_ascii_lowercase()))
                            .collect(),
                        word(26)?,
                    )),
                    None => None,
                },
            }
        } else if kind == REPAIR_PART {
            Stats::Repair {
                flags: word(19)?,
                hp: word(20)?,
                electronics: word(21)?,
            }
        } else if kind == WORKING_MOUNT {
            // Defer validation until a mission selects this carrier.
            Stats::WorkingMount([values[19], values[20], values[21], values[22]])
        } else if kind == WEAPON {
            if kinds.len() < 37 {
                return Err(invalid("short weapon"));
            }
            let name = reference.ok_or_else(|| invalid("missing ammunition name"))?;
            if name.len() > 255 || name.contains(&0) {
                return Err(invalid("invalid ammunition name"));
            }
            let firing = word(26)?;
            let targets = (word(27)? & 3) as u8;
            if targets == 0 || !matches!(firing, 1 | 3..=8 | 10..=14 | 17) || name.is_empty() {
                Stats::Other
            } else {
                // Weapon::own_make_from_entry. Each direct firing path loops
                // ammunition_to_wait_for times and spends that many rounds.
                // burst_shots alone only gives the muzzle cycle length.
                let mode = word(30)?;
                let count = match mode {
                    1 => word(23)?,
                    2 => word(23)? / 2,
                    _ => 1,
                };
                Stats::Mount {
                    ammo: name.iter().copied().map(char::from).collect(),
                    kind: firing,
                    targets,
                    distance: word(28)?,
                    damage: word(29)?,
                    loading: word(31)?,
                    mode,
                    // Externally supplied weapons still assume available supplies.
                    auto_refill: (word(32)? == 0).then_some((word(34)?, word(33)?)),
                    count,
                }
            }
        } else if kind == AMMUNITION {
            if kinds.len() < 36 {
                return Err(invalid("short ammunition"));
            }
            Stats::Shot {
                kind: values[21],
                subkind: values[22],
                speed: values[27],
                harms_area: values[30],
                radius: values[31],
                distance: word(29)?,
                damage: word(33)?,
                burst: word(28)?,
                harm: word(32)?,
            }
        } else {
            Stats::Other
        };
        if let Some(designs) = designs
            && (unlocked || side == 1 || (side == 3 && (group == 4 || lc::campaign_part(name))))
            && matches!(group, 1..=4 | 6)
        {
            // src/building.h BuildingValues, src/unitvalues.h UnitValue.
            // Missing numeric fields cannot supply a usable recipe.
            designs.push(Design {
                name: name.to_owned(),
                group,
                price: values[4].unwrap_or_default(),
                ticks: values[5].unwrap_or_default(),
                mask: values[if matches!(group, 2 | 6) { 15 } else { 27 }].unwrap_or_default(),
                demand: values[53].unwrap_or_default(),
                capacity: values[57].unwrap_or_default(),
                reach: values[58].unwrap_or_default(),
                docks: values[61].unwrap_or_default(),
                loading_ticks: values[62].unwrap_or_default(),
                sale_ticks: values[65].unwrap_or_default(),
                // Building::own_set_up resolves four integral mounts. Retain
                // the exact small-tower layout without requiring it in campaigns.
                small_tower: group == 4
                    && kind == BUILDING
                    && purpose == Some(0)
                    && values[32] == Some(0)
                    && values[53] == Some(0)
                    && tower::loadout(name).is_some_and(|(owner, key)| {
                        owner == side
                            && matches!(integral, [Some(gun), Some(b""), Some(b""), Some(b"")]
                                if gun.eq_ignore_ascii_case(key.as_bytes()))
                    }),
                facility: (side == 3 && group == 4 && kind & BUILDING == BUILDING)
                    .then(|| lc::Facility::read(integral, &values))
                    .transpose()?,
            });
        }
        let power = || {
            Some(BasePower {
                purpose: purpose?,
                demand: values[53]?.try_into().ok()?,
                carries: values[56]?.try_into().ok()?,
                output: values[57]?.try_into().ok()?,
                reach: values[58]?.try_into().ok()?,
                source_reach: values[59]?.try_into().ok()?,
            })
        };
        let transport = match (side, group, kind) {
            (1 | 2, 4, BUILDING)
                if purpose == Some(29) && transport_link && values[53] == Some(0) =>
            {
                Some(TransportPart::Pad)
            }
            // OBJECT_TRANSPORT. Field 31 is flight speed. Field 33 counts
            // vehicle slots, independently of the 5000 credit hold.
            (1 | 2, 5, 0x0404_0101)
                if kinds.len() >= 43 && values[31] == Some(10) && values[33] == Some(15) =>
            {
                Some(TransportPart::Shuttle)
            }
            _ => None,
        };
        Ok(Some(Object {
            // Check integral slots before discarding the raw layout, including
            // locked ED designs absent from the opening construction catalog.
            grid_layout: group == 4
                && kind == BUILDING
                && (grid::stock_layout(name, integral, plant_link, values[32], values[33])
                    || airfield::stock_layout(name, integral, plant_link, &values)),
            transport,
            supply: supply::Part::read(group, kind, &values),
            side,
            power: power(),
            fit_mask: values[if group == 2 { 15 } else { 27 }].unwrap_or_default(),
            production: if matches!(group, 1 | 2) {
                values[4].zip(values[5])
            } else {
                None
            },
            kind,
            mesh: mesh
                .filter(|s| !s.is_empty() && s.len() <= 255 && !s.contains(&0))
                .map(|s| s.iter().copied().map(char::from).collect()),
            sight: sight as u8,
            purpose,
            moves,
            stats,
        }))
    }
}

impl Parameters {
    /// Read a standalone PAR with single-cell construction defaults. Use
    /// Archive::parameters for installed games with mesh collision headers.
    pub fn parse(bytes: &[u8]) -> io::Result<Self> {
        let mut r = Reader(bytes);
        if r.consume(4)? != b"PAR\0" {
            return Err(invalid("invalid parameter header"));
        }
        r.word()?;
        let groups = r.word()?;
        r.word()?;
        let mut entries = BTreeMap::new();
        let mut requirements = BTreeMap::new();
        let mut series = Vec::new();
        let mut shields = BTreeMap::new();
        let mut ed = Vec::new();
        let mut ucs = Vec::new();
        let mut lc = Vec::new();
        for index in 0..groups {
            let side = r.word()?;
            let group = r.word()?;
            let data_group = matches!(group, 7..=10);
            let mut family = research::Series::new(index, side, group);
            let mut generators = Vec::new();
            let mut names = Vec::new();
            for level in 0..r.word()? {
                let name = r.string()?;
                if (!data_group && (name.is_empty() || name.len() > 255)) || name.contains(&0) {
                    return Err(invalid("invalid parameter name"));
                }
                // ParameterNameTable ignores case. Fold only ASCII so lookup
                // is independent of the host's locale and preserves other bytes.
                let key: String = name
                    .iter()
                    .map(|b| char::from(b.to_ascii_lowercase()))
                    .collect();
                // Neutral ammunition is available to every side.
                let designs = match (side, group, level) {
                    (2, _, 0) | (0, 3, 0) => Some(&mut ed),
                    (1, 1 | 2 | 4, _) => Some(&mut ucs),
                    (3, 1 | 2, 0) | (3, 4, _) => Some(&mut lc),
                    (3, 1 | 2, _) if lc::campaign_part(&key) => Some(&mut lc),
                    _ => None,
                };
                // The research table follows the entries. Each distinct
                // requirement needs a complete item in the remaining input.
                let needs = r.requirements(r.0.len() / research::Catalog::MIN_ITEM_BYTES)?;
                let object = r.object(
                    group,
                    &key,
                    designs,
                    side,
                    &mut generators,
                    needs.is_empty(),
                )?;
                if let Some(s) = &mut family {
                    s.push(name);
                }
                if !needs.is_empty() {
                    requirements.insert(key.clone(), needs);
                }
                if group == 7 {
                    names.push(key.clone());
                }
                if entries.insert(key, object).is_some() {
                    return Err(invalid("duplicate parameter entry"));
                }
            }
            series.extend(family);
            if group == 7 {
                let levels: Arc<[Option<ShieldDesign>]> = generators.into();
                for name in names {
                    shields.insert(name, Arc::clone(&levels));
                }
            }
        }
        let research = research::Catalog::read(&mut r, requirements, series)?;
        if !matches!(r.0, [] | [0]) {
            return Err(invalid("trailing data in parameters"));
        }
        Ok(Self {
            research,
            entries,
            shields,
            ed,
            ucs,
            lc,
            footprints: None,
        })
    }

    pub(crate) fn read_footprints(&mut self, archive: &crate::archive::Archive) {
        let mut shapes = BTreeMap::new();
        let ed = Building::ALL
            .into_iter()
            .filter_map(|kind| self.ed_building_design(kind).ok());
        for name in ed.chain([
            UCS_FACTORY,
            UCS_PLANT,
            UCS_BASE,
            UCS_REFINERY,
            UCS_LANDING,
            UCS7_HARBOR,
            ED_LANDING,
            ED_TOWER,
        ]) {
            if self.object(name).is_none() {
                continue;
            }
            // Constructed buildings have a fixed facing until rotation
            // is part of the network order. The archive may be dropped
            // before a particular construction plan is requested.
            let shape = self
                .mesh_name(name)
                .ok_or_else(|| invalid("missing mesh reference"))
                .and_then(|mesh| archive.mesh(mesh))
                .and_then(|mesh| mesh.footprint(0));
            shapes.insert(name.to_ascii_lowercase(), shape);
        }
        self.footprints = Some(shapes);
    }

    fn building_footprint(&self, name: &str) -> io::Result<Footprint> {
        match &self.footprints {
            None => Ok(Footprint::SINGLE),
            Some(shapes) => shapes
                .get(&name.to_ascii_lowercase())
                .ok_or_else(|| invalid(format!("no construction footprint for {name}")))?
                .as_ref()
                .copied()
                .map_err(|e| {
                    io::Error::new(e.kind(), format!("construction footprint for {name}: {e}"))
                }),
        }
    }

    fn object(&self, name: &str) -> Option<&Object> {
        self.entries.get(&name.to_ascii_lowercase())?.as_ref()
    }

    pub(crate) fn base_power(&self, name: &str) -> io::Result<BasePower> {
        self.object(name)
            .and_then(|o| o.power)
            .ok_or_else(|| invalid(format!("invalid base power fields for {name}")))
    }

    pub(crate) fn is_builder(&self, name: &str) -> bool {
        self.kind(name)
            .is_some_and(|kind| kind & BUILDER == BUILDER)
    }

    // PlayerResearch::add_up_costs adds the hull and each piece of equipment.
    // These designs have one mount, no secondary equipment and no shield.
    fn product(&self, hull: &Design, part: &Design) -> io::Result<Product> {
        let (price, ticks) = production::costs((hull.price, hull.ticks), (part.price, part.ticks))?;
        Ok(Product {
            combat: self.combat(&hull.name, std::slice::from_ref(&part.name))?,
            price,
            ticks,
        })
    }

    /// Reproduce the heavy plasma vehicles already placed in UCS mission 2.
    /// This is a fixed mission design, independent of campaign research.
    pub(crate) fn ucs_defender(&self) -> io::Result<Product> {
        self.ucs_product(UCS_DEFENDER, UCS_DEFENDER_GUN, Self::drives_on_land)
    }

    /// Fixed support design for UCS5. Both components are first in their
    /// respective upgrade groups. The long gun fits the walker's first mount.
    pub(crate) fn ucs5_guard(&self) -> io::Result<Product> {
        self.ucs_product(UCS5_GUARD, UCS5_GUN, Self::drives_on_land)
    }

    /// Fixed unshielded plane for the UCS7 airfield. The airfield spawns
    /// fixed-wing aircraft, so a rotorcraft is not interchangeable.
    pub(crate) fn ucs7_bomber(&self) -> io::Result<Product> {
        // The airfield draws from the factory grid. Different prices and
        // construction times are irrelevant for this pre-placed structure.
        let demand = |name: &str| {
            self.ucs
                .iter()
                .find(|d| d.group == 4 && d.name.eq_ignore_ascii_case(name))
                .map(|d| d.demand)
        };
        if demand("UCSBAB").is_none_or(|power| Some(power) != demand(UCS_FACTORY)) {
            return Err(invalid("unsupported UCS airfield power demand"));
        }
        self.ucs_product(UCS7_BOMBER, UCS7_BOMB, |p, name| {
            p.aircraft_rotor(name) == Some(false)
        })
    }

    /// UCS7 unlocks the missile boat and MR4 ammunition through campaign grants.
    pub(crate) fn ucs7_harbor(&self) -> io::Result<(Plan, Product)> {
        let plan = self.facility_plan(self.ucs_facility(UCS7_HARBOR, Building::Harbor)?)?;
        let mut boat = self.ucs_product(UCS7_SHIP, UCS7_MISSILE, Self::is_ship)?;
        let gun = &self
            .object(UCS7_MISSILE)
            .ok_or_else(|| invalid("missing naval missile"))?
            .stats;
        let Stats::Mount { ammo, .. } = gun else {
            return Err(invalid("invalid naval mount"));
        };
        let group = |key: &str| {
            self.design_levels()
                .find(|(_, _, _, name)| name.eq_ignore_ascii_case(key))
                .map(|(id, _, _, _)| id >> 16)
                .ok_or_else(|| invalid("missing missile family"))
        };
        if group(ammo)? != group("MIS_MR4")?
            || self.air_weapon(&[UCS7_MISSILE.into()])? != AirWeapon::Shared
        {
            return Err(invalid("incompatible naval missile"));
        }
        boat.combat.weapon = self.weapon_with_ammo(gun, GROUND, Some("MIS_MR4"))?;
        Ok((plan, boat))
    }

    fn ucs_product(
        &self,
        hull: &str,
        gun: &str,
        supports: fn(&Self, &str) -> bool,
    ) -> io::Result<Product> {
        let design = |group, name: &str| {
            self.ucs
                .iter()
                .find(|d| d.group == group && d.name.eq_ignore_ascii_case(name))
                .ok_or_else(|| invalid(format!("missing UCS component {name}")))
        };
        let hull = design(1, hull)?;
        let part = design(2, gun)?;
        if !supports(self, &hull.name)
            || self.is_builder(&hull.name)
            || !hull.accepts(part)
            || self.kind(&part.name) != Some(WEAPON)
        {
            return Err(invalid("incompatible UCS defender components"));
        }
        let product = self.product(hull, part)?;
        if product.combat.weapon.is_none() {
            return Err(invalid("UCS defender needs a ground weapon"));
        }
        Ok(product)
    }

    fn ucs_facility(&self, key: &str, kind: Building) -> io::Result<&Design> {
        self.ucs
            .iter()
            .find(|d| {
                d.group == 4
                    && d.name.eq_ignore_ascii_case(key)
                    && self
                        .object(&d.name)
                        .is_some_and(|o| o.purpose == Some(kind.kind() as u32))
            })
            .ok_or_else(|| invalid(format!("missing UCS facility {key}")))
    }

    fn facility_plan(&self, d: &Design) -> io::Result<Plan> {
        let narrow = |v| u16::try_from(v).map_err(|_| invalid("facility field overflow"));

        Ok(Plan {
            footprint: self.building_footprint(&d.name)?,
            combat: self.combat(&d.name, &[])?,
            price: d.price,
            ticks: narrow(d.ticks)?,
            demand: narrow(d.demand)?,
        })
    }

    // EnableBuilding only releases a per-level restriction. It cannot
    // grant missing research or supply power to a facility.
    pub(crate) fn ucs_landing(&self) -> io::Result<Plan> {
        self.landing_plan(1, &self.ucs)
    }

    pub(crate) fn ed_landing(&self) -> io::Result<Plan> {
        self.landing_plan(2, &self.ed)
    }

    fn landing_plan(&self, owner: u8, designs: &[Design]) -> io::Result<Plan> {
        let name = self.transport_pad(owner)?;
        let d = designs
            .iter()
            .find(|d| d.group == 4 && d.name.eq_ignore_ascii_case(name))
            .ok_or_else(|| invalid("missing landing zone"))?;
        if self.prerequisites(name) != Some(&[])
            || d.demand != 0
            || !(1..=i32::MAX as u32).contains(&d.price)
            || d.ticks == 0
        {
            return Err(invalid("unsupported landing zone requirements"));
        }
        self.facility_plan(d)
    }

    pub(crate) fn conquest_kit(&self) -> io::Result<crate::world::ConquestKit> {
        let narrow = |v| u16::try_from(v).map_err(|_| invalid("UCS facility field overflow"));
        let plant = self.ucs_facility(UCS_PLANT, Building::PowerPlant)?;
        Ok(crate::world::ConquestKit {
            plant: self.facility_plan(plant)?,
            factory: self.facility_plan(self.ucs_facility(UCS_FACTORY, Building::Factory)?)?,
            builder: self.combat_with_shield(UCS_BUILDER, &[], 3)?,
            vehicle: self.ucs_defender()?,
            capacity: narrow(plant.capacity)?,
            reach: narrow(plant.reach)?,
        })
    }

    pub(crate) fn tutorial_ucs_recipe(&self) -> io::Result<Recipe> {
        let narrow = |v| u16::try_from(v).map_err(|_| invalid("UCS facility field overflow"));
        let plant = self.ucs_facility(UCS_PLANT, Building::PowerPlant)?;

        let harvester = self
            .ucs
            .iter()
            .find(|d| d.group == 1 && d.name.eq_ignore_ascii_case(UCS_HARVESTER))
            .ok_or_else(|| invalid("missing UCS harvester"))?;
        // GetNumberOfUnits_541 uses class 0x4c00101 for mask 0x400.
        if !self.drives_on_land(UCS_HARVESTER)
            || self
                .kind(UCS_HARVESTER)
                .is_none_or(|k| k & 0x4c00101 != 0x4c00101)
        {
            return Err(invalid("expected a UCS surface harvester"));
        }
        let refinery = self.facility_plan(self.ucs_facility(UCS_REFINERY, Building::Refinery)?)?;
        // The shared ledger has five slots. The Mine slot is unused for
        // direct collection and never exposed by World::plan.
        let r = Recipe {
            buildings: [
                self.facility_plan(plant)?,
                self.facility_plan(self.ucs_facility(UCS_FACTORY, Building::Factory)?)?,
                self.facility_plan(self.ucs_facility(UCS_BASE, Building::Base)?)?,
                refinery,
                refinery,
            ],
            carrier: Product {
                combat: self.combat(UCS_HARVESTER, &[])?,
                price: harvester.price,
                ticks: narrow(harvester.ticks)?,
            },
            vehicle: self.ucs5_guard()?,
            capacity: narrow(plant.capacity)?,
            reach: narrow(plant.reach)?,
        };
        if !r.valid() {
            return Err(invalid("invalid UCS tutorial recipe"));
        }
        Ok(r)
    }

    pub(crate) fn transport_pad(&self, owner: u8) -> io::Result<&'static str> {
        let side = u32::from(owner);
        let (pad, craft) =
            transport_names(side).ok_or_else(|| invalid("unsupported cargo route"))?;
        for (name, expected) in [(pad, TransportPart::Pad), (craft, TransportPart::Shuttle)] {
            if !self
                .object(name)
                .is_some_and(|o| o.side == side && o.transport == Some(expected))
            {
                return Err(invalid(format!("invalid transport component {name}")));
            }
        }
        Ok(pad)
    }

    pub(crate) fn tutorial_landing(&self) -> io::Result<Plan> {
        let d = self
            .ed
            .iter()
            .find(|d| {
                d.group == 4
                    && d.name.eq_ignore_ascii_case(ED_LANDING)
                    && self.object(&d.name).is_some_and(|o| o.purpose == Some(29))
            })
            .ok_or_else(|| invalid("missing ED landing zone"))?;
        if d.demand != 0 {
            return Err(invalid("expected unpowered ED landing zone"));
        }
        Ok(Plan {
            footprint: self.building_footprint(&d.name)?,
            combat: self.combat(&d.name, &[])?,
            price: d.price,
            ticks: u16::try_from(d.ticks).map_err(|_| invalid("landing time"))?,
            demand: 0,
        })
    }
    fn ed_components(&self, carrier: bool) -> io::Result<(&Design, &Design)> {
        // PlayerResearch::list_fitting_equipment checks the hull's first
        // mount against unlocked weapons (2) and equipment (6), in ID order.
        let group = if carrier { 6 } else { 2 };
        for hull in self.ed.iter().filter(|d| d.group == 1 && d.mask != 0) {
            if !self.drives_on_land(&hull.name) || self.is_builder(&hull.name) {
                continue;
            }
            for part in self.ed.iter().filter(|d| d.group == group) {
                if !hull.accepts(part) {
                    continue;
                }
                let Some(object) = self.object(&part.name) else {
                    continue;
                };
                if carrier {
                    if object.kind != WORKING_MOUNT {
                        continue;
                    }
                } else {
                    let Stats::Mount { ammo, targets, .. } = &object.stats else {
                        continue;
                    };
                    if targets & GROUND == 0
                        || !self
                            .ed
                            .iter()
                            .any(|d| d.group == 3 && d.name.eq_ignore_ascii_case(ammo))
                    {
                        continue;
                    }
                }
                return Ok((hull, part));
            }
        }
        Err(invalid(
            "no available ED ground vehicle with matching equipment",
        ))
    }

    fn ed_product(&self, carrier: bool) -> io::Result<Product> {
        let (hull, part) = self.ed_components(carrier)?;
        self.product(hull, part)
    }

    /// Mission defaults for UCS ground factories. Preplaced troops and
    /// aircraft retain their own loadouts when the ground product changes.
    pub fn ucs_vehicle_design(&self, guard: bool) -> (&'static str, &'static str) {
        if guard {
            (UCS5_GUARD, UCS5_GUN)
        } else {
            (UCS_DEFENDER, UCS_DEFENDER_GUN)
        }
    }

    pub fn ed_vehicle_design(&self, carrier: bool) -> io::Result<(&str, &str)> {
        let (hull, part) = self.ed_components(carrier)?;
        Ok((&hull.name, &part.name))
    }

    pub fn ed_building_design(&self, kind: Building) -> io::Result<&str> {
        Ok(&self.ed_building(kind)?.name)
    }

    fn ed_building(&self, kind: Building) -> io::Result<&Design> {
        let purpose = kind.kind() as u32;
        self.ed
            .iter()
            .find(|d| {
                d.group == 4
                    && (kind != Building::Tower || d.small_tower)
                    && self.object(&d.name).is_some_and(|o| {
                        o.kind & BUILDING == BUILDING && o.purpose == Some(purpose)
                    })
            })
            .ok_or_else(|| invalid(format!("missing ED building kind {purpose}")))
    }

    fn raider(&self, hull: &'static str, gun: &'static str, shield: i32) -> io::Result<Raider> {
        let combat = self.combat_with_shield(hull, &[gun.to_owned()], shield)?;
        if combat.weapon.is_none() {
            return Err(invalid("unsupported reinforcement weapon"));
        }
        Ok(Raider { hull, gun, combat })
    }

    pub fn ed1_raiders(&self) -> io::Result<[Raider; 2]> {
        Ok([
            self.raider("LCUMO2", "LCWSR3", 2)?,
            self.raider("LCUMO2", "LCWSL2", 2)?,
        ])
    }

    pub fn ed2_raiders(&self) -> io::Result<[Raider; 3]> {
        // The final scripted design names a missing hull. As in
        // src/aibuild.cpp::make_unit_by_names, no unit is produced.
        if self.kind("UCSUSS3").is_some() {
            return Err(invalid("unsupported fourth ED2 reinforcement design"));
        }
        Ok([
            self.raider("UCSUSL3", "UCSWTSP2", 0)?,
            self.raider("UCSUML3", "UCSWSSP2", 3)?,
            self.raider("UCSUA13", "UCSWAP2", 1)?,
        ])
    }

    fn cruiser(&self, gun: &'static str, secondary: &str, shield: i32) -> io::Result<Raider> {
        let hull = "LCUCR3";
        let parts = [gun.to_owned(), secondary.to_owned()];
        let combat = self.combat_with_shield(hull, &parts, shield)?;
        if !self.drives_on_land(hull)
            || self.kind(gun) != Some(WEAPON)
            || self.kind(secondary).is_none_or(|k| k & 2 == 0)
            || combat.weapon.is_none()
        {
            return Err(invalid("unsupported cruiser equipment"));
        }
        Ok(Raider { hull, gun, combat })
    }

    pub fn ucs2_tunnel_raiders(&self) -> io::Result<[Raider; 2]> {
        // The scripted attack requires an expanding earthquake. Other
        // weapons may also have a short range and an ammunition magazine.
        let Some(Stats::Mount { kind: 17, ammo, .. }) = self.object("LCWEQ2").map(|o| &o.stats)
        else {
            return Err(invalid("missing UCS2 earthquake weapon"));
        };
        if !matches!(
            self.object(ammo).map(|o| &o.stats),
            Some(Stats::Shot {
                kind: Some(17),
                radius: Some(5),
                ..
            })
        ) {
            return Err(invalid("unsupported UCS2 earthquake ammunition"));
        }
        for key in ["UCSBEN1", "UCSBEN2"] {
            if self.object(key).is_none_or(|o| o.purpose != Some(25))
                || !self.ucs.iter().any(|d| {
                    d.name.eq_ignore_ascii_case(key)
                        && d.group == 4
                        && d.price == crate::world::World::SHAFT_PRICE
                        && d.ticks == u32::from(crate::world::World::SHAFT_TICKS)
                        && d.demand == 0
                })
            {
                return Err(invalid(format!("unsupported UCS2 entrance {key}")));
            }
        }
        Ok([
            self.raider("LCUCR3", "LCWEQ2", 1)?,
            self.cruiser("LCWHL2", "LCBANNER", 1)?,
        ])
    }

    pub fn ucs1_raider(&self) -> io::Result<Raider> {
        self.cruiser("LCWHL2", "LCBANNER", 3)
    }

    pub fn ed3_raiders(&self) -> io::Result<[Raider; 2]> {
        Ok([self.ucs1_raider()?, self.cruiser("LCWHS2", "LCWSR3", 3)?])
    }

    pub fn ed4_raiders(&self) -> io::Result<[Raider; 2]> {
        let mut tank = self.raider("UCSUHL3", "UCSWBHP3", 3)?;
        // The banner occupies a secondary mount and may affect sight.
        tank.combat =
            self.combat_with_shield(tank.hull, &[tank.gun.into(), "UCSBANNER".into()], 3)?;
        Ok([tank, self.raider("UCSUA32", "UCSWAMR2", 1)?])
    }

    /// ED5 uses the first two designs in its opening assault and the
    /// first, third and fourth in the later reinforcements.
    pub fn ed5_raiders(&self) -> io::Result<[Raider; 4]> {
        let tank = |gun: &'static str, secondary: &str| -> io::Result<Raider> {
            // A missing primary must not silently select the second gun.
            let mut tank = self.raider("EDUHT3", gun, 3)?;
            if self.kind(secondary).is_none() {
                return Err(invalid("unsupported ED5 tank equipment"));
            }
            tank.combat = self.combat_with_shield(tank.hull, &[gun.into(), secondary.into()], 3)?;
            Ok(tank)
        };
        Ok([
            tank("EDWHC2", "EDBANNER")?,
            self.raider("EDUA32", "EDWAMR2", 3)?,
            tank("EDWHL3", "EDWSR3")?,
            self.raider("EDUA41", "EDWAMR2", 3)?,
        ])
    }

    pub fn ucs5_raiders(&self) -> io::Result<[Raider; 4]> {
        let rebel = |third: &str| -> io::Result<Raider> {
            let mut tank = self.raider("UCSUBL2", "UCSWBHP3", 3)?;
            tank.combat = self.combat_with_shield(
                tank.hull,
                &[tank.gun.into(), "UCSWSSP2".into(), third.into()],
                3,
            )?;
            Ok(tank)
        };
        let mut cruiser = self.raider("LCUCR3", "LCWHL2", 3)?;
        cruiser.combat =
            self.combat_with_shield(cruiser.hull, &[cruiser.gun.into(), "LCBANNER".into()], 3)?;
        Ok([
            rebel("UCSBANNER")?,
            rebel("UCSWSMR1")?,
            cruiser,
            self.raider("LCUHT1", "LCWHC1", 3)?,
        ])
    }

    /// set_strength in src/objectfiles.cpp disables on strict excess over
    /// the hull's limit. Repair only needs to remove this excess.
    pub(crate) fn disabled_excess(&self, name: &str, percent: u8) -> io::Result<u16> {
        let Some(Stats::Hull {
            max_electronics, ..
        }) = self.object(name).map(|o| &o.stats)
        else {
            return Err(invalid("missing electronics threshold"));
        };
        if percent > 100 {
            return Err(invalid("invalid electronics percentage"));
        }
        Ok(((u32::from(percent) << 10) / 100).saturating_sub(*max_electronics) as u16)
    }

    pub(crate) fn lc9_ion(&self) -> io::Result<(u16, bool)> {
        let Some(Stats::Hull {
            max_electronics,
            recovers,
            ..
        }) = self.object("UCSBHQ").map(|o| &o.stats)
        else {
            return Err(invalid("missing Golan electronics"));
        };
        let Some(gun) = self.object("EDWSI1") else {
            return Err(invalid("missing ion cannon"));
        };
        if *max_electronics >= 1024
            || self
                .weapon(&gun.stats, GROUND)?
                .is_none_or(|w| !matches!(w.effect, Effect::Ion(_)))
        {
            return Err(invalid(format!(
                "invalid LC9 electronics or ion cannon {max_electronics}"
            )));
        }
        Ok((*max_electronics as u16, *recovers))
    }
    pub(crate) fn building_repair(&self, name: &str) -> io::Result<(u16, u16)> {
        let Some(Stats::Repair {
            flags,
            hp,
            electronics,
        }) = self.object(name).map(|o| &o.stats)
        else {
            return Err(invalid("missing repair mount"));
        };
        // RepairPart::own_can_repair_buildings and RepairVehicle::repair.
        if flags & 2 == 0 {
            return Err(invalid("mount cannot repair buildings"));
        }
        let amount = |value| {
            u16::try_from(value)
                .ok()
                .filter(|&v| v > 0)
                .ok_or_else(|| invalid("invalid repair amount"))
        };
        Ok((amount(*hp)?, amount(*electronics)?))
    }

    /// Reproduce the equipped ED7 tanks. PlayerResearch::add_up_costs
    /// adds every fitted component's time and price, then the shield price.
    pub(crate) fn ed7_recipe(&self) -> io::Result<Recipe> {
        Ok(self.ed7_loadout()?.0)
    }

    // The secondary launcher is stored outside the ground combat profile
    // in ED7 and ED8. Restore must verify it independently of the product.
    pub(crate) fn ed7_loadout(&self) -> io::Result<(Recipe, Weapon)> {
        let mut recipe = self.timed_ed_recipe()?;
        let mut price = 0u32;
        let mut ticks = 0u16;
        for key in [ED7_TANK, ED7_GUN, ED7_ROCKET] {
            let (cost, time) = self
                .object(key)
                .filter(|d| d.side == 2)
                .and_then(|d| d.production)
                .filter(|&(cost, time)| cost > 0 && time > 0)
                .ok_or_else(|| invalid("invalid ED7 production component"))?;
            price = price
                .checked_add(cost)
                .ok_or_else(|| invalid("ED7 production cost overflow"))?;
            ticks = u16::try_from(time)
                .ok()
                .and_then(|t| ticks.checked_add(t))
                .ok_or_else(|| invalid("ED7 production time overflow"))?;
        }
        let shield_cost = match &self
            .object(ED7_TANK)
            .ok_or_else(|| invalid("missing ED7 tank"))?
            .stats
        {
            Stats::Hull {
                generator: Some((key, cap)),
                ..
            } => self
                .shields
                .get(key)
                .and_then(|levels| levels.get((*cap).min(3) as usize))
                .copied()
                .flatten()
                .and_then(|d| d.price),
            _ => None,
        }
        .ok_or_else(|| invalid("invalid ED7 shield cost"))?;
        let parts = [ED7_GUN.to_owned(), ED7_ROCKET.to_owned()];
        let combat = self.combat_with_shield(ED7_TANK, &parts, 3)?;
        let AirWeapon::Separate(aa) = self.air_weapon(&parts)? else {
            return Err(invalid("invalid ED7 anti-air mount"));
        };
        if !self.drives_on_land(ED7_TANK) || combat.shield.is_none() {
            return Err(invalid("invalid ED7 tank design"));
        }
        recipe.vehicle = Product {
            combat,
            ticks,
            price: price
                .checked_add(shield_cost)
                .ok_or_else(|| invalid("ED7 shield cost overflow"))?,
        };
        if !recipe.valid() {
            return Err(invalid("invalid ED7 construction recipe"));
        }
        Ok((recipe, aa))
    }

    pub(crate) fn timed_ed_recipe(&self) -> io::Result<Recipe> {
        // Resolve the actual factory carrier. It must use the same arm
        // as the carriers already placed in ED campaign missions.
        let (_, arm) = self.ed_vehicle_design(true)?;
        let Some(Stats::WorkingMount(frames)) = self.object(arm).map(|o| &o.stats) else {
            return Err(invalid("missing ED carrier arm"));
        };
        if !arm.eq_ignore_ascii_case("EDSCA1") || *frames != ED_ARM_FRAMES.map(Some) {
            return Err(invalid("unsupported ED carrier arm timing"));
        }
        // CarrierVehicle checks VALUE_DOCKS on both ends of the route.
        // Building::tick_mine and receive_loads use the same bits.
        let mine = self.ed_building(Building::Mine)?;
        if mine.docks & 0x11 == 0 {
            return Err(invalid("ED mine has no carrier dock"));
        }
        let refinery = self.ed_building(Building::Refinery)?;
        if refinery.docks & 0x11 == 0 {
            return Err(invalid("ED refinery has no carrier dock"));
        }
        // Only missions that simulate extraction and sale ticks require
        // these durations to match their fixed simulation constants.
        if mine.loading_ticks != u32::from(crate::world::World::ED_EXTRACTION_TICKS) {
            return Err(invalid("unsupported ED mine extraction duration"));
        }
        if refinery.sale_ticks != u32::from(crate::world::World::ED_SALE_TICKS) {
            return Err(invalid("unsupported ED refinery sale duration"));
        }
        self.ed_recipe()
    }

    pub(crate) fn ed_recipe(&self) -> io::Result<Recipe> {
        let plant = self.ed_building(Building::PowerPlant)?;
        let narrow = |value| u16::try_from(value).map_err(|_| invalid("ED recipe field overflow"));
        let plan = |kind| -> io::Result<Plan> {
            let d = self.ed_building(kind)?;
            Ok(Plan {
                footprint: self.building_footprint(&d.name)?,
                combat: self.combat(&d.name, &[])?,
                price: d.price,
                ticks: narrow(d.ticks)?,
                demand: narrow(d.demand)?,
            })
        };
        let recipe = Recipe {
            buildings: [
                plan(Building::PowerPlant)?,
                plan(Building::Factory)?,
                plan(Building::Base)?,
                plan(Building::Mine)?,
                plan(Building::Refinery)?,
            ],
            vehicle: self.ed_product(false)?,
            carrier: self.ed_product(true)?,
            capacity: narrow(plant.capacity)?,
            reach: narrow(plant.reach)?,
        };
        if !recipe.valid() {
            return Err(invalid("invalid ED construction recipe"));
        }
        Ok(recipe)
    }

    pub(crate) fn combat(&self, name: &str, parts: &[String]) -> io::Result<Combat> {
        self.combat_with_shield(name, parts, -1)
    }

    pub(crate) fn placed_combat(&self, object: &crate::mission::Placement) -> io::Result<Combat> {
        self.profile(
            &object.entry,
            &object.parts,
            ShieldLevel::Installed(object.shield),
        )
    }

    pub(crate) fn self_repair(&self, name: &str) -> io::Result<u16> {
        match self.object(name).map(|o| &o.stats) {
            Some(Stats::Hull { self_repair, .. }) => Ok(*self_repair),
            _ => Err(invalid("missing self-repair profile")),
        }
    }

    /// Script creations clamp to the hull's maximum level (src/aibuild.cpp).
    pub(crate) fn combat_with_shield(
        &self,
        name: &str,
        parts: &[String],
        requested: i32,
    ) -> io::Result<Combat> {
        self.profile(name, parts, ShieldLevel::Requested(requested))
    }

    fn profile(&self, name: &str, parts: &[String], level: ShieldLevel) -> io::Result<Combat> {
        let object = self
            .object(name)
            .ok_or_else(|| invalid("unknown placement"))?;
        let Stats::Hull {
            max_hp,
            armor,
            max_temperature,
            max_electronics,
            recovers,
            travel,
            ref generator,
            ..
        } = object.stats
        else {
            return Err(invalid("placement has no hull"));
        };
        let shield = if let Some((key, cap)) = generator
            && *cap <= i32::MAX as u32
        {
            // read_object_line accepts a shield already fitted in the level
            // as long as the hull supports shields at all.
            let selected = match level {
                ShieldLevel::Requested(n) => n.min(*cap as i32),
                ShieldLevel::Installed(n) => i32::from(n),
            };
            if let Ok(index) = usize::try_from(selected) {
                Some(
                    self.shields
                        .get(key)
                        .and_then(|levels| levels.get(index))
                        .copied()
                        .flatten()
                        .ok_or_else(|| invalid("missing or invalid shield level"))?
                        .shield,
                )
            } else {
                None
            }
        } else {
            None
        };
        // Resolve the primary ground weapon. Search the vehicle's slots in
        // mission order, including equipment on a mount (src/objectfiles.cpp).
        let mut profile = Combat {
            max_hp,
            armor,
            max_temperature,
            travel: travel.ok_or_else(|| invalid("stationary vehicle cannot move"))?,
            sight: object.sight,
            shield,
            // CActive::own_take_shot caps damage at 1024 and requires a
            // strict excess. Building disablement has separate power effects.
            electronics: if object.kind & VEHICLE == VEHICLE && max_electronics < 1024 {
                Some(Electronics {
                    threshold: max_electronics as u16,
                    recovers,
                })
            } else {
                None
            },
            weapon: None,
        };
        // Rank zero adds no bonus. Sight still considers every attachment
        // after the first supported weapon, including radar and equipment.
        for part in parts.iter().flat_map(|slot| slot.split('@')) {
            let Some(mount) = self.object(part).filter(|o| o.kind & 2 != 0) else {
                continue;
            };
            profile.sight = profile.sight.max(mount.sight);
            if object.kind & VEHICLE == VEHICLE && profile.weapon.is_none() {
                profile.weapon = self.weapon(&mount.stats, GROUND)?;
            }
        }
        Ok(profile)
    }

    /// Identical primary mounts share one weapon profile and firing cycle.
    /// Unknown or compound slots may hide another gun, so keep them separate.
    pub(crate) fn linked_guns(&self, parts: &[String], combat: Combat) -> u8 {
        if !(2..=4).contains(&parts.len())
            || !matches!(
                combat.weapon.map(|gun| gun.effect),
                Some(Effect::Beam(_) | Effect::PointRocket(_))
            )
        {
            return 1;
        }
        let mut first: Option<&str> = None;
        let mut count = 0;
        for part in parts {
            if part.contains('@') {
                return 1;
            }
            match self.kind(part) {
                Some(WEAPON) => {
                    if first.is_some_and(|key| !key.eq_ignore_ascii_case(part)) {
                        return 1;
                    }
                    first = Some(part);
                    count += 1;
                }
                Some(_) => {}
                None => return 1,
            }
        }
        count.max(1)
    }

    /// Placements retain the first ground gun for ground attacks. A dual
    /// gun must keep the same magazine and reload across target changes.
    pub(crate) fn air_weapon(&self, parts: &[String]) -> io::Result<AirWeapon> {
        let mut ground = false;
        let mut air = None;
        for key in parts.iter().flat_map(|slot| slot.split('@')) {
            let Some(stats @ Stats::Mount { targets, .. }) = self.object(key).map(|o| &o.stats)
            else {
                continue;
            };
            if !ground && targets & GROUND != 0 {
                if targets & AIR != 0 {
                    return Ok(AirWeapon::Shared);
                }
                ground = true;
            }
            if air.is_none() && targets & AIR != 0 {
                air = Some(stats);
            }
            if ground && air.is_some() {
                break;
            }
        }
        match air {
            None => Ok(AirWeapon::None),
            Some(stats) => self
                .weapon(stats, AIR)?
                .map(AirWeapon::Separate)
                .ok_or_else(|| invalid("missing air weapon")),
        }
    }

    fn weapon(&self, stats: &Stats, domain: u8) -> io::Result<Option<Weapon>> {
        self.weapon_with_ammo(stats, domain, None)
    }

    fn weapon_with_ammo(
        &self,
        stats: &Stats,
        domain: u8,
        selected: Option<&str>,
    ) -> io::Result<Option<Weapon>> {
        let Stats::Mount {
            ammo,
            kind,
            targets,
            distance,
            damage,
            loading,
            mode,
            count,
            auto_refill,
        } = stats
        else {
            return Ok(None);
        };
        if targets & domain == 0 {
            return Ok(None);
        }
        let Some(Stats::Shot {
            kind: shot_kind,
            subkind,
            speed,
            harms_area,
            radius,
            distance: extra,
            damage: hit,
            burst,
            harm,
        }) = self.object(selected.unwrap_or(ammo)).map(|o| &o.stats)
        else {
            return Err(invalid("weapon references invalid ammunition"));
        };
        // Weapon::fire sends kind 4 through fire_beam, which checks the
        // line of fire before spending ammunition. Keep that distinction
        // for ordinary shots without changing special ammunition effects.
        let direct = if *kind == 4 {
            Effect::Traced
        } else {
            Effect::Direct
        };
        // Shot::choose_tick_function uses the selected ammunition, while
        // Weapon::fire uses the mount's firing kind to schedule the burst.
        let effect = match (*shot_kind, *kind, *burst, *harm) {
            (Some(1), 1, 20, 5) => Effect::Beam(Beam::Thermal),
            (Some(3), 3, 8, 5) => Effect::Beam(Beam::Electric),
            (Some(1 | 3), ..) => {
                return Err(invalid("unsupported beam firing mode, duration or harm"));
            }
            // Shot::aim_at_object sends only subkind 1 to a fixed point.
            // SR2..4 and MR2..4 track their targets even at the same speed.
            // Ship artillery also aims at a point but still uses direct damage.
            (Some(6), ..) if *subkind == Some(1) && *speed == Some(160) => direct,
            (Some(6), 6, 0, _)
                if *subkind == Some(1) && (*harms_area, *radius) == (Some(0), Some(1)) =>
            {
                let standard = *targets == (GROUND | AIR)
                    && matches!((*mode, *count), (0, 1) | (1, 2..=4) | (2, 1..=2));
                Effect::PointRocket(match (*speed, *harm) {
                    (Some(40), 2) if standard => RocketKind::Original,
                    (Some(60), 2) if standard => RocketKind::Updated,
                    (Some(55), 3) if (*targets, *mode, *count) == (GROUND, 0, 1) => {
                        RocketKind::Heavy
                    }
                    _ => return Err(invalid("unsupported point rocket flight or mount")),
                })
            }
            (Some(6), ..) if *subkind == Some(1) => {
                return Err(invalid("unsupported point rocket flight or mount"));
            }
            // Only dedicated anti-air launchers use this tracking model.
            // The original SR4 and MR4 also have subkind 4 and speed 40,
            // but their ground/air mounts still resolve impacts directly.
            (Some(6), 6, 0, 2)
                if *targets == AIR
                    && *subkind == Some(4)
                    && (*mode, *count) == (0, 1)
                    && (*speed, *harms_area, *radius) == (Some(40), Some(0), Some(1)) =>
            {
                Effect::GuidedAir
            }
            (Some(6), ..) if *targets == AIR && *subkind == Some(4) => {
                return Err(invalid("unsupported guided anti-air rocket or mount"));
            }
            // Parameters.wd and the first two updates use 64 units per
            // tick. Update21.wd increases both ion rounds to 80.
            (Some(12), 12, 0, 5) if *mode == 0 && *count == 1 => {
                Effect::Ion(match (*speed, *harms_area, *radius) {
                    (Some(64), Some(0), Some(1)) => IonSpeed::Original,
                    (Some(80), Some(0), Some(1)) => IonSpeed::Updated,
                    _ => return Err(invalid("unsupported ion speed or impact area")),
                })
            }
            (Some(12), ..) | (None, 12, ..) => {
                return Err(invalid(
                    "unsupported ion ammunition, firing mode, duration or harm",
                ));
            }
            (Some(13), 13, 0, _)
                if (*harms_area, *radius) == (Some(0), Some(1))
                    && matches!((*mode, *count), (0, 1) | (1, 2)) =>
            {
                match (*speed, *harm, *targets) {
                    (Some(120), 5, GROUND) => Effect::Plasma,
                    (Some(64), 3, GROUND) if *count == 2 => Effect::UfoPlasma,
                    (Some(170), 5, AIR) => Effect::AirPlasma,
                    _ => return Err(invalid("unsupported plasma speed, harm or targets")),
                }
            }
            (Some(13), ..) | (None, 13, ..) => {
                return Err(invalid(
                    "unsupported plasma ammunition, firing mode or area",
                ));
            }
            _ => direct,
        };
        // Weapon::weapon_range scales kinds 8 and 17 by 3/4, with half
        // a tile of tolerance.
        let range = WeaponRange::from_parameters(
            u64::from(*distance) + u64::from(*extra),
            matches!(kind, 8 | 17),
        )
        .ok_or_else(|| invalid("invalid weapon range"))?;
        let rounds = u16::try_from(*count).map_err(|_| invalid("weapon round count overflow"))?;
        // Keep rank-zero total damage for comparisons. Armor acts on each
        // projectile independently, including externally supplied weapons.
        let volley = damage
            .checked_add(*hit)
            .and_then(|n| n.checked_mul(*count))
            .ok_or_else(|| invalid("weapon damage overflow"))?;
        // Straight shots keep the weapon busy until idle_ticks-- == 0,
        // then restart both loading and targeting. Rank zero.
        let hold = if matches!(kind, 1 | 3) {
            u64::from(*burst) + 1
        } else {
            0
        };
        let delay = u64::from(*loading) + hold;
        if hold > u64::from(Weapon::MAX_HOLD)
            || !(1..=255).contains(&delay)
            || !(1..=65535).contains(&volley)
        {
            return Err(invalid("invalid weapon range, delay or damage"));
        }
        let magazine = if let Some(&(capacity, ticks)) = auto_refill.as_ref() {
            if !(1..=u32::from(u16::MAX)).contains(&capacity)
                || *count > capacity
                || ticks >= u32::from(u16::MAX)
            {
                return Err(invalid("invalid weapon magazine"));
            }
            Some(Magazine {
                capacity: capacity as u16,
                cost: rounds,
                period: ticks as u16 + 1,
            })
        } else {
            None
        };
        Ok(Some(Weapon {
            rounds,
            magazine,
            range,
            delay: delay as u8,
            burst_hold: Some(hold as u8),
            effect,
            damage: volley as u16,
            harm: (*harm & 7) as u8,
        }))
    }

    pub fn kind(&self, name: &str) -> Option<u32> {
        self.object(name).map(|o| o.kind)
    }

    /// Original model key from field 1, in the spelling used by the archive.
    pub fn mesh_name(&self, name: &str) -> Option<&str> {
        self.object(name)?.mesh.as_deref()
    }

    pub fn is_factory(&self, name: &str) -> bool {
        self.factory_side(name).is_some()
    }

    /// Original faction of a placed vehicle factory, independent of its owner slot.
    pub fn factory_side(&self, name: &str) -> Option<u32> {
        // BUILDING_FACTORY and BUILDING_FACTORY_LC (src/buildingkind.h).
        self.object(name)
            .filter(|o| o.kind & BUILDING == BUILDING && matches!(o.purpose, Some(6 | 0x21)))
            .map(|o| o.side)
    }

    pub fn is_ship(&self, name: &str) -> bool {
        matches!(
            self.object(name).map(|o| &o.stats),
            Some(Stats::Hull {
                travel: Some(Travel::Ship { .. }),
                ..
            })
        )
    }

    /// VALUE_MOVES bits 3..5 are the movement class. The low bits select
    /// the animation, including the rotor spin-up (src/unitvalues.h).
    pub(crate) fn aircraft_rotor(&self, name: &str) -> Option<bool> {
        let object = self.object(name)?;
        let bits = object.moves?;
        (matches!((bits >> 3) & 7, 3..=5)
            && matches!(
                object.stats,
                Stats::Hull {
                    travel: Some(Travel::Vehicle { .. }),
                    ..
                }
            ))
        .then_some(bits & 7 == 2)
    }

    pub fn drives_on_land(&self, name: &str) -> bool {
        self.object(name).is_some_and(|o| {
            o.kind & VEHICLE == VEHICLE
                && o.moves.is_some_and(|bits| (bits >> 3) & 7 <= 1)
                && matches!(
                    o.stats,
                    Stats::Hull {
                        travel: Some(_),
                        ..
                    }
                )
        })
    }
}

#[cfg(test)]
pub(crate) mod tests {
    use super::*;

    pub(crate) fn fixture() -> Vec<u8> {
        table(&[
            (b"a", BUILDING, 82, 6, 0),
            (b"b", VEHICLE, 49, 0, 8),
            (b"c", VEHICLE, 49, 0, 24),
        ])
    }

    pub(crate) fn group(count: u32) -> Vec<u8> {
        let mut bytes = b"PAR\0".to_vec();
        for n in [0u32, 1, u32::MAX, 0, 1, count] {
            bytes.extend(n.to_le_bytes());
        }
        bytes
    }

    pub(crate) fn entry(bytes: &mut Vec<u8>, name: &[u8], fields: &[u32], ammo: Option<&[u8]>) {
        named_entry(bytes, name, fields, None, ammo);
    }

    fn named_entry(
        bytes: &mut Vec<u8>,
        name: &[u8],
        fields: &[u32],
        mesh: Option<&[u8]>,
        reference: Option<&[u8]>,
    ) {
        bytes.extend((name.len() as u32).to_le_bytes());
        bytes.extend(name);
        bytes.extend(0u32.to_le_bytes());
        bytes.extend((fields.len() as u32).to_le_bytes());
        let mut tags = vec![0; fields.len()];
        if mesh.is_some() {
            tags[1] = 1;
        }
        if reference.is_some() {
            tags[24] = 1;
        }
        bytes.extend(tags);
        for (i, word) in fields.iter().enumerate() {
            if let Some(s) = match i {
                1 => mesh,
                24 => reference,
                _ => None,
            } {
                bytes.extend((s.len() as u32).to_le_bytes());
                bytes.extend(s);
            } else {
                bytes.extend(word.to_le_bytes());
            }
        }
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed7_recipe() -> io::Result<()> {
        let wd = std::env::var_os("MOON_WD").unwrap();
        let data = crate::archive::Archive::open(std::path::Path::new(&wd))?;
        let p = data.parameters()?;
        let tank = p.ed7_recipe()?.vehicle;
        assert_eq!((tank.price, tank.ticks), (2600, 2800));
        assert_eq!(tank.combat.shield.unwrap().capacity, 1800);
        assert_eq!(tank.combat.weapon.unwrap().damage, 240);
        assert_eq!(
            tank.combat.weapon.unwrap().effect,
            Effect::Beam(Beam::Thermal)
        );
        assert_eq!(tank.combat.max_temperature, 450);
        assert_eq!(p.combat("EDBMI", &[])?.max_temperature, 25_000);
        assert_eq!(
            tank.combat.electronics,
            Some(Electronics {
                threshold: 400,
                recovers: false,
            })
        );
        let mut p = p;
        set_ed_sale_ticks(&mut p, 51);
        assert!(p.ed7_loadout().is_err());
        assert!(p.ed7_recipe().is_err());
        assert!(p.ed_recipe().is_ok());
        set_ed_sale_ticks(&mut p, 50);
        assert_eq!(p.ed7_recipe()?.vehicle, tank);
        p.entries
            .get_mut(&ED7_ROCKET.to_ascii_lowercase())
            .unwrap()
            .as_mut()
            .unwrap()
            .production = Some((u32::MAX, 1));
        assert!(p.ed7_recipe().is_err());
        assert!(p.ed_recipe().is_ok());
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_vehicle_electronics() -> io::Result<()> {
        let wd = std::env::var_os("MOON_WD").unwrap();
        let data = crate::archive::Archive::open(std::path::Path::new(&wd))?;
        let p = data.parameters()?;
        for raider in p.ed1_raiders()? {
            assert_eq!(
                raider.combat.electronics,
                Some(Electronics {
                    threshold: 300,
                    recovers: true,
                })
            );
        }
        assert_eq!(
            p.combat(UCS7_SHIP, &[])?.electronics,
            Some(Electronics {
                threshold: 600,
                recovers: false,
            })
        );
        assert_eq!(p.combat("UCSUBS2", &[])?.electronics, None);
        Ok(())
    }

    #[test]
    fn self_repair_requires_a_numeric_signed_word_15() -> io::Result<()> {
        for kind in [VEHICLE, BUILDING] {
            let parse = |repair: Option<u32>| {
                let mut bytes = group(1);
                let mut hull = [0; 82];
                hull[0] = kind;
                hull[14] = 100;
                hull[15] = repair.unwrap_or_default();
                hull[31] = 1;
                entry(&mut bytes, b"hull", &hull, None);
                if repair.is_none() {
                    // A tagged empty string takes the same space as a zero word.
                    let tags = bytes.len() - 5 * hull.len();
                    bytes[tags + 15] = 1;
                }
                bytes.extend([0; 8]);
                Parameters::parse(&bytes)
            };
            for (word, rate) in [
                (0, 0),
                (u32::MAX, 0),
                (0x8000_0000, 0),
                (3, 3),
                (65_535, 100),
            ] {
                assert_eq!(parse(Some(word))?.self_repair("hull")?, rate);
            }
            assert!(parse(None).is_err());
            assert!(parse(Some(65_536)).is_err());
            assert!(parse(Some(i32::MAX as u32)).is_err());
        }
        Ok(())
    }

    #[test]
    fn hull_temperature_uses_checked_word_17() -> io::Result<()> {
        for kind in [VEHICLE, BUILDING] {
            let parse = |temperature| {
                let mut bytes = group(1);
                let mut hull = [0; 82];
                hull[0] = kind;
                hull[14] = 100;
                hull[17] = temperature;
                hull[31] = 1;
                entry(&mut bytes, b"hull", &hull, None);
                bytes.extend([0; 8]);
                Parameters::parse(&bytes)
            };
            for limit in [0, 450, u16::MAX] {
                let combat = parse(u32::from(limit))?.combat("hull", &[])?;
                assert_eq!(combat.max_temperature, limit);
            }
            assert!(parse(65_536).is_err());
        }
        Ok(())
    }

    #[test]
    fn vehicle_electronics_follow_threshold_and_recovery_bit() -> io::Result<()> {
        for (kind, threshold, flags, expected) in [
            (VEHICLE, 0, 2, Some((0, false))),
            (BUILDER, 400, 3, Some((400, true))),
            (VEHICLE, 1023, 1, Some((1023, true))),
            (VEHICLE, 1024, 1, None),
            (VEHICLE, u32::MAX, 0, None),
            (BUILDING, 500, 1, None),
        ] {
            let mut bytes = group(1);
            let mut hull = [0; 82];
            hull[0] = kind;
            hull[14] = 100;
            hull[18] = threshold;
            hull[19] = flags;
            hull[31] = 1;
            entry(&mut bytes, b"hull", &hull, None);
            bytes.extend([0; 8]);
            let combat = Parameters::parse(&bytes)?.combat("hull", &[])?;
            assert_eq!(
                combat.electronics.map(|e| (e.threshold, e.recovers)),
                expected
            );
        }
        Ok(())
    }

    #[test]
    fn electronics_threshold_and_building_repair_require_valid_fields() {
        let parse = |flags: u32, electronics: u32| {
            let mut bytes = group(2);
            let mut hull = [0; 82];
            hull[0] = BUILDING;
            hull[14] = 100;
            hull[18] = 512;
            entry(&mut bytes, b"site", &hull, None);
            let mut mount = [0; 22];
            mount[0] = REPAIR_PART;
            mount[19..22].copy_from_slice(&[flags, 7, electronics]);
            entry(&mut bytes, b"repair", &mount, None);
            bytes.extend([0; 8]);
            Parameters::parse(&bytes).unwrap()
        };
        let params = parse(2, 17);
        assert_eq!(params.disabled_excess("site", 50).unwrap(), 0);
        assert_eq!(params.disabled_excess("site", 51).unwrap(), 10);
        assert_eq!(params.disabled_excess("site", 100).unwrap(), 512);
        assert!(params.disabled_excess("site", 101).is_err());
        assert_eq!(params.building_repair("REPAIR").unwrap(), (7, 17));
        assert!(params.building_repair("site").is_err());
        for (flags, electronics) in [(1, 17), (2, 0), (2, 65_536)] {
            assert!(parse(flags, electronics).building_repair("repair").is_err());
        }
    }

    #[test]
    fn generator_levels_follow_group_order_and_distinguish_map_from_script() {
        use crate::mission::{Mission, tests::fixture_with_body};
        let mut bytes = group(1);
        bytes[8..12].copy_from_slice(&2u32.to_le_bytes());
        let mut hull = [0; 49];
        hull[0] = VEHICLE;
        hull[14] = 100;
        hull[25] = u32::MAX; // Unresolved index, resolved by name after parsing.
        hull[26] = 1;
        hull[31] = 1;
        named_entry(&mut bytes, b"hull", &hull, Some(b"Rig"), Some(b"SMALL"));
        for n in [1u32, 7, 3] {
            bytes.extend(n.to_le_bytes());
        }
        entry(&mut bytes, b"small", &[100, 20, 5], None);
        entry(&mut bytes, b"medium", &[150, 40, 4], None);
        entry(&mut bytes, b"large", &[200, 60, 3], None);
        bytes.extend([0; 8]);
        let p = Parameters::parse(&bytes).unwrap();
        assert_eq!(p.mesh_name("HULL"), Some("Rig"));
        assert_eq!(p.kind("small"), None);
        assert!(p.combat("hull", &[]).unwrap().shield.is_none());
        assert_eq!(
            p.combat_with_shield("hull", &[], 0).unwrap().shield,
            Some(Shield {
                capacity: 20,
                period: 5
            })
        );
        assert_eq!(
            p.combat_with_shield("hull", &[], 3).unwrap().shield,
            Some(Shield {
                capacity: 40,
                period: 4
            })
        );
        let mission = Mission::parse(
            &fixture_with_body(
                false,
                &[],
                &[
                    b"2,2,0,0,2,50,0,0,7 hull",
                    b"3,3,0,0,15,100,0,0,-9,-1,-1,-1,-1 hull",
                ],
            ),
            None,
        )
        .unwrap();
        let game = crate::deployment::Deployment::read(
            crate::land::Land::flat(32, 64).unwrap(),
            &mission,
            &p,
            7,
        )
        .unwrap()
        .start(2)
        .unwrap();
        let mut units = game.world().units();
        let first = units.next().unwrap();
        assert_eq!((first.hp(), first.shield()), (50, Some((60, 60))));
        assert_eq!(units.next().unwrap().shield(), None);
        // A malformed unused generator does not renumber later entries.
        let offset = bytes.len() - 8 - 4;
        bytes[offset..offset + 4].copy_from_slice(&128u32.to_le_bytes());
        let p = Parameters::parse(&bytes).unwrap();
        assert!(p.placed_combat(&mission.placements()[0]).is_err());
        assert!(p.combat_with_shield("hull", &[], 3).is_ok());
    }

    fn table(entries: &[(&[u8], u32, usize, u32, u32)]) -> Vec<u8> {
        let mut bytes = group(entries.len() as u32);
        for &(name, kind, width, purpose, moves) in entries {
            let mut fields = vec![0u32; width];
            fields[0] = kind;
            fields[14] = if kind == BUILDING { 200 } else { 100 };
            fields[21] = 2;
            fields[31] = purpose;
            if kind & VEHICLE == VEHICLE {
                fields[31..38].fill(1);
            }
            fields[38] = moves;
            entry(&mut bytes, name, &fields, None);
        }
        research::test_table(&mut bytes);
        bytes
    }

    pub(crate) fn armed_fixture(bypass: bool, hit: u32, ammo: &[u8]) -> Vec<u8> {
        let mut bytes = group(4);
        let mut hull = [0; 49];
        hull[0] = VEHICLE;
        hull[14] = 32000;
        hull[16] = 25;
        hull[21] = 2;
        hull[31] = 1;
        entry(&mut bytes, b"hull", &hull, None);
        let mut base = [0; 82];
        base[0] = BUILDING;
        base[14] = 900;
        base[16] = 50;
        base[21] = 2;
        base[31] = 6;
        entry(&mut bytes, b"base", &base, None);
        let mut gun = [0; 37];
        gun[0] = WEAPON;
        gun[14] = 3;
        gun[23] = 4;
        gun[25..35].copy_from_slice(&[u32::MAX, 8, 1, 6, 7, 2, 8, 0, 40, 10]);
        entry(&mut bytes, b"gun", &gun, Some(ammo));
        let mut round = [0; 36];
        round[0] = AMMUNITION;
        round[28] = 3;
        round[29] = 2;
        round[32] = 2 | u32::from(bypass);
        round[33] = hit;
        entry(&mut bytes, b"round", &round, None);
        bytes.extend([0; 8]);
        bytes
    }

    pub(crate) fn ucs_fixture() -> Parameters {
        let mut params = Parameters::parse(&armed_fixture(false, 18, b"round")).unwrap();
        for (from, to) in [("hull", "ucsu4l1"), ("gun", "ucswdhp2")] {
            let entry = params.entries.remove(from).unwrap();
            params.entries.insert(to.into(), entry);
        }
        params
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ucs_landing_plan() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = crate::archive::Archive::open(std::path::Path::new(&dir))?;
        let p = data.parameters()?;
        let plan = p.ucs_landing()?;
        assert_eq!((plan.price, plan.ticks, plan.demand), (500, 500, 0));
        assert_eq!(plan.combat.max_hp, 300);
        assert!(plan.combat.weapon.is_none() && plan.combat.shield.is_none());
        assert_eq!(
            plan.footprint,
            data.mesh(p.mesh_name(UCS_LANDING).unwrap())?.footprint(0)?
        );
        assert_eq!(plan.footprint, Footprint::SINGLE);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed_landing_plan() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = crate::archive::Archive::open(std::path::Path::new(&dir))?;
        let mut p = data.parameters()?;
        let plan = p.ed_landing()?;
        assert_eq!(plan, p.tutorial_landing()?);
        assert_eq!((plan.price, plan.ticks, plan.demand), (500, 500, 0));
        assert_eq!(plan.combat.max_hp, 300);
        assert_eq!((plan.combat.armor, plan.combat.sight), (0, 2));
        assert!(plan.combat.weapon.is_none() && plan.combat.shield.is_none());
        assert_eq!(
            plan.footprint,
            data.mesh(p.mesh_name(ED_LANDING).unwrap())?.footprint(0)?
        );
        assert_eq!(plan.footprint, Footprint::SINGLE);

        let i =
            p.ed.iter()
                .position(|d| d.name.eq_ignore_ascii_case(ED_LANDING))
                .unwrap();
        p.ed[i].demand = 1;
        assert!(p.ed_landing().is_err());
        p.ed[i].demand = 0;
        p.ed[i].ticks = 65_536;
        assert!(p.ed_landing().is_err());
        p.ed[i].ticks = 500;
        p.ed[i].price = 0;
        assert!(p.ed_landing().is_err());
        Ok(())
    }

    #[test]
    fn shuttle_link_requires_correct_owner_and_profile() {
        let parse = |link: &[u8], side: u32, speed: u32, slots: u32, demand: u32| {
            let mut bytes = b"PAR\0".to_vec();
            for n in [0u32, 2, 0, 1, 4, 1] {
                bytes.extend(n.to_le_bytes());
            }
            let mut pad = [0; 82];
            pad[0] = BUILDING;
            pad[14] = 100;
            pad[31] = 29;
            pad[53] = demand;
            let name = b"UCSBLZ";
            let tags = bytes.len() + name.len() + 12;
            entry(&mut bytes, name, &pad, None);
            // Field 67 is a string, followed by a numeric reference slot.
            bytes[tags + 67] = 1;
            let field = tags + pad.len() + 67 * 4;
            bytes.splice(
                field..field + 4,
                (link.len() as u32)
                    .to_le_bytes()
                    .into_iter()
                    .chain(link.iter().copied()),
            );
            for n in [side, 5, 1] {
                bytes.extend(n.to_le_bytes());
            }
            let mut shuttle = [0; 43];
            shuttle[0] = 0x0404_0101;
            shuttle[14] = 100;
            shuttle[31] = speed;
            shuttle[33] = slots;
            entry(&mut bytes, b"UCSUTA1", &shuttle, None);
            research::test_table(&mut bytes);
            Parameters::parse(&bytes).unwrap()
        };
        let p = parse(b"ucsuta1", 1, 10, 15, 0);
        assert_eq!(p.transport_pad(1).unwrap(), "UCSBLZ");
        assert!(p.transport_pad(2).is_err());
        for p in [
            parse(b"EDUTA1", 1, 10, 15, 0),
            parse(b"UCSUTA1", 2, 10, 15, 0),
            parse(b"UCSUTA1", 1, 9, 15, 0),
            parse(b"UCSUTA1", 1, 10, 14, 0),
            parse(b"UCSUTA1", 1, 10, 15, 1),
        ] {
            assert!(p.transport_pad(1).is_err());
        }
    }

    #[test]
    fn ucs_defender_uses_the_placed_design_even_when_research_is_locked() {
        let mut bytes = b"PAR\0".to_vec();
        for n in [0u32, 3, 0] {
            bytes.extend(n.to_le_bytes());
        }
        let mut hull = [0; 49];
        hull[0] = VEHICLE;
        hull[4..6].copy_from_slice(&[1200, 1200]);
        hull[14] = 900;
        hull[16] = 75;
        hull[27] = 256;
        hull[31] = 1;
        let mut gun = [0; 37];
        gun[0] = WEAPON;
        gun[4..6].copy_from_slice(&[700, 1200]);
        gun[15] = 256;
        gun[26..35].copy_from_slice(&[13, 1, 9, 0, 0, 5, 0, 30, 50]);
        let mut ammo = [0; 36];
        ammo[0] = AMMUNITION;
        ammo[32] = 5;
        ammo[33] = 50;
        for (kind, name, values) in [
            (1, "UCSUHL1", &hull[..]),
            (2, "ucswbhp1", &gun[..]),
            (3, "shot", &ammo[..]),
        ] {
            for n in [1u32, kind, 1] {
                bytes.extend(n.to_le_bytes());
            }
            let at = bytes.len() + name.len() + 4;
            entry(
                &mut bytes,
                name.as_bytes(),
                values,
                (kind == 2).then_some(b"shot"),
            );
            if kind != 3 {
                bytes.splice(at..at + 4, [1, 0, 0, 0, 0, 0, 0, 0]);
            }
        }
        research::test_table(&mut bytes);
        let mut params = Parameters::parse(&bytes).unwrap();
        let defender = params.ucs_defender().unwrap();
        assert_eq!((defender.price, defender.ticks), (1900, 2400));
        assert_eq!((defender.combat.max_hp, defender.combat.armor), (900, 75));
        let weapon = defender.combat.weapon.unwrap();
        assert_eq!(
            (
                weapon.damage,
                weapon.range.tiles(),
                weapon.delay,
                weapon.harm
            ),
            (50, 9, 5, 5)
        );
        params.ucs[1].price = i32::MAX as u32;
        assert!(params.ucs_defender().is_err());
        params.ucs[1].price = 90;
        params.ucs[1].ticks = 100;
        let alternate = params.ucs_defender().unwrap();
        assert_eq!((alternate.price, alternate.ticks), (1290, 1300));
        params.ucs[1].mask = 128;
        assert!(params.ucs_defender().is_err());
        params.ucs.clear();
        assert!(params.ucs_defender().is_err());
    }

    pub(crate) fn ed_fixture() -> Vec<u8> {
        ed_table(false)
    }

    pub(crate) fn ed_table(mesh_names: bool) -> Vec<u8> {
        ed_table_with_demand(mesh_names, 12)
    }

    pub(crate) fn ed_table_with_demand(mesh_names: bool, demand: u32) -> Vec<u8> {
        let mut bytes = b"PAR\0".to_vec();
        bytes.extend([0; 12]);
        let mut groups = 0u32;
        let mut add = |side: u32,
                       group: u32,
                       name: &[u8],
                       fields: &[u32],
                       ammo: Option<&[u8]>,
                       locked: bool| {
            groups += 1;
            for n in [side, group, 1] {
                bytes.extend(n.to_le_bytes());
            }
            let start = bytes.len();
            named_entry(&mut bytes, name, fields, mesh_names.then_some(name), ammo);
            if locked {
                let at = start + 4 + name.len();
                bytes.splice(at..at + 4, [1, 0, 0, 0, 0, 0, 0, 0]);
                // Even without prerequisites a later upgrade cannot be
                // selected before this group's first level.
                bytes[start - 4..start].copy_from_slice(&2u32.to_le_bytes());
                entry(&mut bytes, b"upgrade", fields, ammo);
            }
        };
        let mut building = [0; 82];
        building[0] = BUILDING;
        building[4] = 83;
        building[5] = 400;
        building[14] = 300;
        building[21] = 2;
        building[31] = 1;
        building[57] = 17;
        building[58] = 7;
        add(2, 4, b"plant", &building, None, false);
        if mesh_names {
            add(1, 4, UCS_PLANT.as_bytes(), &building, None, false);
        }
        building[31] = 6;
        building[53] = demand;
        add(1, 4, b"other", &building, None, false);
        add(2, 4, b"locked", &building, None, true);
        building[4] = 94;
        add(2, 4, b"factory", &building, None, false);
        building[4] = 1;
        add(2, 4, b"alternate", &building, None, false);
        building[4] = 40;
        building[5] = 100;
        building[53] = 1;
        for (kind, name) in [(5, "base"), (9, "mine"), (10, "refinery")] {
            building[31] = kind;
            building[61] = match kind {
                9 => 0x01,
                10 => 0x10,
                _ => 0,
            };
            building[62] = if kind == 9 { 160 } else { 0 };
            building[65] = if kind == 10 { 50 } else { 0 };
            add(2, 4, name.as_bytes(), &building, None, false);
        }
        let mut hull = [0; 64];
        hull[0] = BUILDER;
        hull[4] = 51;
        hull[5] = 201;
        hull[14] = 150;
        hull[21] = 2;
        hull[31] = 1;
        add(2, 1, b"builder", &hull, None, false);
        hull[0] = VEHICLE;
        hull[27] = 12;
        add(2, 1, b"hull", &hull, None, false);
        hull[4] = 35;
        hull[5] = 100;
        hull[14] = 180;
        hull[27] = 512;
        add(2, 1, b"truck", &hull, None, false);
        let mut arm = [0; 23];
        arm[0] = WORKING_MOUNT;
        arm[4] = 15;
        arm[5] = 50;
        arm[14] = 3;
        arm[15] = 513;
        add(2, 6, b"air_arm", &arm, None, false);
        arm[15] = 512;
        arm[19..=22].copy_from_slice(&[0, 24, 25, 48]);
        add(2, 6, b"EDSCA1", &arm, None, false);
        let mut gun = [0; 37];
        gun[0] = WEAPON;
        gun[14] = 3;
        gun[4] = 22;
        gun[5] = 120;
        gun[15] = 5;
        gun[26..35].copy_from_slice(&[4, 1, 5, 9, 0, 7, 1, 0, 50]);
        add(2, 2, b"wrong_mask", &gun, Some(b"round"), false);
        gun[15] = 4;
        gun[29] = 10;
        add(2, 2, b"gun", &gun, Some(b"ROUND"), false);
        let mut ammo = [0; 36];
        ammo[0] = AMMUNITION;
        ammo[33] = 8;
        add(0, 3, b"round", &ammo, None, false);
        bytes[8..12].copy_from_slice(&groups.to_le_bytes());
        research::test_table(&mut bytes);
        bytes
    }

    #[test]
    fn recipe_uses_unlocked_ed_groups_and_matching_equipment_in_file_order() {
        let p = Parameters::parse(&ed_fixture()).unwrap();
        assert!(p.is_builder("BUILDER"));
        assert!(!p.is_builder("hull"));
        let r = p.ed_recipe().unwrap();
        let plant = r.plan(Building::PowerPlant);
        let factory = r.plan(Building::Factory);
        for kind in [Building::Base, Building::Mine, Building::Refinery] {
            let plan = r.plan(kind);
            assert_eq!((plan.price, plan.ticks, plan.demand), (40, 100, 1));
        }
        assert_eq!((plant.price, factory.price, r.vehicle.price), (83, 94, 73));
        assert_eq!(
            (plant.ticks, factory.ticks, r.vehicle.ticks),
            (400, 400, 321)
        );
        assert_eq!((r.capacity, r.reach, factory.demand), (17, 7, 12));
        assert_eq!(r.vehicle.combat.weapon.unwrap().damage, 18);
        assert_eq!((r.carrier.price, r.carrier.ticks), (50, 150));
        assert_eq!((r.carrier.combat.max_hp, r.carrier.combat.sight), (180, 3));
        assert!(r.carrier.combat.weapon.is_none());
        assert_eq!(
            (
                r.vehicle.combat.sight,
                factory.combat.sight,
                plant.combat.sight
            ),
            (3, 2, 2)
        );
    }

    #[test]
    fn timed_ed_recipe_checks_the_selected_carrier_arm() -> io::Result<()> {
        use crate::world::World;

        let bytes = ed_fixture();
        let mut p = Parameters::parse(&bytes)?;
        assert_eq!(p.ed_vehicle_design(true)?, ("truck", "edsca1"));
        p.timed_ed_recipe()?;
        // objects.cpp plays one tick per frame transition, then signals
        // completion. carrier.cpp transfers on the following tick.
        let [first, extended, loaded, last] = ED_ARM_FRAMES;
        let empty = extended - first;
        let full = last - loaded;
        assert_eq!(u32::from(World::ED_PICKUP_TICK), empty + 2);
        assert_eq!(u32::from(World::ED_DELIVERY_TICK), full + 2);
        assert_eq!(u32::from(World::ED_TRANSFER_TICKS), empty + full + 3);
        // Two count words and 23 numeric field tags follow the name.
        let fields = bytes.windows(6).position(|s| s == b"EDSCA1").unwrap() + 6 + 8 + 23;
        for (index, frame) in ED_ARM_FRAMES.into_iter().enumerate() {
            let mut changed = bytes.clone();
            let at = fields + (19 + index) * 4;
            changed[at..at + 4].copy_from_slice(&(frame + 256).to_le_bytes());
            let p = Parameters::parse(&changed)?;
            assert!(p.timed_ed_recipe().is_err());
            p.ed_recipe()?;
        }

        // Another compatible mount can precede EDSCA1 in file order.
        p.ed.iter_mut().find(|d| d.name == "air_arm").unwrap().mask = 512;
        p.entries
            .get_mut("air_arm")
            .unwrap()
            .as_mut()
            .unwrap()
            .stats = Stats::WorkingMount(ED_ARM_FRAMES.map(Some));
        assert_eq!(p.ed_vehicle_design(true)?, ("truck", "air_arm"));
        assert!(p.timed_ed_recipe().is_err());
        p.ed_recipe()?;
        Ok(())
    }

    #[test]
    fn timed_ed_recipe_requires_carrier_docks_at_both_ends() {
        for name in ["mine", "refinery"] {
            let mut p = Parameters::parse(&ed_fixture()).unwrap();
            let site = p.ed.iter().position(|d| d.name == name).unwrap();
            for docks in [0, 0x20] {
                p.ed[site].docks = docks;
                assert!(p.timed_ed_recipe().is_err());
                assert!(p.ed_recipe().is_ok());
            }
            for docks in [0x01, 0x10, 0x11, 0x30] {
                p.ed[site].docks = docks;
                assert!(p.timed_ed_recipe().is_ok());
            }
        }
    }

    #[test]
    fn timed_ed_recipe_requires_the_installed_mine_duration() {
        let mut p = Parameters::parse(&ed_fixture()).unwrap();
        assert!(p.timed_ed_recipe().is_ok());
        let mine = p.ed.iter().position(|d| d.name == "mine").unwrap();
        for ticks in [0, 159, 161, 65_536 + 160] {
            p.ed[mine].loading_ticks = ticks;
            assert!(p.timed_ed_recipe().is_err());
            assert!(p.ed_recipe().is_ok());
        }
    }

    pub(crate) fn set_ed_sale_ticks(p: &mut Parameters, ticks: u32) {
        let refinery = p.ed_building_design(Building::Refinery).unwrap().to_owned();
        p.ed.iter_mut()
            .find(|d| d.name == refinery)
            .unwrap()
            .sale_ticks = ticks;
    }

    #[test]
    fn timed_ed_recipe_rejects_incompatible_refinery_sale_ticks() {
        let mut p = Parameters::parse(&ed_fixture()).unwrap();
        assert!(p.timed_ed_recipe().is_ok());
        for ticks in [0, 49, 51, 256 + 50] {
            set_ed_sale_ticks(&mut p, ticks);
            assert!(p.timed_ed_recipe().is_err());
            assert!(p.ed_recipe().is_ok());
        }
    }

    #[test]
    fn reject_incomplete_or_unusable_recipes() {
        let load = || Parameters::parse(&ed_fixture()).unwrap();
        for group in [1, 2, 3, 4, 6] {
            let mut p = load();
            p.ed.retain(|d| d.group != group);
            assert!(p.ed_recipe().is_err());
        }
        for name in [
            "gun", "factory", "plant", "base", "mine", "refinery", "truck", "edsca1",
        ] {
            let mut p = load();
            let design = p.ed.iter_mut().find(|d| d.name == name).unwrap();
            design.ticks = u16::MAX as u32 + 1;
            assert!(p.ed_recipe().is_err());
        }
        let mut p = load();
        p.ed.iter_mut().find(|d| d.name == "gun").unwrap().price = u32::MAX;
        assert!(p.ed_recipe().is_err());
        let mut p = load();
        p.ed.iter_mut()
            .find(|d| d.name == "plant")
            .unwrap()
            .capacity = 1;
        assert!(p.ed_recipe().is_err());
    }

    #[test]
    fn sight_uses_the_longest_range_even_after_the_first_weapon() {
        let mut bytes = armed_fixture(false, 18, b"round");
        bytes.truncate(bytes.len() - 8);
        bytes[24..28].copy_from_slice(&5u32.to_le_bytes());
        let mut radar = [0; 25];
        radar[0] = 0x802;
        radar[14] = 6;
        entry(&mut bytes, b"radar", &radar, None);
        bytes.extend([0; 8]);
        let params = Parameters::parse(&bytes).unwrap();
        let player = params.combat("hull", &["gun@radar".into()]).unwrap();
        assert_eq!(player.sight, 6);
        assert_eq!(player.weapon.unwrap().damage, 50);
        assert_eq!(params.combat("base", &["radar".into()]).unwrap().sight, 6);
        let sight = bytes.len() - 8 - (25 - 14) * 4;
        bytes[sight] = 32;
        assert!(Parameters::parse(&bytes).is_err());
    }

    #[test]
    fn air_targets_include_attachments_and_preserve_the_ground_gun() -> io::Result<()> {
        let mut bytes = armed_fixture(false, 18, b"round");
        bytes.truncate(bytes.len() - 8);
        bytes[24..28].copy_from_slice(&8u32.to_le_bytes());
        for (name, kind, targets, added) in [
            (b"aa".as_slice(), 13, 2, 6),
            (b"dual", 6, 3, 3),
            (b"special", 9, 3, 5),
            (b"bad", 4, 2, u32::MAX),
        ] {
            let mut gun = [0; 37];
            gun[0] = WEAPON;
            gun[26..35].copy_from_slice(&[kind, targets, 6, added, 0, 5, 0, 15, 100]);
            entry(&mut bytes, name, &gun, Some(b"round"));
        }
        bytes.extend([0; 8]);
        let p = Parameters::parse(&bytes)?;
        let parts = ["gun@gun".into(), "special@aa".into(), "dual".into()];
        assert_eq!(p.combat("hull", &parts)?.weapon.unwrap().damage, 50);
        let AirWeapon::Separate(aa) = p.air_weapon(&parts)? else {
            panic!("expected independent anti-air gun");
        };
        assert_eq!(
            (aa.damage, aa.delay, aa.magazine.unwrap().period),
            (24, 5, 16)
        );
        assert!(p.combat("hull", &["aa".into()])?.weapon.is_none());
        assert_eq!(p.air_weapon(&["aa".into()])?, AirWeapon::Separate(aa));
        assert_eq!(p.air_weapon(&["aa@dual".into()])?, AirWeapon::Shared);
        assert_eq!(p.air_weapon(&["special@gun".into()])?, AirWeapon::None);
        assert!(p.air_weapon(&["gun@bad".into()]).is_err());
        Ok(())
    }

    #[test]
    fn ordinary_shots_follow_the_mount_for_tracing_and_burst_timing() {
        let mut p = Parameters::parse(&armed_fixture(false, 18, b"round")).unwrap();
        for (firing, hold, effect) in [
            (1, 4, Effect::Direct),
            (3, 4, Effect::Direct),
            (4, 0, Effect::Traced),
            (5, 0, Effect::Direct),
            (8, 0, Effect::Direct),
        ] {
            let Stats::Mount { kind, .. } =
                &mut p.entries.get_mut("gun").unwrap().as_mut().unwrap().stats
            else {
                panic!()
            };
            *kind = firing;
            let gun = p.combat("hull", &["gun".into()]).unwrap().weapon.unwrap();
            assert_eq!((gun.burst_hold, gun.delay), (Some(hold), 8 + hold));
            assert_eq!(gun.effect, effect);
        }
    }

    #[test]
    fn beams_require_matching_selected_ammunition_and_firing_mode() -> io::Result<()> {
        let mut bytes = group(11);
        let mut gun = [0; 37];
        gun[0] = WEAPON;
        gun[26..33].copy_from_slice(&[3, 1, 6, 0, 0, 12, 1]);
        entry(&mut bytes, b"beam", &gun, Some(b"ordinary"));
        gun[26] = 1;
        entry(&mut bytes, b"other", &gun, Some(b"electric"));
        for (name, kind, burst, harm) in [
            ("ordinary", 4, 8, 5),
            ("electric", 3, 8, 5),
            ("long", 3, 9, 5),
            ("wrong_harm", 3, 8, 4),
            ("extra_bits", 3, 8, 13),
            ("thermal", 1, 20, 5),
            ("short", 1, 19, 5),
            ("thermal_harm", 1, 20, 4),
            ("thermal_bits", 1, 20, 13),
        ] {
            let mut round = [0; 36];
            round[0] = AMMUNITION;
            round[21] = kind;
            round[28] = burst;
            round[32] = harm;
            round[33] = 73;
            entry(&mut bytes, name.as_bytes(), &round, None);
        }
        bytes.extend([0; 8]);
        let p = Parameters::parse(&bytes)?;
        let beam = &p.object("beam").unwrap().stats;
        let ordinary = p.weapon(beam, GROUND)?.unwrap();
        assert_eq!(ordinary.effect, Effect::Direct);
        let electric = p.weapon_with_ammo(beam, GROUND, Some("electric"))?.unwrap();
        assert_eq!(
            electric,
            Weapon {
                effect: Effect::Beam(Beam::Electric),
                ..ordinary
            }
        );
        for key in ["long", "wrong_harm", "extra_bits", "thermal"] {
            assert!(p.weapon_with_ammo(beam, GROUND, Some(key)).is_err());
        }
        let other = &p.object("other").unwrap().stats;
        assert!(p.weapon(other, GROUND).is_err());
        let thermal = p.weapon_with_ammo(other, GROUND, Some("thermal"))?.unwrap();
        assert_eq!(thermal.effect, Effect::Beam(Beam::Thermal));
        assert_eq!((thermal.burst_hold, thermal.delay), (Some(21), 33));
        let ordinary = p
            .weapon_with_ammo(other, GROUND, Some("ordinary"))?
            .unwrap();
        assert_eq!(ordinary.effect, Effect::Direct);
        for key in ["short", "thermal_harm", "thermal_bits"] {
            assert!(p.weapon_with_ammo(other, GROUND, Some(key)).is_err());
        }
        Ok(())
    }

    fn selected_rocket(
        [kind, targets, mode, shots]: [u32; 4],
        [subkind, speed, burst, area, radius, harm]: [u32; 6],
    ) -> io::Result<Weapon> {
        let mut bytes = group(3);
        let mut gun = [0; 37];
        gun[0] = WEAPON;
        gun[23] = shots;
        gun[26..33].copy_from_slice(&[kind, targets, 8, 0, mode, 12, 1]);
        entry(&mut bytes, b"launcher", &gun, Some(b"ordinary"));
        let mut shot = [0; 36];
        shot[0] = AMMUNITION;
        shot[33] = 20;
        entry(&mut bytes, b"ordinary", &shot, None);
        shot[21..23].copy_from_slice(&[6, subkind]);
        shot[27..33].copy_from_slice(&[speed, burst, 0, area, radius, harm]);
        entry(&mut bytes, b"rocket", &shot, None);
        bytes.extend([0; 8]);
        let p = Parameters::parse(&bytes)?;
        let stats = &p.object("launcher").unwrap().stats;
        let domain = GROUND | AIR;
        let ordinary = p.weapon(stats, domain)?.unwrap();
        assert_eq!(ordinary.effect == Effect::Traced, kind == 4);
        assert!(matches!(ordinary.effect, Effect::Direct | Effect::Traced));
        Ok(p.weapon_with_ammo(stats, domain, Some("rocket"))?.unwrap())
    }

    #[test]
    fn only_dedicated_air_launchers_track_the_selected_rocket() -> io::Result<()> {
        let flight = [4, 40, 0, 0, 1, 2];
        let mount = [6, 2, 0, 1];
        // EDWSPECIAL cycles two muzzles but fires one round per attack.
        for launcher in [mount, [6, 2, 0, 2]] {
            let gun = selected_rocket(launcher, flight)?;
            assert_eq!(gun.effect, Effect::GuidedAir);
            assert_eq!((gun.rounds, gun.damage, gun.harm), (1, 20, 2));
            assert_eq!((gun.burst_hold, gun.delay), (Some(0), 12));
        }
        for launcher in [[6, 1, 0, 1], [6, 3, 0, 1], [6, 3, 1, 2]] {
            assert_eq!(selected_rocket(launcher, flight)?.effect, Effect::Direct);
        }
        for subkind in [2, 3] {
            let mut other = flight;
            other[0] = subkind;
            assert_eq!(selected_rocket(mount, other)?.effect, Effect::Direct);
        }
        for bad in [[4, 2, 0, 1], [6, 2, 1, 2], [6, 2, 2, 2]] {
            assert!(selected_rocket(bad, flight).is_err(), "{bad:?}");
        }
        for bad in [
            [4, 60, 0, 0, 1, 2],
            [4, 40, 1, 0, 1, 2],
            [4, 40, 0, 1, 1, 2],
            [4, 40, 0, 0, 2, 2],
            [4, 40, 0, 0, 1, 3],
        ] {
            assert!(selected_rocket(mount, bad).is_err(), "{bad:?}");
        }
        Ok(())
    }

    #[test]
    fn point_rockets_require_matching_selected_round_and_mount() -> io::Result<()> {
        let load = selected_rocket;
        for (speed, kind) in [(40, RocketKind::Original), (60, RocketKind::Updated)] {
            let rocket = [1, speed, 0, 0, 1, 2];
            for (mode, shots, rounds) in [
                (0, 4, 1),
                (1, 2, 2),
                (1, 3, 3),
                (1, 4, 4),
                (2, 2, 1),
                (2, 4, 2),
            ] {
                let gun = load([6, 3, mode, shots], rocket)?;
                assert_eq!(gun.effect, Effect::PointRocket(kind));
                assert_eq!((gun.rounds, gun.damage, gun.harm), (rounds, 20 * rounds, 2));
                assert_eq!((gun.burst_hold, gun.delay), (Some(0), 12));
            }
            for bad in [
                [4, 3, 1, 2],
                [6, 1, 1, 2],
                [6, 2, 1, 2],
                [6, 3, 1, 1],
                [6, 3, 1, 5],
                [6, 3, 2, 6],
                [6, 3, 3, 2],
            ] {
                assert!(load(bad, rocket).is_err(), "{bad:?}");
            }
        }
        let pair = [6, 3, 1, 2];
        for (subkind, speed) in [(1, 160), (2, 40), (2, 60), (3, 60), (4, 60)] {
            let gun = load(pair, [subkind, speed, 0, 0, 1, 2])?;
            assert_eq!(gun.effect, Effect::Direct);
            assert_eq!((gun.rounds, gun.damage, gun.harm), (2, 40, 2));
        }
        for bad in [
            [1, 59, 0, 0, 1, 2],
            [1, 40, 0, 1, 1, 2],
            [1, 40, 0, 0, 1, 3],
            [1, 60, 1, 0, 1, 2],
            [1, 60, 0, 1, 1, 2],
            [1, 60, 0, 0, 2, 2],
            [1, 60, 0, 0, 1, 3],
            [1, 60, 0, 0, 1, 10],
        ] {
            assert!(load(pair, bad).is_err(), "{bad:?}");
        }
        let heavy = [1, 55, 0, 0, 1, 3];
        let single = [6, 1, 0, 1];
        let gun = load(single, heavy)?;
        assert_eq!(gun.effect, Effect::PointRocket(RocketKind::Heavy));
        assert_eq!((gun.rounds, gun.damage, gun.harm), (1, 20, 3));
        assert_eq!((gun.burst_hold, gun.delay), (Some(0), 12));
        for bad in [
            [4, 1, 0, 1],
            [6, 3, 0, 1],
            [6, 2, 0, 1],
            [6, 1, 1, 2],
            [6, 1, 2, 2],
        ] {
            assert!(load(bad, heavy).is_err(), "{bad:?}");
        }
        for bad in [
            [1, 40, 0, 0, 1, 3],
            [1, 55, 1, 0, 1, 3],
            [1, 55, 0, 1, 1, 3],
            [1, 55, 0, 0, 2, 3],
            [1, 55, 0, 0, 1, 2],
        ] {
            assert!(load(single, bad).is_err(), "{bad:?}");
        }
        Ok(())
    }

    #[test]
    fn selected_ion_round_requires_a_single_unheld_shot() -> io::Result<()> {
        let load = |mount, flight, text: Option<usize>| -> io::Result<Weapon> {
            let (firing, mode, shots, burst, harm) = mount;
            let [speed, area, radius]: [u32; 3] = flight;
            let mut bytes = group(3);
            let mut gun = [0; 37];
            gun[0] = WEAPON;
            gun[23] = shots;
            gun[26..33].copy_from_slice(&[firing, 1, 8, 0, mode, 20, 1]);
            entry(&mut bytes, b"gun", &gun, Some(b"ordinary"));
            for (name, kind) in [("ordinary", 4), ("ion", 12)] {
                let mut round = [0; 36];
                round[0] = AMMUNITION;
                round[21] = kind;
                if kind == 12 {
                    round[27] = speed;
                    round[30] = area;
                    round[31] = radius;
                }
                round[28] = burst;
                round[32] = harm;
                round[33] = 100;
                if let Some(i) = text.filter(|_| kind == 12) {
                    // A string tag with zero length takes the place of the word.
                    round[i] = 0;
                    let tags = bytes.len() + 12 + name.len();
                    entry(&mut bytes, name.as_bytes(), &round, None);
                    bytes[tags + i] = 1;
                } else {
                    entry(&mut bytes, name.as_bytes(), &round, None);
                }
            }
            bytes.extend([0; 8]);
            let p = Parameters::parse(&bytes)?;
            let mount = &p.object("gun").unwrap().stats;
            assert_eq!(p.weapon(mount, GROUND)?.unwrap().effect, Effect::Direct);
            Ok(p.weapon_with_ammo(mount, GROUND, Some("ion"))?.unwrap())
        };
        let ion = (12, 0, 1, 0, 5);
        let gun = load(ion, [80, 0, 1], None)?;
        assert_eq!(gun.effect, Effect::Ion(IonSpeed::Updated));
        assert_eq!(
            load(ion, [64, 0, 1], None)?.effect,
            Effect::Ion(IonSpeed::Original)
        );
        assert_eq!((gun.burst_hold, gun.delay, gun.rounds), (Some(0), 20, 1));
        for invalid in [
            (13, 0, 1, 0, 5),
            (3, 0, 1, 0, 5),
            (12, 1, 1, 0, 5),
            (12, 1, 2, 0, 5),
            (12, 2, 4, 0, 5),
            (12, 0, 1, 1, 5),
            (12, 0, 1, 0, 4),
            (12, 0, 1, 0, 13),
        ] {
            assert!(load(invalid, [80, 0, 1], None).is_err());
        }
        for flight in [[0, 0, 1], [81, 0, 1], [80, 1, 1], [80, 0, 0], [80, 0, 2]] {
            assert!(load(ion, flight, None).is_err());
        }
        for field in [21, 27, 30, 31] {
            assert!(load(ion, [80, 0, 1], Some(field)).is_err());
        }
        Ok(())
    }

    #[test]
    fn selected_plasma_round_checks_flight_and_mount() -> io::Result<()> {
        let load = |mount, flight| -> io::Result<Weapon> {
            let [firing, targets, mode, shots]: [u32; 4] = mount;
            let [speed, burst, area, radius, harm]: [u32; 5] = flight;
            let mut bytes = group(3);
            let mut gun = [0; 37];
            gun[0] = WEAPON;
            gun[23] = shots;
            gun[26..33].copy_from_slice(&[firing, targets, 7, 0, mode, 5, 1]);
            entry(&mut bytes, b"gun", &gun, Some(b"ordinary"));
            let mut round = [0; 36];
            round[0] = AMMUNITION;
            round[21] = 4;
            round[33] = 25;
            entry(&mut bytes, b"ordinary", &round, None);
            round[21] = 13;
            round[27..33].copy_from_slice(&[speed, burst, 0, area, radius, harm]);
            entry(&mut bytes, b"plasma", &round, None);
            bytes.extend([0; 8]);
            let p = Parameters::parse(&bytes)?;
            let mount = &p.object("gun").unwrap().stats;
            let domain = GROUND | AIR;
            let ordinary = p.weapon(mount, domain)?.unwrap();
            assert_eq!(ordinary.effect == Effect::Traced, firing == 4);
            assert!(matches!(ordinary.effect, Effect::Direct | Effect::Traced));
            Ok(p.weapon_with_ammo(mount, domain, Some("plasma"))?.unwrap())
        };
        let ground = [120, 0, 0, 1, 5];
        let air = [170, 0, 0, 1, 5];
        let ufo = [64, 0, 0, 1, 3];
        for n in [1, 2] {
            let gun = load([13, 1, n - 1, n], ground)?;
            assert_eq!(gun.effect, Effect::Plasma);
            assert_eq!(u32::from(gun.rounds), n);
            assert_eq!(gun.damage, 25 * gun.rounds);
            assert_eq!(gun.burst_hold, Some(0));
            let aa = load([13, 2, n - 1, n], air)?;
            assert_eq!(aa.effect, Effect::AirPlasma);
            assert_eq!((aa.rounds, aa.damage), (gun.rounds, gun.damage));
            assert_eq!((aa.harm, aa.burst_hold), (5, Some(0)));
        }
        let pair = [13, 1, 1, 2];
        let slow = load(pair, ufo)?;
        assert_eq!(slow.effect, Effect::UfoPlasma);
        assert_eq!((slow.rounds, slow.harm, slow.burst_hold), (2, 3, Some(0)));
        assert!(load([13, 1, 0, 1], ufo).is_err());
        assert!(load([13, 2, 1, 2], ufo).is_err());
        assert!(load([13, 3, 1, 2], air).is_err());
        for bad in [[169, 0, 0, 1, 5], [170, 0, 0, 1, 3], [170, 0, 1, 1, 5]] {
            assert!(load([13, 2, 1, 2], bad).is_err());
        }
        for bad in [
            [1, 1, 1, 2],
            [4, 1, 1, 2],
            [13, 2, 1, 2],
            [13, 3, 1, 2],
            [13, 1, 1, 3],
            [13, 1, 2, 4],
        ] {
            assert!(load(bad, ground).is_err());
        }
        for bad in [
            air,
            [0, 0, 0, 1, 5],
            [121, 0, 0, 1, 5],
            [120, 1, 0, 1, 5],
            [120, 0, 1, 1, 5],
            [120, 0, 0, 2, 5],
            [120, 0, 0, 1, 3],
            [120, 0, 0, 1, 13],
            [64, 0, 0, 1, 5],
        ] {
            assert!(load(pair, bad).is_err());
        }
        Ok(())
    }

    #[test]
    fn projectile_count_matches_the_ammunition_mode() -> io::Result<()> {
        let mut bytes = armed_fixture(false, 18, b"round");
        bytes.truncate(bytes.len() - 8);
        bytes[24..28].copy_from_slice(&8u32.to_le_bytes());
        for mode in 0..4 {
            let mut gun = [0; 37];
            gun[0] = WEAPON;
            gun[23] = 4;
            gun[26..35].copy_from_slice(&[6, 1, 6, 2, mode, 10, 1, 0, 100]);
            entry(
                &mut bytes,
                format!("mode{mode}").as_bytes(),
                &gun,
                Some(b"round"),
            );
        }
        bytes.extend([0; 8]);
        let p = Parameters::parse(&bytes)?;
        for (mode, rounds) in [1, 4, 2, 1].into_iter().enumerate() {
            let weapon = p.combat("hull", &[format!("mode{mode}")])?.weapon.unwrap();
            assert_eq!(weapon.rounds, rounds);
            assert_eq!(weapon.damage, 20 * rounds);
            assert!(weapon.magazine.is_none());
        }
        let gun = p.combat("hull", &["gun".into()])?.weapon.unwrap();
        assert_eq!(gun.rounds, gun.magazine.unwrap().cost);
        assert_eq!((gun.rounds, gun.damage), (2, 50));
        Ok(())
    }

    #[test]
    fn weapon_magazine_uses_wait_mode_and_validates_refill_bounds() {
        let mut p = Parameters::parse(&armed_fixture(false, 18, b"round")).unwrap();
        let gun = |p: &Parameters| {
            p.combat("hull", &["gun".into()])
                .map(|c| c.weapon.unwrap().magazine)
        };
        assert_eq!(
            gun(&p).unwrap(),
            Some(Magazine {
                capacity: 10,
                cost: 2,
                period: 41
            })
        );
        for settings in [Some((1, 0)), Some((65536, 0)), Some((10, 65535)), None] {
            let Stats::Mount { auto_refill, .. } =
                &mut p.entries.get_mut("gun").unwrap().as_mut().unwrap().stats
            else {
                panic!()
            };
            *auto_refill = settings;
            if settings.is_some() {
                assert!(gun(&p).is_err());
            } else {
                assert_eq!(gun(&p).unwrap(), None);
            }
        }
    }

    #[test]
    fn reject_impossible_hulls_and_bad_ammunition() {
        for (i, value) in [(14, 0), (14, 65536), (16, 101), (21, 32)] {
            let mut hull = [0; 49];
            hull[0] = VEHICLE;
            hull[14] = 100;
            hull[31] = 1;
            hull[i] = value;
            let mut bytes = group(1);
            entry(&mut bytes, b"hull", &hull, None);
            bytes.extend([0; 8]);
            assert!(Parameters::parse(&bytes).is_err());
        }
        for (hit, ammo) in [
            (u32::MAX, "round"),
            (40000, "round"),
            (10, "base"),
            (10, "absent"),
        ] {
            let p = Parameters::parse(&armed_fixture(false, hit, ammo.as_bytes())).unwrap();
            assert!(p.combat("hull", &["gun".into()]).is_err());
        }
    }

    #[test]
    fn travel_uses_the_hull_domain_and_checks_the_selected_time() {
        let parse = |flags, land: [u32; 4], shallow, deep| {
            let mut bytes = group(1);
            let mut hull = [0; 49];
            hull[0] = VEHICLE;
            hull[14] = 100;
            hull[31..35].copy_from_slice(&land);
            hull[35..39].copy_from_slice(&[shallow, deep, 7, flags]);
            entry(&mut bytes, b"unit", &hull, None);
            bytes.extend([0; 8]);
            Parameters::parse(&bytes)
        };
        let land = [10, 9, 14, 16];
        let ground = parse(0x101, land, 15, 12).unwrap();
        assert_eq!(ground.aircraft_rotor("unit"), None);
        assert_eq!(
            ground.combat("unit", &[]).unwrap().travel,
            Travel::Vehicle {
                straight: 10,
                paved: 9,
                rough: 14,
                shore: 16,
            }
        );
        for (flags, rotor) in [(26, true), (36, false), (44, false)] {
            let params = parse(flags, land, 15, 12).unwrap();
            assert_eq!(
                params.combat("unit", &[]).unwrap().travel,
                Travel::vehicle(7)
            );
            assert_eq!(params.aircraft_rotor("unit"), Some(rotor));
        }
        assert!(parse(48, land, 15, 12).is_err());
        assert!(parse(0, [0, 9, 14, 16], 15, 12).is_err());
        // 47,662 is the largest straight time with a u16 diagonal.
        for i in 0..land.len() {
            let mut times = land;
            times[i] = 47_662;
            assert!(parse(0, times, 0, 0).is_ok());
            assert!(parse(8, times, 15, 12).is_ok());
            for bad in [47_663, 65_536] {
                times[i] = bad;
                assert!(parse(0, times, 0, 0).is_err());
                assert!(parse(8, times, 15, 12).is_err());
                assert!(parse(16, times, 15, 12).is_ok());
                assert!(parse(26, times, 0, 0).is_ok());
            }
        }
        for (shallow, deep) in [(15, 12), (0, 12), (15, 0)] {
            let ship = parse(16, [0; 4], shallow.into(), deep.into()).unwrap();
            assert!(ship.is_ship("UNIT"));
            assert!(!ship.drives_on_land("unit"));
            assert_eq!(
                ship.combat("unit", &[]).unwrap().travel,
                Travel::Ship { shallow, deep }
            );
            let params = parse(0x108, land, shallow.into(), deep.into()).unwrap();
            assert!(!params.is_ship("unit"));
            assert_eq!(
                params.combat("unit", &[]).unwrap().travel,
                Travel::Amphibious {
                    straight: 10,
                    paved: 9,
                    rough: 14,
                    shore: 16,
                    shallow,
                    deep
                }
            );
        }
        assert!(parse(16, land, 0, 0).is_err());
        for flags in [0, 8] {
            let dry = parse(flags, [10, 0, 0, 0], 0, 0).unwrap();
            assert_eq!(dry.combat("unit", &[]).unwrap().travel, Travel::vehicle(10));
        }
        let hover = parse(8, [10, 0, 0, 0], 12, 0).unwrap();
        assert_eq!(
            hover.combat("unit", &[]).unwrap().travel,
            Travel::Amphibious {
                straight: 10,
                paved: 0,
                rough: 10,
                shore: 0,
                shallow: 12,
                deep: 0,
            }
        );
        for (shallow, deep) in [(50_000, 0), (0, 50_000), (65_536, 1), (1, 65_536)] {
            assert!(parse(8, land, shallow, deep).is_err());
            assert!(parse(16, [0; 4], shallow, deep).is_err());
        }
        for rough in [0, 14] {
            let flag = parse(0x1100, [0, 0, rough, 0], 15, 12).unwrap();
            assert!(flag.kind("unit").is_some());
            assert!(!flag.drives_on_land("unit"));
            assert!(flag.combat("unit", &[]).is_err());
        }
        let params = Parameters::parse(&fixture()).unwrap();
        assert_eq!(params.combat("a", &[]).unwrap().travel, Travel::Instant);
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_plasma_profiles() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let p = crate::archive::Archive::open(std::path::Path::new(&dir))?.parameters()?;
        for (key, rounds, damage) in [
            ("UCSWTSP1", 1, 25),
            ("UCSWTSP2", 2, 50),
            ("UCSWSSP1", 1, 25),
            ("UCSWSSP2", 2, 50),
            ("UCSWAP1", 1, 25),
            ("UCSWAP2", 2, 50),
            ("UCSCSSP1", 1, 25),
            ("UCSCSSP2", 2, 50),
            ("UCSWBHP1", 1, 50),
            ("UCSWBHP2", 2, 100),
            ("UCSWBHP3", 2, 100),
            ("UCSWDHP1", 1, 50),
            ("UCSWDHP2", 2, 100),
            ("UCSCDHP1", 1, 50),
            ("UCSCDHP2", 2, 100),
        ] {
            let stats = &p.object(key).unwrap().stats;
            let gun = p.weapon(stats, GROUND)?.unwrap();
            assert!(p.weapon(stats, AIR)?.is_none(), "{key}");
            assert_eq!(gun.effect, Effect::Plasma, "{key}");
            assert_eq!(
                (gun.rounds, gun.damage, gun.harm),
                (rounds, damage, 5),
                "{key}"
            );
            let delay = if key.starts_with("UCSWAP") { 10 } else { 5 };
            assert_eq!((gun.burst_hold, gun.delay), (Some(0), delay), "{key}");
        }
        for (key, domain, effect, rounds, damage, harm, range) in [
            ("UCSCAA1", AIR, Effect::AirPlasma, 1, 100, 5, 10),
            ("UCSCAA2", AIR, Effect::AirPlasma, 2, 220, 5, 11),
            ("LCWUFO", GROUND, Effect::UfoPlasma, 2, 200, 3, 6),
        ] {
            let stats = &p.object(key).unwrap().stats;
            let gun = p.weapon(stats, domain)?.unwrap();
            assert_eq!(gun.effect, effect, "{key}");
            assert_eq!(
                (gun.range.tiles(), gun.delay, gun.burst_hold),
                (range, 5, Some(0)),
                "{key}"
            );
            let parts = [key.to_owned()];
            if domain == AIR {
                assert!(p.weapon(stats, GROUND)?.is_none());
                assert_eq!(p.air_weapon(&parts)?, AirWeapon::Separate(gun));
            } else {
                assert_eq!(p.air_weapon(&parts)?, AirWeapon::None);
            }
            assert_eq!(
                (gun.rounds, gun.damage, gun.harm),
                (rounds, damage, harm),
                "{key}"
            );
        }
        let heavy = &p.object("UCSWBHP3").unwrap().stats;
        assert!(p.weapon_with_ammo(heavy, GROUND, Some("MIS_BP1")).is_err());
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_point_rockets_match_placements_and_design_levels() -> io::Result<()> {
        use crate::mission::{Layer, Location, Placement};
        let dir = std::env::var_os("MOON_WD").unwrap();
        let p = crate::archive::Archive::open(std::path::Path::new(&dir))?.parameters()?;
        let placement = Placement {
            at: Location {
                x: 1,
                y: 1,
                layer: Layer::Surface,
            },
            facing: 0,
            player: 0,
            entry: "UCSUHL3".into(),
            parts: vec!["UCSWBMR3".into()],
            hp: 100,
            electronics: 100,
            shield: -1,
            links: [None; 2],
        };
        let placed = p.placed_combat(&placement)?.weapon.unwrap();
        assert_eq!(p.air_weapon(&placement.parts)?, AirWeapon::Shared);
        assert_eq!(placed.effect, Effect::PointRocket(RocketKind::Updated));
        assert_eq!((placed.rounds, placed.damage, placed.harm), (1, 76, 2));
        let ids = ["UCSUHL3", "UCSWBMR3"].map(|key| {
            p.design_levels()
                .find(|(_, _, _, name)| name.eq_ignore_ascii_case(key))
                .unwrap()
                .0
        });
        let levels = p.installed_ground_designs(ids)?.collect::<Vec<_>>();
        assert_eq!(levels.len(), 4);
        for (design, ammo) in levels
            .iter()
            .zip(["MIS_MR1", "MIS_MR2", "MIS_MR3", "MIS_MR4"])
        {
            assert!(design.can_attack_air() && design.ammo.eq_ignore_ascii_case(ammo));
            let gun = design.product.combat.weapon.unwrap();
            if ammo == "MIS_MR1" {
                assert_eq!(gun, placed);
            } else {
                assert_eq!(gun.effect, Effect::Direct, "{ammo}");
            }
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_guided_air_launchers_are_separate_and_single_shot() -> io::Result<()> {
        use crate::archive::Archive;
        let wd = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let original = Archive::parse(std::fs::read(wd.join("Parameters.wd"))?)?.parameters()?;
        let updated = Archive::open(&wd)?.parameters()?;
        for p in [original, updated] {
            for (key, round, range, damage) in [
                ("LCWAA1", "MIS_AASR1", 8, 100),
                ("LCCAA1", "MIS_AAR1", 10, 200),
                ("EDWSPECIAL", "MIS_AAR1", 8, 200),
            ] {
                let stats = &p.object(key).unwrap().stats;
                assert!(
                    matches!(stats, Stats::Mount { ammo, .. } if ammo.eq_ignore_ascii_case(round))
                );
                assert!(p.weapon(stats, GROUND)?.is_none());
                let gun = p.weapon(stats, AIR)?.unwrap();
                assert_eq!(gun.effect, Effect::GuidedAir, "{key}");
                assert_eq!(
                    (gun.range.tiles(), gun.delay, gun.burst_hold),
                    (range, 20, Some(0))
                );
                assert_eq!((gun.rounds, gun.harm, gun.damage), (1, 2, damage));
                assert_eq!(p.air_weapon(&[key.to_owned()])?, AirWeapon::Separate(gun));
            }
            for (key, round) in [("EDWSR1", "MIS_SR4"), ("UCSWBMR3", "MIS_MR4")] {
                let stats = &p.object(key).unwrap().stats;
                let gun = p.weapon_with_ammo(stats, AIR, Some(round))?.unwrap();
                assert_eq!(gun.effect, Effect::Direct, "{round}");
            }
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ship_artillery_has_no_supported_launcher() -> io::Result<()> {
        use crate::archive::Archive;
        let wd = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let original = Archive::parse(std::fs::read(wd.join("Parameters.wd"))?)?.parameters()?;
        let updated = Archive::open(&wd)?.parameters()?;
        for (p, group, expected_mounts) in [(original, 304_u32, 194), (updated, 312, 200)] {
            // Weapon::better_ammunition can replace a round only within
            // its group. Check every eligible level, not just the first.
            let family: Vec<_> = p
                .design_levels()
                .filter(|(id, ..)| *id >> 16 == group)
                .collect();
            assert_eq!(family.len(), 4);
            for &(id, side, kind, name) in &family {
                let level = id & 0xffff;
                assert_eq!((side, kind), (0, DesignKind::Ammunition));
                assert!(name.eq_ignore_ascii_case(&format!("MIS_SHIPART{}", level + 1)));
                assert!(
                    matches!(
                        p.object(name).unwrap().stats,
                        Stats::Shot {
                            kind: Some(6), subkind: Some(1), speed: Some(160),
                            burst: 0, harms_area: Some(0), radius: Some(1), harm: 2,
                            distance, damage,
                        } if distance == level && damage == 50 + level * 5
                    ),
                    "{name}"
                );
            }
            let mut mounts = 0;
            for (name, entry) in &p.entries {
                if let Some(Object {
                    stats: Stats::Mount { ammo, .. },
                    ..
                }) = entry
                {
                    mounts += 1;
                    assert!(
                        !family
                            .iter()
                            .any(|(_, _, _, round)| ammo.eq_ignore_ascii_case(round)),
                        "{name} selects {ammo}"
                    );
                }
            }
            assert_eq!(mounts, expected_mounts);
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_point_rocket_versions() -> io::Result<()> {
        use crate::archive::Archive;
        let wd = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let original = Archive::parse(std::fs::read(wd.join("Parameters.wd"))?)?.parameters()?;
        let updated = Archive::open(&wd)?.parameters()?;
        for (p, standard, expected) in [
            (original, RocketKind::Original, [0, 36, 28, 2, 3]),
            (updated, RocketKind::Updated, [0, 42, 23, 1, 3]),
        ] {
            let mut counts = [0; 5];
            let mut heavy = 0;
            for object in p.entries.values().flatten() {
                let Stats::Mount { ammo, .. } = &object.stats else {
                    continue;
                };
                let kind = match ammo.to_ascii_uppercase().as_str() {
                    "MIS_SR1" | "MIS_MR1" => standard,
                    "MIS_LCHC" => RocketKind::Heavy,
                    _ => continue,
                };
                let gun = p.weapon(&object.stats, GROUND)?.unwrap();
                assert_eq!(gun.effect, Effect::PointRocket(kind));
                assert_eq!(gun.burst_hold, Some(0));
                if kind == RocketKind::Heavy {
                    heavy += 1;
                    assert_eq!((gun.rounds, gun.harm), (1, 3));
                    assert!(p.weapon(&object.stats, AIR)?.is_none());
                } else {
                    counts[usize::from(gun.rounds)] += 1;
                    assert_eq!(gun.harm, 2);
                    assert_eq!(p.weapon(&object.stats, AIR)?, Some(gun));
                }
            }
            assert_eq!(counts, expected);
            assert_eq!(heavy, 1);
            let cannon = &p.object("LCWHC1").unwrap().stats;
            let gun = p.weapon(cannon, GROUND)?.unwrap();
            assert_eq!(gun.effect, Effect::PointRocket(RocketKind::Heavy));
            assert_eq!((gun.damage, gun.delay), (1000, 20));
            assert!(p.weapon_with_ammo(cannon, GROUND, Some("MIS_SR1")).is_err());
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_projectile_counts() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let p = crate::archive::Archive::open(std::path::Path::new(&dir))?.parameters()?;
        let mut counts = [0; 5];
        let mut traced = 0;
        let mut electric_beams = 0;
        let mut thermal_beams = 0;
        let mut point_rockets = 0;
        let mut guided_air = 0;
        let mut ion_guns = 0;
        let mut plasma_guns = 0;
        let mut air_plasma = 0;
        let mut ufo_plasma = 0;
        for object in p.entries.values().flatten() {
            let Some(gun) = p.weapon(&object.stats, GROUND | AIR)? else {
                continue;
            };
            assert!((1..=4).contains(&gun.rounds));
            assert_eq!(gun.damage % gun.rounds, 0);
            if let Some(magazine) = gun.magazine {
                assert_eq!(magazine.cost, gun.rounds);
            }
            counts[usize::from(gun.rounds)] += 1;
            match gun.effect {
                Effect::Beam(Beam::Electric) => electric_beams += 1,
                Effect::Beam(Beam::Thermal) => thermal_beams += 1,
                Effect::PointRocket(_) => point_rockets += 1,
                Effect::GuidedAir => guided_air += 1,
                Effect::Ion(_) => ion_guns += 1,
                Effect::Plasma => plasma_guns += 1,
                Effect::AirPlasma => air_plasma += 1,
                Effect::UfoPlasma => ufo_plasma += 1,
                Effect::Traced => {
                    assert!(matches!(object.stats, Stats::Mount { kind: 4, .. }));
                    assert_eq!(gun.burst_hold, Some(0));
                    traced += 1;
                }
                Effect::Direct => {}
            }
        }
        assert_eq!(counts, [0, 122, 65, 4, 9]);
        assert_eq!(traced, 41);
        for (hull, gun, damage, air) in [
            ("EDUST1", "EDWCA1", 30, AirWeapon::None),
            ("EDUOH1", "EDWCH1", 15, AirWeapon::Shared),
        ] {
            let parts = [gun.to_owned()];
            let weapon = p.combat(hull, &parts)?.weapon.unwrap();
            assert_eq!(weapon.effect, Effect::Traced, "{gun}");
            assert_eq!(
                (weapon.range.tiles(), weapon.delay, weapon.damage),
                (6, 20, damage)
            );
            assert_eq!(p.air_weapon(&parts)?, air);
        }
        assert_eq!(electric_beams, 11);
        assert_eq!(thermal_beams, 15);
        assert_eq!(point_rockets, 70);
        assert_eq!(guided_air, 3);
        assert_eq!(ion_guns, 8);
        assert_eq!(plasma_guns, 15);
        assert_eq!((air_plasma, ufo_plasma), (2, 1));
        for key in ["MIS_SI", "MIS_HI"] {
            assert!(
                matches!(
                    p.object(key).map(|o| &o.stats),
                    Some(Stats::Shot {
                        kind: Some(12),
                        speed: Some(80),
                        harms_area: Some(0),
                        radius: Some(1),
                        burst: 0,
                        harm: 5,
                        ..
                    })
                ),
                "{key}"
            );
        }
        for (key, damage, capacity, period) in [
            ("EDWSI1", 100, 1, 101),
            ("EDWSI2", 100, 1, 81),
            ("EDWHI1", 500, 1, 101),
            ("EDWHI2", 500, 1, 81),
            ("EDCSI1", 100, 1, 101),
            ("EDCSI2", 100, 2, 81),
            ("EDCHI1", 500, 1, 201),
            ("EDCHI2", 500, 2, 151),
        ] {
            let stats = &p.object(key).unwrap().stats;
            let gun = p.weapon(stats, GROUND)?.unwrap();
            assert!(p.weapon(stats, AIR)?.is_none(), "{key}");
            assert_eq!(gun.effect, Effect::Ion(IonSpeed::Updated), "{key}");
            assert_eq!((gun.rounds, gun.damage, gun.harm), (1, damage, 5), "{key}");
            assert_eq!((gun.burst_hold, gun.delay), (Some(0), 20), "{key}");
            assert_eq!(
                gun.magazine,
                Some(Magazine {
                    capacity,
                    cost: 1,
                    period
                }),
                "{key}"
            );
        }
        let beam = p
            .weapon(&p.object("LCWHL2").unwrap().stats, GROUND)?
            .unwrap();
        assert_eq!(beam.effect, Effect::Beam(Beam::Electric));
        assert_eq!((beam.rounds, beam.damage, beam.harm), (2, 146, 5));
        assert_eq!((beam.burst_hold, beam.delay), (Some(9), 21));
        for (key, rounds, total) in [
            ("EDWSR1", 1, 20),
            ("EDWSR3", 2, 40),
            ("EDWHC2", 2, 100),
            ("EDWHL3", 4, 240),
        ] {
            let gun = p.weapon(&p.object(key).unwrap().stats, GROUND)?.unwrap();
            assert_eq!((gun.rounds, gun.damage), (rounds, total));
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_air_profiles() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let mut p = crate::archive::Archive::open(std::path::Path::new(&dir))?.parameters()?;
        let bomber = p.ucs7_bomber()?;
        assert_eq!((bomber.price, bomber.ticks), (4100, 3600));
        assert_eq!(bomber.combat.weapon.unwrap().damage, 1000);
        assert!(
            p.ucs_product(UCS7_BOMBER, UCS7_BOMB, Parameters::drives_on_land)
                .is_err()
        );
        p.ucs
            .iter_mut()
            .find(|d| d.name == "ucsbab")
            .unwrap()
            .demand += 1;
        assert!(p.ucs7_bomber().is_err());
        for (name, rotor, straight) in [
            (UCS7_BOMBER, false, 10),
            ("EDUA11", true, 7),
            ("EDUA41", true, 10),
            ("UCSUAS1", false, 8),
            ("LCUBO2", false, 10),
        ] {
            assert_eq!(p.aircraft_rotor(name), Some(rotor));
            assert_eq!(p.combat(name, &[])?.travel, Travel::vehicle(straight));
        }
        assert!(p.combat("UCSUCS", &["UCSCAA2".into()])?.weapon.is_none());
        assert_eq!(p.air_weapon(&["EDWMR3".into()])?, AirWeapon::Shared);
        for (parts, rounds, damage, delay) in [
            (vec!["UCSCAA2".into()], 2, 220, 5),
            (vec!["EDWAA1".into()], 4, 100, 10),
            (vec!["UCSWBHC1@UCSWSSR3".into()], 3, 60, 26),
            (vec!["EDWHL3@EDWSL3".into(), "EDWMR1".into()], 1, 76, 32),
        ] {
            let AirWeapon::Separate(gun) = p.air_weapon(&parts)? else {
                panic!("expected an independent anti-air gun");
            };
            assert_eq!((gun.rounds, gun.damage, gun.delay), (rounds, damage, delay));
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_amphibious_profiles() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let params = crate::archive::Archive::open(std::path::Path::new(&dir))?.parameters()?;
        for (name, [straight, paved, rough, shore], water) in [
            ("EDUHW1", [14, 13, 15, 15], 16),
            ("LCUMO3", [9, 9, 9, 14], 14),
            ("LCUCR3", [13, 13, 13, 13], 13),
        ] {
            assert_eq!(
                params.combat(name, &[])?.travel,
                Travel::Amphibious {
                    straight,
                    paved,
                    rough,
                    shore,
                    shallow: water,
                    deep: water,
                },
                "{name}"
            );
        }
        for (name, [straight, paved, rough, shore]) in [
            ("EDUST1", [12, 10, 14, 16]),
            ("EDUOH1", [15, 12, 17, 17]),
            ("EDUBU1", [13, 12, 14, 16]),
            ("LCUTD", [12, 12, 12, 12]),
        ] {
            assert_eq!(
                params.combat(name, &[])?.travel,
                Travel::Vehicle {
                    straight,
                    paved,
                    rough,
                    shore,
                },
                "{name}"
            );
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ship_profiles() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let params = crate::archive::Archive::open(std::path::Path::new(&dir))?.parameters()?;
        // The two placed UCS designs, plus examples at each speed limit.
        for (name, ticks) in [
            ("UCSUBS2", 14),
            ("UCSUSS1", 12),
            ("EDUSS3", 9),
            ("EDUSM1", 15),
        ] {
            assert!(params.is_ship(name));
            assert!(!params.drives_on_land(name));
            assert_eq!(
                params.combat(name, &[])?.travel,
                Travel::Ship {
                    shallow: ticks,
                    deep: ticks
                }
            );
        }
        Ok(())
    }

    #[test]
    fn entry_names_fold_ascii_only_and_reject_collisions() {
        let data = table(&[
            (b"FaCtOrY", BUILDING, 82, 0x21, 0),
            (b"Car\xc4", VEHICLE, 49, 0, 0),
        ]);
        let p = Parameters::parse(&data).unwrap();
        assert_eq!(p.kind("factory"), Some(BUILDING));
        assert!(p.is_factory("FACTORY"));
        assert!(p.drives_on_land("cARÄ"));
        assert_eq!(p.kind("carä"), None);
        // C++ #267 retains the first entry and indexes the trailing one.
        // Rust rejects the entire ambiguous table before starting a match.
        let duplicate = table(&[
            (b"a", BUILDING, 82, 6, 0),
            (b"A", VEHICLE, 49, 0, 0),
            (b"after", BUILDING, 82, 6, 0),
        ]);
        let Err(err) = Parameters::parse(&duplicate) else {
            panic!("duplicate name accepted");
        };
        assert_eq!(err.to_string(), "duplicate parameter entry");
    }

    #[test]
    fn data_groups_reserve_names_without_creating_objects() {
        let mut bytes = fixture();
        bytes[8..12].copy_from_slice(&2u32.to_le_bytes());
        // Insert a type 7 shield data group before the object group.
        let mut group = Vec::new();
        for n in [0u32, 7, 1, 1] {
            group.extend(n.to_le_bytes());
        }
        group.push(b'Z');
        group.extend(0u32.to_le_bytes());
        group.extend(5u32.to_le_bytes());
        group.extend([0; 25]); // five type tags and five words
        bytes.splice(16..16, group);
        let p = Parameters::parse(&bytes).unwrap();
        assert_eq!(p.kind("z"), None);
        assert!(p.is_factory("A"));
        bytes[32] = b'A';
        assert!(Parameters::parse(&bytes).is_err());
    }

    #[test]
    fn reject_short_records_even_when_the_used_fields_fit() {
        for (kind, width) in [(BUILDING, 81), (VEHICLE, 48), (0x4c00101, 48)] {
            assert!(Parameters::parse(&table(&[(b"x", kind, width, 6, 0)])).is_err());
        }
        let mut arm = [0; 22];
        arm[0] = WORKING_MOUNT;
        let mut bytes = group(1);
        entry(&mut bytes, b"arm", &arm, None);
        bytes.extend([0; 8]);
        assert!(Parameters::parse(&bytes).is_err());
        let derived = table(&[(b"h", 0x4c00101, 60, 0, 8)]);
        assert!(Parameters::parse(&derived).unwrap().drives_on_land("H"));
    }

    #[test]
    fn land_and_factory_masks() {
        let mut data = fixture();
        let p = Parameters::parse(&data).unwrap();
        assert!(p.is_factory("a"));
        assert!(!p.drives_on_land("a"));
        assert!(p.drives_on_land("b"));
        assert!(!p.drives_on_land("c"));
        assert_eq!(p.kind("missing"), None);
        for n in 0..data.len() {
            assert!(Parameters::parse(&data[..n]).is_err());
        }
        data.push(0);
        assert!(Parameters::parse(&data).is_ok());
        data.push(0);
        assert!(Parameters::parse(&data).is_err());
    }

    #[test]
    fn invalid_counts_and_kinds() {
        let mut data = fixture();
        data[28..32].fill(255);
        assert!(Parameters::parse(&data).is_err());
        let mut data = fixture();
        data[41] = 1;
        assert!(Parameters::parse(&data).is_err());
    }
}
