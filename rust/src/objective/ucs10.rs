//! LS_UCS_M10. The script wakes every 101 ticks and declares timeout via event 2.
use super::{ENEMY, HUMAN};
use crate::session::{TICKS_PER_TURN, invalid, take};
use crate::world::{Player, World};
use std::io;
const ED: Player = Player(2);
const LC: Player = Player(3);
const DEADLINE: u32 = 90_000;
const POLL: u32 = 808;
fn poll(t: u32) -> bool {
    t >= POLL && (t - POLL).is_multiple_of(101)
}
fn wake(t: u32) -> u32 {
    if t < 3 {
        3
    } else if t < 204 {
        204
    } else if t < 505 {
        505
    } else if t < 806 {
        806
    } else if t < POLL {
        POLL
    } else {
        t + 101 - (t - POLL) % 101
    }
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Ucs10 {
    tick: u32,
    won: u32,
    pc: u32,
    ed_lost: u32,
    lc_lost: u32,
}
impl Ucs10 {
    pub(crate) fn new(w: &World) -> io::Result<Self> {
        Self::default().validated(w)
    }
    fn end(self) -> u32 {
        if self.won != 0 {
            self.won
        } else if self.ed_lost != 0 {
            self.ed_lost + 21
        } else if self.lc_lost != 0 {
            self.lc_lost + 21
        } else if self.pc != 0 {
            wake(self.pc.min(DEADLINE))
        } else {
            wake(DEADLINE)
        }
    }
    pub fn controls(self) -> bool {
        self.tick >= 806 && (self.pc == 0 || self.pc >= 806)
    }
    pub fn enemy_ai(self) -> bool {
        self.tick >= 3 && (self.pc == 0 || self.pc >= 3)
    }
    pub fn may_order(self, p: Player) -> bool {
        match p {
            ENEMY | ED | LC => self.enemy_ai(),
            HUMAN => self.controls(),
            _ => false,
        }
    }
    pub fn goals(self) -> [u8; 4] {
        if self.won != 0 {
            [1; 4]
        } else {
            [
                2 * u8::from(self.pc != 0),
                2 * u8::from(self.lc_lost != 0),
                2 * u8::from(self.ed_lost != 0),
                0,
            ]
        }
    }
    pub fn enabled(self) -> [bool; 4] {
        [self.controls(); 4]
    }
    pub fn timers(self) -> [u32; 4] {
        if !self.controls() {
            return [0; 4];
        }
        let mut timers = [
            6000,
            100,
            DEADLINE,
            if self.tick < 60000 { 60000 } else { 0 },
        ];
        if self.won != 0 {
            timers[..3].fill(0);
        }
        timers
    }
    pub fn remaining(self) -> u32 {
        DEADLINE.saturating_sub(self.tick)
    }
    pub fn result_tick(self) -> Option<u64> {
        let t = self.end();
        (self.tick >= t).then_some(t.into())
    }
    pub fn outcome(self) -> Option<bool> {
        self.result_tick().map(|_| self.won != 0)
    }
    pub(super) fn description(self) -> String {
        if self.won != 0 {
            "UCS victory - Golan destroyed"
        } else if self.pc != 0 {
            "UCS defeat - commander destroyed"
        } else if self.ed_lost != 0 {
            "UCS defeat - ED base lost"
        } else if self.lc_lost != 0 {
            "UCS defeat - LC base lost"
        } else if self.tick >= DEADLINE {
            "UCS defeat - time expired"
        } else {
            return format!(
                "Protect commander, ED and LC - destroy Golan   {} ticks",
                self.remaining()
            );
        }
        .into()
    }
    pub(super) fn step(&mut self, w: &mut World) {
        if self.outcome().is_some() {
            return;
        }
        self.tick += 1;
        let t = self.tick;
        if t == 3 && self.pc == 0 {
            for i in 1..=3 {
                if let Some(at) = w.ucs10_point(i) {
                    w.show_player_area(at, 30);
                }
            }
        }
        if self.pc == 0
            && self.ed_lost == 0
            && self.lc_lost == 0
            && t <= DEADLINE
            && poll(t)
            && w.lost_units() > 0
        {
            if w.conquest_counts(ED).1 == 0 {
                self.ed_lost = t;
            } else if w.conquest_counts(LC).1 == 0 {
                self.lc_lost = t;
            } else if w.conquest_counts(ENEMY) == (0, 0) {
                self.won = t;
            }
        }
        if t.is_multiple_of(6000) && self.won == 0 {
            w.ucs9_wave();
        }
    }
    pub(super) fn after_step(&mut self, w: &World, loss: bool) {
        if loss && self.outcome().is_none() && self.pc == 0 && w.ucs9_commander().is_none() {
            self.pc = self.tick;
        }
    }
    pub(super) fn encode(self) -> Vec<u8> {
        let mut out = vec![31];
        for d in [self.won, self.pc, self.ed_lost, self.lc_lost] {
            out.extend(d.to_le_bytes());
        }
        out
    }
    pub(super) fn decode(mut input: &[u8], w: &World) -> io::Result<Self> {
        let mut date = || -> io::Result<u32> {
            let d = u32::from_le_bytes(take(&mut input)?);
            if d > i32::MAX as u32 {
                return Err(invalid("invalid UCS10 date"));
            }
            Ok(d)
        };
        let mut s = Self {
            tick: w.tick().try_into().map_err(|_| invalid("UCS10 clock"))?,
            won: date()?,
            pc: date()?,
            ed_lost: date()?,
            lc_lost: date()?,
        };
        if !input.is_empty() {
            return Err(invalid("trailing UCS10 data"));
        }
        s.tick = s.tick.min(s.end());
        s.validated(w)
    }
    fn validated(self, w: &World) -> io::Result<Self> {
        if !w.ucs10()
            || !w.tracks_exploration()
            || self.tick > i32::MAX as u32
            || w.tick()
                .checked_sub(u64::from(self.tick))
                .is_none_or(|d| d >= TICKS_PER_TURN as u64)
            || [self.pc, self.won, self.ed_lost, self.lc_lost]
                .into_iter()
                .any(|t| t > self.tick)
            || self.won != 0
                && (!poll(self.won)
                    || self.pc != 0
                    || self.ed_lost != 0
                    || self.lc_lost != 0
                    || self.won > DEADLINE
                    || w.conquest_counts(ENEMY) != (0, 0))
            || self.pc != 0 && w.ucs9_commander().is_some()
            || self.outcome().is_none() && w.ucs9_commander().is_none() && self.pc == 0
            || self.lc_lost != 0
                && (!poll(self.lc_lost)
                    || self.lc_lost > DEADLINE
                    || w.conquest_counts(LC).1 != 0
                    || self.pc != 0 && self.pc < self.lc_lost)
            || self.ed_lost != 0
                && (self.lc_lost != 0
                    || self.ed_lost > DEADLINE
                    || !poll(self.ed_lost)
                    || w.conquest_counts(ED).1 != 0
                    || self.pc != 0 && self.pc < self.ed_lost)
        {
            return Err(invalid("inconsistent UCS10 objective"));
        }
        Ok(self)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn deadlines() {
        assert_eq!(wake(1), 3);
        assert_eq!(wake(120), 204);
        assert_eq!(wake(90000), 90092);
        let g = Ucs10 {
            tick: 90092,
            ..Default::default()
        };
        assert_eq!(g.outcome(), Some(false));
        assert_eq!(g.goals(), [0; 4]);
    }
}
