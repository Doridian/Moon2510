//! LS_ED_M07. The human starts alone, with 86 map objects followed by
//! three formations of 15. The hostile sides arrive on separate timers.
//! Remember each contiguous allocation because the two UCS designs have
//! identical main guns and a lost vehicle must never change another's slot.
use super::*;
const HUMAN: Player = Player(1);
const ED: Player = Player(0);
const UCS: Player = Player(2);
pub(super) const BUILDER: u32 = 86;
pub(super) const INITIAL: u32 = BUILDER + 45;
const SUPPLIED: [u32; 5] = [24, 25, 4, 7, 4];
const DATES: [u64; 19] = [
    366, 6878, 12878, 18878, 24878, 30878, 36000, 36878, 42000, 42878, 48000, 48878, 54000, 54878,
    60000, 60878, 66000, 66878, 72000,
];

pub(super) fn supplied(kind: Building) -> u32 {
    SUPPLIED[kind as usize]
}

#[derive(Debug, Clone, Copy)]
struct Wave {
    after: u32,
    count: u8,
}
impl Wave {
    fn index(self, id: UnitId) -> Option<usize> {
        let i = id.get().checked_sub(self.after)?.checked_sub(1)?;
        (i < u32::from(self.count)).then_some(i as usize)
    }
}

#[derive(Debug, Clone)]
pub(super) struct Dam {
    points: [Pos; 22],
    profiles: [Combat; 5],
    pub(super) aa: Weapon,
    carriers: [UnitId; 6],
    sites: BTreeMap<UnitId, (Building, Footprint)>,
    targets: [UnitId; 5],
    waves: Vec<Wave>,
}

impl Dam {
    pub(super) fn shape(&self, id: UnitId) -> Option<Footprint> {
        self.sites.get(&id).map(|s| s.1)
    }
    pub(super) fn free_unit(&self, id: UnitId) -> bool {
        id.get() <= INITIAL && id.get() != BUILDER && !self.sites.contains_key(&id)
    }
    fn arrival(&self, id: UnitId) -> Option<usize> {
        if id.get() <= INITIAL {
            return None;
        }
        self.waves.iter().enumerate().find_map(|(j, w)| {
            let i = w.index(id)?;
            Some(if j == 0 {
                usize::from(i >= 20)
            } else if j >= 6 && j % 2 == 0 {
                3 + i % 2
            } else {
                1 + i % 2
            })
        })
    }
}

impl World {
    pub fn ed7(&self) -> bool {
        self.scenario == Scenario::Ed7
    }
    pub(crate) fn set_ed7(
        &mut self,
        recipe: Recipe,
        points: [Pos; 22],
        profiles: [Combat; 5],
        aa: Weapon,
        carriers: [UnitId; 6],
        support: [UnitId; 3],
    ) -> Result<(), Error> {
        if self.tick != 0
            || self.scenario != Scenario::Skirmish
            || self.recipe.is_some()
            || self.participants != 2
            || self.last_id != INITIAL
        {
            return Err(Error::InvalidProfile);
        }
        let builder = UnitId::new(BUILDER).expect("builder id");
        self.enable_constructor(recipe, builder)?;
        let mut sites = BTreeMap::new();
        for u in self.units.values_mut() {
            if carriers.contains(&u.id) {
                let Role::Vehicle { kind, .. } = &mut u.role else {
                    return Err(Error::InvalidProfile);
                };
                *kind = VehicleKind::Carrier;
            } else if !u.is_outpost()
                && let Some(k) = u.building()
            {
                sites.insert(u.id, (k, u.footprint()));
            }
        }
        let mut targets = [builder; 5];
        for (id, &point) in targets.iter_mut().zip(&points[7..12]) {
            *id = self.unit_at(point).ok_or(Error::InvalidProfile)?.id;
        }
        let profile = self.unit(support[1]).ok_or(Error::InvalidProfile)?.combat;
        self.supply = Some(supply::Supply::ed7(support, supply::Workshop::new(profile)));
        self.scenario = Scenario::Ed7;
        self.participants = 7;
        self.dam = Some(Dam {
            points,
            profiles,
            aa,
            carriers,
            sites,
            targets,
            waves: Vec::new(),
        });
        self.credits[2] = 0;
        self.finish_ed_setup()
    }
    // Surviving units alone cannot identify the next wave. Markers and
    // profiles also control scripted arrivals after a host change.
    pub(super) fn matches_ed7_deployment(&self, opening: &World) -> bool {
        let (Some(saved), Some(initial)) = (&self.dam, &opening.dam) else {
            return false;
        };
        saved.points == initial.points
            && saved.profiles == initial.profiles
            && saved.aa == initial.aa
            && saved.carriers == initial.carriers
            && saved.sites == initial.sites
            && saved.targets == initial.targets
            && self
                .units
                .range(..=UnitId::new(BUILDER).expect("ED7 builder"))
                .all(|(&id, u)| {
                    opening.unit(id).is_some_and(|placed| {
                        u.combat == placed.combat
                            && u.is_outpost() == placed.is_outpost()
                            && u.building() == placed.building()
                            && (u.building().is_none()
                                || (u.pos == placed.pos && u.footprint() == placed.footprint()))
                    })
                })
    }

    pub fn ed7_point(&self, i: usize) -> Option<Pos> {
        let j = match i {
            0..=13 => i,
            20..=27 => i - 6,
            _ => return None,
        };
        Some(self.dam.as_ref()?.points[j])
    }
    pub fn ed7_arrival(&self, u: &Unit) -> Option<usize> {
        self.dam.as_ref()?.arrival(u.id)
    }
    pub fn ed7_armed(&self) -> u32 {
        self.armed_count(HUMAN) as u32
    }
    pub(super) fn ed7_deployed(&self) -> u16 {
        let d = self.dam.as_ref().expect("ED7");
        2 | u16::from(d.waves.iter().any(|w| w.count > 0))
            | if d.waves.iter().skip(6).step_by(2).any(|w| w.count > 0) {
                4
            } else {
                0
            }
    }
    pub(super) fn ed7_can_rally(&self, u: &Unit, to: Pos) -> bool {
        let Some(d) = &self.dam else { return false };
        self.ed7_arrival(u).is_some()
            && (d.points[14..].contains(&to)
                || u.id.get() <= INITIAL + 30 && d.points[6..12].contains(&to))
    }
    pub(super) fn ed7_equip(&mut self, id: UnitId) {
        let aa = self.dam.as_ref().expect("ED7").aa;
        let unit = self.units.get_mut(&id).expect("new tank");
        unit.air.weapon = AirWeapon::Separate(aa);
        unit.air.rounds = aa.magazine.map_or(0, |m| m.capacity);
    }
}

impl World {
    fn ed7_spawn(&mut self, at: Pos, slot: usize) -> Option<UnitId> {
        self.require_spare_id().ok()?;
        let side = if slot >= 3 { UCS } else { ED };
        let vehicle = self.place_vehicle(side, at, false).ok()?;
        self.apply_profile(vehicle, self.dam.as_ref()?.profiles[slot]);
        if slot == 0 {
            self.ed7_equip(vehicle);
        }
        if slot == 2 {
            let u = self.units.get_mut(&vehicle)?;
            u.flight = Some(Flight::new(true));
            u.air.weapon = AirWeapon::Shared;
        }
        Some(vehicle)
    }

    fn ed7_record(&mut self, after: u32) {
        let d = self.dam.as_mut().expect("ED7");
        d.waves.push(Wave {
            after,
            count: (self.last_id - after) as u8,
        });
        self.refresh_vision();
    }
    /// ECO records a movement waypoint, then five factory attacks.
    /// The briefing locks all player commands through the deployment.
    pub(crate) fn ed7_intro(&mut self) {
        let d = self.dam.as_ref().expect("ED7");
        let after = self.last_id;
        let entry = d.points[5];
        let to = d.points[6];
        for i in 0..30 {
            let Some(id) = self.ed7_spawn(intro_position(entry, i), usize::from(i >= 20)) else {
                break;
            };
            let u = self.units.get_mut(&id).expect("arrival");
            if let Role::Vehicle { order, .. } = &mut u.role {
                *order = Order::Rally(to);
            }
        }
        self.ed7_record(after);
    }
    // A scripted target may be outside current vision. Approach its known
    // position under fog until the building is visible to the attackers.
    pub(crate) fn ed7_route(&mut self) {
        let d = self.dam.as_ref().expect("ED7");
        let Some(i) = d.targets.iter().position(|&id| self.unit(id).is_some()) else {
            return;
        };
        let id = d.targets[i];
        let at = d.points[7 + i];
        let attack = self.visible_unit(ED, &self.units[&id]);
        for u in self.units.values_mut().filter(|u| u.player == ED) {
            if let Role::Vehicle { order, .. } = &mut u.role
                && (*order == Order::Idle || *order == Order::Rally(at) && attack)
            {
                *order = if attack {
                    Order::Attack(id)
                } else {
                    Order::Rally(at)
                };
            }
        }
    }

    fn ed7_rally(&mut self, side: Player, to: Pos) {
        for u in self.units.values_mut().filter(|u| u.player == side) {
            if let Role::Vehicle { order, .. } = &mut u.role {
                *order = Order::Rally(to);
                u.check = None;
            }
        }
    }
    pub(crate) fn ed7_wave(&mut self, ucs: bool, split: bool) {
        let i = usize::from(self.draw_random() % 8);
        let d = self.dam.as_ref().expect("ED7");
        let to = d.points[14 + i];
        let m = self.ed7_armed().max(4) + 2;
        let pairs = (if split { m / 2 } else { m }).min(if ucs { 20 } else { 40 }) / 2;
        let after = self.last_id;
        let entry = d.points[if ucs { 13 } else { 5 }];
        for (j, at) in self
            .shore_tiles(entry, pairs as usize * 2)
            .into_iter()
            .enumerate()
        {
            if self
                .ed7_spawn(at, if ucs { 3 + j % 2 } else { 1 + j % 2 })
                .is_none()
            {
                break;
            }
        }
        self.ed7_record(after);
        self.ed7_rally(if ucs { UCS } else { ED }, to);
    }
    pub(crate) fn ed7_cleanup(&mut self) {
        let i = usize::from(self.draw_random() % 8);
        let to = self.dam.as_ref().expect("ED7").points[14 + i];
        self.ed7_rally(ED, to);
        self.ed7_rally(UCS, to);
    }
}

fn intro_position(entry: Pos, i: u16) -> Pos {
    let (dx, dy) = if i < 20 { (i / 2, i % 2) } else { (i - 20, 2) };
    Pos {
        x: entry.x.saturating_add(dx),
        y: entry.y.saturating_add(dy),
    }
}

impl World {
    pub(super) fn write_ed7(&self, b: &mut Vec<u8>) {
        let d = self.dam.as_ref().expect("ED7");
        for pt in d.points {
            b.extend(pt.x.to_le_bytes());
            b.extend(pt.y.to_le_bytes());
        }
        for c in d.profiles {
            snapshot::write_combat(b, c);
        }
        b.push(
            (u8::from(d.aa.magazine.is_some()) << 2) | (u8::from(d.aa.burst_hold.is_some()) << 4),
        );
        snapshot::write_weapon(b, d.aa);
        for id in d.carriers.into_iter().chain(d.targets) {
            b.extend(id.get().to_le_bytes())
        }
        for (&id, &(k, shape)) in &d.sites {
            b.extend(id.get().to_le_bytes());
            b.push(k as u8);
            b.extend(shape.raw().to_le_bytes());
        }
        b.push(d.waves.len() as u8);
        for wave in &d.waves {
            b.extend(wave.after.to_le_bytes());
            b.push(wave.count);
        }
        self.supply.as_ref().expect("ED7 supply").write(b);
    }
    pub(super) fn read_ed7(&mut self, input: &mut snapshot::Reader<'_>) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let mut points = [Pos { x: 0, y: 0 }; 22];
        for p in &mut points {
            *p = input.pos()?;
        }
        let mut profiles = [Combat::STOCK; 5];
        for c in &mut profiles {
            *c = input.combat()?;
        }
        let [flags] = input.take()?;
        if flags & !(4 | 16) != 0 {
            return Err(bad);
        }
        let aa = input.weapon(flags)?;
        let mut carriers = [input.id()?; 6];
        for id in &mut carriers[1..] {
            *id = input.id()?;
        }
        let mut targets = [input.id()?; 5];
        for id in &mut targets[1..] {
            *id = input.id()?;
        }
        let mut sites = BTreeMap::new();
        for _ in 0..SUPPLIED.iter().sum::<u32>() {
            let id = input.id()?;
            let [tag] = input.take()?;
            let k = *Building::ALL.get(usize::from(tag)).ok_or(bad)?;
            let shape = Footprint::decode(u32::from_le_bytes(input.take()?)).map_err(|_| bad)?;
            if sites.last_key_value().is_some_and(|(&prev, _)| prev >= id) {
                return Err(bad);
            }
            sites.insert(id, (k, shape));
        }
        let [count] = input.take()?;
        if usize::from(count) > DATES.len() {
            return Err(bad);
        }
        let mut waves = vec![];
        for _ in 0..count {
            let after = u32::from_le_bytes(input.take()?);
            let [count] = input.take()?;
            waves.push(Wave { after, count });
        }
        self.supply = Some(supply::Supply::read(
            input,
            self.units.len(),
            Scenario::Ed7,
        )?);
        self.constructor_id = UnitId::new(BUILDER);
        self.dam = Some(Dam {
            points,
            profiles,
            aa,
            carriers,
            sites,
            targets,
            waves,
        });
        Ok(())
    }
    pub(super) fn validate_ed7(&self) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let d = self.dam.as_ref().ok_or(bad)?;
        if self.participants != 7
            || self.last_id < INITIAL
            || self.constructor_id != UnitId::new(BUILDER)
            || self.tick == 0 && (self.last_id != INITIAL || self.lost_units() != 0)
            || !d.carriers.windows(2).all(|pair| pair[0] < pair[1])
            || !d
                .profiles
                .iter()
                .all(|c| c.valid(false) && c.weapon.is_some())
            || !matches!(d.profiles[2].travel, Travel::Vehicle { .. })
            || !(Combat {
                weapon: Some(d.aa),
                ..Combat::STOCK
            })
            .valid(false)
            || !d.points.iter().all(|&at| self.standable(at))
            || d.targets.into_iter().collect::<BTreeSet<_>>().len() != 5
            || d.targets.into_iter().enumerate().any(|(i, id)| {
                d.sites.get(&id).is_none_or(|s| s.0 != Building::Factory)
                    || self.unit(id).is_some_and(|u| !u.occupies(d.points[7 + i]))
            })
            || (0..30).any(|i| {
                let at = intro_position(d.points[5], i);
                !self.standable(at) || self.tick < 366 && self.unit_at(at).is_some()
            })
        {
            return Err(bad);
        }
        for id in d.carriers {
            if id.get() >= BUILDER
                || d.sites.contains_key(&id)
                || self.unit(id).is_some_and(|u| {
                    u.player != HUMAN || !u.is_carrier() || u.combat.weapon.is_some()
                })
            {
                return Err(bad);
            }
        }
        let mut supplied = [0; 5];
        for (&id, &(k, s)) in &d.sites {
            supplied[k as usize] += 1;
            if id.get() >= BUILDER
                || self.unit(id).is_some_and(|u| {
                    u.player != HUMAN
                        || u.is_outpost()
                        || u.building() != Some(k)
                        || u.footprint() != s
                })
            {
                return Err(bad);
            }
        }
        if supplied != SUPPLIED {
            return Err(bad);
        }
        self.supply.as_ref().ok_or(bad)?.validate(self)?;
        self.check_ed7_waves(d)?;
        let mut static_sites = 0;
        let mut transports = 0;
        let mut workers = 0;
        for u in self.units() {
            let id = u.id.get();
            if id <= INITIAL && u.player != HUMAN {
                return Err(bad);
            }
            let mut air = AirWeapon::None;
            if let Some(i) = d.arrival(u.id) {
                if u.player != if i < 3 { ED } else { UCS }
                    || u.combat != d.profiles[i]
                    || !matches!(
                        u.role,
                        Role::Vehicle {
                            kind: VehicleKind::Profiled,
                            cargo: 0,
                            ..
                        }
                    )
                    || u.is_aircraft() != (i == 2)
                {
                    return Err(bad);
                }
                air = match i {
                    0 => AirWeapon::Separate(d.aa),
                    2 => AirWeapon::Shared,
                    _ => AirWeapon::None,
                };
            } else if u.player != HUMAN {
                return Err(bad);
            } else if id < BUILDER && d.free_unit(u.id) && !d.carriers.contains(&u.id) {
                match u.role {
                    Role::Outpost { dormant: false, .. } => static_sites += 1,
                    Role::Vehicle {
                        kind: VehicleKind::Profiled,
                        cargo: 0,
                        ..
                    } if u.combat.weapon.is_none() => {
                        if u.is_aircraft() {
                            transports += 1
                        } else {
                            workers += 1
                        }
                    }
                    _ => return Err(bad),
                }
            } else if id > BUILDER && id <= INITIAL || id > INITIAL && u.weapon_damage().is_some() {
                if u.is_aircraft()
                    || u.combat.weapon.is_none()
                    || !matches!(
                        u.role,
                        Role::Vehicle {
                            kind: VehicleKind::Profiled,
                            cargo: 0,
                            ..
                        }
                    )
                {
                    return Err(bad);
                }
                // The 45 scripted defenders always retain their launchers.
                air = if id <= INITIAL {
                    AirWeapon::Separate(d.aa)
                } else {
                    self.factory_gun(AirWeapon::Separate(d.aa))
                };
            }
            if u.air.weapon != air {
                return Err(bad);
            }
        }
        if static_sites > 11 || transports > 2 || workers > 2 {
            return Err(bad);
        }
        Ok(())
    }

    fn check_ed7_waves(&self, d: &Dam) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let mut issued = INITIAL;
        // Paid launches consume IDs even if their aircraft or vehicles are
        // lost before the next scripted arrival.
        let mut total = u64::from(INITIAL) + self.ed_paid_completions()?;
        for (i, w) in d.waves.iter().enumerate() {
            let ucs = i >= 6 && i % 2 == 0;
            if DATES[i] > self.tick
                || w.after < issued
                || w.count > if ucs { 20 } else { 40 }
                || i == 0 && (w.count != 30 || w.after != INITIAL)
            {
                return Err(bad);
            }
            issued = w.after.checked_add(u32::from(w.count)).ok_or(bad)?;
            total += u64::from(w.count);
        }
        if total != u64::from(self.last_id) || issued > self.last_id {
            return Err(bad);
        }
        Ok(())
    }

    pub(crate) fn ed7_dates_match(&self, t: u32) -> bool {
        self.dam
            .as_ref()
            .is_some_and(|d| d.waves.len() == DATES.partition_point(|&date| date <= u64::from(t)))
    }
}

#[cfg(test)]
mod mine_tests;
#[cfg(test)]
pub(super) mod tests {
    use super::*;
    use crate::{
        objective::Objective,
        replay::{self, Recorder},
        session::Session,
        turns::{Host, MachineId, OrderSource},
    };
    use std::io::Write;

    pub(in crate::world) fn start() -> Session {
        start_on(Land::flat(32, 32).unwrap(), 500)
    }

    pub(super) fn start_on(land: Land, capacity: u16) -> Session {
        start_with(land, capacity, |_| {}).unwrap()
    }

    fn start_with(
        land: Land,
        capacity: u16,
        prepare: impl FnOnce(&mut World),
    ) -> std::io::Result<Session> {
        let mut w = World::new(land, 33);
        let mut recipe = crate::world::tests::builder_recipe();
        recipe.capacity = capacity;
        recipe.reach = 32;
        let mut points = [Pos { x: 17, y: 13 }; 22];
        points[5] = Pos { x: 15, y: 24 };
        points[6] = Pos { x: 18, y: 18 };
        points[13] = Pos { x: 25, y: 14 };
        for i in 0..5 {
            points[7 + i] = Pos {
                x: 20 + i as u16,
                y: 2,
            };
        }
        for kind in Building::ALL {
            for i in 0..supplied(kind) {
                w.ed6_facility(
                    Pos {
                        x: 1 + i as u16,
                        y: kind as u16 + 1,
                    },
                    kind,
                    recipe.plan(kind).combat,
                    Footprint::SINGLE,
                )
                .unwrap();
            }
        }
        for x in 1..=11 {
            w.hostile_outpost(HUMAN, Pos { x, y: 6 }, false, Footprint::SINGLE)
                .unwrap();
        }
        let mut spawn = |x| {
            w.spawn_profile(HUMAN, Pos { x, y: 7 }, recipe.carrier.combat, 100)
                .unwrap()
        };
        let carriers = [1, 2, 3, 4, 5, 6].map(&mut spawn);
        for x in 7..=11 {
            spawn(x);
        }
        let flight = Combat {
            travel: Travel::Vehicle { straight: 2 },
            ..Combat::STOCK
        };
        for n in 82..=83 {
            let id = UnitId::new(n).unwrap();
            w.set_initial_profile(id, flight, 100).unwrap();
            w.configure_aviation(id, Some(true), AirWeapon::None)
                .unwrap();
        }
        let aa = Weapon::test_gun();
        for i in 0..45 {
            let pos = Pos {
                x: 1 + i % 15,
                y: 10 + i / 15,
            };
            let id = w
                .spawn_profile(HUMAN, pos, recipe.vehicle.combat, 100)
                .unwrap();
            w.configure_aviation(id, None, AirWeapon::Separate(aa))
                .unwrap();
        }
        let profiles = [Combat {
            weapon: Some(Weapon {
                damage: 1,
                range: 4.into(),
                ..aa
            }),
            ..flight
        }; 5];
        prepare(&mut w);
        Session::start_ed7(
            w,
            recipe,
            points,
            profiles,
            aa,
            carriers,
            [65, 82, 83].map(|n| UnitId::new(n).unwrap()),
        )?
        .with_fog()
    }

    #[test]
    fn conversion_rejects_a_skirmish_harvest_on_a_defender() {
        let at = Pos { x: 1, y: 10 };
        let land = Land::flat(32, 32).unwrap().with_deposit(at.x, at.y, 8);
        let result = start_with(land, 500, |w| {
            let unit = w.unit_at(at).unwrap().id();
            w.issue(HUMAN, Command::Harvest { unit, at }).unwrap();
        });
        assert!(result.is_err());
    }

    #[test]
    fn raider_cannot_harvest_visible_ore() {
        let at = Pos { x: 15, y: 24 };
        let game = start_on(Land::flat(32, 32).unwrap().with_deposit(at.x, at.y, 8), 500);
        let mut w = game.world().clone();
        let mut objective = game.objective();
        while w.tick() < 878 {
            let before = objective.before_battle(&mut w);
            w.advance_clock().unwrap();
            objective.after_battle(&w, before);
        }
        let unit = w.unit_at(at).unwrap().id();
        assert!(w.visible(ED, at));
        let saved = w.snapshot();
        assert_eq!(
            w.issue(ED, Command::Harvest { unit, at }),
            Err(Error::WrongUnitType)
        );
        assert_eq!(w.snapshot(), saved);
        World::restore(w.land().clone(), &saved).unwrap();
        let Role::Vehicle { order, .. } = &mut w.units.get_mut(&unit).unwrap().role else {
            panic!()
        };
        *order = Order::Harvest(at);
        assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
    }

    fn checkpoint(g: &Session) -> Session {
        let bytes = g.save();
        let restored = Session::restore(g.world().land().clone(), &bytes).unwrap();
        assert!(bytes == restored.save());
        restored
    }

    #[test]
    fn custom_ground_tank_preserves_scripted_mounts() {
        crate::world::tests::check_ed_factory_mounts(start());
    }

    #[test]
    fn transition_retains_pending_loss_and_needs_strictly_under_ten() {
        let game = start();
        let mut w = game.world().clone();
        let mut obj = game.objective();
        // Isolate the script clock and inject casualties in battle order.
        for _ in 1..71983 {
            let before = obj.before_battle(&mut w);
            w.advance_clock().unwrap();
            obj.after_battle(&w, before);
        }
        for win in [false, true] {
            let mut w = w.clone();
            let mut obj = obj;
            let end = if win { 72186 } else { 72005 };
            for t in 71983..=end {
                let before = obj.before_battle(&mut w);
                w.advance_clock().unwrap();
                if !win && t == 71983 {
                    w.units
                        .retain(|_, u| u.player != HUMAN || u.building().is_none());
                }
                if win && (t == 72000 || t == 72100) {
                    let mut count = 0;
                    w.units.retain(|_, u| {
                        u.player == HUMAN || {
                            count += 1;
                            count <= if t == 72000 { 10 } else { 9 }
                        }
                    });
                }
                obj.after_battle(&w, before);
                if t == 72000 {
                    obj = Objective::decode(&obj.encode(), &w).unwrap();
                }
                let Objective::Ed7(goal) = obj else {
                    unreachable!()
                };
                assert_eq!(goal.outcome(), (t == end).then_some(win));
            }
        }
    }

    #[test]
    fn opening_binds_ed7_future_waves_after_the_briefing() {
        let game = start();
        let initial = game.world();
        let mut w = initial.clone();
        let mut obj = game.objective();
        for _ in 0..880 {
            let before = obj.before_battle(&mut w);
            w.advance_clock().unwrap();
            obj.after_battle(&w, before);
        }
        let restore =
            |world: &World| World::restore(world.land().clone(), &world.snapshot()).unwrap();
        assert!(restore(&w).matches_air_roster(initial));
        let mut shifted = w.clone();
        shifted.dam.as_mut().unwrap().points[13] = Pos { x: 24, y: 14 };
        assert!(!restore(&shifted).matches_air_roster(initial));
        // No UCS vehicles have arrived yet, so their profile change is
        // invisible to a comparison limited to the current unit list.
        w.dam.as_mut().unwrap().profiles[4]
            .weapon
            .as_mut()
            .unwrap()
            .damage += 1;
        assert!(!restore(&w).matches_air_roster(initial));
    }

    #[test]
    fn fortification_interchange() {
        let land = crate::interchange::fortification_land();
        let mut game = checkpoint(&start_on(land.clone(), 500));
        let mut tape = Recorder::start(Vec::new(), &game).unwrap();
        let mut trace = Vec::new();
        let mut mid = Vec::new();
        let tank = UnitId::new(131).unwrap();
        let courier = UnitId::new(82).unwrap();
        let base = game
            .world()
            .units()
            .find(|u| u.building() == Some(Building::Base) && !u.is_outpost())
            .unwrap()
            .id;
        // The 30-unit briefing attack and one factory tank precede this launch.
        let replacement = UnitId::new(INITIAL + 32).unwrap();
        while game.world().tick() < 6920 {
            let w = game.world();
            let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
            if w.tick() == 880 {
                let unit = w.units().find(|u| u.is_factory()).unwrap().id;
                let mut s = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
                host.submit(s.issue(Command::Produce { unit }).unwrap())
                    .unwrap();
                host.submit(s.issue(Command::ProduceCourier { unit: base }).unwrap())
                    .unwrap();
                let pos = w.unit(tank).unwrap().pos;
                let target = w
                    .visible_units(HUMAN)
                    .filter(|u| u.player == ED)
                    .min_by_key(|u| (pos.distance(u.pos), u.id))
                    .unwrap()
                    .id;
                host.submit(s.issue(Command::Attack { unit: tank, target }).unwrap())
                    .unwrap();
            }
            if w.tick() == 1000 {
                let mut s = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
                assert_eq!(w.supply_stock(tank), Some([2, 0]));
                assert_eq!(w.supply_payload(courier), Some(500));
                let to = w.unit(tank).unwrap().pos;
                host.submit(s.issue(Command::Move { unit: courier, to }).unwrap())
                    .unwrap();
            }
            let orders = host.seal().unwrap();
            let ticks = game.advance(orders.clone()).unwrap();
            tape.record(&orders, &ticks).unwrap();
            trace.extend(ticks);
            match game.world().tick() {
                155 | 160 | 165 | 320 | 355 => {
                    game = checkpoint(&game);
                    mine_tests::check_fortification(game.world());
                }
                365 | 370 | 880 | 6880 => game = checkpoint(&game),
                885 => {
                    game = checkpoint(&game);
                    let last = game.world().units().last().unwrap();
                    assert_eq!(last.player, HUMAN);
                    assert!(last.anti_air_damage().is_some());
                }
                1000 => {
                    game = checkpoint(&game);
                    mine_tests::check_fortification(game.world());
                    assert!(game.world().courier_queued(base));
                    assert_eq!(game.world().units[&base].production(), Some((1, 180)));
                    mid = game.save();
                }
                1180 => {
                    game = checkpoint(&game);
                    let w = game.world();
                    assert!(!w.courier_queued(base));
                    assert!(w.paid_courier(replacement));
                    assert_eq!(w.supply_payload(replacement), Some(500));
                    assert_eq!(w.ed7_arrival(&w.units[&replacement]), None);
                }
                1200 => {
                    assert_eq!(game.world().supply_stock(tank), Some([0, 0]));
                    assert_eq!(game.world().supply_payload(courier), Some(498));
                    game = checkpoint(&game);
                }
                6890 => game = checkpoint(&game),
                _ => (),
            }
        }
        let w = game.world();
        assert_eq!(w.ed7_armed(), 46);
        assert_eq!(
            w.units().filter(|u| u.player == ED && u.airborne()).count(),
            20
        );
        let mut bad = w.clone();
        bad.dam.as_mut().unwrap().waves[1].after -= 1;
        assert!(World::restore(land.clone(), &bad.snapshot()).is_err());

        let saved = checkpoint(&game).save();
        let recording = tape.finish().unwrap();
        let mut replayed = Vec::new();
        let end = replay::play(land, &recording[..], |tick| replayed.push(tick)).unwrap();
        assert_eq!(replayed, trace);
        assert_eq!(end.save(), saved);
        if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
            let mut log = Vec::new();
            for tick in trace {
                writeln!(log, "{tick}").unwrap();
            }
            for (name, bytes) in [
                ("fortification.txt", log),
                ("fortification.rec", recording),
                ("fortification-mid.save", mid),
                ("fortification.save", saved),
            ] {
                std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                    .unwrap()
                    .write_all(&bytes)
                    .unwrap();
            }
        }
    }
}
