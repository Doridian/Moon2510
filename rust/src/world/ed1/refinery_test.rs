use super::*;

const HUMAN: Player = Player(1);
const ENEMY: Player = Player(0);
const PLANT: Pos = Pos { x: 11, y: 12 };
const MINE: Pos = Pos { x: 13, y: 11 };
const REFINERY: Pos = Pos { x: 13, y: 12 };

fn resume(w: &World) -> World {
    let bytes = w.snapshot();
    let restored = World::restore(w.land().clone(), &bytes).unwrap();
    assert_eq!(restored.snapshot(), bytes);
    restored
}

fn advance(w: &mut World, ticks: u32) {
    for _ in 0..ticks {
        w.step().unwrap();
    }
}

fn site(w: &World, kind: Building) -> UnitId {
    w.units().find(|u| u.building() == Some(kind)).unwrap().id()
}

fn build(w: &mut World, building: Building, at: Pos) {
    let unit = w.constructor_id.unwrap();
    w.issue(HUMAN, Command::Construct { unit, building, at })
        .unwrap();
    advance(w, 2);
    assert!(w.powered(site(w, building)));
}

// A single eleven-unit vein gives the same carrier a full load and then
// a three-unit load. Stop exactly on the first unload.
fn first_delivery() -> (World, UnitId) {
    let land = Land::flat(32, 32).unwrap().with_deposit(13, 9, 11);
    let mut w = World::new(land, 12);
    let recipe = crate::world::tests::builder_recipe();
    let mut gunner = recipe.vehicle.combat;
    gunner.weapon.as_mut().unwrap().damage = 1000;
    w.spawn_profile(ENEMY, Pos { x: 12, y: 14 }, gunner, 100)
        .unwrap();
    w.spawn_profile(HUMAN, Pos { x: 1, y: 1 }, gunner, 100)
        .unwrap();
    w.set_ed1(recipe, [gunner, gunner, Combat::STOCK]).unwrap();
    w.step().unwrap();
    w.deploy_constructor(Pos { x: 12, y: 12 });
    build(&mut w, Building::PowerPlant, PLANT);
    build(&mut w, Building::Base, Pos { x: 12, y: 11 });
    build(&mut w, Building::Mine, MINE);
    build(&mut w, Building::Refinery, REFINERY);
    let base = site(&w, Building::Base);
    w.issue(HUMAN, Command::Produce { unit: base }).unwrap();
    advance(&mut w, 2);
    let unit = w.units().find(|u| u.is_carrier()).unwrap().id();
    w.issue(HUMAN, Command::Harvest { unit, at: MINE }).unwrap();
    let credits = w.credits(HUMAN);
    for _ in 0..20 {
        let before = w.unit(unit).unwrap().cargo();
        w.step().unwrap();
        if before != 0 && w.unit(unit).unwrap().cargo() == 0 {
            assert_eq!(before, 8);
            assert_eq!(w.ed1_refining(), Some((1, 0)));
            assert_eq!(w.income(HUMAN), 0);
            assert_eq!(w.credits(HUMAN), credits);
            return (w, unit);
        }
    }
    panic!("carrier did not unload");
}

#[test]
fn consecutive_full_and_partial_loads_each_pay_fifty_installments_then_close() {
    let (mut w, carrier) = first_delivery();
    let credits = w.credits(HUMAN);
    let mut restored = resume(&w);
    let mut partial = false;
    for tick in 1u32..=103 {
        w.step().unwrap();
        restored.step().unwrap();
        assert_eq!(w.snapshot(), restored.snapshot());
        let cargo = w.unit(carrier).unwrap().cargo();
        if cargo != 0 {
            assert_eq!(cargo, 3);
            if !partial {
                restored = resume(&w);
            }
            partial = true;
        }
        let income = 5 * (tick.min(50) + tick.saturating_sub(51).min(50));
        assert_eq!(w.income(HUMAN), income);
        assert_eq!(w.credits(HUMAN), credits + income);
        match tick {
            1..=50 => {
                let loads = if partial && cargo == 0 { 2 } else { 1 };
                assert_eq!(w.ed1_refining(), Some((loads, tick as u8)));
            }
            51..=101 => assert_eq!(w.ed1_refining(), Some((1, (tick - 51) as u8))),
            _ => assert_eq!(w.ed1_refining(), None),
        }
        if matches!(tick, 25 | 50 | 51 | 101 | 102) {
            restored = resume(&w);
        }
    }
    assert!(partial);
    assert_eq!(w.mine_deposit(MINE), None);
}

#[test]
fn restore_rejects_extra_load_and_unearned_installment() {
    let (mut w, _) = first_delivery();
    let mut extra = w.clone();
    extra.ed1_sales.unload();
    assert!(World::restore(w.land().clone(), &extra.snapshot()).is_err());

    // Keep the spending ledger balanced, but claim a payment on unload.
    w.credits[1] += 5;
    w.income[1] += 5;
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
}

#[test]
fn restore_rejects_installments_that_would_predate_construction() {
    let (mut w, _) = first_delivery();
    let credits = w.credits(HUMAN);
    // Advance the sale and both balances without advancing the world.
    for _ in 0..10 {
        w.sell_ed1_ore();
    }
    assert_eq!(w.ed1_refining(), Some((1, 10)));
    assert_eq!(w.income(HUMAN), 50);
    assert_eq!(w.credits(HUMAN), credits + 50);
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
}

fn destroy_during_sale(kind: Building) -> World {
    let (mut w, _) = first_delivery();
    advance(&mut w, 10);
    assert_eq!(w.ed1_refining(), Some((2, 10)));
    let unit = w.units().find(|u| u.player == ENEMY).unwrap().id();
    let target = site(&w, kind);
    w.issue(ENEMY, Command::Attack { unit, target }).unwrap();
    let credits = w.credits(HUMAN);
    w.step().unwrap();
    assert!(w.unit(target).is_none());
    assert_eq!(w.income(HUMAN), 50);
    assert_eq!(w.credits(HUMAN), credits);
    resume(&w)
}

#[test]
fn blackout_freezes_both_loads_until_the_rebuilt_plant_supplies_power() {
    let mut w = destroy_during_sale(Building::PowerPlant);
    assert!(!w.powered(site(&w, Building::Refinery)));
    advance(&mut w, 60);
    assert_eq!(w.ed1_refining(), Some((2, 10)));
    assert_eq!(w.income(HUMAN), 50);
    build(&mut w, Building::PowerPlant, PLANT);
    assert_eq!(w.ed1_refining(), Some((2, 10)));
    w.step().unwrap();
    assert_eq!(w.ed1_refining(), Some((2, 11)));
    assert_eq!(w.income(HUMAN), 55);
    advance(&mut w, 91);
    assert_eq!(w.ed1_refining(), None);
    assert_eq!(w.income(HUMAN), 500);
}

#[test]
fn destroyed_refinery_keeps_earned_credits_and_abandons_both_loads() {
    let mut w = destroy_during_sale(Building::Refinery);
    assert_eq!(w.ed1_refining(), None);
    build(&mut w, Building::Refinery, REFINERY);
    let mut w = resume(&w);
    let credits = w.credits(HUMAN);
    advance(&mut w, 102);
    assert_eq!(w.ed1_refining(), None);
    assert_eq!(w.income(HUMAN), 50);
    assert_eq!(w.credits(HUMAN), credits);
}
