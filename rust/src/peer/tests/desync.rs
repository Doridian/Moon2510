//! Run the real advance/confirm path on every peer, including the one that
//! receives a different command. No tick reports are edited in this test.
use super::*;

const DIVERGENT: MachineId = MachineId(2);

fn stale_report(players: u8, id: u32) -> Report {
    let mut source = OrderSource::new(MachineId(0), OrderNo(0)).unwrap();
    let stop = Command::Stop {
        unit: UnitId::new(id).unwrap(),
    };
    match_for(players)
        .advance(Turn {
            number: TurnNo(0),
            orders: vec![source.issue(stop).unwrap()],
        })
        .unwrap()
}

#[test]
fn lost_first_connection_does_not_hide_desync_from_host_or_later_guest() {
    let local = stale_report(3, 90);
    let other = stale_report(3, 91);
    let (one, mut first) = sockets();
    let (two, mut second) = sockets();
    write_ticks(&mut first, &local).unwrap();
    write_ticks(&mut second, &other).unwrap();
    // Make only the first reply fail, without racing a remote close.
    one.shutdown(Shutdown::Write).unwrap();
    let mut guests = Guests::from([(MachineId(1), one), (DIVERGENT, two)]);
    let failure = confirm(&mut guests, &local).unwrap_err();
    drop(guests);
    assert_eq!(
        failure.to_string(),
        super::desync(DIVERGENT, local[0], other[0]).to_string()
    );
    let mut slot = [0];
    second.read_exact(&mut slot).unwrap();
    assert_eq!(slot, [DIVERGENT.0]);
    assert_eq!(read_ticks::<2>(&mut second).unwrap(), [local[0], other[0]]);
}

fn interrupted_confirmation(local: &Report, complete: &Report) -> (io::Error, TcpStream) {
    let (one, mut first) = sockets();
    let (two, mut broken) = sockets();
    let (three, mut last) = sockets();
    write_ticks(&mut first, complete).unwrap();
    // The incomplete report already differs. Only complete reports count.
    let other = stale_report(4, 92);
    write_ticks(&mut broken, &other[..1]).unwrap();
    broken.shutdown(Shutdown::Write).unwrap();
    write_ticks(&mut last, &other).unwrap();
    last.shutdown(Shutdown::Write).unwrap();
    let mut guests = Guests::from([
        (MachineId(1), one),
        (MachineId(2), two),
        (MachineId(3), three),
    ]);
    let failure = confirm(&mut guests, local).unwrap_err();
    // A queued report after the first failed read must still be untouched.
    let stream = guests.get_mut(&MachineId(3)).unwrap();
    assert_eq!(read_ticks::<TICKS_PER_TURN>(stream).unwrap(), other);
    (failure, first)
}

#[test]
fn partial_report_preserves_a_known_desync() {
    let local = stale_report(4, 90);
    let other = stale_report(4, 91);
    let (failure, mut first) = interrupted_confirmation(&local, &other);
    assert_eq!(
        failure.to_string(),
        super::desync(MachineId(1), local[0], other[0]).to_string()
    );
    let mut slot = [0];
    first.read_exact(&mut slot).unwrap();
    assert_eq!(slot, [1]);
    assert_eq!(read_ticks::<2>(&mut first).unwrap(), [local[0], other[0]]);
}

#[test]
fn partial_report_after_agreement_returns_eof_without_confirmation() {
    let local = stale_report(4, 90);
    let (failure, mut first) = interrupted_confirmation(&local, &local);
    assert_eq!(failure.kind(), io::ErrorKind::UnexpectedEof);
    assert_eq!(first.read(&mut [0]).unwrap(), 0);
}

fn commands(turn: &Turn<Command>, machine: MachineId) -> Vec<Command> {
    turn.orders
        .iter()
        .filter(|o| o.key.machine == machine)
        .map(|o| o.command)
        .collect()
}

// Relay only the second exchange on one loopback connection. Both ends
// still perform their own framing, command validation and simulation.
fn relay(
    mut host: TcpStream,
    mut guest: TcpStream,
    canonical: &Turn<Command>,
    other: &Turn<Command>,
) {
    send_turn(&mut host, &receive_turn(&mut guest).unwrap()).unwrap();
    assert_eq!(receive_turn(&mut host).unwrap(), *canonical);
    send_turn(&mut guest, other).unwrap();
    let actual = read_ticks::<TICKS_PER_TURN>(&mut guest).unwrap();
    write_ticks(&mut host, &actual).unwrap();
    let mut slot = [0];
    host.read_exact(&mut slot).unwrap();
    assert_eq!(slot, [DIVERGENT.0]);
    let diagnosis = read_ticks::<2>(&mut host).unwrap();
    guest.write_all(&slot).unwrap();
    write_ticks(&mut guest, &diagnosis).unwrap();
}

#[test]
fn order_only_desync_preserves_every_checkpoint_then_retries_under_new_host() {
    let start = match_for(3);
    let mut source = OrderSource::new(MachineId(0), OrderNo(0)).unwrap();
    let unit = UnitId::new(1).unwrap();
    let first = Turn {
        number: TurnNo(0),
        orders: vec![
            source
                .issue(Command::Move {
                    unit,
                    to: Pos { x: 0, y: 14 },
                })
                .unwrap(),
        ],
    };
    // Both stale targets are absent, so even the end-of-turn checkpoint
    // and every intermediate world are identical. The live order that
    // follows must not take effect until the corrected retry.
    let stale = |id| Command::Stop {
        unit: UnitId::new(id).unwrap(),
    };
    let canonical = Turn {
        number: TurnNo(1),
        orders: vec![
            source.issue(stale(90)).unwrap(),
            source.issue(Command::Stop { unit }).unwrap(),
        ],
    };
    let mut altered = canonical.clone();
    altered.orders[0].command = stale(91);
    let mut offline = start.fork();
    let opening = offline.advance(first.clone()).unwrap();
    let before = offline.save();
    let mut divergent = offline.fork();
    let expected = offline.advance(canonical.clone()).unwrap();
    let other = divergent.advance(altered.clone()).unwrap();
    assert_eq!(offline.save(), divergent.save());
    for (a, b) in expected.iter().zip(other) {
        assert_eq!((a.number, a.world), (b.number, b.world));
        assert_ne!(a.orders, b.orders);
    }
    let error = super::desync(DIVERGENT, expected[0], other[0]).to_string();
    assert!(error.contains("desync at tick 6") && error.contains("slot 2"));

    let peers = network_at(&start, MachineId(1));
    let play = |mut peer: Peer| {
        let mut game = start.fork();
        game.capture_frames();
        let input = commands(&first, peer.machine);
        assert_eq!(peer.advance(&mut game, &input).unwrap(), opening);
        assert_eq!(game.save(), before);
        let bundle = peer.encode_recovery(&game).unwrap();
        let frames = |game: &Session| {
            (0..TICKS_PER_TURN)
                .map(|i| game.frame(i).snapshot())
                .collect::<Vec<_>>()
        };
        let displayed = frames(&game);
        let input = commands(&canonical, peer.machine);
        thread::scope(|scope| {
            if peer.machine == DIVERGENT {
                let (local, guest) = sockets();
                for socket in [&local, &guest] {
                    socket.set_read_timeout(Some(TIMEOUT)).unwrap();
                    socket.set_write_timeout(Some(TIMEOUT)).unwrap();
                }
                let host = std::mem::replace(socket(&mut peer), local);
                scope.spawn(|| relay(host, guest, &canonical, &altered));
            }
            let err = peer.advance(&mut game, &input).unwrap_err();
            assert_eq!(err.to_string(), error);
        });
        assert_eq!(game.save(), before);
        assert_eq!(frames(&game), displayed);
        assert_eq!(peer.last_turn(), Some(&first));
        assert_eq!(peer.encode_recovery(&game).unwrap(), bundle);
        Recovery::decode(game.world().land().clone(), &bundle).unwrap()
    };
    let mut states = thread::scope(|scope| {
        let handles: Vec<_> = peers
            .into_iter()
            .map(|peer| scope.spawn(move || play(peer)))
            .collect();
        handles
            .into_iter()
            .map(|h| h.join().unwrap())
            .collect::<Vec<_>>()
    });

    // The formerly divergent guest must be able to host using only its
    // own recovered history. No slot can skip the failed order sequence.
    let retry = |(mut peer, mut game): (Peer, Session)| {
        assert_eq!(game.save(), before);
        assert_eq!(peer.last_turn(), Some(&first));
        let input = commands(&canonical, peer.machine);
        assert_eq!(peer.advance(&mut game, &input).unwrap(), expected);
        assert_eq!(peer.last_turn(), Some(&canonical));
        assert_eq!(game.next_sequences(), &[OrderNo(3), OrderNo(0), OrderNo(0)]);
        assert_eq!(game.save(), offline.save());
    };
    let host = states.pop().unwrap();
    thread::scope(|scope| {
        let mut streams = Vec::new();
        for (i, state) in states.into_iter().enumerate() {
            let (server, client) = sockets();
            streams.push(server);
            scope.spawn(move || {
                retry(Peer::rejoin(client, MachineId(i as u8), DIVERGENT, state).unwrap())
            });
        }
        retry(Peer::recover_as(streams, DIVERGENT, host).unwrap());
    });
}
