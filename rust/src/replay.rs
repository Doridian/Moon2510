//! Record the initial checkpoint and the exact committed commands. A replay
//! verifies both components of each tick before accepting the next turn.
use crate::land::Land;
use crate::session::{Session, TICKS_PER_TURN, Tick, invalid};
use crate::turns::Turn;
use crate::wire;
use crate::world::Command;
use std::io::{self, Read, Write};

const FORMAT: &[u8; 6] = b"M25R\x01\0";
pub const MAX_SAVE: usize = 4 * 1024 * 1024;

pub struct Recorder<W>(W);

impl<W: Write> Recorder<W> {
    pub fn start(mut writer: W, session: &Session) -> io::Result<Self> {
        let bytes = session.save();
        if bytes.len() > MAX_SAVE {
            return Err(invalid("checkpoint too large"));
        }
        writer.write_all(FORMAT)?;
        writer.write_all(&(bytes.len() as u32).to_le_bytes())?;
        writer.write_all(&bytes)?;
        Ok(Self(writer))
    }

    pub fn record(
        &mut self,
        turn: &Turn<Command>,
        ticks: &[Tick; TICKS_PER_TURN],
    ) -> io::Result<()> {
        let frame = wire::encode(turn)?;
        self.0.write_all(&(frame.len() as u32).to_le_bytes())?;
        self.0.write_all(&frame)?;
        for tick in ticks {
            self.0.write_all(&tick.world.to_le_bytes())?;
            self.0.write_all(&tick.orders.to_le_bytes())?;
        }
        Ok(())
    }

    pub fn finish(mut self) -> io::Result<W> {
        // An explicit terminator distinguishes a complete file from a torn write.
        self.0.write_all(&0u32.to_le_bytes())?;
        self.0.flush()?;
        Ok(self.0)
    }
}

fn read<const N: usize>(input: &mut impl Read) -> io::Result<[u8; N]> {
    let mut bytes = [0; N];
    input.read_exact(&mut bytes)?;
    Ok(bytes)
}

fn block(input: &mut impl Read, limit: usize) -> io::Result<Vec<u8>> {
    let size = u32::from_le_bytes(read(input)?) as usize;
    if size > limit {
        return Err(invalid("oversized replay block"));
    }
    let mut bytes = vec![0; size];
    input.read_exact(&mut bytes)?;
    Ok(bytes)
}

/// Stream a recording one turn at a time. Both clients must verify the
/// expected tick hashes, including the turn in which the game ended.
pub struct Replay<R> {
    reader: Option<R>,
}

impl<R: Read> Replay<R> {
    pub fn open(land: Land, mut reader: R) -> io::Result<(Session, Self)> {
        if &read(&mut reader)? != FORMAT {
            return Err(invalid("unsupported recording"));
        }
        let session = Session::restore(land, &block(&mut reader, MAX_SAVE)?)?;
        Ok((
            session,
            Self {
                reader: Some(reader),
            },
        ))
    }

    pub fn advance(&mut self, session: &mut Session) -> io::Result<Option<[Tick; TICKS_PER_TURN]>> {
        // After a partial read or mismatch there is no safe frame boundary
        // at which a caller could retry. Only resume after full verification.
        let mut reader = self
            .reader
            .take()
            .ok_or_else(|| invalid("replay has stopped"))?;
        let bytes = block(&mut reader, wire::MAX_FRAME)?;
        if bytes.is_empty() {
            if reader.read(&mut [0])? != 0 {
                return Err(invalid("trailing data after recording"));
            }
            return Ok(None);
        }
        // A bad frame never replaces the last verified state.
        let mut candidate = session.fork();
        let ticks = candidate.advance(wire::decode(&bytes)?)?;
        for actual in ticks {
            for (part, got) in [("world", actual.world), ("orders", actual.orders)] {
                let expected = u64::from_le_bytes(read(&mut reader)?);
                if expected != got {
                    return Err(invalid(format!(
                        "tick {} {part} diverged: expected {expected:016x}, got {got:016x}",
                        actual.number
                    )));
                }
            }
        }
        self.reader = Some(reader);
        *session = candidate;
        Ok(Some(ticks))
    }
}

pub fn play(land: Land, input: impl Read, mut trace: impl FnMut(Tick)) -> io::Result<Session> {
    let (mut session, mut playback) = Replay::open(land, input)?;
    while let Some(ticks) = playback.advance(&mut session)? {
        ticks.into_iter().for_each(&mut trace);
    }
    Ok(session)
}
