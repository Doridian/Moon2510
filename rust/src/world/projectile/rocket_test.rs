use super::{Payload, RocketPath};
use crate::world::*;
use RocketKind::{Heavy, Original, Updated};

const RED: Player = Player(0);
const BLUE: Player = Player(1);
const FROM: Pos = Pos { x: 1, y: 4 };
const AIM: Pos = Pos { x: 5, y: 4 };
const AWAY: Pos = Pos { x: 5, y: 5 };

fn rocket(kind: RocketKind, rounds: u16) -> Weapon {
    Weapon {
        effect: Effect::PointRocket(kind),
        harm: if kind == Heavy { 3 } else { 2 },
        damage: 31 * rounds,
        rounds,
        range: 13.into(),
        delay: 21,
        burst_hold: Some(0),
        magazine: Some(Magazine {
            capacity: 4,
            cost: rounds,
            period: 40,
        }),
    }
}

fn duel(gun: Weapon, defender: Combat) -> (World, UnitId, UnitId) {
    let mut w = World::new(Land::flat(32, 16).unwrap(), 12);
    let launcher = Combat {
        weapon: Some(gun),
        ..Combat::STOCK
    };
    let unit = w.spawn_profile(RED, FROM, launcher, 100).unwrap();
    let target = w.spawn_profile(BLUE, AIM, defender, 100).unwrap();
    (w, unit, target)
}

fn restore(w: &World) -> World {
    let bytes = w.snapshot();
    let copy = World::restore(w.land().clone(), &bytes).unwrap();
    assert_eq!(copy.snapshot(), bytes);
    assert!(copy.projectile_trails().eq(w.projectile_trails()));
    assert_eq!(copy.winner(), w.winner());
    assert_eq!(copy.finished(), w.finished());
    copy
}

fn step(w: &mut World) {
    let mut resumed = restore(w);
    w.step().unwrap();
    resumed.step().unwrap();
    assert_eq!(w.snapshot(), resumed.snapshot());
}

#[track_caller]
fn reject(w: &World, change: impl FnOnce(&mut World)) {
    let mut forged = w.clone();
    change(&mut forged);
    assert!(matches!(
        World::restore(w.land().clone(), &forged.snapshot()),
        Err(Error::InvalidSnapshot)
    ));
}

#[test]
fn rocket_trace_keeps_fractional_motion_across_saves() {
    let (mut w, unit, target) = duel(rocket(Original, 1), Combat::STOCK);
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    let mut last = ProjectilePoint {
        tile: FROM,
        fraction: [32768; 2],
    };
    for age in 0..22u32 {
        step(&mut w);
        let shot = w.projectile_segments().next().unwrap();
        assert_eq!(shot.previous, last);
        // Four tiles in 25 steps. The velocity is truncated before
        // integration, including the first moves within the launch tile.
        let x = (u32::from(FROM.x) << 16) + 32768 + age * ((4 << 16) / 25);
        assert_eq!(u32::from(shot.current.tile.x), x >> 16);
        assert_eq!(shot.current.fraction, [x as u16, 32768]);
        assert_eq!(shot.current.tile.y, FROM.y);
        assert!(
            restore(&w)
                .projectile_segments()
                .eq(w.projectile_segments())
        );
        last = shot.current;
        if age == 0 {
            w.issue(RED, Command::Stop { unit }).unwrap();
        }
    }
    step(&mut w);
    assert!(w.projectile_segments().next().is_none());
}

#[test]
fn rockets_bypass_shields_but_armor_rounds_down_each_hit_separately() {
    let defender = Combat {
        armor: 50,
        shield: Some(Shield {
            capacity: 150,
            period: 3,
        }),
        ..Combat::STOCK
    };
    // The aim center is 1024 units away. Truncating the step count at
    // speeds 40 and 60 gives 25 and 17 steps, entering the cell at 22 and 15.
    for (kind, impact) in [(Original, 22), (Updated, 15)] {
        for rounds in 1..=4 {
            let (mut w, unit, target) = duel(rocket(kind, rounds), defender);
            w.issue(RED, Command::Attack { unit, target }).unwrap();
            step(&mut w);
            assert!(w.projectile_trails().eq([(
                Layer::Surface,
                FROM,
                FROM,
                ProjectileKind::Rocket
            )]));
            assert_eq!(w.unit(unit).unwrap().ammo(), Some((4 - rounds, 4)));
            assert_eq!(w.unit(unit).unwrap().reload_ticks(), 21);
            w.issue(RED, Command::Stop { unit }).unwrap();
            // A different legal speed cannot belong to this live launcher,
            // even if the rest of the volley and the muzzle position agree.
            let other = if kind == Original { Updated } else { Original };
            reject(&w, |w| {
                w.projectiles[0].payload = Payload::Rocket(other, RocketPath::Ground, rounds as u8);
            });
            for _ in 1..impact {
                step(&mut w);
                assert_eq!(w.projectile_trails().count(), 1);
                assert_eq!(w.unit(target).unwrap().hp(), 100);
            }
            step(&mut w);
            assert_eq!(w.projectile_trails().count(), 0);
            let hit = w.unit(target).unwrap();
            assert_eq!(hit.hp(), 100 - 15 * rounds);
            assert_eq!(hit.shield(), Some((150, 150)));
            assert_eq!(hit.shield_timer(), 0);
            assert_eq!(w.unit(unit).unwrap().ammo_timer(), 40 - impact);
        }
    }
}

#[test]
fn linked_rockets_share_one_path_but_armor_rounds_down_each_round() {
    let defender = Combat {
        max_hp: 500,
        armor: 50,
        shield: Some(Shield {
            capacity: 150,
            period: 3,
        }),
        ..Combat::STOCK
    };
    for (kind, rounds, guns, flight, tag) in [
        (Original, 2, 2, 22, 21),
        (Updated, 4, 4, 15, 11),
        (Heavy, 1, 3, 16, 32),
    ] {
        let (mut w, unit, target) = duel(rocket(kind, rounds), defender);
        w.set_linked_guns(unit, guns).unwrap();
        w.issue(RED, Command::Attack { unit, target }).unwrap();
        step(&mut w);
        assert_eq!(w.projectile_trails().count(), 1);
        assert_eq!(w.unit(unit).unwrap().ammo(), Some((4 - rounds, 4)));
        let mut bytes = Vec::new();
        w.write_projectiles(&mut bytes);
        assert_eq!(bytes[4], tag | ((guns - 1) << 6));
        reject(&w, |w| w.projectiles[0].guns = 1);
        w.issue(RED, Command::Stop { unit }).unwrap();
        for _ in 0..flight {
            step(&mut w);
        }
        assert_eq!(w.projectile_impacts().len(), 1);
        assert_eq!(w.projectile_trails().count(), 0);
        let hit = w.unit(target).unwrap();
        let damage = if kind == Heavy { 31 } else { 15 };
        assert_eq!(hit.hp(), 500 - damage * rounds * u16::from(guns));
        assert_eq!(hit.shield(), Some((150, 150)));
    }
}

#[test]
fn linked_volleys_retain_the_same_mount_count_after_the_launcher_dies() {
    let counter = Combat {
        max_hp: 500,
        weapon: Some(Weapon {
            damage: 100,
            range: 4.into(),
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    };
    let gun = Weapon {
        delay: 5,
        ..rocket(Original, 1)
    };
    let (mut w, unit, target) = duel(gun, counter);
    w.set_linked_guns(unit, 3).unwrap();
    let fire = Command::Attack { unit, target };
    w.issue(RED, fire).unwrap();
    step(&mut w);
    w.issue(RED, Command::Stop { unit }).unwrap();
    for _ in 1..gun.delay {
        step(&mut w);
    }
    w.issue(RED, fire).unwrap();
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
    assert_eq!(w.projectiles.len(), 2);
    reject(&w, |w| w.projectiles[0].guns = 2);
    w = restore(&w);
    while w.tick() < 23 {
        step(&mut w);
    }
    assert_eq!(w.unit(target).unwrap().hp(), 500 - 3 * 31);
    assert_eq!(w.projectiles.len(), 1);
    // No second volley or living launcher remains to refute these tags.
    for payload in [
        Payload::Plasma,
        Payload::Rocket(Original, RocketPath::SeparateAir, 1),
    ] {
        reject(&w, |w| w.projectiles[0].payload = payload);
    }
    for _ in 0..gun.delay {
        step(&mut w);
    }
    assert_eq!(w.unit(target).unwrap().hp(), 500 - 6 * 31);
    assert_eq!(restore(&w).winner(), Some(BLUE));
}

#[test]
fn heavy_rocket_bypasses_both_armor_and_shields_but_cannot_target_aircraft() {
    let gun = rocket(Heavy, 1);
    assert!(gun.valid());
    assert!(!gun.valid_anti_air());
    assert!(!Weapon { harm: 2, ..gun }.valid());
    assert!(!rocket(Heavy, 2).valid());
    assert!(
        !Weapon {
            effect: Effect::PointRocket(Original),
            ..gun
        }
        .valid()
    );
    let defender = Combat {
        armor: 100,
        shield: Some(Shield {
            capacity: 150,
            period: 3,
        }),
        ..Combat::STOCK
    };
    let (mut w, unit, target) = duel(gun, defender);
    for mount in [AirWeapon::Shared, AirWeapon::Separate(gun)] {
        assert_eq!(
            w.configure_aviation(unit, None, mount),
            Err(Error::InvalidProfile)
        );
    }
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    step(&mut w);
    w.issue(RED, Command::Stop { unit }).unwrap();
    // 1024 / 55 = 18 center steps. The leading edge is reached at age 16.
    for _ in 1..16 {
        step(&mut w);
        assert_eq!(w.unit(target).unwrap().hp(), 100);
        assert_eq!(w.projectile_trails().count(), 1);
    }
    reject(&w, |w| {
        w.projectiles[0].payload = Payload::Rocket(Updated, RocketPath::Ground, 1);
    });
    step(&mut w);
    let hit = w.unit(target).unwrap();
    assert_eq!(hit.hp(), 69);
    assert_eq!(hit.shield(), Some((150, 150)));
    assert_eq!(hit.shield_timer(), 0);
    assert_eq!(w.projectile_trails().count(), 0);
}

#[test]
fn a_dodge_on_impact_exposes_the_first_hostile_cell_beyond_the_aim() {
    let (mut w, unit, target) = duel(rocket(Updated, 4), Combat::STOCK);
    let ally = w.spawn(Player(2), Pos { x: 3, y: 4 }).unwrap();
    let behind = w.spawn(BLUE, Pos { x: 6, y: 4 }).unwrap();
    let last = w.spawn(BLUE, Pos { x: 7, y: 4 }).unwrap();
    w.set_teams(&[0, 1, 0]).unwrap();
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    for _ in 0..15 {
        step(&mut w);
    }
    w.issue(RED, Command::Stop { unit }).unwrap();
    w.issue(
        BLUE,
        Command::Move {
            unit: target,
            to: AWAY,
        },
    )
    .unwrap();
    step(&mut w);
    assert_eq!(w.unit(target).unwrap().pos(), AWAY);
    assert!(w.projectile_trails().eq([(
        Layer::Surface,
        Pos { x: 4, y: 4 },
        AIM,
        ProjectileKind::Rocket,
    )]));
    for _ in 16..20 {
        step(&mut w);
        assert_eq!(w.unit(behind).unwrap().hp(), 100);
    }
    step(&mut w);
    assert!(w.unit(behind).is_none());
    assert_eq!(w.projectile_trails().count(), 0);
    for id in [target, ally, last] {
        assert_eq!(w.unit(id).unwrap().hp(), 100);
    }
}

#[test]
fn a_dead_launcher_can_still_force_a_draw_until_its_last_rocket_expires() {
    let defender = Combat {
        weapon: Some(Weapon {
            damage: 100,
            range: 4.into(),
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    };
    // With no surviving weapon to consult, the saved shot itself must
    // retain the speed for the rest of its flight, including an overshoot.
    // Range 13 extends to 19 tiles, then another third, giving 6485 units.
    for (kind, impact, lifetime, last_x) in [
        (Original, 22, 162, 27),
        (Updated, 15, 108, 26),
        (Heavy, 16, 117, 27),
    ] {
        let rounds = if kind == Heavy { 1 } else { 4 };
        let gun = Weapon {
            damage: 124,
            ..rocket(kind, rounds)
        };
        let (mut w, unit, target) = duel(gun, defender);
        step(&mut w); // Leave room for a forged launch one tick earlier.
        w.issue(RED, Command::Attack { unit, target }).unwrap();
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
        assert!(!w.finished());
        if kind == Heavy {
            // The decoder cannot rely on a surviving launcher to reject
            // reserved heavy payloads. Even the damage divides evenly by two.
            for (path, count) in [
                (RocketPath::Ground, 2),
                (RocketPath::SharedAir, 1),
                (RocketPath::SeparateAir, 1),
            ] {
                reject(&w, |w| {
                    w.projectiles[0].payload = Payload::Rocket(Heavy, path, count)
                });
            }
        } else {
            reject(&w, |w| w.projectiles[0].damage -= 1);
        }
        reject(&w, |w| {
            w.projectiles[0].range = WeaponRange::from_half_tiles(25).unwrap()
        });

        let mut miss = restore(&w);
        for _ in 1..impact {
            step(&mut w);
            assert_eq!(w.unit(target).unwrap().hp(), 100);
        }
        step(&mut w);
        assert!(restore(&w).finished());
        assert_eq!(w.winner(), None);
        assert!(w.unit(target).is_none());

        miss.issue(
            BLUE,
            Command::Move {
                unit: target,
                to: AWAY,
            },
        )
        .unwrap();
        for _ in 1..lifetime {
            step(&mut miss);
            assert_eq!(miss.winner(), None);
            assert!(!miss.finished());
        }
        assert_eq!(
            miss.projectile_trails().next().unwrap().2,
            Pos { x: last_x, y: 4 }
        );
        reject(&miss, |w| w.projectiles[0].age = lifetime);
        step(&mut miss);
        let end = restore(&miss);
        assert_eq!(end.projectile_trails().count(), 0);
        assert_eq!(end.winner(), Some(BLUE));
        assert_eq!(end.unit(target).unwrap().hp(), 100);
    }
}

#[test]
fn invalid_rocket_profiles_and_stale_live_launcher_state_are_rejected() {
    let (mut w, unit, target) = duel(rocket(Updated, 4), Combat::STOCK);
    let gun = rocket(Updated, 4);
    for invalid in [
        Weapon { harm: 5, ..gun },
        Weapon {
            rounds: 5,
            damage: 125,
            ..gun
        },
        Weapon { damage: 123, ..gun },
        Weapon {
            burst_hold: None,
            ..gun
        },
        Weapon {
            burst_hold: Some(1),
            ..gun
        },
        Weapon {
            range: WeaponRange::from_half_tiles(25).unwrap(),
            ..gun
        },
    ] {
        assert!(!invalid.valid());
    }
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    step(&mut w);
    reject(&w, |w| {
        w.units
            .get_mut(&unit)
            .unwrap()
            .combat
            .weapon
            .as_mut()
            .unwrap()
            .rounds = 2
    });
    reject(&w, |w| {
        let gun = w.units.get_mut(&unit).unwrap();
        gun.rounds = 4;
        gun.ammo_ticks = 0;
    });
    reject(&w, |w| {
        let Role::Vehicle { reload, .. } = &mut w.units.get_mut(&unit).unwrap().role else {
            unreachable!()
        };
        *reload -= 1;
    });
}
