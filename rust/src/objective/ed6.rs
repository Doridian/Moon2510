//! LS_ED_M06. Vehicle loss interrupts the current state, but the VM's
//! wait remains. The camera sequence starts on a casualty poll, not on
//! the tick that takes out the last enemy building.
use super::{ENEMY, HUMAN};
use crate::session::{TICKS_PER_TURN, invalid, take};
use crate::world::{Player, World};
use std::io;

const AIR: Player = Player(2);
const PERIOD: u32 = 13_000;
const CAMERA: [u32; 5] = [21, 122, 273, 284, 286];

#[derive(Debug, Clone, Copy, Default, Eq, PartialEq)]
pub struct Ed6 {
    tick: u32,
    dam: u32,
    air_off: u32,
    failed: u32,
    win: u32,
    dirty: bool,
}

fn poll(t: u32, first: u32) -> bool {
    t.checked_sub(first).is_some_and(|n| n.is_multiple_of(101))
}

impl Ed6 {
    pub(crate) fn new(w: &World) -> io::Result<Self> {
        Self::default().validated(w)
    }
    // On failure the next wake runs the loss state instead of the
    // interrupted instruction, even during the opening briefing.
    fn state_tick(self) -> u32 {
        if self.failed == 0 {
            self.tick
        } else {
            self.failed
        }
    }
    pub fn controls(self) -> bool {
        let t = self.state_tick();
        t >= 64 && (self.dam == 0 || !(self.dam + 21..self.dam + 284).contains(&t))
    }
    pub fn enemy_ai(self) -> bool {
        self.state_tick() >= 3
    }
    pub fn may_order(self, player: Player) -> bool {
        match player {
            HUMAN => self.controls(),
            ENEMY | AIR => self.enemy_ai(),
            _ => false,
        }
    }
    pub fn enabled(self) -> [bool; 3] {
        let t = self.state_tick();
        [t >= 64, t >= 64, self.dam != 0 && t >= self.dam + 284]
    }
    pub fn goals(self) -> [u8; 3] {
        if self.win != 0 {
            return [1; 3];
        }
        [
            u8::from(self.enabled()[2]),
            if self.failed != 0 { 2 } else { 0 },
            0,
        ]
    }
    pub fn timers(self) -> [u32; 4] {
        let mut timers = [0; 4];
        if !self.enabled()[0] {
            return timers;
        }
        let next = 64 + ((self.tick - 64) / PERIOD + 1) * PERIOD;
        if self.dam == 0 {
            timers[1] = next
        } else if self.state_tick() < self.dam + 273 {
            timers[0] = 20
        }
        if self.air_off == 0 {
            timers[2] = next
        }
        timers
    }
    fn terminal(self) -> Option<u32> {
        if self.failed == 0 {
            return (self.win != 0).then_some(self.win);
        }
        let t = self.failed;
        if self.dam == 0 {
            if let Some(next) = [3, 64, 66].into_iter().find(|&wake| wake > t) {
                return Some(next);
            }
        } else if let Some(next) = CAMERA
            .map(|n| self.dam + n)
            .into_iter()
            .find(|&wake| wake > t)
        {
            return Some(next);
        }
        let first = if self.dam == 0 { 66 } else { self.dam + 286 };
        Some(t + 101 - (t - first) % 101)
    }
    pub fn result_tick(self) -> Option<u64> {
        self.terminal().filter(|&t| self.tick >= t).map(u64::from)
    }
    pub fn outcome(self) -> Option<bool> {
        self.result_tick().map(|_| self.win != 0)
    }
    pub(super) fn description(self) -> String {
        if self.failed != 0 {
            "ED defeat - fewer than two demolition trucks remain"
        } else if self.win != 0 {
            "ED victory - both charges in position"
        } else if self.enabled()[2] {
            "ED - park one demolition truck at each dam marker"
        } else {
            "ED - destroy the dam defenders' buildings and protect two trucks"
        }
        .into()
    }

    pub(super) fn step(&mut self, w: &mut World) {
        if self.outcome().is_some() {
            return;
        }
        self.tick += 1;
        let t = self.tick;
        if self.failed == 0 {
            let final_poll = self.dam != 0 && poll(t, self.dam + 286);
            if (self.dam == 0 && poll(t, 66) || final_poll) && std::mem::take(&mut self.dirty) {
                if self.dam == 0 && w.conquest_counts(ENEMY).1 == 0 {
                    self.dam = t;
                } else if self.air_off == 0 && w.conquest_counts(AIR).1 == 0 {
                    self.air_off = t;
                }
            }
            if final_poll && w.ed6_parked() == [true; 2] {
                self.win = t;
            }
        }
        let timers = self.timers();
        if timers[0] != 0 && t.is_multiple_of(20) {
            for i in [7, 8] {
                w.show_ed_area(w.ed6_point(i).expect("ED6 marker"), 8)
            }
        }
        if t > 64 && (t - 64).is_multiple_of(PERIOD) {
            if timers[1] != 0 {
                w.ed6_wave(false)
            }
            if timers[2] != 0 {
                w.ed6_wave(true)
            }
        }
    }
    pub(super) fn after_step(&mut self, w: &World) {
        if self.failed == 0 && self.win == 0 {
            let (vehicle, building) = w.ed6_losses();
            self.dirty |= vehicle || building;
            if vehicle && w.ed6_trucks().into_iter().flatten().count() < 2 {
                self.failed = self.tick;
            }
        }
    }
    pub(super) fn encode(self) -> Vec<u8> {
        let mut bytes = vec![21, u8::from(self.dirty)];
        for n in [self.dam, self.air_off, self.failed, self.win] {
            bytes.extend(n.to_le_bytes())
        }
        bytes
    }
    pub(super) fn decode(mut data: &[u8], w: &World) -> io::Result<Self> {
        let [dirty] = take(&mut data)?;
        let mut clock = || -> io::Result<u32> {
            let t = u32::from_le_bytes(take(&mut data)?);
            if t > i32::MAX as u32 {
                return Err(invalid("ED6 clock overflow"));
            }
            Ok(t)
        };
        let mut goal = Self {
            tick: w
                .tick()
                .try_into()
                .map_err(|_| invalid("ED6 clock overflow"))?,
            dirty: dirty != 0,
            dam: clock()?,
            air_off: clock()?,
            failed: clock()?,
            win: clock()?,
        };
        if !data.is_empty() || dirty > 1 {
            return Err(invalid("invalid ED6 state"));
        }
        if let Some(end) = goal.terminal() {
            goal.tick = goal.tick.min(end);
        }
        goal.validated(w)
    }
    fn validated(self, w: &World) -> io::Result<Self> {
        let t = self.tick;
        let active = self.state_tick();
        // Losing the last structure must leave either the loss callback
        // pending or its effect applied. The dam transition takes priority
        // and consumes that callback even when both bases fall together.
        let ground_gone = w.conquest_counts(ENEMY).1 == 0;
        let air_gone = w.conquest_counts(AIR).1 == 0;
        if !w.ed6()
            || !w.tracks_exploration()
            || t > i32::MAX as u32
            || w.tick()
                .checked_sub(t.into())
                .is_none_or(|n| n >= TICKS_PER_TURN as u64)
            || self.dirty && w.lost_units() == 0
            || self.failed > t
            || (self.failed != 0) != (w.ed6_trucks().into_iter().flatten().count() < 2)
            || self.failed != 0 && !self.dirty
            || self.dam == 0 && !self.dirty && (ground_gone || air_gone && self.air_off == 0)
            || self.dam != 0
                && (self.dam > active
                    || !poll(self.dam, 66)
                    || !ground_gone
                    || t >= self.dam.next_multiple_of(20)
                        && [7, 8]
                            .into_iter()
                            .any(|i| w.ed6_point(i).is_none_or(|p| !w.explored(HUMAN, p))))
            || self.air_off != 0
                && (self.air_off > active
                    || !air_gone
                    || if self.dam == 0 || self.air_off < self.dam {
                        !poll(self.air_off, 66)
                    } else {
                        !poll(self.air_off, self.dam + 286)
                    })
            || self.win != 0
                && (self.failed != 0
                    || self.dirty
                    || self.win != t
                    || self.dam == 0
                    || !poll(t, self.dam + 286)
                    || w.ed6_parked() != [true; 2])
        {
            return Err(invalid("inconsistent ED6 state"));
        }
        Ok(self)
    }
}
