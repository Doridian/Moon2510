//! LC artillery assault. The original checks deaths on its second timer.
//! Each army starts nonempty and can never add units or buildings here.
//! A count reaching zero therefore implies the corresponding destruction
//! event, including events retained across the first objective.
use crate::session::{TICKS_PER_TURN, invalid, take};
use crate::world::{Player, Pos, World};
use std::io;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Lc3 {
    anchors: [Pos; 16],
    reveals: [Pos; 4],
    tick: u64,
    cleared: u64,
    decision: u64,
    lost: bool,
}

fn first_poll(t: u64) -> bool {
    t >= 295 && (t - 295).is_multiple_of(201)
}

fn second_poll(t: u64, cleared: u64) -> bool {
    cleared != 0
        && t.checked_sub(cleared)
            .is_some_and(|delta| delta >= 201 && (delta - 201).is_multiple_of(21))
}

impl Lc3 {
    pub(crate) fn new(w: &World, anchors: [Pos; 16], reveals: [Pos; 4]) -> io::Result<Self> {
        Self {
            anchors,
            reveals,
            tick: 0,
            cleared: 0,
            decision: 0,
            lost: false,
        }
        .validated(w)
    }
    pub fn enemy_ai(self) -> bool {
        self.tick >= 3
    }
    pub fn enabled(self) -> [bool; 2] {
        [self.tick >= 94, self.cleared != 0]
    }
    pub fn goals(self) -> [u8; 2] {
        match (self.cleared != 0, self.decision != 0, self.lost) {
            (false, _, false) => [0, 0],
            (false, _, true) => [2, 0],
            (true, false, _) => [1, 0],
            (true, true, false) => [1, 1],
            (true, true, true) => [1, 2],
        }
    }
    pub fn anchors(self) -> [Pos; 16] {
        self.anchors
    }
    pub fn reveals(self) -> [Pos; 4] {
        self.reveals
    }
    pub fn result_tick(self) -> Option<u64> {
        let t = self.decision.checked_add(if self.lost { 51 } else { 0 })?;
        (self.decision != 0 && self.tick >= t).then_some(t)
    }
    pub fn outcome(self) -> Option<bool> {
        self.result_tick().map(|_| !self.lost)
    }
    pub(super) fn description(self) -> String {
        match self.goals() {
            [1, 1] => "LC victory - ED base destroyed",
            [2, _] | [_, 2] => "LC defeat - assault force lost",
            [1, _] => "LC assault - destroy every ED building",
            _ => "LC assault - destroy the artillery and clear all 16 sites",
        }
        .into()
    }
    pub(super) fn step(&mut self, w: &mut World) {
        let Some(t) = w.tick().checked_add(1) else {
            return;
        };
        self.tick = t;
        if self.decision != 0 {
            return;
        }
        let mut reveal = t == 3;
        if self.cleared == 0 && first_poll(t) {
            if w.conquest_counts(Player(1)).0 == 0 {
                self.decision = t;
                self.lost = true;
            } else if self.anchors.iter().all(|&p| w.unit_at(p).is_none()) {
                self.cleared = t;
            } else {
                reveal = true;
            }
        } else if second_poll(t, self.cleared) {
            // Unlike the first phase, simultaneous elimination here is a win.
            if w.conquest_counts(Player(0)).1 == 0 {
                self.decision = t;
            } else if w.conquest_counts(Player(1)).0 == 0 {
                self.decision = t;
                self.lost = true;
            }
        }
        if reveal {
            for p in self.reveals {
                w.show_lc_area(p, 10);
            }
        }
    }
    pub(super) fn encode(self) -> Vec<u8> {
        let mut b = vec![11, u8::from(self.lost)];
        b.extend(self.cleared.to_le_bytes());
        b.extend(self.decision.to_le_bytes());
        for p in self.anchors.into_iter().chain(self.reveals) {
            b.extend(p.x.to_le_bytes());
            b.extend(p.y.to_le_bytes());
        }
        b
    }
    pub(super) fn decode(mut data: &[u8], w: &World) -> io::Result<Self> {
        let [lost] = take(&mut data)?;
        let cleared = u64::from_le_bytes(take(&mut data)?);
        let decision = u64::from_le_bytes(take(&mut data)?);
        let mut anchors = [Pos { x: 0, y: 0 }; 16];
        let mut reveals = [Pos { x: 0, y: 0 }; 4];
        for p in anchors.iter_mut().chain(&mut reveals) {
            p.x = u16::from_le_bytes(take(&mut data)?);
            p.y = u16::from_le_bytes(take(&mut data)?);
        }
        if lost > 1 || !data.is_empty() {
            return Err(invalid("invalid LC artillery state"));
        }
        Self {
            anchors,
            reveals,
            tick: w.tick(),
            cleared,
            decision,
            lost: lost == 1,
        }
        .validated(w)
    }
    fn validated(self, w: &World) -> io::Result<Self> {
        let lc = w.conquest_counts(Player(1)).0;
        let ed = w.conquest_counts(Player(0)).1;
        if !w.lc3()
            || self.tick == 0 && (lc == 0 || ed == 0)
            || self.anchors.iter().enumerate().any(|(i, &p)| {
                !w.standable(p)
                    || self.anchors[..i].contains(&p)
                    || self.tick == 0 && w.unit_at(p).is_none_or(|u| !u.is_outpost())
                    || self.cleared != 0 && w.unit_at(p).is_some_and(|u| u.is_outpost())
            })
            || self
                .reveals
                .iter()
                .any(|&p| !w.standable(p) || self.enemy_ai() && !w.explored(Player(1), p))
            || self.cleared != 0 && (self.cleared > self.tick || !first_poll(self.cleared))
            || self.decision > self.tick
            || self.decision == 0 && self.lost
            || self.lost && lc != 0
            || self.decision != 0
                && (if self.cleared == 0 {
                    !first_poll(self.decision) || !self.lost
                } else {
                    !second_poll(self.decision, self.cleared) || !self.lost && ed != 0
                })
            || self
                .result_tick()
                .is_some_and(|t| self.tick - t >= TICKS_PER_TURN as u64)
        {
            return Err(invalid("inconsistent LC artillery objective"));
        }
        Ok(self)
    }
}
