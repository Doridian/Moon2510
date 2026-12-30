//! Purchases, work and live hulls must survive changes to the active product.
use super::*;
use crate::world::tests::builder_recipe;

const RED: Player = Player(0);
const BUILDER: Pos = Pos { x: 4, y: 6 };
const FACTORY: Pos = Pos { x: 4, y: 5 };

fn advance(w: &mut World, ticks: u8) {
    for _ in 0..ticks {
        w.step().unwrap();
    }
}

fn build(w: &mut World, building: Building, at: Pos) -> UnitId {
    let unit = w.unit_at(BUILDER).unwrap().id();
    w.issue(RED, Command::Construct { unit, building, at })
        .unwrap();
    advance(w, 2);
    w.unit_at(at).unwrap().id()
}

fn opening() -> (World, UnitId) {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    w.spawn(RED, BUILDER).unwrap();
    w.spawn(Player(1), Pos { x: 12, y: 6 }).unwrap();
    let mut original = builder_recipe();
    original.vehicle.combat.travel = Travel::vehicle(2);
    w.set_installed_builders(original).unwrap();
    let mut alternate = original.vehicle;
    alternate.price = 600;
    alternate.ticks = 4;
    alternate.combat.weapon.as_mut().unwrap().damage = 120;
    w.select_factory_design([1 << 16, 2 << 16], alternate, false)
        .unwrap();
    w.split = Some(Box::new(Split::new(2, original)));
    build(&mut w, Building::PowerPlant, Pos { x: 3, y: 6 });
    let factory = build(&mut w, Building::Factory, FACTORY);
    (w, factory)
}

fn restore(w: &World) -> World {
    let saved = w.snapshot();
    let copy = World::restore(w.land().clone(), &saved).unwrap();
    assert_eq!(copy.snapshot(), saved);
    copy
}

fn reject(w: &World) {
    assert!(matches!(
        World::restore(w.land().clone(), &w.snapshot()),
        Err(Error::InvalidSnapshot)
    ));
}

#[test]
fn mixed_launches_keep_their_own_price_work_and_profile() {
    let (mut w, unit) = opening();
    w.issue(RED, Command::Produce { unit }).unwrap();
    advance(&mut w, 2);
    let first = w.units().last().unwrap().id();
    w.issue(
        RED,
        Command::FactoryDesign {
            unit,
            alternate: true,
        },
    )
    .unwrap();
    w.issue(RED, Command::Produce { unit }).unwrap();
    advance(&mut w, 2);
    let mut resumed = restore(&w);
    assert_eq!(w.unit(unit).unwrap().production(), Some((1, 2)));
    assert_eq!(w.credits(RED), 20_000 - 200 - 1_050 - 600);

    // Two remaining ticks would also fit the default timer, but its
    // only purchase has already launched.
    let mut wrong = w.clone();
    wrong.split.as_mut().unwrap().flipped = 0;
    reject(&wrong);
    for game in [&mut w, &mut resumed] {
        advance(game, 2);
        game.issue(
            RED,
            Command::FactoryDesign {
                unit,
                alternate: false,
            },
        )
        .unwrap();
    }
    assert_eq!(w.snapshot(), resumed.snapshot());
    let w = restore(&w);
    let second = w.units().last().unwrap().id();
    assert_eq!(w.unit(first).unwrap().weapon_damage(), Some(200));
    assert_eq!(w.unit(second).unwrap().weapon_damage(), Some(120));
    assert!(!w.alternate_vehicle(first) && w.alternate_vehicle(second));

    let mut wrong = w.clone();
    wrong.credits[0] -= 1_050 - 600;
    reject(&wrong);
    let mut early = w.clone();
    early.tick -= 2; // Two default launches would fit. Six powered ticks cannot.
    reject(&early);
    let mut swapped = w.clone();
    let vehicles = &mut swapped.split.as_mut().unwrap().vehicles;
    vehicles.remove(&second);
    vehicles.insert(first, RED);
    reject(&swapped);
    // Both hulls now match the default profile and the aggregate launch
    // count. Only one default vehicle was ever produced.
    let mut duplicate = w.clone();
    duplicate.split.as_mut().unwrap().vehicles.remove(&second);
    duplicate.units.get_mut(&second).unwrap().combat = w.unit(first).unwrap().combat;
    reject(&duplicate);
    let mut excess = w.clone();
    excess.split.as_mut().unwrap().alternate[0].paid = u32::MAX;
    reject(&excess);
    let mut excess = w.clone();
    excess.split.as_mut().unwrap().alternate[0].launched = u32::MAX;
    reject(&excess);
}

#[test]
fn lost_queues_of_different_designs_need_separate_destroyed_factories() {
    let (mut w, unit) = opening();
    for _ in 0..2 {
        w.issue(RED, Command::Produce { unit }).unwrap();
    }
    w.units.remove(&unit);
    let mut w = restore(&w);
    let mut mixed = w.clone();
    mixed.split.as_mut().unwrap().alternate[0].paid = 1;
    mixed.credits[0] += 1_050 - 600;
    reject(&mixed);

    let unit = build(&mut w, Building::Factory, FACTORY);
    w.issue(
        RED,
        Command::FactoryDesign {
            unit,
            alternate: true,
        },
    )
    .unwrap();
    w.issue(RED, Command::Produce { unit }).unwrap();
    w.units.remove(&unit);
    let w = restore(&w);
    assert_eq!(w.credits(RED), 20_000 - 300 - 2 * 1_050 - 600);
}

#[test]
fn switching_to_the_affordable_vehicle_prevents_a_draw() {
    let (mut w, unit) = opening();
    let budget = w.credits(RED);
    w.split.as_mut().unwrap().original.vehicle.price = budget + 1;
    w.recipe.as_mut().unwrap().vehicle.price = budget;
    let mut short = w.clone();
    short.recipe.as_mut().unwrap().vehicle.price += 1;
    assert!(!short.can_arm(RED));
    assert!(short.finished());
    assert!(w.can_arm(RED));
    assert!(!w.finished());
    assert_eq!(
        w.issue(RED, Command::Produce { unit }),
        Err(Error::InsufficientCredits)
    );
    w.issue(
        RED,
        Command::FactoryDesign {
            unit,
            alternate: true,
        },
    )
    .unwrap();
    w.issue(RED, Command::Produce { unit }).unwrap();
    assert_eq!(w.credits(RED), 0);
    let mut w = restore(&w);
    advance(&mut w, 4);
    assert_eq!(
        restore(&w).units().last().unwrap().weapon_damage(),
        Some(120)
    );
}
