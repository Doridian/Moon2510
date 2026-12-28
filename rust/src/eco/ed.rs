//! Run TutorialEDmis against the pre-movement world as a reference for the
//! port's lessons. Queries use live observations. Script requests for money,
//! unlocks and presentation never mutate the match in this comparison.
use super::{Instance, Natives, Script};
use crate::mission::Mission;
use crate::session::invalid;
use crate::world::{Player, Pos, World};
use std::io;

const OWNER: i32 = 17;

#[derive(Clone, Default)]
struct State {
    timers: [u32; 8],
    goals: [u8; 10],
    enabled: [bool; 10],
    tick: u64,
}

#[derive(Clone)]
struct Host<'a> {
    state: State,
    world: &'a World,
    starts: &'a [Pos; 2],
}

fn slot(n: i32) -> io::Result<Player> {
    match n {
        1 => Ok(Player(0)),
        2 => Ok(Player(1)),
        _ => Err(invalid("unknown ED player")),
    }
}

impl Natives for Host<'_> {
    fn call(&mut self, index: u32, args: &[i32], _: &mut [i32]) -> io::Result<i32> {
        let party = |n| -> io::Result<_> {
            let player = slot(n)?;
            Ok(self.world.units().filter(move |u| u.player() == player))
        };
        let goal = |n: i32| {
            (0..10)
                .contains(&n)
                .then_some(n as usize)
                .ok_or_else(|| invalid("unknown ED goal"))
        };
        match (index, args) {
            (1110, [OWNER, n]) => {
                slot(*n)?;
                return Ok(*n);
            }
            (1113, [OWNER, t, n]) if (0..8).contains(t) && *n >= 0 => {
                self.state.timers[*t as usize] = *n as u32
            }
            (1107, [OWNER, g]) => return Ok(i32::from(self.state.goals[goal(*g)?])),
            (1108, [OWNER, g, value]) if (0..=2).contains(value) => {
                self.state.goals[goal(*g)?] = *value as u8
            }
            (1109, [OWNER, g, value]) => self.state.enabled[goal(*g)?] = *value != 0,
            (532 | 533, [n]) => {
                let p = self.starts[usize::from(slot(*n)?.0)];
                return Ok(i32::from(if index == 532 { p.y } else { p.x }));
            }
            (531, [n, x, y, 0]) => {
                let coord = |v: i32| u16::try_from(v).map_err(|_| invalid("invalid ED point"));
                return Ok(i32::from(self.world.explored(
                    slot(*n)?,
                    Pos {
                        x: coord(*x)?,
                        y: coord(*y)?,
                    },
                )));
            }
            (538, [n, kind]) => {
                return Ok(party(*n)?
                    .filter(|u| u.building().is_some_and(|b| b.kind() == *kind))
                    .count() as i32);
            }
            (539, [n]) => return Ok(party(*n)?.filter_map(|u| u.building()).count() as i32),
            (541, [n, mask]) => {
                return Ok(party(*n)?
                    .filter(|u| {
                        // GetNumberOfUnits_541 in src/natives_count.cpp.
                        // The tutorial has ground vehicles only.
                        let class = if u.is_builder() {
                            0x200
                        } else if u.is_carrier() {
                            0x20000
                        } else if u.weapon_damage().is_some() {
                            0x2000
                        } else {
                            0x1000
                        };
                        u.building().is_none() && mask & 1 != 0 && mask & class != 0
                    })
                    .count() as i32);
            }
            (542, [n]) => return Ok(party(*n)?.filter(|u| u.building().is_none()).count() as i32),
            (556, [n]) => return Ok(self.world.credits(slot(*n)?) as i32),
            // Camera, build/research permissions, AI, initial funding,
            // reference bookkeeping, briefing text, goal labels and snow.
            (416 | 506 | 508 | 536 | 557 | 558 | 560 | 561 | 1071 | 1072 | 1105, _) => {}
            _ => return Err(invalid(format!("unsupported ED script request {index}"))),
        }
        Ok(0)
    }
}

pub struct Lesson<'s> {
    instance: Instance<'s>,
    starts: [Pos; 2],
    state: State,
}

impl<'s> Lesson<'s> {
    pub fn new(script: &'s Script, mission: &Mission) -> io::Result<Self> {
        let start = |n| {
            mission
                .starts()
                .iter()
                .find(|s| s.slot == n)
                .map(|s| Pos { x: s.x, y: s.y })
                .ok_or_else(|| invalid("missing ED start"))
        };
        if script.events().len() != 22 {
            return Err(invalid("expected ED mission script"));
        }
        Ok(Self {
            instance: Instance::new(script, OWNER)?,
            starts: [start(1)?, start(2)?],
            state: State::default(),
        })
    }

    pub fn goals(&self) -> &[u8; 10] {
        &self.state.goals
    }
    pub fn enabled(&self) -> &[bool; 10] {
        &self.state.enabled
    }

    /// Supply every tick exactly once, before units move. Timers observe
    /// changes from the state and from earlier events in this tick.
    pub fn step(&mut self, world: &World) -> io::Result<()> {
        if !world.tracks_exploration() || world.tick() != self.state.tick {
            return Err(invalid("expected the next ED world with exploration"));
        }
        let mut host = Host {
            state: self.state.clone(),
            world,
            starts: &self.starts,
        };
        host.state.tick = host
            .state
            .tick
            .checked_add(1)
            .ok_or_else(|| invalid("mission clock exhausted"))?;
        let mut instance = self.instance.clone();
        instance.tick(&mut host)?;
        for timer in 0..8 {
            let period = u64::from(host.state.timers[timer]);
            if period != 0 && host.state.tick.is_multiple_of(period) {
                instance.event(timer, &[], &mut host)?;
            }
        }
        self.instance = instance;
        self.state = host.state;
        Ok(())
    }
}
