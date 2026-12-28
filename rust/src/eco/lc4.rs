//! DS LC campaign slot 3 at normal difficulty. Run one script tick before
//! combat, then call lost for each casualty. Positions, counts and exploration
//! come from the caller. The VM determines control changes and mission timing.
pub use super::lc2::Route;
use super::{
    Instance, Natives, Script,
    startup::{self, Spawn},
};
use crate::{
    mission::{Layer, Location, Mission},
    session::invalid,
};
use std::io;

const OWNER: i32 = 17;
const PLAYER: i32 = 256;
const UCS: i32 = PLAYER + 1;
const ED: i32 = PLAYER + 2;
const LC: i32 = PLAYER + 3;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Occupant {
    /// Original mission slot of the object at point 8.
    pub slot: u8,
    pub building: bool,
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Inputs {
    pub lc_units: u32,
    pub lc_buildings: u32,
    /// GetNumberOfUnits(0x200f) excludes unarmed and specialist vehicles.
    pub lc_armed: u32,
    pub ucs_cash: u32,
    pub random: u32,
    /// Building footprints at points 1,2,3 and 5,6,7. Vehicles here
    /// have the same effect as an empty tile.
    pub buildings: [bool; 6],
    /// Any object at point 8, including vehicles after demolition.
    pub hq: Option<Occupant>,
    pub hq_explored: bool,
    /// Point 11, the origin of both reinforcement waves.
    pub entry_explored: bool,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Order {
    Attack(Location),
    Move(Location),
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub enum Event {
    Funding {
        slot: u8,
        amount: u32,
    },
    Grant(u32),
    MilitaryLimit(u32),
    Route(Route),
    EnemyAi(bool),
    Ally,
    ViewMouse(bool),
    MapClicks(bool),
    Camera {
        at: Location,
        steps: u32,
    },
    Reveal {
        at: Location,
        radius: u16,
    },
    Kill {
        slot: u8,
        at: Location,
        radius: u16,
    },
    /// Simulation RNG state following a script draw.
    Random(u32),
    Deploy(Spawn, Order),
}
pub type Events = Vec<Event>;

#[derive(Clone)]
pub struct MissionRun<'s> {
    instance: Instance<'s>,
    host: Host<'s>,
}

#[derive(Clone)]
struct Host<'s> {
    script: &'s Script,
    mission: &'s Mission,
    tick: u32,
    timers: [u32; 4],
    inputs: Inputs,
    events: Events,
    goals: [u8; 3],
    enabled: [bool; 3],
    source: Option<(Location, Location)>,
    pending: Option<Spawn>,
    handle: i32,
    outcome: Option<bool>,
    message: Option<(i32, i32)>,
    balance: Option<i32>,
    cleared: bool,
    payout: Option<[i32; 4]>,
}

fn word(v: u32) -> io::Result<i32> {
    i32::try_from(v).map_err(|_| invalid("LC4 input exceeds signed word"))
}

impl Host<'_> {
    fn at(&self, x: i32, y: i32) -> io::Result<Location> {
        if !(0..i32::from(self.mission.width())).contains(&x)
            || !(0..i32::from(self.mission.height())).contains(&y)
        {
            return Err(invalid("LC4 point outside map"));
        }
        Ok(Location {
            x: x as u16,
            y: y as u16,
            layer: Layer::Surface,
        })
    }

    fn point(&self, n: u32) -> io::Result<Location> {
        // GetPointX/Y falls back to the map centre for absent route points.
        self.mission
            .point(n)
            .or_else(|| {
                (30..=39).contains(&n).then_some(Location {
                    x: self.mission.width() / 2,
                    y: self.mission.height() / 2,
                    layer: Layer::Surface,
                })
            })
            .filter(|p| p.layer == Layer::Surface)
            .ok_or_else(|| invalid("missing LC4 point"))
    }

    fn object(&self, at: Location) -> io::Result<i32> {
        if at == self.point(8)? {
            return Ok(if self.inputs.hq.is_some() { 8 } else { 0 });
        }
        for (i, n) in [1, 2, 3, 5, 6, 7].into_iter().enumerate() {
            if at == self.point(n)? {
                return Ok(if self.inputs.buildings[i] {
                    n as i32
                } else {
                    0
                });
            }
        }
        Err(invalid("unexpected LC4 object lookup"))
    }
}

impl Natives for Host<'_> {
    fn call(&mut self, n: u32, a: &[i32], _: &mut [i32]) -> io::Result<i32> {
        if self.events.len() >= 128 {
            return Err(invalid("too many LC4 requests"));
        }
        match (n, a) {
            (404, []) => return Ok(1),
            (1110, [OWNER, s @ 1..=3]) => return Ok(PLAYER + s),
            (512, [p @ (LC | ED | UCS)]) => return Ok(1 << (p - PLAYER)),
            (1111, [OWNER]) => return word(self.tick),
            (1113, [OWNER, index @ 0..=1, next]) if *next == 0 || *next > word(self.tick)? => {
                self.timers[*index as usize] = *next as u32
            }
            (5, [2]) => {
                let r = self
                    .inputs
                    .random
                    .wrapping_mul(214013)
                    .wrapping_add(2531011);
                self.inputs.random = r;
                self.events.push(Event::Random(r));
                return Ok(((r >> 16) & 1) as i32);
            }
            (1072, [OWNER, 0..=2, key]) => {
                startup::text(self.script, *key)?;
            }
            (1108, [OWNER, i @ 0..=2, state @ 1..=2]) => self.goals[*i as usize] = *state as u8,
            (1109, [OWNER, i @ 0..=2, on @ 0..=1]) => self.enabled[*i as usize] = *on != 0,
            // The installed loss branch really sends (2,2) from slot 3.
            (1114, [3, 1] | [2, 2]) if self.message.is_none() => self.message = Some((a[0], a[1])),
            (1112, [OWNER, 0]) | (1088, [OWNER, 1]) if self.outcome.is_none() => {
                self.outcome = Some(n == 1088)
            }
            (542, [LC]) => return word(self.inputs.lc_units),
            (539, [LC]) => return word(self.inputs.lc_buildings),
            (541, [LC, 0x200f]) => return word(self.inputs.lc_armed),
            (556, [UCS]) => return word(self.inputs.ucs_cash),
            (557, [p @ (LC | UCS), cash @ 0..=i32::MAX])
                if self.tick == 1 && self.balance.is_none() =>
            {
                self.events.push(Event::Funding {
                    slot: (p - PLAYER) as u8,
                    amount: *cash as u32,
                })
            }
            (558, [UCS, amount @ 1..=i32::MAX]) => self.events.push(Event::Grant(*amount as u32)),
            (518, [LC, limit @ 1..=i32::MAX]) => {
                self.events.push(Event::MilitaryLimit(*limit as u32))
            }
            (556, [LC]) => return self.balance.ok_or_else(|| invalid("missing LC4 balance")),
            (557, [LC, 0]) if self.balance.is_some() => self.cleared = true,
            (403, [0, 3, cash, 0, 0])
                if self.balance == Some(*cash) && self.cleared && self.payout.is_none() =>
            {
                self.payout = Some([3, *cash, 0, 0])
            }
            (532 | 533, [p @ (LC | ED)]) => {
                let start = self
                    .mission
                    .starts()
                    .iter()
                    .find(|s| i32::from(s.slot) == p - PLAYER)
                    .ok_or_else(|| invalid("missing LC4 start"))?;
                return Ok(if n == 532 { start.y } else { start.x }.into());
            }
            (1080 | 1081, [OWNER, id @ (0..=11 | 20..=39)]) => {
                let point = self.point(*id as u32)?;
                return Ok(if n == 1080 { point.y } else { point.x }.into());
            }
            (1089, [OWNER]) => return Ok(self.mission.height().into()),
            (1091, [OWNER]) => return Ok(self.mission.width().into()),
            (531, [LC, x, y, 0]) => {
                let at = self.at(*x, *y)?;
                if at == self.point(8)? {
                    return Ok(self.inputs.hq_explored.into());
                }
                if at == self.point(11)? {
                    return Ok(self.inputs.entry_explored.into());
                }
                return Err(invalid("unexpected LC4 exploration query"));
            }
            (1093, [OWNER, x, y, 0]) => return self.object(self.at(*x, *y)?),
            (123, [1..=3 | 5..=7]) => return Ok(1),
            (123, [8]) => return Ok(self.inputs.hq.is_some_and(|o| o.building).into()),
            (125, [8]) => {
                return self
                    .inputs
                    .hq
                    .map(|o| 1 << o.slot)
                    .ok_or_else(|| invalid("missing LC4 occupant"));
            }
            (1094, [OWNER, x, y]) if self.tick == 3 => {
                let at = self.at(*x, *y)?;
                for i in 20..=39 {
                    if at == self.point(i)? {
                        return Ok(if self.mission.point(i).is_some() {
                            i as i32
                        } else {
                            0
                        });
                    }
                }
                return Err(invalid("unexpected LC4 route"));
            }
            (1201 | 1199, [0, 0]) if self.tick == 3 => {}
            (1201, [id @ 20..=29, src @ 20..=29]) if self.tick == 3 => {
                let pair = (self.point(*id as u32)?, self.point(*src as u32)?);
                if self.source.is_some_and(|old| old != pair) {
                    return Err(invalid("conflicting LC4 route"));
                }
                self.source = Some(pair);
            }
            (1199, [id @ 20..=29, dst @ 20..=29]) if self.tick == 3 => {
                let (carrier, source) = self
                    .source
                    .take()
                    .ok_or_else(|| invalid("missing LC4 source"))?;
                if carrier != self.point(*id as u32)? {
                    return Err(invalid("wrong LC4 carrier"));
                }
                self.events.push(Event::Route(Route {
                    carrier,
                    source,
                    destination: self.point(*dst as u32)?,
                }));
            }

            (462, [UCS, _, _, 0, ..]) if self.pending.is_none() => {
                self.pending = Some(startup::decode_spawn(self.script, self.mission, a)?);
                self.handle = self
                    .handle
                    .checked_add(1)
                    .ok_or_else(|| invalid("LC4 handle overflow"))?;
                return Ok(self.handle);
            }
            (1210 | 1212, [id, x, y, 0]) if *id == self.handle => {
                let spawn = self
                    .pending
                    .take()
                    .ok_or_else(|| invalid("missing LC4 aircraft or tank"))?;
                let at = self.at(*x, *y)?;
                let order = if n == 1210 {
                    Order::Attack(at)
                } else {
                    Order::Move(at)
                };
                self.events.push(Event::Deploy(spawn, order));
            }
            (1096, [OWNER, 8, x, y, 0, 20, 7]) => self.events.push(Event::Reveal {
                at: self.at(*x, *y)?,
                radius: 20,
            }),
            (1099, [OWNER, mask @ (2 | 4 | 8), x, y, 0, r @ (10 | 12 | 20 | 200)]) => {
                self.events.push(Event::Kill {
                    slot: mask.trailing_zeros() as u8,
                    at: self.at(*x, *y)?,
                    radius: *r as u16,
                })
            }
            (536, [UCS, on @ 0..=1]) => self.events.push(Event::EnemyAi(*on == 1)),
            (553, [LC, UCS]) => self.events.push(Event::Ally),
            (411, [on @ 0..=1]) => self.events.push(Event::ViewMouse(*on == 1)),
            (412, [on @ 0..=1]) => self.events.push(Event::MapClicks(*on == 1)),
            (526, [LC, x, y, 20, 0 | 128, 10 | 20, 0, steps @ 1..=100, 0 | 1]) => {
                self.events.push(Event::Camera {
                    at: self.at(*x, *y)?,
                    steps: *steps as u32,
                })
            }
            (527, [LC, x, y, 10 | 20, 64 | 128, 10 | 30, 0]) => self.events.push(Event::Camera {
                at: self.at(*x, *y)?,
                steps: 0,
            }),
            (524, [LC]) => return Ok(42), // Name token for briefing text.
            // AI setup, permissions, film, presentation and VM references.
            (480 | 481 | 483 | 484 | 486 | 488 | 489 | 505..=508 | 535 | 560 | 561 | 1084, _)
                if self.tick <= 3 => {}
            (410 | 938 | 1070 | 1243 | 1244, _) => {}
            _ => {
                return Err(invalid(format!(
                    "unsupported LC4 native {n} at tick {}",
                    self.tick
                )));
            }
        }
        Ok(0)
    }
}

impl<'s> MissionRun<'s> {
    pub fn new(script: &'s Script, mission: &'s Mission) -> io::Result<Self> {
        if script.states().len() != 14
            || script.events().len() != 22
            || script
                .events()
                .iter()
                .enumerate()
                .any(|(i, &pc)| (pc != 0) != matches!(i, 0 | 1 | 11..=13))
        {
            return Err(invalid("expected LC mission 4 script"));
        }
        let host = Host {
            script,
            mission,
            tick: 0,
            timers: [0; 4],
            inputs: Inputs::default(),
            events: Vec::new(),
            goals: [0; 3],
            enabled: [false; 3],
            source: None,
            pending: None,
            handle: 0x1000,
            outcome: None,
            message: None,
            balance: None,
            cleared: false,
            payout: None,
        };
        for i in (0..=11).chain(20..=29) {
            host.point(i)?;
        }
        Ok(Self {
            instance: Instance::new(script, OWNER)?,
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
    pub fn result_tick(&self) -> Option<u32> {
        self.outcome().map(|_| self.tick())
    }
    pub fn campaign_message(&self) -> Option<(i32, i32)> {
        self.host.message
    }

    pub fn step(&mut self, inputs: Inputs) -> io::Result<Events> {
        if self.outcome().is_some() {
            return Ok(Vec::new());
        }
        for v in [
            inputs.lc_units,
            inputs.lc_buildings,
            inputs.ucs_cash,
            inputs.lc_armed,
        ] {
            word(v)?;
        }
        if inputs.hq.is_some_and(|o| !(1..=3).contains(&o.slot))
            || inputs.lc_armed > inputs.lc_units
        {
            return Err(invalid("invalid LC4 observation"));
        }
        let mut next = self.clone();
        let h = &mut next.host;
        h.tick = h
            .tick
            .checked_add(1)
            .ok_or_else(|| invalid("LC4 tick overflow"))?;
        h.inputs = inputs;
        next.instance.tick(h)?;
        next.instance
            .mission_timers(h, h.tick.into(), |h| &h.timers)?;
        if h.source.is_some() || h.pending.is_some() {
            return Err(invalid("unfinished LC4 order"));
        }
        let effects = std::mem::take(&mut h.events);
        *self = next;
        Ok(effects)
    }
    pub fn lost(&mut self, building: bool) -> io::Result<()> {
        if self.outcome().is_some() {
            return Ok(());
        }
        if self.tick() == 0 {
            return Err(invalid("LC4 loss before startup"));
        }
        let mut next = self.clone();
        next.instance
            .event(if building { 12 } else { 11 }, &[0x1800], &mut next.host)?;
        if !next.host.events.is_empty() {
            return Err(invalid("unexpected LC4 loss effect"));
        }
        *self = next;
        Ok(())
    }
    pub fn finish(&mut self, cash: u32) -> io::Result<[i32; 4]> {
        if self.outcome().is_none() || self.host.balance.is_some() {
            return Err(invalid("unexpected LC4 teardown"));
        }
        let mut next = self.clone();
        next.host.balance = Some(word(cash)?);
        next.instance.event(13, &[], &mut next.host)?;
        let payout = next
            .host
            .payout
            .ok_or_else(|| invalid("missing LC4 payout"))?;
        *self = next;
        Ok(payout)
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    use crate::archive::Archive;
    fn installed() -> io::Result<(Mission, Script)> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let archive = Archive::open(std::path::Path::new(&dir))?;
        Ok((
            archive.mission("!ds_lcmission4")?.0,
            archive.script("ds_lc_m0401")?,
        ))
    }

    fn until(g: &mut MissionRun<'_>, i: Inputs, t: u32) -> io::Result<Events> {
        assert!(t > g.tick());
        while g.tick() + 1 < t {
            g.step(i)?;
            assert_eq!(g.outcome(), None, "early result at {}", g.tick());
        }
        g.step(i)
    }

    fn deployments(events: &[Event]) -> Vec<(&Spawn, Order)> {
        events
            .iter()
            .filter_map(|event| match event {
                Event::Deploy(spawn, order) => Some((spawn, *order)),
                _ => None,
            })
            .collect()
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc4_attacks_capture_and_payout() -> io::Result<()> {
        let (map, script) = installed()?;
        let point = |n| map.point(n).unwrap();
        let mut g = MissionRun::new(&script, &map)?;
        let mut i = Inputs {
            buildings: [true; 6],
            lc_buildings: 42,
            ucs_cash: 4000,
            hq: Some(Occupant {
                slot: 1,
                building: true,
            }),
            ..Inputs::default()
        };
        assert!(g.lost(false).is_err());
        assert!(g.finish(1).is_err());
        assert!(g.step(Inputs { lc_armed: 1, ..i }).is_err());
        assert!(
            g.step(Inputs {
                hq: Some(Occupant {
                    slot: 32,
                    building: true
                }),
                ..i
            })
            .is_err()
        );
        assert_eq!(g.tick(), 0);
        let opening = g.step(i)?;
        for (slot, amount) in [(1, 4000), (3, 2000)] {
            assert!(opening.contains(&Event::Funding { slot, amount }));
        }
        assert!(opening.contains(&Event::MilitaryLimit(60000)));
        assert!(opening.contains(&Event::MapClicks(false)));
        let setup = until(&mut g, i, 3)?;
        assert!(setup.contains(&Event::EnemyAi(false)));
        for (a, b, c) in [(20, 21, 22), (23, 24, 22), (25, 26, 27), (28, 29, 27)] {
            assert!(setup.contains(&Event::Route(Route {
                carrier: point(a),
                source: point(b),
                destination: point(c)
            })));
        }
        let strike = |events: &[Event], from: u32, targets: &[u32]| {
            let deployed = deployments(events);
            assert_eq!(deployed.len(), 3 * targets.len());
            for (n, (s, order)) in deployed.iter().enumerate() {
                assert_eq!((s.player, s.at, s.shield), (1, point(from), 0));
                assert_eq!(s.hull, "UCSUA32");
                assert_eq!(s.parts[0].as_deref(), Some("UCSWAPB2"));
                assert_eq!(*order, Order::Attack(point(targets[n / 3])));
            }
        };
        let first = until(&mut g, i, 204)?;
        strike(&first, 0, &[1, 2, 3]);
        assert!(first.contains(&Event::MapClicks(true)));
        assert_eq!(g.enabled(), [true, false, false]);
        i.buildings[..2].fill(false);
        assert!(until(&mut g, i, 225)?.contains(&Event::MapClicks(false)));
        assert!(deployments(&until(&mut g, i, 288)?).is_empty());
        i.buildings[2] = false;
        strike(&until(&mut g, i, 309)?, 4, &[5, 6, 7]);
        let killed = until(&mut g, i, 360)?;
        let kills = |events: Events| {
            events
                .into_iter()
                .filter_map(|event| match event {
                    Event::Kill { slot, at, radius } => Some((slot, at.x, at.y, radius)),
                    _ => None,
                })
                .collect::<Vec<_>>()
        };
        assert_eq!(kills(killed), [(2, 96, 128, 200), (1, 54, 57, 20)]);
        assert!(kills(until(&mut g, i, 391)?).is_empty());
        i.buildings[3..5].fill(false);
        until(&mut g, i, 484)?;
        i.buildings[5] = false;
        until(&mut g, i, 515)?;
        let begin = until(&mut g, i, 536)?;
        assert!(begin.contains(&Event::MapClicks(true)));
        assert!(begin.contains(&Event::EnemyAi(true)));
        assert_eq!(kills(begin), [(3, 154, 130, 12), (1, 154, 130, 20)]);
        assert_eq!(g.goals(), [1, 0, 0]);
        assert_eq!(g.enabled(), [true, true, false]);
        assert_eq!(g.timers(), [11536, 7536, 0, 0]);
        i.lc_buildings = 2;
        g.lost(true)?;
        until(&mut g, i, 738)?;
        i.hq_explored = true;
        assert!(until(&mut g, i, 839)?.contains(&Event::MapClicks(false)));
        assert!(until(&mut g, i, 890)?.contains(&Event::MapClicks(true)));
        assert_eq!(g.enabled(), [true; 3]);
        i.ucs_cash = 1000;
        assert!(!until(&mut g, i, 991)?.contains(&Event::Grant(4000)));
        i.ucs_cash = 999;
        assert!(until(&mut g, i, 1092)?.contains(&Event::Grant(4000)));
        i.ucs_cash += 4000;
        until(&mut g, i, 1294)?;
        i.hq = Some(Occupant {
            slot: 3,
            building: true,
        });
        let captured = until(&mut g, i, 1395)?;
        assert!(captured.contains(&Event::EnemyAi(false)));
        assert!(captured.contains(&Event::Ally));
        assert_eq!(g.timers(), [0; 4]);
        assert_eq!(g.goals(), [1, 0, 1]);
        strike(&captured, 9, &[8, 8]);
        let watch = until(&mut g, i, 1416)?;
        assert!(watch.contains(&Event::Reveal {
            at: point(8),
            radius: 20
        }));
        assert!(watch.contains(&Event::MapClicks(false)));
        // Even a vehicle on point 8 blocks the final camera transition.
        i.hq = Some(Occupant {
            slot: 3,
            building: false,
        });
        g.lost(true)?;
        until(&mut g, i, 1626)?;
        i.hq = None;
        until(&mut g, i, 1647)?;
        assert_eq!(
            kills(until(&mut g, i, 1698)?),
            [(1, 96, 128, 200), (3, 48, 194, 10)]
        );
        assert!(until(&mut g, i, 1749)?.contains(&Event::MapClicks(true)));
        assert_eq!(g.goals(), [1; 3]);
        assert_eq!(g.campaign_message(), Some((3, 1)));
        assert_eq!(g.outcome(), Some(true));
        assert!(g.finish(u32::MAX).is_err());
        assert_eq!(g.finish(1234)?, [3, 1234, 0, 0]);
        assert!(g.finish(1).is_err());
        Ok(())
    }
    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc4_casualties_and_campaign_loss_alias() -> io::Result<()> {
        let (map, script) = installed()?;
        let mut g = MissionRun::new(&script, &map)?;
        let mut i = Inputs {
            hq: Some(Occupant {
                slot: 1,
                building: true,
            }),
            ..Inputs::default()
        };
        g.step(i)?;
        // The second KillArea sequence resets the opening loss flag.
        g.lost(true)?;
        until(&mut g, i, 297)?;
        let mut idle = g.clone();
        until(&mut idle, i, 700)?;
        assert_eq!(idle.goals(), [1, 0, 0]);
        let mut wiped = g.clone();
        wiped.lost(false)?;
        until(&mut wiped, i, 398)?;
        assert_eq!(wiped.goals(), [1, 2, 0]);
        until(&mut wiped, i, 449)?;
        assert_eq!(wiped.outcome(), Some(false));
        assert_eq!(wiped.campaign_message(), Some((2, 2)));
        assert_eq!(wiped.finish(19)?, [3, 19, 0, 0]);

        // The exploration test precedes the wipe check. A pending loss
        // survives the discovery sequence and is checked on its first poll.
        i.hq_explored = true;
        g.lost(true)?;
        until(&mut g, i, 449)?;
        assert_eq!(g.enabled(), [true; 3]);
        let mut missing = g.clone();
        let mut held = g.clone();
        until(&mut g, i, 550)?;
        assert_eq!(g.goals(), [1, 2, 2]);
        until(&mut g, i, 601)?;
        assert_eq!(g.outcome(), Some(false));

        i.hq = None;
        until(&mut missing, i, 550)?;
        assert_eq!(missing.goals(), [1, 0, 2]);
        until(&mut missing, i, 601)?;
        assert_eq!(missing.campaign_message(), Some((2, 2)));
        assert_eq!(missing.outcome(), Some(false));

        i.lc_buildings = 1;
        i.hq = Some(Occupant {
            slot: 1,
            building: true,
        });
        until(&mut held, i, 550)?;
        i.hq = None;
        until(&mut held, i, 651)?;
        assert_eq!(held.goals(), [1, 0, 0]);
        held.lost(false)?;
        until(&mut held, i, 752)?;
        assert_eq!(held.goals(), [1, 0, 2]);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc4_timer_waves_and_double_draw() -> io::Result<()> {
        let (map, script) = installed()?;
        let p = |n| map.point(n).unwrap();
        let mut g = MissionRun::new(&script, &map)?;
        let mut i = Inputs {
            lc_units: 70,
            lc_armed: 12,
            ..Inputs::default()
        };
        until(&mut g, i, 7296)?;
        assert_eq!(g.timers(), [11297, 7297, 0, 0]);
        let mut hidden = g.clone();
        let draw = |state: u32| state.wrapping_mul(214013).wrapping_add(2531011);
        // Skipping an unseen ground wave still advances the shared RNG.
        assert_eq!(hidden.step(i)?, [Event::Random(draw(0))]);
        assert_eq!(hidden.timers(), [11297, 15297, 0, 0]);
        i.entry_explored = true;
        let mut cap = g.clone();
        let mut tiny = g.clone();
        let short = tiny.step(Inputs { lc_armed: 3, ..i })?;
        assert_eq!(short, [Event::Random(draw(0))]);
        assert_eq!(
            deployments(&cap.step(Inputs { lc_armed: 70, ..i })?).len(),
            42
        );
        i.random = 1;
        let ground = g.step(i)?;
        let tanks = deployments(&ground);
        assert_eq!(tanks.len(), 9);
        for (index, (s, order)) in tanks.iter().enumerate() {
            let (gun, extra, shield) = match index % 3 {
                0 => ("UCSWBHP3", Some("UCSWSSP1"), 1),
                1 => ("UCSWBHP3", Some("UCSBANNER"), 1),
                _ => ("UCSWBHC2", None, 2),
            };
            assert_eq!(
                (s.hull.as_str(), s.at, s.shield),
                ("UCSUHL3", p(11), shield)
            );
            assert_eq!(s.parts[0].as_deref(), Some(gun));
            assert_eq!(s.parts[2].as_deref(), extra);
            assert_eq!(*order, Order::Move(p(1)));
        }
        i.random = 0;
        let air = until(&mut g, i, 11297)?;
        let aircraft = deployments(&air);
        assert_eq!(aircraft.len(), 3);
        for (s, order) in aircraft {
            assert_eq!((s.hull.as_str(), s.at, s.shield), ("UCSUA32", p(11), 1));
            assert_eq!(s.parts[0].as_deref(), Some("UCSWAPB2"));
            assert_eq!(order, Order::Move(p(5)));
        }
        until(&mut g, i, 55296)?;
        assert_eq!(g.timers(), [55297, 55297, 0, 0]);
        let both = g.step(i)?;
        assert_eq!(both[0], Event::Random(draw(0)));
        assert_eq!(both[4], Event::Random(draw(draw(0))));
        assert_eq!(deployments(&both).len(), 12);
        assert_eq!(g.timers(), [66297, 63297, 0, 0]);
        Ok(())
    }
}
