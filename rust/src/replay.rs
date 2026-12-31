//! Record the initial checkpoint and the exact committed commands. A replay
//! verifies both components of each tick before accepting the next turn.
use crate::land::Land;
use crate::session::{SaveHeader, Session, TICKS_PER_TURN, Tick, invalid};
use crate::turns::Turn;
use crate::wire;
use crate::world::Command;
use std::collections::VecDeque;
use std::io::{self, Read, Seek, SeekFrom, Write};

const FORMAT: &[u8; 6] = b"M25R\x01\0";
const HISTORY: usize = 8;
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
    verified_end: bool,
    checkpoint: Vec<u8>,
    history: Option<VecDeque<Session>>,
}

impl<R: Read> Replay<R> {
    pub fn open(land: Land, mut reader: R) -> io::Result<(Session, Self)> {
        let session = Session::restore(land, &opening(&mut reader)?)?;
        let checkpoint = session.save();
        Ok((
            session,
            Self {
                reader: Some(reader),
                verified_end: false,
                checkpoint,
                history: None,
            },
        ))
    }

    /// True only when playback consumed a valid terminator and found no
    /// trailing bytes. A stopped reader or a successful lookahead alone
    /// does not establish that playback reached the end.
    pub fn at_verified_end(&self) -> bool {
        self.verified_end
    }

    /// Keep up to eight preceding checkpoints, including any captured frames.
    /// The next verified turn retains the current session as the first entry.
    pub fn retain_history(&mut self) {
        self.history
            .get_or_insert_with(|| VecDeque::with_capacity(HISTORY));
    }

    /// Look back one or more verified turns without moving the replay cursor.
    /// Zero and turns outside the retained history return `None`.
    pub fn previous(&self, back: usize) -> Option<&Session> {
        self.history.as_ref()?.get(back.checked_sub(1)?)
    }

    /// The next verified turn will evict this checkpoint. A graphical
    /// viewer may consume its captured frames before releasing them.
    pub fn next_eviction(&self) -> Option<&Session> {
        self.previous(HISTORY)
    }

    fn check_checkpoint(&mut self, session: &Session) -> io::Result<()> {
        if self.reader.is_none() {
            return Err(invalid("replay has stopped"));
        }
        // Two different starting states can converge on the first tick.
        // Check even at an equal seek target or before the terminator.
        if session.save() != self.checkpoint {
            self.reader = None;
            return Err(invalid("session differs from replay checkpoint"));
        }
        Ok(())
    }

    /// Verify complete turns up to an absolute tick. A failed turn leaves
    /// the session at the last verified checkpoint. The tail remains unread
    /// on success, including the terminator at the final tick.
    pub fn advance_to(&mut self, session: &mut Session, tick: u64) -> io::Result<()> {
        let current = session.world().tick();
        if tick < current {
            return Err(invalid(format!(
                "requested tick {tick} is before replay checkpoint at tick {current}"
            )));
        }
        if !tick.is_multiple_of(TICKS_PER_TURN as u64) {
            return Err(invalid(format!(
                "requested tick {tick} is not a turn boundary (every {TICKS_PER_TURN} ticks)"
            )));
        }
        if tick == current {
            return self.check_checkpoint(session);
        }
        while session.world().tick() < tick {
            if self.advance(session)?.is_none() {
                return Err(invalid(format!(
                    "requested tick {tick} is beyond end of recording at tick {}",
                    session.world().tick()
                )));
            }
        }
        Ok(())
    }

    /// Verify all remaining turns and the recording terminator while
    /// preserving the caller's current checkpoint.
    pub fn verify_tail(self, session: &Session) -> io::Result<()> {
        self.scan_end(session)?;
        Ok(())
    }

    fn scan_end(mut self, session: &Session) -> io::Result<u64> {
        self.history = None;
        let mut tail = session.fork();
        while self.advance(&mut tail)?.is_some() {}
        Ok(tail.world().tick())
    }

    pub fn advance(&mut self, session: &mut Session) -> io::Result<Option<[Tick; TICKS_PER_TURN]>> {
        self.check_checkpoint(session)?;
        // After a partial read there is no safe frame boundary at which
        // a caller could retry. Only resume after full verification.
        let mut reader = self.reader.take().expect("checked replay reader");
        let bytes = block(&mut reader, wire::MAX_FRAME)?;
        if bytes.is_empty() {
            if reader.read(&mut [0])? != 0 {
                return Err(invalid("trailing data after recording"));
            }
            self.verified_end = true;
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
        if let Some(history) = &mut self.history {
            if history.len() == HISTORY {
                history.pop_back();
            }
            history.push_front(std::mem::replace(session, candidate));
        } else {
            *session = candidate;
        }
        Ok(Some(ticks))
    }
}

impl<R: Read + Seek> Replay<R> {
    /// Verify the remaining turns and terminator, then rewind to this
    /// checkpoint for a second pass. Any read, verification or seek
    /// failure stops playback. The returned tick is absolute.
    pub fn verified_end_tick(&mut self, session: &Session) -> io::Result<u64> {
        let mut reader = self
            .reader
            .take()
            .ok_or_else(|| invalid("replay has stopped"))?;
        // A buffered reader may have fetched later turns already. Use its
        // logical position and lend it to the same verifier used for playback.
        let start = reader.stream_position()?;
        let scan = Replay {
            reader: Some(&mut reader),
            verified_end: false,
            checkpoint: self.checkpoint.clone(),
            history: None,
        };
        let end = scan.scan_end(session)?;
        if reader.seek(SeekFrom::Start(start))? != start {
            return Err(invalid("could not return to replay checkpoint"));
        }
        self.reader = Some(reader);
        Ok(end)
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
    use std::io::{BufReader, Cursor};

    // Begin recording one turn into a paid queue. The three checkpoints
    // are independently captured at the opening, midpoint and end.
    fn recorded_segment() -> io::Result<(Vec<u8>, [Vec<u8>; 3])> {
        let mut game = crate::skirmish::start(Land::arena(), None, 12)?;
        let unit = game
            .world()
            .units()
            .find(|u| u.player() == Player(0) && u.is_factory())
            .unwrap()
            .id();
        let mut host = Host::new(2).unwrap();
        let mut source = OrderSource::new(MachineId(0), OrderNo(0)).unwrap();
        host.submit(source.issue(Command::Produce { unit }).unwrap())
            .unwrap();
        game.advance(host.seal().unwrap())?;
        let mut writer = Recorder::start(Vec::new(), &game)?;
        let mut checkpoints = [game.save(), Vec::new(), Vec::new()];
        for checkpoint in &mut checkpoints[1..] {
            let turn = host.seal().unwrap();
            let ticks = game.advance(turn.clone())?;
            writer.record(&turn, &ticks)?;
            *checkpoint = game.save();
        }
        Ok((writer.finish()?, checkpoints))
    }

    #[test]
    fn history_keeps_verified_frames_and_stops_at_the_opt_in_checkpoint() -> io::Result<()> {
        let (tape, [first, middle, last]) = recorded_segment()?;
        let step = TICKS_PER_TURN as u64;
        let open = || Replay::open(Land::arena(), Cursor::new(&tape));
        let (mut game, mut replay) = open()?;
        game.capture_frames();
        replay.retain_history();
        assert!(replay.previous(1).is_none());
        replay.advance_to(&mut game, 2 * step)?;
        assert_eq!(replay.previous(1).unwrap().save(), first);
        replay.retain_history();
        assert_eq!(replay.verified_end_tick(&game)?, 3 * step);
        assert_eq!(replay.previous(1).unwrap().save(), first);
        assert!(replay.previous(2).is_none());

        replay.advance_to(&mut game, 3 * step)?;
        assert!(replay.advance(&mut game)?.is_none());
        assert_eq!(game.save(), last);
        let previous = replay.previous(1).unwrap();
        assert_eq!(previous.save(), middle);
        for index in 0..TICKS_PER_TURN {
            assert_eq!(previous.frame(index).tick(), step + 1 + index as u64);
        }
        assert_eq!(replay.previous(2).unwrap().save(), first);
        assert!(replay.previous(3).is_none());

        // A CLI seek before opting in leaves no older turns to inspect.
        let (mut game, mut replay) = open()?;
        replay.advance_to(&mut game, 2 * step)?;
        assert!(replay.previous(1).is_none());
        replay.retain_history();
        replay.advance_to(&mut game, 3 * step)?;
        assert_eq!(replay.previous(1).unwrap().save(), middle);
        assert!(replay.previous(2).is_none());
        replay.verify_tail(&game)
    }

    #[test]
    fn history_evicts_only_the_oldest_verified_turn() -> io::Result<()> {
        let mut game = crate::skirmish::start(Land::arena(), None, 12)?;
        let mut writer = Recorder::start(Vec::new(), &game)?;
        let mut host = Host::new(2).unwrap();
        for _ in 0..10 {
            let turn = host.seal().unwrap();
            let ticks = game.advance(turn.clone())?;
            writer.record(&turn, &ticks)?;
        }
        let tape = writer.finish()?;
        let (mut game, mut replay) = Replay::open(Land::arena(), tape.as_slice())?;
        replay.retain_history();
        for turn in 1..=10 {
            assert!(replay.advance(&mut game)?.is_some());
            assert!(replay.previous(0).is_none());
            assert!(replay.previous(usize::MAX).is_none());
            for back in 1..=turn.min(8) {
                let tick = ((turn - back) * TICKS_PER_TURN) as u64;
                assert_eq!(replay.previous(back).unwrap().world().tick(), tick);
            }
            assert!(replay.previous(turn.min(8) + 1).is_none());
        }
        Ok(())
    }

    #[test]
    fn seek_uses_absolute_boundaries_and_preserves_the_selected_checkpoint() -> io::Result<()> {
        let (tape, [first, middle, last]) = recorded_segment()?;
        let step = TICKS_PER_TURN as u64;
        let open = || Replay::open(Land::arena(), tape.as_slice());
        let (mut game, mut replay) = open()?;
        assert!(replay.advance_to(&mut game, 0).is_err());
        assert!(replay.advance_to(&mut game, step + 1).is_err());
        replay.advance_to(&mut game, step)?;
        assert_eq!(game.save(), first);
        game.capture_frames();
        replay.advance_to(&mut game, 2 * step)?;
        replay.advance_to(&mut game, 2 * step)?;
        assert!(replay.advance_to(&mut game, step).is_err());
        replay.verify_tail(&game)?;
        assert_eq!(game.save(), middle);
        assert_eq!(game.frame(0).tick(), step + 1);

        let (mut game, mut replay) = open()?;
        replay.advance_to(&mut game, 3 * step)?;
        assert_eq!(game.save(), last);
        replay.verify_tail(&game)?;

        let (mut game, mut replay) = open()?;
        assert!(replay.advance_to(&mut game, 4 * step).is_err());
        assert_eq!(game.save(), last);
        assert!(replay.advance_to(&mut game, 3 * step).is_err());
        Ok(())
    }

    #[test]
    fn verified_end_rewinds_the_buffered_reader_at_each_checkpoint() -> io::Result<()> {
        let (tape, checkpoints) = recorded_segment()?;
        // Read ahead through the terminator while opening the recording.
        let reader = BufReader::with_capacity(tape.len(), Cursor::new(&tape));
        let (mut game, mut replay) = Replay::open(Land::arena(), reader)?;
        game.capture_frames();
        let step = TICKS_PER_TURN as u64;
        for (turn, checkpoint) in checkpoints.iter().enumerate() {
            let frame = game.frame(0).tick();
            assert_eq!(replay.verified_end_tick(&game)?, 3 * step);
            assert_eq!(&game.save(), checkpoint);
            assert_eq!(game.frame(0).tick(), frame);
            assert!(!replay.at_verified_end());
            assert_eq!(replay.advance(&mut game)?.is_some(), turn < 2);
            assert_eq!(replay.at_verified_end(), turn == 2);
        }
        assert!(replay.verified_end_tick(&game).is_err());
        Ok(())
    }

    #[test]
    fn invalid_terminators_never_enable_end_of_replay_review() -> io::Result<()> {
        let (original, _) = recorded_segment()?;
        for trailing in [false, true] {
            let mut bytes = original.clone();
            if trailing {
                bytes.push(1);
            } else {
                bytes.pop();
            }
            let (mut game, mut replay) = Replay::open(Land::arena(), Cursor::new(bytes))?;
            for _ in 0..2 {
                assert!(replay.advance(&mut game)?.is_some());
            }
            assert!(replay.advance(&mut game).is_err());
            assert!(!replay.at_verified_end());
        }
        Ok(())
    }

    #[test]
    fn failed_rewind_stops_playback_without_advancing_the_game() -> io::Result<()> {
        struct NoRewind(Cursor<Vec<u8>>);
        impl Read for NoRewind {
            fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
                self.0.read(buf)
            }
        }
        impl Seek for NoRewind {
            fn seek(&mut self, at: SeekFrom) -> io::Result<u64> {
                if matches!(at, SeekFrom::Start(_)) {
                    return Err(io::Error::other("simulated rewind failure"));
                }
                self.0.seek(at)
            }
        }
        let (tape, [first, _, _]) = recorded_segment()?;
        let (mut game, mut replay) = Replay::open(Land::arena(), NoRewind(Cursor::new(tape)))?;
        let err = replay.verified_end_tick(&game).unwrap_err();
        assert_eq!(err.to_string(), "simulated rewind failure");
        assert_eq!(game.save(), first);
        assert!(replay.advance(&mut game).is_err());
        Ok(())
    }

    #[test]
    fn seek_commits_only_good_turns_and_tail_checks_the_terminator() -> io::Result<()> {
        let (tape, [first, middle, _]) = recorded_segment()?;
        let step = TICKS_PER_TURN as u64;
        // Corrupt the final order hash just before the zero-length terminator.
        let mut damaged = tape.clone();
        damaged[tape.len() - 5] ^= 1;
        let (mut game, mut replay) = Replay::open(Land::arena(), damaged.as_slice())?;
        replay.retain_history();
        let error = replay.advance_to(&mut game, 3 * step).unwrap_err();
        assert!(error.to_string().contains("orders diverged"), "{error}");
        assert_eq!(game.save(), middle);
        assert!(replay.advance(&mut game).is_err());
        assert_eq!(replay.previous(1).unwrap().save(), first);
        assert!(replay.previous(2).is_none());

        let mut trailing = tape.clone();
        trailing.push(1);
        for bad in [damaged.as_slice(), &tape[..tape.len() - 4], &trailing] {
            let (mut game, mut replay) = Replay::open(Land::arena(), bad)?;
            replay.advance_to(&mut game, 2 * step)?;
            assert!(replay.verify_tail(&game).is_err());
            assert_eq!(game.save(), middle);

            let (mut game, mut replay) = Replay::open(Land::arena(), Cursor::new(bad))?;
            replay.advance_to(&mut game, 2 * step)?;
            assert!(replay.verified_end_tick(&game).is_err());
            assert_eq!(game.save(), middle);
            assert!(replay.advance(&mut game).is_err());
        }
        Ok(())
    }

    #[test]
    fn header_leaves_the_first_turn_unread_and_requires_separate_verification() -> io::Result<()> {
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
        let (mut original, mut replay) = Replay::open(land.clone(), Cursor::new(&bytes)).unwrap();
        assert!(replay.verified_end_tick(&branch).is_err());
        assert!(replay.advance(&mut original).is_err());

        let (mut initial, mut replay) = open();
        assert!(replay.advance_to(&mut branch, 0).is_err());
        assert!(replay.advance(&mut initial).is_err());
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
