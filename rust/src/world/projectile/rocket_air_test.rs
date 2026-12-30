//! A rocket keeps its launch altitude even after the launcher switches
//! targets or the aircraft lands. Only separate mounts can reload in parallel.
use crate::world::*;

const RED: Player = Player(0);
const BLUE: Player = Player(1);
const MUZZLE: Pos = Pos { x: 3, y: 4 };
const AIM: Pos = Pos { x: 7, y: 4 };

fn rocket(rounds: u16, delay: u8) -> Weapon {
    Weapon {
        effect: Effect::PointRocket,
        harm: 2,
        rounds,
        damage: 9 * rounds,
        delay,
        range: 4.into(),
        burst_hold: Some(0),
        magazine: Some(Magazine {
            capacity: 8,
            cost: rounds,
            period: 40,
        }),
    }
}

fn until(w: &mut World, tick: u64) {
    while w.tick() < tick {
        let save = w.snapshot();
        let mut restored = World::restore(w.land().clone(), &save).unwrap();
        assert_eq!(restored.snapshot(), save);
        assert!(restored.projectile_trails().eq(w.projectile_trails()));
        w.step().unwrap();
        restored.step().unwrap();
        assert_eq!(restored.snapshot(), w.snapshot());
        assert!(w.projectile_trails().all(|t| t.3 == ProjectileKind::Rocket));
    }
    assert_eq!(w.tick(), tick);
}

fn approach(primary: Weapon, air: AirWeapon, ground: Pos) -> (World, UnitId, UnitId, UnitId) {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 0);
    let launcher = Combat {
        weapon: Some(primary),
        ..Combat::STOCK
    };
    let unit = w.spawn_profile(RED, MUZZLE, launcher, 100).unwrap();
    w.configure_aviation(unit, None, air).unwrap();
    let hull = Combat {
        armor: 25,
        shield: Some(Shield {
            capacity: 15,
            period: 3,
        }),
        travel: Travel::Vehicle { straight: 2 },
        ..Combat::STOCK
    };
    let tank = w.spawn_profile(BLUE, ground, hull, 100).unwrap();
    let plane = w
        .spawn_profile(BLUE, Pos { x: 7, y: 5 }, hull, 100)
        .unwrap();
    w.configure_aviation(plane, Some(false), AirWeapon::None)
        .unwrap();
    w.issue(
        BLUE,
        Command::Move {
            unit: plane,
            to: AIM,
        },
    )
    .unwrap();
    until(&mut w, 10);
    assert!(w.unit(plane).unwrap().in_flight());
    assert_eq!(w.unit(plane).unwrap().pos(), AIM);
    assert_eq!(w.unit_at(ground).unwrap().id(), tank);
    (w, unit, tank, plane)
}

fn hits(w: &World, id: UnitId, rounds: u16) {
    let u = w.unit(id).unwrap();
    // Harm 2 passes through shields. Each nine-point round loses 25%
    // to armor and rounds down separately, dealing six points.
    assert_eq!(u.hp(), 100 - 6 * rounds);
    assert_eq!(u.shield(), Some((15, 15)));
    assert_eq!(u.shield_timer(), 0);
}

#[test]
fn shared_rockets_wait_for_the_same_mount_when_switching_to_ground() {
    let (mut w, unit, tank, plane) = approach(rocket(4, 5), AirWeapon::Shared, AIM);
    w.issue(
        RED,
        Command::Attack {
            unit,
            target: plane,
        },
    )
    .unwrap();
    until(&mut w, 11);
    assert_eq!(w.projectile_trails().count(), 1);
    let gun = w.unit(unit).unwrap();
    assert!(gun.shared_anti_air());
    assert_eq!(gun.reload_ticks(), 5);
    assert_eq!(gun.ammo(), Some((4, 8)));
    assert_eq!(gun.ammo_timer(), 40);

    w.issue(RED, Command::Attack { unit, target: tank })
        .unwrap();
    until(&mut w, 12);
    assert_eq!(w.projectile_trails().count(), 1);
    let gun = w.unit(unit).unwrap();
    assert_eq!(gun.anti_air_reload(), Some(4));
    assert_eq!(gun.anti_air_ammo(), Some((4, 8)));
    assert_eq!(gun.anti_air_ammo_timer(), 39);
    // Clear the failed firing check before ordering the next launch.
    w.issue(RED, Command::Stop { unit }).unwrap();
    until(&mut w, 15);
    w.issue(RED, Command::Attack { unit, target: tank })
        .unwrap();
    until(&mut w, 16);
    assert_eq!(w.projectile_trails().count(), 2);
    let gun = w.unit(unit).unwrap();
    assert_eq!(gun.anti_air_reload(), Some(5));
    assert_eq!(gun.anti_air_ammo(), Some((0, 8)));
    assert_eq!(gun.anti_air_ammo_timer(), 35);
    w.issue(RED, Command::Stop { unit }).unwrap();

    // At 60 units per tick, floor(1024 / 60) gives 17 steps to the
    // center. The near edge of the fourth tile is crossed on step 15.
    until(&mut w, 25);
    hits(&w, plane, 0);
    hits(&w, tank, 0);
    until(&mut w, 26);
    assert_eq!(w.projectile_trails().count(), 1);
    hits(&w, plane, 4);
    hits(&w, tank, 0);
    until(&mut w, 31);
    assert_eq!(w.projectile_trails().count(), 0);
    hits(&w, plane, 4);
    hits(&w, tank, 4);
}

#[test]
fn dedicated_air_rockets_can_launch_one_tick_after_a_ground_rocket() {
    let aa = AirWeapon::Separate(rocket(3, 7));
    let (mut w, unit, tank, plane) = approach(rocket(1, 5), aa, AIM);
    w.issue(RED, Command::Attack { unit, target: tank })
        .unwrap();
    until(&mut w, 11);
    w.issue(
        RED,
        Command::Attack {
            unit,
            target: plane,
        },
    )
    .unwrap();
    until(&mut w, 12);
    assert_eq!(w.projectile_trails().count(), 2);
    let gun = w.unit(unit).unwrap();
    assert_eq!(gun.reload_ticks(), 4);
    assert_eq!(gun.anti_air_reload(), Some(7));
    assert_eq!(gun.ammo(), Some((7, 8)));
    assert_eq!(gun.anti_air_ammo(), Some((5, 8)));
    assert_eq!(gun.ammo_timer(), 39);
    assert_eq!(gun.anti_air_ammo_timer(), 40);

    let mut forged = w.clone();
    forged.units.get_mut(&unit).unwrap().air.reload = 6;
    assert!(matches!(
        World::restore(w.land().clone(), &forged.snapshot()),
        Err(Error::InvalidSnapshot)
    ));

    w.issue(RED, Command::Stop { unit }).unwrap();
    until(&mut w, 26);
    hits(&w, tank, 1);
    hits(&w, plane, 0);
    until(&mut w, 27);
    hits(&w, tank, 1);
    hits(&w, plane, 3);
    assert_eq!(w.projectile_trails().count(), 0);
}

#[test]
fn air_rocket_passes_over_a_tank_and_its_now_landed_target() {
    let (mut w, unit, tank, plane) = approach(rocket(2, 5), AirWeapon::Shared, Pos { x: 5, y: 4 });
    w.issue(
        RED,
        Command::Attack {
            unit,
            target: plane,
        },
    )
    .unwrap();
    until(&mut w, 11);
    w.issue(RED, Command::Stop { unit }).unwrap();
    until(&mut w, 18);
    assert_eq!(w.unit_at(AIM).unwrap().id(), plane);
    assert_eq!(
        w.projectile_trails().next().unwrap().2,
        w.unit(tank).unwrap().pos()
    );
    until(&mut w, 26);
    assert_eq!(w.projectile_trails().next().unwrap().2, AIM);
    // Four nominal tiles give six tiles of travel range, extended by
    // one third. At speed 60 this expires after 34 ticks from launch.
    until(&mut w, 44);
    assert_eq!(w.projectile_trails().count(), 1);
    until(&mut w, 45);
    assert_eq!(w.projectile_trails().count(), 0);
    hits(&w, plane, 0);
    hits(&w, tank, 0);
}
