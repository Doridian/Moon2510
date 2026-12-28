use super::*;
use crate::objective::Objective;
use crate::replay::{self, Recorder};
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource, Turn};
use std::io::Write;

const ED: Player = Player(0);
const LC: Player = Player(1);
const TARGETS: [Pos; 2] = [Pos { x: 4, y: 2 }, Pos { x: 1, y: 3 }];

fn opening(industry: bool) -> Session {
    let land = Land::flat(16, 16).unwrap().with_deposit(4, 4, 17);
    let mut w = World::new(land, 12);
    let plain = Combat {
        max_hp: 100,
        armor: 0,
        sight: 10,
        travel: Travel::Instant,
        shield: None,
        weapon: None,
    };
    let armed = Combat {
        travel: Travel::Vehicle { straight: 6 },
        weapon: Some(Weapon {
            rounds: 1,
            damage: 120,
            delay: 5,
            range: 8.into(),
            harm: 2,
            magazine: None,
            burst_hold: None,
        }),
        ..plain
    };
    let base = w
        .outpost(Pos { x: 9, y: 2 }, false, Footprint::SINGLE)
        .unwrap();
    w.set_initial_profile(base, plain, 100).unwrap();
    let raider = w
        .spawn(
            ED,
            if industry {
                Pos { x: 14, y: 14 }
            } else {
                Pos { x: 3, y: 3 }
            },
        )
        .unwrap();
    w.set_initial_profile(raider, armed, 100).unwrap();
    for (kind, x, y) in [(2, 1, 2), (23, 1, 3), (31, 4, 5), (33, 4, 2)] {
        if !industry && kind != 2 {
            continue;
        }
        let site = LcSite {
            footprint: Footprint::SINGLE,
            kind,
            guns: 0,
            generation: if kind == 23 { 100 } else { 0 },
            panels: u16::from(kind == 2),
            battery_room: 0,
            demand: if matches!(kind, 31 | 33) { 10 } else { 0 },
            loading_ticks: if kind == 31 { 22 } else { 0 },
            sale_ticks: if kind == 31 { 7 } else { 0 },
        };
        w.lc_structure(Pos { x, y }, site, plain).unwrap();
    }
    if !industry {
        let scout = w.spawn(LC, Pos { x: 7, y: 3 }).unwrap();
        w.set_initial_profile(scout, armed, 100).unwrap();
    }
    Session::start_lc2(
        w,
        Product {
            combat: armed,
            price: 700,
            ticks: 6090,
        },
        TARGETS,
    )
    .unwrap()
    .with_fog()
    .unwrap()
}

fn turn(game: &Session, commands: &[(Player, Command)]) -> Turn<Command> {
    let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
    for &(player, command) in commands {
        let mut source = OrderSource::new(
            MachineId(player.0),
            game.next_sequences()[usize::from(player.0)],
        )
        .unwrap();
        host.submit(source.issue(command).unwrap()).unwrap();
    }
    host.seal().unwrap()
}

fn attack(w: &World, player: Player) -> (Player, Command) {
    let unit = w
        .units()
        .find(|u| u.player() == player && !u.is_outpost())
        .unwrap()
        .id();
    let target = w
        .units()
        .find(|u| u.player() != player && u.is_outpost())
        .unwrap()
        .id();
    (player, Command::Attack { unit, target })
}

#[test]
fn lc_assault_interchange() {
    let mut game = opening(true);
    let land = game.world().land().clone();
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let mut mid = None;
    let mut ticks = Vec::new();
    while game.world().tick() < 6225 {
        let w = game.world();
        let turn = match w.tick() {
            5 => {
                assert_eq!(w.credits(LC), 2000);
                assert_eq!(w.credits(ED), 20_000);
                let unit = w.units().find(|u| u.is_factory()).unwrap().id();
                turn(&game, &[(LC, Command::Produce { unit })])
            }
            6095 => turn(&game, &[attack(w, LC)]),
            _ => turn(&game, &[]),
        };
        let report = game.advance(turn.clone()).unwrap();
        tape.record(&turn, &report).unwrap();
        ticks.extend(report);
        let w = game.world();
        let Objective::Lc2(obj) = game.objective() else {
            panic!()
        };
        match w.tick() {
            10 => assert_eq!(w.credits(LC), 1300),
            95 => {
                assert!(obj.enabled() && obj.enemy_ai());
                assert_eq!(obj.timer(), 6094);
                assert_eq!(w.income(LC), 750);
                assert_eq!(w.credits(LC), 2050);
                assert_eq!(w.resources(Pos { x: 4, y: 4 }), 0);
            }
            6090 => {
                assert_eq!(obj.target(), None);
                assert_eq!(w.conquest_counts(LC), (0, 4));
            }
            6095 => {
                assert_eq!(w.conquest_counts(LC), (1, 4));
                assert_eq!(obj.target(), Some(TARGETS[1]));
                assert_eq!(w.random_state(), 12 * 214013 + 2531011);
                let raider = w
                    .units()
                    .find(|u| u.player() == ED && !u.is_outpost())
                    .unwrap();
                assert_eq!(raider.travel_progress(), 2);
                assert_eq!(
                    raider.command(),
                    Some(Command::Move {
                        unit: raider.id(),
                        to: TARGETS[1]
                    })
                );
                let mut wrong = game.objective().encode();
                wrong[1] = 0;
                assert!(Objective::decode(&wrong, w).is_err());
                let saved = game.save();
                game = Session::restore(land.clone(), &saved).unwrap();
                assert_eq!(game.save(), saved);
                mid = Some(saved);
            }
            6100 => {
                assert_eq!(w.conquest_counts(ED), (1, 0));
                assert!(!game.finished());
            }
            6225 => {
                assert_eq!(obj.goal(), 1);
                assert_eq!(obj.result_tick(), Some(6225));
                assert_eq!(obj.outcome(), Some(true));
            }
            _ => {}
        }
    }
    assert!(game.finished());
    let recording = tape.finish().unwrap();
    let mut trace = Vec::new();
    let end = replay::play(land.clone(), &recording[..], |tick| trace.push(tick)).unwrap();
    let saved = game.save();
    assert_eq!(ticks, trace);
    assert_eq!(end.save(), saved);
    assert_eq!(Session::restore(land, &saved).unwrap().save(), saved);
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let write = |name: &str, bytes: &[u8]| {
            std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                .unwrap()
                .write_all(bytes)
                .unwrap();
        };
        let mut log = Vec::new();
        for tick in ticks {
            writeln!(log, "{tick}").unwrap();
        }
        write("assault.txt", &log);
        write("assault.rec", &recording);
        write("assault-mid.save", &mid.unwrap());
        write("assault.save", &saved);
    }
}

#[test]
fn simultaneous_base_destruction_loses_after_the_wait() {
    let mut game = opening(false);
    let w = game.world();
    let volley = turn(&game, &[attack(w, ED), attack(w, LC)]);
    game.advance(volley).unwrap();
    for player in [ED, LC] {
        assert_eq!(game.world().conquest_counts(player), (1, 0));
    }
    while game.world().tick() < 250 {
        game.advance(turn(&game, &[])).unwrap();
        let w = game.world();
        let Objective::Lc2(obj) = game.objective() else {
            panic!()
        };
        assert_eq!(obj.goal(), if w.tick() >= 195 { 2 } else { 0 });
        assert_eq!(obj.result_tick(), (w.tick() >= 246).then_some(246));
        assert_eq!(obj.outcome(), (w.tick() >= 246).then_some(false));
        if w.tick() == 195 {
            // Reject a non-poll, a future poll and a reversed outcome.
            for decision in [194u64, 396] {
                let mut bytes = game.objective().encode();
                bytes[3..11].copy_from_slice(&decision.to_le_bytes());
                assert!(Objective::decode(&bytes, w).is_err());
            }
            let mut bytes = game.objective().encode();
            bytes[2] = 0;
            assert!(Objective::decode(&bytes, w).is_err());
            game = Session::restore(w.land().clone(), &game.save()).unwrap();
        }
    }
    let end = Session::restore(game.world().land().clone(), &game.save()).unwrap();
    assert!(end.finished() && !end.objective().complete());
}
