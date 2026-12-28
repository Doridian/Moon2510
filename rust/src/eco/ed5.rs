//! LS_ED_M05. Supply pre-action observations and then each loss after combat.
//! Requests must succeed for the within-tick vehicle counts to match.
pub use super::ucs3::Counts;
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
const ALLY: i32 = 263;
const UNIT: i32 = 4096;
const TARGET: i32 = 8192;

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Inputs {
    pub human: Counts,
    pub enemy: Counts,
    pub ally: Counts,
    pub human_armed: u32,
    pub enemy_armed: u32,
    pub ally_armed: u32,
    pub random: u32,
    /// Human exploration at point 3.
    pub explored: bool,
    /// GetUnit at points 8 through 17, including building footprints.
    pub occupied: [bool; 10],
}

#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct Effects {
    pub spawns: Vec<Spawn>,
    pub funding: BTreeMap<u8, u32>,
    pub attack: Option<Location>,
    pub random: Option<u32>,
    pub enemy_ai: Option<bool>,
    pub ally_ai: Option<bool>,
    pub controls: Option<bool>,
    pub show: Vec<(Location, u8)>,
    /// Spawn index, initial move, sequential attack targets after HoldPosition.
    pub orders: Vec<(usize, Location, Vec<Location>)>,
    /// Directed mission slot pairs and relation (0 neutral, 1 ally, 2 enemy).
    pub diplomacy: Vec<(u8, u8, u8)>,
}

#[derive(Clone)]
pub struct Betrayal<'s> {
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
            .ok_or_else(|| invalid("unexpected ED5 startup call"))?;
        if (call.native, call.args.as_slice()) != (n, a) {
            return Err(invalid("ED5 startup diverged"));
        }
        self.0 = rest;
        call.result
            .ok_or_else(|| invalid("unsupported ED5 startup call"))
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
    timers: [u32; 8],
    goals: [u8; 3],
    enabled: [bool; 3],
    outcome: Option<bool>,
    message: Option<(i32, i32)>,
    balance: Option<i32>,
    payout: Option<[i32; 4]>,
}
fn number(n: u32) -> io::Result<i32> {
    i32::try_from(n).map_err(|_| invalid("ED5 value exceeds signed word"))
}

impl Host<'_> {
    fn point(&self, n: u32) -> io::Result<Location> {
        self.mission
            .point(n)
            .filter(|p| p.layer == Layer::Surface)
            .ok_or_else(|| invalid("missing ED5 surface point"))
    }
    fn target(&self, x: i32, y: i32, mut range: std::ops::RangeInclusive<u32>) -> io::Result<u32> {
        range
            .find(|&n| {
                self.point(n)
                    .is_ok_and(|p| (i32::from(p.x), i32::from(p.y)) == (x, y))
            })
            .ok_or_else(|| invalid("unexpected ED5 location"))
    }
    fn record(&mut self, n: u32, a: &[i32]) -> io::Result<()> {
        use Recording::*;
        let fx = &self.effects;
        let idx = fx
            .spawns
            .len()
            .checked_sub(1)
            .ok_or_else(|| invalid("missing ED5 ambush vehicle"))?;
        if a.first() != Some(&(UNIT + idx as i32)) || fx.spawns[idx].player != 0 {
            return Err(invalid("unexpected ED5 ambush vehicle"));
        }
        self.recording = match (self.recording, n, a) {
            (Idle, 1223, [_]) if idx == fx.orders.len() => Begin,
            (Begin, 1208, [_]) => Hold,
            (Hold, 1212, [_, x, y, 0]) => {
                self.target(*x, *y, 5..=5)?;
                let via = self.point(5)?;
                self.effects.orders.push((idx, via, Vec::new()));
                Move
            }
            (Move, 1211, [_, 0]) => Move,
            (Move, 1211, [_, h]) if (TARGET..TARGET + 10).contains(h) => {
                let p = self.point(8 + (*h - TARGET) as u32)?;
                let (_, _, targets) = self
                    .effects
                    .orders
                    .get_mut(idx)
                    .ok_or_else(|| invalid("missing ED5 recorded move"))?;
                if targets.len() >= 5 {
                    return Err(invalid("too many recorded ED5 attacks"));
                }
                targets.push(p);
                Move
            }
            (Move, 1222, [_]) => End,
            (End, 1218, [_]) => Idle,
            _ => return Err(invalid("invalid ED5 order recording")),
        };
        Ok(())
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
            (1114, [5, status @ 1..=2]) if self.message.is_none() => {
                self.message = Some((5, *status))
            }
            (1088, [OWNER, 1]) if self.message == Some((5, 1)) => self.outcome = Some(true),
            (1112, [OWNER, 0]) if self.message == Some((5, 2)) => self.outcome = Some(false),
            (556, [HUMAN]) => return self.balance.ok_or_else(|| invalid("missing ED5 balance")),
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
                    .ok_or_else(|| invalid("missing ED5 start"))?;
                return Ok(if n == 532 { s.y } else { s.x }.into());
            }
            (1080 | 1081, [OWNER, k @ 0..=24]) => {
                let p = self.point(*k as u32)?;
                return Ok(if n == 1080 { p.y } else { p.x }.into());
            }
            (530, [HUMAN, x, y]) => {
                self.target(*x, *y, 3..=3)?;
                return Ok(i32::from(i.explored));
            }
            (512, [HUMAN]) => return Ok(4),
            (1096, [OWNER, 4, x, y, 0, r @ (1 | 7 | 10), 7]) if self.effects.show.len() < 3 => {
                let p = self.point(self.target(*x, *y, 0..=19)?)?;
                self.effects.show.push((p, *r as u8));
            }
            (539, [HUMAN]) => return number(i.human.buildings),
            (539, [ALLY]) => return number(i.ally.buildings),
            (539, [ENEMY]) => return number(i.enemy.buildings),
            (542, [HUMAN]) => return number(i.human.vehicles),
            (542, [ENEMY]) => {
                // The script counts each pair just after creation. Its last
                // count becomes the baseline for both destruction tests.
                let added = self.effects.spawns.iter().filter(|s| s.player == 0).count() as u32;
                return number(
                    i.enemy
                        .vehicles
                        .checked_add(added)
                        .ok_or_else(|| invalid("ED5 vehicle overflow"))?,
                );
            }
            (541, [HUMAN, 0x200f]) => return number(i.human_armed),
            (541, [ALLY, 0x200f]) => return number(i.ally_armed),
            (541, [ENEMY, 0x200f]) => return number(i.enemy_armed),
            (536, [ENEMY, on @ 0..=1]) => self.effects.enemy_ai = Some(*on == 1),
            (536, [ALLY, on @ 0..=1]) => self.effects.ally_ai = Some(*on == 1),
            (553..=555, [from @ (HUMAN | ENEMY | ALLY), to @ (HUMAN | ENEMY | ALLY)])
                if from != to && self.effects.diplomacy.len() < 8 =>
            {
                let relation = match n {
                    553 => 1,
                    554 => 0,
                    _ => 2,
                };
                self.effects
                    .diplomacy
                    .push(((*from - ENEMY) as u8, (*to - ENEMY) as u8, relation));
            }
            (411 | 412, [on @ 0..=1]) => {
                let enabled = *on == 1;
                if self.effects.controls.is_some_and(|v| v != enabled) {
                    return Err(invalid("inconsistent ED5 controls"));
                }
                self.effects.controls = Some(enabled);
            }
            (462, [HUMAN | ENEMY, _, _, 0, 0, _, _, _, _, _, 0..=3])
                if self.effects.spawns.len() < 42 && self.recording == Recording::Idle =>
            {
                let s = startup::decode_spawn(self.script, self.mission, a)?;
                let h = UNIT + self.effects.spawns.len() as i32;
                self.effects.spawns.push(s);
                return Ok(h);
            }
            (1093, [OWNER, x, y, 0]) => {
                let k = self.target(*x, *y, 8..=17)? - 8;
                return Ok(if i.occupied[k as usize] {
                    TARGET + k as i32
                } else {
                    0
                });
            }
            (1208 | 1211 | 1212 | 1218 | 1222 | 1223, _) => self.record(n, a)?,
            (5, [6]) if self.effects.random.is_none() => {
                let r = i.random.wrapping_mul(214013).wrapping_add(2531011);
                self.effects.random = Some(r);
                return Ok(((r >> 16) & 0x7fff) as i32 % 6);
            }
            (493, [ENEMY, x, y, 0]) if self.effects.attack.is_none() => {
                self.effects.attack = Some(self.point(self.target(*x, *y, 18..=23)?)?);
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
                    "unexpected ED5 call #{n} at tick {}",
                    self.tick
                )));
            }
        }
        Ok(0)
    }
}

impl<'s> Betrayal<'s> {
    pub fn new(
        script: &'s Script,
        mission: &'s Mission,
        params: &Parameters,
        archive: &Archive,
    ) -> io::Result<Self> {
        if script.states().len() != 12
            || script.events().len() != 22
            || [0, 1, 11, 12, 13].iter().any(|&k| script.events()[k] == 0)
        {
            return Err(invalid("unexpected ED5 mission script"));
        }
        let report = startup::audit_with_assets(script, mission, params, archive)?;
        if report.unsupported.is_some()
            || report.goals.len() != 3
            || report.spawns.len() != 20
            || report.timers != [0; 8]
        {
            return Err(invalid("unexpected ED5 startup"));
        }
        let host = Host {
            script,
            mission,
            inputs: Inputs::default(),
            effects: Effects::default(),
            recording: Recording::Idle,
            tick: 0,
            timers: [0; 8],
            goals: [0; 3],
            enabled: [false; 3],
            message: None,
            outcome: None,
            balance: None,
            payout: None,
        };
        for n in 0..=24 {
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
        if inputs.enemy_armed > inputs.enemy.vehicles
            || inputs.human_armed > inputs.human.vehicles
            || inputs.ally_armed > inputs.ally.vehicles
        {
            return Err(invalid("impossible ED5 armed count"));
        }
        let mut next = self.clone();
        let h = &mut next.host;
        h.tick = h
            .tick
            .checked_add(1)
            .ok_or_else(|| invalid("ED5 clock overflow"))?;
        h.inputs = inputs;
        if let Some(report) = next.opening.take() {
            let mut opening = Opening(&report.calls);
            next.vm.tick(&mut opening)?;
            if !opening.0.is_empty() || report.wait != Some(next.vm.wait()) {
                return Err(invalid("incomplete ED5 startup"));
            }
            h.effects.spawns.clone_from(&report.spawns);
            for (slot, cash) in &report.funding {
                h.effects.funding.insert(
                    *slot,
                    u32::try_from(*cash).map_err(|_| invalid("negative ED5 funding"))?,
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
            return Err(invalid("unfinished ED5 command record"));
        }
        let fx = std::mem::take(&mut h.effects);
        *self = next;
        Ok(fx)
    }

    /// Events 11 and 12 only mark a vehicle or building casualty. Counts
    /// are read on a later tick and include every slot's losses.
    pub fn casualty(&mut self, building: bool) -> io::Result<()> {
        if self.host.tick == 0 {
            return Err(invalid("ED5 casualty before startup"));
        }
        if self.outcome().is_none() {
            self.vm
                .event(if building { 12 } else { 11 }, &[4000], &mut self.host)?;
        }
        Ok(())
    }
    pub fn finish(&mut self, cash: u32) -> io::Result<[i32; 4]> {
        if self.outcome().is_none() || self.host.balance.is_some() {
            return Err(invalid("unexpected ED5 teardown"));
        }
        let mut next = self.clone();
        next.host.balance = Some(number(cash)?);
        next.vm.event(13, &[], &mut next.host)?;
        let args = next
            .host
            .payout
            .ok_or_else(|| invalid("missing ED5 payout"))?;
        if next.host.effects.funding.get(&2) != Some(&0) {
            return Err(invalid("ED5 payout did not clear balance"));
        }
        *self = next;
        Ok(args)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    fn until(g: &mut Betrayal<'_>, t: u32, i: Inputs) -> io::Result<Effects> {
        assert!(t > g.tick());
        while g.tick() + 1 < t {
            assert_eq!(g.outcome(), None);
            g.step(i)?;
        }
        assert_eq!(g.tick() + 1, t);
        g.step(i)
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed5_script() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, _) = data.mission("!ds_edmission5")?;
        let script = data.script("ls_ed_m05")?;
        let p = data.parameters()?;
        let mut g = Betrayal::new(&script, &mission, &p, &data)?;
        let point = |n| mission.point(n).unwrap();
        let mut i = Inputs {
            enemy: Counts {
                vehicles: 28,
                buildings: 258,
            },
            ally: Counts {
                vehicles: 9,
                buildings: 61,
            },
            occupied: [true; 10],
            random: 12,
            ..Inputs::default()
        };
        assert_eq!(g.tick(), 0);
        assert!(g.casualty(false).is_err());
        assert!(g.finish(100).is_err());
        assert!(
            g.step(Inputs {
                human_armed: 1,
                ..i
            })
            .is_err()
        );
        let opening = g.step(i)?;
        assert_eq!(opening.spawns.len(), 20);
        assert_eq!(
            opening.funding,
            BTreeMap::from([(0, 500000), (2, 10000), (7, 200000)])
        );
        assert_eq!(opening.controls, Some(false));
        i.human.vehicles = 20;
        i.human_armed = 20;
        let relations = until(&mut g, 3, i)?;
        assert_eq!(relations.enemy_ai, Some(false));
        assert_eq!(relations.ally_ai, Some(true));
        assert_eq!(
            relations.diplomacy,
            [(7, 2, 0), (2, 7, 0), (0, 7, 2), (2, 0, 1)]
        );
        assert_eq!(
            until(&mut g, 20, i)?.show,
            [(point(0), 1), (point(1), 7), (point(2), 10)]
        );
        assert_eq!(until(&mut g, 377, i)?.controls, Some(true));
        assert_eq!(g.enabled(), [true, false, false]);
        let mut delayed = g.clone();
        until(&mut delayed, 479, i)?;
        assert!(
            delayed
                .step(Inputs {
                    explored: true,
                    ..i
                })?
                .orders[0]
                .2
                .len()
                == 5
        );

        // Events persist even when the mission is sleeping. The ambush
        // snapshot includes the twenty requests made on this same tick.
        g.casualty(false)?;
        g.casualty(true)?;
        i.explored = true;
        i.occupied[3] = false;
        let ambush = until(&mut g, 379, i)?;
        assert_eq!(ambush.spawns.len(), 20);
        assert_eq!(ambush.orders.len(), 20);
        for (idx, (unit, via, targets)) in ambush.orders.iter().enumerate() {
            let tank = idx % 2 == 0;
            assert_eq!(
                ambush.spawns[idx].hull,
                if tank { "EDUHT3" } else { "EDUA32" }
            );
            assert_eq!((*unit, *via), (idx, point(5)));
            let expected = if tank {
                vec![8, 9, 10, 12]
            } else {
                vec![13, 14, 15, 16, 17]
            };
            assert_eq!(
                *targets,
                expected.into_iter().map(point).collect::<Vec<_>>()
            );
        }
        assert_eq!(g.goals(), [2, 0, 0]);
        i.enemy.vehicles = 48;
        let switch = until(&mut g, 400, i)?;
        assert_eq!(switch.controls, Some(false));
        assert_eq!(
            switch.diplomacy,
            [(7, 0, 2), (2, 7, 1), (2, 0, 2), (2, 7, 1), (0, 7, 2)]
        );
        assert_eq!(switch.show, [(point(4), 10), (point(5), 10)]);
        assert_eq!(until(&mut g, 612, i)?.controls, Some(true));
        assert_eq!(g.enabled(), [true, true, false]);

        // Both tests compare against the enemy vehicle baseline. The
        // builder takes priority, leaving the building event outstanding.
        let mut edge = g.clone();
        i.enemy.vehicles = 36;
        i.ally.buildings = 38;
        assert!(until(&mut edge, 614, i)?.spawns.is_empty());
        i.ally.buildings = 37;
        until(&mut edge, 715, i)?;
        assert_eq!(edge.goals(), [2, 0, 0]);
        edge.casualty(true)?;
        until(&mut edge, 816, i)?;
        assert_eq!(edge.goals(), [2, 2, 0]);
        until(&mut edge, 837, i)?;
        assert_eq!(edge.outcome(), Some(false));
        assert_eq!(edge.campaign_message(), Some((5, 2)));
        assert_eq!(edge.finish(1)?, [3, 1, 0, 0]);

        i.enemy.vehicles = 35;
        let builder = until(&mut g, 614, i)?;
        assert_eq!(builder.spawns.len(), 1);
        assert_eq!(builder.spawns[0].hull, "EDUBU1");
        assert_eq!(builder.spawns[0].at, point(4));
        i.human.vehicles += 1;
        assert_eq!(until(&mut g, 635, i)?.controls, Some(false));
        assert_eq!(
            until(&mut g, 640, i)?.show,
            [(point(18), 10), (point(19), 10)]
        );
        let command = until(&mut g, 1089, i)?;
        assert_eq!(command.controls, Some(true));
        assert_eq!(command.enemy_ai, Some(true));
        assert_eq!(g.enabled(), [true; 3]);
        assert_eq!(g.timers()[1], 7089);
        for (lost_human, lost_ally) in [(false, true), (true, false)] {
            let mut lost = g.clone();
            let mut v = i;
            if lost_human {
                v.human = Counts::default();
                v.human_armed = 0;
            }
            if lost_ally {
                v.ally.buildings = 0;
            }
            v.enemy.buildings = 0;
            until(&mut lost, 1100, v)?;
            assert_eq!(lost.goals(), [2, 2, 0]);
            until(&mut lost, 1121, v)?;
            assert_eq!(lost.outcome(), Some(false));
            assert_eq!(lost.timers()[1], 7089);
        }

        until(&mut g, 7088, i)?;
        // In the timer handler the slot 7 count overwrites the human
        // contribution. Difficulty adjusts the size before dividing by 3.
        for (ally, enemy, expected) in [(0, 30, 6), (9, 2, 9), (100, 0, 42)] {
            let mut wave = g.clone();
            let mut v = i;
            v.ally.vehicles = ally;
            v.ally_armed = ally;
            v.enemy_armed = enemy;
            let fx = wave.step(v)?;
            assert_eq!(fx.spawns.len(), expected);
            for group in fx.spawns.as_chunks::<3>().0 {
                assert!(
                    group
                        .iter()
                        .all(|s| s.at == point(24) && s.shield == 3 && s.player == 0)
                );
                assert_eq!(group[0].parts[0].as_deref(), Some("EDWHC2"));
                assert_eq!(group[1].parts[0].as_deref(), Some("EDWHL3"));
                assert_eq!(group[2].hull, "EDUA41");
            }
            let r = 12 * 214013 + 2531011;
            assert_eq!(fx.random, Some(r));
            assert_eq!(fx.attack, Some(point(18 + ((r >> 16) & 0x7fff) % 6)));
            assert_eq!(wave.timers()[1], 13089);
        }
        i.enemy.buildings = 0;
        until(&mut g, 7160, i)?;
        assert_eq!(g.outcome(), None);
        g.casualty(true)?;
        until(&mut g, 7261, i)?;
        assert_eq!(g.outcome(), Some(true));
        assert_eq!(g.goals(), [2, 1, 1]);
        assert_eq!(g.campaign_message(), Some((5, 1)));
        assert_eq!(g.timers(), [0; 8]);
        assert!(g.finish(u32::MAX).is_err());
        assert_eq!(g.finish(2321)?, [3, 2321, 0, 0]);
        assert!(g.finish(2321).is_err());
        Ok(())
    }
}
