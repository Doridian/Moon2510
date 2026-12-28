//! LS_ED_M06. Observe the registered trucks and army sizes before each tick.
//! The loss callbacks read the surviving trucks immediately after combat.
use super::{
    Instance, Natives, Script,
    startup::{self, Spawn},
};
use crate::{
    archive::Archive,
    mission::{Layer, Location, Mission},
    parameters::Parameters,
    session::invalid,
};
use std::{collections::BTreeMap, io, sync::Arc};

const OWNER: i32 = 17;
const ENEMY: i32 = 256;
const HUMAN: i32 = 258;
const SOUTH: i32 = 264;
const TRUCK: i32 = 4096;

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Inputs {
    pub trucks: [Option<Location>; 3],
    pub human_armed: u32,
    /// Original slot zero.
    pub enemy_armed: u32,
    pub enemy_buildings: u32,
    /// Original slot eight, allied with slot zero.
    pub south_armed: u32,
    pub south_buildings: u32,
    pub random: u32,
}

#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct Effects {
    pub spawns: Vec<Spawn>,
    pub funding: BTreeMap<u8, u32>,
    pub attacks: Vec<(u8, Location)>,
    pub random: Option<u32>,
    pub enemy_ai: Option<bool>,
    pub south_ai: Option<bool>,
    pub controls: Option<bool>,
    pub show: Vec<(Location, u8)>,
    pub alliances: Vec<(u8, u8)>,
}

#[derive(Clone)]
pub struct Dam<'s> {
    vm: Instance<'s>,
    opening: Option<Arc<startup::Report>>,
    host: Host<'s>,
}

// The startup audit resolves each GetUnit using the actual mesh footprint.
// Reuse its handles for the initial container routes and verify every call.
#[derive(Clone)]
struct Opening<'a>(&'a [startup::Call]);
impl Natives for Opening<'_> {
    fn call(&mut self, n: u32, a: &[i32], _: &mut [i32]) -> io::Result<i32> {
        let (call, rest) = self
            .0
            .split_first()
            .ok_or_else(|| invalid("unexpected ED6 startup call"))?;
        if (call.native, call.args.as_slice()) != (n, a) {
            return Err(invalid("ED6 startup diverged"));
        }
        self.0 = rest;
        call.result
            .ok_or_else(|| invalid("unsupported ED6 startup call"))
    }
}

#[derive(Clone)]
struct Host<'s> {
    mission: &'s Mission,
    script: &'s Script,
    inputs: Inputs,
    effects: Effects,
    tick: u32,
    timers: [u32; 8],
    goals: [u8; 3],
    enabled: [bool; 3],
    outcome: Option<bool>,
    message: Option<(i32, i32)>,
    finished: bool,
}
fn number(n: u32) -> io::Result<i32> {
    i32::try_from(n).map_err(|_| invalid("ED6 value exceeds signed word"))
}

impl Host<'_> {
    fn point(&self, n: u32) -> io::Result<Location> {
        self.mission
            .point(n)
            .filter(|p| p.layer == Layer::Surface)
            .ok_or_else(|| invalid("missing ED6 surface point"))
    }
    fn target(&self, x: i32, y: i32, mut range: std::ops::RangeInclusive<u32>) -> io::Result<u32> {
        range
            .find(|&n| {
                self.point(n)
                    .is_ok_and(|p| (i32::from(p.x), i32::from(p.y)) == (x, y))
            })
            .ok_or_else(|| invalid("unexpected ED6 location"))
    }
}
impl Natives for Host<'_> {
    fn call(&mut self, n: u32, a: &[i32], _: &mut [i32]) -> io::Result<i32> {
        let i = self.inputs;
        match (n, a) {
            (1111, [OWNER]) => return number(self.tick),
            (1113, [OWNER, id @ 0..=2, period]) if *period >= 0 => {
                self.timers[*id as usize] = *period as u32
            }
            (1108, [OWNER, g @ 0..=2, v @ 0..=2]) => self.goals[*g as usize] = *v as u8,
            (1109, [OWNER, g @ 0..=2, v @ 0..=1]) => self.enabled[*g as usize] = *v == 1,
            (1114, [6, status @ 1..=2]) if self.message.is_none() => {
                self.message = Some((6, *status))
            }
            (1112, [OWNER, win @ 0..=1]) if self.message == Some((6, 2 - win)) => {
                self.outcome = Some(*win == 1)
            }
            (532 | 533, [HUMAN]) => {
                let s = self
                    .mission
                    .starts()
                    .iter()
                    .find(|s| s.slot == 2)
                    .ok_or_else(|| invalid("missing ED6 start"))?;
                return Ok(if n == 532 { s.y } else { s.x }.into());
            }
            (1080 | 1081, [OWNER, k @ 0..=24]) => {
                let p = self.point(*k as u32)?;
                return Ok(if n == 1080 { p.y } else { p.x }.into());
            }
            (512, [HUMAN]) => return Ok(4),
            (1096, [OWNER, 4, x, y, 0, 8, 7]) if self.effects.show.len() < 2 => {
                let p = self.point(self.target(*x, *y, 7..=8)?)?;
                self.effects.show.push((p, 8));
            }
            (539, [ENEMY]) => return number(i.enemy_buildings),
            (539, [SOUTH]) => return number(i.south_buildings),
            (541, [HUMAN, 0x200f]) => return number(i.human_armed),
            (541, [SOUTH, 0x200f]) => return number(i.south_armed),
            (541, [ENEMY, 0x200f]) => {
                // Timer 2 runs after timer 1 and sees its new combat vehicles.
                let new = self.effects.spawns.iter().filter(|u| u.player == 0).count() as u32;
                return number(
                    i.enemy_armed
                        .checked_add(new)
                        .ok_or_else(|| invalid("ED6 armed overflow"))?,
                );
            }
            (536, [ENEMY, on @ 0..=1]) => self.effects.enemy_ai = Some(*on == 1),
            (536, [SOUTH, on @ 0..=1]) => self.effects.south_ai = Some(*on == 1),
            (553, [from @ (SOUTH | ENEMY), to @ (SOUTH | ENEMY)])
                if from != to && self.effects.alliances.len() < 2 =>
            {
                self.effects
                    .alliances
                    .push(((*from - ENEMY) as u8, (*to - ENEMY) as u8));
            }
            (548, [HUMAN, key @ 0..=2]) => {
                return Ok(if i.trucks[*key as usize].is_some() {
                    TRUCK + key
                } else {
                    0
                });
            }
            (66 | 67, [unit]) if (TRUCK..TRUCK + 3).contains(unit) => {
                let p = i.trucks[(*unit - TRUCK) as usize]
                    .ok_or_else(|| invalid("missing ED6 truck"))?;
                return Ok(if n == 66 { p.y } else { p.x }.into());
            }
            (0, [x, y, a, b]) => {
                let dx = x.abs_diff(*a);
                let dy = y.abs_diff(*b);
                return number(
                    dx.max(dy)
                        .checked_add(dx.min(dy) / 2)
                        .ok_or_else(|| invalid("ED6 distance overflow"))?,
                );
            }
            (411 | 412, [on @ 0..=1]) => {
                let enabled = *on == 1;
                if self.effects.controls.is_some_and(|v| v != enabled) {
                    return Err(invalid("inconsistent ED6 controls"));
                }
                self.effects.controls = Some(enabled);
            }
            (462, [ENEMY | SOUTH, _, _, 0, 0, _, _, _, _, _, 3])
                if self.effects.spawns.len() < 80 =>
            {
                let s = startup::decode_spawn(self.script, self.mission, a)?;
                self.effects.spawns.push(s);
                return Ok(TRUCK + 2 + self.effects.spawns.len() as i32);
            }
            (5, [bound @ (5 | 2)]) => {
                let state = self
                    .effects
                    .random
                    .unwrap_or(i.random)
                    .wrapping_mul(214013)
                    .wrapping_add(2531011);
                self.effects.random = Some(state);
                return Ok(((state >> 16) & 0x7fff) as i32 % bound);
            }
            (493, [owner @ (ENEMY | SOUTH), x, y, 0]) if self.effects.attacks.len() < 2 => {
                let to = self.point(self.target(*x, *y, 13..=17)?)?;
                self.effects.attacks.push(((*owner - ENEMY) as u8, to));
            }
            (524, [HUMAN]) => return Ok(42),
            // Camera, briefing, AI configuration and reference counts do
            // not contribute to the queried observations.
            (
                410 | 473 | 483 | 484 | 486 | 488 | 489 | 490 | 526 | 527 | 535 | 938 | 1070 | 1084
                | 1243 | 1244,
                _,
            ) => {}
            _ => {
                return Err(invalid(format!(
                    "unexpected ED6 call #{n} at tick {}",
                    self.tick
                )));
            }
        }
        Ok(0)
    }
}

pub(crate) fn opening(
    script: &Script,
    mission: &Mission,
    params: &Parameters,
    archive: &Archive,
) -> io::Result<startup::Report> {
    if script.states().len() != 9
        || script.events().len() != 22
        || script
            .events()
            .iter()
            .enumerate()
            .any(|(k, &pc)| (pc != 0) != matches!(k, 0..=2 | 11..=13))
    {
        return Err(invalid("unexpected ED6 mission script"));
    }
    let report = startup::audit_with_assets(script, mission, params, archive)?;
    if report.unsupported.is_some()
        || report.wait != Some(1)
        || !report.goals.keys().copied().eq(0..=2)
        || report.spawns.len() != 3
        || report.timers != [0; 8]
    {
        return Err(invalid("unexpected ED6 startup"));
    }
    // Loss and parking checks address each truck by its registered slot.
    let registered = report
        .calls
        .iter()
        .filter(|c| c.native == 550)
        .map(|c| c.args.as_slice());
    if !registered.eq((0..3).map(|key| [HUMAN, key, TRUCK + key])) {
        return Err(invalid("unexpected ED6 truck registration"));
    }
    Ok(report)
}

impl<'s> Dam<'s> {
    pub fn new(
        script: &'s Script,
        mission: &'s Mission,
        params: &Parameters,
        archive: &Archive,
    ) -> io::Result<Self> {
        let report = opening(script, mission, params, archive)?;
        let host = Host {
            script,
            mission,
            inputs: Inputs::default(),
            effects: Effects::default(),
            tick: 0,
            timers: [0; 8],
            goals: [0; 3],
            enabled: [false; 3],
            message: None,
            outcome: None,
            finished: false,
        };
        for n in [0].into_iter().chain(4..=8).chain(10..=17) {
            host.point(n)?;
        }
        Ok(Self {
            vm: Instance::new(script, OWNER)?,
            opening: Some(Arc::new(report)),
            host,
        })
    }
    pub fn tick(&self) -> u32 {
        self.host.tick
    }
    pub fn goals(&self) -> [u8; 3] {
        self.host.goals
    }
    pub fn enabled(&self) -> [bool; 3] {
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

    pub fn step(&mut self, inputs: Inputs) -> io::Result<Effects> {
        if self.outcome().is_some() {
            return Ok(Effects::default());
        }
        self.validate_trucks(inputs.trucks)?;
        let mut next = self.clone();
        let h = &mut next.host;
        h.tick = h
            .tick
            .checked_add(1)
            .ok_or_else(|| invalid("ED6 clock overflow"))?;
        h.inputs = inputs;
        if let Some(report) = next.opening.take() {
            let mut opening = Opening(&report.calls);
            next.vm.tick(&mut opening)?;
            if !opening.0.is_empty() || report.wait != Some(next.vm.wait()) {
                return Err(invalid("incomplete ED6 startup"));
            }
            h.effects.spawns.clone_from(&report.spawns);
            for (slot, cash) in &report.funding {
                h.effects.funding.insert(
                    *slot,
                    u32::try_from(*cash).map_err(|_| invalid("negative ED6 funding"))?,
                );
            }
            for call in &report.calls {
                if matches!(call.native, 411 | 412) {
                    h.call(call.native, &call.args, &mut [])?;
                }
            }
        } else {
            next.vm.tick(h)?;
        }
        next.vm.mission_timers(h, h.tick.into(), |h| &h.timers)?;
        let fx = std::mem::take(&mut h.effects);
        *self = next;
        Ok(fx)
    }

    fn validate_trucks(&self, trucks: [Option<Location>; 3]) -> io::Result<()> {
        if trucks.into_iter().flatten().any(|at| {
            at.layer != Layer::Surface
                || at.x >= self.host.mission.width()
                || at.y >= self.host.mission.height()
        }) {
            return Err(invalid("invalid ED6 truck position"));
        }
        Ok(())
    }
    pub fn casualty(&mut self, building: bool, trucks: [Option<Location>; 3]) -> io::Result<()> {
        if self.tick() == 0 {
            return Err(invalid("ED6 loss before startup"));
        }
        if self.outcome().is_none() {
            self.validate_trucks(trucks)?;
            let mut next = self.clone();
            next.host.inputs.trucks = trucks;
            next.vm
                .event(if building { 12 } else { 11 }, &[4000], &mut next.host)?;
            *self = next;
        }
        Ok(())
    }
    pub fn finish(&mut self) -> io::Result<()> {
        if self.outcome().is_none() || self.host.finished {
            return Err(invalid("unexpected ED6 teardown"));
        }
        let mut next = self.clone();
        next.vm.event(13, &[], &mut next.host)?;
        if next.host.effects != Effects::default() {
            return Err(invalid("unexpected ED6 payout"));
        }
        next.host.finished = true;
        *self = next;
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn installed() -> io::Result<(Archive, Mission, Script)> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let m = data.mission("!ds_edmission6")?.0;
        let s = data.script("LS_ED_M06")?;
        Ok((data, m, s))
    }

    fn until(g: &mut Dam<'_>, i: Inputs, tick: u32) -> io::Result<Effects> {
        assert!(g.tick() < tick);
        while g.tick() + 1 < tick {
            g.step(i)?;
            assert_eq!(g.outcome(), None, "early ED6 result at {}", g.tick());
        }
        g.step(i)
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed6_convoy_and_losses() -> io::Result<()> {
        let (data, m, s) = installed()?;
        let mut g = Dam::new(&s, &m, &data.parameters()?, &data)?;
        let mut i = Inputs {
            enemy_buildings: 214,
            south_buildings: 125,
            ..Inputs::default()
        };
        let setup = g.step(i)?;
        assert_eq!(setup.funding, [(0, 500000), (2, 15000), (8, 200000)].into());
        assert_eq!(setup.controls, Some(false));
        for (key, u) in setup.spawns.iter().enumerate() {
            assert_eq!(u.hull, "EDUMM11");
            i.trucks[key] = Some(u.at);
        }
        let ai = until(&mut g, i, 3)?;
        assert_eq!(ai.alliances, [(0, 8), (8, 0)]);
        assert_eq!([ai.enemy_ai, ai.south_ai], [Some(true); 2]);
        assert_eq!(until(&mut g, i, 64)?.controls, Some(true));
        assert_eq!(g.enabled(), [true, true, false]);
        assert_eq!(g.timers()[..3], [0, 13064, 13064]);
        until(&mut g, i, 70)?;
        let mut lost = g.clone();
        let survivors = [i.trucks[0], None, None];
        lost.casualty(false, survivors)?;
        assert_eq!(lost.goals(), [0, 2, 0]);
        until(
            &mut lost,
            Inputs {
                trucks: survivors,
                ..i
            },
            167,
        )?;
        assert_eq!(lost.outcome(), Some(false));
        assert_eq!(lost.campaign_message(), Some((6, 2)));
        lost.finish()?;
        // If both enemies lose their last site together, the dam
        // camera takes precedence. Only another casualty restarts the
        // check for the southern army and cancels its timer.
        let mut both = g.clone();
        let mut south = g.clone();
        let clear = Inputs {
            enemy_buildings: 0,
            south_buildings: 0,
            ..i
        };
        both.casualty(true, i.trucks)?;
        until(&mut both, clear, 453)?;
        assert_eq!(both.timers()[..3], [0, 0, 13064]);
        both.casualty(false, i.trucks)?;
        until(&mut both, clear, 554)?;
        assert_eq!(both.timers()[..3], [0, 0, 0]);
        south.casualty(true, i.trucks)?;
        until(
            &mut south,
            Inputs {
                south_buildings: 0,
                ..i
            },
            167,
        )?;
        assert_eq!(south.timers()[..3], [0, 13064, 0]);

        g.casualty(true, i.trucks)?;
        i.enemy_buildings = 0;
        until(&mut g, i, 167)?;
        assert_eq!(g.timers()[..3], [20, 0, 13064]);
        assert_eq!(
            until(&mut g, i, 180)?.show,
            [(m.point(7).unwrap(), 8), (m.point(8).unwrap(), 8)]
        );
        assert_eq!(until(&mut g, i, 188)?.controls, Some(false));
        until(&mut g, i, 440)?;
        assert_eq!(g.timers()[..3], [0, 0, 13064]);
        assert_eq!(until(&mut g, i, 451)?.controls, Some(true));
        assert_eq!(g.goals(), [1, 0, 0]);
        assert_eq!(g.enabled(), [true; 3]);
        let mut dock = m.point(8).unwrap();
        dock.x += 2;
        dock.y += 2;
        i.trucks = [None, m.point(7), Some(dock)];
        g.casualty(false, i.trucks)?;
        until(&mut g, i, 453)?;
        assert_eq!(g.outcome(), None);
        dock.y -= 1;
        i.trucks[2] = Some(dock);
        until(&mut g, i, 554)?;
        assert_eq!(g.outcome(), Some(true));
        assert_eq!(g.goals(), [1; 3]);
        assert_eq!(g.campaign_message(), Some((6, 1)));
        g.finish()?;
        assert!(g.finish().is_err());
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed6_simultaneous_waves() -> io::Result<()> {
        let (data, m, s) = installed()?;
        let mut g = Dam::new(&s, &m, &data.parameters()?, &data)?;
        let mut i = Inputs {
            enemy_buildings: 214,
            south_buildings: 125,
            ..Inputs::default()
        };
        until(&mut g, i, 13063)?;
        for (human_armed, ground, air) in [(0, 0, 0), (8, 6, 0), (20, 16, 1), (240, 40, 40)] {
            i.human_armed = human_armed;
            let mut trial = g.clone();
            let effects = trial.step(i)?;
            assert_eq!(effects.spawns.len(), ground + air);
            let mut r = i.random;
            let mut draw = |bound| {
                r = r.wrapping_mul(214013).wrapping_add(2531011);
                ((r >> 16) & 0x7fff) % bound
            };
            let a = m.point(13 + draw(5)).unwrap();
            let entry = m.point(11 + draw(2)).unwrap();
            let b = m.point(13 + draw(5)).unwrap();
            assert_eq!(effects.random, Some(r));
            assert_eq!(effects.attacks, [(0, a), (8, b)]);
            assert_eq!(trial.timers()[..3], [0, 26064, 26064]);
            for (k, request) in effects.spawns.iter().enumerate() {
                assert_eq!(request.shield, 3);
                if k < ground {
                    assert_eq!(request.player, 0);
                    assert_eq!(request.at, entry);
                    assert_eq!(request.hull, "EDUHT3");
                } else {
                    assert_eq!(request.player, 8);
                    assert_eq!(Some(request.at), m.point(10));
                    assert_eq!(request.hull, "EDUA41");
                }
            }
        }
        Ok(())
    }
}
