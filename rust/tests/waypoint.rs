//! Switch hosts with a full waypoint queue, then extend the route from
//! the original player's slot and finish one continuous recording.
use moon2510::land::Land;
use moon2510::peer::Peer;
use moon2510::replay::{Recorder, Replay};
use moon2510::session::{Session, TICKS_PER_TURN, Tick, checksum};
use moon2510::turns::MachineId;
use moon2510::world::{Command, Player, Pos, UnitId, World};
use std::fs;
use std::net::{TcpListener, TcpStream};
use std::path::PathBuf;
use std::thread;
use std::time::Duration;

#[path = "support/native.rs"]
mod native;

const fn pos(x: u16, y: u16) -> Pos {
    Pos { x, y }
}

// Cardinal legs along the dry northern edge of the arena.
const ROUTE: [Pos; 9] = [
    pos(7, 0),
    pos(7, 2),
    pos(10, 2),
    pos(10, 0),
    pos(13, 0),
    pos(16, 0),
    pos(16, 2),
    pos(20, 2),
    pos(20, 0),
];
const ARRIVAL: [u64; 9] = [6, 8, 11, 13, 16, 19, 21, 25, 27];

fn check(w: &World, unit: UnitId) {
    let vehicle = w.unit(unit).unwrap();
    let tick = w.tick();
    let leg = ARRIVAL.partition_point(|&t| t <= tick);
    let end = if tick <= 10 { 8 } else { 9 };
    let remaining = &ROUTE[leg..end];
    let expected = remaining.first().map(|&to| Command::Move { unit, to });
    assert_eq!(vehicle.command(), expected, "command at tick {tick}");
    assert_eq!(
        vehicle.waypoints(),
        if remaining.len() >= 2 { remaining } else { &[] },
        "route at tick {tick}"
    );
    if let Some(&to) = remaining.first() {
        let at = vehicle.pos();
        let distance = at.x.abs_diff(to.x) + at.y.abs_diff(to.y);
        assert_eq!(u64::from(distance), ARRIVAL[leg] - tick, "tick {tick}");
    }
    if leg == ROUTE.len() || leg > 0 && tick == ARRIVAL[leg - 1] {
        assert_eq!(vehicle.pos(), ROUTE[leg - 1], "tick {tick}");
    }
}

struct Run {
    unit: UnitId,
    game: Session,
    tape: Recorder<Vec<u8>>,
    trace: Vec<Tick>,
}

impl Run {
    fn new() -> Self {
        let mut world = World::new(Land::arena(), 12);
        let unit = world.spawn(Player(0), pos(1, 0)).unwrap();
        world.spawn(Player(1), pos(31, 0)).unwrap();
        let game = Session::new(world, 2).unwrap().with_fog().unwrap();
        let tape = Recorder::start(Vec::new(), &game).unwrap();
        Self {
            unit,
            game,
            tape,
            trace: Vec::new(),
        }
    }

    fn play(&mut self, stream: TcpStream, slot: MachineId, host: MachineId, end: u32) {
        let mut peer = if slot == host {
            Peer::host_as(vec![stream], slot, &self.game)
        } else {
            Peer::join_host(stream, slot, host, &self.game)
        }
        .unwrap();
        self.game.capture_frames();
        while self.game.next_turn().0 < end {
            let points = match (slot.0, self.game.next_turn().0) {
                (0, 0) => &ROUTE[..8],
                // Two points have been consumed. Append while still moving.
                (0, 2) => &ROUTE[8..],
                _ => &[],
            };
            let orders: Vec<_> = points
                .iter()
                .map(|&to| Command::Waypoint {
                    unit: self.unit,
                    to,
                })
                .collect();
            let ticks = peer.advance(&mut self.game, &orders).unwrap();
            self.tape.record(peer.last_turn().unwrap(), &ticks).unwrap();
            for (i, tick) in ticks.iter().enumerate() {
                let frame = self.game.frame(i);
                assert_eq!(frame.tick(), tick.number);
                assert_eq!(checksum(&frame.snapshot()), tick.world);
                check(frame, self.unit);
            }
            self.trace.extend(ticks);
        }
    }
}

fn leg([left, right]: &mut [Run; 2], host: MachineId, end: u32) {
    let listener = TcpListener::bind(("127.0.0.1", 0)).unwrap();
    let addr = listener.local_addr().unwrap();
    let a = TcpStream::connect_timeout(&addr, Duration::from_secs(10)).unwrap();
    let b = listener.accept().unwrap().0;
    thread::scope(|scope| {
        scope.spawn(|| left.play(a, MachineId(0), host, end));
        right.play(b, MachineId(1), host, end);
    });
    assert_eq!(left.trace, right.trace);
    assert_eq!(left.game.save(), right.game.save());
}

fn verify(recording: &[u8], mid: &[u8], expected: &[u8], trace: &[Tick]) {
    let (mut game, mut reader) = Replay::open(Land::arena(), recording).unwrap();
    for (turn, ticks) in trace.as_chunks::<TICKS_PER_TURN>().0.iter().enumerate() {
        if turn == 1 {
            assert_eq!(game.save(), mid);
            game = Session::restore(Land::arena(), mid).unwrap();
        }
        assert_eq!(
            reader.advance(&mut game).unwrap().unwrap().as_slice(),
            ticks
        );
    }
    assert!(reader.advance(&mut game).unwrap().is_none());
    assert_eq!(game.save(), expected);
}

#[test]
fn interchange_waypoint_rehosts_with_eight_points_and_extends_the_route() {
    let mut players = [Run::new(), Run::new()];
    leg(&mut players, MachineId(0), 1);
    let mid = players[0].game.save();
    let native = native::native_outputs();
    let checkpoint = native.as_ref().map(|paths| {
        let bytes = fs::read(native::roles(paths)[1].join("waypoint-mid.save")).unwrap();
        assert_eq!(bytes, mid);
        bytes
    });
    // P0 continues uninterrupted. The incoming host starts from a save,
    // using another native build's checkpoint during interchange.
    let resume = checkpoint.as_deref().unwrap_or(&mid);
    players[1].game = Session::restore(Land::arena(), resume).unwrap();
    check(players[1].game.world(), players[1].unit);
    leg(&mut players, MachineId(1), 6);
    let [first, second] = players;
    assert_eq!(first.trace.len(), 30);
    assert_eq!(
        first.game.world().unit(first.unit).unwrap().pos(),
        pos(20, 0)
    );
    let recording = first.tape.finish().unwrap();
    assert_eq!(recording, second.tape.finish().unwrap());
    let saved = first.game.save();
    verify(&recording, &mid, &saved, &first.trace);

    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let dir = PathBuf::from(dir);
        fs::write(dir.join("waypoint.rec"), &recording).unwrap();
        fs::write(dir.join("waypoint-mid.save"), &mid).unwrap();
        fs::write(dir.join("waypoint.save"), &saved).unwrap();
    }
    if let Some(paths) = native {
        let [source, _, reference] = native::roles(&paths);
        let input = fs::read(source.join("waypoint.rec")).unwrap();
        let expected = fs::read(reference.join("waypoint.save")).unwrap();
        assert_eq!(input, recording);
        assert_eq!(expected, saved);
        verify(&input, resume, &expected, &first.trace);
    }
}
