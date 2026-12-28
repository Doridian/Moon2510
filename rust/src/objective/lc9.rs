//! LC9's two active goals are independently latched. The technician
//! may leave the rectangle while the ion team disables Golan.
use super::{ENEMY as UCS, HUMAN as LC};
use crate::{
    session::{TICKS_PER_TURN, invalid, take},
    world::{Player, World},
};
use std::io;
fn poll(t: u64) -> bool {
    t >= 45 && (t - 45).is_multiple_of(101)
}
#[derive(Debug, Default, Clone, Copy, Eq, PartialEq)]
pub struct Lc9 {
    tick: u64,
    disabled: bool,
    reached: bool,
    fail: Option<(u64, u8)>,
    won: bool,
    stopped: bool,
}
impl Lc9 {
    pub(crate) fn new(w: &World) -> io::Result<Self> {
        if !w.lc9()
            || w.tick() != 0
            || w.conquest_counts(UCS) != (26, 407)
            || w.conquest_counts(LC) != (29, 102)
        {
            return Err(invalid("invalid LC9 deployment"));
        }
        Ok(Self::default())
    }
    pub fn controls(self) -> bool {
        self.tick >= 34 && self.outcome().is_none()
    }
    pub fn enemy_ai(self) -> bool {
        self.tick >= 3 && self.outcome().is_none()
    }
    pub fn may_order(self, p: Player) -> bool {
        match p {
            LC => self.controls(),
            UCS => self.enemy_ai(),
            _ => false,
        }
    }
    pub fn goals(self) -> [u8; 5] {
        if self.won {
            return [1; 5];
        }
        let mut goals = [0, 0, 0, self.disabled as u8, self.reached as u8];
        if let Some((_, i)) = self.fail {
            goals[i as usize] = 2
        }
        goals
    }
    pub fn enabled(self) -> [bool; 5] {
        [self.tick >= 34; 5]
    }
    pub fn timers(self) -> [u32; 4] {
        if self.tick < 3 {
            return [0; 4];
        }
        let active = !self.stopped;
        [
            if active { 9600 } else { 0 },
            if active { 18000 } else { 0 },
            if self.tick < 72000 { 72000 } else { 0 },
            6000,
        ]
    }
    pub fn outcome(self) -> Option<bool> {
        if self.won {
            Some(true)
        } else if self.fail.is_some_and(|(at, _)| self.tick - at >= 51) {
            Some(false)
        } else {
            None
        }
    }
    pub fn result_tick(self) -> Option<u64> {
        self.outcome().map(|_| self.tick)
    }
    pub(super) fn step(&mut self, w: &mut World) {
        if self.outcome().is_some() {
            return;
        }
        self.tick = w.tick() + 1;
        if self.fail.is_none() && poll(self.tick) {
            self.disabled |= w.lc9_disabled();
            if self.disabled && self.reached {
                self.won = true;
            } else if w.lc9_hq().is_none() {
                self.fail = Some((self.tick, 2))
            } else if w.lc9_tech().is_none() {
                self.fail = Some((self.tick, 0))
            } else if w.lc9_ions() == [None; 3] {
                self.fail = Some((self.tick, 1))
            } else {
                self.reached |= w.lc9_at_hq();
                self.won = self.reached && self.disabled;
                self.stopped = self.won;
            }
        }
        w.lc9_events(self.tick);
    }
    pub(super) fn description(self) -> String {
        match self.outcome() {
            Some(true) => "Victory | Golan secured".into(),
            Some(false) => "Defeat | Golan, technician or ion team lost".into(),
            _ if self.disabled => "Move the technician beside Golan".into(),
            _ if self.reached => "Disable Golan with ion tanks".into(),
            _ => "Disable Golan with ion tanks | escort technician to HQ".into(),
        }
    }
    pub(super) fn encode(self) -> Vec<u8> {
        let (t, n) = self.fail.unwrap_or((0, 3));
        let mut b = vec![
            29,
            self.disabled as u8,
            self.reached as u8,
            self.won as u8,
            n,
            self.stopped as u8,
        ];
        b.extend(self.tick.to_le_bytes());
        b.extend(t.to_le_bytes());
        b
    }
    pub(super) fn decode(mut b: &[u8], w: &World) -> io::Result<Self> {
        let [d, r, won, n, cut] = take(&mut b)?;
        let t = u64::from_le_bytes(take(&mut b)?);
        let at = u64::from_le_bytes(take(&mut b)?);
        let m = Self {
            tick: t,
            disabled: d != 0,
            reached: r != 0,
            won: won != 0,
            stopped: cut != 0,
            fail: (n < 3).then_some((at, n)),
        };
        if !w.lc9()
            || !b.is_empty()
            || d > 1
            || r > 1
            || won > 1
            || cut > won
            || n > 3
            || t > w.tick()
            || at > t
            || w.tick() - t >= TICKS_PER_TURN as u64
            || t != w.tick() && m.outcome().is_none()
            || t < 45 && (m.disabled || m.reached)
            || m.won != (m.reached && m.disabled)
            || m.won && (!poll(t) || w.lc9_hq().is_none())
            || (n == 3) != (at == 0)
            || n < 3
                && (m.won
                    || !poll(at)
                    || t - at > 51
                    || match n {
                        0 => w.lc9_tech().is_some(),
                        1 => w.lc9_ions() != [None; 3],
                        _ => w.lc9_hq().is_some(),
                    })
        {
            return Err(invalid("inconsistent LC9 objective"));
        }
        Ok(m)
    }
}
