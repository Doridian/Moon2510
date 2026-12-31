use super::*;
use crate::world::{Command, PlacedProduct};

const RED: Player = Player(0);
const ALLY: Player = Player(1);
const BLUE: Player = Player(2);

fn opening() -> (World, UnitId, UnitId, UnitId) {
    let mut world = World::new(Land::flat(16, 16).unwrap(), 12);
    let red = world.spawn_factory(RED, Pos { x: 3, y: 4 }).unwrap();
    let blue = world.spawn_factory(BLUE, Pos { x: 12, y: 4 }).unwrap();
    let combat = Combat {
        travel: Travel::vehicle(2),
        weapon: Some(Weapon {
            damage: 250,
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    };
    let ally = world
        .spawn_profile(ALLY, Pos { x: 10, y: 4 }, combat, 100)
        .unwrap();
    let product = |side, price, ticks| PlacedProduct {
        side,
        ids: [9 << 16, (13 << 16) + u32::from(side)],
        product: Product {
            combat,
            price,
            ticks,
        },
        dual: side == 1,
        repair: 2,
    };
    world
        .set_placed_products([(RED.0, product(1, 137, 3)), (BLUE.0, product(2, 91, 5))].into())
        .unwrap();
    world.set_teams(&[0, 0, 1]).unwrap();
    (world, red, blue, ally)
}

fn resume(world: &World) -> World {
    let bytes = world.snapshot();
    let copy = World::restore(world.land().clone(), &bytes).unwrap();
    assert_eq!(copy.snapshot(), bytes);
    copy
}

fn reject(world: &World, bytes: &[u8]) {
    assert!(matches!(
        World::restore(world.land().clone(), bytes),
        Err(Error::InvalidSnapshot)
    ));
}

#[test]
fn placed_products_require_ordered_slots_and_canonical_flags() {
    let (world, ..) = opening();
    let bytes = resume(&world).snapshot();
    let products = world.placed_products.as_ref().unwrap();
    let mut table = vec![46];
    products.write(&mut table);
    let start = bytes.windows(table.len()).position(|w| w == table).unwrap();
    let first = start + 6; // scenario, opening ID, count
    let second = first + (table.len() - 6) / 2;
    for (index, value) in [
        (start - 1, 0x40),
        (first - 1, 0),
        (first - 1, 17),
        (first + 1, 0),
        (first + 2, 2),
        (second, RED.0),
        (second, 16),
        (second, 3),
    ] {
        let mut bad = bytes.clone();
        bad[index] = value;
        reject(&world, &bad);
    }
    let mut reversed = bytes.clone();
    reversed[first..start + table.len()].rotate_left(second - first);
    reject(&world, &reversed);
    reject(&world, &bytes[..start + table.len() - 1]);
}

#[test]
fn placed_orders_preserve_gifts_refunds_and_partial_work() {
    let (mut world, red, blue, _) = opening();
    world
        .issue(ALLY, Command::Give { to: RED, amount: 7 })
        .unwrap();
    for _ in 0..3 {
        world.issue(RED, Command::Produce { unit: red }).unwrap();
    }
    world
        .issue(RED, Command::CancelProduction { unit: red })
        .unwrap();
    world.issue(BLUE, Command::Produce { unit: blue }).unwrap();
    assert_eq!(world.credits(RED), 607 - 2 * 137);
    assert_eq!(world.credits(BLUE), 600 - 91);
    let mut world = resume(&world);
    for _ in 0..3 {
        world.step().unwrap();
    }
    let mut world = resume(&world);
    assert_eq!(world.unit(red).unwrap().production(), Some((1, 3)));
    assert_eq!(world.unit(blue).unwrap().production(), Some((1, 2)));
    for (slot, delta) in [(0, 1), (0, 137), (0, -137), (1, -100), (2, 91)] {
        let mut bad = world.clone();
        bad.credits[slot] = bad.credits[slot].checked_add_signed(delta).unwrap();
        reject(&bad, &bad.snapshot());
    }
    let mut fast = world.clone();
    // A whole launch and one tick on the next order cannot fit in three ticks.
    fast.units
        .get_mut(&red)
        .unwrap()
        .producer_mut()
        .unwrap()
        .1
        .remaining = 2;
    reject(&fast, &fast.snapshot());
    for _ in 0..3 {
        world.step().unwrap();
    }
    assert_eq!(resume(&world).last_issued(), 6);
}

#[test]
fn destroyed_placed_factory_can_lose_at_most_one_full_queue() {
    let (mut world, _, blue, ally) = opening();
    for _ in 0..QUEUE_LIMIT {
        world.issue(BLUE, Command::Produce { unit: blue }).unwrap();
    }
    world
        .issue(
            ALLY,
            Command::Attack {
                unit: ally,
                target: blue,
            },
        )
        .unwrap();
    world.step().unwrap();
    assert!(world.unit(blue).is_none());
    let mut forged = resume(&world);
    forged.credits[2] -= 91;
    reject(&forged, &forged.snapshot());
    // Same total number of forfeited orders, but Red lost no factory.
    world.tick = 4;
    world.credits[2] += 91;
    world.credits[0] -= 137;
    reject(&world, &world.snapshot());
}

#[test]
fn an_eliminated_nonproducer_cannot_hide_another_slots_spending() {
    let (mut w, _, _, ally) = opening();
    w.step().unwrap();
    w.units.remove(&ally);
    let mut forged = resume(&w);
    forged.credits[usize::from(RED.0)] -= 137;
    reject(&w, &forged.snapshot());
}
