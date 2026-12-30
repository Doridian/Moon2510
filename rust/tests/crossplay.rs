//! One match, three successive hosts. Each player keeps a single recording
//! across the two handovers, including the turns restored from other players.
use moon2510::land::Land;
use moon2510::peer::Peer;
use moon2510::replay::{self, Recorder, Replay};
use moon2510::session::{Session, TICKS_PER_TURN, Tick, checksum};
use moon2510::skirmish;
use moon2510::turns::{MachineId, OrderSource, Turn};
use moon2510::world::{Command, Player, Pos, World};
use std::io::{Read, Write};
use std::net::{Shutdown, TcpListener, TcpStream};
use std::path::PathBuf;
use std::time::Duration;

#[path = "support/native.rs"]
mod native;
use std::thread;

const MINE: Pos = Pos { x: 4, y: 5 };
// Slot 2 first replays another player's recording, then hosts from a save.
const VIEWER: usize = 2;

fn check_frames(game: &Session, slot: usize, ticks: &[Tick; TICKS_PER_TURN]) {
    for (i, tick) in ticks.iter().enumerate() {
        let frame = game.frame(i);
        if slot == VIEWER {
            assert_eq!(frame.tick(), tick.number);
            assert_eq!(
                checksum(&frame.snapshot()),
                tick.world,
                "tick {}",
                tick.number
            );
        } else {
            assert_eq!(frame.tick(), game.world().tick());
        }
    }
}

fn start() -> Session {
    let mut world = World::new(Land::arena(), 12);
    world.spawn_factory(Player(0), Pos { x: 0, y: 5 }).unwrap();
    world.spawn(Player(0), Pos { x: 1, y: 5 }).unwrap();
    world.spawn(Player(1), Pos { x: 20, y: 8 }).unwrap();
    world.spawn(Player(2), Pos { x: 26, y: 8 }).unwrap();
    Session::new(world, 3).unwrap()
}

fn commands(game: &Session, slot: u8) -> Vec<Command> {
    let world = game.world();
    match game.next_turn().0 {
        0 if slot == 0 => {
            let miner = world
                .units()
                .find(|u| u.player() == Player(0) && !u.is_factory())
                .unwrap();
            vec![Command::Harvest {
                unit: miner.id(),
                at: MINE,
            }]
        }
        0..=2 => vec![],
        _ => skirmish::bot(world, Player(slot)),
    }
}

struct Run {
    game: Session,
    trace: Vec<Tick>,
    tape: Recorder<Vec<u8>>,
}

impl Run {
    fn new() -> Self {
        let game = start();
        let tape = Recorder::start(Vec::new(), &game).unwrap();
        Self {
            game,
            trace: vec![],
            tape,
        }
    }

    fn record(&mut self, turn: &Turn<Command>, ticks: [Tick; TICKS_PER_TURN]) {
        self.tape.record(turn, &ticks).unwrap();
        self.trace.extend(ticks);
    }

    // Directly assemble a canonical turn, independent of network scheduling.
    fn offline(&mut self) {
        let mut turn = Turn {
            number: self.game.next_turn(),
            orders: Vec::new(),
        };
        for (slot, &next) in self.game.next_sequences().iter().enumerate() {
            let mut source = OrderSource::new(MachineId(slot as u8), next).unwrap();
            for command in commands(&self.game, slot as u8) {
                turn.orders.push(source.issue(command).unwrap());
            }
        }
        let ticks = self.game.advance(turn.clone()).unwrap();
        self.record(&turn, ticks);
    }

    fn leg(&mut self, slot: MachineId, mut peer: Peer, end: u32) -> Vec<u8> {
        let mut segment = Recorder::start(Vec::new(), &self.game).unwrap();
        while self.game.next_turn().0 < end {
            let orders = commands(&self.game, slot.0);
            let ticks = peer.advance(&mut self.game, &orders).unwrap();
            check_frames(&self.game, usize::from(slot.0), &ticks);
            let turn = peer.last_turn().unwrap();
            self.record(turn, ticks);
            segment.record(turn, &ticks).unwrap();
        }
        segment.finish().unwrap()
    }
}

// Record one continuous stream per direction. TCP read boundaries can
// differ across machines. Forward only as many bytes as the live sender
// produced so a captured response cannot arrive before its request.
fn relay(mut from: TcpStream, mut to: TcpStream, host: usize, sender: usize, receiver: usize) {
    let name = format!("tcp-{host}-{sender}-{receiver}.bin");
    let output = std::env::var_os("MOON_TEST_OUTPUT").map(PathBuf::from);
    let builds = native::native_outputs();
    assert!(
        output.is_none() || builds.is_none(),
        "separate capture and playback"
    );
    let reference = builds.as_ref().map(|paths| {
        let path = native::roles(paths)[sender].join(&name);
        let bytes = std::fs::read(&path).unwrap_or_else(|e| panic!("{} {e}", path.display()));
        for dir in paths {
            let other = dir.join(&name);
            assert!(
                std::fs::read(&other).unwrap() == bytes,
                "different TCP stream {}",
                other.display()
            );
        }
        bytes
    });
    from.set_read_timeout(Some(Duration::from_secs(15)))
        .unwrap();
    to.set_write_timeout(Some(Duration::from_secs(15))).unwrap();
    to.set_nodelay(true).unwrap();
    let mut captured = Vec::new();
    let mut buffer = [0; 257];
    loop {
        let n = from.read(&mut buffer).unwrap();
        if n == 0 {
            break;
        }
        let offset = captured.len();
        captured.extend_from_slice(&buffer[..n]);
        let send = if let Some(bytes) = &reference {
            let segment = bytes
                .get(offset..offset + n)
                .unwrap_or_else(|| panic!("{name} truncated at {offset}"));
            assert_eq!(segment, &buffer[..n], "{name} differs at or after {offset}");
            segment
        } else {
            &buffer[..n]
        };
        to.write_all(send).unwrap();
    }
    // The other endpoint may already have closed after its last tick.
    let _ = to.shutdown(Shutdown::Write);
    assert!(!captured.is_empty(), "{name}");
    if let Some(bytes) = reference {
        assert_eq!(bytes.len(), captured.len(), "{name} has trailing data");
    }
    if let Some(dir) = output {
        std::fs::write(dir.join(name), captured).unwrap();
    }
}

fn play_leg(runs: &mut [Run; 3], host: usize, end: u32) -> Vec<u8> {
    let listener = TcpListener::bind(("127.0.0.1", 0)).unwrap();
    let address = listener.local_addr().unwrap();
    let mut links: [Vec<TcpStream>; 3] = std::array::from_fn(|_| Vec::new());
    thread::scope(|scope| {
        for slot in 0..links.len() {
            if slot == host {
                continue;
            }
            links[slot].push(TcpStream::connect(address).unwrap());
            let guest_end = listener.accept().unwrap().0;
            links[host].push(TcpStream::connect(address).unwrap());
            let host_end = listener.accept().unwrap().0;
            let read_guest = guest_end.try_clone().unwrap();
            let read_host = host_end.try_clone().unwrap();
            scope.spawn(move || relay(read_guest, host_end, host, slot, host));
            scope.spawn(move || relay(read_host, guest_end, host, host, slot));
        }
        let mut handles = Vec::new();
        let expected = MachineId(host as u8);
        for (i, (run, mut sockets)) in runs.iter_mut().zip(links).enumerate() {
            handles.push(scope.spawn(move || {
                let slot = MachineId(i as u8);
                let peer = if slot == expected {
                    Peer::host_as(sockets, slot, &run.game)
                } else {
                    Peer::join_host(sockets.pop().unwrap(), slot, expected, &run.game)
                }
                .unwrap();
                run.leg(slot, peer, end)
            }));
        }
        let segment = handles.remove(host).join().unwrap();
        for guest in handles {
            assert_eq!(guest.join().unwrap(), segment);
        }
        segment
    })
}

#[test]
fn three_hosts_one_recording_interchange() {
    let mut offline = Run::new();
    let initial = offline.game.world().credits(Player(0));
    let ore = offline.game.world().resources(MINE);
    assert!(ore > 0);
    let mut players = std::array::from_fn(|_| Run::new());
    players[VIEWER].game.capture_frames();
    for (host, limit) in [1, 3, 100].into_iter().enumerate() {
        let first_tick = offline.trace.len();
        while offline.game.next_turn().0 < limit && !offline.game.world().finished() {
            offline.offline();
        }
        let end = offline.game.next_turn().0;
        let segment = play_leg(&mut players, host, end);
        for player in &players {
            assert_eq!(player.trace, offline.trace);
            assert_eq!(player.game.save(), offline.game.save());
        }
        let source = players[host].game.world();
        if host == 2 {
            assert!(source.finished(), "combat did not end within {limit} turns");
            assert_eq!(source.winner(), Some(Player(0)));
            break;
        }
        let cargo = source
            .units()
            .find(|u| u.player() == Player(0) && !u.is_factory())
            .unwrap()
            .cargo();
        if host == 0 {
            assert!(cargo > 0);
            assert_eq!(source.resources(MINE) + cargo, ore);
            assert_eq!(source.credits(Player(0)), initial);
        } else {
            assert_eq!((source.resources(MINE), cargo), (0, 0));
            assert_eq!(source.credits(Player(0)), initial + u32::from(ore));
        }

        // The incoming host loads the outgoing host's save. The third
        // player rebuilds the same state by replaying the outgoing leg.
        let checkpoint = players[host].game.save();
        players[host + 1].game = Session::restore(Land::arena(), &checkpoint).unwrap();
        if host + 1 == VIEWER {
            players[VIEWER].game.capture_frames();
        }
        let mut trace = Vec::new();
        let third = (host + 2) % 3;
        let (mut rebuilt, mut replay) = Replay::open(Land::arena(), &segment[..]).unwrap();
        if third == VIEWER {
            rebuilt.capture_frames();
        }
        while let Some(ticks) = replay.advance(&mut rebuilt).unwrap() {
            check_frames(&rebuilt, third, &ticks);
            trace.extend(ticks);
        }
        assert_eq!(trace, offline.trace[first_tick..]);
        assert_eq!(rebuilt.save(), checkpoint);
        players[third].game = rebuilt;
    }
    let expected = offline.tape.finish().unwrap();
    for run in players {
        assert_eq!(run.tape.finish().unwrap(), expected);
    }
    let mut trace = Vec::new();
    let full = replay::play(Land::arena(), &expected[..], |t| trace.push(t)).unwrap();
    assert_eq!(trace, offline.trace);
    assert_eq!(full.save(), offline.game.save());
}
