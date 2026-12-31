use super::*;
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource};

const BASE: Player = Player(0);
const ENEMY: Player = Player(1);
const TARGET: Pos = Pos { x: 8, y: 4 };

fn opening() -> (World, UnitId, UnitId, UnitId) {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let site = LcSite {
        footprint: Footprint::SINGLE,
        kind: 2,
        panels: 1,
        generation: 0,
        demand: 0,
        guns: 0,
        battery_room: 0,
        loading_ticks: 0,
        sale_ticks: 0,
    };
    w.spawn_lc_site(BASE, Pos { x: 3, y: 5 }, site, Combat::STOCK, 100)
        .unwrap();
    let panel = w
        .spawn_lc_site(
            BASE,
            Pos { x: 4, y: 6 },
            LcSite {
                kind: 23,
                panels: 0,
                generation: 15,
                ..site
            },
            Combat::STOCK,
            100,
        )
        .unwrap();
    let tower = w
        .spawn_lc_site(
            BASE,
            Pos { x: 4, y: 4 },
            LcSite {
                kind: 0,
                panels: 0,
                guns: 2,
                demand: 15,
                ..site
            },
            Combat {
                weapon: Some(Weapon {
                    damage: 31,
                    range: 8.into(),
                    delay: 20,
                    effect: Effect::PointRocket(RocketKind::Original),
                    burst_hold: Some(0),
                    ..Weapon::test_gun()
                }),
                ..Combat::STOCK
            },
            100,
        )
        .unwrap();
    let enemy = w
        .spawn_profile(
            ENEMY,
            TARGET,
            Combat {
                armor: 50,
                weapon: Some(Weapon {
                    damage: 100,
                    range: 8.into(),
                    ..Weapon::test_gun()
                }),
                ..Combat::STOCK
            },
            100,
        )
        .unwrap();
    (w, tower, panel, enemy)
}

#[test]
fn placed_lc_tower_interchange() {
    let (w, tower, panel, enemy) = opening();
    let game = Session::new(w, 2).unwrap().with_fog().unwrap();
    let initial = game.world().clone();
    let end = crate::interchange::mission_with_orders(game, "solar", 10, |game| {
        let w = game.world();
        let gun = w.unit(tower).unwrap();
        assert_eq!(gun.lc_guns(), 2);
        assert!(gun.shared_anti_air());
        assert_eq!(gun.anti_air_reload(), Some(gun.reload_ticks()));
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        match w.tick() {
            0 => assert!(w.powered(tower)),
            5 => {
                assert!(w.powered(tower));
                assert_eq!(gun.reload_ticks(), 16);
                assert_eq!(gun.fire_check_ticks(), 6);
                assert_eq!(w.projectile_trails().count(), 1);
                let mut source =
                    OrderSource::new(MachineId(ENEMY.0), game.next_sequences()[1]).unwrap();
                let attack = Command::Attack {
                    unit: enemy,
                    target: panel,
                };
                assert!(host.submit(source.issue(attack).unwrap()).unwrap());
            }
            10 => {
                // Restored after the panel's loss, with the volley still moving.
                assert!(w.unit(panel).is_none());
                assert!(!w.powered(tower));
                assert_eq!(gun.reload_ticks(), 11);
                assert_eq!(gun.fire_check_ticks(), 0);
                assert_eq!(w.projectile_segments().count(), 1);
                let mut bytes = Vec::new();
                w.write_projectiles(&mut bytes);
                // One path, original ground rocket, one round per gun, two guns.
                assert_eq!(&bytes[..5], &[1, 0, 0, 0, 20 | (1 << 6)]);
                assert!(w.matches_skirmish_placements(&initial));
            }
            20 => {
                assert_eq!(gun.reload_ticks(), 1);
                assert_eq!(w.projectile_trails().count(), 1);
                // The countershot promoted the enemy when the panel fell.
                assert_eq!(w.unit(enemy).unwrap().hp(), 110);
            }
            25 | 30 => {
                assert_eq!(gun.reload_ticks(), 0);
                assert_eq!(w.projectile_trails().count(), 0);
                // Each impact loses its own fractional point to 50% armor.
                assert_eq!(w.unit(enemy).unwrap().hp(), 110 - 2 * 15);
            }
            _ => {}
        }
        host.seal().unwrap()
    });
    let w = end.world();
    assert_eq!(w.tick(), 35);
    assert!(!w.powered(tower));
    assert_eq!(w.projectile_trails().count(), 0);
    assert_eq!(w.unit(enemy).unwrap().hp(), 80);
    assert_eq!(
        Session::restore(w.land().clone(), &end.save())
            .unwrap()
            .save(),
        end.save()
    );
}

#[test]
fn placed_lc_tower_interchange_preserves_both_mounts_and_one_impact() {
    let (mut w, tower, panel, enemy) = opening();
    for tick in 1..=23 {
        if tick == 6 {
            w.issue(
                ENEMY,
                Command::Attack {
                    unit: enemy,
                    target: panel,
                },
            )
            .unwrap();
        }
        w.step().unwrap();
        let bytes = w.snapshot();
        let resumed = World::restore(w.land().clone(), &bytes).unwrap();
        assert_eq!(resumed.snapshot(), bytes);
        if tick == 10 {
            let mut displaced = resumed.clone();
            displaced.units.get_mut(&tower).unwrap().pos.x -= 1;
            assert!(World::restore(w.land().clone(), &displaced.snapshot()).is_err());
        }
        if tick == 6 {
            let mut wrong = resumed.clone();
            let Role::Lc(site, _) = &mut wrong.units.get_mut(&tower).unwrap().role else {
                panic!("expected LC tower");
            };
            site.guns = 1;
            assert!(World::restore(w.land().clone(), &wrong.snapshot()).is_err());
        }
        if tick < 23 {
            assert!(w.projectile_impacts().is_empty());
            assert_eq!(w.projectile_segments().count(), 1);
        } else {
            assert_eq!(
                w.projectile_impacts(),
                &[ProjectileImpact {
                    layer: Layer::Surface,
                    tile: TARGET,
                    kind: ProjectileKind::Rocket,
                    airborne: false,
                }]
            );
            assert_eq!(w.unit(enemy).unwrap().hp(), 80);
        }
        w = resumed;
    }
}
