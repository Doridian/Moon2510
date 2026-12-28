//! LC finale. The first outpost can fall without losing the mission.
//! A second phase then sends regular waves until ED arrives at tick 90000.
use super::{ENEMY as UCS, HUMAN as LC};
use crate::{
    session::{TICKS_PER_TURN, invalid, take},
    world::{Player, World},
};
use std::io;

fn check(t: u64) -> bool {
    t >= 416 && (t - 416).is_multiple_of(101)
}
fn missile_check(t: u64) -> bool {
    t >= 90609 && (t - 90609).is_multiple_of(51)
}
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct Lc10 {
    tick: u64,
    breached: u64,
    finish: u64,
    success: bool,
    campaign: u64,
    point: u8,
}
impl Lc10 {
    pub(crate) fn new(w: &World) -> io::Result<Self> {
        if !w.lc10()
            || w.tick() != 0
            || w.conquest_counts(LC) != (16, 84)
            || w.conquest_counts(UCS) != (90, 592)
        {
            return Err(invalid("invalid LC10 deployment"));
        }
        Ok(Self {
            point: 2,
            ..Self::default()
        })
    }
    pub fn controls(self) -> bool {
        self.tick >= 405
            && !(90407..90508).contains(&self.tick)
            && (self.campaign == 0
                || self.tick.saturating_sub(self.campaign) < 51
                || self.tick - self.campaign >= 1159)
            && self.outcome().is_none()
    }
    pub fn enemy_ai(self) -> bool {
        self.tick >= 22 && self.outcome().is_none()
    }
    pub fn may_order(self, p: Player) -> bool {
        match p {
            UCS => self.enemy_ai(),
            LC => self.controls(),
            _ => false,
        }
    }
    pub fn outcome(self) -> Option<bool> {
        (self.finish != 0 && self.tick == self.finish).then_some(self.success)
    }
    pub fn result_tick(self) -> Option<u64> {
        self.outcome().map(|_| self.tick)
    }
    pub fn goals(self) -> [u8; 2] {
        [
            if self.breached > 0 { 2 } else { 0 },
            if self.finish == 0 {
                0
            } else if !self.success {
                2
            } else if self.campaign == 0 || self.finish - self.tick <= 21 {
                1
            } else {
                0
            },
        ]
    }
    pub fn enabled(self) -> [bool; 2] {
        [self.tick >= 405, self.breached > 0]
    }
    pub fn timers(self) -> [u32; 8] {
        self.schedule(self.tick)
    }
    // Each ECO timer is set to an absolute upcoming tick. All eight are
    // determined by the clock and first breach, including simultaneous
    // entries and timer 6 possibly expiring after the main timers stop.
    fn schedule(self, tick: u64) -> [u32; 8] {
        let mut out = [0; 8];
        if !(22..90600).contains(&tick) {
            return out;
        }
        let t = tick as u32;
        let breach = self.breached as u32;
        let active = breach != 0 && breach <= t;
        let elapsed = t.saturating_sub(breach);
        if active {
            let support = breach + (t.min(90000) - breach) / 15000 * 15000;
            if support > breach && support + 600 > t {
                out[6] = support + 600;
            }
        }
        if t >= 90000 {
            if t < 90400 {
                out[7] = 90400;
            }
            return out;
        }
        out[2] = 90000;
        let last = if t < 60000 {
            0
        } else {
            60000 + (t - 60000) / 8000 * 8000
        };
        out[5] = if last == 0 { 60000 } else { last + 8000 };
        if active {
            let upcoming = |interval: u32| breach + (elapsed / interval + 1) * interval;
            out[0] = upcoming(8000);
            out[1] = upcoming(15000);
            if last < breach {
                out[3] = upcoming(6000);
            }
            if elapsed < 4000 {
                out[4] = breach + 4000;
            }
        }
        out
    }
    pub fn finale(self) -> bool {
        self.campaign != 0
    }
    fn phase(&mut self, w: &World) {
        let t = self.tick;
        if self.finish != 0 {
            return;
        }
        if t < 90000 && check(t) {
            if self.breached == 0 {
                if w.lc10_losses()[0] > 10 {
                    self.breached = t;
                }
            } else if w.conquest_counts(LC).1 == 0 || w.conquest_counts(UCS).1 == 0 {
                self.success = w.conquest_counts(LC).1 != 0;
                self.finish = t + 51;
            }
        }
        if missile_check(t) {
            let Some(at) = w.lc10_point(39) else { return };
            let crew = w.lc10_missiles();
            if crew
                .into_iter()
                .flatten()
                .filter_map(|id| w.unit(id))
                .any(|u| u.pos().x.abs_diff(at.x) <= 3 && u.pos().y.abs_diff(at.y) <= 3)
            {
                self.campaign = t;
                self.success = true;
                self.finish = t + 1180;
            } else if crew == [None; 3] {
                // ECO waits forever if every recorded missile tank is lost.
                self.finish = t + 51;
            }
        }
    }
    pub(super) fn step(&mut self, w: &mut World) {
        if self.outcome().is_some() {
            return;
        }
        self.tick = w.tick() + 1;
        let t = self.tick;
        if t == 405 {
            w.lc10_start();
        }
        self.phase(w);
        for (i, due) in self.schedule(t - 1).into_iter().enumerate() {
            if u64::from(due) != t || t == 90000 && i > 2 {
                continue;
            }
            match i {
                0 => {
                    let lc = w.lc10_armed(LC);
                    let ucs = w.lc10_armed(UCS);
                    let groups = if lc < ucs {
                        8
                    } else {
                        (6 + (lc - ucs + 1) / 4).min(14)
                    };
                    w.lc10_wave(groups as usize);
                    w.lc10_attack(self.point as usize);
                }
                1 => {
                    w.lc10_support();
                }
                2 => {
                    w.lc10_relief();
                }
                3 => {
                    self.point = 4 + (w.draw_random() % 8) as u8;
                    w.lc10_attack(self.point as usize);
                }
                4 => w.lc10_attack(2),
                5 => {
                    self.point = 9 + (w.draw_random() % 6) as u8;
                    w.lc10_attack(self.point as usize);
                }
                6 => {}
                _ => w.lc10_launch(),
            }
        }
    }
    pub(super) fn description(self) -> String {
        match self.outcome() {
            Some(true) => "Victory | LC campaign complete".into(),
            Some(false) => "Defeat | base or missile team lost".into(),
            _ if self.campaign != 0 => "ED strike underway".into(),
            _ if self.tick >= 90000 => "Protect the ED missile tanks".into(),
            _ => format!(
                "Defend {} | ED support in {} ticks",
                if self.breached == 0 {
                    "the northern outpost"
                } else {
                    "one LC base"
                },
                90000 - self.tick
            ),
        }
    }
    pub(super) fn encode(self) -> Vec<u8> {
        let mut b = vec![32, self.success as u8, self.point];
        for t in [self.tick, self.breached, self.finish, self.campaign] {
            b.extend(t.to_le_bytes());
        }
        b
    }
    pub(super) fn decode(mut b: &[u8], w: &World) -> io::Result<Self> {
        let [won, point] = take(&mut b)?;
        let mut times = [0; 4];
        for n in &mut times {
            *n = u64::from_le_bytes(take(&mut b)?);
        }
        let [tick, breached, finish, campaign] = times;
        let g = Self {
            tick,
            breached,
            finish,
            campaign,
            success: won != 0,
            point,
        };
        if !w.lc10()
            || !b.is_empty()
            || won > 1
            || tick > w.tick()
            || w.tick() - tick >= TICKS_PER_TURN as u64
            || tick != w.tick() && g.outcome().is_none()
            || breached != 0
                && (!check(breached)
                    || breached >= 90000
                    || breached > tick
                    || w.lc10_losses()[0] <= 10)
            || campaign != 0
                && (!missile_check(campaign)
                    || campaign > tick
                    || campaign.checked_add(1180) != Some(finish)
                    || w.lc10_issued()[4] == 0
                    || !g.success)
            || finish == 0 && g.success
            || finish != 0
                && (finish < tick
                    || campaign == 0
                        && (!finish.checked_sub(51).is_some_and(|t| {
                            t <= tick
                                && (check(t) && t < 90000 && breached > 0
                                    || missile_check(t) && !g.success)
                        })))
            || !matches!(point, 2 | 4..=14)
            || tick < 60000 && (breached == 0 || tick < breached + 6000) && point != 2
            || campaign == 0 && finish != 0 && g.success && w.conquest_counts(UCS).1 != 0
            || campaign == 0
                && finish != 0
                && !g.success
                && finish < 90609
                && w.conquest_counts(LC).1 != 0
            || finish >= 90609 && campaign == 0 && w.lc10_missiles() != [None; 3]
            || breached == 0 && (w.lc10_issued()[1] != 0 || w.lc10_issued()[2] != 0)
        {
            return Err(invalid("inconsistent LC10 checkpoint"));
        }
        Ok(g)
    }
}
