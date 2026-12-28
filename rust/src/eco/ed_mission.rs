//! Shared LS_ED_M01 through LS_ED_M04 mission oracles. Run the installed script
//! with observations before object actions, then send the losses. Effects
//! are requests only. Movies, camera, AI configuration and research are
//! ignored. Campaign messages are returned to the caller, never dispatched.
pub use super::ucs3::Counts;
use super::{
    Instance, Natives, Script,
    startup::{self, Spawn},
};
use crate::mission::{Layer, Location, Mission};
use crate::parameters::Parameters;
use crate::session::invalid;
use std::collections::BTreeMap;
use std::io;

const OWNER: i32 = 17;
const PLAYER: i32 = 256;
const ED: i32 = PLAYER + 2;
const LC: i32 = PLAYER + 3;
const UCS: i32 = PLAYER + 1;

#[derive(Clone, Copy)]
pub(super) enum Scenario<'s> {
    Raid,
    Assault(&'s Parameters),
    Escort,
    Siege,
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Inputs {
    pub human: Counts,
    pub enemy: Counts,
    /// GetNumberOfUnits(0x200f) excludes builders, carriers and buildings.
    pub human_armed: u32,
    pub enemy_armed: u32,
    pub cash: u32,
    /// Pre-action simulation random state, shared with combat.
    pub random: u32,
    pub escort: super::ed3::Observations,
}

#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct Effects {
    pub spawns: Vec<Spawn>,
    /// Indices in spawns for which make_unit_by_names returned null.
    pub failed: Vec<usize>,
    pub attack: Option<Location>,
    pub clear_human: bool,
    /// ED ShowArea calls, all object kinds, radius six for ED1 and seven for ED2 and ED4.
    pub show: Vec<Location>,
    pub random: Option<u32>,
    pub funding: BTreeMap<u8, u32>,
    pub enemy_ai: Option<bool>,
}

#[derive(Clone)]
struct Host<'s, const N: usize> {
    scenario: Scenario<'s>,
    mission: &'s Mission,
    script: &'s Script,
    inputs: Inputs,
    effects: Effects,
    tick: u32,
    timers: [u32; 8],
    goals: [u8; N],
    enabled: [bool; N],
    message: Option<(i32, i32)>,
    outcome: Option<bool>,
    payout: Option<[i32; 4]>,
    ending: bool,
    trucks: [bool; 6],
}

fn number(n: u32) -> io::Result<i32> {
    i32::try_from(n).map_err(|_| invalid("ED mission value exceeds signed word"))
}

impl<const N: usize> Host<'_, N> {
    fn point(&self, n: u32) -> io::Result<Location> {
        self.mission
            .point(n)
            .filter(|p| p.layer == Layer::Surface)
            .ok_or_else(|| invalid("missing ED surface point"))
    }

    fn target(
        &self,
        x: i32,
        y: i32,
        points: std::ops::RangeInclusive<u32>,
    ) -> io::Result<Location> {
        for n in points {
            let p = self.point(n)?;
            if i32::from(p.x) == x && i32::from(p.y) == y {
                return Ok(p);
            }
        }
        Err(invalid("unexpected ED mission target"))
    }
}

impl<const N: usize> Natives for Host<'_, N> {
    fn call(&mut self, native: u32, args: &[i32], _: &mut [i32]) -> io::Result<i32> {
        let (mission, enemy, timer, roll) = match self.scenario {
            Scenario::Raid => (1, LC, 2, 3),
            Scenario::Assault(_) => (2, UCS, 1, 2),
            Scenario::Escort => (3, LC, 1, 3),
            Scenario::Siege => (4, UCS, 1, 4),
        };
        match (native, args) {
            (404, []) => return Ok(1),
            (1110, [OWNER, slot @ 1..=3]) => return Ok(PLAYER + slot),
            (1111, [OWNER]) => return number(self.tick),
            (1113, [OWNER, id, period]) if (*id == 0 || *id == timer) && *period >= 0 => {
                self.timers[*id as usize] = *period as u32
            }
            (1072, [OWNER, i, key]) if (*i as usize) < N => {
                startup::text(self.script, *key)?;
            }
            (1108, [OWNER, i, result @ 0..=2]) if (*i as usize) < N => {
                self.goals[*i as usize] = *result as u8
            }
            (1109, [OWNER, i, on @ 0..=1]) if (*i as usize) < N => {
                self.enabled[*i as usize] = *on == 1
            }
            (1114, [slot, result @ 1..=2]) if *slot == mission && self.message.is_none() => {
                self.message = Some((mission, *result))
            }
            (1112, [OWNER, result @ 0..=1]) if self.outcome.is_none() => {
                self.outcome = Some(*result == 1)
            }
            (1088, [OWNER, 1]) if matches!(mission, 2 | 3) && self.outcome.is_none() => {
                self.outcome = Some(true)
            }
            (403, [0, 3, cash, 0, 0]) if self.ending && self.payout.is_none() && *cash >= 0 => {
                self.payout = Some([3, *cash, 0, 0])
            }
            (532 | 533, [ED]) => {
                let start = self
                    .mission
                    .starts()
                    .iter()
                    .find(|p| p.slot == 2)
                    .ok_or_else(|| invalid("missing ED start"))?;
                return Ok(if native == 532 { start.y } else { start.x }.into());
            }
            (1080 | 1081, [OWNER, n @ 0..=18]) => {
                let p = self.point(*n as u32)?;
                return Ok(if native == 1080 { p.y } else { p.x }.into());
            }
            (1089, [OWNER]) => return Ok(self.mission.height().into()),
            (1091, [OWNER]) => return Ok(self.mission.width().into()),
            (512, [ED]) => return Ok(4),
            (1096, [OWNER, 4, x, y, 0, 6, 7]) if mission == 1 && self.effects.show.len() < 3 => {
                self.effects.show.push(self.target(*x, *y, 13..=15)?);
            }
            (1096, [OWNER, 4, x, y, 0, 7, 7]) if mission == 2 && self.effects.show.len() < 5 => {
                self.effects.show.push(self.target(*x, *y, 0..=4)?);
            }
            (1096, [OWNER, 4, x, y, 0, 7, 7]) if mission == 4 && self.effects.show.len() < 4 => {
                self.effects.show.push(self.target(*x, *y, 0..=3)?);
            }
            (1099, [OWNER, 4, x, y, 0, 200])
                if mission == 1
                    && *x == i32::from(self.mission.width() / 2)
                    && *y == i32::from(self.mission.height() / 2)
                    && !self.effects.clear_human =>
            {
                self.effects.clear_human = true
            }
            (539, [ED]) => return number(self.inputs.human.buildings),
            (539, [p]) if *p == enemy => return number(self.inputs.enemy.buildings),
            (542, [ED]) => return number(self.inputs.human.vehicles),
            (542, [p]) if *p == enemy && mission != 1 => return number(self.inputs.enemy.vehicles),
            (541, [ED, 0x200f]) => return number(self.inputs.human_armed),
            (541, [p, 0x200f]) if *p == enemy => return number(self.inputs.enemy_armed),
            (556, [ED]) => return number(self.inputs.cash),
            (557, [player, cash])
                if (self.tick == 1 && (*player == ED || *player == enemy) && *cash >= 0)
                    || (self.ending && mission != 1 && *player == ED && *cash == 0) =>
            {
                self.effects
                    .funding
                    .insert((*player - PLAYER) as u8, *cash as u32);
            }
            (536, [p, on @ 0..=1]) if *p == enemy => self.effects.enemy_ai = Some(*on == 1),
            (462, [player, _, _, 0, 0, _, _, _, _, _, 0..=3])
                if (*player == ED || *player == enemy) && self.effects.spawns.len() < 40 =>
            {
                let spawn = startup::decode_spawn(self.script, self.mission, args)?;
                // src/aibuild.cpp::make_unit_by_names returns null for an
                // absent hull. Preserve the request for diagnostics.
                let absent = matches!(
                    self.scenario,
                    Scenario::Assault(p) if p.kind(&spawn.hull).is_none()
                );
                self.effects.spawns.push(spawn);
                if absent {
                    self.effects.failed.push(self.effects.spawns.len() - 1);
                    return Ok(0);
                }
                // ED3 remaps stored handles into stable convoy slots.
                return Ok(4095 + self.effects.spawns.len() as i32);
            }
            (493, [p, x, y, 0]) if *p == enemy && self.effects.attack.is_none() => {
                let points = match mission {
                    1 => 14..=14,
                    2 => 7..=8,
                    4 => 6..=9,
                    _ => 4..=6,
                };
                self.effects.attack = Some(self.target(*x, *y, points)?)
            }
            // Random from src/natives_mission.cpp. Record the new state even
            // when the roll does not affect the selected map point.
            (5, [n]) if *n == roll && self.effects.random.is_none() => {
                let r = self
                    .inputs
                    .random
                    .wrapping_mul(214013)
                    .wrapping_add(2531011);
                self.effects.random = Some(r);
                return Ok(((r >> 16) & 0x7fff) as i32 % roll);
            }
            (524, [ED]) => return Ok(42), // Name token used only by the briefing.
            (410..=412 | 473 | 479 | 480 | 483..=489 | 505..=508 | 526 | 527 | 535, _)
            | (560 | 561 | 938 | 1070 | 1084 | 1244, _) => {}
            _ if mission == 3 => {
                return super::ed3::native(
                    native,
                    args,
                    self.mission,
                    self.inputs.escort,
                    &mut self.trucks,
                    &self.effects,
                );
            }
            _ => {
                return Err(invalid(format!(
                    "unsupported ED{mission} call #{native} at tick {}",
                    self.tick
                )));
            }
        }
        Ok(0)
    }
}

#[derive(Clone)]
pub struct EdMission<'s, const N: usize> {
    instance: Instance<'s>,
    host: Host<'s, N>,
}

impl<'s, const N: usize> EdMission<'s, N> {
    pub(super) fn start(
        script: &'s Script,
        mission: &'s Mission,
        scenario: Scenario<'s>,
    ) -> io::Result<Self> {
        let (states, timer) = match scenario {
            Scenario::Raid => (12, 2),
            Scenario::Assault(_) => (7, 1),
            Scenario::Escort => (9, 1),
            Scenario::Siege => (8, 1),
        };
        if script.events().len() != 22
            || script.states().len() != states
            || (!matches!(scenario, Scenario::Escort) && script.events()[0] == 0)
            || [timer, 11, 12, 13].iter().any(|&i| script.events()[i] == 0)
        {
            return Err(invalid("unexpected ED mission script"));
        }
        Ok(Self {
            instance: Instance::new(script, OWNER)?,
            host: Host {
                scenario,
                mission,
                script,
                inputs: Inputs::default(),
                effects: Effects::default(),
                tick: 0,
                timers: [0; 8],
                goals: [0; N],
                enabled: [false; N],
                message: None,
                outcome: None,
                payout: None,
                ending: false,
                trucks: [false; 6],
            },
        })
    }

    pub fn step(&mut self, inputs: Inputs) -> io::Result<Effects> {
        if self.outcome().is_some() {
            return Ok(Effects::default());
        }
        if inputs.human_armed > inputs.human.vehicles || inputs.enemy_armed > inputs.enemy.vehicles
        {
            return Err(invalid("impossible ED armed count"));
        }
        let mut next = self.clone();
        let host = &mut next.host;
        host.inputs = inputs;
        host.tick = host
            .tick
            .checked_add(1)
            .ok_or_else(|| invalid("ED mission clock overflow"))?;
        next.instance.tick(host)?;
        next.instance
            .mission_timers(host, host.tick.into(), |h| &h.timers)?;
        let effects = std::mem::take(&mut host.effects);
        *self = next;
        Ok(effects)
    }

    /// Both loss handlers mark the force counts dirty. Neither reads the
    /// object, its owner or its remaining hit points.
    pub fn lost(&mut self, building: bool) -> io::Result<()> {
        if matches!(self.host.scenario, Scenario::Escort | Scenario::Siege) {
            return Err(invalid("ED loss requires updated player counts"));
        }
        self.lost_at(building, self.host.inputs.human)
    }

    pub(super) fn lost_at(&mut self, building: bool, human: Counts) -> io::Result<()> {
        if self.outcome().is_some() {
            return Ok(());
        }
        if self.host.tick == 0 {
            return Err(invalid("ED mission loss before startup"));
        }
        let mut host = self.host.clone();
        host.inputs.human = human;
        self.instance
            .event(if building { 12 } else { 11 }, &[4000], &mut host)?;
        self.host = host;
        Ok(())
    }

    pub(super) fn close(&mut self, cash: Option<u32>) -> io::Result<[i32; 4]> {
        if self.outcome().is_none() || self.host.ending {
            return Err(invalid("unexpected ED mission teardown"));
        }
        let mut next = self.clone();
        next.host.ending = true;
        if let Some(balance) = cash {
            next.host.inputs.cash = balance;
        }
        next.instance.event(13, &[], &mut next.host)?;
        let payout = next
            .host
            .payout
            .ok_or_else(|| invalid("missing ED mission payout"))?;
        if let Some(balance) = cash
            && (payout[1] != number(balance)? || next.host.effects.funding.get(&2) != Some(&0))
        {
            return Err(invalid("incorrect ED cash transfer"));
        }
        *self = next;
        Ok(payout)
    }
    pub fn number(&self) -> i32 {
        match self.host.scenario {
            Scenario::Raid => 1,
            Scenario::Assault(_) => 2,
            Scenario::Escort => 3,
            Scenario::Siege => 4,
        }
    }

    pub fn wave_period(&self) -> u32 {
        match self.host.scenario {
            Scenario::Raid => self.host.timers[2],
            Scenario::Assault(_) | Scenario::Escort | Scenario::Siege => self.host.timers[1],
        }
    }

    pub fn tick(&self) -> u32 {
        self.host.tick
    }
    pub fn goals(&self) -> [u8; N] {
        self.host.goals
    }
    pub fn enabled(&self) -> [bool; N] {
        self.host.enabled
    }
    pub fn timers(&self) -> [u32; 8] {
        self.host.timers
    }
    pub fn outcome(&self) -> Option<bool> {
        self.host.outcome
    }
    pub fn campaign_message(&self) -> Option<(i32, i32)> {
        self.host.message
    }
}
