//! LS_UCS_M10. The final campaign callback determines the outcome.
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
const ED: i32 = 258;
const HANDLE: i32 = 4096;
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Inputs {
    pub human_buildings: u32,
    pub ed_buildings: u32,
    pub lc_buildings: u32,
    pub lc_armed: u32,
    pub ed_armed: u32,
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
    pub ed_ai: Option<bool>,
    pub controls: Option<bool>,
    pub show: Vec<Location>,
    pub lc_ai: Option<bool>,
    pub random: Option<u32>,
    pub attack: Option<Location>,
}
#[derive(Clone, Copy)]
pub enum Loss {
    Commander,
    Vehicle,
    Building,
}

#[derive(Clone)]
pub struct MissionRun<'s> {
    vm: Instance<'s>,
    opening: Option<Arc<startup::Report>>,
    host: Host<'s>,
}

use super::ucs9::Opening;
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
    i32::try_from(n).map_err(|_| invalid("UCS10 value exceeds signed word"))
}

impl Host<'_> {
    fn point(&self, n: u32) -> io::Result<Location> {
        self.mission
            .point(n)
            .filter(|p| p.layer == Layer::Surface)
            .ok_or_else(|| invalid("missing UCS10 surface point"))
    }
    fn target(&self, x: i32, y: i32, mut range: std::ops::RangeInclusive<u32>) -> io::Result<u32> {
        range
            .find(|&n| {
                self.point(n)
                    .is_ok_and(|p| (i32::from(p.x), i32::from(p.y)) == (x, y))
            })
            .ok_or_else(|| invalid("unexpected UCS10 location"))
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
            (1114, [10, status @ (2 | 4)]) if self.message.is_none() => {
                self.message = Some((10, *status))
            }
            // Both endings pass 0 to EndMission. TellCampaign's second
            // argument distinguishes the final victory (4) from defeat (2).
            (1112, [OWNER, 0]) if self.message.is_some() => {
                self.outcome = Some(self.message == Some((10, 4)))
            }
            (532 | 533, [p @ (HUMAN | GOLAN | ED)]) => {
                let at = self
                    .mission
                    .starts()
                    .iter()
                    .find(|s| i32::from(s.slot) + 256 == *p)
                    .ok_or_else(|| invalid("missing UCS10 start"))?;
                return Ok(if n == 532 { at.y } else { at.x }.into());
            }
            (1080 | 1081, [OWNER, k @ (1..=3 | 10..=11)]) => {
                let p = self.point(*k as u32)?;
                return Ok(if n == 1080 { p.y } else { p.x }.into());
            }
            (512, [HUMAN]) => return Ok(2),
            (1096, [OWNER, 2, x, y, 0, 30, 7]) if self.tick == 3 => {
                self.effects
                    .show
                    .push(self.point(self.target(*x, *y, 1..=3)?)?);
            }
            (811, [OWNER, _, _, _]) if self.tick.is_multiple_of(100) => {}
            (539, [LC]) => return number(i.lc_buildings),
            (541, [LC, 8207]) => return number(i.lc_armed),
            (536, [LC, on @ 0..=1]) => self.effects.lc_ai = Some(*on == 1),
            (539, [HUMAN]) => return number(i.human_buildings),
            (539, [ED]) => return number(i.ed_buildings),
            (539, [GOLAN]) => return number(i.golan_buildings),
            (542, [GOLAN]) => return number(i.golan_units),
            (542, [HUMAN]) => return number(i.human_units),
            (541, [GOLAN, 8207]) => return number(i.golan_armed),
            (541, [ED, 8207]) => return number(i.ed_armed),
            (541, [HUMAN, 8207]) => return number(i.human_armed),
            (5, [3]) if self.effects.random.is_none() => {
                let r = i.random.wrapping_mul(214013).wrapping_add(2531011);
                self.effects.random = Some(r);
                return Ok((((r >> 16) & 0x7fff) % 3) as i32);
            }
            (493, [GOLAN, x, y, 0]) if self.effects.attack.is_none() => {
                self.effects.attack = Some(self.point(self.target(*x, *y, 1..=3)?)?);
            }
            (536, [GOLAN, on @ 0..=1]) => self.effects.enemy_ai = Some(*on == 1),
            (536, [ED, on @ 0..=1]) => self.effects.ed_ai = Some(*on == 1),
            (524, [HUMAN]) => return Ok(34),
            (938, [OWNER, _, 34]) => {}
            (411 | 412, [on @ 0..=1]) => {
                let enabled = *on == 1;
                if self.effects.controls.is_some_and(|v| v != enabled) {
                    return Err(invalid("inconsistent UCS10 controls"));
                }
                self.effects.controls = Some(enabled);
            }
            (462, [GOLAN, _, _, 0, 0, _, _, _, _, _, 3]) if self.effects.arrivals.len() < 40 => {
                let s = startup::decode_spawn(self.script, self.mission, a)?;
                self.issued = self
                    .issued
                    .checked_add(1)
                    .ok_or_else(|| invalid("UCS10 handle overflow"))?;
                self.effects.arrivals.push(s);
                return Ok(self.issued);
            }
            (1243 | 1244, [0 | 4096 | 100..=114]) => {}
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
                    "unexpected UCS10 call #{n} at tick {}",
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
    if script.states().len() != 8
        || script.events().len() != 22
        || script
            .events()
            .iter()
            .enumerate()
            .any(|(k, &pc)| (pc != 0) != matches!(k, 0..=3 | 11..=13))
    {
        return Err(invalid("unexpected UCS10 mission script"));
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
        return Err(invalid("unexpected UCS10 startup"));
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
        for n in (1..=3).chain(10..=11) {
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
            .ok_or_else(|| invalid("UCS10 clock overflow"))?;
        h.inputs = inputs;
        if let Some(report) = next.opening.take() {
            let mut opening = Opening(&report.calls);
            next.vm.tick(&mut opening)?;
            if !opening.0.is_empty() || report.wait != Some(next.vm.wait()) {
                return Err(invalid("incomplete UCS10 startup"));
            }
            for (slot, cash) in &report.funding {
                h.effects.funding.insert(
                    *slot,
                    u32::try_from(*cash).map_err(|_| invalid("negative UCS10 funding"))?,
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
            return Err(invalid("UCS10 casualty before startup"));
        }
        if self.outcome().is_none() {
            let mut next = self.clone();
            let (event, id) = match loss {
                Loss::Commander => (11, HANDLE),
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
    fn installed_ucs10_ally_and_waves() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let a = Archive::open(std::path::Path::new(&dir))?;
        let m = a.mission("!ds_ucsmission10")?.0;
        let s = a.script("ls_ucs_m10")?;
        let mut run = MissionRun::new(&s, &m, &a.parameters()?, &a)?;
        let i = Inputs {
            human_units: 1,
            ed_buildings: 1,
            lc_buildings: 1,
            golan_buildings: 1,
            random: 12,
            ..Inputs::default()
        };
        for t in 1..=807 {
            let fx = run.step(i)?;
            if t == 3 {
                assert_eq!(fx.show.len(), 3);
            }
            if t == 806 {
                assert_eq!(fx.controls, Some(true));
            }
        }
        let mut win = run.clone();
        win.casualty(Loss::Building)?;
        win.step(Inputs {
            golan_buildings: 0,
            ..i
        })?;
        assert_eq!(win.goals(), [1; 4]);
        assert_eq!(win.outcome(), Some(true));
        assert_eq!(win.campaign_message(), Some((10, 4)));
        assert_eq!(win.timers(), [0, 0, 0, 60000]);
        for (loss, index) in [
            (
                Inputs {
                    ed_buildings: 0,
                    ..i
                },
                2,
            ),
            (
                Inputs {
                    lc_buildings: 0,
                    ..i
                },
                1,
            ),
        ] {
            let mut lost = run.clone();
            lost.casualty(Loss::Building)?;
            for _ in 808..=829 {
                lost.step(loss)?;
            }
            assert_eq!(lost.goals()[index], 2);
            assert_eq!(lost.outcome(), Some(false));
        }
        let mut lost = run.clone();
        lost.casualty(Loss::Commander)?;
        lost.step(i)?;
        assert_eq!(lost.goals(), [2, 0, 0, 0]);
        assert_eq!(lost.campaign_message(), Some((10, 2)));
        for t in 808u32..=90092 {
            let fx = run.step(if t == 6000 {
                Inputs { lc_armed: 60, ..i }
            } else {
                i
            })?;
            if t.is_multiple_of(6000) {
                assert_eq!(fx.arrivals.len(), if t == 6000 { 40 } else { 4 });
            }
            if t < 90092 {
                assert_eq!(run.outcome(), None);
            }
        }
        assert_eq!(run.outcome(), Some(false));
        Ok(())
    }
}
