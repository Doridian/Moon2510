use super::*;

const HUMAN: Player = Player(1);
const ENEMY: Player = Player(0);
pub(super) const PLANT: Pos = Pos { x: 11, y: 12 };
pub(super) const VEIN: Pos = Pos { x: 13, y: 9 };
pub(super) const MINE: Pos = Pos { x: 13, y: 11 };
const REFINERY: Pos = Pos { x: 13, y: 12 };

pub(super) fn resume(w: &World) -> World {
    let bytes = w.snapshot();
    let restored = World::restore(w.land().clone(), &bytes).unwrap();
    assert_eq!(restored.snapshot(), bytes);
    restored
}

pub(super) fn advance(w: &mut World, ticks: u32) {
    for _ in 0..ticks {
        w.step().unwrap();
    }
}

fn site(w: &World, kind: Building) -> UnitId {
    w.units().find(|u| u.building() == Some(kind)).unwrap().id()
}

pub(super) fn build(w: &mut World, building: Building, at: Pos) {
    let unit = w.constructor_id.unwrap();
    w.issue(HUMAN, Command::Construct { unit, building, at })
        .unwrap();
    advance(w, 2);
    assert!(w.powered(site(w, building)));
}

// A single eleven-unit vein gives the same carrier a full load and then
// a three-unit load. Start on the frame the mine is completed.
pub(super) fn completed_mine() -> World {
    mine_on(Land::flat(32, 32).unwrap().with_deposit(VEIN.x, VEIN.y, 11))
}

pub(super) fn mine_on(land: Land) -> World {
    let mut w = World::new(land, 12);
    let recipe = crate::world::tests::builder_recipe();
    let mut gunner = recipe.vehicle.combat;
    gunner.sight = 6;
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
    assert_eq!(w.ed_mining(), Some((0, 0)));
    w
}

fn launch(w: &mut World) -> UnitId {
    let base = site(w, Building::Base);
    w.issue(HUMAN, Command::Produce { unit: base }).unwrap();
    advance(w, 2);
    w.units()
        .filter(|u| u.is_carrier())
        .map(Unit::id)
        .max()
        .unwrap()
}

pub(super) fn destroy(w: &mut World, kind: Building) {
    let unit = w.units().find(|u| u.player == ENEMY).unwrap().id();
    let target = site(w, kind);
    w.issue(ENEMY, Command::Attack { unit, target }).unwrap();
    w.step().unwrap();
    assert!(w.unit(target).is_none());
}

#[test]
fn mine_works_without_refinery_or_carrier_and_holds_one_load() {
    let mut w = completed_mine();
    advance(&mut w, 159);
    assert_eq!(w.ed_mining(), Some((159, 0)));
    assert_eq!(w.resources(VEIN), 11);
    let mut w = resume(&w);
    w.step().unwrap();
    assert_eq!(w.ed_mining(), Some((160, 8)));
    assert_eq!(w.resources(VEIN), 3);
    let mut w = resume(&w);
    advance(&mut w, 31);
    assert_eq!(w.ed_mining(), Some((191, 8)));
    w.step().unwrap();
    assert_eq!(w.ed_mining(), Some((192, 8)));
    advance(&mut w, 192);
    assert_eq!(w.resources(VEIN), 3);
    assert_eq!(resume(&w).ed_mining(), Some((192, 8)));
}

#[test]
fn only_one_waiting_carrier_picks_up_on_the_ready_tick() {
    let mut w = completed_mine();
    build(&mut w, Building::Refinery, REFINERY);
    let first = launch(&mut w);
    let second = launch(&mut w);
    for unit in [first, second] {
        w.issue(HUMAN, Command::Harvest { unit, at: MINE }).unwrap();
    }
    advance(&mut w, 191 - 6);
    for id in [first, second] {
        let truck = w.unit(id).unwrap();
        assert_eq!(truck.pos().distance(MINE), 1);
        assert_eq!(truck.cargo(), 0);
    }
    let mut w = resume(&w);
    w.step().unwrap();
    assert_eq!(w.unit(first).unwrap().cargo(), 8);
    assert_eq!(w.unit(second).unwrap().cargo(), 0);
    assert_eq!(w.ed_mining(), Some((0, 0)));
    w.step().unwrap();
    assert_eq!(w.ed_mining(), Some((1, 0)));
}

#[test]
fn destroyed_mine_loses_stored_ore_and_replacement_extracts_only_the_remainder() {
    let mut w = completed_mine();
    advance(&mut w, 160);
    destroy(&mut w, Building::Mine);
    assert_eq!(w.ed_mining(), None);
    assert_eq!(w.resources(VEIN), 3);
    let mut w = resume(&w);
    build(&mut w, Building::Mine, MINE);
    assert_eq!(w.ed_mining(), Some((0, 0)));
    advance(&mut w, 192);
    assert_eq!(w.resources(VEIN), 0);
    assert_eq!(resume(&w).ed_mining(), Some((192, 3)));
}

// Stop on unload. Moving between the docks takes at least one tick.
fn unload(w: &mut World, unit: UnitId, load: u8) {
    assert_eq!(w.unit(unit).unwrap().cargo(), load);
    let credits = w.credits(HUMAN);
    let income = w.income(HUMAN);
    for _ in 0..20 {
        w.step().unwrap();
        if w.unit(unit).unwrap().cargo() == 0 {
            assert_eq!(w.ed_refining(), Some((1, 0)));
            assert_eq!(w.income(HUMAN), income);
            assert_eq!(w.credits(HUMAN), credits);
            return;
        }
    }
    panic!("carrier did not unload");
}

fn first_delivery() -> (World, UnitId) {
    let mut w = completed_mine();
    build(&mut w, Building::Refinery, REFINERY);
    let unit = launch(&mut w);
    w.issue(HUMAN, Command::Harvest { unit, at: MINE }).unwrap();
    advance(&mut w, 192 - 4);
    assert_eq!(w.income(HUMAN), 0);
    unload(&mut w, unit, 8);
    (w, unit)
}

fn sell(w: &mut World) {
    let credits = w.credits(HUMAN);
    let income = w.income(HUMAN);
    let mut restored = resume(w);
    for tick in 1u8..=51 {
        w.step().unwrap();
        restored.step().unwrap();
        assert_eq!(w.snapshot(), restored.snapshot());
        let paid = 5 * u32::from(tick.min(50));
        assert_eq!(w.income(HUMAN), income + paid);
        assert_eq!(w.credits(HUMAN), credits + paid);
        assert_eq!(w.ed_refining(), (tick <= 50).then_some((1, tick)));
        if matches!(tick, 25 | 50) {
            restored = resume(w);
        }
    }
}

#[test]
fn full_and_partial_loads_each_pay_fifty_installments_then_close() {
    let (mut w, carrier) = first_delivery();
    sell(&mut w);
    let (progress, stored) = w.ed_mining().unwrap();
    assert_eq!(stored, 0);
    advance(&mut w, 160 - u32::from(progress));
    assert_eq!(w.ed_mining(), Some((160, 3)));
    assert_eq!(w.mine_deposit(MINE), None);
    let spare = w.spare_power(HUMAN).unwrap();
    let demand = w.plan(Building::Mine).unwrap().demand;
    let mut w = resume(&w);
    advance(&mut w, 32);
    assert_eq!(w.spare_power(HUMAN), Some(spare + demand));
    assert_eq!(w.ed_mining(), Some((0, 0)));
    let mut w = resume(&w);
    unload(&mut w, carrier, 3);
    sell(&mut w);
    assert_eq!(w.income(HUMAN), 500);
    assert_eq!(w.unit(carrier).unwrap().command(), None);
}

#[test]
fn unpowered_mine_releases_ready_final_load_even_after_vein_is_empty() {
    let (mut w, unit) = first_delivery();
    w.issue(HUMAN, Command::Stop { unit }).unwrap();
    advance(&mut w, 192);
    assert_eq!(w.ed_mining(), Some((192, 3)));
    assert_eq!(w.mine_deposit(MINE), None);
    let harvest = Command::Harvest { unit, at: MINE };
    assert!(crate::skirmish::bot(&w, HUMAN).contains(&harvest));
    destroy(&mut w, Building::PowerPlant);
    assert!(!w.powered(site(&w, Building::Mine)));
    w.issue(HUMAN, harvest).unwrap();
    let mut w = resume(&w);
    advance(&mut w, 20);
    assert_eq!(w.ed_mining(), Some((0, 0)));
    assert_eq!(w.unit(unit).unwrap().cargo(), 3);
    assert_eq!(w.ed_refining(), None);
    assert_eq!(w.income(HUMAN), 250);
    build(&mut w, Building::PowerPlant, PLANT);
    unload(&mut w, unit, 3);
    sell(&mut w);
    assert_eq!(w.income(HUMAN), 500);
}

#[test]
fn restore_rejects_extra_load_and_unearned_installment() {
    let (mut w, _) = first_delivery();
    let mut extra = w.clone();
    extra.ed_sales.values_mut().next().unwrap().unload();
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
        w.sell_ed_ore(&w.powered_economy_sites(HUMAN));
    }
    assert_eq!(w.ed_refining(), Some((1, 10)));
    assert_eq!(w.income(HUMAN), 50);
    assert_eq!(w.credits(HUMAN), credits + 50);
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
}

fn destroy_during_sale(kind: Building) -> World {
    let (mut w, _) = first_delivery();
    advance(&mut w, 10);
    assert_eq!(w.ed_refining(), Some((1, 10)));
    let credits = w.credits(HUMAN);
    let mining = w.ed_mining();
    destroy(&mut w, kind);
    if kind == Building::PowerPlant {
        assert_eq!(w.ed_mining(), mining);
    }
    assert_eq!(w.income(HUMAN), 50);
    assert_eq!(w.credits(HUMAN), credits);
    resume(&w)
}

#[test]
fn blackout_freezes_mining_and_sale_until_the_rebuilt_plant_supplies_power() {
    let mut w = destroy_during_sale(Building::PowerPlant);
    assert!(!w.powered(site(&w, Building::Refinery)));
    let mining = w.ed_mining();
    advance(&mut w, 60);
    assert_eq!(w.ed_mining(), mining);
    assert_eq!(w.ed_refining(), Some((1, 10)));
    assert_eq!(w.income(HUMAN), 50);
    build(&mut w, Building::PowerPlant, PLANT);
    assert_eq!(w.ed_refining(), Some((1, 10)));
    w.step().unwrap();
    assert_eq!(w.ed_refining(), Some((1, 11)));
    assert_eq!(w.income(HUMAN), 55);
    assert_eq!(w.ed_mining(), mining.map(|(n, ore)| (n + 1, ore)));
    advance(&mut w, 40);
    assert_eq!(w.ed_refining(), None);
    assert_eq!(w.income(HUMAN), 250);
}

#[test]
fn destroyed_refinery_keeps_earned_credits_and_abandons_unpaid_ore() {
    let mut w = destroy_during_sale(Building::Refinery);
    assert_eq!(w.ed_refining(), None);
    build(&mut w, Building::Refinery, REFINERY);
    let mut w = resume(&w);
    let credits = w.credits(HUMAN);
    advance(&mut w, 102);
    assert_eq!(w.ed_refining(), None);
    assert_eq!(w.income(HUMAN), 50);
    assert_eq!(w.credits(HUMAN), credits);
}
