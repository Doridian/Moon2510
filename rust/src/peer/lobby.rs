//! Admission for fresh sessions and shared saves. Recovery additionally
//! negotiates a common checkpoint and keeps its own all-slot handshake.
use super::{
    Guests, HELLO_BYTES, Links, Peer, READY, TIMEOUT, configure, header, hello, invalid,
    parse_header, state_checksum,
};
use crate::session::Session;
use crate::turns::MachineId;
use std::io::{self, Read, Write};
use std::net::TcpStream;
use std::time::Instant;

/// Each guest checks the very same opening session. Until start(), a
/// refused connection cannot displace another guest or advance the match.
pub struct Lobby<'a> {
    host: MachineId,
    session: &'a Session,
    guests: Guests,
    pending: Vec<Pending>,
    checksum: u64,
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
            session,
            guests: Guests::new(),
            pending: Vec::new(),
            checksum: state_checksum(session),
        })
    }

    pub fn open_slots(&self) -> impl Iterator<Item = MachineId> + '_ {
        (0..self.session.next_sequences().len() as u8)
            .map(MachineId)
            .filter(|id| *id != self.host && !self.guests.contains_key(id))
    }

    pub fn admit(&mut self, mut stream: TcpStream) -> io::Result<MachineId> {
        let slot = hello(&mut stream, self.host, self.host, self.session)?;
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
        });
        Ok(())
    }

    /// Progress each incomplete guest once in arrival order. The transport
    /// deadline is absolute, so a partial header cannot renew it forever.
    pub fn poll(&mut self, now: Instant) -> Vec<io::Result<MachineId>> {
        let mut results = Vec::new();
        let count = self.session.next_sequences().len() as u8;
        let greeting = header(self.host, self.host, count, *b"M25P", self.checksum);
        let mut i = 0;
        while i < self.pending.len() {
            let done = self.pending[i].exchange(&greeting, now);
            if matches!(done, Ok(false)) {
                i += 1;
                continue;
            }
            let guest = self.pending.remove(i);
            results.push(done.and_then(|_| {
                let (slot, other) =
                    parse_header(&guest.input, self.host, self.host, count, *b"M25P")?;
                if other != self.checksum {
                    return Err(invalid("different starting state or map"));
                }
                guest.stream.set_nonblocking(false)?;
                self.insert(slot, guest.stream)
            }));
        }
        results
    }

    /// While waiting for READY a guest sends nothing after the hello.
    /// Release closed connections without consuming bytes or blocking on
    /// a healthy guest. This is never used once the game starts.
    pub fn remove_disconnected(&mut self) -> Vec<MachineId> {
        let mut lost = Vec::new();
        self.guests.retain(|slot, stream| {
            if waiting(stream).is_ok() {
                true
            } else {
                lost.push(*slot);
                false
            }
        });
        lost
    }

    pub fn start(mut self) -> io::Result<Peer> {
        if self.open_slots().next().is_some() {
            return Err(invalid("expected one connection per guest"));
        }
        for stream in self.guests.values_mut() {
            stream.write_all(&[READY])?;
        }
        Ok(Peer::new(Links::Host(self.guests), self.host, self.session))
    }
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
}

impl Pending {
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
