//! DS LC campaign slot five. Observe the rescued vehicle, the guard and
//! the LC headquarters before each script tick. Event 0 is a periodic
//! reinforcement callback. This script has no casualty callbacks.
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
const NEUTRAL: i32 = PLAYER;
const LC: i32 = PLAYER + 3;

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Inputs {
    /// None after the radar vehicle registered in slot zero was destroyed.
    pub radar: Option<Location>,
    /// None before creation or after destruction. IsMoving(null) is false.
    pub guard_moving: Option<bool>,
    pub headquarters: bool,
    pub lc_armed: u32,
    pub random: u32,
}

const RADAR: i32 = 0x1000;
const GUARD: i32 = 0x1001;

#[derive(Clone, Debug, PartialEq, Eq)]
pub enum Event {
    Funding {
        slot: u8,
        amount: u32,
    },
    MilitaryLimit(bool),
    /// An explicit Move immediately following the spawn supplies the destination.
    Deploy(Spawn, Option<Location>),
    /// Attack applies to the UCS AI's groups.
    Attack(Location),
    EnemyAi {
        slot: u8,
        enabled: bool,
    },
    Ally {
        from: u8,
        to: u8,
    },
    MoveRadar(Location),
    HoldRadar,
    HoldGuard,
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
    registered: [bool; 2],
    outcome: Option<bool>,
    message: Option<(i32, i32)>,
    balance: Option<i32>,
    cleared: bool,
    payout: Option<[i32; 4]>,
}

fn word(v: u32) -> io::Result<i32> {
    i32::try_from(v).map_err(|_| invalid("LC6 input exceeds signed word"))
}

impl Host<'_> {
    fn at(&self, x: i32, y: i32) -> io::Result<Location> {
        if !(0..i32::from(self.mission.width())).contains(&x)
            || !(0..i32::from(self.mission.height())).contains(&y)
        {
            return Err(invalid("LC6 point outside map"));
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
            .ok_or_else(|| invalid(format!("missing LC6 point {n}")))
    }
}
impl Natives for Host<'_> {
    fn call(&mut self, n: u32, a: &[i32], _: &mut [i32]) -> io::Result<i32> {
        if self.events.len() >= 128 {
            return Err(invalid("too many LC6 requests"));
        }
        match (n, a) {
            (404, []) => return Ok(1),
            (1110, [OWNER, s @ (0 | 1 | 3)]) => return Ok(PLAYER + s),
            (1111, [OWNER]) => return word(self.tick),

            (1113, [OWNER, 0, next]) if *next > word(self.tick)? => self.timers[0] = *next as u32,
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

            (1114, [5, result @ 1..=2]) if self.message.is_none() => {
                self.message = Some((5, *result))
            }
            (1112, [OWNER, 0]) | (1088, [OWNER, 1]) if self.outcome.is_none() => {
                let win = n == 1088;
                if self.message != Some((5, if win { 1 } else { 2 })) {
                    return Err(invalid("inconsistent LC6 campaign result"));
                }
                self.outcome = Some(win);
            }

            (538, [LC, 13]) => return Ok(self.inputs.headquarters.into()),
            (541, [LC, 0x200f]) => return word(self.inputs.lc_armed),
            (557, [p @ (LC | UCS), cash @ 0..=i32::MAX])
                if self.tick == 1 && self.balance.is_none() =>
            {
                self.events.push(Event::Funding {
                    slot: (p - PLAYER) as u8,
                    amount: *cash as u32,
                })
            }

            (519, [LC, on @ 0..=1]) => self.events.push(Event::MilitaryLimit(*on == 1)),
            (556, [LC]) => return self.balance.ok_or_else(|| invalid("missing LC6 balance")),
            (557, [LC, 0]) if self.balance.is_some() => self.cleared = true,
            (403, [0, 3, cash, 0, 0])
                if self.balance == Some(*cash) && self.cleared && self.payout.is_none() =>
            {
                self.payout = Some([3, *cash, 0, 0])
            }
            (532 | 533, [p @ (LC | NEUTRAL)]) => {
                let start = self
                    .mission
                    .starts()
                    .iter()
                    .find(|s| i32::from(s.slot) == p - PLAYER)
                    .ok_or_else(|| invalid("missing LC6 start"))?;
                return Ok(if n == 532 { start.y } else { start.x }.into());
            }
            (1080 | 1081, [OWNER, id @ (0..=3 | 29..=32)]) => {
                let point = self.point(*id as u32)?;
                return Ok(if n == 1080 { point.y } else { point.x }.into());
            }

            (512, [LC]) => return Ok(8),
            (1096, [OWNER, 8, x, y, 0, 15, 7]) => self.events.push(Event::Reveal {
                at: self.at(*x, *y)?,
                radius: 15,
            }),
            (550, [p, i @ 0..=1, h])
                if *p == PLAYER + i
                    && *h == RADAR + i
                    && self.handle == *h
                    && !self.registered[*i as usize] =>
            {
                self.registered[*i as usize] = true
            }
            (548, [NEUTRAL, 0]) if self.registered[0] => {
                return Ok(if self.inputs.radar.is_some() {
                    RADAR
                } else {
                    0
                });
            }
            (548, [UCS, 1]) if self.registered[1] => {
                return Ok(if self.inputs.guard_moving.is_some() {
                    GUARD
                } else {
                    0
                });
            }
            (66 | 67, [RADAR]) => {
                let p = self
                    .inputs
                    .radar
                    .ok_or_else(|| invalid("missing LC6 radar"))?;
                return Ok(if n == 66 { p.y } else { p.x }.into());
            }
            (66 | 67 | 73, [0]) => return Ok(0),
            (73, [GUARD]) => return Ok(self.inputs.guard_moving.unwrap_or_default().into()),
            (1212, [RADAR, x, y, 0]) => self.events.push(Event::MoveRadar(self.at(*x, *y)?)),
            (1208, [RADAR]) => self.events.push(Event::HoldRadar),
            (1208, [GUARD]) => self.events.push(Event::HoldGuard),
            // A null script unit cannot receive commands.
            (1208, [0]) | (1212, [0, _, _, 0]) => {}
            (463, [NEUTRAL, _, _, 0, ..]) if self.tick == 1 && self.handle == RADAR - 1 => {
                self.handle = RADAR;
                self.events.push(Event::Deploy(
                    startup::decode_spawn(self.script, self.mission, a)?,
                    None,
                ));
                return Ok(RADAR);
            }
            (462, [UCS, _, _, 0, ..]) => {
                let req = startup::decode_spawn(self.script, self.mission, a)?;
                self.handle = self
                    .handle
                    .checked_add(1)
                    .ok_or_else(|| invalid("LC6 handle overflow"))?;
                self.events.push(Event::Deploy(req, None));
                return Ok(self.handle);
            }
            (1212, [id, x, y, 0]) if *id == GUARD && self.handle == GUARD => {
                let at = self.at(*x, *y)?;
                let Some(Event::Deploy(s, dest)) = self.events.last_mut() else {
                    return Err(invalid("missing LC6 arrival"));
                };
                if s.player != 1 || dest.replace(at).is_some() {
                    return Err(invalid("invalid LC6 move order"));
                }
            }
            (493, [UCS, x, y, 0]) => self.events.push(Event::Attack(self.at(*x, *y)?)),
            (536, [p @ (NEUTRAL | UCS), on @ 0..=1]) => self.events.push(Event::EnemyAi {
                slot: (p - PLAYER) as u8,
                enabled: *on == 1,
            }),

            (553, [p @ (NEUTRAL | UCS | LC), q @ (NEUTRAL | UCS)]) if p != q => {
                self.events.push(Event::Ally {
                    from: (p - PLAYER) as u8,
                    to: (q - PLAYER) as u8,
                })
            }
            (411, [on @ 0..=1]) => self.events.push(Event::ViewMouse(*on == 1)),
            (412, [on @ 0..=1]) => self.events.push(Event::MapClicks(*on == 1)),
            (
                526,
                [
                    LC,
                    x,
                    y,
                    5 | 10,
                    0 | 128,
                    10 | 30,
                    0,
                    steps @ 1..=100,
                    0 | 1,
                ],
            ) => self.events.push(Event::Camera {
                at: self.at(*x, *y)?,
                steps: *steps as u32,
            }),
            (527, [LC, x, y, 10, 128, 10, 0]) => self.events.push(Event::Camera {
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
                    "unsupported LC6 native {n} at tick {}",
                    self.tick
                )));
            }
        }
        Ok(0)
    }
}

impl<'s> MissionRun<'s> {
    pub fn new(script: &'s Script, mission: &'s Mission) -> io::Result<Self> {
        if script.states().len() != 9
            || script.events().len() != 22
            || script
                .events()
                .iter()
                .enumerate()
                .any(|(i, &pc)| (pc != 0) != matches!(i, 0 | 13))
        {
            return Err(invalid("expected LC mission 6 script"));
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
            handle: RADAR - 1,
            registered: [false; 2],
            outcome: None,
            message: None,
            balance: None,
            cleared: false,
            payout: None,
        };
        for i in (0..=3).chain(29..=32) {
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
        if let Some(p) = inputs.radar
            && self.host.at(p.x.into(), p.y.into())? != p
        {
            return Err(invalid("LC6 radar below surface"));
        }
        let mut next = self.clone();
        let h = &mut next.host;
        h.tick = h
            .tick
            .checked_add(1)
            .ok_or_else(|| invalid("LC6 tick overflow"))?;
        h.inputs = inputs;
        next.instance.tick(h)?;
        next.instance
            .mission_timers(h, h.tick.into(), |h| &h.timers)?;
        let effects = std::mem::take(&mut h.events);
        *self = next;
        Ok(effects)
    }
    pub fn finish(&mut self, cash: u32) -> io::Result<[i32; 4]> {
        if self.outcome().is_none() || self.host.balance.is_some() {
            return Err(invalid("unexpected LC6 teardown"));
        }
        let mut next = self.clone();
        next.host.balance = Some(word(cash)?);
        next.instance.event(13, &[], &mut next.host)?;
        let payout = next
            .host
            .payout
            .ok_or_else(|| invalid("missing LC6 payout"))?;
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
            archive.mission("!ds_lcmission6")?.0,
            archive.script("ds_lc_m0601")?,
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

    fn observations(m: &Mission) -> Inputs {
        Inputs {
            radar: m.point(0),
            guard_moving: Some(false),
            headquarters: true,
            lc_armed: 10,
            random: 0,
        }
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc6_guard_and_radar_rescue() -> io::Result<()> {
        let (m, s) = installed()?;
        let mut g = MissionRun::new(&s, &m)?;
        let mut i = observations(&m);
        i.radar = m.point(2);
        assert!(g.finish(0).is_err());
        let setup = g.step(i)?;
        assert!(setup.iter().any(|e| {
            matches!(e, Event::Deploy(u, None) if u.player == 0
                && u.hull == "UCSUCS" && u.parts[0].as_deref() == Some("UCSRADAR1")
                && u.shield == -1)
        }));
        until(&mut g, i, 44)?;
        assert_eq!(g.enabled(), [true, false, true]);
        let start = until(&mut g, i, 55)?;
        assert!(start.contains(&Event::MoveRadar(m.point(0).unwrap())));
        assert!(!start.contains(&Event::HoldRadar));
        i.radar = m.point(0);
        let guard = until(&mut g, i, 76)?;
        assert!(guard.contains(&Event::HoldRadar));
        assert!(guard.iter().any(|e| {
            matches!(e, Event::Deploy(u, to) if Some(u.at) == m.point(1)
                && *to == m.point(2) && u.hull == "UCSUHL3")
        }));
        i.guard_moving = Some(true);
        until(&mut g, i, 98)?;
        i.guard_moving = Some(false);
        assert!(until(&mut g, i, 109)?.contains(&Event::Ally { from: 0, to: 1 }));
        let release = until(&mut g, i, 210)?;
        assert!(release.contains(&Event::HoldGuard));
        assert!(release.contains(&Event::MapClicks(true)));
        assert_eq!(g.enabled(), [true; 3]);
        assert_eq!(g.timers(), [12210, 0, 0, 0]);

        // The two corners of the evacuation rectangle are inclusive.
        for (x, y, win) in [
            (72, 27, false),
            (73, 25, true),
            (76, 29, true),
            (77, 29, false),
            (74, 24, false),
            (75, 30, false),
        ] {
            i.radar = Some(Location {
                x,
                y,
                layer: Layer::Surface,
            });
            let mut variant = g.clone();
            until(&mut variant, i, 311)?;
            assert_eq!(variant.outcome(), win.then_some(true));
            if win {
                assert_eq!(variant.goals(), [1; 3]);
                assert_eq!(variant.campaign_message(), Some((5, 1)));
                assert_eq!(variant.finish(10000)?, [3, 10000, 0, 0]);
                assert!(variant.finish(10000).is_err());
            }
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc6_defeats_and_wave_scaling() -> io::Result<()> {
        let (m, s) = installed()?;
        let mut g = MissionRun::new(&s, &m)?;
        let i = observations(&m);
        until(&mut g, i, 167)?;
        assert_eq!(g.timers(), [12167, 0, 0, 0]);
        for (radar, headquarters) in [(None, true), (m.point(30), false)] {
            let mut variant = g.clone();
            let i = Inputs {
                radar,
                headquarters,
                ..i
            };
            until(&mut variant, i, 268)?;
            assert_eq!(variant.goals(), [2, 2, 0]);
            until(&mut variant, i, 319)?;
            assert_eq!(variant.outcome(), Some(false));
            assert_eq!(variant.campaign_message(), Some((5, 2)));
        }
        until(&mut g, i, 12166)?;
        for (random, lc_armed, n) in [(0, 4, 0), (1, 5, 9), (0, 10, 18), (1, 35, 39)] {
            let mut variant = g.clone();
            let events = variant.step(Inputs {
                random,
                lc_armed,
                ..i
            })?;
            let troops = events
                .iter()
                .filter_map(|e| match e {
                    Event::Deploy(u, None) => Some(u),
                    _ => None,
                })
                .collect::<Vec<_>>();
            assert_eq!(troops.len(), n);
            assert!(
                troops
                    .iter()
                    .all(|u| u.hull == "UCSUHL3" && u.shield == 2 && Some(u.at) == m.point(3))
            );
            let state = random.wrapping_mul(214013).wrapping_add(2531011);
            assert_eq!(events.first(), Some(&Event::Random(state)));
            let choice = (state >> 16) & 1;
            assert_eq!(
                events.last(),
                Some(&Event::Attack(m.point(29 + choice).unwrap()))
            );
            assert_eq!(variant.timers(), [24167, 0, 0, 0]);
        }
        Ok(())
    }
}
