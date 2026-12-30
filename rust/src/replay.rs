//! Record the initial checkpoint and the exact committed commands. A replay
//! verifies both components of each tick before accepting the next turn.
use crate::land::Land;
use crate::session::{SaveHeader, Session, TICKS_PER_TURN, Tick, invalid};
use crate::turns::Turn;
use crate::wire;
use crate::world::Command;
use std::io::{self, Read, Write};

const FORMAT: &[u8; 6] = b"M25R\x01\0";
pub const MAX_SAVE: usize = 4 * 1024 * 1024;

pub struct Recorder<W> {
    writer: Option<W>,
}

impl<W: Write> Recorder<W> {
    pub fn start(mut writer: W, session: &Session) -> io::Result<Self> {
        let bytes = session.save();
        if bytes.len() > MAX_SAVE {
            return Err(invalid("checkpoint too large"));
        }
        writer.write_all(FORMAT)?;
        writer.write_all(&(bytes.len() as u32).to_le_bytes())?;
        writer.write_all(&bytes)?;
        Ok(Self {
            writer: Some(writer),
        })
    }

    pub fn record(
        &mut self,
        turn: &Turn<Command>,
        ticks: &[Tick; TICKS_PER_TURN],
    ) -> io::Result<()> {
        let frame = wire::encode(turn)?;
        // Encoding errors leave the stream untouched. After a write error
        // there is no guaranteed frame boundary for a retry or terminator.
        let mut writer = self
            .writer
            .take()
            .ok_or_else(|| invalid("recording has stopped"))?;
        writer.write_all(&(frame.len() as u32).to_le_bytes())?;
        writer.write_all(&frame)?;
        for tick in ticks {
            writer.write_all(&tick.world.to_le_bytes())?;
            writer.write_all(&tick.orders.to_le_bytes())?;
        }
        self.writer = Some(writer);
        Ok(())
    }

    pub fn finish(self) -> io::Result<W> {
        // An explicit terminator distinguishes a complete file from a torn write.
        let mut writer = self
            .writer
            .ok_or_else(|| invalid("recording has stopped"))?;
        writer.write_all(&0u32.to_le_bytes())?;
        writer.flush()?;
        Ok(writer)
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

fn opening(input: &mut impl Read) -> io::Result<Vec<u8>> {
    if &read(input)? != FORMAT {
        return Err(invalid("unsupported recording"));
    }
    block(input, MAX_SAVE)
}

/// Read only the opening checkpoint to locate the required terrain.
/// Rewind the recording before calling [Replay::open] and verify each turn
/// with [Replay::advance] to check the complete match.
pub fn header(mut reader: impl Read) -> io::Result<SaveHeader> {
    SaveHeader::read(&opening(&mut reader)?)
}

/// Stream a recording one turn at a time. Both clients must verify the
/// expected tick hashes, including the turn in which the game ended.
pub struct Replay<R> {
    reader: Option<R>,
    checkpoint: Vec<u8>,
}

impl<R: Read> Replay<R> {
    pub fn open(land: Land, mut reader: R) -> io::Result<(Session, Self)> {
        let session = Session::restore(land, &opening(&mut reader)?)?;
        let checkpoint = session.save();
        Ok((
            session,
            Self {
                reader: Some(reader),
                checkpoint,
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
        // Two different starting states can converge on the first tick.
        // Check the boundary even when the next block is the terminator.
        if session.save() != self.checkpoint {
            return Err(invalid("session differs from replay checkpoint"));
        }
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
        self.checkpoint = candidate.save();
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

#[cfg(test)]
mod tests {
    use super::*;
    use crate::turns::{Host, MACHINES, MachineId, ORDERS_PER_MACHINE, OrderNo, OrderSource};
    use crate::world::{Player, Pos, World};

    #[test]
    fn header_leaves_the_first_turn_unread_and_requires_separate_verification() -> io::Result<()> {
        use std::io::{Cursor, Seek};

        let land = Land::arena();
        let mut game = crate::skirmish::start(land.clone(), None, 12)?;
        let save = game.save();
        let mut writer = Recorder::start(Vec::new(), &game)?;
        let turn = Host::new(2).unwrap().seal().unwrap();
        let ticks = game.advance(turn.clone())?;
        writer.record(&turn, &ticks)?;
        let tape = writer.finish()?;
        let end = FORMAT.len() + 4 + save.len();
        let mut reader = Cursor::new(&tape);
        let info = header(&mut reader)?;
        assert_eq!(info, SaveHeader::read(&save)?);
        assert_eq!(info.terrain, crate::session::terrain_id(&land));
        assert_eq!(reader.position(), end as u64);
        reader.rewind()?;
        assert_eq!(play(land.clone(), reader, |_| {})?.save(), game.save());

        // Even a torn replay can identify its map.
        assert_eq!(header(&tape[..end])?, info);
        assert!(play(land, &tape[..end], |_| {}).is_err());
        Ok(())
    }

    #[test]
    fn header_rejects_bad_framing_and_damaged_openings() -> io::Result<()> {
        let land = Land::arena();
        let game = crate::skirmish::start(land.clone(), None, 12)?;
        let tape = Recorder::start(Vec::new(), &game)?.finish()?;
        let start = FORMAT.len() + 4;
        let end = start + game.save().len();
        let reject = |bytes: &[u8]| {
            assert!(header(bytes).is_err());
            assert!(Replay::open(land.clone(), bytes).is_err());
        };
        for n in 0..end {
            reject(&tape[..n]);
        }
        for size in [0, (end - start) as u32 - 1, (end - start) as u32 + 1] {
            let mut bad = tape.clone();
            bad[FORMAT.len()..start].copy_from_slice(&size.to_le_bytes());
            reject(&bad);
        }
        for size in [MAX_SAVE as u32 + 1, u32::MAX] {
            let mut bad = tape.clone();
            bad[FORMAT.len()..start].copy_from_slice(&size.to_le_bytes());
            let mut reader = bad.as_slice();
            assert_eq!(
                header(&mut reader).unwrap_err().kind(),
                io::ErrorKind::InvalidData
            );
            assert_eq!(reader, &bad[start..]);
        }
        for offset in [0, FORMAT.len() - 1, end - 1] {
            let mut bad = tape.clone();
            bad[offset] ^= 1;
            reject(&bad);
        }
        // A valid checkpoint checksum cannot turn a foreign format into a save.
        let mut bad = tape;
        bad[start] ^= 1;
        let sum = crate::session::checksum(&bad[start..end - 8]);
        bad[end - 8..end].copy_from_slice(&sum.to_le_bytes());
        reject(&bad);
        Ok(())
    }

    #[test]
    fn replay_checks_the_supplied_session_before_every_block() {
        let land = Land::flat(16, 16).unwrap();
        let make = |x| {
            let mut world = World::new(land.clone(), 42);
            let unit = world.spawn(Player(0), Pos { x, y: 2 }).unwrap();
            world.spawn(Player(1), Pos { x: 12, y: 12 }).unwrap();
            (Session::new(world, 2).unwrap(), unit)
        };
        let (mut recorded, unit) = make(2);
        let mut host = Host::new(2).unwrap();
        let mut source = OrderSource::new(MachineId(0), OrderNo(0)).unwrap();
        host.submit(
            source
                .issue(Command::Move {
                    unit,
                    to: Pos { x: 3, y: 2 },
                })
                .unwrap(),
        )
        .unwrap();
        let turn = host.seal().unwrap();
        let mut writer = Recorder::start(Vec::new(), &recorded).unwrap();
        let ticks = recorded.advance(turn.clone()).unwrap();
        writer.record(&turn, &ticks).unwrap();
        let bytes = writer.finish().unwrap();

        // Starting at x=4 would reach the same tile at tick one.
        let (mut branch, _) = make(4);
        assert_eq!(branch.fork().advance(turn).unwrap(), ticks);
        let open = || Replay::open(land.clone(), &bytes[..]).unwrap();
        let (mut initial, mut replay) = open();
        let before = branch.save();
        assert!(replay.advance(&mut branch).is_err());
        assert_eq!(branch.save(), before);
        assert!(replay.advance(&mut initial).is_err());

        let (mut game, mut replay) = open();
        game.capture_frames();
        assert_eq!(replay.advance(&mut game).unwrap(), Some(ticks));
        assert!(replay.advance(&mut initial).is_err());
    }

    // Accept short writes, fail once at a chosen byte boundary, then
    // accept further writes so an accidental retry is observable.
    struct Sink {
        bytes: Vec<u8>,
        fail: Option<usize>,
    }

    impl Write for Sink {
        fn write(&mut self, input: &[u8]) -> io::Result<usize> {
            let mut n = input.len().min(3);
            if let Some(at) = self.fail {
                if at == self.bytes.len() {
                    self.fail = None;
                    return Err(io::Error::other("simulated write failure"));
                }
                n = n.min(at - self.bytes.len());
            }
            self.bytes.extend_from_slice(&input[..n]);
            Ok(n)
        }

        fn flush(&mut self) -> io::Result<()> {
            if self.fail == Some(self.bytes.len()) {
                return Err(io::Error::other("simulated flush failure"));
            }
            Ok(())
        }
    }

    #[test]
    fn interrupted_writes_cannot_be_retried_or_finalized() {
        let land = Land::flat(16, 16).unwrap();
        let mut world = World::new(land.clone(), 12);
        let unit = world.spawn(Player(0), Pos { x: 1, y: 2 }).unwrap();
        world.spawn(Player(1), Pos { x: 8, y: 2 }).unwrap();
        let start = Session::new(world, 2).unwrap();
        let mut host = Host::new(2).unwrap();
        let mut source = OrderSource::new(MachineId(0), OrderNo(0)).unwrap();
        host.submit(
            source
                .issue(Command::Move {
                    unit,
                    to: Pos { x: 3, y: 2 },
                })
                .unwrap(),
        )
        .unwrap();
        let turn = host.seal().unwrap();
        let mut game = start.fork();
        let ticks = game.advance(turn.clone()).unwrap();
        let header = FORMAT.len() + 4 + start.save().len();
        let end = header + 4 + wire::encode(&turn).unwrap().len() + 16 * TICKS_PER_TURN;
        // All byte boundaries including the final flush after the terminator.
        for at in 0..=end + 4 {
            let mut sink = Sink {
                bytes: Vec::new(),
                fail: Some(at),
            };
            if at < header {
                assert!(Recorder::start(&mut sink, &start).is_err());
            } else {
                let mut recorder = Recorder::start(&mut sink, &start).unwrap();
                if at < end {
                    assert!(recorder.record(&turn, &ticks).is_err());
                    assert!(recorder.record(&turn, &ticks).is_err());
                } else {
                    recorder.record(&turn, &ticks).unwrap();
                }
                assert!(recorder.finish().is_err());
            }
            assert_eq!(sink.bytes.len(), at);
        }
        // An oversized input fails before writing any part of a frame.
        let mut tape = Recorder::start(
            Sink {
                bytes: Vec::new(),
                fail: None,
            },
            &start,
        )
        .unwrap();
        let mut invalid = turn.clone();
        invalid.orders.resize(
            MACHINES * ORDERS_PER_MACHINE as usize + 1,
            turn.orders[0].clone(),
        );
        assert!(tape.record(&invalid, &ticks).is_err());
        tape.record(&turn, &ticks).unwrap();
        let bytes = tape.finish().unwrap().bytes;
        assert_eq!(play(land, &bytes[..], |_| {}).unwrap().save(), game.save());
    }
}
