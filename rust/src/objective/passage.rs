//! TutorialED1mis polls every 21 ticks after the initial banner. The script
//! idles after its last message. Treat completion of all five goals as success.
use crate::{
    mission::Layer,
    session::invalid,
    world::{Pos, World},
};
use std::io;

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Passage {
    enabled: bool,
    count: u8,
}

pub(crate) fn distance(a: Pos, b: Pos) -> u16 {
    let (x, y) = (a.x.abs_diff(b.x), a.y.abs_diff(b.y));
    x.max(y).saturating_add(x.min(y) / 2)
}
impl Passage {
    pub fn goals(self) -> [u8; 5] {
        std::array::from_fn(|i| u8::from(i < usize::from(self.count)))
    }
    pub fn enabled(self) -> [bool; 5] {
        std::array::from_fn(|i| self.enabled && i <= usize::from(self.count))
    }
    pub fn outcome(self) -> Option<bool> {
        (self.count == 5).then_some(true)
    }
    pub fn description(self) -> String {
        let task = match self.count {
            0 => "Build the bridge and cross to the south bank",
            1 => "Build the entrance and enter the tunnel",
            2 => "Dig east through the rock to the green pole",
            3 => "Build an exit and return to the surface",
            4 => "Fly the transporter over the Gruz, then to the flag",
            _ => "Crossing complete",
        };
        format!("ED transport   {}/5   {task}", self.count)
    }
    pub(super) fn step(&mut self, w: &mut World) {
        let t = w.tick() + 1;
        if t == 102 {
            self.enabled = true;
        }
        if t < 123 || !(t - 123).is_multiple_of(21) {
            return;
        }
        let Some([_, south, _, exit, flag]) = w.passage_points() else {
            return;
        };
        let Some(gruz) = w.gruz() else { return };
        let p = gruz.pos();
        let surface = gruz.layer() == Layer::Surface;
        if match self.count {
            0 => p.y > south.y,
            1 => !surface,
            2 => distance(p, exit) < 5,
            3 => surface && distance(p, exit) < 7,
            4 => surface && distance(p, flag) < 3,
            _ => false,
        } {
            self.count += 1;
            if self.count == 4 {
                w.passage_arrival()
            }
        }
    }
    pub(super) fn encode(self) -> Vec<u8> {
        vec![35, self.count]
    }
    pub(super) fn decode(data: &[u8], w: &World) -> io::Result<Self> {
        let &[count] = data else {
            return Err(invalid("invalid passage goals"));
        };
        if !w.tutorial_ed1()
            || count > 5
            || count > 0 && w.tick() < 102 + 21 * u64::from(count)
            || count >= 2 && w.passage_done() < 2
            || (count >= 4) != w.transporter().is_some()
            || count == 5
                && (w.passage_aboard() || w.gruz().is_none_or(|u| u.layer() != Layer::Surface))
        {
            return Err(invalid("inconsistent passage goals"));
        }
        Ok(Self {
            enabled: w.tick() >= 102,
            count,
        })
    }
}
