//! Lost Souls ED5. The script latches vehicle and building loss events
//! independently. The commander switches allegiance during the ambush.
use super::{ENEMY, HUMAN};
use crate::session::{TICKS_PER_TURN, invalid, take};
use crate::world::{Player, Pos, World};
use std::io;

const ALLY: Player = Player(2);
const POLL: u32 = 101;
const PERIOD: u32 = 6_000;
const INTRO: u32 = 377;
const FIRST: u32 = INTRO + 2;
const SWITCH: u32 = 21;
const RESUME: u32 = 233;
const GRANT: u32 = 475;
const FINAL: u32 = GRANT + 11;

fn due(tick: u32, start: u32) -> bool {
    tick.checked_sub(start)
        .is_some_and(|age| age.is_multiple_of(POLL))
}

fn triples(ally: i32, enemy: i32) -> usize {
    ((ally - enemy).clamp(4, 40) as usize).div_ceil(3)
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Ed5 {
    points: [Pos; 25],
    tick: u32,
    ambush: u32,
    baseline: u32,
    builder: u32,
    defeated: u32,
    end: u32,
    vehicle_loss: bool,
    building_loss: bool,
    target: Option<u8>,
}

impl Ed5 {
    pub(crate) fn new(w: &World, points: [Pos; 25]) -> io::Result<Self> {
        Self {
            points,
            tick: 0,
            ambush: 0,
            baseline: 0,
            builder: 0,
            defeated: 0,
            end: 0,
            vehicle_loss: false,
            building_loss: false,
            target: None,
        }
        .validated(w)
    }
    pub fn point(self, n: usize) -> Option<Pos> {
        self.points.get(n).copied()
    }
    pub fn target(self) -> Option<Pos> {
        self.target.map(|i| self.points[usize::from(i)])
    }
    pub fn contact(self) -> bool {
        self.ambush != 0
    }
    pub fn enemy_ai(self) -> bool {
        self.builder != 0 && self.tick >= self.builder + GRANT
    }
    pub fn ally_ai(self) -> bool {
        self.tick >= 3
    }
    pub fn controls(self) -> bool {
        self.tick >= INTRO
            && !(self.contact()
                && (self.ambush + SWITCH..self.ambush + RESUME).contains(&self.tick))
            && !(self.builder != 0
                && (self.builder + SWITCH..self.builder + GRANT).contains(&self.tick))
    }
    pub fn may_order(self, player: Player) -> bool {
        match player {
            HUMAN => self.controls(),
            ENEMY => self.contact(),
            ALLY => self.ally_ai(),
            _ => false,
        }
    }
    pub fn enabled(self) -> [bool; 3] {
        [
            self.tick >= INTRO,
            self.contact() && self.tick >= self.ambush + RESUME,
            self.enemy_ai(),
        ]
    }
    pub fn goals(self) -> [u8; 3] {
        let won = self.outcome() == Some(true);
        [
            u8::from(self.contact()) * 2,
            if self.defeated != 0 { 2 } else { u8::from(won) },
            u8::from(won),
        ]
    }
    pub fn result_tick(self) -> Option<u64> {
        (self.end != 0).then_some(u64::from(self.end))
    }
    pub fn outcome(self) -> Option<bool> {
        self.result_tick().map(|_| self.defeated == 0)
    }
    pub fn timer(self) -> u32 {
        if !self.enemy_ai() || self.outcome() == Some(true) {
            return 0;
        }
        let start = self.builder + GRANT;
        start + ((self.tick - start) / PERIOD + 1) * PERIOD
    }
    pub fn reveal_timer(self) -> u32 {
        if self.reveals().is_empty() { 0 } else { 20 }
    }
    fn reveals(&self) -> &'static [(usize, u16)] {
        if (3..366).contains(&self.tick) {
            &[(0, 1), (1, 7), (2, 10)]
        } else if self.contact() && self.tick < self.ambush + 222 {
            &[(4, 10), (5, 10)]
        } else if self.builder != 0 && !self.enemy_ai() {
            &[(18, 10), (19, 10)]
        } else {
            &[]
        }
    }
    pub(super) fn description(self) -> String {
        match self.outcome() {
            Some(true) => "ED victory - enemy base destroyed",
            Some(false) => "ED defeat - relief failed",
            None if !self.contact() => "ED - scout the southern base",
            None if self.builder == 0 => "ED - stop the ambush and protect the allied base",
            None => "ED - defend the allies and destroy the enemy base",
        }
        .into()
    }

    pub(super) fn step(&mut self, w: &mut World) {
        if self.end != 0 {
            return;
        }
        self.tick += 1;
        let t = self.tick;
        if self.defeated != 0 {
            if t == self.defeated + 21 {
                self.end = t;
            }
        } else if !self.contact() {
            if due(t, FIRST) && w.explored(HUMAN, self.points[3]) {
                self.ambush = t;
                w.ed5_ambush(&self.points);
                self.baseline = w.conquest_counts(ENEMY).0;
            }
        } else if t == self.ambush + SWITCH {
            w.ed5_switch();
        } else if self.builder == 0 {
            if due(t, self.ambush + RESUME + 2) {
                // LS_ED_M05 stores both counts but uses the enemy vehicle
                // baseline for both comparisons. A grant wins a simultaneous poll.
                if std::mem::take(&mut self.vehicle_loss)
                    && w.conquest_counts(ENEMY).0 + 12 < self.baseline
                {
                    self.builder = t;
                    w.ed5_builder(self.points[4]);
                } else if std::mem::take(&mut self.building_loss)
                    && w.conquest_counts(ALLY).1 + 10 < self.baseline
                {
                    self.defeated = t;
                }
            }
        } else if due(t, self.builder + FINAL) && std::mem::take(&mut self.building_loss) {
            if w.conquest_counts(ALLY).1 == 0 || w.conquest_counts(HUMAN) == (0, 0) {
                self.defeated = t;
            } else if w.conquest_counts(ENEMY).1 == 0 {
                self.end = t;
            }
        }
        if t.is_multiple_of(20) {
            for &(i, radius) in self.reveals() {
                w.show_ed_area(self.points[i], radius);
            }
        }
        if self.enemy_ai()
            && t > self.builder + GRANT
            && (t - self.builder - GRANT).is_multiple_of(PERIOD)
            && self.outcome() != Some(true)
        {
            let index = 18 + (w.draw_random() % 6) as u8;
            self.target = Some(index);
            let n = triples(w.armed_count(ALLY), w.armed_count(ENEMY));
            w.send_ed5_wave(self.points[24], self.points[usize::from(index)], n);
        }
    }
    pub(super) fn after_step(&mut self, w: &World) {
        if self.end == 0 && self.defeated == 0 {
            let (vehicle, building) = w.ed5_losses();
            self.vehicle_loss |= vehicle && self.builder == 0;
            self.building_loss |= building;
        }
    }
    pub(super) fn encode(self) -> Vec<u8> {
        let mut bytes = vec![
            16,
            u8::from(self.vehicle_loss) | u8::from(self.building_loss) << 1,
            self.target.unwrap_or(255),
        ];
        for n in [
            self.ambush,
            self.baseline,
            self.builder,
            self.defeated,
            self.end,
        ] {
            bytes.extend(n.to_le_bytes());
        }
        for p in self.points {
            bytes.extend(p.x.to_le_bytes());
            bytes.extend(p.y.to_le_bytes());
        }
        bytes
    }
    pub(super) fn decode(mut bytes: &[u8], w: &World) -> io::Result<Self> {
        let [flags, target] = take(&mut bytes)?;
        let mut dates = [0u32; 5];
        for n in &mut dates {
            *n = u32::from_le_bytes(take(&mut bytes)?);
        }
        let [ambush, baseline, builder, defeated, end] = dates;
        let mut points = [Pos { x: 0, y: 0 }; 25];
        for p in &mut points {
            p.x = u16::from_le_bytes(take(&mut bytes)?);
            p.y = u16::from_le_bytes(take(&mut bytes)?);
        }
        if !bytes.is_empty() || flags > 3 || !matches!(target, 18..=23 | 255) {
            return Err(invalid("invalid ED5 state"));
        }
        let tick = if end == 0 {
            u32::try_from(w.tick()).map_err(|_| invalid("invalid ED5 clock"))?
        } else {
            end
        };
        Self {
            points,
            tick,
            ambush,
            baseline,
            builder,
            defeated,
            end,
            vehicle_loss: flags & 1 != 0,
            building_loss: flags & 2 != 0,
            target: (target != 255).then_some(target),
        }
        .validated(w)
    }

    fn validated(self, w: &World) -> io::Result<Self> {
        let t = self.tick;
        let bad = || invalid("inconsistent ED5 schedule");
        if !w.ed5()
            || !w.tracks_exploration()
            || t > u32::MAX - 2 * PERIOD
            || [self.ambush, self.builder, self.defeated]
                .into_iter()
                .any(|d| d > t)
            || w.tick()
                .checked_sub(u64::from(t))
                .is_none_or(|age| age >= TICKS_PER_TURN as u64)
            || self.points.into_iter().any(|p| !w.standable(p))
        {
            return Err(bad());
        }
        let relief = self.builder != 0;
        let late = |at| due(at, self.builder + FINAL);
        let early = |at| due(at, self.ambush + RESUME + 2);
        let won = self.outcome() == Some(true);
        if w.ed5_ambushed() != self.contact()
            || self.contact() != (self.baseline != 0)
            || self.contact()
                && (!due(self.ambush, FIRST)
                    || !w.explored(HUMAN, self.points[3])
                    || self.baseline as usize > w.land().points().len())
            || w.ed5_switched() != (self.contact() && t >= self.ambush + SWITCH)
            || w.ed5_builder_granted() != relief
            || !w.valid_ed5_arrivals(self.ambush, relief.then_some(self.builder + GRANT + PERIOD))
            || relief
                && (!self.contact()
                    || !early(self.builder)
                    || self.vehicle_loss
                    || w.ed_delivered(u64::from(self.builder)).is_err())
            || self.target.is_some() != (relief && t >= self.builder + GRANT + PERIOD)
            || (self.vehicle_loss || self.building_loss || relief || self.defeated != 0)
                && w.lost_units() == 0
            || self.defeated != 0
                && (!self.contact()
                    || self.building_loss
                    || if relief {
                        !late(self.defeated)
                    } else {
                        !early(self.defeated)
                    }
                    || (self.end != 0) != (t >= self.defeated + 21)
                    || t > self.defeated + 21)
            || won
                && (!relief
                    || !late(t)
                    || self.building_loss
                    || w.conquest_counts(ALLY).1 == 0
                    || w.conquest_counts(HUMAN) == (0, 0)
                    || w.conquest_counts(ENEMY).1 != 0)
        {
            return Err(bad());
        }
        Ok(self)
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    use crate::land::Land;
    use crate::objective::Objective;
    use crate::session::Session;
    use crate::turns::{MachineId, OrderSource, Turn};
    use crate::world::{AirWeapon, Building, Combat, Command, Travel};

    #[test]
    fn reinforcement_size_uses_the_allied_army() {
        for (ally, enemy, n) in [(0, 50, 2), (5, 0, 2), (9, 2, 3), (70, 5, 14)] {
            assert_eq!(triples(ally, enemy), n);
        }
    }

    #[test]
    fn mine_progress_must_fit_the_builder_grant_even_during_the_cutscene() {
        let land = Land::flat(32, 32).unwrap().with_deposit(21, 6, 8);
        let mut w = World::new(land.clone(), 3);
        let hq = [(ENEMY, 2), (ALLY, 6)].map(|(owner, x)| {
            w.hostile_outpost(
                owner,
                Pos { x, y: 2 },
                false,
                crate::mesh::Footprint::SINGLE,
            )
            .unwrap()
        });
        let recipe = crate::world::tests::builder_recipe();
        let profiles = [0, 1, 2, 3].map(|armor| Combat {
            armor,
            travel: Travel::Vehicle { straight: 3 },
            ..recipe.vehicle.combat
        });
        let mut points = [Pos { x: 4, y: 2 }; 25];
        points[4] = Pos { x: 20, y: 8 };
        points[5] = Pos { x: 7, y: 4 };
        let mut gun = recipe.vehicle.combat;
        gun.weapon.as_mut().unwrap().damage = 1000;
        let unit = w.spawn_profile(HUMAN, points[3], gun, 100).unwrap();
        w.configure_aviation(unit, None, AirWeapon::Shared).unwrap();
        let mut game = Session::start_ed5(
            w,
            recipe,
            profiles,
            profiles[2].weapon.unwrap(),
            recipe.carrier.combat,
            hq,
            points,
        )
        .unwrap();
        let mut source = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
        let mut turn = |g: &mut Session, command: Option<Command>| {
            g.advance(Turn {
                number: g.next_turn(),
                orders: command
                    .map(|c| source.issue(c).unwrap())
                    .into_iter()
                    .collect(),
            })
            .unwrap();
        };
        while !game.world().ed5_builder_granted() {
            let w = game.world();
            assert!(w.tick() < 1100);
            let attack = if w.tick() >= 615 {
                let from = w.unit(unit).unwrap().pos();
                w.units()
                    .filter(|u| w.ed5_ambusher(u).is_some())
                    .min_by_key(|u| (from.distance(u.pos()), u.id()))
                    .map(|u| Command::Attack {
                        unit,
                        target: u.id(),
                    })
            } else {
                None
            };
            turn(&mut game, attack);
        }
        // The builder can start both sites before controls lock on tick +21.
        let unit = game.world().units().find(|u| u.is_builder()).unwrap().id();
        for (building, x) in [(Building::PowerPlant, 19), (Building::Mine, 21)] {
            turn(
                &mut game,
                Some(Command::Construct {
                    unit,
                    building,
                    at: Pos { x, y: 8 },
                }),
            );
        }
        for _ in 0..32 {
            turn(&mut game, None);
        }
        let bytes = game.save();
        let restored = Session::restore(land, &bytes).unwrap();
        assert_eq!(restored.save(), bytes);
        assert_eq!(restored.world().ed_mining(), Some((163, 8)));
        let Objective::Ed5(mut d) = restored.objective() else {
            panic!()
        };
        assert!(!d.controls());
        // A later, otherwise legal grant poll leaves too little time to extract ore.
        d.builder += POLL;
        assert!(Objective::decode(&d.encode(), restored.world()).is_err());
    }
}
