use super::*;

const PILOT: Player = Player(1);
fn p(x: u16, y: u16) -> Pos {
    Pos { x, y }
}

fn plane(w: &mut World, at: Pos, rotor: bool) -> UnitId {
    let mut profile = crate::world::tests::builder_recipe().vehicle.combat;
    profile.travel = Travel::Vehicle { straight: 2 };
    let id = w.spawn_profile(PILOT, at, profile, 100).unwrap();
    w.configure_aviation(id, Some(rotor), AirWeapon::None)
        .unwrap();
    id
}

fn go(w: &mut World, id: UnitId, to: Pos) {
    w.issue(PILOT, Command::Move { unit: id, to }).unwrap();
}

fn run(w: &mut World, n: u32) {
    for _ in 0..n {
        w.step().unwrap();
        let saved = w.snapshot();
        let mut resumed = World::restore(w.land().clone(), &saved).unwrap();
        assert_eq!(resumed.snapshot(), saved);
        let mut original = w.clone();
        original.step().unwrap();
        resumed.step().unwrap();
        assert_eq!(resumed.snapshot(), original.snapshot());
    }
}

#[test]
fn repeated_move_spins_once_then_flies_over_a_factory_and_lava() {
    let mut w = World::new(Land::arena().with_lava(true), 12);
    let id = plane(&mut w, p(6, 4), true);
    let factory = w.spawn_factory(PILOT, p(7, 4)).unwrap();
    let to = p(10, 4);
    assert!(!w.standable(to));
    for _ in 0..22 {
        go(&mut w, id, to);
        run(&mut w, 1);
        assert_eq!(w.unit(id).unwrap().flight_phase(), Some(SpinUp));
        assert_eq!(w.unit_at(p(6, 4)).unwrap().id(), id);
    }
    for height in 1..=HEIGHT {
        run(&mut w, 1);
        assert_eq!(w.unit(id).unwrap().altitude(), height);
        assert!(w.unit_at(p(6, 4)).is_none());
    }
    run(&mut w, 2);
    assert_eq!(w.visible_aircraft_at(PILOT, p(7, 4)).unwrap().id(), id);
    assert_eq!(w.unit_at(p(7, 4)).unwrap().id(), factory);
    run(&mut w, 16);
    let u = w.unit(id).unwrap();
    assert!(u.in_flight() && u.command().is_none());
    assert_eq!(u.pos(), to);
    assert_eq!(
        w.issue(PILOT, Command::Enter { unit: id, to }),
        Err(Error::Blocked)
    );
    let mut bad = w.clone();
    bad.units.get_mut(&id).unwrap().flight = Some(Flight::new(true));
    assert!(World::restore(bad.land().clone(), &bad.snapshot()).is_err());
}

#[test]
fn ground_traffic_aborts_landing_and_two_aircraft_cannot_share_the_air_lane() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 13);
    let a = plane(&mut w, p(3, 4), false);
    let b = plane(&mut w, p(5, 4), false);
    let to = p(4, 4);
    go(&mut w, a, to);
    go(&mut w, b, to);
    run(&mut w, 10);
    assert_eq!(w.unit(a).unwrap().pos(), to);
    assert_eq!(w.unit(b).unwrap().pos(), p(5, 4));
    w.issue(PILOT, Command::Stop { unit: b }).unwrap();
    run(&mut w, 4);
    assert_eq!(w.unit(a).unwrap().altitude(), 4);
    let tank = w.spawn(PILOT, to).unwrap();
    run(&mut w, 1);
    assert_eq!(w.unit(a).unwrap().altitude(), 5);
    run(&mut w, 6);
    assert!(w.unit(a).unwrap().in_flight());
    assert_eq!(w.unit_at(to).unwrap().id(), tank);
    let grouped = crate::skirmish::formation(&w, PILOT, &[tank, a], p(11, 12));
    assert_eq!(grouped.len(), 2);
    go(&mut w, tank, p(4, 5));
    run(&mut w, 9);
    assert_eq!(w.unit(a).unwrap().flight_phase(), Some(Grounded));
    assert_eq!(w.unit_at(to).unwrap().id(), a);
}

#[test]
fn an_attack_requires_takeoff_even_if_the_target_is_in_range() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 4);
    let unit = plane(&mut w, p(3, 5), false);
    let target = w.spawn(Player(0), p(5, 5)).unwrap();
    w.issue(PILOT, Command::Attack { unit, target }).unwrap();
    run(&mut w, 8);
    assert_eq!(w.unit(target).unwrap().hp(), 100);
    assert!(w.shots().is_empty());
    run(&mut w, 1);
    assert_eq!(w.shots(), [(p(3, 5), p(5, 5))]);
    assert!(w.unit(target).is_none());
}

#[test]
fn launch_waits_for_the_air_slot_and_group_orders_keep_both_stacked_ids() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 13);
    let overhead = plane(&mut w, p(2, 3), false);
    let pad = p(3, 3);
    let parked = plane(&mut w, pad, false);
    go(&mut w, overhead, pad);
    run(&mut w, 10);
    go(&mut w, parked, p(5, 3));
    run(&mut w, 3);
    assert_eq!(w.unit(parked).unwrap().altitude(), 0);
    let orders = crate::skirmish::formation(&w, PILOT, &[parked, overhead], p(11, 12));
    assert_eq!(orders.len(), 2);
    for cmd in orders {
        w.issue(PILOT, cmd).unwrap();
    }
    run(&mut w, 5);
    assert!(w.unit(parked).unwrap().airborne());
    let mut overlap = w.clone();
    overlap.units.get_mut(&overhead).unwrap().pos = pad;
    assert!(World::restore(overlap.land().clone(), &overlap.snapshot()).is_err());
}

#[test]
fn reject_noncanonical_phase_counters_and_premature_cruise() {
    for invalid in [
        [2, 0, 0],
        [0, 0, 1],
        [0, 1, 1],
        [1, 1, 23],
        [1, 2, 0],
        [1, 2, 9],
        [1, 3, 1],
        [1, 4, 8],
        [1, 5, 0],
    ] {
        assert_eq!(Flight::decode(invalid), Err(Error::InvalidSnapshot));
    }
    let mut w = World::new(Land::flat(16, 16).unwrap(), 17);
    let id = plane(&mut w, p(1, 1), true);
    w.units.get_mut(&id).unwrap().flight = Some(Flight::decode([1, 3, 0]).unwrap());
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
}

#[test]
fn an_unseen_aircraft_cannot_divert_a_formation_order() {
    let mut w = World::new(Land::flat(32, 16).unwrap(), 12);
    let start = p(1, 3);
    let dest = p(26, 4);
    let id = plane(&mut w, start, false);
    let hidden = w
        .spawn_profile(Player(0), dest, w.unit(id).unwrap().combat, 100)
        .unwrap();
    w.configure_aviation(hidden, Some(false), AirWeapon::None)
        .unwrap();
    w.enable_fog().unwrap();
    w.issue(
        Player(0),
        Command::Move {
            unit: hidden,
            to: p(26, 3),
        },
    )
    .unwrap();
    run(&mut w, 8);
    assert_eq!(w.visible_aircraft_at(Player(0), dest).unwrap().id(), hidden);
    assert!(w.visible_aircraft_at(PILOT, dest).is_none());
    assert_eq!(
        crate::skirmish::formation(&w, PILOT, &[id], dest),
        [Command::Move { unit: id, to: dest }]
    );
}
