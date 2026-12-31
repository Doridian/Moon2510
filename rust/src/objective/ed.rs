//! TutorialEDmis states 2 through 10. Each success activates the next
//! lesson immediately. A wait of N skips N full ticks, including on retry.
use super::{EdLesson, HUMAN};
use crate::session::{invalid, take};
use crate::world::{Building, World};
use std::io;

const START: u64 = 703;

#[derive(Clone, Copy)]
enum Task {
    Build(Building),
    Carriers,
    Income,
    Platoon,
}

const TASKS: [Task; 8] = [
    Task::Build(Building::PowerPlant),
    Task::Build(Building::Base),
    Task::Build(Building::Mine),
    Task::Build(Building::Refinery),
    Task::Carriers,
    Task::Income,
    Task::Build(Building::Factory),
    Task::Platoon,
];

#[derive(Default)]
struct Observation {
    buildings: [bool; Building::ALL.len()],
    carriers: usize,
    armed: usize,
    credits: u32,
}

impl Observation {
    fn read(world: &World) -> Self {
        let mut seen = Self {
            credits: world.credits(HUMAN),
            ..Self::default()
        };
        for unit in world.units().filter(|u| u.player() == HUMAN) {
            if let Some(kind) = unit.building() {
                seen.buildings[kind as usize] = true;
            } else if unit.is_carrier() {
                seen.carriers += 1;
            } else if !unit.is_builder() && unit.weapon_damage().is_some() {
                seen.armed += 1;
            }
        }
        seen
    }
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct BuildLessons {
    enabled: bool,
    // Each success is also the next activation tick. Zero means unfinished.
    completed: [u64; TASKS.len()],
    // The script compares with credits on goal 4's poll, even after spending.
    baseline: u32,
}

impl BuildLessons {
    fn active(&self) -> Option<usize> {
        self.completed
            .iter()
            .position(|&at| at == 0)
            .filter(|_| self.enabled)
    }

    pub(super) fn status(&self, goal: usize) -> Option<EdLesson> {
        Some(if *self.completed.get(goal)? > 0 {
            EdLesson::Complete
        } else if self.active() == Some(goal) {
            EdLesson::Active
        } else {
            EdLesson::Waiting
        })
    }

    pub(super) fn credit_target(&self) -> Option<u32> {
        (self.active() == Some(5)).then_some(self.baseline + 1)
    }

    pub(super) fn description(&self) -> Option<String> {
        let goal = self.active()?;
        let action = match TASKS[goal] {
            Task::Build(Building::PowerPlant) => "build a power plant (P)",
            Task::Build(Building::Base) => "build a base (H)",
            Task::Build(Building::Mine) => "build a mine (M)",
            Task::Build(Building::Refinery) => "build a refinery (R)",
            Task::Carriers => "produce two carriers at the base (B)",
            Task::Income => {
                return Some(format!(
                    "ED goal 5 - right-click the mine with a carrier to reach {} credits",
                    self.baseline + 1
                ));
            }
            Task::Build(Building::LandingZone | Building::Harbor | Building::Tower) => {
                unreachable!("not an ED lesson")
            }
            Task::Build(Building::Factory) => "build a factory (F)",
            Task::Platoon => "field five armed vehicles (B x 5 at factory)",
        };
        Some(format!("ED goal {goal} - {action}"))
    }

    fn poll(&self, goal: usize, tick: u64) -> bool {
        let since = if goal == 0 {
            START
        } else {
            self.completed[goal - 1]
        };
        let (first, retry) = match TASKS[goal] {
            Task::Build(Building::PowerPlant | Building::Base) => (101, 61),
            Task::Platoon => (21, 201),
            _ => (101, 101),
        };
        since != 0
            && tick
                .checked_sub(since)
                .is_some_and(|elapsed| elapsed >= first && (elapsed - first).is_multiple_of(retry))
    }

    pub(super) fn step(&mut self, tick: u64, world: &World) {
        self.advance(tick, || Observation::read(world));
    }

    fn advance(&mut self, tick: u64, observe: impl FnOnce() -> Observation) {
        self.enabled = tick >= START;
        let Some(goal) = self.active().filter(|&i| self.poll(i, tick)) else {
            return;
        };
        let seen = observe();
        match TASKS[goal] {
            Task::Build(kind) if !seen.buildings[kind as usize] => return,
            Task::Carriers if seen.carriers < 2 => return,
            Task::Carriers => self.baseline = seen.credits,
            Task::Income if seen.credits <= self.baseline => return,
            Task::Platoon if seen.armed < 5 => return,
            _ => {}
        }
        self.completed[goal] = tick;
    }

    pub(super) fn encode(self, bytes: &mut Vec<u8>) {
        for tick in self.completed {
            bytes.extend(tick.to_le_bytes());
        }
        bytes.extend(self.baseline.to_le_bytes());
    }

    pub(super) fn decode(mut bytes: &[u8], world: &World) -> io::Result<Self> {
        let mut lessons = Self {
            enabled: world.tick() >= START,
            ..Self::default()
        };
        let mut build_time = 0;
        let mut spent = 0;
        for (goal, task) in TASKS.into_iter().enumerate() {
            let tick = u64::from_le_bytes(take(&mut bytes)?);
            if tick == 0 {
                continue;
            }
            if tick > world.tick() || !lessons.poll(goal, tick) {
                return Err(invalid("invalid ED lesson timing"));
            }
            let recipe = world
                .recipe_for(HUMAN)
                .ok_or_else(|| invalid("missing ED lesson recipe"))?;
            // The builder works serially. Production queues may overlap with
            // construction. Lost buildings and units retain their milestones.
            match task {
                Task::Build(kind) => {
                    let plan = recipe.plan(kind);
                    build_time += u64::from(plan.ticks);
                    if goal < 4 {
                        spent += u64::from(plan.price);
                    }
                    if !world.ordered_building(kind) || tick <= build_time {
                        return Err(invalid("invalid ED construction lesson"));
                    }
                }
                Task::Carriers | Task::Platoon => {
                    let (kind, count, product) = match task {
                        Task::Carriers => (Building::Base, 2, recipe.carrier),
                        _ => (Building::Factory, 5, recipe.vehicle),
                    };
                    let first = u64::from(recipe.plan(Building::PowerPlant).ticks)
                        + u64::from(recipe.plan(kind).ticks)
                        + u64::from(count) * u64::from(product.ticks);
                    if !world.produced_at_least(kind, count) || tick <= first {
                        return Err(invalid("invalid ED production lesson"));
                    }
                    if kind == Building::Base {
                        spent += u64::from(count) * u64::from(product.price);
                    }
                }
                Task::Income if world.income(HUMAN) == 0 => {
                    return Err(invalid("missing ED income"));
                }
                Task::Income => {}
            }
            lessons.completed[goal] = tick;
        }
        lessons.baseline = u32::from_le_bytes(take(&mut bytes)?);
        if lessons.completed[4] == 0 {
            if lessons.baseline != 0 {
                return Err(invalid("premature ED credit baseline"));
            }
        } else {
            // All spending through goal 4 predates the baseline. Subsequent
            // purchases can lower the balance, only deliveries can raise it.
            let total = u64::from(world.starting_credits(usize::from(HUMAN.0)))
                + u64::from(world.income(HUMAN));
            let minimum = world.credits(HUMAN).saturating_sub(world.income(HUMAN));
            if lessons.baseline < minimum
                || spent + u64::from(lessons.baseline) + u64::from(lessons.completed[5] != 0)
                    > total
            {
                return Err(invalid("invalid ED credit baseline"));
            }
        }
        if !bytes.is_empty() {
            return Err(invalid("trailing ED lesson state"));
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
            lessons.advance(tick, || Observation {
                buildings: [true; Building::ALL.len()],
                ..Observation::default()
            });
            for goal in 0..4 {
                let start = 703 + 101 * goal as u64;
                let expected = if tick < start {
                    EdLesson::Waiting
                } else if tick < start + 101 {
                    EdLesson::Active
                } else {
                    EdLesson::Complete
                };
                assert_eq!(lessons.status(goal), Some(expected));
            }
        }
        assert_eq!(lessons.status(4), Some(EdLesson::Active));
        assert_eq!(lessons.status(8), None);
    }

    #[test]
    fn income_uses_fixed_carrier_balance_and_platoon_has_its_own_wait() {
        let mut lessons = BuildLessons::default();
        for tick in 1..=3346 {
            lessons.advance(tick, || Observation {
                buildings: [true; Building::ALL.len()],
                carriers: if tick <= 2000 { 1 } else { 2 },
                credits: match tick {
                    0..=2000 => 12000,
                    2001..=2200 => 10000,
                    2201..=2300 => 5000,
                    2301..=2400 => 10000,
                    _ => 10001,
                },
                armed: if tick <= 3145 { 4 } else { 5 },
            });
            assert_eq!(
                lessons.credit_target(),
                (2016..2420).contains(&tick).then_some(10001)
            );
        }
        assert_eq!(
            lessons.completed,
            [804, 905, 1006, 1107, 2016, 2420, 2521, 3346]
        );
        assert_eq!(lessons.description(), None);
    }

    fn delayed_builds() -> (World, Objective) {
        let (mut world, unit) = builder_world();
        let mut objective = Objective::ed_scout(&[1, 2], &world, Pos { x: 12, y: 12 }).unwrap();
        let sites = [
            (804, Building::PowerPlant, Pos { x: 1, y: 1 }),
            (1190, Building::Base, Pos { x: 2, y: 1 }),
            (1430, Building::Mine, Pos { x: 3, y: 1 }),
            (1740, Building::Refinery, Pos { x: 3, y: 2 }),
        ];
        for tick in 1..=1920 {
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
                    completed: [865, 966, 0, 0, 0, 0, 0, 0],
                    baseline: 0,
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
        (world, objective)
    }

    #[test]
    fn late_construction_shifts_later_polls_across_checkpoints() {
        let (world, objective) = delayed_builds();
        let Objective::EdScout { lessons, .. } = objective else {
            unreachable!()
        };
        assert_eq!(lessons.completed, [865, 1210, 1513, 1816, 0, 0, 0, 0]);
        // Goal 4 could first poll at 1917, but no carriers were produced.
        for (goal, forged) in [(0, 0), (0, 866), (1, 965), (2, 1372), (3, 2018), (4, 1917)] {
            let mut bad = lessons;
            bad.completed[goal] = forged;
            let mut bytes = Vec::new();
            bad.encode(&mut bytes);
            assert!(BuildLessons::decode(&bytes, &world).is_err());
        }
        let mut premature = lessons;
        premature.baseline = 1;
        let mut bytes = Vec::new();
        premature.encode(&mut bytes);
        assert!(BuildLessons::decode(&bytes, &world).is_err());
    }

    #[test]
    fn restore_verifies_the_balance_before_any_income() {
        let (mut world, mut objective) = delayed_builds();
        let base = world
            .units()
            .find(|u| u.building() == Some(Building::Base))
            .unwrap()
            .id();
        for _ in 0..2 {
            world.issue(HUMAN, Command::Produce { unit: base }).unwrap();
        }
        for _ in 0..550 {
            objective.step(&world);
            world.step().unwrap();
        }
        let target = world.credits(HUMAN) + 1;
        let restored = Objective::decode(&objective.encode(), &world).unwrap();
        assert_eq!(restored.ed_credit_target(), Some(target));
        let Objective::EdScout { mut lessons, .. } = restored else {
            unreachable!()
        };
        for baseline in [target - 2, target, u32::MAX] {
            lessons.baseline = baseline;
            let mut bytes = Vec::new();
            lessons.encode(&mut bytes);
            assert!(BuildLessons::decode(&bytes, &world).is_err());
        }
    }
}
