//! LC campaign defense. Poll before objects act. Timers are absolute
//! multiples and are replaced after each wave.
use super::ENEMY;
use crate::session::{invalid, take};
use crate::world::{Pos, World};
use std::io;

const FIRST: u64 = 195;
const POLL: u64 = 201;
const WAVE: u64 = 7000;
const LAST: u64 = 42009;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Lc {
    points: [Pos; 5],
    tick: u64,
    grant: u64,
    loss: u64,
    aim: u8,
}

fn poll(t: u64) -> bool {
    t >= FIRST && (t - FIRST).is_multiple_of(POLL)
}

impl Lc {
    pub(crate) fn new(w: &World, points: [Pos; 5]) -> io::Result<Self> {
        Self {
            points,
            tick: 0,
            grant: 0,
            loss: 0,
            aim: 2,
        }
        .validated(w)
    }
    pub fn enemy_ai(self) -> bool {
        self.tick >= 94
    }
    pub fn enabled(self) -> [bool; 2] {
        [self.enemy_ai(), self.grant != 0]
    }
    pub fn goals(self) -> [u8; 2] {
        if self.grant == 0 {
            [2 * u8::from(self.loss != 0), 0]
        } else {
            [
                1,
                if self.loss != 0 {
                    2
                } else {
                    u8::from(self.outcome() == Some(true))
                },
            ]
        }
    }
    pub fn wave(self) -> u8 {
        if self.grant == 0 {
            0
        } else {
            ((self.tick - self.grant) / WAVE).min(6) as u8
        }
    }
    pub fn timers(self) -> [u64; 2] {
        if self.grant == 0 {
            return [0, 0];
        }
        let last = self.grant + u64::from(self.wave()) * WAVE;
        [
            last.saturating_add(WAVE),
            if self.wave() != 0 && self.tick - last < 2000 {
                last.saturating_add(2000)
            } else {
                0
            },
        ]
    }
    pub fn target(self) -> Pos {
        self.points[usize::from(self.aim)]
    }
    pub fn preferred_kind(self) -> Option<i32> {
        self.enemy_ai().then(|| {
            if self.wave() == 0 {
                2
            } else {
                [9, 12, 23][usize::from(self.aim)]
            }
        })
    }
    pub fn result_tick(self) -> Option<u64> {
        let end = if self.loss != 0 {
            self.loss.checked_add(51)?
        } else if self.grant != 0 {
            self.grant.checked_add(LAST)?
        } else {
            return None;
        };
        (self.tick >= end).then_some(end)
    }
    pub fn outcome(self) -> Option<bool> {
        self.result_tick().map(|_| self.loss == 0)
    }
    pub(super) fn description(self) -> String {
        match self.outcome() {
            Some(true) => "LC victory - research centers defended".into(),
            Some(false) => "LC defeat - research center lost".into(),
            None if self.loss != 0 => "LC research center lost".into(),
            None if self.grant == 0 => "LC defense - repel the first ED force".into(),
            None => format!(
                "LC defense - protect three research centers, wave {}/6",
                self.wave()
            ),
        }
    }

    pub(super) fn step(&mut self, w: &mut World) {
        let Some(t) = w.tick().checked_add(1) else {
            return;
        };
        self.tick = t;
        if self.result_tick().is_some_and(|end| t > end) {
            return;
        }
        if t == 94 {
            w.lc_attack(self.target(), [self.points[3], self.points[4]], 0);
        }
        if self.loss == 0 && poll(t) {
            let count = w.research_centers();
            if count < 3 || self.grant != 0 && count != 3 {
                self.loss = t;
            } else if self.grant == 0 && !w.units().any(|u| u.player() == ENEMY) {
                self.grant = t;
            }
        }
        if self.grant != 0 && t > self.grant && (t - self.grant).is_multiple_of(WAVE) {
            self.aim = (w.draw_random() % 3) as u8;
            let repeats = if self.wave().is_multiple_of(3) { 6 } else { 3 };
            w.lc_attack(self.target(), [self.points[3], self.points[4]], repeats);
        }
        // The script's class mask 1 selects no vehicles. The last poll
        // clears ED's survivors regardless of how many reached the base.
        if self.outcome() == Some(true) {
            w.lc_clear_ed();
        }
    }

    pub(super) fn encode(self) -> Vec<u8> {
        let mut b = vec![9, self.aim];
        b.extend(self.grant.to_le_bytes());
        b.extend(self.loss.to_le_bytes());
        for p in self.points {
            b.extend(p.x.to_le_bytes());
            b.extend(p.y.to_le_bytes());
        }
        b
    }
    pub(super) fn decode(mut data: &[u8], w: &World) -> io::Result<Self> {
        let [aim] = take(&mut data)?;
        let grant = u64::from_le_bytes(take(&mut data)?);
        let loss = u64::from_le_bytes(take(&mut data)?);
        let mut points = [Pos { x: 0, y: 0 }; 5];
        for p in &mut points {
            p.x = u16::from_le_bytes(take(&mut data)?);
            p.y = u16::from_le_bytes(take(&mut data)?);
        }
        if !data.is_empty() {
            return Err(invalid("trailing LC objective data"));
        }
        Self {
            tick: w.tick(),
            aim,
            grant,
            loss,
            points,
        }
        .validated(w)
    }

    fn validated(self, w: &World) -> io::Result<Self> {
        let research = w.research_centers();
        // All LC mission weapons have fixed damage. Only wave selection
        // draws from this generator, once per wave.
        let last_aim = (((w.random_state() >> 16) & 0x7fff) % 3) as u8;
        if !w.lc()
            || self.aim > 2
            || self.points.iter().any(|p| !w.standable(*p))
            || self.grant != 0 && (!poll(self.grant) || self.grant > self.tick)
            || self.loss != 0
                && (!poll(self.loss)
                    || self.loss > self.tick
                    || self.loss <= self.grant
                    || self.grant != 0 && self.loss - self.grant > LAST
                    || research == 3)
            || self.aim != if self.wave() == 0 { 2 } else { last_aim }
            || !w.valid_lc_waves(
                [0, 36, 72, 144, 180, 216, 288][usize::from(self.wave())],
                self.enemy_ai().then(|| self.target()),
                self.grant != 0,
            )
            || self.outcome() == Some(true)
                && (research != 3 || w.units().any(|u| u.player() == ENEMY))
            || self
                .result_tick()
                .is_some_and(|end| self.tick - end >= crate::session::TICKS_PER_TURN as u64)
        {
            return Err(invalid("inconsistent LC objective"));
        }
        Ok(self)
    }
}
