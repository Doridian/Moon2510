//! Exchange a patrol recording and a checkpoint taken on its return leg.
use moon2510::land::Land;
use moon2510::replay::{self, Recorder, Replay};
use moon2510::session::Session;
use moon2510::turns::{Host, MachineId, OrderSource};
use moon2510::world::{Command, Player, Pos, UnitId, World};
use std::fs;
use std::path::PathBuf;

#[path = "support/native.rs"]
mod native;

const MID_TURNS: usize = 4;
const HOME: Pos = Pos { x: 6, y: 0 };
const FAR: Pos = Pos { x: 18, y: 0 };

fn turn(game: &mut Session, tape: &mut Recorder<Vec<u8>>, order: Option<Command>) {
    let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
    if let Some(command) = order {
        let mut source = OrderSource::new(MachineId(0), game.next_sequences()[0]).unwrap();
        assert!(host.submit(source.issue(command).unwrap()).unwrap());
    }
    let turn = host.seal().unwrap();
    let ticks = game.advance(turn.clone()).unwrap();
    tape.record(&turn, &ticks).unwrap();
}

fn patrol(w: &World, unit: UnitId, x: u16, to: Pos) {
    let vehicle = w.unit(unit).unwrap();
    assert_eq!(vehicle.pos(), Pos { x, y: 0 });
    assert_eq!(vehicle.command(), Some(Command::Patrol { unit, to }));
}

fn verify(recording: &[u8], mid: &[u8], expected: &[u8]) {
    let uninterrupted = replay::play(Land::arena(), recording, |_| {}).unwrap();
    assert_eq!(uninterrupted.save(), expected);
    let (mut game, mut replay) = Replay::open(Land::arena(), recording).unwrap();
    for _ in 0..MID_TURNS {
        assert!(replay.advance(&mut game).unwrap().is_some());
    }
    assert_eq!(game.save(), mid);
    let mut resumed = Session::restore(Land::arena(), mid).unwrap();
    while replay.advance(&mut resumed).unwrap().is_some() {}
    assert_eq!(resumed.save(), expected);
}

#[test]
fn interchange_patrol_resumes_on_return_and_reverses_at_both_waypoints() {
    let mut w = World::new(Land::arena(), 12);
    let unit = w.spawn(Player(0), Pos { x: 1, y: 0 }).unwrap();
    w.spawn(Player(1), Pos { x: 31, y: 0 }).unwrap();
    let mut game = Session::new(w, 2).unwrap().with_fog().unwrap();
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    game.capture_frames();

    // The patrol starts where the order is issued, five tiles from spawn.
    turn(&mut game, &mut tape, Some(Command::Move { unit, to: HOME }));
    assert_eq!(game.world().unit(unit).unwrap().pos(), HOME);
    turn(
        &mut game,
        &mut tape,
        Some(Command::Patrol { unit, to: FAR }),
    );
    for _ in 2..MID_TURNS {
        turn(&mut game, &mut tape, None);
    }
    // At tick 17 the destination changes on arrival, with no idle tick.
    patrol(game.frame(0), unit, 17, FAR);
    patrol(game.frame(1), unit, 18, HOME);
    patrol(game.frame(2), unit, 17, HOME);
    patrol(game.world(), unit, 15, HOME);
    let mid = game.save();

    game = Session::restore(Land::arena(), &mid).unwrap();
    patrol(game.world(), unit, 15, HOME);
    game.capture_frames();
    turn(&mut game, &mut tape, None);
    turn(&mut game, &mut tape, None);
    // The saved order must retain the far endpoint for the next trip.
    patrol(game.frame(2), unit, 7, HOME);
    patrol(game.frame(3), unit, 6, FAR);
    patrol(game.world(), unit, 7, FAR);
    let saved = game.save();
    let recording = tape.finish().unwrap();
    verify(&recording, &mid, &saved);

    let mut stopped = Session::restore(Land::arena(), &saved)
        .unwrap()
        .world()
        .clone();
    stopped.issue(Player(0), Command::Stop { unit }).unwrap();
    for _ in 0..12 {
        stopped.step().unwrap();
        let vehicle = stopped.unit(unit).unwrap();
        assert_eq!(vehicle.command(), None);
        assert_eq!(vehicle.pos(), Pos { x: 7, y: 0 });
    }

    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let dir = PathBuf::from(dir);
        fs::write(dir.join("patrol.rec"), &recording).unwrap();
        fs::write(dir.join("patrol-mid.save"), &mid).unwrap();
        fs::write(dir.join("patrol.save"), &saved).unwrap();
    }
    if let Some(paths) = native::native_outputs() {
        let [source, checkpoint, reference] = native::roles(&paths);
        let input = fs::read(source.join("patrol.rec")).unwrap();
        let resume = fs::read(checkpoint.join("patrol-mid.save")).unwrap();
        let expected = fs::read(reference.join("patrol.save")).unwrap();
        assert_eq!(input, recording);
        assert_eq!(resume, mid);
        assert_eq!(expected, saved);
        verify(&input, &resume, &expected);
    }
}
