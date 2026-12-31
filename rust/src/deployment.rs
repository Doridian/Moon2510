//! Import the subset of mission objects that can act in the skirmish.
//! Class bits and building purposes come from the selected parameter file.
//! Generic skirmishes compact owners in slot order. Scripted scenarios may
//! assign specific slots to the human and opponent.
use crate::land::Land;
use crate::mesh::Footprint;
use crate::mission::{Layer, Mission, Placement, PlacementKind};
use crate::parameters::Parameters;
use crate::session::{Session, invalid};
use crate::world::{
    AirWeapon, Combat, CourierDesign, GridKind, GridSite, LcSite, PlacedProduct, Player, Pos,
    UnitId, World,
};
use std::collections::{BTreeMap, BTreeSet};
use std::io;

mod campaign;
mod conquest;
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
mod lc;
mod lc10;
mod lc4;
mod lc5;
mod lc6;
mod lc7;
mod lc8;
mod lc9;
mod salvage;
mod tutorial_lc;
pub use lc8::lc8_design;
pub use lc9::lc9_design;
pub use lc10::lc10_design;
mod siege;
mod tutorial_ed3;
mod tutorial_ucs;
mod ucs10;
mod ucs5;
mod ucs6;
mod ucs7;
mod ucs8;
mod ucs9;
pub use campaign::CampaignDeployment;

/// Local parameter keys, kept separate from the world and session. The
/// client may resolve these against its installed artwork or ignore them.
#[derive(Clone, Debug, Eq, PartialEq, Ord, PartialOrd)]
pub struct Appearance {
    pub hull: String,
    pub parts: [Option<String>; 4],
}

/// Successful placements in unit-ID order. Rebuild locally on load.
pub type Roster = Vec<(UnitId, Player, Appearance)>;

// The surface script must explicitly enable construction for original
// owner 2 (Player(1) in the simulation). Home base permissions are separate.
fn ed_landing(
    world: &mut World,
    params: &Parameters,
    script: &crate::eco::Script,
    opening: &crate::eco::startup::Report,
) -> io::Result<()> {
    if opening.building_enabled(script, 2, crate::parameters::ED_LANDING)? == Some(true) {
        world.allow_ed_pad(params.ed_landing()?)?;
    }
    Ok(())
}

/// A mission usually repeats the same wall or tower dozens of times.
/// Decode its header once, then pick the rotation for each placement.
fn structure_shapes<'a>(
    data: &'a crate::archive::Archive,
    params: &'a Parameters,
) -> impl FnMut(&crate::mission::Placement) -> io::Result<crate::mesh::Footprint> + 'a {
    let mut meshes = std::collections::BTreeMap::new();
    move |unit| {
        let name = params
            .mesh_name(&unit.entry)
            .ok_or_else(|| invalid("missing outpost mesh"))?;
        let mesh = match meshes.entry(name) {
            std::collections::btree_map::Entry::Occupied(e) => e.into_mut(),
            std::collections::btree_map::Entry::Vacant(e) => e.insert(data.mesh(name)?),
        };
        mesh.footprint(unit.facing)
    }
}

#[derive(Clone, Copy, PartialEq, Eq)]
enum SpawnKind {
    Vehicle,
    Factory(Footprint),
    Airfield(Footprint),
    Tower,
    Lc(LcSite),
    Grid(GridSite),
}

impl SpawnKind {
    fn tutorial(self) -> bool {
        matches!(self, Self::Vehicle | Self::Factory(_))
    }
}

#[derive(Clone)]
struct Spawn {
    owner: u8,
    at: Pos,
    facing: u8,
    kind: SpawnKind,
    builder: bool,
    hp: u8,
    self_repair: u16,
    linked_guns: u8,
    belt: Option<u8>,
    courier: Option<CourierDesign>,
    combat: Combat,
    rotor: Option<bool>,
    air: AirWeapon,
    design: Appearance,
}

impl Spawn {
    fn structure(
        params: &Parameters,
        object: &Placement,
        at: Pos,
        kind: SpawnKind,
        combat: Combat,
        parts: [Option<String>; 4],
    ) -> io::Result<Self> {
        let belt = if combat.weapon.is_some() {
            let gun = parts[0]
                .as_deref()
                .ok_or_else(|| invalid("missing integral gun"))?;
            Some(params.placed_belt(gun)?)
        } else {
            None
        };
        Ok(Self {
            owner: object.player,
            at,
            facing: object.facing,
            kind,
            builder: false,
            hp: object.hp,
            self_repair: params.self_repair(&object.entry)?,
            linked_guns: 1,
            belt,
            courier: None,
            combat,
            rotor: None,
            air: AirWeapon::None, // The world installs shared AA on armed sites.
            design: Appearance {
                hull: object.entry.clone(),
                parts,
            },
        })
    }
}

pub struct Deployment {
    world: World,
    slots: Vec<u8>,
    spawns: Vec<Spawn>,
    tutorial_spawns: Option<Vec<Spawn>>,
    products: BTreeMap<u8, io::Result<Option<PlacedProduct>>>,
    slot_one_start: Option<Pos>,
}

fn reserve_site(world: &World, used: &mut BTreeSet<Pos>, at: Pos, shape: Footprint) -> bool {
    let land = world.land();
    if !shape.fits(at, land.width(), land.height(), land.border())
        || shape
            .tiles(at)
            .any(|p| used.contains(&p) || !world.standable(p) || land.bridge(p.x, p.y).is_some())
    {
        return false;
    }
    used.extend(shape.tiles(at));
    true
}

impl Deployment {
    pub fn read(land: Land, mission: &Mission, params: &Parameters, seed: u64) -> io::Result<Self> {
        Self::read_for(land, mission, params, seed, None)
    }

    fn read_for(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        seed: u64,
        campaign: Option<&[u8]>,
    ) -> io::Result<Self> {
        mission.validate_land(&land)?;
        let world = if campaign.is_some() {
            World::for_script(land, seed)
        } else {
            World::new(land, seed)
        };
        let mut spawns = Vec::new();
        let mut tutorial_spawns = None;
        let mut products = BTreeMap::new();
        let public = campaign.is_none() && !mission.is_hidden();
        let mut aircraft = Vec::new();
        let mut structures = Vec::new();
        let mut used = BTreeSet::new();
        let active: BTreeSet<_> = match campaign {
            Some(slots) => slots.iter().copied().collect(),
            None => mission.starts().iter().map(|s| s.slot).collect(),
        };
        let mut owners = BTreeSet::new();
        for (kind, object) in mission.units_by_kind(|name| params.kind(name)) {
            if object.at.layer != Layer::Surface
                || object.hp == 0
                || !active.contains(&object.player)
            {
                continue;
            }
            let rotor = params.aircraft_rotor(&object.entry);
            let factory = match kind {
                PlacementKind::Building if params.is_factory(&object.entry) => true,
                PlacementKind::Building if public => {
                    structures.push(object);
                    continue;
                }
                PlacementKind::Vehicle
                    if params.drives_on_land(&object.entry)
                        || campaign.is_none()
                            && (rotor.is_some() || params.is_ship(&object.entry)) =>
                {
                    false
                }
                _ => continue,
            };
            let at = Pos {
                x: object.at.x,
                y: object.at.y,
            };
            // A generic vehicle may start in water if its actual hull can
            // traverse that depth. Keep scripted ground deployments dry.
            if tutorial_spawns.is_none() && used.contains(&at)
                || (factory || campaign.is_some() || rotor.is_some()) && !world.standable(at)
                || factory && world.land().bridge(at.x, at.y).is_some()
            {
                continue;
            }
            let combat = params.placed_combat(object)?;
            if !factory && !world.can_place_combat(combat, at) {
                continue;
            }
            // The scripted campaign roster includes armed vehicles here.
            // Generic placements also retain unarmed support vehicles.
            if campaign.is_some() && !factory && combat.weapon.is_none() {
                continue;
            }
            let (air, linked_guns) = if !factory && campaign.is_none() {
                (
                    params.air_weapon(&object.parts)?,
                    params.linked_guns(&object.parts, combat),
                )
            } else {
                (AirWeapon::None, 1)
            };
            let mut spawn = Spawn {
                owner: object.player,
                at,
                facing: object.facing,
                kind: if factory {
                    SpawnKind::Factory(Footprint::SINGLE)
                } else {
                    SpawnKind::Vehicle
                },
                builder: params.is_builder(&object.entry),
                hp: object.hp,
                self_repair: if campaign.is_none() {
                    params.self_repair(&object.entry)?
                } else {
                    0
                },
                combat,
                rotor,
                air,
                linked_guns,
                belt: None,
                courier: None,
                design: Appearance {
                    hull: object.entry.clone(),
                    parts: std::array::from_fn(|i| object.parts.get(i).cloned()),
                },
            };
            if rotor.is_some() {
                aircraft.push(spawn);
                continue;
            }
            // Only the first accepted factory sets a slot's product. Later
            // factories of a different faction still use that product and
            // keep their legacy single tile, as do synthetic catalogs.
            let mut first = None;
            let mut shape = Footprint::SINGLE;
            if factory && public {
                let product = products
                    .get(&spawn.owner)
                    .unwrap_or_else(|| first.insert(params.placed_product(&object.entry)));
                if let Ok(Some(product)) = product {
                    let candidate =
                        crate::parameters::placed_factory_shape(&object.entry, object.facing)?;
                    if crate::parameters::valid_factory_shape(product.side, candidate) {
                        shape = candidate;
                    }
                }
            }
            // A tutorial may be selected after reading a public mission.
            // Preserve its original candidates before any wide reservation.
            if shape != Footprint::SINGLE && tutorial_spawns.is_none() {
                tutorial_spawns = Some(spawns.clone());
            }
            if let Some(original) = &mut tutorial_spawns {
                original.push(spawn.clone());
            }
            if shape != Footprint::SINGLE {
                if !reserve_site(&world, &mut used, at, shape) {
                    continue;
                }
                spawn.kind = SpawnKind::Factory(shape);
                // Only an accepted LC factory with a matching ground product
                // shares its queue. Synthetic catalogs can omit the aircraft.
                if object.entry.eq_ignore_ascii_case("LCBBF")
                    && params.factory_side(&object.entry) == Some(3)
                    && params.prerequisites("LCUAS1").is_some()
                {
                    spawn.courier = Some(params.courier_design(3)?);
                }
            } else if !used.insert(at) {
                continue;
            }
            if public && !factory && !spawn.builder {
                spawn.belt = params.placed_vehicle_belt(object, combat)?;
            }
            if let Some(product) = first {
                products.insert(spawn.owner, product);
            }
            owners.insert(object.player);
            spawns.push(spawn);
        }
        // Aircraft start landed. Give existing ground placements priority
        // even if a plane comes first in the file.
        for plane in aircraft {
            if let Some(original) = &mut tutorial_spawns {
                original.push(plane.clone());
            }
            if used.insert(plane.at) {
                owners.insert(plane.owner);
                spawns.push(plane);
            }
        }
        // Preserve the vehicle, factory and ED/UCS tower ID ranges and the
        // original player compaction. LC sites take precedence over the
        // additional ED and UCS grid sites. Each group keeps file order.
        spawns.sort_by_key(|s| matches!(s.kind, SpawnKind::Factory(_)));
        let mut sites = Vec::new();
        let mut grids = Vec::new();
        let mut centers = Vec::new();
        let mut airfields = Vec::new();
        let grid_side = |kind: GridKind| if kind.ed() { 2 } else { 1 };
        for object in structures {
            let at = Pos {
                x: object.at.x,
                y: object.at.y,
            };
            if !owners.contains(&object.player)
                || used.contains(&at)
                || !world.standable(at)
                || world.land().bridge(at.x, at.y).is_some()
            {
                continue;
            }
            if let Some(Ok(Some(product))) = products.get(&object.player)
                && let Some((side, shape, combat)) = params.airfield(object)?
                && product.side == side
            {
                airfields.push((object, at, side, shape, combat));
                continue;
            }
            let Some((combat, gun)) = params.placed_tower(object)? else {
                let (side, shape, kind, combat, parts) =
                    if let Some(design) = params.placed_lc(object)? {
                        let site = design.site;
                        if site.kind != 8 {
                            sites.push((object, at, design));
                            continue;
                        }
                        (
                            3,
                            site.footprint,
                            SpawnKind::Lc(site),
                            design.combat,
                            design.parts,
                        )
                    } else if let Some(design) = params.placed_grid(object)? {
                        let site = design.site;
                        if !matches!(site.kind, GridKind::EdSupply | GridKind::UcsSupply) {
                            grids.push((object, at, design));
                            continue;
                        }
                        (
                            grid_side(site.kind),
                            site.footprint,
                            SpawnKind::Grid(site),
                            design.combat,
                            design.parts,
                        )
                    } else {
                        continue;
                    };
                centers.push((
                    side,
                    shape,
                    Spawn::structure(params, object, at, kind, combat, parts)?,
                ));
                continue;
            };
            used.insert(at);
            spawns.push(Spawn::structure(
                params,
                object,
                at,
                SpawnKind::Tower,
                combat,
                [Some(gun.into()), None, None, None],
            )?);
        }
        let mut reserve = |at, shape| reserve_site(&world, &mut used, at, shape);
        // Reserve whole defenses first, including unpowered ones. A
        // factory can be its owner's only consumer of a particular grid.
        let mut unused = Vec::new();
        let mut networks = BTreeSet::new();
        for (&owner, product) in &products {
            if let Ok(Some(product)) = product {
                networks.insert((owner, product.side));
            }
        }
        sites.retain(|(object, at, design)| {
            if design.site.guns == 0 {
                return true;
            }
            if !reserve(*at, design.site.footprint) {
                return false;
            }
            networks.insert((object.player, 3));
            true
        });
        for (object, at, design) in sites {
            let site = design.site;
            let spawn = Spawn::structure(
                params,
                object,
                at,
                SpawnKind::Lc(site),
                design.combat,
                design.parts,
            )?;
            if !networks.contains(&(object.player, 3)) {
                unused.push((3, site.footprint, spawn));
            } else if site.guns != 0 || reserve(at, site.footprint) {
                spawns.push(spawn);
            }
        }
        // Keep ED and UCS grids separate even under one owner.
        // Heavy towers cannot displace an existing gun but still take
        // precedence over infrastructure. Keep mission order for IDs and
        // therefore power priority, independent of the reservation pass.
        for heavy in [false, true] {
            grids.retain(|(object, at, design)| {
                let site = design.site;
                if site.kind.guns() == 0 || (site.kind == GridKind::EdHeavy) != heavy {
                    return true;
                }
                if !reserve(*at, site.footprint) {
                    return false;
                }
                networks.insert((object.player, grid_side(site.kind)));
                true
            });
        }
        for (object, at, design) in grids {
            let site = design.site;
            let side = grid_side(site.kind);
            let spawn = Spawn::structure(
                params,
                object,
                at,
                SpawnKind::Grid(site),
                design.combat,
                design.parts,
            )?;
            if !networks.contains(&(object.player, side)) {
                unused.push((side, site.footprint, spawn));
            } else if site.kind.guns() != 0 || reserve(at, site.footprint) {
                spawns.push(spawn);
            }
        }
        // Supply cannot displace an existing defense or its power source.
        // Only an accepted center can bring an otherwise unused grid into
        // play. Keep center IDs in mission order, ahead of airfields.
        centers.retain(|(side, shape, spawn)| {
            if !reserve(spawn.at, *shape) {
                return false;
            }
            networks.insert((spawn.owner, *side));
            true
        });
        for (side, shape, spawn) in unused {
            if networks.contains(&(spawn.owner, side)) && reserve(spawn.at, shape) {
                spawns.push(spawn);
            }
        }
        spawns.extend(centers.into_iter().map(|(_, _, spawn)| spawn));
        for (object, at, side, shape, combat) in airfields {
            if reserve(at, shape) {
                let mut spawn = Spawn::structure(
                    params,
                    object,
                    at,
                    SpawnKind::Airfield(shape),
                    combat,
                    [const { None }; 4],
                )?;
                spawn.courier = Some(params.courier_design(side)?);
                spawns.push(spawn);
            }
        }
        Ok(Self {
            world,
            slots: owners.into_iter().collect(),
            spawns,
            tutorial_spawns,
            products,
            slot_one_start: mission
                .starts()
                .iter()
                .find(|s| s.slot == 1)
                .map(|s| Pos { x: s.x, y: s.y }),
        })
    }

    pub fn slots(&self) -> &[u8] {
        &self.slots
    }
    pub fn unit_count(&self) -> usize {
        self.spawns.len()
    }

    fn select_tutorial(&mut self) {
        if let Some(mut spawns) = self.tutorial_spawns.take() {
            let mut used = BTreeSet::new();
            spawns.retain(|s| used.insert(s.at));
            spawns.sort_by_key(|s| matches!(s.kind, SpawnKind::Factory(_)));
            self.slots = spawns
                .iter()
                .map(|s| s.owner)
                .collect::<BTreeSet<_>>()
                .into_iter()
                .collect();
            self.spawns = spawns;
        }
    }

    // The ED construction tutorial uses only ground vehicles.
    fn ground_scenario(&mut self) {
        self.select_tutorial();
        self.spawns.retain_mut(|spawn| {
            spawn.air = AirWeapon::None;
            spawn.rotor.is_none() && spawn.kind.tutorial()
        });
        self.slots
            .retain(|slot| self.spawns.iter().any(|spawn| spawn.owner == *slot));
    }

    pub fn start(self, players: u8) -> io::Result<Session> {
        Session::new(self.into_world(players)?, players)
    }

    /// Use exactly the same slot filtering and vehicle-first order as start.
    pub fn roster(self, players: u8) -> io::Result<Roster> {
        self.deploy(players).map(|(_, roster)| roster)
    }

    /// Rebuild local artwork keys for a generic placement skirmish. Only
    /// surviving units can confirm a profile. The returned IDs still include
    /// casualties so later factory launches keep their own appearance.
    pub fn matching_roster(self, game: &Session) -> io::Result<Roster> {
        self.matching_placements(game).map(|(roster, _)| roster)
    }

    /// Bearings belong to individual placements, even when several units
    /// share a design. Only fixed structures keep theirs after tick zero.
    pub fn matching_placements(self, game: &Session) -> io::Result<(Roster, BTreeMap<UnitId, u8>)> {
        use crate::session::terrain_id;

        if game.objective() != crate::objective::Objective::None
            || !game.world().generic_skirmish()
            || terrain_id(self.world.land()) != terrain_id(game.world().land())
        {
            return Err(invalid("expected a skirmish on the placement terrain"));
        }
        let players = u8::try_from(game.next_sequences().len())
            .map_err(|_| invalid("invalid placement player count"))?;
        let mut bearings = BTreeMap::new();
        let (opening, roster) = self.deploy_with(players, |id, spawn| {
            if (spawn.kind != SpawnKind::Vehicle || game.world().tick() == 0)
                && game.world().unit(id).is_some_and(|u| u.pos() == spawn.at)
            {
                bearings.insert(id, spawn.facing);
            }
        })?;
        if !game.world().matches_skirmish_placements(&opening) {
            return Err(invalid("placement roster differs from the skirmish"));
        }
        Ok((roster, bearings))
    }

    /// LS_UCS_M01 creates a separate command vehicle at point 0 after the
    /// level objects load. The nearby placed vehicles are not the tracked unit.
    pub fn ucs(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        seed: u64,
    ) -> io::Result<Session> {
        Self::ucs_with_roster(land, mission, params, seed).map(|(game, _)| game)
    }

    pub fn ucs_with_roster(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        seed: u64,
    ) -> io::Result<(Session, Roster)> {
        Self::scout_roster(land, mission, params, seed, false)
    }

    fn scout_roster(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        seed: u64,
        tunnels: bool,
    ) -> io::Result<(Session, Roster)> {
        let mut deployment = Self::read(land, mission, params, seed)?;
        deployment.select_tutorial();
        if deployment.slot_one_start.is_none() || !deployment.slots.contains(&3) {
            return Err(invalid("expected UCS mission 1 human and opponent slots"));
        }
        // Player 1 controls UCS. Slot 6 owns the tunnel entrance at the exit.
        deployment.slots = vec![3, 1];
        let (mut world, mut roster) = deployment.deploy_tutorial()?;
        let surface = |number| {
            mission
                .point(number)
                .filter(|p| p.layer == Layer::Surface)
                .map(|p| Pos { x: p.x, y: p.y })
                .filter(|&at| world.standable(at))
                .ok_or_else(|| invalid(format!("invalid UCS surface point {number}")))
        };
        let (start, first, exit) = (surface(0)?, surface(1)?, surface(3)?);
        // The script's hull, weapon and equipment parameter keys.
        let hull = "UCSU4L1";
        let parts = ["UCSWDHP2".into(), "UCSBANNER".into()];
        let combat = params.combat_with_shield(hull, &parts, 3)?;
        if !params.drives_on_land(hull) || params.is_builder(hull) || combat.weapon.is_none() {
            return Err(invalid("invalid UCS command vehicle or weapon"));
        }
        let routes = if tunnels {
            Some([(surface(4)?, surface(10)?), (surface(5)?, surface(12)?)])
        } else {
            None
        };
        let tracked = world
            .spawn(Player(1), start)
            .map_err(|e| invalid(e.to_string()))?;
        world
            .set_initial_profile(tracked, combat, 100)
            .map_err(|e| invalid(e.to_string()))?;
        let [gun, banner] = parts;
        roster.push((
            tracked,
            Player(1),
            Appearance {
                hull: hull.into(),
                parts: [Some(gun), Some(banner), None, None],
            },
        ));
        let Some(routes) = routes else {
            return Ok((
                Session::new(world, 2)?.with_ucs(tracked, first, exit)?,
                roster,
            ));
        };
        // Preserve surface IDs in both route variants. Each shaft must
        // actually exist on both planes in the installed object list.
        for at in [first, exit] {
            let gate = |layer| {
                let mut found = mission.placements().iter().filter(|u| {
                    u.hp > 0
                        && u.player == 6
                        && u.at.layer == layer
                        && u.at.x == at.x
                        && u.at.y == at.y
                        && matches!(u.entry.as_str(), "UCSBEN1" | "UCSBEN2")
                });
                let g = found
                    .next()
                    .ok_or_else(|| invalid("missing UCS tunnel entrance"))?;
                if found.next().is_some() {
                    return Err(invalid("duplicate UCS tunnel entrance"));
                }
                Ok((g.facing, &g.entry))
            };
            let a = gate(Layer::Surface)?;
            let b = gate(Layer::Tunnel)?;
            if a.0 != b.0 || a.1 == b.1 {
                return Err(invalid("mismatched UCS tunnel pair"));
            }
        }
        let p = mission
            .point(2)
            .filter(|p| p.layer == Layer::Tunnel)
            .ok_or_else(|| invalid("missing UCS tunnel objective"))?;
        let tunnel = Pos { x: p.x, y: p.y };
        let setup = |e: crate::world::Error| invalid(e.to_string());
        world.setup_tunnels(&[first, exit]).map_err(setup)?;
        world
            .setup_scout_wave(params.ucs1_raider()?.combat, routes)
            .map_err(setup)?;
        for (kind, u) in mission.units_by_kind(|name| params.kind(name)) {
            if u.at.layer != Layer::Tunnel
                || u.player != 3
                || u.hp == 0
                || kind != PlacementKind::Vehicle
            {
                continue;
            }
            let combat = params.placed_combat(u)?;
            let at = Pos {
                x: u.at.x,
                y: u.at.y,
            };
            let id = world
                .spawn_tunnel(Player(0), at)
                .map_err(|e| invalid(format!("{} at {at:?}: {e}", u.entry)))?;
            world.set_initial_profile(id, combat, u.hp).map_err(setup)?;
            roster.push((
                id,
                Player(0),
                Appearance {
                    hull: u.entry.clone(),
                    parts: std::array::from_fn(|i| u.parts.get(i).cloned()),
                },
            ));
        }
        Ok((
            Session::start_scout(world, tracked, first, tunnel, exit)?,
            roster,
        ))
    }

    /// The mission gives its human side a single unarmed construction vehicle.
    /// Resolve the build options once, so remote peers agree on the recipe too.
    pub fn start_ed_tutorial(mut self, params: &Parameters) -> io::Result<Session> {
        self.ground_scenario();
        let slots = self.slots.clone();
        let enemy_start = self
            .slot_one_start
            .ok_or_else(|| invalid("missing ED enemy start"))?;
        let mut human = self.spawns.iter().filter(|s| s.owner == 2);
        if slots != [1, 2] || !human.next().is_some_and(|s| s.builder) || human.next().is_some() {
            return Err(invalid(
                "expected one ED construction vehicle in mission slot 2",
            ));
        }
        let (mut world, _) = self.deploy_tutorial()?;
        let id = world
            .units()
            .find(|u| u.player() == Player(1))
            .ok_or_else(|| invalid("no ED builder in deployment"))?
            .id();
        world
            .set_construction(id, params.ed_recipe()?)
            .map_err(|e| invalid(e.to_string()))?;
        Session::new(world, 2)?.with_ed_scout(&slots, enemy_start)
    }

    fn into_world(self, players: u8) -> io::Result<World> {
        self.deploy(players).map(|(world, _)| world)
    }

    // These tutorials reuse generic placement selection before attaching
    // their scripts. Keep skirmish repair, linked guns and belts out of their opening state.
    fn deploy_tutorial(mut self) -> io::Result<(World, Roster)> {
        self.select_tutorial();
        self.products.clear();
        self.spawns.retain(|s| s.kind.tutorial());
        for spawn in &mut self.spawns {
            spawn.self_repair = 0;
            spawn.linked_guns = 1;
            spawn.belt = None;
            spawn.courier = None;
        }
        self.deploy(2)
    }

    fn deploy(self, players: u8) -> io::Result<(World, Roster)> {
        self.deploy_with(players, |_, _| {})
    }

    fn deploy_with(
        mut self,
        players: u8,
        mut placed: impl FnMut(UnitId, &Spawn),
    ) -> io::Result<(World, Roster)> {
        if !(2..=16).contains(&players) || usize::from(players) > self.slots.len() {
            return Err(invalid(format!(
                "need {players} players, found {} with usable placements",
                self.slots.len()
            )));
        }
        self.slots.truncate(usize::from(players));
        // The world accepts all initial placements before enforcing a terminal result.
        let mut roster = Roster::new();
        let mut eligible = BTreeMap::new();
        for spawn in self.spawns {
            let Some(slot) = self.slots.iter().position(|&owner| owner == spawn.owner) else {
                continue;
            };
            let player = Player(slot as u8);
            let setup = |e: crate::world::Error| invalid(e.to_string());
            let id = match spawn.kind {
                SpawnKind::Factory(shape) | SpawnKind::Airfield(shape) => {
                    let id = self
                        .world
                        .spawn_placed_factory(player, spawn.at, shape)
                        .map_err(setup)?;
                    self.world
                        .set_initial_profile(id, spawn.combat, spawn.hp)
                        .map_err(setup)?;
                    id
                }
                SpawnKind::Vehicle => self
                    .world
                    .spawn_profile(player, spawn.at, spawn.combat, spawn.hp)
                    .map_err(setup)?,
                SpawnKind::Tower => self
                    .world
                    .spawn_tower(player, spawn.at, spawn.combat, spawn.hp)
                    .map_err(setup)?,
                SpawnKind::Lc(site) => self
                    .world
                    .spawn_lc_site(player, spawn.at, site, spawn.combat, spawn.hp)
                    .map_err(setup)?,
                SpawnKind::Grid(site) => self
                    .world
                    .spawn_grid_site(player, spawn.at, site, spawn.combat, spawn.hp)
                    .map_err(setup)?,
            };
            if spawn.rotor.is_some() || !matches!(spawn.air, AirWeapon::None) {
                self.world
                    .configure_aviation(id, spawn.rotor, spawn.air)
                    .map_err(setup)?;
            }
            if spawn.self_repair != 0 {
                self.world
                    .set_self_repair(id, spawn.self_repair)
                    .map_err(setup)?;
            }
            if spawn.linked_guns > 1 {
                self.world
                    .set_linked_guns(id, spawn.linked_guns)
                    .map_err(setup)?;
            }
            if let Some(capacity) = spawn.belt {
                self.world.set_placed_belt(id, capacity).map_err(setup)?;
            }
            placed(id, &spawn);
            if let Some(design) = spawn.courier {
                eligible.insert(id, design);
            }
            roster.push((id, player, spawn.design));
        }
        let mut products = BTreeMap::new();
        let mut stock = false;
        for (slot, owner) in self.slots.iter().enumerate() {
            if let Some(result) = self.products.remove(owner) {
                if let Some(product) = result? {
                    products.insert(slot as u8, product);
                } else {
                    stock = true;
                }
            }
        }
        if !products.is_empty() {
            if stock {
                return Err(invalid("incomplete placed factory catalog"));
            }
            self.world
                .set_placed_products(products)
                .map_err(|e| invalid(e.to_string()))?;
            if !eligible.is_empty() {
                self.world
                    .set_placed_couriers(eligible)
                    .map_err(|e| invalid(e.to_string()))?;
            }
        }
        Ok((self.world, roster))
    }
}

#[cfg(test)]
mod mount_test;
#[cfg(test)]
mod production_test;
#[cfg(test)]
mod repair_test;
#[cfg(test)]
mod roster_test;
#[cfg(test)]
mod supply_test;
#[cfg(test)]
mod tower_test;
#[cfg(test)]
mod tutorial_test;

impl Session {
    pub fn ucs_tunnels_with_roster(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        seed: u64,
    ) -> io::Result<(Self, Roster)> {
        Deployment::scout_roster(land, mission, params, seed, true)
    }
    pub fn ucs_with_tunnels(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        seed: u64,
    ) -> io::Result<Self> {
        Self::ucs_tunnels_with_roster(land, mission, params, seed).map(|(game, _)| game)
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    use crate::{mission::tests::fixture_with_body, parameters::tests::fixture};

    fn rename(bytes: &mut Vec<u8>, old: &[u8], new: &[u8]) {
        let at = bytes.windows(old.len()).position(|s| s == old).unwrap();
        bytes[at - 4..at].copy_from_slice(&(new.len() as u32).to_le_bytes());
        bytes.splice(at..at + old.len(), new.iter().copied());
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_vehicle_belts_are_limited_to_public_placements() -> io::Result<()> {
        let dir = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let params = crate::archive::Archive::open(&dir)?.parameters()?;
        let objects = fixture_with_body(
            false,
            &[],
            &[
                b"5,5,0,0,2,100,0,0,-1 UCSUSL1 # UCSWTSR1",
                b"10,5,0,0,15,100,0,0,-1 UCSUML1 # UCSWSSR1",
            ],
        );
        let read = |name, slots| {
            Deployment::read_for(
                Land::flat(32, 64).unwrap(),
                &Mission::from_member(&objects, 0, name)?,
                &params,
                12,
                slots,
            )
        };
        let public = "Maps\\rockets.mis";
        let load = || read(public, None);
        let w = load()?.into_world(2)?;
        assert_eq!(w.units().count(), 2);
        assert!(w.units().all(|u| u.placed_ammo() == Some((50, 50))));
        for other in [
            read("Maps\\!hidden.mis", None)?.into_world(2)?,
            read(public, Some(&[2, 15]))?.into_world(2)?,
            load()?.deploy_tutorial()?.0,
        ] {
            assert_eq!(other.units().count(), 2);
            assert!(other.units().all(|u| u.placed_ammo().is_none()));
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_airfields_follow_matching_ground_factories_and_depots() -> io::Result<()> {
        let dir = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let params = crate::archive::Archive::open(&dir)?.parameters()?;
        let objects = fixture_with_body(
            false,
            &[],
            &[
                b"7,8,0,64,2,100,0,0,-1 EDBBA", // last tile lost to the depot
                b"8,9,0,64,2,100,0,0,-1 EDBAB",
                b"12,12,0,64,2,100,0,0,-1 UCSBBA", // ED product
                b"9,17,0,64,2,100,0,0,-1 EDBBA",
                b"14,17,0,64,15,100,0,0,-1 UCSBBA", // LC product
                b"5,5,0,64,2,100,0,0,-1 EDBFA",
                b"20,20,0,64,15,100,0,0,-1 LCBBF",
            ],
        );
        let mission = Mission::from_member(&objects, 0, "Maps\\airfield.mis")?;
        let load = || Deployment::read(Land::flat(32, 64).unwrap(), &mission, &params, 1);
        let deployment = load()?;
        let entries: Vec<_> = deployment
            .spawns
            .iter()
            .map(|s| (s.design.hull.as_str(), s.courier.map(|c| c.side)))
            .collect();
        assert_eq!(
            entries,
            [
                ("EDBFA", None),
                ("LCBBF", Some(3)),
                ("EDBAB", None),
                ("EDBBA", Some(2)),
            ]
        );
        let (world, roster) = deployment.deploy(2)?;
        assert!(world.is_airfield(roster[3].0));
        assert!(world.unit_at(Pos { x: 7, y: 8 }).is_none());
        assert_eq!(load()?.deploy_tutorial()?.1.len(), 2);
        Ok(())
    }

    #[test]
    fn placed_factory_reservations_are_atomic_and_exclude_tutorials() -> io::Result<()> {
        let mut bytes = crate::parameters::tests::ed_table_with_demand(false, 50);
        rename(&mut bytes, b"factory", b"EDBFA");
        let objects = fixture_with_body(
            false,
            &[],
            &[
                b"6,6,0,0,2,100,0,0,-1 builder",
                b"5,5,0,64,15,100,0,0,-1 EDBFA", // last tile overlaps the builder
                b"5,4,0,64,15,100,0,0,-1 EDBFA", // takes the rejected anchor
                b"6,4,0,0,2,100,0,0,-1 builder", // inside the accepted footprint
                b"31,8,0,64,2,100,0,0,-1 EDBFA", // extends beyond the map
                b"31,8,0,0,2,100,0,0,-1 builder", // same anchor remains free
            ],
        );
        let read = |bytes: &[u8], name, slots| {
            Deployment::read_for(
                Land::flat(32, 64).unwrap(),
                &Mission::from_member(&objects, 0, name)?,
                &Parameters::parse(bytes)?,
                1,
                slots,
            )
        };
        let public = "Maps\\public.mis";
        let single = |w: &World| w.units().all(|u| u.footprint() == Footprint::SINGLE);
        // A matching factory name alone is insufficient without a profile.
        assert!(single(&read(&bytes, public, None)?.into_world(2)?));
        rename(&mut bytes, b"hull", b"EDUST1");
        rename(&mut bytes, b"gun", b"EDWCA1");
        let load = || read(&bytes, public, None);
        let w = load()?.into_world(2)?;
        assert_eq!(w.units().count(), 3);
        assert_eq!(w.placed_faction(Player(0)), None);
        assert_eq!(w.placed_faction(Player(1)), Some(2));
        let factory = w.unit_at(Pos { x: 5, y: 5 }).unwrap();
        assert_eq!(factory.pos(), Pos { x: 5, y: 4 });
        assert_eq!(factory.tiles().count(), 4);
        assert!(factory.occupies(Pos { x: 6, y: 4 }));
        assert!(!w.unit_at(Pos { x: 31, y: 8 }).unwrap().is_factory());
        let (tutorial, roster) = load()?.deploy_tutorial()?;
        assert_eq!(roster.len(), 5);
        assert!(single(&tutorial));
        assert!(tutorial.unit_at(Pos { x: 31, y: 8 }).unwrap().is_factory());
        assert!(single(
            &read(&bytes, "Maps\\!hidden.mis", None)?.into_world(2)?
        ));
        assert!(single(
            &read(&bytes, public, Some(&[2, 15]))?.into_world(2)?
        ));
        Ok(())
    }

    #[test]
    fn placed_factories_share_the_first_accepted_design_and_reject_partial_catalogs()
    -> io::Result<()> {
        // Substitute the opening ED keys in the small builder catalog.
        let mut bytes = crate::parameters::tests::ed_table_with_demand(false, 50);
        let fixture = fixture_with_body(
            false,
            &[],
            &[
                b"5,5,0,0,2,100,0,0,-1 factory",
                b"5,5,0,0,15,100,0,0,-1 other", // occupied UCS factory
                b"6,5,0,0,15,100,0,0,-1 factory",
                b"7,5,0,0,15,100,0,0,-1 other", // shares slot 15's ED design
            ],
        );
        let read = |bytes: &[u8], member, slots| {
            Deployment::read_for(
                Land::flat(32, 64).unwrap(),
                &Mission::from_member(&fixture, 0, member)?,
                &Parameters::parse(bytes)?,
                1,
                slots,
            )
        };
        let public = "Maps\\public.mis";
        let stock = |w: &World| {
            w.units()
                .all(|u| w.vehicle_cost(u.id()) == crate::world::VEHICLE_COST)
        };
        assert!(stock(&read(&bytes, public, None)?.into_world(2)?));
        rename(&mut bytes, b"hull", b"EDUST1");
        assert!(read(&bytes, public, None)?.into_world(2).is_err());
        rename(&mut bytes, b"gun", b"EDWCA1");
        let load = || read(&bytes, public, None);
        let world = load()?.into_world(2)?;
        assert_eq!(world.units().count(), 3);
        for unit in world.units() {
            assert_eq!(
                (
                    world.vehicle_cost(unit.id()),
                    world.vehicle_ticks(unit.id())
                ),
                (73, 321)
            );
        }
        assert!(stock(
            &read(&bytes, "Maps\\!hidden.mis", None)?.into_world(2)?
        ));
        assert!(stock(&load()?.deploy_tutorial()?.0));
        assert!(stock(&read(&bytes, public, Some(&[2, 15]))?.into_world(2)?));
        let mixed = Mission::parse(
            &fixture_with_body(
                false,
                &[],
                &[
                    b"5,5,0,0,2,100,0,0,-1 factory",
                    b"6,5,0,0,15,100,0,0,-1 other",
                ],
            ),
            None,
        )?;
        let deployed = Deployment::read(
            Land::flat(32, 64).unwrap(),
            &mixed,
            &Parameters::parse(&bytes)?,
            1,
        )?;
        assert!(deployed.into_world(2).is_err());
        Ok(())
    }

    #[test]
    fn ucs_tracks_a_new_vehicle_and_maps_mission_owners() {
        let land = Land::flat(32, 64).unwrap();
        let params = crate::parameters::tests::ucs_fixture();
        let deploy = |start, first, params: &Parameters| {
            let mut bytes = fixture_with_body(
                true,
                &[(0, start), (1, first), (3, 0x3410)],
                &[
                    b"5,5,0,0,1,25,0,0,-1 UCSU4L1 # UCSWDHP2",
                    b"6,6,0,0,3,100,0,0,-1 UCSU4L1 # UCSWDHP2",
                    b"7,7,1,0,3,100,0,0,-1 UCSU4L1",
                ],
            );
            // Map the fixture's original active slots 2 and 15 onto 1 and 3.
            let slots = 4 + 16 + 13;
            for (from, to) in [(2, 1), (15, 3)] {
                let offset = slots + from * 6;
                bytes.copy_within(offset..offset + 6, slots + to * 6);
                bytes[offset] = 0;
            }
            let mission = Mission::parse(&bytes, None).unwrap();
            Deployment::ucs(land.clone(), &mission, params, 17)
        };
        let game = deploy(0x0504, 0x1018, &params).unwrap();
        let (tracked, first) = game.objective().destination().unwrap();
        assert_eq!(first, Pos { x: 24, y: 16 });
        let world = game.world();
        let unit = world.unit(tracked).unwrap();
        assert_eq!(unit.pos(), Pos { x: 4, y: 5 });
        assert_eq!(unit.weapon_damage(), Some(50));
        assert_eq!(
            world
                .units()
                .map(|u| (u.player(), u.hp()))
                .collect::<Vec<_>>(),
            [(Player(1), 8000), (Player(0), 32000), (Player(1), 32000)]
        );
        let resumed = Session::restore(land.clone(), &game.save()).unwrap();
        assert_eq!(resumed.save(), game.save());
        assert!(deploy(0x0505, 0x1018, &params).is_err()); // occupied start
        assert!(deploy(0x0504, 0x11018, &params).is_err()); // tunnel waypoint
        assert!(deploy(0x0504, 0x1018, &Parameters::parse(&fixture()).unwrap()).is_err());
    }

    #[test]
    fn placed_weapon_and_hull_survive_resume_during_reload() {
        use crate::parameters::tests::armed_fixture;
        use crate::world::{Command, UnitId};

        let mission = Mission::parse(
            &fixture_with_body(
                false,
                &[],
                &[
                    b"4,5,0,0,2,25,0,0,-1 hull # gun@extra",
                    b"11,5,0,0,15,80,0,0,-1 base",
                ],
            ),
            None,
        )
        .unwrap();
        // Two 25-point hits against 50% armor each deliver 12.
        for (bypass, damage) in [(false, 24), (true, 50)] {
            let params = Parameters::parse(&armed_fixture(bypass, 18, b"ROUND")).unwrap();
            let land = Land::flat(32, 64).unwrap();
            let game = Deployment::read(land.clone(), &mission, &params, 42)
                .unwrap()
                .start(2)
                .unwrap();
            let mut world = game.world().clone();
            let unit = UnitId::new(1).unwrap();
            let target = UnitId::new(2).unwrap();
            let vehicle = world.unit(unit).unwrap();
            assert_eq!(
                (vehicle.max_hp(), vehicle.hp(), vehicle.armor()),
                (32000, 8000, 25)
            );
            // Kind 8 fires two rounds, reloads in eight ticks and rechecks on tick 12.
            assert_eq!(
                (
                    vehicle.weapon_damage(),
                    vehicle.range(),
                    vehicle.fire_delay()
                ),
                (Some(50), 6, 8)
            );
            assert_eq!(world.unit(target).unwrap().hp(), 720);
            world
                .issue(Player(0), Command::Attack { unit, target })
                .unwrap();
            world.step().unwrap();
            assert_eq!(world.unit(unit).unwrap().pos(), Pos { x: 5, y: 5 });
            assert_eq!(world.unit(target).unwrap().hp(), 720 - damage);
            let mut loaded = World::restore(land, &world.snapshot()).unwrap();
            for tick in 2..=12 {
                world.step().unwrap();
                loaded.step().unwrap();
                assert_eq!(loaded.snapshot(), world.snapshot());
                assert_eq!(world.shots().len(), usize::from(tick == 12));
            }
            assert_eq!(world.unit(target).unwrap().hp(), 720 - damage * 2);
        }
    }

    #[test]
    fn empty_placement_moves_and_delivers_ore_without_gaining_a_gun()
    -> Result<(), Box<dyn std::error::Error>> {
        use crate::parameters::tests::armed_fixture;
        use crate::skirmish;
        use crate::turns::{Host, MachineId, OrderNo, OrderSource};
        use crate::world::{Command, Error, UnitId};

        // Identical chassis. Only the second player fitted a weapon.
        let params = Parameters::parse(&armed_fixture(false, 18, b"round"))?;
        let mut bytes = fixture_with_body(
            true,
            &[],
            &[
                b"4,5,0,0,2,100,0,0,-1 hull",
                b"9,6,0,0,15,100,0,0,-1 hull # gun",
                b"2,5,0,0,2,100,0,0,-1 base",
            ],
        );
        bytes[21..25].copy_from_slice(&7_u32.to_le_bytes()); // mission ore total
        let mission = Mission::parse(&bytes, None)?;
        let at = Pos { x: 9, y: 5 };
        let land = Land::flat(32, 64)?.with_deposit(at.x, at.y, 7);
        let mut game = Deployment::read(land.clone(), &mission, &params, 42)?.start(2)?;
        let unit = UnitId::new(1).unwrap();
        let target = UnitId::new(2).unwrap();
        let invalid = Command::Attack { unit, target };
        let armed = Command::Attack {
            unit: target,
            target: unit,
        };
        let check = |world: &World| {
            let hull = world.unit(unit).unwrap();
            assert!(!hull.can_attack_ground());
            assert_eq!((hull.range(), hull.fire_delay()), (0, 0));
            assert!(hull.weapon_damage().is_none() && hull.anti_air_damage().is_none());
            assert!(!skirmish::bot(world, Player(0)).contains(&invalid));
            assert!(skirmish::bot(world, Player(1)).contains(&armed));
            let mut trial = world.clone();
            assert_eq!(trial.issue(Player(0), invalid), Err(Error::WrongUnitType));
            assert_eq!(trial.unit(unit).unwrap().command(), hull.command());
        };
        check(game.world());
        let random = game.world().random_state();
        let mut host = Host::new(2)?;
        let mut owner = OrderSource::new(MachineId(0), OrderNo(0))?;
        let mut enemy = OrderSource::new(MachineId(1), OrderNo(0))?;
        let to = Pos { x: 5, y: 5 };
        host.submit(owner.issue(Command::Move { unit, to })?)?;
        host.submit(enemy.issue(armed)?)?;
        game.advance(host.seal()?)?;
        assert_eq!(game.world().unit(unit).unwrap().pos(), to);
        assert!(game.world().unit(unit).unwrap().hp() < 32000);
        host.submit(owner.issue(Command::Harvest { unit, at })?)?;
        game.advance(host.seal()?)?;
        assert_eq!(game.world().unit(unit).unwrap().cargo(), 7);
        let mut loaded = Session::restore(land, &game.save())?;
        check(loaded.world());
        // A rejected order in a committed turn must leave delivery intact.
        host.submit(owner.issue(invalid)?)?;
        let turn = host.seal()?;
        assert_eq!(game.advance(turn.clone())?, loaded.advance(turn)?);
        assert_eq!(game.save(), loaded.save());
        assert_eq!(loaded.world().income(Player(0)), 7);
        assert_eq!(loaded.world().unit(target).unwrap().hp(), 32000);
        assert_eq!(loaded.world().random_state(), random);
        Ok(())
    }

    #[test]
    fn enclosed_first_factories_do_not_end_deployment() {
        // Flood the eight neighbours of each of the first two factories.
        const AREA: usize = 32 * 64;
        let mut bytes = vec![0; 32 + 7 * AREA + 4];
        bytes[0] = 32;
        bytes[4] = 64;
        for centre in [2, 8] {
            for x in centre - 1..=centre + 1 {
                for y in 1..=3 {
                    if (x, y) != (centre, 2) {
                        bytes[32 + 5 * AREA + 4 + 2 * (32 * y + x)] = 1;
                    }
                }
            }
        }
        let land = Land::parse(&bytes, None).unwrap();
        let params = Parameters::parse(&fixture()).unwrap();
        let objects: &[&[u8]] = &[
            b"2,2,0,0,2,100,0,0,-1 a",
            b"8,2,0,0,15,100,0,0,-1 a",
            b"16,4,0,0,2,100,0,0,-1 a",
        ];
        let deploy = |count| {
            let body = fixture_with_body(false, &[], &objects[..count]);
            let mission = Mission::parse(&body, None).unwrap();
            Deployment::read(land.clone(), &mission, &params, 1)
                .unwrap()
                .start(2)
                .unwrap()
        };
        let mut drawn = deploy(2).world().clone();
        assert!(drawn.finished());
        drawn.step().unwrap();
        assert_eq!(
            drawn.spawn_factory(Player(0), Pos { x: 16, y: 4 }),
            Err(crate::world::Error::Finished)
        );
        let session = deploy(3);
        assert_eq!(session.world().units().count(), 3);
        assert!(!session.world().finished());
    }

    #[test]
    fn mixed_placement_depths_keep_ids_and_motion_on_restore()
    -> Result<(), Box<dyn std::error::Error>> {
        use crate::parameters::tests::{armed_fixture, entry};
        use crate::turns::{Host, MachineId, OrderNo, OrderSource};
        use crate::world::Command;

        // Keep a real armed ground unit so this movement exercise cannot
        // end immediately as a draw between two unarmed sides.
        let mut bytes = armed_fixture(false, 18, b"round");
        bytes.truncate(bytes.len() - 8);
        bytes[24..28].copy_from_slice(&9u32.to_le_bytes());
        for (name, flags, dry, shallow, deep) in [
            (b"ground".as_slice(), 0, 3, 0, 0),
            (b"hover", 8, 3, 6, 7),
            (b"boat", 16, 0, 7, 8),
            (b"shoal", 16, 0, 9, 0),
            (b"plane", 24, 0, 0, 0),
        ] {
            let mut hull = [0; 49];
            hull[0] = 0x00c0_0101;
            hull[14] = 100;
            hull[31] = dry;
            hull[35..39].copy_from_slice(&[shallow, deep, 4, flags]);
            entry(&mut bytes, name, &hull, None);
        }
        bytes.extend([0; 8]);
        let params = Parameters::parse(&bytes)?;
        const AREA: usize = 32 * 64;
        let mut water = vec![0; 32 + 7 * AREA + 4];
        water[0] = 32;
        water[4] = 64;
        for y in 6..=9 {
            for x in 10..=16 {
                let offset = 32 + 5 * AREA + 4 + 2 * (y * 32 + x);
                let level: u16 = if x < 14 { 500 } else { 100 };
                water[offset..offset + 2].copy_from_slice(&level.to_le_bytes());
            }
        }
        let land = Land::parse(&water, None)?;
        let body = fixture_with_body(
            false,
            &[],
            &[
                b"18,6,0,0,15,100,0,0,-1 plane", // ground occupant takes priority
                b"10,6,0,0,2,100,0,0,-1 ground", // submerged
                b"10,6,0,0,2,75,0,0,-1 hover",
                b"11,6,0,0,2,100,0,0,-1 plane",
                b"11,6,0,0,15,60,0,0,-1 boat",
                b"12,6,0,0,15,100,0,0,-1 shoal", // too deep
                b"14,6,0,0,15,100,0,0,-1 shoal",
                b"14,6,0,0,2,100,0,0,-1 boat",  // claimed
                b"15,6,1,0,15,100,0,0,-1 boat", // underground
                b"15,6,0,0,4,100,0,0,-1 boat",  // inactive owner
                b"16,6,0,0,15,100,0,0,-1 boat", // partly dry shore
                b"18,6,0,0,15,100,0,0,-1 boat", // dry
                b"18,6,0,0,2,100,0,0,-1 ground # gun",
                b"19,6,0,0,15,100,0,0,-1 plane",
            ],
        );
        let mission = Mission::parse(&body, None)?;
        let read = |terrain| Deployment::read(terrain, &mission, &params, 42);
        let lava = read(land.clone().with_lava(true))?;
        assert_eq!(lava.unit_count(), 2);
        assert_eq!(lava.slots(), &[2, 15]);
        let deployed = read(land.clone())?;
        assert_eq!(deployed.slots(), &[2, 15]);
        let roster = read(land.clone())?.roster(2)?;
        assert_eq!(
            roster
                .iter()
                .map(|(_, _, a)| a.hull.as_str())
                .collect::<Vec<_>>(),
            ["hover", "boat", "shoal", "ground", "plane"]
        );
        let mut game = deployed.start(2)?;
        let world = game.world();
        assert_eq!(
            world
                .units()
                .map(|u| (
                    u.player(),
                    u.pos().x,
                    u.hp(),
                    u.is_ship(),
                    world.step_ticks(u)
                ))
                .collect::<Vec<_>>(),
            [
                (Player(0), 10, 75, false, 7),
                (Player(1), 11, 60, true, 8),
                (Player(1), 14, 100, true, 9),
                (Player(0), 18, 100, false, 3),
                (Player(1), 19, 100, false, 4)
            ]
        );
        let mut host = Host::new(2)?;
        let mut source = OrderSource::new(MachineId(1), OrderNo(0))?;
        let unit = roster[1].0;
        let plane = roster[4].0;
        assert!(!world.unit(unit).unwrap().can_attack_ground());
        assert!(world.unit(plane).unwrap().is_aircraft());
        assert!(!world.unit(plane).unwrap().airborne());
        assert!(!world.unit(plane).unwrap().can_attack_ground());
        let to = Pos { x: 11, y: 7 };
        host.submit(source.issue(Command::Move { unit, to })?)?;
        host.submit(source.issue(Command::Move {
            unit: plane,
            to: Pos { x: 21, y: 6 },
        })?)?;
        game.advance(host.seal()?)?;
        assert!(game.world().unit(plane).unwrap().airborne());
        assert_eq!(game.world().unit(unit).unwrap().pos().y, 6);
        let mut resumed = Session::restore(land, &game.save())?;
        let turn = host.seal()?;
        assert_eq!(game.advance(turn.clone())?, resumed.advance(turn)?);
        assert_eq!(game.save(), resumed.save());
        assert_eq!(resumed.world().unit(unit).unwrap().pos(), to);
        assert!(!resumed.world().unit(unit).unwrap().can_attack_ground());
        Ok(())
    }

    #[test]
    fn placed_rotor_and_anti_air_magazine_resume_during_liftoff()
    -> Result<(), Box<dyn std::error::Error>> {
        use crate::parameters::tests::{armed_fixture, entry};
        use crate::world::{Command, FlightPhase};

        let mut bytes = armed_fixture(false, 18, b"round");
        bytes.truncate(bytes.len() - 8);
        bytes[24..28].copy_from_slice(&6u32.to_le_bytes());
        let mut hull = [0; 49];
        hull[0] = 0x00c0_0101;
        hull[14] = 100;
        hull[37..39].copy_from_slice(&[7, 26]);
        entry(&mut bytes, b"rotor", &hull, None);
        let mut aa = [0; 37];
        aa[0] = 0x102;
        aa[26..35].copy_from_slice(&[13, 2, 5, 0, 0, 5, 0, 15, 100]);
        entry(&mut bytes, b"aa", &aa, Some(b"round"));
        bytes.extend([0; 8]);
        let params = Parameters::parse(&bytes)?;
        let mission = Mission::parse(
            &fixture_with_body(
                false,
                &[],
                &[
                    b"5,5,0,0,2,100,0,0,-1 hull # aa",
                    b"8,5,0,0,15,100,0,0,-1 rotor",
                ],
            ),
            None,
        )?;
        let land = Land::flat(32, 64)?;
        let mut world = Deployment::read(land.clone(), &mission, &params, 12)?.into_world(2)?;
        let unit = UnitId::new(1).unwrap();
        let target = UnitId::new(2).unwrap();
        assert!(!world.unit(unit).unwrap().can_attack_ground());
        assert!(
            world
                .issue(Player(0), Command::Attack { unit, target })
                .is_err()
        );
        world.issue(
            Player(1),
            Command::Move {
                unit: target,
                to: Pos { x: 12, y: 5 },
            },
        )?;
        world.step()?;
        assert_eq!(
            world.unit(target).unwrap().flight_phase(),
            Some(FlightPhase::SpinUp)
        );
        for _ in 0..22 {
            world.step()?;
        }
        assert!(world.unit(target).unwrap().airborne());
        world.issue(Player(0), Command::Attack { unit, target })?;
        world.step()?;
        assert_eq!(world.unit(target).unwrap().hp(), 82);
        assert_eq!(world.unit(unit).unwrap().anti_air_ammo(), Some((99, 100)));
        let mut restored = World::restore(land, &world.snapshot())?;
        for _ in 0..20 {
            world.step()?;
            restored.step()?;
            assert_eq!(restored.snapshot(), world.snapshot());
        }
        Ok(())
    }

    #[test]
    fn sparse_owners_health_and_single_tile_priority() {
        let params = Parameters::parse(&fixture()).unwrap();
        let bytes = fixture_with_body(
            false,
            &[],
            &[
                b"8,9,0,0,15,65,0,0,-1 a", // factory
                b"8,9,0,0,2,100,0,0,-1 b", // blocked by earlier object
                b"7,9,0,0,2,81,0,0,-1 b",  // land vehicle
                b"6,9,0,0,2,100,0,0,-1 c", // aircraft
                b"5,9,1,0,2,100,0,0,-1 b", // tunnel
                b"4,9,0,0,4,100,0,0,-1 b", // inactive slot
                b"3,9,0,0,15,0,0,0,-1 b",  // destroyed
            ],
        );
        let mission = Mission::parse(&bytes, None).unwrap();
        let load = || Deployment::read(Land::flat(32, 64).unwrap(), &mission, &params, 42).unwrap();
        let d = load();
        assert_eq!(d.slots(), [2, 15]);
        assert_eq!(d.unit_count(), 3);
        let mut grounded = load();
        grounded.ground_scenario();
        assert_eq!(grounded.unit_count(), 2);
        assert!(load().start(3).is_err());
        let game = d.start(2).unwrap();
        let units: Vec<_> = game
            .world()
            .units()
            .map(|u| (u.player(), u.pos(), u.is_factory(), u.hp()))
            .collect();
        assert_eq!(
            units,
            [
                (Player(0), Pos { x: 7, y: 9 }, false, 81),
                (Player(0), Pos { x: 6, y: 9 }, false, 100),
                (Player(1), Pos { x: 8, y: 9 }, true, 130),
            ]
        );
    }
}

#[cfg(test)]
mod courier_test;
