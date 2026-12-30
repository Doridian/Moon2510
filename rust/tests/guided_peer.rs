//! The aircraft gets hit between two peers' most recent checkpoints.
//! Restore under a new host just before impact and compare with the tape.
use moon2510::land::Land;
use moon2510::peer::{Peer, Recovery};
use moon2510::session::{Session, TICKS_PER_TURN};
use moon2510::turns::MachineId;
use moon2510::world::{Pos, ProjectileKind};
use std::net::{TcpListener, TcpStream};
use std::path::Path;
use std::{fs, thread};

#[path = "support/native.rs"]
mod native;

fn links() -> [TcpStream; 2] {
    let listener = TcpListener::bind(("127.0.0.1", 0)).unwrap();
    let guest = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
    [listener.accept().unwrap().0, guest]
}

fn run(slot: MachineId, first: TcpStream, next: TcpStream, start: &Path, reference: &Path) {
    let land = Land::flat(32, 32).unwrap();
    let mut game = Session::restore(
        land.clone(),
        &fs::read(start.join("guided-mid.save")).unwrap(),
    )
    .unwrap();
    assert_eq!(game.world().tick(), 35);
    let original_host = slot == MachineId(0);
    if !original_host {
        game.capture_frames();
    }
    let mut peer = if original_host {
        Peer::host_as(vec![first], slot, &game)
    } else {
        Peer::join_host(first, slot, MachineId(0), &game)
    }
    .unwrap();
    let expected = fs::read_to_string(reference.join("guided.txt")).unwrap();
    let check = |peer: &mut Peer, game: &mut Session| {
        for tick in peer.advance(game, &[]).unwrap() {
            assert_eq!(
                expected.lines().nth(tick.number as usize - 1).unwrap(),
                tick.to_string()
            );
        }
    };
    // Both reach 50, but the guest persisted only the pre-impact turn.
    check(&mut peer, &mut game);
    check(&mut peer, &mut game);
    let before = game.save();
    assert_eq!(game.world().tick(), 45);
    let mut checkpoint = peer.encode_recovery(&game).unwrap();
    check(&mut peer, &mut game);
    assert!(game.world().projectile_segments().next().is_none());
    let after = game.save();
    if original_host {
        checkpoint = peer.encode_recovery(&game).unwrap();
    }
    drop(peer);
    let state = Recovery::decode(land, &checkpoint).unwrap();
    let (mut peer, mut game) = if original_host {
        Peer::rejoin(next, slot, MachineId(1), state)
    } else {
        Peer::recover_as(vec![next], slot, state)
    }
    .unwrap();
    assert!(game.save() == before);
    assert_eq!(game.world().projectile_segments().count(), 1);
    game.capture_frames();
    check(&mut peer, &mut game);
    assert!(game.save() == after);
    let hits: Vec<_> = (0..TICKS_PER_TURN)
        .flat_map(|i| game.frame(i).projectile_impacts())
        .collect();
    assert_eq!(hits.len(), 1);
    assert_eq!(hits[0].kind, ProjectileKind::Rocket);
    assert!(hits[0].airborne);
    assert_eq!(hits[0].tile, Pos { x: 12, y: 14 });
    check(&mut peer, &mut game);
    check(&mut peer, &mut game);
    assert!(game.save() == fs::read(reference.join("guided.save")).unwrap());
}

fn handoff(host: &Path, guest: &Path, reference: &Path) {
    thread::scope(|scope| {
        let [a, b] = links();
        let [c, d] = links();
        scope.spawn(move || run(MachineId(0), a, c, host, reference));
        scope.spawn(move || run(MachineId(1), b, d, guest, reference));
    });
}

#[test]
#[ignore = "requires guided_interchange artifacts and loopback sockets"]
fn guided_handoff_interchange() {
    if let Some(mut builds) = native::native_outputs() {
        for _ in 0..builds.len() {
            let [host, guest, reference] = native::roles(&builds);
            handoff(host, guest, reference);
            builds.rotate_left(1);
        }
    } else {
        let root = std::env::var_os("MOON_TEST_OUTPUT").expect("generate guided_interchange first");
        let dir = Path::new(&root);
        handoff(dir, dir, dir);
    }
}
