use super::*;
use crate::world::{Command, PlacedProduct};

const RED: Player = Player(0);
const ALLY: Player = Player(1);
const BLUE: Player = Player(2);

fn opening() -> (World, UnitId, UnitId, UnitId) {
    opening_with_factories(&[])
}

fn blue_pair() -> (World, UnitId, UnitId, UnitId) {
    let at = Pos { x: 10, y: 7 };
    let (w, _, first, ally) = opening_with_factories(&[at]);
    let second = w.unit_at(at).unwrap().id();
    (w, first, second, ally)
}

fn opening_with_factories(extra: &[Pos]) -> (World, UnitId, UnitId, UnitId) {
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
    for &at in extra {
        world.spawn_factory(BLUE, at).unwrap();
    }
    for (owner, x, kind) in [(RED, 3, GridKind::UcsPlant), (BLUE, 12, GridKind::EdPlant)] {
        let plant = GridSite {
            footprint: kind.footprint(64).unwrap(),
            kind,
            parent: None,
        };
        world
            .spawn_grid_site(owner, Pos { x, y: 8 }, plant, Combat::STOCK, 100)
            .unwrap();
    }
    let product = |side, price, ticks| PlacedProduct {
        capacity: None,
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
    assert!(world.powered(red) && world.powered(blue));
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

fn check_orders(w: &World, id: UnitId, owner: Player, paid: u32, launched: u32) {
    let row = &w.placed_products.as_ref().unwrap().orders[&id];
    assert_eq!((row.owner, row.paid, row.launched), (owner, paid, launched));
}

fn forge_orders(w: &mut World, id: UnitId, paid: u32, launched: u32) {
    let orders = &mut w.placed_products.as_mut().unwrap().orders;
    let row = orders.get_mut(&id).unwrap();
    row.paid = paid;
    row.launched = launched;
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
fn placed_orders_require_one_sorted_entry_per_opening_factory() {
    let (world, red, blue, ally) = opening();
    let products = world.placed_products.as_ref().unwrap();
    check_orders(&world, red, RED, 0, 0);
    check_orders(&world, blue, BLUE, 0, 0);
    let bytes = world.snapshot();
    let mut table = vec![46];
    products.write(&mut table);
    let count = table.len();
    products.write_orders(&mut table);
    let start = bytes.windows(table.len()).position(|w| w == table).unwrap();
    let first = start + count + 4;
    let second = first + 13; // ID, owner, paid, launched
    let end = start + table.len();
    assert_eq!(second + 13, end);
    for (offset, value) in [
        (start + count, 0),
        (start + count, u32::MAX),
        (first, 0),
        (second, red.get()),
        (second, ally.get()),
        (second, products.opening + 1),
        (second + 5, u32::MAX),
        (second + 9, 1),
    ] {
        let mut bad = bytes.clone();
        bad[offset..offset + 4].copy_from_slice(&value.to_le_bytes());
        reject(&world, &bad);
    }
    let mut bad = bytes.clone();
    bad[first..end].rotate_left(second - first);
    reject(&world, &bad);
    for owner in [RED.0, ALLY.0, 16] {
        let mut bad = bytes.clone();
        bad[second + 4] = owner;
        reject(&world, &bad);
    }
    reject(&world, &bytes[..end - 1]);
    let mut bad = world.clone();
    bad.placed_products.as_mut().unwrap().orders.remove(&blue);
    reject(&bad, &bad.snapshot());
}

#[test]
fn placed_orders_preserve_gifts_refunds_and_partial_work() {
    let (mut world, red, blue, _) = opening();
    let opening_ids = world.last_issued();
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
    check_orders(&world, red, RED, 2, 0);
    check_orders(&world, blue, BLUE, 1, 0);
    for _ in 0..3 {
        world.step().unwrap();
    }
    let mut world = resume(&world);
    check_orders(&world, red, RED, 2, 1);
    check_orders(&world, blue, BLUE, 1, 0);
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
    assert_eq!(resume(&world).last_issued(), opening_ids + 3);
    check_orders(&world, red, RED, 2, 2);
    check_orders(&world, blue, BLUE, 1, 1);
}

#[test]
fn same_owner_cannot_pool_refunds_or_elapsed_work_across_factories() {
    let (mut w, first, second, _) = blue_pair();
    let initial = w.clone();
    for unit in [first, second, second] {
        w.issue(BLUE, Command::Produce { unit }).unwrap();
    }
    for _ in 0..4 {
        w.step().unwrap();
    }
    w.issue(BLUE, Command::CancelProduction { unit: second })
        .unwrap();
    w.issue(
        BLUE,
        Command::Power {
            unit: second,
            enabled: false,
        },
    )
    .unwrap();
    let mut w = resume(&w);
    check_orders(&w, first, BLUE, 1, 0);
    check_orders(&w, second, BLUE, 1, 0);
    let mut forged = w.clone();
    forge_orders(&mut forged, first, 2, 0);
    forge_orders(&mut forged, second, 0, 0);
    reject(&forged, &forged.snapshot());

    w.step().unwrap();
    w.issue(BLUE, Command::Produce { unit: first }).unwrap();
    w.step().unwrap();
    let w = resume(&w);
    assert!(w.matches_skirmish_placements(&initial));
    assert_eq!(w.units[&first].production(), Some((1, 4)));
    assert_eq!(w.units[&second].production(), Some((1, 1)));
    check_orders(&w, first, BLUE, 2, 1);
    check_orders(&w, second, BLUE, 1, 0);
    // Both queues and the owner's totals still balance after the swap.
    // The second factory alone would need nine ticks of work in six.
    let mut forged = w.clone();
    forge_orders(&mut forged, first, 1, 0);
    forge_orders(&mut forged, second, 2, 1);
    reject(&forged, &forged.snapshot());
}

#[test]
fn a_first_launch_must_exit_the_factory_that_paid_for_it() {
    let (mut w, first, second, _) = blue_pair();
    w.issue(BLUE, Command::Produce { unit: first }).unwrap();
    for _ in 0..5 {
        w.step().unwrap();
    }
    let mut w = resume(&w);
    let launched = w.unit_at(Pos { x: 12, y: 3 }).unwrap().id();
    check_orders(&w, first, BLUE, 1, 1);
    check_orders(&w, second, BLUE, 0, 0);
    // The other north exit is dry and unoccupied but its factory was idle.
    w.units.get_mut(&launched).unwrap().pos = Pos { x: 10, y: 6 };
    reject(&w, &w.snapshot());
    forge_orders(&mut w, first, 0, 0);
    forge_orders(&mut w, second, 1, 1);
    resume(&w);
}

#[test]
fn destruction_precedes_launch_and_neither_casualty_erases_an_order() {
    let (mut w, first, second, ally) = blue_pair();
    let initial = w.clone();
    for unit in [first, second] {
        w.issue(BLUE, Command::Produce { unit }).unwrap();
    }
    for _ in 0..4 {
        w.step().unwrap();
    }
    let attack = |target| Command::Attack { unit: ally, target };
    w.issue(ALLY, attack(first)).unwrap();
    w.step().unwrap();
    let mut w = resume(&w);
    let launched = w.unit_at(Pos { x: 10, y: 6 }).unwrap().id();
    assert!(w.unit(first).is_none());
    check_orders(&w, first, BLUE, 1, 0);
    check_orders(&w, second, BLUE, 1, 1);
    // Even a factory killed on the latest possible tick could not have
    // launched before its fifth tick. Only the surviving factory could.
    let mut forged = w.clone();
    forge_orders(&mut forged, first, 2, 1);
    forge_orders(&mut forged, second, 0, 0);
    reject(&forged, &forged.snapshot());

    w.issue(ALLY, attack(launched)).unwrap();
    for _ in 0..5 {
        w.step().unwrap();
    }
    let w = resume(&w);
    assert!(w.unit(launched).is_none());
    assert!(w.matches_skirmish_placements(&initial));
    check_orders(&w, first, BLUE, 1, 0);
    check_orders(&w, second, BLUE, 1, 1);
    // The launch still accounts for an issued ID after the vehicle dies.
    let mut forged = w.clone();
    forge_orders(&mut forged, first, 2, 0);
    forge_orders(&mut forged, second, 0, 0);
    reject(&forged, &forged.snapshot());

    // A changed owner of a dead factory must also fail the opening check.
    let mut other = w.clone();
    let orders = &mut other.placed_products.as_mut().unwrap().orders;
    orders.get_mut(&first).unwrap().owner = RED;
    other.credits[2] += 91;
    other.credits[0] -= 137;
    assert!(!other.matches_skirmish_placements(&initial));
}

#[test]
fn placed_factory_switch_releases_idle_power_but_never_allows_a_sale() {
    // One ED plant supplies four idle factories at 50 each. The fifth
    // has its switch on, but cannot start a paid order.
    let extra = [7, 8, 9, 10].map(|y| Pos { x: 10, y });
    let (mut w, red, first, _) = opening_with_factories(&extra);
    let [second, third, fourth, last] = extra.map(|at| w.unit_at(at).unwrap().id());
    let power = w.grid_power();
    for id in [red, first, second, third, fourth] {
        assert!(w.can_switch_power(id) && w.power_enabled(id) && power.contains(&id));
    }
    assert!(w.power_enabled(last) && !power.contains(&last));
    let order = Command::Produce { unit: last };
    assert_eq!(w.issue(BLUE, order), Err(Error::NoPower));

    let switch = |enabled| Command::Power {
        unit: first,
        enabled,
    };
    w.issue(BLUE, switch(false)).unwrap();
    let mut w = resume(&w);
    assert!(!w.power_enabled(first) && !w.powered(first));
    assert!(w.powered(last) && w.powered(red));
    assert_eq!(w.sale_price(first), None);
    let before = w.snapshot();
    let sale = Command::Sell {
        unit: first,
        enabled: true,
    };
    assert_eq!(w.issue(BLUE, sale), Err(Error::WrongUnitType));
    assert_eq!(w.snapshot(), before);
    let mut forged = w.clone();
    forged.units.get_mut(&first).unwrap().sell_ticks = SALE_TICKS;
    reject(&w, &forged.snapshot());

    w.issue(BLUE, order).unwrap();
    w.step().unwrap();
    w.issue(BLUE, switch(true)).unwrap();
    let mut w = resume(&w);
    assert!(w.powered(first) && !w.powered(last));
    w.step().unwrap();
    assert_eq!(w.unit(last).unwrap().production(), Some((1, 4)));
    w.issue(BLUE, switch(false)).unwrap();
    w.step().unwrap();
    assert_eq!(resume(&w).unit(last).unwrap().production(), Some((1, 3)));
    assert_eq!(w.credits(BLUE), 600 - 91);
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
    check_orders(&forged, blue, BLUE, u32::from(QUEUE_LIMIT), 0);
    // Crediting one forfeited order used to fit the queue capacity bound.
    forged.credits[2] += 91;
    reject(&forged, &forged.snapshot());
    let mut forged = world.clone();
    forged.credits[2] -= 91;
    forge_orders(&mut forged, blue, u32::from(QUEUE_LIMIT) + 1, 0);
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

#[test]
fn factory_masks_must_fit_the_owner_and_match_the_opening_rotation() {
    let (world, red, _, _) = opening();
    let shaped = |hull, angle| {
        let mut game = world.clone();
        let Role::Producer(_, _, footprint) = &mut game.units.get_mut(&red).unwrap().role else {
            unreachable!()
        };
        *footprint = crate::parameters::placed_factory_shape(hull, angle).unwrap();
        game.refresh_vision();
        game
    };
    let original = shaped("UCSBFA", 64);
    let copy = resume(&original);
    assert!(copy.matches_skirmish_placements(&original));
    assert!(!copy.matches_skirmish_placements(&world));
    let rotated = resume(&shaped("UCSBFA", 192));
    assert!(!rotated.matches_skirmish_placements(&original));
    for other in ["EDBFA", "LCBBF"] {
        let bad = shaped(other, 64);
        reject(&bad, &bad.snapshot());
    }
}
