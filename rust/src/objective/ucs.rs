//! UCS mission 1, surface route. The tracked vehicle can go straight from
//! point 1 to 3. The optional tunnel discovery branch, films, reinforcement
//! events and campaign transitions are outside this scenario.
use super::{ENEMY, HUMAN};
use crate::session::{TICKS_PER_TURN, invalid, take};
use crate::world::{Pos, UnitId, World};
use std::io;

// tick_script in src/script.cpp skips the next N ticks for a wait of N.
// Initial states run at 1, 3 and 84 with waits of 1, 80 and 1 respectively.
const FIRST_POLL: u64 = 86;
const POLL: u64 = 101;
const VERIFY: u64 = 11;
const FIRST_WIN: u64 = FIRST_POLL + POLL + VERIFY;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u8)]
enum Phase {
    First = 0,
    Exit = 1,
    Verify = 2,
    Destroyed = 3,
    Won = 4,
    Lost = 5,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Ucs {
    tracked: UnitId,
    first: Pos,
    exit: Pos,
    phase: Phase,
    // Absolute mission tick of the next state call, or the terminal call.
    due: u64,
}

// Native Distance (src/natives_unit.cpp), distinct from movement distance.
fn near(a: Pos, b: Pos) -> bool {
    let dx = u32::from(a.x.abs_diff(b.x));
    let dy = u32::from(a.y.abs_diff(b.y));
    dx.max(dy) + dx.min(dy) / 2 < 4
}

impl Ucs {
    pub(super) fn new(world: &World, tracked: UnitId, first: Pos, exit: Pos) -> io::Result<Self> {
        if world.tick() != 0 {
            return Err(invalid("UCS mission must start at tick zero"));
        }
        Self {
            tracked,
            first,
            exit,
            phase: Phase::First,
            due: FIRST_POLL,
        }
        .validated(world)
    }

    pub(super) fn destination(self) -> Option<(UnitId, Pos)> {
        match self.phase {
            Phase::First => Some((self.tracked, self.first)),
            Phase::Exit | Phase::Verify => Some((self.tracked, self.exit)),
            _ => None,
        }
    }

    pub(super) fn description(self) -> String {
        let id = self.tracked.get();
        match self.phase {
            Phase::Won => format!(
                "UCS victory - #{id} at exit ({}, {})",
                self.exit.x, self.exit.y
            ),
            Phase::Lost => format!("UCS defeat - #{id} destroyed"),
            Phase::Destroyed => format!("UCS #{id} destroyed - awaiting mission result"),
            Phase::First => format!(
                "UCS #{id} - reach waypoint ({}, {})",
                self.first.x, self.first.y
            ),
            Phase::Exit | Phase::Verify => {
                format!("UCS #{id} - reach exit ({}, {})", self.exit.x, self.exit.y)
            }
        }
    }

    /// The campaign receives the result before the network turn is padded.
    pub fn result_tick(self) -> Option<u64> {
        self.finished().then_some(self.due)
    }

    pub(super) fn complete(self) -> bool {
        self.phase == Phase::Won
    }

    pub(super) fn finished(self) -> bool {
        matches!(self.phase, Phase::Won | Phase::Lost)
    }

    pub(super) fn step(&mut self, world: &World) {
        if self.finished() || world.tick() != self.due - 1 {
            return;
        }
        let Some(unit) = world.unit(self.tracked) else {
            self.phase = Phase::Lost;
            return;
        };
        let mut wait = POLL;
        match self.phase {
            Phase::First if near(unit.pos(), self.first) => self.phase = Phase::Exit,
            Phase::Exit if near(unit.pos(), self.exit) => {
                self.phase = Phase::Verify;
                wait = VERIFY;
            }
            Phase::Verify if near(unit.pos(), self.exit) => {
                self.phase = Phase::Won;
                return;
            }
            _ => {}
        }
        self.due += wait;
    }

    pub(super) fn after_step(&mut self, world: &World) {
        if !self.finished() && world.unit(self.tracked).is_none() {
            // Mission event 11 switches to the loss state without clearing
            // the current script wait. Include the two introductory waits.
            self.phase = Phase::Destroyed;
            self.due = match world.tick() {
                1..=2 => 3,
                3..=83 => 84,
                _ => self.due,
            };
        }
    }

    pub(super) fn encode(self, bytes: &mut Vec<u8>) {
        bytes.push(self.phase as u8);
        bytes.extend(self.tracked.get().to_le_bytes());
        for n in [self.first.x, self.first.y, self.exit.x, self.exit.y] {
            bytes.extend(n.to_le_bytes());
        }
        bytes.extend(self.due.to_le_bytes());
    }

    pub(super) fn decode(mut data: &[u8], world: &World) -> io::Result<Self> {
        let phase = match take(&mut data)? {
            [0] => Phase::First,
            [1] => Phase::Exit,
            [2] => Phase::Verify,
            [3] => Phase::Destroyed,
            [4] => Phase::Won,
            [5] => Phase::Lost,
            _ => return Err(invalid("invalid UCS mission phase")),
        };
        let tracked = UnitId::new(u32::from_le_bytes(take(&mut data)?))
            .ok_or_else(|| invalid("invalid UCS vehicle ID"))?;
        let mut pos = || -> io::Result<Pos> {
            Ok(Pos {
                x: u16::from_le_bytes(take(&mut data)?),
                y: u16::from_le_bytes(take(&mut data)?),
            })
        };
        let first = pos()?;
        let exit = pos()?;
        let due = u64::from_le_bytes(take(&mut data)?);
        if !data.is_empty() {
            return Err(invalid("trailing UCS objective data"));
        }
        Self {
            tracked,
            first,
            exit,
            phase,
            due,
        }
        .validated(world)
    }

    fn validated(self, world: &World) -> io::Result<Self> {
        let tick = world.tick();
        let unit = world.unit(self.tracked);
        let dead = matches!(self.phase, Phase::Destroyed | Phase::Lost);
        if !world.players().eq([ENEMY, HUMAN])
            || !world.standable(self.first)
            || !world.standable(self.exit)
            || self.first == self.exit
            || !world.has_issued(self.tracked)
            || dead != unit.is_none()
            || unit.is_some_and(|u| {
                u.player() != HUMAN || u.is_factory() || u.is_power_plant() || u.is_builder()
            })
        {
            return Err(invalid("invalid UCS deployment or tracked vehicle"));
        }
        let due = self.due;
        let regular = due >= FIRST_POLL && (due - FIRST_POLL).is_multiple_of(POLL);
        let verify = due >= FIRST_WIN && (due - FIRST_WIN).is_multiple_of(POLL);
        let valid_phase = match self.phase {
            Phase::First => regular,
            Phase::Exit => regular && due > FIRST_POLL,
            Phase::Verify => verify && tick >= FIRST_WIN - VERIFY,
            Phase::Won => verify && unit.is_some_and(|u| near(u.pos(), self.exit)),
            Phase::Destroyed | Phase::Lost => match due {
                3 => tick > 0,
                84 => tick >= 3,
                _ => tick >= 84 && (regular || (verify && tick >= FIRST_WIN - VERIFY)),
            },
        };
        // The session pads the terminal turn with clock-only ticks.
        let valid_time = if self.finished() {
            tick.checked_sub(due)
                .is_some_and(|age| age < TICKS_PER_TURN as u64)
        } else {
            due > tick && due - tick <= POLL
        };
        if !valid_phase || !valid_time {
            return Err(invalid("invalid UCS mission schedule"));
        }
        Ok(self)
    }
}
