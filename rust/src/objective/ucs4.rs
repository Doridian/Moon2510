//! LS_UCS_M04. State checks read the prior tick. Timers run after the
//! state, then actions and loss events. Store transition dates so a
//! recovered host never has to guess the phase of a repeating poll.
use super::{ENEMY, HUMAN};
use crate::mission::Layer;
use crate::session::{TICKS_PER_TURN, invalid, take};
use crate::world::{Pos, UnitId, World};
use std::io;

const FIRST: u64 = 66;
const POLL: u64 = 101;
const ATTACK: u64 = 4000;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Siege {
    points: [Pos; 6],
    briefed: bool,
    casualty: bool,
    eliminated: bool,
    built: u64,
    taken: u64,
    first: Option<UnitId>,
    cleared: u64,
    discovered: u64,
    end: u64,
    timer: u64,
    target: Option<u8>,
}

fn due(t: u64, base: u64, period: u64) -> bool {
    t.checked_sub(base)
        .is_some_and(|d| d.is_multiple_of(period))
}

impl Siege {
    pub(crate) fn new(w: &World, points: [Pos; 6]) -> io::Result<Self> {
        Self {
            points,
            briefed: false,
            casualty: false,
            eliminated: false,
            built: 0,
            taken: 0,
            first: None,
            cleared: 0,
            discovered: 0,
            end: 0,
            timer: 0,
            target: None,
        }
        .validated(w)
    }
    pub fn entry(self) -> Pos {
        self.points[0]
    }
    pub fn gate(self) -> Pos {
        self.points[1]
    }
    pub fn target(self) -> Option<Pos> {
        self.target.map(|i| self.points[usize::from(i) + 2])
    }
    pub fn timer(self) -> u32 {
        self.timer as u32
    }
    pub fn cleared(self) -> bool {
        self.cleared != 0
    }
    pub fn enemy_ai(self) -> bool {
        self.built != 0
    }
    pub fn goals(self) -> [u8; 2] {
        [u8::from(self.built != 0), u8::from(self.taken != 0)]
    }
    pub fn enabled(self) -> [bool; 2] {
        [self.briefed, self.built != 0]
    }
    pub fn outcome(self) -> Option<bool> {
        self.result_tick().map(|_| !self.eliminated)
    }
    pub fn result_tick(self) -> Option<u64> {
        (self.end != 0).then_some(self.end)
    }
    pub fn escorts(self) -> [Option<UnitId>; 16] {
        std::array::from_fn(|n| UnitId::new(self.first?.get().checked_add(n as u32)?))
    }

    pub(super) fn description(self) -> String {
        match self.outcome() {
            Some(true) => "UCS victory - convoy reached the tunnels".into(),
            Some(false) => "UCS defeat - base and vehicles lost".into(),
            None if self.built == 0 => "UCS - build five structures".into(),
            None if self.taken == 0 => "UCS - destroy the ED base".into(),
            None => format!(
                "UCS - escort the convoy to ({}, {})",
                self.gate().x,
                self.gate().y
            ),
        }
    }

    fn nearby(self, w: &World) -> bool {
        self.escorts()[12..]
            .iter()
            .flatten()
            .filter_map(|&id| w.unit(id))
            .any(|u| {
                let dx = u.pos().x.abs_diff(self.gate().x);
                let dy = u.pos().y.abs_diff(self.gate().y);
                dx.max(dy) + dx.min(dy) / 2 <= 12
            })
    }

    pub(super) fn step(&mut self, w: &mut World) {
        if self.end != 0 {
            return;
        }
        let t = w.tick() + 1;
        if self.eliminated {
            if matches!(t, 3 | 64) || due(t, FIRST, POLL) {
                self.end = t;
            }
        } else if t == 64 {
            self.briefed = true;
        } else if self.taken == 0 {
            if due(t, FIRST, POLL) {
                if self.built == 0 {
                    if w.conquest_counts(HUMAN).1 >= 5 {
                        self.built = t;
                        self.timer = t + ATTACK;
                    }
                } else if std::mem::take(&mut self.casualty) && w.conquest_counts(ENEMY).1 == 0 {
                    self.taken = t;
                    w.clear_siege_force(false);
                }
            }
        } else if self.first.is_none() {
            if t >= self.taken + 21 {
                self.first = w.arrive_convoy(self.entry(), self.gate());
            }
        } else if self.cleared == 0 {
            if due(t, self.taken + 322, 31) && self.nearby(w) {
                self.cleared = t;
                w.clear_siege_force(true);
            }
        } else if self.discovered == 0 {
            if due(t, self.cleared + 21, 51) && w.explored_on(HUMAN, Layer::Tunnel, self.gate()) {
                self.discovered = t;
            }
        } else if t == self.discovered + 201 {
            self.end = t;
        }
        if t == self.timer {
            let index = (w.draw_random() % 4) as u8;
            self.target = Some(index);
            w.siege_attack(self.points[usize::from(index) + 2]);
            self.timer += ATTACK;
        }
    }

    pub(super) fn after_step(&mut self, w: &World, loss: bool) {
        if loss && self.end == 0 && self.taken == 0 {
            self.casualty = true;
            self.eliminated = w.conquest_counts(HUMAN) == (0, 0);
        }
    }

    pub(super) fn encode(self) -> Vec<u8> {
        let mut b = vec![
            13,
            u8::from(self.briefed) | u8::from(self.casualty) << 1 | u8::from(self.eliminated) << 2,
            self.target.unwrap_or(255),
        ];
        for p in self.points {
            b.extend(p.x.to_le_bytes());
            b.extend(p.y.to_le_bytes());
        }
        b.extend(self.first.map_or(0, UnitId::get).to_le_bytes());
        for t in [
            self.built,
            self.taken,
            self.cleared,
            self.discovered,
            self.end,
            self.timer,
        ] {
            b.extend(t.to_le_bytes());
        }
        b
    }

    pub(super) fn decode(mut data: &[u8], w: &World) -> io::Result<Self> {
        let [flags, tag] = take(&mut data)?;
        let mut points = [Pos { x: 0, y: 0 }; 6];
        for p in &mut points {
            p.x = u16::from_le_bytes(take(&mut data)?);
            p.y = u16::from_le_bytes(take(&mut data)?);
        }
        let first = UnitId::new(u32::from_le_bytes(take(&mut data)?));
        let [built, taken, cleared, discovered, end, timer] = {
            let mut dates = [0u64; 6];
            for t in &mut dates {
                *t = u64::from_le_bytes(take(&mut data)?);
            }
            dates
        };
        if !data.is_empty() || flags > 7 || !matches!(tag, 0..=3 | 255) {
            return Err(invalid("invalid UCS4 state"));
        }
        Self {
            points,
            briefed: flags & 1 != 0,
            casualty: flags & 2 != 0,
            eliminated: flags & 4 != 0,
            built,
            taken,
            first,
            cleared,
            discovered,
            end,
            timer,
            target: (tag != 255).then_some(tag),
        }
        .validated(w)
    }

    fn validated(self, w: &World) -> io::Result<Self> {
        let now = w.tick();
        let t = self.result_tick().unwrap_or(now);
        let victory = self.outcome() == Some(true);
        let bad = || invalid("inconsistent UCS4 siege schedule");
        if !w.siege()
            || !w.gates().eq([self.gate()])
            || self.points.into_iter().any(|p| !w.standable(p))
            || self.first != w.convoy_first()
            || [self.built, self.taken, self.cleared, self.discovered]
                .iter()
                .any(|&date| date > t)
            || now
                .checked_sub(t)
                .is_none_or(|age| age >= TICKS_PER_TURN as u64)
            || self.briefed != (t >= 64 && !(self.eliminated && t == 64 && self.end != 0))
            || self.eliminated != (w.conquest_counts(HUMAN) == (0, 0))
            || self.eliminated && (self.taken != 0 || !self.casualty)
            || self.outcome() == Some(false) && !(matches!(t, 3 | 64) || due(t, FIRST, POLL))
        {
            return Err(bad());
        }
        if self.built == 0 {
            if self.taken != 0 || self.timer != 0 || self.target.is_some() {
                return Err(bad());
            }
        } else {
            let cycles = (t - self.built) / ATTACK;
            if !due(self.built, FIRST, POLL)
                || self.timer != self.built + (cycles + 1) * ATTACK
                || self.target.is_some() != (cycles != 0)
            {
                return Err(bad());
            }
        }
        if self.taken == 0 {
            if self.first.is_some() {
                return Err(bad());
            }
        } else if self.built >= self.taken
            || !due(self.taken, FIRST, POLL)
            || w.conquest_counts(ENEMY) != (0, 0)
            || self.casualty
            || self.first.is_some() && t < self.taken + 21
        {
            return Err(bad());
        }
        if self.cleared != 0
            && (self.first.is_none()
                || !due(self.cleared, self.taken + 322, 31)
                || w.units().any(|u| u.is_dormant()))
        {
            return Err(bad());
        }
        if self.discovered != 0
            && (self.cleared == 0
                || !due(self.discovered, self.cleared + 21, 51)
                || !w.explored_on(HUMAN, Layer::Tunnel, self.gate())
                || t > self.discovered + 201)
            || victory != (self.discovered != 0 && t == self.discovered + 201)
        {
            return Err(bad());
        }
        Ok(self)
    }
}
