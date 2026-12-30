//! LS_ED_M09. Poll for both radars, play the second camera pass, then
//! insert the constructor. Event 12 disables attacks below five LC sites.
use super::{ENEMY, HUMAN};
use crate::{
    session::{TICKS_PER_TURN, invalid, take},
    world::{Player, World},
};
use std::io;

const BUILDER_DELAY: u32 = 624;

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Ed9 {
    tick: u32,
    placed: u32,
    decision: u32,
    result: u8,
    dirty: bool,
    stopped: bool,
}
fn poll(t: u32, s: u32) -> bool {
    t >= s && (t - s).is_multiple_of(101)
}
impl Ed9 {
    pub(crate) fn new(w: &World) -> io::Result<Self> {
        Self::default().validate(w)
    }
    pub fn controls(self) -> bool {
        self.tick >= 721 && (self.placed == 0 || self.tick >= self.placed + 635)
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
    pub fn enabled(self) -> [bool; 4] {
        let next = self.placed != 0 && self.tick >= self.placed + 635;
        [self.tick >= 721, self.tick >= 721, next, next]
    }
    pub fn goals(self) -> [u8; 4] {
        let radar = u8::from(self.enabled()[2]);
        match self.result {
            1 => [1; 4],
            2 => [2, 0, 0, 0],
            3 => [1, 1, 2, 0],
            4 => [1, 1, 0, 2],
            _ => [radar, radar, 0, 0],
        }
    }
    pub fn timers(self) -> [u32; 4] {
        let reveal = (3..710).contains(&self.tick)
            || self.placed != 0 && self.tick < self.placed + BUILDER_DELAY;
        let wave = if self.tick >= 6200 && !self.stopped {
            17700 + ((self.tick - 6200) / 11500) * 11500
        } else {
            0
        };
        [
            if reveal { 20 } else { 0 },
            wave,
            0,
            if (721..6200).contains(&self.tick) {
                6200
            } else {
                0
            },
        ]
    }
    fn end(self) -> u32 {
        self.decision + if self.result == 1 { 0 } else { 21 }
    }
    pub fn result_tick(self) -> Option<u64> {
        (self.result != 0 && self.tick >= self.end()).then_some(self.end().into())
    }
    pub fn outcome(self) -> Option<bool> {
        self.result_tick().map(|_| self.result == 1)
    }
    pub(super) fn description(self) -> String {
        match self.result {
            1 => "ED victory - LC headquarters captured",
            2 => "ED defeat - radar lost",
            3 => "ED defeat - headquarters destroyed",
            4 => "ED defeat - no forces remain",
            _ if !self.controls() => "ED - briefing in progress",
            _ if self.enabled()[2] => {
                "ED - park a builder or carrier beside the neutral LC headquarters"
            }
            _ => "ED - escort both radars to the marked point",
        }
        .into()
    }
    fn decide(&mut self, result: u8) {
        self.result = result;
        self.decision = self.tick;
    }
    pub(super) fn step(&mut self, w: &mut World) {
        if self.outcome().is_some() {
            return;
        }
        self.tick += 1;
        let t = self.tick;
        if self.result == 0 {
            if self.placed == 0 {
                if poll(t, 723) {
                    if std::mem::take(&mut self.dirty) && w.ed9_radars().contains(&None) {
                        self.decide(2)
                    } else if w.ed9_positioned() == [true; 2] {
                        self.placed = t
                    }
                }
            } else if t == self.placed + BUILDER_DELAY {
                w.ed9_builder()
            } else if poll(t, self.placed + 637) {
                if std::mem::take(&mut self.dirty) && w.conquest_counts(HUMAN) == (0, 0) {
                    self.decide(4)
                } else if w.ed9_hq().is_none() {
                    self.decide(3)
                } else {
                    w.ed9_capture();
                    if w.ed9_captured() {
                        self.decide(1)
                    }
                }
            }
        }
        if t == 6200 {
            self.stopped = false;
        }
        if self.timers()[0] != 0 && t.is_multiple_of(20) {
            let (range, radius) = if self.placed == 0 {
                (20..=25, 11)
            } else {
                (26..=31, 7)
            };
            for i in range {
                w.show_ed_area(w.ed9_point(i).expect("ED9 camera"), radius);
            }
        }
        if !self.stopped && t >= 17700 && (t - 6200).is_multiple_of(11500) {
            w.ed9_wave();
        }
    }
    pub(super) fn after_step(&mut self, w: &World, loss: bool) {
        if loss {
            if self.result == 0 {
                self.dirty = true
            }
            if w.conquest_counts(ENEMY).1 < 5 {
                self.stopped = true
            }
        }
    }
    pub(super) fn encode(self) -> Vec<u8> {
        let mut b = vec![
            30,
            self.result,
            u8::from(self.dirty),
            u8::from(self.stopped),
        ];
        b.extend(self.placed.to_le_bytes());
        b.extend(self.decision.to_le_bytes());
        b
    }
    pub(super) fn decode(mut b: &[u8], w: &World) -> io::Result<Self> {
        let [result, dirty, stopped] = take(&mut b)?;
        let placed = u32::from_le_bytes(take(&mut b)?);
        let decision = u32::from_le_bytes(take(&mut b)?);
        if !b.is_empty()
            || result > 4
            || dirty > 1
            || stopped > 1
            || placed > i32::MAX as u32
            || decision > i32::MAX as u32
        {
            return Err(invalid("invalid ED9 state"));
        }
        let mut g = Self {
            tick: w.tick().try_into().map_err(|_| invalid("ED9 clock"))?,
            decision,
            result,
            placed,
            dirty: dirty == 1,
            stopped: stopped == 1,
        };
        if result != 0 {
            g.tick = g.tick.min(g.end())
        }
        g.validate(w)
    }
    fn validate(self, w: &World) -> io::Result<Self> {
        let t = self.tick;
        if !w.ed9()
            || !w.tracks_exploration()
            || t > i32::MAX as u32
            || w.tick()
                .checked_sub(t.into())
                .is_none_or(|n| n >= TICKS_PER_TURN as u64)
            || self.placed > t
            || self.placed != 0 && !poll(self.placed, 723)
            || w.has_constructor() != (self.placed != 0 && t >= self.placed + BUILDER_DELAY)
            || w.has_constructor()
                && w.ed_delivered(u64::from(self.placed + BUILDER_DELAY))
                    .is_err()
            || self.decision > t
            || (self.result == 0) != (self.decision == 0)
            || self.dirty && (self.result != 0 || w.lost_units() == 0)
            || self.stopped && w.conquest_counts(ENEMY).1 >= 5
            || (self.result == 1) != w.ed9_captured()
            || self.result == 2
                && (self.placed != 0
                    || !poll(self.decision, 723)
                    || !w.ed9_radars().contains(&None))
            || matches!(self.result, 1 | 3 | 4)
                && (self.placed == 0 || !poll(self.decision, self.placed + 637))
            || self.result == 3 && w.ed9_hq().is_some()
            || self.result == 4 && w.conquest_counts(HUMAN) != (0, 0)
            || self.placed == 0 && self.result == 0 && !self.dirty && w.ed9_radars().contains(&None)
        {
            return Err(invalid("inconsistent ED9 state"));
        }
        Ok(self)
    }
}
