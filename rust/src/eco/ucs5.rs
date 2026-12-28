//! LS_UCS_M05. Run one state tick before combat, then report losses.
//! Requests assume successful creation. The caller verifies actual units,
//! route execution and terrain. No campaign state is changed.
pub use super::ucs3::Counts;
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
const HUMAN: i32 = PLAYER + 1;
const LC: i32 = PLAYER + 3;
const REBEL: i32 = PLAYER + 5;
const NEUTRAL: i32 = PLAYER + 8;
const GATE: i32 = 0x1800;
const FIRST: i32 = 0x1000;

#[derive(Clone, Copy, Default, Debug, PartialEq, Eq)]
pub struct Inputs {
    pub human: Counts,
    pub rebel_buildings: u32,
    pub lc_buildings: u32,
    /// Point 0 is registered underground, but IsPointLocated uses layer 0.
    pub surface_gate_explored: bool,
    /// Slot 5's explored cells for points 4 through 14, inclusive.
    pub rebel_explored: [bool; 11],
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Order {
    Enter(Location),
    Move(Location),
    /// BeginRecord, HoldPosition, Move, Move, EndRecord, ExecuteRecord.
    HoldThenMove([Location; 2]),
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub enum Event {
    Funding { slot: u8, amount: u32 },
    Ai { slot: u8, enabled: bool },
    Features { slot: u8, mask: u32, enabled: bool },
    Neutral(u8, u8),
    Enemy(u8, u8),
    Deploy(Spawn, Option<Order>),
    Reveal { at: Location, radius: u16 },
    ClearRebels,
    Wind([i32; 5]),
    ViewMouse(bool),
    MapClicks(bool),
    Camera { at: Location, steps: u32 },
}

pub type Events = Vec<Event>;

#[derive(Clone)]
pub struct MissionRun<'s> {
    instance: Instance<'s>,
    host: Host<'s>,
}

#[derive(Clone, Copy, Default)]
enum Recording {
    #[default]
    Idle,
    Begin,
    Hold,
    Via(Location),
    Route([Location; 2]),
    End([Location; 2]),
}

#[derive(Clone)]
struct Host<'s> {
    script: &'s Script,
    mission: &'s Mission,
    tick: u32,
    timers: [u32; 4],
    inputs: Inputs,
    events: Events,
    goals: [u8; 2],
    enabled: [bool; 2],
    unit: i32,
    recording: Recording,
    outcome: Option<bool>,
    message: Option<(i32, i32)>,
    closed: bool,
}

fn number(value: u32) -> io::Result<i32> {
    i32::try_from(value).map_err(|_| invalid("UCS5 count or time exceeds signed word"))
}
fn slot(player: i32) -> u8 {
    (player - PLAYER) as u8
}

impl Host<'_> {
    fn at(&self, x: i32, y: i32, z: i32) -> io::Result<Location> {
        if !(0..i32::from(self.mission.width())).contains(&x)
            || !(0..i32::from(self.mission.height())).contains(&y)
            || !matches!(z, 0 | 1)
        {
            return Err(invalid("UCS5 location out of bounds"));
        }
        Ok(Location {
            x: x as u16,
            y: y as u16,
            layer: if z == 0 {
                Layer::Surface
            } else {
                Layer::Tunnel
            },
        })
    }
    fn point(&self, n: i32) -> io::Result<Location> {
        self.mission
            .point(n as u32)
            .filter(|p| p.layer == if n < 2 { Layer::Tunnel } else { Layer::Surface })
            .ok_or_else(|| invalid("invalid UCS5 point"))
    }
    fn ordered(&mut self, order: Order) -> io::Result<()> {
        let Some(Event::Deploy(_, dst @ None)) = self.events.last_mut() else {
            return Err(invalid("missing or duplicate UCS5 deployment order"));
        };
        *dst = Some(order);
        Ok(())
    }
    fn command(&mut self, native: u32, args: &[i32]) -> io::Result<()> {
        use Recording::*;
        if args.first() != Some(&self.unit) || self.unit < FIRST {
            return Err(invalid("unexpected UCS5 order recipient"));
        }
        self.recording = match (self.recording, native, args) {
            (Idle, 1198, [_, GATE]) => {
                self.ordered(Order::Enter(self.point(0)?))?;
                Idle
            }
            (Idle, 1223, [_]) => Begin,
            (Begin, 1208, [_]) => Hold,
            (Hold, 1212, [_, x, y, 0]) => Via(self.at(*x, *y, 0)?),
            (Via(p), 1212, [_, x, y, 0]) => Route([p, self.at(*x, *y, 0)?]),
            (Route(path), 1222, [_]) => End(path),
            (End(path), 1218, [_]) => {
                self.ordered(Order::HoldThenMove(path))?;
                Idle
            }
            (Idle, 1212, [_, x, y, 0]) => {
                self.ordered(Order::Move(self.at(*x, *y, 0)?))?;
                Idle
            }
            _ => return Err(invalid("invalid UCS5 recorded command")),
        };
        Ok(())
    }
}

impl Natives for Host<'_> {
    fn call(&mut self, n: u32, a: &[i32], _: &mut [i32]) -> io::Result<i32> {
        if self.events.len() >= 256 {
            return Err(invalid("too many UCS5 requests"));
        }
        match (n, a) {
            (1110, [OWNER, s @ (1 | 2 | 3 | 5 | 8)]) => return Ok(PLAYER + s),
            (1111, [OWNER]) => return number(self.tick),
            (1113, [OWNER, i @ 0..=3, next]) if *next == 0 || *next > number(self.tick)? => {
                self.timers[*i as usize] = *next as u32
            }
            (1108, [OWNER, i @ 0..=1, state @ 0..=2]) => self.goals[*i as usize] = *state as u8,
            (1109, [OWNER, i @ 0..=1, on @ 0..=1]) => self.enabled[*i as usize] = *on != 0,
            (1112, [OWNER, result @ 0..=1]) if self.outcome.is_none() => {
                self.outcome = Some(*result == 1)
            }
            (1114, [5, result @ 1..=2]) if self.message.is_none() => {
                self.message = Some((5, *result))
            }
            (1080 | 1081, [OWNER, index @ 0..=19]) => {
                let p = self.point(*index)?;
                return Ok(if n == 1080 { p.y } else { p.x }.into());
            }
            (1089, [OWNER]) => return Ok(self.mission.height().into()),
            (1091, [OWNER]) => return Ok(self.mission.width().into()),
            (532 | 533, [HUMAN]) => {
                let p = self
                    .mission
                    .starts()
                    .iter()
                    .find(|p| p.slot == 1)
                    .ok_or_else(|| invalid("missing UCS5 start"))?;
                return Ok(if n == 532 { p.y } else { p.x }.into());
            }
            (512, [p @ (HUMAN | REBEL)]) => return Ok(1 << slot(*p)),
            (524, [HUMAN]) => return Ok(42),
            (539, [HUMAN]) => return number(self.inputs.human.buildings),
            (542, [HUMAN]) => return number(self.inputs.human.vehicles),
            (539, [REBEL]) => return number(self.inputs.rebel_buildings),
            (539, [LC]) => return number(self.inputs.lc_buildings),
            (531, [HUMAN, x, y, 0]) if self.at(*x, *y, 1)? == self.point(0)? => {
                return Ok(self.inputs.surface_gate_explored.into());
            }
            (531, [REBEL, x, y, 0]) => {
                let at = self.at(*x, *y, 0)?;
                for i in 4..=14 {
                    if self.point(i)? == at {
                        return Ok(self.inputs.rebel_explored[(i - 4) as usize].into());
                    }
                }
                return Err(invalid("unexpected UCS5 exploration query"));
            }
            (557, [p @ (HUMAN | LC | REBEL), amount @ 0..=i32::MAX]) => {
                self.events.push(Event::Funding {
                    slot: slot(*p),
                    amount: *amount as u32,
                })
            }
            (536, [p @ (LC | REBEL | NEUTRAL), on @ 0..=1]) => self.events.push(Event::Ai {
                slot: slot(*p),
                enabled: *on != 0,
            }),
            (535, [p @ (HUMAN | LC | REBEL), mask, on @ 0..=1]) => {
                self.events.push(Event::Features {
                    slot: slot(*p),
                    mask: *mask as u32,
                    enabled: *on != 0,
                })
            }
            (554, [p @ (HUMAN | LC | REBEL), NEUTRAL]) => {
                self.events.push(Event::Neutral(slot(*p), 8))
            }
            (554, [NEUTRAL, p @ (HUMAN | LC | REBEL)]) => {
                self.events.push(Event::Neutral(8, slot(*p)))
            }
            (555, [p @ (REBEL | LC), q @ (REBEL | LC)]) if p != q => {
                self.events.push(Event::Enemy(slot(*p), slot(*q)))
            }
            (1102, [OWNER, 0, 1000, 0, 9, 0]) => self.events.push(Event::Wind([0, 1000, 0, 9, 0])),
            (1096, [OWNER, 2, x, y, 0, r @ (15 | 20 | 30 | 40), 7]) => {
                self.events.push(Event::Reveal {
                    at: self.at(*x, *y, 0)?,
                    radius: *r as u16,
                })
            }
            (1099, [OWNER, 32, x, y, 0, 200])
                if *x == i32::from(self.mission.width() / 2)
                    && *y == i32::from(self.mission.height() / 2) =>
            {
                self.events.push(Event::ClearRebels)
            }
            (1093, [OWNER, x, y, 1])
                if self.tick == 1 && self.at(*x, *y, 1)? == self.point(0)? =>
            {
                return Ok(GATE);
            }
            (462, [HUMAN | LC | REBEL, ..])
                if matches!(self.recording, Recording::Idle) && self.unit < FIRST + 46 =>
            {
                let spawn = startup::decode_spawn(self.script, self.mission, a)?;
                self.events.push(Event::Deploy(spawn, None));
                self.unit += 1;
                return Ok(self.unit);
            }
            (1198 | 1208 | 1212 | 1218 | 1222 | 1223, _) => self.command(n, a)?,
            (411, [on @ 0..=1]) => self.events.push(Event::ViewMouse(*on == 1)),
            (412, [on @ 0..=1]) => self.events.push(Event::MapClicks(*on == 1)),
            (526, [HUMAN, x, y, 20, 0, 10, z, steps @ 1..=500, 1]) => {
                self.events.push(Event::Camera {
                    at: self.at(*x, *y, *z)?,
                    steps: *steps as u32,
                })
            }
            (527, [HUMAN, x, y, 20, 0 | 128, 10, z]) => self.events.push(Event::Camera {
                at: self.at(*x, *y, *z)?,
                steps: 0,
            }),
            // Static setup and presentation. None of these results feeds
            // a later script query.
            (
                473 | 479 | 480 | 483 | 484 | 486 | 488 | 489 | 505..=508 | 560 | 561 | 1072 | 1084,
                _,
            ) if self.tick <= 3 => {}
            (410 | 938 | 1070 | 1243 | 1244, _) => {}
            _ => {
                return Err(invalid(format!(
                    "unsupported UCS5 native {n} at tick {}",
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
            || [0, 1, 2, 3, 11, 12, 13]
                .into_iter()
                .any(|i| script.events()[i] == 0)
        {
            return Err(invalid("expected UCS mission 5 script"));
        }
        let host = Host {
            script,
            mission,
            tick: 0,
            timers: [0; 4],
            inputs: Inputs::default(),
            events: Vec::new(),
            goals: [0; 2],
            enabled: [false; 2],
            unit: FIRST - 1,
            recording: Recording::Idle,
            outcome: None,
            message: None,
            closed: false,
        };
        for i in 0..20 {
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
    pub fn goals(&self) -> [u8; 2] {
        self.host.goals
    }
    pub fn enabled(&self) -> [bool; 2] {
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

    pub fn step(&mut self, inputs: Inputs) -> io::Result<Events> {
        if self.outcome().is_some() {
            return Ok(vec![]);
        }
        for n in [
            inputs.human.vehicles,
            inputs.human.buildings,
            inputs.rebel_buildings,
            inputs.lc_buildings,
        ] {
            number(n)?;
        }
        let mut next = self.clone();
        let h = &mut next.host;
        h.tick = h
            .tick
            .checked_add(1)
            .ok_or_else(|| invalid("UCS5 timer overflow"))?;
        h.inputs = inputs;
        next.instance.tick(h)?;
        next.instance
            .mission_timers(h, h.tick.into(), |h| &h.timers)?;
        if !matches!(h.recording, Recording::Idle) {
            return Err(invalid("unfinished UCS5 command sequence"));
        }
        let events = std::mem::take(&mut h.events);
        *self = next;
        Ok(events)
    }

    pub fn lost(&mut self, building: bool, human: Counts) -> io::Result<()> {
        if self.outcome().is_some() {
            return Ok(());
        }
        if self.tick() == 0 {
            return Err(invalid("UCS5 loss before startup"));
        }
        number(human.buildings)?;
        number(human.vehicles)?;
        let mut next = self.clone();
        next.host.inputs.human = human;
        next.instance
            .event(if building { 12 } else { 11 }, &[FIRST], &mut next.host)?;
        if !next.host.events.is_empty() {
            return Err(invalid("unexpected UCS5 loss effect"));
        }
        *self = next;
        Ok(())
    }
    pub fn finish(&mut self) -> io::Result<()> {
        if self.outcome().is_none() || self.host.closed {
            return Err(invalid("unexpected UCS5 teardown"));
        }
        let mut next = self.clone();
        next.instance.event(13, &[], &mut next.host)?;
        if !next.host.events.is_empty() {
            return Err(invalid("unexpected UCS5 payment"));
        }
        next.host.closed = true;
        *self = next;
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::archive::Archive;
    fn deployments(events: &[Event]) -> Vec<(Location, Option<Order>)> {
        events
            .iter()
            .filter_map(|e| match e {
                Event::Deploy(s, order) => Some((s.at, *order)),
                _ => None,
            })
            .collect()
    }

    fn until(game: &mut MissionRun<'_>, t: u32, input: Inputs) -> io::Result<Events> {
        while game.tick() + 1 < t {
            assert!(game.outcome().is_none());
            game.step(input)?;
        }
        assert_eq!(game.tick() + 1, t);
        game.step(input)
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ucs5_branches() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (map, _) = data.mission("!ds_ucsmission5")?;
        let script = data.script("ls_ucs_m05")?;
        let mut g = MissionRun::new(&script, &map)?;
        let point = |n| map.point(n).unwrap();
        let mut i = Inputs {
            human: Counts {
                vehicles: 8,
                buildings: 0,
            },
            rebel_buildings: 25,
            lc_buildings: 95,
            ..Inputs::default()
        };
        assert!(g.lost(true, i.human).is_err());
        assert!(
            g.step(Inputs {
                lc_buildings: u32::MAX,
                ..i
            })
            .is_err()
        );
        assert_eq!(g.tick(), 0);
        assert!(g.finish().is_err());
        let start = g.step(i)?;
        assert_eq!(
            deployments(&start),
            [(point(1), Some(Order::Enter(point(0)))); 8]
        );
        let ai = until(&mut g, 3, i)?;
        assert!(ai.contains(&Event::Enemy(3, 5)) && ai.contains(&Event::Enemy(5, 3)));
        let mut stalled = g.clone();
        until(&mut stalled, 404, i)?;
        i.surface_gate_explored = true;
        i.rebel_explored.fill(true);
        assert!(
            until(&mut stalled, 425, i)?
                .iter()
                .any(|e| matches!(e, Event::Deploy(..)))
        );
        let rebels = until(&mut g, 404, i)?;
        let route = Order::HoldThenMove([point(2), point(4)]);
        assert_eq!(deployments(&rebels), [(point(3), Some(route)); 12]);
        assert!(until(&mut g, 894, i)?.contains(&Event::Ai {
            slot: 3,
            enabled: true
        }));
        until(&mut g, 1000, i)?;
        // Before control is given to the player any loss advances the film.
        g.lost(false, Counts::default())?;
        let builder = until(&mut g, 1766, i)?;
        assert!(
            builder
                .iter()
                .any(|e| matches!(e,Event::Deploy(s,None) if s.hull=="UCSUBU1"))
        );
        assert_eq!(g.timers(), [2766, 19766, 4766, 0]);
        assert_eq!(g.enabled(), [true, false]);
        let mut defeat = g.clone();
        defeat.lost(true, Counts::default())?;
        until(&mut defeat, 1768, i)?;
        assert_eq!(defeat.outcome(), Some(false));
        assert_eq!(defeat.campaign_message(), Some((5, 2)));
        defeat.finish()?;
        let mut timeout = g.clone();
        until(&mut timeout, 19765, i)?;
        // The deadline overrides a pending defeat, but a loss after the
        // timer fires selects defeat instead of the LC wave.
        let mut pending = timeout.clone();
        pending.lost(false, Counts::default())?;
        let mut late = timeout.clone();
        late.step(i)?;
        late.lost(false, Counts::default())?;
        until(&mut late, 19847, i)?;
        assert_eq!(late.outcome(), Some(false));
        let wave = until(&mut timeout, 19847, i)?;
        assert_eq!(until(&mut pending, 19847, i)?, wave);
        assert_eq!(
            deployments(&wave),
            [(point(15), Some(Order::Move(point(16)))); 20]
        );
        assert!(until(&mut timeout, 21128, i)?.contains(&Event::ClearRebels));
        i.rebel_buildings = 0;
        until(&mut g, 1800, i)?;
        g.lost(true, i.human)?;
        until(&mut g, 1900, i)?;
        let mut interrupted = g.clone();
        interrupted.lost(true, Counts::default())?;
        assert!(!until(&mut interrupted, 1970, i)?.contains(&Event::ClearRebels));
        assert_eq!(interrupted.outcome(), Some(false));
        let clear = until(&mut g, 1970, i)?;
        assert!(clear.contains(&Event::ClearRebels));
        let arrivals = deployments(&clear);
        assert_eq!(arrivals.len(), 6);
        for (n, request) in arrivals.into_iter().enumerate() {
            let target = point(18 + (n % 2) as u32);
            assert_eq!(request, (point(17), Some(Order::Move(target))));
        }
        until(&mut g, 1991, i)?;
        assert_eq!(g.goals(), [1, 0]);
        i.lc_buildings = 0;
        until(&mut g, 2012, i)?;
        assert_eq!(g.outcome(), None);
        g.lost(false, i.human)?;
        until(&mut g, 2113, i)?;
        assert_eq!(g.goals(), [1, 1]);
        assert_eq!(g.outcome(), Some(true));
        assert_eq!(g.campaign_message(), Some((5, 1)));
        g.finish()?;
        assert!(g.finish().is_err());
        Ok(())
    }
}
