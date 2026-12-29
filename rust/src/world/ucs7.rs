//! LS_UCS_M07. The fixed airfield has its own queue and ledger, separate
//! from the land factories. The final ships occupy wet tiles only.
use super::*;
const ED: Player = Player(0);
const UCS: Player = Player(1);
const LC: Player = Player(2);
const SHIPS: u32 = 30;
const PAD: Pos = Pos { x: 32, y: 125 };

#[derive(Clone, Copy, Debug)]
struct Cargo {
    pad: UnitId,
    credits: u16,
    receipt: u64,
}

// The script's radius is inclusive and rounds the shorter axis down.
fn in_blast(home: Pos, at: Pos) -> bool {
    WeaponRange::half_distance(home, at) < 42
}

#[derive(Debug, Clone)]
pub(super) struct Fleet {
    // Initial plants, then vehicle factories, then the single airfield.
    sites: [(UnitId, Footprint); 8],
    pub(super) bomber: Product,
    pub(super) harbor: Plan,
    pub(super) boat: Product,
    pub(super) orders: production::Ledger,
    profiles: [Combat; 7],
    points: [Pos; 8],
    starts: [Pos; 3],
    first: Option<UnitId>,
    cargo: Option<Cargo>,
    pub(super) losses: (bool, bool),
}

impl Fleet {
    pub(super) fn shape(&self, id: UnitId) -> Option<Footprint> {
        self.sites.iter().find(|s| s.0 == id).map(|s| s.1)
    }
    fn ship(&self, id: UnitId) -> bool {
        self.first
            .is_some_and(|first| id.get().checked_sub(first.get()).is_some_and(|n| n < SHIPS))
    }
}

impl World {
    pub(crate) fn ucs7_facility(
        &mut self,
        at: Pos,
        kind: Building,
        combat: Combat,
        shape: Footprint,
    ) -> Result<UnitId, Error> {
        let role = match kind {
            Building::Factory | Building::Base => {
                Role::Producer(kind, Production::default(), shape)
            }
            Building::PowerPlant => Role::Building(kind, shape),
            _ => return Err(Error::WrongUnitType),
        };
        let id = self.place(UCS, at, role)?;
        self.set_initial_profile(id, combat, 100)?;
        Ok(id)
    }

    // One ED naval yard sits entirely on water. Check even its anchor
    // using a shore-capable domain, retaining the original mask.
    pub(crate) fn ucs7_outpost(
        &mut self,
        player: Player,
        at: Pos,
        footprint: Footprint,
    ) -> Result<UnitId, Error> {
        if self.standable(at) || player != ED {
            return self.hostile_outpost(player, at, false, footprint);
        }
        if self.tick != 0 || self.scenario != Scenario::Skirmish || self.recipe.is_some() {
            return Err(Error::InvalidProfile);
        }
        self.place_with_travel(
            player,
            at,
            Role::Outpost {
                dormant: false,
                footprint,
            },
            Layer::Surface,
            Travel::Amphibious {
                straight: 1,
                shallow: 1,
                deep: 1,
            },
        )
    }
    pub(super) fn ucs7_platform(&self, u: &Unit) -> bool {
        u.is_outpost() && u.player == ED && self.land.water_depth(u.pos.x, u.pos.y).is_some()
    }

    pub(crate) fn set_ucs7(
        &mut self,
        mut kit: ConquestKit,
        bomber: Product,
        harbor: (Plan, Product),
        profiles: [Combat; 7],
        points: [Pos; 8],
        starts: [Pos; 3],
    ) -> Result<(), Error> {
        if self.tick != 0
            || self.scenario != Scenario::Skirmish
            || self.participants != 7
            || self.recipe.is_some()
        {
            return Err(Error::InvalidProfile);
        }
        let mut sites: Vec<_> = self
            .units()
            .filter(|u| u.player == UCS && !u.is_outpost() && u.building().is_some())
            .collect();
        sites.sort_unstable_by_key(|u| (u.building().expect("facility") as u8, u.id));
        let sites = sites
            .into_iter()
            .map(|u| (u.id, u.footprint()))
            .collect::<Vec<_>>()
            .try_into()
            .map_err(|_| Error::InvalidProfile)?;
        let builder = UnitId::new(self.last_id).ok_or(Error::InvalidProfile)?;
        let unit = self.units.get_mut(&builder).ok_or(Error::InvalidProfile)?;
        if unit.player != UCS
            || !matches!(
                unit.role,
                Role::Vehicle {
                    kind: VehicleKind::Profiled,
                    order: Order::Idle,
                    ..
                }
            )
        {
            return Err(Error::InvalidProfile);
        }
        kit.builder = unit.combat;
        if !kit.valid() {
            return Err(Error::InvalidProfile);
        }
        unit.role = Role::Builder {
            order: Order::Idle,
            site: None,
        };
        self.kit = Some(kit);
        self.constructor_id = Some(builder);
        self.scenario = Scenario::UcsConquest;
        self.fleet = Some(Fleet {
            sites,
            bomber,
            harbor: harbor.0,
            boat: harbor.1,
            orders: production::Ledger::default(),
            profiles,
            points,
            starts,
            first: None,
            cargo: None,
            losses: (false, false),
        });
        for slot in 0..3 {
            self.credits[slot] = self.starting_credits(slot);
        }
        self.register_air_roster()?;
        self.start_exploration(false)?;
        self.validate_conquest(kit)
    }

    pub fn ucs7(&self) -> bool {
        self.fleet.is_some()
    }
    pub fn ucs7_point(&self, index: usize) -> Option<Pos> {
        self.fleet.as_ref()?.points.get(index).copied()
    }
    pub fn ucs7_home(&self) -> Option<Pos> {
        Some(self.fleet.as_ref()?.starts[0])
    }
    pub fn ucs7_has_backup(&self) -> bool {
        self.ucs7_home().is_some_and(|home| {
            self.units()
                .any(|u| u.player == UCS && u.building().is_some() && !in_blast(home, u.pos))
        })
    }

    /// The installed UCSBLZ is a static outpost. Deployment verifies its
    /// identity at this anchor before any shipment can be requested.
    pub fn ucs7_pad(&self) -> Option<UnitId> {
        self.fleet.as_ref()?;
        self.unit_at(PAD)
            .filter(|u| u.pos == PAD && u.player == UCS && u.is_outpost())
            .map(Unit::id)
    }

    pub fn ucs7_cargo(&self) -> u32 {
        self.fleet
            .as_ref()
            .and_then(|f| f.cargo)
            .map_or(0, |c| u32::from(c.credits))
    }

    pub fn ucs7_in_transit(&self) -> u32 {
        self.fleet
            .as_ref()
            .and_then(|f| f.cargo)
            .filter(|c| c.receipt == 0)
            .map_or(0, |c| u32::from(c.credits))
    }

    pub(crate) fn load_ucs7_cargo(&mut self, credits: u32) -> bool {
        if self.tick != 0
            || !(1..=CARGO_CAPACITY_CREDITS).contains(&credits)
            || self.ucs7_cargo() != 0
        {
            return false;
        }
        let Some(pad) = self.ucs7_pad() else {
            return false;
        };
        self.fleet.as_mut().expect("UCS7 landing zone").cargo = Some(Cargo {
            pad,
            credits: credits as u16,
            receipt: 0,
        });
        true
    }

    pub(super) fn tick_ucs7_cargo(&mut self) {
        let Some(c) = self.fleet.as_ref().and_then(|f| f.cargo) else {
            return;
        };
        if c.receipt == 0 && self.tick >= TRAVEL && self.unloading_tile(c.pad, true).is_some() {
            self.credits[1] += u32::from(c.credits);
            self.fleet.as_mut().expect("UCS7 shipment").cargo = Some(Cargo {
                receipt: self.tick,
                ..c
            });
        }
    }

    pub(crate) fn ucs7_boat_price(&self) -> Option<u32> {
        Some(self.fleet.as_ref()?.boat.price)
    }

    pub fn ucs7_harbor(&self) -> Option<UnitId> {
        self.fleet.as_ref()?;
        self.units().find(|u| u.is_harbor()).map(Unit::id)
    }

    pub fn ucs7_airfield(&self) -> Option<UnitId> {
        self.unit(self.fleet.as_ref()?.sites[7].0).map(Unit::id)
    }
    pub fn ucs7_arrival(&self, u: &Unit) -> Option<usize> {
        let f = self.fleet.as_ref()?;
        if u.id <= self.constructor_id? {
            return None;
        }
        if f.ship(u.id) {
            return Some(6);
        }
        let mut range = match u.player {
            LC => 0..3,
            ED => 3..6,
            _ => return None,
        };
        range.find(|&i| f.profiles[i] == u.combat)
    }
    pub(crate) fn ucs7_losses(&self) -> (bool, bool) {
        self.fleet.as_ref().map_or((false, false), |f| f.losses)
    }
    pub(crate) fn ucs7_fleet_sent(&self) -> bool {
        self.fleet.as_ref().is_some_and(|f| f.first.is_some())
    }
    pub(super) fn ucs7_pending(&self) -> u32 {
        if self.ucs7() && !self.ucs7_fleet_sent() {
            SHIPS
        } else {
            0
        }
    }
    pub(super) fn ucs7_can_rally(&self, u: &Unit, to: Pos) -> bool {
        self.ucs7_arrival(u)
            .is_some_and(|n| n < 6 && self.ucs7_point(if n < 3 { 1 } else { 2 }) == Some(to))
    }
    pub(crate) fn ucs7_briefing(&mut self) {
        if let Some(f) = &self.fleet {
            let [_, ed, lc] = f.starts;
            self.show_ed_area(ed, 20);
            self.show_ed_area(lc, 20);
        }
    }
    pub(crate) fn ucs7_wave(&mut self, active: [bool; 2], reinforce: bool) {
        let Some(f) = &self.fleet else { return };
        let points = f.points;
        let profiles = f.profiles;
        for _ in 0..3 {
            for (player, offset, marker, enabled) in [(LC, 0, 1, active[1]), (ED, 3, 2, active[0])]
            {
                if !enabled {
                    continue;
                }
                let origin = points[if reinforce { 6 } else { marker }];
                for (n, (at, combat)) in self
                    .shore_tiles(origin, 3)
                    .into_iter()
                    .zip(&profiles[offset..offset + 3])
                    .enumerate()
                {
                    if self.require_spare_id().is_err() {
                        return;
                    }
                    if let Ok(id) = self.place_vehicle(player, at, false) {
                        self.apply_profile(id, *combat);
                        if n == 2 {
                            self.units.get_mut(&id).expect("arrival").air.weapon =
                                AirWeapon::Shared;
                        }
                        if reinforce
                            && let Role::Vehicle { order, .. } =
                                &mut self.units.get_mut(&id).expect("arrival").role
                        {
                            *order = Order::Rally(points[marker]);
                        }
                    }
                }
            }
        }
        self.refresh_vision();
    }

    pub(crate) fn ucs7_blast_intact(&self) -> bool {
        let (Some(home), Some(builder)) = (self.ucs7_home(), self.constructor_id) else {
            return false;
        };
        self.units().any(|u| {
            u.id < builder && u.player == UCS && u.building().is_some() && in_blast(home, u.pos)
        })
    }

    pub(super) fn launch_ucs7_boat(&mut self, at: Pos) -> Result<UnitId, Error> {
        let travel = self
            .fleet
            .as_ref()
            .ok_or(Error::WrongUnitType)?
            .boat
            .combat
            .travel;
        let role = Role::Vehicle {
            kind: VehicleKind::Profiled,
            reload: 0,
            cargo: 0,
            order: Order::Idle,
        };
        self.place_with_travel(UCS, at, role, Layer::Surface, travel)
    }

    pub(crate) fn send_ucs7_fleet(&mut self) {
        let Some(f) = &self.fleet else { return };
        let combat = f.profiles[6];
        let origin = f.points[7];
        let tiles =
            self.surface_arrivals(origin, SHIPS as usize, combat.travel.domain(Layer::Surface));
        // EDWHC3 is absent from the installed parameters. Only two
        // EDUSS3 requests per group of three resolve to a ship.
        if tiles.len() != SHIPS as usize || f.first.is_some() {
            return;
        }
        self.fleet.as_mut().expect("UCS7").first = UnitId::new(self.last_id + 1);
        for at in tiles {
            let role = Role::Vehicle {
                kind: VehicleKind::Profiled,
                reload: 0,
                cargo: 0,
                order: Order::Idle,
            };
            let id = self
                .place_with_travel(ED, at, role, Layer::Surface, combat.travel)
                .expect("reserved UCS7 ship");
            self.apply_profile(id, combat);
            self.units
                .get_mut(&id)
                .expect("reserved UCS7 ship")
                .air
                .weapon = AirWeapon::Shared;
        }
        self.show_ed_area(origin, 20);
        self.refresh_vision();
    }

    pub(crate) fn ucs7_blast(&mut self) {
        let Some(home) = self.ucs7_home() else { return };
        let mut dead = BTreeSet::new();
        self.units.retain(|&id, u| {
            if u.player != UCS || !in_blast(home, u.pos) {
                return true;
            }
            if let Some((kind, _, _)) = u.construction() {
                self.accounts[1].cancelled = Some(kind);
            }
            dead.insert(id);
            false
        });
        self.clear_dead_targets(&dead);
        self.refresh_vision();
    }

    pub(super) fn write_ucs7(&self, bytes: &mut Vec<u8>) {
        let f = self.fleet.as_ref().expect("UCS7");
        for (id, shape) in f.sites {
            bytes.extend(id.get().to_le_bytes());
            bytes.extend(shape.raw().to_le_bytes());
        }
        for combat in f.profiles {
            snapshot::write_combat(bytes, combat)
        }
        snapshot::write_combat(bytes, f.bomber.combat);
        bytes.extend(f.bomber.price.to_le_bytes());
        bytes.extend(f.bomber.ticks.to_le_bytes());
        snapshot::write_combat(bytes, f.harbor.combat);
        bytes.extend(f.harbor.price.to_le_bytes());
        bytes.extend(f.harbor.ticks.to_le_bytes());
        bytes.extend(f.harbor.demand.to_le_bytes());
        bytes.extend(f.harbor.footprint.raw().to_le_bytes());
        snapshot::write_combat(bytes, f.boat.combat);
        bytes.extend(f.boat.price.to_le_bytes());
        bytes.extend(f.boat.ticks.to_le_bytes());
        bytes.extend(f.orders.paid.to_le_bytes());
        bytes.extend(f.orders.launched.to_le_bytes());
        for p in f.points.into_iter().chain(f.starts) {
            bytes.extend(p.x.to_le_bytes());
            bytes.extend(p.y.to_le_bytes());
        }
        bytes.extend(f.first.map_or(0, UnitId::get).to_le_bytes());
        if let Some(c) = f.cargo {
            bytes.extend(c.pad.get().to_le_bytes());
            bytes.extend(c.credits.to_le_bytes());
            bytes.extend(c.receipt.to_le_bytes());
        }
    }
    pub(super) fn read_ucs7(
        &mut self,
        input: &mut snapshot::Reader<'_>,
        cargo: bool,
    ) -> Result<(), Error> {
        let mut site = || -> Result<_, Error> {
            Ok((
                input.id()?,
                Footprint::decode(u32::from_le_bytes(input.take()?))
                    .map_err(|_| Error::InvalidSnapshot)?,
            ))
        };
        let mut sites = [site()?; 8];
        for item in &mut sites[1..] {
            *item = site()?
        }
        let mut profiles = [Combat::STOCK; 7];
        for combat in &mut profiles {
            *combat = input.combat()?
        }
        let bomber = input.product()?;
        let harbor = input.plan()?;
        let boat = input.product()?;
        let orders = production::Ledger {
            paid: u32::from_le_bytes(input.take()?),
            launched: u32::from_le_bytes(input.take()?),
        };
        let mut points = [Pos { x: 0, y: 0 }; 8];
        for p in &mut points {
            *p = input.pos()?
        }
        let starts = [input.pos()?, input.pos()?, input.pos()?];
        let first = UnitId::new(u32::from_le_bytes(input.take()?));
        self.fleet = Some(Fleet {
            sites,
            bomber,
            harbor,
            boat,
            orders,
            profiles,
            points,
            starts,
            first,
            cargo: if cargo {
                Some(Cargo {
                    pad: input.id()?,
                    credits: u16::from_le_bytes(input.take()?),
                    receipt: u64::from_le_bytes(input.take()?),
                })
            } else {
                None
            },
            losses: (false, false),
        });
        Ok(())
    }

    // A snapshot can describe a consistent battle with different scripted
    // reinforcements or blast coordinates. Only the installed deployment
    // establishes those values and the identity of surviving placements.
    pub(super) fn matches_ucs7_deployment(&self, opening: &World) -> bool {
        let (Some(f), Some(initial), Some(builder)) =
            (&self.fleet, &opening.fleet, self.constructor_id)
        else {
            return false;
        };
        opening.constructor_id == Some(builder)
            && self.kit.map(|k| k.builder) == opening.kit.map(|k| k.builder)
            && f.sites == initial.sites
            && f.points == initial.points
            && f.starts == initial.starts
            && f.profiles == initial.profiles
            && f.cargo.is_none_or(|c| opening.ucs7_pad() == Some(c.pad))
            && self.units.range(..=builder).all(|(&id, u)| {
                opening.unit(id).is_some_and(|placed| {
                    u.player == placed.player
                        && u.combat == placed.combat
                        && u.building() == placed.building()
                        && u.is_outpost() == placed.is_outpost()
                        && (u.building().is_none()
                            || (u.pos == placed.pos && u.footprint() == placed.footprint()))
                })
            })
    }

    pub(super) fn validate_ucs7(&self, kit: ConquestKit) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let f = self.fleet.as_ref().ok_or(bad)?;
        let builder = self.constructor_id.ok_or(bad)?;
        if let Some(c) = f.cargo
            && (!(1..=CARGO_CAPACITY_CREDITS).contains(&u32::from(c.credits))
                || c.pad >= builder
                || f.shape(c.pad).is_some()
                || (self.tick == 0 || self.unit(c.pad).is_some() || self.ucs7_pad().is_some())
                    && self.ucs7_pad() != Some(c.pad)
                || c.receipt != 0 && !(TRAVEL..=self.tick).contains(&c.receipt)
                || c.receipt == 0
                    && self.tick >= TRAVEL
                    && self.unloading_tile(c.pad, true).is_some()
                || c.receipt == self.tick
                    && self.tick != 0
                    && self.unloading_tile(c.pad, false).is_none())
        {
            return Err(bad);
        }
        let ship = f.profiles[6];
        if !f.harbor.combat.valid(true)
            || f.harbor.combat.travel != Travel::Instant
            || f.harbor.demand == 0
            || f.harbor.demand > kit.capacity
            || f.harbor.price == 0
            || f.harbor.ticks == 0
            || !matches!(f.boat.combat.travel, Travel::Ship { .. })
            || !f.boat.combat.valid_placed(false)
            || f.boat.combat.weapon.is_none()
            || f.boat.price == 0
            || f.boat.ticks == 0
        {
            return Err(bad);
        }
        if self.participants != 7
            || self.credits[2] != self.starting_credits(2)
            || builder.get() as usize > self.land.points().len()
            || !matches!(ship.travel, Travel::Ship { .. })
            || !ship.valid_placed(false)
            || ship.weapon.is_none()
            || !self.can_place_combat(ship, f.points[7])
            || f.points[1..7]
                .iter()
                .chain(&f.starts)
                .any(|&p| !self.standable(p))
            || self.land.point(f.points[0].x, f.points[0].y).is_none()
            || f.profiles[..6]
                .iter()
                .any(|p| !p.valid(false) || p.weapon.is_none())
            || f.profiles[..2].contains(&f.profiles[2])
            || f.profiles[3..5].contains(&f.profiles[5])
            || !f.bomber.combat.valid(false)
            || f.bomber.combat.weapon.is_none()
            || !matches!(f.bomber.combat.travel, Travel::Vehicle { .. })
            || f.bomber.price == 0
            || f.bomber.ticks == 0
            || self.units().any(Unit::is_dormant)
        {
            return Err(bad);
        }
        if let Some(id) = f.first {
            if id <= builder
                || id
                    .get()
                    .checked_add(SHIPS - 1)
                    .is_none_or(|end| end > self.last_id)
                || self.tick < 453
            {
                return Err(bad);
            }
        } else if self.tick == 0
            && self
                .surface_arrivals(
                    f.points[7],
                    SHIPS as usize,
                    ship.travel.domain(Layer::Surface),
                )
                .len()
                != SHIPS as usize
        {
            return Err(bad);
        }
        for (k, (id, shape)) in f.sites.into_iter().enumerate() {
            let kind = match k {
                0..=3 => Building::PowerPlant,
                4..=6 => Building::Factory,
                _ => Building::Base,
            };
            if id >= builder
                || f.sites[..k].iter().any(|&(prev, _)| id == prev)
                || self.unit(id).is_some_and(|u| {
                    u.player != UCS
                        || u.is_outpost()
                        || u.building() != Some(kind)
                        || u.footprint() != shape
                })
            {
                return Err(bad);
            }
        }

        self.validate_air_roster(builder.get() - 1)?;
        let mut boats = 0;
        let mut bombers = 0;
        let mut waves = 0;
        for u in self.units() {
            if u.id < builder {
                if u.weapon_damage().is_some()
                    || u.building().is_some() && u.air.weapon != AirWeapon::None
                    || u.is_ship()
                    || u.player == UCS
                        && !u.is_outpost()
                        && u.building().is_some()
                        && f.shape(u.id).is_none()
                {
                    return Err(bad);
                }
            } else if f.ship(u.id) {
                if u.player != ED
                    || !u.is_ship()
                    || u.combat != ship
                    || u.air.weapon != AirWeapon::Shared
                {
                    return Err(bad);
                }
            } else if u.player != UCS {
                let slot = self.ucs7_arrival(u).ok_or(bad)?;
                let air = if matches!(slot, 2 | 5) {
                    AirWeapon::Shared
                } else {
                    AirWeapon::None
                };
                if u.air.weapon != air || u.is_aircraft() || u.building().is_some() {
                    return Err(bad);
                }
                waves += 1;
            } else if u.is_ship() {
                if u.combat != f.boat.combat
                    || u.air.weapon != AirWeapon::Shared
                    || u.is_aircraft()
                    || u.cargo() != 0
                {
                    return Err(bad);
                }
                boats += 1;
            } else if u.is_aircraft() {
                // The single airfield launches in ID order after movement.
                // Lost aircraft and blocked exits can only delay this launch.
                bombers += 1;
                let earliest = u64::from(bombers) * u64::from(f.bomber.ticks);
                if u.combat != f.bomber.combat
                    || u.air.weapon != AirWeapon::None
                    || earliest + u.minimum_flight_ticks() > self.tick
                {
                    return Err(bad);
                }
            } else {
                let air = if u.combat.weapon.is_some() && u.building().is_none() {
                    self.factory_gun(AirWeapon::None)
                } else {
                    AirWeapon::None
                };
                if u.is_outpost() || u.air.weapon != air {
                    return Err(bad);
                }
            }
        }
        // An airframe has one source. A missing paid order can be explained
        // by destruction only if it fits in the lost airfield's queue.
        let account = &self.accounts[1];
        let air = account.production[1];
        let (queued, left) = self
            .ucs7_airfield()
            .and_then(|id| self.unit(id)?.production())
            .unwrap_or_default();
        let cancelled = air
            .paid
            .checked_sub(air.launched)
            .and_then(|n| n.checked_sub(u32::from(queued)))
            .ok_or(bad)?;
        if cancelled > u32::from(production::QUEUE_LIMIT)
            || cancelled != 0 && self.ucs7_airfield().is_some()
            || air.launched < bombers
            || left > f.bomber.ticks
            || u64::from(air.launched) * u64::from(f.bomber.ticks)
                + if queued > 0 {
                    u64::from(f.bomber.ticks - left)
                } else {
                    0
                }
                > self.tick
        {
            return Err(bad);
        }
        // Only one harbor can be operational at a time. Lost yards may
        // cancel at most their remaining queue. A blocked launch has no ETA.
        let yards = self.completed_buildings(UCS, Building::Harbor).ok_or(bad)?;
        let harbor = self.ucs7_harbor().and_then(|id| self.unit(id));
        let (queued, left) = harbor.and_then(Unit::production).unwrap_or_default();
        let cancelled = f
            .orders
            .paid
            .checked_sub(f.orders.launched)
            .and_then(|n| n.checked_sub(u32::from(queued)))
            .ok_or(bad)?;
        let yard_time = u64::from(yards) * u64::from(f.harbor.ticks);
        let ship_time = u64::from(f.orders.launched) * u64::from(f.boat.ticks)
            + if queued == 0 {
                0
            } else {
                u64::from(f.boat.ticks.checked_sub(left).ok_or(bad)?)
            };
        if harbor.is_some_and(|u| self.site_tiles(Building::Harbor, u.pos).is_none())
            || cancelled
                > yards
                    .saturating_sub(u32::from(harbor.is_some()))
                    .saturating_mul(u32::from(production::QUEUE_LIMIT))
            || boats > f.orders.launched
            || f.orders.paid > 0 && yards == 0
            || yard_time + ship_time > self.tick
        {
            return Err(bad);
        }
        let paid = u64::from(air.launched)
            + u64::from(f.orders.launched)
            + u64::from(yards)
            + u64::from(account.production[0].launched)
            + u64::from(
                self.completed_buildings(UCS, Building::Factory)
                    .ok_or(bad)?,
            )
            + u64::from(
                self.completed_buildings(UCS, Building::PowerPlant)
                    .ok_or(bad)?,
            );
        let added = u64::from(self.last_id.checked_sub(builder.get()).ok_or(bad)?);
        let sent = added
            .checked_sub(paid + u64::from(f.first.is_some()) * u64::from(SHIPS))
            .ok_or(bad)?;
        let limit = (u64::from(self.tick >= 327) + self.tick / 12000 + self.tick / 24000) * 18;
        if sent < waves || sent > limit || kit.vehicle.combat == f.bomber.combat {
            return Err(bad);
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{
        objective::{Objective, Ucs7},
        replay::{self, Recorder},
        session::Session,
        turns::{MachineId, OrderSource, Turn},
    };
    use std::io::Write;
    fn at(x: u16, y: u16) -> Pos {
        Pos { x, y }
    }
    #[test]
    fn blast_rounds_down_the_short_axis() {
        let home = at(43, 136);
        assert!(in_blast(home, at(63, 137)));
        assert!(!in_blast(home, at(63, 138)));
        assert!(in_blast(home, at(42, 116)));
        assert!(!in_blast(home, at(41, 116)));
    }

    fn opening() -> Session {
        opening_on(Land::basin(), false)
    }

    fn opening_on(land: Land, pad: bool) -> Session {
        let mut w = World::new(land, 12);
        let r = crate::world::tests::builder_recipe();
        let kit = ConquestKit {
            plant: r.plan(Building::PowerPlant),
            factory: r.plan(Building::Factory),
            builder: r.carrier.combat,
            vehicle: r.vehicle,
            capacity: 500,
            reach: 12,
        };
        let mut bomber = r.vehicle;
        bomber.price = 250;
        bomber.ticks = 3;
        bomber.combat.travel = Travel::Vehicle { straight: 2 };
        bomber.combat.weapon.as_mut().unwrap().delay = 2;
        bomber.combat.sight = 12;
        let mut profiles = [r.vehicle.combat; 7];
        for i in [2, 5] {
            profiles[i].max_hp += 1;
        }
        profiles[6].travel = Travel::Ship {
            shallow: 2,
            deep: 3,
        };
        profiles[6].max_hp = 25;
        for (owner, x) in [(LC, 12), (ED, 13)] {
            let id = w.ucs7_outpost(owner, at(x, 11), Footprint::SINGLE).unwrap();
            w.set_initial_profile(id, kit.plant.combat, 100).unwrap();
        }
        for x in 1..=8 {
            let kind = match x {
                1..=4 => Building::PowerPlant,
                5..=7 => Building::Factory,
                _ => Building::Base,
            };
            w.ucs7_facility(at(x, 8), kind, kit.plant.combat, Footprint::SINGLE)
                .unwrap();
        }
        if pad {
            let id = w.ucs7_outpost(UCS, PAD, Footprint::SINGLE).unwrap();
            w.set_initial_profile(id, kit.plant.combat, 100).unwrap();
        }
        // The eastern shore mirrors the single water exit at (12, 21)
        // and stays outside both the blast radius and the hostile fleet.
        let b = w.spawn(UCS, at(52, 20)).unwrap();
        w.set_initial_profile(b, kit.builder, 100).unwrap();
        let mut points = [at(32, 44); 8];
        points[1] = at(51, 52);
        points[2] = at(50, 50);
        points[7] = at(15, 24);
        Session::start_ucs7(
            w,
            kit,
            bomber,
            (
                kit.factory,
                Product {
                    combat: profiles[6],
                    ticks: 7, // Cross a five-tick turn boundary before launch.
                    ..kit.vehicle
                },
            ),
            profiles,
            points,
            [at(4, 8), points[2], points[1]],
        )
        .unwrap()
    }
    fn goal(g: &Session) -> Ucs7 {
        let Objective::Ucs7(m) = g.objective() else {
            panic!("UCS7 expected")
        };
        m
    }
    fn checkpoint(g: &Session) -> Session {
        let save = g.save();
        let r = Session::restore(g.world().land().clone(), &save).unwrap();
        assert!(r.save() == save);
        r
    }

    #[test]
    fn paid_bomber_cannot_take_off_before_its_launch() {
        let mut w = opening().world().clone();
        let field = w.ucs7_airfield().unwrap();
        for _ in 0..2 {
            w.issue(UCS, Command::Produce { unit: field }).unwrap();
        }
        for _ in 0..2 * w.vehicle_ticks(field) {
            w.step().unwrap();
        }
        let planes: Vec<_> = w
            .units()
            .filter(|u| u.is_aircraft())
            .map(Unit::id)
            .collect();
        assert_eq!(planes.len(), 2);
        let unit = planes[1];
        let restore = |w: &World| World::restore(w.land().clone(), &w.snapshot());
        let mut launched = restore(&w).unwrap();
        w.issue(
            UCS,
            Command::Move {
                unit,
                to: at(15, 24),
            },
        )
        .unwrap();
        w.step().unwrap();
        assert!(w.unit(unit).unwrap().airborne());
        let rising = restore(&w).unwrap();
        // Copy the next tick's legal takeoff into the launch tick.
        launched.units.get_mut(&unit).unwrap().flight = rising.units[&unit].flight;
        launched.refresh_vision();
        assert!(launched.valid_flight(&launched.units[&unit]));
        assert!(restore(&launched).is_err());
    }

    #[test]
    fn deployment_binds_fleet_profile_and_blast_origin() {
        let game = opening();
        let initial = game.world();
        let check = |w: &World| {
            let restored = World::restore(w.land().clone(), &w.snapshot()).unwrap();
            assert!(!restored.matches_air_roster(initial));
        };
        let mut w = initial.clone();
        w.fleet.as_mut().unwrap().profiles[6]
            .weapon
            .as_mut()
            .unwrap()
            .damage += 1;
        check(&w);
        let mut w = initial.clone();
        w.fleet.as_mut().unwrap().starts[0] = at(32, 32);
        check(&w);
        let mut w = initial.clone();
        let field = w.ucs7_airfield().unwrap();
        w.units.get_mut(&field).unwrap().pos = at(9, 8);
        w.refresh_vision();
        check(&w);
        let mut w = initial.clone();
        w.step().unwrap();
        w.units.remove(&field);
        w.refresh_vision();
        let after_loss = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert!(after_loss.matches_air_roster(initial));
    }

    #[test]
    fn harbor_requires_power_and_an_open_water_exit() {
        let mut w = opening().world().clone();
        let restore = |w: &World| World::restore(w.land().clone(), &w.snapshot());
        let builder = w.constructor_id.unwrap();
        w.units.get_mut(&builder).unwrap().pos = at(10, 20);
        w.refresh_vision();
        let build = |building, at| Command::Construct {
            unit: builder,
            building,
            at,
        };
        assert_eq!(
            w.issue(UCS, build(Building::Harbor, at(9, 20))),
            Err(Error::Blocked)
        );
        w.issue(UCS, build(Building::Harbor, at(11, 20))).unwrap();
        w.step().unwrap();
        w = restore(&w).unwrap();
        while w.ucs7_harbor().is_none() && w.tick() < 4 {
            w.step().unwrap();
        }
        let yard = w.ucs7_harbor().unwrap();
        let produce = Command::Produce { unit: yard };
        assert_eq!(w.issue(UCS, produce), Err(Error::NoPower));
        w.issue(UCS, build(Building::PowerPlant, at(9, 20)))
            .unwrap();
        for _ in 0..2 {
            w.step().unwrap();
        }
        assert!(w.powered(yard));
        for _ in 0..2 {
            w.issue(UCS, produce).unwrap();
        }
        let paid = w.credits(UCS);
        assert_eq!(paid, 5000 - 100 - 100 - 2 * 1050);
        for _ in 0..w.vehicle_ticks(yard) {
            w.step().unwrap();
        }
        let boat = w.unit_at(at(12, 21)).unwrap();
        assert!(boat.is_ship() && boat.anti_air_damage().is_some());
        let first = boat.id();
        w = restore(&w).unwrap();
        for _ in 0..=w.vehicle_ticks(yard) {
            w.step().unwrap();
        }
        assert_eq!(w.unit(yard).unwrap().production(), Some((1, 0)));
        w = restore(&w).unwrap();
        let mut forged = w.clone();
        forged.fleet.as_mut().unwrap().orders.launched += 1;
        assert!(restore(&forged).is_err());
        let mut forged = w.clone();
        forged.fleet.as_mut().unwrap().boat.combat.travel = Travel::Instant;
        assert!(restore(&forged).is_err());
        let mut lost = w.clone();
        lost.units.remove(&yard);
        lost.refresh_vision();
        assert_eq!(restore(&lost).unwrap().credits(UCS), paid);
        w.issue(
            UCS,
            Command::Move {
                unit: first,
                to: at(15, 24),
            },
        )
        .unwrap();
        for _ in 0..10 {
            w.step().unwrap();
        }
        assert_eq!(w.units().filter(|u| u.is_ship()).count(), 2);
        assert_eq!(w.unit(yard).unwrap().production(), Some((0, 0)));
        assert_eq!(restore(&w).unwrap().credits(UCS), paid);
    }
    #[test]
    fn fleet_ai_engages_visible_aircraft() {
        let mut game = opening();
        game.advance(Turn {
            number: game.next_turn(),
            orders: vec![],
        })
        .unwrap();
        let m = goal(&game);
        assert!(m.may_order(ED));
        let mut w = game.world().clone();
        w.send_ucs7_fleet();
        let field = w.ucs7_airfield().unwrap();
        w.issue(UCS, Command::Produce { unit: field }).unwrap();
        for _ in 0..w.vehicle_ticks(field) {
            w.step().unwrap();
        }
        let plane = w.units().find(|u| u.is_aircraft()).unwrap().id();
        w.issue(
            UCS,
            Command::Move {
                unit: plane,
                to: at(15, 24),
            },
        )
        .unwrap();
        for _ in 0..200 {
            w.step().unwrap();
            if w.unit(plane).unwrap().airborne() && crate::skirmish::ucs7_orders(&w,ED,m).into_iter().any(|cmd|{
                matches!(cmd,Command::Attack{unit,target} if target==plane && w.unit(unit).unwrap().is_ship())
            }) { return; }
        }
        panic!("expected ships to engage an airborne bomber");
    }

    #[test]
    fn shipment_needs_the_original_pad() {
        assert!(opening().with_ucs7_cargo(1).is_err());
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ucs7_cargo() -> std::io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = crate::archive::Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_ucsmission7")?;
        let original = Session::ucs7(land, &mission, &data.parameters()?, &data, 12)?;
        let pad = original.world().ucs7_pad().unwrap();
        assert_eq!(pad.get(), 200);
        assert_eq!(original.world().unit(pad).unwrap().pos(), at(32, 125));
        for n in [0, 5001, u32::MAX] {
            assert!(original.fork().with_ucs7_cargo(n).is_err());
        }
        assert!(original.fork().with_ed4_cargo(1).is_err());
        let mut g = original.with_ucs7_cargo(5000)?.with_fog()?;
        assert!(checkpoint(&g).with_ucs7_cargo(1).is_err());
        while g.world().tick() < 75 {
            g.advance(Turn {
                number: g.next_turn(),
                orders: Vec::new(),
            })?;
            let w = g.world();
            let pending = if w.tick() < 60 { 5000 } else { 0 };
            assert_eq!((w.ucs7_cargo(), w.ucs7_in_transit()), (5000, pending));
            assert_eq!(w.credits(UCS), 10_000 - pending);
            if w.tick() == 55 {
                check_blocked_delivery(w, pad);
            }
            if matches!(w.tick(), 55 | 60) {
                g = checkpoint(&g);
            }
        }
        assert!(g.with_ucs7_cargo(1).is_err());
        Ok(())
    }

    fn check_blocked_delivery(w: &World, pad: UnitId) {
        let restore = |w: &World| World::restore(w.land().clone(), &w.snapshot());
        let mut blocked = w.clone();
        let vehicles: Vec<_> = w
            .units()
            .filter(|u| u.player == UCS && u.building().is_none() && !u.is_builder())
            .map(Unit::id)
            .collect();
        let exits = production::exits(w.unit(pad).unwrap().footprint(), PAD);
        for (at, &id) in exits.zip(&vehicles) {
            blocked.units.get_mut(&id).unwrap().pos = at;
        }
        blocked.refresh_vision();
        for _ in 0..5 {
            blocked.step().unwrap();
        }
        assert_eq!(blocked.ucs7_in_transit(), 5000);
        let mut lost = restore(&blocked).unwrap();
        lost.units.remove(&pad);
        let mut forged = blocked.clone();
        forged.credits[1] += 5000;
        assert!(restore(&forged).is_err());
        forged
            .fleet
            .as_mut()
            .unwrap()
            .cargo
            .as_mut()
            .unwrap()
            .receipt = 60;
        assert!(restore(&forged).is_err());
        for world in [&mut blocked, &mut lost] {
            world.units.remove(&vehicles[0]);
            world.step().unwrap();
            *world = restore(world).unwrap();
        }
        assert_eq!(blocked.credits(UCS), 10_000);
        assert_eq!(blocked.ucs7_in_transit(), 0);
        assert!(lost.ucs7_pad().is_none());
        assert_eq!(lost.credits(UCS), 5000);
        assert_eq!(lost.ucs7_in_transit(), 5000);
    }

    #[test]
    fn simultaneous_clear_keeps_the_second_notification() {
        let game = opening();
        let mut w = game.world().clone();
        let mut obj = game.objective();
        for t in 1..=453 {
            let before = obj.before_battle(&mut w);
            w.step().unwrap();
            if t == 350 {
                w.units.retain(|_, u| u.player == UCS || !u.is_outpost());
                w.fleet.as_mut().unwrap().losses.1 = true;
            }
            obj.after_battle(&w, before);
            if t == 390 {
                let Objective::Ucs7(m) = obj else { panic!() };
                assert_eq!(m.goals(), [0, 1, 0]);
                obj = Objective::decode(&obj.encode(), &w).unwrap();
            }
        }
        assert_eq!(w.units().filter(|u| u.is_ship()).count(), 30);
        let saved = w.snapshot();
        assert!(World::restore(w.land().clone(), &saved).unwrap().snapshot() == saved);
        let mut bad = w;
        bad.fleet.as_mut().unwrap().first = None;
        assert!(World::restore(bad.land().clone(), &bad.snapshot()).is_err());
    }

    fn battle(backup: bool) {
        let mut game = checkpoint(&opening());
        let land = game.world().land().clone();
        let mut tape = Recorder::start(Vec::new(), &game).unwrap();
        let mut source = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
        let mut trace = Vec::new();
        let mut mid = Vec::new();
        let mut blast = None;
        while !game.finished() {
            let w = game.world();
            let t = w.tick();
            assert!(t < 2000, "{t} {:?}", goal(&game));
            let mut orders = Vec::new();
            if t == 330 {
                let airfield = w.ucs7_airfield().unwrap();
                assert!(w.powered(airfield));
                orders.push(source.issue(Command::Produce { unit: airfield }).unwrap());
                if backup {
                    orders.push(
                        source
                            .issue(Command::Construct {
                                unit: w.constructor_id.unwrap(),
                                building: Building::PowerPlant,
                                at: at(53, 20),
                            })
                            .unwrap(),
                    );
                }
            } else if backup && t == 335 {
                orders.push(
                    source
                        .issue(Command::Construct {
                            unit: w.constructor_id.unwrap(),
                            building: Building::Harbor,
                            at: at(51, 20),
                        })
                        .unwrap(),
                );
            }
            let first_fleet_turn = w.ucs7_fleet_sent() && mid.is_empty();
            if backup && first_fleet_turn {
                let unit = w.ucs7_harbor().unwrap();
                assert!(w.powered(unit));
                assert_eq!(w.credits(UCS), 5000 - 250 - 2 * 100);
                orders.push(source.issue(Command::Produce { unit }).unwrap());
            }
            if let Some(plane) = w.units().find(|u| u.is_aircraft())
                && plane.command().is_none()
                && let Some(target) = w
                    .units()
                    .find(|u| u.player != UCS && (u.is_ship() || u.is_outpost()))
            {
                orders.push(
                    source
                        .issue(Command::Attack {
                            unit: plane.id,
                            target: target.id,
                        })
                        .unwrap(),
                );
            }
            let turn = Turn {
                number: game.next_turn(),
                orders,
            };
            let ticks = game.advance(turn.clone()).unwrap();
            tape.record(&turn, &ticks).unwrap();
            trace.extend(ticks);
            if first_fleet_turn {
                mid = game.save();
                game = checkpoint(&game);
            }
            if backup && !mid.is_empty() {
                let w = game.world();
                let yard = w.unit(w.ucs7_harbor().unwrap()).unwrap();
                assert_eq!(w.credits(UCS), 3500);
                if first_fleet_turn {
                    assert_eq!(yard.production(), Some((1, 2)));
                    assert!(w.unit_at(at(50, 21)).is_none());
                } else {
                    assert_eq!(yard.production(), Some((0, 0)));
                    let boat = w.unit_at(at(50, 21)).unwrap();
                    assert_eq!(boat.player, UCS);
                    assert!(boat.is_ship() && boat.shared_anti_air());
                    assert_eq!(w.ucs7_arrival(boat), None);
                }
            }
            if game.world().ucs7_airfield().is_none() && blast.is_none() {
                blast = Some(game.world().tick());
                game = checkpoint(&game);
            }
            if matches!(t, 330 | 335 | 345 | 410) {
                game = checkpoint(&game);
            }
        }
        assert!(blast.is_some() && !mid.is_empty());
        assert_eq!(goal(&game).goals(), [1; 3]);
        assert_eq!(goal(&game).outcome(), Some(backup));
        let saved = checkpoint(&game).save();
        let recording = tape.finish().unwrap();
        let mut replayed = Vec::new();
        let end = replay::play(land, &recording[..], |tick| replayed.push(tick)).unwrap();
        assert_eq!(replayed, trace);
        assert!(end.save() == saved);
        if backup && let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
            let mut log = Vec::new();
            for tick in trace {
                writeln!(log, "{tick}").unwrap()
            }
            for (name, bytes) in [
                ("blockade.rec", recording),
                ("blockade.txt", log),
                ("blockade-mid.save", mid),
                ("blockade.save", saved),
            ] {
                std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                    .unwrap()
                    .write_all(&bytes)
                    .unwrap()
            }
        }
    }
    #[test]
    fn airlift_interchange() {
        let game = opening_on(Land::airlift(), true)
            .with_ucs7_cargo(4317)
            .unwrap();
        let before = game.world().credits(UCS);
        let end = crate::interchange::mission(game, "airlift", 55);
        assert_eq!(end.world().credits(UCS), before + 4317);
        assert_eq!(end.world().ucs7_in_transit(), 0);
    }

    #[test]
    fn blockade_interchange() {
        battle(true)
    }
    #[test]
    fn clearing_the_fleet_still_requires_a_surviving_building() {
        battle(false)
    }
}
