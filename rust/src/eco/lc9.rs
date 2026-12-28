//! Interpreter adapter for the Golan mission. Only observations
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
    pub ions: [bool; 3],
    pub tech: Option<Location>,
    pub hq: bool,
    pub disabled: bool,
    pub lc_armed: u32,

    pub ucs_armed: u32,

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
    timers: [u32; 4],
    inputs: Inputs,
    events: Events,
    goals: [u8; 5],
    enabled: [bool; 5],
    handle: i32,
    outcome: Option<bool>,
    message: Option<(i32, i32)>,
    balance: Option<i32>,
    cleared: bool,
    payout: Option<[i32; 4]>,
}

fn word(v: u32) -> io::Result<i32> {
    i32::try_from(v).map_err(|_| invalid("LC9 input exceeds signed word"))
}

impl Host<'_> {
    fn at(&self, x: i32, y: i32, l: i32) -> io::Result<Location> {
        if !(0..i32::from(self.mission.width())).contains(&x)
            || !(0..i32::from(self.mission.height())).contains(&y)
        {
            return Err(invalid("invalid LC9 destination"));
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
            return Err(invalid("too many LC9 requests"));
        }
        match (n, a) {
            (404, []) => return Ok(1),
            (1110, [OWNER, s @ (0 | 1 | 3)]) => return Ok(PLAYER + s),
            (1111, [OWNER]) => return word(self.tick),

            (1113, [OWNER, i @ 0..=3, next @ 0..=i32::MAX]) => {
                self.timers[*i as usize] = *next as u32
            }
            (5, [limit @ 4]) => {
                let r = self
                    .inputs
                    .random
                    .wrapping_mul(214013)
                    .wrapping_add(2531011);
                self.inputs.random = r;
                self.events.push(Event::Random(r));
                return Ok(((r >> 16) & 0x7fff) as i32 % limit);
            }
            (1107, [OWNER, i @ 0..=4]) => return Ok(self.goals[*i as usize].into()),
            (1072, [OWNER, 0..=4, key]) => {
                startup::text(self.script, *key)?;
            }
            (1108, [OWNER, i @ 0..=4, state @ 1..=2]) => self.goals[*i as usize] = *state as u8,
            (1109, [OWNER, i @ 0..=4, on @ 0..=1]) => self.enabled[*i as usize] = *on != 0,

            (1114, [8, result @ 1..=2]) if self.message.is_none() => {
                self.message = Some((8, *result))
            }
            (1112, [OWNER, 0]) | (1088, [OWNER, 1]) if self.outcome.is_none() => {
                let win = n == 1088;
                if self.message != Some((8, if win { 1 } else { 2 })) {
                    return Err(invalid("inconsistent LC9 campaign result"));
                }
                self.outcome = Some(win);
            }

            (1093, [OWNER, x, y, 0]) => {
                let p = self.at(*x, *y, 0)?;
                if self.tick == 1 {
                    let index = (0..4)
                        .find(|&n| self.mission.point(n) == Some(p))
                        .ok_or_else(|| invalid("unknown LC9 tracked object"))?;
                    return Ok(2000 + index as i32);
                }
                if self.mission.point(10) != Some(p) {
                    return Err(invalid("unknown LC9 objective tile"));
                }
                return Ok(if self.inputs.hq { 2004 } else { 0 });
            }
            (550, [LC, i @ 0..=3, id]) if self.tick == 1 && *id == 2000 + i => {}
            (548, [LC, i @ 0..=3]) => {
                let alive = if *i == 3 {
                    self.inputs.tech.is_some()
                } else {
                    self.inputs.ions[*i as usize]
                };
                return Ok(if alive { 2000 + i } else { 0 });
            }
            (66 | 67, [2003]) => {
                let p = self
                    .inputs
                    .tech
                    .ok_or_else(|| invalid("missing LC9 technician"))?;
                return Ok(if n == 66 { p.y } else { p.x }.into());
            }
            (66 | 67, [0]) => return Ok(0),
            (70, [2004]) => return Ok(if self.inputs.disabled { 8 } else { 0 }),
            (123, [2004]) => return Ok(1),
            (88, [2003, key]) => {
                startup::text(self.script, *key)?;
            }
            (506, [LC, key, 1])
                if self.tick == 72000 && startup::text(self.script, *key)? == "LCBART" => {}
            (553, [LC, PLAYER]) if self.tick == 34 => {}
            (536, [PLAYER, 1]) => {}
            (541, [LC, 0x200f]) => return word(self.inputs.lc_armed),
            (541, [UCS, 0x200f]) => return word(self.inputs.ucs_armed),
            (557, [LC, 2000]) | (557, [UCS, 600000]) if self.tick == 1 => {}
            (556, [LC]) => return self.balance.ok_or_else(|| invalid("missing LC9 balance")),
            (557, [LC, 0]) if self.balance.is_some() => self.cleared = true,
            (403, [0, 3, cash, 0, 0])
                if self.balance == Some(*cash) && self.cleared && self.payout.is_none() =>
            {
                self.payout = Some([3, *cash, 0, 0])
            }
            (532 | 533, [p @ (LC | PLAYER)]) => {
                let start = self
                    .mission
                    .starts()
                    .iter()
                    .find(|s| i32::from(s.slot) == p - PLAYER)
                    .ok_or_else(|| invalid("missing LC9 start"))?;
                return Ok(if n == 532 { start.y } else { start.x }.into());
            }
            (1080 | 1081, [OWNER, i @ 0..=13]) => {
                let p = self
                    .mission
                    .point(*i as u32)
                    .ok_or_else(|| invalid("missing LC9 point"))?;
                return Ok(if n == 1080 { p.y } else { p.x }.into());
            }
            (462, [UCS | LC, _, _, 0, ..]) => {
                let req = startup::decode_spawn(self.script, self.mission, a)?;
                self.handle = self
                    .handle
                    .checked_add(1)
                    .ok_or_else(|| invalid("LC9 handle overflow"))?;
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
                    "unsupported LC9 native {n} at tick {}",
                    self.tick
                )));
            }
        }
        Ok(0)
    }
}

impl<'s> MissionRun<'s> {
    pub fn new(script: &'s Script, mission: &'s Mission) -> io::Result<Self> {
        if script.states().len() != 6
            || script.events().len() != 22
            || script
                .events()
                .iter()
                .enumerate()
                .any(|(i, &pc)| (pc != 0) != matches!(i, 0..=3 | 11..=13))
        {
            return Err(invalid("expected LC mission 9 script"));
        }
        let host = Host {
            script,
            mission,
            tick: 0,
            timers: [0; 4],
            inputs: Inputs::default(),
            events: Vec::new(),
            goals: [0; 5],
            enabled: [false; 5],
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
    pub fn goals(&self) -> [u8; 5] {
        self.host.goals
    }
    pub fn enabled(&self) -> [bool; 5] {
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

        let mut next = self.clone();
        let h = &mut next.host;
        h.tick = h
            .tick
            .checked_add(1)
            .ok_or_else(|| invalid("LC9 tick overflow"))?;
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
            return Err(invalid("unexpected LC9 teardown"));
        }
        let mut next = self.clone();
        next.host.balance = Some(word(cash)?);
        next.instance.event(13, &[], &mut next.host)?;
        let payout = next
            .host
            .payout
            .ok_or_else(|| invalid("missing LC9 payout"))?;
        *self = next;
        Ok(payout)
    }
}

#[test]
#[ignore = "set MOON_WD to the installed WDFiles directory"]
fn installed_lc9_oracle() -> io::Result<()> {
    let a =
        crate::archive::Archive::open(std::path::Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
    let (map, _) = a.mission("!ds_lcmission9")?;
    let s = a.script("ds_lc_m0901")?;
    let mut game = MissionRun::new(&s, &map)?;
    let mut input = Inputs {
        ions: [true; 3],
        hq: true,
        tech: map.point(3),
        lc_armed: 20,
        ..Inputs::default()
    };
    for _ in 1..=44 {
        game.step(input)?;
    }
    for i in 0..3 {
        let mut loss = game.clone();
        let mut data = input;
        match i {
            0 => data.tech = None,
            1 => data.ions = [false; 3],
            _ => data.hq = false,
        }
        loss.casualty(i == 2)?;
        while loss.tick() < 96 {
            loss.step(data)?;
        }
        assert_eq!(loss.goals()[i], 2);
        assert_eq!(loss.campaign_message(), Some((8, 2)));
    }
    for first in [false, true] {
        let mut win = game.clone();
        let mut data = input;
        data.disabled = first;
        if !first {
            data.tech = map.point(4);
        }
        win.step(data)?;
        assert_eq!(win.goals(), [0, 0, 0, first as u8, (!first) as u8]);
        data.disabled = !first;
        data.tech = map.point(if first { 5 } else { 3 });
        while win.tick() < 146 {
            win.step(data)?;
        }
        assert_eq!(win.goals(), [1; 5]);
        assert_eq!(win.campaign_message(), Some((8, 1)));
        assert_eq!(win.timers()[0], if first { 0 } else { 9600 });
        assert_eq!(win.finish(55)?, [3, 55, 0, 0]);
    }
    while game.tick() < 144000 {
        let events = game.step(input)?;
        let t = game.tick();
        let attackers = events
            .iter()
            .filter(|e| matches!(e,Event::Deploy(s) if s.player==1))
            .count();
        let allies = events
            .iter()
            .filter(|e| matches!(e,Event::Deploy(s) if s.player==3))
            .count();
        if t.is_multiple_of(9600) {
            assert_eq!(
                attackers,
                ((input.lc_armed / 4 + (t / 9600 - 1) / 4).min(24) / 2 * 8) as usize
            );
        }
        if t.is_multiple_of(18000) {
            assert_eq!(allies, 16);
        }
        if t.is_multiple_of(6000) {
            assert!(events.iter().any(|e| matches!(e, Event::Attack(_))));
        }
        if t == 72000 {
            input.lc_armed = 99;
        }
    }
    assert_eq!(game.timers(), [9600, 18000, 0, 6000]);
    Ok(())
}
