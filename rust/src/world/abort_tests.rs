//! Owner cancellation returns the payment. A destroyed builder forfeits it.
use super::tests::builder_recipe;
use super::*;

const RED: Player = Player(0);
const BLUE: Player = Player(1);

fn p(x: u16, y: u16) -> Pos {
    Pos { x, y }
}

fn opening() -> (World, UnitId, UnitId) {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 1);
    let red = w.spawn(RED, p(4, 4)).unwrap();
    let blue = w.spawn(BLUE, p(6, 4)).unwrap();
    (w, red, blue)
}

fn build(unit: UnitId, building: Building, at: Pos) -> Command {
    Command::Construct { unit, building, at }
}

fn abort(unit: UnitId) -> Command {
    Command::CancelConstruction { unit }
}

fn restore(w: &World) -> World {
    let bytes = w.snapshot();
    let restored = World::restore(w.land().clone(), &bytes).unwrap();
    assert_eq!(restored.snapshot(), bytes);
    restored
}

fn reject(w: &mut World, player: Player, unit: UnitId, error: Error) {
    let before = w.snapshot();
    assert_eq!(w.issue(player, abort(unit)), Err(error));
    assert_eq!(w.snapshot(), before);
}

#[test]
fn same_turn_abort_releases_the_whole_footprint_and_reserved_id() {
    let (mut w, red, blue) = opening();
    let mut recipe = builder_recipe();
    // The rival's site overlaps only the second tile, below the anchor.
    recipe.buildings[Building::Factory as usize].footprint =
        crate::mesh::Footprint::decode(0x8800).unwrap();
    w.set_builders(recipe).unwrap();
    let before = w.snapshot();
    assert_eq!(w.construction_refund(red), None);
    reject(&mut w, RED, red, Error::QueueEmpty);
    let factory = build(red, Building::Factory, p(5, 3));
    let plant = build(blue, Building::PowerPlant, p(5, 4));
    w.issue(RED, factory).unwrap();
    assert_eq!(w.construction_refund(red), Some(100));
    assert_eq!(w.issue(BLUE, plant), Err(Error::Occupied));
    reject(&mut w, BLUE, red, Error::WrongOwner);
    let mut w = restore(&w);
    w.issue(RED, abort(red)).unwrap();
    reject(&mut w, RED, red, Error::QueueEmpty);
    assert_eq!(w.snapshot(), before);

    w.issue(BLUE, plant).unwrap();
    assert_eq!(w.issue(RED, factory), Err(Error::Occupied));
    let mut w = restore(&w);
    w.step().unwrap();
    w.step().unwrap();
    let id = w.units().find(|u| u.is_power_plant()).unwrap().id();
    assert_eq!(id.get(), 3);
    assert_eq!(w.construction_refund(id), None);
    reject(&mut w, BLUE, id, Error::WrongUnitType);
    assert_eq!((w.credits(RED), w.credits(BLUE)), (1500, 1400));
}

#[test]
fn last_tick_abort_returns_the_full_plan_price_and_rebuild_starts_over() {
    let (mut w, red, _) = opening();
    let mut recipe = builder_recipe();
    let kind = Building::PowerPlant;
    let plan = &mut recipe.buildings[kind as usize];
    plan.price = 347;
    plan.ticks = 4;
    w.set_installed_builders(recipe).unwrap();
    let at = p(3, 4);
    let order = build(red, kind, at);
    w.issue(RED, order).unwrap();
    for _ in 0..3 {
        w.step().unwrap();
    }
    let mut w = restore(&w);
    assert_eq!(w.unit(red).unwrap().construction(), Some((kind, at, 1)));
    assert_eq!(w.credits(RED), 19_653);
    assert_eq!(w.construction_refund(red), Some(347));
    w.issue(RED, abort(red)).unwrap();
    assert_eq!(w.unit(red).unwrap().command(), None);
    assert_eq!(w.construction_refund(red), None);
    assert_eq!((w.credits(RED), w.income(RED)), (20_000, 0));
    assert_eq!(w.accounts[0].cancelled, None);
    assert_eq!(w.completed_buildings(RED, kind), Some(0));

    let mut resumed = restore(&w);
    for game in [&mut w, &mut resumed] {
        game.issue(RED, order).unwrap();
        for left in (1..=4).rev() {
            assert_eq!(
                game.unit(red).unwrap().construction(),
                Some((kind, at, left))
            );
            assert_eq!(game.construction_refund(red), Some(347));
            game.step().unwrap();
        }
        assert_eq!(game.construction_refund(red), None);
        reject(game, RED, red, Error::QueueEmpty);
        assert_eq!(game.credits(RED), 19_653);
        assert_eq!(game.completed_buildings(RED, kind), Some(1));
        assert_eq!(game.accounts[0].building_orders[kind as usize], 1);
    }
    assert_eq!(restore(&w).snapshot(), resumed.snapshot());
}

#[test]
fn restore_rejects_unpaid_sites_and_fictitious_losses() {
    let (mut w, red, _) = opening();
    w.set_builders(builder_recipe()).unwrap();
    let kind = Building::Base;
    w.issue(RED, build(red, kind, p(3, 4))).unwrap();
    w.step().unwrap();
    let mut forged = w.clone();
    forged.credits[0] += 100;
    assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
    // The balance now matches spending, but the active site has no paid order.
    forged.accounts[0].building_orders[kind as usize] = 0;
    assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());

    w.issue(RED, abort(red)).unwrap();
    let mut forged = restore(&w);
    forged.credits[0] -= 100;
    assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
    // A lost site is charged, but requires the builder to have died.
    forged.accounts[0].building_orders[kind as usize] = 1;
    forged.accounts[0].cancelled = Some(kind);
    assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
}

#[test]
fn only_a_builder_skirmish_allows_a_paid_site_to_be_aborted() {
    let (mut w, red, blue) = opening();
    assert_eq!(w.construction_refund(red), None);
    reject(&mut w, RED, red, Error::WrongUnitType);
    w.set_tutorial_credits().unwrap();
    w.set_construction(blue, builder_recipe()).unwrap();
    w.issue(BLUE, build(blue, Building::Base, p(7, 4))).unwrap();
    assert!(w.unit(blue).unwrap().construction().is_some());
    assert_eq!(w.construction_refund(blue), None);
    reject(&mut w, BLUE, blue, Error::WrongUnitType);
}

#[test]
fn only_a_voluntary_abort_before_a_lethal_hit_preserves_the_payment() {
    let (mut w, red, blue) = opening();
    w.set_builders(builder_recipe()).unwrap();
    for (kind, at) in [
        (Building::PowerPlant, p(3, 4)),
        (Building::Factory, p(4, 3)),
    ] {
        w.issue(RED, build(red, kind, at)).unwrap();
        w.step().unwrap();
        w.step().unwrap();
    }
    let factory = w.units().find(|u| u.is_factory()).unwrap().id();
    w.issue(RED, Command::Produce { unit: factory }).unwrap();
    w.step().unwrap();
    w.step().unwrap();
    let tank = w
        .units()
        .find(|u| u.weapon_damage().is_some())
        .unwrap()
        .id();
    w.issue(BLUE, build(blue, Building::Base, p(7, 4))).unwrap();
    w.issue(
        RED,
        Command::Attack {
            unit: tank,
            target: blue,
        },
    )
    .unwrap();
    assert_eq!(w.construction_refund(blue), Some(100));

    let mut aborted = restore(&w);
    aborted.issue(BLUE, abort(blue)).unwrap();
    for (mut game, credits, lost) in [(w, 1400, Some(Building::Base)), (aborted, 1500, None)] {
        game.step().unwrap();
        let game = restore(&game);
        assert!(game.unit(blue).is_none());
        assert_eq!(game.construction_refund(blue), None);
        assert_eq!(game.credits(BLUE), credits);
        assert_eq!(game.accounts[1].cancelled, lost);
        assert_eq!(game.completed_buildings(BLUE, Building::Base), Some(0));
    }
}
