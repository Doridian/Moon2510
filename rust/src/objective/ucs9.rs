//! LS_UCS_M09. The commander's death redirects the next script wake;
//! losing the last ED site instead redirects the state on its 101-tick poll.
use super::{ENEMY, HUMAN};
use crate::session::{TICKS_PER_TURN, invalid, take};
use crate::world::{Player, World};
use std::io;
const ED: Player = Player(2);
const POLL: u32 = 106;
fn poll(t: u32) -> bool {
    t >= POLL && (t - POLL).is_multiple_of(101)
}
fn wake(t: u32) -> u32 {
    if t < 3 {
        3
    } else if t < 104 {
        104
    } else if t < POLL {
        POLL
    } else {
        t + 101 - (t - POLL) % 101
    }
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Ucs9 {
    tick: u32,
    won: u32,
    pc: u32,
    ed_lost: u32,
}
impl Ucs9 {
    pub(crate) fn new(w: &World) -> io::Result<Self> {
        Self::default().validated(w)
    }
    fn end(self) -> Option<u32> {
        if self.won != 0 {
            Some(self.won)
        } else if self.ed_lost != 0 {
            Some(self.ed_lost + 21)
        } else if self.pc != 0 {
            Some(wake(self.pc))
        } else {
            None
        }
    }
    pub fn controls(self) -> bool {
        self.tick >= 104 && (self.pc == 0 || self.pc >= 104)
    }
    pub fn enemy_ai(self) -> bool {
        self.tick >= 3
    }
    pub fn may_order(self, p: Player) -> bool {
        match p {
            ENEMY | ED => self.enemy_ai(),
            HUMAN => self.controls(),
            _ => false,
        }
    }
    pub fn goals(self) -> [u8; 3] {
        if self.won != 0 {
            [1; 3]
        } else {
            [
                2 * u8::from(self.pc != 0),
                2 * u8::from(self.ed_lost != 0),
                0,
            ]
        }
    }
    pub fn enabled(self) -> [bool; 3] {
        [self.controls(); 3]
    }
    pub fn timers(self) -> [u32; 4] {
        if !self.controls() {
            return [0; 4];
        }
        [
            if self.won != 0 {
                0
            } else if self.tick < 12000 {
                12000
            } else {
                6000
            },
            if self.tick < 6000 { 6000 } else { 0 },
            0,
            if self.tick < 60000 { 60000 } else { 0 },
        ]
    }
    pub fn result_tick(self) -> Option<u64> {
        self.end().filter(|&n| self.tick >= n).map(u64::from)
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
        } else {
            "UCS - protect commander and ED base, destroy Golan"
        }
        .into()
    }
    pub(super) fn step(&mut self, w: &mut World) {
        if self.outcome().is_some() {
            return;
        }
        self.tick += 1;
        let t = self.tick;
        if self.pc == 0 && self.ed_lost == 0 && poll(t) && w.lost_units() > 0 {
            if w.conquest_counts(ED).1 == 0 {
                self.ed_lost = t;
            } else if w.conquest_counts(ENEMY) == (0, 0) {
                self.won = t;
            }
        }
        if t >= 12000 && t.is_multiple_of(6000) && self.won == 0 {
            w.ucs9_wave();
        }
    }
    pub(super) fn after_step(&mut self, w: &World, loss: bool) {
        if loss && self.outcome().is_none() && self.pc == 0 && w.ucs9_commander().is_none() {
            self.pc = self.tick;
        }
    }
    pub(super) fn encode(self) -> Vec<u8> {
        let mut out = vec![28];
        for d in [self.won, self.pc, self.ed_lost] {
            out.extend(d.to_le_bytes());
        }
        out
    }
    pub(super) fn decode(mut input: &[u8], w: &World) -> io::Result<Self> {
        let mut date = || -> io::Result<u32> {
            let d = u32::from_le_bytes(take(&mut input)?);
            if d > i32::MAX as u32 {
                return Err(invalid("invalid UCS9 date"));
            }
            Ok(d)
        };
        let mut s = Self {
            tick: w.tick().try_into().map_err(|_| invalid("UCS9 clock"))?,
            won: date()?,
            pc: date()?,
            ed_lost: date()?,
        };
        if !input.is_empty() {
            return Err(invalid("trailing UCS9 data"));
        }
        if let Some(end) = s.end() {
            s.tick = s.tick.min(end)
        }
        s.validated(w)
    }
    fn validated(self, w: &World) -> io::Result<Self> {
        if !w.ucs9()
            || !w.tracks_exploration()
            || self.tick > i32::MAX as u32
            || w.tick()
                .checked_sub(u64::from(self.tick))
                .is_none_or(|d| d >= TICKS_PER_TURN as u64)
            || [self.pc, self.won, self.ed_lost]
                .into_iter()
                .any(|t| t > self.tick)
            || self.won != 0
                && (!poll(self.won)
                    || self.pc != 0
                    || self.ed_lost != 0
                    || w.conquest_counts(ENEMY) != (0, 0))
            || self.pc != 0 && w.ucs9_commander().is_some()
            || self.outcome().is_none() && w.ucs9_commander().is_none() && self.pc == 0
            || self.ed_lost != 0
                && (!poll(self.ed_lost)
                    || w.conquest_counts(ED).1 != 0
                    || self.pc != 0 && self.pc < self.ed_lost)
        {
            return Err(invalid("inconsistent UCS9 objective"));
        }
        Ok(self)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn casualty_and_ed_loss_have_different_deadlines() {
        let mut goal = Ucs9 {
            tick: 207,
            pc: 120,
            ..Ucs9::default()
        };
        assert_eq!(goal.outcome(), Some(false));
        assert_eq!(goal.goals(), [2, 0, 0]);
        goal.pc = 0;
        goal.ed_lost = 207;
        assert_eq!(goal.goals(), [0, 2, 0]);
        assert_eq!(goal.outcome(), None);
        goal.tick = 228;
        assert_eq!(goal.outcome(), Some(false));
    }
}
