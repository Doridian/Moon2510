use super::*;

fn waiting() -> (World, UnitId, UnitId) {
    let mut w = ed7::tests::start().world().clone();
    while w.tick() < 1200 {
        w.advance_clock().unwrap();
    }
    // The depot at (1,6) is surrounded. Exchange a tank with the
    // hauler diagonally across from it, out of reach of both couriers.
    let depot = w.supply_depots()[0];
    let tank = UnitId::new(87).unwrap();
    let at = Pos { x: 2, y: 7 };
    let hauler = w.unit_at(at).unwrap().id;
    let old = w.units[&tank].pos;
    w.units.get_mut(&hauler).unwrap().pos = old;
    w.units.get_mut(&tank).unwrap().pos = at;
    w.refresh_vision();
    w.supply.as_mut().unwrap().spent.insert(tank, [100, 2]);
    assert!(w.powered(depot));
    w.deliver_ammo();
    assert_eq!(w.depot_wait(tank), Some(21));
    (w, tank, depot)
}

fn advance(w: &mut World, count: u8) {
    for _ in 0..count {
        w.advance_clock().unwrap();
        w.deliver_ammo();
    }
}

#[test]
fn powered_depot_refills_both_mounts_after_21_ticks_across_restore() {
    let (mut w, tank, _) = waiting();
    advance(&mut w, 11);
    let mut resumed = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    for game in [&mut w, &mut resumed] {
        assert_eq!(game.depot_wait(tank), Some(10));
        advance(game, 9);
        assert_eq!(game.depot_wait(tank), Some(1));
        assert_eq!(game.supply_stock(tank), Some([100, 2]));
        advance(game, 1);
        assert_eq!(game.depot_wait(tank), None);
        assert_eq!(game.supply_stock(tank), Some([0, 0]));
    }
    assert!(w.snapshot() == resumed.snapshot());
}

#[test]
fn unpowered_depot_retries_a_full_wait_instead_of_refilling() {
    let (mut w, tank, depot) = waiting();
    advance(&mut w, 20);
    w.units.retain(|_, u| !u.is_power_plant());
    w.refresh_vision();
    assert!(!w.powered(depot));
    advance(&mut w, 1);
    assert_eq!(w.depot_wait(tank), Some(21));
    let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    advance(&mut w, 21);
    assert_eq!(w.supply_stock(tank), Some([100, 2]));
    assert_eq!(w.depot_wait(tank), Some(21));
}

#[test]
fn departure_and_depot_loss_cancel_service() {
    let (mut w, tank, depot) = waiting();
    advance(&mut w, 20);
    w.units.get_mut(&tank).unwrap().pos.y = 8;
    advance(&mut w, 1);
    assert_eq!(w.depot_wait(tank), None);
    w.units.get_mut(&tank).unwrap().pos.y = 7;
    advance(&mut w, 1);
    assert_eq!(w.depot_wait(tank), Some(21));
    w.units.remove(&depot);
    w.supply.as_mut().unwrap().remove(depot);
    w.refresh_vision();
    assert_eq!(w.depot_wait(tank), None);
    let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    advance(&mut w, 21);
    assert_eq!(w.supply_stock(tank), Some([100, 2]));
    assert_eq!(w.depot_wait(tank), None);
}

#[test]
fn offline_depot_cannot_top_up_a_courier_but_delivery_cancels_service() {
    let (mut w, tank, depot) = waiting();
    let plane = UnitId::new(82).unwrap();
    // Park beside the tank, in range of the same depot.
    let at = Pos { x: 0, y: 7 };
    w.units.get_mut(&plane).unwrap().pos = at;
    w.supply.as_mut().unwrap().cargo[0] = 200;
    w.units.retain(|_, u| !u.is_power_plant());
    w.refresh_vision();
    assert!(!w.powered(depot));
    advance(&mut w, 1);
    assert_eq!(w.supply_stock(tank), Some([0, 2]));
    assert_eq!(w.supply_payload(plane), Some(100));
    assert_eq!(w.depot_wait(tank), Some(20));
    advance(&mut w, 1);
    let w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    assert_eq!(w.supply_stock(tank), Some([0, 0]));
    assert_eq!(w.supply_payload(plane), Some(98));
    assert_eq!(w.depot_wait(tank), None);
}

#[test]
fn pending_refill_requires_a_real_debt_and_a_nearby_depot() {
    let (mut w, tank, _) = waiting();
    let reject = |changed: &World| {
        assert!(World::restore(changed.land().clone(), &changed.snapshot()).is_err())
    };
    let mut foreign = w.clone();
    foreign
        .supply
        .as_mut()
        .unwrap()
        .waiting
        .get_mut(&tank)
        .unwrap()
        .depot = UnitId::new(66).unwrap();
    reject(&foreign);
    let mut full = w.clone();
    full.supply.as_mut().unwrap().spent.remove(&tank);
    reject(&full);
    let to = Pos { x: 2, y: 8 };
    w.issue(HUMAN, Command::Move { unit: tank, to }).unwrap();
    assert_eq!(w.depot_wait(tank), None);
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_ok());
}
