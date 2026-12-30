//! A waypoint extends an ordinary move without restarting the active step.
use super::*;

const RED: Player = Player(0);
const BLUE: Player = Player(1);

fn p(x: u16, y: u16) -> Pos {
    Pos { x, y }
}

fn waypoint(unit: UnitId, to: Pos) -> Command {
    Command::Waypoint { unit, to }
}

fn tank() -> (World, UnitId) {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let profile = Combat {
        travel: Travel::Vehicle { straight: 3 },
        weapon: Some(Weapon::test_gun()),
        ..Combat::STOCK
    };
    let unit = w.spawn_profile(RED, p(2, 4), profile, 100).unwrap();
    w.spawn(BLUE, p(14, 14)).unwrap();
    (w, unit)
}

fn step(w: &mut World) {
    let before = w.snapshot();
    let mut restored = World::restore(w.land().clone(), &before).unwrap();
    assert_eq!(restored.snapshot(), before);
    w.step().unwrap();
    restored.step().unwrap();
    assert_eq!(restored.snapshot(), w.snapshot());
}

fn route(w: &World, unit: UnitId, stops: &[Pos]) {
    let u = w.unit(unit).unwrap();
    assert_eq!(
        u.command(),
        stops.first().map(|&to| Command::Move { unit, to })
    );
    assert_eq!(u.waypoints(), if stops.len() >= 2 { stops } else { &[] });
}

#[test]
fn append_preserves_partial_travel_and_each_turn_takes_one_full_step() {
    let (mut w, unit) = tank();
    let stops = [p(3, 4), p(3, 5), p(2, 5)];
    assert!(w.can_waypoint(unit));
    assert_eq!(w.issue(RED, waypoint(unit, p(2, 4))), Err(Error::Blocked));
    route(&w, unit, &[]);
    for (i, to) in stops.into_iter().enumerate() {
        w.issue(RED, waypoint(unit, to)).unwrap();
        route(&w, unit, &stops[..=i]);
        assert_eq!(w.unit(unit).unwrap().travel_progress(), i as u16);
        step(&mut w);
    }
    for (i, at) in stops.into_iter().enumerate() {
        for elapsed in 0..3 {
            let u = w.unit(unit).unwrap();
            assert_eq!(u.pos(), at);
            assert_eq!(u.travel_progress(), if i == 2 { 0 } else { elapsed });
            route(&w, unit, &stops[i + 1..]);
            step(&mut w);
        }
    }
}

#[test]
fn capacity_counts_the_active_move_and_arrival_frees_one_slot() {
    let (mut w, unit) = tank();
    let a = p(3, 4);
    let b = p(4, 4);
    // Returning to a previous stop is valid. Only consecutive duplicates fail.
    let stops = [a, b, a, b, a, b, a, b, a];
    w.issue(RED, Command::Move { unit, to: a }).unwrap();
    step(&mut w);
    for pair in stops[..8].windows(2) {
        let before = w.snapshot();
        let (last, to) = (pair[0], pair[1]);
        assert_eq!(w.issue(RED, waypoint(unit, last)), Err(Error::Blocked));
        assert_eq!(w.issue(RED, waypoint(unit, p(16, 4))), Err(Error::Blocked));
        assert_eq!(w.issue(BLUE, waypoint(unit, to)), Err(Error::WrongOwner));
        assert_eq!(w.snapshot(), before);
        w.issue(RED, waypoint(unit, to)).unwrap();
    }
    route(&w, unit, &stops[..8]);
    let before = w.snapshot();
    assert_eq!(w.issue(RED, waypoint(unit, a)), Err(Error::QueueFull));
    assert_eq!(w.snapshot(), before);
    step(&mut w);
    step(&mut w);
    assert_eq!(w.unit(unit).unwrap().pos(), a);
    route(&w, unit, &stops[1..8]);
    w.issue(RED, waypoint(unit, a)).unwrap();
    route(&w, unit, &stops[1..]);
    step(&mut w);
}

#[test]
fn replacement_orders_discard_the_tail_and_combat_orders_cannot_be_extended() {
    let (mut w, unit) = tank();
    let to = p(3, 4);
    w.issue(RED, waypoint(unit, to)).unwrap();
    w.issue(RED, waypoint(unit, p(4, 4))).unwrap();
    step(&mut w);

    // Even reissuing the current destination as a plain move replaces a route.
    let mut direct = w.clone();
    direct.issue(RED, Command::Move { unit, to }).unwrap();
    route(&direct, unit, &[to]);
    for _ in 0..6 {
        step(&mut direct);
    }
    route(&direct, unit, &[]);
    assert_eq!(direct.unit(unit).unwrap().pos(), to);

    for order in [
        Command::AttackMove { unit, to },
        Command::Patrol { unit, to },
    ] {
        let mut combat = w.clone();
        combat.issue(RED, order).unwrap();
        let u = combat.unit(unit).unwrap();
        assert!(u.waypoints().is_empty());
        assert_eq!(u.command(), Some(order));
        let before = combat.snapshot();
        assert_eq!(combat.issue(RED, waypoint(unit, p(5, 4))), Err(Error::Busy));
        assert_eq!(combat.snapshot(), before);
        step(&mut combat);
    }

    w.issue(RED, Command::Stop { unit }).unwrap();
    route(&w, unit, &[]);
    assert_eq!(w.unit(unit).unwrap().travel_progress(), 0);
    step(&mut w);
    assert_eq!(w.unit(unit).unwrap().pos(), p(2, 4));
}

#[test]
fn ship_can_return_to_its_origin_but_cannot_queue_dry_land() {
    let mut w = World::new(Land::arena(), 12);
    let scout = Combat {
        travel: Travel::Vehicle { straight: 2 },
        ..Combat::STOCK
    };
    let plane = w.spawn_profile(RED, p(3, 4), scout, 100).unwrap();
    w.configure_aviation(plane, Some(false), AirWeapon::None)
        .unwrap();
    let factory = w.spawn_factory(RED, p(4, 4)).unwrap();
    let ship = Combat {
        travel: Travel::Ship {
            shallow: 7,
            deep: 11,
        },
        ..Combat::STOCK
    };
    let a = p(9, 4);
    let b = p(10, 4);
    let unit = w.spawn_profile(RED, a, ship, 100).unwrap();
    w.spawn(BLUE, p(22, 4)).unwrap();

    for id in [plane, factory] {
        assert!(!w.can_waypoint(id));
        assert_eq!(
            w.issue(RED, waypoint(id, p(6, 4))),
            Err(Error::WrongUnitType)
        );
    }
    assert!(w.can_waypoint(unit));
    w.issue(RED, waypoint(unit, b)).unwrap();
    let before = w.snapshot();
    assert_eq!(w.issue(RED, waypoint(unit, p(7, 4))), Err(Error::Blocked));
    assert_eq!(w.snapshot(), before);
    w.issue(RED, waypoint(unit, a)).unwrap();
    route(&w, unit, &[b, a]);
    for (from, to, duration) in [(a, b, 7), (b, a, 11)] {
        for elapsed in 0..duration {
            let u = w.unit(unit).unwrap();
            assert_eq!(u.pos(), from);
            assert_eq!(u.travel_progress(), elapsed);
            step(&mut w);
        }
        assert_eq!(w.unit(unit).unwrap().pos(), to);
    }
    route(&w, unit, &[]);
}

#[test]
fn construction_replaces_builder_route_and_carriers_are_ineligible() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 7);
    let unit = w.spawn(RED, p(4, 4)).unwrap();
    w.spawn(BLUE, p(14, 14)).unwrap();
    w.set_builders(super::tests::builder_recipe()).unwrap();
    assert!(w.can_waypoint(unit));
    w.issue(RED, waypoint(unit, p(4, 5))).unwrap();
    w.issue(RED, waypoint(unit, p(4, 6))).unwrap();
    route(&w, unit, &[p(4, 5), p(4, 6)]);
    for (building, at) in [(Building::PowerPlant, p(3, 4)), (Building::Base, p(5, 4))] {
        w.issue(RED, Command::Construct { unit, building, at })
            .unwrap();
        assert!(w.unit(unit).unwrap().waypoints().is_empty());
        assert_eq!(w.issue(RED, waypoint(unit, p(4, 5))), Err(Error::Busy));
        step(&mut w);
        step(&mut w);
        route(&w, unit, &[]);
        assert_eq!(w.unit(unit).unwrap().pos(), p(4, 4));
    }
    let base = w
        .units()
        .find(|u| u.building() == Some(Building::Base))
        .unwrap()
        .id();
    w.issue(RED, Command::Produce { unit: base }).unwrap();
    step(&mut w);
    step(&mut w);
    let carrier = w.units().find(|u| u.is_carrier()).unwrap().id();
    assert!(!w.can_waypoint(carrier));
    assert_eq!(
        w.issue(RED, waypoint(carrier, p(8, 4))),
        Err(Error::WrongUnitType)
    );
}
