//! Connection progress is outside the simulation. The UI owns the monitor.
//! Dropping it cancels pending host admission without consuming a turn.
use std::io;
use std::net::{Shutdown, TcpStream};
use std::sync::{Mutex, Weak};

#[derive(Clone, Default, PartialEq)]
pub(crate) struct NetworkStatus {
    pub address: String,
    pub hosting: bool,
    pub local: u8,
    pub host: u8,
    pub teams: Vec<Option<u8>>,
    // Hosts know their assignments, and guests can pin them with Fetch.
    // A manual join has no information about the other remote seats.
    pub bots: Option<u16>,
    pub tick: u64,
    pub open: Option<Vec<u8>>,
    pub message: String,
}

#[derive(Default)]
pub(crate) struct Monitor {
    pub status: NetworkStatus,
    sockets: Vec<TcpStream>,
}

impl Drop for Monitor {
    fn drop(&mut self) {
        for stream in &self.sockets {
            let _ = stream.shutdown(Shutdown::Both);
        }
    }
}

#[derive(Default)]
pub(crate) struct Progress(pub Option<Weak<Mutex<Monitor>>>);

impl Progress {
    fn visit(&self, f: impl FnOnce(&mut Monitor) -> io::Result<()>) -> io::Result<()> {
        if let Some(owner) = &self.0 {
            let monitor = owner.upgrade().ok_or(io::ErrorKind::Interrupted)?;
            let mut state = monitor
                .lock()
                .map_err(|_| io::Error::other("lobby closed"))?;
            f(&mut state)?;
        }
        Ok(())
    }
    pub(crate) fn update(&self, f: impl FnOnce(&mut NetworkStatus)) -> io::Result<()> {
        self.visit(|monitor| {
            f(&mut monitor.status);
            Ok(())
        })
    }
    pub(crate) fn check(&self) -> io::Result<()> {
        if self
            .0
            .as_ref()
            .is_some_and(|owner| owner.strong_count() == 0)
        {
            return Err(io::ErrorKind::Interrupted.into());
        }
        Ok(())
    }
    pub(crate) fn watch(&self, stream: &TcpStream) -> io::Result<()> {
        self.visit(|monitor| {
            monitor.sockets.push(stream.try_clone()?);
            Ok(())
        })
    }
    pub(crate) fn handoff(&self) -> io::Result<()> {
        self.visit(|monitor| {
            monitor.sockets.clear();
            Ok(())
        })
    }
}
