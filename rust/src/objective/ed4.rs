//! LS_ED_M04 on normal difficulty. Both destruction events can end the
//! mission. Otherwise they arm one check for an empty UCS base. The first
//! such check waits until the poll after ED has built eight structures.
use super::{ENEMY, HUMAN};
use crate::session::{TICKS_PER_TURN, invalid, take};
use crate::world::{Pos, World};
use std::io;

const BRIEFING: u64 = 528;
const FIRST: u64 = 530;
const INTERVAL: u64 = 10_000;

fn poll(t: u64) -> bool {
    t >= FIRST && (t - FIRST).is_multiple_of(101)
}

fn wake(t: u64) -> bool {
    // A loss event changes the next state, leaving the current sleep intact.
    matches!(t, 3 | 64 | 215 | 366 | 517 | BRIEFING) || poll(t)
}

fn pairs(human: i32, enemy: i32) -> usize {
    // The script adds the normal difficulty bonus after applying its floor,
    // then divides the capped vehicle count into pairs with integer division.
    ((human - enemy).clamp(4, 39) as usize).div_ceil(2)
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Ed4 {
    points: [Pos; 10],
    tick: u64,
    built: u64,
    target: Option<u8>,
    casualty: bool,
    eliminated: bool,
    end: u64,
}

impl Ed4 {
    pub(crate) fn new(w: &World, points: [Pos; 10]) -> io::Result<Self> {
        Self {
            points,
            tick: 0,
            built: 0,
            target: None,
            casualty: false,
            eliminated: false,
            end: 0,
        }
        .validated(w)
    }

    pub fn point(self, n: usize) -> Option<Pos> {
        self.points.get(n).copied()
    }
    pub fn target(self) -> Option<Pos> {
        self.target.map(|n| self.points[usize::from(n)])
    }
    pub fn goals(self) -> [u8; 2] {
        [
            u8::from(self.built != 0),
            u8::from(self.outcome() == Some(true)),
        ]
    }
    pub fn enabled(self) -> [bool; 2] {
        [self.tick >= BRIEFING && self.end != BRIEFING; 2]
    }
    pub fn enemy_ai(self) -> bool {
        self.tick >= 3 && self.end != 3
    }
    pub fn result_tick(self) -> Option<u64> {
        (self.end != 0).then_some(self.end)
    }
    pub fn outcome(self) -> Option<bool> {
        self.result_tick().map(|_| !self.eliminated)
    }
    pub fn timer(self) -> u32 {
        if self.built == 0 {
            return 0;
        }
        let cycles = (self.tick - self.built) / INTERVAL;
        (self.built + (cycles + 1) * INTERVAL) as u32
    }
    pub fn reveal_timer(self) -> u32 {
        if self.enemy_ai() && (self.tick < 517 || self.end == 517) {
            20
        } else {
            0
        }
    }
    pub(super) fn description(self) -> String {
        match self.outcome() {
            Some(true) => "ED victory - UCS base destroyed",
            Some(false) => "ED defeat - base and vehicles lost",
            None if self.built == 0 => "ED - expand to eight buildings",
            None => "ED - destroy all UCS buildings",
        }
        .into()
    }

    pub(super) fn step(&mut self, w: &mut World) {
        if self.end != 0 {
            return;
        }
        let Some(t) = w.tick().checked_add(1) else {
            return;
        };
        self.tick = t;
        if self.eliminated {
            if wake(t) {
                self.end = t;
            }
        } else if poll(t) {
            if self.built == 0 {
                if w.conquest_counts(HUMAN).1 >= 8 {
                    self.built = t;
                }
            } else if std::mem::take(&mut self.casualty) && w.conquest_counts(ENEMY).1 == 0 {
                self.end = t;
            }
        }

        // Mission::tick dispatches timers after the state.
        if self.reveal_timer() != 0 && t.is_multiple_of(20) {
            for &at in &self.points[..4] {
                w.show_ed_area(at, 7);
            }
        }
        if self.built != 0 && t > self.built && (t - self.built).is_multiple_of(INTERVAL) {
            let index = 6 + (w.draw_random() % 4) as u8;
            self.target = Some(index);
            let n = pairs(w.armed_count(HUMAN), w.armed_count(ENEMY));
            w.send_ed4_wave(
                self.points[4],
                self.points[7],
                self.points[usize::from(index)],
                n,
            );
        }
    }

    pub(super) fn after_step(&mut self, w: &World, loss: bool) {
        if loss && self.end == 0 {
            self.casualty = true;
            self.eliminated = w.conquest_counts(HUMAN) == (0, 0);
        }
    }

    pub(super) fn encode(self) -> Vec<u8> {
        let mut data = vec![
            14,
            u8::from(self.casualty) | u8::from(self.eliminated) << 1,
            self.target.unwrap_or(255),
        ];
        data.extend(self.built.to_le_bytes());
        data.extend(self.end.to_le_bytes());
        for p in self.points {
            data.extend(p.x.to_le_bytes());
            data.extend(p.y.to_le_bytes());
        }
        data
    }

    pub(super) fn decode(mut data: &[u8], w: &World) -> io::Result<Self> {
        let [flags, target] = take(&mut data)?;
        let built = u64::from_le_bytes(take(&mut data)?);
        let end = u64::from_le_bytes(take(&mut data)?);
        let mut points = [Pos { x: 0, y: 0 }; 10];
        for p in &mut points {
            p.x = u16::from_le_bytes(take(&mut data)?);
            p.y = u16::from_le_bytes(take(&mut data)?);
        }
        if !data.is_empty() || flags > 3 || !matches!(target, 6..=9 | 255) {
            return Err(invalid("invalid ED4 state"));
        }
        Self {
            points,
            tick: if end == 0 { w.tick() } else { end },
            built,
            end,
            target: (target != 255).then_some(target),
            casualty: flags & 1 != 0,
            eliminated: flags & 2 != 0,
        }
        .validated(w)
    }

    fn validated(self, w: &World) -> io::Result<Self> {
        let t = self.tick;
        let won = self.outcome() == Some(true);
        if !w.ed4()
            || !w.tracks_exploration()
            || !w.has_constructor()
            || self.points.into_iter().any(|p| !w.standable(p))
            || t >= 20 && self.points[..4].iter().any(|&p| !w.explored(HUMAN, p))
            || t > u64::from(u32::MAX) - INTERVAL
            || w.tick()
                .checked_sub(t)
                .is_none_or(|age| age >= TICKS_PER_TURN as u64)
            || self.end != 0 && !wake(t)
            || self.built != 0 && (!poll(self.built) || self.built > t)
            || !w.valid_ed4_arrivals((self.built != 0).then_some(self.built + INTERVAL))
            || self.target.is_some() != (self.built != 0 && t - self.built >= INTERVAL)
            || self.eliminated != (w.conquest_counts(HUMAN) == (0, 0))
            || self.eliminated && !self.casualty
            || (self.casualty || won) && w.lost_units() == 0
            || won
                && (self.casualty
                    || self.built == 0
                    || !poll(t)
                    || t <= self.built
                    || w.conquest_counts(ENEMY).1 != 0)
        {
            return Err(invalid("inconsistent ED4 schedule"));
        }
        Ok(self)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn pairs_apply_bonus_after_floor_and_before_cap() {
        for (ours, theirs, n) in [
            (0, 50, 2),
            (0, 0, 2),
            (4, 0, 2),
            (5, 0, 3),
            (7, 1, 3),
            (42, 4, 19),
            (40, 1, 20),
            (70, 5, 20),
        ] {
            assert_eq!(pairs(ours, theirs), n);
        }
    }
}
