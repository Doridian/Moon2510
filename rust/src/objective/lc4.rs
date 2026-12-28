//! DS_LC_M0401 on normal difficulty. Store the dates when each poll
//! succeeded. The two wave timers can then be reconstructed exactly,
//! including the shorter first interval on timer 1.
use super::{ENEMY as UCS, HUMAN as LC};
use crate::session::{TICKS_PER_TURN, invalid, take};
use crate::world::{Player, Pos, World};
use std::io;

const ED: Player = Player(2);
const INTRO: u32 = 204;
const CAMERA: u32 = 21;
const PAUSE: u32 = 51;
const POLL: u32 = 101;
const AIR: u32 = 11_000;
const FIRST_GROUND: u32 = 7_000;
const GROUND: u32 = 8_000;

fn due(t: u32, first: u32, period: u32) -> bool {
    t.checked_sub(first)
        .is_some_and(|age| age.is_multiple_of(period))
}

fn point(w: &World, i: usize) -> Pos {
    w.lc4_point(i).expect("validated LC4 point")
}

fn centre(w: &World) -> Pos {
    Pos {
        x: w.land().width() / 2,
        y: w.land().height() / 2,
    }
}

// Several markers lie on the edge of a building, away from its anchor.
// Vehicles crossing a target cell do not delay the second strike.
fn clear(w: &World, first: usize) -> bool {
    (first..first + 3).all(|i| {
        w.unit_at(point(w, i))
            .is_none_or(|u| u.building().is_none())
    })
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Lc4 {
    tick: u32,
    ed_clear: u32,
    lc_clear: u32,
    found: u32,
    capture: u32,
    empty: u32,
    defeat: u32,
    hq_loss: bool,
    casualty: bool,
}

impl Lc4 {
    pub(crate) fn new(w: &World) -> io::Result<Self> {
        Self::default().validated(w)
    }

    fn start(self) -> u32 {
        self.lc_clear + CAMERA
    }
    pub fn deployed(self) -> bool {
        self.lc_clear != 0 && self.tick >= self.start()
    }
    pub fn discovered(self) -> bool {
        self.found != 0
    }
    /// The script has recognized the ownership change and ordered the
    /// final strike. The building may have changed sides between polls.
    pub fn captured(self) -> bool {
        self.capture != 0
    }
    pub fn cleaned(self) -> bool {
        self.empty != 0 && self.tick >= self.empty + PAUSE
    }
    pub fn enemy_ai(self) -> bool {
        self.deployed() && !self.captured()
    }
    pub fn controls(self) -> bool {
        let t = self.tick;
        (INTRO..INTRO + CAMERA).contains(&t)
            || self.deployed()
                && (!self.discovered() || t >= self.found + PAUSE)
                && (!self.captured() || t < self.capture + CAMERA || self.outcome() == Some(true))
    }
    pub fn may_order(self, player: Player) -> bool {
        match player {
            LC => self.controls(),
            UCS => self.enemy_ai(),
            _ => false,
        }
    }
    pub fn enabled(self) -> [bool; 3] {
        [
            self.tick >= INTRO,
            self.deployed(),
            self.discovered() && self.tick >= self.found + PAUSE,
        ]
    }
    pub fn goals(self) -> [u8; 3] {
        let mut values = [
            u8::from(self.deployed()),
            u8::from(self.outcome() == Some(true)),
            u8::from(self.captured()),
        ];
        if self.defeat != 0 {
            if !self.hq_loss {
                values[1] = 2;
            }
            if self.discovered() {
                values[2] = 2;
            }
        }
        values
    }
    fn terminal(self) -> Option<u32> {
        if self.defeat != 0 {
            Some(self.defeat + PAUSE)
        } else if self.empty != 0 {
            Some(self.empty + 2 * PAUSE)
        } else {
            None
        }
    }
    pub fn result_tick(self) -> Option<u64> {
        self.terminal()
            .filter(|&end| self.tick >= end)
            .map(u64::from)
    }
    pub fn outcome(self) -> Option<bool> {
        self.result_tick().map(|_| self.defeat == 0)
    }
    pub(super) fn description(self) -> String {
        match self.outcome() {
            Some(true) => "LC victory - UCS base destroyed",
            _ if self.hq_loss => "LC defeat - UCS headquarters lost before capture",
            _ if self.defeat != 0 => "LC defeat - all forces lost",
            _ if self.captured() => "LC - clear the headquarters for the final strike",
            _ if self.discovered() => "LC - capture the UCS headquarters intact",
            _ if self.deployed() => "LC - locate the UCS headquarters",
            _ if self.ed_clear != 0 => "LC - survive the air raid",
            _ => "LC - destroy the ED base",
        }
        .into()
    }

    pub fn timers(self) -> [u32; 4] {
        if !self.enemy_ai() {
            return [0; 4];
        }
        let next = |first: u32, period: u32| {
            let at = self.start() + first;
            if self.tick < at {
                at
            } else {
                at + ((self.tick - at) / period + 1) * period
            }
        };
        [next(AIR, AIR), next(FIRST_GROUND, GROUND), 0, 0]
    }

    fn wave(w: &mut World, air: bool) {
        // Both timers draw before checking whether a group can be sent.
        let index = if w.draw_random().is_multiple_of(2) {
            5
        } else {
            1
        };
        let count = if air {
            3
        } else if w.explored(LC, point(w, 11)) {
            let armed = w
                .units()
                .filter(|u| {
                    u.player() == LC
                        && u.building().is_none()
                        && u.weapon_damage().is_some()
                        && !u.is_builder()
                        && !u.is_carrier()
                })
                .count();
            3 * (armed / 4).min(14)
        } else {
            0
        };
        if count > 0 {
            w.lc4_wave(air, point(w, index), count);
        }
    }

    fn opening(&mut self, w: &mut World) {
        let t = self.tick;
        if t == INTRO {
            w.show_lc_area(point(w, 12), 20);
            w.lc4_strike(0, [1, 2, 3]);
        } else if self.ed_clear == 0 {
            if due(t, INTRO + CAMERA, CAMERA) {
                w.show_lc_area(point(w, 12), 20);
                if clear(w, 1) {
                    self.ed_clear = t;
                    w.lc4_strike(4, [5, 6, 7]);
                }
            }
        } else if self.lc_clear == 0 {
            if t == self.ed_clear + PAUSE {
                w.lc4_kill(ED, centre(w), 200);
                w.lc4_kill(UCS, point(w, 12), 20);
            }
            if due(t, self.ed_clear + PAUSE, 31) && clear(w, 5) {
                self.lc_clear = t;
            }
        } else if t == self.start() {
            w.lc4_kill(LC, point(w, 13), 12);
            w.lc4_kill(UCS, point(w, 13), 20);
            w.lc4_deploy();
        }
    }

    fn assault(&mut self, w: &mut World) {
        if self.defeat != 0 {
            return;
        }
        let t = self.tick;
        if !self.discovered() {
            if due(t, self.start() + POLL, POLL) {
                // Discovery wins a simultaneous poll and carries the death
                // flag into the capture checks. Also advance if a destroyed
                // HQ would otherwise leave the player looking for it forever.
                if w.explored(LC, point(w, 8)) || w.lc4_hq().is_none() {
                    self.found = t;
                } else if std::mem::take(&mut self.casualty) && w.conquest_counts(LC) == (0, 0) {
                    self.defeat = t;
                }
            }
        } else if due(t, self.found + PAUSE + POLL, POLL) {
            // Require the actual HQ. A passing LC vehicle on the former
            // footprint also reports the LC owner bit to the ECO script.
            let lost = std::mem::take(&mut self.casualty);
            if w.lc4_hq().is_none() {
                self.hq_loss = true;
                self.defeat = t;
            } else if lost && w.conquest_counts(LC) == (0, 0) {
                self.defeat = t;
            } else if w.lc4_captured() {
                self.capture = t;
                w.lc4_alliance();
            } else if w.credits(UCS) < 1000 {
                w.lc4_grant(4000);
            }
        }
    }

    fn finish(&mut self, w: &mut World) {
        let t = self.tick;
        if self.empty == 0 {
            if due(t, self.capture + CAMERA, CAMERA) {
                let hq = point(w, 8);
                w.show_lc_area(hq, 20);
                // Now *any* remaining object delays the departure.
                if w.unit_at(hq).is_none() {
                    self.empty = t;
                }
            }
        } else if t == self.empty + PAUSE {
            w.lc4_kill(UCS, centre(w), 200);
            w.lc4_kill(LC, point(w, 8), 10);
        }
    }

    pub(super) fn step(&mut self, w: &mut World) {
        if self.result_tick().is_some() {
            return;
        }
        let [air, ground, ..] = self.timers();
        let opening = !self.deployed();
        self.tick += 1;
        if opening {
            self.opening(w);
        } else if self.captured() {
            self.finish(w);
        } else {
            self.assault(w);
        }
        // The state runs first. Capture cancels both events even if due
        // now. A defeat sleep leaves them active, in index order.
        if self.enemy_ai() {
            if air == self.tick {
                Self::wave(w, true);
            }
            if ground == self.tick {
                Self::wave(w, false);
            }
        }
    }

    pub(super) fn after_step(&mut self, w: &World) {
        let (vehicle, building) = w.lc4_losses();
        if self.enemy_ai() && self.defeat == 0 {
            self.casualty |= vehicle || building;
        }
    }

    pub(super) fn encode(self) -> Vec<u8> {
        let mut bytes = vec![18, u8::from(self.casualty) | u8::from(self.hq_loss) << 1];
        for t in [
            self.ed_clear,
            self.lc_clear,
            self.found,
            self.capture,
            self.empty,
            self.defeat,
        ] {
            bytes.extend(t.to_le_bytes());
        }
        bytes
    }

    pub(super) fn decode(mut data: &[u8], w: &World) -> io::Result<Self> {
        let [flags] = take(&mut data)?;
        let mut dates = [0; 6];
        for t in &mut dates {
            *t = u32::from_le_bytes(take(&mut data)?);
        }
        if !data.is_empty() || flags > 3 || dates.iter().any(|&t| t > i32::MAX as u32) {
            return Err(invalid("invalid LC4 state"));
        }
        let [ed_clear, lc_clear, found, capture, empty, defeat] = dates;
        let mut goal = Self {
            tick: u32::try_from(w.tick()).map_err(|_| invalid("LC4 clock overflow"))?,
            ed_clear,
            lc_clear,
            found,
            capture,
            empty,
            defeat,
            casualty: flags & 1 != 0,
            hq_loss: flags & 2 != 0,
        };
        if let Some(end) = goal.terminal() {
            goal.tick = goal.tick.min(end);
        }
        goal.validated(w)
    }

    fn valid_schedule(self) -> bool {
        let t = self.tick;
        let dates = [
            self.ed_clear,
            self.lc_clear,
            self.found,
            self.capture,
            self.empty,
            self.defeat,
        ];
        if t > i32::MAX as u32
            || dates.into_iter().any(|date| date > t)
            || self.ed_clear != 0 && !due(self.ed_clear, INTRO + CAMERA, CAMERA)
            || self.lc_clear != 0
                && (self.ed_clear == 0 || !due(self.lc_clear, self.ed_clear + PAUSE, 31))
            || self.discovered()
                && (!self.deployed() || !due(self.found, self.start() + POLL, POLL))
            || self.captured()
                && (!self.discovered() || !due(self.capture, self.found + PAUSE + POLL, POLL))
            || self.empty != 0
                && (!self.captured() || !due(self.empty, self.capture + CAMERA, CAMERA))
            || self.hq_loss && (self.defeat == 0 || !self.discovered())
            || self.casualty && (!self.enemy_ai() || self.defeat != 0)
        {
            return false;
        }
        let first = if self.discovered() {
            self.found + PAUSE + POLL
        } else {
            self.start() + POLL
        };
        self.defeat == 0 || self.enemy_ai() && due(self.defeat, first, POLL)
    }

    fn validated(self, w: &World) -> io::Result<Self> {
        if !self.valid_schedule()
            || w.tick()
                .checked_sub(self.tick.into())
                .is_none_or(|age| age >= TICKS_PER_TURN as u64)
            || !w.lc4()
            || !w.tracks_exploration()
            || (self.ed_clear != 0) != w.lc4_second_strike()
            || self.deployed() != w.lc4_deployed()
            || self.captured() != w.lc4_allied()
            || self.deployed()
                && !w.lc4_waves_fit(u64::from(
                    if self.captured() {
                        self.capture - 1
                    } else {
                        self.tick
                    } - self.start(),
                ))
            || self.ed_clear != 0 && !clear(w, 1)
            || self.lc_clear != 0 && !clear(w, 5)
            || self.discovered() && !w.explored(LC, point(w, 8)) && w.lc4_hq().is_some()
            || self.empty != 0 && w.lc4_hq().is_some()
            || self.casualty && w.lost_units() == 0
            || self.hq_loss && w.lc4_hq().is_some()
            || self.defeat != 0 && !self.hq_loss && w.conquest_counts(LC) != (0, 0)
        {
            return Err(invalid("inconsistent LC4 schedule"));
        }
        Ok(self)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn deployed(tick: u32) -> Lc4 {
        Lc4 {
            tick,
            ed_clear: 225,
            lc_clear: 276,
            ..Lc4::default()
        }
    }

    #[test]
    fn camera_and_attack_timers_follow_the_script_clock() {
        assert!(
            Lc4 {
                tick: 204,
                ..Lc4::default()
            }
            .controls()
        );
        assert!(!deployed(296).controls());
        assert!(!deployed(296).enemy_ai());
        assert_eq!(deployed(296).timers(), [0; 4]);
        assert_eq!(deployed(297).timers(), [11_297, 7_297, 0, 0]);
        assert!(deployed(297).may_order(LC));
        assert!(deployed(297).may_order(UCS));
        assert!(!deployed(297).may_order(ED));
        assert_eq!(deployed(7_297).timers(), [11_297, 15_297, 0, 0]);
        assert_eq!(deployed(55_296).timers(), [55_297, 55_297, 0, 0]);
        assert_eq!(deployed(55_297).timers(), [66_297, 63_297, 0, 0]);
        let mut g = Lc4 {
            found: 398,
            ..deployed(398)
        };
        assert!(!g.controls());
        assert_eq!(g.enabled(), [true, true, false]);
        g.tick = 449;
        assert!(g.controls());
        assert_eq!(g.enabled(), [true; 3]);
        g.capture = 550;
        g.tick = 550;
        assert!(g.controls());
        assert_eq!(g.timers(), [0; 4]);
        assert!(!g.enemy_ai());
        g.tick = 571;
        assert!(!g.controls());
        assert_eq!(g.goals(), [1, 0, 1]);
    }

    #[test]
    fn outcomes_and_unreachable_schedules() {
        // Controlled ECO run with delayed ED and LC building destruction.
        let won = Lc4 {
            tick: 1749,
            ed_clear: 309,
            lc_clear: 515,
            found: 839,
            capture: 1395,
            empty: 1647,
            ..Lc4::default()
        };
        assert!(won.valid_schedule());
        assert_eq!(won.result_tick(), Some(1749));
        assert_eq!(won.outcome(), Some(true));
        assert!(won.controls());
        assert_eq!(won.goals(), [1; 3]);
        assert!(!Lc4 { tick: 1697, ..won }.cleaned());
        assert!(Lc4 { tick: 1698, ..won }.cleaned());
        assert_eq!(Lc4 { tick: 1748, ..won }.outcome(), None);

        let wiped = Lc4 {
            defeat: 398,
            ..deployed(449)
        };
        let failed = Lc4 {
            found: 398,
            defeat: 550,
            ..deployed(601)
        };
        for (state, goals) in [
            (wiped, [1, 2, 0]),
            (failed, [1, 2, 2]),
            (
                Lc4 {
                    hq_loss: true,
                    ..failed
                },
                [1, 0, 2],
            ),
        ] {
            assert!(state.valid_schedule());
            assert_eq!(state.goals(), goals);
            assert_eq!(state.outcome(), Some(false));
            assert_eq!(
                Lc4 {
                    tick: state.tick - 1,
                    ..state
                }
                .outcome(),
                None
            );
        }

        for bad in [
            Lc4 {
                ed_clear: 308,
                ..won
            },
            Lc4 {
                lc_clear: 516,
                ..won
            },
            Lc4 { found: 0, ..won },
            Lc4 { found: 838, ..won },
            Lc4 {
                capture: 1394,
                ..won
            },
            Lc4 { empty: 1648, ..won },
            Lc4 { defeat: 991, ..won },
            Lc4 {
                hq_loss: true,
                ..won
            },
            Lc4 {
                casualty: true,
                ..won
            },
            Lc4 {
                defeat: 549,
                ..failed
            },
            Lc4 {
                capture: u32::MAX,
                ..won
            },
        ] {
            assert!(!bad.valid_schedule());
        }
    }
}
