//! Minimum-tick routing across a change in water depth.
mod handoff;

use crate::{
    land::Land,
    session::Session,
    turns::{Host, MachineId, OrderSource},
    world::{Combat, Command, Player, Pos, Travel, Weapon, World},
};

pub(super) fn land() -> Land {
    // In this loose v4 level a ship can cross rows 4–7. Any deep
    // corner makes the whole cell deep, so rows 6 and 7 are slower.
    const AREA: usize = 16 * 16;
    const WATER: usize = 32 + 5 * AREA + 4;
    let mut bytes = vec![0; WATER + 2 * AREA];
    bytes[0] = 16;
    bytes[4] = 16;
    for y in 4..=8 {
        let depth: u16 = if y >= 7 { 256 } else { 128 };
        for x in 1..=12 {
            let offset = WATER + 2 * (16 * y + x);
            bytes[offset..offset + 2].copy_from_slice(&depth.to_le_bytes());
        }
    }
    Land::parse(&bytes, None).unwrap()
}

#[test]
fn timed_movement_interchange_depth() {
    let mut world = World::new(land(), 12);
    let ship = Combat {
        max_hp: 100,
        max_temperature: 0,
        armor: 0,
        sight: 2,
        travel: Travel::Ship {
            shallow: 6,
            deep: 10,
        },
        weapon: Some(Weapon::test_gun()),
        shield: None,
        electronics: None,
    };
    let at = |x, y| Pos { x, y };
    let unit = world.spawn_profile(Player(0), at(2, 6), ship, 100).unwrap();
    world
        .spawn_profile(Player(1), at(11, 4), ship, 100)
        .unwrap();
    let to = at(8, 6);
    let session = Session::new(world, 2).unwrap();

    // Straight across takes 60 ticks. Leave deep water diagonally in
    // floor(10*11/8) = 13, sail four shallow cells in 24, then leave
    // the shallows diagonally in floor(6*11/8) = 8. Arrival is tick 45.
    let end = super::mission_with_orders(session, "depth", 20, |game| {
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        let world = game.world();
        let mover = world.unit(unit).unwrap();
        let state = (mover.pos(), mover.travel_progress());
        match world.tick() {
            0 => {
                let mut player = OrderSource::new(MachineId(0), game.next_sequences()[0]).unwrap();
                let order = player.issue(Command::Move { unit, to }).unwrap();
                assert!(host.submit(order).unwrap());
            }
            10 => assert_eq!(state, (at(2, 6), 10)),
            15 => assert_eq!(state, (at(3, 5), 2)),
            // The restored ship has already spent one tick on the next step.
            20 => assert_eq!(state, (at(4, 5), 1)),
            25 => assert_eq!(state, (at(5, 5), 0)),
            40 => assert_eq!(state, (at(7, 5), 3)),
            _ => {}
        }
        host.seal().unwrap()
    });
    assert_eq!(end.world().tick(), 45);
    assert_eq!(end.world().unit(unit).unwrap().pos(), to);
}
