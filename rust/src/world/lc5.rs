//! LC5. The third owner is the mission's live UCS ally, not scenery or
//! a third command stream. Orders for its perimeter guards are local.
use super::*;

const UCS: Player = Player(0);
const LC: Player = Player(1);
const ALLY: Player = Player(2);

// #541 counts armed LC vehicles. With one observer, five scripted
// cruisers and no production, clamp(armed/2,3,20) is always three.
// Fixed groups give every arrival a stable profile even after losses.
const WAVE: [usize; 11] = [4, 5, 4, 5, 6, 7, 7, 7, 7, 7, 8];

#[derive(Clone, Debug)]
pub(super) struct Lc5 {
    points: [Pos; 12],
    profiles: [Combat; 9],
    initial: u32,
    contact: u32,
    // Event 12, consumed by the objective immediately after combat.
    pub(super) loss: bool,
}

impl World {
    pub(crate) fn set_lc5(
        &mut self,
        points: [Pos; 12],
        profiles: [Combat; 9],
    ) -> Result<(), Error> {
        if self.tick != 0
            || self.scenario != Scenario::Skirmish
            || self.participants != 7
            || self.recipe.is_some()
        {
            return Err(Error::InvalidProfile);
        }
        self.scenario = Scenario::Lc5;
        self.pact = Some(Lc5 {
            points,
            profiles,
            initial: self.last_id,
            contact: 0,
            loss: false,
        });
        self.credits.fill(0);
        self.register_air_roster()?;
        self.start_exploration(false)?;
        self.validate_lc5()
    }

    pub fn lc5(&self) -> bool {
        self.pact.is_some()
    }
    pub fn lc5_point(&self, i: usize) -> Option<Pos> {
        self.pact.as_ref()?.points.get(i).copied()
    }
    pub fn lc5_contacted(&self) -> bool {
        self.lc5_contact() != 0
    }
    pub(crate) fn lc5_contact(&self) -> u32 {
        self.pact.as_ref().map_or(0, |r| r.contact)
    }
    pub(crate) fn lc5_loss(&self) -> bool {
        self.pact.as_ref().is_some_and(|r| r.loss)
    }

    pub fn lc5_arrival(&self, u: &Unit) -> Option<usize> {
        match u.id.get().checked_sub(self.pact.as_ref()?.initial)? {
            0 => None,
            1..=4 => Some(0),
            5 => Some(1),
            6..=8 => Some(2),
            9 => Some(3),
            n => Some(WAVE[(n - 10) as usize % WAVE.len()]),
        }
    }

    pub(super) fn lc5_can_rally(&self, u: &Unit, to: Pos) -> bool {
        self.pact
            .as_ref()
            .is_some_and(|r| match self.lc5_arrival(u) {
                Some(2 | 3) => to == r.points[4],
                Some(4..=8) => r.points[4..=6].contains(&to),
                _ => false,
            })
    }

    fn lc5_group(&mut self, entry: Pos, slots: &[usize], target: Option<Pos>) {
        let Some(r) = &self.pact else { return };
        let profiles = r.profiles;
        let sites = self.shore_tiles(entry, slots.len());
        for (&slot, at) in slots.iter().zip(sites) {
            let player = if slot < 2 { LC } else { UCS };
            let id = self
                .place_vehicle(player, at, false)
                .expect("reserved LC5 group");
            self.apply_profile(id, profiles[slot]);
            let u = self.units.get_mut(&id).expect("new arrival");
            if slot == 5 {
                u.flight = Some(Flight::cruising());
            }
            if let Some(to) = target
                && let Role::Vehicle { order, .. } = &mut u.role
            {
                *order = Order::Rally(to);
            }
        }
    }

    pub(crate) fn lc5_cruisers(&mut self) {
        let Some(r) = &self.pact else { return };
        self.lc5_group(r.points[7], &[0, 0, 0, 0, 1], None);
        self.refresh_vision();
    }

    pub(crate) fn lc5_ambush(&mut self, tick: u32) {
        let Some(r) = &mut self.pact else { return };
        r.contact = tick;
        let [entry, target] = [r.points[3], r.points[4]];
        self.lc5_group(entry, &[2, 2, 2, 3], Some(target));
        self.refresh_vision();
    }

    pub(crate) fn lc5_wave(&mut self) {
        let Some(r) = &self.pact else { return };
        let points = r.points;
        let entry = points[10 + (self.draw_random() % 2) as usize];
        let target = points[4 + (self.draw_random() % 3) as usize];
        if !self.has_arrival_space(WAVE.len()) {
            return;
        }
        // The heavy banner is always delivered at p10. Approximate the
        // one-shot #493 attack request by directing only this new group.
        self.lc5_group(entry, &WAVE[..4], Some(target));
        self.lc5_group(points[10], &WAVE[4..5], Some(target));
        self.lc5_group(entry, &WAVE[5..], Some(target));
        self.refresh_vision();
    }

    pub(super) fn tick_lc5(&mut self) {
        if !self.lc5_contacted() || !self.tick.is_multiple_of(5) {
            return;
        }
        // Hold the ally's position. No knowledge of hidden attackers,
        // and no reassignment of human-issued orders.
        let targets: Vec<_> = self
            .visible_units(ALLY)
            .filter(|u| u.player == UCS && u.building().is_none())
            .collect();
        let orders: Vec<_> = self
            .units()
            .filter(|u| u.player == ALLY && u.combat.weapon.is_some() && u.order() == Order::Idle)
            .filter_map(|u| {
                let t = targets
                    .iter()
                    .filter(|t| u.can_attack(t) && u.reaches_target_from(u.pos, t))
                    .min_by_key(|t| (t.hp, t.id))?;
                Some((u.id, t.id))
            })
            .collect();
        for (id, target) in orders {
            if let Some(Unit {
                role: Role::Vehicle { order, .. },
                ..
            }) = self.units.get_mut(&id)
            {
                *order = Order::Attack(target);
            }
        }
    }

    pub(super) fn write_lc5(&self, bytes: &mut Vec<u8>) {
        let r = self.pact.as_ref().expect("LC5 config");
        for point in r.points {
            bytes.extend(point.x.to_le_bytes());
            bytes.extend(point.y.to_le_bytes());
        }
        for p in r.profiles {
            snapshot::write_combat(bytes, p);
        }
        bytes.extend(r.initial.to_le_bytes());
        bytes.extend(r.contact.to_le_bytes());
    }
    pub(super) fn read_lc5(&mut self, input: &mut snapshot::Reader<'_>) -> Result<(), Error> {
        let mut points = [Pos { x: 0, y: 0 }; 12];
        for p in &mut points {
            *p = input.pos()?;
        }
        let mut profiles = [Combat::STOCK; 9];
        for p in &mut profiles {
            *p = input.combat()?;
        }
        let initial = u32::from_le_bytes(input.take()?);
        let contact = u32::from_le_bytes(input.take()?);
        self.pact = Some(Lc5 {
            points,
            profiles,
            initial,
            contact,
            loss: false,
        });
        self.wing = Some(super::air_roster::Wing::read(input)?);
        Ok(())
    }

    pub(crate) fn lc5_waves_fit(&self, t: u64) -> bool {
        let Some(r) = &self.pact else { return false };
        let Some(n) = self.last_id.checked_sub(r.initial) else {
            return false;
        };
        if r.contact == 0 {
            return n == if t >= 4 { 5 } else { 0 };
        }
        let allowed = t.saturating_sub(u64::from(r.contact) + 713) / 10000;
        n >= 9 && (n - 9).is_multiple_of(11) && u64::from((n - 9) / 11) <= allowed
    }

    pub(super) fn matches_lc5_deployment(&self, opening: &World) -> bool {
        let (Some(saved), Some(source)) = (&self.pact, &opening.pact) else {
            return false;
        };
        saved.initial == source.initial
            && saved.points == source.points
            && saved.profiles == source.profiles
            && self.matches_placements(opening, None)
    }

    pub(super) fn validate_lc5(&self) -> Result<(), Error> {
        let r = self.pact.as_ref().ok_or(Error::InvalidSnapshot)?;
        self.validate_air_roster(r.initial)?;
        if r.initial < 3
            || r.initial as usize > self.land.points().len()
            || r.contact != 0
                && (u64::from(r.contact) > self.tick
                    || r.contact < 106
                    || !(r.contact - 106).is_multiple_of(41))
            || !self.lc5_waves_fit(self.tick)
            || !self.has_arrival_space(if self.tick < 4 {
                9
            } else if r.contact == 0 {
                4
            } else {
                0
            })
            || self.income != [0; 16]
            || self
                .credits
                .iter()
                .enumerate()
                .any(|(i, &n)| n != self.starting_credits(i))
            || r.points.iter().enumerate().any(|(i, &p)| {
                if i == 8 || i == 9 {
                    self.land.point(p.x, p.y).is_none()
                } else {
                    !self.standable(p)
                }
            })
            || r.profiles
                .iter()
                .any(|p| !p.valid(false) || p.weapon.is_none())
            || !matches!(r.profiles[5].travel, Travel::Vehicle { .. })
        {
            return Err(Error::InvalidSnapshot);
        }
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
                || u.player == ALLY && !matches!(u.order(), Order::Idle | Order::Attack(_))
            {
                return Err(Error::InvalidSnapshot);
            }
            if let Some(slot) = self.lc5_arrival(u) {
                if u.is_outpost()
                    || u.player != if slot < 2 { LC } else { UCS }
                    || u.combat != r.profiles[slot]
                    || u.is_aircraft() != (slot == 5)
                    || u.air.weapon != AirWeapon::None
                {
                    return Err(Error::InvalidSnapshot);
                }
            } else if u.player == LC && (u.combat.weapon.is_some() || u.is_outpost()) {
                return Err(Error::InvalidSnapshot);
            }
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::objective::Objective;
    use crate::replay::{self, Recorder};
    use crate::session::Session;
    use crate::turns::{Host, MachineId, OrderSource};
    use std::io::Write;

    fn start(towers: u16) -> Session {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
        let points = [
            (4, 4),
            (6, 4),
            (8, 4),
            (19, 18),
            (20, 25),
            (21, 24),
            (22, 24),
            (4, 6),
            (0, 0),
            (0, 0),
            (29, 2),
            (30, 29),
        ]
        .map(|(x, y)| Pos { x, y });
        let observer = w
            .spawn_profile(
                LC,
                Pos { x: 5, y: 5 },
                Combat {
                    travel: Travel::Vehicle { straight: 2 },
                    ..Combat::STOCK
                },
                100,
            )
            .unwrap();
        w.configure_aviation(observer, Some(false), AirWeapon::None)
            .unwrap();
        w.hostile_outpost(UCS, Pos { x: 5, y: 8 }, false, Footprint::SINGLE)
            .unwrap();
        for x in 0..towers {
            w.hostile_outpost(ALLY, Pos { x: x + 5, y: 25 }, false, Footprint::SINGLE)
                .unwrap();
        }
        let gun = Weapon {
            damage: 500,
            range: 4.into(),
            ..Weapon::test_gun()
        };
        let guard = Combat {
            weapon: Some(gun),
            ..Combat::STOCK
        };
        let gunner = w
            .spawn_profile(ALLY, Pos { x: 20, y: 24 }, guard, 100)
            .unwrap();
        w.configure_aviation(gunner, None, AirWeapon::Shared)
            .unwrap();
        let profiles = [Combat {
            travel: Travel::Vehicle { straight: 2 },
            ..guard
        }; 9];
        Session::start_lc5(w, points, profiles)
            .unwrap()
            .with_fog()
            .unwrap()
    }
    fn turn(game: &Session, attack: bool) -> crate::turns::Turn<Command> {
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        if attack {
            let w = game.world();
            let unit = w.units().find(|u| w.lc5_arrival(u) == Some(0)).unwrap().id;
            let target = w.unit_at(Pos { x: 5, y: 8 }).unwrap().id;
            let mut orders = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
            host.submit(orders.issue(Command::Attack { unit, target }).unwrap())
                .unwrap();
        }
        host.seal().unwrap()
    }
    fn objective(game: &Session) -> crate::objective::Lc5 {
        let Objective::Lc5(m) = game.objective() else {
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
    fn installed_lc5_binds_wave_markers_and_bombers_before_contact() -> std::io::Result<()> {
        let wd = std::env::var_os("MOON_WD").unwrap();
        let data = crate::archive::Archive::open(std::path::Path::new(&wd))?;
        let (mission, land) = data.mission("!ds_lcmission5")?;
        let mut game = Session::lc5(land.clone(), &mission, &data.parameters()?, &data, 12)?;
        let initial = game.world().clone();
        game.advance(turn(&game, false))?;
        let w = game.world();
        assert!(w.last_id > initial.last_id && w.matches_air_roster(&initial));
        let check = |changed: &World| {
            let restored = World::restore(land.clone(), &changed.snapshot()).unwrap();
            assert!(!restored.matches_air_roster(&initial));
        };
        let mut shifted = w.clone();
        let points = &mut shifted.pact.as_mut().unwrap().points;
        points[10] = *points[..=7].iter().find(|&&p| p != points[10]).unwrap();
        check(&shifted);
        let mut changed = w.clone();
        let gun = changed.pact.as_mut().unwrap().profiles[5]
            .weapon
            .as_mut()
            .unwrap();
        gun.damage += gun.rounds;
        check(&changed);
        Ok(())
    }

    #[test]
    fn observer_flight_and_allied_guns_are_bound_to_the_opening() {
        let mut game = start(10);
        while game.world().tick() < 95 {
            game.advance(turn(&game, false)).unwrap();
        }
        let observer = game.world().units().find(|u| u.is_aircraft()).unwrap().id;
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        let mut orders = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
        host.submit(
            orders
                .issue(Command::Move {
                    unit: observer,
                    to: Pos { x: 28, y: 5 },
                })
                .unwrap(),
        )
        .unwrap();
        game.advance(host.seal().unwrap()).unwrap();
        let game = checkpoint(&game);
        let w = game.world();
        assert_eq!(w.units[&observer].altitude(), 5);
        let guard = w
            .units()
            .find(|u| u.air.weapon == AirWeapon::Shared)
            .unwrap();
        assert_eq!(guard.player, ALLY);
        let reject =
            |bad: World| assert!(World::restore(w.land().clone(), &bad.snapshot()).is_err());
        let mut bad = w.clone();
        bad.units.get_mut(&observer).unwrap().flight = None;
        reject(bad);
        let mut bad = w.clone();
        bad.units.get_mut(&guard.id).unwrap().air.weapon = AirWeapon::None;
        reject(bad);
        let mut bad = w.clone();
        bad.units.get_mut(&guard.id).unwrap().player = UCS;
        reject(bad);
        let mut bad = w.clone();
        let id = w.units().find(|u| w.lc5_arrival(u) == Some(0)).unwrap().id;
        bad.units.get_mut(&id).unwrap().air.weapon = AirWeapon::Shared;
        reject(bad);
    }

    #[test]
    fn third_owner_accepts_no_peer_orders_or_forged_marches() {
        let mut w = start(10).world().clone();
        let unit = w
            .units()
            .find(|u| u.player == ALLY && !u.is_outpost())
            .unwrap()
            .id;
        let to = w.lc5_point(4).unwrap();
        assert_eq!(
            w.issue(ALLY, Command::Move { unit, to }),
            Err(Error::WrongUnitType)
        );
        let Role::Vehicle { order, .. } = &mut w.units.get_mut(&unit).unwrap().role else {
            unreachable!()
        };
        *order = Order::Move(to);
        assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
    }

    #[test]
    fn defeat_overrides_enemy_clear_and_preserves_camera_wait() {
        let mut game = start(9);
        for t in (0..780).step_by(5) {
            game.advance(turn(&game, t == 95)).unwrap();
            if [100, 110, 695, 700, 780].contains(&game.world().tick()) {
                game = checkpoint(&game);
                let goal = objective(&game);
                assert_eq!(goal.goals()[2], if t >= 695 { 2 } else { 0 });
                assert_eq!(goal.contacted(), t >= 105);
                assert_eq!(game.world().hostile(ALLY, UCS), goal.contacted());
                assert!(!game.world().hostile(ALLY, LC));
            }
        }
        assert_eq!(objective(&game).result_tick(), Some(778));
        assert_eq!(objective(&game).outcome(), Some(false));
    }

    #[test]
    fn pact_interchange() {
        let mut game = start(10);
        let opening = game.world().clone();
        let land = game.world().land().clone();
        let mut tape = Recorder::start(Vec::new(), &game).unwrap();
        let mut trace = Vec::new();
        let mut mid = Vec::new();
        for t in (0..11365).step_by(5) {
            let orders = turn(&game, t == 10900);
            let ticks = game.advance(orders.clone()).unwrap();
            tape.record(&orders, &ticks).unwrap();
            trace.extend(ticks);
            match game.world().tick() {
                5 | 110 | 615 | 3015 | 10905 | 11000 => game = checkpoint(&game),
                10820 => {
                    let w = game.world();
                    assert_eq!(w.units().filter(|u| u.airborne()).count(), 2);
                    let wave = w
                        .units()
                        .filter_map(|u| w.lc5_arrival(u))
                        .filter(|&slot| slot >= 4)
                        .collect::<Vec<_>>();
                    assert_eq!(wave, WAVE);
                    assert_eq!(objective(&game).timers(), [100, 20819, 0, 0]);
                    let mut invalid = w.clone();
                    invalid.pact.as_mut().unwrap().contact += 41;
                    assert!(World::restore(land.clone(), &invalid.snapshot()).is_err());
                    mid = game.save();
                    game = checkpoint(&game);
                }
                _ => {}
            }
            if t == 10900 {
                assert_eq!(objective(&game).timers()[0], 100);
            }
            if t == 10995 {
                assert_eq!(objective(&game).timers()[0], 0);
            }
        }
        assert_eq!(objective(&game).goals(), [1, 1, 1]);
        assert_eq!(objective(&game).result_tick(), Some(11361));
        assert!(game.world().matches_air_roster(&opening));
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
                ("pact.txt", log),
                ("pact.rec", recording),
                ("pact-mid.save", mid),
                ("pact.save", saved),
            ] {
                std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                    .unwrap()
                    .write_all(&bytes)
                    .unwrap();
            }
        }
    }
}
