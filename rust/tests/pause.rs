//! A pause belongs to a player, even when a teammate is producing too.
//! Resume a recording from the middle of a pause on another native target.
use moon2510::land::Land;
use moon2510::replay::{Recorder, Replay};
use moon2510::session::{Session, TICKS_PER_TURN, Tick};
use moon2510::turns::{Host, MachineId, OrderSource};
use moon2510::world::{Command, Player, Pos, UnitId, World};
use std::fs;
use std::path::PathBuf;

#[path = "support/native.rs"]
mod native;

const OWNER: Player = Player(0);
const ALLY: Player = Player(1);
const CHECKPOINT: u32 = 3;
const DESTINATION: Pos = Pos { x: 8, y: 8 };

fn check(w: &World, factories: [UnitId; 4]) {
    let t = w.tick() as u16;
    let [paid, running, waiting, ally] = factories;
    let queue = |id| w.unit(id).unwrap().production().unwrap();
    assert_eq!(w.production_paused(OWNER), (6..=25).contains(&t));
    assert!(!w.production_paused(ALLY));
    assert!(!w.repeat_production(paid));
    assert!(w.repeat_production(running));
    assert_eq!(w.repeat_production(waiting), t >= 6);
    assert!(w.repeat_production(ally));

    // Two prepaid vehicles and a repeat purchase cost 300 on tick one.
    // A manual third vehicle is bought and refunded during the pause,
    // with the save taken between those two orders.
    let worked = t - t.saturating_sub(5).min(20);
    let head = match worked {
        1..=19 => (2 + u8::from((11..=15).contains(&t)), 20 - worked),
        20..=39 => (1, 40 - worked),
        _ => (0, 0),
    };
    assert_eq!(queue(paid), head, "manual queue at tick {t}");
    let repeat = |ticks: u16| match ticks % 20 {
        0 => (0, 0),
        age => (1, 20 - age),
    };
    assert_eq!(queue(running), repeat(worked), "active repeat at tick {t}");
    // The idle factory starts on the first unpaused tick (26). The
    // running factory takes the last 100 on tick 41, so no second
    // purchase is possible here when the vehicle leaves on tick 45.
    let delayed = match t {
        26..=44 => (1, 45 - t),
        _ => (0, 0),
    };
    assert_eq!(queue(waiting), delayed, "idle repeat at tick {t}");
    let balance = match t {
        1..=10 | 16..=25 => 200,
        11..=15 | 26..=40 => 100,
        _ => 0,
    };
    assert_eq!(w.credits(OWNER), balance, "owner balance at tick {t}");
    assert_eq!(queue(ally), repeat(t), "ally at tick {t}");
    assert_eq!(w.credits(ALLY), 500 - 100 * u32::from(t.div_ceil(20)));
}

fn verify(recording: &[u8], mid: &[u8], expected: &[u8], trace: &[[Tick; TICKS_PER_TURN]]) {
    let land = Land::flat(16, 16).unwrap();
    let (mut game, mut replay) = Replay::open(land.clone(), recording).unwrap();
    for ticks in trace {
        if game.next_turn().0 == CHECKPOINT {
            assert_eq!(game.save(), mid);
            game = Session::restore(land.clone(), mid).unwrap();
            assert!(game.world().production_paused(OWNER));
            assert_eq!(game.save(), mid);
        }
        assert_eq!(replay.advance(&mut game).unwrap(), Some(*ticks));
    }
    assert!(replay.advance(&mut game).unwrap().is_none());
    assert_eq!(game.save(), expected);
}

#[test]
fn interchange_pause_production_freezes_only_the_issuing_players_factories() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let paid = w.spawn_factory(OWNER, Pos { x: 3, y: 3 }).unwrap();
    let running = w.spawn_factory(OWNER, Pos { x: 8, y: 3 }).unwrap();
    let waiting = w.spawn_factory(OWNER, Pos { x: 13, y: 3 }).unwrap();
    let ally = w.spawn_factory(ALLY, Pos { x: 3, y: 12 }).unwrap();
    let scout = w.spawn(OWNER, Pos { x: 3, y: 8 }).unwrap();
    w.spawn(Player(2), Pos { x: 13, y: 12 }).unwrap();
    let mut game = Session::new(w, 3).unwrap().with_teams(&[0, 0, 1]).unwrap();
    game.capture_frames();
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let mut trace = Vec::new();
    let mut mid = None;
    let repeat = |unit| Command::RepeatProduction {
        unit,
        enabled: true,
    };
    let buy = Command::Produce { unit: paid };
    let pause = |paused| Command::PauseProduction { paused };
    assert!(!game.world().production_paused(OWNER));
    for turn in 0..12 {
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        let mut issue = |slot: usize, commands: &[Command]| {
            let mut source =
                OrderSource::new(MachineId(slot as u8), game.next_sequences()[slot]).unwrap();
            for &command in commands {
                assert!(host.submit(source.issue(command).unwrap()).unwrap());
            }
        };
        match turn {
            0 => {
                issue(0, &[buy, buy, repeat(running)]);
                issue(1, &[repeat(ally)]);
            }
            1 => issue(
                0,
                &[
                    pause(true),
                    pause(true),
                    repeat(waiting),
                    Command::Move {
                        unit: scout,
                        to: DESTINATION,
                    },
                ],
            ),
            2 => issue(0, &[buy]),
            3 => issue(0, &[Command::CancelProduction { unit: paid }]),
            5 => issue(0, &[pause(false), pause(false)]),
            _ => {}
        }
        let turn = host.seal().unwrap();
        let ticks = game.advance(turn.clone()).unwrap();
        tape.record(&turn, &ticks).unwrap();
        for (index, tick) in ticks.iter().enumerate() {
            let w = game.frame(index);
            assert_eq!(w.tick(), tick.number);
            check(w, [paid, running, waiting, ally]);
        }
        trace.push(ticks);
        if game.next_turn().0 == CHECKPOINT {
            assert_eq!(game.world().unit(scout).unwrap().pos(), DESTINATION);
            mid = Some(game.save());
        }
    }
    let w = game.world();
    assert_eq!(w.tick(), 60);
    let count = |p| {
        w.units()
            .filter(|u| u.player() == p && u.building().is_none())
            .count()
    };
    assert_eq!(count(OWNER), 6); // Scout, two manual, three automatic.
    assert_eq!(count(ALLY), 3);
    let recording = tape.finish().unwrap();
    let mid = mid.unwrap();
    let saved = game.save();
    verify(&recording, &mid, &saved, &trace);
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let dir = PathBuf::from(dir);
        fs::write(dir.join("pause.rec"), &recording).unwrap();
        fs::write(dir.join("pause-mid.save"), &mid).unwrap();
        fs::write(dir.join("pause.save"), &saved).unwrap();
    }
    if let Some(paths) = native::native_outputs() {
        let [source, checkpoint, reference] = native::roles(&paths);
        let input = fs::read(source.join("pause.rec")).unwrap();
        let resume = fs::read(checkpoint.join("pause-mid.save")).unwrap();
        let expected = fs::read(reference.join("pause.save")).unwrap();
        assert_eq!(input, recording);
        assert_eq!(resume, mid);
        assert_eq!(expected, saved);
        verify(&input, &resume, &expected, &trace);
    }
}
