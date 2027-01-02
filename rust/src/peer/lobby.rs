//! Concurrent admission for fresh games, shared saves and recovery.
//! In recovery a complete, compatible checkpoint offer is required before
//! reserving a slot. Final agreement still involves every participant.
use super::recovery::{self, Negotiation, Offer, Recovery};
use super::settings::{self, HostSettings, SkirmishMap};
use super::{
    Guests, HELLO_BYTES, Links, PREVIEW_BYTES, PREVIEW_CHANGED, PREVIEW_JOIN, Peer, READY, TIMEOUT,
    configure, header, hello, invalid, limit_bytes, parse_header, state_checksum,
};
use crate::objective::Objective;
use crate::session::{Session, take, terrain_id};
use crate::turns::MachineId;
use crate::world::Player;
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
    turn_limit: Option<u32>,
    settings: Option<HostSettings>,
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
            turn_limit: None,
            settings: None,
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
            turn_limit: None,
            settings: None,
            guests: Guests::new(),
            pending: Vec::new(),
        })
    }

    /// Set the budget for a manual or recovery lobby. Advertised matches
    /// take it directly from the preview settings.
    pub fn with_turn_limit(mut self, turns: u32) -> io::Result<Self> {
        if self.turn_limit.is_some() || !self.pending.is_empty() || !self.guests.is_empty() {
            return Err(invalid("configure the turn limit once before admission"));
        }
        self.turn_limit = Some(turns);
        Ok(self)
    }

    /// Allow a guest to preview a new skirmish without joining. The caller
    /// supplies the original terrain source, seed and effective turn limit.
    /// Serve previews and check turn limits and bot slots through `enqueue` and
    /// `poll`. Blocking `admit` only accepts ordinary joins.
    pub fn with_settings(self, map: SkirmishMap, seed: u64, turns: u32) -> io::Result<Self> {
        self.advertise(map, Some(seed), turns)
    }

    /// Preview a skirmish loaded from a shared save, including one saved
    /// before the first turn. Restored placement games use the Mission map
    /// tag because their combat profiles are already in the save.
    pub fn with_saved_settings(self, map: SkirmishMap, turns: u32) -> io::Result<Self> {
        self.advertise(map, None, turns)
    }

    fn advertise(mut self, map: SkirmishMap, seed: Option<u64>, turns: u32) -> io::Result<Self> {
        if self.turn_limit.is_some() || !self.pending.is_empty() || !self.guests.is_empty() {
            return Err(invalid("configure skirmish settings once before admission"));
        }
        let Opening::Fresh(game, checksum) = self.opening else {
            return Err(invalid("recovery cannot advertise skirmish settings"));
        };
        let world = game.world();
        let settings = HostSettings {
            map,
            seed: seed.unwrap_or(0),
            saved_tick: seed.is_none().then_some(world.tick()),
            turns,
            count: self.count,
            host: self.host.0,
            // Reservations and admissions are sampled when the request arrives.
            bots: 0,
            open: 0,
            teams: (0..self.count).map(|id| world.team(Player(id))).collect(),
            fog: world.fog_enabled(),
            design: world.factory_design(),
            factory_slots: world.factory_slots(),
            funds: world.builder_funds().unwrap_or(0),
            terrain: terrain_id(world.land()),
            checksum,
        };
        settings.validate_game(game)?;
        self.turn_limit = Some(turns);
        self.settings = Some(settings);
        Ok(self)
    }

    fn settings_reply(&mut self) -> Option<[u8; settings::REPLY_BYTES]> {
        let open = self.open_slots().fold(0, |mask, id| mask | (1 << id.0));
        let info = self.settings.as_mut()?;
        info.bots = bot_mask(&self.bots);
        info.open = open;
        Some(settings::encode(info))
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
            preview: [0; PREVIEW_BYTES],
            preview_bytes: 0,
            offer: [0; recovery::OFFER],
            offered: 0,
            reply: None,
            replied: 0,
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
            match self.progress(i, now, &greeting, magic) {
                Ok(Progress::Pending) => i += 1,
                Ok(Progress::Query) => {
                    self.pending.remove(i);
                }
                Ok(Progress::Admit(slot)) => {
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

    fn progress(
        &mut self,
        i: usize,
        now: Instant,
        greeting: &[u8; HELLO_BYTES],
        magic: [u8; 4],
    ) -> io::Result<Progress> {
        if !self.pending[i].exchange(greeting, now)? {
            return Ok(Progress::Pending);
        }
        if self.pending[i].input == settings::REQUEST {
            // No slot, recovery offer or READY byte. Freeze the entire reply
            // before the first write even if the socket would block.
            if self.pending[i].reply.is_none() {
                let Some(bytes) = self.settings_reply() else {
                    return Ok(Progress::Query);
                };
                self.pending[i].reply = Some(bytes);
            }
            let pending = &mut self.pending[i];
            let bytes = pending.reply.as_ref().expect("frozen settings");
            return Ok(
                if write_part(&mut pending.stream, bytes, &mut pending.replied)? {
                    Progress::Query
                } else {
                    Progress::Pending
                },
            );
        }
        let pending = &mut self.pending[i];
        // Check the host-controlled slots and turn limit on every preview
        // join. Other guests may have filled open seats since the query.
        let preview = self
            .settings
            .as_ref()
            .filter(|_| pending.input.starts_with(&PREVIEW_JOIN));
        let magic = if preview.is_some() {
            PREVIEW_JOIN
        } else {
            magic
        };
        let (slot, other) = parse_header(&pending.input, self.host, self.host, self.count, magic)?;
        // Consume the complete join before a possible SLOT_TAKEN response.
        // Closing with unread bytes can reset the guest's connection.
        if preview.is_some()
            && !read_part(
                &mut pending.stream,
                &mut pending.preview,
                &mut pending.preview_bytes,
            )?
        {
            return Ok(Progress::Pending);
        }
        match &mut self.opening {
            Opening::Fresh(_, state) => {
                check_guest(&self.bots, slot, &mut pending.stream)?;
                if other != *state {
                    return Err(invalid("different starting state or map"));
                }
                if let Some(settings) = preview {
                    let mut input = pending.preview.as_slice();
                    let turns = u32::from_le_bytes(take(&mut input)?);
                    let bots = u16::from_le_bytes(take(&mut input)?);
                    if turns != settings.turns || bots != bot_mask(&self.bots) {
                        let _ = pending.stream.write_all(&[PREVIEW_CHANGED]);
                        return Err(invalid("different turn limit or bot slots from preview"));
                    }
                }
                pending.stream.set_nonblocking(false)?;
            }
            Opening::Recover(offers) => {
                if !read_part(
                    &mut pending.stream,
                    &mut pending.offer,
                    &mut pending.offered,
                )? {
                    return Ok(Progress::Pending);
                }
                // Drain even a bot or duplicate seat's offer before replying.
                // A failed diagnostic write must not block other guests.
                offers.admit(&mut pending.stream, slot, other, pending.offer)?;
                pending
                    .stream
                    .set_nonblocking(false)
                    .inspect_err(|_| offers.remove(slot))?;
            }
        }
        Ok(Progress::Admit(slot))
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
        let (mut peer, session) = offers.finish(self.guests, self.turn_limit)?;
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
        let mut ready = [READY; 6];
        ready[1..].copy_from_slice(&limit_bytes(self.turn_limit));
        for stream in self.guests.values_mut() {
            stream.write_all(&ready)?;
        }
        let mut peer = Peer::new(Links::Host(self.guests), self.host, session);
        peer.turn_limit = self.turn_limit;
        peer.bots = self.bots;
        Ok(peer)
    }
}

fn bot_mask(bots: &[MachineId]) -> u16 {
    bots.iter().fold(0, |mask, id| mask | (1 << id.0))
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

enum Progress {
    Pending,
    Query,
    Admit(MachineId),
}

struct Pending {
    stream: TcpStream,
    began: Instant,
    sent: usize,
    received: usize,
    input: [u8; HELLO_BYTES],
    preview: [u8; PREVIEW_BYTES],
    preview_bytes: usize,
    offer: Offer,
    offered: usize,
    reply: Option<[u8; settings::REPLY_BYTES]>,
    replied: usize,
}

impl Pending {
    fn exchange(&mut self, output: &[u8; HELLO_BYTES], now: Instant) -> io::Result<bool> {
        if now.saturating_duration_since(self.began) >= TIMEOUT {
            return Err(io::ErrorKind::TimedOut.into());
        }
        if !write_part(&mut self.stream, output, &mut self.sent)? {
            return Ok(false);
        }
        read_part(&mut self.stream, &mut self.input, &mut self.received)
    }
}

fn read_part(stream: &mut TcpStream, bytes: &mut [u8], received: &mut usize) -> io::Result<bool> {
    if *received < bytes.len() {
        match stream.read(&mut bytes[*received..]) {
            Ok(0) => return Err(io::ErrorKind::UnexpectedEof.into()),
            Ok(n) => *received += n,
            Err(e) if retry(&e) => return Ok(false),
            Err(e) => return Err(e),
        }
    }
    Ok(*received == bytes.len())
}

fn write_part(stream: &mut impl Write, bytes: &[u8], sent: &mut usize) -> io::Result<bool> {
    if *sent < bytes.len() {
        match stream.write(&bytes[*sent..]) {
            Ok(0) => return Err(io::ErrorKind::WriteZero.into()),
            Ok(n) => *sent += n,
            Err(e) if retry(&e) => return Ok(false),
            Err(e) => return Err(e),
        }
    }
    Ok(*sent == bytes.len())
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
    use crate::land::Land;
    use crate::peer::tests::{match_for, sockets};
    use std::time::Duration;

    #[test]
    fn advertised_settings_must_match_a_fresh_skirmish() {
        use SkirmishMap::*;
        let host = MachineId(0);
        let mut game = crate::skirmish::start(Land::arena(), None, 12).unwrap();
        for map in [Flat, Basin, Builders] {
            assert!(
                Lobby::new(host, &game)
                    .unwrap()
                    .with_settings(map, 12, 30)
                    .is_err()
            );
        }
        assert!(
            Lobby::new(host, &game)
                .unwrap()
                .with_settings(Arena, 13, 30)
                .is_err()
        );
        assert!(
            Lobby::recovery(host, Recovery::new(&game))
                .unwrap()
                .with_settings(Arena, 12, 30)
                .is_err()
        );
        let tutorial = match_for(2).with_ed_tutorial(&[1, 2]).unwrap();
        assert!(
            Lobby::new(host, &tutorial)
                .unwrap()
                .with_settings(Mission, 42, 30)
                .is_err()
        );
        let builders = crate::skirmish::builders(3, 12).unwrap();
        for map in [Mission, Loose, Builders, Placements] {
            assert!(
                Lobby::new(host, &builders)
                    .unwrap()
                    .with_settings(map, 12, 30)
                    .is_err()
            );
        }
        let lobby = Lobby::new(host, &builders)
            .unwrap()
            .with_bots(&[MachineId(2)])
            .unwrap()
            .with_settings(Basin, 12, 30)
            .unwrap();
        assert!(lobby.open_slots().eq([MachineId(1)]));
        let mut turns = crate::turns::Host::new(2).unwrap();
        game.advance(turns.seal().unwrap()).unwrap();
        assert!(
            Lobby::new(host, &game)
                .unwrap()
                .with_settings(Arena, 12, 30)
                .is_err()
        );
    }

    // An accepted guest hears nothing until the last seat fills. That can
    // take longer than any read timeout meant for a running match.
    #[test]
    #[expect(clippy::disallowed_methods, reason = "Inject a fixed transport clock")]
    fn accepted_guests_outwait_their_read_timeout_for_the_last_seat() {
        let short = Duration::from_millis(400);
        let game = match_for(3);
        for recovering in [false, true] {
            let mut lobby = if recovering {
                Lobby::recovery(MachineId(0), Recovery::new(&game)).unwrap()
            } else {
                Lobby::new(MachineId(0), &game).unwrap()
            };
            let now = Instant::now();
            let mut guests = Vec::new();
            for slot in [1, 2] {
                let (server, client) = sockets();
                client.set_read_timeout(Some(short)).unwrap();
                lobby.enqueue(server, now).unwrap();
                let accepted = &lobby.pending.last().unwrap().stream;
                assert!(socket2::SockRef::from(accepted).keepalive().unwrap());
                guests.push(std::thread::spawn(move || -> io::Result<_> {
                    let game = match_for(3);
                    let (slot, host) = (MachineId(slot), MachineId(0));
                    let mut peer = if recovering {
                        Peer::rejoin(client, slot, host, Recovery::new(&game))?.0
                    } else {
                        Peer::join(client, slot, &game)?
                    };
                    // The running match gets its own limit back.
                    let Links::Guest(stream) = &mut peer.links else {
                        panic!("expected a guest link")
                    };
                    stream.read_timeout()
                }));
                while !lobby.guests.contains_key(&MachineId(slot)) {
                    for result in lobby.poll(now) {
                        result.unwrap();
                    }
                    std::thread::sleep(Duration::from_millis(1));
                }
                if slot == 1 {
                    std::thread::sleep(short * 2);
                    assert!(lobby.remove_disconnected().is_empty());
                }
            }
            let _host = if recovering {
                lobby.resume().unwrap().0
            } else {
                lobby.start().unwrap()
            };
            for guest in guests {
                assert_eq!(guest.join().unwrap().unwrap(), Some(short));
            }
        }
    }

    fn finish_query(lobby: &mut Lobby<'_>, now: Instant) {
        for _ in 0..2000 {
            assert!(lobby.poll(now).is_empty());
            if lobby.pending.is_empty() {
                return;
            }
            std::thread::sleep(Duration::from_millis(1));
        }
        panic!("settings request did not complete");
    }

    #[test]
    #[expect(clippy::disallowed_methods, reason = "Inject a fixed transport clock")]
    fn shared_save_preview_matches_the_exact_local_turn_and_roster() {
        use SkirmishMap::Arena;
        let host = MachineId(0);
        let mut game = crate::skirmish::start_match(Land::arena(), 3, None, 12)
            .unwrap()
            .with_teams(&[8, 1, 8])
            .unwrap()
            .with_fog()
            .unwrap();
        let mut turns = crate::turns::Host::new(3).unwrap();
        game.advance(turns.seal().unwrap()).unwrap();
        let local = Session::restore(Land::arena(), &game.save()).unwrap();
        let mut lobby = Lobby::new(host, &game)
            .unwrap()
            .with_saved_settings(Arena, 75)
            .unwrap()
            .with_bots(&[MachineId(2)])
            .unwrap();
        let now = Instant::now();
        let (server, client) = sockets();
        lobby.enqueue(server, now).unwrap();
        let query = std::thread::spawn(move || settings::query_settings(client));
        finish_query(&mut lobby, now);
        let preview = query.join().unwrap().unwrap();
        assert_eq!(
            (preview.seed, preview.saved_tick),
            (0, Some(game.world().tick()))
        );
        assert_eq!((preview.turns, preview.bots, preview.open), (75, 4, 2));
        assert!(lobby.open_slots().eq([MachineId(1)]));
        assert!(preview.matches(&local));
        for wrong in [
            HostSettings {
                saved_tick: None,
                seed: 12,
                ..preview.clone()
            },
            HostSettings {
                saved_tick: Some(0),
                ..preview.clone()
            },
            HostSettings {
                fog: false,
                ..preview.clone()
            },
            HostSettings {
                teams: Some(vec![8, 1, 1]),
                ..preview.clone()
            },
            HostSettings {
                checksum: preview.checksum ^ 1,
                ..preview.clone()
            },
        ] {
            assert!(!wrong.matches(&local));
        }
        assert!(lobby.with_settings(Arena, 12, 75).is_err());
        assert!(
            Lobby::recovery(host, Recovery::new(&game))
                .unwrap()
                .with_saved_settings(Arena, 75)
                .is_err()
        );
    }

    #[test]
    #[expect(clippy::disallowed_methods, reason = "Inject a fixed transport clock")]
    fn high_factory_assignment_is_independent_of_admission_masks() {
        let game = crate::world::wide_split_opening();
        let host = MachineId(14);
        let mut lobby = Lobby::new(host, &game)
            .unwrap()
            .with_settings(SkirmishMap::Builders, 12, 30)
            .unwrap()
            .with_bots(&[MachineId(13)])
            .unwrap();
        let (server, guest) = sockets();
        let now = Instant::now();
        lobby.enqueue(server, now).unwrap();
        let query = std::thread::spawn(move || settings::query_settings(guest));
        finish_query(&mut lobby, now);
        let info = query.join().unwrap().unwrap();
        assert_eq!((info.host, info.bots, info.open), (14, 0x2000, 0x9fff));
        assert_eq!(info.factory_slots, 0x8000);
        assert!(info.matches(&game));
        assert!(lobby.open_slots().any(|id| id == MachineId(15)));
    }

    #[test]
    fn saved_opening_preserves_factory_assignments_and_rejects_mismatched_sources() {
        use SkirmishMap::*;
        let host = MachineId(0);
        let game = crate::world::split_builder_opening(0b101);
        let preview = Lobby::new(host, &game)
            .unwrap()
            .with_saved_settings(Builders, 50)
            .unwrap()
            .settings
            .unwrap();
        assert_eq!((preview.seed, preview.saved_tick), (0, Some(0)));
        assert_eq!(preview.factory_slots, 0b101);
        assert!(preview.matches(&game));
        assert!(!preview.matches(&crate::world::split_builder_opening(0b011)));
        assert!(
            Lobby::new(host, &game)
                .unwrap()
                .with_saved_settings(Basin, 50)
                .is_err()
        );
        let tutorial = match_for(2).with_ed_tutorial(&[1, 2]).unwrap();
        assert!(
            Lobby::new(host, &tutorial)
                .unwrap()
                .with_saved_settings(Mission, 50)
                .is_err()
        );
    }

    #[test]
    #[expect(clippy::disallowed_methods, reason = "Inject a fixed transport clock")]
    fn placement_preview_checks_profiles_and_keeps_guest_slots_free() {
        use crate::world::{Combat, Pos, Travel, Weapon, World};
        let opening = |damage| {
            let mut world = World::new(Land::flat(16, 16).unwrap(), 42);
            let profile = Combat {
                max_hp: 100,
                max_temperature: 0,
                armor: 0,
                sight: 3,
                travel: Travel::vehicle(2),
                shield: None,
                electronics: None,
                weapon: Some(Weapon {
                    damage,
                    ..Weapon::test_gun()
                }),
            };
            for id in 0..3 {
                let at = Pos {
                    x: 2 + 4 * u16::from(id),
                    y: 7,
                };
                world.spawn_profile(Player(id), at, profile, 100).unwrap();
            }
            Session::new(world, 3).unwrap().with_fog().unwrap()
        };
        let game = opening(25);
        let host = MachineId(2);
        let mut lobby = Lobby::new(host, &game)
            .unwrap()
            .with_settings(SkirmishMap::Placements, 42, 80)
            .unwrap()
            .with_bots(&[MachineId(1)])
            .unwrap();
        let now = Instant::now();
        let (server, client) = sockets();
        lobby.enqueue(server, now).unwrap();
        let query = std::thread::spawn(move || settings::query_settings(client));
        finish_query(&mut lobby, now);
        let preview = query.join().unwrap().unwrap();
        assert_eq!(preview.map, SkirmishMap::Placements);
        assert_eq!((preview.host, preview.bots, preview.open), (2, 2, 1));
        assert_eq!((preview.design, preview.factory_slots), (None, 0));
        assert!(preview.fog && preview.matches(&game));
        assert!(!preview.matches(&opening(26)));
        assert!(lobby.open_slots().eq([MachineId(0)]));
        assert!(
            Lobby::new(host, &game)
                .unwrap()
                .with_saved_settings(SkirmishMap::Placements, 80)
                .is_err()
        );
        let saved = Lobby::new(host, &game)
            .unwrap()
            .with_saved_settings(SkirmishMap::Mission, 80)
            .unwrap()
            .settings
            .unwrap();
        assert!(saved.matches(&game));
        assert!(!saved.matches(&opening(26)));
        assert!(
            Lobby::recovery(host, Recovery::new(&game))
                .unwrap()
                .with_settings(SkirmishMap::Placements, 42, 80)
                .is_err()
        );
    }

    #[test]
    #[expect(clippy::disallowed_methods, reason = "Inject a fixed transport clock")]
    fn builder_preview_keeps_assignments_across_bot_and_guest_admission() {
        let game = crate::world::split_builder_opening(0b101);
        let other = crate::world::split_builder_opening(0b011);
        let host = MachineId(2);
        let guest = MachineId(1);
        let now = Instant::now();
        let mut lobby = Lobby::new(host, &game)
            .unwrap()
            .with_settings(SkirmishMap::Builders, 12, 123)
            .unwrap()
            .with_bots(&[MachineId(0)])
            .unwrap();
        let (server, query) = sockets();
        lobby.enqueue(server, now).unwrap();
        let response = std::thread::spawn(move || settings::query_settings(query));
        finish_query(&mut lobby, now);
        let mut preview = response.join().unwrap().unwrap();
        assert_eq!((preview.bots, preview.open), (0b001, 0b010));
        assert_eq!(preview.factory_slots, 0b101);
        assert_eq!(preview.design, game.world().factory_design());
        assert!(preview.matches(&game));
        assert!(!preview.matches(&other));
        preview.design.as_mut().unwrap()[1] ^= 1;
        assert!(!preview.matches(&game));
        preview.design = game.world().factory_design();
        preview.factory_slots = 0b011;
        assert!(!preview.matches(&game));
        assert!(!preview.matches(&other));

        // A guest using the same vehicle IDs for different seats cannot
        // claim the last slot. The correct opening can still join.
        assert_eq!(
            game.world().factory_design(),
            other.world().factory_design()
        );
        for (opening, accepted) in [(&other, false), (&game, true)] {
            let (server, mut client) = sockets();
            lobby.enqueue(server, now).unwrap();
            let mut request =
                header(guest, host, 3, PREVIEW_JOIN, state_checksum(opening)).to_vec();
            request.extend(preview.turns.to_le_bytes());
            request.extend(preview.bots.to_le_bytes());
            client.write_all(&request).unwrap();
            let result = admission(&mut lobby, now);
            if accepted {
                assert_eq!(result.unwrap(), guest);
                assert_eq!(
                    &lobby.settings_reply().unwrap()[66..],
                    &[0b101, 0, 0x20, 0x4e, 0, 0]
                );
            } else {
                assert!(result.unwrap_err().to_string().contains("starting state"));
                assert!(lobby.open_slots().eq([guest]));
            }
        }
    }

    #[test]
    #[expect(clippy::disallowed_methods, reason = "Inject a fixed transport clock")]
    fn fragmented_query_samples_open_slots_after_a_real_guest_joins() {
        let now = Instant::now();
        let host = MachineId(3);
        let seed = u64::MAX - 7;
        let game = crate::skirmish::start_match(Land::arena(), 4, None, seed)
            .unwrap()
            .with_teams(&[15, 2, 15, 2])
            .unwrap()
            .with_fog()
            .unwrap();
        let mut lobby = Lobby::new(host, &game)
            .unwrap()
            .with_settings(SkirmishMap::Arena, seed, 123)
            .unwrap()
            .with_bots(&[MachineId(2)])
            .unwrap();
        let (server, mut query) = sockets();
        query.set_read_timeout(Some(TIMEOUT)).unwrap();
        lobby.enqueue(server, now).unwrap();
        query.write_all(&settings::REQUEST[..7]).unwrap();
        assert!(lobby.poll(now).is_empty());
        assert!(lobby.open_slots().eq([MachineId(0), MachineId(1)]));
        let mut greeting = [0; HELLO_BYTES];
        query.read_exact(&mut greeting).unwrap();
        let checksum = state_checksum(&game);
        assert_eq!(greeting, header(host, host, 4, *b"M25P", checksum));
        let (server, mut guest) = sockets();
        lobby.enqueue(server, now).unwrap();
        guest
            .write_all(&header(MachineId(0), host, 4, *b"M25P", checksum))
            .unwrap();
        assert_eq!(admission(&mut lobby, now).unwrap(), MachineId(0));
        query.write_all(&settings::REQUEST[7..]).unwrap();
        finish_query(&mut lobby, now);
        let mut reply = [0; settings::REPLY_BYTES];
        query.read_exact(&mut reply).unwrap();
        assert_eq!(
            reply,
            settings::encode(&HostSettings {
                map: SkirmishMap::Arena,
                seed,
                saved_tick: None,
                turns: 123,
                count: 4,
                host: 3,
                bots: 0b0100,
                open: 0b0010,
                teams: Some(vec![15, 2, 15, 2]),
                fog: true,
                design: None,
                factory_slots: 0,
                funds: 0,
                terrain: terrain_id(game.world().land()),
                checksum,
            })
        );
        assert_eq!(query.read(&mut [0]).unwrap(), 0);
        assert!(lobby.open_slots().eq([MachineId(1)]));
        assert!(lobby.remove_disconnected().is_empty());
        assert!(lobby.start().is_err());
    }

    #[test]
    #[expect(clippy::disallowed_methods, reason = "Inject a fixed transport clock")]
    fn partial_reply_keeps_one_roster_and_the_original_deadline() {
        let now = Instant::now();
        let host = MachineId(0);
        let game = match_for(3);
        let mut lobby = Lobby::new(host, &game)
            .unwrap()
            .with_settings(SkirmishMap::Loose, 42, 99)
            .unwrap();
        let frozen = lobby.settings_reply().unwrap();
        // Model two sockets paused after a short write. A real loopback
        // socket can normally buffer the entire message in one call.
        let mut paused = |began| {
            let (server, client) = sockets();
            client.set_read_timeout(Some(TIMEOUT)).unwrap();
            lobby.enqueue(server, began).unwrap();
            let pending = lobby.pending.last_mut().unwrap();
            pending.input = settings::REQUEST;
            pending.sent = HELLO_BYTES;
            pending.received = HELLO_BYTES;
            pending.reply = Some(frozen);
            let mut prefix = [0; 7];
            assert!(
                !write_part(&mut prefix.as_mut_slice(), &frozen, &mut pending.replied).unwrap()
            );
            assert_eq!(prefix, frozen[..7]);
            client
        };
        let mut expired = paused(now);
        let mut query = paused(now + Duration::from_secs(1));
        let (server, mut guest) = sockets();
        guest
            .write_all(&header(
                MachineId(1),
                host,
                3,
                *b"M25P",
                state_checksum(&game),
            ))
            .unwrap();
        lobby.admit(server).unwrap();
        assert_ne!(lobby.settings_reply().unwrap(), frozen);
        let mut results = lobby.poll(now + TIMEOUT);
        assert_eq!(results.len(), 1);
        assert_eq!(
            results.pop().unwrap().unwrap_err().kind(),
            io::ErrorKind::TimedOut
        );
        finish_query(&mut lobby, now + TIMEOUT);
        assert_eq!(expired.read(&mut [0]).unwrap(), 0);
        let mut rest = Vec::new();
        query.read_to_end(&mut rest).unwrap();
        assert_eq!(rest, frozen[7..]);
        assert!(lobby.open_slots().eq([MachineId(2)]));
    }

    #[test]
    #[expect(clippy::disallowed_methods, reason = "Inject a fixed transport clock")]
    fn recovery_and_unadvertised_lobbies_send_no_settings() {
        let now = Instant::now();
        let game = match_for(2);
        let host = MachineId(0);
        for mut lobby in [
            Lobby::new(host, &game).unwrap(),
            Lobby::recovery(host, Recovery::new(&game)).unwrap(),
        ] {
            let (server, mut query) = sockets();
            query.set_read_timeout(Some(TIMEOUT)).unwrap();
            lobby.enqueue(server, now).unwrap();
            query.write_all(&settings::REQUEST).unwrap();
            finish_query(&mut lobby, now);
            let mut bytes = Vec::new();
            query.read_to_end(&mut bytes).unwrap();
            assert_eq!(bytes.len(), HELLO_BYTES);
            assert!(lobby.open_slots().eq([MachineId(1)]));
        }
    }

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
    fn preview_join_requires_the_original_state_limit_and_bot_mask() {
        let game = match_for(3);
        let host = MachineId(0);
        let guest = MachineId(1);
        let checksum = state_checksum(&game);
        let turns = 0x0102_0304u32;
        let now = Instant::now();
        let mut lobby = Lobby::new(host, &game)
            .unwrap()
            .with_settings(SkirmishMap::Loose, 42, turns)
            .unwrap()
            .with_bots(&[MachineId(2)])
            .unwrap();
        let join = |state| header(guest, host, 3, PREVIEW_JOIN, state);
        let bots = 1u16 << 2;

        for (state, limit, mask, reason) in [
            (checksum, turns.swap_bytes(), bots, "turn limit"),
            (checksum ^ 1, turns, bots, "starting state"),
            (checksum, turns, 0, "bot slots"),
            (checksum, turns, bots.swap_bytes(), "bot slots"),
        ] {
            let (server, mut client) = sockets();
            lobby.enqueue(server, now).unwrap();
            let mut request = join(state).to_vec();
            request.extend(limit.to_le_bytes());
            request.extend(mask.to_le_bytes());
            client.write_all(&request).unwrap();
            let error = admission(&mut lobby, now).unwrap_err();
            assert!(error.to_string().contains(reason), "{error}");
            assert!(lobby.open_slots().eq([guest]));
        }

        let (server, mut client) = sockets();
        client.set_read_timeout(Some(TIMEOUT)).unwrap();
        lobby.enqueue(server, now).unwrap();
        client.write_all(&join(checksum)).unwrap();
        let fields = turns.to_le_bytes().into_iter().chain(bots.to_le_bytes());
        for (i, byte) in fields.enumerate() {
            assert!(lobby.poll(now).is_empty());
            assert!(lobby.open_slots().eq([guest]));
            assert_eq!(lobby.pending[0].preview_bytes, i);
            client.write_all(&[byte]).unwrap();
            if i + 1 < PREVIEW_BYTES {
                for _ in 0..2000 {
                    assert!(lobby.poll(now).is_empty());
                    if lobby.pending[0].preview_bytes > i {
                        break;
                    }
                    std::thread::sleep(Duration::from_millis(1));
                }
            }
        }
        assert_eq!(admission(&mut lobby, now).unwrap(), guest);
        assert!(lobby.remove_disconnected().is_empty());
        let _peer = lobby.start().unwrap();
        let mut response = [0; HELLO_BYTES + 1];
        client.read_exact(&mut response).unwrap();
        assert_eq!(
            response[..HELLO_BYTES],
            header(host, host, 3, *b"M25P", checksum)
        );
        assert_eq!(response[HELLO_BYTES], READY);
        assert_eq!(crate::peer::read_limit(&mut client).unwrap(), Some(turns));
    }

    #[test]
    #[expect(clippy::disallowed_methods, reason = "Inject a fixed transport clock")]
    fn changed_bot_seats_require_a_fresh_preview_but_other_guests_can_join() {
        let game = match_for(4);
        let now = Instant::now();
        let host = MachineId(0);
        let guest = MachineId(2);
        let lobby_for = |bot| {
            Lobby::new(host, &game)
                .unwrap()
                .with_bots(&[MachineId(bot)])
                .unwrap()
                .with_settings(SkirmishMap::Loose, 42, 50)
                .unwrap()
        };
        let fetch = |lobby: &mut Lobby<'_>| {
            let (server, client) = sockets();
            lobby.enqueue(server, now).unwrap();
            let query = std::thread::spawn(move || settings::query_settings(client));
            finish_query(lobby, now);
            query.join().unwrap().unwrap()
        };
        let join = |lobby: &mut Lobby<'_>, preview: HostSettings| {
            let (server, client) = sockets();
            lobby.enqueue(server, now).unwrap();
            let opening = game.fork();
            std::thread::spawn(move || {
                Peer::join_preview(client, guest, host, &opening, preview.turns, preview.bots)
            })
        };
        let old = fetch(&mut lobby_for(1));
        assert_eq!(old.open, 0b1100);
        // The replacement lobby has the same number of bots and P2 is
        // still available. No settings query has yet reached this lobby.
        let mut lobby = lobby_for(3);
        let stale = join(&mut lobby, old);
        assert!(
            admission(&mut lobby, now)
                .unwrap_err()
                .to_string()
                .contains("bot slots")
        );
        let error = stale.join().unwrap().err().unwrap();
        assert!(
            error.to_string().contains("Refresh host settings"),
            "{error}"
        );
        assert!(lobby.open_slots().eq([MachineId(1), guest]));

        let fresh = fetch(&mut lobby);
        assert_eq!(fresh.open, 0b0110);
        let (server, mut other) = sockets();
        other
            .write_all(&header(
                MachineId(1),
                host,
                4,
                *b"M25P",
                state_checksum(&game),
            ))
            .unwrap();
        assert_eq!(lobby.admit(server).unwrap(), MachineId(1));
        let retry = join(&mut lobby, fresh);
        assert_eq!(admission(&mut lobby, now).unwrap(), guest);
        let owner = lobby.start().unwrap();
        assert_eq!(owner.bots, [MachineId(3)]);
        assert_eq!(retry.join().unwrap().unwrap().machine, guest);
    }

    #[test]
    #[expect(clippy::disallowed_methods, reason = "Inject a fixed transport clock")]
    fn preview_join_needs_an_advertisement_and_cannot_extend_the_deadline() {
        let game = match_for(2);
        let host = MachineId(0);
        let guest = MachineId(1);
        let now = Instant::now();
        let join = header(guest, host, 2, PREVIEW_JOIN, state_checksum(&game));
        for mut lobby in [
            Lobby::new(host, &game).unwrap(),
            Lobby::recovery(host, Recovery::new(&game)).unwrap(),
        ] {
            let (server, mut client) = sockets();
            lobby.enqueue(server, now).unwrap();
            client.write_all(&join).unwrap();
            assert_eq!(
                admission(&mut lobby, now).unwrap_err().kind(),
                io::ErrorKind::InvalidData
            );
            assert!(lobby.open_slots().eq([guest]));
        }
        let mut lobby = Lobby::new(host, &game)
            .unwrap()
            .with_settings(SkirmishMap::Mission, 42, 99)
            .unwrap();
        // The legacy limit-only preview must not bypass the roster check.
        let (server, mut legacy) = sockets();
        lobby.enqueue(server, now).unwrap();
        let mut old = header(guest, host, 2, *b"M25J", state_checksum(&game)).to_vec();
        old.extend(99u32.to_le_bytes());
        legacy.write_all(&old).unwrap();
        let error = admission(&mut lobby, now).unwrap_err();
        assert!(error.to_string().contains("peer protocol"), "{error}");
        assert!(lobby.open_slots().eq([guest]));

        let (server, mut client) = sockets();
        lobby.enqueue(server, now).unwrap();
        client.write_all(&join).unwrap();
        client.write_all(&[99, 0, 0, 0, 0]).unwrap();
        let almost = now + TIMEOUT - Duration::from_millis(1);
        for _ in 0..2000 {
            assert!(lobby.poll(almost).is_empty());
            if lobby.pending[0].preview_bytes == 5 {
                break;
            }
            std::thread::sleep(Duration::from_millis(1));
        }
        assert_eq!(lobby.pending[0].preview_bytes, 5);
        client.write_all(&[0]).unwrap();
        let mut result = lobby.poll(now + TIMEOUT);
        assert_eq!(
            result.pop().unwrap().unwrap_err().kind(),
            io::ErrorKind::TimedOut
        );
        assert!(lobby.open_slots().eq([guest]));
    }

    #[test]
    #[expect(clippy::disallowed_methods, reason = "Inject a fixed transport clock")]
    fn bot_headers_never_reserve_a_seat_or_hold_up_another_guest() {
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
            if magic == recovery::MAGIC {
                // A recovering guest sends its offer after the header.
                // Leave this one incomplete while a real guest joins.
                assert!(lobby.poll(now).is_empty());
                assert_eq!(lobby.pending.len(), 1);
            } else {
                let error = admission(&mut lobby, now).unwrap_err();
                assert!(error.to_string().contains("bot"));
                assert!(lobby.pending.is_empty());
            }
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
        assert_eq!(crate::peer::read_limit(&mut client).unwrap(), None);
    }
}
