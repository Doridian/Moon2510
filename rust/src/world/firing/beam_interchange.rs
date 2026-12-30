//! Resume an electric beam during a sustained attack or a blocked launch.
use crate::replay::{Recorder, Replay};
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource, Turn};
use crate::world::*;

fn setup() -> (World, UnitId, Combat) {
    let mut world = World::new(Land::flat(16, 16).unwrap(), 12);
    let shooter = Combat {
        weapon: Some(Weapon {
            effect: Effect::Beam(Beam::Electric),
            burst_hold: Some(9),
            delay: 21,
            range: 8.into(),
            harm: 5,
            damage: 146,
            rounds: 2,
            magazine: Some(Magazine {
                capacity: 4,
                cost: 2,
                period: 40,
            }),
        }),
        ..Combat::STOCK
    };
    let hull = Combat {
        max_hp: 300,
        armor: 100,
        ..Combat::STOCK
    };
    let unit = world
        .spawn_profile(Player(0), Pos { x: 3, y: 3 }, shooter, 100)
        .unwrap();
    (world, unit, hull)
}

#[test]
fn beam_cancel_interchange_blocked_launch() {
    let (mut world, unit, hull) = setup();
    let blocker = world.spawn(Player(0), Pos { x: 5, y: 3 }).unwrap();
    let target = world
        .spawn_profile(Player(1), Pos { x: 8, y: 3 }, hull, 100)
        .unwrap();
    let clear = Pos { x: 5, y: 4 };
    let game = Session::new(world, 2).unwrap();
    let end = crate::interchange::mission_with_orders(game, "beamcover", 5, |game| {
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        let mut submit = |command| {
            let mut owner = OrderSource::new(MachineId(0), game.next_sequences()[0]).unwrap();
            assert!(host.submit(owner.issue(command).unwrap()).unwrap());
        };
        let w = game.world();
        match w.tick() {
            0 => submit(Command::Attack { unit, target }),
            5 => {
                // Clear the line exactly when an unpaid second pulse would land.
                let gun = &w.units[&unit];
                assert_eq!((gun.reload_ticks(), gun.fire_check_ticks()), (0, 6));
                assert_eq!(gun.ammo(), Some((4, 4)));
                assert_eq!(w.units[&target].hp(), 300);
                submit(Command::Move {
                    unit: blocker,
                    to: clear,
                });
            }
            _ => {}
        }
        let turn = host.seal().unwrap();
        let mut probe = game.fork();
        probe.capture_frames();
        probe.advance(turn.clone()).unwrap();
        for i in 0..crate::session::TICKS_PER_TURN {
            let w = probe.frame(i);
            let hp = match w.tick() {
                1..=11 => 300,
                12..=16 => 228,
                17..=18 => 156,
                _ => 154,
            };
            assert_eq!(w.units[&target].hp(), hp, "tick {}", w.tick());
            if w.tick() == 6 {
                assert_eq!(w.units[&blocker].pos(), clear);
            }
        }
        turn
    });
    assert_eq!(end.world().units[&unit].ammo(), Some((2, 4)));
    assert_eq!(end.world().units[&blocker].hp(), 100);
}

#[test]
fn beam_cancel_interchange() {
    let (mut world, unit, hull) = setup();
    let first = world
        .spawn_profile(Player(1), Pos { x: 4, y: 3 }, hull, 100)
        .unwrap();
    let second = world
        .spawn_profile(Player(1), Pos { x: 8, y: 5 }, hull, 100)
        .unwrap();
    let game = Session::new(world, 2).unwrap().with_fog().unwrap();
    let aim = Pos { x: 5, y: 5 };
    let end = crate::interchange::mission_with_orders(game, "beamcancel", 5, |game| {
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        let mut submit = |slot: u8, command| {
            let next = game.next_sequences()[usize::from(slot)];
            let mut source = OrderSource::new(MachineId(slot), next).unwrap();
            assert!(host.submit(source.issue(command).unwrap()).unwrap());
        };
        match game.world().tick() {
            0 => {
                submit(
                    0,
                    Command::Attack {
                        unit,
                        target: first,
                    },
                );
                submit(
                    1,
                    Command::Move {
                        unit: second,
                        to: aim,
                    },
                );
            }
            5 => {
                // The shared interchange helper restored this active beam.
                let gun = game.world().unit(unit).unwrap();
                assert!(gun.sustaining_beam());
                assert_eq!((gun.reload_ticks(), gun.fire_check_ticks()), (17, 15));
                assert_eq!(game.world().unit(second).unwrap().pos(), aim);
                submit(
                    0,
                    Command::Attack {
                        unit,
                        target: second,
                    },
                );
            }
            _ => {}
        }
        let turn = host.seal().unwrap();
        check_turn(game, &turn, unit, first, second);
        turn
    });
    assert_eq!(end.world().tick(), 30);
    assert_eq!(end.world().unit(first).unwrap().hp(), 228);
    assert_eq!(end.world().unit(second).unwrap().hp(), 154);
}

// Replay each turn independently from its starting checkpoint to inspect
// ticks between the saves used by the cross-platform recording.
fn check_turn(start: &Session, turn: &Turn<Command>, unit: UnitId, first: UnitId, second: UnitId) {
    let mut tape = Recorder::start(Vec::new(), start).unwrap();
    let mut direct = start.fork();
    let ticks = direct.advance(turn.clone()).unwrap();
    tape.record(turn, &ticks).unwrap();
    let bytes = tape.finish().unwrap();
    let (mut game, mut replay) =
        Replay::open(start.world().land().clone(), bytes.as_slice()).unwrap();
    game.capture_frames();
    assert_eq!(replay.advance(&mut game).unwrap(), Some(ticks));
    assert!(game.save() == direct.save());
    for (index, tick) in ticks.iter().enumerate() {
        let w = game.frame(index);
        assert_eq!(w.tick(), tick.number);
        let t = w.tick() as u8;
        let gun = w.unit(unit).unwrap();
        let target = if t <= 5 { first } else { second };
        assert_eq!(gun.command(), Some(Command::Attack { unit, target }));
        // Retargeting removes the entire nine-tick hold. Reload ends at
        // tick 13, but the failed check on tick 6 skips ten more ticks.
        let countdowns = match t {
            1..=5 => (22 - t, 20 - t),
            6..=16 => (13u8.saturating_sub(t), 16 - t),
            _ => (38 - t, 36 - t),
        };
        assert_eq!(
            (gun.reload_ticks(), gun.fire_check_ticks()),
            countdowns,
            "tick {t}"
        );
        assert_eq!(gun.ammo(), Some((if t < 17 { 2 } else { 0 }, 4)));
        assert_eq!(gun.ammo_timer(), 41 - u16::from(t));
        let hp = match t {
            1..=16 => 300,
            17..=21 => 228,
            22..=23 => 156,
            _ => 154,
        };
        assert_eq!(w.unit(first).unwrap().hp(), 228);
        assert_eq!(w.unit(second).unwrap().hp(), hp);
        if matches!(t, 1 | 17 | 22 | 24) {
            assert_eq!(w.shots(), &[(gun.pos(), w.unit(target).unwrap().pos())]);
        } else {
            assert!(w.shots().is_empty(), "unexpected pulse at tick {t}");
        }
    }
}
