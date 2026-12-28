//! Interchange exercise for timed movement across turn boundaries.
use super::*;
use crate::replay::{self, Recorder};
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource};
use std::io::Write;

#[test]
fn timed_movement_interchange() {
    let land = Land::flat(32, 32).unwrap();
    let mut world = World::new(land.clone(), 2510);
    let mut spawn = |side, x, y, straight, damage| {
        let id = world.spawn(Player(side), Pos { x, y }).unwrap();
        let profile = Combat {
            max_hp: 100,
            armor: 0,
            sight: 2,
            travel: Travel::Vehicle { straight },
            shield: None,
            weapon: Some(Weapon {
                burst_hold: Some(3),
                damage,
                delay: 7,
                range: 3.into(),
                harm: 2,
                magazine: None,
            }),
        };
        world.set_initial_profile(id, profile, 100).unwrap();
        id
    };
    let first = spawn(0, 5, 8, 8, 33);
    let second = spawn(0, 7, 8, 8, 27);
    let enemy = spawn(1, 20, 17, 9, 10);
    let mut game = Session::new(world, 2).unwrap().with_fog().unwrap();
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let mut checkpoint = None;
    let mut restored_aim = false;
    let mut trace = Vec::new();
    let contested = Pos { x: 6, y: 8 };
    let sees_enemy = |w: &World| w.visible_unit(Player(0), w.unit(enemy).unwrap());
    assert!(!sees_enemy(game.world()));

    while !game.world().finished() && game.world().tick() < 220 {
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        for player in [1, 0] {
            let seq = game.next_sequences()[usize::from(player)];
            let mut source = OrderSource::new(MachineId(player), seq).unwrap();
            let mut send = |cmd| {
                assert!(host.submit(source.issue(cmd).unwrap()).unwrap());
            };
            match (game.world().tick(), player) {
                // Repeat within and across turns. Lower ID wins the collision
                // despite arriving last in the command stream.
                (0 | 5, 0) => {
                    for unit in [second, first, first] {
                        send(Command::Move {
                            unit,
                            to: contested,
                        });
                    }
                }
                (0 | 5, 1) => send(Command::Move {
                    unit: enemy,
                    to: Pos { x: 12, y: 9 },
                }),
                (10, 0) => send(Command::Stop { unit: second }),
                (75, 0) => {
                    for unit in [first, second] {
                        send(Command::Attack {
                            unit,
                            target: enemy,
                        });
                    }
                }
                (75, 1) => send(Command::Attack {
                    unit: enemy,
                    target: first,
                }),
                _ => (),
            }
        }
        let turn = host.seal().unwrap();
        let ticks = game.advance(turn.clone()).unwrap();
        tape.record(&turn, &ticks).unwrap();
        trace.extend(ticks);
        let w = game.world();
        match w.tick() {
            10 => {
                assert_eq!(w.unit(first).unwrap().pos(), contested);
                assert_eq!(w.unit(second).unwrap().pos(), Pos { x: 7, y: 8 });
                let mover = w.unit(enemy).unwrap();
                assert_eq!(mover.pos(), Pos { x: 20, y: 17 });
                assert_eq!((mover.travel_progress(), mover.diagonal_ticks()), (10, 12));
                let save = game.save();
                game = Session::restore(land.clone(), &save).unwrap();
                assert_eq!(game.save(), save);
                checkpoint = Some(save);
            }
            15 => assert_eq!(w.unit(enemy).unwrap().pos(), Pos { x: 19, y: 16 }),
            60 => assert!(!sees_enemy(w)),
            75 => assert!(sees_enemy(w)),
            _ if !restored_aim && w.units().any(|u| u.fire_check_ticks() > 0) => {
                let save = game.save();
                game = Session::restore(land.clone(), &save).unwrap();
                assert_eq!(game.save(), save);
                restored_aim = true;
            }
            _ => (),
        }
    }
    assert!(restored_aim);
    assert_eq!(game.world().winner(), Some(Player(0)));
    assert!(game.world().unit(first).unwrap().hp() < 100);
    let recording = tape.finish().unwrap();
    let mut replayed = Vec::new();
    let end = replay::play(land, &recording[..], |tick| replayed.push(tick)).unwrap();
    assert_eq!(trace, replayed);
    assert_eq!(game.save(), end.save());
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let write = |name: &str, bytes: &[u8]| {
            std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                .unwrap()
                .write_all(bytes)
                .unwrap();
        };
        let mut log = Vec::new();
        for tick in trace {
            writeln!(log, "{tick}").unwrap();
        }
        write("travel.txt", &log);
        write("travel.rec", &recording);
        write("travel-mid.save", &checkpoint.unwrap());
        write("travel.save", &game.save());
    }
}
