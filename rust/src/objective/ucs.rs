//! UCS mission 1. From point 1 the tracked vehicle can go straight to
//! point 3 or explore tunnel point 2 and return to the surface.
use super::{ENEMY, HUMAN};
use crate::mission::Layer;
use crate::session::{TICKS_PER_TURN, invalid, take};
use crate::world::{Pos, UnitId, World};
use std::io;

// tick_script in src/script.cpp skips the next N ticks for a wait of N.
// Initial states run at 1, 3 and 84 with waits of 1, 80 and 1 respectively.
const FIRST_POLL: u64 = 86;
const POLL: u64 = 101;
const VERIFY: u64 = 11;
const FIRST_WIN: u64 = FIRST_POLL + POLL + VERIFY;
const WAVE: u64 = 54_000;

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

// Preserve the last observed goal state even when the vehicle dies while
// waiting for the next poll. IsPointLocated need not fire on the reveal tick.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u8)]
enum Progress {
    Briefing,
    Active,
    Waypoint,
    Explored,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Ucs {
    tracked: UnitId,
    first: Pos,
    tunnel: Option<Pos>,
    exit: Pos,
    phase: Phase,
    progress: Progress,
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
    pub(super) fn new(
        world: &World,
        tracked: UnitId,
        first: Pos,
        tunnel: Option<Pos>,
        exit: Pos,
    ) -> io::Result<Self> {
        if world.tick() != 0 {
            return Err(invalid("UCS mission must start at tick zero"));
        }
        Self {
            tracked,
            first,
            tunnel,
            exit,
            phase: Phase::First,
            progress: Progress::Briefing,
            due: FIRST_POLL,
        }
        .validated(world)
    }

    pub fn tracked(self) -> UnitId {
        self.tracked
    }

    pub fn first(self) -> Pos {
        self.first
    }

    pub fn tunnel(self) -> Option<Pos> {
        self.tunnel
    }

    pub fn exit(self) -> Pos {
        self.exit
    }

    pub fn goals(self) -> [bool; 3] {
        let reached = matches!(self.progress, Progress::Waypoint | Progress::Explored);
        [reached, self.complete(), self.complete()]
    }

    pub fn enabled(self) -> [bool; 3] {
        let active = self.progress != Progress::Briefing;
        [active, self.goals()[0], active]
    }

    /// The script has sampled the lower point's permanent exploration bit.
    pub fn discovered(self) -> bool {
        self.progress == Progress::Explored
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

    /// Timer 0 after the given tick. Mission timers use absolute multiples.
    pub fn group_period(self, tick: u64) -> u32 {
        if tick < 84 || self.progress == Progress::Briefing {
            0
        } else if tick < WAVE {
            6_000
        } else {
            64_000
        }
    }

    // Timer 0 runs before timer 2 changes the period. Native Attack_493
    // addresses only assigned LC AI groups, absent in this scenario. The
    // reinforcement requests instead use explicit orders for each vehicle.
    pub(super) fn group_timer(self, world: &mut World) {
        let Some(tick) = world.tick().checked_add(1) else {
            return;
        };
        if self.result_tick().is_some_and(|t| t < tick) {
            return;
        }
        let period = self.group_period(world.tick());
        if period > 0 && tick.is_multiple_of(u64::from(period)) {
            world.draw_random();
        }
        if tick == WAVE {
            world.send_ucs_wave();
        }
    }

    pub(super) fn step(&mut self, world: &World) {
        if world.tick() == 83 && self.phase == Phase::First {
            self.progress = Progress::Active;
        }
        if self.finished() || world.tick() != self.due - 1 {
            return;
        }
        let Some(unit) = world.unit(self.tracked) else {
            self.phase = Phase::Lost;
            return;
        };
        let mut wait = POLL;
        match self.phase {
            Phase::First if near(unit.pos(), self.first) => {
                self.phase = Phase::Exit;
                self.progress = Progress::Waypoint;
            }
            Phase::Exit if near(unit.pos(), self.exit) => {
                self.phase = Phase::Verify;
                wait = VERIFY;
            }
            Phase::Exit
                if self
                    .tunnel
                    .is_some_and(|p| world.explored_on(HUMAN, Layer::Tunnel, p)) =>
            {
                self.phase = Phase::Verify;
                self.progress = Progress::Explored;
            }
            Phase::Verify if unit.layer() == Layer::Surface && near(unit.pos(), self.exit) => {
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
        bytes.push(self.progress as u8);
        if let Some(p) = self.tunnel {
            bytes.extend(p.x.to_le_bytes());
            bytes.extend(p.y.to_le_bytes());
        }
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
        let progress = match take(&mut data)? {
            [0] => Progress::Briefing,
            [1] => Progress::Active,
            [2] => Progress::Waypoint,
            [3] => Progress::Explored,
            _ => return Err(invalid("invalid UCS mission progress")),
        };
        let tunnel = if data.is_empty() {
            None
        } else {
            Some(Pos {
                x: u16::from_le_bytes(take(&mut data)?),
                y: u16::from_le_bytes(take(&mut data)?),
            })
        };
        if !data.is_empty() {
            return Err(invalid("trailing UCS objective data"));
        }
        Self {
            tracked,
            first,
            tunnel,
            exit,
            phase,
            progress,
            due,
        }
        .validated(world)
    }

    fn validated(self, world: &World) -> io::Result<Self> {
        let tick = world.tick();
        let unit = world.unit(self.tracked);
        let dead = matches!(self.phase, Phase::Destroyed | Phase::Lost);
        let valid_tunnel = match self.tunnel {
            Some(p) => {
                world.tracks_exploration()
                    && world.standable_on(Layer::Tunnel, p)
                    && world.gates().any(|at| at == self.first)
                    && world.gates().any(|at| at == self.exit)
                    && (!self.discovered() || world.explored_on(HUMAN, Layer::Tunnel, p))
            }
            None => !self.discovered() && world.gates().next().is_none(),
        };
        if !world.players().eq([ENEMY, HUMAN])
            || !valid_tunnel
            || !world.standable(self.first)
            || !world.standable(self.exit)
            || self.first == self.exit
            || !world.has_issued(self.tracked)
            // The commander is added after all surface placements. Only
            // tunnel guards and the ground-only scripted wave follow it.
            || world.units().any(|u| u.id()>=self.tracked && (u.is_aircraft() || u.anti_air_damage().is_some()))
            || dead != unit.is_none()
            || unit.is_some_and(|u| {
                u.player() != HUMAN || u.is_factory() || u.is_power_plant() || u.is_builder()
            })
        {
            return Err(invalid("invalid UCS deployment or tracked vehicle"));
        }
        let due = self.due;
        let regular = due >= FIRST_POLL && (due - FIRST_POLL).is_multiple_of(POLL);
        let verify = if self.discovered() {
            regular && due >= FIRST_POLL + 2 * POLL
        } else {
            due >= FIRST_WIN && (due - FIRST_WIN).is_multiple_of(POLL)
        };
        let valid_progress = match self.progress {
            Progress::Briefing => {
                if dead {
                    matches!(due, 3 | 84)
                } else {
                    tick < 84
                }
            }
            Progress::Active => tick >= 84,
            Progress::Waypoint => tick >= FIRST_POLL,
            Progress::Explored => tick >= FIRST_POLL + POLL,
        };
        let waiting = regular && due > FIRST_POLL && self.progress == Progress::Waypoint;
        let valid_phase = match self.phase {
            Phase::First => regular && !self.goals()[0],
            Phase::Exit => waiting,
            Phase::Verify => self.goals()[0] && verify && tick >= FIRST_WIN - VERIFY,
            Phase::Won => {
                self.goals()[0]
                    && verify
                    && unit.is_some_and(|u| u.layer() == Layer::Surface && near(u.pos(), self.exit))
            }
            Phase::Destroyed | Phase::Lost => match self.progress {
                Progress::Briefing => (due == 3 && tick > 0) || (due == 84 && tick >= 3),
                Progress::Active => regular,
                _ => waiting || (verify && tick >= FIRST_WIN - VERIFY),
            },
        };
        // The session pads the terminal turn with clock-only ticks.
        let valid_time = if self.finished() {
            tick.checked_sub(due)
                .is_some_and(|age| age < TICKS_PER_TURN as u64)
        } else {
            due > tick && due - tick <= POLL
        };
        if !valid_progress || !valid_phase || !valid_time {
            return Err(invalid("invalid UCS mission schedule"));
        }
        Ok(self)
    }
}
