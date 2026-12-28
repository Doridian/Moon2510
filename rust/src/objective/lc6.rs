//! DS_LC_M0601. The radar and guard each have a separate movement
//! poll. After the second hold the outcome poll is every 201 ticks.
use super::{ENEMY as UCS, HUMAN as LC};
use crate::session::{TICKS_PER_TURN, invalid, take};
use crate::world::{Player, Pos, World};
use std::io;

const PERIOD: u32 = 12000;

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct Lc6 {
    tick: u32,
    docked: u32,
    stopped: u32,
    result: u32,
    won: bool,
}

fn due(t: u32, first: u32, period: u32) -> bool {
    t.checked_sub(first)
        .is_some_and(|n| n.is_multiple_of(period))
}

fn extraction(w: &World, at: Pos) -> bool {
    let a = w.lc6_point(30).expect("LC6 corner");
    let b = w.lc6_point(31).expect("LC6 corner");
    (a.x.min(b.x)..=a.x.max(b.x)).contains(&at.x) && (a.y.min(b.y)..=a.y.max(b.y)).contains(&at.y)
}

impl Lc6 {
    pub(crate) fn new(w: &World) -> io::Result<Self> {
        Self::default().validated(w)
    }
    pub fn controls(self) -> bool {
        self.tick < 55 || self.enemy_ai()
    }
    pub fn enemy_ai(self) -> bool {
        self.stopped != 0 && self.tick >= self.stopped + 101
    }
    pub fn may_order(self, p: Player) -> bool {
        match p {
            UCS => self.enemy_ai(),
            LC => self.controls(),
            _ => false,
        }
    }
    pub fn enabled(self) -> [bool; 3] {
        [self.tick >= 44, self.enemy_ai(), self.tick >= 44]
    }
    pub fn goals(self) -> [u8; 3] {
        if self.result == 0 {
            [0; 3]
        } else if self.won {
            [1; 3]
        } else {
            [2, 2, 0]
        }
    }
    pub fn timers(self) -> [u32; 4] {
        let mut timers = [0; 4];
        if self.enemy_ai() {
            let release = self.stopped + 101;
            timers[0] = release + ((self.tick - release) / PERIOD + 1) * PERIOD;
        }
        timers
    }
    fn terminal(self) -> Option<u32> {
        (self.result != 0).then(|| self.result + if self.won { 0 } else { 51 })
    }
    pub fn result_tick(self) -> Option<u64> {
        self.terminal()
            .filter(|&end| self.tick >= end)
            .map(u64::from)
    }
    pub fn outcome(self) -> Option<bool> {
        self.result_tick().map(|_| self.won)
    }
    pub(super) fn description(self) -> String {
        match self.outcome() {
            Some(true) => "LC victory - radar recovered",
            _ if self.result != 0 => "LC defeat - radar or headquarters lost",
            _ if self.enemy_ai() => "LC - bring the radar vehicle back to headquarters",
            _ => "LC - follow the radar vehicle and defend headquarters",
        }
        .into()
    }

    pub(super) fn step(&mut self, w: &mut World) {
        if self.outcome().is_some() {
            return;
        }
        self.tick += 1;
        let t = self.tick;
        if self.docked == 0 {
            if due(t, 55, 21) && w.lc6_approach(t) {
                self.docked = t;
            }
        } else if self.stopped == 0 {
            if due(t, self.docked + 11, 11) && !w.lc6_guard_moving() {
                self.stopped = t;
            }
        } else if t == self.stopped + 101 {
            w.lc6_release(t);
        } else if self.enemy_ai() {
            if self.result == 0 && due(t, self.stopped + 202, 201) {
                let radar = w.lc6_target().and_then(|id| w.unit(id));
                if radar.is_none() || w.lc6_hq().is_none() {
                    self.result = t;
                } else if radar.is_some_and(|u| extraction(w, u.pos())) {
                    self.result = t;
                    self.won = true;
                }
            }
            if due(t, self.stopped + 101 + PERIOD, PERIOD) {
                w.lc6_wave();
            }
        }
    }

    pub(super) fn encode(self) -> Vec<u8> {
        let mut bytes = vec![20, u8::from(self.won)];
        bytes.extend(self.stopped.to_le_bytes());
        bytes.extend(self.result.to_le_bytes());
        bytes
    }

    pub(super) fn decode(mut data: &[u8], w: &World) -> io::Result<Self> {
        let [won] = take(&mut data)?;
        let stopped = u32::from_le_bytes(take(&mut data)?);
        let result = u32::from_le_bytes(take(&mut data)?);
        if won > 1 || !data.is_empty() || stopped > i32::MAX as u32 || result > i32::MAX as u32 {
            return Err(invalid("invalid LC6 state"));
        }
        let mut goal = Self {
            tick: w
                .tick()
                .try_into()
                .map_err(|_| invalid("LC6 clock overflow"))?,
            docked: w.lc6_dates().0,
            stopped,
            result,
            won: won == 1,
        };
        if let Some(end) = goal.terminal() {
            goal.tick = goal.tick.min(end);
        }
        goal.validated(w)
    }

    fn validated(self, w: &World) -> io::Result<Self> {
        if !w.lc6()
            || !w.tracks_exploration()
            || self.tick > i32::MAX as u32
            || w.tick()
                .checked_sub(self.tick.into())
                .is_none_or(|pad| pad >= TICKS_PER_TURN as u64)
            || self.docked > self.tick
            || self.stopped > self.tick
            || self.result > self.tick
            || self.stopped != 0
                && (self.docked == 0
                    || !due(self.stopped, self.docked + 11, 11)
                    || !self.enemy_ai() && w.lc6_guard_moving())
            || w.lc6_dates().1
                != if self.enemy_ai() {
                    self.stopped + 101
                } else {
                    0
                }
            || self.won
                && (self.result == 0
                    || w.lc6_target()
                        .and_then(|id| w.unit(id))
                        .is_none_or(|u| !extraction(w, u.pos())))
            || self.result != 0
                && (!self.enemy_ai()
                    || !due(self.result, self.stopped + 202, 201)
                    || self.won != (w.lc6_target().is_some() && w.lc6_hq().is_some()))
        {
            return Err(invalid("inconsistent LC6 mission"));
        }
        Ok(self)
    }
}
