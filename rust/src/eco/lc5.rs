//! DS LC campaign slot four on normal difficulty. Run the state and
//! timers on pre-combat observations and deliver event 12 for each lost
//! building after combat. Vehicle deaths do not notify this script.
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
    pub lc_units: u32,
    pub lc_buildings: u32,
    /// Vehicles counted by GetNumberOfUnits(0x200f).
    pub lc_armed: u32,
    pub neutral_buildings: u32,
    pub ucs_buildings: u32,
    /// LC surface exploration at points 0,1,2.
    pub explored: [bool; 3],
    pub random: u32,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Relation {
    Ally,
    Neutral,
    Enemy,
}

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
    ChooseEnemy {
        slot: u8,
        target: u8,
    },
    Diplomacy {
        from: u8,
        to: u8,
        relation: Relation,
    },
    Build {
        key: String,
        allowed: bool,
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
    outcome: Option<bool>,
    message: Option<(i32, i32)>,
    balance: Option<i32>,
    cleared: bool,
    payout: Option<[i32; 4]>,
}

fn word(v: u32) -> io::Result<i32> {
    i32::try_from(v).map_err(|_| invalid("LC5 input exceeds signed word"))
}

impl Host<'_> {
    fn at(&self, x: i32, y: i32) -> io::Result<Location> {
        if !(0..i32::from(self.mission.width())).contains(&x)
            || !(0..i32::from(self.mission.height())).contains(&y)
        {
            return Err(invalid("LC5 point outside map"));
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
            .ok_or_else(|| invalid(format!("missing LC5 point {n}")))
    }
}
impl Natives for Host<'_> {
    fn call(&mut self, n: u32, a: &[i32], _: &mut [i32]) -> io::Result<i32> {
        if self.events.len() >= 128 {
            return Err(invalid("too many LC5 requests"));
        }
        match (n, a) {
            (404, []) => return Ok(1),
            (1110, [OWNER, s @ (0 | 1 | 3)]) => return Ok(PLAYER + s),
            (1111, [OWNER]) => return word(self.tick),
            (1113, [OWNER, index @ 0..=3, next])
                if *next == 0 || *index == 0 && *next == 100 || *next > word(self.tick)? =>
            {
                self.timers[*index as usize] = *next as u32
            }
            (5, [limit @ 2..=3]) => {
                let r = self
                    .inputs
                    .random
                    .wrapping_mul(214013)
                    .wrapping_add(2531011);
                self.inputs.random = r;
                self.events.push(Event::Random(r));
                return Ok(((r >> 16) & 0x7fff) as i32 % limit);
            }
            (1072, [OWNER, 0..=2, key]) => {
                startup::text(self.script, *key)?;
            }
            (1108, [OWNER, i @ 0..=2, state @ 1..=2]) => self.goals[*i as usize] = *state as u8,
            (1109, [OWNER, i @ 0..=2, on @ 0..=1]) => self.enabled[*i as usize] = *on != 0,

            (1085, [OWNER, i @ 0..=2]) => return Ok(self.enabled[*i as usize].into()),
            (1114, [4, result @ 1..=2]) if self.message.is_none() => {
                self.message = Some((4, *result))
            }
            (1112, [OWNER, 0]) | (1088, [OWNER, 1]) if self.outcome.is_none() => {
                let win = n == 1088;
                if self.message != Some((4, if win { 1 } else { 2 })) {
                    return Err(invalid("inconsistent LC5 campaign result"));
                }
                self.outcome = Some(win);
            }
            (539, [NEUTRAL]) => return word(self.inputs.neutral_buildings),
            (539, [UCS]) => return word(self.inputs.ucs_buildings),
            (542, [LC]) => return word(self.inputs.lc_units),
            (539, [LC]) => return word(self.inputs.lc_buildings),
            (541, [LC, 0x200f]) => return word(self.inputs.lc_armed),
            (557, [p @ (LC | NEUTRAL | UCS), cash @ 0..=i32::MAX])
                if self.tick == 1 && self.balance.is_none() =>
            {
                self.events.push(Event::Funding {
                    slot: (p - PLAYER) as u8,
                    amount: *cash as u32,
                })
            }

            (519, [LC, on @ 0..=1]) => self.events.push(Event::MilitaryLimit(*on == 1)),
            (556, [LC]) => return self.balance.ok_or_else(|| invalid("missing LC5 balance")),
            (557, [LC, 0]) if self.balance.is_some() => self.cleared = true,
            (403, [0, 3, cash, 0, 0])
                if self.balance == Some(*cash) && self.cleared && self.payout.is_none() =>
            {
                self.payout = Some([3, *cash, 0, 0])
            }
            (532 | 533, [LC]) => {
                let start = self
                    .mission
                    .starts()
                    .iter()
                    .find(|s| i32::from(s.slot) == 3)
                    .ok_or_else(|| invalid("missing LC5 start"))?;
                return Ok(if n == 532 { start.y } else { start.x }.into());
            }
            (1080 | 1081, [OWNER, id @ (0..=6 | 10 | 11)]) => {
                let point = self.point(*id as u32)?;
                return Ok(if n == 1080 { point.y } else { point.x }.into());
            }

            (530, [LC, x, y]) => {
                let at = self.at(*x, *y)?;
                for i in 0..3 {
                    if self.point(i)? == at {
                        return Ok(self.inputs.explored[i as usize].into());
                    }
                }
                return Err(invalid("unexpected LC5 exploration query"));
            }
            (512, [LC]) => return Ok(8),
            (1096, [OWNER, 8, x, y, 0, r @ (20 | 40), 7]) => self.events.push(Event::Reveal {
                at: self.at(*x, *y)?,
                radius: *r as u16,
            }),
            (462, [LC | UCS, _, _, 0, ..]) => {
                let req = startup::decode_spawn(self.script, self.mission, a)?;
                self.handle = self
                    .handle
                    .checked_add(1)
                    .ok_or_else(|| invalid("LC5 handle overflow"))?;
                self.events.push(Event::Deploy(req, None));
                return Ok(self.handle);
            }
            (1212, [id, x, y, 0]) if *id == self.handle => {
                let at = self.at(*x, *y)?;
                let Some(Event::Deploy(s, dest)) = self.events.last_mut() else {
                    return Err(invalid("missing LC5 arrival"));
                };
                if s.player != 1 || dest.replace(at).is_some() {
                    return Err(invalid("invalid LC5 move order"));
                }
            }
            (493, [UCS, x, y, 0]) => self.events.push(Event::Attack(self.at(*x, *y)?)),
            (536, [p @ (NEUTRAL | UCS), on @ 0..=1]) => self.events.push(Event::EnemyAi {
                slot: (p - PLAYER) as u8,
                enabled: *on == 1,
            }),
            (490, [p @ (NEUTRAL | UCS), q @ (NEUTRAL | UCS)]) if p != q => {
                self.events.push(Event::ChooseEnemy {
                    slot: (p - PLAYER) as u8,
                    target: (q - PLAYER) as u8,
                })
            }
            (553..=555, [p @ (NEUTRAL | UCS | LC), q @ (NEUTRAL | UCS | LC)]) if p != q => {
                let relation = match n {
                    553 => Relation::Ally,
                    554 => Relation::Neutral,
                    _ => Relation::Enemy,
                };
                self.events.push(Event::Diplomacy {
                    from: (p - PLAYER) as u8,
                    to: (q - PLAYER) as u8,
                    relation,
                });
            }
            (506, [LC, key, on @ 0..=1]) if self.tick > 4 => {
                self.events.push(Event::Build {
                    key: startup::text(self.script, *key)?,
                    allowed: *on == 1,
                });
            }
            (411, [on @ 0..=1]) => self.events.push(Event::ViewMouse(*on == 1)),
            (412, [on @ 0..=1]) => self.events.push(Event::MapClicks(*on == 1)),
            (526, [LC, x, y, 20, 0 | 128 | 192, 10, 0, steps @ 1..=100, 0 | 1]) => {
                self.events.push(Event::Camera {
                    at: self.at(*x, *y)?,
                    steps: *steps as u32,
                })
            }
            (527, [LC, x, y, 20, 192, 10, 0]) => self.events.push(Event::Camera {
                at: self.at(*x, *y)?,
                steps: 0,
            }),
            (524, [LC]) => return Ok(42), // Name token for briefing text.
            // AI setup, permissions, film, presentation and VM references.
            (480 | 481 | 483 | 484 | 486 | 488 | 489 | 505..=508 | 535 | 560 | 561 | 1084, _)
                if self.tick <= 4 => {}
            (410 | 938 | 1070 | 1243 | 1244, _) => {}
            _ => {
                return Err(invalid(format!(
                    "unsupported LC5 native {n} at tick {}",
                    self.tick
                )));
            }
        }
        Ok(0)
    }
}

impl<'s> MissionRun<'s> {
    pub fn new(script: &'s Script, mission: &'s Mission) -> io::Result<Self> {
        if script.states().len() != 13
            || script.events().len() != 22
            || script
                .events()
                .iter()
                .enumerate()
                .any(|(i, &pc)| (pc != 0) != matches!(i, 0..=3 | 12 | 13))
        {
            return Err(invalid("expected LC mission 5 script"));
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
            handle: 0x1000,
            outcome: None,
            message: None,
            balance: None,
            cleared: false,
            payout: None,
        };
        for i in (0..=6).chain([10, 11]) {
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
            inputs.neutral_buildings,
            inputs.ucs_buildings,
            inputs.lc_armed,
        ] {
            word(v)?;
        }

        if inputs.lc_armed > inputs.lc_units {
            return Err(invalid("invalid LC5 armed count"));
        }
        let mut next = self.clone();
        let h = &mut next.host;
        h.tick = h
            .tick
            .checked_add(1)
            .ok_or_else(|| invalid("LC5 tick overflow"))?;
        h.inputs = inputs;
        next.instance.tick(h)?;
        next.instance
            .mission_timers(h, h.tick.into(), |h| &h.timers)?;
        let effects = std::mem::take(&mut h.events);
        *self = next;
        Ok(effects)
    }
    pub fn building_lost(&mut self) -> io::Result<()> {
        if self.outcome().is_some() {
            return Ok(());
        }
        if self.tick() == 0 {
            return Err(invalid("LC5 loss before startup"));
        }
        let mut next = self.clone();
        next.instance.event(12, &[0x1800], &mut next.host)?;
        if !next.host.events.is_empty() {
            return Err(invalid("unexpected LC5 loss effect"));
        }
        *self = next;
        Ok(())
    }
    pub fn finish(&mut self, cash: u32) -> io::Result<[i32; 4]> {
        if self.outcome().is_none() || self.host.balance.is_some() {
            return Err(invalid("unexpected LC5 teardown"));
        }
        let mut next = self.clone();
        next.host.balance = Some(word(cash)?);
        next.instance.event(13, &[], &mut next.host)?;
        let payout = next
            .host
            .payout
            .ok_or_else(|| invalid("missing LC5 payout"))?;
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
            archive.mission("!ds_lcmission5")?.0,
            archive.script("ds_lc_m0501")?,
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

    fn observed() -> Inputs {
        Inputs {
            lc_units: 6,
            lc_armed: 5,
            neutral_buildings: 37,
            ucs_buildings: 81,
            explored: [true, false, false],
            ..Inputs::default()
        }
    }
    fn deployments(e: &Events) -> Vec<(&Spawn, Option<Location>)> {
        e.iter()
            .filter_map(|ev| match ev {
                Event::Deploy(s, to) => Some((s, *to)),
                _ => None,
            })
            .collect()
    }
    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc5_contact_and_alliance() -> io::Result<()> {
        let (map, script) = installed()?;
        let mut g = MissionRun::new(&script, &map)?;
        let mut i = Inputs {
            explored: [false; 3],
            ..observed()
        };
        assert!(g.building_lost().is_err());
        assert!(g.step(Inputs { lc_armed: 8, ..i }).is_err());
        assert_eq!(g.tick(), 0);
        let first = g.step(i)?;
        for (slot, amount) in [(0, 40_000), (1, 80_000), (3, 5000)] {
            assert!(first.contains(&Event::Funding { slot, amount }));
        }
        assert!(first.contains(&Event::MilitaryLimit(false)));
        let opening = until(&mut g, i, 4)?;
        let company = deployments(&opening);
        assert_eq!(company.len(), 5);
        for (n, (u, to)) in company.into_iter().enumerate() {
            assert_eq!(
                (u.player, u.hull.as_str(), u.shield, to),
                (3, "LCUCR1", 0, None)
            );
            assert_eq!(u.parts[0].as_deref(), Some("LCWHL2"));
            assert_eq!(
                u.parts[2].as_deref(),
                Some(if n == 4 { "LCBANNER" } else { "LCWSL2" })
            );
        }
        assert!(until(&mut g, i, 95)?.contains(&Event::MapClicks(true)));
        until(&mut g, i, 106)?;
        assert_eq!(g.enabled(), [true, false, false]);
        for n in 0..3 {
            i.explored = [false; 3];
            i.explored[n] = true;
            let mut branch = g.clone();
            until(&mut branch, i, 146)?;
            assert_eq!(branch.goals(), [0; 3]);
            let found = branch.step(i)?;
            assert!(found.contains(&Event::Diplomacy {
                from: 3,
                to: 0,
                relation: Relation::Ally
            }));
            assert_eq!(branch.goals(), [1, 0, 0]);
            let tanks = deployments(&found);
            assert_eq!(tanks.len(), 4);
            for (n, (s, to)) in tanks.into_iter().enumerate() {
                assert_eq!((s.player, Some(s.at), to), (1, map.point(3), map.point(4)));
                assert_eq!(
                    s.parts[2].as_deref(),
                    Some(if n == 3 { "UCSBANNER" } else { "UCSWSSP1" })
                );
            }
            assert_eq!(branch.timers(), [0, 0, 0, 647]);
            let opening = until(&mut branch, i, 654)?;
            assert_eq!(branch.timers(), [100, 0, 3054, 0]);
            assert!(
                opening
                    .iter()
                    .any(|e| matches!(e,Event::Build{key,allowed:true} if key=="LCBBF"))
            );
            assert_eq!(branch.enabled(), [true; 3]);
            assert!(until(&mut branch, i, 860)?.contains(&Event::MapClicks(true)));
            assert!(until(&mut branch, i, 3054)?.contains(&Event::EnemyAi {
                slot: 1,
                enabled: true
            }));
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc5_loss_gated_polls_and_payment() -> io::Result<()> {
        let (map, script) = installed()?;
        let mut g = MissionRun::new(&script, &map)?;
        let i = observed();
        until(&mut g, i, 4)?;
        let mut early = g.clone();
        early.building_lost()?;
        let mut lost = Inputs {
            neutral_buildings: 9,
            ..i
        };
        until(&mut early, lost, 700)?;
        assert_eq!(early.goals(), [1, 0, 2]);
        assert_eq!(early.timers(), [0, 0, 3013, 0]);
        until(&mut early, lost, 778)?;
        assert_eq!(early.outcome(), Some(false));
        assert_eq!(early.campaign_message(), Some((4, 2)));
        assert_eq!(early.finish(7)?, [3, 7, 0, 0]);

        until(&mut g, i, 900)?;
        lost.lc_units = 0;
        lost.lc_armed = 0;
        let mut idle = g.clone();
        until(&mut idle, lost, 3000)?;
        assert_eq!(idle.goals(), [1, 0, 0]);
        for (neutral_buildings, lc_units, lc_buildings, ucs_buildings, result) in [
            (9, 1, 0, 0, Some(false)),
            (10, 0, 0, 0, Some(false)),
            (10, 1, 0, 0, Some(true)),
            (10, 0, 1, 0, Some(true)),
            (37, 1, 0, 1, None),
        ] {
            let mut check = g.clone();
            let inputs = Inputs {
                neutral_buildings,
                lc_units,
                lc_buildings,
                ucs_buildings,
                lc_armed: 0,
                ..i
            };
            check.building_lost()?;
            until(&mut check, inputs, 999)?;
            assert_eq!(check.timers(), [100, 10819, 3013, 0]);
            check.step(inputs)?;
            if result.is_some() {
                assert_eq!(check.timers(), [0, 0, 3013, 0]);
            }
            until(&mut check, inputs, 1340)?;
            assert_eq!(check.outcome(), None);
            check.step(inputs)?;
            assert_eq!(check.outcome(), result);
            if result == Some(true) {
                assert_eq!(check.goals(), [1; 3]);
                assert_eq!(check.campaign_message(), Some((4, 1)));
                assert!(check.finish(u32::MAX).is_err());
                assert_eq!(check.finish(5000)?, [3, 5000, 0, 0]);
                assert!(check.finish(1).is_err());
            }
        }
        Ok(())
    }
    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc5_wave_counts_and_orders() -> io::Result<()> {
        let (map, script) = installed()?;
        let mut g = MissionRun::new(&script, &map)?;
        until(&mut g, observed(), 10818)?;
        assert_eq!(g.timers(), [100, 10819, 0, 0]);
        for (random, armed, pairs) in [(0, 0, 2), (1, 5, 2), (2, 8, 3), (3, 21, 9), (4, 100, 19)] {
            let mut wave = g.clone();
            let events = wave.step(Inputs {
                random,
                lc_units: armed,
                lc_armed: armed,
                ..observed()
            })?;
            let draw = |r: u32| r.wrapping_mul(214013).wrapping_add(2531011);
            let from = draw(random);
            let attack = draw(from);
            assert_eq!(&events[..2], &[Event::Random(from), Event::Random(attack)]);
            let source = map.point(10 + ((from >> 16) & 1));
            let target = map.point(4 + ((attack >> 16) & 0x7fff) % 3).unwrap();
            assert_eq!(events.last(), Some(&Event::Attack(target)));
            let requests = deployments(&events);
            assert_eq!(requests.len(), 3 * pairs + 5);
            for (i, (s, to)) in requests.iter().enumerate() {
                let banner = i == pairs * 2;
                assert_eq!((s.player, s.shield, *to), (1, 0, None));
                assert_eq!(Some(s.at), if banner { map.point(10) } else { source });
                if i < pairs * 2 {
                    assert_eq!(s.hull, if i % 2 == 0 { "UCSUHL3" } else { "UCSUA31" });
                } else if banner {
                    assert_eq!(s.parts[2].as_deref(), Some("UCSBANNER"));
                } else {
                    assert_eq!(s.hull, "UCSUBL2");
                    assert_eq!(
                        s.parts[2].as_deref(),
                        Some(if i + 1 == requests.len() {
                            "UCSBANNER"
                        } else {
                            "UCSWSSP2"
                        })
                    );
                }
            }
            assert_eq!(wave.timers(), [100, 20819, 0, 0]);
        }
        Ok(())
    }
}
