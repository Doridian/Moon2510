//! Interpreter adapter for the three LC8 attack lanes. Only observations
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
    pub lc_buildings: u32,
    pub lc_armed: u32,
    pub ucs_buildings: u32,
    pub ucs_armed: u32,
    pub ucs_units: u32,
    pub random: u32,
}

#[derive(Clone, Debug, Eq, PartialEq)]
pub enum Event {
    Deploy(Spawn),
    Attack(Location),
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
    timers: [u32; 5],
    inputs: Inputs,
    events: Events,
    goals: [u8; 2],
    enabled: [bool; 2],
    handle: i32,
    outcome: Option<bool>,
    message: Option<(i32, i32)>,
    balance: Option<i32>,
    cleared: bool,
    payout: Option<[i32; 4]>,
}

fn word(v: u32) -> io::Result<i32> {
    i32::try_from(v).map_err(|_| invalid("LC8 input exceeds signed word"))
}

impl Host<'_> {
    fn at(&self, x: i32, y: i32, l: i32) -> io::Result<Location> {
        if !(0..i32::from(self.mission.width())).contains(&x)
            || !(0..i32::from(self.mission.height())).contains(&y)
        {
            return Err(invalid("invalid LC8 destination"));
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
            return Err(invalid("too many LC8 requests"));
        }
        match (n, a) {
            (404, []) => return Ok(1),
            (1110, [OWNER, s @ (1 | 3)]) => return Ok(PLAYER + s),
            (1111, [OWNER]) => return word(self.tick),

            (1113, [OWNER, i @ 1..=4, next @ 0..=i32::MAX]) => {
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
            (1107, [OWNER, i @ 0..=1]) => return Ok(self.goals[*i as usize].into()),
            (1072, [OWNER, 0..=1, key]) => {
                startup::text(self.script, *key)?;
            }
            (1108, [OWNER, i @ 0..=1, state @ 1..=2]) => self.goals[*i as usize] = *state as u8,
            (1109, [OWNER, i @ 0..=1, on @ 0..=1]) => self.enabled[*i as usize] = *on != 0,

            (1114, [7, result @ 1..=2]) if self.message.is_none() => {
                self.message = Some((7, *result))
            }
            (1112, [OWNER, 0]) | (1088, [OWNER, 1]) if self.outcome.is_none() => {
                let win = n == 1088;
                if self.message != Some((7, if win { 1 } else { 2 })) {
                    return Err(invalid("inconsistent LC8 campaign result"));
                }
                self.outcome = Some(win);
            }

            (539, [UCS]) => return word(self.inputs.ucs_buildings),
            (539, [LC]) => return word(self.inputs.lc_buildings),
            (542, [UCS]) => return word(self.inputs.ucs_units),
            (541, [LC, 0x200f]) => return word(self.inputs.lc_armed),
            (541, [UCS, 0x200f]) => return word(self.inputs.ucs_armed),
            (557, [LC, 10000]) if self.tick == 1 => {}
            (556, [LC]) => return self.balance.ok_or_else(|| invalid("missing LC8 balance")),
            (557, [LC, 0]) if self.balance.is_some() => self.cleared = true,
            (403, [0, 3, cash, 0, 0])
                if self.balance == Some(*cash) && self.cleared && self.payout.is_none() =>
            {
                self.payout = Some([3, *cash, 0, 0])
            }
            (532 | 533, [p @ LC]) => {
                let start = self
                    .mission
                    .starts()
                    .iter()
                    .find(|s| i32::from(s.slot) == p - PLAYER)
                    .ok_or_else(|| invalid("missing LC8 start"))?;
                return Ok(if n == 532 { start.y } else { start.x }.into());
            }
            (1080 | 1081, [OWNER, i @ (0..=7 | 10..=13)]) => {
                let p = self
                    .mission
                    .point(*i as u32)
                    .ok_or_else(|| invalid("missing LC8 point"))?;
                return Ok(if n == 1080 { p.y } else { p.x }.into());
            }
            (462, [UCS, _, _, 0..=1, ..]) => {
                let req = startup::decode_spawn(self.script, self.mission, a)?;
                self.handle = self
                    .handle
                    .checked_add(1)
                    .ok_or_else(|| invalid("LC8 handle overflow"))?;
                self.inputs.ucs_armed = self
                    .inputs
                    .ucs_armed
                    .checked_add(1)
                    .ok_or_else(|| invalid("LC8 count overflow"))?;
                self.events.push(Event::Deploy(req));
                return Ok(self.handle);
            }
            (1210, [id, x, y, l @ 0..=1]) if *id == self.handle && *id >= 4096 => {
                self.events.push(Event::Attack(self.at(*x, *y, *l)?))
            }
            (493 | 494, [UCS, x, y, 0]) => self.events.push(Event::Attack(self.at(*x, *y, 0)?)),
            (536, [UCS, on @ 0..=1]) => self.events.push(Event::EnemyAi(*on != 0)),
            (411, [on @ 0..=1]) => self.events.push(Event::Controls(*on != 0)),
            (412, [0..=1]) | (535, [UCS, 16384, 1]) => {}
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
                | 505..=506
                | 526
                | 527
                | 535
                | 560
                | 561
                | 1084,
                _,
            ) if self.tick <= 3 => {}
            (410 | 811 | 938 | 1070 | 1243 | 1244, _) => {}
            _ => {
                return Err(invalid(format!(
                    "unsupported LC8 native {n} at tick {}",
                    self.tick
                )));
            }
        }
        Ok(0)
    }
}

impl<'s> MissionRun<'s> {
    pub fn new(script: &'s Script, mission: &'s Mission) -> io::Result<Self> {
        if script.states().len() != 8
            || script.events().len() != 22
            || script
                .events()
                .iter()
                .enumerate()
                .any(|(i, &pc)| (pc != 0) != matches!(i, 1..=4 | 11..=13))
        {
            return Err(invalid("expected LC mission 8 script"));
        }
        let host = Host {
            script,
            mission,
            tick: 0,
            timers: [0; 5],
            inputs: Inputs::default(),
            events: Vec::new(),
            goals: [0; 2],
            enabled: [false; 2],
            handle: 4095,
            outcome: None,
            message: None,
            balance: None,
            cleared: false,
            payout: None,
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
    pub fn timers(&self) -> [u32; 4] {
        let [_, a, b, c, d] = self.host.timers;
        [a, b, c, d]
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
            .ok_or_else(|| invalid("LC8 tick overflow"))?;
        h.inputs = inputs;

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
    pub fn finish(&mut self, cash: u32) -> io::Result<[i32; 4]> {
        if self.outcome().is_none() || self.host.balance.is_some() {
            return Err(invalid("unexpected LC8 teardown"));
        }
        let mut next = self.clone();
        next.host.balance = Some(word(cash)?);
        next.instance.event(13, &[], &mut next.host)?;
        let payout = next
            .host
            .payout
            .ok_or_else(|| invalid("missing LC8 payout"))?;
        *self = next;
        Ok(payout)
    }
}

#[test]
#[ignore = "set MOON_WD to the installed WDFiles directory"]
fn installed_lc8_oracle() -> io::Result<()> {
    let a =
        crate::archive::Archive::open(std::path::Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
    let (map, _) = a.mission("!ds_lcmission8")?;
    let s = a.script("ds_lc_m0801")?;
    let mut game = MissionRun::new(&s, &map)?;
    let mut loss = game.clone();
    for _ in 1..=44 {
        loss.step(Inputs::default())?;
    }
    loss.casualty(true)?;
    while loss.tick() < 96 {
        loss.step(Inputs::default())?;
    }
    assert_eq!(loss.outcome(), Some(false));
    assert_eq!(loss.goals(), [2, 0]);
    let input = Inputs {
        lc_buildings: 1,
        lc_armed: 24,
        ..Inputs::default()
    };
    while game.tick() < 90092 {
        game.step(input)?;
    }
    let mut late = game.clone();
    game.casualty(false)?;
    game.step(input)?;
    assert_eq!(game.outcome(), Some(true));
    assert_eq!(game.finish(4321)?, [3, 4321, 0, 0]);
    while late.tick() < 108000 {
        late.step(input)?;
    }
    assert_eq!(late.timers(), [0, 0, 0, 90000]);
    assert_eq!(late.outcome(), None);
    late.casualty(false)?;
    for _ in 0..21 {
        late.step(input)?;
    }
    assert_eq!(late.outcome(), Some(true));
    Ok(())
}
