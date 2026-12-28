//! LS_UCS_M05. Dates encode script sleeps, including the distinction
//! between an event selecting the next state and waking that state.
use super::{ENEMY, HUMAN};
use crate::session::{TICKS_PER_TURN, invalid, take};
use crate::world::{Player, Pos, World};
use std::io;
const LC: Player = Player(2);
const INTRO: u32 = 404;
const CAMERA: u32 = 21;
const POLL: u32 = 101;
const LIMIT: u32 = 18_000;
// First state wake after the deadline, followed by sixty camera sleeps.
const ATTACK: u32 = 2 + (LIMIT - 2).div_ceil(POLL) * POLL;
const AUTO_CLEAR: u32 = ATTACK + 61 * CAMERA;
const CONTROL_DELAY: u32 = 35 * CAMERA + 11;

fn due(t: u32, start: u32, period: u32) -> bool {
    t.checked_sub(start)
        .is_some_and(|d| d.is_multiple_of(period))
}
fn reached(t: u32, at: u32) -> bool {
    at != 0 && t >= at
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Ucs5 {
    points: [Pos; 20],
    tick: u32,
    rebels: u32,
    route: u8,
    contact: u32,
    builder: u32,
    clear: u32,
    loss: bool,
    eliminated: bool,
    end: u32,
}
impl Ucs5 {
    pub(crate) fn new(w: &World, points: [Pos; 20]) -> io::Result<Self> {
        Self {
            points,
            tick: 0,
            rebels: 0,
            route: 0,
            contact: 0,
            builder: 0,
            clear: 0,
            loss: false,
            eliminated: false,
            end: 0,
        }
        .validated(w)
    }

    pub fn point(self, i: usize) -> Option<Pos> {
        self.points.get(i).copied()
    }
    pub fn gate(self) -> Pos {
        self.points[0]
    }
    pub fn enemy_ai(self) -> bool {
        reached(self.tick, self.builder)
    }
    pub fn cleared(self) -> bool {
        reached(self.tick, self.clear) && self.end != self.clear
    }
    fn intervention(self) -> bool {
        self.clear == self.builder + AUTO_CLEAR
            && self.tick >= self.builder + ATTACK
            && self.end != self.builder + ATTACK
    }
    pub fn lc_ai(self) -> bool {
        self.contact != 0 && (!self.intervention() || self.tick >= self.clear + 20)
    }
    pub fn enabled(self) -> [bool; 2] {
        [
            self.enemy_ai(),
            self.cleared() && self.tick >= self.clear + CAMERA && self.end != self.clear + CAMERA,
        ]
    }
    pub fn goals(self) -> [u8; 2] {
        [
            u8::from(self.enabled()[1]),
            u8::from(self.outcome() == Some(true)),
        ]
    }
    pub fn controls(self) -> bool {
        self.enabled()[1] || self.enemy_ai() && !self.intervention() && !self.cleared()
    }
    pub fn timer(self) -> u32 {
        if self.enemy_ai() && self.clear == 0 {
            self.builder + LIMIT
        } else {
            0
        }
    }
    pub fn timers(self) -> [u32; 4] {
        if !self.enemy_ai() {
            return [0; 4];
        }
        let wind = self.builder + ((self.tick - self.builder) / 1000 + 1) * 1000;
        let reveal = if self.cleared() && self.tick - self.clear < 1000 {
            self.clear + ((self.tick - self.clear) / 20 + 1) * 20
        } else {
            0
        };
        [
            wind,
            self.timer(),
            if self.timer() != 0 {
                self.builder + 3000
            } else {
                0
            },
            reveal,
        ]
    }
    pub fn result_tick(self) -> Option<u64> {
        (self.end != 0).then_some(u64::from(self.end))
    }
    pub fn outcome(self) -> Option<bool> {
        self.result_tick().map(|_| !self.eliminated)
    }
    pub(super) fn description(self) -> String {
        match self.outcome() {
            Some(true) => "UCS victory - LC base destroyed",
            Some(false) => "UCS defeat - base and vehicles lost",
            None if self.rebels == 0 => "UCS - escorts entering the surface",
            None if !self.enemy_ai() => "UCS - follow the rebel convoy",
            None if !self.controls() => "UCS - LC intervention",
            None if self.cleared() => "UCS - destroy the LC base",
            None => "UCS - destroy the rebel base",
        }
        .into()
    }

    fn opening(&mut self, w: &mut World, t: u32) {
        let p = self.points;
        if self.rebels == 0 {
            if due(t, INTRO, CAMERA) && w.explored(HUMAN, p[0]) {
                self.rebels = t;
                w.ucs5_rebels(p[3], p[2], p[4]);
            }
            return;
        }
        if !due(t, self.rebels + 301, CAMERA) {
            return;
        }
        if self.route == 0 {
            if w.explored(ENEMY, p[7]) {
                self.route = 7;
            } else {
                w.show_ed_area(p[0], 15);
            }
            return;
        }
        if self.contact == 0 {
            for &point in &p[4..=14] {
                if w.explored(ENEMY, point) {
                    w.show_ed_area(point, 15);
                }
            }
            if !w.explored(ENEMY, p[usize::from(self.route)]) {
                return;
            }
            if self.route != 4 {
                self.route = if self.route == 14 { 4 } else { self.route + 1 };
                return;
            }
            self.contact = t;
        } else if self.loss && self.builder == 0 {
            // A single casualty latches the counter for 36 consecutive polls.
            self.builder = t + CONTROL_DELAY;
        }
        if self.builder == 0 || t < self.builder - 11 {
            w.show_ed_area(
                Pos {
                    x: p[4].x,
                    y: p[4].y + 8,
                },
                20,
            );
        }
    }

    pub(super) fn step(&mut self, w: &mut World) {
        if self.end != 0 {
            return;
        }
        let t = self.tick + 1;
        self.tick = t;
        if !self.enemy_ai() {
            self.opening(w, t);
            return;
        }
        let p = self.points;
        if t == self.builder {
            w.ucs5_builder();
            self.loss = false;
            return;
        }
        let first = due(t, self.builder + 2, POLL);
        let second = self.cleared() && due(t, self.clear + 2 * CAMERA, POLL);
        if self.eliminated {
            if self.loss_wake() {
                self.end = t;
            }
        } else if self.clear == 0 && first {
            if std::mem::take(&mut self.loss) && w.conquest_counts(ENEMY).1 == 0 {
                self.clear = t + POLL;
            }
        } else if self.intervention() && t < self.clear && due(t, self.builder + ATTACK, CAMERA) {
            if t == self.builder + ATTACK {
                w.ucs5_lc(p[15], [p[16]; 2], 10);
            }
            w.show_ed_area(p[16], if t + CAMERA == self.clear { 20 } else { 40 });
        } else if t == self.clear {
            if w.clear_ucs5_rebels() {
                self.after_step(w, true);
            }
            w.ucs5_lc(p[17], [p[18], p[19]], 3);
        } else if self.cleared() && t == self.clear + CAMERA {
            w.show_ed_area(p[17], 20);
        } else if second && std::mem::take(&mut self.loss) && w.conquest_counts(LC).1 == 0 {
            self.end = t;
        }
        // Timers run after the state. Expiry selects the LC attack for
        // the next wake. Timer 0 requests wind, timer 2 has an empty body.
        if self.clear == 0 && t == self.builder + LIMIT {
            self.clear = self.builder + AUTO_CLEAR;
            // Timer 1 explicitly selects state 8 even when a loss selected
            // defeat during the previous sleep. Another death rechecks it.
            self.eliminated = false;
        }
        if self.cleared() && t - self.clear < 1000 && due(t, self.clear, 20) {
            w.show_ed_area(p[17], 30);
        }
    }

    fn loss_wake(self) -> bool {
        let t = self.tick;
        if self.clear != 0 && t > self.clear {
            t == self.clear + CAMERA || due(t, self.clear + 2 * CAMERA, POLL)
        } else if self.clear == self.builder + AUTO_CLEAR {
            due(t, self.builder + ATTACK, CAMERA)
        } else {
            due(t, self.builder + 2, POLL)
        }
    }

    pub(super) fn after_step(&mut self, w: &World, loss: bool) {
        if loss && self.end == 0 {
            self.loss = true;
            self.eliminated = self.enemy_ai() && w.conquest_counts(HUMAN) == (0, 0);
        }
    }

    pub(super) fn encode(self) -> Vec<u8> {
        let mut out = vec![
            15,
            self.route,
            u8::from(self.loss) | u8::from(self.eliminated) << 1,
        ];
        for v in [
            self.rebels,
            self.contact,
            self.builder,
            self.clear,
            self.end,
        ] {
            out.extend(v.to_le_bytes());
        }
        for p in self.points {
            out.extend(p.x.to_le_bytes());
            out.extend(p.y.to_le_bytes());
        }
        out
    }
    pub(super) fn decode(mut data: &[u8], w: &World) -> io::Result<Self> {
        let [route, flags] = take(&mut data)?;
        let mut times = [0; 5];
        for t in &mut times {
            *t = u32::from_le_bytes(take(&mut data)?);
        }
        let [rebels, contact, builder, clear, end] = times;
        let mut points = [Pos { x: 0, y: 0 }; 20];
        for p in &mut points {
            p.x = u16::from_le_bytes(take(&mut data)?);
            p.y = u16::from_le_bytes(take(&mut data)?);
        }
        if flags > 3 || !data.is_empty() {
            return Err(invalid("invalid UCS5 state"));
        }
        let tick = if end == 0 {
            u32::try_from(w.tick()).map_err(|_| invalid("UCS5 clock overflow"))?
        } else {
            end
        };
        Self {
            points,
            route,
            loss: flags & 1 != 0,
            eliminated: flags & 2 != 0,
            rebels,
            contact,
            builder,
            clear,
            end,
            tick,
        }
        .validated(w)
    }

    fn validated(self, w: &World) -> io::Result<Self> {
        let t = self.tick;
        let p = self.points;
        let human_lost = self.enemy_ai() && w.conquest_counts(HUMAN) == (0, 0);
        if [self.rebels, self.contact, self.builder, self.clear, t]
            .into_iter()
            .any(|x| x > i32::MAX as u32)
            || w.tick()
                .checked_sub(t.into())
                .is_none_or(|age| age >= TICKS_PER_TURN as u64)
            || !w.ucs5()
            || !w.ucs5_issues_match(self.rebels != 0, self.intervention(), self.cleared())
            || !w.tracks_exploration()
            || !w.gates().any(|gate| gate == p[0])
            || w.ucs5_route() != Some((p[2], p[4]))
            || !w.standable(p[4])
            || self.enemy_ai() != w.has_constructor()
            || p.into_iter().any(|at| w.land().point(at.x, at.y).is_none())
            || p[4].y.checked_add(8).is_none_or(|y| y >= w.land().height())
            || !matches!(self.route, 0 | 4 | 7..=14)
            || self.rebels == 0 && self.route != 0
            || self.rebels != 0
                && (!due(self.rebels, INTRO, CAMERA) || self.rebels > t || !w.explored(HUMAN, p[0]))
            || self.route != 0 && (t < self.rebels + 301 || !w.explored(ENEMY, p[7]))
            || self.contact != 0
                && (self.route != 4
                    || self.contact > t
                    || !due(self.contact, self.rebels + 301 + 9 * CAMERA, CAMERA)
                    || !w.explored(ENEMY, p[4]))
            || self.builder != 0
                && (self.contact == 0
                    || self.builder > t + CONTROL_DELAY
                    || !due(self.builder, self.contact + CAMERA + CONTROL_DELAY, CAMERA))
            || self.clear != 0
                && (!self.enemy_ai()
                    || if self.clear == self.builder + AUTO_CLEAR {
                        t < self.builder + LIMIT
                    } else {
                        self.clear > t + POLL
                            || self.clear > self.builder + LIMIT + POLL
                            || !due(self.clear, self.builder + 2 + POLL, POLL)
                    })
            || self.enemy_ai() && self.clear == 0 && t >= self.builder + LIMIT
            || self.cleared() && w.conquest_counts(ENEMY) != (0, 0)
            || self.eliminated && !human_lost
            || human_lost && !self.eliminated && self.clear != self.builder + AUTO_CLEAR
            || (self.loss || self.builder != 0) && w.lost_units() == 0
            || self.end != 0 && !self.enemy_ai()
            || self.end != 0 && !self.loss_wake()
            || self.outcome() == Some(true)
                && (!self.cleared()
                    || !due(t, self.clear + 2 * CAMERA, POLL)
                    || w.conquest_counts(LC).1 != 0)
        {
            return Err(invalid("inconsistent UCS5 schedule"));
        }
        Ok(self)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{archive::Archive, objective::Objective, session::Session};

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ucs5_snapshot_schedule() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_ucsmission5")?;
        let game = Session::ucs5(land, &mission, &data.parameters()?, &data, 12)?;
        let Objective::Ucs5(goal) = game.objective() else {
            unreachable!()
        };
        let bytes = goal.encode();
        assert_eq!(Ucs5::decode(&bytes[1..], game.world())?, goal);
        for len in 1..bytes.len() {
            assert!(Ucs5::decode(&bytes[1..len], game.world()).is_err());
        }
        for state in [
            Ucs5 { route: 4, ..goal },
            Ucs5 {
                builder: u32::MAX,
                ..goal
            },
            Ucs5 { end: 1, ..goal },
            Ucs5 {
                contact: 894,
                ..goal
            },
            Ucs5 { loss: true, ..goal },
            Ucs5 {
                clear: ATTACK,
                ..goal
            },
        ] {
            assert!(Ucs5::decode(&state.encode()[1..], game.world()).is_err());
        }
        let mut rerouted = goal;
        rerouted.points.swap(2, 4);
        assert!(Ucs5::decode(&rerouted.encode()[1..], game.world()).is_err());
        Ok(())
    }
}
