use super::*;

const RED: Player = Player(0);
const BLUE: Player = Player(1);

fn battery() -> (World, [UnitId; 2], UnitId) {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let ion = Combat {
        weapon: Some(Weapon {
            effect: Effect::Ion(IonSpeed::Updated),
            rounds: 1,
            harm: 5,
            damage: 100,
            delay: 20,
            burst_hold: Some(0),
            magazine: Some(Magazine {
                capacity: 2,
                cost: 1,
                period: 50,
            }),
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    };
    let guns = [Pos { x: 3, y: 3 }, Pos { x: 4, y: 2 }]
        .map(|at| w.spawn_profile(RED, at, ion, 100).unwrap());
    // A conventional gun keeps the battle live even after a shutdown.
    w.spawn(RED, Pos { x: 1, y: 1 }).unwrap();
    let defender = Combat {
        electronics: Some(Electronics {
            threshold: 500,
            recovers: false,
        }),
        weapon: Some(Weapon {
            damage: 100,
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    };
    let target = w
        .spawn_profile(BLUE, Pos { x: 4, y: 3 }, defender, 100)
        .unwrap();
    (w, guns, target)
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

#[test]
fn restore_checks_the_launch_against_its_source_and_paid_reload() {
    let (mut w, [unit, _], target) = battery();
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    w.step().unwrap();
    let w = resume(&w);
    assert_eq!(w.projectiles.len(), 1);
    assert_eq!(w.projectiles[0].age, 0);
    reject(&w, |w| w.projectiles[0].age = 1);
    reject(&w, |w| w.projectiles[0].source = UnitId::new(99).unwrap());
    reject(&w, |w| w.projectiles[0].owner = BLUE);
    reject(&w, |w| w.projectiles[0].from.y += 1);
    reject(&w, |w| w.projectiles[0].layer = Layer::Tunnel);
    reject(&w, |w| w.projectiles[0].aim.x = 15);
    reject(&w, |w| w.projectiles[0].range = 4.into());
    reject(&w, |w| w.projectiles[0].damage += 1);
    reject(&w, |w| {
        let gun = w.units.get_mut(&unit).unwrap();
        gun.rounds = 2;
        gun.ammo_ticks = 0;
        gun.check = None;
    });
    reject(&w, |w| {
        let Role::Vehicle { reload, .. } = &mut w.units.get_mut(&unit).unwrap().role else {
            unreachable!()
        };
        *reload = 0;
    });
}

#[test]
fn restore_rejects_an_expired_shot_even_when_its_launch_tick_is_valid() {
    let (mut w, [unit, _], target) = battery();
    // A three-tile gun allows twelve ticks of flight. The projected
    // position at that age is still inside the map.
    for _ in 0..12 {
        w.step().unwrap();
    }
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    w.step().unwrap();
    let w = resume(&w);
    reject(&w, |w| w.projectiles[0].age = 12);
}

#[test]
fn restore_requires_unique_launches_oldest_first_then_by_shooter() {
    for staggered in [false, true] {
        let (mut w, [first, second], target) = battery();
        w.issue(
            RED,
            Command::Attack {
                unit: second,
                target,
            },
        )
        .unwrap();
        if staggered {
            w.step().unwrap();
        }
        w.issue(
            RED,
            Command::Attack {
                unit: first,
                target,
            },
        )
        .unwrap();
        w.step().unwrap();
        let w = resume(&w);
        assert_eq!(w.projectiles.len(), 2);
        assert_eq!(w.projectiles[0].age, u16::from(staggered));
        assert_eq!(
            w.projectiles[0].source,
            if staggered { second } else { first }
        );
        assert_eq!(w.projectiles[1].age, 0);
        reject(&w, |w| w.projectiles.swap(0, 1));
        reject(&w, |w| w.projectiles.extend_from_within(1..));
    }
}

#[test]
fn simultaneous_counterfire_cannot_recall_an_ion_shot() {
    let (mut w, [unit, _], target) = battery();
    w.issue(RED, Command::Attack { unit, target }).unwrap();
    w.issue(
        BLUE,
        Command::Attack {
            unit: target,
            target: unit,
        },
    )
    .unwrap();
    w.step().unwrap();
    assert!(w.unit(unit).is_none());
    assert!(w.projectile_impacts().is_empty());
    assert!(!w.finished());
    assert_eq!(w.projectiles.len(), 1);
    assert_eq!(w.projectiles[0].source, unit);
    reject(&w, |w| w.projectiles[0].owner = Player(2));
    reject(&w, |w| w.projectiles[0].damage = 0);
    for age in 1..=3 {
        let mut restored = resume(&w);
        assert!(restored.projectile_impacts().is_empty());
        w.step().unwrap();
        restored.step().unwrap();
        assert_eq!(restored.snapshot(), w.snapshot());
        assert_eq!(restored.projectile_impacts(), w.projectile_impacts());
        let defender = w.unit(target).unwrap();
        if age == 2 {
            assert_eq!(
                w.projectile_impacts(),
                &[ProjectileImpact {
                    layer: Layer::Surface,
                    tile: defender.pos(),
                    kind: ProjectileKind::Ion,
                    airborne: false
                }]
            );
        } else {
            assert!(w.projectile_impacts().is_empty());
        }
        assert_eq!(defender.hp(), defender.max_hp());
        let damage = match age {
            1 => 0,
            2 => 1000,
            _ => 999,
        };
        assert_eq!(defender.electronics(), Some((damage, 500)));
        assert_eq!(w.projectiles.len(), usize::from(age == 1));
    }
}
