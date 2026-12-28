//! LS_UCS_M08. Track both named unit references across the transfer.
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
const HUMAN: i32 = 257;
const GOLAN: i32 = 261;
const LC: i32 = 259;
const HANDLE: i32 = 4096;
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Inputs {
    pub human_buildings: u32,
    pub lc_buildings: u32,
    pub human_units: u32,
    pub golan_buildings: u32,
    pub golan_units: u32,
    pub human_armed: u32,
    pub golan_armed: u32,
    pub random: u32,
}

#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct Effects {
    pub arrivals: Vec<Spawn>,
    pub funding: BTreeMap<u8, u32>,
    pub enemy_ai: Option<bool>,
    pub lc_ai: Option<bool>,
    pub controls: Option<bool>,
    pub transfer: bool,
    pub show: Vec<(Location, u8)>,
    pub random: Option<u32>,
    pub attack: Option<Location>,
}
#[derive(Clone, Copy)]
pub enum Loss {
    Commander,
    Fang,
    Vehicle,
    Building,
}

#[derive(Clone)]
pub struct MissionRun<'s> {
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
            .ok_or_else(|| invalid("unexpected UCS8 startup call"))?;
        if (call.native, call.args.as_slice()) != (n, a) {
            return Err(invalid("UCS8 startup diverged"));
        }
        self.0 = rest;
        call.result
            .ok_or_else(|| invalid("unsupported UCS8 startup call"))
    }
}

#[derive(Clone)]
struct Host<'s> {
    mission: &'s Mission,
    script: &'s Script,
    inputs: Inputs,
    effects: Effects,
    issued: i32,
    tick: u32,
    timers: [u32; 4],
    goals: [u8; 4],
    enabled: [bool; 4],
    outcome: Option<bool>,
    message: Option<(i32, i32)>,
}
fn number(n: u32) -> io::Result<i32> {
    i32::try_from(n).map_err(|_| invalid("UCS8 value exceeds signed word"))
}

impl Host<'_> {
    fn point(&self, n: u32) -> io::Result<Location> {
        // The two reinforcement points are missing on the retail map.
        // Mirror GetPointX/Y after its diagnostic for an absent point.
        if matches!(n, 21 | 22) && self.mission.point(n).is_none() {
            return Ok(Location {
                x: self.mission.width() / 2,
                y: self.mission.height() / 2,
                layer: Layer::Surface,
            });
        }
        self.mission
            .point(n)
            .filter(|p| p.layer == Layer::Surface)
            .ok_or_else(|| invalid("missing UCS8 surface point"))
    }
    fn target(&self, x: i32, y: i32, mut range: std::ops::RangeInclusive<u32>) -> io::Result<u32> {
        range
            .find(|&n| {
                self.point(n)
                    .is_ok_and(|p| (i32::from(p.x), i32::from(p.y)) == (x, y))
            })
            .ok_or_else(|| invalid("unexpected UCS8 location"))
    }
}
impl Natives for Host<'_> {
    fn call(&mut self, n: u32, a: &[i32], _: &mut [i32]) -> io::Result<i32> {
        let i = self.inputs;
        match (n, a) {
            (1111, [OWNER]) => return number(self.tick),
            (1113, [OWNER, id @ 0..=3, period]) if *period >= 0 => {
                self.timers[*id as usize] = *period as u32
            }
            (1108, [OWNER, g @ 0..=3, v @ 0..=2]) => self.goals[*g as usize] = *v as u8,
            (1109, [OWNER, g @ 0..=3, v @ 0..=1]) => self.enabled[*g as usize] = *v == 1,
            (1114, [8, status @ 1..=2]) if self.message.is_none() => {
                self.message = Some((8, *status))
            }
            (1112, [OWNER, win @ 0..=1]) if self.message == Some((8, 2 - win)) => {
                self.outcome = Some(*win == 1)
            }
            (532 | 533, [p @ (HUMAN | GOLAN | LC)]) => {
                let at = self
                    .mission
                    .starts()
                    .iter()
                    .find(|s| i32::from(s.slot) + 256 == *p)
                    .ok_or_else(|| invalid("missing UCS8 start"))?;
                return Ok(if n == 532 { at.y } else { at.x }.into());
            }
            (1080 | 1081, [OWNER, k @ (0..=16 | 21..=22)]) => {
                let p = self.point(*k as u32)?;
                return Ok(if n == 1080 { p.y } else { p.x }.into());
            }
            (512, [HUMAN]) => return Ok(2),
            (1096, [OWNER, 2, x, y, 0, r @ (10 | 15 | 20), 7]) if self.effects.show.len() < 4 => {
                let p = self.point(self.target(*x, *y, 0..=16)?)?;
                self.effects.show.push((p, *r as u8));
            }
            (539, [HUMAN]) => return number(i.human_buildings),
            (539, [LC]) => return number(i.lc_buildings),
            (539, [GOLAN]) => return number(i.golan_buildings),
            (542, [GOLAN]) => return number(i.golan_units),
            (542, [HUMAN]) => return number(i.human_units),
            (541, [GOLAN, 8207]) => return number(i.golan_armed),
            (541, [258, 8207]) => return Ok(0), // ED absent
            (541, [HUMAN, 8207]) => return number(i.human_armed),
            (5, [2]) if self.effects.random.is_none() => {
                let r = i.random.wrapping_mul(214013).wrapping_add(2531011);
                self.effects.random = Some(r);
                return Ok(((r >> 16) & 1) as i32);
            }
            (493, [GOLAN, x, y, 0]) if self.effects.attack.is_none() => {
                self.effects.attack = Some(self.point(self.target(*x, *y, 1..=2)?)?);
            }
            (536, [GOLAN, on @ 0..=1]) => self.effects.enemy_ai = Some(*on == 1),
            (536, [LC, on @ 0..=1]) => self.effects.lc_ai = Some(*on == 1),
            (543, [LC, HUMAN, 4097]) => {}
            (547, [263, HUMAN]) => self.effects.transfer = true,
            (524, [HUMAN]) => return Ok(34),
            (938, [OWNER, _, 34]) => {}
            (411 | 412, [on @ 0..=1]) => {
                let enabled = *on == 1;
                if self.effects.controls.is_some_and(|v| v != enabled) {
                    return Err(invalid("inconsistent UCS8 controls"));
                }
                self.effects.controls = Some(enabled);
            }
            (462, [GOLAN | 263, _, _, 0..=1, 0, _, _, _, _, _, 1 | 3])
                if self.effects.arrivals.len() < 40 =>
            {
                let s = startup::decode_spawn(self.script, self.mission, a)?;
                self.issued = self
                    .issued
                    .checked_add(1)
                    .ok_or_else(|| invalid("UCS8 exhausted unit handles"))?;
                let id = self.issued;
                self.effects.arrivals.push(s);
                return Ok(id);
            }
            (1243, [4097..=4136 | -6016..=-6014])
            | (88, [4097, _])
            | (1244, [0 | 4096..=4136 | -6016..=-6014]) => {}
            // GetUnit at the three LC structures, then queue attacks.
            (1093, [OWNER, x, y, 0]) => return Ok(-6000 - self.target(*x, *y, 14..=16)? as i32),
            (1211, [_, -6016..=-6014])
            | (1212, [_, _, _, 0])
            | (1208 | 1218 | 1222 | 1223, [_]) => {}
            (
                410
                | 473
                | 483
                | 484
                | 486
                | 488
                | 489
                | 490
                | 506
                | 526
                | 527
                | 535
                | 553..=555
                | 1070,
                _,
            ) => {}
            _ => {
                return Err(invalid(format!(
                    "unexpected UCS8 call #{n} at tick {}",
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
    if script.states().len() != 12
        || script.events().len() != 22
        || script
            .events()
            .iter()
            .enumerate()
            .any(|(k, &pc)| (pc != 0) != matches!(k, 0..=1 | 3 | 11..=13))
    {
        return Err(invalid("unexpected UCS8 mission script"));
    }
    let report = startup::audit_with_assets(script, mission, params, archive)?;
    if report.unsupported.is_some()
        || report.wait != Some(1)
        || !report.goals.keys().copied().eq(0..=3)
        || report.spawns.len() != 1
        || report.spawns[0].player != 1
        || report.spawns[0].hull != "UCSU4L1"
        || report.timers != [0; 8]
    {
        return Err(invalid("unexpected UCS8 startup"));
    }
    Ok(report)
}

impl<'s> MissionRun<'s> {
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
            issued: HANDLE,
            tick: 0,
            timers: [0; 4],
            goals: [0; 4],
            enabled: [false; 4],
            message: None,
            outcome: None,
        };
        for n in (0..=16).chain(21..=22) {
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
    pub fn goals(&self) -> [u8; 4] {
        self.host.goals
    }
    pub fn enabled(&self) -> [bool; 4] {
        self.host.enabled
    }
    pub fn timers(&self) -> [u32; 4] {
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
        let mut next = self.clone();
        let h = &mut next.host;
        h.tick = h
            .tick
            .checked_add(1)
            .ok_or_else(|| invalid("UCS8 clock overflow"))?;
        h.inputs = inputs;
        if let Some(report) = next.opening.take() {
            let mut opening = Opening(&report.calls);
            next.vm.tick(&mut opening)?;
            if !opening.0.is_empty() || report.wait != Some(next.vm.wait()) {
                return Err(invalid("incomplete UCS8 startup"));
            }
            for (slot, cash) in &report.funding {
                h.effects.funding.insert(
                    *slot,
                    u32::try_from(*cash).map_err(|_| invalid("negative UCS8 funding"))?,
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

    pub fn casualty(&mut self, loss: Loss) -> io::Result<()> {
        if self.tick() == 0 {
            return Err(invalid("UCS8 casualty before startup"));
        }
        if self.outcome().is_none() {
            let mut next = self.clone();
            let (event, id) = match loss {
                Loss::Commander => (11, HANDLE),
                Loss::Fang => (11, HANDLE + 1),
                Loss::Vehicle => (11, 5000),
                Loss::Building => (12, 5001),
            };
            next.vm.event(event, &[id], &mut next.host)?;
            *self = next;
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ucs8_handles_and_waves() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let a = Archive::open(std::path::Path::new(&dir))?;
        let m = a.mission("!ds_ucsmission8")?.0;
        let s = a.script("ls_ucs_m08")?;
        let mut run = MissionRun::new(&s, &m, &a.parameters()?, &a)?;
        let i = Inputs {
            human_units: 1,
            lc_buildings: 1,
            golan_buildings: 10,
            random: 12,
            ..Inputs::default()
        };
        for t in 1..=2096 {
            let fx = run.step(i)?;
            assert_eq!(
                fx.arrivals.len(),
                match t {
                    56 => 8,
                    309 | 1695 => 5,
                    624 => 9,
                    _ => 0,
                }
            );
            assert_eq!(fx.transfer, t == 2096);
        }
        assert_eq!(run.goals(), [1, 0, 0, 0]);
        assert_eq!(run.timers(), [8000, 6000, 0, 60000]);
        for (loss, g) in [(Loss::Commander, 1), (Loss::Fang, 2)] {
            let mut branch = run.clone();
            branch.casualty(loss)?;
            assert_eq!(branch.goals()[g], 2);
            branch.step(i)?;
            branch.step(i)?;
            assert_eq!(branch.outcome(), Some(false));
            assert_eq!(branch.campaign_message(), Some((8, 2)));
        }
        // Once LC has lost all its buildings, the script stops testing Fang.
        let mut lost_lc = run.clone();
        lost_lc.casualty(Loss::Building)?;
        let gone = Inputs {
            lc_buildings: 0,
            ..i
        };
        lost_lc.step(gone)?;
        lost_lc.step(gone)?;
        lost_lc.casualty(Loss::Fang)?;
        for _ in 0..101 {
            lost_lc.step(gone)?;
        }
        assert_eq!(lost_lc.goals()[2], 0);
        assert_eq!(lost_lc.outcome(), None);
        run.casualty(Loss::Building)?;
        for t in 2097..=60000 {
            let fx = run.step(Inputs {
                human_armed: if t == 12000 { 45 } else { 0 },
                ..i
            })?;
            if t == 8000 || t >= 12000 && t % 6000 == 0 {
                assert_eq!(fx.arrivals.len(), if t == 12000 { 40 } else { 8 });
                assert!(fx.attack.is_some());
            } else {
                assert_eq!(fx.arrivals.len(), 0)
            }
        }
        assert_eq!(run.timers(), [6000, 0, 0, 0]);
        for _ in 0..101 {
            run.step(Inputs {
                golan_buildings: 9,
                ..i
            })?;
        }
        assert_eq!(run.goals(), [1; 4]);
        assert_eq!(run.outcome(), Some(true));
        assert_eq!(run.campaign_message(), Some((8, 1)));
        run.vm.event(13, &[], &mut run.host)?;
        assert_eq!(run.host.effects, Effects::default());
        Ok(())
    }
}
