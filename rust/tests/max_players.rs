//! Exercise the full TCP lobby across a handoff from the lowest to highest slot.
use moon2510::land::Land;
use moon2510::peer::Peer;
use moon2510::session::{Session, TICKS_PER_TURN, Tick};
use moon2510::turns::{MachineId, ORDERS_PER_MACHINE, OrderNo, OrderSource, Turn};
use moon2510::world::{Command, Player, Pos, UnitId, World};
use std::io::ErrorKind;
use std::net::{TcpListener, TcpStream};
use std::thread;
use std::time::Duration;

const PLAYERS: usize = 16;
const TIMEOUT: Duration = Duration::from_secs(15);

fn start() -> Session {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    for slot in 0..PLAYERS {
        w.spawn(
            Player(slot as u8),
            Pos {
                x: slot as u16,
                y: 3,
            },
        )
        .unwrap();
    }
    Session::new(w, PLAYERS as u8).unwrap().with_fog().unwrap()
}

fn commands(slot: usize, turn: u32) -> Vec<Command> {
    // Distinct sequence cursors before the handoff, then a maximum-sized
    // turn on the new host. Each vehicle stays in its own column.
    let count = match turn {
        0 => slot + 1,
        3 => ORDERS_PER_MACHINE as usize,
        _ => 1,
    };
    let unit = UnitId::new(slot as u32 + 1).unwrap();
    let to = Pos {
        x: slot as u16,
        y: if turn.is_multiple_of(2) { 8 } else { 3 },
    };
    vec![Command::Move { unit, to }; count]
}

struct Expected {
    turn: Turn<Command>,
    ticks: [Tick; TICKS_PER_TURN],
    save: Vec<u8>,
}

// Assemble directly in slot order, without the networking or host queues.
fn offline(game: &mut Session) -> Expected {
    let number = game.next_turn();
    let mut orders = Vec::new();
    for (slot, &next) in game.next_sequences().iter().enumerate() {
        let mut source = OrderSource::new(MachineId(slot as u8), next).unwrap();
        for command in commands(slot, number.0) {
            orders.push(source.issue(command).unwrap());
        }
    }
    let turn = Turn { number, orders };
    let ticks = game.advance(turn.clone()).unwrap();
    let y = if number.0.is_multiple_of(2) { 8 } else { 3 };
    for x in 0..PLAYERS {
        let at = Pos { x: x as u16, y };
        assert_eq!(game.world().unit_at(at).unwrap().player(), Player(x as u8));
    }
    Expected {
        turn,
        ticks,
        save: game.save(),
    }
}

fn connect(host: usize) -> [Vec<TcpStream>; PLAYERS] {
    let listener = TcpListener::bind(("127.0.0.1", 0)).unwrap();
    listener.set_nonblocking(true).unwrap();
    let address = listener.local_addr().unwrap();
    let mut links = std::array::from_fn(|_| Vec::new());
    // Connect and accept one pair at a time so scheduling cannot reorder
    // the host's socket list. The handshake must bind by requested slot.
    for slot in (0..PLAYERS).rev().filter(|&slot| slot != host) {
        let guest = TcpStream::connect_timeout(&address, TIMEOUT).unwrap();
        let mut attempts = 0;
        let server = loop {
            match listener.accept() {
                Ok((stream, _)) => break stream,
                Err(e) if e.kind() == ErrorKind::WouldBlock && attempts < 1500 => {
                    attempts += 1;
                    thread::sleep(Duration::from_millis(10));
                }
                Err(e) => panic!("accept slot {slot} on host {host}: {e}"),
            }
        };
        for stream in [&guest, &server] {
            stream.set_nonblocking(false).unwrap();
            stream.set_read_timeout(Some(TIMEOUT)).unwrap();
            stream.set_write_timeout(Some(TIMEOUT)).unwrap();
        }
        links[slot].push(guest);
        links[host].push(server);
    }
    links
}

fn play(players: &mut [Session; PLAYERS], host: usize, expected: &[Expected]) {
    let links = connect(host);
    let host = MachineId(host as u8);
    thread::scope(|scope| {
        for (slot, (game, mut sockets)) in players.iter_mut().zip(links).enumerate() {
            scope.spawn(move || {
                let machine = MachineId(slot as u8);
                let mut peer = if machine == host {
                    Peer::host_as(sockets, machine, game)
                } else {
                    Peer::join_host(sockets.pop().unwrap(), machine, host, game)
                }
                .unwrap();
                for reference in expected {
                    let input = commands(slot, game.next_turn().0);
                    let ticks = peer.advance(game, &input).unwrap();
                    assert_eq!(peer.last_turn(), Some(&reference.turn), "slot {slot}");
                    assert_eq!(ticks, reference.ticks, "slot {slot}");
                    assert_eq!(game.save(), reference.save, "slot {slot}");
                }
            });
        }
    });
}

#[test]
fn sixteen_players_reverse_arrival_and_promote_slot_fifteen() {
    let mut reference = start();
    let mut players = std::array::from_fn(|_| start());
    let first = (0..3).map(|_| offline(&mut reference)).collect::<Vec<_>>();
    play(&mut players, 0, &first);

    // Only the incoming host loads the outgoing host's save. All other
    // replicas keep their live sessions and reconnect on fresh sockets.
    let checkpoint = players[0].save();
    players[15] = Session::restore(Land::flat(16, 16).unwrap(), &checkpoint).unwrap();
    assert_eq!(players[15].save(), checkpoint);
    for (slot, &next) in players[15].next_sequences().iter().enumerate() {
        assert_eq!(next, OrderNo(slot as u32 + 3));
    }

    let second = (0..3).map(|_| offline(&mut reference)).collect::<Vec<_>>();
    assert_eq!(second[0].turn.orders.len(), 4096);
    play(&mut players, 15, &second);
    assert_eq!(players[15].world().tick(), 30);
}
