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

fn shore_world() -> (World, UnitId) {
    let mut w = World::new(Land::arena(), 12);
    let id = w.spawn(Player(0), Pos { x: 7, y: 4 }).unwrap();
    let profile = Combat {
        max_hp: 100,
        armor: 10,
        sight: 2,
        travel: Travel::Amphibious {
            straight: 5,
            shallow: 8,
            deep: 13,
        },
        shield: None,
        weapon: None,
    };
    w.set_initial_profile(id, profile, 100).unwrap();
    w.spawn(Player(1), Pos { x: 26, y: 2 }).unwrap();
    (w, id)
}

#[test]
fn flooded_tiles_require_the_deployed_hull_and_matching_liquid() {
    let (mut w, id) = shore_world();
    let to = Pos { x: 12, y: 4 };
    let cmd = Command::Move { unit: id, to };
    w.issue(Player(0), cmd).unwrap();
    for _ in 0..33 {
        w.step().unwrap();
    }
    assert_eq!(w.unit(id).unwrap().pos(), Pos { x: 10, y: 4 });
    let bytes = w.snapshot();
    let land = w.land().clone();
    assert!(World::restore(land.clone().with_lava(true), &bytes).is_err());
    for travel in [
        Travel::Vehicle { straight: 5 },
        Travel::Amphibious {
            straight: 5,
            shallow: 8,
            deep: 0,
        },
        Travel::Amphibious {
            straight: 5,
            shallow: 8,
            deep: 3,
        },
    ] {
        w.units.get_mut(&id).unwrap().combat.travel = travel;
        assert!(World::restore(land.clone(), &w.snapshot()).is_err());
    }
    let mut w = World::restore(land, &bytes).unwrap();
    w.step().unwrap();
    assert_eq!(w.unit(id).unwrap().pos(), Pos { x: 11, y: 4 });
}

#[test]
fn shoreline_interchange() {
    let (w, unit) = shore_world();
    let mut g = Session::new(w, 2).unwrap().with_fog().unwrap();
    let mut tape = Recorder::start(Vec::new(), &g).unwrap();
    let mut log = Vec::new();
    let mut mid = None;
    while g.world().tick() < 110 {
        let mut host = Host::resume(g.next_turn(), g.next_sequences()).unwrap();
        let to = match g.world().tick() {
            0 => Some(Pos { x: 12, y: 4 }),
            50 => Some(Pos { x: 13, y: 5 }),
            70 => Some(Pos { x: 18, y: 5 }),
            _ => None,
        };
        if let Some(to) = to {
            let mut src = OrderSource::new(MachineId(0), g.next_sequences()[0]).unwrap();
            host.submit(src.issue(Command::Move { unit, to }).unwrap())
                .unwrap();
        }
        let turn = host.seal().unwrap();
        let ticks = g.advance(turn.clone()).unwrap();
        tape.record(&turn, &ticks).unwrap();
        for tick in ticks {
            writeln!(&mut log, "{tick}").unwrap();
        }
        let w = g.world();
        let u = w.unit(unit).unwrap();
        let status = (u.pos.x, u.pos.y, w.step_ticks(u), u.travel_progress());
        match w.tick() {
            5 => assert_eq!(status, (8, 4, 8, 0)),
            10 => assert_eq!(status, (8, 4, 8, 5)),
            30 => assert_eq!(status, (10, 4, 13, 9)),
            50 => assert_eq!(status, (12, 4, 13, 0)),
            65 => {
                assert_eq!(status, (12, 4, 13, 15));
                assert_eq!(w.diagonal_ticks(u), 17);
                mid = Some(g.save());
            }
            70 => assert_eq!((u.pos.x, u.pos.y), (13, 5)),
            110 => assert_eq!(status, (18, 5, 5, 0)),
            _ => (),
        }
        let save = g.save();
        g = Session::restore(Land::arena(), &save).unwrap();
        assert!(g.save() == save);
    }
    let recording = tape.finish().unwrap();
    let played = replay::play(Land::arena(), &recording[..], |_| ()).unwrap();
    assert!(played.save() == g.save());
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        for (name, bytes) in [
            ("shore.rec", recording),
            ("shore.txt", log),
            ("shore-mid.save", mid.unwrap()),
            ("shore.save", g.save()),
        ] {
            std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                .unwrap()
                .write_all(&bytes)
                .unwrap();
        }
    }
}
