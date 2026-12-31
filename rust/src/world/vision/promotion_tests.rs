use super::*;
use crate::land::Land;
use crate::world::{Combat, Command, UnitId, Weapon};

const SCOUT: Player = Player(0);
const ALLY: Player = Player(1);
const ENEMY: Player = Player(2);
const HOME: Pos = Pos { x: 12, y: 12 };
const FAR: Pos = Pos { x: 24, y: 12 };
const NEAR: Pos = Pos { x: 20, y: 12 };
const DUSK: u64 = (195 - 96) * 64;

fn resume(world: &World) -> World {
    let bytes = world.snapshot();
    let copy = World::restore(world.land().clone(), &bytes).unwrap();
    assert_eq!(copy.snapshot(), bytes);
    copy
}

// Earn all 28 kills in simulation. Leave the final shot pending so that
// the same save can promote in daylight or on the first tick of night.
fn before_promotion() -> (World, UnitId, Command) {
    let mut world = World::new(Land::flat(32, 32).unwrap(), 12);
    let profile = Combat {
        weapon: Some(Weapon {
            range: 8.into(),
            delay: 1,
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    };
    let scout = world.spawn_profile(SCOUT, HOME, profile, 100).unwrap();
    let ally = world.spawn(ALLY, Pos { x: 0, y: 0 }).unwrap();
    let far = world.spawn(ENEMY, FAR).unwrap();
    let mut targets = Vec::new();
    for y in 8..12 {
        for x in 8..15 {
            let id = world
                .spawn_profile(ENEMY, Pos { x, y }, Combat::STOCK, 1)
                .unwrap();
            targets.push(id);
        }
    }
    world.set_teams(&[0, 0, 1]).unwrap();
    world.enable_fog().unwrap();
    let last = targets.pop().unwrap();
    for target in targets {
        world
            .issue(
                SCOUT,
                Command::Attack {
                    unit: scout,
                    target,
                },
            )
            .unwrap();
        world.step().unwrap();
    }
    assert_eq!(world.unit(scout).unwrap().kills(), 27);
    world
        .issue(
            SCOUT,
            Command::Attack {
                unit: scout,
                target: last,
            },
        )
        .unwrap();
    (
        resume(&world),
        scout,
        Command::Attack {
            unit: ally,
            target: far,
        },
    )
}

#[test]
fn promotion_reveals_one_shared_cell_immediately_and_restore_requires_it() {
    let (mut world, scout, attack) = before_promotion();
    for player in [SCOUT, ALLY] {
        assert!(world.visible(player, NEAR));
        assert!(!world.explored(player, FAR));
    }
    assert_eq!(world.issue(ALLY, attack), Err(Error::UnknownUnit));
    world.step().unwrap();
    let unit = world.unit(scout).unwrap();
    assert_eq!((unit.kills(), unit.rank(), unit.sight()), (28, 4, 3));
    assert_eq!(unit.combat.sight, 2);
    for player in [SCOUT, ALLY] {
        assert!(world.visible(player, FAR));
        assert!(world.explored(player, FAR));
        assert!(!world.visible(player, Pos { x: 28, ..FAR }));
    }
    // Clear both allied bits. Even a consistent team history cannot
    // omit a cell that is visible at the saved rank.
    let mut stale = world.clone();
    let index = FAR.y / CELL * world.land.width().div_ceil(CELL) + FAR.x / CELL;
    stale.vision.seen[usize::from(index)] &= !world.team_mask(SCOUT);
    assert!(matches!(
        World::restore(world.land().clone(), &stale.snapshot()),
        Err(Error::InvalidSnapshot)
    ));
    world.issue(ALLY, attack).unwrap();
    let mut resumed = resume(&world);
    resumed.tick = DUSK - 1;
    resumed.step().unwrap();
    assert_eq!(resumed.issue(ALLY, attack), Err(Error::UnknownUnit));
    for viewer in [SCOUT, ALLY] {
        assert!(resumed.explored(viewer, FAR));
        assert!(!resumed.visible(viewer, FAR));
        assert!(resumed.visible(viewer, NEAR));
    }
    resume(&resumed);
}

#[test]
fn promotion_at_dusk_never_explores_the_daylight_edge_until_dawn() {
    let (mut world, scout, _) = before_promotion();
    world.tick = DUSK - 1;
    world.step().unwrap();
    assert!(world.night());
    assert_eq!(world.unit(scout).unwrap().rank(), 4);
    let mut dawn = resume(&world);
    dawn.tick = (256 + 81 - 96) * 64 - 1;
    dawn.step().unwrap();
    assert!(!dawn.night());
    for viewer in [SCOUT, ALLY] {
        assert!(world.visible(viewer, NEAR));
        assert!(!world.explored(viewer, FAR));
        assert!(dawn.visible(viewer, FAR));
    }
    resume(&dawn);
}
