//! One-turn recovery for trusted peers. The final confirmation can reach
//! only part of the group, but the next turn needs a proposal from *every*
//! slot. This bounds the skew to one turn. Each guest reconnects on a fresh
//! TCP stream. Explicitly reserved bots share the host's checkpoint.
//! Unconfirmed inputs and any rolled-back turn must be submitted again.
use super::{Guests, Links, Peer, await_lobby, identify, limit_bytes, read_limit, state_checksum};
use crate::land::Land;
use crate::objective::Objective;
use crate::replay::MAX_SAVE;
use crate::session::{SaveHeader, Session, checksum, invalid, take};
use crate::turns::{MachineId, Turn};
use crate::wire::{self, MAX_FRAME};
use crate::world::Command;
use std::hash::{BuildHasher, RandomState};
use std::io::{self, Read, Write};
use std::net::TcpStream;

const FORMAT: &[u8; 6] = b"M25B\x01\x00";
pub const MAX_RECOVERY: usize = FORMAT.len() + 4 + MAX_SAVE + MAX_FRAME + 8 + 8;

/// An ordinary save plus at most one locally confirmed turn. No peer slot,
/// network timing or transport identifiers are stored in the bundle.
pub struct Recovery {
    latest: Session,
    last: Option<(Session, Turn<Command>)>,
}

struct Envelope<'a> {
    save: &'a [u8],
    frame: &'a [u8],
    expected: u64,
}

impl<'a> Envelope<'a> {
    fn read(bytes: &'a [u8]) -> io::Result<Self> {
        if !(FORMAT.len() + 20..=MAX_RECOVERY).contains(&bytes.len()) {
            return Err(invalid("invalid recovery bundle length"));
        }
        let (mut data, mut trailer) = bytes.split_at(bytes.len() - 8);
        if checksum(data) != u64::from_le_bytes(take(&mut trailer)?) || &take(&mut data)? != FORMAT
        {
            return Err(invalid("invalid recovery bundle"));
        }
        let length = u32::from_le_bytes(take(&mut data)?) as usize;
        if length > MAX_SAVE || length > data.len() - 8 {
            return Err(invalid("invalid recovery checkpoint length"));
        }
        let (save, rest) = data.split_at(length);
        let (frame, mut expected) = rest.split_at(rest.len() - 8);
        // Even an orderless turn carries its u32 number and u16 order count.
        if !frame.is_empty() && frame.len() < 6 {
            return Err(invalid("truncated data"));
        }
        if frame.len() > MAX_FRAME {
            return Err(invalid("oversized turn"));
        }
        Ok(Self {
            save,
            frame,
            expected: u64::from_le_bytes(take(&mut expected)?),
        })
    }
}

impl Recovery {
    pub fn new(session: &Session) -> Self {
        Self {
            latest: session.fork(),
            last: None,
        }
    }

    pub fn latest(&self) -> &Session {
        &self.latest
    }

    pub fn into_latest(self) -> Session {
        self.latest
    }

    pub fn encode(&self) -> io::Result<Vec<u8>> {
        bundle(
            &self.latest,
            self.last.as_ref(),
            state_checksum(&self.latest),
        )
    }

    /// Read the stored checkpoint header to locate its terrain. This checks
    /// the bundle and save checksums. Call [`Self::decode`] to validate the
    /// optional turn and verify the resulting state against the bundle.
    pub fn header(bytes: &[u8]) -> io::Result<SaveHeader> {
        SaveHeader::read(Envelope::read(bytes)?.save)
    }

    pub fn decode(land: Land, bytes: &[u8]) -> io::Result<Self> {
        let envelope = Envelope::read(bytes)?;
        let base = Session::restore(land, envelope.save)?;
        let result = if envelope.frame.is_empty() {
            Self {
                latest: base,
                last: None,
            }
        } else {
            let turn = wire::decode(envelope.frame)?;
            let mut latest = base.fork();
            latest.advance(turn.clone())?;
            Self {
                latest,
                last: Some((base, turn)),
            }
        };
        if state_checksum(&result.latest) != envelope.expected {
            return Err(invalid("recovery turn does not reproduce its checkpoint"));
        }
        Ok(result)
    }

    fn select(self, next: u32, links: Links, slot: MachineId) -> io::Result<(Peer, Session)> {
        // A second disconnect can occur before another turn is committed.
        // Retain the prior inputs for that negotiation unless rolled back.
        let (game, last) = if self.latest.next_turn().0 == next {
            (self.latest, self.last)
        } else {
            let (base, _) = self
                .last
                .filter(|(base, _)| base.next_turn().0 == next)
                .ok_or_else(|| invalid("missing shared checkpoint"))?;
            (base, None)
        };
        let mut peer = Peer::new(links, slot, &game);
        peer.last = last;
        Ok((peer, game))
    }
}

fn bundle(
    latest: &Session,
    last: Option<&(Session, Turn<Command>)>,
    checkpoint: u64,
) -> io::Result<Vec<u8>> {
    let base = last.map_or(latest, |(base, _)| base);
    let save = base.save();
    if save.len() > MAX_SAVE {
        return Err(invalid("recovery checkpoint too large"));
    }
    let mut out = Vec::from(*FORMAT);
    out.extend((save.len() as u32).to_le_bytes());
    out.extend(save);
    if let Some((_, turn)) = last {
        if turn.number != base.next_turn()
            || turn.number.0.checked_add(1) != Some(latest.next_turn().0)
        {
            return Err(invalid("peer and recovery session out of step"));
        }
        out.extend(wire::encode(turn)?);
    }
    out.extend(checkpoint.to_le_bytes());
    out.extend(checksum(&out).to_le_bytes());
    Ok(out)
}

pub(super) const MAGIC: [u8; 4] = *b"M25Q";
const ACK: u8 = 1;
const READY: u8 = 2;
pub(super) const OFFER: usize = 8 + 4 + 8 + 1 + 8 + 8;
pub(super) type Offer = [u8; OFFER];

#[derive(Clone, Copy, Debug)]
enum Rejection {
    Bot(MachineId),
    Duplicate(MachineId),
    NoCheckpoint,
    Conflict,
    Invalid,
    Stale,
}

impl From<Rejection> for io::Error {
    fn from(reason: Rejection) -> Self {
        match reason {
            Rejection::Bot(slot) => invalid(format!("slot {} is reserved for a bot", slot.0)),
            Rejection::Duplicate(slot) => invalid(format!("duplicate recovery slot {}", slot.0)),
            Rejection::NoCheckpoint => invalid("no shared checkpoint within one turn"),
            Rejection::Conflict => invalid("conflicting recovery checkpoints or commands"),
            Rejection::Invalid => invalid("invalid recovery offer"),
            Rejection::Stale => invalid("stale recovery offer"),
        }
    }
}

impl Rejection {
    // A single impossible offer (prior flag 255). Older guests see a short
    // list. Never send this alongside a successful slot-ordered broadcast.
    fn marker(self, slot: MachineId, host: u64, guest: u64) -> Offer {
        let mut bytes = [0; OFFER];
        bytes[..4].copy_from_slice(b"M25X");
        bytes[4..12].copy_from_slice(&host.to_le_bytes());
        bytes[12..20].copy_from_slice(&guest.to_le_bytes());
        bytes[20] = 0xff;
        bytes[21] = slot.0;
        bytes[22] = match self {
            Self::Bot(_) => 1,
            Self::Duplicate(_) => 2,
            Self::NoCheckpoint => 3,
            Self::Conflict => 4,
            Self::Invalid => 5,
            Self::Stale => 6,
        };
        bytes
    }

    fn check(first: &Offer, slot: MachineId, host: u64, guest: u64) -> io::Result<()> {
        if first[20] > 1 {
            for reason in [
                Self::Bot(slot),
                Self::Duplicate(slot),
                Self::NoCheckpoint,
                Self::Conflict,
                Self::Invalid,
                Self::Stale,
            ] {
                if *first == reason.marker(slot, host, guest) {
                    return Err(reason.into());
                }
            }
            return Err(Self::Invalid.into());
        }
        Ok(())
    }
}

// Fresh even after a process restart. This only distinguishes attempts on
// trusted links and never enters the simulation, save, or recording.
fn challenge() -> u64 {
    RandomState::new().hash_one(())
}

fn offer(recovery: &Recovery, attempt: u64) -> io::Result<Offer> {
    let mut bytes = [0; OFFER];
    bytes[..8].copy_from_slice(&attempt.to_le_bytes());
    bytes[8..12].copy_from_slice(&recovery.latest.next_turn().0.to_le_bytes());
    bytes[12..20].copy_from_slice(&state_checksum(&recovery.latest).to_le_bytes());
    if let Some((base, turn)) = &recovery.last {
        if base.next_turn() != turn.number
            || turn.number.0.checked_add(1) != Some(recovery.latest.next_turn().0)
        {
            return Err(invalid("noncontiguous recovery checkpoints"));
        }
        bytes[20] = 1;
        bytes[21..29].copy_from_slice(&state_checksum(base).to_le_bytes());
        bytes[29..].copy_from_slice(&checksum(&wire::encode(turn)?).to_le_bytes());
    }
    Ok(bytes)
}

#[derive(Clone, Copy)]
struct Tip {
    next: u32,
    state: u64,
    // The turn digest catches different commands with identical effects.
    prior: Option<(u64, u64)>,
}

fn tip(bytes: &Offer) -> io::Result<Tip> {
    let mut data = &bytes[8..];
    let next = u32::from_le_bytes(take(&mut data)?);
    let state = u64::from_le_bytes(take(&mut data)?);
    let [flag] = take(&mut data)?;
    let base = u64::from_le_bytes(take(&mut data)?);
    let turn = u64::from_le_bytes(take(&mut data)?);
    let prior = match flag {
        0 if base == 0 && turn == 0 => None,
        1 if next > 0 => Some((base, turn)),
        _ => return Err(invalid("invalid recovery offer")),
    };
    Ok(Tip { next, state, prior })
}

// Never hide a desync by falling back when two equal-height tips differ.
fn common(offers: &[Offer]) -> Result<u32, Rejection> {
    let tips = offers
        .iter()
        .map(tip)
        .collect::<io::Result<Vec<_>>>()
        .map_err(|_| Rejection::Invalid)?;
    let first = tips
        .iter()
        .min_by_key(|t| t.next)
        .ok_or(Rejection::Invalid)?;
    for t in &tips {
        if t.next != first.next
            && (t.next - first.next != 1 || t.prior.map(|p| p.0) != Some(first.state))
        {
            return Err(Rejection::NoCheckpoint);
        }
        for other in &tips {
            if t.next == other.next
                && (t.state != other.state || t.prior.zip(other.prior).is_some_and(|(a, b)| a != b))
            {
                return Err(Rejection::Conflict);
            }
        }
    }
    Ok(first.next)
}

// Bind the acknowledgement to the full slot-ordered offers (including this
// attempt's challenges), host, sender, chosen turn and phase.
fn confirmation(
    offers: &[Offer],
    host: MachineId,
    slot: MachineId,
    next: u32,
    phase: u8,
) -> [u8; 8] {
    let mut bytes = Vec::from([host.0, slot.0, phase]);
    bytes.extend(next.to_le_bytes());
    bytes.extend(offers.as_flattened());
    checksum(&bytes).to_le_bytes()
}

fn expect(stream: &mut TcpStream, expected: [u8; 8]) -> io::Result<()> {
    let mut received = [0; 8];
    stream.read_exact(&mut received)?;
    if received != expected {
        return Err(invalid("stale or invalid recovery confirmation"));
    }
    Ok(())
}

/// Retain the host's checkpoint and attempt while guest slots come and go.
/// Only a complete roster can begin the confirmation exchange.
pub(super) struct Negotiation {
    recovery: Recovery,
    host: MachineId,
    attempt: u64,
    offers: Vec<Option<Offer>>,
    bots: Vec<MachineId>,
}

impl Negotiation {
    pub(super) fn new(host: MachineId, recovery: Recovery) -> io::Result<Self> {
        let count = recovery.latest.next_sequences().len();
        if count < 2 || usize::from(host.0) >= count {
            return Err(invalid("invalid recovery host slot or guest count"));
        }
        let attempt = challenge();
        let mut offers = vec![None; count];
        offers[usize::from(host.0)] = Some(offer(&recovery, attempt)?);
        Ok(Self {
            recovery,
            host,
            attempt,
            offers,
            bots: Vec::new(),
        })
    }

    pub(super) fn attempt(&self) -> u64 {
        self.attempt
    }

    pub(super) fn count(&self) -> u8 {
        self.offers.len() as u8
    }

    pub(super) fn reserve_bots(&mut self, slots: &[MachineId]) -> io::Result<()> {
        if slots.is_empty() {
            return Ok(());
        }
        if self.recovery.latest.objective() != Objective::None {
            return Err(invalid("bot slots require a skirmish"));
        }
        if self.offers.iter().flatten().count() != 1 {
            return Err(invalid("reserve recovery bots before admitting guests"));
        }
        if slots.len() >= self.offers.len() - 1 {
            return Err(invalid("expected at least one network guest"));
        }
        for (i, &slot) in slots.iter().enumerate() {
            if slot == self.host || slot.0 >= self.count() || slots[..i].contains(&slot) {
                return Err(invalid("invalid or duplicate recovery bot slot"));
            }
        }
        // Keep the wire array slot-ordered. A local bot has no independent
        // history or challenge and never supplies a guest acknowledgement.
        let own = self.offers[usize::from(self.host.0)];
        for &slot in slots {
            self.offers[usize::from(slot.0)] = own;
        }
        self.bots.extend_from_slice(slots);
        Ok(())
    }

    pub(super) fn admit(
        &mut self,
        stream: &mut TcpStream,
        slot: MachineId,
        challenge: u64,
        remote: Offer,
    ) -> io::Result<()> {
        self.accept(slot, challenge, remote).map_err(|reason| {
            let _ = stream.write_all(&reason.marker(slot, self.attempt, challenge));
            reason.into()
        })
    }

    fn accept(&mut self, slot: MachineId, challenge: u64, remote: Offer) -> Result<(), Rejection> {
        let index = usize::from(slot.0);
        let existing = self.offers.get(index).ok_or(Rejection::Invalid)?;
        if self.bots.contains(&slot) {
            return Err(Rejection::Bot(slot));
        }
        if existing.is_some() {
            return Err(Rejection::Duplicate(slot));
        }
        if remote[..8] != challenge.to_le_bytes() {
            return Err(Rejection::Stale);
        }
        // common parses every tip. Two guests may each agree with the
        // host's earlier checkpoint but disagree about their next turn.
        let mut proposed: Vec<_> = self.offers.iter().flatten().copied().collect();
        proposed.push(remote);
        common(&proposed)?;
        self.offers[index] = Some(remote);
        Ok(())
    }

    pub(super) fn remove(&mut self, slot: MachineId) {
        if slot != self.host
            && !self.bots.contains(&slot)
            && let Some(entry) = self.offers.get_mut(usize::from(slot.0))
        {
            *entry = None;
        }
    }

    pub(super) fn finish(
        self,
        mut guests: Guests,
        turn_limit: Option<u32>,
    ) -> io::Result<(Peer, Session)> {
        let host = self.host;
        let expected = (0..self.count())
            .map(MachineId)
            .filter(|slot| *slot != host && !self.bots.contains(slot));
        if guests.keys().copied().ne(expected) {
            return Err(invalid("invalid recovery guest slots"));
        }
        let offers = self
            .offers
            .into_iter()
            .collect::<Option<Vec<_>>>()
            .ok_or_else(|| invalid("missing recovery offer"))?;
        let next = common(&offers)?;
        for stream in guests.values_mut() {
            stream.write_all(offers.as_flattened())?;
        }
        for (&slot, stream) in &mut guests {
            expect(stream, confirmation(&offers, host, slot, next, ACK))?;
        }
        let mut ready = [0; 13];
        ready[8..].copy_from_slice(&limit_bytes(turn_limit));
        for (&slot, stream) in &mut guests {
            ready[..8].copy_from_slice(&confirmation(&offers, host, slot, next, READY));
            stream.write_all(&ready)?;
        }
        let (mut peer, game) = self.recovery.select(next, Links::Host(guests), host)?;
        peer.turn_limit = turn_limit;
        Ok((peer, game))
    }
}

impl Peer {
    /// Capture a portable recovery point even after an exchange failed.
    pub fn recovery(&self, session: &Session) -> io::Result<Recovery> {
        self.check_session(session)?;
        Ok(Recovery {
            latest: session.fork(),
            last: self.last.as_ref().map(|(s, turn)| (s.fork(), turn.clone())),
        })
    }

    /// Encode directly for periodic persistence without cloning either world.
    pub fn encode_recovery(&self, session: &Session) -> io::Result<Vec<u8>> {
        self.check_session(session)?;
        bundle(session, self.last.as_ref(), self.checkpoint)
    }

    /// Reopen all slots under the chosen host. Discard any local turn
    /// beyond the agreed checkpoint.
    pub fn recover_as(
        streams: Vec<TcpStream>,
        host: MachineId,
        recovery: Recovery,
    ) -> io::Result<(Self, Session)> {
        let mut negotiation = Negotiation::new(host, recovery)?;
        if streams.len() + 1 != usize::from(negotiation.count()) {
            return Err(invalid("invalid recovery host slot or guest count"));
        }
        let mut guests = Guests::new();
        for mut stream in streams {
            let (slot, challenge) = identify(
                &mut stream,
                host,
                host,
                negotiation.count(),
                MAGIC,
                negotiation.attempt(),
            )?;
            let mut remote = [0; OFFER];
            stream.read_exact(&mut remote)?;
            negotiation.admit(&mut stream, slot, challenge, remote)?;
            guests.insert(slot, stream);
        }
        negotiation.finish(guests, None)
    }

    /// Reconnect using the original machine number, regardless of who hosts.
    /// A normal join cannot negotiate a rollback.
    pub fn rejoin(
        mut stream: TcpStream,
        slot: MachineId,
        host: MachineId,
        recovery: Recovery,
    ) -> io::Result<(Self, Session)> {
        let count = recovery.latest.next_sequences().len();
        if host == slot || usize::from(host.0.max(slot.0)) >= count {
            return Err(invalid("invalid recovery guest or host slot"));
        }
        let attempt = challenge();
        let own = offer(&recovery, attempt)?;
        let (remote, challenge) = identify(&mut stream, slot, host, count as u8, MAGIC, attempt)?;
        if remote != host {
            return Err(invalid("unexpected recovery host"));
        }
        stream.write_all(&own)?;
        let mut offers = vec![[0; OFFER]; count];
        await_lobby(&mut stream, &mut offers[0])?;
        Rejection::check(&offers[0], slot, challenge, attempt)?;
        stream.read_exact(offers[1..].as_flattened_mut())?;
        if offers[usize::from(slot.0)] != own
            || offers[usize::from(host.0)][..8] != challenge.to_le_bytes()
        {
            return Err(invalid("stale recovery selection"));
        }
        let next = common(&offers)?;
        stream.write_all(&confirmation(&offers, host, slot, next, ACK))?;
        expect(&mut stream, confirmation(&offers, host, slot, next, READY))?;
        let limit = read_limit(&mut stream)?;
        let (mut peer, game) = recovery.select(next, Links::Guest(stream), slot)?;
        peer.turn_limit = limit;
        Ok((peer, game))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::peer::tests::{match_for, sockets};
    use crate::turns::{OrderNo, OrderSource};
    use crate::world::{Pos, UnitId};
    use std::thread;

    #[test]
    fn rejection_requires_the_exact_marker_for_this_guest_and_attempt() {
        let slot = MachineId(2);
        let marker = Rejection::Duplicate(slot).marker(slot, 11, 22);
        let diagnostic = |bytes: &Offer| {
            Rejection::check(bytes, slot, 11, 22)
                .unwrap_err()
                .to_string()
        };
        assert_eq!(diagnostic(&marker), "duplicate recovery slot 2");
        assert!(tip(&marker).is_err());
        for i in 0..OFFER {
            let mut broken = marker;
            broken[i] ^= 0x80;
            assert_eq!(diagnostic(&broken), "invalid recovery offer");
        }
        // The random challenge of a genuine first offer can begin with M25X.
        let mut real = [0; OFFER];
        real[..4].copy_from_slice(b"M25X");
        assert!(tip(&real).is_ok());
        Rejection::check(&real, slot, 11, 22).unwrap();
    }

    fn extend(base: Session, commands: &[Command]) -> Recovery {
        let mut source = OrderSource::new(MachineId(0), base.next_sequences()[0]).unwrap();
        let turn = Turn {
            number: base.next_turn(),
            orders: commands.iter().map(|&c| source.issue(c).unwrap()).collect(),
        };
        let mut latest = base.fork();
        latest.advance(turn.clone()).unwrap();
        Recovery {
            latest,
            last: Some((base, turn)),
        }
    }

    #[test]
    fn header_locates_the_same_terrain_with_or_without_a_rollback_turn() {
        let base = match_for(3);
        let expected = SaveHeader::read(&base.save()).unwrap();
        let before = Recovery::new(&base).encode().unwrap();
        assert_eq!(Recovery::header(&before).unwrap(), expected);
        let bundle = extend(
            base,
            &[Command::Stop {
                unit: UnitId::new(1).unwrap(),
            }],
        );
        let after = bundle.encode().unwrap();
        assert_eq!(Recovery::header(&after).unwrap(), expected);
        let restored = Recovery::decode(bundle.latest().world().land().clone(), &after).unwrap();
        assert_eq!(restored.latest().next_sequences()[0], OrderNo(1));
        assert_eq!(restored.encode().unwrap(), after);

        // Terrain lookup need not understand a command from a different rules
        // version. The full decoder still rejects an invalid Stop unit ID.
        let end = after.len() - 16;
        let mut malformed = after[..after.len() - 8].to_vec();
        malformed[end - 4..end].fill(0);
        malformed.extend(checksum(&malformed).to_le_bytes());
        assert_eq!(Recovery::header(&malformed).unwrap(), expected);
        assert!(Recovery::decode(bundle.latest().world().land().clone(), &malformed).is_err());
    }

    #[test]
    fn header_rejects_damaged_envelopes_and_checkpoints() {
        let bytes = Recovery::new(&match_for(2)).encode().unwrap();
        let reject = |data: &[u8]| {
            assert!(Recovery::header(data).is_err());
            assert!(Recovery::decode(Land::flat(16, 16).unwrap(), data).is_err());
        };
        reject(&bytes[..FORMAT.len() + 19]);
        let mut damaged = bytes.clone();
        damaged[bytes.len() - 1] ^= 1;
        reject(&damaged);

        // Repair the outer checksum to exercise each inner check.
        let checked = |mut body: Vec<u8>| {
            body.extend(checksum(&body).to_le_bytes());
            reject(&body);
        };
        let body = &bytes[..bytes.len() - 8];
        let mut bad_magic = body.to_vec();
        bad_magic[0] ^= 1;
        checked(bad_magic);
        for length in [0, body.len(), MAX_SAVE + 1] {
            let mut bad_length = body.to_vec();
            bad_length[FORMAT.len()..FORMAT.len() + 4]
                .copy_from_slice(&(length as u32).to_le_bytes());
            checked(bad_length);
        }
        let mut bad_save = body.to_vec();
        bad_save[body.len() - 9] ^= 1;
        checked(bad_save);
        for length in [1, 5, MAX_FRAME + 1] {
            let mut bad_frame = body[..body.len() - 8].to_vec();
            bad_frame.resize(bad_frame.len() + length, 0);
            bad_frame.extend_from_slice(&body[body.len() - 8..]);
            checked(bad_frame);
        }
    }

    #[test]
    fn bundle_requires_an_intact_checkpoint_and_a_reproducible_tail() {
        let load = |data: &[u8]| Recovery::decode(Land::flat(16, 16).unwrap(), data);
        for bundle in [Recovery::new(&match_for(2)), extend(match_for(2), &[])] {
            let data = bundle.encode().unwrap();
            let recovered = load(&data).unwrap();
            assert_eq!(recovered.encode().unwrap(), data);
            assert_eq!(recovered.into_latest().save(), bundle.latest().save());
            for n in 0..data.len() {
                assert!(load(&data[..n]).is_err());
            }
            assert!(Recovery::decode(Land::flat(32, 16).unwrap(), &data).is_err());
            for changed in [FORMAT.len(), data.len() - 16] {
                let mut broken = data[..data.len() - 8].to_vec();
                broken[changed] ^= 1;
                broken.extend(checksum(&broken).to_le_bytes());
                assert!(load(&broken).is_err());
            }
        }
    }

    #[test]
    fn latest_common_turn_requires_matching_state_and_commands() {
        let unit = UnitId::new(1).unwrap();
        let starting = Recovery::new(&match_for(2));
        let a = extend(match_for(2), &[Command::Stop { unit }]);
        let b = extend(
            match_for(2),
            &[Command::Move {
                unit,
                to: Pos { x: 0, y: 4 },
            }],
        );
        let c = extend(
            match_for(2),
            &[Command::Move {
                unit,
                to: Pos { x: 0, y: 8 },
            }],
        );
        assert_eq!(a.latest().save(), b.latest().save());
        let choose = |one: &Recovery, two: &Recovery| {
            common(&[offer(one, 1).unwrap(), offer(two, 2).unwrap()])
        };
        assert_eq!(choose(&a, &a).unwrap(), 1);
        assert_eq!(choose(&starting, &a).unwrap(), 0);
        assert!(choose(&a, &b).is_err());
        assert!(choose(&a, &c).is_err());
        assert!(choose(&starting, &Recovery::new(a.latest())).is_err());
        let two = extend(c.into_latest(), &[]);
        assert!(choose(&two, &starting).is_err());
        assert!(choose(&a, &two).is_err());
        assert_eq!(two.latest().next_sequences()[0], OrderNo(1));
    }

    #[test]
    fn recovery_handshake_interchange() -> io::Result<()> {
        use std::{fs, path::PathBuf, time::Duration};

        // Slot 0 missed the confirmation of turn 1. The replacement host
        // and slot 2 must both roll back to the state after turn 0.
        let host = MachineId(1);
        let guests = [MachineId(0), MachineId(2)];
        let unit = UnitId::new(1).unwrap();
        let behind = extend(match_for(3), &[Command::Stop { unit }]);
        let ahead = || {
            extend(
                behind.latest().fork(),
                &[Command::Move {
                    unit,
                    to: Pos { x: 0, y: 8 },
                }],
            )
        };
        let attempts = [
            0x0123_4567_89ab_cdef,
            0x98ba_dcfe_1032_5476,
            0xabcd_1234_5678_ef90,
        ];
        let frontier = ahead();
        let offers = [
            offer(&behind, attempts[0])?,
            offer(&frontier, attempts[1])?,
            offer(&frontier, attempts[2])?,
        ];
        assert_eq!(frontier.latest().next_turn().0, 2);
        let next = common(&offers)?;
        assert_eq!(next, 1);

        // Keep each sender's bytes together. The two READY messages in
        // the host file follow guest slot order, independent of admission.
        let limit = Some(0x0123_4567);
        let mut local = offers.map(Vec::from);
        for slot in guests {
            local[usize::from(slot.0)].extend(confirmation(&offers, host, slot, next, ACK));
            local[1].extend(confirmation(&offers, host, slot, next, READY));
            local[1].extend(limit_bytes(limit));
        }
        let names = [0, 1, 2].map(|i| format!("recovery-handshake-{i}.bin"));
        let mut cases = vec![local];
        if let Some(mut builds) = crate::interchange::native_outputs() {
            for _ in 0..builds.len() {
                let mut mixed = [const { Vec::new() }; 3];
                for (i, file) in mixed.iter_mut().enumerate() {
                    *file = fs::read(builds[i % builds.len()].join(&names[i]))?;
                }
                cases.push(mixed);
                builds.rotate_left(1);
            }
        }

        for files in &cases {
            let mut bytes = files.each_ref().map(Vec::as_slice);
            let mut mixed = [[0; OFFER]; 3];
            for (offer, data) in mixed.iter_mut().zip(&mut bytes) {
                *offer = take(data)?;
            }
            assert_eq!(common(&mixed)?, next);
            assert_eq!(mixed, offers);
            // Supply the fixed host challenge only in this fixture. Use the
            // ordinary admission, ACK verification and READY path on TCP.
            let mut negotiation = Negotiation {
                recovery: ahead(),
                host,
                attempt: attempts[1],
                offers: vec![None, Some(mixed[1]), None],
                bots: Vec::new(),
            };
            let mut links = Guests::new();
            let mut clients = Guests::new();
            for slot in guests.into_iter().rev() {
                let i = usize::from(slot.0);
                negotiation.accept(slot, attempts[i], mixed[i])?;
                let (server, mut client) = sockets();
                for stream in [&server, &client] {
                    stream.set_read_timeout(Some(Duration::from_secs(5)))?;
                    stream.set_write_timeout(Some(Duration::from_secs(5)))?;
                }
                client.write_all(&take::<8>(&mut bytes[i])?)?;
                links.insert(slot, server);
                clients.insert(slot, client);
            }
            let (peer, restored) = negotiation.finish(links, limit)?;
            assert_eq!(peer.turn_limit(), limit);
            assert_eq!(restored.save(), behind.latest().save());
            assert!(peer.last_turn().is_none());
            for (slot, mut client) in clients {
                let mut broadcast = [[0; OFFER]; 3];
                client.read_exact(broadcast.as_flattened_mut())?;
                assert_eq!(broadcast, mixed);
                let ready = take(&mut bytes[1])?;
                assert_eq!(ready, confirmation(&broadcast, host, slot, next, READY));
                expect(&mut client, ready)?;
                assert_eq!(read_limit(&mut bytes[1])?, limit);
                assert_eq!(read_limit(&mut client)?, limit);
            }
            assert!(bytes.iter().all(|rest| rest.is_empty()));
        }
        if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT").map(PathBuf::from) {
            for (name, file) in names.iter().zip(&cases[0]) {
                fs::write(dir.join(name), file)?;
            }
        }
        Ok(())
    }

    #[test]
    fn incremental_offers_reject_conflicts_until_the_disagreeing_guest_leaves() {
        let host = MachineId(1);
        let first = MachineId(0);
        let second = MachineId(2);
        let start = Recovery::new(&match_for(3));
        let mut negotiation = Negotiation::new(host, start).unwrap();
        let own = negotiation.offers[1];
        // Different stale commands advance the same sequence and leave
        // identical worlds. Both guests can roll back to the host.
        let stopped = |id| {
            extend(
                match_for(3),
                &[Command::Stop {
                    unit: UnitId::new(id).unwrap(),
                }],
            )
        };
        let a = stopped(90);
        let b = stopped(91);
        assert_eq!(a.latest().save(), b.latest().save());
        let old = offer(&a, 10).unwrap();
        let other = offer(&b, 20).unwrap();
        negotiation.accept(first, 10, old).unwrap();
        assert!(negotiation.accept(first, 20, other).is_err());
        assert!(negotiation.accept(second, 20, other).is_err());
        assert_eq!(negotiation.offers, [Some(old), own, None]);

        negotiation.remove(first);
        negotiation.accept(second, 20, other).unwrap();
        let replacement = offer(&b, 30).unwrap();
        assert!(negotiation.accept(first, 10, replacement).is_err());
        let mut malformed = replacement;
        malformed[20] = 2;
        assert!(negotiation.accept(first, 30, malformed).is_err());
        assert_eq!(negotiation.offers, [None, own, Some(other)]);
        negotiation.accept(first, 30, replacement).unwrap();
        assert_eq!(negotiation.offers, [Some(replacement), own, Some(other)]);
        assert!(negotiation.finish(Guests::new(), None).is_err());
    }

    #[test]
    fn bot_reservations_are_explicit_atomic_and_protected() {
        let host = MachineId(2);
        let bot = MachineId(0);
        let guest = MachineId(1);
        let last = MachineId(3);
        let state = Recovery::new(&match_for(4));
        let remote = offer(&state, 42).unwrap();
        let mut negotiation = Negotiation::new(host, state).unwrap();
        let own = negotiation.offers[2];
        for invalid in [
            &[bot, host][..],
            &[bot, MachineId(4)],
            &[bot, bot],
            &[bot, guest, last],
        ] {
            assert!(negotiation.reserve_bots(invalid).is_err());
            assert_eq!(negotiation.offers, [None, None, own, None]);
        }
        negotiation.reserve_bots(&[last, bot]).unwrap();
        negotiation.remove(bot);
        negotiation.remove(host);
        assert!(negotiation.accept(bot, 42, remote).is_err());
        assert_eq!(negotiation.offers, [own, None, own, own]);
        negotiation.accept(guest, 42, remote).unwrap();
        negotiation.remove(guest);
        assert_eq!(negotiation.offers, [own, None, own, own]);
        assert!(negotiation.finish(Guests::new(), None).is_err());

        let mut late = Negotiation::new(host, Recovery::new(&match_for(4))).unwrap();
        late.accept(guest, 42, remote).unwrap();
        assert!(late.reserve_bots(&[bot]).is_err());
        let tutorial = match_for(2).with_ed_tutorial(&[1, 2]).unwrap();
        let mut scripted = Negotiation::new(bot, Recovery::new(&tutorial)).unwrap();
        scripted.reserve_bots(&[]).unwrap();
        let error = scripted.reserve_bots(&[guest]).unwrap_err();
        assert!(error.to_string().contains("skirmish"));
    }

    #[test]
    fn bot_slots_share_host_rollback_but_cannot_replace_a_guest_or_its_ack() {
        let host = MachineId(2);
        let guest = MachineId(1);
        let bot = MachineId(0);
        let base = match_for(3);
        let remote = offer(&Recovery::new(&base), 42).unwrap();
        let setup = || {
            let mut negotiation = Negotiation::new(host, extend(base.fork(), &[])).unwrap();
            negotiation.reserve_bots(&[bot]).unwrap();
            negotiation.accept(guest, 42, remote).unwrap();
            negotiation
        };
        // A socket for the wrong slot is still a missing guest, even
        // after that guest supplied its valid offer.
        let (server, client) = sockets();
        client.shutdown(std::net::Shutdown::Write).unwrap();
        let failure = setup()
            .finish(Guests::from([(bot, server)]), None)
            .err()
            .unwrap();
        assert!(failure.to_string().contains("guest slots"));

        let (server, client) = sockets();
        client.shutdown(std::net::Shutdown::Write).unwrap();
        let failure = setup()
            .finish(Guests::from([(guest, server)]), None)
            .err()
            .unwrap();
        assert_eq!(failure.kind(), io::ErrorKind::UnexpectedEof);

        let negotiation = setup();
        let own = negotiation.offers[2].unwrap();
        let expected = [own, remote, own];
        let (server, mut client) = sockets();
        client
            .write_all(&confirmation(&expected, host, guest, 0, ACK))
            .unwrap();
        let (peer, restored) = negotiation
            .finish(Guests::from([(guest, server)]), None)
            .unwrap();
        assert_eq!(restored.save(), base.save());
        assert!(peer.last_turn().is_none());
        drop(peer);
        let mut received = [[0; OFFER]; 3];
        client.read_exact(received.as_flattened_mut()).unwrap();
        assert_eq!(received, expected);
        expect(&mut client, confirmation(&expected, host, guest, 0, READY)).unwrap();
        assert_eq!(read_limit(&mut client).unwrap(), None);
    }

    #[test]
    fn reconnect_before_next_turn_keeps_the_last_command_proof() {
        let unit = UnitId::new(1).unwrap();
        let agreed = move || extend(match_for(2), &[Command::Stop { unit }]);
        let conflict = extend(
            match_for(2),
            &[Command::Move {
                unit,
                to: Pos { x: 0, y: 4 },
            }],
        );
        assert_eq!(agreed().latest().save(), conflict.latest().save());
        let (host, guest) = sockets();
        let server = thread::spawn(move || Peer::recover_as(vec![host], MachineId(0), agreed()));
        let client = Peer::rejoin(guest, MachineId(1), MachineId(0), agreed()).unwrap();
        for (peer, game) in [client, server.join().unwrap().unwrap()] {
            let bytes = peer.encode_recovery(&game).unwrap();
            assert_eq!(bytes, agreed().encode().unwrap());
            let saved = Recovery::decode(game.world().land().clone(), &bytes).unwrap();
            assert!(common(&[offer(&saved, 1).unwrap(), offer(&conflict, 2).unwrap()]).is_err());
        }
    }

    #[test]
    fn a_stale_ack_prevents_every_slot_from_starting() {
        let (one, good) = sockets();
        let (two, mut stale) = sockets();
        let host = MachineId(0);
        let slot = MachineId(2);
        let recovery = || Recovery::new(&match_for(3));
        let server = thread::spawn(move || Peer::recover_as(vec![one, two], host, recovery()));
        let guest = thread::spawn(move || Peer::rejoin(good, MachineId(1), host, recovery()));
        identify(&mut stale, slot, host, 3, MAGIC, 77).unwrap();
        stale.write_all(&offer(&recovery(), 77).unwrap()).unwrap();
        let mut offers = [[0; OFFER]; 3];
        stale.read_exact(offers.as_flattened_mut()).unwrap();
        offers[0][0] ^= 1; // Earlier host attempt with the same saved state.
        stale
            .write_all(&confirmation(&offers, host, slot, 0, ACK))
            .unwrap();
        let failure = server.join().unwrap().err().unwrap();
        assert!(failure.to_string().contains("stale"));
        assert!(guest.join().unwrap().is_err());
    }

    #[test]
    fn normal_connections_cannot_negotiate_a_rollback() {
        let (server, client) = sockets();
        let host = thread::spawn(move || Peer::host(vec![server], &match_for(2)));
        let guest = Peer::rejoin(
            client,
            MachineId(1),
            MachineId(0),
            Recovery::new(&match_for(2)),
        );
        assert!(host.join().unwrap().is_err());
        assert!(guest.is_err());
    }
}
