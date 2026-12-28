//! TutorialEDmis states 2 through 6. A wait of N skips N full ticks.
//! Enabling a lesson always starts a 100-tick wait, even for a prebuilt
//! structure. Failed polls wait 60 ticks for power/base and 100 thereafter.
use super::PowerLesson;
use crate::session::{invalid, take};
use crate::world::{Building, World};
use std::io;

const START: u64 = 703;
const FIRST_CHECK: u64 = 101;
const LESSONS: [(Building, u64, &str); 4] = [
    (
        Building::PowerPlant,
        61,
        "ED goal 0 - build a power plant (P)",
    ),
    (Building::Base, 61, "ED goal 1 - build a base (H)"),
    (Building::Mine, 101, "ED goal 2 - build a mine (M)"),
    (Building::Refinery, 101, "ED goal 3 - build a refinery (R)"),
];

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct BuildLessons {
    enabled: bool,
    // Each success is also the next activation tick. Zero means unfinished.
    completed: [u64; LESSONS.len()],
}

impl BuildLessons {
    fn active(self) -> Option<usize> {
        self.completed
            .iter()
            .position(|&at| at == 0)
            .filter(|_| self.enabled)
    }

    pub(super) fn status(self, goal: usize) -> Option<PowerLesson> {
        Some(if *self.completed.get(goal)? > 0 {
            PowerLesson::Complete
        } else if self.active() == Some(goal) {
            PowerLesson::Active
        } else {
            PowerLesson::Waiting
        })
    }

    pub(super) fn description(self) -> Option<&'static str> {
        Some(LESSONS[self.active()?].2)
    }

    fn poll(self, goal: usize, tick: u64) -> bool {
        let since = if goal == 0 {
            START
        } else {
            self.completed[goal - 1]
        };
        since != 0
            && tick.checked_sub(since).is_some_and(|elapsed| {
                elapsed >= FIRST_CHECK && (elapsed - FIRST_CHECK).is_multiple_of(LESSONS[goal].1)
            })
    }

    pub(super) fn step(&mut self, tick: u64, built: impl FnOnce(Building) -> bool) {
        self.enabled = tick >= START;
        if let Some(goal) = self.active()
            && self.poll(goal, tick)
            && built(LESSONS[goal].0)
        {
            self.completed[goal] = tick;
        }
    }

    pub(super) fn encode(self, bytes: &mut Vec<u8>) {
        for tick in self.completed {
            bytes.extend(tick.to_le_bytes());
        }
    }

    pub(super) fn decode(mut bytes: &[u8], world: &World) -> io::Result<Self> {
        let mut lessons = Self {
            enabled: world.tick() >= START,
            ..Self::default()
        };
        let mut build_time = 0;
        for (goal, (kind, _, _)) in LESSONS.into_iter().enumerate() {
            let tick = u64::from_le_bytes(take(&mut bytes)?);
            if tick == 0 {
                continue;
            }
            // One builder. A building finished on a tick is first visible
            // to the script on the next tick, and can be destroyed later.
            build_time += u64::from(
                world
                    .construction_ticks(kind)
                    .ok_or_else(|| invalid("missing ED lesson construction recipe"))?,
            );
            if !world.ordered_building(kind)
                || tick <= build_time
                || tick > world.tick()
                || !lessons.poll(goal, tick)
            {
                return Err(invalid("invalid ED construction lesson timing"));
            }
            lessons.completed[goal] = tick;
        }
        if !bytes.is_empty() {
            return Err(invalid("trailing ED construction state"));
        }
        Ok(lessons)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::land::Land;
    use crate::objective::Objective;
    use crate::parameters::{Parameters, tests::ed_fixture};
    use crate::world::{Command, Player, Pos, UnitId};

    fn builder_world() -> (World, UnitId) {
        let mut world = World::new(Land::flat(16, 16).unwrap(), 42);
        world.spawn(Player(0), Pos { x: 12, y: 12 }).unwrap();
        let id = world.spawn(Player(1), Pos { x: 2, y: 2 }).unwrap();
        let params = Parameters::parse(&ed_fixture()).unwrap();
        let recipe = params.ed_recipe().unwrap();
        world
            .set_initial_profile(id, params.combat("builder", &[]).unwrap(), 100)
            .unwrap();
        world.set_construction(id, recipe).unwrap();
        world.set_tutorial_credits().unwrap();
        world.start_exploration(false).unwrap();
        (world, id)
    }

    #[test]
    fn prebuilt_structures_still_wait_for_each_poll() {
        let mut lessons = BuildLessons::default();
        for tick in 1..=1107 {
            lessons.step(tick, |_| true);
            for goal in 0..4 {
                let start = 703 + 101 * goal as u64;
                let expected = if tick < start {
                    PowerLesson::Waiting
                } else if tick < start + 101 {
                    PowerLesson::Active
                } else {
                    PowerLesson::Complete
                };
                assert_eq!(lessons.status(goal), Some(expected));
            }
        }
        assert_eq!(lessons.status(4), None);
        assert_eq!(lessons.description(), None);
    }

    #[test]
    fn late_construction_shifts_later_polls_across_checkpoints() {
        let (mut world, unit) = builder_world();
        let mut objective = Objective::ed_scout(&[1, 2], &world, Pos { x: 12, y: 12 }).unwrap();
        let sites = [
            (804, Building::PowerPlant, Pos { x: 1, y: 1 }),
            (1190, Building::Base, Pos { x: 2, y: 1 }),
            (1430, Building::Mine, Pos { x: 3, y: 1 }),
            (1740, Building::Refinery, Pos { x: 3, y: 2 }),
        ];
        for tick in 1..=1816 {
            for (done, building, at) in sites {
                if world.tick() + u64::from(world.construction_ticks(building).unwrap()) == done {
                    world
                        .issue(Player(1), Command::Construct { unit, at, building })
                        .unwrap();
                }
            }
            objective.step(&world);
            world.step().unwrap();
            if tick == 1000 {
                // The first possible base poll passed, but none was ordered.
                let impossible = BuildLessons {
                    enabled: true,
                    completed: [865, 966, 0, 0],
                };
                let mut bytes = Vec::new();
                impossible.encode(&mut bytes);
                assert!(BuildLessons::decode(&bytes, &world).is_err());
            }
            if tick % 5 == 0 {
                let restored = Objective::decode(&objective.encode(), &world).unwrap();
                assert_eq!(restored, objective);
                objective = restored;
            }
        }
        let Objective::EdScout { lessons, .. } = objective else {
            unreachable!()
        };
        assert_eq!(lessons.completed, [865, 1210, 1513, 1816]);
        for (goal, forged) in [(0, 0), (0, 866), (1, 965), (2, 1372), (3, 1917)] {
            let mut bad = lessons;
            bad.completed[goal] = forged;
            let mut bytes = Vec::new();
            bad.encode(&mut bytes);
            assert!(BuildLessons::decode(&bytes, &world).is_err());
        }
    }
}
