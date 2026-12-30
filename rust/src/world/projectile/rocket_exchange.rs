//! Two launchers aim at the same tile but different altitude slots.
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource};
use crate::world::*;

fn rocket(kind: RocketKind, rounds: u16, range: u8) -> Weapon {
    Weapon {
        effect: Effect::PointRocket(kind),
        rounds,
        damage: 9 * rounds,
        range: range.into(),
        delay: 30,
        burst_hold: Some(0),
        harm: kind.harm(),
        magazine: None,
    }
}

#[test]
fn rocket_interchange() {
    let hp = exchange(
        "rockets",
        1,
        rocket(RocketKind::Updated, 4, 4),
        None,
        AirWeapon::Separate(rocket(RocketKind::Updated, 2, 4)),
    );
    // Each round deals floor(9 * 0.75) = 6 after armor.
    assert_eq!(hp, (76, 88));
}

#[test]
fn rocket_interchange_original_and_heavy() {
    let hp = exchange(
        "rocketmix",
        1,
        rocket(RocketKind::Heavy, 1, 5),
        Some(rocket(RocketKind::Original, 3, 5)),
        AirWeapon::Shared,
    );
    // The heavy round ignores armor. The three original rounds do not.
    assert_eq!(hp, (91, 82));
}

#[test]
fn rocket_interchange_linked() {
    let hp = exchange(
        "linked",
        4,
        rocket(RocketKind::Updated, 2, 4),
        None,
        AirWeapon::Separate(rocket(RocketKind::Updated, 2, 4)),
    );
    // Four pairs of hits reach the replacement tank after the checkpoint.
    assert_eq!(hp, (52, 88));
}

fn exchange(
    name: &str,
    guns: u8,
    ground_gun: Weapon,
    primary: Option<Weapon>,
    anti_air: AirWeapon,
) -> (u16, u16) {
    let red = Player(0);
    let blue = Player(1);
    let pos = |x, y| Pos { x, y };
    let aim = pos(12, 12);
    let muzzle = 12 - ground_gun.range.tiles();
    let mixed = ground_gun.effect == Effect::PointRocket(RocketKind::Heavy);
    let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
    let launcher = Combat {
        weapon: Some(ground_gun),
        ..Combat::STOCK
    };
    let ground = w
        .spawn_profile(red, pos(muzzle, 12), launcher, 100)
        .unwrap();
    if guns > 1 {
        w.set_linked_guns(ground, guns).unwrap();
    }
    let air = Combat {
        weapon: primary,
        ..Combat::STOCK
    };
    let aa = w.spawn_profile(red, pos(12, muzzle), air, 100).unwrap();
    w.configure_aviation(aa, None, anti_air).unwrap();
    let armored = Combat {
        armor: 25,
        travel: Travel::vehicle(2),
        ..Combat::STOCK
    };
    let tank = w.spawn_profile(blue, aim, armored, 100).unwrap();
    let spare = w.spawn_profile(blue, pos(13, 12), armored, 100).unwrap();
    let plane = w.spawn_profile(blue, pos(12, 13), armored, 100).unwrap();
    w.configure_aviation(plane, Some(false), AirWeapon::None)
        .unwrap();

    let game = Session::new(w, 2).unwrap();
    let end = crate::interchange::mission_with_orders(game, name, 15, |g| {
        let w = g.world();
        let mut host = Host::resume(g.next_turn(), g.next_sequences()).unwrap();
        let mut submit = |player: Player, orders: &[Command]| {
            let next = g.next_sequences()[usize::from(player.0)];
            let mut source = OrderSource::new(MachineId(player.0), next).unwrap();
            for &order in orders {
                assert!(host.submit(source.issue(order).unwrap()).unwrap());
            }
        };
        match w.tick() {
            0 => submit(
                blue,
                &[Command::Move {
                    unit: plane,
                    to: aim,
                }],
            ),
            10 => {
                assert!(w.unit(plane).unwrap().in_flight());
                assert_eq!(w.unit(plane).unwrap().pos(), aim);
                submit(
                    red,
                    &[
                        Command::Attack {
                            unit: ground,
                            target: tank,
                        },
                        Command::Attack {
                            unit: aa,
                            target: plane,
                        },
                    ],
                );
            }
            15 => {
                // Just restored. Stop both launchers and swap the ground
                // occupant before the frozen shots arrive.
                let trails = w.projectile_trails().map(|t| t.3).collect::<Vec<_>>();
                assert_eq!(trails, [ProjectileKind::Rocket; 2]);
                assert_eq!(
                    w.unit(aa).unwrap().shared_anti_air(),
                    anti_air == AirWeapon::Shared
                );
                submit(
                    red,
                    &[Command::Stop { unit: ground }, Command::Stop { unit: aa }],
                );
                submit(
                    blue,
                    &[
                        Command::Move {
                            unit: tank,
                            to: pos(12, 16),
                        },
                        Command::Move {
                            unit: spare,
                            to: aim,
                        },
                    ],
                );
            }
            25 => {
                assert_eq!(w.unit_at(aim).unwrap().id(), spare);
                assert_eq!(w.unit(spare).unwrap().hp(), 100);
                assert_eq!(w.unit(plane).unwrap().hp(), 100);
            }
            // At five tiles, 1280 / 55 gives 23 steps and 1280 / 40
            // gives 32. Both launched at tick 11. A speed-60 substitute
            // would have hit by tick 30 (age 19).
            30 if mixed => {
                assert!(
                    w.projectile_trails()
                        .map(|t| t.2)
                        .eq([pos(11, 12), pos(12, 10)])
                );
                assert_eq!(w.unit(spare).unwrap().hp(), 100);
                assert_eq!(w.unit(plane).unwrap().hp(), 100);
            }
            35 if mixed => {
                assert!(w.projectile_trails().map(|t| t.2).eq([pos(12, 11)]));
                assert_eq!(w.unit(spare).unwrap().hp(), 91);
                assert_eq!(w.unit(plane).unwrap().hp(), 100);
            }
            _ => {}
        }
        host.seal().unwrap()
    });
    let w = end.world();
    assert_eq!(w.tick(), 40);
    assert!(!w.finished());
    assert!(w.projectile_trails().next().is_none());
    assert_eq!(w.unit(tank).unwrap().hp(), 100);
    (w.unit(spare).unwrap().hp(), w.unit(plane).unwrap().hp())
}
