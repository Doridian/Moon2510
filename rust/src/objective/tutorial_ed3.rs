//! TutorialED3base1 polls every 21 ticks. After it offers the surface,
//! Dispatch chooses slot zero. TutorialED3mis sets shared variable 1 at
//! startup and variable 2 in its end callback (event 13).
use crate::{session::invalid, world::World};
use std::io;

#[derive(Debug, Clone, Copy, Default, Eq, PartialEq)]
pub struct TutorialEd3 {
    base: [bool; 3],
    surface: [bool; 2],
    enabled: bool,
    dispatched: bool,
    running: bool,
}

impl TutorialEd3 {
    pub fn goals(self) -> [u8; 5] {
        let [built, started, returned] = self.base;
        let [unit, cash] = self.surface;
        [built, started, returned, unit, cash].map(u8::from)
    }
    pub fn enabled(self) -> [bool; 5] {
        [
            self.running,
            self.base[0],
            self.base[1],
            self.enabled,
            self.enabled,
        ]
    }
    pub fn outcome(self) -> Option<bool> {
        self.base[2].then_some(true)
    }
    pub fn description(self) -> String {
        match self {
            s if s.base[2] => "ED - transport training complete",
            s if s.surface == [true, true] => "ED - returning to base",
            s if s.enabled => "ED - check delivery of builder and 5000 credits",
            s if s.dispatched && !s.base[1] => "ED - transfer accepted, awaiting clearance",
            s if s.base[1] => "ED - delivery made. Awaiting mission inspection",
            s if s.base[0] => "ED - B dispatch builder and 5000 credits",
            _ => "ED - H build a landing zone next to your builder",
        }
        .into()
    }

    pub(super) fn step(&mut self, w: &mut World) {
        let t = w.tick() + 1;
        self.running = true;
        let poll = t >= 77 && (t - 77).is_multiple_of(21);
        if poll && w.landing_zone().is_some() {
            self.base[0] = true;
        }
        let Some(sent) = w.freight_sent() else {
            return;
        };
        let elapsed = t - sent;
        self.dispatched = true;
        if poll && elapsed > 1 {
            self.base[1] = true;
            self.base[2] = self.surface == [true, true];
        }
        self.enabled = elapsed >= 503;
        if elapsed >= 524
            && (elapsed - 524).is_multiple_of(21)
            && let Some((_, _, cash)) = w.delivery()
        {
            self.surface[0] = true;
            self.surface[1] |= cash >= 5000;
        }
    }
    pub(super) fn encode(self) -> Vec<u8> {
        let mut v = vec![38];
        v.extend(self.goals());
        v.extend([self.enabled, self.running, self.dispatched].map(u8::from));
        v
    }
    pub(super) fn decode(rest: &[u8], w: &World) -> io::Result<Self> {
        if !w.tutorial_ed3() {
            return Err(invalid("expected ED transport training"));
        }
        let t = w.tick();
        let poll = t.saturating_sub(t.saturating_sub(77) % 21);
        let sent = w.freight_sent();
        let elapsed = sent.map_or(0, |s| t - s);
        let started = sent.is_some_and(|s| poll.saturating_sub(s) > 1);
        let returned = sent.is_some_and(|s| poll.saturating_sub(s) > 524);
        let expected = Self {
            running: t > 0,
            base: [w.freight_offered(), started, returned],
            surface: [elapsed >= 524; 2],
            enabled: elapsed >= 503,
            dispatched: elapsed > 0,
        };
        if rest != &expected.encode()[1..] {
            return Err(invalid("invalid ED transport lesson history"));
        }
        Ok(expected)
    }
}
