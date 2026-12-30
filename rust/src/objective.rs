//! Hand-ported mission objectives. ED production lessons run separately
//! from the scouting and elimination timer. UCS can also discover tunnel points.
mod ed;
mod ed1;
mod lc;
mod lc10;
mod lc2;
mod lc3;
mod lc4;
mod lc5;
mod lc6;
mod lc7;
mod tutorial_lc;
pub use tutorial_lc::TutorialLc;
mod lc8;
mod lc9;
pub use lc::Lc;
pub use lc2::Lc2;
pub use lc3::Lc3;
pub use lc4::Lc4;
pub use lc5::Lc5;
pub use lc6::Lc6;
pub use lc7::Lc7;
pub use lc8::Lc8;
pub use lc9::Lc9;
mod ed10;
pub use lc10::Lc10;
mod ed2;
mod ed3;
mod ed4;
mod ed5;
mod ed6;
mod ed7;
mod ed8;
mod ed9;
mod passage;
mod salvage;
pub use ed1::Ed1;
pub use ed2::Ed2;
pub use ed3::Ed3;
pub use ed4::Ed4;
pub use ed5::Ed5;
pub use ed6::Ed6;
pub use ed7::Ed7;
pub use ed8::Ed8;
pub use ed9::Ed9;
pub use ed10::Ed10;
pub use passage::Passage;
mod tutorial_ucs;
pub use salvage::Salvage;
mod tutorial_ed3;
mod ucs;
mod ucs10;
mod ucs2;
mod ucs3;
mod ucs4;
mod ucs5;
mod ucs6;
mod ucs7;
mod ucs8;
mod ucs9;
use crate::session::invalid;
use crate::world::{Player, Pos, UnitId, World};
pub use ed::BuildLessons;
use std::io;
pub use tutorial_ed3::TutorialEd3;
pub use tutorial_ucs::TutorialUcs;
pub use ucs::Ucs;
pub use ucs2::{DEADLINE, Defense, WAVE_INTERVAL};
pub use ucs3::Conquest;
pub use ucs4::Siege;
pub use ucs5::Ucs5;
pub use ucs6::Ucs6;
pub use ucs7::Ucs7;
pub use ucs8::Ucs8;
pub use ucs9::Ucs9;
pub use ucs10::Ucs10;

const PERIOD: u64 = 100;
const ENEMY: Player = Player(0);
const HUMAN: Player = Player(1);

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub enum Objective {
    #[default]
    None,
    TutorialEd {
        complete: bool,
    },
    EdScout {
        start: Pos,
        lessons: BuildLessons,
        found: bool,
        complete: bool,
    },
    Ucs(Ucs),
    Defense(Defense),
    Conquest(Conquest),
    Siege(Siege),
    Ucs5(Ucs5),
    Ucs6(Ucs6),
    Ucs7(Ucs7),
    Ucs8(Ucs8),
    Ucs9(Ucs9),
    Ucs10(Ucs10),
    TutorialUcs(TutorialUcs),
    TutorialEd3(TutorialEd3),
    Ed1(Ed1),
    Ed2(Ed2),
    Ed3(Ed3),
    Ed4(Ed4),
    Ed5(Ed5),
    Ed6(Ed6),
    Ed7(Ed7),
    Ed8(Ed8),
    Ed9(Ed9),
    Ed10(Ed10),
    Passage(Passage),
    Salvage(Salvage),
    Lc(Lc),
    Lc2(Lc2),
    Lc3(Lc3),
    Lc4(Lc4),
    Lc5(Lc5),
    Lc6(Lc6),
    Lc7(Lc7),
    TutorialLc(TutorialLc),
    Lc8(Lc8),
    Lc9(Lc9),
    Lc10(Lc10),
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum EdLesson {
    Waiting,
    Active,
    Complete,
}

pub type PowerLesson = EdLesson;

impl Objective {
    /// Deployment compacts the original mission slots in ascending order.
    pub fn tutorial_ed(slots: &[u8], world: &World) -> io::Result<Self> {
        if slots != [1, 2] || world.tick() != 0 {
            return Err(invalid("expected a new ED tutorial with slots 1 and 2"));
        }
        Self::decode(&[1], world)
    }

    /// Mission starts and world positions share the same level-local origin.
    pub fn ed_scout(slots: &[u8], world: &World, enemy_start: Pos) -> io::Result<Self> {
        Self::tutorial_ed(slots, world)?;
        if !world.tracks_exploration() {
            return Err(invalid("ED scouting requires exploration history"));
        }
        if world.land().point(enemy_start.x, enemy_start.y).is_none() {
            return Err(invalid("ED enemy start outside level"));
        }
        Ok(Self::EdScout {
            start: enemy_start,
            lessons: BuildLessons::default(),
            found: false,
            complete: false,
        })
    }

    pub fn ucs(world: &World, tracked: UnitId, first: Pos, exit: Pos) -> io::Result<Self> {
        Ucs::new(world, tracked, first, None, exit).map(Self::Ucs)
    }

    pub fn ucs_with_tunnels(
        world: &World,
        tracked: UnitId,
        first: Pos,
        tunnel: Pos,
        exit: Pos,
    ) -> io::Result<Self> {
        Ucs::new(world, tracked, first, Some(tunnel), exit).map(Self::Ucs)
    }

    pub fn is_ed(self) -> bool {
        matches!(self, Self::TutorialEd { .. } | Self::EdScout { .. })
    }

    pub fn is_scout(self) -> bool {
        matches!(self, Self::EdScout { .. })
    }

    pub fn scout_target(self) -> Option<Pos> {
        match self {
            Self::EdScout {
                start,
                found: false,
                ..
            } => Some(start),
            _ => None,
        }
    }

    pub fn found_base(self) -> bool {
        matches!(self, Self::EdScout { found: true, .. })
    }

    pub fn power_lesson(self) -> Option<PowerLesson> {
        self.ed_lesson(0)
    }

    /// TutorialEDmis goals 0 to 7. Scouting and elimination are independent.
    pub fn ed_lesson(self, goal: usize) -> Option<EdLesson> {
        match self {
            Self::EdScout { lessons, .. } => lessons.status(goal),
            _ => None,
        }
    }

    /// Smallest balance that will pass the next goal 5 check.
    pub fn ed_credit_target(self) -> Option<u32> {
        match self {
            Self::EdScout { lessons, .. } => lessons.credit_target(),
            _ => None,
        }
    }

    pub fn is_ucs(self) -> bool {
        matches!(
            self,
            Self::Ucs(_)
                | Self::Defense(_)
                | Self::Conquest(_)
                | Self::Siege(_)
                | Self::Ucs5(_)
                | Self::Ucs6(_)
                | Self::Ucs7(_)
                | Self::Ucs8(_)
                | Self::Ucs9(_)
                | Self::Ucs10(_)
                | Self::TutorialUcs(_)
        )
    }

    pub fn is_lc(self) -> bool {
        matches!(
            self,
            Self::Lc(_)
                | Self::Lc2(_)
                | Self::Lc3(_)
                | Self::Lc4(_)
                | Self::Lc5(_)
                | Self::Lc6(_)
                | Self::Lc7(_)
                | Self::TutorialLc(_)
                | Self::Lc8(_)
                | Self::Lc9(_)
                | Self::Lc10(_)
        )
    }

    pub fn is_ed5(self) -> bool {
        matches!(self, Self::Ed5(_))
    }

    pub fn is_ed4(self) -> bool {
        matches!(self, Self::Ed4(_))
    }

    pub fn is_ed3(self) -> bool {
        matches!(self, Self::Ed3(_))
    }

    pub fn is_ed2(self) -> bool {
        matches!(self, Self::Ed2(_))
    }

    pub fn is_ed1(self) -> bool {
        matches!(self, Self::Ed1(_))
    }

    pub fn is_conquest(self) -> bool {
        matches!(self, Self::Conquest(_))
    }

    pub(crate) fn before_battle(&mut self, w: &mut World) -> u32 {
        match self {
            Self::Ucs(ucs) => ucs.group_timer(w),
            Self::Conquest(c) => c.step(w),
            Self::Siege(c) => c.step(w),
            Self::Ucs6(c) => c.step(w),
            Self::Ucs7(c) => c.step(w),
            Self::Ucs8(c) => c.step(w),
            Self::Ucs9(c) => c.step(w),
            Self::Ucs10(c) => c.step(w),
            Self::TutorialUcs(c) => c.step(w),
            Self::TutorialEd3(c) => c.step(w),
            Self::Ucs5(c) => {
                c.step(w);
                if c.lc_ai() && !c.enemy_ai() {
                    w.ucs5_contact();
                }
            }
            Self::Ed1(e) => e.step(w),
            Self::Ed2(e) => e.step(w),
            Self::Ed3(e) => e.step(w),
            Self::Ed4(e) => e.step(w),
            Self::Ed5(e) => e.step(w),
            Self::Ed6(e) => e.step(w),
            Self::Ed7(e) => e.step(w),
            Self::Ed8(e) => e.step(w),
            Self::Ed9(e) => e.step(w),
            Self::Ed10(e) => e.step(w),
            Self::Passage(e) => e.step(w),
            Self::Salvage(e) => e.step(w),
            Self::Lc(e) => e.step(w),
            Self::Lc2(e) => e.step(w),
            Self::Lc3(e) => e.step(w),
            Self::Lc4(e) => e.step(w),
            Self::Lc5(e) => e.step(w),
            Self::Lc6(e) => e.step(w),
            Self::Lc7(e) => e.step(w),
            Self::TutorialLc(e) => e.step(w),
            Self::Lc8(e) => e.step(w),
            Self::Lc9(e) => e.step(w),
            Self::Lc10(e) => e.step(w),
            _ => return 0,
        }
        w.lost_units()
    }

    pub(crate) fn after_battle(&mut self, w: &World, before: u32) {
        match self {
            Self::Conquest(c) => c.after_step(w, w.lost_units() > before),
            Self::Siege(c) => c.after_step(w, w.lost_units() > before),
            Self::Lc7(c) => c.after_step(w, w.lost_units() > before),
            Self::Ucs6(c) => c.after_step(w),
            Self::Ucs7(c) => c.after_step(w),
            Self::Ucs8(c) => c.after_step(w, w.lost_units() > before),
            Self::Ucs9(c) => c.after_step(w, w.lost_units() > before),
            Self::Ucs10(c) => c.after_step(w, w.lost_units() > before),
            Self::Ucs5(c) => c.after_step(w, w.lost_units() > before),
            Self::Ed3(e) => e.after_step(w),
            Self::Lc4(e) => e.after_step(w),
            Self::Lc5(e) => e.after_step(w),
            Self::Ed4(e) => e.after_step(w, w.lost_units() > before),
            Self::Ed5(e) => e.after_step(w),
            Self::Ed6(e) => e.after_step(w),
            Self::Ed7(e) => e.after_step(w, w.lost_units() > before),
            Self::Ed8(e) => e.after_step(w, w.lost_units() > before),
            Self::Ed9(e) => e.after_step(w, w.lost_units() > before),
            Self::Ed10(e) => e.after_step(w, w.lost_units() > before),
            Self::Ed1(e) => e.after_step(w.lost_units() > before),
            _ => (),
        }
    }

    pub fn is_defense(self) -> bool {
        matches!(self, Self::Defense(_))
    }

    pub fn destination(self) -> Option<(UnitId, Pos)> {
        match self {
            Self::Ucs(ucs) => ucs.destination(),
            _ => None,
        }
    }

    /// Call immediately before World::step. Level::tick increments the
    /// mission clock and calls Mission::tick before any objects act.
    pub fn step(&mut self, world: &World) {
        if let Self::Defense(d) = self {
            d.step(world);
            return;
        }
        if let Self::Ucs(ucs) = self {
            ucs.step(world);
            return;
        }
        if let Self::EdScout {
            lessons,
            complete: false,
            ..
        } = self
            && let Some(tick) = world.tick().checked_add(1)
        {
            lessons.step(tick, world);
        }
        // Turn padding can cross a timer after a draw.
        if !self.is_ed()
            || self.complete()
            || world.tick() % PERIOD != PERIOD - 1
            || !world.units().any(|u| u.player() == HUMAN)
        {
            return;
        }
        // IsPointLocated_531 tests remembered exploration. Finding the base
        // enables goal 9 in the UI but never gates its completion check.
        if let Self::EdScout { start, found, .. } = self {
            *found |= world.explored(HUMAN, *start);
        }
        if let Self::TutorialEd { complete } | Self::EdScout { complete, .. } = self {
            // GetNumberOfUnits_542 counts vehicles, excluding buildings.
            *complete = !world
                .units()
                .any(|u| u.player() == ENEMY && u.building().is_none());
        }
    }

    /// Dispatch world events after object actions, including on the last
    /// tick of a turn, before recording that tick's checksum.
    pub fn after_step(&mut self, world: &World) {
        if let Self::Ucs(ucs) = self {
            ucs.after_step(world);
        }
    }

    pub fn complete(self) -> bool {
        match self {
            Self::None => false,
            Self::TutorialEd { complete } | Self::EdScout { complete, .. } => complete,
            Self::Ucs(ucs) => ucs.complete(),
            Self::Defense(d) => d.outcome() == Some(true),
            Self::Conquest(c) => c.outcome() == Some(true),
            Self::Siege(c) => c.outcome() == Some(true),
            Self::Ucs6(c) => c.outcome() == Some(true),
            Self::Ucs7(c) => c.outcome() == Some(true),
            Self::Ucs8(c) => c.outcome() == Some(true),
            Self::Ucs9(c) => c.outcome() == Some(true),
            Self::Ucs10(c) => c.outcome() == Some(true),
            Self::TutorialUcs(c) => c.outcome() == Some(true),
            Self::TutorialEd3(c) => c.outcome() == Some(true),
            Self::Ucs5(c) => c.outcome() == Some(true),
            Self::Ed1(e) => e.outcome() == Some(true),
            Self::Ed2(e) => e.outcome() == Some(true),
            Self::Ed3(e) => e.outcome() == Some(true),
            Self::Ed4(e) => e.outcome() == Some(true),
            Self::Ed5(e) => e.outcome() == Some(true),
            Self::Ed6(e) => e.outcome() == Some(true),
            Self::Ed7(e) => e.outcome() == Some(true),
            Self::Ed8(e) => e.outcome() == Some(true),
            Self::Ed9(e) => e.outcome() == Some(true),
            Self::Ed10(e) => e.outcome() == Some(true),
            Self::Passage(e) => e.outcome() == Some(true),
            Self::Salvage(e) => e.outcome() == Some(true),
            Self::Lc(e) => e.outcome() == Some(true),
            Self::Lc2(e) => e.outcome() == Some(true),
            Self::Lc3(e) => e.outcome() == Some(true),
            Self::Lc4(e) => e.outcome() == Some(true),
            Self::Lc5(e) => e.outcome() == Some(true),
            Self::Lc6(e) => e.outcome() == Some(true),
            Self::Lc7(e) => e.outcome() == Some(true),
            Self::TutorialLc(e) => e.victory(),
            Self::Lc8(e) => e.outcome() == Some(true),
            Self::Lc9(e) => e.outcome() == Some(true),
            Self::Lc10(e) => e.outcome() == Some(true),
        }
    }

    /// Stop this standalone exercise on goal completion or a lost/drawn
    /// skirmish. After a victory the mission clock must still reach its timer.
    pub fn finished(self, world: &World) -> bool {
        match self {
            Self::None => world.finished(),
            Self::Ucs(ucs) => ucs.finished(),
            Self::Defense(d) => d.outcome().is_some(),
            Self::Conquest(c) => c.outcome().is_some(),
            Self::Siege(c) => c.outcome().is_some(),
            Self::Ucs6(c) => c.outcome().is_some(),
            Self::Ucs7(c) => c.outcome().is_some(),
            Self::Ucs8(c) => c.outcome().is_some(),
            Self::Ucs9(c) => c.outcome().is_some(),
            Self::Ucs10(c) => c.outcome().is_some(),
            Self::TutorialUcs(c) => c.outcome().is_some(),
            Self::TutorialEd3(c) => c.outcome().is_some(),
            Self::Ucs5(c) => c.outcome().is_some(),
            Self::Ed1(e) => e.outcome().is_some(),
            Self::Ed2(e) => e.outcome().is_some(),
            Self::Ed3(e) => e.outcome().is_some(),
            Self::Ed4(e) => e.outcome().is_some(),
            Self::Ed5(e) => e.outcome().is_some(),
            Self::Ed6(e) => e.outcome().is_some(),
            Self::Ed7(e) => e.outcome().is_some(),
            Self::Ed8(e) => e.outcome().is_some(),
            Self::Ed9(e) => e.outcome().is_some(),
            Self::Ed10(e) => e.outcome().is_some(),
            Self::Passage(e) => e.outcome().is_some(),
            Self::Salvage(e) => e.outcome().is_some(),
            Self::Lc(e) => e.outcome().is_some(),
            Self::Lc2(e) => e.outcome().is_some(),
            Self::Lc3(e) => e.outcome().is_some(),
            Self::Lc4(e) => e.outcome().is_some(),
            Self::Lc5(e) => e.outcome().is_some(),
            Self::Lc6(e) => e.outcome().is_some(),
            Self::Lc7(e) => e.outcome().is_some(),
            Self::TutorialLc(e) => e.victory(),
            Self::Lc8(e) => e.outcome().is_some(),
            Self::Lc9(e) => e.outcome().is_some(),
            Self::Lc10(e) => e.outcome().is_some(),
            Self::TutorialEd { complete } | Self::EdScout { complete, .. } => {
                complete || (world.finished() && world.winner() != Some(HUMAN))
            }
        }
    }

    pub fn description(self) -> Option<String> {
        match self {
            Self::None => None,
            Self::Ucs(ucs) => Some(ucs.description()),
            Self::Defense(d) => Some(d.description()),
            Self::Conquest(c) => Some(c.description()),
            Self::Siege(c) => Some(c.description()),
            Self::Ucs6(c) => Some(c.description()),
            Self::Ucs7(c) => Some(c.description()),
            Self::Ucs8(c) => Some(c.description()),
            Self::Ucs9(c) => Some(c.description()),
            Self::Ucs10(c) => Some(c.description()),
            Self::TutorialUcs(c) => Some(c.description()),
            Self::TutorialEd3(c) => Some(c.description()),
            Self::Ucs5(c) => Some(c.description()),
            Self::Ed1(e) => Some(e.description()),
            Self::Ed2(e) => Some(e.description()),
            Self::Ed3(e) => Some(e.description()),
            Self::Ed4(e) => Some(e.description()),
            Self::Ed5(e) => Some(e.description()),
            Self::Ed6(e) => Some(e.description()),
            Self::Ed7(e) => Some(e.description()),
            Self::Ed8(e) => Some(e.description()),
            Self::Ed9(e) => Some(e.description()),
            Self::Ed10(e) => Some(e.description()),
            Self::Passage(e) => Some(e.description()),
            Self::Salvage(e) => Some(e.description()),
            Self::Lc(e) => Some(e.description()),
            Self::Lc2(e) => Some(e.description()),
            Self::Lc3(e) => Some(e.description()),
            Self::Lc4(e) => Some(e.description()),
            Self::Lc5(e) => Some(e.description()),
            Self::Lc6(e) => Some(e.description()),
            Self::Lc7(e) => Some(e.description()),
            Self::TutorialLc(e) => Some(e.description()),
            Self::Lc8(e) => Some(e.description()),
            Self::Lc9(e) => Some(e.description()),
            Self::Lc10(e) => Some(e.description()),
            Self::TutorialEd { complete: false } => {
                Some("ED goal 9 - destroy all enemy vehicles (checked every 100 ticks)".into())
            }
            Self::TutorialEd { complete: true } => Some("ED goal 9 complete".into()),
            Self::EdScout {
                start,
                lessons,
                found,
                complete,
            } => {
                if !complete && let Some(text) = lessons.description() {
                    return Some(text);
                }
                let base = if found {
                    "base found".into()
                } else {
                    format!("scout ({}, {})", start.x, start.y)
                };
                let vehicles = if complete {
                    "complete"
                } else {
                    "destroy enemy vehicles"
                };
                Some(format!("ED goal 8 - {base} | goal 9 - {vehicles}"))
            }
        }
    }

    pub fn encode(self) -> Vec<u8> {
        match self {
            Self::None => vec![0],
            Self::TutorialEd { complete: false } => vec![1],
            Self::TutorialEd { complete: true } => vec![2],
            Self::EdScout {
                start,
                lessons,
                found,
                complete,
            } => {
                let mut bytes = vec![4, u8::from(found) | (u8::from(complete) << 1)];
                bytes.extend(start.x.to_le_bytes());
                bytes.extend(start.y.to_le_bytes());
                lessons.encode(&mut bytes);
                bytes
            }
            Self::Defense(d) => d.encode(),
            Self::Conquest(c) => c.encode(),
            Self::Siege(c) => c.encode(),
            Self::Ucs6(c) => c.encode(),
            Self::Ucs7(c) => c.encode(),
            Self::Ucs8(c) => c.encode(),
            Self::Ucs9(c) => c.encode(),
            Self::Ucs10(c) => c.encode(),
            Self::TutorialUcs(c) => c.encode(),
            Self::TutorialEd3(c) => c.encode(),
            Self::Ucs5(c) => c.encode(),
            Self::Ed1(e) => e.encode(),
            Self::Ed2(e) => e.encode(),
            Self::Ed3(e) => e.encode(),
            Self::Ed4(e) => e.encode(),
            Self::Ed5(e) => e.encode(),
            Self::Ed6(e) => e.encode(),
            Self::Ed7(e) => e.encode(),
            Self::Ed8(e) => e.encode(),
            Self::Ed9(e) => e.encode(),
            Self::Ed10(e) => e.encode(),
            Self::Passage(e) => e.encode(),
            Self::Salvage(e) => e.encode(),
            Self::Lc(e) => e.encode(),
            Self::Lc2(e) => e.encode(),
            Self::Lc3(e) => e.encode(),
            Self::Lc4(e) => e.encode(),
            Self::Lc5(e) => e.encode(),
            Self::Lc6(e) => e.encode(),
            Self::Lc7(e) => e.encode(),
            Self::TutorialLc(e) => e.encode(),
            Self::Lc8(e) => e.encode(),
            Self::Lc9(e) => e.encode(),
            Self::Lc10(e) => e.encode(),
            Self::Ucs(ucs) => {
                let mut bytes = vec![3];
                ucs.encode(&mut bytes);
                bytes
            }
        }
    }

    pub fn decode(data: &[u8], world: &World) -> io::Result<Self> {
        let objective = match data {
            [0] => return Ok(Self::None),
            [10, rest @ ..] => return Lc2::decode(rest, world).map(Self::Lc2),
            [11, rest @ ..] => return Lc3::decode(rest, world).map(Self::Lc3),
            [18, rest @ ..] => return Lc4::decode(rest, world).map(Self::Lc4),
            [19, rest @ ..] => return Lc5::decode(rest, world).map(Self::Lc5),
            [20, rest @ ..] => return Lc6::decode(rest, world).map(Self::Lc6),
            [36, rest @ ..] => return TutorialLc::decode(rest, world).map(Self::TutorialLc),
            [23, rest @ ..] => return Lc7::decode(rest, world).map(Self::Lc7),
            [26, rest @ ..] => return Lc8::decode(rest, world).map(Self::Lc8),
            [29, rest @ ..] => return Lc9::decode(rest, world).map(Self::Lc9),
            [32, rest @ ..] => return Lc10::decode(rest, world).map(Self::Lc10),
            [9, rest @ ..] => return Lc::decode(rest, world).map(Self::Lc),
            [8, rest @ ..] => return Ed2::decode(rest, world).map(Self::Ed2),
            [12, rest @ ..] => return Ed3::decode(rest, world).map(Self::Ed3),
            [14, rest @ ..] => return Ed4::decode(rest, world).map(Self::Ed4),
            [16, rest @ ..] => return Ed5::decode(rest, world).map(Self::Ed5),
            [21, rest @ ..] => return Ed6::decode(rest, world).map(Self::Ed6),
            [24, rest @ ..] => return Ed7::decode(rest, world).map(Self::Ed7),
            [27, rest @ ..] => return Ed8::decode(rest, world).map(Self::Ed8),
            [37, rest @ ..] => return Salvage::decode(rest, world).map(Self::Salvage),
            [35, rest @ ..] => return Passage::decode(rest, world).map(Self::Passage),
            [30, rest @ ..] => return Ed9::decode(rest, world).map(Self::Ed9),
            [33, rest @ ..] => return Ed10::decode(rest, world).map(Self::Ed10),
            [7, rest @ ..] => return Ed1::decode(rest, world).map(Self::Ed1),
            [13, rest @ ..] => return Siege::decode(rest, world).map(Self::Siege),
            [17, rest @ ..] => return Ucs6::decode(rest, world).map(Self::Ucs6),
            [22, rest @ ..] => return Ucs7::decode(rest, world).map(Self::Ucs7),
            [25, rest @ ..] => return Ucs8::decode(rest, world).map(Self::Ucs8),
            [28, rest @ ..] => return Ucs9::decode(rest, world).map(Self::Ucs9),
            [31, rest @ ..] => return Ucs10::decode(rest, world).map(Self::Ucs10),
            [34, rest @ ..] => return TutorialUcs::decode(rest, world).map(Self::TutorialUcs),
            [38, rest @ ..] => return TutorialEd3::decode(rest, world).map(Self::TutorialEd3),
            [15, rest @ ..] => return Ucs5::decode(rest, world).map(Self::Ucs5),
            [6, rest @ ..] => return Conquest::decode(rest, world).map(Self::Conquest),
            [5, rest @ ..] => return Defense::decode(rest, world).map(Self::Defense),
            [3, rest @ ..] => return Ucs::decode(rest, world).map(Self::Ucs),
            &[tag @ (1 | 2)] => Self::TutorialEd { complete: tag == 2 },
            &[4, bits @ 0..=3, x0, x1, y0, y1, ref rest @ ..] => {
                let start = Pos {
                    x: u16::from_le_bytes([x0, x1]),
                    y: u16::from_le_bytes([y0, y1]),
                };
                let found = bits & 1 != 0;
                let complete = bits & 2 != 0;
                let lessons = BuildLessons::decode(rest, world)?;
                // Movement after a poll may reveal the cell on that same
                // tick. A completed elimination already froze movement.
                if !world.tracks_exploration()
                    || world.land().point(start.x, start.y).is_none()
                    || (found && world.tick() < PERIOD)
                    || ((found || complete) && found != world.explored(HUMAN, start))
                {
                    return Err(invalid("invalid ED exploration state"));
                }
                Self::EdScout {
                    start,
                    lessons,
                    found,
                    complete,
                }
            }
            _ => return Err(invalid("invalid mission objective encoding")),
        };
        // Both sides start with vehicles. Only the human can construct buildings.
        if !world.players().eq([ENEMY, HUMAN])
            || world
                .units()
                .any(|u| u.building().is_some() && (world.tick() == 0 || u.player() != HUMAN))
        {
            return Err(invalid("invalid tutorial deployment"));
        }
        if objective.complete()
            && (world.tick() == 0
                || !world.tick().is_multiple_of(PERIOD)
                || world.winner() != Some(HUMAN))
        {
            return Err(invalid("invalid mission objective state"));
        }
        Ok(objective)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::land::Land;
    use crate::world::{Combat, Command, Pos, UnitId};

    fn setup() -> (World, Objective, UnitId, UnitId) {
        let mut world = World::new(Land::flat(16, 16).unwrap(), 42);
        let enemy = world.spawn(ENEMY, Pos { x: 2, y: 2 }).unwrap();
        let human = world.spawn(HUMAN, Pos { x: 3, y: 2 }).unwrap();
        let fragile = Combat {
            travel: crate::world::Travel::Instant,
            max_hp: 1,
            sight: 2,
            armor: 0,
            max_temperature: 0,
            electronics: None,
            shield: None,
            weapon: Some(crate::world::Weapon::test_gun()),
        };
        for id in [enemy, human] {
            world.set_initial_profile(id, fragile, 100).unwrap();
        }
        let objective = Objective::tutorial_ed(&[1, 2], &world).unwrap();
        (world, objective, enemy, human)
    }

    fn until(world: &mut World, objective: &mut Objective, tick: u64) {
        while world.tick() < tick {
            objective.step(world);
            if objective.is_ucs() && objective.finished(world) {
                world.advance_clock().unwrap();
            } else {
                world.step().unwrap();
            }
            objective.after_step(world);
            if world.tick().is_multiple_of(5) {
                *objective = Objective::decode(&objective.encode(), world).unwrap();
            }
        }
    }

    const FIRST: Pos = Pos { x: 7, y: 2 };
    const EXIT: Pos = Pos { x: 10, y: 12 };

    fn escort() -> (World, Objective, UnitId, UnitId) {
        let (mut world, _, enemy, human) = setup();
        // Another friendly vehicle cannot substitute for the tracked one.
        world.spawn(HUMAN, Pos { x: 7, y: 3 }).unwrap();
        let escort = Objective::ucs(&world, human, FIRST, EXIT).unwrap();
        world.set_ucs().unwrap();
        (world, escort, enemy, human)
    }

    #[test]
    fn ucs_polls_before_movement_and_rechecks_the_exit() {
        let (mut world, mut goal, _, unit) = escort();
        until(&mut world, &mut goal, 85);
        world
            .issue(HUMAN, Command::Move { unit, to: FIRST })
            .unwrap();
        until(&mut world, &mut goal, 186);
        assert_eq!(goal.destination(), Some((unit, FIRST)));
        until(&mut world, &mut goal, 187);
        assert_eq!(goal.destination(), Some((unit, EXIT)));
        world
            .issue(HUMAN, Command::Move { unit, to: EXIT })
            .unwrap();
        until(&mut world, &mut goal, 288);
        world
            .issue(HUMAN, Command::Move { unit, to: FIRST })
            .unwrap();
        until(&mut world, &mut goal, 299);
        assert!(!goal.finished(&world));
        world
            .issue(HUMAN, Command::Move { unit, to: EXIT })
            .unwrap();
        until(&mut world, &mut goal, 399);
        assert!(!goal.complete());
        until(&mut world, &mut goal, 400);
        assert!(goal.complete());
        assert!(goal.finished(&world));
        assert_eq!(goal.destination(), None);
    }

    #[test]
    fn ucs_waypoints_use_native_distance_and_require_a_recent_win() {
        let (mut world, mut goal, _, unit) = escort();
        // dx=3, dy=2 gives distance four, just outside the trigger.
        let to = Pos { x: 4, y: 4 };
        world.issue(HUMAN, Command::Move { unit, to }).unwrap();
        until(&mut world, &mut goal, 86);
        assert_eq!(goal.destination(), Some((unit, FIRST)));
        // dx=3, dy=1 gives distance three, inside the trigger.
        let to = Pos { x: 4, y: 3 };
        world.issue(HUMAN, Command::Move { unit, to }).unwrap();
        until(&mut world, &mut goal, 187);
        assert_eq!(goal.destination(), Some((unit, EXIT)));
        world
            .issue(HUMAN, Command::Move { unit, to: EXIT })
            .unwrap();
        until(&mut world, &mut goal, 300);
        assert!(goal.complete());
        let bytes = goal.encode();
        for _ in 0..5 {
            world.advance_clock().unwrap();
        }
        assert!(Objective::decode(&bytes, &world).is_err());
    }

    #[test]
    fn ucs_discovers_only_the_lower_point_and_checks_the_exit_layer() {
        use crate::mission::Layer;
        let tunnel = Pos {
            x: FIRST.x,
            y: EXIT.y - 2,
        };
        let mut land = Land::flat(32, 32).unwrap();
        for y in FIRST.y..=EXIT.y {
            land = land.with_tunnel(FIRST.x, y);
        }
        for x in FIRST.x..=EXIT.x {
            land = land.with_tunnel(x, EXIT.y);
        }
        let mut world = World::new(land, 42);
        world.spawn(ENEMY, Pos { x: 21, y: 20 }).unwrap();
        let unit = world.spawn(HUMAN, FIRST).unwrap();
        world.spawn(HUMAN, tunnel).unwrap();
        let start = |w: &World, p| Objective::ucs_with_tunnels(w, unit, FIRST, p, EXIT);
        assert!(start(&world, tunnel).is_err());
        world.setup_tunnels(&[FIRST, EXIT]).unwrap();
        assert!(start(&world, Pos { x: 8, y: 4 }).is_err());
        let mut goal = start(&world, tunnel).unwrap();
        world.set_ucs().unwrap();
        assert!(world.explored_on(HUMAN, Layer::Surface, tunnel));
        assert!(!world.explored_on(HUMAN, Layer::Tunnel, tunnel));
        let state = |obj| match obj {
            Objective::Ucs(ucs) => ucs,
            _ => panic!("expected UCS objective"),
        };
        until(&mut world, &mut goal, 84);
        assert_eq!(state(goal).enabled(), [true, false, true]);
        until(&mut world, &mut goal, 90);
        assert_eq!(state(goal).goals(), [true, false, false]);
        world
            .issue(HUMAN, Command::Enter { unit, to: FIRST })
            .unwrap();
        until(&mut world, &mut goal, 187);
        assert!(!state(goal).discovered());
        world
            .issue(HUMAN, Command::Move { unit, to: tunnel })
            .unwrap();
        until(&mut world, &mut goal, 287);
        assert!(world.explored_on(HUMAN, Layer::Tunnel, tunnel));
        assert!(!state(goal).discovered());
        until(&mut world, &mut goal, 288);
        assert!(state(goal).discovered());
        let bytes = goal.encode();
        for n in 0..bytes.len() {
            assert!(Objective::decode(&bytes[..n], &world).is_err());
        }
        let mut forged = bytes.clone();
        forged[bytes.len() - 5] = 2;
        assert!(Objective::decode(&forged, &world).is_err());
        world
            .issue(HUMAN, Command::Move { unit, to: EXIT })
            .unwrap();
        until(&mut world, &mut goal, 389);
        assert_eq!(world.unit(unit).unwrap().pos(), EXIT);
        assert!(!goal.complete());
        world
            .issue(HUMAN, Command::Enter { unit, to: EXIT })
            .unwrap();
        until(&mut world, &mut goal, 489);
        assert!(!goal.complete());
        until(&mut world, &mut goal, 490);
        assert!(goal.complete());
        assert_eq!(state(goal).goals(), [true; 3]);
    }

    #[test]
    fn ucs_destruction_event_preserves_the_state_wait() {
        for (death, result) in [(1, 3), (5, 84), (85, 86), (86, 187)] {
            let (mut world, mut goal, unit, target) = escort();
            until(&mut world, &mut goal, death - 1);
            world
                .issue(ENEMY, Command::Attack { unit, target })
                .unwrap();
            until(&mut world, &mut goal, result - 1);
            assert_eq!(goal.destination(), None);
            assert!(!goal.finished(&world));
            until(&mut world, &mut goal, result.next_multiple_of(5));
            assert!(goal.finished(&world));
            assert!(!goal.complete());
            let mut bad_id = goal.encode();
            bad_id[2..6].copy_from_slice(&99u32.to_le_bytes());
            assert!(Objective::decode(&bad_id, &world).is_err());
        }
    }

    #[test]
    fn ucs_rejects_invalid_targets_schedules_and_lengths() {
        let (mut world, goal, enemy, unit) = escort();
        let factory = world.spawn_factory(HUMAN, Pos { x: 12, y: 12 }).unwrap();
        for id in [enemy, factory] {
            assert!(Objective::ucs(&world, id, FIRST, EXIT).is_err());
        }
        assert!(Objective::ucs(&world, unit, FIRST, FIRST).is_err());
        let data = goal.encode();
        for n in 0..data.len() {
            assert!(Objective::decode(&data[..n], &world).is_err());
        }
        for (idx, value) in [(1, 1), (1, 4), (1, 5), (1, 6), (6, 99), (14, 87)] {
            let mut forged = data.clone();
            forged[idx] = value;
            assert!(Objective::decode(&forged, &world).is_err());
        }
        for mut data in [data, vec![0], vec![1], vec![2]] {
            data.push(0);
            assert!(Objective::decode(&data, &world).is_err());
        }
    }

    #[test]
    fn kill_on_timer_tick_waits_for_next_event_across_restore() {
        let (mut world, mut goal, target, unit) = setup();
        until(&mut world, &mut goal, 99);
        world
            .issue(HUMAN, Command::Attack { unit, target })
            .unwrap();
        until(&mut world, &mut goal, 100);
        assert_eq!(world.winner(), Some(HUMAN));
        assert!(Objective::None.finished(&world));
        assert!(!goal.finished(&world));
        let mut restored = Objective::decode(&goal.encode(), &world).unwrap();
        until(&mut world, &mut restored, 199);
        assert!(!restored.complete());
        until(&mut world, &mut restored, 200);
        assert!(restored.complete());
        assert!(restored.finished(&world));
        assert_eq!(
            Objective::decode(&restored.encode(), &world).unwrap(),
            restored
        );
    }

    #[test]
    fn reject_factories_on_setup_and_restore() {
        let (mut world, goal, _, _) = setup();
        world.spawn_factory(ENEMY, Pos { x: 4, y: 2 }).unwrap();
        assert!(Objective::tutorial_ed(&[1, 2], &world).is_err());
        assert!(Objective::decode(&goal.encode(), &world).is_err());
    }

    #[test]
    fn completion_requires_elimination_and_a_timer_boundary() {
        let (mut world, mut goal, target, unit) = setup();
        until(&mut world, &mut goal, 100);
        assert!(Objective::decode(&[2], &world).is_err());
        world
            .issue(HUMAN, Command::Attack { unit, target })
            .unwrap();
        until(&mut world, &mut goal, 105);
        assert_eq!(world.winner(), Some(HUMAN));
        assert!(Objective::decode(&[2], &world).is_err());
    }

    #[test]
    fn defeat_does_not_wait_for_timer_or_credit_a_goal() {
        let (mut world, mut goal, unit, target) = setup();
        world
            .issue(ENEMY, Command::Attack { unit, target })
            .unwrap();
        until(&mut world, &mut goal, 1);
        assert!(goal.finished(&world));
        assert!(!goal.complete());
    }

    #[test]
    fn simultaneous_losses_before_a_timer_end_in_a_draw() {
        let (mut world, mut goal, enemy, human) = setup();
        until(&mut world, &mut goal, 95);
        for (owner, unit, target) in [(HUMAN, human, enemy), (ENEMY, enemy, human)] {
            world
                .issue(owner, Command::Attack { unit, target })
                .unwrap();
        }
        until(&mut world, &mut goal, 100);
        assert_eq!(world.units().count(), 0);
        assert!(goal.finished(&world));
        assert!(!goal.complete());
        assert_eq!(Objective::decode(&goal.encode(), &world).unwrap(), goal);
    }

    #[test]
    fn reject_wrong_slots_or_impossible_tags() {
        let (mut world, goal, _, _) = setup();
        assert!(Objective::tutorial_ed(&[2, 1], &world).is_err());
        assert!(Objective::decode(&[2], &world).is_err());
        assert!(Objective::decode(&[3], &world).is_err());
        world.spawn(Player(2), Pos { x: 6, y: 2 }).unwrap();
        assert!(Objective::decode(&goal.encode(), &world).is_err());
        assert_eq!(Objective::decode(&[0], &world).unwrap(), Objective::None);
    }
}
