use crate::world::*;

const OWNER: Player = Player(0);
const OTHER: Player = Player(1);
const SITE: Pos = Pos { x: 4, y: 6 };

fn advance(w: &mut World, ticks: u16) {
    for _ in 0..ticks {
        w.step().unwrap();
    }
}

fn build(w: &mut World, building: Building, at: Pos) -> UnitId {
    let unit = w.unit_at(Pos { x: 3, y: 6 }).unwrap().id();
    let ticks = w.construction_ticks(building).unwrap();
    w.issue(OWNER, Command::Construct { unit, building, at })
        .unwrap();
    advance(w, ticks);
    w.unit_at(at).unwrap().id()
}

fn factory(slots: u16) -> (World, UnitId) {
    let mut w = split_builder_opening(slots).world().clone();
    build(&mut w, Building::PowerPlant, Pos { x: 2, y: 6 });
    let unit = build(&mut w, Building::Factory, SITE);
    (w, unit)
}

fn restore(w: &World) -> World {
    let save = w.snapshot();
    let copy = World::restore(w.land().clone(), &save).unwrap();
    assert_eq!(copy.snapshot(), save);
    copy
}

#[test]
fn mixed_orders_charge_refund_and_launch_the_selected_product() {
    let (mut w, unit) = factory(0b010);
    let before = w.credits(OWNER);
    let choose = |alternate| Command::FactoryDesign { unit, alternate };
    let buy = Command::Produce { unit };
    let cancel = Command::CancelProduction { unit };
    assert_eq!(w.factory_choice_terms(false), Some((95, 310)));
    assert_eq!(w.factory_choice_terms(true), Some((73, 321)));

    w.issue(OWNER, buy).unwrap();
    advance(&mut w, 310);
    let first = w.units().last().unwrap().id();
    assert_eq!(w.credits(OWNER), before - 95);
    assert_eq!(w.issue(OTHER, choose(true)), Err(Error::WrongOwner));
    w.issue(OWNER, choose(true)).unwrap();
    w.issue(OWNER, choose(true)).unwrap();
    assert_eq!(w.factory_slots(), 0b010);
    assert_eq!(w.factory_choice(OWNER), Some(true));
    assert_eq!(w.factory_choice(OTHER), Some(true));
    assert_eq!(w.factory_choice(Player(3)), None);
    assert_eq!(w.factory_design_for(OWNER), w.factory_design());
    w.issue(OWNER, buy).unwrap();
    w.issue(OWNER, buy).unwrap();
    advance(&mut w, 1);
    w.issue(OWNER, cancel).unwrap();
    assert_eq!(w.units[&unit].production(), Some((1, 320)));
    assert_eq!(w.credits(OWNER), before - 95 - 73);
    let paid = w.snapshot();
    assert_eq!(w.issue(OWNER, choose(false)), Err(Error::Busy));
    assert_eq!(w.snapshot(), paid);
    w = restore(&w);
    w.issue(OWNER, cancel).unwrap();
    assert_eq!(w.credits(OWNER), before - 95);

    let repeat = |enabled| Command::RepeatProduction { unit, enabled };
    w.issue(OWNER, repeat(true)).unwrap();
    assert_eq!(w.issue(OWNER, choose(false)), Err(Error::Busy));
    advance(&mut w, 321);
    let second = w.units().last().unwrap().id();
    w.issue(OWNER, repeat(false)).unwrap();
    w.issue(OWNER, choose(false)).unwrap();
    let w = restore(&w);
    assert_eq!(w.factory_terms_for(OWNER), Some((95, 310)));
    assert_eq!(w.credits(OWNER), before - 95 - 73);
    let total = w.accounts[0].production[0];
    let alternate = w.split.as_ref().unwrap().alternate[0];
    assert_eq!((total.paid, total.launched), (2, 2));
    assert_eq!((alternate.paid, alternate.launched), (1, 1));
    assert!(!w.alternate_vehicle(first));
    assert!(w.alternate_vehicle(second));
    assert_eq!(
        w.units[&first].combat,
        w.recipe_for(OWNER).unwrap().vehicle.combat
    );
    assert_eq!(
        w.units[&second].combat,
        w.recipe_for(OTHER).unwrap().vehicle.combat
    );
}

#[test]
fn factory_choice_persists_through_sale_and_replacement() {
    let (mut w, unit) = factory(0b001);
    w.issue(
        OWNER,
        Command::Power {
            unit,
            enabled: false,
        },
    )
    .unwrap();
    w.issue(
        OWNER,
        Command::FactoryDesign {
            unit,
            alternate: false,
        },
    )
    .unwrap();
    w.issue(
        OWNER,
        Command::Sell {
            unit,
            enabled: true,
        },
    )
    .unwrap();
    let old = Command::FactoryDesign {
        unit,
        alternate: true,
    };
    assert_eq!(w.issue(OWNER, old), Err(Error::Busy));
    let ticks = w.units[&unit].sale_ticks().unwrap();
    advance(&mut w, u16::from(ticks));
    let mut w = restore(&w);
    assert_eq!(w.issue(OWNER, old), Err(Error::UnknownUnit));
    let replacement = build(&mut w, Building::Factory, SITE);
    assert_eq!(w.factory_slots(), 0b001);
    assert_eq!(w.factory_choice(OWNER), Some(false));
    assert_eq!(w.vehicle_cost(replacement), 95);
    assert_eq!(w.vehicle_ticks(replacement), 310);
}

#[test]
fn uniform_factory_and_carrier_base_cannot_select_the_alternate() {
    let (mut w, unit) = factory(0);
    let choose = |unit| Command::FactoryDesign {
        unit,
        alternate: true,
    };
    assert_eq!(w.factory_choice(OWNER), None);
    assert_eq!(w.factory_choice_terms(false), None);
    assert_eq!(w.factory_choice_terms(true), None);
    assert_eq!(w.issue(OWNER, choose(unit)), Err(Error::WrongUnitType));

    let (mut w, _) = factory(0b001);
    let base = build(&mut w, Building::Base, Pos { x: 3, y: 5 });
    assert_eq!(w.issue(OWNER, choose(base)), Err(Error::WrongUnitType));
    w.issue(OWNER, Command::Produce { unit: base }).unwrap();
    let ticks = w.vehicle_ticks(base);
    advance(&mut w, ticks);
    let carrier = w.units().last().unwrap();
    assert!(carrier.is_carrier() && !w.alternate_vehicle(carrier.id()));
    let alternate = w.split.as_ref().unwrap().alternate[0];
    assert_eq!((alternate.paid, alternate.launched), (0, 0));
}

#[test]
fn wide_split_keeps_slot_sixteen_launches_across_switch_and_reload() {
    let owner = Player(15);
    let mut w = wide_split_opening().world().clone();
    let builder = w.units().find(|u| u.player() == owner).unwrap();
    let unit = builder.id();
    let Pos { x, y } = builder.pos();
    for (building, x) in [(Building::PowerPlant, x - 1), (Building::Factory, x + 1)] {
        let at = Pos { x, y };
        w.issue(owner, Command::Construct { unit, building, at })
            .unwrap();
        let ticks = w.construction_ticks(building).unwrap();
        advance(&mut w, ticks);
    }
    let unit = w.unit_at(Pos { x: x + 1, y }).unwrap().id();
    let buy = Command::Produce { unit };
    let switch = Command::FactoryDesign {
        unit,
        alternate: false,
    };
    let before = w.credits(owner);
    w.issue(owner, buy).unwrap();
    w.issue(owner, buy).unwrap();
    w.issue(owner, Command::CancelProduction { unit }).unwrap();
    assert_eq!(w.issue(owner, switch), Err(Error::Busy));
    advance(&mut w, 320);
    let mut resumed = restore(&w);
    for game in [&mut w, &mut resumed] {
        advance(game, 1);
        game.issue(owner, switch).unwrap();
        game.issue(owner, buy).unwrap();
        advance(game, 1);
    }
    assert_eq!(w.snapshot(), resumed.snapshot());
    let w = restore(&w);
    assert!(w.matches_factory_economy(&builder_params(false)).unwrap());
    assert_eq!(w.credits(owner), before - 73 - 95);
    assert_eq!(w.factory_slots(), 1 << 15);
    assert_eq!(w.factory_choice(owner), Some(false));
    assert_eq!(w.factory_choice(Player(7)), Some(false));
    let launched = w.units().last().unwrap().id();
    assert!(w.alternate_vehicle(launched));
    let split = w.split.as_ref().unwrap();
    assert_eq!(split.flipped, 1 << 15);
    assert_eq!(split.vehicles.get(&launched), Some(&owner));
    let ledger = split.alternate[15];
    assert_eq!((ledger.paid, ledger.launched), (1, 1));

    let reject = |change: &dyn Fn(&mut Split)| {
        let mut bad = w.clone();
        change(bad.split.as_mut().unwrap());
        assert!(matches!(
            World::restore(bad.land().clone(), &bad.snapshot()),
            Err(Error::InvalidSnapshot)
        ));
    };
    reject(&|s| s.alternate.swap(7, 15));
    reject(&|s| s.flipped = 0);
    for wrong in [7, 16, 255] {
        reject(&|s| {
            s.vehicles.insert(launched, Player(wrong));
        });
    }
}
