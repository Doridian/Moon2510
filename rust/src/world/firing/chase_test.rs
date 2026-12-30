use crate::world::*;

const US: Player = Player(0);
const THEM: Player = Player(1);
const FROM: Pos = Pos { x: 2, y: 4 };
const EDGE: Pos = Pos { x: 5, y: 4 };
const OUT: Pos = Pos { x: 6, y: 4 };

fn roster() -> (World, UnitId, UnitId) {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let gun = Combat {
        travel: Travel::vehicle(20),
        weapon: Some(Weapon {
            effect: Effect::Traced,
            burst_hold: Some(0),
            magazine: Some(Magazine {
                capacity: 4,
                cost: 1,
                period: 40,
            }),
            ..Weapon::test_gun()
        }),
        ..Combat::STOCK
    };
    let runner = Combat {
        travel: Travel::vehicle(2),
        ..Combat::STOCK
    };
    let unit = w.spawn_profile(US, FROM, gun, 100).unwrap();
    let target = w.spawn_profile(THEM, EDGE, runner, 100).unwrap();
    (w, unit, target)
}

fn duel() -> (World, UnitId, UnitId) {
    let (mut w, unit, target) = roster();
    w.issue(US, Command::Attack { unit, target }).unwrap();
    w.issue(
        THEM,
        Command::Move {
            unit: target,
            to: OUT,
        },
    )
    .unwrap();
    (w, unit, target)
}

#[test]
fn a_visible_retreat_preserves_the_next_check_across_a_turn_boundary() {
    let (mut w, unit, target) = duel();
    w.enable_fog().unwrap();
    for tick in 1..=5 {
        w.step().unwrap();
        assert_eq!(w.shots().len(), usize::from(tick == 1));
        assert_eq!(w.unit(unit).unwrap().fire_check_ticks(), 11 - tick);
    }
    assert_eq!(w.unit(target).unwrap().pos(), OUT);
    let gun = w.unit(unit).unwrap();
    assert_eq!(gun.reload_ticks(), 1);
    assert_eq!(gun.travel_progress(), 3);
    let mut resumed = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    for world in [&mut w, &mut resumed] {
        world.issue(US, Command::Attack { unit, target }).unwrap();
        world
            .issue(
                THEM,
                Command::Move {
                    unit: target,
                    to: EDGE,
                },
            )
            .unwrap();
    }
    // The gun reloads on tick 6. The runner returns on tick 7, but the
    // original check at tick 1 bars another round until tick 12.
    for tick in 6..=12 {
        w.step().unwrap();
        resumed.step().unwrap();
        assert_eq!(w.snapshot(), resumed.snapshot());
        assert_eq!(w.shots(), resumed.shots());
        let gun = w.unit(unit).unwrap();
        assert_eq!(gun.pos(), FROM);
        if tick >= 7 {
            assert_eq!(w.unit(target).unwrap().pos(), EDGE);
        }
        if tick < 12 {
            assert!(w.shots().is_empty());
            assert_eq!(gun.ammo(), Some((3, 4)));
            assert_eq!(gun.fire_check_ticks(), 11 - tick);
        } else {
            assert_eq!(w.shots(), &[(FROM, EDGE)]);
            assert_eq!(gun.ammo(), Some((2, 4)));
            assert_eq!(w.unit(target).unwrap().hp(), 50);
        }
    }
}

#[test]
fn a_chase_can_finish_a_countdown_but_cannot_start_one() {
    let (mut w, unit, target) = duel();
    for _ in 0..15 {
        w.step().unwrap();
    }
    let gun = w.unit(unit).unwrap();
    assert_eq!(gun.command(), Some(Command::Attack { unit, target }));
    assert_eq!((gun.fire_check_ticks(), gun.reload_ticks()), (0, 0));
    assert_eq!(gun.ammo(), Some((3, 4)));
    w.issue(
        THEM,
        Command::Move {
            unit: target,
            to: EDGE,
        },
    )
    .unwrap();
    w.step().unwrap();
    w.step().unwrap();
    assert_eq!(w.shots(), &[(FROM, EDGE)]);
}

#[test]
fn an_out_of_range_aa_mount_does_not_inherit_the_ground_check() {
    let (mut w, unit, target) = duel();
    let short_aa = Weapon {
        range: 1.into(),
        burst_hold: Some(0),
        ..Weapon::test_gun()
    };
    w.configure_aviation(unit, None, AirWeapon::Separate(short_aa))
        .unwrap();
    w.configure_aviation(target, Some(false), AirWeapon::None)
        .unwrap();
    w.issue(THEM, Command::Stop { unit: target }).unwrap();
    w.step().unwrap();
    assert_eq!(w.unit(unit).unwrap().fire_check_ticks(), 10);
    w.issue(
        THEM,
        Command::Move {
            unit: target,
            to: OUT,
        },
    )
    .unwrap();
    w.step().unwrap();
    assert!(w.unit(target).unwrap().airborne());
    let gun = w.unit(unit).unwrap();
    assert_eq!(gun.command(), Some(Command::Attack { unit, target }));
    assert_eq!(gun.fire_check_ticks(), 0);
    assert_eq!(gun.anti_air_reload(), Some(0));
    assert_eq!(gun.reload_ticks(), 4);
    World::restore(w.land().clone(), &w.snapshot()).unwrap();
}

#[test]
fn out_of_range_checks_must_have_aged_on_a_plausible_explicit_chase() {
    let (mut w, unit, target) = duel();
    w.step().unwrap();
    w.step().unwrap();
    assert_eq!(w.unit(unit).unwrap().fire_check_ticks(), 9);
    World::restore(w.land().clone(), &w.snapshot()).unwrap();
    let invalid = |bad: World| {
        assert!(World::restore(bad.land().clone(), &bad.snapshot()).is_err());
    };
    let mut fresh = w.clone();
    fresh
        .units
        .get_mut(&unit)
        .unwrap()
        .check
        .as_mut()
        .unwrap()
        .skip = 10;
    invalid(fresh);
    let mut far = w.clone();
    far.units.get_mut(&target).unwrap().pos.x = 8;
    invalid(far);
    let Role::Vehicle { order, .. } = &mut w.units.get_mut(&unit).unwrap().role else {
        unreachable!()
    };
    *order = Order::AttackMove(FROM);
    invalid(w);
}

#[test]
fn firing_chase_interchange() {
    use crate::session::Session;
    use crate::turns::{Host, MachineId, OrderSource};

    let (w, unit, target) = roster();
    let game = Session::new(w, 2).unwrap().with_fog().unwrap();
    let end = crate::interchange::mission_with_orders(game, "chase", 5, |game| {
        let w = game.world();
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        let mut submit = |slot: u8, command| {
            let mut source =
                OrderSource::new(MachineId(slot), game.next_sequences()[usize::from(slot)])
                    .unwrap();
            assert!(host.submit(source.issue(command).unwrap()).unwrap());
        };
        match w.tick() {
            0 => {
                submit(0, Command::Attack { unit, target });
                submit(
                    1,
                    Command::Move {
                        unit: target,
                        to: OUT,
                    },
                );
            }
            5 => {
                assert_eq!(w.unit(target).unwrap().pos(), OUT);
                assert_eq!(w.unit(unit).unwrap().fire_check_ticks(), 6);
                submit(
                    1,
                    Command::Move {
                        unit: target,
                        to: EDGE,
                    },
                );
            }
            10 => {
                assert_eq!(w.unit(target).unwrap().pos(), EDGE);
                assert_eq!(w.unit(target).unwrap().hp(), 75);
                assert_eq!(w.unit(unit).unwrap().fire_check_ticks(), 1);
            }
            15 => {
                assert_eq!(w.unit(target).unwrap().hp(), 50);
                assert_eq!(w.unit(unit).unwrap().fire_check_ticks(), 7);
            }
            _ => {}
        }
        host.seal().unwrap()
    });
    assert_eq!(end.world().unit(target).unwrap().hp(), 25);
}
