//! The combat exercise in !TutorialED, limited to goal 9. The installed
//! mission's timer event 1 checks that goal independently of goals 0–8.
//! Earlier lesson triggers, fog and campaign progression remain separate.
use crate::session::invalid;
use crate::world::{Player, World};
use std::io;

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
}

impl Objective {
    /// Deployment compacts the original mission slots in ascending order.
    pub fn tutorial_ed(slots: &[u8], world: &World) -> io::Result<Self> {
        if slots != [1, 2] || world.tick() != 0 {
            return Err(invalid("expected a new ED tutorial with slots 1 and 2"));
        }
        Self::decode(1, world)
    }

    /// Call immediately before World::step. Level::tick increments the
    /// mission clock and calls Mission::tick before any objects act.
    pub fn step(&mut self, world: &World) {
        if let Self::TutorialEd { complete } = self
            && !*complete
            && world.tick() % PERIOD == PERIOD - 1
            // Turn padding can cross a timer after a draw. The exercise
            // already ended when the last human vehicle was destroyed.
            && world.units().any(|u| u.player() == HUMAN)
        {
            // GetNumberOfUnits_542 counts vehicles, excluding buildings.
            *complete = !world
                .units()
                .any(|u| u.player() == ENEMY && !u.is_factory());
        }
    }

    pub fn complete(self) -> bool {
        matches!(self, Self::TutorialEd { complete: true })
    }

    /// Stop this standalone exercise on goal completion or a lost/drawn
    /// skirmish. After a victory the mission clock must still reach its timer.
    pub fn finished(self, world: &World) -> bool {
        match self {
            Self::None => world.finished(),
            Self::TutorialEd { complete } => {
                complete || (world.finished() && world.winner() != Some(HUMAN))
            }
        }
    }

    pub fn description(self) -> Option<String> {
        match self {
            Self::None => None,
            Self::TutorialEd { complete: false } => {
                Some("ED goal 9 - destroy all enemy vehicles (checked every 100 ticks)".into())
            }
            Self::TutorialEd { complete: true } => Some("ED goal 9 complete".into()),
        }
    }

    pub fn encode(self) -> u8 {
        match self {
            Self::None => 0,
            Self::TutorialEd { complete: false } => 1,
            Self::TutorialEd { complete: true } => 2,
        }
    }

    pub fn decode(tag: u8, world: &World) -> io::Result<Self> {
        if tag == 0 {
            return Ok(Self::None);
        }
        // Both sides start with vehicles. Only the human can construct buildings.
        if !world.players().eq([ENEMY, HUMAN])
            || world.units().any(|u| {
                (u.is_factory() || u.is_power_plant()) && (world.tick() == 0 || u.player() != HUMAN)
            })
        {
            return Err(invalid("invalid tutorial deployment"));
        }
        let complete = match tag {
            1 => false,
            2 if world.tick() > 0
                && world.tick().is_multiple_of(PERIOD)
                && world.winner() == Some(HUMAN) =>
            {
                true
            }
            _ => return Err(invalid("invalid mission objective state")),
        };
        Ok(Self::TutorialEd { complete })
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
            max_hp: 1,
            armor: 0,
            weapon: None,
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
            world.step().unwrap();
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
        let mut restored = Objective::decode(goal.encode(), &world).unwrap();
        until(&mut world, &mut restored, 199);
        assert!(!restored.complete());
        until(&mut world, &mut restored, 200);
        assert!(restored.complete());
        assert!(restored.finished(&world));
        assert_eq!(
            Objective::decode(restored.encode(), &world).unwrap(),
            restored
        );
    }

    #[test]
    fn reject_factories_on_setup_and_restore() {
        let (mut world, goal, _, _) = setup();
        world.spawn_factory(ENEMY, Pos { x: 4, y: 2 }).unwrap();
        assert!(Objective::tutorial_ed(&[1, 2], &world).is_err());
        assert!(Objective::decode(goal.encode(), &world).is_err());
    }

    #[test]
    fn completion_requires_elimination_and_a_timer_boundary() {
        let (mut world, mut goal, target, unit) = setup();
        until(&mut world, &mut goal, 100);
        assert!(Objective::decode(2, &world).is_err());
        world
            .issue(HUMAN, Command::Attack { unit, target })
            .unwrap();
        until(&mut world, &mut goal, 105);
        assert_eq!(world.winner(), Some(HUMAN));
        assert!(Objective::decode(2, &world).is_err());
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
        assert_eq!(Objective::decode(goal.encode(), &world).unwrap(), goal);
    }

    #[test]
    fn reject_wrong_slots_or_impossible_tags() {
        let (mut world, goal, _, _) = setup();
        assert!(Objective::tutorial_ed(&[2, 1], &world).is_err());
        assert!(Objective::decode(2, &world).is_err());
        assert!(Objective::decode(3, &world).is_err());
        world.spawn(Player(2), Pos { x: 6, y: 2 }).unwrap();
        assert!(Objective::decode(goal.encode(), &world).is_err());
        assert_eq!(Objective::decode(0, &world).unwrap(), Objective::None);
    }
}
