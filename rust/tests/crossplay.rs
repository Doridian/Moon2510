//! One match, three successive hosts. Each player keeps a single recording
//! across the two handovers, including the turns restored from other players.
use moon2510::land::Land;
use moon2510::peer::Peer;
use moon2510::replay::{self, Recorder, Replay};
use moon2510::session::{Session, TICKS_PER_TURN, Tick, checksum};
use moon2510::skirmish;
use moon2510::turns::{MachineId, OrderSource, Turn};
use moon2510::world::{Command, Player, Pos, World};
use std::net::{TcpListener, TcpStream};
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

fn play_leg(runs: &mut [Run; 3], host: usize, end: u32) -> Vec<u8> {
    let listener = TcpListener::bind(("127.0.0.1", 0)).unwrap();
    let address = listener.local_addr().unwrap();
    let mut links: [Vec<TcpStream>; 3] = std::array::from_fn(|_| Vec::new());
    for slot in 0..links.len() {
        if slot != host {
            links[slot].push(TcpStream::connect(address).unwrap());
            links[host].push(listener.accept().unwrap().0);
        }
    }
    thread::scope(|scope| {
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
fn three_hosts_one_recording() {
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
