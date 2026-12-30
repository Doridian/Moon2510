//! Admission for fresh sessions and shared saves. Recovery additionally
//! negotiates a common checkpoint and keeps its own all-slot handshake.
use super::{Guests, Links, Peer, READY, hello, invalid};
use crate::session::Session;
use crate::turns::MachineId;
use std::io::{self, Write};
use std::net::TcpStream;

/// Each guest checks the very same opening session. Until start(), a
/// refused connection cannot displace another guest or advance the match.
pub struct Lobby<'a> {
    host: MachineId,
    session: &'a Session,
    guests: Guests,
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
        })
    }

    pub fn open_slots(&self) -> impl Iterator<Item = MachineId> + '_ {
        (0..self.session.next_sequences().len() as u8)
            .map(MachineId)
            .filter(|id| *id != self.host && !self.guests.contains_key(id))
    }

    pub fn admit(&mut self, mut stream: TcpStream) -> io::Result<MachineId> {
        let slot = hello(&mut stream, self.host, self.host, self.session)?;
        if self.guests.contains_key(&slot) {
            let _ = stream.write_all(&[super::SLOT_TAKEN]);
            return Err(invalid(format!("duplicate guest slot {}", slot.0)));
        }
        self.guests.insert(slot, stream);
        Ok(slot)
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
