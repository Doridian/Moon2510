//! LS_UCS_M03 surface mission oracle. Replay by supplying pre-action counts
//! and exploration, then the vehicle/building losses after object actions.
//! This host observes requests. It does not run the AI, move aircraft,
//! simulate capture, or send anything to a campaign.
use super::startup::Spawn;
use super::ucs2::{Order, Request};
use super::{Instance, Natives, Script, TEXTS_AT};
use crate::mission::{Layer, Location, Mission};
use crate::session::invalid;
use std::collections::BTreeMap;
use std::io;

const OWNER: i32 = 17;
const PLAYER: i32 = 256;
const HUMAN: i32 = PLAYER + 1;
const ED: i32 = PLAYER + 2;
const ENEMY: i32 = PLAYER + 5;
const TARGET: i32 = 512;
const VEHICLE: i32 = 1024;

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Counts {
    pub vehicles: u32,
    pub buildings: u32,
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Inputs {
    /// Original mission slots 1 and 5, including unarmed vehicles.
    pub human: Counts,
    pub enemy: Counts,
    /// Slot 1 has explored point 0 on the surface.
    pub base_explored: bool,
    /// Slot 5 has explored point 2 on the surface.
    pub contact_explored: bool,
    /// GetUnit at points 10, 11 and 12, including building footprints.
    pub occupied: [bool; 3],
}

#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct Effects {
    pub requests: Vec<Request>,
    /// ChangePlayer for the object at this tile to slot 5.
    pub transfers: Vec<Location>,
    pub funding: BTreeMap<u8, u32>,
    /// Original slot, parameter name, availability.
    pub buildings: Vec<(u8, String, bool)>,
    pub enemy_ai: Option<bool>,
}

#[derive(Clone)]
struct Host<'s> {
    script: &'s Script,
    mission: &'s Mission,
    start: Location,
    tick: u32,
    timers: [u32; 2],
    enabled: [bool; 5],
    goals: [u8; 5],
    message: Option<(i32, i32)>,
    outcome: Option<bool>,
    cash: Option<u32>,
    payout: Option<u32>,
    inputs: Inputs,
    effects: Effects,
}

fn word(value: u32) -> io::Result<i32> {
    i32::try_from(value).map_err(|_| invalid("UCS3 value exceeds signed word"))
}

impl Host<'_> {
    fn point(&self, n: i32) -> io::Result<Location> {
        self.mission
            .point(n as u32)
            .filter(|p| p.layer == Layer::Surface)
            .ok_or_else(|| invalid("missing UCS3 surface point"))
    }

    fn text(&self, address: i32) -> io::Result<String> {
        let offset = address
            .checked_sub(TEXTS_AT)
            .and_then(|n| u32::try_from(n).ok())
            .ok_or_else(|| invalid("invalid UCS3 text address"))?;
        let bytes = self.script.string(offset)?;
        if bytes.is_empty() || bytes.len() > 255 || bytes.iter().any(u8::is_ascii_control) {
            return Err(invalid("invalid UCS3 resource key"));
        }
        Ok(bytes.iter().copied().map(char::from).collect())
    }
}

fn matches(at: Location, x: i32, y: i32) -> bool {
    i32::from(at.x) == x && i32::from(at.y) == y
}

impl Natives for Host<'_> {
    fn call(&mut self, native: u32, args: &[i32], _: &mut [i32]) -> io::Result<i32> {
        match (native, args) {
            (404, []) => return Ok(1),
            (1110, [OWNER, n @ (1 | 2 | 3 | 5 | 6)]) => return Ok(PLAYER + n),
            (1072, [OWNER, 0..=4, _]) => {}
            (1108, [OWNER, i @ 0..=4, state @ 0..=2]) => self.goals[*i as usize] = *state as u8,
            (1109, [OWNER, i @ 0..=4, on @ 0..=1]) => self.enabled[*i as usize] = *on != 0,
            (1111, [OWNER]) => return word(self.tick),
            (1113, [OWNER, i @ 0..=1, period]) if *period >= 0 => {
                self.timers[*i as usize] = *period as u32
            }
            (532, [HUMAN]) => return Ok(self.start.y.into()),
            (533, [HUMAN]) => return Ok(self.start.x.into()),
            (1080, [OWNER, n]) => return Ok(self.point(*n)?.y.into()),
            (1081, [OWNER, n]) => return Ok(self.point(*n)?.x.into()),
            (530, [HUMAN, x, y]) if matches(self.point(0)?, *x, *y) => {
                return Ok(self.inputs.base_explored.into());
            }
            (530, [ENEMY, x, y]) if matches(self.point(2)?, *x, *y) => {
                return Ok(self.inputs.contact_explored.into());
            }
            (539, [HUMAN]) => return word(self.inputs.human.buildings),
            (539, [ENEMY]) => return word(self.inputs.enemy.buildings),
            (542, [HUMAN]) => return word(self.inputs.human.vehicles),
            (542, [ENEMY]) => return word(self.inputs.enemy.vehicles),
            (557, [player @ (HUMAN | ED | ENEMY), amount]) if *amount >= 0 => {
                self.effects
                    .funding
                    .insert((*player - PLAYER) as u8, *amount as u32);
            }
            (506, [player @ (HUMAN | ENEMY), name, flag @ 0..=1])
                if self.effects.buildings.len() < 64 =>
            {
                self.effects.buildings.push((
                    (*player - PLAYER) as u8,
                    self.text(*name)?,
                    *flag == 1,
                ));
            }
            (536, [player, on @ 0..=1]) => {
                if *player == ENEMY {
                    self.effects.enemy_ai = Some(*on == 1);
                }
            }
            (
                462,
                [
                    player @ (HUMAN | ENEMY),
                    x,
                    y,
                    0,
                    0,
                    hull,
                    part,
                    0,
                    0,
                    0,
                    shield @ 0..=3,
                ],
            ) if self.effects.requests.len() < 6 => {
                let at = if *player == HUMAN {
                    self.start
                } else {
                    self.point(1)?
                };
                if !matches(at, *x, *y) {
                    return Err(invalid("invalid UCS3 spawn point"));
                }
                let spawn = Spawn {
                    player: (*player - PLAYER) as u8,
                    at,
                    hull: self.text(*hull)?,
                    parts: [
                        (*part != 0).then(|| self.text(*part)).transpose()?,
                        None,
                        None,
                        None,
                    ],
                    shield: *shield,
                    script: None,
                };
                let handle = VEHICLE + self.effects.requests.len() as i32;
                self.effects.requests.push(Request { spawn, order: None });
                return Ok(handle);
            }
            (1212, [handle, x, y, 0]) if *handle >= VEHICLE && matches(self.point(2)?, *x, *y) => {
                let destination = self.point(2)?;
                let request = self
                    .effects
                    .requests
                    .get_mut((*handle - VEHICLE) as usize)
                    .filter(|r| r.spawn.player == 5 && r.order.is_none())
                    .ok_or_else(|| invalid("invalid UCS3 order handle"))?;
                request.order = Some(Order::Move(destination));
            }
            (1094, [OWNER, x, y]) => {
                for i in 0..3 {
                    if matches(self.point(10 + i)?, *x, *y) {
                        return Ok(if self.inputs.occupied[i as usize] {
                            TARGET + i
                        } else {
                            0
                        });
                    }
                }
                return Err(invalid("invalid UCS3 transfer position"));
            }
            (1225, [handle, ENEMY]) if (TARGET..TARGET + 3).contains(handle) => {
                let i = *handle - TARGET;
                let at = self.point(10 + i)?;
                if !self.inputs.occupied[i as usize] || self.effects.transfers.contains(&at) {
                    return Err(invalid("invalid UCS3 transfer"));
                }
                self.effects.transfers.push(at);
            }
            (1114, [3, result @ 1..=2]) if self.message.is_none() => {
                self.message = Some((3, *result))
            }
            // The winning path enables a button with implicit result 1.
            // The caller accepts it immediately, at the mission boundary.
            (1088, [OWNER, 1]) if self.outcome.is_none() => self.outcome = Some(true),
            (1112, [OWNER, 0]) if self.outcome.is_none() => self.outcome = Some(false),
            (556, [HUMAN]) => {
                return word(
                    self.cash
                        .ok_or_else(|| invalid("unexpected UCS3 money query"))?,
                );
            }
            (403, [0, 3, value, 0, 0])
                if *value >= 0 && self.cash == Some(*value as u32) && self.payout.is_none() =>
            {
                self.payout = Some(*value as u32);
            }
            (524, [HUMAN]) => return Ok(42), // Only consumed by briefing text.
            // Presentation, diplomacy, AI features, research, input options,
            // and reference bookkeeping have no queryable state in this script.
            (410..=412 | 473 | 479 | 480 | 483 | 484 | 486 | 488 | 489, _)
            | (505 | 507 | 508 | 526 | 527 | 535 | 554 | 560 | 561, _)
            | (938 | 1070 | 1084 | 1243 | 1244, _) => {}
            _ => {
                return Err(invalid(format!(
                    "unsupported UCS3 native {native} at tick {}",
                    self.tick
                )));
            }
        }
        Ok(0)
    }
}

#[derive(Clone)]
pub struct Conquest<'s> {
    instance: Instance<'s>,
    host: Host<'s>,
}

impl<'s> Conquest<'s> {
    pub fn new(script: &'s Script, mission: &'s Mission) -> io::Result<Self> {
        if script.events().len() != 22
            || script.states().len() != 8
            || [0, 1, 11, 12, 13].iter().any(|&i| script.events()[i] == 0)
        {
            return Err(invalid("expected UCS mission 3 script"));
        }
        let start = mission
            .starts()
            .iter()
            .find(|s| s.slot == 1)
            .ok_or_else(|| invalid("missing UCS3 player start"))?;
        let host = Host {
            script,
            mission,
            start: Location {
                x: start.x,
                y: start.y,
                layer: Layer::Surface,
            },
            tick: 0,
            timers: [0; 2],
            enabled: [false; 5],
            goals: [0; 5],
            message: None,
            outcome: None,
            cash: None,
            payout: None,
            inputs: Inputs::default(),
            effects: Effects::default(),
        };
        for n in [0, 1, 2, 10, 11, 12] {
            host.point(n)?;
        }
        Ok(Self {
            instance: Instance::new(script, OWNER)?,
            host,
        })
    }

    /// Before object actions. Native 1113 uses absolute mission ticks as
    /// timer periods here. The script cancels them on their first firing.
    pub fn step(&mut self, inputs: Inputs) -> io::Result<Effects> {
        if self.outcome().is_some() {
            return Ok(Effects::default());
        }
        let mut next = self.clone();
        let host = &mut next.host;
        host.tick = host
            .tick
            .checked_add(1)
            .ok_or_else(|| invalid("UCS3 tick overflow"))?;
        host.inputs = inputs;
        next.instance.tick(host)?;
        for i in 0..host.timers.len() {
            let period = host.timers[i];
            if period != 0 && host.tick.is_multiple_of(period) {
                next.instance.event(i, &[], host)?;
            }
        }
        let effects = std::mem::take(&mut host.effects);
        *self = next;
        Ok(effects)
    }

    /// After actions, once per vehicle or building lost by any player.
    /// Events 11 and 12 only consult the remaining force in slot 1.
    pub fn lost(&mut self, building: bool, human: Counts) -> io::Result<()> {
        if self.outcome().is_some() {
            return Ok(());
        }
        if self.host.tick == 0 {
            return Err(invalid("UCS3 loss before startup"));
        }
        let mut next = self.clone();
        next.host.inputs.human = human;
        next.instance
            .event(if building { 12 } else { 11 }, &[42], &mut next.host)?;
        *self = next;
        Ok(())
    }

    /// Mission teardown calls event 13. Slot 1's entire remaining balance
    /// is zeroed and forwarded to campaign event 12 with mission number 3.
    pub fn finish(&mut self, cash: u32) -> io::Result<u32> {
        if self.outcome().is_none() || self.host.cash.is_some() {
            return Err(invalid("invalid UCS3 end event"));
        }
        let mut next = self.clone();
        next.host.cash = Some(cash);
        next.instance.event(13, &[], &mut next.host)?;
        if next.host.effects.funding.get(&1) != Some(&0) || next.host.payout != Some(cash) {
            return Err(invalid("invalid UCS3 cash transfer"));
        }
        *self = next;
        Ok(cash)
    }
    pub fn goals(&self) -> [u8; 5] {
        self.host.goals
    }
    pub fn enabled(&self) -> [bool; 5] {
        self.host.enabled
    }
    pub fn outcome(&self) -> Option<bool> {
        self.host.outcome
    }
    pub fn campaign_message(&self) -> Option<(i32, i32)> {
        self.host.message
    }
    pub fn timers(&self) -> [u32; 2] {
        self.host.timers
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::archive::Archive;
    use crate::mission::tests::fixture_with_body;

    #[test]
    fn failed_timer_does_not_commit_the_state_or_other_effects() {
        let points: Vec<_> = [0, 1, 2, 10, 11, 12].map(|n| (n, 0x300 + n)).to_vec();
        let mut bytes = fixture_with_body(true, &points, &[]);
        let slots = 4 + 16 + 13;
        bytes.copy_within(slots + 12..slots + 18, slots + 6);
        let mission = Mission::parse(&bytes, None).unwrap();
        let mut script = Script {
            variables_size: 8,
            states: vec![0; 8],
            events: vec![1; 22],
            ..Script::default()
        };
        for (index, args) in [
            (1109, &[OWNER, 0, 1][..]),
            (1113, &[OWNER, 0, 1]),
            (557, &[i32::MIN, 1]),
        ] {
            if index == 557 {
                script.code.extend([0xb8, 0, 0, 0, 0, 0xc3]);
                script.events[0] = script.code.len() as u32;
            }
            for arg in args.iter().rev() {
                script.code.push(0xb8);
                script.code.extend(arg.to_le_bytes());
                script.code.push(0x50);
            }
            script.code.push(0xe8);
            script.links.insert(script.code.len() as u32, index);
            script.code.extend([0; 4]);
        }
        script.code.extend([0xb8, 0, 0, 0, 0, 0xc3]);
        let mut game = Conquest::new(&script, &mission).unwrap();
        assert!(game.lost(false, Counts::default()).is_err());
        for _ in 0..2 {
            let error = game.step(Inputs::default()).unwrap_err();
            assert!(error.to_string().contains("native 557"));
            assert_eq!(game.host.tick, 0);
            assert_eq!(game.timers(), [0; 2]);
            assert_eq!(game.enabled(), [false; 5]);
        }
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_conquest() -> io::Result<()> {
        let path = std::env::var_os("MOON_WD").expect("set MOON_WD");
        let archive = Archive::open(std::path::Path::new(&path))?;
        let (map, _) = archive.mission("!ds_ucsmission3")?;
        let script = archive.script("ls_ucs_m03")?;
        let mut game = Conquest::new(&script, &map)?;
        let mut inputs = Inputs {
            human: Counts {
                vehicles: 10,
                buildings: 0,
            },
            enemy: Counts {
                vehicles: 1,
                buildings: 1,
            },
            ..Inputs::default()
        };
        let first = game.step(inputs)?;
        assert_eq!(
            first.funding,
            BTreeMap::from([(1, 15000), (2, 0), (5, 100000)])
        );
        assert!(game.finish(0).is_err());
        for t in 2..=66 {
            let effects = game.step(inputs)?;
            assert_eq!(effects.enemy_ai, (t == 3).then_some(false));
            assert_eq!(game.enabled(), [t >= 64, t >= 64, false, false, false]);
        }
        for building in [false, true] {
            let mut defeat = game.clone();
            defeat.lost(building, Counts::default())?;
            for t in 67..=167 {
                defeat.step(Inputs::default())?;
                assert_eq!(defeat.outcome(), (t == 167).then_some(false));
            }
            assert_eq!(defeat.campaign_message(), Some((3, 2)));
            assert_eq!(defeat.finish(730)?, 730);
        }
        inputs.base_explored = true;
        for t in 67..=167 {
            let requests = game.step(inputs)?.requests;
            if t == 167 {
                assert_eq!(requests.len(), 1);
                let builder = &requests[0].spawn;
                assert_eq!(builder.player, 1);
                assert_eq!(builder.shield, 3);
                assert!(builder.hull.eq_ignore_ascii_case("UCSUBU1"));
            } else {
                assert!(requests.is_empty());
            }
        }
        assert_eq!(game.goals(), [1, 2, 0, 0, 0]);
        inputs.human.buildings = 4;
        for _ in 168..=268 {
            game.step(inputs)?;
        }
        assert_eq!(game.goals()[2], 0);
        inputs.human.buildings = 5;
        for _ in 269..=369 {
            game.step(inputs)?;
        }
        assert_eq!(game.goals(), [1, 2, 1, 0, 0]);
        assert_eq!(game.timers(), [969, 0]);

        // The script checks a loss even before contact. A clear field
        // requires a loss event, not just a zero count.
        let mut early = game.clone();
        let clear = Inputs {
            enemy: Counts::default(),
            ..inputs
        };
        for _ in 370..=470 {
            early.step(clear)?;
        }
        assert_eq!(early.outcome(), None);
        early.lost(false, clear.human)?;
        for _ in 471..=571 {
            early.step(clear)?;
        }
        assert_eq!(early.goals(), [1, 2, 1, 0, 1]);
        assert_eq!(early.outcome(), Some(true));

        inputs.contact_explored = true;
        for t in 370..=15469 {
            let effects = game.step(inputs)?;
            assert_eq!(effects.enemy_ai, (t == 470).then_some(true));
            if t == 969 {
                assert_eq!(effects.requests.len(), 6);
                for request in effects.requests.iter() {
                    assert_eq!(request.spawn.player, 5);
                    assert_eq!(Some(request.spawn.at), map.point(1));
                    assert_eq!(request.order, map.point(2).map(Order::Move));
                }
            } else {
                assert!(effects.requests.is_empty());
            }
        }
        assert_eq!(game.goals(), [1, 2, 1, 1, 0]);
        assert_eq!(game.timers(), [0, 15470]);
        assert!(game.clone().step(inputs)?.transfers.is_empty());
        inputs.occupied = [true, false, true];
        let effects = game.step(inputs)?;
        assert_eq!(
            effects.transfers,
            [map.point(10).unwrap(), map.point(12).unwrap()]
        );
        assert_eq!(effects.buildings.len(), 2);
        assert_eq!(game.timers(), [0, 0]);
        inputs.enemy.vehicles = 0;
        game.lost(false, inputs.human)?;
        for _ in 15471..=15519 {
            game.step(inputs)?;
        }
        assert_eq!(game.outcome(), None);
        inputs.enemy.buildings = 0;
        game.lost(true, inputs.human)?;
        for _ in 15520..=15620 {
            game.step(inputs)?;
        }
        assert_eq!(game.goals(), [1, 2, 1, 1, 1]);
        assert_eq!(game.outcome(), Some(true));
        assert_eq!(game.campaign_message(), Some((3, 1)));
        assert!(game.finish(u32::MAX).is_err());
        assert_eq!(game.finish(9020)?, 9020);
        assert!(game.finish(9020).is_err());
        Ok(())
    }
}
