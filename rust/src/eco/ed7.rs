//! LS_ED_M07. Supply pre-action observations and then each loss after combat.
//! Timer 4 can enable a second attack on the last wave tick by setting timer 5.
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
const UCS: i32 = 257;
const UNIT: i32 = 4096;
const TARGET: i32 = 8192;

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Inputs {
    pub human_buildings: u32,
    pub human_armed: u32,
    pub enemy_units: u32,
    pub ucs_units: u32,
    pub random: u32,
    /// Occupied cells at points 7 through 11, including building footprints.
    pub occupied: [bool; 5],
}

#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct Effects {
    pub spawns: Vec<Spawn>,
    pub funding: BTreeMap<u8, u32>,
    pub attacks: Vec<(u8, Location)>,
    pub draws: Vec<u32>,
    pub enemy_ai: Option<bool>,
    pub ucs_ai: Option<bool>,
    pub controls: Option<bool>,
    pub show: Vec<(Location, u8)>,
    /// Spawn index, initial move, sequential attack targets after HoldPosition.
    pub orders: Vec<(usize, Location, Vec<Location>)>,
    pub alliances: Vec<(u8, u8)>,
}

#[derive(Clone)]
pub struct MissionRun<'s> {
    vm: Instance<'s>,
    opening: Option<Arc<startup::Report>>,
    host: Host<'s>,
}

// Resolve the initial 45 deployment requests using the same asset-aware
// startup audit as the deployment reader, then check each invocation.
pub(crate) fn opening(
    script: &Script,
    mission: &Mission,
    params: &Parameters,
    archive: &Archive,
) -> io::Result<startup::Report> {
    let report = startup::audit_with_assets(script, mission, params, archive)?;
    if report.unsupported.is_some()
        || report.goals.len() != 1
        || report.spawns.len() != 45
        || report.wait != Some(1)
        || report.timers != [0; 8]
        || report.funding != [(0, 0), (1, 0), (2, 10000)].into()
    {
        return Err(invalid("unexpected ED7 startup"));
    }
    Ok(report)
}
#[derive(Clone)]
struct Opening<'a>(&'a [startup::Call]);
impl Natives for Opening<'_> {
    fn call(&mut self, n: u32, a: &[i32], _: &mut [i32]) -> io::Result<i32> {
        let (call, rest) = self
            .0
            .split_first()
            .ok_or_else(|| invalid("unexpected ED7 startup call"))?;
        if (call.native, call.args.as_slice()) != (n, a) {
            return Err(invalid("ED7 startup diverged"));
        }
        self.0 = rest;
        call.result
            .ok_or_else(|| invalid("unsupported ED7 startup call"))
    }
}

#[derive(Clone, Copy, Default, PartialEq, Eq)]
enum Recording {
    #[default]
    Idle,
    Begin,
    Hold,
    Move,
    End,
}

#[derive(Clone)]
struct Host<'s> {
    mission: &'s Mission,
    script: &'s Script,
    inputs: Inputs,
    effects: Effects,
    recording: Recording,
    tick: u32,
    timers: [u32; 6],
    goals: [u8; 1],
    enabled: [bool; 1],
    outcome: Option<bool>,
    message: Option<(i32, i32)>,
    balance: Option<i32>,
    payout: Option<[i32; 4]>,
}
fn number(n: u32) -> io::Result<i32> {
    i32::try_from(n).map_err(|_| invalid("ED7 value exceeds signed word"))
}

impl Host<'_> {
    fn point(&self, n: u32) -> io::Result<Location> {
        self.mission
            .point(n)
            .filter(|p| p.layer == Layer::Surface)
            .ok_or_else(|| invalid("missing ED7 surface point"))
    }
    fn target(&self, x: i32, y: i32, mut range: std::ops::RangeInclusive<u32>) -> io::Result<u32> {
        range
            .find(|&n| {
                self.point(n)
                    .is_ok_and(|p| (i32::from(p.x), i32::from(p.y)) == (x, y))
            })
            .ok_or_else(|| invalid("unexpected ED7 location"))
    }
    fn record(&mut self, n: u32, a: &[i32]) -> io::Result<()> {
        use Recording::*;
        let fx = &self.effects;
        let idx = fx
            .spawns
            .len()
            .checked_sub(1)
            .ok_or_else(|| invalid("missing ED7 ambush vehicle"))?;
        if a.first() != Some(&(UNIT + idx as i32)) || fx.spawns[idx].player != 0 {
            return Err(invalid("unexpected ED7 ambush vehicle"));
        }
        self.recording = match (self.recording, n, a) {
            (Idle, 1223, [_]) if idx == fx.orders.len() => Begin,
            (Begin, 1208, [_]) => Hold,
            (Hold, 1212, [_, x, y, 0]) => {
                self.target(*x, *y, 6..=6)?;
                let via = self.point(6)?;
                self.effects.orders.push((idx, via, Vec::new()));
                Move
            }
            (Move, 1211, [_, 0]) => Move,
            (Move, 1211, [_, h]) if (TARGET..TARGET + 5).contains(h) => {
                let p = self.point(7 + (*h - TARGET) as u32)?;
                let (_, _, targets) = self
                    .effects
                    .orders
                    .get_mut(idx)
                    .ok_or_else(|| invalid("missing ED7 recorded move"))?;
                if targets.len() >= 5 {
                    return Err(invalid("too many recorded ED7 attacks"));
                }
                targets.push(p);
                Move
            }
            (Move, 1222, [_]) => End,
            (End, 1218, [_]) => Idle,
            _ => return Err(invalid("invalid ED7 order recording")),
        };
        Ok(())
    }
}

impl Natives for Host<'_> {
    fn call(&mut self, n: u32, a: &[i32], _: &mut [i32]) -> io::Result<i32> {
        let i = self.inputs;
        match (n, a) {
            (1111, [OWNER]) => return number(self.tick),
            (1113, [OWNER, id @ 0..=5, period]) if *period >= 0 => {
                self.timers[*id as usize] = *period as u32
            }
            (1108, [OWNER, 0, v @ 0..=2]) => self.goals[0] = *v as u8,
            (1109, [OWNER, 0, v @ 0..=1]) => self.enabled[0] = *v == 1,
            (1114, [7, status @ 1..=2]) if self.message.is_none() => {
                self.message = Some((7, *status))
            }
            (1088, [OWNER, 1]) if self.message == Some((7, 1)) => self.outcome = Some(true),
            (1112, [OWNER, 0]) if self.message == Some((7, 2)) => self.outcome = Some(false),
            (556, [HUMAN]) => return self.balance.ok_or_else(|| invalid("missing ED7 balance")),
            (557, [HUMAN, 0]) if self.balance.is_some() => {
                self.effects.funding.insert(2, 0);
            }
            (403, [0, 3, cash, 0, 0]) if self.balance == Some(*cash) && self.payout.is_none() => {
                self.payout = Some([3, *cash, 0, 0])
            }
            (532 | 533, [HUMAN]) => {
                let s = self
                    .mission
                    .starts()
                    .iter()
                    .find(|s| s.slot == 2)
                    .ok_or_else(|| invalid("missing ED7 start"))?;
                return Ok(if n == 532 { s.y } else { s.x }.into());
            }
            (1080 | 1081, [OWNER, k @ (0..=13 | 20..=27)]) => {
                let p = self.point(*k as u32)?;
                return Ok(if n == 1080 { p.y } else { p.x }.into());
            }
            (512, [HUMAN]) => return Ok(4),
            (1096, [OWNER, 4, x, y, 0, r @ 10, 7]) if self.effects.show.len() < 3 => {
                let p = self.point(self.target(*x, *y, 0..=19)?)?;
                self.effects.show.push((p, *r as u8));
            }
            (539, [HUMAN]) => return number(i.human_buildings),
            (542, [ENEMY]) => return number(i.enemy_units),
            (542, [UCS]) => return number(i.ucs_units),
            (541, [HUMAN, 0x200f]) => return number(i.human_armed),
            (536, [ENEMY, on @ 0..=1]) => self.effects.enemy_ai = Some(*on == 1),
            (536, [UCS, on @ 0..=1]) => self.effects.ucs_ai = Some(*on == 1),
            (553, [from @ (ENEMY | UCS), to @ (ENEMY | UCS)])
                if from != to && self.effects.alliances.len() < 2 =>
            {
                self.effects
                    .alliances
                    .push(((*from - ENEMY) as u8, (*to - ENEMY) as u8));
            }
            (411 | 412, [on @ 0..=1]) => {
                let enabled = *on == 1;
                if self.effects.controls.is_some_and(|v| v != enabled) {
                    return Err(invalid("inconsistent ED7 controls"));
                }
                self.effects.controls = Some(enabled);
            }
            (462, [UCS | ENEMY, _, _, 0, 0, _, _, _, _, _, 0..=3])
                if self.effects.spawns.len() < 40 && self.recording == Recording::Idle =>
            {
                let s = startup::decode_spawn(self.script, self.mission, a)?;
                let h = UNIT + self.effects.spawns.len() as i32;
                self.effects.spawns.push(s);
                return Ok(h);
            }
            (1093, [OWNER, x, y, 0]) => {
                let k = self.target(*x, *y, 7..=11)? - 7;
                return Ok(if i.occupied[k as usize] {
                    TARGET + k as i32
                } else {
                    0
                });
            }
            (1208 | 1211 | 1212 | 1218 | 1222 | 1223, _) => self.record(n, a)?,
            (5, [8]) if self.effects.draws.len() < 2 => {
                let random = self.effects.draws.last().copied().unwrap_or(i.random);
                let state = random.wrapping_mul(214013).wrapping_add(2531011);
                self.effects.draws.push(state);
                return Ok(((state >> 16) & 7) as i32);
            }
            (493, [p @ (ENEMY | UCS), x, y, 0]) if self.effects.attacks.len() < 3 => {
                let to = self.point(self.target(*x, *y, 20..=27)?)?;
                self.effects.attacks.push(((*p - ENEMY) as u8, to));
            }
            (524, [HUMAN]) => return Ok(42),
            // Camera, briefing, AI configuration and reference counts do
            // not contribute to the queried observations.
            (
                410 | 811 | 473 | 483 | 484 | 486 | 488 | 489 | 490 | 526 | 527 | 535 | 938 | 1070
                | 1084 | 1243 | 1244,
                _,
            ) => {}
            _ => {
                return Err(invalid(format!(
                    "unexpected ED7 call #{n} at tick {}",
                    self.tick
                )));
            }
        }
        Ok(0)
    }
}

impl<'s> MissionRun<'s> {
    pub fn new(
        script: &'s Script,
        mission: &'s Mission,
        params: &Parameters,
        archive: &Archive,
    ) -> io::Result<Self> {
        if script.states().len() != 8
            || script.events().len() != 22
            || script
                .events()
                .iter()
                .enumerate()
                .any(|(k, &addr)| (addr != 0) != matches!(k,0..=5|11..=13))
        {
            return Err(invalid("unexpected ED7 mission script"));
        }
        let report = opening(script, mission, params, archive)?;
        let host = Host {
            script,
            mission,
            inputs: Inputs::default(),
            effects: Effects::default(),
            recording: Recording::Idle,
            tick: 0,
            timers: [0; 6],
            goals: [0; 1],
            enabled: [false; 1],
            message: None,
            outcome: None,
            balance: None,
            payout: None,
        };
        for n in (0..=13).chain(20..=27) {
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
    pub fn goals(&self) -> [u8; 1] {
        self.host.goals
    }
    pub fn enabled(&self) -> [bool; 1] {
        self.host.enabled
    }
    pub fn timers(&self) -> [u32; 6] {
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
            .ok_or_else(|| invalid("ED7 clock overflow"))?;
        h.inputs = inputs;
        if let Some(report) = next.opening.take() {
            let mut opening = Opening(&report.calls);
            next.vm.tick(&mut opening)?;
            if !opening.0.is_empty() || report.wait != Some(next.vm.wait()) {
                return Err(invalid("incomplete ED7 startup"));
            }
            h.effects.spawns.clone_from(&report.spawns);
            for (slot, cash) in &report.funding {
                h.effects.funding.insert(
                    *slot,
                    u32::try_from(*cash).map_err(|_| invalid("negative ED7 funding"))?,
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
        if h.recording != Recording::Idle {
            return Err(invalid("unfinished ED7 command record"));
        }
        let fx = std::mem::take(&mut h.effects);
        *self = next;
        Ok(fx)
    }

    /// Events 11 and 12 only mark a vehicle or building casualty. Counts
    /// are read on a later tick and include every slot's losses.
    pub fn casualty(&mut self, building: bool) -> io::Result<()> {
        if self.host.tick == 0 {
            return Err(invalid("ED7 casualty before startup"));
        }
        if self.outcome().is_none() {
            self.vm
                .event(if building { 12 } else { 11 }, &[4000], &mut self.host)?;
        }
        Ok(())
    }
    pub fn finish(&mut self, cash: u32) -> io::Result<[i32; 4]> {
        if self.outcome().is_none() || self.host.balance.is_some() {
            return Err(invalid("unexpected ED7 teardown"));
        }
        let mut next = self.clone();
        next.host.balance = Some(number(cash)?);
        next.vm.event(13, &[], &mut next.host)?;
        let args = next
            .host
            .payout
            .ok_or_else(|| invalid("missing ED7 payout"))?;
        if next.host.effects.funding.get(&2) != Some(&0) {
            return Err(invalid("ED7 payout did not clear balance"));
        }
        *self = next;
        Ok(args)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    fn until(g: &mut MissionRun<'_>, t: u32, i: Inputs) -> io::Result<Effects> {
        assert!(t > g.tick());
        while g.tick() + 1 < t {
            assert_eq!(g.outcome(), None);
            g.step(i)?;
        }
        assert_eq!(g.tick() + 1, t);
        g.step(i)
    }

    fn field() -> Inputs {
        Inputs {
            human_buildings: 75,
            human_armed: 45,
            enemy_units: 5,
            ucs_units: 5,
            random: 12,
            occupied: [true; 5],
        }
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed7_opening_and_wave_boundary() -> io::Result<()> {
        let data = Archive::open(std::path::Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
        let (m, _) = data.mission("!ds_edmission7")?;
        let s = data.script("ls_ed_m07")?;
        let mut g = MissionRun::new(&s, &m, &data.parameters()?, &data)?;
        let i = field();
        let initial = g.step(i)?;
        assert_eq!(initial.spawns.len(), 45);
        assert_eq!(initial.controls, Some(false));
        let ai = until(&mut g, 3, i)?;
        assert_eq!(ai.alliances, [(1, 0), (0, 1)]);
        assert_eq!((ai.enemy_ai, ai.ucs_ai), (Some(false), Some(true)));
        let attack = until(&mut g, 366, i)?;
        assert_eq!(attack.spawns.len(), 30);
        assert_eq!(attack.orders.len(), 30);
        for (idx, (id, via, targets)) in attack.orders.iter().enumerate() {
            assert_eq!(*id, idx);
            assert_eq!(Some(*via), m.point(6));
            assert!(
                targets
                    .iter()
                    .copied()
                    .map(Some)
                    .eq((7..=11).map(|n| m.point(n)))
            );
        }
        assert_eq!(until(&mut g, 878, i)?.controls, Some(true));
        assert_eq!(g.timers(), [0, 6878, 0, 30000, 72000, 0]);
        assert_eq!(until(&mut g, 6878, i)?.spawns.len(), 40);
        assert_eq!(until(&mut g, 30878, i)?.spawns.len(), 22);
        assert_eq!(until(&mut g, 36000, i)?.spawns.len(), 20);
        let last = until(&mut g, 72000, i)?;
        assert_eq!(last.spawns.len(), 20);
        assert_eq!(g.timers(), [0, 0, 0, 0, 0, 2000]);
        let draw = |r: u32| r.wrapping_mul(214013).wrapping_add(2531011);
        let a = draw(i.random);
        let b = draw(a);
        assert_eq!(last.draws, [a, b]);
        let target = |r: u32| m.point(20 + ((r >> 16) & 7)).unwrap();
        assert_eq!(
            last.attacks,
            [(1, target(a)), (0, target(b)), (1, target(b))]
        );
        g.casualty(false)?;
        until(&mut g, 72085, i)?;
        assert_eq!(g.outcome(), None);
        g.casualty(false)?;
        until(&mut g, 72186, Inputs { ucs_units: 4, ..i })?;
        assert_eq!((g.goals(), g.outcome()), ([1], Some(true)));
        assert_eq!(g.campaign_message(), Some((7, 1)));
        assert_eq!(g.finish(111)?, [3, 111, 0, 0]);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed7_failure_and_last_poll_override() -> io::Result<()> {
        let data = Archive::open(std::path::Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
        let (m, _) = data.mission("!ds_edmission7")?;
        let s = data.script("ls_ed_m07")?;
        let mut g = MissionRun::new(&s, &m, &data.parameters()?, &data)?;
        let i = field();
        let dead = Inputs {
            human_buildings: 0,
            ..i
        };
        until(&mut g, 41000, i)?;
        let mut loss = g.clone();
        loss.casualty(true)?;
        until(&mut loss, 41078, dead)?;
        assert_eq!((loss.goals(), loss.outcome()), ([2], None));
        until(&mut loss, 41099, dead)?;
        assert_eq!(loss.campaign_message(), Some((7, 2)));
        assert_eq!(loss.outcome(), Some(false));
        assert_eq!(loss.finish(0)?, [3, 0, 0, 0]);

        // The installed timer overwrites the pending defeat before its 21-tick
        // delay expires. With no further loss event the script never rechecks.
        until(&mut g, 71983, i)?;
        g.casualty(true)?;
        until(&mut g, 71984, dead)?;
        assert_eq!(g.goals(), [2]);
        until(&mut g, 72100, dead)?;
        assert_eq!(g.outcome(), None);
        g.casualty(false)?;
        until(&mut g, 72127, dead)?;
        assert_eq!(g.outcome(), Some(false));
        Ok(())
    }
}
