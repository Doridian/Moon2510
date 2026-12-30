//! Concurrent admission for fresh games, shared saves and recovery.
//! In recovery a complete, compatible checkpoint offer is required before
//! reserving a slot. Final agreement still involves every participant.
use super::recovery::{self, Negotiation, Offer, Recovery};
use super::{
    Guests, HELLO_BYTES, Links, Peer, READY, TIMEOUT, configure, header, hello, invalid,
    parse_header, state_checksum,
};
use crate::objective::Objective;
use crate::session::Session;
use crate::turns::MachineId;
use std::io::{self, Read, Write};
use std::net::TcpStream;
use std::time::Instant;

enum Opening<'a> {
    Fresh(&'a Session, u64),
    Recover(Box<Negotiation>),
}

/// Refusing a connection cannot displace a guest or advance the match.
/// A new game starts with start(). Recovery uses resume().
pub struct Lobby<'a> {
    host: MachineId,
    opening: Opening<'a>,
    count: u8,
    bots: Vec<MachineId>,
    guests: Guests,
    pending: Vec<Pending>,
}

impl<'a> Lobby<'a> {
    pub fn new(host: MachineId, session: &'a Session) -> io::Result<Self> {
        let count = session.next_sequences().len();
        if usize::from(host.0) >= count {
            return Err(invalid("invalid host slot"));
        }
        if count < 2 {
            return Err(invalid("expected one connection per guest"));
        }
        Ok(Self {
            host,
            opening: Opening::Fresh(session, state_checksum(session)),
            count: count as u8,
            bots: Vec::new(),
            guests: Guests::new(),
            pending: Vec::new(),
        })
    }

    pub fn recovery(host: MachineId, recovery: Recovery) -> io::Result<Lobby<'static>> {
        let offers = Negotiation::new(host, recovery)?;
        let count = offers.count();
        Ok(Lobby {
            host,
            count,
            opening: Opening::Recover(Box::new(offers)),
            bots: Vec::new(),
            guests: Guests::new(),
            pending: Vec::new(),
        })
    }

    /// Reserve skirmish slots for the host to control before admission.
    /// Keep the full machine count and at least one remote participant.
    pub fn with_bots(mut self, slots: &[MachineId]) -> io::Result<Self> {
        if !self.guests.is_empty() || !self.pending.is_empty() || !self.bots.is_empty() {
            return Err(invalid("bot slots require an empty lobby"));
        }
        if slots.is_empty() {
            return Ok(self);
        }
        for &slot in slots {
            if slot == self.host || slot.0 >= self.count {
                return Err(invalid(format!("invalid bot slot {}", slot.0)));
            }
            if self.bots.contains(&slot) {
                return Err(invalid(format!("duplicate bot slot {}", slot.0)));
            }
            self.bots.push(slot);
        }
        if let Opening::Fresh(game, _) = self.opening
            && game.objective() != Objective::None
        {
            return Err(invalid("bot slots require a skirmish"));
        }
        if self.bots.len() + 1 == usize::from(self.count) {
            return Err(invalid("bot slots must leave at least one network guest"));
        }
        self.bots.sort_unstable();
        if let Opening::Recover(offers) = &mut self.opening {
            offers.reserve_bots(&self.bots)?;
        }
        Ok(self)
    }

    pub fn open_slots(&self) -> impl Iterator<Item = MachineId> + '_ {
        (0..self.count).map(MachineId).filter(|id| {
            *id != self.host && !self.bots.contains(id) && !self.guests.contains_key(id)
        })
    }

    pub fn admit(&mut self, mut stream: TcpStream) -> io::Result<MachineId> {
        let Opening::Fresh(session, _) = self.opening else {
            return Err(invalid("use enqueue and poll for recovery"));
        };
        let slot = hello(&mut stream, self.host, self.host, session)?;
        check_guest(&self.bots, slot, &mut stream)?;
        self.insert(slot, stream)
    }

    fn insert(&mut self, slot: MachineId, mut stream: TcpStream) -> io::Result<MachineId> {
        if self.guests.contains_key(&slot) {
            let _ = stream.write_all(&[super::SLOT_TAKEN]);
            return Err(invalid(format!("duplicate guest slot {}", slot.0)));
        }
        self.guests.insert(slot, stream);
        Ok(slot)
    }

    /// Begin a nonblocking handshake. Unverified sockets never reserve a slot.
    /// Limit incomplete requests independently of the 15 playable guest slots.
    pub fn enqueue(&mut self, stream: TcpStream, now: Instant) -> io::Result<()> {
        if self.pending.len() >= 32 {
            return Err(invalid("too many incomplete connections"));
        }
        configure(&stream)?;
        stream.set_nonblocking(true)?;
        self.pending.push(Pending {
            stream,
            began: now,
            sent: 0,
            received: 0,
            input: [0; HELLO_BYTES],
            offer: [0; recovery::OFFER],
            offered: 0,
        });
        Ok(())
    }

    /// Progress each incomplete guest once in arrival order. The transport
    /// deadline is absolute, so a partial header cannot renew it forever.
    pub fn poll(&mut self, now: Instant) -> Vec<io::Result<MachineId>> {
        let mut results = Vec::new();
        let (magic, value) = match &self.opening {
            Opening::Fresh(_, state) => (*b"M25P", *state),
            Opening::Recover(offers) => (recovery::MAGIC, offers.attempt()),
        };
        let greeting = header(self.host, self.host, self.count, magic, value);
        let mut i = 0;
        while i < self.pending.len() {
            let pending = &mut self.pending[i];
            let result = pending.exchange(&greeting, now).and_then(|ready| {
                if !ready {
                    return Ok(None);
                }
                let (slot, other) =
                    parse_header(&pending.input, self.host, self.host, self.count, magic)?;
                check_guest(&self.bots, slot, &mut pending.stream)?;
                match &mut self.opening {
                    Opening::Fresh(_, state) => {
                        if other != *state {
                            return Err(invalid("different starting state or map"));
                        }
                        pending.stream.set_nonblocking(false)?;
                    }
                    Opening::Recover(offers) => {
                        if !pending.read_offer()? {
                            return Ok(None);
                        }
                        pending.stream.set_nonblocking(false)?;
                        offers.accept(slot, other, pending.offer)?;
                    }
                }
                Ok(Some(slot))
            });
            match result {
                Ok(None) => i += 1,
                Ok(Some(slot)) => {
                    let guest = self.pending.remove(i);
                    results.push(self.insert(slot, guest.stream));
                }
                Err(e) => {
                    self.pending.remove(i);
                    results.push(Err(e));
                }
            }
        }
        results
    }

    /// Guests send nothing further until receiving READY or the complete offer list.
    /// Release closed connections without consuming bytes or blocking on
    /// a healthy guest. This is never used once the game starts.
    pub fn remove_disconnected(&mut self) -> Vec<MachineId> {
        let mut lost = Vec::new();
        self.guests.retain(|slot, stream| {
            if waiting(stream).is_ok() {
                true
            } else {
                if let Opening::Recover(offers) = &mut self.opening {
                    offers.remove(*slot);
                }
                lost.push(*slot);
                false
            }
        });
        lost
    }

    /// Let a client register cancellation handles before the blocking
    /// final confirmation. No pending or rejected sockets are included.
    pub fn watch_guests(
        &self,
        mut watch: impl FnMut(&TcpStream) -> io::Result<()>,
    ) -> io::Result<()> {
        self.guests.values().try_for_each(&mut watch)
    }

    pub fn resume(self) -> io::Result<(Peer, Session)> {
        let Opening::Recover(offers) = self.opening else {
            return Err(invalid("expected recovery lobby"));
        };
        let (mut peer, session) = offers.finish(self.guests)?;
        peer.bots = self.bots;
        Ok((peer, session))
    }

    pub fn start(mut self) -> io::Result<Peer> {
        let Opening::Fresh(session, _) = self.opening else {
            return Err(invalid("expected fresh lobby"));
        };
        if self.open_slots().next().is_some() {
            return Err(invalid("expected one connection per guest"));
        }
        for stream in self.guests.values_mut() {
            stream.write_all(&[READY])?;
        }
        let mut peer = Peer::new(Links::Host(self.guests), self.host, session);
        peer.bots = self.bots;
        Ok(peer)
    }
}

fn check_guest(bots: &[MachineId], slot: MachineId, stream: &mut TcpStream) -> io::Result<()> {
    if bots.contains(&slot) {
        let _ = stream.write_all(&[super::SLOT_TAKEN]);
        return Err(invalid(format!("slot {} is reserved for a bot", slot.0)));
    }
    Ok(())
}

fn waiting(stream: &TcpStream) -> io::Result<()> {
    stream.set_nonblocking(true)?;
    let result = stream.peek(&mut [0]);
    stream.set_nonblocking(false)?;
    match result {
        Err(e) if e.kind() == io::ErrorKind::WouldBlock => Ok(()),
        Err(e) => Err(e),
        Ok(0) => Err(io::ErrorKind::UnexpectedEof.into()),
        Ok(_) => Err(invalid("input before all guests were ready")),
    }
}

struct Pending {
    stream: TcpStream,
    began: Instant,
    sent: usize,
    received: usize,
    input: [u8; HELLO_BYTES],
    offer: Offer,
    offered: usize,
}

impl Pending {
    fn read_offer(&mut self) -> io::Result<bool> {
        match self.stream.read(&mut self.offer[self.offered..]) {
            Ok(0) => return Err(io::ErrorKind::UnexpectedEof.into()),
            Ok(n) => self.offered += n,
            Err(e) if retry(&e) => return Ok(false),
            Err(e) => return Err(e),
        }
        Ok(self.offered == self.offer.len())
    }

    fn exchange(&mut self, output: &[u8; HELLO_BYTES], now: Instant) -> io::Result<bool> {
        if now.saturating_duration_since(self.began) >= TIMEOUT {
            return Err(io::ErrorKind::TimedOut.into());
        }
        if self.sent < HELLO_BYTES {
            match self.stream.write(&output[self.sent..]) {
                Ok(0) => return Err(io::ErrorKind::WriteZero.into()),
                Ok(n) => self.sent += n,
                Err(e) if retry(&e) => return Ok(false),
                Err(e) => return Err(e),
            }
            if self.sent < HELLO_BYTES {
                return Ok(false);
            }
        }
        if self.received == HELLO_BYTES {
            return Ok(true);
        }
        match self.stream.read(&mut self.input[self.received..]) {
            Ok(0) => return Err(io::ErrorKind::UnexpectedEof.into()),
            Ok(n) => self.received += n,
            Err(e) if retry(&e) => return Ok(false),
            Err(e) => return Err(e),
        }
        Ok(self.received == HELLO_BYTES)
    }
}

fn retry(e: &io::Error) -> bool {
    matches!(
        e.kind(),
        io::ErrorKind::WouldBlock | io::ErrorKind::Interrupted
    )
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::peer::tests::{match_for, sockets};
    use std::time::Duration;

    #[test]
    fn bots_require_distinct_skirmish_slots_and_a_remote_guest() {
        let game = match_for(4);
        let host = MachineId(2);
        let bot = MachineId(0);
        let guest = MachineId(1);
        let last = MachineId(3);
        let lobbies = || {
            [
                Lobby::new(host, &game).unwrap(),
                Lobby::recovery(host, Recovery::new(&game)).unwrap(),
            ]
        };
        for slots in [
            &[host][..],
            &[MachineId(4)],
            &[bot, bot],
            &[bot, guest, last],
        ] {
            for lobby in lobbies() {
                assert!(lobby.with_bots(slots).is_err());
            }
        }
        for lobby in lobbies() {
            let lobby = lobby.with_bots(&[last, bot]).unwrap();
            assert!(lobby.open_slots().eq([guest]));
            assert!(lobby.with_bots(&[]).is_err());
        }
        let tutorial = match_for(2).with_ed_tutorial(&[1, 2]).unwrap();
        let lobby = Lobby::new(bot, &tutorial).unwrap().with_bots(&[]).unwrap();
        let error = lobby.with_bots(&[guest]).err().unwrap();
        assert!(error.to_string().contains("skirmish"));
    }

    #[test]
    #[expect(clippy::disallowed_methods, reason = "Inject a fixed transport clock")]
    fn reserve_bots_before_any_pending_or_admitted_guest() {
        let game = match_for(4);
        let host = MachineId(1);
        let bot = MachineId(2);
        let mut lobby = Lobby::new(host, &game).unwrap();
        let (server, _client) = sockets();
        lobby.enqueue(server, Instant::now()).unwrap();
        assert!(lobby.with_bots(&[bot]).is_err());

        let mut lobby = Lobby::new(host, &game).unwrap();
        let (server, mut client) = sockets();
        let greeting = header(MachineId(0), host, 4, *b"M25P", state_checksum(&game));
        client.write_all(&greeting).unwrap();
        lobby.admit(server).unwrap();
        assert!(lobby.with_bots(&[bot]).is_err());
    }

    #[test]
    fn blocking_admission_rejects_a_bot_and_starts_with_the_real_guest() {
        let game = match_for(3);
        let host = MachineId(1);
        let bot = MachineId(2);
        let guest = MachineId(0);
        let mut lobby = Lobby::new(host, &game).unwrap().with_bots(&[bot]).unwrap();
        let greeting = |slot| header(slot, host, 3, *b"M25P", state_checksum(&game));
        let (server, mut client) = sockets();
        client.set_read_timeout(Some(TIMEOUT)).unwrap();
        client.write_all(&greeting(bot)).unwrap();
        assert!(lobby.admit(server).is_err());
        let mut response = [0; HELLO_BYTES + 1];
        client.read_exact(&mut response).unwrap();
        assert_eq!(response[HELLO_BYTES], crate::peer::SLOT_TAKEN);
        assert!(lobby.open_slots().eq([guest]));

        let (server, mut client) = sockets();
        client.write_all(&greeting(guest)).unwrap();
        assert_eq!(lobby.admit(server).unwrap(), guest);
        assert_eq!(lobby.start().unwrap().bots, [bot]);
    }

    fn admission(lobby: &mut Lobby<'_>, now: Instant) -> io::Result<MachineId> {
        for _ in 0..2000 {
            if let Some(result) = lobby.poll(now).pop() {
                return result;
            }
            std::thread::sleep(Duration::from_millis(1));
        }
        Err(io::ErrorKind::TimedOut.into())
    }

    #[test]
    #[expect(clippy::disallowed_methods, reason = "Inject a fixed transport clock")]
    fn polling_rejects_bot_headers_before_waiting_for_an_offer() {
        let game = match_for(3);
        let host = MachineId(1);
        let bot = MachineId(2);
        let guest = MachineId(0);
        let now = Instant::now();
        for (lobby, magic) in [
            (Lobby::new(host, &game).unwrap(), *b"M25P"),
            (
                Lobby::recovery(host, Recovery::new(&game)).unwrap(),
                recovery::MAGIC,
            ),
        ] {
            let mut lobby = lobby.with_bots(&[bot]).unwrap();
            let (server, mut client) = sockets();
            lobby.enqueue(server, now).unwrap();
            client
                .write_all(&header(bot, host, 3, magic, state_checksum(&game)))
                .unwrap();
            let error = admission(&mut lobby, now).unwrap_err();
            assert!(error.to_string().contains("bot"));
            assert!(lobby.pending.is_empty());
            assert!(lobby.guests.is_empty());
            assert!(lobby.open_slots().eq([guest]));
            if magic == recovery::MAGIC {
                let (server, client) = sockets();
                lobby.enqueue(server, now).unwrap();
                let recovery = Recovery::new(&game);
                let remote =
                    std::thread::spawn(move || Peer::rejoin(client, guest, host, recovery));
                assert_eq!(admission(&mut lobby, now).unwrap(), guest);
                let (peer, restored) = lobby.resume().unwrap();
                let (other, replica) = remote.join().unwrap().unwrap();
                assert_eq!(peer.bots, [bot]);
                assert!(other.bots.is_empty());
                assert_eq!(restored.save(), replica.save());
            }
        }
    }

    #[test]
    #[expect(
        clippy::disallowed_methods,
        reason = "Inject a fixed transport clock and advance it without waiting"
    )]
    fn partial_hello_cannot_extend_its_deadline_or_reserve_a_slot() {
        let game = match_for(2);
        let host = MachineId(0);
        let guest = MachineId(1);
        let mut lobby = Lobby::new(host, &game).unwrap();
        let now = Instant::now();
        let (server, mut client) = sockets();
        lobby.enqueue(server, now).unwrap();
        let hello = header(guest, host, 2, *b"M25P", state_checksum(&game));
        client.write_all(&hello[..7]).unwrap();
        let almost = now + TIMEOUT - Duration::from_millis(1);
        assert!(lobby.poll(almost).is_empty());
        assert!(lobby.open_slots().eq([guest]));
        client.write_all(&hello[7..]).unwrap();
        let mut result = lobby.poll(now + TIMEOUT);
        assert_eq!(result.len(), 1);
        assert_eq!(
            result.pop().unwrap().unwrap_err().kind(),
            io::ErrorKind::TimedOut
        );
        assert!(lobby.open_slots().eq([guest]));
        assert!(lobby.pending.is_empty());
    }

    #[test]
    #[expect(
        clippy::disallowed_methods,
        reason = "A fixed clock isolates partial reads from wall time"
    )]
    fn fragmented_greeting_restores_blocking_transport_before_start() {
        let game = match_for(2);
        let host = MachineId(1);
        let guest = MachineId(0);
        let mut lobby = Lobby::new(host, &game).unwrap();
        let now = Instant::now();
        let (server, mut client) = sockets();
        client.set_nodelay(true).unwrap();
        client.set_read_timeout(Some(TIMEOUT)).unwrap();
        lobby.enqueue(server, now).unwrap();
        assert!(lobby.poll(now).is_empty());
        let mut greeting = [0; HELLO_BYTES];
        client.read_exact(&mut greeting).unwrap();
        assert_eq!(
            greeting,
            header(host, host, 2, *b"M25P", state_checksum(&game))
        );
        greeting[6] = guest.0;
        for (i, byte) in greeting.into_iter().enumerate() {
            client.write_all(&[byte]).unwrap();
            let mut received = false;
            for _ in 0..2000 {
                let result = lobby.poll(now);
                if i + 1 == HELLO_BYTES && !result.is_empty() {
                    assert_eq!(result.into_iter().next().unwrap().unwrap(), guest);
                    received = true;
                    break;
                }
                assert!(result.is_empty());
                if lobby.pending[0].received > i {
                    received = true;
                    break;
                }
                std::thread::sleep(Duration::from_millis(1));
            }
            assert!(received, "byte {i} was never consumed");
        }
        assert!(lobby.remove_disconnected().is_empty());
        let _peer = lobby.start().unwrap();
        let mut ack = [0];
        client.read_exact(&mut ack).unwrap();
        assert_eq!(ack, [READY]);
    }
}
