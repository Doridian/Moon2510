use crate::world::*;

const RED: Player = Player(0);
const BLUE: Player = Player(1);
const TARGET: Pos = Pos { x: 4, y: 3 };

fn ion(damage: u16) -> Weapon {
    Weapon {
        effect: crate::world::Effect::Ion(crate::world::IonSpeed::Updated),
        damage,
        rounds: 1,
        delay: 20,
        harm: 5,
        burst_hold: Some(0),
        magazine: Some(Magazine {
            capacity: 2,
            cost: 1,
            period: 50,
        }),
        ..Weapon::test_gun()
    }
}

fn tank(threshold: u16, recovers: bool) -> Combat {
    Combat {
        electronics: Some(Electronics {
            threshold,
            recovers,
        }),
        weapon: Some(Weapon::test_gun()),
        max_temperature: 100,
        ..Combat::STOCK
    }
}

fn battery(damage: u16) -> (World, UnitId) {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 0);
    let profile = Combat {
        weapon: Some(ion(damage)),
        ..tank(500, false)
    };
    let gun = w
        .spawn_profile(RED, Pos { x: 3, y: 3 }, profile, 100)
        .unwrap();
    // Keep a conventional weapon in play if every ion target shuts down.
    w.spawn(RED, Pos { x: 1, y: 1 }).unwrap();
    (w, gun)
}

fn duel(damage: u16, victim: Combat) -> (World, UnitId, UnitId) {
    let (mut w, unit) = battery(damage);
    let target = w.spawn_profile(BLUE, TARGET, victim, 100).unwrap();
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    (w, unit, target)
}

fn step(w: &mut World) {
    let save = w.snapshot();
    let mut resumed = World::restore(w.land().clone(), &save).unwrap();
    assert_eq!(resumed.snapshot(), save);
    w.step().unwrap();
    resumed.step().unwrap();
    assert_eq!(resumed.snapshot(), w.snapshot());
}

#[test]
fn a_launch_cannot_already_have_damaged_electronics() {
    let (mut w, _, target) = duel(100, tank(500, false));
    step(&mut w);
    let victim = w.units.get_mut(&target).unwrap();
    victim.independent_damage = 10;
    victim.electronic_damage = 10;
    assert!(matches!(
        World::restore(w.land().clone(), &w.snapshot()),
        Err(Error::InvalidSnapshot)
    ));
}

#[test]
fn ion_reloads_on_launch_and_hits_two_ticks_later() {
    let (mut w, gun, target) = duel(100, tank(500, false));
    // Launch on tick one. The check on twelve fails during reload,
    // so the second launch is on tick 23. Impacts are on 3 and 25.
    for tick in 1u8..=25 {
        step(&mut w);
        let shooter = w.unit(gun).unwrap();
        let victim = w.unit(target).unwrap();
        assert!(shooter.ion_weapon());
        assert!(!shooter.sustaining_beam());
        let elapsed = (tick - 1) % 22;
        assert_eq!(shooter.reload_ticks(), 20u8.saturating_sub(elapsed));
        assert_eq!(shooter.fire_check_ticks(), 10 - elapsed % 11);
        assert_eq!(shooter.ammo(), Some((u16::from(tick < 23), 2)));
        assert_eq!(shooter.ammo_timer(), 51 - u16::from(tick));
        let damage = match tick {
            1 | 2 => 0,
            3..=24 => 1003 - u16::from(tick),
            _ => 1024,
        };
        assert_eq!(victim.electronics(), Some((damage, 500)));
        assert_eq!(victim.temperature(), Some((0, 100)));
        assert_eq!(victim.hp(), victim.max_hp());
    }
    assert!(w.unit(target).unwrap().electronics_permanent());
    step(&mut w);
}

#[test]
fn shield_absorption_precedes_the_tenfold_electronics_damage() {
    for (capacity, charge, damage) in [(125, 25, 0u16), (100, 0, 0), (99, 0, 10), (70, 0, 300)] {
        let victim = Combat {
            armor: 100,
            shield: Some(Shield {
                capacity,
                period: 3,
            }),
            ..tank(300, false)
        };
        let (mut w, _, target) = duel(100, victim);
        for _ in 0..2 {
            step(&mut w);
            let u = w.unit(target).unwrap();
            assert_eq!(u.shield(), Some((capacity, capacity)));
            assert_eq!(u.shield_timer(), 0);
            assert_eq!(u.electronics(), Some((0, 300)));
        }
        step(&mut w);
        let u = w.unit(target).unwrap();
        assert_eq!(u.shield(), Some((charge, capacity)));
        assert_eq!(u.shield_timer(), 3);
        assert_eq!(u.electronics(), Some((damage, 300)));
        assert!(!w.disabled(u));
        assert_eq!(u.hp(), u.max_hp());
        for _ in 0..3 {
            step(&mut w);
        }
        let u = w.unit(target).unwrap();
        assert_eq!(u.shield(), Some((charge + 1, capacity)));
        assert_eq!(u.electronics(), Some((damage.saturating_sub(3), 300)));
        step(&mut w);
    }
}

#[test]
fn saturated_electronics_recover_only_on_capable_hulls() {
    for recovers in [false, true] {
        let (mut w, _, target) = duel(500, tank(1022, recovers));
        for _ in 0..2 {
            step(&mut w);
            assert_eq!(w.unit(target).unwrap().electronics(), Some((0, 1022)));
        }
        for elapsed in 0..=3 {
            step(&mut w);
            let u = w.unit(target).unwrap();
            let damage = if recovers { 1024 - elapsed } else { 1024 };
            assert_eq!(u.electronics(), Some((damage, 1022)));
            assert_eq!(u.electronics_permanent(), !recovers);
            assert_eq!(w.disabled(u), damage > 1022);
            assert_eq!(u.hp(), u.max_hp());
        }
    }
}

#[test]
fn ion_damage_only_accounts_for_the_remaining_room_after_an_electric_hit() {
    let (mut w, cannon) = battery(500);
    let target = w.spawn_profile(BLUE, TARGET, tank(500, true), 100).unwrap();
    let electric = Combat {
        weapon: Some(Weapon {
            effect: Effect::Beam(Beam::Electric),
            harm: 5,
            burst_hold: Some(9),
            damage: 146,
            rounds: 2,
            delay: 21,
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    };
    let unit = w
        .spawn_profile(RED, Pos { x: 4, y: 2 }, electric, 100)
        .unwrap();
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    step(&mut w);
    w.issue(RED, Command::Stop { unit }).unwrap();
    w.issue(
        RED,
        Command::Attack {
            unit: cannon,
            target,
        },
    )
    .unwrap();
    for damage in [71, 70] {
        step(&mut w);
        let u = w.unit(target).unwrap();
        assert_eq!(u.electronics(), Some((damage, 500)));
        assert_eq!(u.independent_damage, 0);
    }
    step(&mut w);
    // The electric hit cost 72 HP. Three points recovered before impact.
    let u = w.unit(target).unwrap();
    assert_eq!(u.max_hp() - u.hp(), 72);
    assert_eq!(u.electronics(), Some((1024, 500)));
    assert_eq!(u.independent_damage, 955);
    for invalid in [951, 1025] {
        let mut bad = w.clone();
        bad.units.get_mut(&target).unwrap().independent_damage = invalid;
        assert!(matches!(
            World::restore(w.land().clone(), &bad.snapshot()),
            Err(Error::InvalidSnapshot)
        ));
    }
    step(&mut w);
    let u = w.unit(target).unwrap();
    assert_eq!(u.electronics(), Some((1023, 500)));
    assert_eq!(u.independent_damage, 954);
}

#[test]
fn simultaneous_ion_fire_disables_both_guns_after_spending_ammunition() {
    let other = Combat {
        weapon: Some(ion(100)),
        ..tank(500, false)
    };
    let (mut w, unit, target) = duel(100, other);
    w.issue(
        BLUE,
        Command::Attack {
            unit: target,
            target: unit,
        },
    )
    .unwrap();
    for elapsed in 0u8..2 {
        step(&mut w);
        for id in [unit, target] {
            let u = w.unit(id).unwrap();
            assert_eq!(u.electronics(), Some((0, 500)));
            assert_eq!(u.fire_check_ticks(), 10 - elapsed);
            assert_eq!(u.reload_ticks(), 20 - elapsed);
            assert_eq!(u.ammo(), Some((1, 2)));
        }
    }
    for damage in [1000, 999] {
        step(&mut w);
        for id in [unit, target] {
            let u = w.unit(id).unwrap();
            assert_eq!(u.hp(), u.max_hp());
            assert_eq!(u.electronics(), Some((damage, 500)));
            assert!(w.disabled(u));
            assert_eq!(u.fire_check_ticks(), 0);
            assert_eq!(u.ammo(), Some((1, 2)));
            // Both clocks advance on the collision tick, then freeze.
            assert_eq!((u.ammo_timer(), u.reload_ticks()), (48, 18));
        }
    }
}

#[test]
fn unarmed_vehicles_aircraft_and_factories_only_lose_shield_charge() {
    let unarmed = Combat {
        shield: Some(Shield {
            capacity: 40,
            period: 2,
        }),
        weapon: None,
        ..tank(50, false)
    };
    for kind in ["unarmed", "aircraft", "factory"] {
        let (mut w, unit) = battery(500);
        let target = match kind {
            "factory" => {
                let id = w.spawn_factory(BLUE, TARGET).unwrap();
                w.set_initial_profile(id, unarmed, 100).unwrap();
                id
            }
            "aircraft" => {
                let flying = Combat {
                    travel: Travel::vehicle(2),
                    weapon: Some(Weapon::test_gun()),
                    ..unarmed
                };
                let id = w.spawn_profile(BLUE, TARGET, flying, 100).unwrap();
                w.configure_aviation(id, Some(false), AirWeapon::None)
                    .unwrap();
                id
            }
            _ => w.spawn_profile(BLUE, TARGET, unarmed, 100).unwrap(),
        };
        w.issue(RED, Command::Attack { unit, target }).unwrap();
        for _ in 0..2 {
            step(&mut w);
            assert_eq!(w.unit(target).unwrap().shield(), Some((40, 40)));
        }
        step(&mut w);
        let victim = w.unit(target).unwrap();
        // Ground-only ions may hit an aircraft before takeoff.
        assert!(!victim.airborne());
        assert_eq!(victim.is_aircraft(), kind == "aircraft");
        assert_eq!(victim.hp(), victim.max_hp());
        assert_eq!(victim.shield(), Some((0, 40)));
        assert_eq!(victim.electronics(), None);
        assert!(!w.disabled(victim));
        if kind == "aircraft" {
            w.issue(
                BLUE,
                Command::Move {
                    unit: target,
                    to: Pos { x: 5, y: 3 },
                },
            )
            .unwrap();
        }
        step(&mut w);
        if kind == "aircraft" {
            assert!(w.unit(target).unwrap().airborne());
            assert!(!w.unit(unit).unwrap().can_attack(w.unit(target).unwrap()));
        }
        step(&mut w);
        assert_eq!(w.unit(target).unwrap().shield(), Some((1, 40)));
    }
}

#[test]
fn taking_off_after_launch_exposes_the_ground_vehicle_behind_the_aircraft() {
    let (mut w, unit) = battery(100);
    let plane = Combat {
        shield: Some(Shield {
            capacity: 40,
            period: 2,
        }),
        travel: Travel::vehicle(2),
        ..tank(50, false)
    };
    let target = w.spawn_profile(BLUE, TARGET, plane, 100).unwrap();
    w.configure_aviation(target, Some(false), AirWeapon::None)
        .unwrap();
    let behind = w
        .spawn_profile(BLUE, Pos { x: 5, y: 3 }, tank(500, false), 100)
        .unwrap();
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    step(&mut w);
    assert_eq!(w.unit(unit).unwrap().ammo(), Some((1, 2)));
    w.issue(
        BLUE,
        Command::Move {
            unit: target,
            to: Pos { x: 4, y: 5 },
        },
    )
    .unwrap();
    // The aircraft rises over the original aim tile. The shot crosses
    // that tile at age two and reaches the next one at age five.
    for age in 1..=5 {
        step(&mut w);
        let plane = w.unit(target).unwrap();
        assert!(plane.airborne());
        assert_eq!(plane.pos(), TARGET);
        assert_eq!(plane.shield(), Some((40, 40)));
        assert_eq!(w.unit(unit).unwrap().command(), None);
        let victim = w.unit(behind).unwrap();
        assert_eq!(victim.hp(), victim.max_hp());
        assert_eq!(
            victim.electronics(),
            Some((if age == 5 { 1000 } else { 0 }, 500))
        );
    }
    step(&mut w);
    assert_eq!(w.unit(behind).unwrap().electronics(), Some((999, 500)));
}

#[test]
fn ion_only_skirmish_cannot_turn_a_shutdown_into_a_kill() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 0);
    let profile = Combat {
        weapon: Some(ion(100)),
        ..tank(500, false)
    };
    let gun = w
        .spawn_profile(RED, Pos { x: 3, y: 3 }, profile, 100)
        .unwrap();
    w.spawn_profile(BLUE, TARGET, profile, 100).unwrap();
    for mount in [AirWeapon::Shared, AirWeapon::Separate(ion(100))] {
        assert_eq!(
            w.configure_aviation(gun, None, mount),
            Err(Error::InvalidProfile)
        );
    }
    assert!(w.finished());
    assert_eq!(w.winner(), None);
    let mut resumed = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    assert!(resumed.finished());
    resumed.spawn(BLUE, Pos { x: 6, y: 6 }).unwrap();
    assert!(!resumed.finished());
}

#[test]
fn original_and_updated_ion_travel_survive_midflight_saves() {
    use IonSpeed::{Original, Updated};
    for (speed, other, impact) in [(Original, Updated, 11), (Updated, Original, 9)] {
        let (mut w, unit) = battery(100);
        let set_speed = |w: &mut World, speed| {
            let shooter = w.units.get_mut(&unit).unwrap();
            shooter.combat.weapon.as_mut().unwrap().effect = Effect::Ion(speed);
        };
        set_speed(&mut w, speed);
        let target = w
            .spawn_profile(BLUE, Pos { x: 6, y: 3 }, tank(500, false), 100)
            .unwrap();
        w.issue(RED, Command::Attack { unit, target }).unwrap();
        for tick in 1..=impact {
            step(&mut w);
            assert_eq!(
                w.units[&target].independent_damage > 0,
                tick == impact,
                "{speed:?} at {tick}"
            );
            if tick == 5 {
                let mut forged = w.clone();
                set_speed(&mut forged, other);
                assert!(matches!(
                    World::restore(w.land().clone(), &forged.snapshot()),
                    Err(Error::InvalidSnapshot)
                ));
            }
        }
    }
}

// An ion gun only works on electronics. Automatic fire has to leave alone
// what it cannot shut down, or an advance ends at the first building.
#[test]
fn an_advance_passes_targets_an_ion_gun_cannot_shut_down() {
    let to = Pos { x: 3, y: 12 };
    for patrol in [false, true] {
        for victim in [Combat::STOCK, tank(500, false)] {
            let armed = victim.electronics.is_some();
            let (mut w, unit) = battery(500);
            let target = w.spawn_profile(BLUE, TARGET, victim, 100).unwrap();
            let order = if patrol {
                Command::Patrol { unit, to }
            } else {
                Command::AttackMove { unit, to }
            };
            w.issue(RED, order).unwrap();
            let start = w.unit(unit).unwrap().pos();
            step(&mut w);
            // It stops for a working tank, and only until that one is out.
            assert_eq!(w.unit(unit).unwrap().pos() == start, armed);
            for _ in 0..60 {
                step(&mut w);
            }
            assert_ne!(w.unit(unit).unwrap().pos(), start, "{order:?}");
            assert_eq!(w.disabled(w.unit(target).unwrap()), armed);
            assert_eq!(
                w.unit(target).unwrap().hp(),
                w.unit(target).unwrap().max_hp()
            );
        }
    }
}

#[test]
fn an_explicit_ion_attack_still_fires_at_anything() {
    let (mut w, unit, target) = duel(500, Combat::STOCK);
    step(&mut w);
    assert_eq!(w.unit(unit).unwrap().ammo(), Some((1, 2)));
    assert_eq!(
        w.unit(unit).unwrap().command(),
        Some(Command::Attack { unit, target })
    );
}
