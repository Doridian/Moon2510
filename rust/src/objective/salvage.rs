//! TutorialED2mis polls at 21 tick intervals, with a 41 tick handoff
//! between teams. Goals 2 and 3 are independent and checked on the same tick.
use crate::{
    session::{invalid, take},
    world::World,
};
use std::io;
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct Salvage {
    phase: u8,
    next: u64,
    troops: bool,
    sites: bool,
}
impl Default for Salvage {
    fn default() -> Self {
        Self {
            phase: 0,
            next: 102,
            troops: false,
            sites: false,
        }
    }
}
impl Salvage {
    pub fn goals(self) -> [u8; 5] {
        [
            u8::from(self.phase >= 2),
            u8::from(self.phase >= 3),
            u8::from(self.troops),
            u8::from(self.sites),
            u8::from(self.phase == 7),
        ]
    }
    pub fn enabled(self) -> [bool; 5] {
        [
            self.phase > 0,
            self.phase >= 2,
            self.phase >= 4,
            self.phase >= 4,
            self.phase >= 6,
        ]
    }
    pub fn outcome(self) -> Option<bool> {
        (self.phase == 7).then_some(true)
    }
    pub fn description(self) -> String {
        let n: u8 = self.goals().into_iter().sum();
        let goal = match self.phase {
            0 | 1 => "Recycle the three vehicles",
            2 => "Sell the recycler and power plant",
            3 | 5 => "Await the next team",
            4 => "Disable and capture three vehicles and two buildings",
            6 => "Capture both buildings with the Taiga",
            _ => "Capture training complete",
        };
        format!("ED salvage   {n}/5   {goal}")
    }
    pub(super) fn step(&mut self, w: &mut World) {
        let t = w.tick() + 1;
        if t != self.next {
            return;
        }
        let [units, buildings] = w.salvage_counts();
        self.next = t.saturating_add(21);
        match self.phase {
            0 => self.phase = 1,
            1 if units == 0 => {
                self.phase = 2;
                w.salvage_change(1);
            }
            2 if buildings == 0 => {
                self.phase = 3;
                self.next = t.saturating_add(41);
            }
            3 => {
                self.phase = 4;
                w.salvage_change(2);
            }
            4 => {
                self.troops |= units == 5;
                self.sites |= buildings >= 2;
                if self.troops && self.sites {
                    self.phase = 5;
                    self.next = t.saturating_add(41);
                }
            }
            5 => {
                self.phase = 6;
                w.salvage_change(3);
            }
            6 if buildings >= 2 => {
                self.phase = 7;
                self.next = 0;
            }
            _ => (),
        }
    }
    pub(super) fn encode(self) -> Vec<u8> {
        let mut b = vec![
            37,
            self.phase,
            u8::from(self.troops) | u8::from(self.sites) << 1,
        ];
        b.extend(self.next.to_le_bytes());
        b
    }
    pub(super) fn decode(mut b: &[u8], w: &World) -> io::Result<Self> {
        let [phase, flags] = take(&mut b)?;
        let next = u64::from_le_bytes(take(&mut b)?);
        let [units, buildings] = w.salvage_counts();
        let stage = match phase {
            0 | 1 => 0,
            2 | 3 => 1,
            4 | 5 => 2,
            _ => 3,
        };
        let (earliest, delay) = match phase {
            0 => (102, 102),
            1 => (123, 21),
            2 => (144, 21),
            3 => (185, 41),
            4 => (206, 21),
            5 => (247, 41),
            6 => (268, 21),
            7 => (0, 0),
            _ => return Err(invalid("bad lesson phase")),
        };
        if !b.is_empty()
            || !w.tutorial_ed2()
            || w.salvage_stage() != stage
            || phase == 0 && next != 102
            || flags > 3
            || phase < 4 && flags != 0
            || phase >= 5 && flags != 3
            || phase == 4 && flags == 3
            || phase == 4 && (flags & 1 != 0 && units != 5 || flags & 2 != 0 && buildings != 2)
            || phase == 5 && [units, buildings] != [5, 2]
            || phase == 3 && buildings != 0
            || phase == 7 && (next != 0 || w.tick() < 268 || buildings != 2)
            || phase != 7
                && (next <= w.tick()
                    || next.saturating_sub(w.tick()) > delay
                    || next < earliest
                    || !(next - earliest).is_multiple_of(21))
        {
            return Err(invalid("inconsistent ED salvage lesson"));
        }
        Ok(Self {
            phase,
            next,
            troops: flags & 1 != 0,
            sites: flags & 2 != 0,
        })
    }
}
