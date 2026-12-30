use super::refinery_test::{MINE, advance, build, completed_mine, resume};
use super::*;

const HUMAN: Player = Player(1);

fn site(w: &World, kind: Building) -> UnitId {
    w.units().find(|u| u.building() == Some(kind)).unwrap().id()
}

fn launch(w: &mut World) -> UnitId {
    let unit = site(w, Building::Base);
    w.issue(HUMAN, Command::Produce { unit }).unwrap();
    advance(w, 2);
    let unit = w
        .units()
        .filter(|u| u.is_carrier())
        .map(Unit::id)
        .max()
        .unwrap();
    w.issue(HUMAN, Command::Harvest { unit, at: MINE }).unwrap();
    unit
}

fn waiting() -> (World, UnitId) {
    let mut w = completed_mine();
    build(&mut w, Building::Refinery, Pos { x: 13, y: 12 });
    let truck = launch(&mut w);
    advance(&mut w, 159 - 4);
    assert_eq!(w.unit(truck).unwrap().pos().distance(MINE), 1);
    assert_eq!(w.ed_transfer_at(truck), None);
    (resume(&w), truck)
}

// Change only a reservation. Cargo, productivity and accounting still
// describe a reachable world, so their standalone checks cannot catch it.
#[track_caller]
fn reject(w: &World, truck: UnitId, site: UnitId, elapsed: u8) {
    let mut bad = w.clone();
    bad.ed_transfers.insert(truck, Transfer { site, elapsed });
    assert!(matches!(
        World::restore(w.land().clone(), &bad.snapshot()),
        Err(Error::InvalidSnapshot)
    ));
}

#[test]
fn restore_rejects_claims_on_empty_and_unready_mines() {
    let (mut w, truck) = waiting();
    let mine = site(&w, Building::Mine);
    assert_eq!(w.ed_mining(), Some((159, 0)));
    reject(&w, truck, mine, 0);
    advance(&mut w, 32);
    assert_eq!(w.ed_mining(), Some((191, 8)));
    reject(&resume(&w), truck, mine, 0);
    w.step().unwrap();
    assert_eq!(resume(&w).ed_transfer_at(truck), Some((mine, 0)));
}

#[test]
fn restore_checks_dock_identity_exclusivity_and_carrier_cargo() {
    let (mut w, first) = waiting();
    let second = launch(&mut w);
    advance(&mut w, 192 - 159 - 2);
    let mine = site(&w, Building::Mine);
    assert_eq!(w.unit(second).unwrap().pos().distance(MINE), 1);
    assert_eq!(w.ed_transfer_at(second), None);
    assert_eq!(resume(&w).ed_transfer_at(first), Some((mine, 0)));
    reject(&w, second, mine, 0);
    reject(&w, first, site(&w, Building::Base), 0);
    reject(&w, first, site(&w, Building::Refinery), 0);
    reject(&w, first, UnitId::new(u32::MAX).unwrap(), 0);

    advance(&mut w, 26);
    assert_eq!(resume(&w).ed_transfer_at(first), Some((mine, 26)));
    assert_eq!(w.unit(first).unwrap().cargo(), 8);
    assert_eq!(w.unit(second).unwrap().cargo(), 0);
    // Give the return stroke to the empty truck, keeping just one claim.
    w.ed_transfers.remove(&first);
    reject(&w, second, mine, 26);
}

#[test]
fn restore_checks_pickup_order_handoff_and_release_boundaries() {
    let (mut w, truck) = waiting();
    let mine = site(&w, Building::Mine);
    advance(&mut w, 192 - 159 + 25);
    assert_eq!(resume(&w).ed_transfer_at(truck), Some((mine, 25)));
    reject(&w, truck, mine, 26);
    let mut stopped = w.clone();
    stopped.issue(HUMAN, Command::Stop { unit: truck }).unwrap();
    assert_eq!(resume(&stopped).ed_transfer_at(truck), None);
    reject(&stopped, truck, mine, 25);

    w.step().unwrap();
    assert_eq!(resume(&w).ed_transfer_at(truck), Some((mine, 26)));
    reject(&w, truck, mine, 25);
    w.step().unwrap();
    assert_eq!(resume(&w).ed_mining(), Some((1, 0)));
    reject(&w, truck, mine, 26);
    advance(&mut w, 22);
    assert_eq!(resume(&w).ed_transfer_at(truck), Some((mine, 49)));
    reject(&w, truck, mine, 50);
}

#[test]
fn restore_checks_delivery_order_and_staging_age_against_handoff() {
    let (mut w, truck) = waiting();
    let refinery = site(&w, Building::Refinery);
    advance(&mut w, 192 - 159 + 50);
    for _ in 0..20 {
        w.step().unwrap();
        if w.ed_transfer_at(truck).is_some() {
            break;
        }
    }
    assert_eq!(w.ed_transfer_at(truck), Some((refinery, 0)));
    advance(&mut w, 24);
    assert_eq!(resume(&w).ed_transfer_at(truck), Some((refinery, 24)));
    reject(&w, truck, refinery, 25);
    let mut stopped = w.clone();
    stopped.issue(HUMAN, Command::Stop { unit: truck }).unwrap();
    assert_eq!(resume(&stopped).ed_transfer_at(truck), None);
    reject(&stopped, truck, refinery, 24);

    w.step().unwrap();
    assert_eq!(resume(&w).ed_transfer_at(truck), Some((refinery, 25)));
    reject(&w, truck, refinery, 24);
    w.step().unwrap();
    assert_eq!(resume(&w).ed_unloading_at(refinery), Some(1));
    // A blackout can delay staging, but it cannot start before delivery.
    reject(&w, truck, refinery, 25);
}
