//! Factory rally changes apply when the vehicle leaves the queue.
use moon2510::land::Land;
use moon2510::replay::{Recorder, Replay};
use moon2510::session::Session;
use moon2510::turns::{Host, MachineId, OrderSource};
use moon2510::world::{Command, Player, Pos, World};
use std::fs;
use std::path::PathBuf;

#[path = "support/native.rs"]
mod native;

fn advance(game: &mut Session, tape: &mut Recorder<Vec<u8>>, commands: &[Command]) {
    let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
    let mut source = OrderSource::new(MachineId(0), game.next_sequences()[0]).unwrap();
    for &command in commands {
        assert!(host.submit(source.issue(command).unwrap()).unwrap());
    }
    let turn = host.seal().unwrap();
    let ticks = game.advance(turn.clone()).unwrap();
    tape.record(&turn, &ticks).unwrap();
}

fn verify(recording: &[u8], mid: &[u8], expected: &[u8]) {
    let land = Land::flat(16, 16).unwrap();
    let (mut game, mut replay) = Replay::open(land.clone(), recording).unwrap();
    for _ in 0..3 {
        assert!(replay.advance(&mut game).unwrap().is_some());
    }
    assert_eq!(game.save(), mid);
    // Resume the same verified stream with a separately loaded checkpoint.
    let mut resumed = Session::restore(land, mid).unwrap();
    while replay.advance(&mut resumed).unwrap().is_some() {}
    assert_eq!(resumed.save(), expected);
}

#[test]
fn interchange_paid_vehicles_use_the_rally_point_at_release() {
    let land = Land::flat(16, 16).unwrap();
    let mut w = World::new(land, 12);
    let owner = Player(0);
    let factory = w.spawn_factory(owner, Pos { x: 4, y: 4 }).unwrap();
    w.spawn(Player(1), Pos { x: 13, y: 13 }).unwrap();
    let mut game = Session::new(w, 2).unwrap();
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let exit = Pos { x: 4, y: 3 };
    let old = Pos { x: 4, y: 11 };
    let updated = Pos { x: 12, y: 3 };
    let rally = |to| Command::Rally { unit: factory, to };
    let buy = Command::Produce { unit: factory };
    assert!(game.world().can_rally(factory));
    advance(&mut game, &mut tape, &[rally(Some(old)), buy, buy]);
    assert_eq!(game.world().rally_point(factory), Some(old));
    assert_eq!(game.world().credits(owner), 300);
    advance(&mut game, &mut tape, &[]);
    advance(&mut game, &mut tape, &[rally(Some(updated))]);
    assert_eq!(game.world().rally_point(factory), Some(updated));
    assert_eq!(
        game.world().unit(factory).unwrap().production(),
        Some((2, 5))
    );
    let mid = game.save();

    advance(&mut game, &mut tape, &[]);
    let first = game.world().unit_at(exit).unwrap();
    let id = first.id();
    assert!(!game.world().can_rally(id));
    assert_eq!(
        first.command(),
        Some(Command::Move {
            unit: id,
            to: updated
        })
    );

    // Clearing the point cannot recall the first vehicle, but it must
    // leave the second one idle even though both were bought together.
    advance(&mut game, &mut tape, &[rally(None)]);
    assert_eq!(game.world().rally_point(factory), None);
    assert_eq!(game.world().unit(id).unwrap().pos(), Pos { x: 9, y: 3 });
    for _ in 0..3 {
        advance(&mut game, &mut tape, &[]);
    }
    let w = game.world();
    assert_eq!(w.tick(), 40);
    assert_eq!(w.credits(owner), 300);
    assert_eq!(w.unit_at(updated).unwrap().id(), id);
    let second = w.unit_at(exit).unwrap();
    assert_ne!(second.id(), id);
    assert_eq!(second.command(), None);
    assert_eq!(w.unit(factory).unwrap().production(), Some((0, 0)));

    let recording = tape.finish().unwrap();
    let saved = game.save();
    verify(&recording, &mid, &saved);
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let dir = PathBuf::from(dir);
        fs::write(dir.join("rally.rec"), &recording).unwrap();
        fs::write(dir.join("rally-mid.save"), &mid).unwrap();
        fs::write(dir.join("rally.save"), &saved).unwrap();
    }
    if let Some(paths) = native::native_outputs() {
        let [source, checkpoint, reference] = native::roles(&paths);
        let input = fs::read(source.join("rally.rec")).unwrap();
        let resume = fs::read(checkpoint.join("rally-mid.save")).unwrap();
        let expected = fs::read(reference.join("rally.save")).unwrap();
        assert_eq!(input, recording);
        assert_eq!(resume, mid);
        assert_eq!(expected, saved);
        verify(&input, &resume, &expected);
    }
}
