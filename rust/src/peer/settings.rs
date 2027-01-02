//! A preview uses a separate connection and never requests a player slot.
//! Only the map type and fingerprints travel. Paths and assets stay local.
use super::{
    HELLO_BYTES, MachineId, Session, invalid, parse_header, recovery, state_checksum, take,
};
use crate::land::Land;
use crate::objective::Objective;
use crate::session::{TICKS_PER_TURN, terrain_id};
use crate::world::{BUILDER_FUNDS, Player};
use std::io::{self, Read, Write};
use std::net::TcpStream;
use std::time::{Duration, Instant};

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u8)]
pub enum SkirmishMap {
    Flat = 0,
    Arena = 1,
    Basin = 2,
    Loose = 3,
    Mission = 4,
    Builders = 5,
    Placements = 6,
}

/// An advisory snapshot. A normal join still checks the game and claims a slot.
#[derive(Clone, Debug, Eq, PartialEq)]
pub struct HostSettings {
    pub map: SkirmishMap,
    /// Initial seed for a new game. Zero for a shared save.
    pub seed: u64,
    /// Some(0) is a shared opening save, distinct from a new game.
    pub saved_tick: Option<u64>,
    pub turns: u32,
    pub count: u8,
    pub host: u8,
    /// Bit n reserves slot n for a host-controlled bot.
    pub bots: u16,
    /// Bit n means guest slot n was open when the reply was prepared.
    pub open: u16,
    pub teams: Option<Vec<u8>>,
    pub fog: bool,
    pub design: Option<[u32; 2]>,
    /// Opening assignment, unchanged by later factory switches. Zero
    /// applies the same design to all slots.
    pub factory_slots: u16,
    /// Opening balance with installed builders, zero on other maps.
    pub funds: u32,
    pub terrain: u64,
    pub checksum: u64,
}

impl HostSettings {
    fn valid_factory_slots(&self, participants: u16) -> bool {
        if self.map != SkirmishMap::Builders {
            return self.design.is_none() && self.factory_slots == 0;
        }
        // Builder slots are contiguous from zero. The all-slots mask
        // would encode a uniform design a second way.
        self.factory_slots == 0 || self.design.is_some() && self.factory_slots < participants
    }

    fn validate(&self) -> io::Result<()> {
        let count = self.count;
        if !(2..=16).contains(&count)
            || self.host >= count
            || self.map == SkirmishMap::Basin && count > 4
        {
            return Err(invalid("invalid host or player count in preview"));
        }
        // All seats may have been claimed since the query started, but
        // bots must leave a guest seat.
        let participants = u16::MAX >> (16 - count);
        let guests = participants & !(1 << self.host);
        if (self.bots | self.open) & !guests != 0
            || self.bots & self.open != 0
            || self.bots == guests
        {
            return Err(invalid("invalid host, bot or open slot mask"));
        }
        if let Some(tick) = self.saved_tick
            && (self.seed != 0
                || self.map == SkirmishMap::Placements
                || !tick.is_multiple_of(TICKS_PER_TURN as u64)
                || tick > u64::from(u32::MAX) * TICKS_PER_TURN as u64)
        {
            return Err(invalid("invalid shared save in preview"));
        }
        if !self.valid_factory_slots(participants)
            || self
                .design
                .is_some_and(|[hull, gun]| hull >> 16 == gun >> 16)
        {
            return Err(invalid("invalid factory design or slot mask in preview"));
        }
        let builders = self.map == SkirmishMap::Builders;
        if builders != BUILDER_FUNDS.contains(&self.funds) || !builders && self.funds != 0 {
            return Err(invalid("invalid starting credits in preview"));
        }
        if let Some(ids) = &self.teams
            && (ids.len() != usize::from(count)
                || ids.iter().any(|&id| id >= 16)
                || ids.iter().all(|&id| id == ids[0]))
        {
            return Err(invalid("invalid skirmish teams in preview"));
        }
        Ok(())
    }

    pub(super) fn validate_game(&self, game: &Session) -> io::Result<()> {
        self.validate()?;
        let world = game.world();
        if game.objective() != Objective::None
            || game.next_sequences().len() != usize::from(self.count)
            || world.players().count() != usize::from(self.count)
            || world.tick() != self.saved_tick.unwrap_or(0)
        {
            return Err(invalid("skirmish or tick differs from preview"));
        }
        // A fresh opening has made no random draws. A save carries its RNG state.
        if self.saved_tick.is_none()
            && world.random_state() != (self.seed ^ (self.seed >> 32)) as u32
        {
            return Err(invalid("seed differs from opening skirmish"));
        }
        let land = world.land();
        let matches = match self.map {
            SkirmishMap::Flat => {
                world.generic_skirmish()
                    && land == &Land::flat(32, 16).expect("flat map dimensions")
            }
            SkirmishMap::Arena => world.generic_skirmish() && land == &Land::arena(),
            SkirmishMap::Basin => {
                world.builder_skirmish() && world.factory_race().is_none() && land == &Land::basin()
            }
            SkirmishMap::Builders => world.builder_skirmish() && world.factory_race() == Some(2),
            SkirmishMap::Loose | SkirmishMap::Mission | SkirmishMap::Placements => {
                world.generic_skirmish()
            }
        };
        if !matches {
            return Err(invalid("map differs from skirmish"));
        }
        Ok(())
    }

    /// Compare the local opening or shared save before attempting admission.
    pub fn matches(&self, session: &Session) -> bool {
        let world = session.world();
        self.validate_game(session).is_ok()
            && self.fog == world.fog_enabled()
            && self.teams == (0..self.count).map(|id| world.team(Player(id))).collect()
            && self.factory_slots == world.factory_slots()
            && self.funds == world.builder_funds().unwrap_or(0)
            && self.design == world.factory_design()
            && self.terrain == terrain_id(world.land())
            && self.checksum == state_checksum(session)
    }
}

// A normal hello's length lets older hosts reject the request immediately.
const FORMAT: [u8; 6] = *b"M25I\x03\x00";
pub(super) const REQUEST: [u8; HELLO_BYTES] = {
    let mut bytes = [0; HELLO_BYTES];
    bytes.split_at_mut(FORMAT.len()).0.copy_from_slice(&FORMAT);
    bytes
};
const FOG: u8 = 1;
const TEAMS: u8 = 2;
const DESIGN: u8 = 4;
const SAVED: u8 = 8;
// Version 2 keeps the full team table and appends a little-endian seat
// mask. The old four assignment bits in the flags byte must stay clear.
// Version 3 adds the opening balance.
pub(super) const REPLY_BYTES: usize = 72;

pub(super) fn encode(settings: &HostSettings) -> [u8; REPLY_BYTES] {
    let mut bytes = [0; REPLY_BYTES];
    if settings.validate().is_err() {
        return bytes;
    }
    bytes[..6].copy_from_slice(&FORMAT);
    bytes[6] = settings.map as u8;
    bytes[7] = u8::from(settings.fog);
    bytes[8] = settings.count;
    bytes[9] = settings.host;
    bytes[10..12].copy_from_slice(&settings.bots.to_le_bytes());
    bytes[12..14].copy_from_slice(&settings.open.to_le_bytes());
    // Saves carry the exact PRNG state locally. Reuse the seed field.
    let value = if let Some(tick) = settings.saved_tick {
        bytes[7] |= SAVED;
        tick
    } else {
        settings.seed
    };
    bytes[14..22].copy_from_slice(&value.to_le_bytes());
    bytes[22..26].copy_from_slice(&settings.turns.to_le_bytes());
    bytes[26..34].copy_from_slice(&settings.terrain.to_le_bytes());
    bytes[34..42].copy_from_slice(&settings.checksum.to_le_bytes());
    if let Some([hull, gun]) = settings.design {
        bytes[7] |= DESIGN;
        bytes[42..46].copy_from_slice(&hull.to_le_bytes());
        bytes[46..50].copy_from_slice(&gun.to_le_bytes());
    }
    if let Some(teams) = &settings.teams {
        bytes[7] |= TEAMS;
        bytes[50..50 + teams.len()].copy_from_slice(teams);
    }
    bytes[66..68].copy_from_slice(&settings.factory_slots.to_le_bytes());
    bytes[68..].copy_from_slice(&settings.funds.to_le_bytes());
    bytes
}

fn greeting(hello: &[u8; HELLO_BYTES]) -> io::Result<(u8, u8, u64)> {
    if hello[..4] == recovery::MAGIC {
        return Err(io::Error::new(
            io::ErrorKind::Unsupported,
            "recovery lobbies do not support settings previews",
        ));
    }
    let count = hello[7];
    let host = hello[8];
    if !(2..=16).contains(&count) || host >= count {
        return Err(invalid("invalid host or player count in greeting"));
    }
    // Check the host side of the regular handshake. This guest ID is
    // only for parse_header's role check and never goes on the wire.
    let guest = MachineId(u8::from(host == 0));
    let (_, checksum) = parse_header(hello, guest, MachineId(host), count, *b"M25P")?;
    Ok((count, host, checksum))
}

fn decode(reply: &[u8; REPLY_BYTES], hello: (u8, u8, u64)) -> io::Result<HostSettings> {
    let mut input = reply.as_slice();
    if take(&mut input)? != FORMAT {
        return Err(unsupported());
    }
    let [map, flags, count, host] = take(&mut input)?;
    if flags & !(FOG | TEAMS | DESIGN | SAVED) != 0 {
        return Err(invalid("unknown flags in skirmish preview"));
    }
    let map = match map {
        0 => SkirmishMap::Flat,
        1 => SkirmishMap::Arena,
        2 => SkirmishMap::Basin,
        3 => SkirmishMap::Loose,
        4 => SkirmishMap::Mission,
        5 => SkirmishMap::Builders,
        6 => SkirmishMap::Placements,
        _ => return Err(invalid("unknown skirmish map")),
    };
    let bots = u16::from_le_bytes(take(&mut input)?);
    let open = u16::from_le_bytes(take(&mut input)?);
    let value = u64::from_le_bytes(take(&mut input)?);
    let turns = u32::from_le_bytes(take(&mut input)?);
    let terrain = u64::from_le_bytes(take(&mut input)?);
    let checksum = u64::from_le_bytes(take(&mut input)?);
    if (count, host, checksum) != hello {
        return Err(invalid("settings disagree with the host greeting"));
    }
    let hull = u32::from_le_bytes(take(&mut input)?);
    let gun = u32::from_le_bytes(take(&mut input)?);
    let design = if flags & DESIGN != 0 {
        Some([hull, gun])
    } else {
        if hull != 0 || gun != 0 {
            return Err(invalid("unexpected factory design in preview"));
        }
        None
    };
    let used = if flags & TEAMS != 0 {
        usize::from(count)
    } else {
        0
    };
    let teams = take::<16>(&mut input)?;
    let factory_slots = u16::from_le_bytes(take(&mut input)?);
    let funds = u32::from_le_bytes(take(&mut input)?);
    let (ids, padding) = teams
        .split_at_checked(used)
        .ok_or_else(|| invalid("too many teams in preview"))?;
    if padding.iter().any(|&byte| byte != 0) {
        return Err(invalid("invalid skirmish teams in preview"));
    }
    let settings = HostSettings {
        map,
        seed: if flags & SAVED == 0 { value } else { 0 },
        saved_tick: (flags & SAVED != 0).then_some(value),
        turns,
        count,
        host,
        bots,
        open,
        teams: (used != 0).then(|| ids.to_vec()),
        fog: flags & FOG != 0,
        design,
        factory_slots,
        funds,
        terrain,
        checksum,
    };
    settings.validate()?;
    Ok(settings)
}

fn unsupported() -> io::Error {
    io::Error::new(
        io::ErrorKind::Unsupported,
        "host does not offer a skirmish settings preview",
    )
}

const TIMEOUT: Duration = Duration::from_secs(4);

fn remaining(start: Instant) -> io::Result<Duration> {
    TIMEOUT
        .checked_sub(start.elapsed())
        .filter(|left| !left.is_zero())
        .ok_or_else(|| io::ErrorKind::TimedOut.into())
}

// Refresh the socket timeout after every partial operation. A peer sending
// one byte at a time cannot renew the budget for the whole exchange.
fn transfer(
    start: Instant,
    length: usize,
    mut step: impl FnMut(usize, Duration) -> io::Result<usize>,
) -> io::Result<()> {
    let mut done = 0;
    while done < length {
        match step(done, remaining(start)?) {
            Ok(0) => return Err(unsupported()),
            Ok(n) => done += n,
            Err(e) if e.kind() == io::ErrorKind::Interrupted => continue,
            Err(e) if e.kind() == io::ErrorKind::WouldBlock => {
                return Err(io::ErrorKind::TimedOut.into());
            }
            Err(e)
                if matches!(
                    e.kind(),
                    io::ErrorKind::ConnectionReset | io::ErrorKind::BrokenPipe
                ) =>
            {
                return Err(unsupported());
            }
            Err(e) => return Err(e),
        }
    }
    remaining(start)?;
    Ok(())
}

/// Query one connected socket. The preview never joins the game or reserves
/// a slot. The caller must make a new connection to play.
#[expect(
    clippy::disallowed_methods,
    reason = "Wall time bounds preview I/O only and never enters the simulation"
)]
pub fn query_settings(mut stream: TcpStream) -> io::Result<HostSettings> {
    let start = Instant::now();
    stream.set_nonblocking(false)?;
    let mut hello = [0; HELLO_BYTES];
    transfer(start, hello.len(), |n, timeout| {
        stream.set_read_timeout(Some(timeout))?;
        stream.read(&mut hello[n..])
    })?;
    let hello = greeting(&hello)?;
    transfer(start, REQUEST.len(), |n, timeout| {
        stream.set_write_timeout(Some(timeout))?;
        stream.write(&REQUEST[n..])
    })?;
    let mut reply = [0; REPLY_BYTES];
    transfer(start, reply.len(), |n, timeout| {
        stream.set_read_timeout(Some(timeout))?;
        stream.read(&mut reply[n..])
    })?;
    decode(&reply, hello)
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::peer::{
        header,
        tests::{match_for, sockets},
    };

    fn sample() -> HostSettings {
        HostSettings {
            map: SkirmishMap::Builders,
            seed: 0x0123_4567_89ab_cdef,
            saved_tick: None,
            turns: 0x1234_5678,
            count: 4,
            host: 2,
            bots: 1,
            open: 8,
            teams: Some(vec![15, 0, 15, 2]),
            fog: true,
            design: Some([0x1234_0000, 0x5678_0001]),
            factory_slots: 0,
            funds: 20_000,
            terrain: 0x4532_1234_5678_9abc,
            checksum: 0xfedc_ba98_7654_3210,
        }
    }

    fn hello(s: &HostSettings) -> [u8; HELLO_BYTES] {
        let host = MachineId(s.host);
        header(host, host, s.count, *b"M25P", s.checksum)
    }

    #[test]
    fn settings_use_fixed_little_endian_fields_and_zero_padding() {
        let mut s = sample();
        let bytes = encode(&s);
        assert_eq!(&REQUEST[..6], b"M25I\x03\0");
        assert!(REQUEST[6..].iter().all(|&b| b == 0));
        assert_eq!(&bytes[6..14], &[5, 7, 4, 2, 1, 0, 8, 0]);
        assert_eq!(
            &bytes[14..22],
            &[0xef, 0xcd, 0xab, 0x89, 0x67, 0x45, 0x23, 1]
        );
        assert_eq!(&bytes[42..50], &[0, 0, 0x34, 0x12, 1, 0, 0x78, 0x56]);
        assert_eq!(&bytes[50..54], &[15, 0, 15, 2]);
        assert_eq!(&bytes[54..68], &[0; 14]);
        assert_eq!(&bytes[68..], &[0x20, 0x4e, 0, 0]);
        assert_eq!(decode(&bytes, greeting(&hello(&s)).unwrap()).unwrap(), s);
        s.design = None;
        s.teams = None;
        s.fog = false;
        s.open = 0;
        s.turns = 0;
        for (tag, map) in [
            (0, SkirmishMap::Flat),
            (1, SkirmishMap::Arena),
            (2, SkirmishMap::Basin),
            (3, SkirmishMap::Loose),
            (4, SkirmishMap::Mission),
            (5, SkirmishMap::Builders),
            (6, SkirmishMap::Placements),
        ] {
            s.map = map;
            // Only installed builders have a balance to agree on.
            let builders = map == SkirmishMap::Builders;
            s.funds = if builders { 0 } else { 20_000 };
            assert_eq!(encode(&s), [0; REPLY_BYTES]);
            s.funds = if builders { 100_000 } else { 0 };
            let bytes = encode(&s);
            assert_eq!(bytes[6], tag);
            assert_eq!(&bytes[42..68], &[0; 26]);
            assert_eq!(&bytes[68..], &s.funds.to_le_bytes());
            assert_eq!(decode(&bytes, greeting(&hello(&s)).unwrap()).unwrap(), s);
        }
        s.count = 16;
        s.host = 15;
        s.bots = 0x3fff;
        s.open = 0x4000;
        s.teams = Some((0..16).collect());
        assert_eq!(
            decode(&encode(&s), greeting(&hello(&s)).unwrap()).unwrap(),
            s
        );
        s.map = SkirmishMap::Basin;
        assert!(decode(&encode(&s), greeting(&hello(&s)).unwrap()).is_err());
    }

    #[test]
    fn installed_builder_previews_keep_all_sixteen_seats_across_a_save() {
        use crate::turns::Host;
        let teams: Vec<_> = (0..16).rev().collect();
        let mut game = crate::world::wide_split_opening()
            .with_teams(&teams)
            .unwrap();
        let mut info = HostSettings {
            seed: 12,
            count: 16,
            host: 15,
            bots: 0x4000,
            open: 0x3fff,
            teams: Some(teams),
            fog: false,
            design: game.world().factory_design(),
            factory_slots: 0x8000,
            terrain: terrain_id(game.world().land()),
            checksum: state_checksum(&game),
            ..sample()
        };
        for saved in [false, true] {
            if saved {
                game.advance(Host::new(16).unwrap().seal().unwrap())
                    .unwrap();
                game = Session::restore(game.world().land().clone(), &game.save()).unwrap();
                info.saved_tick = Some(game.world().tick());
                info.seed = 0;
                info.checksum = state_checksum(&game);
            }
            let expected = greeting(&hello(&info)).unwrap();
            let mut bytes = encode(&info);
            assert_eq!(&bytes[64..68], &[1, 0, 0, 0x80]);
            let decoded = decode(&bytes, expected).unwrap();
            assert_eq!(decoded, info);
            assert!(decoded.matches(&game));
            // Losing the high byte would silently select a uniform design.
            bytes[67] = 0;
            assert!(!decode(&bytes, expected).unwrap().matches(&game));
            bytes[6] = SkirmishMap::Basin as u8;
            bytes[7] &= !DESIGN;
            bytes[42..50].fill(0);
            assert!(decode(&bytes, expected).is_err());
        }
    }

    #[test]
    fn saved_previews_reuse_the_seed_field_only_for_valid_turn_boundaries() {
        let mut s = HostSettings {
            seed: 0,
            saved_tick: Some(0),
            factory_slots: 0b1010,
            ..sample()
        };
        let expected = greeting(&hello(&s)).unwrap();
        let last = u64::from(u32::MAX) * TICKS_PER_TURN as u64;
        for tick in [0, 15, last] {
            s.saved_tick = Some(tick);
            let bytes = encode(&s);
            assert_eq!(bytes[7], 0x0f);
            assert_eq!(&bytes[66..68], &[0b1010, 0]);
            assert_eq!(&bytes[14..22], &tick.to_le_bytes());
            assert_eq!(decode(&bytes, expected).unwrap(), s);
        }

        let mut bytes = encode(&s);
        for tick in [1, last + TICKS_PER_TURN as u64, u64::MAX] {
            bytes[14..22].copy_from_slice(&tick.to_le_bytes());
            assert!(decode(&bytes, expected).is_err());
            s.saved_tick = Some(tick);
            assert_eq!(encode(&s), [0; REPLY_BYTES]);
        }
        s.saved_tick = Some(0);
        s.seed = 1;
        assert_eq!(encode(&s), [0; REPLY_BYTES]);
        s.seed = 0;
        s.factory_slots = 0;
        s.design = None;
        s.funds = 0;
        s.map = SkirmishMap::Mission;
        let mut bytes = encode(&s);
        assert_eq!(decode(&bytes, expected).unwrap(), s);
        bytes[6] = SkirmishMap::Placements as u8;
        assert!(decode(&bytes, expected).is_err());
        s.map = SkirmishMap::Placements;
        assert_eq!(encode(&s), [0; REPLY_BYTES]);
    }

    #[test]
    fn factory_mask_accepts_only_canonical_builder_assignments() {
        for count in 2..=16 {
            let base = HostSettings {
                count,
                host: 0,
                bots: 0,
                open: 2,
                teams: None,
                ..sample()
            };
            let expected = greeting(&hello(&base)).unwrap();
            let uniform = encode(&base);
            // Exercise each bit on both sides of the participant boundary,
            // including the alternate encoding of a uniform design.
            let all = ((1u32 << count) - 1) as u16;
            let masks =
                (0..16)
                    .map(|bit| 1u16 << bit)
                    .chain([0, 0x00ff, 0x8102, all - 1, all, u16::MAX]);
            for mask in masks {
                let mut bytes = uniform;
                bytes[66..68].copy_from_slice(&mask.to_le_bytes());
                let mut settings = base.clone();
                settings.factory_slots = mask;
                let decoded = decode(&bytes, expected);
                if mask & !all != 0 || mask == all {
                    assert!(decoded.is_err(), "{count} players, mask {mask}");
                    assert_eq!(encode(&settings), [0; REPLY_BYTES]);
                } else {
                    assert_eq!(decoded.unwrap(), settings);
                    assert_eq!(encode(&settings), bytes);
                }
            }
        }

        let mut settings = sample();
        let expected = greeting(&hello(&settings)).unwrap();
        settings.factory_slots = 0x10;
        assert_eq!(encode(&settings), [0; REPLY_BYTES]);
        settings.factory_slots = 0b1010;
        let mut bytes = encode(&settings);
        assert_eq!(bytes[7], FOG | TEAMS | DESIGN);
        assert_eq!(&bytes[66..68], &[0b1010, 0]);
        assert_eq!(decode(&bytes, expected).unwrap(), settings);
        bytes[7] |= SAVED; // The sample seed exceeds the last possible saved tick.
        assert!(decode(&bytes, expected).is_err());
        for map in [
            SkirmishMap::Builders,
            SkirmishMap::Basin,
            SkirmishMap::Mission,
            SkirmishMap::Placements,
        ] {
            let mut bytes = encode(&sample());
            bytes[6] = map as u8;
            bytes[7] = FOG | TEAMS;
            bytes[42..50].fill(0);
            bytes[66] = 1;
            assert!(decode(&bytes, expected).is_err());
        }
    }

    #[test]
    fn placement_preview_keeps_the_header_and_rejects_factory_designs() {
        let mut settings = sample();
        let expected = greeting(&hello(&settings)).unwrap();
        let mut bytes = encode(&settings);
        bytes[6] = 6;
        assert!(decode(&bytes, expected).is_err());
        settings.map = SkirmishMap::Placements;
        assert_eq!(encode(&settings), [0; REPLY_BYTES]);
        settings.design = None;
        assert_eq!(encode(&settings), [0; REPLY_BYTES]);
        settings.funds = 0;
        let mut bytes = encode(&settings);
        assert_eq!(bytes.len(), 72);
        assert_eq!(&bytes[..7], b"M25I\x03\0\x06");
        assert_eq!(decode(&bytes, expected).unwrap(), settings);
        bytes[6] = 7;
        assert!(decode(&bytes, expected).is_err());
    }

    #[test]
    fn rejects_invalid_greetings_and_inconsistent_previews() {
        let s = sample();
        for (offset, value) in [(0, 0), (6, 1), (7, 0), (7, 1), (7, 17), (8, 4)] {
            let mut bytes = hello(&s);
            bytes[offset] = value;
            assert!(greeting(&bytes).is_err(), "{offset} = {value}");
        }
        for offset in [4, 9] {
            let mut bytes = hello(&s);
            bytes[offset] ^= 1;
            assert!(greeting(&bytes).is_err());
        }
        let expected = greeting(&hello(&s)).unwrap();
        for (offset, value) in [
            (4, 1),
            (6, 6),
            (6, 1),
            (7, 15),
            (7, 3),
            (7, 5),
            (7, 0x17),
            (7, 0x87),
            (8, 3),
            (9, 1),
            (34, 0),
            (10, 4),
            (10, 8),
            (10, 16),
            (12, 4),
            (12, 16),
            (12, 1),
            (50, 16),
            (54, 1),
            (68, 0x21),
            (69, 0),
            (71, 1),
        ] {
            let mut bytes = encode(&s);
            bytes[offset] = value;
            assert!(decode(&bytes, expected).is_err(), "{offset} = {value}");
        }
        let mut bad = s.clone();
        bad.bots = 0b1011;
        bad.open = 0;
        assert!(decode(&encode(&bad), expected).is_err());
        bad = s.clone();
        bad.design = Some([0x1234_0000, 0x1234_0001]);
        assert!(decode(&encode(&bad), expected).is_err());
        bad = s;
        bad.teams = Some(vec![1; 4]);
        assert!(decode(&encode(&bad), expected).is_err());
    }

    #[test]
    fn preview_uses_a_separate_connection_and_checks_the_local_game() {
        let game = match_for(4);
        let mut s = HostSettings {
            map: SkirmishMap::Loose,
            seed: 42,
            fog: false,
            teams: None,
            design: None,
            funds: 0,
            terrain: terrain_id(game.world().land()),
            checksum: state_checksum(&game),
            ..sample()
        };
        let (mut host, guest) = sockets();
        let client = std::thread::spawn(move || query_settings(guest));
        host.write_all(&hello(&s)).unwrap();
        let mut request = [0; HELLO_BYTES];
        host.set_read_timeout(Some(TIMEOUT)).unwrap();
        host.read_exact(&mut request).unwrap();
        assert_eq!(request, REQUEST);
        for part in encode(&s).chunks(7) {
            host.write_all(part).unwrap();
        }
        assert_eq!(client.join().unwrap().unwrap(), s);
        assert!(s.matches(&game));
        s.terrain ^= 1;
        assert!(!s.matches(&game));
        s.terrain ^= 1;
        s.checksum ^= 1;
        assert!(!s.matches(&game));
        s.checksum ^= 1;
        s.count -= 1;
        assert!(!s.matches(&game));
    }

    #[test]
    fn recovery_and_hosts_without_previews_are_unsupported() {
        let (mut host, guest) = sockets();
        let mut bytes = hello(&sample());
        bytes[..4].copy_from_slice(&recovery::MAGIC);
        host.write_all(&bytes).unwrap();
        let error = query_settings(guest).unwrap_err();
        assert_eq!(error.kind(), io::ErrorKind::Unsupported);
        assert!(error.to_string().contains("recovery"));
        assert_eq!(host.read(&mut [0]).unwrap(), 0);

        let (mut host, guest) = sockets();
        host.write_all(&hello(&sample())).unwrap();
        host.shutdown(std::net::Shutdown::Write).unwrap();
        assert_eq!(
            query_settings(guest).unwrap_err().kind(),
            io::ErrorKind::Unsupported
        );
    }

    #[test]
    #[expect(
        clippy::disallowed_methods,
        reason = "Exercise an expired transport deadline without sleeping"
    )]
    fn partial_io_does_not_reset_the_deadline() {
        let start = Instant::now() - TIMEOUT / 2;
        let mut steps = 0;
        transfer(start, REPLY_BYTES, |offset, left| {
            assert!(left <= TIMEOUT / 2);
            assert_eq!(offset, steps);
            steps += 1;
            Ok(1)
        })
        .unwrap();
        assert_eq!(steps, REPLY_BYTES);
        let expired = Instant::now() - TIMEOUT;
        let error = transfer(expired, REPLY_BYTES, |_, _| {
            panic!("expired socket was used")
        })
        .unwrap_err();
        assert_eq!(error.kind(), io::ErrorKind::TimedOut);
    }
}
