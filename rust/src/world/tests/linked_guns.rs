use super::*;

fn electric(damage: u16) -> Combat {
    Combat {
        travel: Travel::vehicle(2),
        weapon: Some(Weapon {
            effect: Effect::Beam(Beam::Electric),
            burst_hold: Some(9),
            delay: 21,
            range: 3.into(),
            damage,
            harm: 5,
            rounds: 2,
            magazine: Some(Magazine {
                capacity: 4,
                cost: 2,
                period: 40,
            }),
        }),
        ..Combat::STOCK
    }
}

#[test]
fn linking_requires_an_eligible_primary_and_initial_placement() {
    let mut w = world();
    let unit = w.spawn_profile(RED, pos(1, 2), electric(146), 100).unwrap();
    let stock = w.spawn(RED, pos(2, 2)).unwrap();
    let plain = w.spawn_profile(RED, pos(3, 2), Combat::STOCK, 100).unwrap();
    let direct = Combat {
        weapon: Some(Weapon::test_gun()),
        ..Combat::STOCK
    };
    let other = w.spawn_profile(RED, pos(4, 2), direct, 100).unwrap();
    let single = w.spawn_profile(RED, pos(5, 2), electric(146), 100).unwrap();
    let before = w.snapshot();
    for count in [0, 1, 5, u8::MAX] {
        assert!(w.set_linked_guns(unit, count).is_err());
    }
    for id in [stock, plain, other] {
        assert!(w.set_linked_guns(id, 2).is_err());
    }
    assert_eq!(w.snapshot(), before);
    assert_eq!(w.units[&unit].linked_guns(), 1);
    assert!(w.units[&unit].same_vehicle_type(&w.units[&single]));
    w.set_linked_guns(unit, 2).unwrap();
    assert!(!w.units[&unit].same_vehicle_type(&w.units[&single]));
    let before = w.snapshot();
    assert!(w.set_initial_profile(unit, Combat::STOCK, 100).is_err());
    assert_eq!(w.snapshot(), before);
    w.step().unwrap();
    assert!(w.set_linked_guns(unit, 3).is_err());
    assert_eq!(w.units[&unit].linked_guns(), 2);
}

#[test]
fn linked_snapshot_rejects_invalid_and_redundant_count() {
    let mut w = world();
    let unit = w.spawn_profile(RED, pos(1, 2), electric(146), 100).unwrap();
    w.set_linked_guns(unit, 4).unwrap();
    let bytes = w.snapshot();
    // Fixed header, first unit ID, tags, position, HP.
    let offset = 26 + 4 + 1 + 4 + 2;
    assert_eq!(bytes[offset], 4);
    assert!(World::restore(w.land().clone(), &bytes).is_ok());
    for count in [0, 1, 5, u8::MAX] {
        let mut forged = bytes.clone();
        forged[offset] = count;
        assert!(matches!(
            World::restore(w.land().clone(), &forged),
            Err(Error::InvalidSnapshot)
        ));
    }
}

fn duel(count: u8, damage: u16, armor: Combat) -> (World, UnitId, UnitId) {
    let mut w = world();
    let unit = w
        .spawn_profile(RED, pos(2, 2), electric(damage), 100)
        .unwrap();
    let target = w.spawn_profile(BLUE, pos(3, 2), armor, 100).unwrap();
    if count > 1 {
        w.set_linked_guns(unit, count).unwrap();
    }
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    (w, unit, target)
}

#[test]
fn electric_mounts_share_reload_and_ammo_across_restored_pulses() {
    let armor = Combat {
        max_hp: 600,
        armor: 100,
        shield: Some(Shield {
            capacity: 100,
            period: 3,
        }),
        electronics: Some(Electronics {
            threshold: 500,
            recovers: true,
        }),
        weapon: Some(Weapon::test_gun()),
        ..Combat::STOCK
    };
    // Each gun emits 72, 72 and 2. The shield recharges one point
    // between pulses. Only penetrating damage reaches electronics.
    for (count, charge, first, second, last, electrical) in [
        (1, 28, 600, 557, 556, 42),
        (2, 0, 556, 413, 410, 183),
        (3, 0, 484, 269, 264, 329),
        (4, 0, 412, 125, 118, 475),
    ] {
        let (mut w, unit, target) = duel(count, 146, armor);
        for age in 0u8..=8 {
            let saved = w.snapshot();
            let mut restored = World::restore(w.land().clone(), &saved).unwrap();
            assert_eq!(restored.snapshot(), saved);
            assert_eq!(restored.units[&unit].linked_guns(), count);
            restored.step().unwrap();
            w.step().unwrap();
            assert_eq!(restored.snapshot(), w.snapshot());

            let gun = &w.units[&unit];
            assert_eq!(gun.ammo(), Some((2, 4)));
            assert_eq!(gun.ammo_timer(), 40 - u16::from(age));
            assert_eq!(gun.reload_ticks(), 21 - age);
            assert_eq!(gun.fire_check_ticks(), 19 - age);
            let hits = if matches!(age, 0 | 5 | 7) { count } else { 0 };
            assert_eq!(w.shots().len(), usize::from(hits));
            let victim = &w.units[&target];
            let (shield, hp) = match age {
                0..=2 => (charge, first),
                3..=4 => (charge + 1, first),
                5 => (0, second),
                6 => (1, second),
                _ => (0, last),
            };
            assert_eq!(victim.shield(), Some((shield, 100)));
            assert_eq!(victim.hp(), hp);
            if age == 7 {
                assert_eq!(victim.electronics(), Some((electrical, 500)));
            }
        }
    }
}

#[test]
fn four_beams_can_exceed_one_damage_word_without_clipping_the_last_hit() {
    let armor = Combat {
        max_hp: 20_000,
        armor: 100,
        shield: Some(Shield {
            capacity: 64_000,
            period: 3,
        }),
        ..Combat::STOCK
    };
    let (mut w, _, target) = duel(4, 36_000, armor);
    w.step().unwrap();
    // Three 18,000-point pulses leave 10,000 shield for the fourth.
    let victim = &w.units[&target];
    assert_eq!(victim.shield(), Some((0, 64_000)));
    assert_eq!(victim.hp(), 12_000);
}
