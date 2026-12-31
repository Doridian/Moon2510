use super::*;

#[test]
fn takeover_refunds_a_courier_without_a_depot_when_the_last_tank_runs_dry() {
    let (mut w, first, second) = opening(false);
    assert!(!w.units().any(Unit::is_supply_center));
    let ground = w
        .placed_products
        .as_mut()
        .unwrap()
        .by_slot
        .get_mut(&LC.0)
        .unwrap();
    ground.capacity = Some(100);
    ground.dual = true;
    ground.product.combat.weapon = Some(Weapon {
        effect: Effect::Traced,
        burst_hold: Some(0),
        damage: 1,
        ..Weapon::test_gun()
    });
    // The only opponent survives a full belt at the second factory's exit.
    let enemy = w.units.values_mut().find(|u| u.player != LC).unwrap();
    enemy.pos = Pos { x: 13, y: 3 };
    enemy.combat.weapon = None;
    enemy.combat.max_hp = 200;
    enemy.hp = 200;
    let target = enemy.id();
    w.enable_fog().unwrap();
    let tank = UnitId::new(w.last_issued() + 1).unwrap();
    let buy = Command::Produce { unit: second };
    let courier = Command::ProduceCourier { unit: first };
    let refund = Command::CancelProduction { unit: first };
    w.issue(LC, buy).unwrap();
    for _ in 0..10 {
        w.step().unwrap();
    }
    assert!(w.units[&tank].shared_anti_air());
    let mut armed = w.clone();
    armed.issue(LC, courier).unwrap();
    assert!(!takeover_turn(&mut armed).contains(&refund));

    w.issue(LC, Command::Attack { unit: tank, target }).unwrap();
    while w.tick() < 1200 {
        w.step().unwrap();
    }
    assert_eq!(w.units[&tank].placed_ammo(), Some((0, 100)));
    assert_eq!(w.units[&target].hp(), 100);
    w.issue(LC, courier).unwrap();
    assert_eq!(w.credits(LC), 50);
    assert_eq!(w.issue(LC, buy), Err(Error::InsufficientCredits));
    assert!(!w.finished());

    // The same turn must refund 400 before spending 150 on a replacement.
    let orders = takeover_turn(&mut w);
    assert!(orders.starts_with(&[refund, buy]));
    assert_eq!(w.credits(LC), 300);
    assert!(!w.courier_queued(first));
    assert_eq!(w.units[&second].production(), Some((1, 5)));
    let mut w = restored_world(&w);
    for _ in 0..5 {
        w.step().unwrap();
    }
    let w = restored_world(&w);
    let replacement = UnitId::new(tank.get() + 1).unwrap();
    assert_eq!(w.units[&replacement].placed_ammo(), Some((100, 100)));
    assert_eq!(w.units[&tank].placed_ammo(), Some((0, 100)));
}
