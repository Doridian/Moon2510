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
