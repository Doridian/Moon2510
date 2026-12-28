//! Lost Souls ED mission 1. Both the casualty latch and the global timer
//! survive a checkpoint. Polls precede object movement and production.
use super::{ENEMY, HUMAN};
use crate::session::{invalid, take};
use crate::world::{Pos, World};
use std::io;

const FIRST_POLL: u64 = 369;
const GOAL: u32 = 50_000;
const PERIOD: u64 = 101;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Ed1 {
    points: [Pos; 4], // LC entry and the three ShowArea requests, in point order
    tick: u64,
    casualty: bool,
    grant: u64,
    decision: u64,
    failed: bool,
}

fn poll(tick: u64) -> bool {
    tick >= FIRST_POLL && (tick - FIRST_POLL).is_multiple_of(PERIOD)
}

impl Ed1 {
    pub(crate) fn new(w: &World, points: [Pos; 4]) -> io::Result<Self> {
        Self {
            points,
            tick: 0,
            casualty: false,
            grant: 0,
            decision: 0,
            failed: false,
        }
        .validated(w)
    }

    pub fn entry(self) -> Pos {
        self.points[0]
    }
    pub fn base(self) -> Pos {
        self.points[2]
    }
    pub fn enemy_ai(self) -> bool {
        self.tick >= 3
    }
    pub fn goals(self) -> [u8; 2] {
        if self.failed && self.grant == 0 {
            return [2, 0];
        }
        [
            u8::from(self.grant != 0),
            u8::from(self.decision != 0) + u8::from(self.failed),
        ]
    }
    pub fn enabled(self) -> [bool; 2] {
        [self.tick >= 44, self.grant != 0]
    }
    pub fn wave_period(self) -> u64 {
        if self.grant == 0 {
            0
        } else {
            self.grant.saturating_add(4800)
        }
    }
    pub fn result_tick(self) -> Option<u64> {
        let delay = if self.failed { 21 } else { 21 + 251 };
        let end = self.decision.checked_add(delay)?;
        (self.decision != 0 && self.tick >= end).then_some(end)
    }
    pub fn outcome(self) -> Option<bool> {
        self.result_tick().map(|_| !self.failed)
    }
    pub(super) fn description(self) -> String {
        match self.outcome() {
            Some(true) => "ED victory - resources secured",
            Some(false) => "ED defeat - base lost",
            None if self.failed => "ED forces destroyed",
            None if self.decision != 0 => "ED evacuation",
            None if self.grant != 0 => "ED mining - accumulate 50,000 credits",
            None => "ED assault - destroy all LC buildings",
        }
        .into()
    }

    pub(super) fn step(&mut self, w: &mut World) {
        let Some(tick) = w.tick().checked_add(1) else {
            return;
        };
        self.tick = tick;
        if self.result_tick().is_some_and(|end| tick > end) {
            return;
        }
        if (60..=340).contains(&tick) && tick.is_multiple_of(20) {
            for &point in &self.points[1..] {
                w.show_ed_area(point);
            }
        }
        if self.decision == 0 && poll(tick) {
            let lost = std::mem::take(&mut self.casualty);
            if self.grant == 0 {
                if lost && w.conquest_counts(ENEMY).1 == 0 {
                    self.grant = tick;
                    w.deploy_constructor(self.base());
                } else if w.conquest_counts(ENEMY).1 != 0 && w.conquest_counts(HUMAN) == (0, 0) {
                    // The original script has no loss branch before the
                    // builder grant. End an unwinnable assault normally,
                    // without denying a grant after a simultaneous wipe.
                    self.failed = true;
                    self.decision = tick;
                }
            } else if lost && w.conquest_counts(HUMAN) == (0, 0) {
                self.failed = true;
                self.decision = tick;
            } else if w.credits(HUMAN) >= GOAL {
                self.decision = tick;
            }
        }
        if self.decision != 0 && !self.failed && tick - self.decision == 21 {
            w.evacuate_ed();
        }
        // SetTimer takes an interval, then fires at absolute multiples.
        // All Random(3) branches send the same pairs through point 4.
        let period = self.wave_period();
        if period != 0 && tick.is_multiple_of(period) {
            w.draw_random();
            let armed = |player| {
                w.units()
                    .filter(|u| {
                        u.player() == player
                            && u.building().is_none()
                            && !u.is_builder()
                            && !u.is_carrier()
                            && u.weapon_damage().is_some()
                    })
                    .count() as i32
            };
            let pairs = (2 + (armed(HUMAN) - armed(ENEMY)) / 2).clamp(5, 20);
            w.send_wave(self.entry(), self.base(), &[0, 1].repeat(pairs as usize));
        }
    }

    pub(super) fn after_step(&mut self, lost: bool) {
        if self.decision == 0 {
            self.casualty |= lost;
        }
    }

    pub(super) fn encode(self) -> Vec<u8> {
        let mut b = vec![7, u8::from(self.casualty), u8::from(self.failed)];
        b.extend(self.grant.to_le_bytes());
        b.extend(self.decision.to_le_bytes());
        for p in self.points {
            b.extend(p.x.to_le_bytes());
            b.extend(p.y.to_le_bytes());
        }
        b
    }

    pub(super) fn decode(mut data: &[u8], w: &World) -> io::Result<Self> {
        let [casualty, failed] = take(&mut data)?;
        let grant = u64::from_le_bytes(take(&mut data)?);
        let decision = u64::from_le_bytes(take(&mut data)?);
        let mut point = || -> io::Result<Pos> {
            Ok(Pos {
                x: u16::from_le_bytes(take(&mut data)?),
                y: u16::from_le_bytes(take(&mut data)?),
            })
        };
        let points = [point()?, point()?, point()?, point()?];
        if !data.is_empty() || casualty > 1 || failed > 1 {
            return Err(invalid("invalid ED1 flags or length"));
        }
        Self {
            points,
            tick: w.tick(),
            grant,
            decision,
            casualty: casualty != 0,
            failed: failed != 0,
        }
        .validated(w)
    }

    fn validated(self, w: &World) -> io::Result<Self> {
        let enemy = w.conquest_counts(ENEMY).1;
        let human = w.conquest_counts(HUMAN);
        if !w.ed1()
            || !w.tracks_exploration()
            || self.points.iter().any(|p| !w.standable(*p))
            || self.entry() == self.base()
            || self.tick >= 60 && self.points[1..].iter().any(|&p| !w.explored(HUMAN, p))
            || self.tick == 0 && (enemy == 0 || human.0 == 0)
            || self.casualty && (self.decision != 0 || w.lost_units() == 0)
            || self.grant == 0
                && (w.has_constructor() || self.decision != 0 && (!self.failed || enemy == 0))
            || self.grant != 0
                && (!poll(self.grant)
                    || self.grant > self.tick
                    || enemy != 0
                    || w.lost_units() == 0)
            || self.decision == 0 && self.failed
            || self.decision != 0
                && (!poll(self.decision)
                    || self.decision > self.tick
                    || self.decision <= self.grant
                    || (self.failed || self.tick - self.decision >= 21) && human != (0, 0)
                    || !self.failed
                        && u64::from(w.income(HUMAN)) + u64::from(w.starting_credits(1))
                            < u64::from(GOAL))
            || self
                .result_tick()
                .is_some_and(|end| self.tick - end >= crate::session::TICKS_PER_TURN as u64)
        {
            return Err(invalid("inconsistent ED1 objective"));
        }
        Ok(self)
    }
}

#[cfg(test)]
mod tests;
