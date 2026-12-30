use crate::world::*;

const ATTACKER: Player = Player(0);
const DEFENDER: Player = Player(1);

fn beam(damage: u16) -> Weapon {
    Weapon {
        rounds: 2,
        damage,
        delay: 21,
        harm: 5,
        effect: crate::world::Effect::Beam(crate::world::Beam::Electric),
        burst_hold: Some(9),
        magazine: Some(Magazine {
            capacity: 4,
            cost: 2,
            period: 40,
        }),
        ..Weapon::test_gun()
    }
}

fn vehicle(threshold: u16, recovers: bool) -> Combat {
    Combat {
        max_hp: 3000,
        armor: 100,
        travel: Travel::vehicle(2),
        weapon: Some(beam(146)),
        electronics: Some(Electronics {
            threshold,
            recovers,
        }),
        ..Combat::STOCK
    }
}

fn duel(weapon: Weapon, victim: Combat) -> (World, UnitId, UnitId) {
    let mut w = World::new(Land::arena(), 0);
    let gun = Combat {
        weapon: Some(weapon),
        ..vehicle(69, false)
    };
    let unit = w
        .spawn_profile(ATTACKER, Pos { x: 7, y: 4 }, gun, 100)
        .unwrap();
    let x = if matches!(victim.travel, Travel::Ship { .. }) {
        9
    } else {
        5
    };
    let target = w
        .spawn_profile(DEFENDER, Pos { x, y: 4 }, victim, 100)
        .unwrap();
    w.issue(ATTACKER, Command::Attack { unit, target }).unwrap();
    (w, unit, target)
}

// Resume from every phase, including the tick immediately before recovery.
fn step(w: &mut World) {
    let save = w.snapshot();
    let mut resumed = World::restore(w.land().clone(), &save).unwrap();
    assert_eq!(resumed.snapshot(), save);
    w.step().unwrap();
    resumed.step().unwrap();
    assert_eq!(resumed.snapshot(), w.snapshot());
}

#[test]
fn each_pulse_adds_damage_after_recovery() {
    let (mut w, _, target) = duel(beam(146), vehicle(137, false));
    // 72 on launch, another 72 after five ticks, then two after two ticks.
    for amount in [72, 71, 70, 69, 68, 139, 138, 139, 138, 137, 136] {
        step(&mut w);
        let victim = w.unit(target).unwrap();
        assert_eq!(victim.electronics(), Some((amount, 137)));
        assert_eq!(victim.electronics_offline(), amount > 137);
        assert_eq!(w.disabled(victim), amount > 137);
    }
    assert_eq!(w.unit(target).unwrap().hp(), 2854);
}

#[test]
fn ordinary_damage_with_the_same_harm_flags_leaves_electronics_intact() {
    let shot = Weapon {
        harm: 5,
        damage: 72,
        ..Weapon::test_gun()
    };
    let (mut w, _, target) = duel(shot, vehicle(69, false));
    step(&mut w);
    let victim = w.unit(target).unwrap();
    assert_eq!(victim.hp(), 2928);
    assert_eq!(victim.electronics(), Some((0, 69)));
    assert!(!w.disabled(victim));
}

#[test]
fn simultaneous_launches_spend_ammo_then_cancel_both_beams() {
    let (mut w, unit, target) = duel(beam(146), vehicle(69, false));
    w.issue(
        DEFENDER,
        Command::Attack {
            unit: target,
            target: unit,
        },
    )
    .unwrap();
    for damage in [72, 71, 70, 69] {
        step(&mut w);
        for (unit, target) in [(unit, target), (target, unit)] {
            let u = w.unit(unit).unwrap();
            assert_eq!(u.command(), Some(Command::Attack { unit, target }));
            assert_eq!(u.electronics(), Some((damage, 69)));
            assert_eq!(u.hp(), 2928);
            assert_eq!(u.ammo(), Some((2, 4)));
            if damage > 69 {
                assert_eq!(u.fire_check_ticks(), 0);
                assert_eq!((u.ammo_timer(), u.reload_ticks()), (40, 21));
            } else {
                assert!(!w.disabled(u));
                assert_eq!((u.ammo_timer(), u.reload_ticks()), (39, 20));
            }
        }
    }
    // No follow-up pulse at the original time or after a delayed restart.
    for _ in 0..9 {
        step(&mut w);
        assert!(w.shots().is_empty());
    }
    for id in [unit, target] {
        assert_eq!(w.unit(id).unwrap().hp(), 2928);
    }
}

#[test]
fn disabling_an_active_gun_cancels_its_remaining_pulses() {
    let (mut w, unit, target) = duel(beam(146), vehicle(137, false));
    step(&mut w);
    assert_eq!(w.unit(unit).unwrap().fire_check_ticks(), 19);
    w.issue(
        DEFENDER,
        Command::Attack {
            unit: target,
            target: unit,
        },
    )
    .unwrap();
    step(&mut w);
    let gun = w.unit(unit).unwrap();
    assert!(gun.electronics_offline());
    assert_eq!(gun.fire_check_ticks(), 0);
    // Its existing timers advance on the hit tick, then pause.
    assert_eq!((gun.ammo_timer(), gun.reload_ticks()), (39, 20));
    w.issue(DEFENDER, Command::Stop { unit: target }).unwrap();
    for _ in 0..2 {
        step(&mut w);
        let gun = w.unit(unit).unwrap();
        assert_eq!((gun.ammo_timer(), gun.reload_ticks()), (39, 20));
    }
    for _ in 0..7 {
        step(&mut w);
        assert!(!w.unit(unit).unwrap().electronics_offline());
        assert!(w.shots().is_empty());
    }
    assert_eq!(w.unit(target).unwrap().hp(), 2928);
}

#[test]
fn shield_absorbs_electrical_damage_and_pauses_recharge_while_offline() {
    let victim = Combat {
        shield: Some(Shield {
            capacity: 100,
            period: 3,
        }),
        ..vehicle(41, false)
    };
    let (mut w, _, target) = duel(beam(146), victim);
    // The second pulse penetrates for 43. The shield recovers its next
    // point at equality on tick eight, just before the last two damage.
    for (charge, timer, hp, damage) in [
        (28, 3, 3000, 0),
        (28, 2, 3000, 0),
        (28, 1, 3000, 0),
        (29, 3, 3000, 0),
        (29, 2, 3000, 0),
        (0, 1, 2957, 43),
        (0, 1, 2957, 42),
        (0, 3, 2956, 42),
        (0, 2, 2956, 41),
    ] {
        step(&mut w);
        let u = w.unit(target).unwrap();
        assert_eq!(u.shield(), Some((charge, 100)));
        assert_eq!(u.shield_timer(), timer);
        assert_eq!(u.hp(), hp);
        assert_eq!(u.electronics(), Some((damage, 41)));
        assert_eq!(w.disabled(u), damage > 41);
    }
}

#[test]
fn vehicles_and_ships_resume_a_partial_step_at_the_threshold() {
    for (travel, x, destination) in [
        (Travel::vehicle(2), 5, 4),
        (
            Travel::Ship {
                shallow: 2,
                deep: 2,
            },
            9,
            10,
        ),
    ] {
        let victim = Combat {
            travel,
            ..vehicle(69, false)
        };
        let (mut w, _, unit) = duel(beam(146), victim);
        let to = Pos {
            x: destination,
            y: 4,
        };
        let order = Command::Move { unit, to };
        w.issue(DEFENDER, order).unwrap();
        for damage in [72, 71, 70] {
            step(&mut w);
            let u = w.unit(unit).unwrap();
            assert_eq!(u.electronics(), Some((damage, 69)));
            assert_eq!(u.pos(), Pos { x, y: 4 });
            assert_eq!(u.travel_progress(), 1);
            assert_eq!(u.command(), Some(order));
        }
        step(&mut w);
        let u = w.unit(unit).unwrap();
        assert_eq!(u.electronics(), Some((69, 69)));
        assert_eq!(u.pos(), to);
        assert_eq!(u.travel_progress(), 0);
        assert_eq!(u.command(), None);
    }
}

#[test]
fn saturation_only_recovers_on_equipped_hulls() {
    for recovers in [false, true] {
        // The first pulse deals 1100 to the hull, but electronics cap at 1024.
        let (mut w, unit, target) = duel(beam(2200), vehicle(1022, recovers));
        step(&mut w);
        w.issue(ATTACKER, Command::Stop { unit }).unwrap();
        for elapsed in 0..=3 {
            let u = w.unit(target).unwrap();
            let damage = if recovers { 1024 - elapsed } else { 1024 };
            assert_eq!(u.hp(), 1900);
            assert_eq!(u.electronics(), Some((damage, 1022)));
            assert_eq!(u.electronics_permanent(), !recovers);
            assert_eq!(w.disabled(u), damage > 1022);
            step(&mut w);
        }
    }
}

#[test]
fn simultaneous_saturation_draws_only_when_neither_side_can_recover() {
    for recovers in [false, true] {
        let victim = Combat {
            weapon: Some(beam(2200)),
            ..vehicle(1022, recovers)
        };
        let (mut w, unit, target) = duel(beam(2200), victim);
        w.issue(
            DEFENDER,
            Command::Attack {
                unit: target,
                target: unit,
            },
        )
        .unwrap();
        step(&mut w);
        let save = w.snapshot();
        let resumed = World::restore(w.land().clone(), &save).unwrap();
        for game in [&w, &resumed] {
            for id in [unit, target] {
                let gun = game.unit(id).unwrap();
                assert_eq!(gun.hp(), 1900);
                assert!(gun.electronics_offline());
                assert_eq!(gun.fire_check_ticks(), 0);
            }
            assert_eq!(game.finished(), !recovers);
            assert_eq!(game.winner(), None);
        }
        if recovers {
            step(&mut w);
            step(&mut w);
            assert!(!w.disabled(w.unit(target).unwrap()));
            assert!(w.unit(unit).unwrap().electronics_permanent());
        }
    }
}

#[test]
fn a_ground_vehicle_with_only_an_anti_air_mount_can_be_disabled() {
    let victim = Combat {
        weapon: None,
        ..vehicle(69, false)
    };
    let (mut w, _, target) = duel(beam(146), victim);
    w.configure_aviation(target, None, AirWeapon::Separate(Weapon::test_gun()))
        .unwrap();
    step(&mut w);
    let u = w.unit(target).unwrap();
    assert_eq!(u.electronics(), Some((72, 69)));
    assert!(w.disabled(u));
    step(&mut w);
}

fn reject_change(w: &World, id: UnitId, edit: impl FnOnce(&mut Unit)) {
    let save = w.snapshot();
    let mut changed = World::restore(w.land().clone(), &save).unwrap();
    assert_eq!(changed.snapshot(), save);
    edit(changed.units.get_mut(&id).unwrap());
    assert!(matches!(
        World::restore(w.land().clone(), &changed.snapshot()),
        Err(Error::InvalidSnapshot)
    ));
}

#[test]
fn restore_rejects_damage_before_combat_or_on_an_unarmed_vehicle() {
    let (mut w, _, target) = duel(beam(146), vehicle(137, false));
    // A damaged starting hull has room for the point of damage, but no
    // electrical hit could have landed before the first simulation tick.
    w.set_initial_hp(target, 99).unwrap();
    reject_change(&w, target, |u| u.electronic_damage = 1);
    step(&mut w);
    assert_eq!(w.unit(target).unwrap().electronics(), Some((72, 137)));
    reject_change(&w, target, |u| u.combat.weapon = None);
}

#[test]
fn restore_bounds_damage_by_both_missing_hp_and_saturation() {
    for (attack, missing, damage) in [(146, 72, 72), (2200, 1100, 1024)] {
        let (mut w, _, target) = duel(beam(attack), vehicle(137, false));
        step(&mut w);
        let u = w.unit(target).unwrap();
        assert_eq!(u.max_hp() - u.hp(), missing);
        assert_eq!(u.electronics(), Some((damage, 137)));
        reject_change(&w, target, |u| u.electronic_damage += 1);
    }
}

#[test]
fn restore_rejects_an_offline_gun_with_an_active_fire_check() {
    let (mut w, unit, target) = duel(beam(146), vehicle(72, false));
    w.set_initial_hp(target, 99).unwrap();
    w.issue(
        DEFENDER,
        Command::Attack {
            unit: target,
            target: unit,
        },
    )
    .unwrap();
    step(&mut w);
    let gun = w.unit(target).unwrap();
    assert_eq!(gun.electronics(), Some((72, 72)));
    assert_eq!(gun.fire_check_ticks(), 19);
    assert!(gun.max_hp() - gun.hp() > 72);
    reject_change(&w, target, |u| u.electronic_damage = 73);
}

#[test]
fn restore_accepts_a_recharging_shield_only_after_electronics_recover() {
    let victim = Combat {
        shield: Some(Shield {
            capacity: 10,
            period: 2,
        }),
        ..vehicle(60, false)
    };
    let (mut w, _, target) = duel(beam(146), victim);
    for _ in 0..4 {
        step(&mut w);
    }
    let u = w.unit(target).unwrap();
    assert_eq!(u.electronics(), Some((59, 60)));
    assert_eq!(u.shield(), Some((1, 10)));
    assert_eq!(u.shield_timer(), 2);
    assert_eq!(u.max_hp() - u.hp(), 62);
    reject_change(&w, target, |u| u.electronic_damage = 61);
    step(&mut w);
}

#[test]
fn hull_repair_can_leave_more_electrical_damage_than_missing_hp() {
    let (mut w, unit, target) = duel(beam(146), vehicle(500, true));
    w.set_self_repair(target, 3).unwrap();
    w.issue(ATTACKER, Command::Stop { unit }).unwrap();
    for _ in 0..14 {
        step(&mut w);
    }
    w.issue(ATTACKER, Command::Attack { unit, target }).unwrap();
    step(&mut w);
    assert_eq!(w.units[&target].electronic_damage, 72);
    step(&mut w);
    let victim = &w.units[&target];
    assert_eq!(victim.electronic_damage, 71);
    assert_eq!(victim.max_hp() - victim.hp(), 69);
    assert_eq!(victim.independent_damage, 2);
    reject_change(&w, target, |u| u.independent_damage -= 1);
    step(&mut w);
    assert_eq!(w.units[&target].independent_damage, 1);
    step(&mut w);
    assert_eq!(w.units[&target].independent_damage, 0);
}
