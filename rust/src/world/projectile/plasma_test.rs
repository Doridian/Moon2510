use crate::world::*;

const RED: Player = Player(0);
const BLUE: Player = Player(1);
const MUZZLE: Pos = Pos { x: 3, y: 3 };
const MIDDLE: Pos = Pos { x: 4, y: 3 };
const AIM: Pos = Pos { x: 5, y: 3 };

fn plasma() -> Combat {
    Combat {
        weapon: Some(Weapon {
            effect: Effect::Plasma,
            damage: 120,
            rounds: 2,
            harm: 5,
            delay: 5,
            burst_hold: Some(0),
            magazine: Some(Magazine {
                capacity: 2,
                cost: 2,
                period: 40,
            }),
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    }
}

fn duel(at: Pos, victim: Combat, return_fire: bool) -> (World, UnitId, UnitId) {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 0);
    let unit = w.spawn_profile(RED, MUZZLE, plasma(), 100).unwrap();
    let target = w.spawn_profile(BLUE, at, victim, 100).unwrap();
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    if return_fire {
        w.issue(
            BLUE,
            Command::Attack {
                unit: target,
                target: unit,
            },
        )
        .unwrap();
    }
    (w, unit, target)
}

fn restore(w: &World) -> World {
    let save = w.snapshot();
    let copy = World::restore(w.land().clone(), &save).unwrap();
    assert_eq!(copy.snapshot(), save);
    assert!(copy.projectile_trails().eq(w.projectile_trails()));
    assert_eq!(copy.finished(), w.finished());
    assert_eq!(copy.winner(), w.winner());
    copy
}

fn step(w: &mut World) {
    let mut copy = restore(w);
    w.step().unwrap();
    copy.step().unwrap();
    assert_eq!(copy.snapshot(), w.snapshot());
}

#[test]
fn paired_plasma_spends_ammo_on_launch_and_bypasses_armor_after_shields() {
    for (capacity, charge, hp) in [(140, 20, 100), (120, 0, 100), (70, 0, 50)] {
        let victim = Combat {
            shield: Some(Shield {
                capacity,
                period: 3,
            }),
            armor: 100,
            max_temperature: 100,
            electronics: Some(Electronics {
                threshold: 10,
                recovers: false,
            }),
            weapon: Some(Weapon::test_gun()),
            ..Combat::STOCK
        };
        let (mut w, gun, target) = duel(AIM, victim, false);
        // 512 / 120 gives four steps to the aim center. The third
        // movement enters the target tile and consumes the projectile.
        for (age, from, to) in [
            (0u8, MUZZLE, MUZZLE),
            (1, MUZZLE, MIDDLE),
            (2, MIDDLE, MIDDLE),
        ] {
            step(&mut w);
            assert_eq!(
                w.projectile_trails().collect::<Vec<_>>(),
                [(Layer::Surface, from, to, ProjectileKind::Plasma)]
            );
            let u = w.unit(gun).unwrap();
            assert_eq!(u.ammo(), Some((0, 2)));
            assert_eq!(u.ammo_timer(), 40 - u16::from(age));
            assert_eq!(u.reload_ticks(), 5 - age);
            let untouched = w.unit(target).unwrap();
            assert_eq!(untouched.shield(), Some((capacity, capacity)));
            assert_eq!(untouched.shield_timer(), 0);
            assert_eq!(untouched.hp(), 100);
        }
        step(&mut w);
        assert!(w.projectile_trails().next().is_none());
        assert_eq!(
            w.projectile_impacts(),
            &[ProjectileImpact {
                layer: Layer::Surface,
                tile: AIM,
                kind: ProjectileKind::Plasma,
                airborne: false
            }]
        );
        let u = w.unit(target).unwrap();
        assert_eq!(u.hp(), hp);
        assert_eq!(u.shield(), Some((charge, capacity)));
        assert_eq!(u.shield_timer(), 3);
        assert_eq!(u.temperature(), Some((0, 100)));
        assert_eq!(u.electronics(), Some((0, 10)));
        step(&mut w);
        assert!(w.projectile_impacts().is_empty());
        assert_eq!(w.unit(target).unwrap().shield_timer(), 2);
    }
}

#[test]
fn dodging_on_the_collision_tick_exposes_the_next_hostile_vehicle() {
    let (mut w, gun, target) = duel(AIM, Combat::STOCK, false);
    let friendly = w.spawn(RED, MIDDLE).unwrap();
    let beyond = Pos { x: 6, y: 3 };
    let behind = w.spawn(BLUE, beyond).unwrap();
    for _ in 0..3 {
        step(&mut w);
        assert!(w.projectile_impacts().is_empty());
    }
    let away = Pos { x: 5, y: 4 };
    w.issue(
        BLUE,
        Command::Move {
            unit: target,
            to: away,
        },
    )
    .unwrap();
    w.issue(RED, Command::Stop { unit: gun }).unwrap();
    step(&mut w);
    assert_eq!(w.unit(target).unwrap().pos(), away);
    assert!(w.projectile_impacts().is_empty());
    assert_eq!(
        w.projectile_trails().next(),
        Some((Layer::Surface, MIDDLE, AIM, ProjectileKind::Plasma))
    );
    step(&mut w);
    assert!(w.unit(behind).is_some());
    step(&mut w);
    assert!(w.unit(behind).is_none());
    assert_eq!(
        w.projectile_impacts(),
        &[ProjectileImpact {
            layer: Layer::Surface,
            tile: beyond,
            kind: ProjectileKind::Plasma,
            airborne: false
        }]
    );
    assert_eq!(w.unit(target).unwrap().hp(), 100);
    assert_eq!(w.unit(friendly).unwrap().hp(), 100);
    assert!(w.projectile_trails().next().is_none());
}

#[test]
fn opposing_diagonal_shots_arrive_together_and_draw() {
    let aim = Pos { x: 4, y: 4 };
    let (mut w, first, second) = duel(aim, plasma(), true);
    // Three steps to the aim center, crossing both tile boundaries
    // on the second step in either direction.
    for _ in 0..2 {
        step(&mut w);
        assert_eq!(w.projectile_trails().count(), 2);
        assert_eq!(w.unit(first).unwrap().hp(), 100);
        assert_eq!(w.unit(second).unwrap().hp(), 100);
        assert!(!w.finished());
    }
    step(&mut w);
    assert_eq!(
        w.projectile_impacts(),
        &[
            ProjectileImpact {
                layer: Layer::Surface,
                tile: aim,
                kind: ProjectileKind::Plasma,
                airborne: false
            },
            ProjectileImpact {
                layer: Layer::Surface,
                tile: MUZZLE,
                kind: ProjectileKind::Plasma,
                airborne: false
            },
        ]
    );
    let restored = restore(&w);
    assert!(restored.projectile_impacts().is_empty());
    assert!(restored.unit(first).is_none());
    assert!(restored.unit(second).is_none());
    assert!(restored.finished());
    assert_eq!(restored.winner(), None);
    assert!(restored.projectile_trails().next().is_none());
    w.advance_clock().unwrap();
    assert!(w.projectile_impacts().is_empty());
}

#[test]
fn restore_requires_both_rounds_to_have_been_spent_on_an_in_flight_pair() {
    for (wait, rounds, timer) in [(false, 2, 0), (false, 1, 39), (true, 0, 38)] {
        let (mut w, unit, target) = duel(AIM, Combat::STOCK, false);
        if wait {
            // Launch on tick two so that a timer of 38 is legal in
            // isolation on tick three, but one tick early for this shot.
            w.issue(RED, Command::Stop { unit }).unwrap();
            step(&mut w);
            w.issue(RED, Command::Attack { unit, target }).unwrap();
        }
        step(&mut w);
        step(&mut w);
        let mut forged = restore(&w);
        assert_eq!(forged.projectiles[0].age, 1);
        let gun = forged.units.get_mut(&unit).unwrap();
        assert_eq!(gun.ammo(), Some((0, 2)));
        assert_eq!(gun.ammo_timer(), 39);
        gun.rounds = rounds;
        gun.ammo_ticks = timer;
        assert!(matches!(
            World::restore(forged.land().clone(), &forged.snapshot()),
            Err(Error::InvalidSnapshot)
        ));
        // Only the in-flight volley proves the magazine state impossible.
        forged.projectiles.clear();
        restore(&forged);
    }
}

#[test]
fn restore_accounts_for_all_in_flight_pairs_on_one_mount() {
    // A ten-tile flight lasts past the next firing check. Launches on
    // ticks 1 and 12 leave two distinct volleys in flight on tick 13.
    let overlapping = |period| {
        let (mut w, unit, _) = duel(Pos { x: 13, y: 3 }, Combat::STOCK, false);
        let mut profile = plasma();
        let gun = profile.weapon.as_mut().unwrap();
        gun.range = 10.into();
        gun.magazine = Some(Magazine {
            capacity: 4,
            cost: 2,
            period,
        });
        w.set_initial_profile(unit, profile, 100).unwrap();
        for _ in 0..13 {
            step(&mut w);
        }
        assert!(
            w.projectiles
                .iter()
                .map(|s| (s.source, s.age))
                .eq([(unit, 12), (unit, 1)])
        );
        (restore(&w), unit)
    };

    let (mut forged, unit) = overlapping(40);
    let gun = forged.units.get_mut(&unit).unwrap();
    assert_eq!(gun.ammo(), Some((0, 4)));
    assert_eq!(gun.ammo_timer(), 28);
    // Leave 79 ticks to full, exactly the debt from the newer pair.
    // Even the older shot alone passes the lower bound, but both pairs
    // together require at least 4 * 40 - 12 = 148 ticks of refill.
    gun.rounds = 2;
    gun.ammo_ticks = 39;
    for i in 0..2 {
        let mut single = forged.clone();
        single.projectiles.remove(i);
        restore(&single);
    }
    assert!(matches!(
        World::restore(forged.land().clone(), &forged.snapshot()),
        Err(Error::InvalidSnapshot)
    ));

    // At four ticks per round both rounds returned before the second
    // launch. The older shot is still flying but its cost is fully paid.
    let (fast, unit) = overlapping(4);
    let gun = fast.unit(unit).unwrap();
    assert_eq!(gun.ammo(), Some((2, 4)));
    assert_eq!(gun.ammo_timer(), 3);
}

#[test]
fn a_moving_launcher_can_refill_both_rounds_before_impact() {
    let (mut w, unit, target) = duel(AIM, Combat::STOCK, false);
    let mut fast = plasma();
    let gun = fast.weapon.as_mut().unwrap();
    gun.magazine.as_mut().unwrap().period = 1;
    w.set_initial_profile(unit, fast, 100).unwrap();
    step(&mut w);
    let away = Pos { x: 3, y: 4 };
    w.issue(RED, Command::Move { unit, to: away }).unwrap();
    for (age, left) in [(1, 1), (2, 0)] {
        step(&mut w);
        let copy = restore(&w);
        let gun = copy.unit(unit).unwrap();
        assert_eq!(gun.pos(), away);
        assert_eq!(gun.ammo(), Some((age, 2)));
        assert_eq!(gun.ammo_timer(), left);
        assert_eq!(copy.projectiles[0].age, age);
        assert_eq!(copy.projectiles[0].from, MUZZLE);
    }
    step(&mut w);
    assert!(restore(&w).unit(target).is_none());
}

#[test]
fn restore_checks_the_plasma_payload_and_paired_damage() {
    let (mut live, _, _) = duel(AIM, Combat::STOCK, false);
    step(&mut live);
    for payload in [
        super::Payload::Ion(IonSpeed::Updated),
        super::Payload::Plasma,
    ] {
        let mut forged = live.clone();
        forged.projectiles[0].payload = payload;
        assert!(matches!(
            World::restore(forged.land().clone(), &forged.snapshot()),
            Err(Error::InvalidSnapshot)
        ));
    }
    // Without a live launcher the paired payload still requires even damage.
    let defender = Combat {
        weapon: Some(Weapon {
            damage: 100,
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    };
    let (mut dead, gun, _) = duel(AIM, defender, true);
    step(&mut dead);
    let mut dead = restore(&dead);
    assert!(dead.unit(gun).is_none());
    dead.projectiles[0].damage -= 1;
    assert!(matches!(
        World::restore(dead.land().clone(), &dead.snapshot()),
        Err(Error::InvalidSnapshot)
    ));
}

#[test]
fn killing_the_launcher_cannot_secure_victory_before_its_shot_lands() {
    let defender = Combat {
        weapon: Some(Weapon {
            damage: 100,
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    };
    let (mut w, gun, survivor) = duel(AIM, defender, true);
    for _ in 0..3 {
        step(&mut w);
        assert!(w.unit(gun).is_none());
        assert_eq!(w.unit(survivor).unwrap().hp(), 100);
        assert_eq!(w.projectile_trails().count(), 1);
        assert!(!w.finished());
        assert_eq!(w.winner(), None);
    }
    // Branch from the same save just before the projectile enters AIM.
    // The survivor still has a chance to move while victory is pending.
    let mut escaped = restore(&w);
    escaped
        .issue(
            BLUE,
            Command::Move {
                unit: survivor,
                to: Pos { x: 5, y: 4 },
            },
        )
        .unwrap();
    for _ in 0..10 {
        if escaped.finished() {
            break;
        }
        step(&mut escaped);
        assert!(escaped.projectile_impacts().is_empty());
    }
    let escaped = restore(&escaped);
    assert!(escaped.finished());
    assert_eq!(escaped.winner(), Some(BLUE));
    assert_eq!(escaped.unit(survivor).unwrap().hp(), 100);
    assert!(escaped.projectile_trails().next().is_none());

    step(&mut w);
    let w = restore(&w);
    assert!(w.unit(survivor).is_none());
    assert_eq!(w.winner(), None);
    assert!(w.finished());
}
