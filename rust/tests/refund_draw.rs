//! A team can still buy a vehicle when its only funds are refundable orders.
use moon2510::land::Land;
use moon2510::replay::{Recorder, Replay};
use moon2510::session::Session;
use moon2510::turns::{Host, MachineId, OrderSource};
use moon2510::world::{Command, Player, Pos, World};
use std::fs;
use std::path::PathBuf;

#[path = "support/native.rs"]
mod native;

const CORNERS: [Pos; 4] = [
    Pos { x: 0, y: 0 },
    Pos { x: 15, y: 0 },
    Pos { x: 0, y: 15 },
    Pos { x: 15, y: 15 },
];
const ENEMY: Pos = Pos { x: 15, y: 8 };

fn land() -> Land {
    // A loose v4 map with no deposits. Only the central island has room
    // for a launch. The five other factories each occupy one dry tile.
    const WATER: usize = 32 + 256 * 5 + 4;
    let mut bytes = vec![0; WATER + 256 * 2];
    bytes[0] = 16;
    bytes[4] = 16;
    for y in 0..16 {
        for x in 0..16 {
            let at = Pos { x, y };
            let central = (3..=12).contains(&x) && (3..=12).contains(&y);
            if !central && at != ENEMY && !CORNERS.contains(&at) {
                bytes[WATER + 2 * usize::from(y * 16 + x)] = 1;
            }
        }
    }
    Land::parse(&bytes, None).unwrap()
}

fn advance(game: &mut Session, tape: &mut Recorder<Vec<u8>>, inputs: [&[Command]; 2]) {
    let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
    for (slot, commands) in inputs.into_iter().enumerate().rev() {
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
    let (mut game, mut replay) = Replay::open(land(), recording).unwrap();
    for _ in 0..5 {
        assert!(replay.advance(&mut game).unwrap().is_some());
    }
    assert_eq!(game.save(), mid);
    let mut resumed = Session::restore(land(), mid).unwrap();
    assert!(!resumed.finished());
    while replay.advance(&mut resumed).unwrap().is_some() {}
    assert_eq!(resumed.save(), expected);
}

#[test]
fn interchange_blocked_queue_refund_prevents_team_draw() {
    let mut w = World::new(land(), 12);
    let owner = Player(0);
    let ally = Player(1);
    let blocked = CORNERS.map(|at| w.spawn_factory(owner, at).unwrap());
    let open = w.spawn_factory(ally, Pos { x: 8, y: 8 }).unwrap();
    w.spawn_factory(Player(2), ENEMY).unwrap();
    let mut game = Session::new(w, 3).unwrap().with_teams(&[0, 0, 1]).unwrap();
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let queues = |w: &World| blocked.map(|id| w.unit(id).unwrap().production().unwrap());
    let balances = |w: &World| [owner, ally, Player(2)].map(|p| w.credits(p));
    let buy = |unit| Command::Produce { unit };

    // The first queue holds five purchases. Slot 1 gives its entire wallet
    // after slot 0 spends its own, so the remaining orders go in next turn.
    let gift = Command::Give {
        to: owner,
        amount: 500,
    };
    advance(&mut game, &mut tape, [&[buy(blocked[0]); 5], &[gift]]);
    assert_eq!(balances(game.world()), [500, 0, 500]);
    let rest = [1usize, 1, 2, 2, 3].map(|i| buy(blocked[i]));
    advance(&mut game, &mut tape, [&rest, &[]]);
    assert_eq!(balances(game.world()), [0, 0, 500]);
    assert!(!game.finished());
    for _ in 0..3 {
        advance(&mut game, &mut tape, [&[], &[]]);
    }
    let w = game.world();
    assert_eq!(w.tick(), 25);
    assert_eq!(queues(w), [(5, 0), (2, 0), (2, 0), (1, 0)]);
    assert_eq!(w.unit(open).unwrap().production(), Some((0, 0)));
    assert_eq!(w.units().count(), 6);
    assert_eq!(balances(w), [0, 0, 500]);
    assert!(!w.finished());
    let mid = game.save();

    // Slot order makes the refund spendable in the same turn, even though
    // the ally submitted its purchase first. No other producer can launch.
    game = Session::restore(land(), &mid).unwrap();
    game.capture_frames();
    let refund = [
        Command::CancelProduction { unit: blocked[3] },
        Command::Give {
            to: ally,
            amount: 100,
        },
    ];
    advance(&mut game, &mut tape, [&refund, &[buy(open)]]);
    assert_eq!(queues(game.world()), [(5, 0), (2, 0), (2, 0), (0, 0)]);
    assert_eq!(
        game.frame(0).unit(open).unwrap().production(),
        Some((1, 19))
    );
    assert_eq!(balances(game.frame(0)), [0, 0, 500]);
    for _ in 0..3 {
        advance(&mut game, &mut tape, [&[], &[]]);
    }
    let w = game.world();
    let exit = Pos { x: 8, y: 7 };
    assert_eq!(w.tick(), 45);
    assert!(game.frame(3).unit_at(exit).is_none());
    assert_eq!(w.unit(open).unwrap().production(), Some((0, 0)));
    let vehicle = w.unit_at(exit).unwrap();
    assert_eq!(vehicle.player(), ally);
    assert!(vehicle.can_attack_ground());
    assert_eq!(balances(w), [0, 0, 500]);
    assert_eq!([owner, ally].map(|p| w.income(p)), [0, 0]);

    let recording = tape.finish().unwrap();
    let saved = game.save();
    verify(&recording, &mid, &saved);
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let dir = PathBuf::from(dir);
        fs::write(dir.join("refund-draw.rec"), &recording).unwrap();
        fs::write(dir.join("refund-draw-mid.save"), &mid).unwrap();
        fs::write(dir.join("refund-draw.save"), &saved).unwrap();
    }
    if let Some(paths) = native::native_outputs() {
        let [source, checkpoint, reference] = native::roles(&paths);
        let input = fs::read(source.join("refund-draw.rec")).unwrap();
        let resume = fs::read(checkpoint.join("refund-draw-mid.save")).unwrap();
        let expected = fs::read(reference.join("refund-draw.save")).unwrap();
        assert_eq!(input, recording);
        assert_eq!(resume, mid);
        assert_eq!(expected, saved);
        verify(&input, &resume, &expected);
    }
}
