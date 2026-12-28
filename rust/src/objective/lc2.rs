//! LC assault. The timer is global and continues through the loss wait.
//! Normal difficulty gives ED 20,000 credits. Its preplaced buildings
//! are static, so the low-funds grant (<1000) cannot fire.
use crate::session::{TICKS_PER_TURN, invalid, take};
use crate::world::{Player, Pos, World};
use std::io;

const ATTACK: u64 = 6094;
const WAIT: u64 = 51;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Lc2 {
    points: [Pos; 2],
    tick: u64,
    decision: u64,
    lost: bool,
    aim: u8,
}

fn poll(t: u64) -> bool {
    t >= 195 && (t - 195).is_multiple_of(201)
}

impl Lc2 {
    pub(crate) fn new(w: &World, points: [Pos; 2]) -> io::Result<Self> {
        Self {
            points,
            tick: 0,
            decision: 0,
            lost: false,
            aim: 0,
        }
        .validated(w)
    }
    pub fn enemy_ai(self) -> bool {
        self.tick >= 3
    }
    pub fn enabled(self) -> bool {
        self.tick >= 94
    }
    pub fn timer(self) -> u64 {
        if self.enabled() { ATTACK } else { 0 }
    }
    pub fn goal(self) -> u8 {
        if self.lost {
            2
        } else {
            u8::from(self.decision != 0)
        }
    }
    pub fn result_tick(self) -> Option<u64> {
        if self.decision == 0 {
            return None;
        }
        let end = self
            .decision
            .checked_add(if self.lost { WAIT } else { 0 })?;
        (end <= self.tick).then_some(end)
    }
    pub fn outcome(self) -> Option<bool> {
        self.result_tick().map(|_| !self.lost)
    }
    pub fn target(self) -> Option<Pos> {
        (self.result_tick().unwrap_or(self.tick) >= ATTACK)
            .then(|| self.points[usize::from(self.aim)])
    }
    pub(super) fn description(self) -> String {
        match self.goal() {
            1 => "LC victory - ED base destroyed",
            2 => "LC defeat - base lost",
            _ => "LC assault - destroy all ED buildings",
        }
        .into()
    }
    pub(super) fn step(&mut self, w: &mut World) {
        let Some(t) = w.tick().checked_add(1) else {
            return;
        };
        self.tick = t;
        if self.result_tick().is_some_and(|end| end < t) {
            return;
        }
        if self.decision == 0 && poll(t) {
            self.lost = w.conquest_counts(Player(1)).1 == 0;
            if self.lost || w.conquest_counts(Player(0)).1 == 0 {
                self.decision = t;
            }
        }
        if t.is_multiple_of(ATTACK) {
            self.aim = (w.draw_random() % 2) as u8;
            w.lc_rally(self.points[usize::from(self.aim)]);
        }
    }

    pub(super) fn encode(self) -> Vec<u8> {
        let mut b = vec![10, self.aim, u8::from(self.lost)];
        b.extend(self.decision.to_le_bytes());
        for at in self.points {
            b.extend(at.x.to_le_bytes());
            b.extend(at.y.to_le_bytes());
        }
        b
    }
    pub(super) fn decode(mut data: &[u8], w: &World) -> io::Result<Self> {
        let [aim, lost] = take(&mut data)?;
        let decision = u64::from_le_bytes(take(&mut data)?);
        let mut points = [Pos { x: 0, y: 0 }; 2];
        for at in &mut points {
            at.x = u16::from_le_bytes(take(&mut data)?);
            at.y = u16::from_le_bytes(take(&mut data)?);
        }
        if lost > 1 || !data.is_empty() {
            return Err(invalid("invalid LC assault state"));
        }
        Self {
            points,
            tick: w.tick(),
            decision,
            lost: lost == 1,
            aim,
        }
        .validated(w)
    }
    fn validated(self, w: &World) -> io::Result<Self> {
        let lc = w.conquest_counts(Player(1)).1;
        let ed = w.conquest_counts(Player(0)).1;
        let expected = if self.result_tick().unwrap_or(self.tick) < ATTACK {
            0
        } else {
            ((w.random_state() >> 16) & 1) as u8
        };
        if !w.lc2()
            || self.points.iter().any(|p| !w.standable(*p))
            || self.aim != expected
            || !w.valid_lc_waves(0, self.target(), false)
            || self.tick == 0 && (lc == 0 || ed == 0)
            || self.decision == 0 && self.lost
            || self.decision != 0
                && (!poll(self.decision)
                    || self.decision > self.tick
                    || (lc == 0) != self.lost
                    || !self.lost && ed != 0)
            || self
                .result_tick()
                .is_some_and(|end| self.tick - end >= TICKS_PER_TURN as u64)
        {
            return Err(invalid("inconsistent LC assault objective"));
        }
        Ok(self)
    }
}
