//! An attack-move keeps its destination while acquiring local targets.
use super::*;

const RED: Player = Player(0);
const BLUE: Player = Player(1);

fn p(x: u16, y: u16) -> Pos {
    Pos { x, y }
}

fn field() -> World {
    World::new(Land::flat(16, 16).unwrap(), 12)
}

fn gun() -> Weapon {
    Weapon {
        effect: Effect::Direct,
        range: 10.into(),
        damage: 10,
        rounds: 1,
        delay: 20,
        burst_hold: Some(3),
        harm: 2,
        magazine: None,
    }
}

// Guarding, waiting for reload and resuming a route must survive a save
// without a cached path or a stored list of nearby enemies.
fn step(w: &mut World) {
    let before = w.snapshot();
    let mut loaded = World::restore(w.land().clone(), &before).unwrap();
    assert_eq!(loaded.snapshot(), before);
    w.step().unwrap();
    loaded.step().unwrap();
    assert_eq!(loaded.shots(), w.shots());
    assert_eq!(loaded.snapshot(), w.snapshot());
}

#[test]
fn nearest_hostile_wins_then_lowest_id_and_casualties_release_the_route() {
    let from = p(6, 6);
    let land = Land::flat(16, 16).unwrap().with_tunnel(from.x, from.y);
    let mut w = World::new(land, 12);
    w.setup_tunnels(&[from]).unwrap();
    // An enemy at zero planar distance on a different layer is not a target.
    let below = w.spawn_tunnel(BLUE, from).unwrap();
    let unit = w.spawn(RED, from).unwrap();
    let own = w.spawn(RED, p(5, 6)).unwrap();
    let ally = w.spawn(Player(2), p(7, 6)).unwrap();
    // North is two gun tiles away. The older southern enemy wins the
    // three-tile tie with the diagonal once the northern enemy falls.
    let far = w.spawn_profile(BLUE, p(6, 9), Combat::STOCK, 1).unwrap();
    let diagonal = w.spawn_profile(BLUE, p(4, 4), Combat::STOCK, 1).unwrap();
    let north = w.spawn_profile(BLUE, p(6, 4), Combat::STOCK, 1).unwrap();
    w.set_teams(&[0, 1, 0]).unwrap();
    let order = Command::AttackMove { unit, to: p(6, 12) };
    w.issue(RED, order).unwrap();
    for (target, at) in [(north, p(6, 4)), (far, p(6, 9)), (diagonal, p(4, 4))] {
        for _ in 0..w.unit(unit).unwrap().reload_ticks().saturating_sub(1) {
            step(&mut w);
            assert!(w.shots().is_empty());
            assert_eq!(w.unit(unit).unwrap().pos(), from);
        }
        step(&mut w);
        assert_eq!(w.shots(), &[(from, at)]);
        assert!(w.unit(target).is_none());
        assert_eq!(w.unit(unit).unwrap().command(), Some(order));
    }
    step(&mut w);
    assert_eq!(w.unit(unit).unwrap().pos(), p(6, 7));
    for id in [own, ally, below] {
        assert_eq!(w.unit(id).unwrap().hp(), VEHICLE_HP);
    }
}

#[test]
fn guard_advance_and_patrol_rank_by_half_tiles_then_id() {
    let mut base = field();
    let from = p(4, 4);
    let profile = Combat {
        weapon: Some(gun()),
        ..Combat::STOCK
    };
    let unit = base.spawn_profile(RED, from, profile, 100).unwrap();
    let to = p(4, 12);
    // Four diagonal steps cost six gun tiles. Five east and one south
    // cost only five and a half. Six due east ties the diagonal exactly.
    let diagonal = p(8, 8);
    let nearer = p(9, 5);
    let east = p(10, 4);
    for order in [
        Command::AttackMove { unit, to: from },
        Command::AttackMove { unit, to },
        Command::Patrol { unit, to },
    ] {
        for (first, second, expected) in [
            (diagonal, nearer, nearer),
            (diagonal, east, diagonal),
            (east, diagonal, east),
        ] {
            let mut w = base.clone();
            w.spawn(BLUE, first).unwrap();
            w.spawn(BLUE, second).unwrap();
            w.issue(RED, order).unwrap();
            step(&mut w);
            assert_eq!(w.shots(), &[(from, expected)]);
            assert_eq!(w.unit(unit).unwrap().command(), Some(order));
        }
    }
}

#[test]
fn target_ranking_uses_the_closest_occupied_tile() {
    let mut w = field();
    let from = p(8, 4);
    let unit = w.spawn(BLUE, from).unwrap();
    w.spawn(RED, p(8, 7)).unwrap();
    // Both anchors are three tiles away, but the east wing is only two.
    let corner = crate::mesh::Footprint::decode(0xc800).unwrap();
    w.outpost(p(5, 4), false, corner).unwrap();
    w.issue(BLUE, Command::AttackMove { unit, to: p(12, 4) })
        .unwrap();
    w.step().unwrap();
    assert_eq!(w.shots(), &[(from, p(6, 4))]);
}

#[test]
fn hidden_contact_in_weapon_range_does_not_stop_the_march() {
    let mut w = field();
    let profile = Combat {
        sight: 1,
        weapon: Some(gun()),
        ..Combat::STOCK
    };
    let unit = w.spawn_profile(RED, p(2, 3), profile, 100).unwrap();
    let enemy = w.spawn(BLUE, p(11, 3)).unwrap();
    w.enable_fog().unwrap();
    let order = Command::AttackMove { unit, to: p(9, 3) };
    w.issue(RED, order).unwrap();
    assert!(!w.visible(RED, p(11, 3)));
    step(&mut w);
    assert_eq!(w.unit(unit).unwrap().pos(), p(3, 3));
    assert!(w.shots().is_empty());

    // Crossing x=4 reveals the next four-tile cell before firing.
    step(&mut w);
    assert_eq!(w.shots(), &[(p(4, 3), p(11, 3))]);
    assert!(w.unit(unit).unwrap().fire_check_ticks() > 0);
    w.issue(
        BLUE,
        Command::Move {
            unit: enemy,
            to: p(12, 3),
        },
    )
    .unwrap();
    step(&mut w);
    assert_eq!(w.unit(unit).unwrap().pos(), p(4, 3));
    assert!(!w.visible(RED, p(12, 3)));
    assert_eq!(w.unit(unit).unwrap().fire_check_ticks(), 0);
    assert_eq!(w.unit(unit).unwrap().command(), Some(order));
    step(&mut w);
    assert_eq!(w.unit(unit).unwrap().pos(), p(5, 3));
    assert!(w.shots().is_empty());
}

#[test]
fn arrival_guards_the_destination_until_stopped() {
    let mut w = field();
    let unit = w.spawn(RED, p(2, 2)).unwrap();
    let enemy = w.spawn(BLUE, p(9, 2)).unwrap();
    let to = p(3, 2);
    let order = Command::AttackMove { unit, to };
    w.issue(RED, order).unwrap();
    step(&mut w);
    assert_eq!(w.unit(unit).unwrap().pos(), to);
    assert_eq!(w.unit(unit).unwrap().command(), Some(order));
    w.issue(
        BLUE,
        Command::Move {
            unit: enemy,
            to: p(6, 2),
        },
    )
    .unwrap();
    for _ in 0..3 {
        step(&mut w);
        assert_eq!(w.unit(unit).unwrap().pos(), to);
    }
    assert_eq!(w.shots(), &[(to, p(6, 2))]);
    let hp = w.unit(enemy).unwrap().hp();
    w.issue(RED, Command::Stop { unit }).unwrap();
    for _ in 0..=RELOAD {
        step(&mut w);
        assert!(w.shots().is_empty());
    }
    assert_eq!(w.unit(unit).unwrap().command(), None);
    assert_eq!(w.unit(enemy).unwrap().hp(), hp);
}

#[test]
fn stopping_to_fire_discards_partial_movement_time() {
    let mut w = field();
    let profile = Combat {
        weapon: Some(Weapon {
            range: 2.into(),
            ..gun()
        }),
        travel: Travel::vehicle(4),
        ..Combat::STOCK
    };
    let from = p(3, 3);
    let unit = w.spawn_profile(RED, from, profile, 100).unwrap();
    let enemy = w.spawn(BLUE, p(7, 3)).unwrap();
    w.issue(RED, Command::AttackMove { unit, to: p(3, 10) })
        .unwrap();
    w.issue(
        BLUE,
        Command::Move {
            unit: enemy,
            to: p(5, 3),
        },
    )
    .unwrap();
    step(&mut w);
    assert_eq!(w.unit(unit).unwrap().travel_progress(), 1);
    step(&mut w);
    assert_eq!(w.shots(), &[(from, p(5, 3))]);
    // The contact is still in range at the start of this tick. Hold
    // position even though it has moved out by the firing phase.
    w.issue(
        BLUE,
        Command::Move {
            unit: enemy,
            to: p(8, 3),
        },
    )
    .unwrap();
    step(&mut w);
    assert_eq!(w.unit(unit).unwrap().travel_progress(), 0);
    assert_eq!(w.unit(unit).unwrap().fire_check_ticks(), 0);
    for elapsed in 1..4 {
        step(&mut w);
        assert_eq!(w.unit(unit).unwrap().travel_progress(), elapsed);
        assert_eq!(w.unit(unit).unwrap().pos(), from);
    }
    step(&mut w);
    assert_eq!(w.unit(unit).unwrap().pos(), p(3, 4));
}

#[test]
fn armed_ship_obeys_its_water_domain_but_aircraft_and_unarmed_units_cannot_guard() {
    let mut w = World::new(Land::arena(), 12);
    let armed = Combat {
        travel: Travel::vehicle(2),
        weapon: Some(gun()),
        ..Combat::STOCK
    };
    let plane = w.spawn_profile(RED, p(3, 4), armed, 100).unwrap();
    w.configure_aviation(plane, Some(false), AirWeapon::None)
        .unwrap();
    let factory = w.spawn_factory(RED, p(4, 4)).unwrap();
    let scout = w.spawn_profile(RED, p(5, 4), Combat::STOCK, 100).unwrap();
    let ship = Combat {
        travel: Travel::Ship {
            shallow: 7,
            deep: 11,
        },
        ..armed
    };
    let unit = w.spawn_profile(RED, p(9, 4), ship, 100).unwrap();
    w.spawn(BLUE, p(22, 4)).unwrap();
    for unit in [plane, factory, scout] {
        assert!(!w.can_attack_move(unit));
        assert_eq!(
            w.issue(RED, Command::AttackMove { unit, to: p(6, 4) }),
            Err(Error::WrongUnitType)
        );
    }
    assert!(w.can_attack_move(unit));
    let to = p(10, 4);
    let order = Command::AttackMove { unit, to };
    w.issue(RED, order).unwrap();
    assert_eq!(
        w.issue(RED, Command::AttackMove { unit, to: p(7, 4) }),
        Err(Error::Blocked)
    );
    for _ in 0..7 {
        step(&mut w);
    }
    assert_eq!(w.unit(unit).unwrap().pos(), to);
    assert_eq!(w.unit(unit).unwrap().command(), Some(order));
}
