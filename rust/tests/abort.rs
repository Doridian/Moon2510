//! Rehost a Basin match one turn before a paid site finishes. The refund
//! must be available to later orders in that turn and survive replay.
use moon2510::land::Land;
use moon2510::peer::Peer;
use moon2510::replay::{Recorder, Replay};
use moon2510::session::{Session, TICKS_PER_TURN, Tick, checksum};
use moon2510::skirmish;
use moon2510::turns::{MachineId, OrderNo};
use moon2510::world::{Building, Command, Player, Pos, UnitId, World};
use std::fs;
use std::net::{TcpListener, TcpStream};
use std::path::PathBuf;
use std::thread;
use std::time::Duration;

#[path = "support/native.rs"]
mod native;

const SITE: Pos = Pos { x: 9, y: 8 };
const PLANT: Building = Building::PowerPlant;
const OWNER: Player = Player(0);
const ALLY: Player = Player(1);
const HANDOFF: u32 = 3;

fn orders(slot: u8, turn: u32, unit: UnitId) -> Vec<Command> {
    let build = Command::Construct {
        unit,
        building: PLANT,
        at: SITE,
    };
    let cancel = Command::CancelConstruction { unit };
    let give = |to, amount| Command::Give { to, amount };
    match (slot, turn) {
        // P0 pays 100 and gives away the rest. Its ally cannot cancel the site.
        (0, 0) => vec![build, give(ALLY, u32::MAX)],
        (1, 2) => vec![cancel],
        // The second cancellation cannot pay twice. The transfer needs
        // the refund, and the replacement needs the returned 37 credits.
        (0, HANDOFF) => vec![cancel, cancel, give(ALLY, 37)],
        (1, 4) => vec![give(OWNER, 37)],
        (0, 5) => vec![build],
        (0, 9) => vec![cancel], // Already complete.
        _ => vec![],
    }
}

fn check(w: &World, unit: UnitId) {
    let tick = w.tick();
    let balances = [OWNER, ALLY, Player(2)].map(|p| w.credits(p));
    let expected = match tick {
        16..=20 => [63, 2937, 1500],
        21..=25 => [100, 2900, 1500],
        _ => [0, 2900, 1500],
    };
    assert_eq!(balances, expected, "wallets at tick {tick}");
    let remaining = match tick {
        1..=15 => Some(20 - tick),
        26..=44 => Some(45 - tick),
        _ => None,
    };
    let builder = w.unit(unit).unwrap();
    assert_eq!(
        builder.construction(),
        remaining.map(|left| (PLANT, SITE, left as u16))
    );
    assert_eq!(w.construction_refund(unit), remaining.map(|_| 100));
    if (16..=25).contains(&tick) {
        assert!(w.can_place(unit, PLANT, SITE));
        assert!(builder.command().is_none());
    }
    if tick < 45 {
        assert!(w.unit_at(SITE).is_none());
    } else {
        let plant = w.unit_at(SITE).unwrap();
        assert_eq!(plant.building(), Some(PLANT));
        assert_eq!(plant.player(), OWNER);
        // The aborted reservation never consumed an ID after the three builders.
        assert_eq!(plant.id().get(), 4);
        assert_eq!(w.units().count(), 4);
        assert_eq!(w.construction_refund(plant.id()), None);
    }
}

struct Run {
    game: Session,
    tape: Recorder<Vec<u8>>,
    trace: Vec<[Tick; TICKS_PER_TURN]>,
}

impl Run {
    fn new() -> Self {
        let game = skirmish::builders(3, 12)
            .unwrap()
            .with_teams(&[0, 0, 1])
            .unwrap()
            .with_fog()
            .unwrap();
        let tape = Recorder::start(Vec::new(), &game).unwrap();
        Self {
            game,
            tape,
            trace: vec![],
        }
    }

    fn play(&mut self, mut links: Vec<TcpStream>, slot: MachineId, host: MachineId, end: u32) {
        let mut peer = if slot == host {
            Peer::host_as(links, slot, &self.game)
        } else {
            Peer::join_host(links.pop().unwrap(), slot, host, &self.game)
        }
        .unwrap();
        let unit = self
            .game
            .world()
            .units()
            .find(|u| u.player() == OWNER && u.is_builder())
            .unwrap()
            .id();
        self.game.capture_frames();
        while self.game.next_turn().0 < end {
            let commands = orders(slot.0, self.game.next_turn().0, unit);
            let ticks = peer.advance(&mut self.game, &commands).unwrap();
            self.tape.record(peer.last_turn().unwrap(), &ticks).unwrap();
            for (i, tick) in ticks.iter().enumerate() {
                let frame = self.game.frame(i);
                assert_eq!(frame.tick(), tick.number);
                assert_eq!(checksum(&frame.snapshot()), tick.world);
                check(frame, unit);
            }
            self.trace.push(ticks);
        }
    }
}

fn leg(players: &mut [Run; 3], host: usize, end: u32) {
    let listener = TcpListener::bind(("127.0.0.1", 0)).unwrap();
    let addr = listener.local_addr().unwrap();
    let mut links: [Vec<TcpStream>; 3] = std::array::from_fn(|_| Vec::new());
    for slot in (0..3).rev().filter(|&slot| slot != host) {
        links[slot].push(TcpStream::connect_timeout(&addr, Duration::from_secs(10)).unwrap());
        links[host].push(listener.accept().unwrap().0);
    }
    thread::scope(|scope| {
        for (slot, (run, streams)) in players.iter_mut().zip(links).enumerate() {
            scope.spawn(move || {
                run.play(streams, MachineId(slot as u8), MachineId(host as u8), end)
            });
        }
    });
    for guest in &players[1..] {
        assert_eq!(guest.trace, players[0].trace);
        assert_eq!(guest.game.save(), players[0].game.save());
    }
}

fn verify(recording: &[u8], mid: &[u8], expected: &[u8], trace: &[[Tick; TICKS_PER_TURN]]) {
    let (mut game, mut reader) = Replay::open(Land::basin(), recording).unwrap();
    for ticks in trace {
        if game.next_turn().0 == HANDOFF {
            assert_eq!(game.save(), mid);
            game = Session::restore(Land::basin(), mid).unwrap();
        }
        assert_eq!(reader.advance(&mut game).unwrap(), Some(*ticks));
        let save = game.save();
        assert_eq!(Session::restore(Land::basin(), &save).unwrap().save(), save);
    }
    assert!(reader.advance(&mut game).unwrap().is_none());
    assert_eq!(game.save(), expected);
}

#[test]
fn interchange_abort_rehosts_refunds_once_and_rebuilds_the_same_site() {
    let mut players = std::array::from_fn(|_| Run::new());
    leg(&mut players, 0, HANDOFF);
    let mid = players[0].game.save();
    let builds = native::native_outputs();
    let checkpoint = builds.as_ref().map(|paths| {
        let bytes = fs::read(native::roles(paths)[1].join("abort-mid.save")).unwrap();
        assert_eq!(bytes, mid);
        bytes
    });
    let resume = checkpoint.as_deref().unwrap_or(&mid);
    players[1].game = Session::restore(Land::basin(), resume).unwrap();
    leg(&mut players, 1, 10);
    let [a, b, c] = players;
    assert_eq!(
        a.game.next_sequences(),
        &[OrderNo(7), OrderNo(2), OrderNo(0)]
    );
    let recording = a.tape.finish().unwrap();
    assert_eq!(b.tape.finish().unwrap(), recording);
    assert_eq!(c.tape.finish().unwrap(), recording);
    let saved = a.game.save();
    verify(&recording, &mid, &saved, &a.trace);
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let dir = PathBuf::from(dir);
        fs::write(dir.join("abort.rec"), &recording).unwrap();
        fs::write(dir.join("abort-mid.save"), &mid).unwrap();
        fs::write(dir.join("abort.save"), &saved).unwrap();
    }
    if let Some(paths) = builds {
        let [source, _, reference] = native::roles(&paths);
        let input = fs::read(source.join("abort.rec")).unwrap();
        let expected = fs::read(reference.join("abort.save")).unwrap();
        assert_eq!(input, recording);
        assert_eq!(expected, saved);
        verify(&input, resume, &expected, &a.trace);
    }
}
