use super::*;

const RED: Player = Player(0);
const BLUE: Player = Player(1);
const FROM: Pos = Pos { x: 3, y: 4 };
const AIM: Pos = Pos { x: 7, y: 4 };
const GUARD: Pos = Pos { x: 1, y: 4 };

fn advance(unit: UnitId) -> Command {
    Command::AttackMove { unit, to: GUARD }
}

fn step(w: &mut World) {
    let save = w.snapshot();
    let mut restored = World::restore(w.land().clone(), &save).unwrap();
    assert_eq!(restored.snapshot(), save);
    w.step().unwrap();
    restored.step().unwrap();
    assert_eq!(restored.snapshot(), w.snapshot());
    assert_eq!(restored.shots(), w.shots());
    assert!(restored.projectile_trails().eq(w.projectile_trails()));
}

fn electric() -> Weapon {
    Weapon {
        effect: Effect::Beam(Beam::Electric),
        burst_hold: Some(9),
        delay: 21,
        range: 8.into(),
        harm: 5,
        damage: 146,
        rounds: 2,
        magazine: Some(Magazine {
            capacity: 2,
            cost: 2,
            period: 20,
        }),
    }
}

fn beam_duel() -> (World, UnitId, UnitId) {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 0);
    let gun = Combat {
        sight: 1,
        weapon: Some(electric()),
        ..Combat::STOCK
    };
    let unit = w.spawn_profile(RED, FROM, gun, 100).unwrap();
    let armor = Combat {
        max_hp: 300,
        armor: 100,
        ..Combat::STOCK
    };
    let target = w.spawn_profile(BLUE, AIM, armor, 100).unwrap();
    (w, unit, target)
}

#[test]
fn advance_sustains_the_original_beam_when_a_closer_enemy_arrives() {
    let (mut w, unit, target) = beam_duel();
    let other = w.spawn(BLUE, Pos { x: 3, y: 13 }).unwrap();
    let ally = w.spawn(Player(2), Pos { x: 3, y: 2 }).unwrap();
    w.set_teams(&[0, 1, 0]).unwrap();
    w.issue(RED, advance(unit)).unwrap();
    step(&mut w);
    // A saved autonomous check has no explicit Attack order to bind its
    // target. Even an in-range unit of another player can be friendly.
    let mut forged = w.clone();
    forged
        .units
        .get_mut(&unit)
        .unwrap()
        .check
        .as_mut()
        .unwrap()
        .target = ally;
    assert!(World::restore(forged.land().clone(), &forged.snapshot()).is_err());

    w.issue(
        BLUE,
        Command::Move {
            unit: other,
            to: Pos { x: 3, y: 5 },
        },
    )
    .unwrap();
    for age in 1..=7 {
        step(&mut w);
        let shooter = w.unit(unit).unwrap();
        assert_eq!(shooter.pos(), FROM);
        assert_eq!(shooter.command(), Some(advance(unit)));
        assert_eq!(shooter.check.unwrap().target, target);
        assert_eq!(shooter.fire_check_ticks(), 19 - age);
        assert_eq!(shooter.reload_ticks(), 21 - age);
        assert_eq!(shooter.ammo(), Some((0, 2)));
        let damage = match age {
            1..=4 => 72,
            5..=6 => 144,
            _ => 146,
        };
        assert_eq!(w.unit(target).unwrap().hp(), 300 - damage);
        assert_eq!(w.unit(other).unwrap().hp(), 100);
    }
    assert!(FROM.distance(w.unit(other).unwrap().pos()) < FROM.distance(AIM));
}

#[test]
fn losing_sight_ends_the_beam_but_keeps_the_route_and_guards_on_arrival() {
    let (mut w, unit, target) = beam_duel();
    w.enable_fog().unwrap();
    w.issue(RED, advance(unit)).unwrap();
    step(&mut w);
    assert!(w.unit(unit).unwrap().sustaining_beam());
    assert_eq!(w.unit(target).unwrap().hp(), 228);
    // Sight spans cells 0 and 1. One step into cell 2 breaks the beam
    // without leaving firing range, even from the destination.
    w.issue(
        BLUE,
        Command::Move {
            unit: target,
            to: Pos { x: 8, y: 4 },
        },
    )
    .unwrap();
    step(&mut w);
    let shooter = w.unit(unit).unwrap();
    let victim = w.unit(target).unwrap();
    assert!(!w.visible_unit(RED, victim));
    assert!(shooter.reaches_target_from(GUARD, victim));
    assert_eq!(shooter.fire_check_ticks(), 0);
    assert_eq!(shooter.command(), Some(advance(unit)));

    for _ in 0..40 {
        step(&mut w);
    }
    let shooter = w.unit(unit).unwrap();
    assert_eq!(shooter.pos(), GUARD);
    assert_eq!(shooter.command(), Some(advance(unit)));
    assert_eq!(shooter.ammo(), Some((2, 2)));
    assert_eq!(w.unit(target).unwrap().hp(), 228);
    w.issue(
        BLUE,
        Command::Move {
            unit: target,
            to: AIM,
        },
    )
    .unwrap();
    step(&mut w);
    assert_eq!(w.shots(), &[(GUARD, AIM)]);
    assert_eq!(w.unit(target).unwrap().hp(), 156);
    assert!(w.unit(unit).unwrap().sustaining_beam());
    step(&mut w);
}

#[test]
fn advancing_anti_air_only_vehicle_pauses_for_a_plane_then_passes_the_ground_unit() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 0);
    let unit = w.spawn_profile(RED, FROM, Combat::STOCK, 100).unwrap();
    let aa = Weapon {
        effect: Effect::AirPlasma,
        burst_hold: Some(0),
        delay: 5,
        range: 4.into(),
        damage: 100,
        ..electric()
    };
    w.configure_aviation(unit, None, AirWeapon::Separate(aa))
        .unwrap();
    let tank = w.spawn(BLUE, AIM).unwrap();
    let plane = Combat {
        travel: Travel::Vehicle { straight: 2 },
        ..Combat::STOCK
    };
    let target = w
        .spawn_profile(BLUE, Pos { x: 7, y: 5 }, plane, 100)
        .unwrap();
    w.configure_aviation(target, Some(false), AirWeapon::None)
        .unwrap();
    w.issue(
        BLUE,
        Command::Move {
            unit: target,
            to: AIM,
        },
    )
    .unwrap();
    for _ in 0..10 {
        step(&mut w);
    }
    assert!(w.unit(target).unwrap().in_flight());
    assert_eq!(w.unit(target).unwrap().pos(), AIM);

    w.issue(RED, advance(unit)).unwrap();
    for age in 0..6 {
        step(&mut w);
        assert_eq!(w.projectile_trails().count(), 1);
        let shooter = w.unit(unit).unwrap();
        assert_eq!(shooter.command(), Some(advance(unit)));
        assert_eq!(shooter.pos(), FROM);
        assert_eq!(shooter.fire_check_ticks(), 10 - age);
        assert_eq!(shooter.check.unwrap().target, target);
        assert!(shooter.check.unwrap().separate);
        assert_eq!(shooter.anti_air_ammo(), Some((0, 2)));
        assert_eq!(shooter.reload_ticks(), 0);
    }
    step(&mut w);
    assert!(w.unit(target).is_none());
    assert_eq!(w.unit(unit).unwrap().fire_check_ticks(), 0);
    assert_eq!(w.projectile_trails().count(), 0);
    step(&mut w);
    step(&mut w);
    assert_eq!(w.unit(unit).unwrap().pos(), GUARD);
    assert_eq!(w.unit(unit).unwrap().command(), Some(advance(unit)));
    assert_eq!(w.unit(tank).unwrap().hp(), 100);
}
