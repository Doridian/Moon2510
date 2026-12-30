//! TutorialED1mis. The four construction jobs follow the marked route.
//! Ground units use the completed bridge and gates via ordinary movement.
//! Only rock (0x40) along the route can be bored. Reinforced walls remain.
use super::*;

const HUMAN: Player = Player(1);

#[derive(Clone, Copy, Debug)]
pub(super) struct Passage {
    points: [Pos; 5],
    profiles: [Combat; 2],
    done: u8,
    left: u16,
    aboard: bool,
}
impl Passage {
    // Bridge between the flags, entrance, bore from inside, far exit.
    fn site(self) -> Option<(Layer, Pos)> {
        let [north, _, entrance, exit, _] = self.points;
        Some(match self.done {
            0 => (Layer::Surface, north),
            1 => (Layer::Surface, entrance),
            2 => (Layer::Tunnel, entrance),
            3 => (Layer::Tunnel, exit),
            _ => return None,
        })
    }
    fn in_span(self, p: Pos) -> bool {
        let [n, s, ..] = self.points;
        p.x == n.x && (n.y..=s.y).contains(&p.y)
    }
    fn in_bore(self, p: Pos) -> bool {
        let [_, _, a, b, _] = self.points;
        (a.x..=b.x).contains(&p.x) && p.y == b.y || p.x == a.x && (a.y..=b.y).contains(&p.y)
    }
}
impl World {
    pub(crate) fn set_passage(
        &mut self,
        points: [Pos; 5],
        profiles: [Combat; 2],
    ) -> Result<(), Error> {
        self.passage = Some(Passage {
            points,
            profiles,
            done: 0,
            left: 0,
            aboard: false,
        });
        self.scenario = Scenario::Passage;
        self.credits[1] = 20_000;
        self.validate_passage()?;
        self.start_exploration(false)
    }
    pub fn tutorial_ed1(&self) -> bool {
        self.passage.is_some()
    }
    pub fn passage_points(&self) -> Option<[Pos; 5]> {
        Some(self.passage?.points)
    }
    pub fn passage_site(&self) -> Option<(Layer, Pos)> {
        self.passage?.site()
    }
    pub fn passage_aboard(&self) -> bool {
        self.passage.is_some_and(|d| d.aboard)
    }
    pub fn passage_done(&self) -> u8 {
        self.passage.map_or(0, |d| d.done)
    }
    pub fn passage_bridge(&self, p: Pos) -> bool {
        self.passage.is_some_and(|d| d.done > 0 && d.in_span(p))
    }
    pub(super) fn passage_bore(&self, p: Pos) -> bool {
        self.passage.is_some_and(|d| d.done >= 3 && d.in_bore(p))
    }
    pub(super) fn passage_progress(&self) -> Option<(Pos, u16)> {
        let d = self.passage?;
        (d.left > 0).then_some((d.site()?.1, d.left))
    }
    pub fn gruz(&self) -> Option<&Unit> {
        self.passage?;
        self.unit(UnitId::new(1)?)
    }
    pub fn transporter(&self) -> Option<&Unit> {
        self.passage?;
        self.unit(UnitId::new(2)?)
    }
    pub(super) fn passage_check(&self, player: Player, id: UnitId, at: Pos) -> Result<(), Error> {
        let d = self.passage.ok_or(Error::WrongUnitType)?;
        let Some(u) = self.gruz().filter(|u| u.id == id) else {
            return Err(Error::WrongUnitType);
        };
        if player != HUMAN {
            return Err(Error::WrongOwner);
        }
        if d.left != 0 {
            return Err(Error::Busy);
        }
        if d.site() != Some((u.layer, at)) || u.pos.distance(at) > 1 {
            return Err(Error::Blocked);
        }
        Ok(())
    }
    pub(super) fn passage_begin(
        &mut self,
        player: Player,
        id: UnitId,
        at: Pos,
    ) -> Result<(), Error> {
        self.passage_check(player, id, at)?;
        self.issue(player, Command::Stop { unit: id })?;
        self.credits[1] = self.credits[1]
            .checked_sub(Self::SHAFT_PRICE)
            .ok_or(Error::InsufficientCredits)?;
        self.passage.as_mut().expect("validated job").left = Self::SHAFT_TICKS;
        Ok(())
    }
    pub(crate) fn passage_arrival(&mut self) {
        let Some(d) = self.passage else { return };
        // The transporter arrives airborne. Use the nearest free dry tile to
        // initialize its ground slot without displacing the constructor.
        if let Some(at) = self.shore_tiles(d.points[3], 1).into_iter().next()
            && let Ok(id) = self.place_vehicle(HUMAN, at, false)
        {
            let floor = self.ambient_temperature(d.profiles[1].max_temperature);
            let u = self.units.get_mut(&id).expect("new transporter");
            u.equip_initial(d.profiles[1], 100, floor);
            u.flight = Some(Flight::cruising());
        }
    }
    pub(super) fn tick_passage(&mut self, destination: Option<Pos>) {
        let Some(d) = &mut self.passage else { return };
        if d.left != 0 {
            d.left -= 1;
            if d.left == 0 {
                if matches!(d.done, 1 | 3) {
                    self.gates.insert(d.site().expect("active construction").1);
                }
                d.done += 1;
            }
            return;
        }
        // A fresh Move ending above the constructor picks it up. The next
        // Move ending over dry ground sets it down. Stopping never unloads.
        let Some(at) = destination else { return };
        let Some(craft) = self
            .transporter()
            .filter(|u| u.pos == at && u.in_flight() && u.order() == Order::Idle)
        else {
            return;
        };
        let id = UnitId::new(1).expect("constructor");
        if self.passage_aboard() {
            if !self.standable(at) {
                return;
            }
            let mut u = craft.clone();
            u.id = id;
            u.flight = None;
            let combat = self.passage.expect("passage").profiles[0];
            u.equip_initial(
                combat,
                100,
                self.temperature_before_refresh(combat.max_temperature),
            );
            self.units.insert(id, u);
        } else if self
            .gruz()
            .is_some_and(|u| u.layer == Layer::Surface && u.pos == at)
        {
            self.units.remove(&id);
        } else {
            return;
        }
        self.passage.as_mut().expect("passage").aboard = !self.units.contains_key(&id);
    }
    pub(super) fn write_passage(&self, b: &mut Vec<u8>) {
        let Some(d) = self.passage else { return };
        for at in d.points {
            b.extend(at.x.to_le_bytes());
            b.extend(at.y.to_le_bytes());
        }
        for c in d.profiles {
            snapshot::write_combat(b, c)
        }
        b.extend([d.done, d.aboard as u8]);
        b.extend(d.left.to_le_bytes());
    }
    pub(super) fn read_passage(&mut self, r: &mut snapshot::Reader<'_>) -> Result<(), Error> {
        let mut points = [Pos { x: 0, y: 0 }; 5];
        for p in &mut points {
            *p = r.pos()?;
        }
        let profiles = [r.combat()?, r.combat()?];
        let [done, aboard] = r.take()?;
        if done > 4 || aboard > 1 {
            return Err(Error::InvalidSnapshot);
        }
        self.passage = Some(Passage {
            points,
            profiles,
            done,
            aboard: aboard == 1,
            left: u16::from_le_bytes(r.take()?),
        });
        Ok(())
    }
    pub(super) fn validate_passage(&self) -> Result<(), Error> {
        let Some(d) = self.passage else { return Ok(()) };
        let [n, s, a, b, _] = d.points;
        let jobs = u32::from(d.done) + u32::from(d.left != 0);
        let gates = [a, b].into_iter().take(usize::from(d.done / 2));
        if self.scenario != Scenario::Passage
            || self.participants != 2
            || self.recipe.is_some()
            || !d
                .profiles
                .iter()
                .all(|p| p.valid(false) && p.weapon.is_none() && p.shield.is_none())
            || !matches!(d.profiles[1].travel, Travel::Vehicle { .. })
            || n.x != s.x
            || n.y >= s.y
            || a.x >= b.x
            || a.y > b.y
            || d.points.iter().any(|p| {
                !self
                    .land
                    .point(p.x, p.y)
                    .is_some_and(|v| v.height >= v.water)
                    || !self.standable(*p)
            })
            || [a, b]
                .iter()
                .any(|p| !self.land.point(p.x, p.y).is_some_and(|v| v.tunnel < 64))
            || !self.standable(Pos { x: b.x - 1, y: b.y })
            || self.gates.iter().copied().ne(gates)
            || d.left > Self::SHAFT_TICKS
            || jobs > 4
            || self.tick < u64::from(jobs * u32::from(Self::SHAFT_TICKS) - u32::from(d.left))
            || self.credits[1] != 20_000 - jobs * Self::SHAFT_PRICE
            || self.income[1] != 0
            || d.left > 0
                && !self.gruz().is_some_and(|u| {
                    d.site()
                        .is_some_and(|(l, p)| u.layer == l && u.pos.distance(p) <= 1)
                        && u.order() == Order::Idle
                })
            || !(1..=2).contains(&self.last_id)
            || self.last_id == 2 && (d.done != 4 || self.tick < 186)
            || self.last_id == 1 && d.aboard
            || self.gruz().is_none() != d.aboard
            || self.units().any(|u| {
                u.player != HUMAN
                    || u.combat != d.profiles[(u.id.get() - 1) as usize]
                    || u.hp != u.max_hp()
                    || u.layer == Layer::Tunnel && d.done < 2
                    || u.is_aircraft() != (u.id.get() == 2)
                    || !matches!(
                        u.role,
                        Role::Vehicle {
                            kind: VehicleKind::Profiled,
                            cargo: 0,
                            reload: 0,
                            ..
                        }
                    )
                    || !matches!(u.order(), Order::Idle | Order::Move(_) | Order::Enter(_))
            })
            || self.last_id == 2 && self.transporter().is_none_or(|u| d.aboard && !u.airborne())
        {
            return Err(Error::InvalidSnapshot);
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{
        objective::Objective,
        replay::{self, Recorder},
        session::Session,
        skirmish::passage_orders,
        turns::{Host, MachineId, OrderSource},
    };
    use std::io::Write;

    fn opening() -> Session {
        let land = Land::flat(32, 32)
            .unwrap()
            .with_tunnel(5, 14)
            .with_tunnel(23, 14);
        let points = [(5, 4), (5, 9), (5, 14), (23, 14), (25, 5)].map(|(x, y)| Pos { x, y });
        let craft = Combat {
            travel: Travel::Vehicle { straight: 4 },
            ..Combat::STOCK
        };
        Session::start_passage(land, 12, points[0], points, [Combat::STOCK, craft])
            .unwrap()
            .with_fog()
            .unwrap()
    }

    #[test]
    fn passage_interchange() {
        let mut game = opening();
        let land = game.world().land().clone();
        let mut tape = Recorder::start(Vec::new(), &game).unwrap();
        let mut mid = None;
        let mut trace = Vec::new();
        let mut airborne = false;
        while !game.finished() && game.world().tick() < 4000 {
            let Objective::Passage(goal) = game.objective() else {
                unreachable!()
            };
            let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
            let mut source = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
            for cmd in passage_orders(game.world(), HUMAN, goal) {
                host.submit(source.issue(cmd).unwrap()).unwrap();
            }
            let turn = host.seal().unwrap();
            let ticks = game.advance(turn.clone()).unwrap();
            tape.record(&turn, &ticks).unwrap();
            for t in ticks {
                writeln!(trace, "{t}").unwrap()
            }
            let w = game.world();
            assert_eq!(
                w.standable_on(Layer::Tunnel, Pos { x: 11, y: 14 }),
                w.passage_done() >= 3
            );
            if !airborne && w.passage_aboard() {
                let mut parked = w.clone();
                let unit = parked.transporter().unwrap().id();
                parked.issue(HUMAN, Command::Stop { unit }).unwrap();
                for _ in 0..30 {
                    parked.step().unwrap();
                }
                assert!(parked.passage_aboard() && parked.transporter().unwrap().airborne());
                assert!(World::restore(land.clone(), &parked.snapshot()).is_ok());
            }
            airborne |= w.passage_aboard();
            if w.tick().is_multiple_of(250) || w.passage_aboard() {
                let save = game.save();
                if w.tick() == 1250 {
                    mid = Some(save.clone())
                }
                game = Session::restore(land.clone(), &save).unwrap();
                assert!(game.save() == save);
            }
        }
        assert!(game.finished() && airborne);
        assert_eq!(game.world().credits(HUMAN), 18_000);
        assert_eq!(game.world().gruz().unwrap().pos(), Pos { x: 25, y: 5 });
        let rec = tape.finish().unwrap();
        let mut replayed = Vec::new();
        let end = replay::play(land, &rec[..], |t| writeln!(replayed, "{t}").unwrap()).unwrap();
        assert!(trace == replayed && game.save() == end.save());
        if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
            for (suffix, bytes) in [
                (".txt", trace),
                (".rec", rec),
                ("-mid.save", mid.unwrap()),
                (".save", game.save()),
            ] {
                std::fs::write(
                    std::path::Path::new(&dir).join(format!("passage{suffix}")),
                    bytes,
                )
                .unwrap();
            }
        }
    }
    #[test]
    fn payment_and_state_are_bound_to_the_current_site() {
        let mut w = opening().world().clone();
        let unit = w.gruz().unwrap().id();
        let job = Command::Shaft {
            unit,
            at: w.gruz().unwrap().pos(),
        };
        assert_eq!(w.issue(Player(0), job), Err(Error::WrongOwner));
        w.issue(HUMAN, job).unwrap();
        assert_eq!(w.issue(HUMAN, job), Err(Error::Busy));
        assert_eq!(w.issue(HUMAN, Command::Stop { unit }), Err(Error::Busy));
        assert_eq!(w.credits(HUMAN), 19_500);
        let restored = |w: &World| World::restore(w.land().clone(), &w.snapshot());
        assert!(restored(&w).is_ok());
        w.passage.as_mut().unwrap().done = 3;
        assert!(restored(&w).is_err());
        w.passage.as_mut().unwrap().done = 0;
        w.passage.as_mut().unwrap().aboard = true;
        assert!(restored(&w).is_err());
    }
}
