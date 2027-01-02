//! Two to sixteen trusted players. Guests connect directly to their host.
//! A new host can take over at a shared checkpoint or negotiate the latest
//! common turn with Recovery on fresh connections after a disconnect.
//! No authentication, encryption, automatic host election or live reconnect.
//! Each guest proposes inputs. The host commits one turn, then everyone
//! compares every tick before proceeding.
//! A host can reserve specific slots for bots before admission. Their
//! ordinary inputs are committed in slot order alongside guest proposals.
//! A lost connection stops the match. It never inserts an empty turn.
//!
//! All integers are little-endian. The hello carries magic, protocol, slot,
//! machine count, expected host, rules and initial state checksum. A guest
//! joining from a preview uses M25K and appends the advertised u32 turn
//! limit and u16 bot mask. The host greets it with M25P. Once all slots
//! are filled, the host sends READY and its optional turn limit (tag and
//! u32). Recovery uses the same limit after its final confirmation.
//! Turn messages have a u32 length then the recording
//! format. Guests report one triple per tick. After all reports arrive, host
//! sends 0xff and its own report for success, or the first diverging slot
//! and the two conflicting tick records to everyone.

mod lobby;
mod recovery;
mod settings;
use crate::session::{RULES, Session, TICKS_PER_TURN, Tick, invalid, take};
use crate::turns::{Host, MachineId, ORDERS_PER_MACHINE, OrderSource, Turn, TurnNo};
use crate::wire::{MAX_FRAME, decode, encode};
use crate::world::Command;
pub use lobby::Lobby;
pub use recovery::{MAX_RECOVERY, Recovery};
pub use settings::{HostSettings, SkirmishMap, query_settings};
use std::collections::BTreeMap;
use std::io::{self, Read, Write};
use std::net::{Shutdown, TcpStream};
use std::sync::{
    Arc,
    atomic::{AtomicBool, Ordering},
};
use std::time::Duration;

const PROTOCOL: u16 = 12;
const HELLO_BYTES: usize = 21;
const PREVIEW_JOIN: [u8; 4] = *b"M25K";
const PREVIEW_BYTES: usize = 6;
const AGREED: u8 = 0xff; // Every slot, zero included, may be a guest.
const READY: u8 = 1;
// Older guests already fail closed on every non-READY byte.
const SLOT_TAKEN: u8 = 2;
const PREVIEW_CHANGED: u8 = 3;
const HOST: MachineId = MachineId(0);
type Guests = BTreeMap<MachineId, TcpStream>;
type Report = [Tick; TICKS_PER_TURN];
const TIMEOUT: Duration = Duration::from_secs(30);
const KEEPALIVE: Duration = Duration::from_secs(10);

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Role {
    Host,
    Guest,
}

/// Only an explicit SLOT_TAKEN reply permits an automatic guest to try
/// another seat. Keep the io::Error kind and text for fixed-slot callers.
#[derive(Debug)]
pub struct SlotTaken(u8);

impl std::fmt::Display for SlotTaken {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(f, "guest slot {} is already occupied", self.0)
    }
}

impl std::error::Error for SlotTaken {}

enum Links {
    Host(Guests),
    Guest(TcpStream),
}

pub struct Peer {
    links: Links,
    turn_limit: Option<u32>,
    // Only assigned by a validated host lobby. Missing guests never
    // silently become bots. A new host must choose its roster explicitly.
    bots: Vec<MachineId>,
    machine: MachineId,
    count: usize,
    next: Option<TurnNo>,
    // Keep the agreed state even after a failed exchange closes the links.
    // Turn and sequence numbers alone cannot identify the caller's world.
    checkpoint: u64,
    // A partial final confirmation can put us one turn ahead of a guest.
    // Keep the old state by moving it out at commit, sharing the terrain.
    last: Option<(Session, Turn<Command>)>,
    // Present once pauses are allowed. Otherwise the read timeout applies.
    stop: Option<Arc<AtomicBool>>,
}

impl Peer {
    /// Convenience for a two-player session. The guest uses slot 1.
    pub fn connect(stream: TcpStream, role: Role, session: &Session) -> io::Result<Self> {
        if session.next_sequences().len() != 2 {
            return Err(invalid("connect requires exactly two machines"));
        }
        match role {
            Role::Host => Self::host(vec![stream], session),
            Role::Guest => Self::join(stream, MachineId(1), session),
        }
    }

    /// Bind guest sockets by their requested slots, independent of arrival order.
    pub fn host(streams: Vec<TcpStream>, session: &Session) -> io::Result<Self> {
        Self::host_as(streams, HOST, session)
    }

    /// Host at an agreed slot without renumbering players or pending sequences.
    pub fn host_as(
        streams: Vec<TcpStream>,
        machine: MachineId,
        session: &Session,
    ) -> io::Result<Self> {
        let mut lobby = Lobby::new(machine, session)?;
        if streams.len() != lobby.open_slots().count() {
            return Err(invalid("expected one connection per guest"));
        }
        for stream in streams {
            lobby.admit(stream)?;
        }
        lobby.start()
    }

    /// Join a match hosted by slot zero.
    pub fn join(stream: TcpStream, machine: MachineId, session: &Session) -> io::Result<Self> {
        Self::join_host(stream, machine, HOST, session)
    }

    /// Require the expected host even when reconnecting to the same address.
    pub fn join_host(
        stream: TcpStream,
        machine: MachineId,
        host: MachineId,
        session: &Session,
    ) -> io::Result<Self> {
        Self::join_with_preview(stream, machine, host, session, None)
    }

    /// Join a previewed skirmish on a new connection. Supply the advertised
    /// turn limit and bot mask since neither is part of the session checksum.
    pub fn join_preview(
        stream: TcpStream,
        machine: MachineId,
        host: MachineId,
        session: &Session,
        turns: u32,
        expected_bots: u16,
    ) -> io::Result<Self> {
        Self::join_with_preview(stream, machine, host, session, Some((turns, expected_bots)))
    }

    fn join_with_preview(
        mut stream: TcpStream,
        machine: MachineId,
        host: MachineId,
        session: &Session,
        preview: Option<(u32, u16)>,
    ) -> io::Result<Self> {
        let count = session.next_sequences().len();
        if usize::from(host.0) >= count {
            return Err(invalid("invalid host slot"));
        }
        if machine == host || usize::from(machine.0) >= count {
            return Err(invalid("invalid guest slot"));
        }
        play_hello(&mut stream, machine, host, session, preview)?;
        let mut ready = [0];
        await_lobby(&mut stream, &mut ready)?;
        if ready == [SLOT_TAKEN] {
            return Err(io::Error::new(
                io::ErrorKind::InvalidData,
                SlotTaken(machine.0),
            ));
        }
        if preview.is_some() && ready == [PREVIEW_CHANGED] {
            return Err(invalid(
                "turn limit or bot slots changed. Refresh host settings and retry",
            ));
        }
        if ready != [READY] {
            return Err(invalid("host did not confirm all slots"));
        }
        let limit = read_limit(&mut stream)?;
        if let Some((turns, _)) = preview
            && limit != Some(turns)
        {
            return Err(invalid("different turn limit from preview"));
        }
        let mut peer = Self::new(Links::Guest(stream), machine, session);
        peer.turn_limit = limit;
        Ok(peer)
    }

    fn new(links: Links, machine: MachineId, session: &Session) -> Self {
        Self {
            links,
            turn_limit: None,
            bots: Vec::new(),
            machine,
            count: session.next_sequences().len(),
            next: Some(session.next_turn()),
            checkpoint: state_checksum(session),
            last: None,
            stop: None,
        }
    }

    /// Host's budget from the negotiated opening, including after rollback.
    /// The caller handles stopping. This never enters a checkpoint or turn.
    pub fn turn_limit(&self) -> Option<u32> {
        self.turn_limit
    }

    fn streams(&self) -> Vec<&TcpStream> {
        match &self.links {
            Links::Host(guests) => guests.values().collect(),
            Links::Guest(stream) => vec![stream],
        }
    }

    /// Call once everyone has joined. A player may think or pause for as
    /// long as they like, so waiting for a turn to arrive has no deadline.
    /// Keepalive still ends the match when a machine or its network is gone.
    pub fn allow_pauses(&mut self) {
        self.stop = Some(Arc::default());
    }

    /// Set this from another thread to give up on a turn that has not come.
    /// The match ends as with any lost connection. Closing the socket would
    /// not do. On Windows that leaves a blocked read waiting for the peer.
    pub fn stop_waiting(&self) -> Option<Arc<AtomicBool>> {
        self.stop.clone()
    }

    fn check_session(&self, session: &Session) -> io::Result<()> {
        if state_checksum(session) != self.checkpoint {
            return Err(invalid(
                "session differs from the peer's confirmed checkpoint",
            ));
        }
        Ok(())
    }

    /// The last confirmed turn, including every player's inputs. Recovery
    /// retains it if the local bundle had it and no rollback was necessary.
    pub fn last_turn(&self) -> Option<&Turn<Command>> {
        self.last.as_ref().map(|(_, turn)| turn)
    }

    /// An error closes all links and leaves the caller's session untouched.
    /// A lost final confirmation can reach some peers only. Resume everyone
    /// from a checkpoint agreed by the group.
    pub fn advance(
        &mut self,
        session: &mut Session,
        commands: &[Command],
    ) -> io::Result<[Tick; TICKS_PER_TURN]> {
        match self.exchange(session, commands) {
            Ok(ticks) => {
                self.next = Some(session.next_turn());
                self.checkpoint = state_checksum(session);
                Ok(ticks)
            }
            Err(error) => {
                for stream in self.streams() {
                    let _ = stream.shutdown(Shutdown::Both);
                }
                Err(error)
            }
        }
    }

    fn exchange(
        &mut self,
        session: &mut Session,
        commands: &[Command],
    ) -> io::Result<[Tick; TICKS_PER_TURN]> {
        let number = session.next_turn();
        if self.next.take() != Some(number) || session.next_sequences().len() != self.count {
            return Err(invalid("peer and session out of step"));
        }
        self.check_session(session)?;
        if commands.len() > ORDERS_PER_MACHINE as usize {
            return Err(invalid("too many local commands"));
        }
        let machine = self.machine;
        let mut source =
            OrderSource::new(machine, session.next_sequences()[usize::from(machine.0)])
                .map_err(queue_error)?;
        let mut orders = commands
            .iter()
            .map(|&command| source.issue(command))
            .collect::<Result<Vec<_>, _>>()
            .map_err(queue_error)?;

        for &slot in &self.bots {
            let player = crate::world::Player(slot.0);
            let inputs = crate::skirmish::bot(session.world(), player);
            if inputs.len() > ORDERS_PER_MACHINE as usize {
                return Err(invalid("too many bot commands"));
            }
            let mut source = OrderSource::new(slot, session.next_sequences()[usize::from(slot.0)])
                .map_err(queue_error)?;
            for command in inputs {
                orders.push(source.issue(command).map_err(queue_error)?);
            }
        }
        let proposal = Turn { number, orders };
        let stop = self.stop.as_deref();
        let turn = match &mut self.links {
            Links::Host(guests) => commit(guests, session, proposal, stop)?,
            Links::Guest(stream) => {
                send_turn(stream, &proposal)?;
                await_turn(stream, stop)?;
                let turn = receive_turn(stream)?;
                let mine = turn.orders.iter().filter(|o| o.key.machine == machine);
                if turn.number != number || mine.ne(&proposal.orders) {
                    return Err(invalid("guest inputs differ from committed turn"));
                }
                turn
            }
        };
        let mut candidate = session.fork();
        let ticks = candidate.advance(turn.clone())?;
        match &mut self.links {
            Links::Host(guests) => confirm(guests, &ticks)?,
            Links::Guest(stream) => compare_ticks(stream, &ticks)?,
        }
        self.last = Some((std::mem::replace(session, candidate), turn));
        Ok(ticks)
    }
}

// Zero turns and u32::MAX are both valid explicit limits. Keep an unbounded
// library host distinct from either, and use one canonical encoding.
fn limit_bytes(limit: Option<u32>) -> [u8; 5] {
    let mut bytes = [0; 5];
    if let Some(turns) = limit {
        bytes[0] = 1;
        bytes[1..].copy_from_slice(&turns.to_le_bytes());
    }
    bytes
}

fn read_limit(stream: &mut impl Read) -> io::Result<Option<u32>> {
    let mut bytes = [0; 5];
    stream.read_exact(&mut bytes)?;
    match bytes {
        [0, 0, 0, 0, 0] => Ok(None),
        [1, a, b, c, d] => Ok(Some(u32::from_le_bytes([a, b, c, d]))),
        _ => Err(invalid("invalid host turn limit")),
    }
}

fn state_checksum(session: &Session) -> u64 {
    let bytes = session.save();
    u64::from_le_bytes(*bytes.last_chunk().expect("save ends with a checksum"))
}

fn hello(
    stream: &mut TcpStream,
    machine: MachineId,
    host: MachineId,
    session: &Session,
) -> io::Result<MachineId> {
    play_hello(stream, machine, host, session, None)
}

fn play_hello(
    stream: &mut TcpStream,
    machine: MachineId,
    host: MachineId,
    session: &Session,
    preview: Option<(u32, u16)>,
) -> io::Result<MachineId> {
    let state = state_checksum(session);
    let count = session.next_sequences().len() as u8;
    let (slot, other) = if let Some((turns, bots)) = preview {
        let mut request = [0; HELLO_BYTES + PREVIEW_BYTES];
        request[..HELLO_BYTES].copy_from_slice(&header(machine, host, count, PREVIEW_JOIN, state));
        request[HELLO_BYTES..HELLO_BYTES + 4].copy_from_slice(&turns.to_le_bytes());
        request[HELLO_BYTES + 4..].copy_from_slice(&bots.to_le_bytes());
        let hello = exchange_header(stream, &request)?;
        parse_header(&hello, machine, host, count, *b"M25P")?
    } else {
        identify(stream, machine, host, count, *b"M25P", state)?
    };
    if other != state {
        return Err(invalid("different starting state or map"));
    }
    Ok(slot)
}

// Normal play and recovery share a fixed size header. Distinct magic lets
// mixed-mode connections fail before either side waits for a longer message.
fn identify(
    stream: &mut TcpStream,
    machine: MachineId,
    host: MachineId,
    count: u8,
    magic: [u8; 4],
    value: u64,
) -> io::Result<(MachineId, u64)> {
    let hello = exchange_header(stream, &header(machine, host, count, magic, value))?;
    parse_header(&hello, machine, host, count, magic)
}

fn exchange_header(stream: &mut TcpStream, request: &[u8]) -> io::Result<[u8; HELLO_BYTES]> {
    configure(stream)?;
    stream.write_all(request)?;
    let mut hello = [0; HELLO_BYTES];
    stream.read_exact(&mut hello)?;
    Ok(hello)
}

/// Read the host's first answer after its greeting. It comes once the last
/// seat fills, however long that takes, so only the rest of the answer and
/// the match that follows keep the caller's limit. Closing the socket ends
/// the wait, and keepalive ends it when the host's machine is gone.
fn await_lobby(stream: &mut TcpStream, answer: &mut [u8]) -> io::Result<()> {
    let limit = stream.read_timeout()?;
    let (first, rest) = answer.split_at_mut(1);
    stream.set_read_timeout(None)?;
    stream.read_exact(first)?;
    stream.set_read_timeout(limit)?;
    stream.read_exact(rest)
}

fn configure(stream: &TcpStream) -> io::Result<()> {
    stream.set_nodelay(true)?;
    // Nobody sends anything while a lobby fills. Probe an idle connection
    // so a machine that lost power or its network gives up its seat.
    socket2::SockRef::from(stream).set_tcp_keepalive(
        &socket2::TcpKeepalive::new()
            .with_time(KEEPALIVE)
            .with_interval(KEEPALIVE),
    )?;
    if stream.read_timeout()?.is_none() {
        stream.set_read_timeout(Some(TIMEOUT))?;
    }
    if stream.write_timeout()?.is_none() {
        stream.set_write_timeout(Some(TIMEOUT))?;
    }

    Ok(())
}

fn header(
    machine: MachineId,
    host: MachineId,
    count: u8,
    magic: [u8; 4],
    value: u64,
) -> [u8; HELLO_BYTES] {
    let mut bytes = [0; HELLO_BYTES];
    bytes[..4].copy_from_slice(&magic);
    bytes[4..6].copy_from_slice(&PROTOCOL.to_le_bytes());
    bytes[6..9].copy_from_slice(&[machine.0, count, host.0]);
    bytes[9..13].copy_from_slice(&RULES.to_le_bytes());
    bytes[13..].copy_from_slice(&value.to_le_bytes());
    bytes
}

fn parse_header(
    hello: &[u8; HELLO_BYTES],
    machine: MachineId,
    host: MachineId,
    count: u8,
    magic: [u8; 4],
) -> io::Result<(MachineId, u64)> {
    let mut input = hello.as_slice();
    if take(&mut input)? != magic || u16::from_le_bytes(take(&mut input)?) != PROTOCOL {
        return Err(invalid("incompatible peer protocol"));
    }
    let [slot, machines, expected_host] = take(&mut input)?;
    if count != machines {
        return Err(invalid(format!(
            "different machine counts (local {count}, remote {machines})"
        )));
    }
    if expected_host != host.0 {
        return Err(invalid(format!(
            "different host slots (local {}, remote {expected_host})",
            host.0
        )));
    }
    if slot >= count || (slot == host.0) == (machine == host) {
        return Err(invalid("expected one host and one guest per connection"));
    }
    if u32::from_le_bytes(take(&mut input)?) != RULES {
        return Err(invalid("incompatible simulation rules"));
    }
    Ok((MachineId(slot), u64::from_le_bytes(take(&mut input)?)))
}

fn queue_error(e: crate::turns::Error) -> io::Error {
    invalid(e.to_string())
}

fn commit(
    guests: &mut Guests,
    session: &Session,
    mut proposed: Turn<Command>,
    stop: Option<&AtomicBool>,
) -> io::Result<Turn<Command>> {
    for (&slot, stream) in guests.iter_mut() {
        await_turn(stream, stop)?;
        let next = receive_turn(stream)?;
        if next.number != proposed.number
            || next.orders.len() > ORDERS_PER_MACHINE as usize
            || next.orders.iter().any(|o| o.key.machine != slot)
        {
            return Err(invalid(format!("invalid proposal from slot {}", slot.0)));
        }
        proposed.orders.extend(next.orders);
    }
    // Host commands occupy their own slot, even after a host change. Preserve
    // each sender's order so the comparison below still catches bad sequences.
    proposed.orders.sort_by_key(|order| order.key.machine);
    let mut host = Host::resume(proposed.number, session.next_sequences()).map_err(queue_error)?;
    for order in &proposed.orders {
        host.submit(order.clone()).map_err(queue_error)?;
    }
    let turn = host.seal().map_err(queue_error)?;
    // Sealing would drop stale, repeated or gapped orders. Reject these
    // before anyone applies the turn.
    if turn != proposed {
        return Err(invalid("guest inputs differ from committed turn"));
    }
    for stream in guests.values_mut() {
        send_turn(stream, &turn)?;
    }
    Ok(turn)
}

fn send_turn(stream: &mut TcpStream, turn: &Turn<Command>) -> io::Result<()> {
    let bytes = encode(turn)?;
    stream.write_all(&(bytes.len() as u32).to_le_bytes())?;
    stream.write_all(&bytes)
}

/// Wait for the first byte of a turn. Everything after it is sent without
/// waiting for a player, so the stream's own limit covers the rest.
fn await_turn(stream: &TcpStream, stop: Option<&AtomicBool>) -> io::Result<()> {
    let Some(stop) = stop else { return Ok(()) };
    stream.set_nonblocking(true)?;
    let mut polls = 0u32;
    let arrived = loop {
        match stream.peek(&mut [0]) {
            Ok(0) => break Err(io::ErrorKind::UnexpectedEof.into()),
            Ok(_) => break Ok(()),
            Err(e) if e.kind() == io::ErrorKind::Interrupted => {}
            Err(e) if e.kind() != io::ErrorKind::WouldBlock => break Err(e),
            Err(_) if stop.load(Ordering::Relaxed) => {
                break Err(io::Error::new(
                    io::ErrorKind::ConnectionAborted,
                    "left while waiting for a player",
                ));
            }
            // Answer a running match at once and spare an idle machine.
            Err(_) => {
                std::thread::sleep(Duration::from_millis(if polls < 200 { 1 } else { 10 }));
                polls = polls.saturating_add(1);
            }
        }
    };
    stream.set_nonblocking(false)?;
    arrived
}

fn receive_turn(stream: &mut TcpStream) -> io::Result<Turn<Command>> {
    let mut size = [0; 4];
    stream.read_exact(&mut size)?;
    let size = u32::from_le_bytes(size) as usize;
    if size > MAX_FRAME {
        return Err(invalid("oversized turn frame"));
    }
    let mut bytes = vec![0; size];
    stream.read_exact(&mut bytes)?;
    decode(&bytes)
}

fn write_ticks(stream: &mut TcpStream, ticks: &[Tick]) -> io::Result<()> {
    let mut bytes = Vec::with_capacity(24 * ticks.len());
    for tick in ticks {
        bytes.extend(tick.number.to_le_bytes());
        bytes.extend(tick.world.to_le_bytes());
        bytes.extend(tick.orders.to_le_bytes());
    }
    stream.write_all(&bytes)
}

fn read_ticks<const N: usize>(stream: &mut TcpStream) -> io::Result<[Tick; N]> {
    let mut bytes = vec![0; 24 * N];
    stream.read_exact(&mut bytes)?;
    let mut input = bytes.as_slice();
    let mut ticks = [Tick {
        number: 0,
        world: 0,
        orders: 0,
    }; N];
    for tick in &mut ticks {
        *tick = Tick {
            number: u64::from_le_bytes(take(&mut input)?),
            world: u64::from_le_bytes(take(&mut input)?),
            orders: u64::from_le_bytes(take(&mut input)?),
        };
    }
    Ok(ticks)
}

fn desync(slot: MachineId, host: Tick, other: Tick) -> io::Error {
    invalid(format!(
        "desync at tick {} (tick, world, orders), host [{host}], slot {} [{other}]",
        host.number, slot.0
    ))
}

/// Confirmation requires every report. A failed read stops collection but
/// must not hide a mismatch in the complete reports already received.
fn confirm(guests: &mut Guests, ticks: &Report) -> io::Result<()> {
    let mut reports = Vec::new();
    let mut read_failure = None;
    for (&slot, stream) in guests.iter_mut() {
        match read_ticks::<TICKS_PER_TURN>(stream) {
            Ok(report) => reports.push((slot, report)),
            Err(error) => {
                read_failure = Some(error);
                break;
            }
        }
    }
    // Pick the first differing tick, breaking ties by machine number.
    for (i, &local) in ticks.iter().enumerate() {
        for (slot, remote) in &reports {
            if local != remote[i] {
                // A guest can disconnect after reporting. Keep the diagnosis
                // for the host and notify every remaining guest independently.
                for stream in guests.values_mut() {
                    let _ = stream
                        .write_all(&[slot.0])
                        .and_then(|()| write_ticks(stream, &[local, remote[i]]));
                }
                return Err(desync(*slot, local, remote[i]));
            }
        }
    }
    if let Some(error) = read_failure {
        return Err(error);
    }
    for stream in guests.values_mut() {
        stream.write_all(&[AGREED])?;
        write_ticks(stream, ticks)?;
    }
    Ok(())
}

fn compare_ticks(stream: &mut TcpStream, ticks: &Report) -> io::Result<()> {
    write_ticks(stream, ticks)?;
    let mut slot = [0];
    stream.read_exact(&mut slot)?;
    if slot != [AGREED] {
        let [host, other] = read_ticks(stream)?;
        return Err(desync(MachineId(slot[0]), host, other));
    }
    if read_ticks::<TICKS_PER_TURN>(stream)? != *ticks {
        return Err(invalid("host confirmed a different tick report"));
    }
    Ok(())
}

#[cfg(test)]
#[path = "peer/tests/recovery_lobby.rs"]
mod recovery_lobby;

#[cfg(test)]
mod tests {
    mod desync;

    use super::*;
    use crate::land::Land;
    use crate::turns::{OrderNo, OrderSource};
    use crate::world::{Player, Pos, UnitId, World};
    use std::net::TcpListener;
    use std::thread;

    pub(super) fn sockets() -> (TcpStream, TcpStream) {
        let listener = TcpListener::bind(("127.0.0.1", 0)).unwrap();
        let guest = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
        (listener.accept().unwrap().0, guest)
    }

    fn session(seed: u64) -> Session {
        session_with_map(seed, 16)
    }

    fn session_with_map(seed: u64, width: u16) -> Session {
        let mut world = World::new(Land::flat(width, 16).unwrap(), seed);
        world.spawn(Player(0), Pos { x: 4, y: 4 }).unwrap();
        world.spawn(Player(1), Pos { x: 12, y: 12 }).unwrap();
        Session::new(world, 2).unwrap()
    }

    fn socket(peer: &mut Peer) -> &mut TcpStream {
        match &mut peer.links {
            Links::Host(guests) => guests.values_mut().next().unwrap(),
            Links::Guest(stream) => stream,
        }
    }

    fn peers() -> (Peer, Peer) {
        let (host, guest) = sockets();
        let handle = thread::spawn(move || Peer::connect(host, Role::Host, &session(1)));
        let follower = Peer::connect(guest, Role::Guest, &session(1)).unwrap();
        (handle.join().unwrap().unwrap(), follower)
    }

    // Thinking for longer than a handshake may take is not a disconnect.
    #[test]
    fn a_paused_player_does_not_end_the_match() {
        let (mut host, mut guest) = peers();
        let short = Duration::from_millis(300);
        for peer in [&mut host, &mut guest] {
            socket(peer).set_read_timeout(Some(short)).unwrap();
            peer.allow_pauses();
        }
        for host_waits in [true, false] {
            let (waiting, paused) = if host_waits {
                (&mut host, &mut guest)
            } else {
                (&mut guest, &mut host)
            };
            let mut games = [session(1), session(1)];
            if !host_waits {
                games = [(); 2].map(|()| {
                    let mut game = session(1);
                    let mut turns = Host::new(2).unwrap();
                    game.advance(turns.seal().unwrap()).unwrap();
                    game
                });
            }
            let [first, second] = &mut games;
            thread::scope(|scope| {
                let turn = scope.spawn(|| waiting.advance(first, &[]));
                thread::sleep(short * 2);
                let ticks = paused.advance(second, &[]).unwrap();
                assert_eq!(turn.join().unwrap().unwrap(), ticks);
            });
        }
    }

    pub(super) fn match_for(count: u8) -> Session {
        let mut world = World::new(Land::flat(16, 16).unwrap(), 42);
        for i in 0..count {
            world
                .spawn(
                    Player(i),
                    Pos {
                        x: u16::from(i),
                        y: 4,
                    },
                )
                .unwrap();
        }
        Session::new(world, count).unwrap()
    }

    fn network(count: u8) -> Vec<Peer> {
        network_at(&match_for(count), HOST)
    }

    // The host sees sockets in reverse order to that requested by players.
    fn network_at(start: &Session, host_slot: MachineId) -> Vec<Peer> {
        let mut streams = vec![];
        let mut handles = vec![];
        for slot in 0..start.next_sequences().len() as u8 {
            if slot == host_slot.0 {
                continue;
            }
            let (host, guest) = sockets();
            streams.push(host);
            let game = start.fork();
            handles.push(thread::spawn(move || {
                Peer::join_host(guest, MachineId(slot), host_slot, &game).unwrap()
            }));
        }
        streams.reverse();
        let host = Peer::host_as(streams, host_slot, start).unwrap();
        let mut peers: Vec<_> = handles.into_iter().map(|h| h.join().unwrap()).collect();
        peers.insert(usize::from(host_slot.0), host);
        peers
    }

    #[test]
    fn changing_hosts_at_a_checkpoint_preserves_commands_and_state() {
        fn play(start: &Session, host: MachineId, y: u16) -> (Turn<Command>, Report, Vec<u8>) {
            let mut handles = vec![];
            for (i, mut peer) in network_at(start, host).into_iter().enumerate() {
                let mut game = start.fork();
                handles.push(thread::spawn(move || {
                    let unit = UnitId::new(i as u32 + 1).unwrap();
                    let to = Pos { x: i as u16, y };
                    // Unequal sequence counts make a slot swap visible.
                    let mut orders = vec![Command::Stop { unit }; i];
                    orders.push(Command::Move { unit, to });
                    let ticks = peer.advance(&mut game, &orders).unwrap();
                    assert_eq!(game.world().unit(unit).unwrap().pos(), to);
                    (peer.last_turn().unwrap().clone(), ticks, game.save())
                }));
            }
            let one = handles.remove(0).join().unwrap();
            for h in handles {
                assert_eq!(h.join().unwrap(), one);
            }
            one
        }
        let (_, _, save) = play(&match_for(3), HOST, 7);
        let start = Session::restore(Land::flat(16, 16).unwrap(), &save).unwrap();
        assert_eq!(
            start.next_sequences(),
            &[OrderNo(1), OrderNo(2), OrderNo(3)]
        );
        assert_eq!(play(&start, HOST, 10), play(&start, MachineId(1), 10));
    }

    #[test]
    fn host_limits_are_canonical_and_distinguish_zero_from_unbounded() {
        for limit in [None, Some(0), Some(0x1234_5678), Some(u32::MAX)] {
            let encoded = limit_bytes(limit);
            assert_eq!(read_limit(&mut encoded.as_slice()).unwrap(), limit);
            for n in 0..encoded.len() {
                assert!(read_limit(&mut &encoded[..n]).is_err());
            }
        }
        assert_eq!(limit_bytes(Some(0x1234_5678)), [1, 0x78, 0x56, 0x34, 0x12]);
        for bytes in [[0, 1, 0, 0, 0], [2, 0, 0, 0, 0]] {
            assert!(read_limit(&mut bytes.as_slice()).is_err());
        }
    }

    #[test]
    fn preview_join_binds_the_limit_and_bot_slots_and_requires_host_confirmation() {
        let guest = MachineId(0);
        let host = MachineId(1);
        let turns = 0x1234_5678;
        let bots = 0x8004;
        let state = state_checksum(&match_for(16));
        for (magic, checksum, ready, rejection) in [
            (*b"M25P", state, READY, None),
            (*b"M25J", state, READY, Some("peer protocol")),
            (*b"M25P", state ^ 1, READY, Some("different starting state")),
            (*b"M25P", state, SLOT_TAKEN, Some("already occupied")),
            (
                *b"M25P",
                state,
                PREVIEW_CHANGED,
                Some("Refresh host settings"),
            ),
            (*b"M25P", state, 0, Some("did not confirm")),
        ] {
            let (mut server, client) = sockets();
            server.set_read_timeout(Some(TIMEOUT)).unwrap();
            let joining = thread::spawn(move || {
                Peer::join_preview(client, guest, host, &match_for(16), turns, bots)
            });
            let mut request = [0; HELLO_BYTES + PREVIEW_BYTES];
            server.read_exact(&mut request).unwrap();
            assert_eq!(
                &request[..HELLO_BYTES],
                &header(guest, host, 16, *b"M25K", state)
            );
            assert_eq!(
                &request[HELLO_BYTES..],
                &[0x78, 0x56, 0x34, 0x12, 0x04, 0x80]
            );
            let mut reply = header(host, host, 16, magic, checksum).to_vec();
            reply.push(ready);
            if ready == READY {
                reply.extend(limit_bytes(Some(turns)));
            }
            server.write_all(&reply).unwrap();
            let result = joining.join().unwrap();
            if let Some(reason) = rejection {
                assert!(result.err().unwrap().to_string().contains(reason));
            } else {
                let peer = result.unwrap();
                assert_eq!(peer.machine, guest);
                assert_eq!(peer.turn_limit(), Some(turns));
            }
        }
    }

    #[test]
    fn reject_disagreement_on_the_host() {
        let (host, guest) = sockets();
        let handle = thread::spawn(move || Peer::host(vec![host], &session(1)));
        let result = Peer::join_host(guest, MachineId(0), MachineId(1), &session(1));
        for peer in [handle.join().unwrap(), result] {
            assert!(
                peer.err()
                    .unwrap()
                    .to_string()
                    .contains("different host slots")
            );
        }
    }

    #[test]
    fn handshake_binds_the_first_turn_and_recovery_to_the_initial_session() {
        let (mut host, mut guest) = peers();
        let mut wrong = session(2);
        let before = wrong.save();
        assert!(host.recovery(&wrong).is_err());
        assert!(host.encode_recovery(&wrong).is_err());
        let other = thread::spawn(move || guest.advance(&mut session(1), &[]));
        let err = host.advance(&mut wrong, &[]).unwrap_err();
        assert!(err.to_string().contains("confirmed checkpoint"));
        assert_eq!(wrong.save(), before);
        assert!(other.join().unwrap().is_err());
        assert!(host.last_turn().is_none());
        assert_eq!(
            host.encode_recovery(&session(1)).unwrap(),
            Recovery::new(&session(1)).encode().unwrap()
        );
    }

    #[test]
    fn same_cursors_cannot_substitute_a_different_world_after_commit() {
        let (mut host, mut guest) = peers();
        let mut game = session(1);
        let unit = UnitId::new(1).unwrap();
        let other = thread::spawn(move || guest.advance(&mut session(1), &[]).unwrap());
        let report = host.advance(&mut game, &[Command::Stop { unit }]).unwrap();
        assert_eq!(other.join().unwrap(), report);
        let mut stale = session(1);
        let mut turn = host.last_turn().unwrap().clone();
        turn.orders[0].command = Command::Move {
            unit,
            to: Pos { x: 7, y: 4 },
        };
        stale.advance(turn).unwrap();
        assert_eq!(game.next_turn(), stale.next_turn());
        assert_eq!(game.next_sequences(), stale.next_sequences());
        assert_ne!(game.save(), stale.save());
        assert!(host.recovery(&stale).is_err());
        assert!(host.encode_recovery(&stale).is_err());
        let err = host.advance(&mut stale, &[]).unwrap_err();
        assert!(err.to_string().contains("confirmed checkpoint"));
        let bytes = host.encode_recovery(&game).unwrap();
        assert_eq!(host.recovery(&game).unwrap().encode().unwrap(), bytes);
        let restored = Recovery::decode(game.world().land().clone(), &bytes).unwrap();
        assert_eq!(restored.latest().save(), game.save());
    }

    #[test]
    fn losing_confirmation_preserves_the_local_checkpoint() {
        let (mut host, mut guest) = peers();
        let handle = thread::spawn(move || {
            let stream = socket(&mut host);
            let proposal = receive_turn(stream).unwrap();
            send_turn(stream, &proposal).unwrap();
            read_ticks::<TICKS_PER_TURN>(stream).unwrap();
            // Close before sending the final agreement.
        });
        let mut game = session(1);
        let before = game.save();
        let command = Command::Move {
            unit: UnitId::new(2).unwrap(),
            to: Pos { x: 10, y: 9 },
        };
        assert!(guest.advance(&mut game, &[command]).is_err());
        assert_eq!(game.save(), before);
        assert_eq!(guest.last_turn(), None);
        handle.join().unwrap();
    }

    #[test]
    fn interrupted_confirmation_recovers_on_another_host_without_double_execution() {
        let mut start = match_for(3);
        let unit = UnitId::new(2).unwrap();
        let mut source = OrderSource::new(MachineId(1), OrderNo(0)).unwrap();
        start
            .advance(Turn {
                number: TurnNo(0),
                orders: vec![source.issue(Command::Stop { unit }).unwrap()],
            })
            .unwrap();
        let command = Command::Move {
            unit,
            to: Pos { x: 1, y: 11 },
        };
        let mut peers = network_at(&start, HOST);
        let mut old_host = peers.remove(0);
        let mut handles = Vec::new();
        for mut guest in peers {
            let mut game = start.fork();
            handles.push(thread::spawn(move || {
                let commands = if guest.machine == MachineId(1) {
                    &[command][..]
                } else {
                    &[]
                };
                let result = guest.advance(&mut game, commands);
                assert_eq!(result.is_ok(), guest.machine == MachineId(1));
                // Even the advanced peer will discover the failure next turn.
                assert!(guest.advance(&mut game, &[]).is_err());
                let bytes = guest.encode_recovery(&game).unwrap();
                assert_eq!(guest.recovery(&game).unwrap().encode().unwrap(), bytes);
                bytes
            }));
        }
        // Simulate a host dying after one guest receives the final reply.
        let Links::Host(guests) = &mut old_host.links else {
            unreachable!()
        };
        let proposal = Turn {
            number: start.next_turn(),
            orders: Vec::new(),
        };
        let turn = commit(guests, &start, proposal, None).unwrap();
        let mut expected = start.fork();
        let report = expected.advance(turn.clone()).unwrap();
        for stream in guests.values_mut() {
            assert_eq!(read_ticks::<TICKS_PER_TURN>(stream).unwrap(), report);
        }
        let advanced = guests.get_mut(&MachineId(1)).unwrap();
        advanced.write_all(&[AGREED]).unwrap();
        write_ticks(advanced, &report).unwrap();
        drop(old_host);
        let mut files = vec![Recovery::new(&start).encode().unwrap()];
        files.extend(handles.into_iter().map(|h| h.join().unwrap()));

        // Try both directions of skew: the new host may be ahead or behind.
        for host in [MachineId(1), MachineId(2)] {
            let load = |i: usize| Recovery::decode(Land::flat(16, 16).unwrap(), &files[i]).unwrap();
            let mut streams = Vec::new();
            let mut handles = Vec::new();
            let run = move |(mut peer, mut game): (Peer, Session)| {
                assert!(peer.last_turn().is_none());
                let before = game.save();
                let commands = if peer.machine == MachineId(1) {
                    &[command][..]
                } else {
                    &[]
                };
                let ticks = peer.advance(&mut game, commands).unwrap();
                (
                    before,
                    ticks,
                    peer.last_turn().unwrap().clone(),
                    game.save(),
                )
            };
            for i in (0..3).rev().filter(|i| *i != host.0) {
                let (server, client) = sockets();
                streams.push(server);
                let state = load(i as usize);
                let play = run;
                handles.push(thread::spawn(move || {
                    play(Peer::rejoin(client, MachineId(i), host, state).unwrap())
                }));
            }
            let actual = run(Peer::recover_as(streams, host, load(host.0 as usize)).unwrap());
            assert_eq!(
                actual,
                (start.save(), report, turn.clone(), expected.save())
            );
            for handle in handles {
                assert_eq!(handle.join().unwrap(), actual);
            }
        }
    }

    #[test]
    fn reversed_connections_keep_player_slots_and_identical_turns() {
        for count in [3, 16] {
            let mut handles = vec![];
            for (i, mut peer) in network(count).into_iter().enumerate() {
                handles.push(thread::spawn(move || {
                    let mut session = match_for(count);
                    let unit = UnitId::new(i as u32 + 1).unwrap();
                    let to = Pos { x: i as u16, y: 7 };
                    let ticks = peer
                        .advance(&mut session, &[Command::Move { unit, to }])
                        .unwrap();
                    assert_eq!(session.world().unit(unit).unwrap().pos(), to);
                    let turn = peer.last_turn().unwrap().clone();
                    assert_eq!(turn.orders.len(), usize::from(count));
                    peer.advance(&mut session, &[]).unwrap();
                    (turn, ticks, session.save())
                }));
            }
            let host = handles.remove(0).join().unwrap();
            for h in handles {
                assert_eq!(h.join().unwrap(), host);
            }
        }
    }

    #[test]
    fn disconnected_guest_releases_other_machines_without_inventing_a_turn() {
        let mut peers = network(3);
        drop(peers.pop().unwrap());
        let mut guest = peers.pop().unwrap();
        let mut host = peers.pop().unwrap();
        let play = |peer: &mut Peer| {
            let mut session = match_for(3);
            assert!(peer.advance(&mut session, &[]).is_err());
            assert_eq!(peer.last_turn(), None);
            assert_eq!(session.next_turn(), TurnNo(0));
        };
        let handle = thread::spawn(move || play(&mut host));
        play(&mut guest);
        handle.join().unwrap();
    }

    #[test]
    fn a_guest_can_reclaim_a_disconnected_slot_before_start() {
        let host = MachineId(1);
        let guest = MachineId(0);
        let game = match_for(2);
        let mut lobby = Lobby::new(host, &game).unwrap();
        let (server, mut leaving) = sockets();
        let probe = server.try_clone().unwrap();
        probe.set_read_timeout(Some(TIMEOUT)).unwrap();
        let gone = thread::spawn(move || {
            hello(&mut leaving, guest, host, &match_for(2)).unwrap();
            leaving.shutdown(Shutdown::Write).unwrap();
        });
        assert_eq!(lobby.admit(server).unwrap(), guest);
        gone.join().unwrap();
        // Wait for the FIN itself, independent of scheduling.
        assert_eq!(probe.peek(&mut [0]).unwrap(), 0);
        assert_eq!(lobby.remove_disconnected(), [guest]);
        assert!(lobby.open_slots().eq([guest]));
        let (server, joining) = sockets();
        let connected = thread::spawn(move || Peer::join_host(joining, guest, host, &match_for(2)));
        assert_eq!(lobby.admit(server).unwrap(), guest);
        assert!(lobby.remove_disconnected().is_empty());
        let _peer = lobby.start().unwrap();
        let _guest = connected.join().unwrap().unwrap();
    }

    #[test]
    fn duplicate_slot_prevents_start_on_every_machine() {
        let mut streams = vec![];
        let mut handles = vec![];
        for _ in 0..2 {
            let (host, guest) = sockets();
            streams.push(host);
            handles.push(thread::spawn(move || {
                Peer::join(guest, MachineId(1), &match_for(3))
            }));
        }
        let error = Peer::host(streams, &match_for(3)).err().unwrap();
        assert!(error.to_string().contains("duplicate guest slot"));
        for handle in handles {
            assert!(handle.join().unwrap().is_err());
        }
    }

    #[test]
    fn invalid_slots_and_missing_connections_fail_locally() {
        for slot in [0, 3, 255] {
            let (_host, guest) = sockets();
            assert!(Peer::join(guest, MachineId(slot), &match_for(3)).is_err());
        }
        let (host, _guest) = sockets();
        assert!(Peer::host(vec![host], &match_for(3)).is_err());
    }

    #[test]
    fn a_later_slot_can_diverge_first_and_must_stop_everyone() {
        let mut handles = vec![];
        for (slot, mut peer) in network_at(&match_for(4), MachineId(1))
            .into_iter()
            .enumerate()
        {
            handles.push(thread::spawn(move || {
                let mut session = match_for(4);
                let error = if slot == 1 || slot == 3 {
                    let before = session.save();
                    let error = peer.advance(&mut session, &[]).unwrap_err();
                    assert_eq!(peer.last_turn(), None);
                    assert_eq!(session.save(), before);
                    error
                } else {
                    let stream = socket(&mut peer);
                    send_turn(
                        stream,
                        &Turn {
                            number: TurnNo(0),
                            orders: vec![],
                        },
                    )
                    .unwrap();
                    let mut ticks = session.advance(receive_turn(stream).unwrap()).unwrap();
                    // Slot 0 diverges at tick 3. Slot 2 diverges at tick 2.
                    ticks[2 - slot / 2].world ^= 1;
                    compare_ticks(stream, &ticks).unwrap_err()
                };
                error.to_string()
            }));
        }
        for h in handles {
            let message = h.join().unwrap();
            assert!(
                message.contains("desync at tick 2") && message.contains("slot 2"),
                "{message}"
            );
        }
    }

    #[test]
    fn loopback_matches_through_empty_turns_and_resume() {
        fn play(socket: TcpStream, role: Role, mut game: Session) -> Session {
            let mut peer = Peer::connect(socket, role, &game).unwrap();
            let (id, x) = match role {
                Role::Host => (1, 7),
                Role::Guest => (2, 9),
            };
            let unit = UnitId::new(id).unwrap();
            let commands = [
                Command::Stop { unit },
                Command::Move {
                    unit,
                    to: Pos { x, y: 8 },
                },
            ];
            let number = game.next_turn();
            assert_eq!(peer.last_turn(), None);
            peer.advance(&mut game, &commands).unwrap();
            let recorded = peer.last_turn().unwrap();
            assert_eq!(recorded.number, number);
            assert_eq!(recorded.orders.len(), 4);
            for (i, order) in recorded.orders.iter().enumerate() {
                assert_eq!(usize::from(order.key.machine.0), i / 2);
            }
            peer.advance(&mut game, &[]).unwrap();
            assert!(peer.last_turn().unwrap().orders.is_empty());
            assert_eq!(game.world().unit(unit).unwrap().pos(), Pos { x, y: 8 });
            game
        }
        let mut game = session(7);
        for expected in [2, 4] {
            let (host, guest) = sockets();
            let restored = Session::restore(Land::flat(16, 16).unwrap(), &game.save()).unwrap();
            let handle = thread::spawn(move || play(host, Role::Host, game));
            let follower = play(guest, Role::Guest, restored);
            game = handle.join().unwrap();
            assert_eq!(game.save(), follower.save());
            assert_eq!(game.next_sequences(), &[OrderNo(expected); 2]);
            assert_eq!(game.next_turn(), TurnNo(expected));
        }
    }

    #[test]
    fn refuse_incompatible_sessions_before_the_first_tick() {
        for (role, seed, width, message) in [
            (Role::Host, 1, 16, "one host and one guest"),
            (Role::Guest, 2, 16, "different starting state"),
            (Role::Guest, 1, 32, "different starting state"),
        ] {
            let (host, guest) = sockets();
            let handle = thread::spawn(move || Peer::connect(host, Role::Host, &session(1)));
            let result = Peer::connect(guest, role, &session_with_map(seed, width));
            for connection in [handle.join().unwrap(), result] {
                assert!(connection.err().unwrap().to_string().contains(message));
            }
        }
    }

    #[test]
    fn handshake_checks_protocol_and_rules_independently() {
        for (offset, reason) in [
            (4, "peer protocol"),
            (7, "machine counts"),
            (8, "host slots"),
            (9, "simulation rules"),
        ] {
            let (host, mut guest) = sockets();
            let handle = thread::spawn(move || Peer::connect(host, Role::Host, &session(1)));
            let mut hello = [0; 21];
            guest.read_exact(&mut hello).unwrap();
            hello[6] = 1;
            hello[offset] ^= 1;
            guest.write_all(&hello).unwrap();
            let error = handle.join().unwrap().err().unwrap();
            assert!(error.to_string().contains(reason));
        }
    }

    #[test]
    fn reject_forged_and_missing_guest_inputs_before_simulation() {
        for (machine, seq) in [(0, 0), (1, 1)] {
            let (mut host, mut guest) = peers();
            let mut source = OrderSource::new(MachineId(machine), OrderNo(seq)).unwrap();
            let command = Command::Stop {
                unit: UnitId::new(1).unwrap(),
            };
            let fake = Turn {
                number: TurnNo(0),
                orders: vec![source.issue(command).unwrap()],
            };
            send_turn(socket(&mut guest), &fake).unwrap();
            let mut game = session(1);
            let error = host.advance(&mut game, &[]).unwrap_err();
            assert_eq!(error.kind(), io::ErrorKind::InvalidData);
            assert_eq!(game.world().tick(), 0);
        }
    }

    #[test]
    fn guest_refuses_a_host_that_drops_its_order() {
        let (mut host, mut guest) = peers();
        send_turn(
            socket(&mut host),
            &Turn {
                number: TurnNo(0),
                orders: vec![],
            },
        )
        .unwrap();
        let mut game = session(1);
        let command = Command::Stop {
            unit: UnitId::new(2).unwrap(),
        };
        let error = guest.advance(&mut game, &[command]).unwrap_err();
        assert!(error.to_string().contains("guest inputs differ"));
        assert_eq!(game.world().tick(), 0);
        assert_eq!(guest.last_turn(), None);
    }

    #[test]
    fn oversized_frames_fail_before_reading_payload() {
        let (mut host, mut guest) = peers();
        socket(&mut guest)
            .write_all(&u32::MAX.to_le_bytes())
            .unwrap();
        let error = host.advance(&mut session(1), &[]).unwrap_err();
        assert!(error.to_string().contains("oversized"));
    }

    #[test]
    fn report_the_first_different_tick_on_both_peers() {
        let mut peers = network_at(&session(1), MachineId(1));
        let mut host = peers.pop().unwrap();
        let mut guest = peers.pop().unwrap();
        let mut expected = session(1);
        let turn = Turn {
            number: TurnNo(0),
            orders: vec![],
        };
        let mut changed = expected.advance(turn.clone()).unwrap();
        changed[2].world ^= 1;
        changed[4].orders ^= 1;
        let handle = thread::spawn(move || {
            let result = host.advance(&mut session(1), &[]);
            assert_eq!(host.last_turn(), None);
            result
        });
        send_turn(socket(&mut guest), &turn).unwrap();
        assert_eq!(receive_turn(socket(&mut guest)).unwrap(), turn);
        let remote = compare_ticks(socket(&mut guest), &changed).unwrap_err();
        let local = handle.join().unwrap().unwrap_err();
        for err in [local, remote] {
            assert!(err.to_string().contains("desync at tick 3"));
            assert!(err.to_string().contains("slot 0"));
        }
    }
}
