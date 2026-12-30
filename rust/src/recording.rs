//! A window may close while a peer still owes a proposal. Keep the file
//! accessible to both threads, locking only around complete replay writes.
use moon2510::replay::Recorder;
use moon2510::session::{Session, TICKS_PER_TURN, Tick};
use moon2510::turns::Turn;
use moon2510::world::Command;
use std::fs::File;
use std::io::{self, BufWriter};
use std::sync::{Arc, Mutex};

type Writer = Recorder<BufWriter<File>>;
type State = io::Result<Option<Writer>>;

#[derive(Clone)]
pub(crate) struct Recording(Arc<Mutex<State>>);

impl Recording {
    pub fn start(file: BufWriter<File>, game: &Session) -> io::Result<Self> {
        let writer = Recorder::start(file, game)?;
        Ok(Self(Arc::new(Mutex::new(Ok(Some(writer))))))
    }

    fn update(&self, write: impl FnOnce(&mut Option<Writer>) -> io::Result<()>) -> io::Result<()> {
        let mut state = self
            .0
            .lock()
            .map_err(|_| io::Error::other("recording worker stopped"))?;
        let result = match &mut *state {
            Ok(writer) => write(writer),
            Err(e) => return Err(io::Error::new(e.kind(), e.to_string())),
        };
        // Closing may race a failed worker write. Surface that error to
        // either caller and never try to terminate a torn frame.
        if let Err(e) = &result {
            *state = Err(io::Error::new(e.kind(), e.to_string()));
        }
        result
    }

    pub fn record(&self, turn: &Turn<Command>, ticks: &[Tick; TICKS_PER_TURN]) -> io::Result<()> {
        // A detached worker may confirm another turn after the window closed.
        self.update(|slot| {
            slot.as_mut()
                .map_or(Ok(()), |writer| writer.record(turn, ticks))
        })
    }

    pub fn finish(self) -> io::Result<()> {
        self.update(|slot| {
            slot.take()
                .map_or(Ok(()), |writer| writer.finish().map(drop))
        })
    }
}
