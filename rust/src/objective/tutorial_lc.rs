//! TutorialLCmis runs one construction lesson at a time. Event 0 also
//! checks exploration and enemy vehicles every 100 ticks, independently.
use crate::{
    session::{invalid, take},
    world::{Orbital, Player, World},
};
use std::io;
const LC: Player = Player(1);
const UCS: Player = Player(0);
const BUILD: [Orbital; 5] = [
    Orbital::Controller,
    Orbital::Panel,
    Orbital::Battery,
    Orbital::Factory,
    Orbital::Mine,
];
const AGAIN: [u64; 6] = [101, 21, 51, 51, 51, 101];

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct TutorialLc {
    // Keep the completion dates so restore can check every poll and unlock.
    dates: [u64; 8],
    baseline: u8,
}

impl TutorialLc {
    pub fn completed(self) -> usize {
        self.dates[..6].iter().take_while(|&&v| v != 0).count()
    }
    pub fn goals(self) -> [u8; 8] {
        self.dates.map(|t| u8::from(t != 0))
    }
    pub fn enabled(self, t: u64) -> [bool; 8] {
        std::array::from_fn(|n| match n {
            0 => t >= 603,
            7 => self.dates[6] != 0,
            _ => self.dates[n - 1] != 0,
        })
    }
    pub fn victory(self) -> bool {
        self.dates[7] != 0
    }
    pub fn enemy_ai(self) -> bool {
        self.dates[3] != 0
    }
    pub fn may_order(self, p: Player) -> bool {
        !self.victory() && (p == LC || p == UCS && self.enemy_ai())
    }
    pub fn tank_target(self) -> u32 {
        4 + u32::from(self.baseline)
    }
    pub fn hint(self) -> &'static str {
        if self.victory() {
            return "Victory | UCS vehicles destroyed";
        }
        match self.completed() {
            0 => "Deploy a solar controller",
            1 => "Deploy four nearby solar panels",
            2 => "Deploy a battery",
            3 => "Deploy a vehicle factory",
            4 => "Deploy a mining facility",
            5 => "Train four more tanks at the factory",
            _ if self.dates[6] == 0 => "Explore and find the UCS base",
            _ => "Destroy all UCS vehicles",
        }
    }
    pub(super) fn description(self) -> String {
        self.hint().to_owned()
    }
    fn first(self, n: usize) -> Option<u64> {
        match n {
            0 => Some(704),
            1..=5 => self.dates[n - 1].checked_add(if n == 5 { 51 } else { 101 }),
            _ => None,
        }
    }
    pub(super) fn step(&mut self, w: &mut World) {
        if self.victory() {
            return;
        }
        let t = w.tick() + 1;
        if t == 603 {
            w.unlock_lesson(1);
        }
        let n = self.completed();
        if let Some(start) = self.first(n)
            && t >= start
            && (t - start).is_multiple_of(AGAIN[n])
        {
            let vehicles = w.conquest_counts(LC).0;
            let done = if n < 5 {
                w.units()
                    .filter(|u| u.player() == LC && u.lc_kind() == Some(BUILD[n].kind()))
                    .count()
                    >= if n == 1 { 4 } else { 1 }
            } else {
                vehicles >= self.tank_target()
            };
            if done {
                self.dates[n] = t;
                if n < 4 {
                    w.unlock_lesson((n + 2) as u8);
                }
                if n == 4 {
                    self.baseline = vehicles.min(3) as u8;
                }
            }
            if vehicles == 0 && (done && n == 1 || !done && (2..=4).contains(&n)) {
                w.training_rescue();
            }
        }
        if t.is_multiple_of(100) {
            if self.dates[6] == 0 && w.tutorial_lc_enemy().is_some_and(|p| w.explored(LC, p)) {
                self.dates[6] = t;
            }
            // The victory announcement is the final event. No EndMission.
            if w.conquest_counts(UCS).0 == 0 {
                self.dates[7] = t;
            }
        }
    }
    pub(super) fn encode(self) -> Vec<u8> {
        let mut b = vec![36, self.baseline];
        for t in self.dates {
            b.extend(t.to_le_bytes())
        }
        b
    }
    pub(super) fn decode(mut b: &[u8], w: &World) -> io::Result<Self> {
        let [baseline] = take(&mut b)?;
        let mut g = Self {
            baseline,
            ..Self::default()
        };
        for t in &mut g.dates {
            *t = u64::from_le_bytes(take(&mut b)?);
        }
        let invalid_state = || invalid("inconsistent LC tutorial checkpoint");
        let t = w.tick();
        let n = g.completed();
        if !b.is_empty()
            || !w.tutorial_lc()
            || g.dates.iter().any(|&d| d > t)
            || g.dates[n..6].iter().any(|&v| v != 0)
            || baseline > 3
            || n < 5 && baseline != 0
            || w.training_unlock() != Some(if t < 603 { 0 } else { (n.min(4) + 1) as u8 })
            || g.dates[6..].iter().any(|t| !t.is_multiple_of(100))
            || g.dates[6] != 0 && !w.tutorial_lc_enemy().is_some_and(|p| w.explored(LC, p))
            || g.victory() && (g.dates[7] != t || w.conquest_counts(UCS).0 != 0)
            // Reinforcements arrive only after the whole army is gone.
            // The goal always needs at least four paid launches.
            || n == 6 && !w.produced_at_least(crate::world::Building::Factory, 4)
            || w.training_grants() > 0 && n<2
        {
            return Err(invalid_state());
        }
        for i in 0..n {
            let first = g.first(i).ok_or_else(invalid_state)?;
            let d = g.dates[i];
            if d < first
                || !(d - first).is_multiple_of(AGAIN[i])
                || i < 5 && w.training_delivered(BUILD[i]) < if i == 1 { 4 } else { 1 }
            {
                return Err(invalid_state());
            }
        }
        Ok(g)
    }
}
