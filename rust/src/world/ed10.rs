//! LS_ED_M10 uses the original industrial base, a field army and a small
//! fleet of supplies. Keep their IDs distinct from paid vehicles and raids.
use super::*;

const HUMAN: Player = Player(1);
const LC: Player = Player(0);
pub(super) const INITIAL: u32 = 581;
const SITES: usize = 21;

// The two EDUBT2 variants are interleaved in the installed placement order.
// Only the ten with a pair of EDWHC2@EDWSR1 composite mounts carry rockets.
pub(super) fn battery(id: u32) -> bool {
    matches!(id, 32 | 35..=38 | 43..=46 | 51)
}

#[derive(Debug, Clone)]
struct Wave {
    after: u32,
    count: u8,
}

fn due(tick: u64) -> u64 {
    tick.saturating_sub(1324) / 14500
}

#[derive(Debug, Clone)]
pub(super) struct Finale {
    points: [Pos; 20],
    profiles: [Combat; 3],
    pub(super) aa: Weapon,
    pub(super) battery: Weapon,
    waves: Vec<Wave>,
    shapes: [Footprint; SITES],
    pub(super) building_lost: bool,
}

pub(super) fn supplied(kind: Building) -> u32 {
    [8, 0, 1, 8, 4][kind as usize]
}

impl Finale {
    // Wave sizes depend on surviving ED units. Preserve the issued prefix so
    // casualties and interleaved paid deliveries cannot change a bomber ID.
    fn arrival(&self, id: UnitId) -> Option<(usize, usize)> {
        let i = self
            .waves
            .partition_point(|w| w.after < id.get())
            .checked_sub(1)?;
        let w = &self.waves[i];
        let n = id.get().checked_sub(w.after)?.checked_sub(1)?;
        (n < u32::from(w.count)).then_some((i, (n % 3) as usize))
    }
    pub(super) fn shape(&self, id: UnitId) -> Option<Footprint> {
        self.shapes.get((id.get() - 1) as usize).copied()
    }
}

impl World {
    pub fn ed10(&self) -> bool {
        self.scenario == Scenario::Ed10
    }
    pub(crate) fn set_ed10(
        &mut self,
        recipe: Recipe,
        points: [Pos; 20],
        profiles: [Combat; 3],
        aa: Weapon,
        battery: Weapon,
    ) -> Result<(), Error> {
        if self.last_id != INITIAL || self.units.len() != INITIAL as usize {
            return Err(Error::InvalidProfile);
        }
        self.start_ed_construction(recipe, UnitId::new(INITIAL).ok_or(Error::InvalidProfile)?)?;
        let mut shapes = [Footprint::SINGLE; SITES];
        for u in self.units.values_mut() {
            match u.id.get() {
                1..=21 => shapes[(u.id.get() - 1) as usize] = u.footprint(),
                24..=31 => {
                    if let Role::Vehicle { kind, .. } = &mut u.role {
                        *kind = VehicleKind::Carrier
                    }
                }
                _ => (),
            }
        }
        self.finale = Some(Finale {
            points,
            profiles,
            aa,
            battery,
            waves: Vec::new(),
            shapes,
            building_lost: false,
        });
        let profile = self
            .unit(UnitId::new(52).expect("ED10 courier"))
            .ok_or(Error::InvalidProfile)?
            .combat;
        self.supply = Some(supply::Supply::ed10(supply::Workshop::new(profile)));
        self.scenario = Scenario::Ed10;
        self.finish_ed_setup()
    }
    pub fn ed10_point(&self, i: usize) -> Option<Pos> {
        self.finale.as_ref()?.points.get(i).copied()
    }
    pub fn ed10_arrival(&self, u: &Unit) -> Option<usize> {
        if u.id.get() <= INITIAL || u.player != LC {
            return None;
        }
        let f = self.finale.as_ref()?;
        let (_, i) = f.arrival(u.id)?;
        (u.combat == f.profiles[i]).then_some(i)
    }
    pub(crate) fn ed10_issued_through(&self, tick: u32) -> bool {
        self.finale
            .as_ref()
            .is_some_and(|f| f.waves.len() as u64 == due(tick.into()))
    }
    pub(super) fn ed10_bomber_age(&self, u: &Unit) -> Option<u64> {
        let (wave, 2) = self.finale.as_ref()?.arrival(u.id)? else {
            return None;
        };
        self.tick.checked_sub(1323 + 14500 * (wave as u64 + 1))
    }
    pub(super) fn ed10_equip(&mut self, id: UnitId) {
        let aa = self.finale.as_ref().expect("ED10").aa;
        let u = self.units.get_mut(&id).expect("new tank");
        u.air.weapon = AirWeapon::Separate(aa);
        u.air.rounds = aa.magazine.map_or(0, |m| m.capacity);
    }
    pub(crate) fn ed10_building_loss(&self) -> bool {
        self.finale.as_ref().is_some_and(|d| d.building_lost)
    }
    pub(super) fn ed10_can_rally(&self, u: &Unit, to: Pos) -> bool {
        self.tick >= 15824
            && u.player == LC
            && u.weapon_damage().is_some()
            && self
                .finale
                .as_ref()
                .is_some_and(|f| f.points[14..].contains(&to))
    }
    pub(crate) fn ed10_wave(&mut self) {
        let Some(f) = &self.finale else { return };
        let (points, profiles) = (f.points, f.profiles);
        let to = points[14 + usize::from(self.draw_random() % 6)];
        let triples = (self.armed_count(HUMAN).max(4) + 2).min(48) as usize / 3;
        // The third vehicle of each group arrives at a different entry.
        // Allocate in script order, including when the entrances are crowded.
        let after = self.last_id;
        'wave: for _ in 0..triples {
            for (i, profile) in profiles.into_iter().enumerate() {
                let Some(&at) = self
                    .shore_tiles(points[if i == 2 { 12 } else { 13 }], 1)
                    .first()
                else {
                    break 'wave;
                };
                if self.require_spare_id().is_err() {
                    break 'wave;
                }
                let Ok(id) = self.place_vehicle(LC, at, false) else {
                    break 'wave;
                };
                self.apply_profile(id, profile);
                if i == 2 {
                    self.units.get_mut(&id).expect("new LC bomber").flight =
                        Some(Flight::new(false));
                }
            }
        }
        self.finale.as_mut().expect("ED10").waves.push(Wave {
            after,
            count: (self.last_id - after) as u8,
        });
        for u in self
            .units
            .values_mut()
            .filter(|u| u.player == LC && u.weapon_damage().is_some())
        {
            if let Role::Vehicle { order, .. } = &mut u.role {
                *order = Order::Rally(to);
                u.check = None;
            }
        }
        self.refresh_vision();
    }
    pub(super) fn write_ed10(&self, b: &mut Vec<u8>) {
        let d = self.finale.as_ref().expect("ED10");
        for p in d.points {
            b.extend(p.x.to_le_bytes());
            b.extend(p.y.to_le_bytes());
        }
        for c in d.profiles {
            snapshot::write_combat(b, c);
        }
        for w in [d.aa, d.battery] {
            b.push((u8::from(w.magazine.is_some()) << 2) | (u8::from(w.burst_hold.is_some()) << 4));
            snapshot::write_weapon(b, w);
        }
        b.extend((d.waves.len() as u32).to_le_bytes());
        for w in &d.waves {
            b.extend(w.after.to_le_bytes());
            b.push(w.count);
        }
        for shape in d.shapes {
            b.extend(shape.raw().to_le_bytes());
        }
        self.supply.as_ref().expect("ED10 supply").write(b);
    }
    pub(super) fn read_ed10(&mut self, r: &mut snapshot::Reader<'_>) -> Result<(), Error> {
        let mut points = [Pos { x: 0, y: 0 }; 20];
        for p in &mut points {
            *p = r.pos()?;
        }
        let mut profiles = [Combat::STOCK; 3];
        for c in &mut profiles {
            *c = r.combat()?;
        }
        let mut gun = || {
            let [flags] = r.take()?;
            if flags & !(4 | 16) != 0 {
                return Err(Error::InvalidSnapshot);
            }
            r.weapon(flags)
        };
        let aa = gun()?;
        let battery = gun()?;
        let n = u32::from_le_bytes(r.take()?);
        if u64::from(n) > due(self.tick.min(i32::MAX as u64)) {
            return Err(Error::InvalidSnapshot);
        }
        let mut waves = Vec::new();
        for _ in 0..n {
            let after = u32::from_le_bytes(r.take()?);
            let [count] = r.take()?;
            waves.push(Wave { after, count });
        }
        let mut shapes = [Footprint::SINGLE; SITES];
        for s in &mut shapes {
            *s = Footprint::decode(u32::from_le_bytes(r.take()?))
                .map_err(|_| Error::InvalidSnapshot)?;
        }
        self.supply = Some(supply::Supply::read(r, self.units.len(), Scenario::Ed10)?);
        self.constructor_id = UnitId::new(INITIAL);
        self.finale = Some(Finale {
            points,
            profiles,
            aa,
            battery,
            waves,
            shapes,
            building_lost: false,
        });
        Ok(())
    }
    // Before the first raid, no surviving units attest to its armament.
    // Check the immutable mission data even when the wave history is empty.
    pub(super) fn matches_ed10_deployment(&self, opening: &World) -> bool {
        let (Some(saved), Some(initial)) = (&self.finale, &opening.finale) else {
            return false;
        };
        saved.points == initial.points
            && saved.profiles == initial.profiles
            && saved.shapes == initial.shapes
            && saved.aa == initial.aa
            && saved.battery == initial.battery
            && self.matches_placements(opening, None)
    }

    pub(super) fn validate_ed10(&self) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let d = self.finale.as_ref().ok_or(bad)?;
        self.supply.as_ref().ok_or(bad)?.validate(self)?;
        if self.participants != 3
            || self.last_id < INITIAL
            || self.constructor_id != UnitId::new(INITIAL)
            || self.tick == 0 && self.lost_units() != 0
            || d.points.iter().any(|p| self.land.point(p.x, p.y).is_none())
            || d.points[12..].iter().any(|&p| !self.standable(p))
            || !Self::ed2_profiles(d.profiles)
            || !matches!(d.profiles[2].travel, Travel::Vehicle { .. })
            || [d.aa, d.battery].iter().any(|&w| {
                !(Combat {
                    weapon: Some(w),
                    ..Combat::STOCK
                })
                .valid(false)
            })
        {
            return Err(bad);
        }
        let paid = self.ed_paid_completions()?;
        let mut issued = INITIAL;
        let mut total = u64::from(INITIAL) + paid;
        for w in &d.waves {
            if w.after < issued || w.count > 48 {
                return Err(bad);
            }
            issued = w.after.checked_add(u32::from(w.count)).ok_or(bad)?;
            total += u64::from(w.count);
        }
        if total != u64::from(self.last_id)
            || issued > self.last_id
            || d.waves.len() as u64 > due(self.tick)
        {
            return Err(bad);
        }
        for u in self.units() {
            let id = u.id.get();
            let profiled = matches!(
                u.role,
                Role::Vehicle {
                    kind: VehicleKind::Profiled,
                    cargo: 0,
                    ..
                }
            );
            if id <= INITIAL && (u.player == HUMAN) != (id <= 60 || id == INITIAL) {
                return Err(bad);
            }
            let arrival = d.arrival(u.id);
            let air = if battery(id) {
                AirWeapon::Separate(d.battery)
            } else if id > INITIAL && u.player == HUMAN && u.combat.weapon.is_some() {
                self.factory_gun(AirWeapon::Separate(d.aa))
            } else {
                AirWeapon::None
            };
            if u.air.weapon != air
                || u.is_aircraft() && !self.valid_flight(u)
                || u.is_aircraft()
                    != (matches!(id, 52..=59 | 550..=565)
                        || matches!(arrival, Some((_, 2)))
                        || self.paid_courier(u.id))
            {
                return Err(bad);
            }
            let valid = match id {
                1..=21 => {
                    let k = match id {
                        1..=8 => Building::PowerPlant,
                        9 => Building::Base,
                        10..=17 => Building::Mine,
                        _ => Building::Refinery,
                    };
                    !u.is_outpost()
                        && u.building() == Some(k)
                        && d.shape(u.id) == Some(u.footprint())
                }
                22..=23 | 61..=549 => u.is_outpost() && !u.is_dormant(),
                24..=31 => u.is_carrier() && u.combat.weapon.is_none(),
                32..=51 | 566..=580 => profiled && u.combat.weapon.is_some(),
                52..=60 | 550..=565 => profiled && u.combat.weapon.is_none(),
                INITIAL => u.is_builder(),
                _ if u.player == LC => profiled && self.ed10_arrival(u).is_some(),
                _ => u.player == HUMAN && arrival.is_none(),
            };
            if !valid {
                return Err(bad);
            }
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::objective::Objective;
    fn start() -> crate::session::Session {
        deployment(false)
    }
    fn deployment(parked: bool) -> crate::session::Session {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
        // The synthetic industrial strip spans 23 tiles. Give its
        // plants enough range to power the two supply centers at the end.
        let mut r = crate::world::tests::builder_recipe();
        r.reach = 32;
        r.capacity = 200;
        let tank = Combat {
            weapon: Some(Weapon::test_gun()),
            ..Combat::STOCK
        };
        let plane = Combat {
            travel: Travel::Vehicle { straight: 3 },
            ..Combat::STOCK
        };
        for id in 1..=INITIAL {
            let at = match (parked, id) {
                // Keep the parked tank outside helicopter delivery range.
                (true, 46) => Pos { x: 22, y: 1 },
                (true, 53..=57) => Pos {
                    x: (id - 53) as u16,
                    y: 24,
                },
                _ => Pos {
                    x: ((id - 1) % 32) as u16,
                    y: ((id - 1) / 32) as u16,
                },
            };
            let owner = if id <= 60 || id == INITIAL { HUMAN } else { LC };
            let key = match id {
                1..=21 => {
                    let kind = match id {
                        1..=8 => Building::PowerPlant,
                        9 => Building::Base,
                        10..=17 => Building::Mine,
                        _ => Building::Refinery,
                    };
                    w.ed6_facility(at, kind, r.plan(kind).combat, Footprint::SINGLE)
                }
                22..=23 | 61..=549 => w.hostile_outpost(owner, at, false, Footprint::SINGLE),
                32..=51 | 566..=580 => w.spawn_profile(owner, at, tank, 100),
                52..=59 | 550..=565 => w.spawn_profile(owner, at, plane, 100),
                _ => w.spawn_profile(owner, at, Combat::STOCK, 100),
            }
            .unwrap();
            assert_eq!(key.get(), id);
            if matches!(id, 52..=59 | 550..=565) {
                w.configure_aviation(key, Some(id <= 59), AirWeapon::None)
                    .unwrap();
            } else if battery(id) {
                w.configure_aviation(key, None, AirWeapon::Separate(Weapon::test_gun()))
                    .unwrap();
            }
        }
        crate::session::Session::start_ed10(
            w,
            r,
            [Pos { x: 7, y: 29 }; 20],
            [
                tank,
                Combat { armor: 1, ..tank },
                Combat {
                    armor: 2,
                    travel: plane.travel,
                    ..tank
                },
            ],
            Weapon::test_gun(),
            Weapon::test_gun(),
        )
        .unwrap()
    }
    fn opening() -> (World, Objective) {
        let game = start();
        (game.world().clone(), game.objective())
    }
    #[test]
    #[ignore = "release cross-platform campaign replay"]
    fn raidfinal_interchange() {
        use crate::turns::{Host, MachineId, OrderSource};
        let [tank, courier, target] = [35, 52, 67].map(|n| UnitId::new(n).unwrap());
        let [parked, bunker] = [46, 87].map(|n| UnitId::new(n).unwrap());
        let end =
            crate::interchange::mission_with_orders(deployment(true), "raidfinal", 15820, |g| {
                let w = g.world();
                let mut host = Host::resume(g.next_turn(), g.next_sequences()).unwrap();
                let order = match w.tick() {
                    15750 => Some(Command::Move {
                        unit: courier,
                        to: w.units[&tank].pos,
                    }),
                    15790 => Some(Command::Attack { unit: tank, target }),
                    15795 => Some(Command::Stop { unit: tank }),
                    15805 => Some(Command::Attack {
                        unit: parked,
                        target: bunker,
                    }),
                    15810 => Some(Command::Stop { unit: parked }),
                    _ => None,
                };
                if let Some(command) = order {
                    let mut human = OrderSource::new(MachineId(1), g.next_sequences()[1]).unwrap();
                    host.submit(human.issue(command).unwrap()).unwrap();
                }
                let turn = host.seal().unwrap();
                if w.tick() == 15820 {
                    // This is the restored checkpoint. The courier is still
                    // approaching with the entire load and one volley is missing.
                    assert_eq!(w.depot_wait(parked), Some(12));
                    assert_eq!(w.supply_stock(parked), Some([4, 0]));
                    assert!(w.units[&courier].in_flight());
                    assert_eq!(w.supply_stock(tank), Some([4, 0]));
                    assert_eq!(w.supply_payload(courier), Some(500));
                    let mut wave = g.fork();
                    wave.capture_frames();
                    wave.advance(turn.clone()).unwrap();
                    assert_eq!(wave.frame(2).last_id, INITIAL);
                    assert_eq!(wave.frame(3).tick(), 15824);
                    assert_eq!(wave.frame(3).last_id, INITIAL + 21);
                    assert_eq!(wave.frame(3).supply_payload(courier), Some(500));
                    assert_eq!(wave.world().supply_payload(courier), Some(496));
                    assert_eq!(wave.world().supply_stock(tank), Some([0, 0]));
                }
                if w.tick() == 15830 {
                    let mut service = g.fork();
                    service.capture_frames();
                    service.advance(turn.clone()).unwrap();
                    assert_eq!(service.frame(0).depot_wait(parked), Some(1));
                    assert_eq!(service.frame(1).tick(), 15832);
                    assert_eq!(service.frame(1).depot_wait(parked), None);
                    assert_eq!(service.frame(1).supply_stock(parked), Some([0, 0]));
                }
                turn
            });
        assert_eq!(end.world().last_id, INITIAL + 21);
        assert_eq!(end.world().supply_payload(courier), Some(496));
        assert_eq!(end.world().supply_stock(tank), Some([0, 0]));
    }
    fn advance(w: &mut World, g: &mut Objective, to: u64) {
        while w.tick() < to {
            let before = g.before_battle(w);
            w.advance_clock().unwrap();
            g.after_battle(w, before);
        }
    }
    fn eliminate(w: &mut World, g: &mut Objective, remove: impl Fn(&Unit) -> bool) {
        let before = g.before_battle(w);
        w.advance_clock().unwrap();
        let mut building = false;
        w.units.retain(|_, u| {
            let lost = remove(u);
            if lost {
                w.supply.as_mut().unwrap().remove(u.id);
            }
            building |= lost && u.building().is_some();
            !lost
        });
        w.finale.as_mut().unwrap().building_lost = building;
        g.after_battle(w, before);
    }
    fn restore(w: &mut World, g: &mut Objective) {
        w.refresh_vision();
        *w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        *g = Objective::decode(&g.encode(), w).unwrap()
    }
    fn reject(w: &World, mutate: impl FnOnce(&mut World)) {
        let mut bad = w.clone();
        mutate(&mut bad);
        assert!(World::restore(w.land().clone(), &bad.snapshot()).is_err());
    }
    fn change_outpost_limit(w: &mut World) {
        let outpost = w.units.get_mut(&UnitId::new(61).unwrap()).unwrap();
        assert!(outpost.is_outpost());
        outpost.combat.max_temperature ^= 1;
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed10_binds_raid_markers_and_profiles_before_first_wave() -> std::io::Result<()> {
        use crate::{archive::Archive, session::Session};
        let wd = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&wd))?;
        let (m, land) = data.mission("!ds_edmission10")?;
        let params = data.parameters()?;
        let opening = Session::ed10(land.clone(), &m, &params, &data, 2510)?;
        let game = Session::ed10(land.clone(), &m, &params, &data, 12)?.with_fog()?;
        let initial = opening.world();
        let mut w = game.world().clone();
        assert!(w.tracks_air_roster() && w.matches_air_roster(initial));
        let check = |changed: &World| {
            // The forged snapshot remains internally consistent, including
            // the original courier roster and paid factory recipe.
            let restored = World::restore(land.clone(), &changed.snapshot()).unwrap();
            assert!(restored.matches_supply(initial));
            assert!(restored.matches_factory_economy(&params).unwrap());
            assert!(!restored.matches_air_roster(initial));
        };
        let markers = initial.finale.as_ref().unwrap().points;
        for i in [12, 13, 14, 19] {
            let mut changed = w.clone();
            changed.finale.as_mut().unwrap().points[i] =
                *markers[12..].iter().find(|&&p| p != markers[i]).unwrap();
            check(&changed);
        }
        for i in 0..3 {
            let mut changed = w.clone();
            let gun = changed.finale.as_mut().unwrap().profiles[i]
                .weapon
                .as_mut()
                .unwrap();
            gun.damage += gun.rounds;
            check(&changed);
        }
        let mut changed = w.clone();
        change_outpost_limit(&mut changed);
        check(&changed);
        let mut goal = game.objective();
        advance(&mut w, &mut goal, 15824);
        restore(&mut w, &mut goal);
        assert!(w.last_id > INITIAL);
        assert!(w.matches_air_roster(initial));
        Ok(())
    }

    #[test]
    fn flight_and_rockets_stay_with_their_hulls() {
        let (mut w, _) = opening();
        let id = |n| UnitId::new(n).unwrap();
        for (n, flight) in [
            (52, None),
            (52, Some(Flight::new(false))),
            (550, Some(Flight::new(true))),
            (60, Some(Flight::new(false))),
        ] {
            reject(&w, |x| x.units.get_mut(&id(n)).unwrap().flight = flight);
        }
        reject(&w, |x| {
            x.units.get_mut(&id(35)).unwrap().air = AirDefense::default()
        });
        for n in [24, 33, 52, 566] {
            reject(&w, |x| {
                x.units.get_mut(&id(n)).unwrap().air = w.units[&id(35)].air
            });
        }
        // Fly into range over occupied tiles. Only the paired launchers
        // may attack a supply plane once it has lifted off.
        while w.tick() < 1324 {
            w.advance_clock().unwrap();
        }
        let target = id(550);
        let unit = id(35);
        let to = w.units[&unit].pos;
        w.issue(LC, Command::Move { unit: target, to }).unwrap();
        for _ in 0..90 {
            w.step().unwrap();
        }
        assert!(w.units[&target].airborne());
        assert!(!w.units[&id(33)].can_attack(&w.units[&target]));
        w.issue(HUMAN, Command::Attack { unit, target }).unwrap();
        w.step().unwrap();
        assert_eq!(
            w.units[&unit].anti_air_reload(),
            Some(Weapon::test_gun().delay)
        );
        assert_eq!(w.units[&unit].reload_ticks(), 0);
        assert_eq!(w.supply_stock(unit), Some([0, 2]));
        let checkpoint = w.snapshot();
        let mut replay = World::restore(w.land().clone(), &checkpoint).unwrap();
        for _ in 0..10 {
            w.step().unwrap();
            replay.step().unwrap();
        }
        assert!(w.snapshot() == replay.snapshot());
    }

    #[test]
    fn paired_cannons_run_dry_and_rearm_from_the_surviving_depot() {
        let (mut w, mut goal) = opening();
        let [west, east, laser, pair, courier, target] =
            [22, 23, 33, 35, 52, 67].map(|n| UnitId::new(n).unwrap());
        // A one-round self-refilling laser must keep working without a courier.
        let mut c = w.units[&laser].combat;
        c.weapon.as_mut().unwrap().magazine = Some(Magazine {
            capacity: 1,
            cost: 1,
            period: 2,
        });
        w.units.get_mut(&laser).unwrap().equip(c, 0);
        advance(&mut w, &mut goal, 1324);
        restore(&mut w, &mut goal);
        assert_eq!(w.supply_depots(), [west, east]);
        assert_eq!(w.supply_capacity(pair, false), Some(200));
        assert_eq!(w.supply_capacity(pair, true), Some(100));
        assert_eq!(w.supply_stock(laser), None);
        // A debit in the briefing cannot represent a legitimate shot.
        reject(&w, |bad| {
            bad.supply.as_mut().unwrap().debit(&bad.units[&pair], false);
        });

        // Keep a single target in range of both tanks for fifty volleys.
        let bunker = w.units.get_mut(&target).unwrap();
        bunker.combat.max_hp = 4096;
        bunker.hp = 4096;
        for unit in [laser, pair] {
            w.issue(HUMAN, Command::Attack { unit, target }).unwrap();
        }
        w.step().unwrap();
        assert_eq!(w.supply_stock(pair), Some([4, 0]));
        assert_eq!(w.units[&laser].ammo(), Some((0, 1)));
        let delay = Weapon::test_gun().delay;
        for _ in 0..49 * u16::from(delay) {
            w.step().unwrap();
        }
        assert_eq!(w.supply_stock(pair), Some([200, 0]));
        assert!(w.supply_empty(pair, false));
        assert!(!w.supply_empty(pair, true));
        let saved = w.snapshot();
        let mut w = World::restore(w.land().clone(), &saved).unwrap();
        for _ in 0..delay {
            w.step().unwrap();
        }
        assert_eq!(w.shots(), &[(w.units[&laser].pos, w.units[&target].pos)]);
        assert_eq!(w.supply_stock(laser), None);
        for unit in [pair, laser] {
            w.issue(HUMAN, Command::Stop { unit }).unwrap();
        }

        let home = w.units[&courier].pos;
        let fly = |w: &mut World, to| {
            w.issue(HUMAN, Command::Move { unit: courier, to }).unwrap();
            for _ in 0..120 {
                w.step().unwrap();
                if w.units[&courier].pos == to {
                    return;
                }
            }
            panic!("courier did not reach {to:?}");
        };
        let at = w.units[&pair].pos;
        fly(&mut w, at);
        assert_eq!(w.supply_stock(pair), Some([0, 0]));
        assert_eq!(w.supply_payload(courier), Some(300));
        assert_eq!(w.units[&laser].ammo(), Some((1, 1)));
        // The takeoff tile is two tiles from the western depot and
        // three from the eastern one. Only the latter still exists.
        w.units.remove(&west);
        w.refresh_vision();
        let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert_eq!(w.supply_depots(), [east]);
        fly(&mut w, home);
        assert_eq!(w.supply_payload(courier), Some(300));
        let at = w.units[&east].pos;
        fly(&mut w, at);
        assert_eq!(w.supply_payload(courier), Some(500));
    }

    #[test]
    fn assault_replaces_the_last_courier_after_budgeting_for_a_factory() {
        let (mut w, mut g) = opening();
        advance(&mut w, &mut g, 1324);
        eliminate(&mut w, &mut g, |u| u.player == HUMAN && u.is_aircraft());
        let Objective::Ed10(goal) = g else {
            unreachable!()
        };
        let orders = |w: &World| crate::skirmish::ed10_orders(w, HUMAN, goal);
        let replacements = |w: &World| {
            orders(w)
                .into_iter()
                .filter(|c| matches!(c, Command::ProduceCourier { .. }))
                .collect::<Vec<_>>()
        };
        assert_eq!(w.tick(), 1325);
        assert!(replacements(&w).is_empty());
        let [base, tank] = [9, 35].map(|n| UnitId::new(n).unwrap());
        w.supply.as_mut().unwrap().debit(&w.units[&tank], false);
        let order = Command::ProduceCourier { unit: base };
        assert_eq!(replacements(&w), [order]);
        for job in [order, Command::Produce { unit: base }] {
            let mut busy = w.clone();
            busy.issue(HUMAN, job).unwrap();
            assert!(replacements(&busy).is_empty());
        }
        let mut blackout = w.clone();
        blackout.units.retain(|_, u| !u.is_power_plant());
        assert!(!blackout.powered(base));
        assert!(replacements(&blackout).is_empty());

        // Either purchase fits by itself. The builder reserves its share first.
        w.credits[1] = w.courier_cost().unwrap();
        assert!(orders(&w).iter().any(|c| matches!(
            c,
            Command::Construct {
                building: Building::Factory,
                ..
            }
        )));
        assert!(replacements(&w).is_empty());
        w.credits[1] += w.construction_cost(Building::Factory).unwrap();
        assert_eq!(replacements(&w), [order]);
        w.credits[1] = 0;
        assert!(replacements(&w).is_empty());
    }

    #[test]
    fn blocked_courier_launch_preserves_first_raid_ids() {
        let (mut w, mut g) = opening();
        let initial = w.clone();
        let [base, blocker, courier, bomber] =
            [9, 41, INITIAL + 1, INITIAL + 4].map(|n| UnitId::new(n).unwrap());
        // Every exit is occupied. Save the finished helicopter, then open
        // the tile immediately south of the base before the first raid.
        advance(&mut w, &mut g, 15520);
        let credits = w.credits(HUMAN);
        w.issue(HUMAN, Command::ProduceCourier { unit: base })
            .unwrap();
        for tick in 15521..=15820 {
            advance(&mut w, &mut g, tick);
            w.tick_factories();
        }
        assert_eq!(w.units[&base].production(), Some((1, 0)));
        assert_eq!(w.last_id, INITIAL);
        restore(&mut w, &mut g);
        assert!(w.courier_queued(base));
        let exit = w.units[&blocker].pos;
        eliminate(&mut w, &mut g, |u| u.id == blocker);
        w.tick_factories();
        restore(&mut w, &mut g);
        assert_eq!(w.credits(HUMAN), credits - 800);
        assert_eq!(w.units[&courier].pos, exit);
        assert_eq!(w.supply_payload(courier), Some(500));
        assert_eq!(w.ed10_arrival(&w.units[&courier]), None);
        assert!(w.matches_air_roster(&initial));
        advance(&mut w, &mut g, 15824);
        restore(&mut w, &mut g);
        assert_eq!(w.ed10_arrival(&w.units[&bomber]), Some(2));
        assert!(w.matches_air_roster(&initial));
        // Neither the casualty nor the new IDs relax the checks on
        // surviving LC outposts, which are outside the supply roster.
        let mut forged = w.clone();
        change_outpost_limit(&mut forged);
        let forged = World::restore(w.land().clone(), &forged.snapshot()).unwrap();
        assert!(forged.matches_supply(&initial));
        assert!(!forged.matches_air_roster(&initial));
        reject(&w, |x| x.finale.as_mut().unwrap().waves[0].after -= 1);
        eliminate(&mut w, &mut g, |u| u.id == courier);
        restore(&mut w, &mut g);
        assert_eq!(w.supply_payload(courier), None);
        assert_eq!(w.ed10_arrival(&w.units[&bomber]), Some(2));
    }

    #[test]
    fn bomber_slots_and_takeoff_time_survive_casualties() {
        let (mut w, mut g) = opening();
        advance(&mut w, &mut g, 15824);
        let mut skipped = w.clone();
        skipped.finale.as_mut().unwrap().waves.clear();
        skipped.units.retain(|id, _| id.get() <= INITIAL);
        skipped.last_id = INITIAL;
        skipped.refresh_vision();
        let skipped = World::restore(skipped.land().clone(), &skipped.snapshot()).unwrap();
        assert!(Objective::decode(&g.encode(), &skipped).is_err());
        let first = UnitId::new(INITIAL + 1).unwrap();
        let bomber = UnitId::new(INITIAL + 3).unwrap();
        assert_eq!(
            w.units()
                .filter(|u| w.ed10_arrival(u) == Some(2) && u.is_aircraft())
                .count(),
            7
        );
        reject(&w, |x| x.units.get_mut(&bomber).unwrap().flight = None);
        reject(&w, |x| {
            x.units.get_mut(&bomber).unwrap().flight = Some(Flight::cruising())
        });
        reject(&w, |x| x.finale.as_mut().unwrap().waves[0].after += 1);
        reject(&w, |x| x.finale.as_mut().unwrap().waves[0].count -= 1);
        eliminate(&mut w, &mut g, |u| u.id == first);
        restore(&mut w, &mut g);
        assert_eq!(w.ed10_arrival(&w.units[&bomber]), Some(2));
        advance(&mut w, &mut g, 30324);
        restore(&mut w, &mut g);
        assert_eq!(w.finale.as_ref().unwrap().waves.len(), 2);
        reject(&w, |x| x.finale.as_mut().unwrap().waves[1].after -= 1);
    }

    #[test]
    fn final_lc_vehicle_blocks_win_and_nine_buildings_stop_the_timer() {
        let (mut w, mut g) = opening();
        advance(&mut w, &mut g, 15823);
        let state = w.random_state();
        advance(&mut w, &mut g, 15824);
        assert_ne!(w.random_state(), state);
        assert_eq!(w.last_id, INITIAL + 21);
        restore(&mut w, &mut g);
        eliminate(&mut w, &mut g, |u| {
            u.player == LC && u.building().is_some() && u.id.get() > 70
        });
        assert!(matches!(g,Objective::Ed10(e) if e.timers()==[0,30324]));
        eliminate(&mut w, &mut g, |u| u.id.get() == 70);
        assert!(matches!(g,Objective::Ed10(e) if e.timers()==[0,0]));
        eliminate(&mut w, &mut g, |u| u.player == LC && u.id.get() != 550);
        restore(&mut w, &mut g);
        advance(&mut w, &mut g, 16000);
        assert!(!g.complete());
        eliminate(&mut w, &mut g, |u| u.player == LC);
        restore(&mut w, &mut g);
        advance(&mut w, &mut g, 16072);
        assert!(matches!(g,Objective::Ed10(e) if e.outcome()==Some(true)&&e.goals()==[1]));
        restore(&mut w, &mut g);
    }
    #[test]
    fn reject_pre_wave_markers_and_unpaid_ids() {
        let (mut w, _) = opening();
        let id = UnitId::new(566).unwrap();
        let at = w.ed10_point(14).unwrap();
        let mut early = w.clone();
        if let Role::Vehicle { order, .. } = &mut early.units.get_mut(&id).unwrap().role {
            *order = Order::Rally(at);
        }
        assert!(World::restore(early.land().clone(), &early.snapshot()).is_err());
        w.advance_clock().unwrap();
        w.last_id += 1;
        assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
    }
    #[test]
    fn ed_wipe_takes_priority_on_simultaneous_losses() {
        let (mut w, mut g) = opening();
        advance(&mut w, &mut g, 1324);
        eliminate(&mut w, &mut g, |_| true);
        advance(&mut w, &mut g, 1326);
        assert!(matches!(g,Objective::Ed10(e) if e.goals()==[2]&&e.outcome().is_none()));
        restore(&mut w, &mut g);
        let mut bad = g.encode();
        bad[1] = 1;
        assert!(Objective::decode(&bad, &w).is_err());
        advance(&mut w, &mut g, 1347);
        assert!(matches!(g,Objective::Ed10(e) if e.outcome()==Some(false)));
        restore(&mut w, &mut g);
    }
}
