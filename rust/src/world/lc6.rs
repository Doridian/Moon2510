//! LC6. Preserve the radar vehicle's ID from the neutral journey to
//! the extraction. The player can order it directly after the briefing.
use super::*;

const UCS: Player = Player(0);
const LC: Player = Player(1);
const RADAR: Player = Player(2);

#[derive(Clone, Debug)]
pub(super) struct Lc6 {
    points: [Pos; 8],
    profiles: [Combat; 7],
    target: UnitId,
    hq: UnitId,
    docked: u32,
    released: u32,
    waves: BTreeMap<UnitId, u8>,
}

impl World {
    pub(crate) fn set_lc6(
        &mut self,
        points: [Pos; 8],
        profiles: [Combat; 7],
        target: UnitId,
        hq: UnitId,
    ) -> Result<(), Error> {
        if self.tick != 0
            || self.scenario != Scenario::Skirmish
            || self.participants != 7
            || self.recipe.is_some()
            || target.get() != self.last_id
            || self.unit(hq).is_none()
            || self.unit(target).is_none()
        {
            return Err(Error::InvalidProfile);
        }
        self.scenario = Scenario::Lc6;
        self.extract = Some(Lc6 {
            points,
            profiles,
            target,
            hq,
            docked: 0,
            released: 0,
            waves: BTreeMap::new(),
        });
        self.register_air_roster()?;
        self.credits.fill(0);
        self.start_exploration(false)?;
        self.validate_lc6()
    }

    pub fn lc6(&self) -> bool {
        self.extract.is_some()
    }
    pub fn lc6_point(&self, i: usize) -> Option<Pos> {
        let j = match i {
            0..=3 => i,
            29..=32 => i - 25,
            _ => return None,
        };
        Some(self.extract.as_ref()?.points[j])
    }
    pub fn lc6_target(&self) -> Option<UnitId> {
        self.unit(self.extract.as_ref()?.target).map(Unit::id)
    }
    pub fn lc6_hq(&self) -> Option<UnitId> {
        self.unit(self.extract.as_ref()?.hq).map(Unit::id)
    }
    pub fn lc6_guard(&self) -> Option<UnitId> {
        self.unit(UnitId::new(
            self.extract.as_ref()?.target.get().checked_add(1)?,
        )?)
        .map(Unit::id)
    }
    pub fn lc6_released(&self) -> bool {
        self.extract.as_ref().is_some_and(|r| r.released != 0)
    }
    pub(crate) fn lc6_dates(&self) -> (u32, u32) {
        self.extract
            .as_ref()
            .map_or((0, 0), |r| (r.docked, r.released))
    }

    pub fn lc6_arrival(&self, u: &Unit) -> Option<usize> {
        let r = self.extract.as_ref()?;
        if u.id.get().checked_sub(r.target.get()) == Some(1) {
            Some(0)
        } else {
            r.waves.get(&u.id).copied().map(usize::from)
        }
    }

    pub(super) fn lc6_can_rally(&self, u: &Unit, to: Pos) -> bool {
        let Some(r) = &self.extract else { return false };
        match self.lc6_arrival(u) {
            Some(1..=3) => to == r.points[4],
            Some(4..=6) => to == r.points[5],
            _ => false,
        }
    }

    /// #1212 repeats Move to the exact tile, preserving partial progress.
    /// When the radar stops there it is paired with a guard from p1.
    pub(crate) fn lc6_approach(&mut self, tick: u32) -> bool {
        let Some(r) = &mut self.extract else {
            return false;
        };
        let Some(u) = self.units.get_mut(&r.target) else {
            return false;
        };
        let Role::Vehicle { order, .. } = &mut u.role else {
            return false;
        };
        let at = u.pos;
        let docked = at == r.points[0];
        *order = if docked {
            Order::Idle
        } else {
            Order::Move(r.points[0])
        };
        self.show_lc_area(at, 15);
        if !docked {
            return false;
        }
        let r = self.extract.as_mut().expect("LC6");
        r.docked = tick;
        let [entry, to] = [r.points[1], r.points[2]];
        let profile = r.profiles[0];
        if let Some(at) = self.shore_tiles(entry, 1).first()
            && let Ok(id) = self.place_vehicle(UCS, *at, false)
        {
            self.apply_profile(id, profile);
            if let Role::Vehicle { order, .. } = &mut self.units.get_mut(&id).expect("guard").role {
                *order = Order::Move(to);
            }
        }
        self.refresh_vision();
        true
    }

    pub(crate) fn lc6_guard_moving(&self) -> bool {
        self.lc6_guard()
            .and_then(|id| self.unit(id))
            .is_some_and(|u| matches!(u.order(), Order::Move(_)))
    }
    // ECO retains the neutral object handle and has no explicit transfer.
    // Let LC move this specific vehicle once the rescue goal is enabled.
    pub(crate) fn lc6_release(&mut self, tick: u32) {
        let Some(r) = &mut self.extract else { return };
        r.released = tick;
        if let Some(u) = self.units.get_mut(&r.target) {
            u.player = LC;
        }
        self.refresh_vision();
    }

    pub(crate) fn lc6_wave(&mut self) {
        let branch = usize::from(self.draw_random() % 2);
        let Some(r) = &self.extract else { return };
        let entry = r.points[3];
        let target = r.points[4 + branch];
        let profiles = r.profiles;
        let armed = self
            .units()
            .filter(|u| u.player == LC && u.building().is_none() && u.combat.weapon.is_some())
            .count();
        let count = 3 * ((armed / 5) * 3).min(13);
        if count == 0 || !self.has_arrival_space(count) {
            return;
        }
        for (i, at) in self.shore_tiles(entry, count).into_iter().enumerate() {
            let slot = 1 + branch * 3 + i % 3;
            let id = self
                .place_vehicle(UCS, at, false)
                .expect("reserved LC6 wave");
            self.apply_profile(id, profiles[slot]);
            if let Role::Vehicle { order, .. } =
                &mut self.units.get_mut(&id).expect("new arrival").role
            {
                *order = Order::Rally(target);
            }
            self.extract
                .as_mut()
                .expect("LC6")
                .waves
                .insert(id, slot as u8);
        }
        self.extract
            .as_mut()
            .expect("LC6")
            .waves
            .retain(|id, _| self.units.contains_key(id));
        self.refresh_vision();
    }

    pub(super) fn write_lc6(&self, bytes: &mut Vec<u8>) {
        let r = self.extract.as_ref().expect("LC6");
        for p in r.points {
            bytes.extend(p.x.to_le_bytes());
            bytes.extend(p.y.to_le_bytes());
        }
        for combat in r.profiles {
            snapshot::write_combat(bytes, combat);
        }
        for n in [r.target.get(), r.hq.get(), r.docked, r.released] {
            bytes.extend(n.to_le_bytes());
        }
        for id in self.units.keys() {
            if id.get().saturating_sub(r.target.get()) > 1 {
                bytes.push(r.waves[id]);
            }
        }
    }

    pub(super) fn read_lc6(&mut self, input: &mut snapshot::Reader<'_>) -> Result<(), Error> {
        let mut points = [Pos { x: 0, y: 0 }; 8];
        for p in &mut points {
            *p = input.pos()?;
        }
        let mut profiles = [Combat::STOCK; 7];
        for p in &mut profiles {
            *p = input.combat()?;
        }
        let target =
            UnitId::new(u32::from_le_bytes(input.take()?)).ok_or(Error::InvalidSnapshot)?;
        let hq = UnitId::new(u32::from_le_bytes(input.take()?)).ok_or(Error::InvalidSnapshot)?;
        let docked = u32::from_le_bytes(input.take()?);
        let released = u32::from_le_bytes(input.take()?);
        let mut waves = BTreeMap::new();
        for &id in self.units.keys() {
            let delta = id.get().saturating_sub(target.get());
            if delta > 1 {
                let [slot] = input.take()?;
                if !(1..=6).contains(&slot) || u32::from(slot - 1) % 3 != (delta - 2) % 3 {
                    return Err(Error::InvalidSnapshot);
                }
                waves.insert(id, slot);
            }
        }
        self.extract = Some(Lc6 {
            points,
            profiles,
            target,
            hq,
            docked,
            released,
            waves,
        });
        self.wing = Some(super::air_roster::Wing::read(input)?);
        Ok(())
    }

    pub(super) fn matches_lc6_deployment(&self, opening: &World) -> bool {
        let (Some(saved), Some(source)) = (&self.extract, &opening.extract) else {
            return false;
        };
        saved.target == source.target
            && saved.hq == source.hq
            && saved.points == source.points
            && saved.profiles == source.profiles
            && self.matches_placements(opening, Some(saved.target))
    }

    pub(super) fn validate_lc6(&self) -> Result<(), Error> {
        let r = self.extract.as_ref().ok_or(Error::InvalidSnapshot)?;
        let issued = self
            .last_id
            .checked_sub(r.target.get())
            .ok_or(Error::InvalidSnapshot)?;
        let valid = if r.docked == 0 {
            issued == 0 && r.released == 0 && self.has_arrival_space(1)
        } else if r.docked < 55
            || !(r.docked - 55).is_multiple_of(21)
            || u64::from(r.docked) > self.tick
        {
            false
        } else if r.released == 0 {
            issued == 1
        } else {
            let age = self.tick.saturating_sub(u64::from(r.released));
            u64::from(r.released) <= self.tick
                && r.released
                    .checked_sub(r.docked)
                    .is_some_and(|n| n >= 112 && (n - 112).is_multiple_of(11))
                && issued >= 1
                && (issued - 1).is_multiple_of(9)
                && u64::from(issued - 1) <= 18 * (age / 12000)
        };
        if !valid
            || r.target.get() < 3
            || r.target.get() as usize > self.land.points().len()
            || r.hq >= r.target
            || r.profiles
                .iter()
                .any(|p| !p.valid(false) || p.weapon.is_none())
            || !r.points.iter().all(|&p| self.standable(p))
            || r.released == 0 && self.lc6_target().is_none()
            || self.tick == 0 && self.lc6_hq().is_none()
            || self.income != [0; 16]
            || self
                .credits
                .iter()
                .enumerate()
                .any(|(i, &n)| n != self.starting_credits(i))
        {
            return Err(Error::InvalidSnapshot);
        }
        // Only the initial placements may fly or carry anti-air guns. The
        // radar truck keeps its ground role even when it changes owners.
        self.validate_air_roster(r.target.get() - 1)?;
        // An eighteen-vehicle wave is two same-branch blocks of nine.
        // If every elapsed timer delivered its maximum, block boundaries
        // are unambiguous even if some of the vehicles have since died.
        let waves = self.tick.saturating_sub(u64::from(r.released)) / 12000;
        let block = if u64::from(issued.saturating_sub(1)) == 18 * waves {
            18
        } else {
            9
        };
        let mut armed = 0;
        let mut branches = BTreeMap::new();
        for u in self.units() {
            if !matches!(
                u.role,
                Role::Outpost { dormant: false, .. }
                    | Role::Vehicle {
                        kind: VehicleKind::Profiled,
                        cargo: 0,
                        ..
                    }
            ) || u.reload_ticks() != 0 && u.combat.weapon.is_none()
                || u.id >= r.target && (u.is_aircraft() || u.air.weapon != AirWeapon::None)
                || u.player == RADAR && u.id != r.target
                || u.id == r.hq && (u.player != LC || !u.is_outpost() || !u.occupies(r.points[7]))
            {
                return Err(Error::InvalidSnapshot);
            }
            if u.player == LC && u.combat.weapon.is_some() {
                armed += 1;
            }
            if u.id == r.target
                && (u.is_outpost()
                    || u.player != if r.released == 0 { RADAR } else { LC }
                    || u.combat.weapon.is_some()
                    || r.released == 0
                        && if r.docked != 0 {
                            u.pos != r.points[0] || u.order() != Order::Idle
                        } else if self.tick >= 55 && u.pos != r.points[0] {
                            u.order() != Order::Move(r.points[0])
                        } else {
                            u.order() != Order::Idle
                        })
            {
                return Err(Error::InvalidSnapshot);
            }
            if u.id > r.target {
                let slot = self.lc6_arrival(u).ok_or(Error::InvalidSnapshot)?;
                if u.is_outpost()
                    || u.player != UCS
                    || u.combat != r.profiles[slot]
                    || slot == 0
                        && r.released == 0
                        && !(u.order() == Order::Move(r.points[2])
                            || u.order() == Order::Idle && u.pos == r.points[2])
                    || slot != 0
                        && branches
                            .insert((u.id.get() - r.target.get() - 2) / block, slot > 3)
                            .is_some_and(|previous| previous != (slot > 3))
                {
                    return Err(Error::InvalidSnapshot);
                }
            }
        }
        // The opening LC army has ten armed vehicles. No new LC guns
        // are added, so each timer can generate 0, 9 or 18 attackers.
        if armed > 10 {
            return Err(Error::InvalidSnapshot);
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::objective::{Lc6 as Goal, Objective};
    use crate::replay::{self, Recorder};
    use crate::session::Session;
    use crate::turns::{Host, MachineId, OrderSource, Turn};
    use std::io::Write;

    fn start() -> Session {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
        let points = [
            (9, 5),
            (5, 9),
            (9, 6),
            (27, 4),
            (22, 23),
            (26, 23),
            (23, 25),
            (25, 24),
        ]
        .map(|(x, y)| Pos { x, y });
        w.hostile_outpost(UCS, Pos { x: 20, y: 4 }, false, Footprint::SINGLE)
            .unwrap();
        let hq = w
            .hostile_outpost(LC, points[7], false, Footprint::SINGLE)
            .unwrap();
        let gun = Weapon {
            damage: 500,
            range: 4.into(),
            ..Weapon::test_gun()
        };
        let profiles = [Combat {
            travel: Travel::Vehicle { straight: 2 },
            weapon: Some(gun),
            ..Combat::STOCK
        }; 7];
        for x in 1..=10 {
            w.spawn_profile(LC, Pos { x, y: 29 }, profiles[0], 100)
                .unwrap();
        }
        let scout = Combat {
            travel: Travel::Vehicle { straight: 4 },
            ..Combat::STOCK
        };
        let plane = w
            .spawn_profile(LC, Pos { x: 14, y: 29 }, scout, 100)
            .unwrap();
        w.configure_aviation(plane, Some(false), AirWeapon::None)
            .unwrap();
        let flak = w
            .spawn_profile(UCS, Pos { x: 15, y: 29 }, scout, 100)
            .unwrap();
        w.configure_aviation(flak, None, AirWeapon::Separate(gun))
            .unwrap();
        let target = w
            .spawn_profile(RADAR, Pos { x: 5, y: 5 }, Combat::STOCK, 100)
            .unwrap();
        Session::start_lc6(w, points, profiles, target, hq)
            .unwrap()
            .with_fog()
            .unwrap()
    }
    fn turn(game: &Session, command: Option<(Player, Command)>) -> Turn<Command> {
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        if let Some((p, cmd)) = command {
            let mut orders =
                OrderSource::new(MachineId(p.0), game.next_sequences()[usize::from(p.0)]).unwrap();
            host.submit(orders.issue(cmd).unwrap()).unwrap();
        }
        host.seal().unwrap()
    }
    fn objective(game: &Session) -> Goal {
        let Objective::Lc6(m) = game.objective() else {
            unreachable!()
        };
        m
    }
    fn checkpoint(game: &Session) -> Session {
        let bytes = game.save();
        let copy = Session::restore(game.world().land().clone(), &bytes).unwrap();
        assert_eq!(copy.save(), bytes);
        copy
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc6_binds_headquarters_and_future_waves() -> std::io::Result<()> {
        let wd = std::env::var_os("MOON_WD").unwrap();
        let data = crate::archive::Archive::open(std::path::Path::new(&wd))?;
        let (mission, land) = data.mission("!ds_lcmission6")?;
        let game = Session::lc6(land.clone(), &mission, &data.parameters()?, &data, 12)?;
        let initial = game.world();
        let restore = |w: &World| World::restore(land.clone(), &w.snapshot()).unwrap();
        assert!(restore(initial).matches_air_roster(initial));
        // Another LC building and its own tile form a consistent but incorrect HQ.
        let mut changed = initial.clone();
        let r = changed.extract.as_mut().unwrap();
        let other = initial
            .units()
            .find(|u| u.player == LC && u.is_outpost() && u.id != r.hq && initial.standable(u.pos))
            .unwrap();
        r.hq = other.id;
        r.points[7] = other.pos;
        assert!(!restore(&changed).matches_air_roster(initial));
        let mut changed = initial.clone();
        let gun = changed.extract.as_mut().unwrap().profiles[6]
            .weapon
            .as_mut()
            .unwrap();
        gun.damage += gun.rounds;
        assert!(!restore(&changed).matches_air_roster(initial));
        Ok(())
    }

    #[test]
    fn guard_can_destroy_the_radar_only_after_handover() {
        let mut game = start();
        let target = game.world().lc6_target().unwrap();
        for t in (0..340).step_by(5) {
            let cmd = if [85, 190].contains(&t) {
                Some((
                    UCS,
                    Command::Attack {
                        unit: game.world().lc6_guard().unwrap(),
                        target,
                    },
                ))
            } else {
                None
            };
            game.advance(turn(&game, cmd)).unwrap();
            if t == 185 {
                assert_eq!(game.world().unit(target).unwrap().player(), LC);
                assert_eq!(game.world().lc6_dates(), (76, 188));
            }
            if [195, 290, 340].contains(&game.world().tick()) {
                assert_eq!(game.world().lc6_target(), None);
                game = checkpoint(&game);
            }
        }
        assert_eq!(objective(&game).outcome(), Some(false));
        assert_eq!(objective(&game).result_tick(), Some(340));
        assert_eq!(objective(&game).goals(), [2, 2, 0]);
    }

    #[test]
    fn radar_interchange() {
        let mut game = start();
        let opening = game.world().clone();
        let land = game.world().land().clone();
        let mut tape = Recorder::start(Vec::new(), &game).unwrap();
        let mut trace = Vec::new();
        let mut mid = Vec::new();
        let target = game.world().lc6_target().unwrap();
        let plane = game.world().units().find(|u| u.is_aircraft()).unwrap().id();
        let flak = game
            .world()
            .units()
            .find(|u| u.anti_air_damage().is_some())
            .unwrap()
            .id();
        for t in (0..12350).step_by(5) {
            let command = match t {
                12180 => Some((
                    LC,
                    Command::Move {
                        unit: plane,
                        to: Pos { x: 24, y: 29 },
                    },
                )),
                12190 => Some((
                    UCS,
                    Command::Attack {
                        unit: flak,
                        target: plane,
                    },
                )),
                12200 => Some((
                    LC,
                    Command::Move {
                        unit: target,
                        to: Pos { x: 23, y: 25 },
                    },
                )),
                _ => None,
            };
            let orders = turn(&game, command);
            let ticks = game.advance(orders.clone()).unwrap();
            tape.record(&orders, &ticks).unwrap();
            trace.extend(ticks);
            match game.world().tick() {
                55 | 70 | 80 | 90 | 185 | 190 | 12205 => game = checkpoint(&game),
                12195 => {
                    assert!(game.world().unit(plane).is_none());
                    game = checkpoint(&game);
                }
                12190 => {
                    let w = game.world();
                    assert!(w.unit(plane).unwrap().airborne());
                    let mut invalid = w.clone();
                    invalid.units.get_mut(&flak).unwrap().air = AirDefense::default();
                    assert!(World::restore(land.clone(), &invalid.snapshot()).is_err());
                    let mut invalid = w.clone();
                    invalid
                        .units
                        .get_mut(&w.lc6_guard().unwrap())
                        .unwrap()
                        .air
                        .weapon = AirWeapon::Shared;
                    assert!(World::restore(land.clone(), &invalid.snapshot()).is_err());
                    let arrivals: Vec<_> = w.units().filter_map(|u| w.lc6_arrival(u)).collect();
                    assert_eq!(arrivals.len(), 19);
                    assert_eq!(arrivals[0], 0);
                    assert_eq!(objective(&game).timers(), [24188, 0, 0, 0]);
                    let mut invalid = w.clone();
                    invalid.extract.as_mut().unwrap().released += 11;
                    assert!(World::restore(land.clone(), &invalid.snapshot()).is_err());
                    let mut invalid = w.clone();
                    for (_, slot) in invalid.extract.as_mut().unwrap().waves.iter_mut().skip(9) {
                        *slot = if *slot <= 3 { *slot + 3 } else { *slot - 3 };
                    }
                    assert!(World::restore(land.clone(), &invalid.snapshot()).is_err());
                    mid = game.save();
                    game = checkpoint(&game);
                }
                _ => {}
            }
        }
        assert_eq!(objective(&game).goals(), [1, 1, 1]);
        assert_eq!(objective(&game).result_tick(), Some(12349));
        assert!(game.world().matches_air_roster(&opening));
        let mut invalid = game.world().clone();
        invalid.units.get_mut(&target).unwrap().pos = Pos { x: 22, y: 25 };
        assert!(Objective::decode(&game.objective().encode(), &invalid).is_err());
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
                ("radar.txt", log),
                ("radar.rec", recording),
                ("radar-mid.save", mid),
                ("radar.save", saved),
            ] {
                std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                    .unwrap()
                    .write_all(&bytes)
                    .unwrap();
            }
        }
    }
}
