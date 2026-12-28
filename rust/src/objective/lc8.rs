//! The fourth timer changes state without waking the pending 201-tick wait.
//! Check every cleanup poll even if the last casualty was before the deadline.
use super::{ENEMY as UCS, HUMAN as LC};
use crate::session::{TICKS_PER_TURN, invalid, take};
use crate::world::{Player, World};
use std::io;
const DEADLINE: u64 = 90000;
const CLEAR: u64 = 90093;
fn poll(t: u64) -> bool {
    if t >= CLEAR {
        (t - CLEAR).is_multiple_of(21)
    } else {
        t >= 45 && (t - 45).is_multiple_of(201)
    }
}
#[derive(Debug, Default, Clone, Copy, Eq, PartialEq)]
pub struct Lc8 {
    tick: u64,
    failed: Option<u64>,
    won: bool,
}
impl Lc8 {
    pub(crate) fn new(w: &World) -> io::Result<Self> {
        if !w.lc8()
            || w.tick() != 0
            || w.conquest_counts(LC) != (12, 81)
            || w.conquest_counts(UCS) != (36, 24)
        {
            return Err(invalid("invalid LC8 deployment"));
        }
        Ok(Self::default())
    }
    pub fn controls(self) -> bool {
        self.tick >= 34 && self.outcome().is_none()
    }
    pub fn enemy_ai(self) -> bool {
        self.controls()
    }
    pub fn may_order(self, p: Player) -> bool {
        self.controls() && p.0 < 2
    }
    pub fn goals(self) -> [u8; 2] {
        if self.won {
            [1, 1]
        } else {
            [2 * u8::from(self.failed.is_some()), 0]
        }
    }
    pub fn enabled(self) -> [bool; 2] {
        [self.tick >= 34, self.tick >= DEADLINE]
    }
    pub fn timers(self) -> [u32; 4] {
        let t = self.tick;
        if t < 34 {
            return [0; 4];
        }
        [
            if t < 108000 {
                8000 + 20000 * ((t + 12000) / 20000) as u32
            } else {
                0
            },
            if t < 100000 { 20000 } else { 0 },
            if (8000..98000).contains(&t) {
                23000 + 15000 * ((t - 8000) / 15000) as u32
            } else {
                0
            },
            90000,
        ]
    }
    pub fn outcome(self) -> Option<bool> {
        if self.won {
            Some(true)
        } else if self.failed.is_some_and(|at| self.tick - at >= 51) {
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
        w.lc8_events(self.tick);
        if self.failed.is_none() && poll(self.tick) {
            if w.conquest_counts(LC).1 == 0 {
                self.failed = Some(self.tick)
            } else if self.tick >= CLEAR && matches!(w.conquest_counts(UCS), (0..=4, 0)) {
                self.won = true;
            }
        }
    }
    pub(super) fn description(self) -> String {
        match self.outcome() {
            Some(true) => "Victory | UCS invasion defeated".into(),
            Some(false) => "Defeat | LC base destroyed".into(),
            None if self.failed.is_some() => "LC base destroyed".into(),
            None if self.tick < DEADLINE => format!(
                "Defend LC for {} ticks | intercept quakes underground",
                DEADLINE - self.tick
            ),
            None => "Destroy all UCS buildings and leave fewer than five vehicles".into(),
        }
    }
    pub(super) fn encode(self) -> Vec<u8> {
        let mut b = vec![26, u8::from(self.won)];
        b.extend(self.tick.to_le_bytes());
        b.extend(self.failed.unwrap_or(0).to_le_bytes());
        b
    }
    pub(super) fn decode(mut b: &[u8], w: &World) -> io::Result<Self> {
        let [won] = take(&mut b)?;
        let t = u64::from_le_bytes(take(&mut b)?);
        let at = u64::from_le_bytes(take(&mut b)?);
        let m = Self {
            tick: t,
            failed: (at != 0).then_some(at),
            won: won == 1,
        };
        if !b.is_empty()
            || won > 1
            || !w.lc8()
            || !w.lc8_schedule(t)
            || at > t
            || t > w.tick()
            || w.tick() - t >= TICKS_PER_TURN as u64
            || t != w.tick() && m.outcome().is_none()
            || at != 0 && (m.won || w.conquest_counts(LC).1 != 0 || !poll(at) || t - at > 51)
            || m.won
                && (t < CLEAR
                    || !poll(t)
                    || !matches!(w.conquest_counts(UCS), (0..=4, 0))
                    || w.conquest_counts(LC).1 == 0)
        {
            return Err(invalid("inconsistent LC8 objective"));
        }
        Ok(m)
    }
}
