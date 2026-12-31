use super::*;

const RED: Player = Player(15);
const BLUE: Player = Player(1);

fn duel() -> (World, UnitId, UnitId, UnitId) {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let launcher = Combat {
        weapon: Some(Weapon {
            effect: Effect::PointRocket(RocketKind::Original),
            damage: 50,
            rounds: 2,
            range: 8.into(),
            delay: 10,
            burst_hold: Some(0),
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    };
    let counter = Combat {
        max_hp: 500,
        weapon: Some(Weapon {
            damage: 500,
            range: 8.into(),
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    };
    let unit = w
        .spawn_profile(RED, Pos { x: 2, y: 2 }, launcher, 100)
        .unwrap();
    let near = w
        .spawn_profile(BLUE, Pos { x: 2, y: 4 }, Combat::STOCK, 40)
        .unwrap();
    let far = w
        .spawn_profile(BLUE, Pos { x: 6, y: 2 }, counter, 100)
        .unwrap();
    // Begin one kill short of the second promotion.
    w.tick = 30;
    w.last_id += 3;
    w.units.get_mut(&unit).unwrap().kills = 3;
    (w, unit, near, far)
}

fn resume(w: &World) -> World {
    let bytes = w.snapshot();
    let restored = World::restore(w.land().clone(), &bytes).unwrap();
    assert_eq!(restored.snapshot(), bytes);
    restored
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

// The first shot kills the nearer target after the second shot has left.
// Both use rank one. The third uses rank two and a shorter delay.
fn volleys(counterfire: bool) -> (World, UnitId, UnitId) {
    let (mut w, unit, near, far) = duel();
    for (i, target) in [near, far, far].into_iter().enumerate() {
        if i > 0 {
            for _ in 1..9 {
                w.step().unwrap();
            }
        }
        w.issue(RED, Command::Attack { unit, target }).unwrap();
        if counterfire && i == 2 {
            w.issue(
                BLUE,
                Command::Attack {
                    unit: far,
                    target: unit,
                },
            )
            .unwrap();
        }
        w.step().unwrap();
        if w.unit(unit).is_some() {
            w.issue(RED, Command::Stop { unit }).unwrap();
        }
        w = resume(&w);
    }
    assert!(w.unit(near).is_none());
    assert_eq!(w.projectiles.len(), 2);
    assert_eq!((w.projectiles[0].rank, w.projectiles[0].age), (1, 9));
    assert_eq!((w.projectiles[1].rank, w.projectiles[1].age), (2, 0));
    assert!(w.projectiles.iter().all(|s| s.damage == 50));
    (w, unit, far)
}

#[test]
fn rockets_keep_launch_damage_across_promotion_and_launcher_death() {
    for counterfire in [false, true] {
        let (mut w, unit, far) = volleys(counterfire);
        assert_eq!(w.unit(unit).is_none(), counterfire);
        let mut bytes = Vec::new();
        w.write_projectiles(&mut bytes);
        // Projectile count, payload and shooter ID precede the owner byte.
        assert_eq!(bytes[4 + 1 + 4], 0x1f);
        let mut hp = w.units[&far].hp();
        // Apply the bonus to each 25-damage rocket independently.
        for (ticks, damage) in [(13, 54), (9, 60)] {
            w = resume(&w);
            for _ in 0..ticks {
                w.step().unwrap();
            }
            hp -= damage;
            assert_eq!(w.units[&far].hp(), hp);
        }
        assert!(w.projectiles.is_empty());
        resume(&w);
    }
}

#[test]
fn reject_impossible_launch_ranks_timing_and_missing_kills() {
    let (w, unit, _) = volleys(false);
    assert_eq!(w.units[&unit].rank(), 2);
    assert_eq!(w.units[&unit].reload_ticks(), 8);
    // Only the older shot's launch rank determines the nine-tick gap.
    reject(&w, |w| w.projectiles[0].age -= 1);
    reject(&w, |w| w.projectiles[0].rank = 0);
    // The younger shot's rank determines the remaining reload.
    reject(&w, |w| w.projectiles[1].rank = 1);
    reject(&w, |w| w.projectiles[1].rank = 3);

    let (w, _, _) = volleys(true);
    reject(&w, |w| w.projectiles[1].rank = 9);
    reject(&w, |w| w.projectiles[1].rank = 0);
    // Four kills before the second launch plus one older rocket still in flight.
    reject(&w, |w| {
        w.projectiles[0].age = 2;
        w.tick = 5;
    });
    // The living defender's kill and the lost shooter's four cannot overlap.
    reject(&w, |w| w.last_id -= 1);
}

#[test]
fn rocket_interchange_launch_range() {
    use crate::session::Session;
    use crate::turns::{Host, MachineId, OrderSource};

    let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
    let at = |x, y| Pos { x, y };
    let origin = at(12, 12);
    let launcher = Combat {
        weapon: Some(Weapon {
            effect: Effect::PointRocket(RocketKind::Updated),
            range: 4.into(),
            burst_hold: Some(0),
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    };
    let unit = w.spawn_profile(Player(0), origin, launcher, 100).unwrap();
    // The fourth target dies while the fifth volley is in flight.
    // The sixth is one tile beyond the launcher's original range.
    let targets = [
        at(11, 12),
        at(12, 11),
        at(12, 13),
        at(14, 12),
        at(12, 8),
        at(12, 17),
    ]
    .map(|pos| {
        let hp = if origin.distance(pos) <= 2 { 25 } else { 100 };
        w.spawn_profile(BLUE, pos, Combat::STOCK, hp).unwrap()
    });
    let game = Session::new(w, 2).unwrap();
    let end = crate::interchange::mission_with_orders(game, "rocketreach", 30, |game| {
        let w = game.world();
        let gun = &w.units[&unit];
        match w.tick() {
            20 => assert_eq!((gun.kills(), gun.range()), (3, 4)),
            25 => assert_eq!((gun.kills(), gun.range()), (4, 5)),
            30 => {
                // The checkpoint restored both flights with the same base
                // range, but only the newer one has the extra tile.
                assert_eq!(gun.pos(), origin);
                assert_eq!(w.projectiles.len(), 2);
                let old = w.projectiles[0];
                let new = w.projectiles[1];
                assert_eq!((old.rank, old.range.tiles(), old.lifetime()), (1, 4, 34));
                assert_eq!((new.rank, new.range.tiles(), new.lifetime()), (2, 4, 39));
                assert_eq!(new.aim, at(12, 17));
                reject(w, |w| w.projectiles[0].aim = at(12, 7));
                reject(w, |w| w.projectiles[1].aim = at(12, 18));
                reject(w, |w| w.projectiles[1].range = 5.into());
            }
            _ => {}
        }
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        let order = match w.tick() {
            0..=25 => Some(Command::Attack {
                unit,
                target: targets[w.tick() as usize / 5],
            }),
            30 => Some(Command::Stop { unit }),
            _ => None,
        };
        if let Some(order) = order {
            let mut source = OrderSource::new(MachineId(0), game.next_sequences()[0]).unwrap();
            assert!(host.submit(source.issue(order).unwrap()).unwrap());
        }
        host.seal().unwrap()
    });
    assert_eq!(end.world().units[&targets[4]].hp(), 73);
    assert_eq!(end.world().units[&targets[5]].hp(), 70);
}

#[test]
fn lost_placement_product_still_binds_the_rocket_after_mutual_fire() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let site = w.spawn_factory(RED, Pos { x: 4, y: 5 }).unwrap();
    let enemy = w
        .spawn_profile(
            BLUE,
            Pos { x: 8, y: 5 },
            Combat {
                weapon: Some(Weapon {
                    range: 8.into(),
                    damage: 500,
                    ..Weapon::test_gun()
                }),
                ..Combat::STOCK
            },
            100,
        )
        .unwrap();
    let design = PlacedProduct {
        capacity: None,
        side: 2,
        ids: [1 << 16, 2 << 16],
        dual: false,
        repair: 0,
        product: Product {
            price: 100,
            ticks: 4,
            combat: Combat {
                travel: Travel::vehicle(2),
                weapon: Some(Weapon {
                    effect: Effect::PointRocket(RocketKind::Original),
                    damage: 36,
                    range: 8.into(),
                    delay: 20,
                    burst_hold: Some(0),
                    ..Weapon::test_gun()
                }),
                ..Combat::STOCK
            },
        },
    };
    let plant = GridSite {
        footprint: GridKind::EdPlant.footprint(64).unwrap(),
        kind: GridKind::EdPlant,
        parent: None,
    };
    w.spawn_grid_site(RED, Pos { x: 4, y: 9 }, plant, Combat::STOCK, 100)
        .unwrap();
    w.set_placed_products([(RED.0, design)].into()).unwrap();
    assert!(w.grid_power().contains(&site));
    w.issue(RED, Command::Produce { unit: site }).unwrap();
    for _ in 0..4 {
        w.step().unwrap();
    }
    let id = w.units().last().unwrap().id;
    w.issue(
        RED,
        Command::Attack {
            unit: id,
            target: enemy,
        },
    )
    .unwrap();
    w.issue(
        BLUE,
        Command::Attack {
            unit: enemy,
            target: id,
        },
    )
    .unwrap();
    w.step().unwrap();
    assert!(w.unit(id).is_none());
    assert_eq!(w.projectiles.len(), 1);
    let w = resume(&w);
    reject(&w, |f| f.projectiles[0].owner = BLUE);
    reject(&w, |f| f.projectiles[0].damage += 1);
    reject(&w, |f| f.projectiles[0].range = 9.into());
    reject(&w, |f| f.projectiles[0].guns = 2);
    reject(&w, |f| {
        f.projectiles[0].payload = Payload::Rocket(RocketKind::Original, RocketPath::SharedAir, 1)
    });
    reject(&w, |f| f.projectiles[0].age = 1);
}
