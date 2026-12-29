//! TutorialUCSmis. The ore lesson uses a balance sample, not lifetime
//! income. The parallel exploration timer runs during every build lesson.
use super::{ENEMY, HUMAN};
use crate::{
    session::{invalid, take},
    world::{Building, World},
};
use std::io;

const START: u64 = 623;
// The UCS harvester does not require ED's mine (lesson 2).
const LESSONS: [usize; 7] = [0, 1, 3, 4, 5, 6, 7];
#[derive(Debug, Clone, Copy, Default, Eq, PartialEq)]
pub struct TutorialUcs {
    started: bool,
    dates: [u64; 10],
    baseline: u32,
}
impl TutorialUcs {
    pub(crate) fn new() -> Self {
        Self::default()
    }
    pub fn goals(self) -> [u8; 10] {
        self.dates.map(|t| u8::from(t != 0))
    }
    pub fn enabled(self) -> [bool; 10] {
        let mut e = [false; 10];
        e[0] = self.started;
        for (i, j) in LESSONS.into_iter().zip([1, 3, 4, 5, 6, 7, 8]) {
            e[j] = self.dates[i] != 0;
        }
        e[9] = self.dates[8] != 0;
        e
    }
    pub fn outcome(self) -> Option<bool> {
        (self.dates[9] != 0).then_some(true)
    }
    pub fn active(self) -> Option<usize> {
        let enabled = self.enabled();
        (0..10).find(|&i| enabled[i] && self.dates[i] == 0)
    }
    fn stage(self) -> u8 {
        if !self.started {
            return 0;
        }
        LESSONS
            .iter()
            .position(|&i| self.dates[i] == 0)
            .map_or(7, |n| n as u8 + 1)
    }
    fn poll(self, i: usize, t: u64) -> bool {
        let (since, first, period) = match i {
            0 => (START, 101, 51),
            1 => (self.dates[0], 101, 51),
            3 => (self.dates[1], 101, 51),
            4 => (self.dates[3], 101, 101),
            5 => (self.dates[4], 101, 51),
            6 => (self.dates[5], 101, 101),
            7 => (self.dates[6], 21, 201),
            _ => return false,
        };
        since != 0
            && t.checked_sub(since)
                .is_some_and(|d| d >= first && (d - first).is_multiple_of(period))
    }
    pub(super) fn step(&mut self, w: &mut World) {
        if self.outcome().is_some() {
            return;
        }
        let t = w.tick() + 1;
        self.started = t >= START;
        if t.is_multiple_of(100) {
            if self.dates[8] == 0
                && w.tutorial_ucs_target()
                    .is_some_and(|at| w.explored(HUMAN, at))
            {
                self.dates[8] = t;
            }
            if !w
                .units()
                .any(|u| u.player() == ENEMY && u.building().is_none())
            {
                self.dates[9] = t;
            }
        }
        if let Some(i) = self.active().filter(|&i| self.poll(i, t)) {
            let ready = {
                let mut units = w.units().filter(|u| u.player() == HUMAN);
                match i {
                    0 => units.any(|u| u.is_power_plant()),
                    1 => units.any(|u| u.building() == Some(Building::Base)),
                    3 => units.any(|u| u.building() == Some(Building::Refinery)),
                    4 => units.filter(|u| u.is_carrier()).count() >= 2,
                    5 => w.credits(HUMAN) > self.baseline,
                    6 => units.any(|u| u.is_factory()),
                    7 => units.filter(|u| u.range() > 0).count() >= 5,
                    _ => false,
                }
            };
            if ready {
                self.dates[i] = t;
                if i == 4 {
                    self.baseline = w.credits(HUMAN);
                }
            } else if i <= 4 {
                w.tutorial_assist(i <= 1);
            }
        }
        w.tutorial_stage_changed(self.stage());
    }
    pub fn description(self) -> String {
        let action = match self.active() {
            Some(0) => "P - build a power plant",
            Some(1) => "H - build a base near power",
            Some(3) => "R - build a refinery near ore",
            Some(4) => "Base - B twice for two harvesters",
            Some(5) => {
                return format!(
                    "UCS - right click ore with a harvester for {} credits",
                    self.baseline.saturating_add(1)
                );
            }
            Some(6) => "F - build a powered factory",
            Some(7) => "Factory - B to train five tanks",
            Some(8) => "Scout the ED base to the northeast",
            Some(9) => "Eliminate all ED vehicles",
            _ => "Training - select your builder",
        };
        if self.outcome().is_some() {
            "UCS training complete".into()
        } else {
            format!("UCS - {action}")
        }
    }
    pub(super) fn encode(self) -> Vec<u8> {
        let mut b = vec![34];
        for t in self.dates {
            b.extend(t.to_le_bytes());
        }
        b.extend(self.baseline.to_le_bytes());
        b
    }
    pub(super) fn decode(mut b: &[u8], w: &World) -> io::Result<Self> {
        let bad = || invalid("invalid UCS tutorial progress");
        let mut s = Self::default();
        for t in &mut s.dates {
            *t = u64::from_le_bytes(take(&mut b)?);
        }
        s.baseline = u32::from_le_bytes(take(&mut b)?);
        let now = if s.dates[9] == 0 {
            w.tick()
        } else {
            s.dates[9]
        };
        s.started = now >= START;
        if !b.is_empty()
            || s.dates[2] != 0
            || w.tutorial_stage() != Some(s.stage())
            || now > w.tick()
            || s.dates.iter().any(|&t| t > now)
            || !s.dates[8].is_multiple_of(100)
            || !s.dates[9].is_multiple_of(100)
            || s.dates[8] > 0
                && !w
                    .tutorial_ucs_target()
                    .is_some_and(|p| w.explored(HUMAN, p))
            || s.dates[9] > 0
                && w.units()
                    .any(|u| u.player() == ENEMY && u.building().is_none())
            || s.dates[4] == 0 && s.baseline != 0
            || u64::from(s.baseline) > u64::from(w.starting_credits(1)) + u64::from(w.income(HUMAN))
        {
            return Err(bad());
        }
        for i in LESSONS {
            let t = s.dates[i];
            if t == 0 {
                continue;
            }
            if !s.poll(i, t)
                || !match i {
                    0 => w.ordered_building(Building::PowerPlant),
                    1 => w.ordered_building(Building::Base),
                    3 => w.ordered_building(Building::Refinery),
                    4 => w.produced_at_least(Building::Base, 2),
                    5 => w.income(HUMAN) > 0,
                    6 => w.ordered_building(Building::Factory),
                    7 => w.produced_at_least(Building::Factory, 5),
                    _ => false,
                }
            {
                return Err(bad());
            }
        }
        Ok(s)
    }
}
