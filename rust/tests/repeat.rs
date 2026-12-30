//! Competing repeat orders, followed by an ally funding the waiting producer.
use moon2510::land::Land;
use moon2510::replay::{Recorder, Replay};
use moon2510::session::Session;
use moon2510::turns::{Host, MachineId, OrderSource};
use moon2510::world::{Command, Player, Pos, World};
use std::fs;
use std::path::PathBuf;

#[path = "support/native.rs"]
mod native;

fn advance(game: &mut Session, tape: &mut Recorder<Vec<u8>>, inputs: [&[Command]; 2]) {
    let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
    for (slot, commands) in inputs.into_iter().enumerate() {
        let mut source =
            OrderSource::new(MachineId(slot as u8), game.next_sequences()[slot]).unwrap();
        for &command in commands {
            assert!(host.submit(source.issue(command).unwrap()).unwrap());
        }
    }
    let turn = host.seal().unwrap();
    let ticks = game.advance(turn.clone()).unwrap();
    tape.record(&turn, &ticks).unwrap();
}

fn verify(recording: &[u8], mid: &[u8], expected: &[u8]) {
    let land = Land::flat(16, 16).unwrap();
    let (mut game, mut replay) = Replay::open(land.clone(), recording).unwrap();
    assert!(replay.advance(&mut game).unwrap().is_some());
    assert_eq!(game.save(), mid);
    let mut resumed = Session::restore(land, mid).unwrap();
    while replay.advance(&mut resumed).unwrap().is_some() {}
    assert_eq!(resumed.save(), expected);
}

#[test]
fn interchange_repeat_production_waits_for_an_allied_gift() {
    let land = Land::flat(16, 16).unwrap();
    let mut w = World::new(land.clone(), 12);
    let owner = Player(0);
    let ally = Player(1);
    let first = w.spawn_factory(owner, Pos { x: 11, y: 4 }).unwrap();
    let second = w.spawn_factory(owner, Pos { x: 4, y: 4 }).unwrap();
    w.spawn(ally, Pos { x: 4, y: 12 }).unwrap();
    w.spawn(Player(2), Pos { x: 11, y: 12 }).unwrap();
    let mut game = Session::new(w, 3).unwrap().with_teams(&[0, 0, 1]).unwrap();
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let repeat = |unit, enabled| Command::RepeatProduction { unit, enabled };
    let give = |to, amount| Command::Give { to, amount };
    let queues = |w: &World| [first, second].map(|id| w.unit(id).unwrap().production().unwrap());
    let flags = |w: &World| [first, second].map(|id| w.repeat_production(id));

    // Reverse both map and command order relative to ID order. Enabling
    // repeat costs nothing, so the gift leaves exactly one purchase.
    assert!(game.world().skirmish_producer(first));
    assert_eq!(flags(game.world()), [false, false]);
    let enable = [repeat(second, true), repeat(first, true), give(ally, 400)];
    advance(&mut game, &mut tape, [&enable, &[]]);
    let w = game.world();
    assert_eq!(w.credits(ally), 900);
    assert_eq!(w.credits(owner), 0);
    assert_eq!(queues(w), [(1, 15), (0, 0)]);
    assert_eq!(flags(w), [true, true]);
    let mid = game.save();

    game = Session::restore(land, &mid).unwrap();
    assert_eq!(flags(game.world()), [true, true]);
    game.capture_frames();
    advance(&mut game, &mut tape, [&[], &[give(owner, 200)]]);
    assert_eq!(queues(game.frame(0)), [(1, 14), (1, 19)]);
    assert_eq!(game.world().credits(owner), 100);
    for _ in 0..2 {
        advance(&mut game, &mut tape, [&[], &[]]);
    }
    let w = game.world();
    assert_eq!(w.tick(), 20);
    assert_eq!(queues(game.frame(3)), [(1, 1), (1, 6)]);
    assert_eq!(queues(w), [(0, 0), (1, 5)]);
    assert_eq!(w.credits(owner), 100);
    assert_eq!(w.unit_at(Pos { x: 11, y: 3 }).unwrap().player(), owner);

    advance(&mut game, &mut tape, [&[], &[]]);
    assert_eq!(queues(game.frame(0)), [(1, 19), (1, 4)]);
    assert_eq!(game.frame(0).credits(owner), 0);
    assert_eq!(queues(game.world()), [(1, 15), (0, 0)]);
    assert_eq!(
        game.world().unit_at(Pos { x: 4, y: 3 }).unwrap().player(),
        owner
    );

    // Give the second producer one more paid item. Disabling the first
    // leaves its job running. Cancelling the second must stop automatic
    // repurchase even though the refund would cover the entire price.
    advance(&mut game, &mut tape, [&[], &[give(owner, 100)]]);
    assert_eq!(queues(game.world()), [(1, 10), (1, 15)]);
    let stop = [
        repeat(first, false),
        Command::CancelProduction { unit: second },
    ];
    advance(&mut game, &mut tape, [&stop, &[]]);
    assert_eq!(flags(game.world()), [false, false]);
    assert_eq!(queues(game.world()), [(1, 5), (0, 0)]);
    assert_eq!(game.world().credits(owner), 100);
    advance(&mut game, &mut tape, [&[], &[]]);
    assert_eq!(game.world().tick(), 40);
    assert_eq!(queues(game.frame(3)), [(1, 1), (0, 0)]);
    assert_eq!(
        game.world().unit_at(Pos { x: 12, y: 4 }).unwrap().player(),
        owner
    );
    advance(&mut game, &mut tape, [&[], &[]]);
    assert_eq!(queues(game.world()), [(0, 0), (0, 0)]);
    assert_eq!(game.world().credits(owner), 100);
    assert_eq!(game.world().credits(ally), 600);

    let recording = tape.finish().unwrap();
    let saved = game.save();
    verify(&recording, &mid, &saved);
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let dir = PathBuf::from(dir);
        fs::write(dir.join("repeat.rec"), &recording).unwrap();
        fs::write(dir.join("repeat-mid.save"), &mid).unwrap();
        fs::write(dir.join("repeat.save"), &saved).unwrap();
    }
    if let Some(paths) = native::native_outputs() {
        let [source, checkpoint, reference] = native::roles(&paths);
        let input = fs::read(source.join("repeat.rec")).unwrap();
        let resume = fs::read(checkpoint.join("repeat-mid.save")).unwrap();
        let expected = fs::read(reference.join("repeat.save")).unwrap();
        assert_eq!(input, recording);
        assert_eq!(resume, mid);
        assert_eq!(expected, saved);
        verify(&input, &resume, &expected);
    }
}
