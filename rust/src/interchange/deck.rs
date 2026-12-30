//! Cross a dry bank, mixed shore and bridge with distinct departure times.
use crate::{
    land::Land,
    mission::Bridge,
    session::Session,
    turns::{Host, MachineId, OrderSource},
    world::{Combat, Command, Player, Pos, Travel, Weapon, World},
};

pub(super) fn land() -> Land {
    // Row 3 has a dry anchor and two wet corners. The last deck at
    // row 8 also spans a mixed cell, but its anchor is underwater.
    let deck = [4, 5, 6, 7, 8].map(|y| Bridge {
        entry: "deck".into(),
        x: 6,
        y,
        facing: 0,
        height: 512,
        kind: 0,
    });
    super::timing::land().with_bridges(&deck)
}

#[test]
fn timed_movement_interchange_deck() {
    let at = |y| Pos { x: 6, y };
    let mut world = World::new(land(), 12);
    let tank = Combat {
        max_hp: 100,
        max_temperature: 0,
        armor: 0,
        sight: 2,
        travel: Travel::Vehicle {
            straight: 6,
            rough: 6,
            paved: 3,
            shore: 13,
        },
        weapon: Some(Weapon::test_gun()),
        shield: None,
        electronics: None,
    };
    let unit = world.spawn_profile(Player(0), at(2), tank, 100).unwrap();
    world.spawn(Player(1), Pos { x: 13, y: 13 }).unwrap();
    let to = at(10);
    let route = world.known_route(Player(0), unit, to).unwrap();
    assert_eq!(route.steps, [3, 4, 5, 6, 7, 8, 9, 10].map(at));
    assert_eq!(route.ticks, 6 + 13 + 5 * 3 + 6);

    let session = Session::new(world, 2).unwrap();
    let end = super::mission_with_orders(session, "deck", 15, |game| {
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        let world = game.world();
        let mover = world.unit(unit).unwrap();
        let state = (
            mover.pos(),
            mover.travel_progress(),
            world.step_ticks(mover),
        );
        match world.tick() {
            0 => {
                let mut player = OrderSource::new(MachineId(0), game.next_sequences()[0]).unwrap();
                let order = player.issue(Command::Move { unit, to }).unwrap();
                assert!(host.submit(order).unwrap());
            }
            5 => assert_eq!(state, (at(2), 5, 6)),
            10 => assert_eq!(state, (at(3), 4, 13)),
            // Restored progress already exceeds an ordinary diagonal (8).
            15 => assert_eq!(state, (at(3), 9, 13)),
            20 => assert_eq!(state, (at(4), 1, 3)),
            25 => assert_eq!(state, (at(6), 0, 3)),
            30 => assert_eq!(state, (at(7), 2, 3)),
            35 => assert_eq!(state, (at(9), 1, 6)),
            _ => unreachable!(),
        }
        host.seal().unwrap()
    });
    assert_eq!(end.world().tick(), route.ticks);
    assert_eq!(end.world().unit(unit).unwrap().pos(), to);
}
