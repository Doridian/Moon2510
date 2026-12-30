//! A guest plots a route over TCP, then takes over as host on the last diagonal.
use super::land;
use crate::{
    interchange::native,
    peer::{Peer, Recovery},
    replay::Replay,
    session::{Session, TICKS_PER_TURN},
    turns::MachineId,
    world::{Command, Pos},
};
use std::net::{TcpListener, TcpStream};
use std::path::Path;
use std::{fs, thread};

fn sockets() -> [TcpStream; 2] {
    let listener = TcpListener::bind(("127.0.0.1", 0)).unwrap();
    let guest = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
    [listener.accept().unwrap().0, guest]
}

fn play(
    slot: MachineId,
    first: TcpStream,
    next: TcpStream,
    opening: &Path,
    partner: &Path,
    reference: &Path,
) {
    // Only the opening comes from the tape. P0 must propose the actual move.
    let file = fs::File::open(opening.join("depth.rec")).unwrap();
    let (mut game, _) = Replay::open(land(), file).unwrap();
    assert_eq!(game.world().tick(), 0);
    let unit = game.world().unit_at(Pos { x: 2, y: 6 }).unwrap().id();
    let to = Pos { x: 8, y: 6 };
    let takes_over = slot == MachineId(0);
    let mut peer = if takes_over {
        game.capture_frames();
        Peer::join_host(first, slot, MachineId(1), &game)
    } else {
        Peer::host_as(vec![first], slot, &game)
    }
    .unwrap();
    let expected = fs::read_to_string(reference.join("depth.txt")).unwrap();
    let lines: Vec<_> = expected.lines().collect();
    assert_eq!(lines.len(), 45);
    let advance = |peer: &mut Peer, game: &mut Session, commands: &[Command]| {
        for tick in peer.advance(game, commands).unwrap() {
            assert_eq!(tick.to_string(), lines[tick.number as usize - 1]);
        }
    };
    let order = [Command::Move { unit, to }];
    advance(&mut peer, &mut game, if takes_over { &order } else { &[] });
    while game.world().tick() < 40 {
        advance(&mut peer, &mut game, &[]);
        if game.world().tick() == 20 {
            assert!(game.save() == fs::read(partner.join("depth-mid.save")).unwrap());
        }
    }
    // P0 persisted tick 40, P1 persisted the arrival at 45.
    let before = game.save();
    let mut persisted = peer.encode_recovery(&game).unwrap();
    advance(&mut peer, &mut game, &[]);
    let arrived = fs::read(reference.join("depth.save")).unwrap();
    assert!(game.save() == arrived);
    if !takes_over {
        persisted = peer.encode_recovery(&game).unwrap();
    }
    drop(peer);

    let state = Recovery::decode(land(), &persisted).unwrap();
    assert_eq!(
        state.latest().world().tick(),
        if takes_over { 40 } else { 45 }
    );
    let (mut peer, mut game) = if takes_over {
        Peer::recover_as(vec![next], slot, state)
    } else {
        Peer::rejoin(next, slot, MachineId(0), state)
    }
    .unwrap();
    assert!(game.save() == before);
    let from = Pos { x: 7, y: 5 };
    let ship = game.world().unit(unit).unwrap();
    assert_eq!((ship.pos(), ship.travel_progress()), (from, 3));
    game.capture_frames();
    advance(&mut peer, &mut game, &[]);
    for i in 0..TICKS_PER_TURN - 1 {
        let ship = game.frame(i).unit(unit).unwrap();
        assert_eq!((ship.pos(), ship.travel_progress()), (from, 4 + i as u16));
    }
    assert_eq!(game.world().unit(unit).unwrap().pos(), to);
    assert!(game.save() == arrived);
}

fn handoff(p0: &Path, p1: &Path, reference: &Path) {
    let [host, guest] = sockets();
    let [new_host, new_guest] = sockets();
    thread::scope(|scope| {
        scope.spawn(move || play(MachineId(0), guest, new_host, p0, p1, reference));
        scope.spawn(move || play(MachineId(1), host, new_guest, p1, p0, reference));
    });
}

#[test]
#[ignore = "requires timed_movement_interchange_depth artifacts and loopback sockets"]
fn depth_handoff_interchange() {
    if let Some(mut builds) = native::native_outputs() {
        for _ in 0..builds.len() {
            let [p0, p1, reference] = native::roles(&builds);
            handoff(p0, p1, reference);
            builds.rotate_left(1);
        }
    } else {
        let root = std::env::var_os("MOON_TEST_OUTPUT").expect("generate depth artifacts first");
        let dir = Path::new(&root);
        handoff(dir, dir, dir);
    }
}
