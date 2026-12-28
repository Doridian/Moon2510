//! LS_ED_M07. Timer callbacks execute in numeric order including any
//! timer activated by a lower slot on the same tick.
use super::{ENEMY, HUMAN};
use crate::session::{TICKS_PER_TURN, invalid, take};
use crate::world::{Player, World};
use std::io;
const UCS: Player = Player(2);
const END: u32 = 72_000;
const PERIOD: u32 = 6000;
const FIRST: u32 = 6878;
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct Ed7 {
    tick: u32,
    decision: u32,
    won: bool,
    dirty: bool,
}
fn enemies(w: &World) -> u32 {
    w.conquest_counts(ENEMY).0 + w.conquest_counts(UCS).0
}
fn poll(t: u32) -> bool {
    t >= 880 && (t - 880).is_multiple_of(101)
}
impl Ed7 {
    pub(crate) fn new(w: &World) -> io::Result<Self> {
        Self::default().validate(w)
    }
    pub fn controls(self) -> bool {
        self.tick >= 878
    }
    pub fn enemy_ai(self) -> bool {
        self.tick >= FIRST
    }
    pub fn ucs_ai(self) -> bool {
        self.tick >= 3
    }
    pub fn may_order(self, p: Player) -> bool {
        match p {
            HUMAN => self.controls(),
            ENEMY => self.enemy_ai(),
            UCS => self.ucs_ai(),
            _ => false,
        }
    }
    pub fn goals(self) -> [u8; 1] {
        [if self.decision == 0 {
            0
        } else if self.won {
            1
        } else {
            2
        }]
    }
    pub fn enabled(self) -> [bool; 1] {
        [self.controls()]
    }
    pub fn countdown(self) -> u32 {
        END.saturating_sub(self.tick)
    }
    pub fn timers(self) -> [u32; 6] {
        match self.tick {
            215..867 => [20, 0, 0, 0, 0, 0],
            878..END => {
                let ed = FIRST + ((self.tick - 878) / PERIOD) * PERIOD;
                if self.tick < 30_000 {
                    [0, ed, 0, 30_000, END, 0]
                } else {
                    [0, ed, (self.tick / PERIOD + 1) * PERIOD, 0, END, 0]
                }
            }
            END.. => [0, 0, 0, 0, 0, 2000],
            _ => [0; 6],
        }
    }
    fn terminal(self) -> Option<u32> {
        (self.decision != 0).then(|| self.decision + if self.won { 0 } else { 21 })
    }
    pub fn result_tick(self) -> Option<u64> {
        self.terminal().filter(|&t| t <= self.tick).map(u64::from)
    }
    pub fn outcome(self) -> Option<bool> {
        self.result_tick().map(|_| self.won)
    }
    pub(super) fn description(self) -> String {
        if self.won {
            "ED victory - dam defended".into()
        } else if self.decision != 0 {
            "ED defeat - all facilities lost".into()
        } else if self.tick >= END {
            "ED - reduce the two enemy forces to fewer than ten vehicles".into()
        } else {
            format!(
                "ED - defend your facilities for {} more ticks",
                self.countdown()
            )
        }
    }
    pub(super) fn step(&mut self, w: &mut World) {
        if self.outcome().is_some() {
            return;
        }
        self.tick += 1;
        let t = self.tick;
        if t == 366 {
            w.ed7_intro();
        }
        if (367..FIRST).contains(&t) {
            w.ed7_route();
        }
        if self.decision == 0 && poll(t) && std::mem::take(&mut self.dirty) {
            if w.conquest_counts(HUMAN).1 == 0 {
                self.decision = t;
            } else if t >= END && enemies(w) < 10 {
                self.decision = t;
                self.won = true;
            }
        }
        if (215..867).contains(&t) && t.is_multiple_of(20) {
            for i in [5, 6, 12] {
                w.show_ed_area(w.ed7_point(i).expect("ED7 camera"), 10);
            }
        }
        if (FIRST..END).contains(&t) && (t - FIRST).is_multiple_of(PERIOD) {
            w.ed7_wave(false, t >= 30_000);
        }
        if (36_000..=END).contains(&t) && t.is_multiple_of(PERIOD) {
            w.ed7_wave(true, true);
        }
        // Preserve a defeat scheduled at 71984 across the transition.
        if t >= END && t.is_multiple_of(2000) {
            w.ed7_cleanup();
        }
    }
    pub(super) fn after_step(&mut self, _w: &World, loss: bool) {
        if self.decision == 0 {
            self.dirty |= loss;
        }
    }
    pub(super) fn encode(self) -> Vec<u8> {
        let mut b = vec![24, self.won as u8, self.dirty as u8];
        b.extend(self.decision.to_le_bytes());
        b
    }
    pub(super) fn decode(mut bytes: &[u8], w: &World) -> io::Result<Self> {
        let [won, dirty] = take(&mut bytes)?;
        let decision = u32::from_le_bytes(take(&mut bytes)?);
        if won > 1 || dirty > 1 || !bytes.is_empty() || decision > i32::MAX as u32 {
            return Err(invalid("invalid ED7 state"));
        }
        let mut g = Self {
            tick: w
                .tick()
                .try_into()
                .map_err(|_| invalid("ED7 clock overflow"))?,
            decision,
            won: won == 1,
            dirty: dirty == 1,
        };
        if let Some(t) = g.terminal() {
            g.tick = g.tick.min(t);
        }
        g.validate(w)
    }
    fn validate(self, w: &World) -> io::Result<Self> {
        if !w.ed7()
            || !w.tracks_exploration()
            || !w.ed7_dates_match(self.tick)
            || self.tick > i32::MAX as u32
            || w.tick()
                .checked_sub(self.tick.into())
                .is_none_or(|n| n >= TICKS_PER_TURN as u64)
            || self.decision > self.tick
            || self.dirty && w.lost_units() == 0
            || self.won && (self.decision < END || enemies(w) >= 10)
            || self.decision != 0 && (self.dirty || !poll(self.decision) || w.lost_units() == 0)
        {
            return Err(invalid("inconsistent ED7 state"));
        }
        Ok(self)
    }
}
