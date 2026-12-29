//! ED Lost Souls mission 2. Casualties permanently enable the count
//! checks. The world already remembers all losses via monotonic unit IDs.
use super::{ENEMY, HUMAN};
use crate::session::{invalid, take};
use crate::world::{Pos, World};
use std::io;

const BRIEFING: u64 = 688;
const CHECK: u64 = 690;
const WAVE: u64 = Ed2::WAVE_INTERVAL;
fn poll(t: u64) -> bool {
    t >= CHECK && (t - CHECK).is_multiple_of(101)
}
fn halt((vehicles, buildings): (u32, u32)) -> bool {
    buildings == 0 || vehicles < 8 && buildings < 8
}
fn beaten((vehicles, buildings): (u32, u32)) -> bool {
    vehicles < 10 && buildings < 5
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Ed2 {
    points: [Pos; 9],
    tick: u64,
    stopped: bool,
    decision: u64,
    failed: bool,
}

impl Ed2 {
    pub(crate) const WAVE_INTERVAL: u64 = 6688;

    pub(crate) fn new(w: &World, points: [Pos; 9]) -> io::Result<Self> {
        Self {
            points,
            tick: 0,
            stopped: false,
            decision: 0,
            failed: false,
        }
        .validated(w)
    }

    pub fn point(self, n: usize) -> Option<Pos> {
        self.points.get(n).copied()
    }
    pub fn enemy_ai(self) -> bool {
        self.tick >= 3
    }
    pub fn goals(self) -> [u8; 1] {
        [u8::from(self.decision != 0) + u8::from(self.failed)]
    }
    pub fn enabled(self) -> [bool; 1] {
        [self.tick >= BRIEFING]
    }
    pub fn wave_period(self) -> u64 {
        if self.tick >= BRIEFING && !self.stopped {
            WAVE
        } else {
            0
        }
    }
    pub fn result_tick(self) -> Option<u64> {
        let end = self
            .decision
            .checked_add(if self.failed { 21 } else { 0 })?;
        (self.decision != 0 && self.tick >= end).then_some(end)
    }
    pub fn outcome(self) -> Option<bool> {
        self.result_tick().map(|_| !self.failed)
    }
    pub(super) fn description(self) -> String {
        match self.outcome() {
            Some(true) => "ED victory - UCS base defeated",
            Some(false) => "ED defeat - base lost",
            None if self.failed => "ED forces destroyed",
            None => "ED assault - reduce UCS to fewer than 10 vehicles and 5 buildings",
        }
        .into()
    }

    pub(super) fn step(&mut self, w: &mut World) {
        let Some(t) = w.tick().checked_add(1) else {
            return;
        };
        self.tick = t;
        if self.result_tick().is_some_and(|end| t > end) {
            return;
        }
        if (100..=520).contains(&t) && t.is_multiple_of(20) {
            for &at in &self.points[..5] {
                w.show_ed_area(at, 7);
            }
        }
        if self.decision == 0 && poll(t) && w.lost_units() > 0 {
            let enemy = w.conquest_counts(ENEMY);
            self.stopped |= halt(enemy);
            if beaten(enemy) {
                self.decision = t;
            } else if w.conquest_counts(HUMAN) == (0, 0) {
                self.failed = true;
                self.decision = t;
            }
        }
        if self.wave_period() != 0 && t.is_multiple_of(WAVE) {
            let dest = self.points[7 + usize::from(w.draw_random() % 2)];
            let n = (3 + w.armed_count(HUMAN) - w.armed_count(ENEMY)).clamp(10, 40) as usize;
            let mut wave = [0, 1].repeat(n / 4);
            wave.resize(wave.len() + n / 5, 2);
            // The installation does not define the final UCSUSS3 hull.
            // Its failed requests occupy no space and allocate no IDs.
            w.send_wave(self.points[5], dest, &wave);
        }
    }

    pub(super) fn encode(self) -> Vec<u8> {
        let mut b = vec![8, u8::from(self.stopped), u8::from(self.failed)];
        b.extend(self.decision.to_le_bytes());
        for p in self.points {
            b.extend(p.x.to_le_bytes());
            b.extend(p.y.to_le_bytes());
        }
        b
    }

    pub(super) fn decode(mut data: &[u8], w: &World) -> io::Result<Self> {
        let [stopped, failed] = take(&mut data)?;
        let decision = u64::from_le_bytes(take(&mut data)?);
        let mut points = [Pos { x: 0, y: 0 }; 9];
        for point in &mut points {
            point.x = u16::from_le_bytes(take(&mut data)?);
            point.y = u16::from_le_bytes(take(&mut data)?);
        }
        if !data.is_empty() || stopped > 1 || failed > 1 {
            return Err(invalid("invalid ED2 flags or length"));
        }
        Self {
            points,
            tick: w.tick(),
            stopped: stopped != 0,
            decision,
            failed: failed != 0,
        }
        .validated(w)
    }

    fn valid_victory(self, enemy: (u32, u32)) -> bool {
        // State checks precede timer dispatch. If a poll and wave
        // coincide (first at 86944), the save also contains up to
        // 28 new attackers. Only 8 or 9 survivors keep the timer on.
        if self.stopped {
            return beaten(enemy) && halt(enemy);
        }
        (1..5).contains(&enemy.1)
            && (8..=if self.decision.is_multiple_of(WAVE) {
                37
            } else {
                9
            })
                .contains(&enemy.0)
    }

    fn validated(self, w: &World) -> io::Result<Self> {
        let enemy = w.conquest_counts(ENEMY);
        if !w.ed2()
            || !w.tracks_exploration()
            || !w.has_constructor()
            || self
                .points
                .iter()
                .any(|p| w.land().point(p.x, p.y).is_none())
            || !self.points[7..].iter().all(|&p| w.standable(p))
            || self.tick >= 100 && self.points[..5].iter().any(|&p| !w.explored(HUMAN, p))
            || self.stopped && (self.tick < CHECK || w.lost_units() == 0 || !halt(enemy))
            || self.decision == 0 && self.failed
            || self.decision != 0
                && (!poll(self.decision)
                    || self.decision > self.tick
                    || w.lost_units() == 0
                    || self.failed && w.conquest_counts(HUMAN) != (0, 0)
                    || !self.failed && !self.valid_victory(enemy))
            || self
                .result_tick()
                .is_some_and(|end| self.tick - end >= crate::session::TICKS_PER_TURN as u64)
        {
            return Err(invalid("inconsistent ED2 objective"));
        }
        Ok(self)
    }
}

#[cfg(test)]
mod tests;
