use crate::world::*;

const RED: Player = Player(0);
const BLUE: Player = Player(1);
const MUZZLE: Pos = Pos { x: 3, y: 4 };
const AIM: Pos = Pos { x: 7, y: 4 };

fn weapon(effect: Effect, rounds: u16) -> Weapon {
    Weapon {
        effect,
        rounds,
        damage: 40,
        harm: if effect == Effect::UfoPlasma { 3 } else { 5 },
        delay: 5,
        range: 4.into(),
        burst_hold: Some(0),
        magazine: Some(Magazine {
            capacity: 2,
            cost: rounds,
            period: 40,
        }),
    }
}

fn armored() -> Combat {
    Combat {
        armor: 100,
        shield: Some(Shield {
            capacity: 15,
            period: 3,
        }),
        travel: Travel::Vehicle { straight: 2 },
        ..Combat::STOCK
    }
}

// Reach AIM on tick 10. The aircraft hovers if the ground slot is taken,
// otherwise it descends for eight ticks and touches down on tick 18.
fn approach(w: &mut World) -> UnitId {
    let unit = w
        .spawn_profile(BLUE, Pos { x: 7, y: 5 }, armored(), 100)
        .unwrap();
    w.configure_aviation(unit, Some(false), AirWeapon::None)
        .unwrap();
    w.issue(BLUE, Command::Move { unit, to: AIM }).unwrap();
    unit
}

fn step(w: &mut World) {
    let save = w.snapshot();
    let mut resumed = World::restore(w.land().clone(), &save).unwrap();
    assert_eq!(resumed.snapshot(), save);
    assert!(resumed.projectile_trails().eq(w.projectile_trails()));
    w.step().unwrap();
    resumed.step().unwrap();
    assert_eq!(resumed.snapshot(), w.snapshot());
}

#[test]
fn ufo_pair_passes_under_the_aircraft_and_bypasses_the_ground_shield() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 0);
    let gun = Combat {
        weapon: Some(weapon(Effect::UfoPlasma, 2)),
        travel: Travel::Vehicle { straight: 2 },
        ..Combat::STOCK
    };
    let unit = w.spawn_profile(RED, MUZZLE, gun, 100).unwrap();
    w.configure_aviation(unit, Some(false), AirWeapon::None)
        .unwrap();
    let target = w.spawn_profile(BLUE, AIM, armored(), 100).unwrap();
    let plane = approach(&mut w);
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    for _ in 0..8 {
        step(&mut w);
        assert_eq!(w.projectile_trails().count(), 0);
    }
    step(&mut w);
    assert!(w.unit(unit).unwrap().in_flight());
    assert_eq!(w.unit(unit).unwrap().ammo(), Some((0, 2)));
    w.issue(RED, Command::Stop { unit }).unwrap();
    // Launch at tick 9. At 64 units per tick the projectile crosses
    // the near edge of the fourth tile after 14 movement steps.
    for _ in 0..14 {
        assert_eq!(w.projectile_trails().count(), 1);
        assert_eq!(w.unit(target).unwrap().hp(), 100);
        step(&mut w);
    }
    assert_eq!(w.tick(), 23);
    assert_eq!(w.projectile_trails().count(), 0);
    let ground = w.unit(target).unwrap();
    assert_eq!(ground.hp(), 60);
    assert_eq!(ground.shield(), Some((15, 15)));
    assert_eq!(ground.shield_timer(), 0);
    let overhead = w.unit(plane).unwrap();
    assert!(overhead.in_flight());
    assert_eq!(overhead.pos(), AIM);
    assert_eq!(overhead.hp(), 100);
    assert_eq!(overhead.shield(), Some((15, 15)));
    step(&mut w);
}

fn air_defense(w: &mut World, rounds: u16) -> UnitId {
    let unit = w.spawn_profile(RED, MUZZLE, Combat::STOCK, 100).unwrap();
    let gun = AirWeapon::Separate(weapon(Effect::AirPlasma, rounds));
    w.configure_aviation(unit, None, gun).unwrap();
    unit
}

#[test]
fn separate_air_plasma_hits_only_the_aircraft_over_a_ground_target() {
    for rounds in [1, 2] {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 0);
        let unit = air_defense(&mut w, rounds);
        let tank = w.spawn_profile(BLUE, AIM, armored(), 100).unwrap();
        let target = approach(&mut w);
        for _ in 0..11 {
            step(&mut w);
        }
        assert!(w.unit(target).unwrap().in_flight());
        assert_eq!(w.unit(target).unwrap().pos(), AIM);
        assert_eq!(w.unit_at(AIM).unwrap().id(), tank);
        w.issue(RED, Command::Attack { unit, target }).unwrap();
        // A four-tile shot takes floor(1024 / 170) steps to the aircraft.
        for age in 0u8..6 {
            step(&mut w);
            assert_eq!(w.projectile_trails().count(), 1);
            let shooter = w.unit(unit).unwrap();
            assert_eq!(shooter.anti_air_ammo(), Some((2 - rounds, 2)));
            assert_eq!(shooter.anti_air_ammo_timer(), 40 - u16::from(age));
            assert_eq!(shooter.anti_air_reload(), Some(5 - age));
            assert_eq!(shooter.reload_ticks(), 0);
            assert_eq!(w.unit(target).unwrap().shield(), Some((15, 15)));
        }
        step(&mut w);
        assert_eq!(w.tick(), 18);
        assert_eq!(w.projectile_trails().count(), 0);
        let plane = w.unit(target).unwrap();
        assert_eq!(plane.shield(), Some((0, 15)));
        assert_eq!(plane.shield_timer(), 3);
        assert_eq!(plane.hp(), 75);
        assert_eq!(w.unit(tank).unwrap().hp(), 100);
        assert_eq!(w.unit(tank).unwrap().shield(), Some((15, 15)));
        step(&mut w);
    }
}

#[test]
fn landing_on_the_impact_tick_leaves_the_air_shot_in_flight() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 0);
    let unit = air_defense(&mut w, 2);
    let target = approach(&mut w);
    for _ in 0..11 {
        step(&mut w);
    }
    assert_eq!(w.unit(target).unwrap().altitude(), 7);
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    for _ in 0..6 {
        step(&mut w);
    }
    assert_eq!(w.unit(target).unwrap().altitude(), 1);
    step(&mut w);
    assert_eq!(w.tick(), 18);
    assert_eq!(w.unit_at(AIM).unwrap().id(), target);
    assert_eq!(w.unit(unit).unwrap().command(), None);
    assert_eq!(w.projectile_trails().next().unwrap().2, AIM);
    // The miss continues past the grounded aircraft until range expiry.
    step(&mut w);
    assert_eq!(w.projectile_trails().count(), 1);
    step(&mut w);
    assert_eq!(w.projectile_trails().count(), 0);
    assert_eq!(w.unit(target).unwrap().hp(), 100);
    assert_eq!(w.unit(target).unwrap().shield(), Some((15, 15)));
}

#[test]
fn consecutive_primary_and_anti_air_launches_restore_with_independent_magazines() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 0);
    let dual = Combat {
        weapon: Some(Weapon {
            damage: 30,
            ..weapon(Effect::Plasma, 1)
        }),
        ..Combat::STOCK
    };
    let unit = w.spawn_profile(RED, MUZZLE, dual, 100).unwrap();
    let aa = AirWeapon::Separate(weapon(Effect::AirPlasma, 2));
    w.configure_aviation(unit, None, aa).unwrap();
    let tank = w.spawn_profile(BLUE, AIM, armored(), 100).unwrap();
    let plane = approach(&mut w);
    for _ in 0..10 {
        step(&mut w);
    }
    for target in [tank, plane] {
        w.issue(RED, Command::Attack { unit, target }).unwrap();
        step(&mut w);
    }
    assert_eq!(w.tick(), 12);
    assert_eq!(w.projectile_trails().count(), 2);
    let save = w.snapshot();
    let mut resumed = World::restore(w.land().clone(), &save).unwrap();
    assert_eq!(resumed.snapshot(), save);
    assert!(resumed.projectile_trails().eq(w.projectile_trails()));
    let gun = resumed.unit(unit).unwrap();
    assert_eq!(gun.reload_ticks(), 4);
    assert_eq!(gun.anti_air_reload(), Some(5));
    assert_eq!(gun.ammo(), Some((1, 2)));
    assert_eq!(gun.anti_air_ammo(), Some((0, 2)));
    assert_eq!(gun.ammo_timer(), 39);
    assert_eq!(gun.anti_air_ammo_timer(), 40);

    // Each change would be legal for an idle mount, but the live AA
    // projectile proves that both rounds were spent on this very tick.
    for (reload, rounds) in [(4, 0), (5, 1)] {
        let mut forged = w.clone();
        let air = &mut forged.units.get_mut(&unit).unwrap().air;
        air.reload = reload;
        air.rounds = rounds;
        assert!(matches!(
            World::restore(w.land().clone(), &forged.snapshot()),
            Err(Error::InvalidSnapshot)
        ));
    }

    // Seven ground steps and six air steps bring both shots to AIM on
    // tick 18. Different damage totals expose a swapped target or mount.
    for _ in 0..6 {
        assert_eq!(resumed.projectile_trails().count(), 2);
        w.step().unwrap();
        resumed.step().unwrap();
        assert_eq!(resumed.snapshot(), w.snapshot());
    }
    assert_eq!(resumed.projectile_trails().count(), 0);
    assert_eq!(resumed.unit(tank).unwrap().hp(), 85);
    assert_eq!(resumed.unit(plane).unwrap().hp(), 75);
}
