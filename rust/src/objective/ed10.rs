//! LS_ED_M10. A final victory calls TellCampaign(10, 4) and EndMission(0).
//! Only event 12 (structure lost) can stop the periodic reinforcements.
use super::{ENEMY, HUMAN};
use crate::{
    session::{TICKS_PER_TURN, invalid, take},
    world::{Player, World},
};
use std::io;

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Ed10 {
    tick: u32,
    decision: u32,
    result: u8,
    dirty: bool,
    stopped: bool,
}
fn poll(t: u32) -> bool {
    t >= 1326 && (t - 1326).is_multiple_of(101)
}
impl Ed10 {
    pub(crate) fn new(w: &World) -> io::Result<Self> {
        Self::default().validate(w)
    }
    pub fn enabled(self) -> [bool; 1] {
        [self.controls()]
    }
    pub fn controls(self) -> bool {
        self.tick >= 1324
    }
    pub fn enemy_ai(self) -> bool {
        self.tick >= 3
    }
    pub fn may_order(self, p: Player) -> bool {
        match p {
            HUMAN => self.controls(),
            ENEMY => self.enemy_ai(),
            _ => false,
        }
    }
    pub fn goals(self) -> [u8; 1] {
        [self.result]
    }
    pub fn timers(self) -> [u32; 2] {
        let reveal = if (3..1313).contains(&self.tick) {
            20
        } else {
            0
        };
        let wave = if self.controls() && !self.stopped {
            15824 + (self.tick - 1324) / 14500 * 14500
        } else {
            0
        };
        [reveal, wave]
    }
    fn end(self) -> u32 {
        self.decision + if self.result == 2 { 21 } else { 0 }
    }
    pub fn result_tick(self) -> Option<u64> {
        (self.result != 0 && self.tick >= self.end()).then_some(self.end().into())
    }
    pub fn outcome(self) -> Option<bool> {
        self.result_tick().map(|_| self.result == 1)
    }
    pub(super) fn description(self) -> String {
        match self.result {
            1 => "ED campaign complete",
            2 => "ED defeat - no forces remain",
            _ if !self.controls() => "ED - surveying LC strongholds",
            _ => "ED - eliminate all LC vehicles and buildings",
        }
        .into()
    }
    pub(super) fn step(&mut self, w: &mut World) {
        if self.outcome().is_some() {
            return;
        }
        let wave = self.timers()[1];
        self.tick += 1;
        let t = self.tick;
        if self.result == 0 && poll(t) && std::mem::take(&mut self.dirty) {
            self.result = if w.conquest_counts(HUMAN) == (0, 0) {
                2
            } else if w.conquest_counts(ENEMY) == (0, 0) {
                1
            } else {
                0
            };
            if self.result != 0 {
                self.decision = t;
            }
        }
        if self.timers()[0] != 0 && t.is_multiple_of(20) {
            for i in 0..12 {
                w.show_ed_area(w.ed10_point(i).expect("ED10 camera"), 8);
            }
        }
        if t == 1324 {
            self.stopped = false;
        }
        if t == wave {
            w.ed10_wave();
        }
    }
    pub(super) fn after_step(&mut self, w: &World, loss: bool) {
        self.dirty |= loss && self.result == 0;
        if w.ed10_building_loss() && w.conquest_counts(ENEMY).1 < 10 {
            self.stopped = true
        }
    }
    pub(super) fn encode(self) -> Vec<u8> {
        let mut b = vec![33, self.result, self.dirty.into(), self.stopped.into()];
        b.extend(self.decision.to_le_bytes());
        b
    }
    pub(super) fn decode(mut b: &[u8], w: &World) -> io::Result<Self> {
        let [result, dirty, stopped] = take(&mut b)?;
        let decision = u32::from_le_bytes(take(&mut b)?);
        if !b.is_empty() || result > 2 || dirty > 1 || stopped > 1 || decision > i32::MAX as u32 {
            return Err(invalid("invalid ED10 state"));
        }
        let mut g = Self {
            tick: w.tick().try_into().map_err(|_| invalid("ED10 clock"))?,
            result,
            decision,
            dirty: dirty == 1,
            stopped: stopped == 1,
        };
        if result != 0 {
            g.tick = g.tick.min(g.end())
        }
        g.validate(w)
    }
    fn validate(self, w: &World) -> io::Result<Self> {
        let lc = w.conquest_counts(ENEMY);
        let ed = w.conquest_counts(HUMAN);
        if !w.ed10()
            || !w.tracks_exploration()
            || self.tick > i32::MAX as u32
            || w.tick()
                .checked_sub(self.tick.into())
                .is_none_or(|n| n >= TICKS_PER_TURN as u64)
            || self.decision > self.tick
            || (self.result == 0) != (self.decision == 0)
            || self.decision != 0 && !poll(self.decision)
            || self.dirty && (self.result != 0 || w.lost_units() == 0)
            || !self.stopped && !w.ed10_issued_through(self.tick)
            || self.stopped && lc.1 >= 10
            || self.result == 1 && (lc != (0, 0) || ed == (0, 0))
            || self.result == 2 && ed != (0, 0)
            || self.result == 0 && !self.dirty && (ed == (0, 0) || lc == (0, 0))
        {
            return Err(invalid("inconsistent ED10 state"));
        }
        Ok(self)
    }
}
