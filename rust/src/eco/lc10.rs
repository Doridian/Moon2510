//! Interpreter adapter for the LC finale. Only observations
//! and typed requests cross the boundary. All gameplay runs in the world.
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
const UCS: i32 = 257;
const LC: i32 = PLAYER + 3;

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Inputs {
    pub missiles: [Option<Location>; 3],
    pub lc_buildings: u32,
    pub ucs_buildings: u32,
    pub lc_armed: u32,

    pub ucs_armed: u32,

    pub random: u32,
}

#[derive(Clone, Debug, Eq, PartialEq)]
pub enum Event {
    Deploy(Spawn),
    Attack(Location),
    Route(Location),
    Strike(Location),
    Controls(bool),
    EnemyAi(bool),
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
    timers: [u32; 8],
    inputs: Inputs,
    events: Events,
    goals: [u8; 2],
    enabled: [bool; 2],
    handle: i32,
    outcome: Option<bool>,
    message: Option<(i32, i32)>,
    identified: [i32; 3],
    loss: Option<(i32, Location)>,
    counters: [i32; 4],
}

fn word(v: u32) -> io::Result<i32> {
    i32::try_from(v).map_err(|_| invalid("LC10 input exceeds signed word"))
}

impl Host<'_> {
    fn at(&self, x: i32, y: i32, l: i32) -> io::Result<Location> {
        if !(0..i32::from(self.mission.width())).contains(&x)
            || !(0..i32::from(self.mission.height())).contains(&y)
        {
            return Err(invalid("invalid LC10 destination"));
        }
        Ok(Location {
            x: x as u16,
            y: y as u16,
            layer: if l == 0 {
                Layer::Surface
            } else {
                Layer::Tunnel
            },
        })
    }
}
impl Natives for Host<'_> {
    fn call(&mut self, n: u32, a: &[i32], _: &mut [i32]) -> io::Result<i32> {
        if self.events.len() >= 128 {
            return Err(invalid("too many LC10 requests"));
        }
        match (n, a) {
            (404, []) => return Ok(1),
            (1110, [OWNER, s @ 0..=3]) => return Ok(PLAYER + s),
            (1111, [OWNER]) => return word(self.tick),

            (1113, [OWNER, i @ 0..=7, next @ 0..=i32::MAX]) => {
                self.timers[*i as usize] = *next as u32
            }
            (5, [limit @ (6 | 8)]) => {
                let r = self
                    .inputs
                    .random
                    .wrapping_mul(214013)
                    .wrapping_add(2531011);
                self.inputs.random = r;
                self.events.push(Event::Random(r));
                return Ok(((r >> 16) & 0x7fff) as i32 % limit);
            }
            (1107, [OWNER, i @ 0..=1]) => return Ok(self.goals[*i as usize].into()),
            (1072, [OWNER, 0..=1, key]) => {
                startup::text(self.script, *key)?;
            }
            (1108, [OWNER, i @ 0..=1, state @ 1..=2]) => self.goals[*i as usize] = *state as u8,
            (1109, [OWNER, i @ 0..=1, on @ 0..=1]) => self.enabled[*i as usize] = *on != 0,

            (1114, [9, code @ (2 | 4)]) if self.message.is_none() => {
                self.message = Some((9, *code))
            }
            (1112, [OWNER, 0]) if self.message.is_some() => {
                self.outcome = Some(self.message == Some((9, 4)))
            }
            (550, [LC, i @ 0..=2, h]) if self.tick == 90400 && *h == self.handle => {
                self.identified[*i as usize] = *h
            }
            (548, [LC, i @ 0..=2]) => {
                return Ok(if self.inputs.missiles[*i as usize].is_some() {
                    self.identified[*i as usize]
                } else {
                    0
                });
            }
            (66 | 67, [id]) => {
                let pos = if *id == 2000 {
                    self.loss.map(|(_, at)| at)
                } else {
                    self.identified
                        .iter()
                        .position(|v| *v == *id)
                        .and_then(|i| self.inputs.missiles[i])
                }
                .ok_or_else(|| invalid("missing LC10 tracked position"))?;
                return Ok(if n == 66 { pos.y } else { pos.x }.into());
            }
            (124, [2000]) => {
                return self
                    .loss
                    .map(|v| v.0)
                    .ok_or_else(|| invalid("missing LC10 casualty"));
            }
            (511, [LC]) => return Ok(3),
            (512, [LC]) => return Ok(8),
            (551, [LC, n @ 6..=9]) => return Ok(self.counters[*n as usize - 6]),
            (552, [LC, n @ 6..=9, v @ 1..=84]) => self.counters[*n as usize - 6] = *v,
            (539, [LC]) => return word(self.inputs.lc_buildings),
            (539, [UCS]) => return word(self.inputs.ucs_buildings),
            (541, [LC, 0x200f]) => return word(self.inputs.lc_armed),
            (541, [UCS, 0x200f]) => return word(self.inputs.ucs_armed),
            (557, [LC, 5000] | [UCS, 999999]) if self.tick == 1 => {}
            (1212, [h, x, y, 0]) if self.handle == *h => {
                self.events.push(Event::Route(self.at(*x, *y, 0)?))
            }
            (1210, [h, x, y, 0]) if self.handle == *h => {
                self.events.push(Event::Strike(self.at(*x, *y, 0)?))
            }
            (1208 | 1222 | 1223 | 1218, [h]) if self.handle == *h => {}
            (1096, [OWNER, 8, x, y, 0, 40, 7]) => {
                self.events.push(Event::Strike(self.at(*x, *y, 0)?))
            }
            (536, [256, 0] | [258, 1]) => {}
            (490 | 555, [256 | 258, UCS]) | (553, [LC, 256 | 258] | [258, 256])
                if self.tick == 405 => {}
            (532 | 533, [p @ 258]) => {
                let start = self
                    .mission
                    .starts()
                    .iter()
                    .find(|s| i32::from(s.slot) == p - PLAYER)
                    .ok_or_else(|| invalid("missing LC10 start"))?;
                return Ok(if n == 532 { start.y } else { start.x }.into());
            }
            (1080 | 1081, [OWNER, i @ 0..=53]) => {
                let p = self
                    .mission
                    .point(*i as u32)
                    .ok_or_else(|| invalid("missing LC10 point"))?;
                return Ok(if n == 1080 { p.y } else { p.x }.into());
            }
            (462, [UCS | LC | PLAYER, _, _, 0 | 1, ..]) => {
                let req = startup::decode_spawn(self.script, self.mission, a)?;
                self.handle = self
                    .handle
                    .checked_add(1)
                    .ok_or_else(|| invalid("LC10 handle overflow"))?;
                self.events.push(Event::Deploy(req));
                return Ok(self.handle);
            }
            (493, [UCS, x, y, 0]) => self.events.push(Event::Attack(self.at(*x, *y, 0)?)),
            (536, [UCS, on @ 0..=1]) => self.events.push(Event::EnemyAi(*on != 0)),
            (411, [on @ 0..=1]) => self.events.push(Event::Controls(*on != 0)),
            (412, [0..=1]) => {}
            (524, [LC]) => return Ok(42), // Name token for briefing text.
            // AI setup, permissions, film, presentation and VM references.
            (
                473
                | 480
                | 481
                | 483
                | 484
                | 486
                | 488
                | 489
                | 505..=507
                | 526
                | 527
                | 535
                | 560
                | 561
                | 1084,
                _,
            ) if self.tick <= 22 => {}
            (410 | 526 | 811 | 938 | 1070 | 1243 | 1244, _) => {}
            _ => {
                return Err(invalid(format!(
                    "unsupported LC10 native {n} at tick {}",
                    self.tick
                )));
            }
        }
        Ok(0)
    }
}

impl<'s> MissionRun<'s> {
    pub fn new(script: &'s Script, mission: &'s Mission) -> io::Result<Self> {
        if script.states().len() != 19
            || script.events().len() != 22
            || script
                .events()
                .iter()
                .enumerate()
                .any(|(i, &pc)| (pc != 0) != matches!(i, 0..=7 | 11..=12))
        {
            return Err(invalid("expected LC mission 10 script"));
        }
        let host = Host {
            script,
            mission,
            tick: 0,
            timers: [0; 8],
            inputs: Inputs::default(),
            events: Vec::new(),
            goals: [0; 2],
            enabled: [false; 2],
            handle: 4095,
            outcome: None,
            message: None,
            identified: [0; 3],
            loss: None,
            counters: [0; 4],
        };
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
    pub fn timers(&self) -> [u32; 8] {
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

        let mut next = self.clone();
        let h = &mut next.host;
        h.tick = h
            .tick
            .checked_add(1)
            .ok_or_else(|| invalid("LC10 tick overflow"))?;
        h.inputs = inputs;

        next.instance.tick(h)?;
        next.instance
            .mission_timers(h, h.tick.into(), |h| &h.timers)?;
        let effects = std::mem::take(&mut h.events);
        *self = next;
        Ok(effects)
    }
    pub fn losses(&self) -> [u8; 4] {
        self.host.counters.map(|x| x as u8)
    }
    pub fn casualty(&mut self, building: bool, lc: bool, at: Location) -> io::Result<()> {
        if self.outcome().is_none() {
            let mut next = self.clone();
            next.host.loss = Some((if lc { 3 } else { 1 }, at));
            next.instance
                .event(11 + usize::from(building), &[2000], &mut next.host)?;
            next.host.loss = None;
            *self = next;
        }
        Ok(())
    }
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_lc10_oracle() -> io::Result<()> {
    let a =
        crate::archive::Archive::open(std::path::Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
    let (m, _) = a.mission("!ds_lcmission10")?;
    let s = a.script("ds_lc_m1001")?;
    let mut vm = MissionRun::new(&s, &m)?;
    let mut obs = Inputs {
        lc_buildings: 84,
        ucs_buildings: 592,
        lc_armed: 16,
        ucs_armed: 74,
        ..Inputs::default()
    };
    for t in 1..=517 {
        vm.step(obs)?;
        if t == 510 {
            for _ in 0..11 {
                vm.casualty(true, true, m.point(50).unwrap())?;
                obs.lc_buildings -= 1;
            }
        }
    }
    assert_eq!(vm.losses(), [11, 0, 0, 0]);
    assert_eq!(vm.goals(), [2, 0]);
    for (lc, ucs) in [(0, 8), (8, 0)] {
        let mut branch = vm.clone();
        let input = Inputs {
            lc_buildings: lc,
            ucs_buildings: ucs,
            ..obs
        };
        branch.casualty(true, lc == 0, m.point(51).unwrap())?;
        for _ in 518..=669 {
            branch.step(input)?;
        }
        assert_eq!(
            branch.campaign_message(),
            Some((9, if lc == 0 { 2 } else { 4 }))
        );
    }
    for t in 518..=91789 {
        if t == 90609 {
            // Once all recorded ED tanks have been lost, state 12
            // still waits for a live one to enter the trigger rectangle.
            let mut stalled = vm.clone();
            for _ in 0..3 {
                stalled.casualty(false, false, m.point(0).unwrap())?;
            }
            for _ in t..=210000 {
                stalled.step(obs)?;
            }
            assert_eq!(stalled.instance.variables()[0], 12);
            assert_eq!(stalled.timers(), [0; 8]);
            assert_eq!(stalled.outcome(), None);
            assert_eq!(stalled.campaign_message(), None);
            obs.missiles[1] = m.point(39);
        }
        let req = vm.step(obs)?;
        let n = req.iter().filter(|e| matches!(e, Event::Deploy(_))).count();
        match t {
            8517 => assert_eq!(n, 32),
            15517 => assert_eq!(n, 10),
            90000 => assert_eq!(n, 32),
            90400 => assert_eq!(n, 21),
            _ => {}
        }
    }
    assert_eq!(vm.goals(), [2, 1]);
    assert_eq!(vm.campaign_message(), Some((9, 4)));
    assert_eq!(vm.outcome(), Some(true));
    Ok(())
}
