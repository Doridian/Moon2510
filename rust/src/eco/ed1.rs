//! LS_ED_M01 mission oracle. Run the installed script with observations from
//! before object actions, then send the losses from those actions. Effects
//! are requests only. Movies, camera, AI configuration and research are
//! ignored. Campaign messages are returned to the caller, never dispatched.
pub use super::ucs3::Counts;
use super::{
    Instance, Natives, Script,
    startup::{self, Spawn},
};
use crate::mission::{Layer, Location, Mission};
use crate::session::invalid;
use std::collections::BTreeMap;
use std::io;

const OWNER: i32 = 17;
const PLAYER: i32 = 256;
const ED: i32 = PLAYER + 2;
const LC: i32 = PLAYER + 3;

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
}

#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct Effects {
    pub spawns: Vec<Spawn>,
    pub attack: Option<Location>,
    pub clear_human: bool,
    /// ED ShowArea calls, always radius six and all object kinds.
    pub show: Vec<Location>,
    pub random: Option<u32>,
    pub funding: BTreeMap<u8, u32>,
    pub enemy_ai: Option<bool>,
}

#[derive(Clone)]
struct Host<'s> {
    mission: &'s Mission,
    script: &'s Script,
    inputs: Inputs,
    effects: Effects,
    tick: u32,
    timers: [u32; 8],
    goals: [u8; 2],
    enabled: [bool; 2],
    message: Option<(i32, i32)>,
    outcome: Option<bool>,
    payout: Option<[i32; 4]>,
    ending: bool,
}

fn number(n: u32) -> io::Result<i32> {
    i32::try_from(n).map_err(|_| invalid("ED mission value exceeds signed word"))
}

impl Host<'_> {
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

impl Natives for Host<'_> {
    fn call(&mut self, native: u32, args: &[i32], _: &mut [i32]) -> io::Result<i32> {
        match (native, args) {
            (404, []) => return Ok(1),
            (1110, [OWNER, slot @ 1..=3]) => return Ok(PLAYER + slot),
            (1111, [OWNER]) => return number(self.tick),
            (1113, [OWNER, id @ (0 | 2), period]) if *period >= 0 => {
                self.timers[*id as usize] = *period as u32
            }
            (1072, [OWNER, 0..=1, key]) => {
                startup::text(self.script, *key)?;
            }
            (1108, [OWNER, i @ 0..=1, result @ 0..=2]) => self.goals[*i as usize] = *result as u8,
            (1109, [OWNER, i @ 0..=1, on @ 0..=1]) => self.enabled[*i as usize] = *on == 1,
            (1114, [1, result @ 1..=2]) if self.message.is_none() => {
                self.message = Some((1, *result))
            }
            (1112, [OWNER, result @ 0..=1]) if self.outcome.is_none() => {
                self.outcome = Some(*result == 1)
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
            (1096, [OWNER, 4, x, y, 0, 6, 7]) if self.effects.show.len() < 3 => {
                self.effects.show.push(self.target(*x, *y, 13..=15)?);
            }
            (1099, [OWNER, 4, x, y, 0, 200])
                if *x == i32::from(self.mission.width() / 2)
                    && *y == i32::from(self.mission.height() / 2)
                    && !self.effects.clear_human =>
            {
                self.effects.clear_human = true
            }
            (539, [ED]) => return number(self.inputs.human.buildings),
            (539, [LC]) => return number(self.inputs.enemy.buildings),
            (542, [ED]) => return number(self.inputs.human.vehicles),
            (541, [ED, 0x200f]) => return number(self.inputs.human_armed),
            (541, [LC, 0x200f]) => return number(self.inputs.enemy_armed),
            (556, [ED]) => return number(self.inputs.cash),
            (557, [player @ (ED | LC), cash]) if self.tick == 1 && *cash >= 0 => {
                self.effects
                    .funding
                    .insert((*player - PLAYER) as u8, *cash as u32);
            }
            (536, [LC, on @ 0..=1]) => self.effects.enemy_ai = Some(*on == 1),
            (462, [ED | LC, _, _, 0, 0, _, _, _, _, _, 0..=3])
                if self.effects.spawns.len() < 40 =>
            {
                let spawn = startup::decode_spawn(self.script, self.mission, args)?;
                self.effects.spawns.push(spawn);
                // No handles persist between ticks in this mission.
                return Ok(4095 + self.effects.spawns.len() as i32);
            }
            (493, [LC, x, y, 0]) if self.effects.attack.is_none() => {
                self.effects.attack = Some(self.target(*x, *y, 14..=14)?)
            }
            // Random from src/natives_mission.cpp. Record the new state even
            // when the roll does not affect the selected map point.
            (5, [3]) if self.effects.random.is_none() => {
                let r = self
                    .inputs
                    .random
                    .wrapping_mul(214013)
                    .wrapping_add(2531011);
                self.effects.random = Some(r);
                return Ok(((r >> 16) & 0x7fff) as i32 % 3);
            }
            (524, [ED]) => return Ok(42), // Name token used only by the briefing.
            (
                410..=412
                | 473
                | 479
                | 480
                | 483
                | 484
                | 486
                | 488
                | 489
                | 505
                | 506
                | 526
                | 527
                | 535
                | 560
                | 561
                | 938
                | 1070
                | 1084
                | 1244,
                _,
            ) => {}
            _ => {
                return Err(invalid(format!(
                    "unsupported ED1 call #{native} at tick {}",
                    self.tick
                )));
            }
        }
        Ok(0)
    }
}

#[derive(Clone)]
pub struct Raid<'s> {
    instance: Instance<'s>,
    host: Host<'s>,
}
impl<'s> Raid<'s> {
    pub fn new(script: &'s Script, mission: &'s Mission) -> io::Result<Self> {
        if script.events().len() != 22
            || script.states().len() != 12
            || [0, 2, 11, 12, 13].iter().any(|&i| script.events()[i] == 0)
        {
            return Err(invalid("expected ED mission 1 script"));
        }
        Ok(Self {
            instance: Instance::new(script, OWNER)?,
            host: Host {
                mission,
                script,
                inputs: Inputs::default(),
                effects: Effects::default(),
                tick: 0,
                timers: [0; 8],
                goals: [0; 2],
                enabled: [false; 2],
                message: None,
                outcome: None,
                payout: None,
                ending: false,
            },
        })
    }

    pub fn step(&mut self, inputs: Inputs) -> io::Result<Effects> {
        if self.outcome().is_some() {
            return Ok(Effects::default());
        }
        if inputs.human_armed > inputs.human.vehicles || inputs.enemy_armed > inputs.enemy.vehicles
        {
            return Err(invalid("impossible ED1 armed count"));
        }
        let mut next = self.clone();
        let host = &mut next.host;
        host.inputs = inputs;
        host.tick = host
            .tick
            .checked_add(1)
            .ok_or_else(|| invalid("ED1 clock overflow"))?;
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
        if self.outcome().is_some() {
            return Ok(());
        }
        if self.host.tick == 0 {
            return Err(invalid("ED1 loss before startup"));
        }
        self.instance
            .event(if building { 12 } else { 11 }, &[4000], &mut self.host)?;
        Ok(())
    }

    /// Execute the actual teardown. The payout is chosen by the mission
    /// script and does not track the balance used by the second objective.
    pub fn finish(&mut self) -> io::Result<[i32; 4]> {
        if self.outcome().is_none() || self.host.ending {
            return Err(invalid("unexpected ED1 teardown"));
        }
        let mut next = self.clone();
        next.host.ending = true;
        next.instance.event(13, &[], &mut next.host)?;
        let payout = next
            .host
            .payout
            .ok_or_else(|| invalid("missing ED1 payout"))?;
        *self = next;
        Ok(payout)
    }
    pub fn goals(&self) -> [u8; 2] {
        self.host.goals
    }
    pub fn enabled(&self) -> [bool; 2] {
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

#[cfg(test)]
mod tests {
    use super::*;
    use crate::archive::Archive;
    use crate::mission::tests::fixture;

    #[test]
    fn timer_dispatch_is_ordered_and_atomic() -> io::Result<()> {
        let mission = Mission::parse(&fixture(true), None)?;
        let mut script = Script {
            variables_size: 8,
            states: vec![0; 12],
            events: vec![1; 22],
            ..Script::default()
        };
        let emit = |s: &mut Script, index, args: &[i32]| {
            for arg in args.iter().rev() {
                s.code.push(0xb8);
                s.code.extend(arg.to_le_bytes());
                s.code.push(0x50);
            }
            s.code.push(0xe8);
            s.links.insert(s.code.len() as u32, index);
            s.code.extend([0; 4]);
        };
        emit(&mut script, 1113, &[OWNER, 0, 1]);
        emit(&mut script, 1113, &[OWNER, 2, 1]);
        script.code.extend([0xb8, 0, 0, 0, 0, 0xc2, 4, 0]);
        script.events[0] = script.code.len() as u32;
        emit(&mut script, 1113, &[OWNER, 2, 0]);
        emit(&mut script, 1109, &[OWNER, 0, 1]);
        script.code.extend([0xb8, 0, 0, 0, 0, 0xc2, 4, 0]);
        script.events[2] = script.code.len() as u32;
        emit(&mut script, 556, &[LC]); // unsupported live balance
        script.code.extend([0xb8, 0, 0, 0, 0, 0xc2, 4, 0]);
        let mut game = Raid::new(&script, &mission)?;
        game.step(Inputs::default())?;
        assert_eq!(game.enabled(), [true, false]);
        assert_eq!(game.timers()[2], 0);
        script.events[0] = script.events[2] - 8; // Return without cancelling the timer.
        let mut game = Raid::new(&script, &mission)?;
        for _ in 0..2 {
            assert!(
                game.step(Inputs::default())
                    .unwrap_err()
                    .to_string()
                    .contains("#556")
            );
            assert_eq!(game.timers(), [0; 8]);
            assert_eq!(game.host.tick, 0);
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed_raid() -> io::Result<()> {
        let path = std::env::var_os("MOON_WD").unwrap();
        let archive = Archive::open(std::path::Path::new(&path))?;
        let (map, _) = archive.mission("!ds_edmission1")?;
        let script = archive.script("ls_ed_m01")?;
        let mut game = Raid::new(&script, &map)?;
        let mut input = Inputs {
            cash: 49_999,
            human: Counts {
                vehicles: 20,
                buildings: 0,
            },
            human_armed: 20,
            random: 12,
            ..Inputs::default()
        };
        assert!(game.finish().is_err());
        assert!(game.lost(false).is_err());
        let startup = game.step(input)?;
        assert_eq!(startup.funding, BTreeMap::from([(2, 15000), (3, 60000)]));
        assert_eq!(startup.spawns, startup::audit(&script, &map)?.spawns);
        for t in 2..=369 {
            let effects = game.step(input)?;
            assert_eq!(effects.enemy_ai, (t == 3).then_some(true));
            assert_eq!(game.enabled(), [t >= 44, false]);
            if (60..=340).contains(&t) && t % 20 == 0 {
                assert_eq!(effects.show, [13, 14, 15].map(|n| map.point(n).unwrap()));
            } else {
                assert!(effects.show.is_empty())
            }
        }
        // Zero buildings only matters after a casualty. The next polling
        // tick awards the constructor and schedules an absolute timer.
        assert_eq!(game.goals(), [0, 0]);
        game.lost(true)?;
        for _ in 370..470 {
            assert!(game.step(input)?.spawns.is_empty());
        }
        let award = game.step(input)?;
        assert_eq!(award.spawns.len(), 1);
        assert_eq!(Some(award.spawns[0].at), map.point(14));
        assert_eq!(game.goals(), [1, 0]);
        assert_eq!(game.timers()[2], 5270);
        let mut defeat = game.clone();
        defeat.lost(false)?;
        for _ in 471..=592 {
            defeat.step(Inputs::default())?;
        }
        assert_eq!(defeat.goals(), [1, 2]);
        assert_eq!(defeat.outcome(), Some(false));
        assert_eq!(defeat.campaign_message(), Some((1, 2)));
        for _ in 471..5270 {
            assert!(game.step(input)?.spawns.is_empty());
        }
        // Observe the script at both caps and near an odd difference.
        for (ours, theirs, count) in [(20, 24, 10), (20, 3, 20), (40, 0, 40)] {
            let mut trial = input;
            trial.human.vehicles = ours;
            trial.human_armed = ours;
            trial.enemy.vehicles = theirs;
            trial.enemy_armed = theirs;
            assert_eq!(game.clone().step(trial)?.spawns.len(), count);
        }
        let effects = game.step(input)?;
        assert_eq!(effects.spawns.len(), 24);
        assert_eq!(effects.random, Some(12 * 214013 + 2531011));
        assert_eq!(effects.attack, map.point(14));
        assert!(
            effects
                .spawns
                .iter()
                .all(|u| u.player == 3 && Some(u.at) == map.point(4))
        );
        assert_eq!(game.goals(), [1, 0]);
        input.cash = 50_000;
        for t in 5271..=5590 {
            let effects = game.step(input)?;
            // 470 + 48 * 101 = 5318. Clear the ED army 21 ticks later.
            assert_eq!(game.goals(), [1, u8::from(t >= 5318)]);
            assert_eq!(effects.clear_human, t == 5339);
            assert_eq!(game.outcome(), (t == 5590).then_some(true));
        }
        assert_eq!(game.campaign_message(), Some((1, 1)));
        assert_eq!(game.finish()?, [3, 10_000, 0, 0]);
        assert!(game.finish().is_err());
        Ok(())
    }
}
