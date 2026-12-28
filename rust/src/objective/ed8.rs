//! LS_ED_M08. The first phase checks casualties at 101-tick polls.
//! During the second, a parked builder or ore carrier captures a center
//! at the poll. ECO events 3, 4 and 12 return state 9 without assigning
//! the next state. Honor their explicit failed goals instead of hanging.
use super::{ENEMY, HUMAN};
use crate::{
    session::{TICKS_PER_TURN, invalid, take},
    world::{Player, World},
};
use std::io;

#[derive(Clone, Copy, Debug, Eq, PartialEq, Default)]
pub struct Ed8 {
    tick: u32,
    cleared: u32,
    decision: u32,
    result: u8,
    dirty: bool,
}
fn poll(t: u32, start: u32) -> bool {
    t >= start && (t - start).is_multiple_of(101)
}
fn captured(w: &World) -> bool {
    w.ed8_centers().iter().all(|id| {
        id.and_then(|i| w.unit(i))
            .is_some_and(|u| u.player() == HUMAN)
    })
}
impl Ed8 {
    pub(crate) fn new(w: &World) -> io::Result<Self> {
        Self::default().validate(w)
    }
    pub fn controls(self) -> bool {
        self.tick >= 620 && (self.cleared == 0 || self.tick >= self.cleared + 234)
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
    pub fn goals(self) -> [u8; 3] {
        match self.result {
            1 => [1, 1, 1],
            2 => [2, 0, 0],
            3 => [self.enabled()[2] as u8, 2, 0],
            4 => [1, 0, 2],
            _ => [self.enabled()[2] as u8, 0, 0],
        }
    }
    pub fn enabled(self) -> [bool; 3] {
        [
            self.tick >= 620,
            self.tick >= 620,
            self.cleared > 0 && self.tick >= self.cleared + 234,
        ]
    }
    pub fn countdown(self) -> u32 {
        (if self.cleared == 0 { 72000u32 } else { 82000 }).saturating_sub(self.tick)
    }
    pub fn timers(self) -> [u32; 5] {
        let mut t = [0; 5];
        if (3..609).contains(&self.tick) || self.cleared != 0 && self.tick < self.cleared + 223 {
            t[0] = 20;
        }
        if self.tick >= 620 {
            if self.cleared == 0 {
                t[1] = 16620 + (self.tick - 620) / 16000 * 16000;
                t[3] = 72000;
            }
            if self.result != 1 {
                t[4] = 82000;
            }
        }
        t
    }
    fn end(self) -> u32 {
        self.decision
            + if self.result == 2 && self.decision != 72000 {
                21
            } else {
                0
            }
    }
    pub fn result_tick(self) -> Option<u64> {
        (self.result != 0 && self.tick >= self.end()).then_some(self.end().into())
    }
    pub fn outcome(self) -> Option<bool> {
        self.result_tick().map(|_| self.result == 1)
    }
    pub(super) fn description(self) -> String {
        if let Some(win) = self.outcome() {
            return if win {
                "ED victory - all four centers secured"
            } else {
                "ED defeat - command centers lost or deadline missed"
            }
            .into();
        }
        if self.cleared == 0 {
            format!(
                "ED - destroy enemy buildings. Protect four centers. {} ticks left",
                self.countdown()
            )
        } else {
            format!(
                "ED - park a builder or carrier beside each command center. {} ticks left",
                self.countdown()
            )
        }
    }
    fn decide(&mut self, r: u8) {
        self.result = r;
        self.decision = self.tick;
        self.dirty = false;
    }
    pub(super) fn step(&mut self, w: &mut World) {
        if self.outcome().is_some() {
            return;
        }
        self.tick += 1;
        let t = self.tick;
        if self.result == 0 {
            if self.cleared == 0 {
                if poll(t, 622) && std::mem::take(&mut self.dirty) {
                    if w.conquest_counts(HUMAN).1 == 0 {
                        self.decide(2)
                    } else if w.conquest_counts(ENEMY).1 == 0 {
                        self.cleared = t;
                    }
                }
                if t == 72000 && self.cleared == 0 {
                    self.decide(2)
                }
            } else if poll(t, self.cleared + 236) {
                w.ed8_capture();
                if captured(w) {
                    self.decide(1)
                }
            }
            if t == 82000 && self.result == 0 {
                self.decide(4)
            }
        }
        if self.timers()[0] != 0 && t.is_multiple_of(20) {
            for i in if self.cleared == 0 { 0..7 } else { 7..10 } {
                w.show_ed_area(w.ed8_point(i).expect("ED8 camera"), 8);
            }
        }
        if self.cleared == 0 && t >= 16620 && (t - 620).is_multiple_of(16000) {
            w.ed8_wave();
        }
    }
    pub(super) fn after_step(&mut self, w: &World, loss: bool) {
        if self.result == 0 && loss {
            if w.ed8_centers().contains(&None) {
                self.decide(3)
            } else if self.cleared == 0 {
                self.dirty = true;
            }
        }
    }
    pub(super) fn encode(self) -> Vec<u8> {
        let mut b = vec![27, self.dirty as u8, self.result];
        b.extend(self.cleared.to_le_bytes());
        b.extend(self.decision.to_le_bytes());
        b
    }
    pub(super) fn decode(mut b: &[u8], w: &World) -> io::Result<Self> {
        let [dirty, result] = take(&mut b)?;
        let cleared = u32::from_le_bytes(take(&mut b)?);
        let decision = u32::from_le_bytes(take(&mut b)?);
        if !b.is_empty() || dirty > 1 || result > 4 || cleared >= 72000 || decision > 82000 {
            return Err(invalid("invalid ED8 state"));
        }
        let mut g = Self {
            tick: u32::try_from(w.tick()).map_err(|_| invalid("ED8 clock"))?,
            decision,
            cleared,
            result,
            dirty: dirty == 1,
        };
        if result != 0 {
            g.tick = g.tick.min(g.end());
        }
        g.validate(w)
    }
    fn validate(self, w: &World) -> io::Result<Self> {
        let t = self.tick;
        if !w.ed8()
            || !w.tracks_exploration()
            || t > 82000
            || w.tick()
                .checked_sub(t.into())
                .is_none_or(|n| n >= TICKS_PER_TURN as u64)
            || !w.ed8_dates_match(if self.cleared == 0 {
                t
            } else {
                self.cleared - 1
            })
            || self.cleared > t
            || self.cleared != 0 && (!poll(self.cleared, 622) || w.conquest_counts(ENEMY).1 != 0)
            || self.decision > t
            || (self.decision == 0) != (self.result == 0)
            || self.dirty && (self.result != 0 || self.cleared != 0 || w.lost_units() == 0)
            || w.ed8_centers().contains(&None) != (self.result == 3)
            || !self.enabled()[2]
                && w.ed8_centers()
                    .iter()
                    .flatten()
                    .any(|&id| w.unit(id).is_some_and(|u| u.player() == HUMAN))
            || match self.result {
                0 => self.countdown() == 0 || captured(w),
                1 => self.cleared == 0 || !poll(t, self.cleared + 236) || !captured(w),
                2 => {
                    self.cleared != 0
                        || self.decision != 72000
                            && (!poll(self.decision, 622) || w.lost_units() == 0)
                }
                3 => w.lost_units() == 0,
                4 => t != 82000 || self.cleared == 0 || captured(w),
                _ => true,
            }
        {
            return Err(invalid("inconsistent ED8 state"));
        }
        Ok(self)
    }
}
