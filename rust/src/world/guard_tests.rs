use super::*;
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource};

const RED: Player = Player(0);
const BLUE: Player = Player(1);
const FROM: Pos = Pos { x: 3, y: 4 };
const NEAR: Pos = Pos { x: 5, y: 4 };
const FAR: Pos = Pos { x: 7, y: 4 };

fn opening(magazine: Option<Magazine>) -> (World, UnitId) {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let combat = Combat {
        sight: 1,
        weapon: Some(Weapon {
            range: 8.into(),
            delay: 8,
            burst_hold: Some(0),
            magazine,
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    };
    let unit = w.spawn_profile(RED, FROM, combat, 100).unwrap();
    (w, unit)
}

fn restore(w: &World) -> World {
    let bytes = w.snapshot();
    let copy = World::restore(w.land().clone(), &bytes).unwrap();
    assert_eq!(copy.snapshot(), bytes);
    copy
}

fn guard(w: &mut World, enabled: bool) {
    w.issue(RED, Command::GuardIdle { enabled }).unwrap();
    assert_eq!(w.guard_idle(RED), enabled);
    assert!(!w.guard_idle(BLUE));
}

#[test]
fn tower_interchange_idlefire() {
    let (mut w, unit) = opening(None);
    // Give the farther target the lower ID. The first shot kills the
    // nearer target and leaves the gun reloading against the survivor.
    let far = w.spawn(BLUE, FAR).unwrap();
    let near = w.spawn_profile(BLUE, NEAR, Combat::STOCK, 25).unwrap();
    assert!(w.can_guard_idle(RED));
    assert!(!w.guard_idle(RED));
    let game = Session::new(w, 2).unwrap().with_fog().unwrap();
    let end = crate::interchange::mission_with_orders(game, "idlefire", 10, |game| {
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        let w = game.world();
        let gun = &w.units[&unit];
        assert_eq!(gun.pos(), FROM);
        assert_eq!(gun.command(), None);
        assert!(!w.guard_idle(BLUE));
        assert_eq!(w.guard_idle(RED), matches!(w.tick(), 10 | 20));
        match w.tick() {
            5 => assert_eq!(w.units[&near].hp(), 25),
            10 => {
                // The native checkpoint restored an idle firing check.
                assert!(w.unit(near).is_none());
                assert_eq!(gun.kills(), 1);
                assert_eq!(gun.check.unwrap().target, far);
                assert_eq!((gun.reload_ticks(), gun.fire_check_ticks()), (4, 7));
            }
            15 => assert_eq!((gun.reload_ticks(), gun.fire_check_ticks()), (0, 0)),
            _ => {}
        }
        // Rank one changes the second shot from 25 to 27.
        assert_eq!(w.units[&far].hp(), if w.tick() < 20 { 100 } else { 73 });
        if matches!(w.tick(), 5 | 10 | 15 | 20) {
            let mut owner = OrderSource::new(MachineId(0), game.next_sequences()[0]).unwrap();
            let command = Command::GuardIdle {
                enabled: matches!(w.tick(), 5 | 15),
            };
            assert!(host.submit(owner.issue(command).unwrap()).unwrap());
        }
        host.seal().unwrap()
    });
    assert!(!end.world().guard_idle(RED));
    assert_eq!(end.world().units[&far].hp(), 73);
}

#[test]
fn switching_off_preserves_reload_and_a_dry_guard_waits_for_its_next_check() {
    let (mut w, unit) = opening(Some(Magazine {
        capacity: 1,
        cost: 1,
        period: 15,
    }));
    let target = w.spawn(BLUE, NEAR).unwrap();
    guard(&mut w, true);
    w.step().unwrap();
    assert_eq!(w.shots(), &[(FROM, NEAR)]);
    assert_eq!(w.units[&unit].fire_check_ticks(), 10);
    guard(&mut w, false);
    let mut w = restore(&w);
    let gun = &w.units[&unit];
    assert_eq!((gun.reload_ticks(), gun.fire_check_ticks()), (8, 0));
    assert_eq!(gun.ammo(), Some((0, 1)));
    assert_eq!(gun.ammo_timer(), 15);
    while w.tick() < 9 {
        w.step().unwrap();
    }
    guard(&mut w, true);
    w.step().unwrap();
    let mut w = restore(&w);
    let gun = &w.units[&unit];
    assert_eq!((gun.reload_ticks(), gun.fire_check_ticks()), (0, 10));
    assert_eq!(gun.ammo(), Some((0, 1)));
    while w.tick() < 20 {
        w.step().unwrap();
        assert!(w.shots().is_empty());
    }
    assert_eq!(w.units[&unit].ammo(), Some((1, 1)));
    w.step().unwrap();
    assert_eq!(w.shots(), &[(FROM, NEAR)]);
    assert_eq!(w.units[&target].hp(), 50);
}

#[test]
fn a_guard_never_follows_a_contact_across_the_sight_boundary() {
    let (mut w, unit) = opening(None);
    let hidden = Pos { x: 8, y: 4 };
    let enemy = w.spawn(BLUE, hidden).unwrap();
    w.enable_fog().unwrap();
    guard(&mut w, true);
    assert!(w.units[&unit].reaches_target_from(FROM, &w.units[&enemy]));
    assert!(!w.visible_unit(RED, &w.units[&enemy]));
    w.step().unwrap();
    assert!(w.shots().is_empty());
    assert_eq!(w.units[&unit].fire_check_ticks(), 0);
    w.issue(
        BLUE,
        Command::Move {
            unit: enemy,
            to: FAR,
        },
    )
    .unwrap();
    w.step().unwrap();
    assert_eq!(w.shots(), &[(FROM, FAR)]);
    let mut w = restore(&w);
    w.issue(
        BLUE,
        Command::Move {
            unit: enemy,
            to: hidden,
        },
    )
    .unwrap();
    for _ in 0..16 {
        w.step().unwrap();
        assert!(!w.visible_unit(RED, &w.units[&enemy]));
        assert!(w.shots().is_empty());
        assert_eq!(w.units[&unit].pos(), FROM);
        assert_eq!(w.units[&unit].fire_check_ticks(), 0);
    }
    assert!(restore(&w).guard_idle(RED));
}

#[test]
fn switching_guard_never_replaces_explicit_movement_or_targeting() {
    let (mut w, unit) = opening(None);
    let near = w.spawn(BLUE, NEAR).unwrap();
    let target = w.spawn(BLUE, FAR).unwrap();
    let to = Pos { x: 3, y: 1 };
    let movement = Command::Move { unit, to };
    w.issue(RED, movement).unwrap();
    guard(&mut w, true);
    w.step().unwrap();
    assert_eq!(w.units[&unit].command(), Some(movement));
    assert_eq!(w.units[&unit].pos(), Pos { x: 3, y: 3 });
    assert!(w.shots().is_empty());
    let attack = Command::Attack { unit, target };
    w.issue(RED, attack).unwrap();
    w.step().unwrap();
    guard(&mut w, false);
    let w = restore(&w);
    assert_eq!(w.units[&unit].command(), Some(attack));
    assert_eq!(w.units[&unit].fire_check_ticks(), 10);
    assert_eq!(w.units[&near].hp(), 100);
    assert_eq!(w.units[&target].hp(), 75);
}

#[test]
fn disabling_an_idle_ship_preserves_a_tanks_explicit_hold() {
    let mut w = World::new(Land::arena(), 12);
    let gun = Combat {
        weapon: Some(Weapon {
            burst_hold: Some(0),
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    };
    let ship = Combat {
        travel: Travel::Ship {
            shallow: 7,
            deep: 11,
        },
        ..gun
    };
    let at = Pos { x: 9, y: 4 };
    let boat = w.spawn_profile(RED, at, ship, 100).unwrap();
    let tank = w.spawn_profile(RED, NEAR, gun, 100).unwrap();
    let target = w.spawn(BLUE, FAR).unwrap();
    let hold = Command::AttackMove {
        unit: tank,
        to: NEAR,
    };
    w.issue(RED, hold).unwrap();
    guard(&mut w, true);
    w.step().unwrap();
    assert_eq!(w.shots(), &[(at, FAR), (NEAR, FAR)]);
    assert_eq!(w.units[&target].hp(), 50);
    assert_eq!(w.units[&boat].fire_check_ticks(), 10);
    let mut bad = w.clone();
    bad.guard_idle = 0;
    assert!(World::restore(w.land().clone(), &bad.snapshot()).is_err());
    guard(&mut w, false);
    let w = restore(&w);
    assert_eq!(w.units[&boat].command(), None);
    assert_eq!(w.units[&boat].fire_check_ticks(), 0);
    assert_eq!(w.units[&tank].command(), Some(hold));
    assert_eq!(w.units[&tank].fire_check_ticks(), 10);
}
