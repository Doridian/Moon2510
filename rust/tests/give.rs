//! Voluntary transfers and production compete for the same per-slot credits.
use moon2510::land::Land;
use moon2510::peer::Peer;
use moon2510::replay::{self, Recorder};
use moon2510::session::Session;
use moon2510::turns::{MachineId, OrderNo};
use moon2510::world::{Command, Player, Pos, World};
#[path = "support/native.rs"]
mod native;
use std::fs;
use std::io::ErrorKind;
use std::net::{TcpListener, TcpStream};
use std::path::PathBuf;
use std::thread;
use std::time::Duration;

fn links() -> [Vec<TcpStream>; 3] {
    let listener = TcpListener::bind(("127.0.0.1", 0)).unwrap();
    listener.set_nonblocking(true).unwrap();
    let address = listener.local_addr().unwrap();
    let mut sockets = std::array::from_fn(|_| Vec::new());
    // The host is the recipient. Connect the other guest before the donor.
    for slot in [2, 0] {
        let guest = TcpStream::connect_timeout(&address, Duration::from_secs(10)).unwrap();
        let mut attempts = 0;
        let server = loop {
            match listener.accept() {
                Ok((stream, _)) => break stream,
                Err(e) if e.kind() == ErrorKind::WouldBlock && attempts < 1000 => {
                    attempts += 1;
                    thread::sleep(Duration::from_millis(10));
                }
                Err(e) => panic!("accept slot {slot}: {e}"),
            }
        };
        server.set_nonblocking(false).unwrap();
        sockets[slot].push(guest);
        sockets[1].push(server);
    }
    sockets
}

#[test]
fn interchange_allied_gifts_fund_same_turn_production_across_tcp_restore_and_replay() {
    let land = Land::flat(16, 16).unwrap();
    let mut world = World::new(land.clone(), 12);
    let players = [Player(0), Player(1), Player(2)];
    let [a, b, enemy] = players;
    let [first, second, _] = players.map(|p| {
        world
            .spawn_factory(
                p,
                Pos {
                    x: 3 + 4 * u16::from(p.0),
                    y: 5,
                },
            )
            .unwrap()
    });
    let opening = Session::new(world, 3)
        .unwrap()
        .with_teams(&[0, 0, 1])
        .unwrap();
    let give = |to, amount| Command::Give { to, amount };
    let mut probe = opening.world().clone();
    for invalid in [give(enemy, 10), give(a, 10), give(b, 0)] {
        assert!(probe.issue(a, invalid).is_err());
        assert_eq!(probe.snapshot(), opening.world().snapshot());
    }

    let make_a = Command::Produce { unit: first };
    let make_b = Command::Produce { unit: second };
    // Slot 0 spends 100, gives its last 400, then cannot buy another
    // vehicle. Slot 1 has 900, returns 750 and can afford just one.
    let orders = [
        [
            vec![make_a, give(b, u32::MAX), make_a],
            vec![give(a, 750), make_b, make_b],
            vec![give(b, 100)],
        ],
        // The remaining 50 reaches slot 1 before its second purchase.
        [vec![give(b, 50)], vec![make_b], vec![]],
    ];
    let results = thread::scope(|scope| {
        let mut handles = Vec::new();
        for (slot, mut streams) in links().into_iter().enumerate() {
            let mut game = Session::restore(land.clone(), &opening.save()).unwrap();
            let orders = &orders;
            handles.push(scope.spawn(move || {
                let host = MachineId(1);
                let mut peer = if slot == 1 {
                    Peer::host_as(streams, host, &game)
                } else {
                    Peer::join_host(streams.pop().unwrap(), MachineId(slot as u8), host, &game)
                }
                .unwrap();
                let mut tape = Recorder::start(Vec::new(), &game).unwrap();
                for (turn, commands) in orders.iter().enumerate() {
                    let ticks = peer.advance(&mut game, &commands[slot]).unwrap();
                    tape.record(peer.last_turn().unwrap(), &ticks).unwrap();
                    let w = game.world();
                    let balances = players.map(|p| w.credits(p));
                    let remaining = if turn == 0 { 15 } else { 10 };
                    assert_eq!(w.unit(first).unwrap().production(), Some((1, remaining)));
                    assert_eq!(
                        w.unit(second).unwrap().production(),
                        Some((1 + turn as u8, remaining))
                    );
                    if turn == 0 {
                        assert_eq!(balances, [750, 50, 500]);
                        // Even the enemy's rejected gift consumed a sequence.
                        assert_eq!(game.next_sequences(), &[OrderNo(3), OrderNo(3), OrderNo(1)]);
                        let save = game.save();
                        game = Session::restore(w.land().clone(), &save).unwrap();
                        assert_eq!(game.save(), save);
                    } else {
                        assert_eq!(balances, [700, 0, 500]);
                    }
                }
                (tape.finish().unwrap(), game.save())
            }));
        }
        handles
            .into_iter()
            .map(|h| h.join().unwrap())
            .collect::<Vec<_>>()
    });
    assert_eq!(results[0], results[1]);
    assert_eq!(results[2], results[1]);
    let (recording, final_save) = &results[1];
    let end = replay::play(land, recording.as_slice(), |_| {}).unwrap();
    assert_eq!(&end.save(), final_save);
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        fs::write(PathBuf::from(&dir).join("give.rec"), recording).unwrap();
        fs::write(PathBuf::from(dir).join("give.save"), final_save).unwrap();
    }
    if let Some(paths) = native::native_outputs() {
        let [source, checkpoint, reference] = native::roles(&paths);
        let input = fs::read(source.join("give.rec")).unwrap();
        let saved = fs::read(checkpoint.join("give.save")).unwrap();
        let expected = fs::read(reference.join("give.save")).unwrap();
        assert_eq!(&input, recording);
        assert_eq!(saved, expected);
        assert_eq!(&expected, final_save);
        let replayed = replay::play(Land::flat(16, 16).unwrap(), input.as_slice(), |_| {}).unwrap();
        assert_eq!(replayed.save(), saved);
    }
}
