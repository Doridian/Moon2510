//! LS_UCS_M06 at normal difficulty. Tick the mission before combat, then
//! report losses with the remaining truck positions in script-slot order.
//! Deployments describe requested positions before the occupancy search.
//! Victory means the script has offered the end button (native 1088).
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
const ED: i32 = PLAYER + 2;
const LC: i32 = PLAYER + 3;
const CONVOY: i32 = PLAYER + 5;
const FIRST: i32 = 0x1000;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Inputs {
    pub human: Counts,
    pub ed_buildings: u32,
    pub lc_buildings: u32,
    /// Slot 1's surface exploration at points 10 through 49.
    pub human_explored: [bool; 40],
    /// Slot 3's surface exploration ten cells east of point 7.
    pub lc_explored: bool,
    /// Script slots 1 through 5 in order. Preserve holes after casualties.
    pub trucks: [Option<Location>; 5],
}

impl Default for Inputs {
    fn default() -> Self {
        Self {
            human: Counts::default(),
            ed_buildings: 0,
            lc_buildings: 0,
            human_explored: [false; 40],
            lc_explored: false,
            trucks: [None; 5],
        }
    }
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub enum Event {
    Funding {
        slot: u8,
        amount: u32,
    },
    Ai {
        slot: u8,
        enabled: bool,
    },
    Features {
        slot: u8,
        mask: u32,
        enabled: bool,
    },
    Ally(u8, u8),
    Neutral(u8, u8),
    Enemy(u8, u8),
    Deploy(Spawn, Option<Location>),
    /// Original one-based script slot of a surviving truck given to slot 1.
    Transfer {
        truck: u8,
    },
    Reveal {
        at: Location,
        radius: u16,
    },
    ViewMouse(bool),
    MapClicks(bool),
    Camera {
        at: Location,
        steps: u32,
    },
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
    goals: [u8; 6],
    enabled: [bool; 6],
    unit: i32,
    convoy: [i32; 5],
    human: [i32; 5],
    outcome: Option<bool>,
    message: Option<(i32, i32)>,
    cash: Option<i32>,
    payout: Option<u32>,
}

fn number(value: u32) -> io::Result<i32> {
    i32::try_from(value).map_err(|_| invalid("UCS6 count or time exceeds signed word"))
}
fn slot(player: i32) -> u8 {
    (player - PLAYER) as u8
}

// src/scriptunit.cpp about_distance, used by native 0.
fn distance(a: Location, b: Location) -> i32 {
    let dx = i32::from(a.x.abs_diff(b.x));
    let dy = i32::from(a.y.abs_diff(b.y));
    dx.max(dy) + dx.min(dy) / 2
}

impl Host<'_> {
    fn at(&self, x: i32, y: i32) -> io::Result<Location> {
        if !(0..i32::from(self.mission.width())).contains(&x)
            || !(0..i32::from(self.mission.height())).contains(&y)
        {
            return Err(invalid("UCS6 location out of bounds"));
        }
        Ok(Location {
            x: x as u16,
            y: y as u16,
            layer: Layer::Surface,
        })
    }
    fn point(&self, n: i32) -> io::Result<Location> {
        self.mission
            .point(n as u32)
            .filter(|p| p.layer == Layer::Surface)
            .ok_or_else(|| invalid("invalid UCS6 point"))
    }
    fn truck(&self, handle: i32) -> io::Result<usize> {
        self.convoy
            .iter()
            .position(|&h| h != 0 && h == handle)
            .ok_or_else(|| invalid("unknown UCS6 truck handle"))
    }
    fn inputs(&mut self, inputs: Inputs) -> io::Result<()> {
        for n in [
            inputs.human.buildings,
            inputs.human.vehicles,
            inputs.ed_buildings,
            inputs.lc_buildings,
        ] {
            number(n)?;
        }
        for (index, p) in inputs.trucks.iter().enumerate() {
            if let Some(p) = p
                && (self.convoy[index] == 0 || self.at(p.x.into(), p.y.into())? != *p)
            {
                return Err(invalid("unexpected UCS6 truck location"));
            }
        }
        self.inputs = inputs;
        Ok(())
    }
}

impl Natives for Host<'_> {
    fn call(&mut self, n: u32, a: &[i32], _: &mut [i32]) -> io::Result<i32> {
        if self.events.len() >= 256 {
            return Err(invalid("too many UCS6 requests"));
        }
        match (n, a) {
            (1110, [OWNER, s @ (1 | 2 | 3 | 5)]) => return Ok(PLAYER + s),
            (1111, [OWNER]) => return number(self.tick),
            (1113, [OWNER, 1, 0]) => self.timers[1] = 0,
            (1108, [OWNER, i @ 0..=5, state @ 0..=2]) => self.goals[*i as usize] = *state as u8,
            (1109, [OWNER, i @ 0..=5, on @ 0..=1]) => self.enabled[*i as usize] = *on != 0,
            (1112, [OWNER, 0]) | (1088, [OWNER, 1]) if self.outcome.is_none() => {
                self.outcome = Some(n == 1088)
            }
            (1114, [6, result @ 1..=2]) if self.message.is_none() => {
                self.message = Some((6, *result))
            }
            (1080 | 1081, [OWNER, index @ 0..=49]) => {
                let p = self.point(*index)?;
                return Ok(if n == 1080 { p.y } else { p.x }.into());
            }
            (532 | 533, [HUMAN]) => {
                let p = self
                    .mission
                    .starts()
                    .iter()
                    .find(|p| p.slot == 1)
                    .ok_or_else(|| invalid("missing UCS6 start"))?;
                return Ok(if n == 532 { p.y } else { p.x }.into());
            }
            (404, []) => return Ok(1),
            (512, [HUMAN]) => return Ok(2),
            (524, [HUMAN]) => return Ok(42), // Briefing name token.
            (539, [HUMAN]) => return number(self.inputs.human.buildings),
            (542, [HUMAN]) => return number(self.inputs.human.vehicles),
            (539, [ED]) => return number(self.inputs.ed_buildings),
            (539, [LC]) => return number(self.inputs.lc_buildings),
            (530, [HUMAN, x, y]) => {
                let at = self.at(*x, *y)?;
                for i in 10..=49 {
                    if self.point(i)? == at {
                        return Ok(self.inputs.human_explored[(i - 10) as usize].into());
                    }
                }
                return Err(invalid("unexpected UCS6 exploration query"));
            }
            (530, [LC, x, y]) => {
                let p = self.point(7)?;
                if (*x, *y) != (i32::from(p.x) + 10, i32::from(p.y)) {
                    return Err(invalid("unexpected UCS6 LC query"));
                }
                return Ok(self.inputs.lc_explored.into());
            }
            (556, [HUMAN]) => return self.cash.ok_or_else(|| invalid("missing UCS6 cash")),
            (557, [HUMAN, 0]) if self.cash.is_some() => self.cash = Some(0),
            (403, [0, 3, amount @ 0..=i32::MAX, 0, 0])
                if self.cash == Some(0) && self.payout.is_none() =>
            {
                self.payout = Some(*amount as u32)
            }
            (557, [p @ (HUMAN | ED | LC), amount @ 0..=i32::MAX]) if self.tick == 1 => {
                self.events.push(Event::Funding {
                    slot: slot(*p),
                    amount: *amount as u32,
                })
            }
            (536, [p @ (LC | ED | CONVOY), on @ 0..=1]) => self.events.push(Event::Ai {
                slot: slot(*p),
                enabled: *on != 0,
            }),
            (535, [p @ (HUMAN | LC | ED | CONVOY), mask, on @ 0..=1]) => {
                self.events.push(Event::Features {
                    slot: slot(*p),
                    mask: *mask as u32,
                    enabled: *on != 0,
                })
            }
            (553, [HUMAN, CONVOY]) => self.events.push(Event::Ally(1, 5)),
            (
                554,
                [
                    p @ (HUMAN | LC | ED | CONVOY),
                    q @ (HUMAN | LC | ED | CONVOY),
                ],
            ) if p != q => self.events.push(Event::Neutral(slot(*p), slot(*q))),
            (555, [p @ (HUMAN | ED | LC), q @ (HUMAN | ED | LC)]) if p != q => {
                self.events.push(Event::Enemy(slot(*p), slot(*q)))
            }
            (1096, [OWNER, 2, x, y, 0, r @ (15 | 30), 7]) => self.events.push(Event::Reveal {
                at: self.at(*x, *y)?,
                radius: *r as u16,
            }),
            (462, [CONVOY | ED | LC, ..]) if self.unit < FIRST + 26 => {
                let spawn = startup::decode_spawn(self.script, self.mission, a)?;
                self.events.push(Event::Deploy(spawn, None));
                self.unit += 1;
                return Ok(self.unit);
            }
            (1212, [id, x, y, 0]) if *id == self.unit => {
                let at = self.at(*x, *y)?;
                let Some(Event::Deploy(_, dst @ None)) = self.events.last_mut() else {
                    return Err(invalid("missing or duplicate UCS6 move"));
                };
                *dst = Some(at);
            }
            (550, [CONVOY, i @ 1..=5, id]) if *id == self.unit && *id == FIRST + i - 1 => {
                self.convoy[(*i - 1) as usize] = *id;
            }
            (548, [p @ (CONVOY | HUMAN), i @ 1..=5]) => {
                let index = (*i - 1) as usize;
                if self.inputs.trucks[index].is_none() {
                    return Ok(0);
                }
                return Ok(if *p == CONVOY {
                    self.convoy[index]
                } else {
                    self.human[index]
                });
            }
            // GiveTo cannot transfer a null handle. The subsequent SetScriptUnit
            // records the same hole in the recipient's table.
            (543, [CONVOY, HUMAN, 0]) => {}
            (543, [CONVOY, HUMAN, id]) => {
                let index = self.truck(*id)?;
                self.events.push(Event::Transfer {
                    truck: index as u8 + 1,
                });
            }
            (550, [HUMAN, i @ 1..=5, id]) => {
                let index = (*i - 1) as usize;
                if *id != 0 && self.truck(*id)? != index {
                    return Err(invalid("UCS6 changed truck slot"));
                }
                self.human[index] = *id;
            }
            // Both coordinates read zero for null objects in natives_unit.cpp.
            (66 | 67, [0]) => return Ok(0),
            (66 | 67, [id]) => {
                let p = self.inputs.trucks[self.truck(*id)?]
                    .ok_or_else(|| invalid("UCS6 missing truck"))?;
                return Ok(if n == 66 { p.y } else { p.x }.into());
            }
            (0, [x1, y1, x2, y2]) => return Ok(distance(self.at(*x1, *y1)?, self.at(*x2, *y2)?)),
            (411, [on @ 0..=1]) => self.events.push(Event::ViewMouse(*on == 1)),
            (412, [on @ 0..=1]) => self.events.push(Event::MapClicks(*on == 1)),
            (
                526,
                [
                    HUMAN,
                    x,
                    y,
                    5 | 20,
                    0 | 64 | 192,
                    10 | 30,
                    0,
                    steps @ 1..=400,
                    1,
                ],
            ) => self.events.push(Event::Camera {
                at: self.at(*x, *y)?,
                steps: *steps as u32,
            }),
            (527, [HUMAN, x, y, 20, 0 | 64 | 128 | 192, 10, 0]) => {
                self.events.push(Event::Camera {
                    at: self.at(*x, *y)?,
                    steps: 0,
                })
            }
            (
                473 | 479 | 480 | 483 | 484 | 486 | 488 | 489 | 505..=508 | 560 | 561 | 1072 | 1084,
                _,
            ) if self.tick <= 3 => {}
            // Presentation and VM reference management.
            (410 | 811 | 935 | 938 | 1070 | 1243 | 1244, _) => {}
            _ => {
                return Err(invalid(format!(
                    "unsupported UCS6 native {n} at tick {}",
                    self.tick
                )));
            }
        }
        Ok(0)
    }
}

impl<'s> MissionRun<'s> {
    pub fn new(script: &'s Script, mission: &'s Mission) -> io::Result<Self> {
        if script.states().len() != 11
            || script.events().len() != 22
            || script
                .events()
                .iter()
                .enumerate()
                .any(|(i, &addr)| (addr != 0) != matches!(i, 1 | 11..=13))
        {
            return Err(invalid("expected UCS mission 6 script"));
        }
        let host = Host {
            script,
            mission,
            tick: 0,
            timers: [0; 4],
            inputs: Inputs::default(),
            events: Vec::new(),
            goals: [0; 6],
            enabled: [false; 6],
            unit: FIRST - 1,
            convoy: [0; 5],
            human: [0; 5],
            outcome: None,
            message: None,
            cash: None,
            payout: None,
        };
        for i in (6..=7).chain(10..=49) {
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
    pub fn goals(&self) -> [u8; 6] {
        self.host.goals
    }
    pub fn enabled(&self) -> [bool; 6] {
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
    pub fn payout(&self) -> Option<u32> {
        self.host.payout
    }

    pub fn step(&mut self, inputs: Inputs) -> io::Result<Events> {
        if self.outcome().is_some() {
            return Ok(vec![]);
        }
        let mut next = self.clone();
        let h = &mut next.host;
        h.inputs(inputs)?;
        h.tick = h
            .tick
            .checked_add(1)
            .ok_or_else(|| invalid("UCS6 timer overflow"))?;
        next.instance.tick(h)?;
        next.instance
            .mission_timers(h, h.tick.into(), |h| &h.timers)?;
        let events = std::mem::take(&mut h.events);
        *self = next;
        Ok(events)
    }

    /// Event 11 counts surviving script trucks once ownership has changed.
    /// Both 11 and 12 check human elimination and wake building-count polls.
    pub fn lost(
        &mut self,
        building: bool,
        human: Counts,
        trucks: [Option<Location>; 5],
    ) -> io::Result<()> {
        if self.outcome().is_some() {
            return Ok(());
        }
        if self.tick() == 0 {
            return Err(invalid("UCS6 loss before startup"));
        }
        let mut next = self.clone();
        let h = &mut next.host;
        h.inputs(Inputs {
            human,
            trucks,
            ..h.inputs
        })?;
        // Neither event reads the lost object's identity.
        next.instance
            .event(if building { 12 } else { 11 }, &[FIRST], h)?;
        if !h.events.is_empty() {
            return Err(invalid("unexpected UCS6 loss effect"));
        }
        *self = next;
        Ok(())
    }

    /// Run event 13 once. The campaign receives a message of type 3
    /// containing the pre-teardown balance.
    pub fn finish(&mut self, cash: u32) -> io::Result<()> {
        if self.outcome().is_none() || self.host.payout.is_some() {
            return Err(invalid("unexpected UCS6 teardown"));
        }
        let mut next = self.clone();
        next.host.cash = Some(number(cash)?);
        next.instance.event(13, &[], &mut next.host)?;
        if !next.host.events.is_empty() || next.payout() != Some(cash) {
            return Err(invalid("unexpected UCS6 payment"));
        }
        *self = next;
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::archive::Archive;

    fn at(x: u16, y: u16) -> Location {
        Location {
            x,
            y,
            layer: Layer::Surface,
        }
    }
    #[test]
    fn native_distance_truncates_half_the_shorter_axis() {
        assert_eq!(distance(at(0, 0), at(4, 1)), 4);
        assert_eq!(distance(at(2, 4), at(0, 0)), 5);
        assert_eq!(distance(at(0, 0), at(u16::MAX, u16::MAX)), 98_302);
    }

    fn until(g: &mut MissionRun<'_>, t: u32, i: Inputs) -> io::Result<Events> {
        assert!(t > g.tick());
        while g.tick() + 1 < t {
            g.step(i)?;
            assert_eq!(g.outcome(), None, "early end at {}", g.tick());
        }
        g.step(i)
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ucs6_branches() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (map, _) = data.mission("!ds_ucsmission6")?;
        let script = data.script("ls_ucs_m06")?;
        let mut g = MissionRun::new(&script, &map)?;
        let mut i = Inputs {
            human: Counts {
                vehicles: 13,
                buildings: 22,
            },
            ed_buildings: 207,
            lc_buildings: 168,
            ..Inputs::default()
        };
        assert!(g.lost(false, i.human, i.trucks).is_err());
        let start = g.step(i)?;
        for (slot, amount) in [(1, 20000), (2, 50000), (3, 100000)] {
            assert!(start.contains(&Event::Funding { slot, amount }));
        }
        assert!(start.contains(&Event::MapClicks(false)));
        let setup = until(&mut g, 3, i)?;
        for (slot, enabled) in [(2, true), (3, true), (5, false)] {
            assert!(setup.contains(&Event::Ai { slot, enabled }));
        }
        for building in [true, false] {
            let mut wipe = g.clone();
            wipe.lost(building, Counts::default(), i.trucks)?;
            until(&mut wipe, 204, i)?;
            assert_eq!(wipe.outcome(), Some(false));
            assert_eq!(wipe.enabled(), [false; 6]);
        }
        assert!(until(&mut g, 204, i)?.contains(&Event::MapClicks(true)));
        assert_eq!(g.enabled(), [true, true, true, false, false, false]);
        let mut spotted = g.clone();
        i.human_explored[39] = true;
        until(&mut spotted, 206, i)?;
        assert_eq!(spotted.goals(), [2, 0, 2, 0, 0, 0]);
        until(&mut spotted, 227, i)?;
        assert_eq!(spotted.outcome(), Some(false));
        assert_eq!(spotted.campaign_message(), Some((6, 2)));
        spotted.finish(12000)?;
        assert_eq!(spotted.payout(), Some(12000));
        i.human_explored[39] = false;
        until(&mut g, 24243, i)?;
        let mut boundary = g.clone();
        i.human_explored[0] = true;
        assert!(
            !boundary
                .step(i)?
                .iter()
                .any(|e| matches!(e, Event::Deploy(..)))
        );
        assert_eq!(boundary.goals(), [2, 0, 2, 0, 0, 0]);
        i.human_explored[0] = false;
        let convoy = g.step(i)?;
        assert!(convoy.contains(&Event::MapClicks(false)));
        let trucks = convoy
            .iter()
            .filter_map(|e| match e {
                Event::Deploy(s, dst) => Some((s.player, s.at, *dst)),
                _ => None,
            })
            .collect::<Vec<_>>();
        let point = map.point(7).unwrap();
        assert_eq!(trucks.len(), 21);
        for (n, request) in trucks.iter().enumerate() {
            let n = n as u16;
            let (slot, p) = match n {
                0..=4 => (5, at(126 + n, 215)),
                5..=12 => (2, at(125 + n - 5, 218)),
                _ => (2, at(125 + n - 13, 212)),
            };
            assert_eq!(*request, (slot, p, Some(point)));
        }
        i.trucks = [Some(point); 5];
        let mut missing = g.clone();
        i.trucks[2] = None;
        missing.lost(false, i.human, i.trucks)?;
        assert!(until(&mut missing, 24255, i)?.contains(&Event::Reveal {
            at: at(0, 0),
            radius: 15,
        }));
        assert_eq!(missing.goals(), [0; 6]);
        let mut delayed = g.clone();
        i.trucks[2] = Some(at(point.x + 4, point.y + 2));
        until(&mut delayed, 24255, i)?;
        assert_eq!(delayed.goals(), [0; 6]);
        i.trucks[2] = Some(at(point.x + 4, point.y + 1));
        assert!(until(&mut delayed, 24276, i)?.contains(&Event::MapClicks(true)));
        i.trucks[2] = Some(point);
        // A casualty during the convoy wakes the first ED poll. Truck slots
        // with no survivor stay empty through the ownership change.
        let mut sparse = g.clone();
        let mut early = Inputs {
            ed_buildings: 0,
            ..i
        };
        early.trucks[0] = None;
        early.trucks[3] = None;
        sparse.lost(false, early.human, early.trucks)?;
        let given = until(&mut sparse, 24276, early)?;
        let numbers: Vec<_> = given
            .iter()
            .filter_map(|event| match event {
                Event::Transfer { truck } => Some(*truck),
                _ => None,
            })
            .collect();
        assert_eq!(numbers, [2, 3, 5]);
        sparse.lost(false, early.human, early.trucks)?;
        assert_eq!(sparse.goals()[4], 0);
        early.trucks[1] = None;
        sparse.lost(false, early.human, early.trucks)?;
        assert_eq!(sparse.goals()[4], 2);
        until(&mut g, 24255, i)?;
        assert_eq!(g.goals(), [0, 1, 1, 0, 0, 0]);
        let mut ed_timeout = g.clone();
        until(&mut ed_timeout, 62353, i)?;
        assert_eq!(ed_timeout.goals(), [2, 1, 1, 2, 0, 0]);
        until(&mut ed_timeout, 62374, i)?;
        assert_eq!(ed_timeout.outcome(), Some(false));
        i.ed_buildings = 0;
        g.lost(true, i.human, i.trucks)?;
        let transfer = until(&mut g, 24276, i)?;
        for truck in 1..=5 {
            assert!(transfer.contains(&Event::Transfer { truck }));
        }
        assert_eq!(g.goals(), [1, 1, 1, 1, 0, 0]);
        let mut loss = g.clone();
        let mut survivors = i.trucks;
        survivors[0] = None;
        survivors[3] = None;
        loss.lost(false, i.human, survivors)?;
        assert_eq!(loss.goals()[4], 0);
        survivors[1] = None;
        loss.lost(true, i.human, survivors)?;
        assert_eq!(loss.goals()[4], 0);
        loss.lost(false, i.human, survivors)?;
        assert_eq!(loss.goals()[4], 2);
        until(
            &mut loss,
            24297,
            Inputs {
                trucks: survivors,
                ..i
            },
        )?;
        assert_eq!(loss.outcome(), Some(false));
        let cruisers = until(&mut g, 24297, i)?;
        assert!(cruisers.contains(&Event::Ai {
            slot: 3,
            enabled: false
        }));
        let destinations = cruisers
            .iter()
            .filter_map(|e| match e {
                Event::Deploy(s, Some(dst)) if s.player == 3 => Some(*dst),
                _ => None,
            })
            .collect::<Vec<_>>();
        assert_eq!(destinations, [at(point.x + 10, point.y); 6]);
        assert_eq!(
            until(&mut g, 24318, i)?
                .iter()
                .filter(|e| matches!(e, Event::Reveal { .. }))
                .count(),
            3
        );
        i.lc_explored = true;
        assert!(until(&mut g, 24339, i)?.contains(&Event::Ai {
            slot: 3,
            enabled: true
        }));
        assert_eq!(g.enabled(), [true; 6]);
        let mut lc_timeout = g.clone();
        until(&mut lc_timeout, 62437, i)?;
        assert_eq!(lc_timeout.goals(), [1, 1, 1, 1, 0, 2]);
        until(&mut lc_timeout, 62458, i)?;
        assert_eq!(lc_timeout.outcome(), Some(false));
        i.lc_buildings = 0;
        until(&mut g, 24360, i)?;
        assert_eq!(g.outcome(), None);
        g.lost(true, i.human, i.trucks)?;
        until(&mut g, 24461, i)?;
        assert_eq!(g.outcome(), Some(true));
        assert_eq!(g.goals(), [1, 1, 1, 1, 0, 1]);
        assert_eq!(g.campaign_message(), Some((6, 1)));
        assert_eq!(g.timers(), [0; 4]);
        assert!(g.finish(u32::MAX).is_err());
        g.finish(15123)?;
        assert_eq!(g.payout(), Some(15123));
        assert!(g.finish(0).is_err());
        Ok(())
    }
}
