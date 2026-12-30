//! LS_UCS_M06. The two deadlines use the mission clock. An event may
//! select the defeat state during a sleep without shortening that sleep.
use super::{ENEMY, HUMAN};
use crate::session::{TICKS_PER_TURN, invalid, take};
use crate::world::{Player, Pos, World};
use std::io;

const LC: Player = Player(2);
const INTRO: u32 = 204;
const FIRST: u32 = INTRO + 2;
const POLL: u32 = 101;
const CAMERA: u32 = 21;
const BUILD: u32 = 24_000;
const LIMIT: u32 = 38_000;
// The comparisons use elapsed > limit. The build phase starts at INTRO.
const CONVOY: u32 = FIRST + (INTRO + BUILD + 1 - FIRST).div_ceil(POLL) * POLL;
const ARRIVAL: u32 = CONVOY + 11;
const EXPIRED: u32 = CAMERA + (LIMIT + 1 - CAMERA).div_ceil(POLL) * POLL;

fn due(tick: u32, start: u32, period: u32) -> bool {
    tick.checked_sub(start)
        .is_some_and(|d| d.is_multiple_of(period))
}

fn at_base(pos: Pos, base: Pos) -> bool {
    let dx = u32::from(pos.x.abs_diff(base.x));
    let dy = u32::from(pos.y.abs_diff(base.y));
    dx.max(dy) + dx.min(dy) / 2 < 5
}

fn point(w: &World, i: usize) -> Pos {
    w.ucs6_point(i).expect("validated UCS6 point")
}

fn lc_target(w: &World) -> Pos {
    let p = point(w, 7);
    Pos { x: p.x + 10, ..p }
}

fn exposed(w: &World) -> bool {
    (10..50).any(|i| w.explored(HUMAN, point(w, i)))
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Ucs6 {
    tick: u32,
    arrived: u32,
    transfer: u32,
    contact: u32,
    // Scouting or time violation explicitly adds a new sleep before defeat.
    violation: u32,
    end: u32,
    casualty: bool,
    wiped: bool,
    trucks_lost: bool,
}

impl Ucs6 {
    pub(crate) fn new(w: &World) -> io::Result<Self> {
        Self::default().validated(w)
    }

    fn started(self) -> bool {
        self.tick >= INTRO && self.end != INTRO
    }
    fn discovered(self) -> bool {
        self.violation != 0 && self.violation <= CONVOY
    }
    pub fn convoy(self) -> bool {
        self.tick >= CONVOY && self.end != CONVOY && !self.discovered()
    }
    pub fn transferred(self) -> bool {
        self.transfer != 0
    }
    pub fn wave(self) -> bool {
        self.transferred()
            && self.tick >= self.transfer + CAMERA
            && self.end != self.transfer + CAMERA
    }
    pub fn enemy_ai(self) -> bool {
        self.tick >= 3 && self.end != 3
    }
    pub fn lc_ai(self) -> bool {
        self.enemy_ai() && (!self.wave() || self.contact != 0)
    }
    pub fn controls(self) -> bool {
        self.started()
            && (!self.convoy() || self.arrived != 0)
            && (!self.wave() || self.contact != 0)
    }
    pub fn may_order(self, player: Player) -> bool {
        match player {
            HUMAN => self.controls(),
            ENEMY => self.enemy_ai(),
            LC => self.lc_ai(),
            _ => false,
        }
    }
    pub fn enabled(self) -> [bool; 6] {
        let opening = self.started();
        [
            opening,
            opening,
            opening,
            self.arrived != 0,
            self.transferred(),
            self.contact != 0,
        ]
    }
    pub fn goals(self) -> [u8; 6] {
        let arrived = u8::from(self.arrived != 0);
        let mut goals = [
            u8::from(self.transferred()),
            arrived,
            arrived,
            u8::from(self.transferred()),
            2 * u8::from(self.trucks_lost),
            u8::from(self.outcome() == Some(true)),
        ];
        if self.discovered() {
            goals[0] = 2;
            goals[2] = 2;
        } else if self.violation != 0 {
            if self.contact == 0 {
                goals[0] = 2;
                goals[3] = 2;
            } else {
                goals[5] = 2;
            }
        }
        goals
    }
    /// Absolute deadline shown to the player. No native timers are armed.
    pub fn timer(self) -> u32 {
        if self.failed() || self.end != 0 {
            0
        } else if self.contact != 0 {
            self.contact + LIMIT
        } else if self.arrived != 0 && !self.transferred() {
            self.arrived + LIMIT
        } else if self.started() && !self.convoy() {
            INTRO + BUILD
        } else {
            0
        }
    }
    pub fn timers(self) -> [u32; 4] {
        [0; 4]
    }
    pub fn result_tick(self) -> Option<u64> {
        (self.end != 0).then_some(self.end.into())
    }
    fn failed(self) -> bool {
        self.wiped || self.trucks_lost || self.violation != 0
    }
    pub fn outcome(self) -> Option<bool> {
        self.result_tick().map(|_| !self.failed())
    }
    pub(super) fn description(self) -> String {
        match self.outcome() {
            Some(true) => "UCS victory - LC base destroyed",
            _ if self.discovered() => "UCS defeat - detected before convoy arrival",
            _ if self.trucks_lost => "UCS defeat - fewer than three trucks",
            _ if self.wiped => "UCS defeat - base and vehicles lost",
            _ if self.violation != 0 => "UCS defeat - time expired",
            _ if !self.convoy() => "UCS - build an army without scouting the enemy",
            _ if self.arrived == 0 => "UCS - follow the convoy",
            _ if !self.transferred() => "UCS - destroy the ED base",
            _ if self.contact == 0 => "UCS - protect three trucks from the LC attack",
            _ => "UCS - destroy the LC base and protect three trucks",
        }
        .into()
    }

    // Reconstruct state wakes from milestones. A casualty redirects the
    // next scheduled wake even across a transition into a camera sequence.
    fn wakes(self, t: u32) -> bool {
        if self.violation != 0 && t > self.violation {
            t == self.violation + CAMERA
        } else if t <= CONVOY {
            matches!(t, 1 | 3 | INTRO) || due(t, FIRST, POLL)
        } else if self.arrived == 0 || t <= self.arrived {
            due(t, ARRIVAL, CAMERA)
        } else if self.transfer == 0 || t <= self.transfer {
            due(t, self.arrived + CAMERA, POLL)
        } else if self.contact == 0 || t <= self.contact {
            due(t, self.transfer + CAMERA, CAMERA)
        } else {
            due(t, self.contact + CAMERA, POLL)
        }
    }

    pub(super) fn step(&mut self, w: &mut World) {
        if self.end != 0 {
            return;
        }
        self.tick += 1;
        let t = self.tick;
        if !self.wakes(t) {
            return;
        }
        if self.failed() {
            self.end = t;
            return;
        }
        if t < FIRST {
            return;
        }
        if t <= CONVOY {
            // The final scouting poll precedes spawning and map reveals.
            if exposed(w) {
                self.violation = t;
            } else if t == CONVOY {
                w.ucs6_convoy();
                w.show_ed_area(point(w, 6), 30);
            }
        } else if self.arrived == 0 {
            // Handle 3 stays in slot 3 even if earlier convoy members die.
            if let Some(id) = w.ucs6_trucks()[2]
                && let Some(truck) = w.unit(id)
            {
                let pos = truck.pos();
                w.show_ed_area(pos, 15);
                if at_base(pos, point(w, 7)) {
                    self.arrived = t;
                }
            }
        } else if !self.transferred() {
            if self.cleared(w, ENEMY, self.arrived) {
                w.ucs6_transfer();
                self.transfer = t;
            }
        } else if t == self.transfer + CAMERA {
            w.ucs6_wave();
            w.show_ed_area(point(w, 6), 30);
        } else if self.contact == 0 {
            if w.explored(LC, lc_target(w)) {
                self.contact = t;
            } else {
                let a = point(w, 6);
                let b = point(w, 7);
                let middle = Pos {
                    x: (a.x + b.x) / 2,
                    ..a
                };
                for at in [a, b, middle] {
                    w.show_ed_area(at, 30);
                }
            }
        } else if self.cleared(w, LC, self.contact) {
            self.end = t;
        }
    }

    fn cleared(&mut self, w: &World, owner: Player, start: u32) -> bool {
        if self.tick - start > LIMIT {
            self.violation = self.tick;
            return false;
        }
        std::mem::take(&mut self.casualty) && w.conquest_counts(owner).1 == 0
    }

    pub(super) fn after_step(&mut self, w: &World) {
        let (vehicle, building) = w.ucs6_losses();
        if self.end == 0 && (vehicle || building) {
            self.casualty = true;
            self.wiped = w.conquest_counts(HUMAN) == (0, 0);
            if vehicle && self.transferred() {
                self.trucks_lost = w.ucs6_trucks().iter().flatten().count() < 3;
            }
        }
    }

    pub(super) fn encode(self) -> Vec<u8> {
        let flags =
            u8::from(self.casualty) | u8::from(self.wiped) << 1 | u8::from(self.trucks_lost) << 2;
        let mut bytes = vec![17, flags];
        for t in [
            self.arrived,
            self.transfer,
            self.contact,
            self.violation,
            self.end,
        ] {
            bytes.extend(t.to_le_bytes());
        }
        bytes
    }

    pub(super) fn decode(mut data: &[u8], w: &World) -> io::Result<Self> {
        let [flags] = take(&mut data)?;
        let mut dates = [0; 5];
        for t in &mut dates {
            *t = u32::from_le_bytes(take(&mut data)?);
        }
        let [arrived, transfer, contact, violation, end] = dates;
        if flags > 7 || !data.is_empty() {
            return Err(invalid("invalid UCS6 state"));
        }
        let tick = if end == 0 {
            u32::try_from(w.tick()).map_err(|_| invalid("UCS6 clock overflow"))?
        } else {
            end
        };
        Self {
            tick,
            arrived,
            transfer,
            contact,
            violation,
            end,
            casualty: flags & 1 != 0,
            wiped: flags & 2 != 0,
            trucks_lost: flags & 4 != 0,
        }
        .validated(w)
    }

    fn valid_schedule(self) -> bool {
        let t = self.tick;
        if t > i32::MAX as u32
            || [self.arrived, self.transfer, self.contact, self.violation]
                .into_iter()
                .any(|n| n > t)
            || self.arrived != 0 && (!self.convoy() || !due(self.arrived, ARRIVAL, CAMERA))
            || self.transferred()
                && (self.arrived == 0
                    || !due(self.transfer, self.arrived + CAMERA, POLL)
                    || self.transfer > self.arrived + LIMIT)
            || self.contact != 0
                && (!self.wave() || !due(self.contact, self.transfer + 2 * CAMERA, CAMERA))
            || (self.wiped || self.trucks_lost) && !self.casualty
            || self.trucks_lost && !self.transferred()
            || self.end != 0 && (self.end != t || !self.wakes(t))
        {
            return false;
        }

        let start = if self.transferred() {
            self.contact
        } else {
            self.arrived
        };
        if self.violation != 0 {
            let valid = if self.discovered() {
                due(self.violation, FIRST, POLL)
            } else {
                start != 0 && self.violation == start + EXPIRED
            };
            return valid
                && t <= self.violation + CAMERA
                && (self.end != 0) == (t == self.violation + CAMERA);
        }
        // An event can replace the timeout check on the same wake.
        if start != 0 && t >= start + EXPIRED {
            return t == start + EXPIRED && self.outcome() == Some(false);
        }
        self.outcome() != Some(true)
            || self.contact != 0 && due(t, self.contact + CAMERA, POLL) && !self.casualty
    }

    fn validated(self, w: &World) -> io::Result<Self> {
        if !self.valid_schedule()
            || w.tick()
                .checked_sub(self.tick.into())
                .is_none_or(|age| age >= TICKS_PER_TURN as u64)
            || !w.ucs6()
            || !w.tracks_exploration()
            || !w.ucs6_issues_match(self.convoy(), self.transferred(), self.wave())
            || self.convoy() && !self.transferred() && w.ucs6_trucks().contains(&None)
            || self.discovered() && !exposed(w)
            || self.contact != 0 && !w.explored(LC, lc_target(w))
            || (self.casualty || self.transferred()) && w.lost_units() == 0
            || self.wiped != (w.conquest_counts(HUMAN) == (0, 0))
            || self.trucks_lost
                != (self.transferred() && w.ucs6_trucks().iter().flatten().count() < 3)
            || self.transferred() && w.conquest_counts(ENEMY).1 != 0
            || self.outcome() == Some(true) && w.conquest_counts(LC).1 != 0
        {
            return Err(invalid("inconsistent UCS6 schedule"));
        }
        Ok(self)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::land::Land;
    use crate::mesh::Footprint;
    use crate::objective::Objective;
    use crate::replay::{self, Recorder};
    use crate::session::Session;
    use crate::turns::{MachineId, OrderSource, Turn};
    use crate::world::{Combat, Command, ConquestKit, Plan, Product, Travel, UnitId, Weapon};
    use std::io::Write;

    fn opening() -> (Session, [UnitId; 3]) {
        let mut world = World::new(Land::flat(32, 32).unwrap(), 12);
        let plain = Combat {
            max_hp: 10,
            sight: 2,
            travel: Travel::Instant,
            weapon: None,
            armor: 0,
            max_temperature: 0,
            electronics: None,
            shield: None,
        };
        let armed = Combat {
            weapon: Some(Weapon::test_gun()),
            ..plain
        };
        let plan = |demand| Plan {
            footprint: Footprint::SINGLE,
            combat: plain,
            price: 20,
            ticks: 20,
            demand,
        };
        let kit = ConquestKit {
            factory: plan(20),
            plant: plan(0),
            capacity: 30,
            reach: 5,
            builder: plain,
            vehicle: Product {
                combat: armed,
                price: 50,
                ticks: 10,
            },
        };
        let unit = world.spawn(HUMAN, Pos { x: 5, y: 5 }).unwrap();
        world.set_initial_profile(unit, armed, 100).unwrap();
        let mut base = |player, x, sight| {
            let id = world
                .hostile_outpost(player, Pos { x, y: 5 }, false, Footprint::SINGLE)
                .unwrap();
            world
                .set_initial_profile(id, Combat { sight, ..plain }, 100)
                .unwrap();
            id
        };
        let ids = [unit, base(ENEMY, 4, 2), base(LC, 6, 31)];
        let mut points = [Pos { x: 29, y: 29 }; 50];
        points[6] = Pos { x: 12, y: 14 };
        points[7] = Pos { x: 15, y: 14 };
        let game = Session::start_ucs6(
            world,
            kit,
            [plain, armed, armed, armed],
            points,
            Pos { x: 5, y: 4 },
        )
        .unwrap();
        (game, ids)
    }

    fn mission(game: &Session) -> Ucs6 {
        let Objective::Ucs6(state) = game.objective() else {
            panic!("expected UCS6")
        };
        state
    }

    fn setup() -> (World, Ucs6, [UnitId; 3]) {
        let (game, ids) = opening();
        (game.world().clone(), mission(&game), ids)
    }

    #[test]
    #[ignore = "full UCS convoy campaign replay"]
    fn rescue_interchange() {
        let (mut game, [unit, ed, lc]) = opening();
        assert_eq!(game.next_sequences().len(), 3);
        let land = game.world().land().clone();
        let mut tape = Recorder::start(Vec::new(), &game).unwrap();
        let mut source = OrderSource::new(MachineId(HUMAN.0), game.next_sequences()[1]).unwrap();
        let mut log = Vec::new();
        let mut mid = None;
        while game.world().tick() < 24_340 {
            let target = match game.world().tick() {
                24_255 => Some(ed),
                24_320 => Some(lc),
                _ => None,
            };
            let turn = Turn {
                number: game.next_turn(),
                orders: target
                    .into_iter()
                    .map(|target| source.issue(Command::Attack { unit, target }).unwrap())
                    .collect(),
            };
            let ticks = game.advance(turn.clone()).unwrap();
            tape.record(&turn, &ticks).unwrap();
            for tick in ticks {
                writeln!(log, "{tick}").unwrap();
            }
            match game.world().tick() {
                t @ (24_275 | 24_280) => {
                    // Destroying the ED base schedules the neutral convoy's
                    // transfer on the first tick after the checkpoint.
                    let owner = if t == 24_275 { Player(3) } else { HUMAN };
                    for id in game.world().ucs6_trucks().map(Option::unwrap) {
                        assert_eq!(game.world().unit(id).unwrap().player(), owner);
                    }
                    if t == 24_275 {
                        assert!(mission(&game).casualty);
                        let bytes = game.save();
                        game = Session::restore(land.clone(), &bytes).unwrap();
                        assert!(game.save() == bytes);
                        mid = Some(bytes);
                    }
                }
                24_300 => {
                    assert!(mission(&game).wave() && !mission(&game).lc_ai());
                    assert_eq!(game.world().conquest_counts(LC).0, 6);
                }
                _ => {}
            }
        }
        assert_eq!(mission(&game).outcome(), Some(true));
        assert_eq!(mission(&game).result_tick(), Some(24_339));
        let saved = game.save();
        assert!(Session::restore(land.clone(), &saved).unwrap().save() == saved);
        let recording = tape.finish().unwrap();
        let mut trace = Vec::new();
        let played = replay::play(land, &recording[..], |tick| {
            writeln!(trace, "{tick}").unwrap()
        })
        .unwrap();
        assert!(played.save() == saved);
        assert!(trace == log);
        if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
            for (name, bytes) in [
                ("rescue.rec", recording),
                ("rescue.txt", log),
                ("rescue-mid.save", mid.unwrap()),
                ("rescue.save", saved),
            ] {
                std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                    .unwrap()
                    .write_all(&bytes)
                    .unwrap();
            }
        }
    }

    fn advance(w: &mut World, state: &mut Ucs6, until: u32) {
        while w.tick() < u64::from(until) {
            state.step(w);
            if state.end == 0 && w.tick() >= u64::from(CONVOY - 1) {
                w.step().unwrap();
            } else {
                w.advance_clock().unwrap();
            }
            state.after_step(w);
        }
    }

    fn resume(w: &mut World, state: Ucs6) {
        *w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        let bytes = state.encode();
        assert_eq!(Ucs6::decode(&bytes[1..], w).unwrap(), state);
        for len in 1..bytes.len() {
            assert!(Ucs6::decode(&bytes[1..len], w).is_err());
        }
    }

    #[test]
    fn scouting_even_on_the_convoy_poll_loses_before_spawning() {
        for t in [206, 24_244] {
            let (mut w, mut goal, _) = setup();
            assert!(!w.fog_enabled());
            advance(&mut w, &mut goal, t - 1);
            assert!(goal.controls());
            w.show_ed_area(point(&w, 49), 1);
            advance(&mut w, &mut goal, t);
            assert_eq!(goal.goals(), [2, 0, 2, 0, 0, 0]);
            assert_eq!(w.ucs6_trucks(), [None; 5]);
            resume(&mut w, goal);
            advance(&mut w, &mut goal, t + 20);
            assert_eq!(goal.outcome(), None);
            advance(&mut w, &mut goal, t + 21);
            assert_eq!(goal.outcome(), Some(false));
            resume(&mut w, goal);
        }
    }

    #[test]
    fn convoy_ownership_camera_and_last_base_across_restores() {
        let (mut w, mut goal, [unit, ed, lc]) = setup();
        advance(&mut w, &mut goal, 24_244);
        assert!(!goal.controls());
        let trucks = w.ucs6_trucks().map(Option::unwrap);
        assert!(
            trucks
                .iter()
                .all(|id| w.unit(*id).unwrap().player() == Player(3))
        );
        resume(&mut w, goal);
        advance(&mut w, &mut goal, 24_255);
        assert_eq!(goal.timer(), 24_255 + 38_000);
        assert_eq!(goal.goals(), [0, 1, 1, 0, 0, 0]);
        w.issue(HUMAN, Command::Attack { unit, target: ed })
            .unwrap();
        advance(&mut w, &mut goal, 24_275);
        assert!(goal.casualty);
        resume(&mut w, goal);
        advance(&mut w, &mut goal, 24_276);
        assert_eq!(goal.goals(), [1, 1, 1, 1, 0, 0]);
        assert!(
            trucks
                .iter()
                .all(|id| w.unit(*id).unwrap().player() == HUMAN)
        );
        resume(&mut w, goal);
        advance(&mut w, &mut goal, 24_297);
        assert!(!goal.controls() && !goal.lc_ai());
        resume(&mut w, goal);
        advance(&mut w, &mut goal, 24_318);
        assert!(goal.controls() && goal.lc_ai());
        assert_eq!(goal.enabled(), [true; 6]);
        w.issue(HUMAN, Command::Attack { unit, target: lc })
            .unwrap();
        advance(&mut w, &mut goal, 24_339);
        assert_eq!(goal.outcome(), Some(true));
        assert_eq!(goal.goals(), [1, 1, 1, 1, 0, 1]);
        resume(&mut w, goal);
        for forged in [
            Ucs6 {
                contact: goal.contact - 1,
                ..goal
            },
            Ucs6 {
                arrived: goal.arrived + 1,
                ..goal
            },
            Ucs6 {
                transfer: 0,
                ..goal
            },
            Ucs6 {
                trucks_lost: true,
                ..goal
            },
            Ucs6 {
                end: u32::MAX,
                ..goal
            },
        ] {
            assert!(Ucs6::decode(&forged.encode()[1..], &w).is_err());
        }
    }

    #[test]
    fn third_truck_loss_redirects_the_next_camera_wake() {
        let (mut w, mut goal, [unit, ed, _]) = setup();
        advance(&mut w, &mut goal, 24_255);
        w.issue(HUMAN, Command::Attack { unit, target: ed })
            .unwrap();
        advance(&mut w, &mut goal, 24_276);
        let trucks = w.ucs6_trucks().map(Option::unwrap);
        for (i, target) in trucks.into_iter().take(3).enumerate() {
            let pos = w.unit(target).unwrap().pos();
            let unit = w
                .units()
                .filter(|u| u.player() == ENEMY)
                .min_by_key(|u| u.pos().distance(pos))
                .unwrap()
                .id();
            w.issue(ENEMY, Command::Attack { unit, target }).unwrap();
            advance(&mut w, &mut goal, 24_282 + i as u32 * 6);
            assert_eq!(w.ucs6_trucks().iter().flatten().count(), 4 - i);
            assert_eq!(goal.goals()[4], if i == 2 { 2 } else { 0 });
            resume(&mut w, goal);
        }
        advance(&mut w, &mut goal, 24_296);
        assert_eq!(goal.outcome(), None);
        advance(&mut w, &mut goal, 24_297);
        assert_eq!(goal.outcome(), Some(false));
        assert!(!goal.wave());
        resume(&mut w, goal);
    }

    #[test]
    fn strict_distance_deadlines_and_redirected_sleep() {
        let origin = Pos { x: 0, y: 0 };
        assert!(at_base(Pos { x: 4, y: 1 }, origin));
        assert!(!at_base(Pos { x: 4, y: 2 }, origin));
        // With no buildings, a pending death would normally clear the base.
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        let arrived = ARRIVAL;
        let transfer = arrived + CAMERA;
        let contact = transfer + 2 * CAMERA;
        for lc in [false, true] {
            let start = if lc { contact } else { arrived };
            let mut goal = Ucs6 {
                arrived,
                tick: start + EXPIRED - 1,
                casualty: true,
                transfer: if lc { transfer } else { 0 },
                contact: if lc { contact } else { 0 },
                ..Ucs6::default()
            };
            goal.step(&mut w);
            assert!(goal.valid_schedule());
            assert_eq!(goal.goals()[if lc { 5 } else { 3 }], 2);
            for _ in 0..20 {
                goal.step(&mut w);
                assert_eq!(goal.outcome(), None);
            }
            goal.step(&mut w);
            assert_eq!(goal.outcome(), Some(false));
            assert!(goal.valid_schedule());
        }
        let mut goal = Ucs6 {
            arrived,
            transfer,
            contact,
            tick: contact + 23,
            trucks_lost: true,
            casualty: true,
            ..Ucs6::default()
        };
        for _ in 0..99 {
            goal.step(&mut w);
        }
        assert_eq!(goal.result_tick(), Some(u64::from(contact + 122)));
        assert_eq!(goal.goals(), [1, 1, 1, 1, 2, 0]);
        assert!(goal.valid_schedule());
    }
}
