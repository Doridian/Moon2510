//! LS_UCS_M04 on normal difficulty. Run the script with pre-action counts,
//! then deliver each loss with the UCS counts at the time of the event.
//! Placement, AI orders and area kills are requests for the caller to verify.
use super::lc2::Route;
pub use super::ucs3::Counts;
use super::{Instance, Natives, Script, startup};
use crate::mission::{Layer, Location, Mission};
use crate::session::invalid;
use std::io;

const OWNER: i32 = 17;
const PLAYER: i32 = 256;
const HUMAN: i32 = PLAYER + 1;
const ED: i32 = PLAYER + 2;
const BASE: i32 = PLAYER + 5;
const ENTRANCE: i32 = PLAYER + 8;
const GATE: i32 = 0x1800;
const ESCORT: i32 = 0x1000;

#[derive(Clone, Copy, Default, Debug, PartialEq, Eq)]
pub struct Inputs {
    /// Original slot 1, including unarmed vehicles. Slot 5 is separate.
    pub human: Counts,
    pub ed_buildings: u32,
    /// Current simulation random state, before any call to Random(4).
    pub random: u32,
    /// The last four requests of the 16 at point 10, in creation order.
    /// GetPositionX/Y observes either layer. Missing positions return zero.
    pub escorts: [Option<Location>; 4],
    /// Slot 1 has explored point 11 on layer 1.
    pub tunnel_explored: bool,
}

#[derive(Clone, Default, Debug, PartialEq, Eq)]
pub struct Effects {
    pub funding: Option<u32>,
    pub enemy_funding: Option<u32>,
    pub enemy_ai: Option<bool>,
    pub base_ai: Option<bool>,
    pub routes: Vec<Route>,
    pub attack: Option<Location>,
    pub random: Option<u32>,
    /// KillArea for slot 2 (map center, radius 200) or 5 (its start, radius 30).
    pub clear: Option<u8>,
    /// All receive CommandEnter for the gate at point 11.
    pub spawns: Vec<startup::Spawn>,
    pub view_mouse: Option<bool>,
    pub map_clicks: Option<bool>,
}

#[derive(Clone)]
pub struct Siege<'s> {
    instance: Instance<'s>,
    host: Host<'s>,
}

#[derive(Clone)]
struct Host<'s> {
    script: &'s Script,
    mission: &'s Mission,
    tick: u32,
    timers: [u32; 2],
    inputs: Inputs,
    effects: Effects,
    source: Option<(i32, i32)>,
    entered: usize,
    goals: [u8; 2],
    enabled: [bool; 2],
    enemy_ai: bool,
    outcome: Option<bool>,
    message: Option<(i32, i32)>,
    cash: Option<i32>,
    payout: Option<[i32; 4]>,
}

fn word(n: u32) -> io::Result<i32> {
    i32::try_from(n).map_err(|_| invalid("UCS4 input exceeds signed word"))
}

fn matches(at: Location, x: i32, y: i32) -> bool {
    (i32::from(at.x), i32::from(at.y)) == (x, y)
}

impl Host<'_> {
    fn point(&self, n: i32) -> io::Result<Location> {
        self.mission
            .point(n as u32)
            .filter(|p| p.layer == Layer::Surface)
            .ok_or_else(|| invalid("missing UCS4 surface point"))
    }

    fn find(&self, range: std::ops::RangeInclusive<i32>, x: i32, y: i32) -> io::Result<i32> {
        for n in range {
            if matches(self.point(n)?, x, y) {
                return Ok(n);
            }
        }
        Err(invalid("unexpected UCS4 script location"))
    }

    fn start(&self, player: i32) -> io::Result<(i32, i32)> {
        self.mission
            .starts()
            .iter()
            .find(|s| i32::from(s.slot) + PLAYER == player)
            .map(|s| (s.x.into(), s.y.into()))
            .ok_or_else(|| invalid("missing UCS4 start"))
    }
}

impl Natives for Host<'_> {
    fn call(&mut self, native: u32, args: &[i32], _: &mut [i32]) -> io::Result<i32> {
        match (native, args) {
            (404, []) => return Ok(1),
            (1110, [OWNER, n @ (1 | 2 | 3 | 5 | 8)]) => return Ok(PLAYER + n),
            (1072, [OWNER, 0..=1, key]) => {
                startup::text(self.script, *key)?;
            }
            (1108, [OWNER, i @ 0..=1, state @ 0..=2]) => self.goals[*i as usize] = *state as u8,
            (1109, [OWNER, i @ 0..=1, on @ 0..=1]) => self.enabled[*i as usize] = *on != 0,
            (1111, [OWNER]) => return word(self.tick),
            (1113, [OWNER, 1, next]) if *next > word(self.tick)? => self.timers[1] = *next as u32,
            (1114, [4, result @ 1..=2]) if self.message.is_none() => {
                self.message = Some((4, *result))
            }
            (1112, [OWNER, result @ 0..=1]) if self.outcome.is_none() => {
                self.outcome = Some(*result == 1)
            }
            (411, [on @ 0..=1]) => self.effects.view_mouse = Some(*on == 1),
            (412, [on @ 0..=1]) => self.effects.map_clicks = Some(*on == 1),
            (512, [player @ (ED | BASE)]) => return Ok(1 << (*player - PLAYER)),
            (524, [HUMAN]) => return Ok(42), // Presentation name token.
            (532 | 533, [player @ (HUMAN | BASE)]) => {
                let (x, y) = self.start(*player)?;
                return Ok(if native == 532 { y } else { x });
            }
            (536, [ED, on @ 0..=1]) => {
                self.enemy_ai = *on == 1;
                self.effects.enemy_ai = Some(self.enemy_ai);
            }
            (536, [BASE, on @ 0..=1]) => self.effects.base_ai = Some(*on == 1),
            (536, [ENTRANCE, 0]) => {}
            (539, [HUMAN]) => return word(self.inputs.human.buildings),
            (542, [HUMAN]) => return word(self.inputs.human.vehicles),
            (539, [ED]) => return word(self.inputs.ed_buildings),
            (557, [HUMAN, amount @ 0..=i32::MAX]) if self.tick == 1 && self.cash.is_none() => {
                self.effects.funding = Some(*amount as u32)
            }
            (557, [ED, amount @ 0..=i32::MAX]) if self.tick == 1 => {
                self.effects.enemy_funding = Some(*amount as u32)
            }
            (557, [BASE, 0]) if self.tick == 1 => {}
            (556, [HUMAN]) => {
                return self
                    .cash
                    .ok_or_else(|| invalid("unexpected UCS4 cash query"));
            }
            (557, [HUMAN, 0]) if self.cash.is_some() => self.effects.funding = Some(0),
            (403, [0, 3, amount, 0, 0])
                if self.cash == Some(*amount)
                    && self.effects.funding == Some(0)
                    && self.payout.is_none() =>
            {
                self.payout = Some([3, *amount, 0, 0])
            }
            (1080 | 1081, [OWNER, n @ 0..=15]) => {
                let p = self.point(*n)?;
                return Ok(if native == 1080 { p.y } else { p.x }.into());
            }
            (1089, [OWNER]) => return Ok(self.mission.height().into()),
            (1091, [OWNER]) => return Ok(self.mission.width().into()),
            // At startup the script uses the ten fixed ED logistics points as
            // opaque object handles, repeating each SetContainerSource twice.
            (1094, [OWNER, x, y]) if self.tick == 3 => return Ok(1 + self.find(0..=9, *x, *y)?),
            (1201, [vehicle @ 1..=10, mine @ 1..=10]) if self.tick == 3 => {
                let pair = (*vehicle, *mine);
                if self.source.is_some_and(|last| last != pair) {
                    return Err(invalid("conflicting UCS4 carrier source"));
                }
                self.source = Some(pair);
            }
            (1199, [vehicle @ 1..=10, refinery @ 1..=10])
                if self.tick == 3 && self.effects.routes.len() < 4 =>
            {
                let (_, mine) = self
                    .source
                    .take()
                    .filter(|(id, _)| id == vehicle)
                    .ok_or_else(|| invalid("missing UCS4 carrier source"))?;
                self.effects.routes.push(Route {
                    carrier: self.point(*vehicle - 1)?,
                    source: self.point(mine - 1)?,
                    destination: self.point(*refinery - 1)?,
                });
            }
            (5, [4]) if self.effects.random.is_none() => {
                let next = self
                    .inputs
                    .random
                    .wrapping_mul(214013)
                    .wrapping_add(2531011);
                self.effects.random = Some(next);
                return Ok(((next >> 16) & 0x7fff) as i32 % 4);
            }
            (493, [ED, x, y, 0]) if self.effects.attack.is_none() => {
                self.effects.attack = Some(self.point(self.find(12..=15, *x, *y)?)?);
            }
            (1099, [OWNER, 4, x, y, 0, 200])
                if self.effects.clear.is_none()
                    && *x == i32::from(self.mission.width() / 2)
                    && *y == i32::from(self.mission.height() / 2) =>
            {
                self.effects.clear = Some(2)
            }
            (1099, [OWNER, 32, x, y, 0, 30])
                if self.effects.clear.is_none() && self.start(BASE)? == (*x, *y) =>
            {
                self.effects.clear = Some(5)
            }
            (1093, [OWNER, x, y, 0]) if matches(self.point(11)?, *x, *y) => return Ok(GATE),
            (462, [HUMAN, _, _, 0, 0, _, _, 0, _, 0, 3]) if self.effects.spawns.len() < 16 => {
                let spawn = startup::decode_spawn(self.script, self.mission, args)?;
                if spawn.at != self.point(10)? {
                    return Err(invalid("unexpected UCS4 escort spawn"));
                }
                self.effects.spawns.push(spawn);
                return Ok(ESCORT + self.effects.spawns.len() as i32 - 1);
            }
            (1198, [unit, GATE])
                if self.entered < self.effects.spawns.len()
                    && *unit == ESCORT + self.entered as i32 =>
            {
                self.entered += 1
            }
            (66 | 67, [unit]) if (ESCORT + 12..ESCORT + 16).contains(unit) => {
                let position = self.inputs.escorts[(*unit - ESCORT - 12) as usize];
                return Ok(position
                    .map_or(0, |p| if native == 66 { p.y } else { p.x })
                    .into());
            }
            (0, [x, y, a, b]) if matches(self.point(11)?, *x, *y) => {
                // Distance in natives_unit.cpp uses about_distance, with
                // integer division of the shorter axis.
                let dx = x.abs_diff(*a);
                let dy = y.abs_diff(*b);
                return word(
                    dx.max(dy)
                        .checked_add(dx.min(dy) / 2)
                        .ok_or_else(|| invalid("UCS4 distance overflow"))?,
                );
            }
            (531, [HUMAN, x, y, 1]) if matches(self.point(11)?, *x, *y) => {
                return Ok(self.inputs.tunnel_explored.into());
            }
            // Static AI configuration, alliances, research, opening film,
            // camera and text have no later queries in this script.
            (
                410
                | 473
                | 479
                | 480
                | 483
                | 484
                | 486
                | 488
                | 489
                | 505..=508
                | 526
                | 527
                | 535
                | 554,
                _,
            )
            | (560 | 561 | 938 | 1070 | 1084 | 1243 | 1244, _) => {}
            _ => {
                return Err(invalid(format!(
                    "unsupported UCS4 native {native} at tick {}",
                    self.tick
                )));
            }
        }
        Ok(0)
    }
}

impl<'s> Siege<'s> {
    pub fn new(script: &'s Script, mission: &'s Mission) -> io::Result<Self> {
        if script.states().len() != 11
            || script.events().len() != 22
            || [1, 11, 12, 13].iter().any(|&i| script.events()[i] == 0)
        {
            return Err(invalid("expected UCS mission 4 script"));
        }
        let host = Host {
            script,
            mission,
            tick: 0,
            timers: [0; 2],
            inputs: Inputs::default(),
            effects: Effects::default(),
            source: None,
            entered: 0,
            goals: [0; 2],
            enabled: [false; 2],
            enemy_ai: false,
            outcome: None,
            message: None,
            cash: None,
            payout: None,
        };
        for n in 0..=15 {
            host.point(n)?;
        }
        host.start(HUMAN)?;
        host.start(BASE)?;
        Ok(Self {
            instance: Instance::new(script, OWNER)?,
            host,
        })
    }

    /// Check the state first, then its mission timers. Nothing is committed
    /// if either the native calls or the resulting orders are invalid.
    pub fn step(&mut self, inputs: Inputs) -> io::Result<Effects> {
        if self.outcome().is_some() {
            return Ok(Effects::default());
        }
        for n in [
            inputs.human.vehicles,
            inputs.human.buildings,
            inputs.ed_buildings,
        ] {
            word(n)?;
        }
        if inputs
            .escorts
            .iter()
            .flatten()
            .any(|p| p.x >= self.host.mission.width() || p.y >= self.host.mission.height())
        {
            return Err(invalid("UCS4 escort outside map"));
        }
        let mut next = self.clone();
        let host = &mut next.host;
        host.tick = host
            .tick
            .checked_add(1)
            .ok_or_else(|| invalid("UCS4 tick overflow"))?;
        host.inputs = inputs;
        host.entered = 0;
        next.instance.tick(host)?;
        next.instance
            .mission_timers(host, host.tick.into(), |h| &h.timers)?;
        if host.source.is_some() || host.entered != host.effects.spawns.len() {
            return Err(invalid("unfinished UCS4 unit order"));
        }
        let effects = std::mem::take(&mut host.effects);
        *self = next;
        Ok(effects)
    }

    /// Events 11 and 12 share the same defeat check and loss flag. An event
    /// does not reset the current state's countdown, even on total defeat.
    pub fn lost(&mut self, building: bool, human: Counts) -> io::Result<()> {
        if self.outcome().is_some() {
            return Ok(());
        }
        if self.tick() == 0 {
            return Err(invalid("UCS4 loss before startup"));
        }
        word(human.buildings)?;
        word(human.vehicles)?;
        let mut next = self.clone();
        next.host.inputs.human = human;
        next.instance
            .event(if building { 12 } else { 11 }, &[0x2000], &mut next.host)?;
        *self = next;
        Ok(())
    }

    pub fn finish(&mut self, cash: u32) -> io::Result<[i32; 4]> {
        if self.outcome().is_none() || self.host.cash.is_some() {
            return Err(invalid("unexpected UCS4 teardown"));
        }
        let mut next = self.clone();
        next.host.cash = Some(word(cash)?);
        next.instance.event(13, &[], &mut next.host)?;
        let payout = next
            .host
            .payout
            .ok_or_else(|| invalid("missing UCS4 payout"))?;
        *self = next;
        Ok(payout)
    }

    pub fn tick(&self) -> u32 {
        self.host.tick
    }
    pub fn timer(&self) -> u32 {
        self.host.timers[1]
    }
    pub fn goals(&self) -> [u8; 2] {
        self.host.goals
    }
    pub fn enabled(&self) -> [bool; 2] {
        self.host.enabled
    }
    pub fn enemy_ai(&self) -> bool {
        self.host.enemy_ai
    }
    pub fn outcome(&self) -> Option<bool> {
        self.host.outcome
    }
    pub fn result_tick(&self) -> Option<u32> {
        self.outcome().map(|_| self.tick())
    }
    pub fn campaign_message(&self) -> Option<(i32, i32)> {
        self.host.message
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{archive::Archive, mission::tests::fixture_with_body};

    #[test]
    fn input_errors_and_unsupported_natives_are_atomic() -> io::Result<()> {
        let points: Vec<_> = (0..16).map(|i| (i, i + 0x300)).collect();
        let mut data = fixture_with_body(true, &points, &[]);
        let slots = 4 + 16 + 13;
        for n in [1, 5] {
            data.copy_within(slots + 12..slots + 18, slots + 6 * n);
        }
        let map = Mission::parse(&data, None)?;
        let mut script = Script {
            variables_size: 8,
            states: vec![0; 11],
            events: vec![0; 22],
            ..Script::default()
        };
        assert!(Siege::new(&script, &map).is_err());
        script.events[1] = 1;
        script.events[11..=13].fill(1);
        // SetGoal(0,1), then invoke unsupported GetHighestPlayerNumber.
        for n in [1, 0, OWNER] {
            script.code.push(0xb8);
            script.code.extend(n.to_le_bytes());
            script.code.push(0x50);
        }
        for native in [1108, 1] {
            script.code.push(0xe8);
            script.links.insert(script.code.len() as u32, native);
            script.code.extend([0; 4]);
        }
        script.code.push(0xc3);
        let mut game = Siege::new(&script, &map)?;
        assert!(game.finish(0).is_err());
        assert!(game.lost(false, Counts::default()).is_err());
        assert!(
            game.step(Inputs {
                ed_buildings: u32::MAX,
                ..Inputs::default()
            })
            .is_err()
        );
        let err = game.step(Inputs::default()).unwrap_err();
        assert!(err.to_string().contains("native 1"));
        assert_eq!(game.tick(), 0);
        assert_eq!(game.goals(), [0; 2]);
        assert_eq!(game.timer(), 0);
        Ok(())
    }

    fn until(game: &mut Siege<'_>, tick: u32, inputs: Inputs) -> io::Result<Effects> {
        while game.tick() + 1 < tick {
            assert_eq!(game.outcome(), None);
            game.step(inputs)?;
        }
        assert_eq!(game.tick() + 1, tick);
        game.step(inputs)
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_siege() -> io::Result<()> {
        let path = std::env::var_os("MOON_WD").expect("set MOON_WD");
        let archive = Archive::open(std::path::Path::new(&path))?;
        let (map, _) = archive.mission("!ds_ucsmission4")?;
        let script = archive.script("ls_ucs_m04")?;
        let mut game = Siege::new(&script, &map)?;
        let mut input = Inputs {
            human: Counts {
                vehicles: 1,
                buildings: 0,
            },
            ed_buildings: 125,
            random: 12,
            ..Inputs::default()
        };
        let first = game.step(input)?;
        assert_eq!(
            (first.funding, first.enemy_funding),
            (Some(15000), Some(100000))
        );
        assert_eq!(
            (first.view_mouse, first.map_clicks),
            (Some(false), Some(false))
        );
        let setup = until(&mut game, 3, input)?;
        assert_eq!(setup.routes.len(), 4);
        for (route, (a, b, c)) in
            setup
                .routes
                .iter()
                .zip([(3, 0, 2), (4, 1, 2), (8, 5, 7), (9, 6, 7)])
        {
            assert_eq!(Some(route.carrier), map.point(a));
            assert_eq!(Some(route.source), map.point(b));
            assert_eq!(Some(route.destination), map.point(c));
        }
        assert_eq!(setup.base_ai, Some(false));
        assert_eq!(setup.enemy_ai, Some(false));
        until(&mut game, 63, input)?;
        assert_eq!(game.enabled(), [false; 2]);
        game.step(input)?;
        assert_eq!(game.enabled(), [true, false]);

        // Both loss callbacks can end the mission after the current sleep.
        for building in [false, true] {
            let mut loss = game.clone();
            loss.lost(building, Counts::default())?;
            loss.step(input)?;
            assert_eq!(loss.outcome(), None);
            loss.step(input)?;
            assert_eq!(loss.outcome(), Some(false));
            assert_eq!(loss.campaign_message(), Some((4, 2)));
            assert_eq!(loss.finish(77)?, [3, 77, 0, 0]);
        }
        input.human.buildings = 4;
        until(&mut game, 66, input)?;
        assert_eq!(game.goals(), [0, 0]);
        input.human.buildings = 5;
        let mut early = game.clone();
        early.lost(false, input.human)?;
        let started = until(&mut game, 167, input)?;
        assert_eq!(started.enemy_ai, Some(true));
        assert_eq!(started.base_ai, Some(true));
        assert_eq!(game.timer(), 4167);
        assert_eq!(game.goals(), [1, 0]);
        assert_eq!(game.enabled(), [true; 2]);

        let mut waiting = game.clone();
        for t in [4167, 8167] {
            let orders = until(&mut waiting, t, input)?;
            input.random = input.random.wrapping_mul(214013).wrapping_add(2531011);
            assert_eq!(orders.random, Some(input.random));
            assert_eq!(
                orders.attack,
                map.point(12 + ((input.random >> 16) & 0x7fff) % 4)
            );
            assert_eq!(waiting.timer(), t + 4000);
        }
        // A loss flagged before the fifth building persists until the first
        // check. An unsuccessful check consumes the flag.
        game.lost(true, input.human)?;
        assert_eq!(until(&mut game, 268, input)?.clear, None);
        input.ed_buildings = 0;
        assert_eq!(until(&mut early, 268, input)?.clear, Some(2));
        assert_eq!(until(&mut game, 369, input)?.clear, None);
        game.lost(false, input.human)?;
        assert_eq!(until(&mut game, 470, input)?.clear, Some(2));
        assert_eq!(game.goals(), [1; 2]);
        let arrival = until(&mut game, 491, input)?;
        assert_eq!(arrival.spawns.len(), 16);
        assert_eq!(arrival.map_clicks, Some(false));
        for (i, spawn) in arrival.spawns.iter().enumerate() {
            assert_eq!(Some(spawn.at), map.point(10));
            assert_eq!((spawn.player, spawn.shield), (1, 3));
            assert_eq!(spawn.hull, "UCSUHL3");
            assert_eq!(spawn.parts[0].as_deref(), Some("UCSWBHP3"));
            assert_eq!(
                spawn.parts[2].as_deref(),
                Some(if i % 4 < 2 { "UCSBANNER" } else { "UCSWSMR1" })
            );
        }

        // A 10-by-6 displacement has native distance 13, 10-by-5 is 12.
        let gate = map.point(11).unwrap();
        // Early exploration cannot bypass the escort check. The recurring
        // ED timer still fires during this wait, even after slot 2 is gone.
        let mut stalled = game.clone();
        let mut explored = Inputs {
            tunnel_explored: true,
            ..input
        };
        assert!(until(&mut stalled, 4167, explored)?.attack.is_some());
        assert_eq!(stalled.outcome(), None);
        // An escort already on layer 1 can also satisfy the distance check.
        explored.escorts[0] = Some(Location {
            layer: Layer::Tunnel,
            ..gate
        });
        let next_poll = 792 + 109 * 31;
        assert_eq!(until(&mut stalled, next_poll, explored)?.clear, Some(5));
        until(&mut stalled, next_poll + 21 + 201, explored)?;
        assert_eq!(stalled.outcome(), Some(true));
        input.escorts[3] = Some(Location {
            x: gate.x + 10,
            y: gate.y + 6,
            ..gate
        });
        assert_eq!(until(&mut game, 792, input)?.clear, None);
        input.escorts[3] = Some(Location {
            x: gate.x + 10,
            y: gate.y + 5,
            ..gate
        });
        assert_eq!(until(&mut game, 823, input)?.clear, Some(5));
        until(&mut game, 844, input)?;
        input.tunnel_explored = true;
        until(&mut game, 895, input)?;
        let mut late = game.clone();
        late.lost(true, Counts::default())?;
        until(&mut late, 1096, input)?;
        assert_eq!(late.outcome(), Some(false));
        assert_eq!(late.campaign_message(), Some((4, 2)));
        let last = until(&mut game, 1096, input)?;
        assert_eq!((last.map_clicks, last.view_mouse), (Some(true), Some(true)));
        assert_eq!(game.outcome(), Some(true));
        assert_eq!(game.campaign_message(), Some((4, 1)));
        assert!(game.finish(u32::MAX).is_err());
        assert_eq!(game.finish(1099)?, [3, 1099, 0, 0]);
        assert!(game.finish(1099).is_err());
        Ok(())
    }
}
