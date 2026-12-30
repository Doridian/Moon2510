//! Queue refunds are available to later orders in the same committed turn.
use moon2510::land::Land;
use moon2510::replay::{Recorder, Replay};
use moon2510::session::Session;
use moon2510::turns::{Host, MachineId, OrderNo, OrderSource};
use moon2510::world::{Command, Error, Player, Pos, World};
use std::fs;
use std::path::PathBuf;

#[path = "support/native.rs"]
mod native;

fn advance(game: &mut Session, tape: &mut Recorder<Vec<u8>>, commands: [&[Command]; 3]) {
    let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
    // Submit in reverse slot order. The host commits payments in slot order.
    for (slot, inputs) in commands.into_iter().enumerate().rev() {
        let mut source =
            OrderSource::new(MachineId(slot as u8), game.next_sequences()[slot]).unwrap();
        for &cmd in inputs {
            assert!(host.submit(source.issue(cmd).unwrap()).unwrap());
        }
    }
    let turn = host.seal().unwrap();
    let ticks = game.advance(turn.clone()).unwrap();
    tape.record(&turn, &ticks).unwrap();
}

fn verify(recording: &[u8], mid: &[u8], expected: &[u8]) {
    let land = Land::flat(16, 16).unwrap();
    let (mut game, mut replay) = Replay::open(land.clone(), recording).unwrap();
    for _ in 0..2 {
        assert!(replay.advance(&mut game).unwrap().is_some());
    }
    assert_eq!(game.save(), mid);
    let mut resumed = Session::restore(land, mid).unwrap();
    while replay.advance(&mut resumed).unwrap().is_some() {}
    assert_eq!(resumed.save(), expected);
}

#[test]
fn interchange_cancel_production_refunds_an_allied_purchase_and_keeps_rally() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let players = [Player(0), Player(1), Player(2), Player(3)];
    let [owner, ally, reserve, enemy] = players;
    let factory = w.spawn_factory(owner, Pos { x: 4, y: 4 }).unwrap();
    let other = w.spawn_factory(ally, Pos { x: 11, y: 4 }).unwrap();
    w.spawn(reserve, Pos { x: 4, y: 12 }).unwrap();
    w.spawn(enemy, Pos { x: 11, y: 12 }).unwrap();
    let mut game = Session::new(w, 4)
        .unwrap()
        .with_teams(&[0, 0, 0, 1])
        .unwrap();
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let balances = |w: &World| players.map(|p| w.credits(p));
    let point = Pos { x: 8, y: 3 };
    let rally = Command::Rally {
        unit: factory,
        to: Some(point),
    };
    let buy = Command::Produce { unit: factory };
    let order = Command::Produce { unit: other };
    let cancel = Command::CancelProduction { unit: factory };
    let give = |to, amount| Command::Give { to, amount };

    advance(
        &mut game,
        &mut tape,
        [&[rally, buy, buy], &[give(reserve, 500)], &[]],
    );
    let w = game.world();
    assert_eq!(w.unit(factory).unwrap().production(), Some((2, 15)));
    assert_eq!(balances(w), [300, 0, 1000, 500]);

    // Removing the tail refunds 100 without restarting the head. Transfer
    // the entire balance away so neither producer can fund a new order.
    advance(
        &mut game,
        &mut tape,
        [&[cancel, give(reserve, 400)], &[order], &[]],
    );
    let w = game.world();
    assert_eq!(w.unit(factory).unwrap().production(), Some((1, 10)));
    assert_eq!(w.unit(other).unwrap().production(), Some((0, 0)));
    assert_eq!(balances(w), [0, 0, 1400, 500]);
    assert_eq!(w.rally_point(factory), Some(point));
    let mid = game.save();

    // Only the first cancellation can refund. The second consumes its
    // sequence without crediting money. Slot 1 spends the refund before
    // slot 2 returns money for a replacement vehicle.
    advance(
        &mut game,
        &mut tape,
        [
            &[cancel, cancel, give(ally, 100)],
            &[order],
            &[give(owner, 100)],
        ],
    );
    assert_eq!(
        game.next_sequences(),
        &[OrderNo(8), OrderNo(3), OrderNo(1), OrderNo(0)]
    );
    let w = game.world();
    assert_eq!(balances(w), [100, 0, 1300, 500]);
    assert_eq!(w.unit(factory).unwrap().production(), Some((0, 0)));
    assert_eq!(w.unit(other).unwrap().production(), Some((1, 15)));
    assert_eq!(w.rally_point(factory), Some(point));
    let mut empty = w.clone();
    assert_eq!(empty.issue(owner, cancel), Err(Error::QueueEmpty));
    assert_eq!(empty.snapshot(), w.snapshot());

    advance(&mut game, &mut tape, [&[buy], &[], &[]]);
    assert_eq!(
        game.world().unit(factory).unwrap().production(),
        Some((1, 15))
    );
    for _ in 0..3 {
        advance(&mut game, &mut tape, [&[], &[], &[]]);
    }
    let w = game.world();
    assert_eq!(w.tick(), 35);
    assert_eq!(balances(w), [0, 0, 1300, 500]);
    assert_eq!(w.unit_at(Pos { x: 11, y: 3 }).unwrap().player(), ally);
    let vehicle = w.unit_at(Pos { x: 4, y: 3 }).unwrap();
    assert_eq!(
        vehicle.command(),
        Some(Command::Move {
            unit: vehicle.id(),
            to: point
        })
    );

    let recording = tape.finish().unwrap();
    let saved = game.save();
    verify(&recording, &mid, &saved);
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let dir = PathBuf::from(dir);
        fs::write(dir.join("cancel.rec"), &recording).unwrap();
        fs::write(dir.join("cancel-mid.save"), &mid).unwrap();
        fs::write(dir.join("cancel.save"), &saved).unwrap();
    }
    if let Some(paths) = native::native_outputs() {
        let [source, checkpoint, reference] = native::roles(&paths);
        let input = fs::read(source.join("cancel.rec")).unwrap();
        let resume = fs::read(checkpoint.join("cancel-mid.save")).unwrap();
        let expected = fs::read(reference.join("cancel.save")).unwrap();
        assert_eq!(input, recording);
        assert_eq!(resume, mid);
        assert_eq!(expected, saved);
        verify(&input, &resume, &expected);
    }
}
