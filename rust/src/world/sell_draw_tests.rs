//! The draw check must leave enough time for a legal sale and recovery.
use super::tests::builder_recipe;
use super::*;

const RED: Player = Player(0);
const BLUE: Player = Player(1);
const GOLD: Player = Player(2);

fn p(x: u16, y: u16) -> Pos {
    Pos { x, y }
}

fn advance(w: &mut World, ticks: u8) {
    for _ in 0..ticks {
        assert!(!w.finished());
        w.step().unwrap();
    }
}

fn build(w: &mut World, player: Player, building: Building, at: Pos) -> UnitId {
    let unit = w
        .units()
        .find(|u| u.player() == player && u.is_builder())
        .unwrap()
        .id();
    w.issue(player, Command::Construct { unit, building, at })
        .unwrap();
    advance(w, 2);
    w.unit_at(at).unwrap().id()
}

fn restore(w: &World) -> World {
    let bytes = w.snapshot();
    let copy = World::restore(w.land().clone(), &bytes).unwrap();
    assert_eq!(copy.snapshot(), bytes);
    copy
}

fn sell(w: &mut World, player: Player, buildings: &[UnitId]) {
    for &unit in buildings {
        w.issue(
            player,
            Command::Sell {
                unit,
                enabled: true,
            },
        )
        .unwrap();
    }
    advance(w, sell::SALE_TICKS);
    assert!(buildings.iter().all(|&id| w.unit(id).is_none()));
}

fn exact_budget(w: &World) {
    assert!(w.can_arm(RED));
    assert!(!w.finished());
    let mut short = w.clone();
    short.recipe.as_mut().unwrap().vehicle.price += 1;
    assert!(!short.can_arm(RED));
    assert!(short.finished());
}

fn launch(w: &mut World, unit: UnitId) {
    w.issue(RED, Command::Produce { unit }).unwrap();
    assert_eq!(w.credits(RED), 0);
    advance(w, 2);
    assert!(
        restore(w)
            .units()
            .any(|u| u.player() == RED && u.weapon_damage().is_some())
    );
}

#[test]
fn a_builder_can_sell_and_replace_an_out_of_range_factory() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let red = w.spawn(RED, p(4, 4)).unwrap();
    let blue = w.spawn(BLUE, p(14, 14)).unwrap();
    let mut recipe = builder_recipe();
    recipe.vehicle.price = 1250;
    w.set_builders(recipe).unwrap();
    build(&mut w, BLUE, Building::PowerPlant, p(13, 14));
    build(&mut w, RED, Building::PowerPlant, p(3, 4));
    w.issue(
        RED,
        Command::Move {
            unit: red,
            to: p(8, 4),
        },
    )
    .unwrap();
    advance(&mut w, 4);
    let far = build(&mut w, RED, Building::Factory, p(9, 4));
    w.units.remove(&blue);
    let mut w = restore(&w);
    assert!(!w.powered(far));
    assert_eq!(w.credits(RED), 1300);
    exact_budget(&w);

    sell(&mut w, RED, &[far]);
    w.issue(
        RED,
        Command::Move {
            unit: red,
            to: p(5, 4),
        },
    )
    .unwrap();
    advance(&mut w, 3);
    let near = build(&mut w, RED, Building::Factory, p(4, 4));
    assert!(w.powered(near));
    launch(&mut w, near);
}

#[test]
fn a_donor_can_launch_a_carrier_to_survive_selling_its_last_buildings() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    w.spawn(RED, p(4, 4)).unwrap();
    w.spawn(BLUE, p(14, 14)).unwrap();
    let donor = w.spawn(GOLD, p(9, 4)).unwrap();
    let mut recipe = builder_recipe();
    recipe.vehicle.price = 2450;
    for kind in [Building::Base, Building::PowerPlant] {
        recipe.buildings[kind as usize].price = 200;
    }
    w.set_builders(recipe).unwrap();
    w.set_teams(&[0, 1, 0]).unwrap();
    build(&mut w, RED, Building::PowerPlant, p(3, 4));
    let factory = build(&mut w, RED, Building::Factory, p(5, 4));
    let plant = build(&mut w, GOLD, Building::PowerPlant, p(8, 4));
    let base = build(&mut w, GOLD, Building::Base, p(10, 4));
    w.units.remove(&donor);
    let mut w = restore(&w);
    assert_eq!((w.credits(RED), w.credits(GOLD)), (1200, 1100));
    exact_budget(&w);

    // A carrier costs 50, less than the 100 tied up by keeping either site.
    w.issue(GOLD, Command::Produce { unit: base }).unwrap();
    advance(&mut w, 2);
    sell(&mut w, GOLD, &[base, plant]);
    assert!(w.can_give(GOLD, RED));
    assert_eq!(w.credits(GOLD), 1250);
    w.issue(
        GOLD,
        Command::Give {
            to: RED,
            amount: u32::MAX,
        },
    )
    .unwrap();
    launch(&mut w, factory);
}

#[test]
fn a_pending_sale_of_the_last_building_can_settle_the_winner() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let red = w.spawn(RED, p(4, 4)).unwrap();
    let blue = w.spawn(BLUE, p(14, 14)).unwrap();
    w.set_builders(builder_recipe()).unwrap();
    let unit = build(&mut w, RED, Building::PowerPlant, p(3, 4));
    build(&mut w, BLUE, Building::PowerPlant, p(13, 14));
    w.issue(
        RED,
        Command::Sell {
            unit,
            enabled: true,
        },
    )
    .unwrap();
    advance(&mut w, 99);
    // Isolate the late loss of both builders with one tick left to payment.
    w.units.remove(&red);
    w.units.remove(&blue);
    let mut w = restore(&w);
    assert!(!w.can_arm(RED) && !w.can_arm(BLUE));
    assert_eq!(w.unit(unit).unwrap().sale_ticks(), Some(1));
    assert!(!w.finished());
    let mut cancelled = w.clone();
    cancelled
        .issue(
            RED,
            Command::Sell {
                unit,
                enabled: false,
            },
        )
        .unwrap();
    assert!(cancelled.finished());
    assert_eq!(cancelled.winner(), None);

    w.step().unwrap();
    assert!(w.unit(unit).is_none());
    assert_eq!(w.credits(RED), 1450);
    assert!(w.finished());
    assert_eq!(restore(&w).winner(), Some(BLUE));
}

#[test]
fn a_spare_base_can_pay_for_the_power_plant_before_the_first_ore_sale() {
    let land = Land::flat(16, 16).unwrap().with_deposit(6, 3, 150);
    let mut w = World::new(land, 12);
    w.spawn(RED, p(4, 4)).unwrap();
    let blue = w.spawn(BLUE, p(14, 14)).unwrap();
    let mut recipe = builder_recipe();
    recipe.buildings[Building::Factory as usize].price = 1000;
    recipe.vehicle.price = 250;
    w.set_builders(recipe).unwrap();
    build(&mut w, BLUE, Building::PowerPlant, p(13, 14));
    let plant = build(&mut w, RED, Building::PowerPlant, p(3, 4));
    let base = build(&mut w, RED, Building::Base, p(5, 4));
    let mine = build(&mut w, RED, Building::Mine, p(5, 3));
    let refinery = build(&mut w, RED, Building::Refinery, p(5, 5));
    let factory = build(&mut w, RED, Building::Factory, p(4, 3));
    w.issue(RED, Command::Produce { unit: base }).unwrap();
    advance(&mut w, 2);
    let carrier = w.units().find(|u| u.is_carrier()).unwrap().id();
    w.units.remove(&blue);
    w.units.remove(&plant);
    let mut w = restore(&w);
    assert_eq!(w.credits(RED), 50);
    exact_budget(&w);

    sell(&mut w, RED, &[base]);
    assert_eq!(w.credits(RED), 100);
    build(&mut w, RED, Building::PowerPlant, p(3, 4));
    assert_eq!(w.credits(RED), 0);
    w.issue(
        RED,
        Command::Harvest {
            unit: carrier,
            at: p(5, 3),
        },
    )
    .unwrap();
    advance(&mut w, 4);
    assert_eq!(w.income(RED), 150);
    sell(&mut w, RED, &[mine, refinery]);
    launch(&mut w, factory);
}

#[test]
fn a_mine_can_be_rebuilt_within_reach_of_a_fresh_deposit() {
    let land = Land::flat(16, 16).unwrap().with_deposit(4, 9, 150);
    let mut w = World::new(land, 12);
    w.spawn(RED, p(4, 4)).unwrap();
    let blue = w.spawn(BLUE, p(14, 14)).unwrap();
    let mut recipe = builder_recipe();
    recipe.vehicle.price = 1200;
    w.set_builders(recipe).unwrap();
    build(&mut w, BLUE, Building::PowerPlant, p(13, 14));
    build(&mut w, RED, Building::PowerPlant, p(3, 4));
    let base = build(&mut w, RED, Building::Base, p(5, 4));
    let mine = build(&mut w, RED, Building::Mine, p(5, 3));
    let refinery = build(&mut w, RED, Building::Refinery, p(5, 5));
    let factory = build(&mut w, RED, Building::Factory, p(4, 3));
    w.issue(RED, Command::Produce { unit: base }).unwrap();
    advance(&mut w, 2);
    w.units.remove(&blue);
    let mut w = restore(&w);
    assert_eq!(w.credits(RED), 950);
    assert_eq!(w.mine_deposit(p(5, 3)), None);
    exact_budget(&w);
    sell(&mut w, RED, &[mine]);
    let mine = build(&mut w, RED, Building::Mine, p(4, 5));
    let unit = w.units().find(|u| u.is_carrier()).unwrap().id();
    w.issue(RED, Command::Harvest { unit, at: p(4, 5) })
        .unwrap();
    advance(&mut w, 20);
    assert_eq!(w.income(RED), 150);
    sell(&mut w, RED, &[base, mine, refinery]);
    launch(&mut w, factory);
}
