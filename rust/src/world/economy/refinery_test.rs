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

fn competing_pickups() -> (World, UnitId, UnitId) {
    let mut w = completed_mine();
    build(&mut w, Building::Refinery, REFINERY);
    let first = launch(&mut w);
    let second = launch(&mut w);
    for unit in [second, first] {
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
    let mine = site(&w, Building::Mine);
    assert_eq!(w.ed_transfer_at(first), Some((mine, 0)));
    assert_eq!(w.ed_transfer_at(second), None);
    (w, first, second)
}

fn pickup(w: &mut World, unit: UnitId, load: u8) {
    let mine = site(w, Building::Mine);
    assert_eq!(w.ed_transfer_at(unit), Some((mine, 0)));
    advance(w, u32::from(World::ED_PICKUP_TICK - 1));
    assert_eq!(w.ed_transfer_at(unit), Some((mine, 25)));
    assert_eq!(w.unit(unit).unwrap().cargo(), 0);
    assert_eq!(w.ed_mining(), Some((192, load)));
    *w = resume(w);
    w.step().unwrap();
    assert_eq!(w.ed_transfer_at(unit), Some((mine, 26)));
    assert_eq!(w.unit(unit).unwrap().cargo(), load);
    assert_eq!(w.ed_mining(), Some((0, 0)));
}

#[test]
fn only_first_waiting_carrier_reserves_the_ready_load() {
    let (mut w, first, second) = competing_pickups();
    pickup(&mut w, first, 8);
    assert_eq!(w.ed_transfer_at(second), None);
    assert_eq!(w.unit(second).unwrap().cargo(), 0);
    w.step().unwrap();
    assert_eq!(w.ed_mining(), Some((1, 0)));
}

#[test]
fn stop_before_pickup_releases_the_ore_to_another_carrier() {
    let (mut w, first, second) = competing_pickups();
    advance(&mut w, 25);
    w.issue(HUMAN, Command::Stop { unit: first }).unwrap();
    assert_eq!(w.ed_transfer_at(first), None);
    let mut w = resume(&w);
    w.step().unwrap();
    pickup(&mut w, second, 8);
    assert_eq!(w.unit(first).unwrap().cargo(), 0);
}

#[test]
fn carrier_death_before_pickup_preserves_the_mine_load() {
    let (mut w, first, second) = competing_pickups();
    advance(&mut w, 25);
    w.units.get_mut(&first).unwrap().hp = 0;
    w.step().unwrap();
    assert!(w.unit(first).is_none());
    assert_eq!(w.ed_transfer_at(first), None);
    let mut w = resume(&w);
    pickup(&mut w, second, 8);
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

// Start on pickup and stop at the refinery handoff.
fn unload(w: &mut World, unit: UnitId, load: u8) {
    let credits = w.credits(HUMAN);
    let income = w.income(HUMAN);
    let id = site(w, Building::Refinery);
    let pos = w.unit(unit).unwrap().pos();
    advance(
        w,
        u32::from(World::ED_TRANSFER_TICKS - World::ED_PICKUP_TICK),
    );
    assert_eq!(w.ed_transfer_at(unit), None);
    assert_eq!(w.unit(unit).unwrap().pos(), pos);
    for _ in 0..20 {
        w.step().unwrap();
        if w.ed_transfer_at(unit).is_some() {
            break;
        }
    }
    assert_eq!(w.ed_transfer_at(unit), Some((id, 0)));
    advance(w, u32::from(World::ED_DELIVERY_TICK - 1));
    assert_eq!(w.ed_transfer_at(unit), Some((id, 24)));
    assert_eq!(w.unit(unit).unwrap().cargo(), load);
    assert_eq!(w.ed_unloading_at(id), None);
    *w = resume(w);
    w.step().unwrap();
    assert_eq!(w.ed_transfer_at(unit), Some((id, 25)));
    assert_eq!(w.unit(unit).unwrap().cargo(), 0);
    assert_eq!(w.ed_unloading_at(id), Some(0));
    assert_eq!(w.ed_refining(), None);
    assert_eq!(w.income(HUMAN), income);
    assert_eq!(w.credits(HUMAN), credits);
}

fn first_delivery() -> (World, UnitId) {
    let mut w = completed_mine();
    build(&mut w, Building::Refinery, REFINERY);
    let unit = launch(&mut w);
    w.issue(HUMAN, Command::Harvest { unit, at: MINE }).unwrap();
    advance(&mut w, 192 - 4);
    assert_eq!(w.income(HUMAN), 0);
    pickup(&mut w, unit, 8);
    unload(&mut w, unit, 8);
    (w, unit)
}

fn stage(w: &mut World) {
    let id = site(w, Building::Refinery);
    let credits = w.credits(HUMAN);
    let income = w.income(HUMAN);
    let mut restored = resume(w);
    for tick in 1..=World::ED_UNLOAD_TICKS {
        w.step().unwrap();
        restored.step().unwrap();
        assert_eq!(w.snapshot(), restored.snapshot());
        assert_eq!(w.credits(HUMAN), credits);
        assert_eq!(w.income(HUMAN), income);
        if tick < World::ED_UNLOAD_TICKS {
            assert_eq!(w.ed_unloading_at(id), Some(tick));
            assert_eq!(w.ed_refining_at(id), None);
        } else {
            assert_eq!(w.ed_unloading_at(id), None);
            assert_eq!(w.ed_refining_at(id), Some((1, 0)));
        }
        if tick == 31 {
            restored = resume(w);
        }
    }
}

fn first_sale() -> (World, UnitId) {
    let (mut w, unit) = first_delivery();
    stage(&mut w);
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
    let (mut w, carrier) = first_sale();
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
    assert_eq!(w.spare_power(HUMAN), Some(spare));
    pickup(&mut w, carrier, 3);
    assert_eq!(w.spare_power(HUMAN), Some(spare + demand));
    assert_eq!(w.ed_mining(), Some((0, 0)));
    let mut w = resume(&w);
    unload(&mut w, carrier, 3);
    stage(&mut w);
    sell(&mut w);
    assert_eq!(w.income(HUMAN), 500);
    assert_eq!(w.unit(carrier).unwrap().command(), None);
}

#[test]
fn unpowered_mine_releases_ready_final_load_even_after_vein_is_empty() {
    let (mut w, unit) = first_sale();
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
    advance(&mut w, 120);
    assert_eq!(w.ed_mining(), Some((0, 0)));
    // An idle dock can accept the cargo in a blackout, but no staging
    // time elapses until the replacement power plant starts working.
    let id = site(&w, Building::Refinery);
    assert_eq!(w.unit(unit).unwrap().cargo(), 0);
    assert_eq!(w.ed_unloading_at(id), Some(0));
    assert_eq!(w.ed_refining(), None);
    assert_eq!(w.income(HUMAN), 250);
    let mut w = resume(&w);
    build(&mut w, Building::PowerPlant, PLANT);
    assert_eq!(w.ed_unloading_at(id), Some(0));
    stage(&mut w);
    sell(&mut w);
    assert_eq!(w.income(HUMAN), 500);
}

#[test]
fn restore_rejects_extra_load_and_unearned_installment() {
    let (mut w, _) = first_sale();
    let mut extra = w.clone();
    assert!(extra.ed_sales.values_mut().next().unwrap().unload());
    assert!(World::restore(w.land().clone(), &extra.snapshot()).is_err());

    // Keep the spending ledger balanced, but claim an early installment.
    w.credits[1] += 5;
    w.income[1] += 5;
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
}

#[test]
fn restore_rejects_installments_that_would_predate_construction() {
    let (mut w, _) = first_sale();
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
    let (mut w, _) = first_sale();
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

#[test]
fn restore_rejects_invalid_and_premature_unloading_progress() {
    let (w, _) = first_delivery();
    for elapsed in [20, World::ED_UNLOAD_TICKS] {
        let mut early = w.clone();
        early.ed_sales.values_mut().next().unwrap().unloading = Some(elapsed);
        assert!(World::restore(w.land().clone(), &early.snapshot()).is_err());
    }
    let mut early = w.clone();
    let dock = early.ed_sales.values_mut().next().unwrap();
    dock.unloading = None;
    dock.queued = 1;
    assert!(World::restore(w.land().clone(), &early.snapshot()).is_err());
}

#[test]
fn blackout_on_last_staging_tick_preserves_unpaid_cargo() {
    let (mut w, _) = first_delivery();
    let id = site(&w, Building::Refinery);
    advance(&mut w, 31);
    destroy(&mut w, Building::PowerPlant);
    advance(&mut w, 60);
    let mut w = resume(&w);
    assert_eq!(w.ed_unloading_at(id), Some(31));
    assert_eq!(w.ed_refining_at(id), None);
    build(&mut w, Building::PowerPlant, PLANT);
    w.step().unwrap();
    assert_eq!(w.ed_unloading_at(id), None);
    assert_eq!(w.ed_refining_at(id), Some((1, 0)));
    assert_eq!(w.income(HUMAN), 0);
    sell(&mut w);
}

// Hold both carriers between the mine and refinery until both have cargo.
// Issue their orders in reverse ID order so dock priority is observable.
fn competing_carriers() -> (World, UnitId, UnitId) {
    let mut w = completed_mine();
    build(&mut w, Building::Refinery, REFINERY);
    let units = [11, 12].map(|y| {
        let unit = launch(&mut w);
        let to = Pos { x: 14, y };
        w.issue(HUMAN, Command::Move { unit, to }).unwrap();
        advance(&mut w, 20);
        assert_eq!(w.unit(unit).unwrap().pos(), to);
        unit
    });
    for (unit, cargo) in units.into_iter().zip([8, 3]) {
        let ticks = World::ED_MINE_TICKS - w.ed_mining().unwrap().0;
        w.issue(HUMAN, Command::Harvest { unit, at: MINE }).unwrap();
        advance(&mut w, u32::from(ticks));
        pickup(&mut w, unit, cargo);
        w.issue(HUMAN, Command::Stop { unit }).unwrap();
        assert_eq!(w.ed_transfer_at(unit), Some((site(&w, Building::Mine), 26)));
        advance(&mut w, 24);
        assert_eq!(w.ed_transfer_at(unit), None);
    }
    for unit in units.into_iter().rev() {
        w.issue(HUMAN, Command::Harvest { unit, at: MINE }).unwrap();
    }
    let mut w = resume(&w);
    w.step().unwrap();
    let [first, second] = units;
    let id = site(&w, Building::Refinery);
    assert_eq!(w.ed_transfer_at(first), Some((id, 0)));
    assert_eq!(w.ed_transfer_at(second), None);
    assert_eq!(w.unit(first).unwrap().cargo(), 8);
    assert_eq!(w.unit(second).unwrap().cargo(), 3);
    (w, first, second)
}

#[test]
fn waiting_carrier_starts_after_both_retraction_and_staging() {
    let (mut w, first, second) = competing_carriers();
    let id = site(&w, Building::Refinery);
    advance(&mut w, 25);
    assert_eq!(w.unit(first).unwrap().cargo(), 0);
    assert_eq!(w.ed_unloading_at(id), Some(0));
    assert_eq!(w.ed_transfer_at(second), None);
    let mut w = resume(&w);
    advance(&mut w, 25);
    assert_eq!(w.ed_transfer_at(first), None);
    assert_eq!(w.ed_transfer_at(second), None);
    advance(&mut w, 6);
    assert_eq!(w.ed_unloading_at(id), Some(31));
    assert_eq!(w.ed_transfer_at(second), None);
    let mut w = resume(&w);
    w.step().unwrap();
    assert_eq!(w.ed_transfer_at(second), Some((id, 0)));
    assert_eq!(w.ed_unloading_at(id), None);
    assert_eq!(w.ed_refining_at(id), Some((1, 0)));
    assert_eq!(w.income(HUMAN), 0);
    let mut w = resume(&w);
    advance(&mut w, 25);
    assert_eq!(w.unit(second).unwrap().cargo(), 0);
    assert_eq!(w.ed_unloading_at(id), Some(0));
    assert_eq!(w.ed_refining_at(id), Some((1, 25)));
    assert_eq!(w.income(HUMAN), 125);
    advance(&mut w, 26);
    assert_eq!(w.ed_refining_at(id), None);
    assert_eq!(w.ed_unloading_at(id), Some(26));
    assert_eq!(w.income(HUMAN), 250);
    let mut w = resume(&w);
    advance(&mut w, 6);
    assert_eq!(w.ed_refining_at(id), Some((1, 0)));
    sell(&mut w);
    assert_eq!(w.income(HUMAN), 500);
}

#[test]
fn redirect_before_delivery_keeps_the_load_and_frees_the_slot() {
    let (mut w, first, second) = competing_carriers();
    advance(&mut w, 24);
    let to = Pos { x: 20, y: 11 };
    w.issue(HUMAN, Command::Move { unit: first, to }).unwrap();
    assert_eq!(w.ed_transfer_at(first), None);
    let mut w = resume(&w);
    w.step().unwrap();
    let id = site(&w, Building::Refinery);
    assert_eq!(w.unit(first).unwrap().cargo(), 8);
    assert_eq!(w.ed_unloading_at(id), None);
    assert_eq!(w.ed_transfer_at(second), Some((id, 0)));
}

#[test]
fn redirect_after_delivery_waits_for_retraction_without_repeating_the_handoff() {
    let (mut w, unit) = first_delivery();
    let pos = w.unit(unit).unwrap().pos();
    let to = Pos { x: 20, y: 11 };
    w.issue(HUMAN, Command::Move { unit, to }).unwrap();
    let mut w = resume(&w);
    advance(&mut w, 24);
    let id = site(&w, Building::Refinery);
    assert_eq!(w.ed_transfer_at(unit), Some((id, 49)));
    assert_eq!(w.ed_unloading_at(id), Some(24));
    let mut w = resume(&w);
    w.step().unwrap();
    assert_eq!(w.ed_transfer_at(unit), None);
    assert_eq!(w.unit(unit).unwrap().pos(), pos);
    w.step().unwrap();
    assert_ne!(w.unit(unit).unwrap().pos(), pos);
    advance(&mut w, 6);
    assert_eq!(w.ed_refining(), Some((1, 0)));
    sell(&mut w);
    assert_eq!(w.income(HUMAN), 250);
}

#[test]
fn site_loss_before_delivery_cancels_transfer_without_removing_cargo() {
    let (mut w, first, second) = competing_carriers();
    advance(&mut w, 24);
    destroy(&mut w, Building::Refinery);
    let w = resume(&w);
    assert_eq!(w.ed_transfer_at(first), None);
    assert_eq!(w.ed_transfer_at(second), None);
    assert_eq!(w.unit(first).unwrap().cargo(), 8);
    assert_eq!(w.unit(second).unwrap().cargo(), 3);
}

#[test]
fn loss_discards_both_the_staged_load_and_the_one_being_sold() {
    let (mut w, _, second) = competing_carriers();
    let id = site(&w, Building::Refinery);
    advance(&mut w, 92);
    assert_eq!(w.ed_transfer_at(second), Some((id, 35)));
    assert_eq!(w.ed_unloading_at(id), Some(10));
    assert_eq!(w.ed_refining_at(id), Some((1, 35)));
    let mut w = resume(&w);
    destroy(&mut w, Building::Refinery);
    assert_eq!(w.ed_transfer_at(second), None);
    assert_eq!(w.ed_unloading_at(id), None);
    assert_eq!(w.ed_refining_at(id), None);
    assert_eq!(w.income(HUMAN), 175);
    let mut w = resume(&w);
    build(&mut w, Building::Refinery, REFINERY);
    advance(&mut w, 150);
    assert_eq!(resume(&w).income(HUMAN), 175);
}
