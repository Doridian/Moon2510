//! Patrols remember both endpoints even while the active leg is paused.
use super::*;

const RED: Player = Player(0);
const BLUE: Player = Player(1);

fn p(x: u16, y: u16) -> Pos {
    Pos { x, y }
}

fn patrol(unit: UnitId, to: Pos) -> Command {
    Command::Patrol { unit, to }
}

fn leg(w: &World, id: UnitId, to: Pos, back: Pos) {
    let unit = w.unit(id).unwrap();
    assert_eq!(unit.command(), Some(patrol(id, to)));
    assert_eq!(unit.order(), Order::Patrol { to, back });
}

fn step(w: &mut World) {
    let before = w.snapshot();
    let mut restored = World::restore(w.land().clone(), &before).unwrap();
    assert_eq!(restored.snapshot(), before);
    w.step().unwrap();
    restored.step().unwrap();
    assert_eq!(restored.shots(), w.shots());
    assert_eq!(restored.snapshot(), w.snapshot());
}

#[test]
fn patrol_anchors_at_acceptance_and_turns_around_without_an_idle_tick() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let tank = Combat {
        weapon: Some(Weapon::test_gun()),
        travel: Travel::Vehicle { straight: 3 },
        ..Combat::STOCK
    };
    let unit = w.spawn_profile(RED, p(2, 4), tank, 100).unwrap();
    w.spawn(BLUE, p(14, 14)).unwrap();
    w.issue(RED, Command::Move { unit, to: p(9, 4) }).unwrap();
    for _ in 0..3 {
        step(&mut w);
    }

    // The anchor is the occupied tile, neither the spawn nor the old goal.
    let a = p(3, 4);
    let b = p(5, 4);
    let mid = p(4, 4);
    assert_eq!(w.unit(unit).unwrap().pos(), a);
    w.issue(RED, patrol(unit, b)).unwrap();
    for (from, to) in [(a, b), (b, a), (a, b)] {
        for elapsed in 0..6 {
            let tank = w.unit(unit).unwrap();
            assert_eq!(tank.pos(), if elapsed < 3 { from } else { mid });
            assert_eq!(tank.travel_progress(), elapsed % 3);
            leg(&w, unit, to, from);
            step(&mut w);
        }
        assert_eq!(w.unit(unit).unwrap().pos(), to);
        leg(&w, unit, from, to);
    }

    // Replacing an active route creates a new anchor. Stop halfway through
    // the next step and make sure no old leg resumes on reload.
    for _ in 0..3 {
        step(&mut w);
    }
    let c = p(4, 7);
    w.issue(RED, patrol(unit, c)).unwrap();
    leg(&w, unit, c, mid);
    step(&mut w);
    assert_eq!(w.unit(unit).unwrap().travel_progress(), 1);
    w.issue(RED, Command::Stop { unit }).unwrap();
    for _ in 0..4 {
        step(&mut w);
        let tank = w.unit(unit).unwrap();
        assert_eq!(tank.command(), None);
        assert_eq!(tank.pos(), mid);
        assert_eq!(tank.travel_progress(), 0);
    }
}

#[test]
fn endpoint_contact_holds_the_return_leg_until_death_or_loss_of_sight() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let a = p(2, 4);
    let b = p(4, 4);
    let aim = p(11, 4);
    let gun = Combat {
        sight: 1,
        weapon: Some(Weapon {
            effect: Effect::Beam(Beam::Electric),
            damage: 146,
            rounds: 2,
            range: 8.into(),
            delay: 21,
            burst_hold: Some(9),
            harm: 5,
            magazine: None,
        }),
        ..Combat::STOCK
    };
    let unit = w.spawn_profile(RED, a, gun, 100).unwrap();
    let enemy = Combat {
        max_hp: 146,
        ..Combat::STOCK
    };
    let target = w.spawn_profile(BLUE, aim, enemy, 100).unwrap();
    w.spawn(BLUE, p(15, 15)).unwrap();
    w.enable_fog().unwrap();
    w.issue(RED, patrol(unit, b)).unwrap();

    // Entering x=4 reveals the next sight cell on the same tick as the
    // turnaround. A hidden target in firing range cannot stall the patrol.
    step(&mut w);
    assert!(!w.visible(RED, aim));
    assert!(w.shots().is_empty());
    step(&mut w);
    leg(&w, unit, a, b);
    assert_eq!(w.shots(), &[(b, aim)]);
    assert_eq!(w.unit(target).unwrap().hp(), 74);
    assert!(w.unit(unit).unwrap().sustaining_beam());

    let mut lost = w.clone();
    lost.issue(
        BLUE,
        Command::Move {
            unit: target,
            to: p(12, 4),
        },
    )
    .unwrap();
    step(&mut lost);
    assert!(!lost.visible(RED, p(12, 4)));
    assert_eq!(lost.unit(unit).unwrap().fire_check_ticks(), 0);
    leg(&lost, unit, a, b);
    step(&mut lost);
    assert_eq!(lost.unit(unit).unwrap().pos(), p(3, 4));

    let mut stopped = w.clone();
    stopped.issue(RED, Command::Stop { unit }).unwrap();
    for age in 1..=7 {
        step(&mut stopped);
        assert_eq!(stopped.unit(target).unwrap().hp(), 74);
        assert_eq!(stopped.unit(unit).unwrap().command(), None);
        step(&mut w);
        leg(&w, unit, a, b);
        assert_eq!(w.unit(unit).unwrap().pos(), b);
        if age < 7 {
            assert_eq!(w.unit(target).unwrap().hp(), if age < 5 { 74 } else { 2 });
        }
    }
    assert!(w.unit(target).is_none());
    assert_eq!(w.unit(unit).unwrap().fire_check_ticks(), 0);
    step(&mut w);
    step(&mut w);
    assert_eq!(w.unit(unit).unwrap().pos(), a);
    leg(&w, unit, b, a);
}

#[test]
fn patrol_checks_eligibility_and_pays_for_each_departure_depth() {
    let mut w = World::new(Land::arena(), 12);
    let armed = Combat {
        weapon: Some(Weapon::test_gun()),
        travel: Travel::Vehicle { straight: 2 },
        ..Combat::STOCK
    };
    let plane = w.spawn_profile(RED, p(3, 4), armed, 100).unwrap();
    w.configure_aviation(plane, Some(false), AirWeapon::None)
        .unwrap();
    let base = w.spawn_factory(RED, p(4, 4)).unwrap();
    let scout = w.spawn_profile(RED, p(5, 4), Combat::STOCK, 100).unwrap();
    let ship = Combat {
        travel: Travel::Ship {
            shallow: 7,
            deep: 11,
        },
        ..armed
    };
    let a = p(9, 4);
    let b = p(10, 4);
    let unit = w.spawn_profile(RED, a, ship, 100).unwrap();
    w.spawn(BLUE, p(22, 4)).unwrap();

    for id in [plane, base, scout] {
        assert_eq!(w.issue(RED, patrol(id, p(6, 4))), Err(Error::WrongUnitType));
    }
    w.issue(RED, patrol(unit, b)).unwrap();
    for (from, to, duration) in [(a, b, 7), (b, a, 11)] {
        let before = w.snapshot();
        assert_eq!(w.issue(RED, patrol(unit, from)), Err(Error::Blocked));
        assert_eq!(w.issue(RED, patrol(unit, p(7, 4))), Err(Error::Blocked));
        assert_eq!(w.snapshot(), before);
        for elapsed in 0..duration {
            let ship = w.unit(unit).unwrap();
            assert_eq!(ship.pos(), from);
            assert_eq!(ship.travel_progress(), elapsed);
            leg(&w, unit, to, from);
            step(&mut w);
        }
        assert_eq!(w.unit(unit).unwrap().pos(), to);
        leg(&w, unit, from, to);
    }
}
