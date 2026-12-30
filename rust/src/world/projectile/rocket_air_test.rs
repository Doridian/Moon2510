//! A rocket keeps its launch altitude even after the launcher switches
//! targets or the aircraft lands. Only separate mounts can reload in parallel.
use super::{Payload, RocketPath};
use crate::world::*;

const RED: Player = Player(0);
const BLUE: Player = Player(1);
const MUZZLE: Pos = Pos { x: 3, y: 4 };
const AIM: Pos = Pos { x: 7, y: 4 };

fn rocket(kind: RocketKind, rounds: u16, delay: u8) -> Weapon {
    Weapon {
        effect: Effect::PointRocket(kind),
        harm: kind.harm(),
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

// Four tiles put the aim center 1024 units away. At speed 60 it takes
// floor(1024 / 60) = 17 steps, crossing the near edge on step 15.
// At speed 40 it takes 25 steps, crossing on step 22.
const FLIGHTS: [(RocketKind, u64); 2] = [(RocketKind::Updated, 15), (RocketKind::Original, 22)];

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
    approach_with_guns(primary, air, ground, 1)
}

fn approach_with_guns(
    primary: Weapon,
    air: AirWeapon,
    ground: Pos,
    guns: u8,
) -> (World, UnitId, UnitId, UnitId) {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 0);
    let launcher = Combat {
        weapon: Some(primary),
        ..Combat::STOCK
    };
    let unit = w.spawn_profile(RED, MUZZLE, launcher, 100).unwrap();
    w.configure_aviation(unit, None, air).unwrap();
    if guns > 1 {
        w.set_linked_guns(unit, guns).unwrap();
    }
    let hull = Combat {
        armor: 25,
        shield: Some(Shield {
            capacity: 15,
            period: 3,
        }),
        travel: Travel::vehicle(2),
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
fn only_a_shared_air_mount_inherits_the_linked_ground_guns() {
    let gun = rocket(RocketKind::Updated, 2, 5);
    for (air, guns) in [(AirWeapon::Shared, 3), (AirWeapon::Separate(gun), 1)] {
        let (mut w, unit, tank, plane) = approach_with_guns(gun, air, AIM, 3);
        w.issue(
            RED,
            Command::Attack {
                unit,
                target: plane,
            },
        )
        .unwrap();
        until(&mut w, 11);
        assert_eq!(w.projectiles.len(), 1);
        assert_eq!(w.projectiles[0].guns, guns);
        w.issue(RED, Command::Stop { unit }).unwrap();
        until(&mut w, 26);
        hits(&w, plane, 2 * u16::from(guns));
        hits(&w, tank, 0);
        assert_eq!(w.projectile_impacts().len(), 1);
        assert!(w.projectile_impacts()[0].airborne);
    }
}

#[test]
fn shared_rockets_wait_for_the_same_mount_when_switching_to_ground() {
    for (kind, flight) in FLIGHTS {
        shared_volley(kind, flight);
    }
}

fn shared_volley(kind: RocketKind, flight: u64) {
    let (mut w, unit, tank, plane) = approach(rocket(kind, 4, 5), AirWeapon::Shared, AIM);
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
    assert_eq!(
        w.projectiles[0].payload,
        Payload::Rocket(kind, RocketPath::SharedAir, 4)
    );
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
    assert_eq!(
        w.projectiles[1].payload,
        Payload::Rocket(kind, RocketPath::Ground, 4)
    );
    let gun = w.unit(unit).unwrap();
    assert_eq!(gun.anti_air_reload(), Some(5));
    assert_eq!(gun.anti_air_ammo(), Some((0, 8)));
    assert_eq!(gun.anti_air_ammo_timer(), 35);
    w.issue(RED, Command::Stop { unit }).unwrap();

    until(&mut w, 11 + flight - 1);
    hits(&w, plane, 0);
    hits(&w, tank, 0);
    until(&mut w, 11 + flight);
    assert_eq!(w.projectile_trails().count(), 1);
    hits(&w, plane, 4);
    hits(&w, tank, 0);
    until(&mut w, 16 + flight - 1);
    hits(&w, tank, 0);
    until(&mut w, 16 + flight);
    assert_eq!(w.projectile_trails().count(), 0);
    hits(&w, plane, 4);
    hits(&w, tank, 4);
}

#[test]
fn dedicated_air_rockets_can_launch_one_tick_after_a_ground_rocket() {
    for (kind, flight) in FLIGHTS {
        separate_volley(kind, flight);
    }
}

fn separate_volley(kind: RocketKind, flight: u64) {
    let aa = AirWeapon::Separate(rocket(kind, 3, 7));
    let (mut w, unit, tank, plane) = approach(rocket(RocketKind::Updated, 1, 5), aa, AIM);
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
    assert_eq!(
        w.projectiles[1].payload,
        Payload::Rocket(kind, RocketPath::SeparateAir, 3)
    );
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

    // A valid alternative speed tag still has to match the firing mount.
    let mut forged = w.clone();
    let other = if kind == RocketKind::Updated {
        RocketKind::Original
    } else {
        RocketKind::Updated
    };
    forged.projectiles[1].payload = Payload::Rocket(other, RocketPath::SeparateAir, 3);
    assert!(matches!(
        World::restore(w.land().clone(), &forged.snapshot()),
        Err(Error::InvalidSnapshot)
    ));

    w.issue(RED, Command::Stop { unit }).unwrap();
    until(&mut w, 25);
    hits(&w, tank, 0);
    until(&mut w, 26);
    hits(&w, tank, 1);
    until(&mut w, 12 + flight - 1);
    hits(&w, plane, 0);
    until(&mut w, 12 + flight);
    hits(&w, tank, 1);
    hits(&w, plane, 3);
    assert_eq!(w.projectile_trails().count(), 0);
}

#[test]
fn a_destroyed_launcher_keeps_one_owner_and_one_anti_air_mount() {
    let kind = RocketKind::Updated;
    let gun = rocket(kind, 1, 5);
    for (air, wrong_path) in [
        (AirWeapon::Shared, RocketPath::SeparateAir),
        (AirWeapon::Separate(gun), RocketPath::SharedAir),
    ] {
        let (mut w, unit, tank, plane) = approach(gun, air, AIM);
        // Space launches so either mount could have reloaded. The ground
        // volley between AA shots must preserve the first shot's AA mode.
        for (tick, target) in [(11, plane), (16, tank), (21, plane)] {
            until(&mut w, tick - 1);
            w.issue(RED, Command::Attack { unit, target }).unwrap();
            until(&mut w, tick);
            w.issue(RED, Command::Stop { unit }).unwrap();
        }
        assert_eq!(w.projectiles.len(), 3);
        w.units.remove(&unit).unwrap();
        let save = w.snapshot();
        let restored = World::restore(w.land().clone(), &save).unwrap();
        assert_eq!(restored.snapshot(), save);

        // With dedicated AA, this is the only shot from the primary gun.
        let mut forged = w.clone();
        forged.projectiles[1].owner = BLUE;
        assert!(matches!(
            World::restore(w.land().clone(), &forged.snapshot()),
            Err(Error::InvalidSnapshot)
        ));

        w.projectiles[2].payload = Payload::Rocket(kind, wrong_path, 1);
        assert!(matches!(
            World::restore(w.land().clone(), &w.snapshot()),
            Err(Error::InvalidSnapshot)
        ));
    }
}

#[test]
fn air_rocket_passes_over_a_tank_and_its_now_landed_target() {
    let (mut w, unit, tank, plane) = approach(
        rocket(RocketKind::Updated, 2, 5),
        AirWeapon::Shared,
        Pos { x: 5, y: 4 },
    );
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

#[test]
fn heavy_rockets_cannot_serve_as_shared_or_separate_anti_air() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 0);
    let heavy = rocket(RocketKind::Heavy, 1, 5);
    let launcher = Combat {
        weapon: Some(heavy),
        ..Combat::STOCK
    };
    let unit = w.spawn_profile(RED, MUZZLE, launcher, 100).unwrap();
    w.spawn(BLUE, AIM).unwrap();
    let opening = w.snapshot();
    for mount in [AirWeapon::Shared, AirWeapon::Separate(heavy)] {
        assert_eq!(
            w.configure_aviation(unit, None, mount),
            Err(Error::InvalidProfile)
        );
        assert_eq!(w.snapshot(), opening);
    }

    // The primary launcher is ground-only. A different AA mount can coexist.
    let aa = AirWeapon::Separate(rocket(RocketKind::Original, 1, 5));
    w.configure_aviation(unit, None, aa).unwrap();
    let save = w.snapshot();
    assert_eq!(
        World::restore(w.land().clone(), &save).unwrap().snapshot(),
        save
    );
    w.units.get_mut(&unit).unwrap().air.weapon = AirWeapon::Separate(heavy);
    assert!(matches!(
        World::restore(w.land().clone(), &w.snapshot()),
        Err(Error::InvalidSnapshot)
    ));
}
