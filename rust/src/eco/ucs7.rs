//! LS_UCS_M07 at normal difficulty. Observe army losses after each
//! tick, including the destruction caused by the final KillArea calls.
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
const ED: i32 = 258;
const LC: i32 = 259;
const HANDLE: i32 = 4096;
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Inputs {
    pub human_buildings: u32,
    pub ed_buildings: u32,
    pub lc_buildings: u32,
    /// GetNumberOfUnits(0x2004) counts armed ships.
    pub ed_ships: u32,
}

#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct Effects {
    pub arrivals: Vec<(Spawn, Option<Location>)>,
    pub rejected: Vec<Spawn>,
    pub funding: BTreeMap<u8, u32>,
    pub ed_ai: Option<bool>,
    pub lc_ai: Option<bool>,
    pub controls: Option<bool>,
    pub show: Vec<(Location, u8, u8)>,
    pub kill: Option<(Location, u8)>,
    /// Native call and two logistics points, for the AI's carrier setup.
    pub logistics: Vec<(u32, u32, u32)>,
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
            .ok_or_else(|| invalid("unexpected UCS7 startup call"))?;
        if (call.native, call.args.as_slice()) != (n, a) {
            return Err(invalid("UCS7 startup diverged"));
        }
        self.0 = rest;
        call.result
            .ok_or_else(|| invalid("unsupported UCS7 startup call"))
    }
}

#[derive(Clone)]
struct Host<'s> {
    mission: &'s Mission,
    script: &'s Script,
    inputs: Inputs,
    effects: Effects,
    tick: u32,
    timers: [u32; 4],
    goals: [u8; 3],
    enabled: [bool; 3],
    outcome: Option<bool>,
    message: Option<(i32, i32)>,
}
fn number(n: u32) -> io::Result<i32> {
    i32::try_from(n).map_err(|_| invalid("UCS7 value exceeds signed word"))
}

impl Host<'_> {
    fn point(&self, n: u32) -> io::Result<Location> {
        self.mission
            .point(n)
            .filter(|p| p.layer == Layer::Surface)
            .ok_or_else(|| invalid("missing UCS7 surface point"))
    }
    fn target(&self, x: i32, y: i32, mut range: std::ops::RangeInclusive<u32>) -> io::Result<u32> {
        range
            .find(|&n| {
                self.point(n)
                    .is_ok_and(|p| (i32::from(p.x), i32::from(p.y)) == (x, y))
            })
            .ok_or_else(|| invalid("unexpected UCS7 location"))
    }
}
impl Natives for Host<'_> {
    fn call(&mut self, n: u32, a: &[i32], _: &mut [i32]) -> io::Result<i32> {
        let i = self.inputs;
        match (n, a) {
            (1111, [OWNER]) => return number(self.tick),
            (1113, [OWNER, id @ 0..=1, period]) if *period >= 0 => {
                self.timers[*id as usize] = *period as u32
            }
            (1108, [OWNER, g @ 0..=2, v @ 0..=2]) => self.goals[*g as usize] = *v as u8,
            (1109, [OWNER, g @ 0..=2, v @ 0..=1]) => self.enabled[*g as usize] = *v == 1,
            (1114, [7, status @ 1..=2]) if self.message.is_none() => {
                self.message = Some((7, *status))
            }
            (1112, [OWNER, win @ 0..=1]) if self.message == Some((7, 2 - win)) => {
                self.outcome = Some(*win == 1)
            }
            (532 | 533, [p @ (HUMAN | ED | LC)]) => {
                let at = self
                    .mission
                    .starts()
                    .iter()
                    .find(|s| i32::from(s.slot) + 256 == *p)
                    .ok_or_else(|| invalid("missing UCS7 start"))?;
                return Ok(if n == 532 { at.y } else { at.x }.into());
            }
            (1080 | 1081, [OWNER, k @ (0..=7 | 20..=44)]) => {
                let p = self.point(*k as u32)?;
                return Ok(if n == 1080 { p.y } else { p.x }.into());
            }
            (512, [HUMAN]) => return Ok(2),
            (1096 | 1097 | 1099, [OWNER, 2, x, y, 0, 20, rest @ ..]) => {
                let x = u16::try_from(*x).map_err(|_| invalid("UCS7 x"))?;
                let y = u16::try_from(*y).map_err(|_| invalid("UCS7 y"))?;
                if x >= self.mission.width() || y >= self.mission.height() {
                    return Err(invalid("UCS7 area outside map"));
                }
                let p = Location {
                    x,
                    y,
                    layer: Layer::Surface,
                };
                match (n, rest) {
                    (1096, [kinds @ (1 | 7)]) if self.effects.show.len() < 2 => {
                        self.effects.show.push((p, 20, *kinds as u8))
                    }
                    (1097, []) if self.effects.show.is_empty() => {
                        self.effects.show.push((p, 20, 0))
                    }
                    (1099, []) if self.effects.kill.is_none() => self.effects.kill = Some((p, 20)),
                    _ => return Err(invalid("unexpected UCS7 area")),
                }
            }
            (539, [HUMAN]) => return number(i.human_buildings),
            (539, [ED]) => return number(i.ed_buildings),
            (539, [LC]) => return number(i.lc_buildings),
            (541, [ED, 0x2004]) => return number(i.ed_ships),
            (536, [ED, on @ 0..=1]) => self.effects.ed_ai = Some(*on == 1),
            (536, [LC, on @ 0..=1]) => self.effects.lc_ai = Some(*on == 1),
            // At tick 3 all of the ED logistics points address different
            // objects. Model their script references by numbered point.
            (1094, [OWNER, x, y]) if self.tick == 3 => {
                return number(self.target(*x, *y, 20..=44)?);
            }
            (1199 | 1201, [from @ 20..=44, to @ 20..=44])
                if self.tick == 3 && self.effects.logistics.len() < 30 =>
            {
                self.effects.logistics.push((n, *from as u32, *to as u32));
            }
            (411 | 412, [on @ 0..=1]) => {
                let enabled = *on == 1;
                if self.effects.controls.is_some_and(|v| v != enabled) {
                    return Err(invalid("inconsistent UCS7 controls"));
                }
                self.effects.controls = Some(enabled);
            }
            (462, [ED | LC, _, _, 0, 0, _, _, _, _, _, 2]) if self.effects.arrivals.len() < 64 => {
                let s = startup::decode_spawn(self.script, self.mission, a)?;
                // make_unit_by_names rejects an unresolved primary mount.
                // The installed PAR has no EDWHC3.
                if s.hull == "EDUBS2" && s.parts[0].as_deref() == Some("EDWHC3") {
                    if self.effects.rejected.len() >= 15 {
                        return Err(invalid("unexpected UCS7 ship requests"));
                    }
                    self.effects.rejected.push(s);
                    return Ok(0);
                }
                let id = HANDLE + self.effects.arrivals.len() as i32;
                self.effects.arrivals.push((s, None));
                return Ok(id);
            }
            (1212, [id, x, y, 0]) if *id >= HANDLE => {
                let p = self.point(self.target(*x, *y, 1..=2)?)?;
                let (_, to) = self
                    .effects
                    .arrivals
                    .get_mut((*id - HANDLE) as usize)
                    .ok_or_else(|| invalid("unknown UCS7 wave unit"))?;
                if to.replace(p).is_some() {
                    return Err(invalid("duplicate UCS7 order"));
                }
            }
            (
                410 | 473 | 482 | 483 | 486 | 487 | 489 | 526 | 527 | 535 | 1070 | 1071 | 1243
                | 1244,
                _,
            ) => {}
            _ => {
                return Err(invalid(format!(
                    "unexpected UCS7 call #{n} at tick {}",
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
    if script.states().len() != 11
        || script.events().len() != 22
        || script
            .events()
            .iter()
            .enumerate()
            .any(|(k, &pc)| (pc != 0) != matches!(k, 0..=1 | 11..=12))
    {
        return Err(invalid("unexpected UCS7 mission script"));
    }
    let report = startup::audit_with_assets(script, mission, params, archive)?;
    if report.unsupported.is_some()
        || report.wait != Some(1)
        || !report.goals.keys().copied().eq(0..=2)
        || !report.spawns.is_empty()
        || params.kind("EDWHC3").is_some()
        || !params.is_ship("EDUSS3")
        || report.timers != [0; 8]
    {
        return Err(invalid("unexpected UCS7 startup"));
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
            tick: 0,
            timers: [0; 4],
            goals: [0; 3],
            enabled: [false; 3],
            message: None,
            outcome: None,
        };
        for n in (0..=7).chain(20..=44) {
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
            .ok_or_else(|| invalid("UCS7 clock overflow"))?;
        h.inputs = inputs;
        if let Some(report) = next.opening.take() {
            let mut opening = Opening(&report.calls);
            next.vm.tick(&mut opening)?;
            if !opening.0.is_empty() || report.wait != Some(next.vm.wait()) {
                return Err(invalid("incomplete UCS7 startup"));
            }
            for (slot, cash) in &report.funding {
                h.effects.funding.insert(
                    *slot,
                    u32::try_from(*cash).map_err(|_| invalid("negative UCS7 funding"))?,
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

    pub fn casualty(&mut self, building: bool, human_buildings: u32) -> io::Result<()> {
        if self.tick() == 0 {
            return Err(invalid("UCS7 loss before startup"));
        }
        if self.outcome().is_none() {
            let mut next = self.clone();
            next.host.inputs.human_buildings = human_buildings;
            next.vm
                .event(if building { 12 } else { 11 }, &[5000], &mut next.host)?;
            *self = next;
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn installed() -> io::Result<(Archive, Mission, Script)> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let a = Archive::open(std::path::Path::new(&dir))?;
        let m = a.mission("!ds_ucsmission7")?.0;
        let s = a.script("ls_ucs_m07")?;
        Ok((a, m, s))
    }
    fn until(g: &mut MissionRun<'_>, i: Inputs, t: u32) -> io::Result<Effects> {
        assert!(t > g.tick());
        while g.tick() + 1 < t {
            g.step(i)?;
            assert_eq!(g.outcome(), None, "early UCS7 terminal at {}", g.tick());
        }
        g.step(i)
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ucs7_fleet_and_quakes() -> io::Result<()> {
        let (a, m, s) = installed()?;
        let mut i = Inputs {
            human_buildings: 41,
            ed_buildings: 249,
            lc_buildings: 221,
            ed_ships: 0,
        };
        let mut g = MissionRun::new(&s, &m, &a.parameters()?, &a)?;
        let setup = g.step(i)?;
        assert_eq!(setup.controls, Some(false));
        assert_eq!(setup.funding, [(1, 5000), (2, 100000), (3, 100000)].into());
        let setup = until(&mut g, i, 3)?;
        assert_eq!(setup.logistics.len(), 30);
        assert_eq!(g.timers(), [12000, 24000, 0, 0]);
        assert_eq!([setup.ed_ai, setup.lc_ai], [Some(true); 2]);
        assert_eq!(until(&mut g, i, 24)?.show.len(), 2);
        let open = until(&mut g, i, 327)?;
        assert_eq!(open.controls, Some(true));
        assert_eq!(open.arrivals.len(), 18);
        until(&mut g, i, 348)?;
        assert_eq!(g.enabled(), [true, true, false]);
        i.ed_buildings = 0;
        g.casualty(true, i.human_buildings)?;
        until(&mut g, i, 390)?;
        assert_eq!(g.goals(), [1, 0, 0]);
        i.lc_buildings = 0;
        g.casualty(true, i.human_buildings)?;
        until(&mut g, i, 432)?;
        assert_eq!(g.goals(), [1, 1, 0]);
        assert_eq!(g.enabled(), [true; 3]);
        let fleet = until(&mut g, i, 453)?;
        assert_eq!(fleet.show, [(m.point(7).unwrap(), 20, 0)]);
        assert_eq!(fleet.arrivals.len(), 30);
        assert_eq!(fleet.rejected.len(), 15);
        until(&mut g, i, 500)?;
        g.casualty(false, i.human_buildings)?;
        until(&mut g, i, 537)?;
        assert_eq!(g.goals(), [1; 3]);
        assert_eq!(until(&mut g, i, 558)?.controls, Some(false));
        let blast = until(&mut g, i, 737)?.kill.unwrap();
        assert_eq!(blast.1, 20);
        let mut loss = g.clone();
        loss.casualty(true, 0)?;
        until(&mut loss, Inputs::default(), 781)?;
        assert_eq!(loss.outcome(), Some(false));
        assert_eq!(loss.campaign_message(), Some((7, 2)));
        i.human_buildings = 1;
        g.casualty(true, 1)?;
        assert_eq!(until(&mut g, i, 739)?.kill, Some(blast));
        assert_eq!(until(&mut g, i, 759)?.controls, Some(true));
        until(&mut g, i, 780)?;
        assert_eq!(g.outcome(), Some(true));
        assert_eq!(g.campaign_message(), Some((7, 1)));
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ucs7_simultaneous_building_loss_stalls_until_another_event() -> io::Result<()> {
        let (a, m, s) = installed()?;
        let mut g = MissionRun::new(&s, &m, &a.parameters()?, &a)?;
        let mut i = Inputs {
            human_buildings: 41,
            ed_buildings: 1,
            lc_buildings: 1,
            ed_ships: 0,
        };
        until(&mut g, i, 350)?;
        // Both final sites are destroyed before the same poll. Each
        // event 12 writes one to the same variable, so only LC clears.
        i.ed_buildings = 0;
        i.lc_buildings = 0;
        for _ in 0..2 {
            g.casualty(true, i.human_buildings)?;
        }
        until(&mut g, i, 369)?;
        assert_eq!(g.goals(), [0; 3]);
        until(&mut g, i, 390)?;
        assert_eq!(g.goals(), [0, 1, 0]);
        // Vehicle deaths cannot set the building-loss flag.
        g.casualty(false, i.human_buildings)?;
        until(&mut g, i, 411)?;
        assert_eq!(g.enabled(), [true, true, false]);
        let wave = until(&mut g, i, 12000)?;
        assert_eq!(g.goals(), [0, 1, 0]);
        assert_eq!(wave.arrivals.len(), 9);
        assert!(wave.arrivals.iter().all(|(unit, _)| unit.player == 2));
        // Destroying one human building lets the script proceed.
        i.human_buildings -= 1;
        g.casualty(true, i.human_buildings)?;
        until(&mut g, i, 12024)?;
        assert_eq!(g.goals(), [1, 1, 0]);
        assert_eq!(g.enabled(), [true; 3]);
        let ships = until(&mut g, i, 12045)?;
        assert_eq!(ships.arrivals.len(), 30);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ucs7_opening_and_two_timers() -> io::Result<()> {
        let (a, m, s) = installed()?;
        let mut g = MissionRun::new(&s, &m, &a.parameters()?, &a)?;
        let i = Inputs {
            human_buildings: 41,
            ed_buildings: 249,
            lc_buildings: 221,
            ed_ships: 0,
        };
        let opener = until(&mut g, i, 327)?.arrivals;
        assert_eq!(opener.len(), 18);
        let regular = until(&mut g, i, 12000)?;
        assert_eq!(regular.arrivals, opener);
        let both = until(&mut g, i, 24000)?;
        assert_eq!(both.arrivals.len(), 36);
        assert_eq!(both.arrivals[..18], opener);
        for ((unit, to), (mut initial, _)) in both.arrivals[18..].iter().zip(opener) {
            assert_eq!(*to, Some(initial.at));
            initial.at = m.point(6).unwrap();
            assert_eq!(*unit, initial);
        }
        Ok(())
    }
}
