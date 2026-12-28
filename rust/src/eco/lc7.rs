//! DS LC slot six. The installed script observes casualties, three occupied
//! research sites, a scout's patrol and an artefact pickup. Pickup (event 10)
//! can complete a mission between script polls without waking the script.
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
const ED: i32 = PLAYER + 2;
const RESEARCH: i32 = PLAYER;
const LC: i32 = PLAYER + 3;

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Inputs {
    pub lc_units: u32,
    pub lc_buildings: u32,
    pub lc_armed: u32,
    pub ed_buildings: u32,
    pub ed_armed: u32,
    pub ed_cash: u32,
    /// Building at each of points 10, 11 and 12 in order.
    pub labs: [bool; 3],
    pub scout: Option<Location>,
    pub random: u32,
}

const SCOUT: i32 = 0x1000;

#[derive(Clone, Debug, PartialEq, Eq)]
pub enum Event {
    Funding {
        slot: u8,
        amount: u32,
    },
    Artefact(Location),
    AddEdCash(u32),
    Artillery,
    Deploy(Spawn),
    Patrol(Location),
    AssignCarrier {
        point: u8,
        target: u8,
    },
    Attack(Location),
    EnemyAi {
        slot: u8,
        enabled: bool,
    },
    Ally {
        from: u8,
        to: u8,
    },
    Reveal {
        at: Location,
        radius: u16,
    },
    Camera {
        at: Location,
        steps: u32,
    },
    ViewMouse(bool),
    MapClicks(bool),
    /// Shared RNG state after each draw, in execution order.
    Random(u32),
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
    handle: i32,
    registered: bool,
    scout: Option<Location>,
    artefact: Option<Location>,
    outcome: Option<bool>,
    message: Option<(i32, i32)>,
    balance: Option<i32>,
    cleared: bool,
    payout: Option<[i32; 4]>,
}

fn word(v: u32) -> io::Result<i32> {
    i32::try_from(v).map_err(|_| invalid("LC7 input exceeds signed word"))
}

impl Host<'_> {
    fn at(&self, x: i32, y: i32) -> io::Result<Location> {
        if !(0..i32::from(self.mission.width())).contains(&x)
            || !(0..i32::from(self.mission.height())).contains(&y)
        {
            return Err(invalid("LC7 point outside map"));
        }
        Ok(Location {
            x: x as u16,
            y: y as u16,
            layer: Layer::Surface,
        })
    }

    fn point(&self, n: u32) -> io::Result<Location> {
        self.mission
            .point(n)
            .filter(|p| p.layer == Layer::Surface)
            .ok_or_else(|| invalid(format!("missing LC7 point {n}")))
    }
}
impl Natives for Host<'_> {
    fn call(&mut self, n: u32, a: &[i32], _: &mut [i32]) -> io::Result<i32> {
        if self.events.len() >= 128 {
            return Err(invalid("too many LC7 requests"));
        }
        match (n, a) {
            (404, []) => return Ok(1),
            (1110, [OWNER, s @ (0 | 2 | 3)]) => return Ok(PLAYER + s),
            (1111, [OWNER]) => return word(self.tick),

            (1113, [OWNER, i @ 0..=3, next @ 0..=i32::MAX]) => {
                self.timers[*i as usize] = *next as u32
            }
            (5, [limit @ (2 | 3)]) => {
                let r = self
                    .inputs
                    .random
                    .wrapping_mul(214013)
                    .wrapping_add(2531011);
                self.inputs.random = r;
                self.events.push(Event::Random(r));
                return Ok(((r >> 16) & 0x7fff) as i32 % limit);
            }
            (1107, [OWNER, i @ 0..=2]) => return Ok(self.goals[*i as usize].into()),
            (1072, [OWNER, 0..=2, key]) => {
                startup::text(self.script, *key)?;
            }
            (1108, [OWNER, i @ 0..=2, state @ 1..=2]) => self.goals[*i as usize] = *state as u8,
            (1109, [OWNER, i @ 0..=2, on @ 0..=1]) => self.enabled[*i as usize] = *on != 0,

            (1114, [6, result @ 1..=2]) if self.message.is_none() => {
                self.message = Some((6, *result))
            }
            (1112, [OWNER, 0]) | (1088, [OWNER, 1]) if self.outcome.is_none() => {
                let win = n == 1088;
                if self.message != Some((6, if win { 1 } else { 2 })) {
                    return Err(invalid("inconsistent LC7 campaign result"));
                }
                self.outcome = Some(win);
            }

            (539, [ED]) => return word(self.inputs.ed_buildings),
            (539, [LC]) => return word(self.inputs.lc_buildings),
            (542, [LC]) => return word(self.inputs.lc_units),
            (541, [LC, 0x200f]) => return word(self.inputs.lc_armed),
            (541, [ED, 0x200f]) => return word(self.inputs.ed_armed),
            (556, [ED]) => return word(self.inputs.ed_cash),
            (558, [ED, 4000]) => self.events.push(Event::AddEdCash(4000)),
            (506, [LC, key, 1])
                if self.tick > 1 && startup::text(self.script, *key)? == "LCBART" =>
            {
                self.events.push(Event::Artillery)
            }
            (557, [p @ (LC | ED | RESEARCH), cash @ 0..=i32::MAX])
                if self.tick == 1 && self.balance.is_none() =>
            {
                self.events.push(Event::Funding {
                    slot: (p - PLAYER) as u8,
                    amount: *cash as u32,
                })
            }
            (556, [LC]) => return self.balance.ok_or_else(|| invalid("missing LC7 balance")),
            (557, [LC, 0]) if self.balance.is_some() => self.cleared = true,
            (403, [0, 3, cash, 0, 0])
                if self.balance == Some(*cash) && self.cleared && self.payout.is_none() =>
            {
                self.payout = Some([3, *cash, 0, 0])
            }
            (532 | 533, [p @ (LC | RESEARCH)]) => {
                let start = self
                    .mission
                    .starts()
                    .iter()
                    .find(|s| i32::from(s.slot) == p - PLAYER)
                    .ok_or_else(|| invalid("missing LC7 start"))?;
                return Ok(if n == 532 { start.y } else { start.x }.into());
            }
            (1080 | 1081, [OWNER, id @ (0..=6 | 10..=12 | 20..=29)]) => {
                let point = self.point(*id as u32)?;
                return Ok(if n == 1080 { point.y } else { point.x }.into());
            }

            (512, [LC]) => return Ok(8),
            (1077, [OWNER, key, x, y, 0, 0, 0])
                if self.tick == 1 && startup::text(self.script, *key)? == "NEASPECIAL1" =>
            {
                let at = self.at(*x, *y)?;
                self.artefact = Some(at);
                self.events.push(Event::Artefact(at));
            }
            (1096, [OWNER, 8, x, y, 0, 1, 7]) | (1097, [OWNER, 8, x, y, 0, 10]) => {
                self.events.push(Event::Reveal {
                    at: self.at(*x, *y)?,
                    radius: if n == 1096 { 1 } else { 10 },
                })
            }
            (1094, [OWNER, x, y]) => {
                let at = self.at(*x, *y)?;
                for i in 10..=12 {
                    if self.point(i)? == at {
                        return Ok(if self.inputs.labs[(i - 10) as usize] {
                            i as i32
                        } else {
                            0
                        });
                    }
                }
                // The four ED haul routes reference only initial placements.
                if self.tick == 3 {
                    for i in 20..=29 {
                        if self.point(i)? == at {
                            return Ok(i as i32);
                        }
                    }
                }
                return Err(invalid("unexpected LC7 object lookup"));
            }
            (123, [10..=12]) => return Ok(1),
            (1201, [point @ (20 | 23 | 25 | 28), target @ (21 | 24 | 26 | 29)])
            | (1199, [point @ (20 | 23 | 25 | 28), target @ (22 | 27)])
                if self.tick == 3 =>
            {
                self.events.push(Event::AssignCarrier {
                    point: *point as u8,
                    target: *target as u8,
                })
            }
            (550, [ED, 0, SCOUT]) if self.handle == SCOUT && !self.registered => {
                self.registered = true
            }
            (548, [ED, 0]) if self.registered => {
                return Ok(if self.scout.is_some() { SCOUT } else { 0 });
            }
            (66 | 67, [SCOUT]) => {
                let p = self.scout.ok_or_else(|| invalid("missing LC7 scout"))?;
                return Ok(if n == 66 { p.y } else { p.x }.into());
            }
            (66 | 67, [0]) => return Ok(0),
            (1212, [SCOUT, x, y, 0]) if self.registered => {
                self.events.push(Event::Patrol(self.at(*x, *y)?))
            }
            (1220 | 1221, [SCOUT]) if self.registered => {}
            (463, [ED, _, _, 0, ..]) if self.handle == SCOUT - 1 => {
                let spawn = startup::decode_spawn(self.script, self.mission, a)?;
                self.scout = Some(spawn.at);
                self.handle = SCOUT;
                self.events.push(Event::Deploy(spawn));
                return Ok(SCOUT);
            }
            (462, [ED, _, _, 0, ..]) if self.registered => {
                let req = startup::decode_spawn(self.script, self.mission, a)?;
                self.handle = self
                    .handle
                    .checked_add(1)
                    .ok_or_else(|| invalid("LC7 handle overflow"))?;
                self.events.push(Event::Deploy(req));
                return Ok(self.handle);
            }
            (493, [ED, x, y, 0]) => self.events.push(Event::Attack(self.at(*x, *y)?)),
            (536, [p @ (RESEARCH | ED), on @ 0..=1]) => self.events.push(Event::EnemyAi {
                slot: (p - PLAYER) as u8,
                enabled: *on == 1,
            }),

            (553, [p @ (RESEARCH | ED | LC), q @ (RESEARCH | ED)]) if p != q => {
                self.events.push(Event::Ally {
                    from: (p - PLAYER) as u8,
                    to: (q - PLAYER) as u8,
                })
            }
            (411, [on @ 0..=1]) => self.events.push(Event::ViewMouse(*on == 1)),
            (412, [on @ 0..=1]) => self.events.push(Event::MapClicks(*on == 1)),
            (526, [LC, x, y, 10 | 15, 0 | 64, 0 | 30, 0, steps @ 1..=100, 0 | 1]) => {
                self.events.push(Event::Camera {
                    at: self.at(*x, *y)?,
                    steps: *steps as u32,
                })
            }
            (527, [LC, x, y, 10, 0, 10, 0]) => self.events.push(Event::Camera {
                at: self.at(*x, *y)?,
                steps: 0,
            }),
            (524, [LC]) => return Ok(42), // Name token for briefing text.
            // AI setup, permissions, film, presentation and VM references.
            (
                479 | 480 | 481 | 483 | 484 | 486 | 488 | 489 | 505..=508 | 535 | 560 | 561 | 1084,
                _,
            ) if self.tick <= 3 => {}
            (410 | 938 | 1070 | 1243 | 1244, _) => {}
            _ => {
                return Err(invalid(format!(
                    "unsupported LC7 native {n} at tick {}",
                    self.tick
                )));
            }
        }
        Ok(0)
    }
}

impl<'s> MissionRun<'s> {
    pub fn new(script: &'s Script, mission: &'s Mission) -> io::Result<Self> {
        if script.states().len() != 10
            || script.events().len() != 22
            || script
                .events()
                .iter()
                .enumerate()
                .any(|(i, &pc)| (pc != 0) != matches!(i, 0..=3 | 10..=13))
        {
            return Err(invalid("expected LC mission 7 script"));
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
            handle: SCOUT - 1,
            scout: None,
            artefact: None,
            registered: false,
            outcome: None,
            message: None,
            balance: None,
            cleared: false,
            payout: None,
        };
        for i in (0..=6).chain(10..=12).chain(20..=29) {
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

        word(inputs.lc_armed)?;
        if let Some(p) = inputs.scout
            && self.host.at(p.x.into(), p.y.into())? != p
        {
            return Err(invalid("LC7 scout below surface"));
        }
        let mut next = self.clone();
        let h = &mut next.host;
        h.tick = h
            .tick
            .checked_add(1)
            .ok_or_else(|| invalid("LC7 tick overflow"))?;
        h.inputs = inputs;
        h.scout = inputs.scout;
        next.instance.tick(h)?;
        next.instance
            .mission_timers(h, h.tick.into(), |h| &h.timers)?;
        let effects = std::mem::take(&mut h.events);
        *self = next;
        Ok(effects)
    }
    pub fn casualty(&mut self, building: bool) -> io::Result<()> {
        if self.outcome().is_none() {
            let mut next = self.clone();
            next.instance
                .event(11 + usize::from(building), &[0x2000], &mut next.host)?;
            *self = next;
        }
        Ok(())
    }
    /// The collecting unit must stand on the scripted object, including layer.
    pub fn pickup(&mut self, slot: u8, at: Location) -> io::Result<bool> {
        if self.outcome().is_some() || self.host.artefact != Some(at) {
            return Ok(false);
        }
        let mut next = self.clone();
        let taken = next
            .instance
            .event(10, &[0, PLAYER + i32::from(slot)], &mut next.host)?;
        if taken == 1 {
            next.host.artefact = None;
        }
        *self = next;
        Ok(taken == 1)
    }
    pub fn finish(&mut self, cash: u32) -> io::Result<[i32; 4]> {
        if self.outcome().is_none() || self.host.balance.is_some() {
            return Err(invalid("unexpected LC7 teardown"));
        }
        let mut next = self.clone();
        next.host.balance = Some(word(cash)?);
        next.instance.event(13, &[], &mut next.host)?;
        let payout = next
            .host
            .payout
            .ok_or_else(|| invalid("missing LC7 payout"))?;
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
            archive.mission("!ds_lcmission7")?.0,
            archive.script("ds_lc_m0701")?,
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

    fn field(m: &Mission) -> Inputs {
        Inputs {
            lc_units: 7,
            lc_buildings: 1,
            lc_armed: 7,
            ed_buildings: 3,
            ed_armed: 2,
            ed_cash: 3000,
            labs: [true; 3],
            scout: m.point(2),
            random: 12,
        }
    }
    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc7_deadline_and_losses() -> io::Result<()> {
        let (m, s) = installed()?;
        let mut g = MissionRun::new(&s, &m)?;
        until(&mut g, Inputs::default(), 6075)?;
        assert_eq!((g.outcome(), g.goals()), (Some(false), [0; 3]));
        assert_eq!(g.campaign_message(), Some((6, 2)));
        assert_eq!(g.finish(30000)?, [3, 30000, 0, 0]);

        let mut g = MissionRun::new(&s, &m)?;
        let i = field(&m);
        let scout = until(&mut g, i, 6075)?;
        assert!(
            scout
                .iter()
                .any(|e| matches!(e,Event::Deploy(d) if d.hull=="EDUA22"&&d.shield==-1))
        );
        assert_eq!(
            scout
                .iter()
                .filter_map(|e| if let Event::Patrol(p) = e {
                    Some(*p)
                } else {
                    None
                })
                .collect::<Vec<_>>(),
            [5, 5, 2].map(|id| m.point(id).unwrap())
        );
        let mut missing = g.clone();
        until(&mut missing, Inputs { scout: None, ..i }, 6137)?;
        assert_eq!(missing.timers(), [0, 600, 65000, 18137]);
        until(&mut g, i, 6137)?;
        let mut no_labs = g.clone();
        until(
            &mut no_labs,
            Inputs {
                labs: [true, false, true],
                ..i
            },
            6389,
        )?;
        assert_eq!(
            (no_labs.goals(), no_labs.outcome()),
            ([0, 0, 2], Some(false))
        );
        g.casualty(false)?;
        until(
            &mut g,
            Inputs {
                lc_buildings: 0,
                lc_units: 0,
                lc_armed: 0,
                ..i
            },
            6389,
        )?;
        assert_eq!((g.goals(), g.outcome()), ([0, 2, 0], Some(false)));
        Ok(())
    }
    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc7_pickup_during_flyby_skips_unlock() -> io::Result<()> {
        let (m, s) = installed()?;
        let mut g = MissionRun::new(&s, &m)?;
        let i = field(&m);
        let at = g
            .step(i)?
            .into_iter()
            .find_map(|e| {
                if let Event::Artefact(p) = e {
                    Some(p)
                } else {
                    None
                }
            })
            .unwrap();
        let lock = until(&mut g, i, 6075)?;
        assert!(lock.iter().any(|e| matches!(e, Event::ViewMouse(false))));
        assert!(lock.iter().any(|e| matches!(e, Event::MapClicks(false))));
        // The active movement order reaches the artifact during the camera.
        // After event 10 the installed script never runs the unlock state.
        while g.tick() < 12_000 {
            if g.tick() == 6100 {
                assert!(g.pickup(3, at)?);
            }
            assert!(!g.step(i)?.iter().any(|e| matches!(
                e,
                Event::ViewMouse(true)
                    | Event::MapClicks(true)
                    | Event::EnemyAi {
                        slot: 2,
                        enabled: true
                    }
            )));
        }
        assert_eq!(g.goals(), [0, 1, 1]);
        assert_eq!(g.timers(), [0, 0, 65000, 0]);
        assert_eq!(g.outcome(), None);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc7_two_routes_and_waves() -> io::Result<()> {
        let (m, s) = installed()?;
        let i = field(&m);
        let mut g = MissionRun::new(&s, &m)?;
        let at = g
            .step(i)?
            .iter()
            .find_map(|e| {
                if let Event::Artefact(p) = e {
                    Some(*p)
                } else {
                    None
                }
            })
            .unwrap();
        assert_eq!((at.x, at.y), (161, 35));
        let mut early = g.clone();
        assert!(early.pickup(3, at)?);
        early.casualty(true)?;
        until(
            &mut early,
            Inputs {
                ed_buildings: 0,
                ..i
            },
            3,
        )?;
        assert_eq!(early.outcome(), Some(true));
        let wave = until(&mut g, i, 18137)?;
        assert_eq!(
            wave.iter()
                .filter(|e| matches!(e,Event::Deploy(d) if d.hull=="EDUBT2"&&d.shield==3))
                .count(),
            2
        );
        assert_eq!(
            wave.iter()
                .filter(|e| matches!(e, Event::Random(_)))
                .count(),
            3
        );
        assert_eq!(g.timers(), [0, 600, 65000, 30137]);

        let mut base = g.clone();
        let cleared = Inputs {
            ed_buildings: 0,
            ..i
        };
        base.casualty(true)?;
        until(&mut base, cleared, 18197)?;
        assert_eq!(base.goals(), [1, 0, 0]);
        assert_eq!(base.timers()[3], 0);
        assert!(base.pickup(3, at)?);
        assert_eq!(base.outcome(), Some(true));
        assert_eq!(base.finish(4)?, [3, 4, 0, 0]);
        assert!(!g.pickup(2, at)?);
        assert!(!g.pickup(3, m.point(1).unwrap())?);
        assert!(g.pickup(3, at)?);
        assert_eq!(g.goals(), [0, 1, 1]);
        let after = Inputs {
            labs: [false; 3],
            ..i
        };
        assert!(until(&mut g, after, 65000)?.contains(&Event::Artillery));
        g.casualty(true)?;
        until(
            &mut g,
            Inputs {
                ed_buildings: 0,
                ..after
            },
            65030,
        )?;
        assert_eq!(g.goals(), [1; 3]);
        assert_eq!(g.campaign_message(), Some((6, 1)));
        assert_eq!(g.outcome(), Some(true));
        Ok(())
    }
}
