//! Recovery admission must leave earlier guests waiting at their own
//! checkpoints until every slot agrees on a single turn.
use super::tests::{match_for, sockets};
use super::*;
use crate::world::{Pos, UnitId};
use std::thread;
use std::time::Instant;

const OWNER: MachineId = MachineId(1);
const FIRST: MachineId = MachineId(2);
const LAST: MachineId = MachineId(0);

#[expect(
    clippy::disallowed_methods,
    reason = "Use a fixed transport clock for each test, including the timeout boundary"
)]
fn epoch() -> Instant {
    Instant::now()
}

fn opening() -> Recovery {
    Recovery::new(&match_for(3))
}

// A valid M25Q offer at turn zero without a prior checkpoint. Keep the
// two challenges independent so a stale offer can be injected deliberately.
fn request(challenge: u64, echo: u64) -> Vec<u8> {
    let mut bytes = header(LAST, OWNER, 3, *b"M25Q", challenge).to_vec();
    bytes.extend(echo.to_le_bytes());
    bytes.extend(0u32.to_le_bytes());
    bytes.extend(state_checksum(&match_for(3)).to_le_bytes());
    bytes.extend([0; 1 + 8 + 8]);
    bytes
}

fn admission(lobby: &mut Lobby<'_>, now: Instant) -> io::Result<MachineId> {
    for _ in 0..2000 {
        let mut results = lobby.poll(now);
        if let Some(result) = results.pop() {
            assert!(results.is_empty());
            return result;
        }
        thread::sleep(Duration::from_millis(1));
    }
    panic!("no admission result from loopback guest")
}

#[test]
fn incomplete_offer_does_not_reserve_a_slot_or_extend_the_deadline() {
    let mut lobby = Lobby::recovery(OWNER, opening()).unwrap();
    let now = epoch();
    let (server, mut client) = sockets();
    lobby.enqueue(server, now).unwrap();
    let mut bytes = request(11, 11);
    let last = bytes.pop().unwrap();
    client.write_all(&bytes).unwrap();
    let almost = now + TIMEOUT - Duration::from_millis(1);
    assert!(lobby.poll(almost).is_empty());
    assert!(lobby.poll(almost).is_empty());
    assert!(lobby.open_slots().eq([LAST, FIRST]));

    // Another connection can finish for the very same slot before expiry.
    let (server, mut replacement) = sockets();
    lobby.enqueue(server, almost).unwrap();
    replacement.write_all(&request(12, 12)).unwrap();
    assert_eq!(admission(&mut lobby, almost).unwrap(), LAST);
    client.write_all(&[last]).unwrap();
    let expired = lobby.poll(now + TIMEOUT);
    assert_eq!(expired.len(), 1);
    assert_eq!(
        expired[0].as_ref().unwrap_err().kind(),
        io::ErrorKind::TimedOut
    );
    assert!(lobby.open_slots().eq([FIRST]));
    assert!(lobby.remove_disconnected().is_empty());

    replacement.shutdown(Shutdown::Write).unwrap();
    for _ in 0..2000 {
        let lost = lobby.remove_disconnected();
        if !lost.is_empty() {
            assert_eq!(lost, [LAST]);
            assert!(lobby.open_slots().eq([LAST, FIRST]));
            // Dropping the stream must also release its negotiation entry.
            let (server, mut returning) = sockets();
            let later = now + TIMEOUT;
            lobby.enqueue(server, later).unwrap();
            returning.write_all(&request(13, 13)).unwrap();
            assert_eq!(admission(&mut lobby, later).unwrap(), LAST);
            assert!(lobby.open_slots().eq([FIRST]));
            assert!(lobby.resume().is_err());
            return;
        }
        thread::sleep(Duration::from_millis(1));
    }
    panic!("disconnected recovery guest kept its slot")
}

// Construct the same one-turn history that a partial final confirmation
// leaves on an advanced guest. Only the matching base is known to the host.
fn ahead(y: u16) -> Recovery {
    let base = match_for(3);
    let mut source = OrderSource::new(FIRST, base.next_sequences()[2]).unwrap();
    let order = source
        .issue(Command::Move {
            unit: UnitId::new(3).unwrap(),
            to: Pos { x: 2, y },
        })
        .unwrap();
    let turn = Turn {
        number: base.next_turn(),
        orders: vec![order],
    };
    let mut latest = base.fork();
    latest.advance(turn.clone()).unwrap();
    let mut peer = Peer::new(Links::Host(Guests::new()), FIRST, &latest);
    peer.last = Some((base, turn));
    peer.recovery(&latest).unwrap()
}

fn connect(
    lobby: &mut Lobby<'_>,
    now: Instant,
    slot: MachineId,
    recovery: Recovery,
) -> thread::JoinHandle<io::Result<(Peer, Session)>> {
    let (server, client) = sockets();
    lobby.enqueue(server, now).unwrap();
    thread::spawn(move || Peer::rejoin(client, slot, OWNER, recovery))
}

fn rejected(result: io::Result<(Peer, Session)>, reason: &str) {
    let Err(error) = result else {
        panic!("guest admitted despite {reason}");
    };
    assert_eq!(error.kind(), io::ErrorKind::InvalidData);
    assert_eq!(error.to_string(), reason);
}

fn refuse(lobby: &mut Lobby<'_>, now: Instant, slot: MachineId, recovery: Recovery, reason: &str) {
    let guest = connect(lobby, now, slot, recovery);
    let host = admission(lobby, now).unwrap_err();
    assert_eq!(host.kind(), io::ErrorKind::InvalidData);
    assert_eq!(host.to_string(), reason);
    rejected(guest.join().unwrap(), reason);
    assert!(lobby.remove_disconnected().is_empty());
}

#[test]
fn reserved_recovery_slots_explain_the_refusal_and_allow_a_corrected_retry() {
    let mut lobby = Lobby::recovery(OWNER, opening())
        .unwrap()
        .with_bots(&[LAST])
        .unwrap();
    let now = epoch();
    // A host ID is invalid locally, before the guest sends a hello.
    let (_server, guest) = sockets();
    rejected(
        Peer::rejoin(guest, OWNER, OWNER, opening()),
        "invalid recovery guest or host slot",
    );

    // Even an unavailable slot needs the whole offer drained. Closing
    // with unread input can turn the reason into a connection reset.
    let (server, mut client) = sockets();
    lobby.enqueue(server, now).unwrap();
    let mut bytes = request(20, 20);
    let last = bytes.pop().unwrap();
    client.write_all(&bytes).unwrap();
    assert!(lobby.poll(now).is_empty());
    assert!(lobby.poll(now).is_empty());
    assert!(lobby.open_slots().eq([FIRST]));
    client.write_all(&[last]).unwrap();
    let reason = "slot 0 is reserved for a bot";
    assert_eq!(admission(&mut lobby, now).unwrap_err().to_string(), reason);
    refuse(&mut lobby, now, LAST, ahead(8), reason);
    assert!(lobby.open_slots().eq([FIRST]));

    // Retry the same advanced bundle in the open seat. The host and
    // guest roll back together, then only the host supplies bot inputs.
    let guest = connect(&mut lobby, now, FIRST, ahead(8));
    assert_eq!(admission(&mut lobby, now).unwrap(), FIRST);
    assert!(lobby.open_slots().next().is_none());
    let host = lobby.resume().unwrap();
    let play = |(mut peer, mut game): (Peer, Session)| {
        assert_eq!(game.save(), match_for(3).save());
        let ticks = peer.advance(&mut game, &[]).unwrap();
        let turn = peer.last_turn().unwrap();
        assert!(!turn.orders.is_empty());
        assert!(turn.orders.iter().all(|order| order.key.machine == LAST));
        let bundle = peer.encode_recovery(&game).unwrap();
        let replayed = Recovery::decode(game.world().land().clone(), &bundle).unwrap();
        assert_eq!(replayed.latest().save(), game.save());
        (ticks, bundle)
    };
    let replay = thread::spawn(move || play(guest.join().unwrap().unwrap()));
    assert_eq!(play(host), replay.join().unwrap());
}

#[test]
fn rejected_offers_preserve_the_first_guest_and_everyone_replays_the_common_turn() {
    let mut lobby = Lobby::recovery(OWNER, opening()).unwrap();
    let now = epoch();
    let first = connect(&mut lobby, now, FIRST, ahead(8));
    assert_eq!(admission(&mut lobby, now).unwrap(), FIRST);
    assert!(lobby.open_slots().eq([LAST]));

    let mut malformed = request(18, 18);
    *malformed.last_mut().unwrap() = 1; // Turn proof without a prior checkpoint.
    for bytes in [request(17, 16), malformed] {
        let (server, mut client) = sockets();
        lobby.enqueue(server, now).unwrap();
        client.write_all(&bytes).unwrap();
        assert_eq!(
            admission(&mut lobby, now).unwrap_err().kind(),
            io::ErrorKind::InvalidData
        );
        assert!(lobby.open_slots().eq([LAST]));
    }

    // Both tips share the host's base. The conflicting one must fail
    // admission against the first guest, before the host calls resume.
    for (slot, recovery, reason) in [
        (
            LAST,
            ahead(9),
            "conflicting recovery checkpoints or commands",
        ),
        (FIRST, ahead(8), "duplicate recovery slot 2"),
        (
            LAST,
            Recovery::new(ahead(8).latest()),
            "no shared checkpoint within one turn",
        ),
    ] {
        refuse(&mut lobby, now, slot, recovery, reason);
        assert!(lobby.open_slots().eq([LAST]));
    }

    let last = connect(&mut lobby, now, LAST, opening());
    assert_eq!(admission(&mut lobby, now).unwrap(), LAST);
    assert!(lobby.open_slots().next().is_none());
    let host = lobby.resume().unwrap();
    let play = |(mut peer, mut game): (Peer, Session)| {
        assert_eq!(game.save(), match_for(3).save());
        assert_eq!(peer.last_turn(), None);
        let unit = UnitId::new(u32::from(peer.machine.0) + 1).unwrap();
        let to = Pos {
            x: u16::from(peer.machine.0),
            y: 7,
        };
        let ticks = peer
            .advance(&mut game, &[Command::Move { unit, to }])
            .unwrap();
        assert_eq!(game.world().unit(unit).unwrap().pos(), to);
        let turn = peer.last_turn().unwrap().clone();
        assert_eq!(turn.orders.len(), 3);
        (turn, ticks, game.save())
    };
    let guests =
        [first, last].map(|guest| thread::spawn(move || play(guest.join().unwrap().unwrap())));
    let expected = play(host);
    for guest in guests {
        assert_eq!(guest.join().unwrap(), expected);
    }
}
