//! Roll back one turn during combat without reissuing the attack-move.
use moon2510::land::Land;
use moon2510::peer::{Peer, Recovery};
use moon2510::session::Session;
use moon2510::turns::MachineId;
use moon2510::world::{Command, Player, Pos, World};
use std::net::{TcpListener, TcpStream};
use std::thread;
use std::time::Duration;

const HOST: MachineId = MachineId(1);

fn links() -> [Vec<TcpStream>; 3] {
    let listener = TcpListener::bind(("127.0.0.1", 0)).unwrap();
    let addr = listener.local_addr().unwrap();
    let mut streams = std::array::from_fn(|_| Vec::new());
    for slot in [2, 0] {
        streams[slot].push(TcpStream::connect_timeout(&addr, Duration::from_secs(10)).unwrap());
        streams[usize::from(HOST.0)].push(listener.accept().unwrap().0);
    }
    streams
}

fn play(slot: MachineId, mut sockets: Vec<TcpStream>, mut fresh: Vec<TcpStream>) {
    let mut world = World::new(Land::arena(), 12);
    let pos = |x, y| Pos { x, y };
    world.spawn(Player(1), pos(3, 1)).unwrap();
    let unit = world.spawn(Player(0), pos(1, 0)).unwrap();
    let contact = world.spawn(Player(2), pos(13, 1)).unwrap();
    world.spawn(Player(2), pos(31, 0)).unwrap();
    let mut game = Session::new(world, 3)
        .unwrap()
        .with_teams(&[0, 0, 1])
        .unwrap()
        .with_fog()
        .unwrap();
    let to = pos(18, 0);
    let advance = Command::AttackMove { unit, to };
    let input = |turn| match (slot.0, turn) {
        (0, 0) => vec![advance],
        (1, 3) => vec![Command::Give {
            to: Player(0),
            amount: 125,
        }],
        _ => Vec::new(),
    };
    let mut peer = if slot == HOST {
        Peer::host_as(sockets, HOST, &game)
    } else {
        Peer::join_host(sockets.pop().unwrap(), slot, HOST, &game)
    }
    .unwrap();

    // Keep the uninterrupted run as reference. Slot 2 persisted only
    // three turns, while the others also persisted the host's gift.
    let mut trace = Vec::new();
    let mut bundle = Vec::new();
    let checkpoint = if slot.0 == 2 { 3 } else { 4 };
    for turn in 0..12 {
        let ticks = peer.advance(&mut game, &input(turn)).unwrap();
        trace.push((ticks, game.save()));
        if trace.len() == checkpoint {
            bundle = peer.encode_recovery(&game).unwrap();
        }
    }
    drop(peer);

    let state = Recovery::decode(Land::arena(), &bundle).unwrap();
    let (mut peer, mut game) = if slot == HOST {
        Peer::recover_as(fresh, HOST, state)
    } else {
        Peer::rejoin(fresh.pop().unwrap(), slot, HOST, state)
    }
    .unwrap();
    assert_eq!(game.save(), trace[2].1);
    let soldier = game.world().unit(unit).unwrap();
    assert_eq!(soldier.command(), Some(advance));
    assert!(soldier.reload_ticks() > 0);
    assert_eq!(game.world().credits(Player(0)), 500);
    for (turn, (ticks, save)) in trace.into_iter().enumerate().skip(3) {
        assert_eq!(peer.advance(&mut game, &input(turn)).unwrap(), ticks);
        assert_eq!(game.save(), save);
    }
    let w = game.world();
    assert_eq!(w.credits(Player(0)), 625);
    assert!(w.unit(contact).is_none());
    assert_eq!(w.unit(unit).unwrap().pos(), to);
    assert_eq!(w.unit(unit).unwrap().command(), Some(advance));
}

#[test]
fn attack_move_survives_three_peer_rollback_and_continues_to_destination() {
    thread::scope(|scope| {
        for (slot, (sockets, fresh)) in links().into_iter().zip(links()).enumerate() {
            scope.spawn(move || play(MachineId(slot as u8), sockets, fresh));
        }
    });
}
