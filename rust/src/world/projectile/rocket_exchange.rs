//! Two launchers aim at the same tile but different altitude slots.
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource};
use crate::world::*;

#[test]
fn rocket_interchange() {
    let red = Player(0);
    let blue = Player(1);
    let pos = |x, y| Pos { x, y };
    let aim = pos(12, 12);
    let rocket = |rounds| Weapon {
        effect: Effect::PointRocket,
        rounds,
        damage: 9 * rounds,
        range: 4.into(),
        delay: 30,
        burst_hold: Some(0),
        harm: 2,
        magazine: None,
    };
    let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
    let launcher = Combat {
        weapon: Some(rocket(4)),
        ..Combat::STOCK
    };
    let ground = w.spawn_profile(red, pos(8, 12), launcher, 100).unwrap();
    let aa = w
        .spawn_profile(red, pos(12, 8), Combat::STOCK, 100)
        .unwrap();
    w.configure_aviation(aa, None, AirWeapon::Separate(rocket(2)))
        .unwrap();
    let armored = Combat {
        armor: 25,
        travel: Travel::Vehicle { straight: 2 },
        ..Combat::STOCK
    };
    let tank = w.spawn_profile(blue, aim, armored, 100).unwrap();
    let spare = w.spawn_profile(blue, pos(13, 12), armored, 100).unwrap();
    let plane = w.spawn_profile(blue, pos(12, 13), armored, 100).unwrap();
    w.configure_aviation(plane, Some(false), AirWeapon::None)
        .unwrap();

    let game = Session::new(w, 2).unwrap();
    let end = crate::interchange::mission_with_orders(game, "rockets", 15, |g| {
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
            _ => {}
        }
        host.seal().unwrap()
    });
    let w = end.world();
    assert_eq!(w.tick(), 40);
    assert!(!w.finished());
    assert!(w.projectile_trails().next().is_none());
    assert_eq!(w.unit(tank).unwrap().hp(), 100);
    // Each round deals floor(9 * 0.75) = 6 after armor.
    assert_eq!(w.unit(spare).unwrap().hp(), 76);
    assert_eq!(w.unit(plane).unwrap().hp(), 88);
}
