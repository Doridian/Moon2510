//! LS_UCS_M07. Report building and vessel losses on the action tick.
//! The mission VM consumes them on its 21-tick state schedule.
use super::{ENEMY as ED, HUMAN as UCS};
use crate::session::{TICKS_PER_TURN, invalid, take};
use crate::world::{Player, World};
use std::io;

const LC: Player = Player(2);
const POLL: u32 = 369;
const FIRST: u32 = 327;

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Ucs7 {
    tick: u32,
    clear: [u32; 2],
    sunk: u32,
    loss: u32,
    building: bool,
    vehicle: bool,
}
fn due(t: u32, start: u32) -> bool {
    t.checked_sub(start).is_some_and(|d| d.is_multiple_of(21))
}

impl Ucs7 {
    pub(crate) fn new(w: &World) -> io::Result<Self> {
        Self::default().validated(w)
    }
    fn active(self) -> u32 {
        if self.loss == 0 { self.tick } else { self.loss }
    }
    fn cleared(self) -> Option<u32> {
        let [ed, lc] = self.clear;
        (ed != 0 && lc != 0).then_some(ed.max(lc))
    }
    pub fn controls(self) -> bool {
        let t = self.active();
        t >= FIRST && (self.sunk == 0 || !(self.sunk + 42..self.sunk + 243).contains(&t))
    }
    pub fn enemy_ai(self) -> bool {
        self.active() >= 3
    }
    pub fn may_order(self, p: Player) -> bool {
        match p {
            ED | LC => self.enemy_ai(),
            UCS => self.controls(),
            _ => false,
        }
    }
    pub fn goals(self) -> [u8; 3] {
        let [ed, lc] = self.clear;
        [ed, lc, self.sunk].map(|n| u8::from(n > 0 && self.active() >= n + 21))
    }
    pub fn enabled(self) -> [bool; 3] {
        let t = self.active();
        [
            t >= 348,
            t >= 348,
            self.cleared().is_some_and(|d| t >= d + 21),
        ]
    }
    pub fn timers(self) -> [u32; 4] {
        if self.enemy_ai() {
            [12000, 24000, 0, 0]
        } else {
            [0; 4]
        }
    }
    fn terminal(self) -> Option<u32> {
        let t = self.loss;
        if t == 0 {
            return (self.sunk != 0).then_some(self.sunk + 264);
        }
        // Event 12 redirects the next scheduled wake. That state and
        // the following defeat notification each wait another 21 ticks.
        let wake = if let Some(w) = [3, 24, 145, 246, FIRST].into_iter().find(|&n| n > t) {
            w
        } else if self.sunk == 0 || t < self.sunk + 42 {
            t + 21 - (t - FIRST) % 21
        } else if t < self.sunk + 143 {
            self.sunk + 143
        } else if t < self.sunk + 243 {
            t + 2 - (t - self.sunk - 143) % 2
        } else {
            self.sunk + 264
        };
        Some(wake + 42)
    }
    pub fn result_tick(self) -> Option<u64> {
        self.terminal().filter(|&n| n <= self.tick).map(u64::from)
    }
    pub fn outcome(self) -> Option<bool> {
        self.result_tick().map(|_| self.loss == 0)
    }
    pub(super) fn description(self) -> String {
        if self.loss != 0 {
            "UCS defeat - no surviving buildings"
        } else if self.outcome() == Some(true) {
            "UCS victory - fleet destroyed"
        } else if self.sunk != 0 {
            "UCS - evacuate the starting base"
        } else if self.enabled()[2] {
            "UCS - sink the fleet and keep a building outside the blast zone"
        } else {
            "UCS - destroy the ED and LC bases and prepare for the fleet"
        }
        .into()
    }
    pub(super) fn step(&mut self, w: &mut World) {
        if self.outcome().is_some() {
            return;
        }
        self.tick += 1;
        let t = self.tick;
        if self.loss == 0 {
            if t == 24 {
                w.ucs7_briefing();
            }
            if t == FIRST {
                w.show_ed_area(w.ucs7_point(0).expect("UCS7 marker"), 20);
            }
            if let Some(d) = self.cleared() {
                // If hovercraft occupy the final water tiles, retry without
                // consuming a partial fleet or granting a false victory.
                if t >= d + 42 && !w.ucs7_fleet_sent() {
                    w.send_ucs7_fleet();
                }
                if self.sunk == 0
                    && w.ucs7_fleet_sent()
                    && due(t, d + 63)
                    && std::mem::take(&mut self.vehicle)
                    && !w.units().any(|u| u.player() == ED && u.is_ship())
                {
                    self.sunk = t;
                }
                if self.sunk != 0 && (t == self.sunk + 221 || t == self.sunk + 223) {
                    w.ucs7_blast();
                    if w.conquest_counts(UCS).1 == 0 {
                        self.loss = t;
                    }
                }
            } else if due(t, POLL)
                && !self.clear.contains(&(t - 21))
                && std::mem::take(&mut self.building)
            {
                // ECO checks LC first. Preserve a pending ED check when
                // both fall together so the mission cannot wait forever.
                for (i, p) in [(1, LC), (0, ED)] {
                    if self.clear[i] == 0 && w.conquest_counts(p).1 == 0 {
                        self.clear[i] = t;
                        self.building =
                            i == 1 && self.clear[0] == 0 && w.conquest_counts(ED).1 == 0;
                        break;
                    }
                }
            }
        }
        let active = self.clear.map(|n| n == 0);
        if self.enemy_ai() && active.contains(&true) {
            if t == FIRST && self.loss == 0 || t.is_multiple_of(12000) {
                w.ucs7_wave(active, false)
            }
            if t.is_multiple_of(24000) {
                w.ucs7_wave(active, true)
            }
        }
    }

    pub(super) fn after_step(&mut self, w: &World) {
        if self.loss != 0 || self.outcome().is_some() {
            return;
        }
        let (vehicle, building) = w.ucs7_losses();
        if building && w.conquest_counts(UCS).1 == 0 {
            self.loss = self.tick;
        }
        self.building |= building && self.cleared().is_none();
        self.vehicle |= vehicle && self.sunk == 0;
    }

    pub(super) fn encode(self) -> Vec<u8> {
        let mut bytes = vec![22, u8::from(self.vehicle) | u8::from(self.building) << 1];
        for date in [self.clear[0], self.clear[1], self.sunk, self.loss] {
            bytes.extend(date.to_le_bytes());
        }
        bytes
    }
    pub(super) fn decode(mut data: &[u8], w: &World) -> io::Result<Self> {
        let [flags] = take(&mut data)?;
        let mut date = || -> io::Result<u32> {
            let d = u32::from_le_bytes(take(&mut data)?);
            if d > i32::MAX as u32 {
                return Err(invalid("invalid UCS7 date"));
            }
            Ok(d)
        };
        let mut obj = Self {
            tick: w
                .tick()
                .try_into()
                .map_err(|_| invalid("invalid UCS7 clock"))?,
            clear: [date()?, date()?],
            sunk: date()?,
            loss: date()?,
            vehicle: flags & 1 != 0,
            building: flags & 2 != 0,
        };
        if flags > 3 || !data.is_empty() {
            return Err(invalid("invalid UCS7 event"));
        }
        if let Some(end) = obj.terminal() {
            obj.tick = obj.tick.min(end)
        }
        obj.validated(w)
    }

    fn validated(self, w: &World) -> io::Result<Self> {
        let t = self.active();
        let cleared = self.cleared();
        if !w.ucs7()
            || !w.tracks_exploration()
            || self.tick > i32::MAX as u32
            || w.tick()
                .checked_sub(u64::from(self.tick))
                .is_none_or(|n| n >= TICKS_PER_TURN as u64)
            || self.loss > self.tick
            || (self.loss != 0) != (w.conquest_counts(UCS).1 == 0)
            || (self.vehicle || self.building) && w.lost_units() == 0
            || cleared.is_some() && (self.clear[0].abs_diff(self.clear[1]) < 42 || self.building)
            || w.ucs7_fleet_sent() && cleared.is_none_or(|d| t < d + 42)
            || self.sunk != 0
                && (self.sunk > t
                    || !w.ucs7_fleet_sent()
                    || t >= self.sunk + 221 && w.ucs7_blast_intact()
                    || self.vehicle
                    || cleared.is_none_or(|d| !due(self.sunk, d + 63))
                    || w.units().any(|u| u.player() == ED && u.is_ship()))
            || self.sunk == 0
                && w.ucs7_fleet_sent()
                && !self.vehicle
                && !w.units().any(|u| u.player() == ED && u.is_ship())
        {
            return Err(invalid("inconsistent UCS7 objective"));
        }
        for (date, player) in self.clear.into_iter().zip([ED, LC]) {
            let empty = w.conquest_counts(player).1 == 0;
            if date != 0 && (date > t || !due(date, POLL) || !empty)
                || date == 0 && empty && !self.building
            {
                return Err(invalid("invalid UCS7 base status"));
            }
        }
        Ok(self)
    }
}
