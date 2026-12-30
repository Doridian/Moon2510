use super::*;
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource};

const US: Player = Player(0);
const THEM: Player = Player(1);
const GUN: Pos = Pos { x: 2, y: 4 };
const TARGET: Pos = Pos { x: 6, y: 4 };

fn battlefield() -> World {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    w.spawn(THEM, Pos { x: 14, y: 14 }).unwrap();
    w
}

fn armed(gun: Weapon) -> Combat {
    Combat {
        weapon: Some(gun),
        ..Combat::STOCK
    }
}

fn check(w: &World, unit: UnitId, kills: u16, rank: u8, hp: u16) {
    let shooter = w.unit(unit).unwrap();
    assert_eq!(
        (shooter.kills(), shooter.rank(), shooter.hp()),
        (kills, rank, hp)
    );
    let data = w.snapshot();
    let copy = World::restore(w.land().clone(), &data).unwrap();
    assert_eq!(copy.snapshot(), data);
}

#[test]
fn promotion_interchange() {
    let mut w = battlefield();
    let unit = w
        .spawn_profile(US, GUN, armed(Weapon::test_gun()), 50)
        .unwrap();
    let targets = [3, 4, 5, 6].map(|y| {
        w.spawn_profile(THEM, Pos { x: 3, y }, Combat::STOCK, 25)
            .unwrap()
    });
    let game = Session::new(w, 2).unwrap().with_fog().unwrap();
    let end = crate::interchange::mission_with_orders(game, "promotion", 10, |game| {
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        let w = game.world();
        let step = w.tick() as usize / 5;
        let rank = match step {
            0 => 0,
            1..=3 => 1,
            _ => 2,
        };
        check(w, unit, step.min(4) as u16, rank, 50 + 5 * u16::from(rank));
        if let Some(&target) = targets.get(step) {
            let mut source = OrderSource::new(MachineId(0), game.next_sequences()[0]).unwrap();
            assert!(
                host.submit(source.issue(Command::Attack { unit, target }).unwrap())
                    .unwrap()
            );
        }
        host.seal().unwrap()
    });
    assert_eq!(end.world().unit(unit).unwrap().max_hp(), 120);
}

#[test]
fn overkill_and_simultaneous_return_fire_credit_only_the_lethal_hit() {
    let mut w = battlefield();
    let gun = armed(Weapon::test_gun());
    let [early, lethal, late] =
        [3, 4, 5].map(|y| w.spawn_profile(US, Pos { x: 4, y }, gun, 100).unwrap());
    let target = w.spawn_profile(THEM, TARGET, gun, 50).unwrap();
    for unit in [early, lethal, late] {
        w.issue(US, Command::Attack { unit, target }).unwrap();
    }
    w.issue(
        THEM,
        Command::Attack {
            unit: target,
            target: lethal,
        },
    )
    .unwrap();
    w.step().unwrap();
    assert!(w.unit(target).is_none());
    check(&w, early, 0, 0, 100);
    // The return shot lands before scaling the remaining health.
    check(&w, lethal, 1, 1, 82);
    check(&w, late, 0, 0, 100);
}

#[test]
fn a_linked_volley_credits_its_launcher_once_on_impact_after_restore() {
    let mut w = battlefield();
    let gun = Weapon {
        effect: Effect::PointRocket(RocketKind::Original),
        damage: 31,
        range: 13.into(),
        delay: 21,
        burst_hold: Some(0),
        magazine: Some(Magazine {
            capacity: 4,
            cost: 1,
            period: 40,
        }),
        ..Weapon::test_gun()
    };
    let unit = w.spawn_profile(US, GUN, armed(gun), 100).unwrap();
    w.set_linked_guns(unit, 4).unwrap();
    let target = w.spawn_profile(THEM, TARGET, Combat::STOCK, 40).unwrap();
    w.issue(US, Command::Attack { unit, target }).unwrap();
    w.step().unwrap();
    w.issue(US, Command::Stop { unit }).unwrap();
    assert_eq!(w.projectile_segments().count(), 1);
    check(&w, unit, 0, 0, 100);
    let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    for _ in 0..30 {
        if w.unit(target).is_none() {
            break;
        }
        w.step().unwrap();
    }
    assert!(w.unit(target).is_none());
    check(&w, unit, 1, 1, 110);
}

#[test]
fn thermal_destruction_also_promotes_the_gunner() {
    let mut w = battlefield();
    let beam = Beam::Thermal;
    let unit = w
        .spawn_profile(
            US,
            GUN,
            armed(Weapon {
                effect: Effect::Beam(beam),
                burst_hold: Some(21),
                delay: 12 + 21,
                range: 8.into(),
                harm: 5,
                damage: 500,
                ..Weapon::test_gun()
            }),
            100,
        )
        .unwrap();
    let target = w
        .spawn_profile(
            THEM,
            TARGET,
            Combat {
                max_temperature: 50,
                ..Combat::STOCK
            },
            100,
        )
        .unwrap();
    w.issue(US, Command::Attack { unit, target }).unwrap();
    w.step().unwrap();
    assert!(w.unit(target).is_none());
    check(&w, unit, 1, 1, 110);
}

#[test]
fn promotion_interchange_overlapping_rocket_ranks() {
    let mut w = battlefield();
    let launcher = armed(Weapon {
        effect: Effect::PointRocket(RocketKind::Original),
        damage: 25,
        range: 13.into(),
        delay: 12,
        burst_hold: Some(0),
        magazine: Some(Magazine {
            capacity: 8,
            cost: 1,
            period: 100,
        }),
        ..Weapon::test_gun()
    });
    let unit = w.spawn_profile(US, GUN, launcher, 100).unwrap();
    let first = w.spawn_profile(THEM, TARGET, Combat::STOCK, 25).unwrap();
    let second = w
        .spawn_profile(THEM, Pos { x: 2, y: 8 }, Combat::STOCK, 100)
        .unwrap();
    let game = Session::new(w, 2).unwrap();
    let end = crate::interchange::mission_with_orders(game, "veteran", 35, |game| {
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        let w = game.world();
        let gun = w.unit(unit).unwrap();
        let victim = w.unit(second).unwrap();
        let command = match w.tick() {
            0 => Some(Command::Attack {
                unit,
                target: first,
            }),
            15 | 30 => Some(Command::Attack {
                unit,
                target: second,
            }),
            20 => {
                assert_eq!(gun.rank(), 0);
                assert_eq!(gun.reload_ticks(), 8);
                Some(Command::Stop { unit })
            }
            35 => {
                // The first kill came while the second rocket was in flight.
                assert!(w.unit(first).is_none());
                assert_eq!(gun.rank(), 1);
                assert_eq!(gun.weapon_damage(), Some(27));
                assert_eq!((gun.fire_delay(), gun.reload_ticks()), (11, 7));
                assert_eq!(w.projectile_segments().count(), 2);
                assert_eq!(victim.hp(), 100);
                Some(Command::Stop { unit })
            }
            40 => {
                assert_eq!(victim.hp(), 75);
                None
            }
            _ => None,
        };
        if let Some(order) = command {
            let mut source = OrderSource::new(MachineId(0), game.next_sequences()[0]).unwrap();
            host.submit(source.issue(order).unwrap()).unwrap();
        }
        host.seal().unwrap()
    });
    assert_eq!(end.world().unit(second).unwrap().hp(), 48);
    assert_eq!(end.world().unit(unit).unwrap().ammo(), Some((5, 8)));
}
