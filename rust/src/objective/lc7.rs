//! DS LC slot six. The empty landing deadline runs before the flyby.
//! Event 10 (pick up the artefact) switches state without waking the VM:
//! an early pickup may therefore skip the flyby and hostile AI entirely.
use super::{ENEMY as ED, HUMAN as LC};
use crate::session::{TICKS_PER_TURN, invalid, take};
use crate::world::{Building, Player, World};
use std::io;
const FLYBY: u32 = 6075;
const OBSERVE: u32 = 6116;
const PERIOD: u32 = 12000;
#[derive(Debug, Default, Clone, Copy, Eq, PartialEq)]
pub struct Lc7 {
    tick: u32,
    observed: u32,
    pickup: u32,
    cleared: u32,
    failed: u32,
    failure: u8,
    dirty: bool,
}
fn due(t: u32, first: u32, period: u32) -> bool {
    t.checked_sub(first)
        .is_some_and(|v| v.is_multiple_of(period))
}
fn next(t: u32, first: u32, period: u32) -> u32 {
    if t < first {
        first
    } else {
        t + period - (t - first) % period
    }
}
impl Lc7 {
    pub(crate) fn new(w: &World) -> io::Result<Self> {
        Self::default().validate(w)
    }
    // The native pickup handler jumps out of the camera state. Restore
    // controls here too, otherwise a pickup mid-flyby locks out the player.
    pub fn controls(self) -> bool {
        self.tick == 0
            || self.tick >= 34
                && (self.tick < FLYBY || self.failure == 3 || self.pickup != 0 || self.enemy_ai())
    }
    pub fn enemy_ai(self) -> bool {
        self.observed != 0
            && self.tick >= self.observed + 21
            && (self.pickup == 0 || self.pickup >= self.observed + 21)
    }
    pub fn may_order(self, p: Player) -> bool {
        match p {
            LC => self.controls(),
            ED => self.enemy_ai(),
            _ => false,
        }
    }
    pub fn enabled(self) -> [bool; 3] {
        [self.tick >= 34; 3]
    }
    pub fn goals(self) -> [u8; 3] {
        let mut goals = [
            u8::from(self.cleared != 0),
            u8::from(self.pickup != 0),
            u8::from(self.pickup != 0),
        ];
        if matches!(self.failure, 1 | 2) {
            goals[usize::from(self.failure)] = 2;
        }
        goals
    }
    pub fn timers(self) -> [u32; 4] {
        if self.tick < 3 {
            return [0; 4];
        }
        // When state 7 wins directly it never clears timer 3.
        let wave = self.enemy_ai()
            && (self.cleared == 0 || self.pickup != 0 && self.pickup < self.cleared);
        [
            if self.tick < 6000 || self.failure == 3 {
                6000
            } else {
                0
            },
            if self.enemy_ai() { 600 } else { 0 },
            if self.tick < 65000 { 65000 } else { 0 },
            if wave {
                next(self.tick, self.observed + 21 + PERIOD, PERIOD)
            } else {
                0
            },
        ]
    }
    fn end(self) -> Option<u32> {
        if self.failed != 0 {
            Some(self.failed + if self.failure == 3 { 75 } else { 51 })
        } else if self.cleared != 0 && self.pickup != 0 {
            Some(self.cleared.max(self.pickup))
        } else {
            None
        }
    }
    pub fn result_tick(self) -> Option<u64> {
        self.end().filter(|&end| end <= self.tick).map(u64::from)
    }
    pub fn outcome(self) -> Option<bool> {
        self.result_tick().map(|_| self.failure == 0)
    }
    pub(super) fn description(self) -> String {
        match (self.failure, self.cleared != 0, self.pickup != 0) {
            (1, ..) => "LC defeat - no surviving units or facilities",
            (2, ..) => "LC defeat - research facility destroyed",
            (3, ..) => "LC defeat - no foothold by tick 6000",
            (_, true, true) => "LC victory - artefact recovered and ED base cleared",
            (_, true, false) => "LC - retrieve the artefact and protect the labs",
            (_, false, true) => "LC - destroy the ED base",
            _ => "LC - land facilities, destroy the ED base and retrieve the artefact",
        }
        .into()
    }
    fn first_poll(self) -> u32 {
        if self.enemy_ai() {
            self.observed + 21 + 201
        } else if self.pickup == 0 {
            u32::MAX
        } else if self.pickup < FLYBY {
            next(self.pickup, 45, 201)
        } else {
            next(self.pickup, OBSERVE, 21)
        }
    }
    fn fail(&mut self, reason: u8) {
        self.failed = self.tick;
        self.failure = reason;
    }
    fn check(&mut self, w: &World) {
        if self.pickup == 0 && !w.lc7_labs() {
            self.fail(2)
        } else if std::mem::take(&mut self.dirty) {
            if w.conquest_counts(LC) == (0, 0) {
                self.fail(1)
            } else if self.cleared == 0 && w.conquest_counts(ED).1 == 0 {
                self.cleared = self.tick
            }
        }
    }
    pub(super) fn step(&mut self, w: &mut World) {
        if self.outcome().is_some() {
            return;
        }
        self.tick += 1;
        let t = self.tick;
        if t == 1 {
            w.show_lc_area(w.lc7_point(11).expect("LC landing"), 10);
        }
        if self.failed == 0 {
            if t == FLYBY && self.pickup == 0 {
                w.trace_scout();
            }
            if self.observed == 0 && self.pickup == 0 && t > FLYBY {
                w.route_scout();
            }
            if self.observed == 0 && self.pickup == 0 && due(t, OBSERVE, 21) {
                let scout = w.lc7_scout().and_then(|id| w.unit(id)).map(|u| u.pos());
                if let Some(at) = scout {
                    w.show_lc_area(at, 1)
                }
                if scout.is_none() || scout == w.lc7_point(2) {
                    self.observed = t;
                }
            }
            if due(t, self.first_poll(), 201) {
                self.check(w);
            }
        }
        if t == 6000 && w.conquest_counts(LC) == (0, 0) {
            self.fail(3);
        }
        if self.enemy_ai()
            && due(t, self.observed + 21 + PERIOD, PERIOD)
            && (self.cleared == 0 || self.pickup != 0 && self.pickup < self.cleared)
        {
            w.lc7_wave();
        }
    }
    pub(super) fn after_step(&mut self, w: &World, loss: bool) {
        if self.outcome().is_some() {
            return;
        }
        self.dirty |= loss;
        if self.pickup == 0
            && w.lc7_point(10)
                .and_then(|at| w.unit_at(at))
                .is_some_and(|u| u.player() == LC && u.building().is_none())
        {
            self.pickup = self.tick;
            self.failed = 0;
            self.failure = 0;
        }
    }
    pub(super) fn encode(self) -> Vec<u8> {
        let mut b = vec![23, self.failure, u8::from(self.dirty)];
        for n in [self.observed, self.pickup, self.cleared, self.failed] {
            b.extend(n.to_le_bytes());
        }
        b
    }
    pub(super) fn decode(mut b: &[u8], w: &World) -> io::Result<Self> {
        let [failure, dirty] = take(&mut b)?;
        let mut field = || take(&mut b).map(u32::from_le_bytes);
        let mut g = Self {
            tick: w
                .tick()
                .try_into()
                .map_err(|_| invalid("LC7 tick overflow"))?,
            observed: field()?,
            pickup: field()?,
            cleared: field()?,
            failed: field()?,
            failure,
            dirty: dirty == 1,
        };
        if dirty > 1
            || !b.is_empty()
            || [g.tick, g.failed, g.pickup, g.observed, g.cleared]
                .into_iter()
                .any(|n| n > i32::MAX as u32)
        {
            return Err(invalid("invalid LC7 state"));
        }
        if let Some(t) = g.end() {
            g.tick = g.tick.min(t);
        }
        g.validate(w)
    }
    fn validate(self, w: &World) -> io::Result<Self> {
        let poll = |t| due(t, self.first_poll(), 201);
        if !w.lc7()
            || !w.tracks_exploration()
            || w.tick()
                .checked_sub(self.tick.into())
                .is_none_or(|n| n >= TICKS_PER_TURN as u64)
            || [self.observed, self.pickup, self.cleared, self.failed]
                .into_iter()
                .any(|n| n > self.tick)
            || self.dirty && w.lost_units() == 0
            || self.pickup != 0 && !w.produced_at_least(Building::Factory, 1)
            || self.observed != 0
                && (!due(self.observed, OBSERVE, 21)
                    || self.pickup != 0 && self.pickup < self.observed)
            || w.lc7_sent()
                && (self.tick < FLYBY
                    || self.failure == 3
                    || self.pickup != 0 && self.pickup < FLYBY)
            || self.cleared != 0
                && (!poll(self.cleared) || w.conquest_counts(ED).1 != 0 || w.lost_units() == 0)
            || match self.failure {
                0 => self.failed != 0,
                1 => !poll(self.failed) || w.lost_units() == 0,
                2 => !poll(self.failed) || w.lc7_labs() || self.pickup != 0,
                3 => self.failed != 6000,
                _ => true,
            }
        {
            return Err(invalid("inconsistent LC7 progress"));
        }
        Ok(self)
    }
}
