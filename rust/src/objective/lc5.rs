//! DS_LC_M0501. The camera advances on relative waits. Timer zero
//! polls on absolute multiples of 100, after that tick's state ran.
//! A decision redirects the next awake state without cutting its sleep.
use super::{ENEMY as UCS, HUMAN as LC};
use crate::session::{TICKS_PER_TURN, invalid, take};
use crate::world::{Player, Pos, World};
use std::io;

const ALLY: Player = Player(2);
const WAVE: u32 = 10000;
fn point(w: &World, i: usize) -> Pos {
    w.lc5_point(i).expect("validated LC5 marker")
}
fn contact_seen(w: &World) -> bool {
    (0..3).any(|i| w.explored(LC, point(w, i)))
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct Lc5 {
    tick: u32,
    contact: u32,
    decision: u32,
    failed: bool,
    pending: bool,
}

impl Lc5 {
    pub(crate) fn new(w: &World) -> io::Result<Self> {
        Self::default().validated(w)
    }
    pub fn contacted(self) -> bool {
        self.contact != 0
    }
    fn age(self) -> u32 {
        if self.contacted() {
            self.tick - self.contact
        } else {
            0
        }
    }
    // A redirect skips future camera actions. The previously scheduled
    // activation of the UCS AI, however, can still fire during this wait.
    fn camera(self) -> u32 {
        if self.decision != 0 {
            self.decision - self.contact
        } else {
            self.age()
        }
    }
    pub fn controls(self) -> bool {
        self.outcome() == Some(true)
            || if self.contacted() {
                matches!(self.camera(),507..=509 | 713..)
            } else {
                self.tick >= 95
            }
    }
    pub fn ally_ai(self) -> bool {
        self.contacted()
    }
    pub fn enemy_ai(self) -> bool {
        self.camera() >= 507 && self.age() >= 2907
    }
    pub fn may_order(self, p: Player) -> bool {
        match p {
            UCS => self.enemy_ai(),
            LC => self.controls(),
            _ => false,
        }
    }
    pub fn enabled(self) -> [bool; 3] {
        [self.tick >= 95, self.camera() >= 507, self.camera() >= 507]
    }
    pub fn goals(self) -> [u8; 3] {
        if self.outcome() == Some(true) {
            [1; 3]
        } else {
            [
                u8::from(self.contacted()),
                0,
                if self.failed { 2 } else { 0 },
            ]
        }
    }
    fn terminal(self) -> Option<u32> {
        if self.decision == 0 {
            return None;
        }
        let age = self.decision - self.contact;
        let next = [507, 510, 591, 672, 713, 734]
            .into_iter()
            .find(|&n| n > age)
            .unwrap_or_else(|| 734 + ((age - 734) / 501 + 1) * 501);
        Some(self.contact + next)
    }
    pub fn result_tick(self) -> Option<u64> {
        self.terminal().filter(|&t| self.tick >= t).map(u64::from)
    }
    pub fn outcome(self) -> Option<bool> {
        self.result_tick().map(|_| !self.failed)
    }
    pub fn timers(self) -> [u32; 4] {
        if !self.contacted() {
            return [0; 4];
        }
        let age = self.age();
        let mut periods = [0; 4];
        if age < 500 {
            periods[3] = self.contact + 500
        }
        if self.camera() >= 507 && age < 2907 {
            periods[2] = self.contact + 2907
        }
        if self.decision == 0 {
            if age >= 504 {
                periods[0] = 100;
            }
            if age >= 713 {
                periods[1] = self.contact + 713 + ((age - 713) / WAVE + 1) * WAVE;
            }
        }
        periods
    }
    pub(super) fn description(self) -> String {
        match self.outcome() {
            Some(true) => "LC victory - allied base saved",
            _ if self.failed => "LC defeat - allied base or LC forces lost",
            _ if self.contacted() => "LC - defend the allies and destroy the hostile UCS buildings",
            _ => "LC - find the allied UCS base",
        }
        .into()
    }

    pub(super) fn step(&mut self, w: &mut World) {
        if self.result_tick().is_some() {
            return;
        }
        let wave = self.timers()[1];
        self.tick += 1;
        let t = self.tick;
        if t == 4 {
            self.pending = false;
            w.lc5_cruisers();
        }
        if !self.contacted() && t >= 106 && (t - 106).is_multiple_of(41) && contact_seen(w) {
            self.contact = t;
            w.lc5_ambush(t);
        }
        if !self.contacted() || self.decision != 0 {
            return;
        }
        let age = self.age();
        if age < 500 && age.is_multiple_of(21) {
            w.show_lc_area(point(w, 4), 40);
        }
        if age == 507 {
            w.show_lc_area(point(w, 5), 20);
            w.show_lc_area(point(w, 6), 20);
        }
        // Event 12 is a building casualty on any side. A vehicle
        // death alone cannot wake this poll. Defeat has priority.
        if age >= 504 && t.is_multiple_of(100) && std::mem::take(&mut self.pending) {
            self.failed = w.conquest_counts(ALLY).1 < 10 || w.conquest_counts(LC) == (0, 0);
            if self.failed || w.conquest_counts(UCS).1 == 0 {
                self.decision = t;
                return;
            }
        }
        if wave == t {
            w.lc5_wave();
        }
    }

    pub(super) fn after_step(&mut self, w: &World) {
        if self.decision == 0 {
            self.pending |= w.lc5_loss();
        }
    }

    pub(super) fn encode(self) -> Vec<u8> {
        // The contact date is part of World and bounds scripted IDs.
        let mut bytes = vec![19, u8::from(self.failed) | u8::from(self.pending) << 1];
        bytes.extend(self.decision.to_le_bytes());
        bytes
    }

    pub(super) fn decode(mut data: &[u8], w: &World) -> io::Result<Self> {
        let [flags] = take(&mut data)?;
        let decision = u32::from_le_bytes(take(&mut data)?);
        if !data.is_empty()
            || flags > 2
            || decision != 0 && decision < w.lc5_contact()
            || decision > i32::MAX as u32
        {
            return Err(invalid("invalid LC5 state"));
        }
        let mut goal = Self {
            tick: u32::try_from(w.tick()).map_err(|_| invalid("LC5 clock overflow"))?,
            contact: w.lc5_contact(),
            decision,
            failed: flags == 1,
            pending: flags == 2,
        };
        if let Some(end) = goal.terminal() {
            goal.tick = goal.tick.min(end);
        }
        goal.validated(w)
    }
    fn validated(self, w: &World) -> io::Result<Self> {
        if !w.lc5()
            || !w.tracks_exploration()
            || self.tick > i32::MAX as u32
            || w.tick()
                .checked_sub(u64::from(self.tick))
                .is_none_or(|pad| pad >= TICKS_PER_TURN as u64)
            || self.contact != w.lc5_contact()
            || self.contact > self.tick
            || self.contacted() && !contact_seen(w)
            || self.pending && w.lost_units() == 0
            || self.failed && self.decision == 0
            || self.decision != 0
                && (!self.contacted()
                    || self.decision > self.tick
                    || !self.decision.is_multiple_of(100)
                    || self.decision < self.contact + 504
                    || self.pending
                    || w.lost_units() == 0
                    || !w.lc5_waves_fit(u64::from(self.decision - 1))
                    || if self.failed {
                        w.conquest_counts(ALLY).1 >= 10 && w.conquest_counts(LC) != (0, 0)
                    } else {
                        w.conquest_counts(UCS).1 != 0
                    })
        {
            return Err(invalid("inconsistent LC5 campaign state"));
        }
        Ok(self)
    }
}
