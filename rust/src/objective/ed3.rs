//! Relief, repair, timed defense and convoy in Lost Souls ED slot 3.
//! The script tests building electronics independently of hull damage.
use super::{ENEMY, HUMAN};
use crate::session::{TICKS_PER_TURN, invalid, take};
use crate::world::{Pos, Unit, UnitId, World};
use std::io;

// First repair poll on or after the script's 4,800-tick deadline.
const REPAIR_POLL: u64 = 21 + 48 * 101;
const DEFEND: u64 = 36_000;
const INTERVAL: u64 = 7800;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u8)]
enum ResultKind {
    Running,
    Won,
    Base,
    Allies,
    Trucks,
    Wiped,
    Repair,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Ed3 {
    // Points 0..7, 9..12. Point 8 is absent.
    points: [Pos; 12],
    tick: u64,
    cleared: u64,
    repaired: u64,
    decision: u64,
    result: ResultKind,
    timer: u64,
    aim: u8,
    trucks: [Option<UnitId>; 6],
}

fn due(t: u64, start: u64, period: u64) -> bool {
    t >= start && (t - start).is_multiple_of(period)
}

fn in_zone(a: Pos, b: Pos) -> bool {
    let dx = u32::from(a.x.abs_diff(b.x));
    let dy = u32::from(a.y.abs_diff(b.y));
    dx.max(dy) + dx.min(dy) / 2 < 15
}

fn own(w: &World) -> impl Iterator<Item = &Unit> {
    w.units()
        .filter(|u| u.player() == HUMAN && !w.ed3_allied(u))
}

impl Ed3 {
    pub(crate) fn new(w: &World, points: [Pos; 12]) -> io::Result<Self> {
        Self {
            points,
            tick: 0,
            cleared: 0,
            repaired: 0,
            decision: 0,
            result: ResultKind::Running,
            timer: 0,
            aim: 0,
            trucks: [None; 6],
        }
        .validated(w)
    }
    /// Include future relief, convoy and raid entries even before their timers start.
    pub fn matches_route(&self, opening: &Self) -> bool {
        self.points == opening.points
    }
    pub fn exit(self) -> Pos {
        self.points[2]
    }
    pub fn sites(self) -> [Pos; 3] {
        [self.points[9], self.points[10], self.points[11]]
    }
    pub fn repair_deadline(self) -> Option<u64> {
        (self.cleared != 0 && self.repaired == 0).then_some(self.cleared + REPAIR_POLL)
    }
    pub fn defense_end(self) -> Option<u64> {
        (self.repaired != 0).then_some(self.repaired + DEFEND)
    }
    pub fn target(self) -> Option<Pos> {
        (self.timer != 0).then(|| self.points[4 + usize::from(self.aim)])
    }
    pub fn timer(self) -> u64 {
        self.timer
    }
    pub fn trucks(self) -> [Option<UnitId>; 6] {
        self.trucks
    }
    pub fn enemy_ai(self) -> bool {
        self.cleared != 0
    }
    pub fn enabled(self) -> [bool; 4] {
        let second = self.cleared != 0;
        [self.tick >= 64, second, second, self.escorting()]
    }
    fn escorting(self) -> bool {
        self.defense_end()
            .is_some_and(|t| self.tick >= t && (self.decision == 0 || self.decision > t))
    }
    pub fn goals(self) -> [u8; 4] {
        let mut g = [
            u8::from(self.cleared != 0),
            u8::from(self.repaired != 0),
            u8::from(self.escorting()),
            0,
        ];
        match self.result {
            ResultKind::Base => g[0] = 2,
            ResultKind::Repair => g[1] = 2,
            ResultKind::Allies => g[2] = 2,
            ResultKind::Trucks => g[3] = 2,
            ResultKind::Won => g[3] = 1,
            _ => (),
        }
        g
    }
    pub fn result_tick(self) -> Option<u64> {
        let delay = match self.result {
            ResultKind::Running => return None,
            ResultKind::Won | ResultKind::Wiped => 0,
            _ => 21,
        };
        let end = self.decision + delay;
        (end <= self.tick).then_some(end)
    }
    pub fn outcome(self) -> Option<bool> {
        self.result_tick().map(|_| self.result == ResultKind::Won)
    }
    pub(super) fn description(self) -> String {
        match self.result {
            ResultKind::Repair => "ED defeat - repair deadline missed",
            ResultKind::Won => "ED victory - convoy safe",
            ResultKind::Base | ResultKind::Wiped => "ED defeat - base lost",
            ResultKind::Allies => "ED defeat - allied outpost lost",
            ResultKind::Trucks => "ED defeat - convoy lost",
            _ if self.cleared == 0 => "ED relief - clear the LC attack",
            _ if self.repaired == 0 => "ED relief - repair the three allied buildings",
            _ if self.escorting() => "ED escort - bring four trucks to the exit",
            _ => "ED defense - protect the allied buildings",
        }
        .into()
    }
    fn decide(&mut self, kind: ResultKind) {
        self.result = kind;
        self.decision = self.tick;
    }
    pub fn convoy_counts(self, w: &World) -> (usize, usize) {
        let live = || {
            self.trucks
                .into_iter()
                .flatten()
                .filter_map(|id| w.unit(id))
        };
        (
            live().count(),
            live().filter(|u| in_zone(u.pos(), self.exit())).count(),
        )
    }
    fn poll(self, t: u64) -> bool {
        if self.cleared == 0 {
            due(t, 66, 101)
        } else if self.repaired == 0 {
            due(t, self.cleared + 21, 101)
        } else if t <= self.repaired + DEFEND {
            due(t, self.repaired + 21, 201)
        } else {
            due(t, self.repaired + DEFEND + 21, 101)
        }
    }
    fn check_goal(&mut self, w: &mut World) {
        if own(w).next().is_none() {
            self.decide(ResultKind::Wiped);
        } else if self.cleared == 0 {
            if own(w).filter(|u| u.is_outpost()).count() < 3 {
                self.decide(ResultKind::Base);
            } else if w.conquest_counts(ENEMY).0 <= 6 {
                self.cleared = self.tick;
                w.ed3_group(self.points[8], false);
            }
        } else if self.repaired != 0 && self.tick > self.repaired + DEFEND {
            let (live, arrived) = self.convoy_counts(w);
            if live < 4 {
                self.decide(ResultKind::Trucks);
            } else if arrived >= 4 {
                self.decide(ResultKind::Won);
            }
        } else if w.units().filter(|u| w.ed3_allied(u)).count() < 3 {
            self.decide(ResultKind::Allies);
        } else if self.repaired == 0 {
            if self.sites().iter().all(|&p| {
                w.unit_at(p)
                    .is_some_and(|u| u.is_outpost() && !w.disabled(u))
            }) {
                self.repaired = self.tick;
            } else if self.repair_deadline() == Some(self.tick) {
                self.decide(ResultKind::Repair);
            }
        } else if self.tick == self.repaired + 21 {
            self.timer = self.tick;
        } else if self.tick == self.repaired + DEFEND {
            self.trucks = w.ed3_group(self.points[3], true);
        }
    }
    pub(super) fn step(&mut self, w: &mut World) {
        let Some(t) = w.tick().checked_add(1) else {
            return;
        };
        self.tick = t;
        if self.result_tick().is_some_and(|end| end < t) {
            return;
        }
        if self.decision == 0 && self.poll(t) {
            self.check_goal(w);
        }
        if self.timer == t {
            self.aim = (w.draw_random() % 3) as u8;
            let armed = |p| {
                w.units()
                    .filter(|u| u.player() == p && !u.is_outpost() && u.weapon_damage().is_some())
                    .count()
            };
            let pairs = (armed(HUMAN).saturating_sub(armed(ENEMY)).div_ceil(3)).clamp(2, 16);
            w.ed3_wave(self.points[7], self.target().expect("active timer"), pairs);
            self.timer = t + INTERVAL;
        }
    }
    pub(super) fn after_step(&mut self, w: &World) {
        for truck in &mut self.trucks {
            if truck.is_some_and(|id| w.unit(id).is_none()) {
                *truck = None;
            }
        }
    }
    pub(super) fn encode(self) -> Vec<u8> {
        let mut b = vec![12, self.result as u8, self.aim];
        for time in [self.cleared, self.repaired, self.decision, self.timer] {
            b.extend(time.to_le_bytes());
        }
        for p in self.points {
            b.extend(p.x.to_le_bytes());
            b.extend(p.y.to_le_bytes());
        }
        b
    }
    pub(super) fn decode(mut data: &[u8], w: &World) -> io::Result<Self> {
        let [kind, aim] = take(&mut data)?;
        let result = match kind {
            0 => ResultKind::Running,
            1 => ResultKind::Won,
            2 => ResultKind::Base,
            3 => ResultKind::Allies,
            4 => ResultKind::Trucks,
            5 => ResultKind::Wiped,
            6 => ResultKind::Repair,
            _ => return Err(invalid("invalid ED convoy status")),
        };
        let cleared = u64::from_le_bytes(take(&mut data)?);
        let repaired = u64::from_le_bytes(take(&mut data)?);
        let decision = u64::from_le_bytes(take(&mut data)?);
        let timer = u64::from_le_bytes(take(&mut data)?);
        let mut points = [Pos { x: 0, y: 0 }; 12];
        for p in &mut points {
            p.x = u16::from_le_bytes(take(&mut data)?);
            p.y = u16::from_le_bytes(take(&mut data)?);
        }
        if !data.is_empty() {
            return Err(invalid("trailing ED escort state"));
        }
        Self {
            points,
            tick: w.tick(),
            cleared,
            repaired,
            decision,
            result,
            timer,
            aim,
            trucks: w.ed3_trucks(),
        }
        .validated(w)
    }
    fn validated(self, w: &World) -> io::Result<Self> {
        if !w.ed3()
            || self.tick > u64::from(u32::MAX) * TICKS_PER_TURN as u64
            || self.cleared > self.tick
            || self.repaired > self.tick
            || self.decision > self.tick
            || self.points.iter().any(|&p| !w.standable(p))
            || self.cleared != 0 && !due(self.cleared, 66, 101)
            || self.repaired != 0
                && (self.cleared == 0
                    || self.repaired > self.cleared + REPAIR_POLL
                    || !due(self.repaired, self.cleared + 21, 101))
            || (self.result == ResultKind::Running) != (self.decision == 0)
            || self.decision != 0 && !self.poll(self.decision)
            || self
                .result_tick()
                .is_some_and(|end| self.tick - end >= TICKS_PER_TURN as u64)
        {
            return Err(invalid("invalid ED escort schedule"));
        }
        let (crew, convoy, wave_units) = w.ed3_groups();
        let end = self.result_tick().unwrap_or(self.tick);
        let first = self.repaired + 21;
        let waves =
            if self.repaired == 0 || first > end || self.decision != 0 && self.decision <= first {
                0
            } else {
                1 + (end - first) / INTERVAL
            };
        let allies = w
            .ed3_ally_ids()
            .ok_or_else(|| invalid("missing ED allies"))?;
        let (alive, arrived) = self.convoy_counts(w);
        let valid_result = match self.result {
            ResultKind::Running => self.repair_deadline().is_none_or(|t| self.tick < t),
            ResultKind::Repair => self.repair_deadline() == Some(self.decision),
            ResultKind::Won => self.escorting() && arrived >= 4,
            ResultKind::Trucks => self.escorting() && alive < 4,
            ResultKind::Base => !crew && own(w).filter(|u| u.is_outpost()).count() < 3,
            ResultKind::Allies => crew && !convoy && allies.iter().any(|&id| w.unit(id).is_none()),
            ResultKind::Wiped => own(w).next().is_none(),
        };
        if !valid_result
            || crew != (self.cleared != 0)
            || convoy != self.escorting()
            || self.sites().into_iter().zip(allies).any(|(p, id)| {
                w.unit(id)
                    .is_some_and(|u| !u.occupies(p) || self.repaired != 0 && w.disabled(u))
            })
            || u64::from(wave_units) > waves * 32
            || self.timer
                != if waves == 0 {
                    0
                } else {
                    first + waves * INTERVAL
                }
            || self.aim
                != if waves == 0 {
                    0
                } else {
                    (((w.random_state() >> 16) & 0x7fff) % 3) as u8
                }
        {
            return Err(invalid("inconsistent ED escort state"));
        }
        Ok(self)
    }
}
