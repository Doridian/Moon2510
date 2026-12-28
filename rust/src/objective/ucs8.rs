//! LS_UCS_M08. Events 11/12 latch casualties for the next state poll.
//! Losing a protected hero redirects the next scheduled script wake.
use super::{ENEMY, HUMAN};
use crate::session::{TICKS_PER_TURN, invalid, take};
use crate::world::{Player, World};
use std::io;

const LC: Player = Player(2);
const POLL: u32 = 2098;
fn poll(t: u32) -> bool {
    t >= POLL && (t - POLL).is_multiple_of(101)
}
fn wake(t: u32) -> u32 {
    for step in [3, 54, 56, 307, 309] {
        if t < step {
            return step;
        }
    }
    if t < 1695 {
        return t + 21 - (t - 309) % 21;
    }
    if t < 2096 {
        return 2096;
    }
    if t < POLL {
        return POLL;
    }
    t + 101 - (t - POLL) % 101
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Ucs8 {
    tick: u32,
    won: u32,
    pc: u32,
    fang: u32,
    lc_lost: u32,
}
impl Ucs8 {
    pub(crate) fn new(w: &World) -> io::Result<Self> {
        Self::default().validated(w)
    }
    fn loss(self) -> Option<u32> {
        [self.pc, self.fang].into_iter().filter(|&n| n != 0).min()
    }
    fn end(self) -> Option<u32> {
        self.loss()
            .map(wake)
            .or_else(|| (self.won != 0).then_some(self.won))
    }
    fn active(self) -> u32 {
        self.loss().unwrap_or(self.tick)
    }
    pub fn controls(self) -> bool {
        matches!(self.active(),54..=55|307..=308|2096..)
    }
    pub fn enemy_ai(self) -> bool {
        self.active() >= 2096
    }
    pub fn lc_ai(self) -> bool {
        self.active() >= 3
    }
    pub fn may_order(self, p: Player) -> bool {
        match p {
            ENEMY => self.enemy_ai(),
            HUMAN => self.controls(),
            LC => self.lc_ai(),
            _ => false,
        }
    }
    pub fn goals(self) -> [u8; 4] {
        if self.won != 0 {
            return [1; 4];
        }
        [
            u8::from(self.active() >= 307),
            2 * u8::from(self.pc != 0),
            2 * u8::from(self.fang != 0),
            0,
        ]
    }
    pub fn enabled(self) -> [bool; 4] {
        let b = self.enemy_ai();
        [self.active() >= 54, b, b, b]
    }
    pub fn timers(self) -> [u32; 4] {
        if !self.enemy_ai() {
            return [0; 4];
        }
        [
            if self.won != 0 {
                0
            } else if self.tick < 8000 {
                8000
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
    pub fn defend_fang(self) -> bool {
        self.enemy_ai() && self.lc_lost == 0
    }
    pub(super) fn description(self) -> String {
        if self.won != 0 {
            "UCS victory - Golan defeated"
        } else if self.pc != 0 {
            "UCS defeat - commander destroyed"
        } else if self.fang != 0 {
            "UCS defeat - Fang destroyed"
        } else if !self.enemy_ai() {
            "UCS - rendezvous with Fang"
        } else if self.defend_fang() {
            "UCS - protect commander and Fang, destroy Golan"
        } else {
            "UCS - protect commander, destroy Golan"
        }
        .into()
    }
    pub(super) fn step(&mut self, w: &mut World) {
        if self.outcome().is_some() {
            return;
        }
        self.tick += 1;
        let t = self.tick;
        if self.loss().is_none() {
            let show =
                |w: &mut World, i, r| w.show_ed_area(w.ucs8_point(i).expect("UCS8 marker"), r);
            if matches!(t, 56 | 309 | 624 | 1695) {
                w.ucs8_wave(t);
            }
            if t == 56 {
                show(w, 0, 15);
            }
            if (309..=624).contains(&t) && (t - 309).is_multiple_of(21) {
                show(w, 9, 10);
            }
            if t == 624 {
                show(w, 11, 20);
            }
            if (645..=1695).contains(&t) && (t - 645).is_multiple_of(21) {
                for i in 11..=13 {
                    show(w, i, 15);
                }
            }
            if t == 1695 {
                show(w, 8, 10);
            }
            if t == 2096 {
                w.ucs8_transfer();
            }
            if poll(t) && w.lost_units() > 0 {
                // Losing the whole human army necessarily loses its commander first.
                if self.lc_lost == 0 && w.conquest_counts(LC).1 == 0 {
                    self.lc_lost = t;
                }
                let (vehicles, structures) = w.conquest_counts(ENEMY);
                if vehicles + structures < 10 {
                    self.won = t;
                }
            }
        }
        let timer = self.timers()[0];
        if timer != 0 && (t == 8000 || t.is_multiple_of(timer)) {
            w.ucs8_wave(t);
        }
    }
    pub(super) fn after_step(&mut self, w: &World, loss: bool) {
        if !loss || self.outcome().is_some() {
            return;
        }
        let [pc, fang] = w.ucs8_heroes();
        if pc.is_none() && self.pc == 0 {
            self.pc = self.tick;
        }
        if fang.is_none() && self.defend_fang() && self.fang == 0 {
            self.fang = self.tick;
        }
    }
    pub(super) fn encode(self) -> Vec<u8> {
        let mut out = vec![25];
        for d in [self.won, self.pc, self.fang, self.lc_lost] {
            out.extend(d.to_le_bytes());
        }
        out
    }
    pub(super) fn decode(mut input: &[u8], w: &World) -> io::Result<Self> {
        let mut date = || -> io::Result<u32> {
            let d = u32::from_le_bytes(take(&mut input)?);
            if d > i32::MAX as u32 {
                return Err(invalid("invalid UCS8 date"));
            }
            Ok(d)
        };
        let mut s = Self {
            tick: w.tick().try_into().map_err(|_| invalid("UCS8 clock"))?,
            won: date()?,
            pc: date()?,
            fang: date()?,
            lc_lost: date()?,
        };
        if !input.is_empty() {
            return Err(invalid("trailing UCS8 data"));
        }
        if let Some(end) = s.end() {
            s.tick = s.tick.min(end)
        }
        s.validated(w)
    }
    fn validated(self, w: &World) -> io::Result<Self> {
        let [pc, fang] = w.ucs8_heroes();
        let (vehicles, sites) = w.conquest_counts(ENEMY);
        if !w.ucs8()
            || !w.tracks_exploration()
            || self.tick > i32::MAX as u32
            || w.tick()
                .checked_sub(u64::from(self.tick))
                .is_none_or(|d| d >= TICKS_PER_TURN as u64)
            || [self.pc, self.fang, self.won, self.lc_lost]
                .into_iter()
                .any(|t| t > self.tick)
            || self.enemy_ai() != w.ucs8_transferred()
            || self.won != 0 && (!poll(self.won) || self.loss().is_some() || vehicles + sites >= 10)
            || self.pc != 0 && pc.is_some()
            || self.outcome().is_none() && pc.is_none() && self.pc == 0
            || self.fang != 0 && (!self.defend_fang() || fang.is_some() || self.fang < 2096)
            || self.outcome().is_none() && self.defend_fang() && fang.is_none() && self.fang == 0
            || self.lc_lost != 0 && (!poll(self.lc_lost) || w.conquest_counts(LC).1 != 0)
        {
            return Err(invalid("inconsistent UCS8 objective"));
        }
        Ok(self)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn casualty_redirects_next_wake() {
        for (t, n) in [
            (54, 56),
            (309, 330),
            (623, 624),
            (624, 645),
            (1694, 1695),
            (1695, 2096),
            (2096, 2098),
            (2098, 2199),
        ] {
            assert_eq!(wake(t), n);
        }
    }
}
