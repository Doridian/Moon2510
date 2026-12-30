use crate::world::*;

const RED: Player = Player(0);
const BLUE: Player = Player(1);

fn laser(damage: u16) -> Weapon {
    Weapon {
        effect: crate::world::Effect::Beam(Beam::Thermal),
        rounds: 2,
        damage,
        delay: 21,
        harm: 5,
        burst_hold: Some(21),
        magazine: Some(Magazine {
            capacity: 2,
            cost: 2,
            period: 40,
        }),
        ..Weapon::test_gun()
    }
}

fn hull(max_temperature: u16) -> Combat {
    Combat {
        max_hp: 300,
        armor: 100,
        max_temperature,
        electronics: Some(Electronics {
            threshold: 10,
            recovers: false,
        }),
        weapon: Some(laser(146)),
        ..Combat::STOCK
    }
}

fn duel(gun: Weapon, victim: Combat) -> (World, UnitId, UnitId) {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 0);
    let shooter = Combat {
        weapon: Some(gun),
        ..hull(victim.max_temperature)
    };
    let unit = w
        .spawn_profile(RED, Pos { x: 3, y: 3 }, shooter, 100)
        .unwrap();
    let target = w
        .spawn_profile(BLUE, Pos { x: 4, y: 3 }, victim, 100)
        .unwrap();
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    (w, unit, target)
}

fn step(w: &mut World) {
    let save = w.snapshot();
    let mut copy = World::restore(w.land().clone(), &save).unwrap();
    assert_eq!(copy.snapshot(), save);
    w.step().unwrap();
    copy.step().unwrap();
    assert_eq!(copy.snapshot(), w.snapshot());
}

#[test]
fn pulses_preserve_the_first_cooling_deadline_and_spend_one_magazine() {
    let (mut w, gun, target) = duel(laser(146), hull(145));
    // Each round contributes 14 four times and 17 at the end. Cooling
    // removes a point before the third pulse and another after the last.
    for elapsed in 0u8..=20 {
        step(&mut w);
        let heat = match elapsed {
            0..=4 => 28,
            5..=9 => 56,
            10..=14 => 83,
            15..=18 => 111,
            19 => 145,
            _ => 144,
        };
        let u = w.unit(target).unwrap();
        assert_eq!((u.temperature, u.cooling), (heat, 10 - elapsed % 10));
        assert_eq!(u.hp(), u.max_hp());
        assert_eq!(u.electronics(), Some((0, 10)));
        let shooter = w.unit(gun).unwrap();
        assert!(shooter.thermal_weapon());
        assert_eq!(shooter.sustaining_beam(), elapsed < 19);
        assert_eq!(shooter.ammo(), Some((0, 2)));
        assert_eq!(shooter.ammo_timer(), 40 - u16::from(elapsed));
        assert_eq!(shooter.reload_ticks(), 21 - elapsed);
    }
}

#[test]
fn the_last_pulse_overheats_a_hull_one_point_below_the_peak() {
    let (mut w, gun, target) = duel(laser(146), hull(144));
    for _ in 0..19 {
        step(&mut w);
    }
    assert_eq!(w.unit(target).unwrap().temperature, 111);
    step(&mut w);
    assert!(w.unit(target).is_none());
    assert_eq!(w.unit(gun).unwrap().fire_check_ticks(), 0);
    assert_eq!(w.winner(), Some(RED));
}

#[test]
fn both_shooters_fire_even_when_the_first_pulse_overheats_them() {
    let (mut w, unit, target) = duel(laser(146), hull(27));
    w.issue(
        BLUE,
        Command::Attack {
            unit: target,
            target: unit,
        },
    )
    .unwrap();
    step(&mut w);
    assert!(w.unit(unit).is_none());
    assert!(w.unit(target).is_none());
    assert!(w.finished());
    assert_eq!(w.winner(), None);
}

#[test]
fn only_heat_that_passes_the_shield_starts_cooling() {
    let victim = Combat {
        shield: Some(Shield {
            capacity: 40,
            period: 3,
        }),
        ..hull(145)
    };
    let (mut w, _, target) = duel(laser(146), victim);
    for (charge, heat, timer) in [
        (12, 0, 0),
        (12, 0, 0),
        (12, 0, 0),
        (13, 0, 0),
        (13, 0, 0),
        (0, 15, 10),
        (1, 15, 9),
        (1, 15, 8),
        (1, 15, 7),
        (2, 15, 6),
        (0, 41, 5),
    ] {
        step(&mut w);
        let u = w.unit(target).unwrap();
        assert_eq!(u.shield(), Some((charge, 40)));
        assert_eq!((u.temperature, u.cooling), (heat, timer));
        assert_eq!(u.hp(), u.max_hp());
    }
}

#[test]
fn zero_sized_pulses_leave_both_timers_idle_until_the_balance_arrives() {
    let victim = Combat {
        shield: Some(Shield {
            capacity: 3,
            period: 2,
        }),
        ..hull(5)
    };
    let (mut w, _, target) = duel(laser(8), victim);
    for _ in 0..19 {
        step(&mut w);
        let u = w.unit(target).unwrap();
        assert_eq!((u.temperature, u.cooling), (0, 0));
        assert_eq!(u.shield(), Some((3, 3)));
        assert_eq!(u.shield_timer(), 0);
    }
    step(&mut w);
    let u = w.unit(target).unwrap();
    assert_eq!((u.temperature, u.cooling), (5, 10));
    assert_eq!(u.shield(), Some((0, 3)));
    assert_eq!(u.shield_timer(), 2);
}

#[test]
fn stopping_fire_leaves_a_disabled_target_cooling_to_ambient() {
    let (mut w, gun, target) = duel(laser(20), hull(10));
    let electric = Combat {
        weapon: Some(Weapon {
            effect: crate::world::Effect::Beam(Beam::Electric),
            burst_hold: Some(9),
            ..laser(146)
        }),
        ..hull(10)
    };
    let unit = w
        .spawn_profile(RED, Pos { x: 4, y: 2 }, electric, 100)
        .unwrap();
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    step(&mut w);
    for unit in [gun, unit] {
        w.issue(RED, Command::Stop { unit }).unwrap();
    }
    // Only the opening four heat and 72 electrical damage landed.
    for elapsed in 0u8..=41 {
        let victim = w.unit(target).unwrap();
        assert!(victim.electronics_offline());
        assert_eq!(victim.hp(), 228);
        let heat = 4 - elapsed / 10;
        assert_eq!(victim.temperature, u16::from(heat));
        assert_eq!(
            victim.cooling,
            if heat == 0 { 0 } else { 10 - elapsed % 10 }
        );
        step(&mut w);
        assert!(w.shots().is_empty());
    }
}

#[test]
fn simultaneous_heat_cannot_wrap_past_the_largest_hull_limit() {
    let (mut w, first, target) = duel(laser(65_530), hull(u16::MAX));
    let other = w.unit(first).unwrap().combat;
    let unit = w
        .spawn_profile(RED, Pos { x: 4, y: 2 }, other, 100)
        .unwrap();
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    for _ in 0..10 {
        step(&mut w);
    }
    assert_eq!(w.unit(target).unwrap().temperature, 52_424);
    step(&mut w);
    assert!(w.unit(target).is_none());
}

#[test]
fn restore_rejects_impossible_heat_and_cooling_combinations() {
    let (mut w, _, target) = duel(laser(146), hull(28));
    let reject = |w: &World, heat, timer| {
        let mut bad = w.clone();
        let victim = bad.units.get_mut(&target).unwrap();
        victim.temperature = heat;
        victim.cooling = timer;
        assert!(matches!(
            World::restore(w.land().clone(), &bad.snapshot()),
            Err(Error::InvalidSnapshot)
        ));
    };
    reject(&w, 1, 10);
    step(&mut w);
    let u = w.unit(target).unwrap();
    assert_eq!((u.temperature, u.cooling), (28, 10));
    for (heat, timer) in [(29, 10), (28, 0), (28, 11), (0, 10)] {
        reject(&w, heat, timer);
    }
    step(&mut w);
}

#[test]
fn a_breached_shield_needs_time_to_regain_each_point() {
    let victim = Combat {
        shield: Some(Shield {
            capacity: 3,
            period: 2,
        }),
        ..hull(100)
    };
    let (mut w, gun, target) = duel(laser(146), victim);
    step(&mut w);
    w.issue(RED, Command::Stop { unit: gun }).unwrap();
    for tick in 1..=7 {
        let charge = (tick - 1) / 2;
        let u = w.unit(target).unwrap();
        assert_eq!(u.temperature(), Some((25, 100)));
        assert_eq!(u.shield(), Some((charge, 3)));
        if charge < 3 {
            let mut bad = w.clone();
            let u = bad.units.get_mut(&target).unwrap();
            u.charge += 1;
            if u.charge == 3 {
                u.shield_ticks = 0;
            }
            assert!(World::restore(w.land().clone(), &bad.snapshot()).is_err());
        }
        step(&mut w);
    }
}

#[test]
fn legacy_hulls_without_thermal_profiles_take_the_pulse_as_damage() {
    let victim = Combat {
        shield: Some(Shield {
            capacity: 12,
            period: 3,
        }),
        ..hull(0)
    };
    let (mut w, _, target) = duel(laser(146), victim);
    step(&mut w);
    let u = w.unit(target).unwrap();
    assert_eq!(u.shield(), Some((0, 12)));
    assert_eq!(u.hp(), 284);
    assert_eq!(u.temperature(), None);
    assert_eq!(u.cooling, 0);
    assert_eq!(u.electronics(), Some((0, 10)));
    step(&mut w);
}
