//! A dry rise on ordinary terrain changes departure time and recovery bounds.
use crate::{
    land::Land,
    session::Session,
    turns::{Host, MachineId, OrderSource},
    world::{Combat, Command, Player, Pos, Travel, Weapon, World},
};

pub(super) fn land() -> Land {
    // The high point at (8, 6) affects only cells 7 and 8 on row 5.
    super::cliffs::level(94, 2)
}

#[test]
fn timed_movement_interchange_slope() {
    let at = |x| Pos { x, y: 5 };
    let mut world = World::new(land(), 12);
    let tank = Combat {
        max_hp: 100,
        max_temperature: 0,
        armor: 0,
        sight: 2,
        travel: Travel::Vehicle {
            straight: 8,
            rough: 13,
            paved: 0,
            shore: 0,
        },
        weapon: Some(Weapon::test_gun()),
        shield: None,
        electronics: None,
    };
    let unit = world.spawn_profile(Player(0), at(6), tank, 100).unwrap();
    world.spawn(Player(1), Pos { x: 13, y: 12 }).unwrap();
    let session = Session::new(world, 2).unwrap();

    // Going straight to cell 8 takes 8 + 13 ticks. Two diagonals
    // through the flat row above would take 11 + 11.
    let end = super::mission_with_orders(session, "slope", 20, |game| {
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        let world = game.world();
        let mover = world.unit(unit).unwrap();
        let state = (
            mover.pos(),
            mover.travel_progress(),
            world.step_ticks(mover),
        );
        match world.tick() {
            0 | 25 => {
                let to = if world.tick() == 0 {
                    assert_eq!(state, (at(6), 0, 8));
                    at(8)
                } else {
                    assert_eq!(state, (at(8), 0, 13));
                    at(9)
                };
                let mut player = OrderSource::new(MachineId(0), game.next_sequences()[0]).unwrap();
                assert!(
                    host.submit(player.issue(Command::Move { unit, to }).unwrap())
                        .unwrap()
                );
            }
            10 => {
                assert_eq!(state, (at(7), 2, 13));
                World::restore(super::cliffs::level(93, 2), &world.snapshot()).unwrap();
            }
            20 => {
                // After restore, progress exceeds even the flat diagonal limit.
                // Check the raw world so the session's map checksum cannot mask it.
                assert_eq!(state, (at(7), 12, 13));
                assert!(World::restore(super::cliffs::level(93, 2), &world.snapshot()).is_err());
            }
            35 => assert_eq!(state, (at(8), 10, 13)),
            40 => assert_eq!(state, (at(9), 0, 8)),
            _ => {}
        }
        host.seal().unwrap()
    });
    assert_eq!(end.world().unit(unit).unwrap().pos(), at(9));
}
