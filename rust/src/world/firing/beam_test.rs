use crate::world::*;

const LC: Player = Player(0);
const ENEMY: Player = Player(1);

fn duel(shield: Option<Shield>) -> (World, UnitId, UnitId) {
    // Empty on launch, still empty when the next firing check runs.
    beam_duel(shield, Beam::Electric, 2)
}

fn beam_profile(beam: Beam, capacity: u16) -> Combat {
    let hold = beam.firing_hold();
    Combat {
        sight: 1,
        weapon: Some(Weapon {
            effect: Effect::Beam(beam),
            burst_hold: Some(hold),
            delay: 12 + hold,
            range: 8.into(),
            harm: 5,
            damage: 146,
            rounds: 2,
            magazine: Some(Magazine {
                capacity,
                cost: 2,
                period: 40,
            }),
        }),
        ..Combat::STOCK
    }
}

fn beam_duel(shield: Option<Shield>, beam: Beam, capacity: u16) -> (World, UnitId, UnitId) {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 0);
    let gun = beam_profile(beam, capacity);
    let armor = Combat {
        max_hp: 300,
        armor: 100,
        shield,
        ..Combat::STOCK
    };
    let unit = w.spawn_profile(LC, Pos { x: 3, y: 3 }, gun, 100).unwrap();
    let target = w
        .spawn_profile(ENEMY, Pos { x: 4, y: 3 }, armor, 100)
        .unwrap();
    w.issue(LC, Command::Attack { unit, target }).unwrap();
    (w, unit, target)
}

// Check every transition against an independent continuation from a save.
fn step(w: &mut World) {
    let before = w.snapshot();
    let mut restored = World::restore(w.land().clone(), &before).unwrap();
    assert_eq!(restored.snapshot(), before);
    w.step().unwrap();
    restored.step().unwrap();
    assert_eq!(restored.snapshot(), w.snapshot());
}

fn check_visuals(w: &World, layer: Layer, expected: &[(Pos, Pos, Option<Beam>)]) {
    let actual: Vec<_> = w.visual_shots(layer).collect();
    assert_eq!(actual, expected);
    assert!(
        actual
            .iter()
            .map(|&(a, b, _)| (a, b))
            .eq(w.shots_on(layer).iter().copied())
    );
}

#[test]
fn visual_beams_follow_pulses_and_restart_empty_after_restore() {
    for (beam, pulses) in [
        (Beam::Electric, &[0, 5, 7][..]),
        (Beam::Thermal, &[0, 5, 10, 15, 19][..]),
    ] {
        let (mut w, unit, target) = beam_duel(None, beam, 2);
        let from = w.unit(unit).unwrap().pos();
        let to = w.unit(target).unwrap().pos();
        for age in 0..=20 {
            step(&mut w);
            if pulses.contains(&age) {
                check_visuals(&w, Layer::Surface, &[(from, to, Some(beam))]);
                let saved = w.snapshot();
                let restored = World::restore(w.land().clone(), &saved).unwrap();
                check_visuals(&restored, Layer::Surface, &[]);
                assert_eq!(restored.snapshot(), saved);
            } else {
                check_visuals(&w, Layer::Surface, &[]);
            }
            check_visuals(&w, Layer::Tunnel, &[]);
        }
    }
}

#[test]
fn visual_shots_keep_types_in_firing_order_across_layers_and_casualties() {
    let gate = Pos { x: 3, y: 3 };
    let to = Pos { x: 4, y: 3 };
    let land = Land::flat(16, 16)
        .unwrap()
        .with_tunnel(3, 3)
        .with_tunnel(4, 3);
    let mut w = World::new(land, 0);
    w.setup_tunnels(&[gate]).unwrap();
    let counter = Combat {
        weapon: Some(Weapon {
            damage: 200,
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    };
    let target = w.spawn_profile(ENEMY, to, counter, 100).unwrap();
    let below = w.spawn_tunnel(ENEMY, to).unwrap();
    let direct = Combat {
        weapon: Some(Weapon::test_gun()),
        ..Combat::STOCK
    };
    let thermal = beam_profile(Beam::Thermal, 2);
    let electric = beam_profile(Beam::Electric, 2);
    let left = Pos { x: 3, y: 2 };
    let middle = Pos { x: 4, y: 2 };
    let right = Pos { x: 5, y: 2 };
    let back = Pos { x: 4, y: 4 };
    let first = w.spawn_profile(LC, left, direct, 100).unwrap();
    let second = w.spawn_profile(LC, middle, electric, 100).unwrap();
    let tunnel = w.spawn_profile(LC, gate, thermal, 100).unwrap();
    let third = w.spawn_profile(LC, right, direct, 100).unwrap();
    let fourth = w.spawn_profile(LC, back, thermal, 100).unwrap();
    w.issue(
        LC,
        Command::Enter {
            unit: tunnel,
            to: gate,
        },
    )
    .unwrap();
    step(&mut w);
    // Neither end of the electric shot survives this tick.
    w.issue(
        ENEMY,
        Command::Attack {
            unit: target,
            target: second,
        },
    )
    .unwrap();
    for unit in [first, second, third, fourth] {
        w.issue(LC, Command::Attack { unit, target }).unwrap();
    }
    w.issue(
        LC,
        Command::Attack {
            unit: tunnel,
            target: below,
        },
    )
    .unwrap();
    step(&mut w);
    assert!(w.unit(target).is_none());
    assert!(w.unit(second).is_none());
    assert!(w.unit(below).is_some());
    check_visuals(
        &w,
        Layer::Surface,
        &[
            (to, middle, None),
            (left, to, None),
            (middle, to, Some(Beam::Electric)),
            (right, to, None),
            (back, to, Some(Beam::Thermal)),
        ],
    );
    check_visuals(&w, Layer::Tunnel, &[(gate, to, Some(Beam::Thermal))]);
    let restored = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    step(&mut w);
    for layer in [Layer::Surface, Layer::Tunnel] {
        check_visuals(&restored, layer, &[]);
        check_visuals(&w, layer, &[]);
    }
}

#[test]
fn lcwhl2_splits_each_round_and_spends_ammo_only_on_launch() {
    let (mut w, unit, target) = duel(None);
    // Each 73-point round contributes 36, 36 and 1. The final two
    // points would disappear if the volley were divided as a whole.
    for elapsed in 0u8..=31 {
        w.issue(LC, Command::Attack { unit, target }).unwrap();
        step(&mut w);
        let damage = match elapsed {
            0..=4 => 72,
            5..=6 => 144,
            _ => 146,
        };
        assert_eq!(w.unit(target).unwrap().hp(), 300 - damage);
        let gun = w.unit(unit).unwrap();
        assert_eq!(gun.ammo(), Some((0, 2)));
        assert_eq!(gun.ammo_timer(), 40 - u16::from(elapsed));
        assert_eq!(gun.reload_ticks(), 21u8.saturating_sub(elapsed));
    }
}

fn promotion_on_launch() -> (World, UnitId, UnitId) {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 0);
    let unit = w
        .spawn_profile(LC, Pos { x: 3, y: 3 }, beam_profile(Beam::Electric, 4), 100)
        .unwrap();
    let blocker = w
        .spawn_profile(ENEMY, Pos { x: 4, y: 3 }, Combat::STOCK, 25)
        .unwrap();
    let armor = Combat {
        max_hp: 300,
        armor: 100,
        ..Combat::STOCK
    };
    let target = w
        .spawn_profile(ENEMY, Pos { x: 5, y: 3 }, armor, 100)
        .unwrap();
    w.issue(LC, Command::Attack { unit, target }).unwrap();
    step(&mut w);
    assert!(w.unit(blocker).is_none());
    assert_eq!(w.unit(unit).unwrap().rank(), 1);
    (w, unit, target)
}

#[test]
fn promotion_on_interception_changes_only_the_next_beam() {
    let (mut w, unit, target) = promotion_on_launch();
    for age in 0..=40 {
        let gun = w.unit(unit).unwrap();
        // The first beam still owes 36 + 1 per round. The second launches
        // after a failed reload check and pays two even halves of 40.
        let hp = match age {
            0..=4 => 300,
            5..=6 => 228,
            7..=30 => 226,
            31..=35 => 146,
            _ => 66,
        };
        assert_eq!(w.unit(target).unwrap().hp(), hp, "beam age {age}");
        assert_eq!(gun.sustaining_beam(), age < 7 || (31..36).contains(&age));
        match age {
            0 => assert_eq!(gun.reload_ticks(), 21),
            20 | 40 => assert_eq!(gun.fire_check_ticks(), 10),
            31 => assert_eq!(gun.reload_ticks(), 20),
            _ => {}
        }
        if let Some(check) = gun.check {
            assert_eq!(check.rank, u8::from((31..40).contains(&age)));
        }
        step(&mut w);
    }
}

#[test]
fn restore_rejects_unearned_or_mistimed_beam_ranks() {
    let (mut w, unit, _) = promotion_on_launch();
    let forged = |world: &World, rank, ticks| {
        let mut bad = world.clone();
        let gun = bad.units.get_mut(&unit).unwrap();
        gun.check.as_mut().unwrap().rank = rank;
        let Role::Vehicle { reload, .. } = &mut gun.role else {
            unreachable!()
        };
        *reload = ticks;
        assert!(World::restore(bad.land().clone(), &bad.snapshot()).is_err());
    };
    // Even a matching reload cannot let the first pulse use its own kill.
    forged(&w, 1, 20);
    let mut stopped = w.clone();
    stopped.issue(LC, Command::Stop { unit }).unwrap();
    assert_eq!(stopped.unit(unit).unwrap().reload_ticks(), 12);
    let Role::Vehicle { reload, .. } = &mut stopped.units.get_mut(&unit).unwrap().role else {
        unreachable!()
    };
    *reload = 11;
    assert!(World::restore(stopped.land().clone(), &stopped.snapshot()).is_err());
    for _ in 0..31 {
        step(&mut w);
    }
    assert_eq!(w.unit(unit).unwrap().check.unwrap().rank, 1);
    forged(&w, 0, 20);
    forged(&w, 2, 19);
    forged(&w, u8::MAX, 12);
    w.issue(LC, Command::Stop { unit }).unwrap();
    assert_eq!(w.unit(unit).unwrap().reload_ticks(), 11);
    step(&mut w);
}

#[test]
fn shield_recharges_between_pulses_and_excess_bypasses_full_armor() {
    let (mut w, _, target) = duel(Some(Shield {
        capacity: 100,
        period: 3,
    }));
    // One shield point returns before the second pulse and another
    // before the remainder. Only 43 + 1 points reach the hull.
    for (charge, hp) in [
        (28, 300),
        (28, 300),
        (28, 300),
        (29, 300),
        (29, 300),
        (0, 257),
        (1, 257),
        (0, 256),
    ] {
        step(&mut w);
        let victim = w.unit(target).unwrap();
        assert_eq!(victim.shield(), Some((charge, 100)));
        assert_eq!(victim.hp(), hp);
    }
}

#[test]
fn stopping_or_switching_drops_unpaid_damage_instead_of_redirecting_it() {
    for switch in [false, true] {
        let (mut w, unit, target) = duel(None);
        let other = w.spawn(ENEMY, Pos { x: 5, y: 3 }).unwrap();
        let full = w.unit(other).unwrap().hp();
        let until = if switch { 6 } else { 5 };
        for _ in 0..until {
            step(&mut w);
        }
        let command = if switch {
            Command::Attack {
                unit,
                target: other,
            }
        } else {
            Command::Stop { unit }
        };
        w.issue(LC, command).unwrap();
        let gun = w.unit(unit).unwrap();
        assert_eq!(gun.fire_check_ticks(), 0);
        assert_eq!(gun.reload_ticks(), if switch { 7 } else { 8 });
        assert_eq!(gun.ammo(), Some((0, 2)));
        for _ in until..10 {
            step(&mut w);
        }
        assert_eq!(w.unit(target).unwrap().hp(), if switch { 156 } else { 228 });
        assert_eq!(w.unit(other).unwrap().hp(), full);
        assert_eq!(w.unit(unit).unwrap().reload_ticks(), 3);
    }
}

#[test]
fn electric_retarget_can_fire_on_the_next_check_after_base_reload() {
    for (at, intercepted) in [(Pos { x: 5, y: 3 }, true), (Pos { x: 3, y: 5 }, false)] {
        let (mut w, unit, target) = beam_duel(None, Beam::Electric, 4);
        // The first target can now intercept a shot at the next one.
        let other = w.spawn(ENEMY, at).unwrap();
        let full = w.unit(other).unwrap().hp();
        for _ in 0..5 {
            step(&mut w);
        }
        w.issue(
            LC,
            Command::Attack {
                unit,
                target: other,
            },
        )
        .unwrap();
        assert_eq!(w.unit(unit).unwrap().reload_ticks(), 8);
        // The new target fails a reload check on tick 6, then waits ten ticks.
        for _ in 6..=16 {
            step(&mut w);
            assert_eq!(w.unit(other).unwrap().hp(), full);
            assert_eq!(w.unit(unit).unwrap().ammo(), Some((2, 4)));
        }
        step(&mut w);
        assert_eq!(
            w.unit(target).unwrap().hp(),
            if intercepted { 156 } else { 228 }
        );
        assert_eq!(
            w.unit(other).unwrap().hp(),
            if intercepted { full } else { full - 72 }
        );
        let gun = w.unit(unit).unwrap();
        assert_eq!(gun.ammo(), Some((0, 4)));
        assert_eq!(gun.ammo_timer(), 24);
        assert_eq!(gun.reload_ticks(), 21);
        step(&mut w);
    }
}

#[test]
fn stopping_a_thermal_beam_after_base_reload_leaves_the_gun_ready() {
    let (mut w, unit, target) = beam_duel(None, Beam::Thermal, 4);
    for _ in 0..15 {
        step(&mut w);
    }
    assert_eq!(w.unit(unit).unwrap().reload_ticks(), 19);
    w.issue(LC, Command::Stop { unit }).unwrap();
    let gun = w.unit(unit).unwrap();
    assert_eq!(gun.reload_ticks(), 0);
    assert_eq!(gun.fire_check_ticks(), 0);
    assert_eq!(gun.ammo(), Some((2, 4)));
    let hp = w.unit(target).unwrap().hp();
    step(&mut w);
    assert_eq!(w.unit(target).unwrap().hp(), hp);
    w.issue(LC, Command::Attack { unit, target }).unwrap();
    step(&mut w);
    assert_eq!(w.unit(target).unwrap().hp(), hp - 28);
    assert_eq!(w.unit(unit).unwrap().ammo(), Some((0, 4)));
    assert_eq!(w.unit(unit).unwrap().reload_ticks(), 33);
}

#[test]
fn rejected_and_identical_attacks_preserve_the_live_beam() {
    let (mut w, unit, target) = duel(None);
    step(&mut w);
    let before = w.snapshot();
    assert_eq!(
        w.issue(LC, Command::Attack { unit, target: unit }),
        Err(Error::FriendlyTarget)
    );
    assert_eq!(w.snapshot(), before);
    w.issue(LC, Command::Attack { unit, target }).unwrap();
    assert_eq!(w.snapshot(), before);
}

#[test]
fn stopping_only_removes_the_hold_while_the_weapon_is_still_firing() {
    // Tick 9 is still in the hold even though all damage is paid.
    // Tick 10 ends it. Tick 21 fails a check with an empty magazine.
    for (ticks, skip, before, after) in [(9, 11, 13, 4), (10, 10, 12, 12), (21, 10, 1, 1)] {
        let (mut w, unit, _) = duel(None);
        for _ in 0..ticks {
            step(&mut w);
        }
        let gun = w.unit(unit).unwrap();
        assert_eq!(gun.fire_check_ticks(), skip);
        assert_eq!(gun.reload_ticks(), before);
        w.issue(LC, Command::Stop { unit }).unwrap();
        assert_eq!(w.unit(unit).unwrap().reload_ticks(), after);
        step(&mut w);
    }
}

#[test]
fn target_leaving_range_does_not_shorten_the_reload() {
    let (mut w, unit, target) = duel(None);
    let gun = w.units.get_mut(&unit).unwrap();
    gun.combat.weapon.as_mut().unwrap().range = 1.into();
    step(&mut w);
    w.issue(
        ENEMY,
        Command::Move {
            unit: target,
            to: Pos { x: 5, y: 3 },
        },
    )
    .unwrap();
    step(&mut w);
    let gun = w.unit(unit).unwrap();
    assert!(!gun.reaches_target_from(gun.pos(), w.unit(target).unwrap()));
    assert_eq!(gun.fire_check_ticks(), 0);
    assert_eq!(gun.reload_ticks(), 20);
    // A chase can retain the ordinary countdown, never a live pulse.
    let mut forged = w.clone();
    forged.units.get_mut(&unit).unwrap().check = Some(FireCheck {
        target,
        separate: false,
        skip: 18,
        rank: 0,
    });
    assert!(World::restore(forged.land().clone(), &forged.snapshot()).is_err());
    step(&mut w);
}

#[test]
fn target_leaving_sight_ends_the_beam_while_still_in_range() {
    let (mut w, unit, target) = duel(None);
    w.enable_fog().unwrap();
    step(&mut w);
    w.issue(
        ENEMY,
        Command::Move {
            unit: target,
            to: Pos { x: 10, y: 3 },
        },
    )
    .unwrap();
    for _ in 0..8 {
        step(&mut w);
    }
    let gun = w.unit(unit).unwrap();
    let victim = w.unit(target).unwrap();
    assert!(gun.reaches_target_from(gun.pos(), victim));
    assert!(!w.visible_unit(LC, victim));
    assert_eq!(victim.hp(), 228);
    assert_eq!(gun.command(), None);
    assert_eq!(gun.fire_check_ticks(), 0);
    assert_eq!(gun.reload_ticks(), 13);
}

#[test]
fn destroyed_gun_cannot_finish_an_earlier_beam() {
    let (mut w, unit, target) = duel(None);
    // Keep combat running after the shooter dies.
    w.spawn(LC, Pos { x: 1, y: 7 }).unwrap();
    let counter = Combat {
        weapon: Some(Weapon {
            damage: 200,
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    };
    let enemy = w
        .spawn_profile(ENEMY, Pos { x: 3, y: 2 }, counter, 100)
        .unwrap();
    step(&mut w);
    w.issue(
        ENEMY,
        Command::Attack {
            unit: enemy,
            target: unit,
        },
    )
    .unwrap();
    step(&mut w);
    assert!(w.unit(unit).is_none());
    assert!(!w.finished());
    for _ in 0..7 {
        step(&mut w);
    }
    assert_eq!(w.unit(target).unwrap().hp(), 228);
}

#[test]
fn second_pulse_kills_target_and_clears_the_remaining_burst() {
    let (mut w, unit, target) = duel(None);
    w.set_initial_hp(target, 25).unwrap();
    let other = w.spawn(ENEMY, Pos { x: 5, y: 3 }).unwrap();
    for _ in 0..5 {
        step(&mut w);
    }
    assert_eq!(w.unit(target).unwrap().hp(), 3);
    step(&mut w);
    assert!(w.unit(target).is_none());
    let gun = w.unit(unit).unwrap();
    assert_eq!(gun.command(), None);
    assert_eq!(gun.fire_check_ticks(), 0);
    let full = w.unit(other).unwrap().hp();
    w.issue(
        LC,
        Command::Attack {
            unit,
            target: other,
        },
    )
    .unwrap();
    for _ in 0..3 {
        step(&mut w);
    }
    assert_eq!(w.unit(other).unwrap().hp(), full);
}

#[test]
fn a_failed_beam_check_cannot_date_back_to_the_first_possible_launch() {
    for ((mut w, unit, _), skip, delay) in [
        (duel(None), 19, 21),
        (beam_duel(None, Beam::Thermal, 4), 31, 33),
    ] {
        for age in 0..10 {
            step(&mut w);
            let gun = w.unit(unit).unwrap();
            assert_eq!(gun.reload_ticks(), delay - age);
            assert_eq!(gun.fire_check_ticks(), skip - age);
            // A failed check would count down from ten. Even reducing the
            // reload by one cannot supply the earlier launch it requires.
            let mut bad = w.clone();
            let gun = bad.units.get_mut(&unit).unwrap();
            gun.check.as_mut().unwrap().skip = 10 - age;
            let Role::Vehicle { reload, .. } = &mut gun.role else {
                unreachable!()
            };
            *reload = delay - 1 - age;
            assert!(
                World::restore(w.land().clone(), &bad.snapshot()).is_err(),
                "delay {delay}, tick {}",
                w.tick()
            );
        }
    }
}

#[test]
fn interrupted_launch_keeps_its_base_reload_and_allows_a_failed_retarget_check() {
    let (mut w, unit, _) = beam_duel(None, Beam::Electric, 4);
    let target = w.spawn(ENEMY, Pos { x: 5, y: 3 }).unwrap();
    step(&mut w);
    w.issue(LC, Command::Stop { unit }).unwrap();
    let gun = w.unit(unit).unwrap();
    assert_eq!((gun.fire_check_ticks(), gun.reload_ticks()), (0, 12));
    assert_eq!(gun.ammo(), Some((2, 4)));
    assert_eq!(gun.ammo_timer(), 40);
    let saved = w.snapshot();
    let mut resumed = World::restore(w.land().clone(), &saved).unwrap();
    assert_eq!(resumed.snapshot(), saved);

    // There is still enough ammo for another shot, but the first one's
    // magazine debit proves the gun cannot already be ready on tick one.
    let Role::Vehicle { reload, .. } = &mut w.units.get_mut(&unit).unwrap().role else {
        unreachable!()
    };
    *reload = 0;
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());

    resumed.issue(LC, Command::Attack { unit, target }).unwrap();
    step(&mut resumed);
    let gun = resumed.unit(unit).unwrap();
    assert_eq!((gun.fire_check_ticks(), gun.reload_ticks()), (10, 11));
    assert_eq!(gun.ammo(), Some((2, 4)));
    assert!(resumed.shots().is_empty());
    step(&mut resumed);
    assert_eq!(resumed.unit(unit).unwrap().fire_check_ticks(), 9);
}

#[test]
fn restore_rejects_malformed_beams_and_premature_pulses() {
    let (mut world, gun, _) = duel(None);
    step(&mut world);
    // Tick one cannot already be five ticks into a burst, even if
    // the forged reload and fire-check countdown agree with each other.
    let mut hidden = world.clone();
    hidden
        .units
        .get_mut(&gun)
        .unwrap()
        .check
        .as_mut()
        .unwrap()
        .skip = 10;
    assert!(World::restore(hidden.land().clone(), &hidden.snapshot()).is_err());
    let mut early = world.clone();
    let unit = early.units.get_mut(&gun).unwrap();
    unit.check.as_mut().unwrap().skip -= 5;
    let Role::Vehicle { reload, .. } = &mut unit.role else {
        unreachable!()
    };
    *reload -= 5;
    assert!(World::restore(early.land().clone(), &early.snapshot()).is_err());
    for (hold, harm) in [(None, 5), (Some(8), 5), (Some(9), 4), (Some(9), 0x85)] {
        let mut invalid = world.clone();
        let unit = invalid.units.get_mut(&gun).unwrap();
        unit.check = None;
        let weapon = unit.combat.weapon.as_mut().unwrap();
        weapon.burst_hold = hold;
        weapon.harm = harm;
        assert!(World::restore(invalid.land().clone(), &invalid.snapshot()).is_err());
    }
}

#[test]
fn restore_checks_the_whole_ammunition_cost_of_a_live_beam() {
    let (mut world, gun, _) = duel(None);
    for age in 0..=8 {
        step(&mut world);
        for (rounds, timer) in [(2, 0), (1, 40), (0, 39 - age)] {
            let mut invalid = world.clone();
            let u = invalid.units.get_mut(&gun).unwrap();
            u.rounds = rounds;
            u.ammo_ticks = timer;
            assert!(World::restore(invalid.land().clone(), &invalid.snapshot()).is_err());
        }
    }
    // A fast magazine may refill completely before the final pulse.
    let (mut fast, unit, _) = duel(None);
    let w = fast
        .units
        .get_mut(&unit)
        .unwrap()
        .combat
        .weapon
        .as_mut()
        .unwrap();
    w.magazine.as_mut().unwrap().period = 2;
    for _ in 0..9 {
        step(&mut fast);
    }
    assert_eq!(fast.unit(unit).unwrap().ammo(), Some((2, 2)));
}

#[test]
fn disabling_idle_guard_interrupts_only_automatic_beams() {
    for idle in [true, false] {
        let (mut w, unit, target) = duel(None);
        if idle {
            w.issue(LC, Command::Stop { unit }).unwrap();
        }
        w.issue(LC, Command::GuardIdle { enabled: true }).unwrap();
        for _ in 0..5 {
            step(&mut w);
        }
        assert_eq!(w.unit(target).unwrap().hp(), 228);
        let before = w.snapshot();
        w.issue(LC, Command::GuardIdle { enabled: true }).unwrap();
        assert_eq!(w.snapshot(), before);
        w.issue(LC, Command::GuardIdle { enabled: false }).unwrap();
        if idle {
            assert_eq!(w.unit(unit).unwrap().fire_check_ticks(), 0);
            assert_eq!(w.unit(unit).unwrap().reload_ticks(), 8);
        }
        step(&mut w);
        assert_eq!(w.unit(target).unwrap().hp(), if idle { 228 } else { 156 });
        assert_eq!(w.unit(unit).unwrap().ammo(), Some((0, 2)));
    }
}
