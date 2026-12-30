//! An opponent empties a deposit after the scout leaves. Restore the last
//! hidden tick and roll back across the worker's first sight of the empty tile.
use moon2510::land::Land;
use moon2510::peer::{Peer, Recovery};
use moon2510::replay::{Recorder, Replay};
use moon2510::session::{Session, TICKS_PER_TURN, Tick};
use moon2510::turns::{Host, MachineId, OrderNo, OrderSource};
use moon2510::world::{Command, Player, Pos, UnitId, World};
use std::fmt::Write;
use std::net::{TcpListener, TcpStream};
use std::path::PathBuf;
use std::time::Duration;
use std::{fs, thread};

#[path = "support/native.rs"]
mod native;

const RED: Player = Player(0);
const BLUE: Player = Player(1);
const ORE: Pos = Pos { x: 23, y: 2 };

fn harvest(unit: UnitId) -> Command {
    Command::Harvest { unit, at: ORE }
}

fn hidden(w: &World, worker: UnitId) {
    assert!(!w.visible(RED, ORE));
    assert!(w.explored(RED, ORE));
    let red = w.unit(worker).unwrap();
    assert_eq!(red.command(), Some(harvest(worker)), "tick {}", w.tick());
    assert_eq!(red.cargo(), 0);
    assert_eq!(w.income(RED), 0);
}

fn revealed(game: &Session, worker: UnitId) {
    assert_eq!(game.frame(0).tick(), 11);
    let stopped = game.frame(0).unit(worker).unwrap().pos();
    assert_ne!(stopped, ORE);
    for i in 0..TICKS_PER_TURN {
        let w = game.frame(i);
        assert!(w.visible(RED, ORE), "tick {}", w.tick());
        assert_eq!(w.resources(ORE), 0);
        assert_eq!(w.income(BLUE), 160);
        assert_eq!(w.income(RED), 0);
        let red = w.unit(worker).unwrap();
        assert_eq!(red.command(), None);
        assert_eq!(red.pos(), stopped);
    }
}

fn verify(
    worker: UnitId,
    tape: &[u8],
    mid: &[u8],
    end: &[u8],
    trace: &str,
) -> [Tick; TICKS_PER_TURN] {
    let (mut game, mut replay) = Replay::open(Land::arena(), tape).unwrap();
    let mut actual = String::new();
    for _ in 0..2 {
        for tick in replay.advance(&mut game).unwrap().unwrap() {
            writeln!(actual, "{tick}").unwrap();
        }
    }
    assert_eq!(game.save(), mid);
    let mut resumed = Session::restore(Land::arena(), mid).unwrap();
    hidden(resumed.world(), worker);
    assert_eq!(resumed.world().resources(ORE), 0);
    resumed.capture_frames();
    let reveal = replay.advance(&mut resumed).unwrap().unwrap();
    for tick in reveal {
        writeln!(actual, "{tick}").unwrap();
    }
    assert!(replay.advance(&mut resumed).unwrap().is_none());
    revealed(&resumed, worker);
    assert_eq!(actual, trace);
    assert_eq!(resumed.save(), end);
    reveal
}

fn links() -> [TcpStream; 2] {
    let listener = TcpListener::bind(("127.0.0.1", 0)).unwrap();
    let limit = Duration::from_secs(10);
    let guest = TcpStream::connect_timeout(&listener.local_addr().unwrap(), limit).unwrap();
    let pair = [listener.accept().unwrap().0, guest];
    for stream in &pair {
        stream.set_read_timeout(Some(limit)).unwrap();
        stream.set_write_timeout(Some(limit)).unwrap();
    }
    pair
}

fn rollback(worker: UnitId, checkpoints: [&[u8]; 2], end: &[u8], reveal: [Tick; TICKS_PER_TURN]) {
    thread::scope(|scope| {
        for (slot, (first, next)) in links().into_iter().zip(links()).enumerate() {
            scope.spawn(move || {
                let mid = checkpoints[slot];
                let mut game = Session::restore(Land::arena(), mid).unwrap();
                let mut peer = if slot == 0 {
                    Peer::host(vec![first], &game)
                } else {
                    Peer::join(first, MachineId(1), &game)
                }
                .unwrap();
                // The old host persisted the reveal, the new host did not.
                let before = peer.encode_recovery(&game).unwrap();
                assert_eq!(peer.advance(&mut game, &[]).unwrap(), reveal);
                assert_eq!(game.save(), end);
                let bundle = if slot == 0 {
                    peer.encode_recovery(&game).unwrap()
                } else {
                    before
                };
                drop(peer);
                let state = Recovery::decode(Land::arena(), &bundle).unwrap();
                let (mut peer, mut game) = if slot == 0 {
                    Peer::rejoin(next, MachineId(0), MachineId(1), state)
                } else {
                    Peer::recover_as(vec![next], MachineId(1), state)
                }
                .unwrap();
                assert_eq!(game.save(), mid);
                hidden(game.world(), worker);
                game.capture_frames();
                assert_eq!(peer.advance(&mut game, &[]).unwrap(), reveal);
                revealed(&game, worker);
                assert_eq!(game.save(), end);
            });
        }
    });
}

#[test]
fn interchange_hidden_ore_depletion_survives_replay_and_host_change() {
    let mut world = World::new(Land::arena(), 12);
    world.spawn_factory(RED, Pos { x: 1, y: 1 }).unwrap();
    let worker = world.spawn(RED, Pos { x: 1, y: 2 }).unwrap();
    let scout = world.spawn(RED, Pos { x: 12, y: 2 }).unwrap();
    world.spawn_factory(BLUE, Pos { x: 24, y: 3 }).unwrap();
    let rival = world.spawn(BLUE, Pos { x: 24, y: 2 }).unwrap();
    let mut game = Session::new(world, 2).unwrap().with_fog().unwrap();
    game.capture_frames();
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let mut trace = String::new();
    let mut host = Host::new(2).unwrap();
    let mut commit = |host: &mut Host<Command>, game: &mut Session| {
        let turn = host.seal().unwrap();
        let ticks = game.advance(turn.clone()).unwrap();
        tape.record(&turn, &ticks).unwrap();
        for tick in ticks {
            writeln!(trace, "{tick}").unwrap();
        }
    };
    assert!(game.world().visible(RED, ORE));
    let mut red = OrderSource::new(MachineId(0), OrderNo(0)).unwrap();
    let retreat = Command::Move {
        unit: scout,
        to: Pos { x: 11, y: 2 },
    };
    for command in [harvest(worker), retreat] {
        assert!(host.submit(red.issue(command).unwrap()).unwrap());
    }
    commit(&mut host, &mut game);
    hidden(game.world(), worker);
    assert_eq!(game.world().resources(ORE), 160);

    let mut blue = OrderSource::new(MachineId(1), OrderNo(0)).unwrap();
    assert!(host.submit(blue.issue(harvest(rival)).unwrap()).unwrap());
    commit(&mut host, &mut game);
    for (i, (ore, cargo, income)) in [
        (60, 100, 0),
        (60, 0, 100),
        (0, 60, 100),
        (0, 0, 160),
        (0, 0, 160),
    ]
    .into_iter()
    .enumerate()
    {
        let w = game.frame(i);
        hidden(w, worker);
        assert_eq!(w.resources(ORE), ore);
        assert_eq!(w.unit(rival).unwrap().cargo(), cargo);
        assert_eq!(w.income(BLUE), income);
    }
    let mid = game.save();
    commit(&mut host, &mut game);
    revealed(&game, worker);
    let end = game.save();
    let recording = tape.finish().unwrap();
    let reveal = verify(worker, &recording, &mid, &end, &trace);

    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let dir = PathBuf::from(dir);
        fs::write(dir.join("ore-fog.rec"), &recording).unwrap();
        fs::write(dir.join("ore-fog.txt"), &trace).unwrap();
        fs::write(dir.join("ore-fog-mid.save"), &mid).unwrap();
        fs::write(dir.join("ore-fog.save"), &end).unwrap();
    }
    if let Some(mut builds) = native::native_outputs() {
        for _ in 0..builds.len() {
            let [source, checkpoint, reference] = native::roles(&builds);
            let input = fs::read(source.join("ore-fog.rec")).unwrap();
            let first = fs::read(source.join("ore-fog-mid.save")).unwrap();
            let second = fs::read(checkpoint.join("ore-fog-mid.save")).unwrap();
            let expected = fs::read(reference.join("ore-fog.save")).unwrap();
            let ticks = fs::read_to_string(reference.join("ore-fog.txt")).unwrap();
            assert_eq!(input, recording);
            assert_eq!(ticks, trace);
            assert_eq!(expected, end);
            assert_eq!(second, mid);
            let mixed = verify(worker, &input, &second, &expected, &ticks);
            rollback(worker, [&first, &second], &expected, mixed);
            builds.rotate_left(1);
        }
    } else {
        rollback(worker, [&mid, &mid], &end, reveal);
    }
}
