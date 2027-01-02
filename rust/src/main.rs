//! Front ends share the same match driver and fixed-tick command path.
mod campaigns;
mod checkpoint;
#[cfg(feature = "graphics")]
mod display;
#[cfg(feature = "graphics")]
mod geometry;
mod host_settings;
mod inspect;
mod journal;
mod network_status;
#[cfg(feature = "graphics")]
use network_status::NetworkStatus;
use network_status::Progress;
mod planning;
mod recording;
mod recovery_file;
mod scriptcheck;
mod surface;
mod terminal;
use checkpoint::Input;
use surface::Surface;

use moon2510::archive::Archive;
use moon2510::deployment::Deployment;
use moon2510::land::Land;
use moon2510::mission::Mission;
use moon2510::objective::Objective;
use moon2510::peer::{Lobby, Peer, Recovery, SkirmishMap};
use moon2510::replay;
use moon2510::session::{Session, terrain_id};
use moon2510::skirmish;
use moon2510::turns::{Host, MachineId, OrderSource, Turn};
use moon2510::world::{Command, Player, Pos};
use recording::Recording;
use recovery_file::RecoveryFile;
use std::error::Error;
use std::fs::File;
use std::io::{self, BufReader, BufWriter, Read, Write};
use std::net::{TcpListener, TcpStream};
use std::path::{Path, PathBuf};
use std::process::ExitCode;
use std::time::Duration;

type Result<T> = std::result::Result<T, Box<dyn Error>>;

mod options;
use options::{HELP, Map, Mode, parse};

fn read_file(path: impl AsRef<Path>, limit: usize) -> Result<Vec<u8>> {
    let path = path.as_ref();
    read_limited(File::open(path)?, path, limit)
}

fn read_limited(file: File, path: &Path, limit: usize) -> Result<Vec<u8>> {
    let mut bytes = Vec::new();
    file.take(limit as u64 + 1).read_to_end(&mut bytes)?;
    if bytes.len() > limit {
        return Err(format!("{} exceeds {limit} bytes", path.display()).into());
    }
    Ok(bytes)
}

fn archive(path: impl AsRef<Path>) -> Result<Archive> {
    if path.as_ref().is_dir() {
        return Ok(Archive::open(path.as_ref())?);
    }
    Ok(Archive::parse(read_file(path, 256 * 1024 * 1024)?)?)
}

fn maps(path: &str, params: Option<String>) -> Result<()> {
    let a = archive(path)?;
    let table = if let Some(path) = params {
        Some(archive(&path)?.parameters()?)
    } else {
        None
    };
    for name in a.missions() {
        let (mission, land) = a.mission(name)?;
        let identity = terrain_id(&land);
        let extra = if let Some(p) = &table {
            let d = Deployment::read(land, &mission, p, 0)?;
            format!("  {} sides / {} units", d.slots().len(), d.unit_count())
        } else {
            String::new()
        };
        let name = name
            .replace('\\', "/")
            .chars()
            .filter(|c| !c.is_control())
            .collect::<String>();
        writeln!(
            io::stdout().lock(),
            "{}x{}  {} starts  {identity:016x}{extra}  {name}",
            mission.width(),
            mission.height(),
            mission.starts().len()
        )?;
    }
    Ok(())
}

fn builder_designs(data: &Archive, mut out: impl Write) -> Result<()> {
    use moon2510::research::{Mode, Queue};
    let params = data.parameters()?;
    let (hull, gun) = params.ed_vehicle_design(false)?;
    writeln!(out, "Default factory   {hull} + {gun}")?;
    writeln!(
        out,
        "Skirmish choices for --factory-design HULL WEAPON [--factory-slots 0,2] (player slots 0 to 15)"
    )?;
    for d in params.ground_designs(&Queue::new(2, Mode::Skirmish)?)? {
        let profile = d.factory_profile();
        writeln!(
            out,
            "  {} {}   {} credits   {} ticks   HP {}   armor {}   range {}   damage {}   shots {}   delay {}   {}",
            d.hull,
            d.weapon,
            d.price(),
            d.ticks(),
            profile.hp,
            profile.armor,
            profile.range_text(),
            profile.damage,
            profile.rounds,
            profile.delay,
            profile.effect
        )?;
    }
    Ok(())
}

fn terrain(map: Map) -> Result<(Land, Option<Mission>)> {
    Ok(match map {
        Map::Flat => (Land::flat(32, 16)?, None),
        Map::Arena => (Land::arena(), None),
        Map::Loose(file) => (Land::parse(&read_file(&file, 1024 * 1024)?, None)?, None),
        Map::Mission(path, name) => {
            let (mission, land) = archive(&path)?.mission(&name)?;
            (land, Some(mission))
        }
        Map::Surface(..) | Map::Campaign(..) | Map::Browse(_) => {
            return Err("expected a mission library".into());
        }
    })
}

// A builder save includes the entire recipe. Require both the installed
// economy and the opening technology for this particular hull and weapon.
// Setup calls this before confirmation so the worker can use a frozen Start.
fn validate_builder_checkpoint(map: &Map, game: &Session) -> Result<()> {
    let world = game.world();
    if !world.builder_skirmish() {
        return Ok(());
    }
    match map {
        Map::Mission(path, _) if world.factory_race() == Some(2) => {
            if !world.matches_factory_economy(&archive(path)?.parameters()?)? {
                return Err(
                    "saved builder recipe differs from installed skirmish parameters".into(),
                );
            }
        }
        Map::Flat if world.factory_race().is_none() => {}
        _ => {
            return Err(
                "builder checkpoint requires its original map and construction rules".into(),
            );
        }
    }
    Ok(())
}

enum Start {
    Game(Box<Session>),
    Recover(Box<Recovery>),
}

impl Start {
    fn new(session: Session) -> Self {
        Self::Game(Box::new(session))
    }

    fn game(&self) -> &Session {
        match self {
            Self::Game(game) => game,
            Self::Recover(state) => state.latest(),
        }
    }
}

#[expect(
    clippy::disallowed_methods,
    reason = "Admission timeouts apply before the first turn and never affect simulation ticks"
)]
fn admit_guests<'a>(
    listener: TcpListener,
    host: MachineId,
    mut lobby: Lobby<'a>,
    timeout: Option<Duration>,
    progress: &Progress,
) -> Result<Lobby<'a>> {
    listener.set_nonblocking(true)?;
    let mut changed = true;
    loop {
        progress.check()?;
        for slot in lobby.remove_disconnected() {
            progress.update(|s| s.message = format!("Player {} disconnected", slot.0))?;
            let _ = writeln!(io::stderr(), "Slot {} disconnected before start", slot.0);
            changed = true;
        }
        if changed {
            progress.update(|s| s.open = Some(lobby.open_slots().map(|id| id.0).collect()))?;
            let open = lobby
                .open_slots()
                .map(|s| s.0.to_string())
                .collect::<Vec<_>>();
            if open.is_empty() {
                return Ok(lobby);
            }
            let _ = writeln!(
                io::stderr(),
                "Host slot {}. Open guest slots {}",
                host.0,
                open.join(", ")
            );
            changed = false;
        }

        // Bound work on new connections so partial greetings and already
        // admitted peers make progress on every pass.
        for _ in 0..16 {
            let stream = match listener.accept() {
                Ok((stream, _)) => stream,
                Err(e) if e.kind() == io::ErrorKind::WouldBlock => break,
                Err(e)
                    if matches!(
                        e.kind(),
                        io::ErrorKind::Interrupted
                            | io::ErrorKind::ConnectionAborted
                            | io::ErrorKind::ConnectionReset
                    ) =>
                {
                    continue;
                }
                Err(e) => return Err(e.into()),
            };
            if let Err(error) = stream
                .set_read_timeout(timeout)
                .and_then(|()| lobby.enqueue(stream, std::time::Instant::now()))
            {
                progress.update(|s| s.message = format!("Rejected guest ({error})"))?;
                let _ = writeln!(io::stderr(), "Rejected guest ({error})");
            }
        }
        for result in lobby.poll(std::time::Instant::now()) {
            match result {
                Ok(slot) => {
                    changed = true;
                    progress.update(|s| s.message = format!("Accepted player {}", slot.0))?;
                    let _ = writeln!(io::stderr(), "Accepted slot {}", slot.0);
                }
                Err(error) => {
                    progress.update(|s| s.message = format!("Rejected guest ({error})"))?;
                    let _ = writeln!(io::stderr(), "Rejected guest ({error})");
                }
            }
        }
        if !changed {
            std::thread::sleep(Duration::from_millis(10));
        }
    }
}

fn start_lobby<'a>(
    addr: &str,
    host: MachineId,
    lobby: Lobby<'a>,
    bots: &[u8],
    recovering: bool,
    progress: &Progress,
) -> Result<Lobby<'a>> {
    let slots: Vec<_> = bots.iter().copied().map(MachineId).collect();
    let lobby = lobby.with_bots(&slots)?;
    let guests = lobby.open_slots().count();
    let listener = TcpListener::bind(addr)?;
    let bound = listener.local_addr()?;
    progress.update(|s| {
        s.address = bound.to_string();
        // with_bots validated each slot before opening the listener.
        s.bots = Some(bots.iter().fold(0u16, |mask, &slot| mask | (1 << slot)));
        s.message = if recovering {
            "Waiting for recovery peers"
        } else {
            "Waiting for players"
        }
        .into();
    })?;
    let _ = writeln!(io::stderr(), "Waiting for {guests} peer(s) on {bound}");
    if !bots.is_empty() {
        let _ = writeln!(io::stderr(), "Host controls bot slots {bots:?}");
    }
    admit_guests(
        listener,
        host,
        lobby,
        Some(Duration::from_secs(300)),
        progress,
    )
}

// Identify the local terrain source for fresh and saved skirmishes.
// Recovery negotiates its own checkpoint after admission.
fn lobby_map(opts: &options::Options) -> Option<SkirmishMap> {
    if opts.recover.is_some() {
        return None;
    }
    if opts.placements.is_some() {
        return (matches!(opts.map, Map::Mission(..))
            && !opts.builders
            && opts.factory_design.is_none()
            && opts.factory_slots == 0)
            .then_some(SkirmishMap::Placements);
    }
    match opts.map {
        Map::Flat if opts.builders => Some(SkirmishMap::Basin),
        Map::Flat => Some(SkirmishMap::Flat),
        Map::Arena => Some(SkirmishMap::Arena),
        Map::Loose(_) => Some(SkirmishMap::Loose),
        Map::Mission(..) if opts.builders => Some(SkirmishMap::Builders),
        Map::Mission(..) => Some(SkirmishMap::Mission),
        Map::Campaign(..) | Map::Surface(..) | Map::Browse(_) => None,
    }
}

enum LobbySettings {
    Manual {
        turns: u32,
    },
    Advertise {
        map: SkirmishMap,
        // A saved game already carries its random stream.
        seed: Option<u64>,
        turns: u32,
    },
    Preview {
        turns: u32,
        bots: u16,
        alternatives: u16,
    },
}

impl LobbySettings {
    fn host(self, lobby: Lobby<'_>) -> Result<Lobby<'_>> {
        Ok(match self {
            Self::Manual { turns } => lobby.with_turn_limit(turns)?,
            Self::Advertise { map, seed, turns } => match seed {
                Some(seed) => lobby.with_settings(map, seed, turns)?,
                None => lobby.with_saved_settings(map, turns)?,
            },
            Self::Preview { .. } => return Err("cannot host from a guest preview".into()),
        })
    }
}

fn guest_stream(
    addr: &str,
    player: Player,
    recovering: bool,
    progress: &Progress,
) -> Result<TcpStream> {
    progress.update(|s| {
        s.local = player.0;
        s.message = "Connecting to host".into();
    })?;
    let stream = TcpStream::connect(addr)?;
    stream.set_read_timeout(Some(Duration::from_secs(300)))?;
    progress.watch(&stream)?;
    progress.update(|s| {
        s.message = if recovering {
            "Comparing recovery checkpoints"
        } else {
            "Waiting for host confirmation"
        }
        .into()
    })?;
    Ok(stream)
}

fn join_game(
    addr: &str,
    settings: LobbySettings,
    player: &mut Player,
    host: MachineId,
    game: &Session,
    progress: &Progress,
) -> Result<Peer> {
    let LobbySettings::Preview {
        turns,
        bots,
        mut alternatives,
    } = settings
    else {
        let stream = guest_stream(addr, *player, false, progress)?;
        return Ok(Peer::join_host(stream, MachineId(player.0), host, game)?);
    };
    loop {
        let link = guest_stream(addr, *player, false, progress)?;
        match Peer::join_preview(link, MachineId(player.0), host, game, turns, bots) {
            Ok(peer) => return Ok(peer),
            Err(e)
                if alternatives != 0
                    && e.get_ref()
                        .is_some_and(|cause| cause.is::<moon2510::peer::SlotTaken>()) =>
            {
                // Release the previous cancellation handle before reconnecting.
                // Never refresh the roster, map, bots or turn budget mid-join.
                progress.handoff()?;
                let next = alternatives.trailing_zeros() as u8;
                alternatives &= alternatives - 1;
                let _ = writeln!(io::stderr(), "{e}, trying guest slot {next}");
                *player = Player(next);
            }
            Err(e) => return Err(e.into()),
        }
    }
}

fn connect(
    mode: &Mode,
    settings: LobbySettings,
    bots: &[u8],
    mut player: Player,
    host: MachineId,
    start: Start,
    progress: &Progress,
) -> Result<(Session, Option<Peer>, Player)> {
    let count = start.game().next_sequences().len();
    let local_tick = start.game().world().tick();
    let recovering = matches!(start, Start::Recover(_));
    if usize::from(host.0) >= count {
        return Err("host slot outside this match".into());
    }
    progress.update(|s| {
        s.hosting = matches!(mode, Mode::Host(_));
        s.local = player.0;
        s.host = host.0;
        s.bots = match &settings {
            LobbySettings::Preview { bots, .. } => Some(*bots),
            _ => None,
        };
        s.tick = local_tick;
        s.teams = (0..count)
            .map(|n| start.game().world().team(Player(n as u8)))
            .collect();
        s.message = if s.hosting {
            "Opening listener"
        } else {
            "Connecting to host"
        }
        .into();
    })?;
    let (mut peer, game) = match mode {
        Mode::Host(addr) => match start {
            Start::Game(game) => {
                let lobby = settings.host(Lobby::new(host, &game)?)?;
                let lobby = start_lobby(addr, host, lobby, bots, false, progress)?;
                (lobby.start()?, *game)
            }
            Start::Recover(state) => {
                let lobby = start_lobby(
                    addr,
                    host,
                    settings.host(Lobby::recovery(host, *state)?)?,
                    bots,
                    true,
                    progress,
                )?;
                progress.update(|s| s.message = "Confirming recovery checkpoint".into())?;
                lobby.watch_guests(|stream| progress.watch(stream))?;
                lobby.resume()?
            }
        },
        Mode::Join(addr) => {
            if player.0 == host.0 || usize::from(player.0) >= count {
                return Err("join requires a non-host player slot in this match".into());
            }
            match start {
                Start::Game(game) => {
                    let peer = join_game(addr, settings, &mut player, host, &game, progress)?;
                    (peer, *game)
                }
                Start::Recover(state) => {
                    let stream = guest_stream(addr, player, true, progress)?;
                    Peer::rejoin(stream, MachineId(player.0), host, *state)?
                }
            }
        }
        _ => {
            return match start {
                Start::Game(game) => Ok((*game, None, player)),
                Start::Recover(_) => Err("network recovery requires host or join".into()),
            };
        }
    };
    if recovering {
        let tick = game.world().tick();
        let _ = writeln!(
            io::stderr(),
            "Reconnected at tick {tick}, local recovery file was at tick {local_tick}"
        );
        if tick < local_tick {
            let _ = writeln!(
                io::stderr(),
                "Rolled back the last turn. Reissue any orders after tick {tick}."
            );
        }
    }
    peer.allow_pauses();
    Ok((game, Some(peer), player))
}

fn scout_orders(
    game: &Session,
    player: Player,
    route: moon2510::objective::Ucs,
    detour: bool,
) -> Vec<Command> {
    use moon2510::mission::Layer;
    let Some((unit, to)) = game.objective().destination() else {
        return Vec::new();
    };
    let Some(u) = game.world().unit(unit).filter(|u| u.player() == player) else {
        return Vec::new();
    };
    let command = match (u.layer(), route.tunnel()) {
        (Layer::Tunnel, Some(point)) if !route.discovered() => {
            if u.pos() == point {
                return vec![];
            }
            Command::Move { unit, to: point }
        }
        (Layer::Tunnel, _) => Command::Enter {
            unit,
            to: route.first(),
        },
        (Layer::Surface, Some(_)) if detour && route.goals()[0] && !route.discovered() => {
            Command::Enter {
                unit,
                to: route.first(),
            }
        }
        _ if u.pos() == to => return vec![],
        _ => Command::Move { unit, to },
    };
    if u.command() == Some(command) {
        vec![]
    } else {
        vec![command]
    }
}

fn automatic_orders(game: &Session, player: Player) -> Vec<Command> {
    // Defer other spending for one turn. The builder must not receive
    // a second order from the normal build sequence on this turn.
    if let Some(order) = skirmish::delivery_order(game, player) {
        return vec![order];
    }
    if let Objective::Lc(l) = game.objective() {
        return skirmish::lc_orders(game.world(), player, l);
    }
    if let Objective::TutorialLc(m) = game.objective() {
        return skirmish::tutorial_lc_orders(game.world(), player, m);
    }
    if let Objective::Lc7(m) = game.objective() {
        return skirmish::lc7_orders(game.world(), player, m);
    }
    if let Objective::Lc8(m) = game.objective() {
        return skirmish::lc8_orders(game.world(), player, m);
    }
    if let Objective::Lc10(m) = game.objective() {
        return skirmish::lc10_orders(game.world(), player, m);
    }
    if let Objective::Lc9(m) = game.objective() {
        return skirmish::lc9_orders(game.world(), player, m);
    }
    if let Objective::Lc6(l) = game.objective() {
        return skirmish::lc6_orders(game.world(), player, l);
    }
    if let Objective::Lc5(l) = game.objective() {
        return skirmish::lc5_orders(game.world(), player, l);
    }
    if let Objective::Lc4(l) = game.objective() {
        return skirmish::lc4_orders(game.world(), player, l);
    }
    if let Objective::Lc3(l) = game.objective() {
        return skirmish::lc3_orders(game.world(), player, l);
    }
    if let Objective::Lc2(l) = game.objective() {
        return skirmish::lc2_orders(game.world(), player, l);
    }
    if let Objective::Ed7(m) = game.objective() {
        return skirmish::ed7_orders(game.world(), player, m);
    }
    if let Objective::Ed10(m) = game.objective() {
        return skirmish::ed10_orders(game.world(), player, m);
    }
    if matches!(game.objective(), Objective::Salvage(_)) {
        return skirmish::salvage_orders(game.world(), player);
    }
    if let Objective::Passage(m) = game.objective() {
        return skirmish::passage_orders(game.world(), player, m);
    }
    if let Objective::Ed9(m) = game.objective() {
        return skirmish::ed9_orders(game.world(), player, m);
    }
    if let Objective::Ed8(m) = game.objective() {
        return skirmish::ed8_orders(game.world(), player, m);
    }
    if let Objective::Ed6(m) = game.objective() {
        return skirmish::ed6_orders(game.world(), player, m);
    }
    if let Objective::Ed5(m) = game.objective() {
        return skirmish::ed5_orders(game.world(), player, m);
    }
    if let Objective::Ed4(m) = game.objective() {
        return skirmish::ed4_orders(game.world(), player, m);
    }
    if let Objective::Ed3(m) = game.objective() {
        return skirmish::escort_orders(game.world(), player, m);
    }
    if game.objective().is_ed1() || game.objective().is_ed2() {
        return skirmish::mission_bot(game, player);
    }
    if let Objective::Ucs10(c) = game.objective() {
        return skirmish::ucs10_orders(game.world(), player, c);
    }
    if let Objective::TutorialUcs(c) = game.objective() {
        return skirmish::tutorial_ucs_orders(game.world(), player, c);
    }
    if let Objective::TutorialEd3(c) = game.objective() {
        return skirmish::tutorial_ed3_orders(game.world(), player, c);
    }
    if let Objective::Ucs9(c) = game.objective() {
        return skirmish::ucs9_orders(game.world(), player, c);
    }
    if let Objective::Ucs8(c) = game.objective() {
        return skirmish::ucs8_orders(game.world(), player, c);
    }
    if let Objective::Ucs7(c) = game.objective() {
        return skirmish::ucs7_orders(game.world(), player, c);
    }
    if let Objective::Ucs6(c) = game.objective() {
        return skirmish::ucs6_orders(game.world(), player, c);
    }
    if let Objective::Ucs5(c) = game.objective() {
        return skirmish::ucs5_orders(game.world(), player, c);
    }
    if let Objective::Siege(c) = game.objective() {
        return skirmish::siege_orders(game.world(), player, c);
    }
    if let Objective::Conquest(c) = game.objective() {
        return skirmish::conquest_orders(game.world(), player, c);
    }
    if let Objective::Defense(d) = game.objective() {
        return skirmish::defense_orders(game.world(), player, d);
    }
    // The other scripted scenarios start with stationary opponents.
    if game.objective() != Objective::None && player == Player(0) {
        Vec::new()
    } else if let Objective::Ucs(route) = game.objective() {
        scout_orders(game, player, route, false)
    } else {
        skirmish::mission_bot(game, player)
    }
}

fn local_turn(game: &Session, player: Player, commands: Vec<Command>) -> Result<Turn<Command>> {
    let mut host = Host::resume(game.next_turn(), game.next_sequences())?;
    let mut local = Some(commands);
    for (slot, &sequence) in game.next_sequences().iter().enumerate() {
        let machine = slot as u8;
        let inputs = if machine == player.0 {
            local.take().expect("each machine occurs once")
        } else {
            automatic_orders(game, Player(machine))
        };
        let mut source = OrderSource::new(MachineId(machine), sequence)?;
        for command in inputs {
            host.submit(source.issue(command)?)?;
        }
    }
    Ok(host.seal()?)
}

// Trace output is observational. Stop writing to a failed pipe, but keep
// playing and saving until the ordinary exit path can report the error.
enum Trace {
    Off,
    On,
    Failed(io::Error),
}

impl Trace {
    fn report(&mut self, ticks: &[moon2510::session::Tick]) {
        if !matches!(self, Self::On) {
            return;
        }
        let mut out = io::stdout().lock();
        if let Err(error) = ticks
            .iter()
            .try_for_each(|tick| writeln!(out, "{tick}"))
            .and_then(|()| out.flush())
        {
            *self = Self::Failed(error);
            let _ = writeln!(io::stderr(), "Continuing without trace output");
        }
    }
}

/// Terminal, graphical client and bots share one order and recording path.
struct Match {
    // Carry the actual launch branch, including orders entered in the chooser.
    history: journal::Journal,
    game: Session,
    player: Player,
    peer: Option<Peer>,
    recovery: Option<RecoveryFile>,
    save: Option<String>,
    playback: Option<replay::Replay<BufReader<File>>>,
    recording: Option<Recording>,
    remaining: u32,
    auto: bool,
    detour: bool,
    trace: Trace,
}

impl Match {
    fn open_outputs(&mut self, autosave: Option<PathBuf>, record: Option<String>) -> Result<()> {
        if let Some(path) = autosave {
            self.recovery = Some(RecoveryFile::create(
                path,
                self.peer.as_ref().ok_or("missing network peer")?,
                &self.game,
            )?);
        }
        if let Some(path) = record {
            self.recording = Some(Recording::start(
                BufWriter::new(File::create_new(path)?),
                &self.game,
            )?);
        }
        Ok(())
    }

    fn finished(&self) -> bool {
        self.remaining == 0 || (self.playback.is_none() && self.game.finished())
    }

    fn finish_recording_on_error(&mut self) {
        if let Some(writer) = self.recording.take()
            && let Err(e) = writer.finish()
        {
            let _ = writeln!(io::stderr(), "Could not finish recording: {e}");
        }
    }

    fn advance(&mut self, commands: Vec<Command>) -> Result<()> {
        if self.finished() {
            return Err("match has ended".into());
        }
        let ticks = if let Some(playback) = &mut self.playback {
            let Some(ticks) = playback.advance(&mut self.game)? else {
                self.remaining = 0;
                return Ok(());
            };
            ticks
        } else {
            let commands = if self.detour
                && let Objective::Ucs(route) = self.game.objective()
            {
                scout_orders(&self.game, self.player, route, true)
            } else if self.auto {
                automatic_orders(&self.game, self.player)
            } else {
                commands
            };
            let local;
            let (turn, ticks, autosave) = if let Some(peer) = &mut self.peer {
                let ticks = match peer.advance(&mut self.game, &commands) {
                    Ok(ticks) => ticks,
                    Err(error) => {
                        let tick = self.game.world().tick();
                        if let Some(path) = &self.recovery {
                            let _ = writeln!(
                                io::stderr(),
                                "Reconnect with --recover {:?} and the same map",
                                path.path()
                            );
                        }
                        self.finish_recording_on_error();
                        if matches!(
                            error.kind(),
                            std::io::ErrorKind::UnexpectedEof
                                | std::io::ErrorKind::ConnectionReset
                                | std::io::ErrorKind::BrokenPipe
                                | std::io::ErrorKind::ConnectionAborted
                        ) {
                            return Err(format!("peer disconnected after local tick {tick}").into());
                        }
                        return Err(
                            format!("network turn after tick {tick} failed: {error}").into()
                        );
                    }
                };
                let autosave = self
                    .recovery
                    .as_mut()
                    .map_or(Ok(()), |file| file.update(peer, &self.game));
                (
                    peer.last_turn().ok_or("missing confirmed turn")?,
                    ticks,
                    autosave,
                )
            } else {
                local = local_turn(&self.game, self.player, commands)?;
                let ticks = self.game.advance(local.clone())?;
                (&local, ticks, Ok(()))
            };
            // Confirmation commits the turn independently of either output.
            // Even a failed autosave must leave a healthy replay playable.
            let recorded = self
                .recording
                .as_mut()
                .map_or(Ok(()), |writer| writer.record(turn, &ticks));
            if let Err(error) = autosave {
                if let Err(e) = recorded {
                    let _ = writeln!(io::stderr(), "Could not record confirmed turn: {e}");
                } else {
                    self.finish_recording_on_error();
                }
                return Err(error.into());
            }
            recorded?;
            ticks
        };
        self.trace.report(&ticks);
        self.remaining -= 1;
        Ok(())
    }

    fn terminal(mut self) -> Result<Self> {
        while !self.finished() {
            if !self.auto
                && let Some(text) = self.game.objective_text()
            {
                let _ = writeln!(io::stderr(), "{text}");
            }
            let commands = if self.auto || self.game.world().finished() {
                Vec::new()
            } else {
                // Manual play shares stdout with the trace. A closed pipe
                // also prevents the next prompt from reaching the player.
                match terminal::prompt(&self.game, self.player) {
                    Ok(Some(commands)) => commands,
                    Ok(None) => break,
                    Err(error) => {
                        self.finish_recording_on_error();
                        return Err(error.into());
                    }
                }
            };
            self.advance(commands)?;
        }
        Ok(self)
    }
}

fn run() -> Result<()> {
    let mut args = std::env::args().skip(1);
    let first = args.next().unwrap_or_default();
    match first.as_str() {
        "" | "--help" | "-h" => {
            writeln!(io::stdout().lock(), "{HELP}")?;
            return Ok(());
        }
        #[cfg(feature = "graphics")]
        "menu" => {
            let usage = "menu [--check|--check-network] WDFILES";
            let mut dir = args.next().ok_or(usage)?;
            let network = dir == "--check-network";
            let check = network || dir == "--check";
            if check {
                dir = args.next().ok_or(usage)?;
            }
            if args.next().is_some() {
                return Err(usage.into());
            }
            if check {
                return display::check_menu(dir, network);
            }
            if let Some(state) = display::home_menu(dir)? {
                finish_match(state, None)?;
            }
            return Ok(());
        }
        "inspect" => return inspect::run(args),
        "inspect-host" => {
            let addr = args.next().ok_or("inspect-host IP:PORT")?;
            if args.next().is_some() {
                return Err("inspect-host IP:PORT".into());
            }
            return host_settings::inspect(&addr);
        }
        "scripts"
        | "verify-ed"
        | "verify-ucs-tunnels"
        | "verify-ucs"
        | "verify-ucs2"
        | "verify-tutorial-ucs"
        | "verify-tutorial-ed1"
        | "verify-ed1"
        | "verify-lc"
        | "verify-lc2"
        | "verify-lc3"
        | "verify-lc4"
        | "verify-lc5"
        | "verify-lc6"
        | "verify-lc7"
        | "verify-tutorial-lc"
        | "verify-lc8"
        | "verify-lc9"
        | "verify-lc10"
        | "verify-ed2"
        | "verify-ed6"
        | "verify-ed7"
        | "verify-ed8"
        | "verify-ed9"
        | "verify-ed10"
        | "verify-tutorial-ed2"
        | "verify-tutorial-ed3"
        | "verify-ed5"
        | "verify-ed4"
        | "verify-ed3"
        | "verify-ucs3"
        | "verify-ucs4"
        | "verify-ucs5"
        | "verify-ucs6"
        | "verify-ucs7"
        | "verify-ucs8"
        | "verify-ucs9"
        | "verify-ucs10"
        | "builder-designs"
        | "campaigns" => {
            let path = args.next().ok_or("expected a data path")?;
            if args.next().is_some() {
                return Err("expected a single data path".into());
            }
            return match first.as_str() {
                "builder-designs" => builder_designs(&archive(path)?, io::stdout().lock()),
                "scripts" => scriptcheck::list(&archive(path)?),
                "campaigns" => campaigns::list(&Archive::open(Path::new(&path))?),
                "verify-ucs2" => scriptcheck::defense::verify(Path::new(&path)),
                "verify-lc" => scriptcheck::lc(Path::new(&path)),
                "verify-lc3" => scriptcheck::verify_lc3(Path::new(&path)),
                "verify-lc4" => scriptcheck::verify_lc4(Path::new(&path)),
                "verify-lc6" => scriptcheck::verify_lc6(Path::new(&path)),
                "verify-tutorial-lc" => scriptcheck::verify_tutorial_lc(Path::new(&path)),
                "verify-lc7" => scriptcheck::verify_lc7(Path::new(&path)),
                "verify-lc8" => scriptcheck::verify_lc8(Path::new(&path)),
                "verify-lc9" => scriptcheck::verify_lc9(Path::new(&path)),
                "verify-lc10" => scriptcheck::verify_lc10(Path::new(&path)),
                "verify-lc5" => scriptcheck::verify_lc5(Path::new(&path)),
                "verify-lc2" => scriptcheck::verify_lc2(Path::new(&path)),
                "verify-ed4" => scriptcheck::ed4::verify(Path::new(&path)),
                "verify-ed10" => scriptcheck::verify_ed10(Path::new(&path)),
                "verify-tutorial-ed2" => scriptcheck::verify_salvage(Path::new(&path)),
                "verify-tutorial-ed1" => scriptcheck::verify_passage(Path::new(&path)),
                "verify-ed9" => scriptcheck::verify_ed9(Path::new(&path)),
                "verify-ed8" => scriptcheck::verify_ed8(Path::new(&path)),
                "verify-ed6" => scriptcheck::verify_ed6(Path::new(&path)),
                "verify-ed7" => scriptcheck::verify_ed7(Path::new(&path)),
                "verify-ed5" => scriptcheck::ed5::verify(Path::new(&path)),
                "verify-ed3" => scriptcheck::verify_ed3(Path::new(&path)),
                "verify-ed2" => scriptcheck::assault(Path::new(&path)),
                "verify-ed1" => scriptcheck::raid(Path::new(&path)),
                "verify-ucs7" => scriptcheck::verify_ucs7(Path::new(&path)),
                "verify-ucs8" => scriptcheck::verify_ucs8(Path::new(&path)),
                "verify-tutorial-ucs" => scriptcheck::verify_tutorial_ucs(Path::new(&path)),
                "verify-tutorial-ed3" => scriptcheck::verify_tutorial_ed3(Path::new(&path)),
                "verify-ucs9" => scriptcheck::verify_ucs9(Path::new(&path)),
                "verify-ucs10" => scriptcheck::verify_ucs10(Path::new(&path)),
                "verify-ucs6" => scriptcheck::ucs6::verify(Path::new(&path)),
                "verify-ucs5" => scriptcheck::ucs5::verify(Path::new(&path)),
                "verify-ucs4" => scriptcheck::siege::verify(Path::new(&path)),
                "verify-ucs3" => scriptcheck::conquest::verify(Path::new(&path)),
                "verify-ucs-tunnels" => scriptcheck::ucs_tunnels(Path::new(&path)),
                "verify-ucs" => scriptcheck::ucs(Path::new(&path)),
                _ => scriptcheck::ed(Path::new(&path)),
            };
        }
        "journal" => {
            let usage = "journal WDFILES CAMPAIGN FILE";
            let dir = args.next().ok_or(usage)?;
            let campaign = args.next().ok_or(usage)?;
            let file = args.next().ok_or(usage)?;
            if args.next().is_some() {
                return Err(usage.into());
            }
            let history = journal::Journal::open(&[], Some(Path::new(&file)))?;
            return history.inspect(
                &Archive::open(Path::new(&dir))?,
                &campaign,
                io::stdout().lock(),
            );
        }
        "research" => return planning::run(args, io::stdout().lock()),
        "audit" => {
            let path = args.next().ok_or("audit needs the WDFiles directory")?;
            let mission = args.next();
            if args.next().is_some() {
                return Err("audit WDFILES [MISSION]".into());
            }
            return campaigns::audit(&Archive::open(Path::new(&path))?, mission.as_deref());
        }
        "maps" => {
            let path = args.next().ok_or("maps requires a WD archive")?;
            let params = match args.next().as_deref() {
                None => None,
                Some("--placements") => Some(args.next().ok_or("expected parameter archive")?),
                _ => return Err("maps ARCHIVE [--placements PARAMS.wd]".into()),
            };
            if args.next().is_some() {
                return Err("too many map arguments".into());
            }
            return maps(&path, params);
        }
        _ => {}
    }
    let mut opts = parse(first, args)?;
    opts.history = journal::Journal::open(&opts.after, opts.journal.as_deref())?;
    let journal = match (&opts.map, &opts.save_journal) {
        (Map::Campaign(dir, name), Some(path)) => {
            Some((PathBuf::from(dir), name.clone(), path.clone()))
        }
        _ => None,
    };
    recovery_file::preflight(&opts)?;
    let to_tick = opts.to_tick;
    let Some(mut state) = play(opts)? else {
        return Ok(());
    };
    // A range still promises verification of the complete recording.
    // Do not publish a checkpoint after a short file or an early close.
    if let Some(end) = to_tick {
        let actual = state.game.world().tick();
        if actual != end {
            return Err(
                format!("replay stopped at tick {actual} before requested tick {end}").into(),
            );
        }
        state
            .playback
            .take()
            .ok_or("missing replay")?
            .verify_tail(&state.game)?;
    }
    finish_match(state, journal)
}

fn finish_match(state: Match, journal: Option<(PathBuf, String, PathBuf)>) -> Result<()> {
    // Try every output before reporting the first failure. A full disk or
    // a broken recording must not take the save or the victory with it.
    let mut failed: Result<()> = Ok(());
    if let Some(writer) = state.recording {
        failed = failed.and(writer.finish().map(drop).map_err(Into::into));
    }
    let game = state.game;
    if let Some(path) = state.save {
        let written = recovery_file::write_new(Path::new(&path), &game.save())
            .map_err(|e| format!("cannot save {path}: {e}").into());
        failed = failed.and(written);
    }
    let world = game.world();
    let result = game.objective_text().unwrap_or_else(|| {
        if !game.finished() {
            "in progress".into()
        } else if let Some(team) = world.winning_team() {
            format!("team {team} won")
        } else if let Some(p) = world.winner() {
            format!("player {} won", p.0)
        } else {
            "draw".into()
        }
    });
    let _ = writeln!(
        io::stderr(),
        "Tick {}, {} surviving units, {result}",
        world.tick(),
        world.units().count()
    );
    if game.objective() == Objective::None {
        // Keep stdout reserved for portable per-tick traces.
        let _ = terminal::results(io::stderr().lock(), world);
    }
    if let Some((dir, name, path)) = journal {
        failed = failed.and(state.history.save_victory(&dir, &name, &game, &path));
    }
    failed?;
    if let Trace::Failed(error) = state.trace {
        return Err(format!("cannot write trace: {error}").into());
    }
    Ok(())
}

fn play(opts: options::Options) -> Result<Option<Match>> {
    #[cfg(feature = "graphics")]
    if opts.window || opts.screenshot.is_some() || opts.frames.is_some() {
        if matches!(opts.mode, Mode::Host(_) | Mode::Join(_))
            || opts.setup
            || (matches!(opts.map, Map::Browse(_))
                && opts.load.is_none()
                && !matches!(opts.mode, Mode::Replay(_)))
            || opts.campaign_picker()
        {
            return display::browse(opts);
        }
        let view = display::ReplayView {
            camera: opts.camera,
            screenshot: opts.screenshot.clone(),
            frames: opts.frames,
            effects: opts.effects.clone(),
            no_hud: opts.no_hud,
        };
        return display::run(prepare(opts)?, view).map(Some);
    }
    prepare(opts)?.state.terminal().map(Some)
}

struct Prepared {
    state: Match,
    #[cfg(feature = "graphics")]
    rolled_back_from: Option<u64>,
    #[cfg(feature = "graphics")]
    yaw: Option<u16>,
    #[cfg(feature = "graphics")]
    sound: Option<String>,
    #[cfg(feature = "graphics")]
    wd_dir: Option<PathBuf>,
    #[cfg(feature = "graphics")]
    mission: Option<Mission>,
    #[cfg(feature = "graphics")]
    stock_member: Option<String>,
}

fn prepare(opts: options::Options) -> Result<Prepared> {
    prepare_with_active(opts, None)
}

// The picker can already have an active surface (e.g. UCS5). Preserve
// the campaign identity for production and never select the slot twice.
fn prepare_with_active(opts: options::Options, active: Option<Map>) -> Result<Prepared> {
    prepare_observed(opts, active, &Progress::default(), None)
}

// File-backed setup supplies the checked starting state. The network
// worker must not read a different map or recipe after confirmation.
fn prepare_observed(
    mut opts: options::Options,
    active: Option<Map>,
    progress: &Progress,
    input: Option<Start>,
) -> Result<Prepared> {
    let implicit_slot = opts.settings == host_settings::Source::Query && opts.slot.is_none();
    let preview = (opts.settings == host_settings::Source::Query)
        .then(|| host_settings::fetch(&mut opts, progress))
        .transpose()?;
    let browsing = matches!(opts.map, Map::Browse(_));
    // A confirmed graphical setup already owns the frozen game.
    let file = if input.is_none() {
        Input::for_match(&mut opts, progress)?
    } else {
        None
    };
    // Resolve a shared save's local map before describing it. The
    // filename and the contents of the save never enter the preview.
    let advertised = matches!(opts.mode, Mode::Host(_))
        .then(|| lobby_map(&opts))
        .flatten();
    let campaign = if let Map::Campaign(dir, name) = opts.map {
        opts.map = match active {
            Some(map) => map,
            None => campaigns::choose(dir, &name, opts.selected, opts.builders, &opts.history)?,
        };
        Some(name)
    } else {
        None
    };
    #[cfg(feature = "graphics")]
    let wd_dir = match &opts.map {
        Map::Mission(path, _) if Path::new(path).is_dir() => Some(path.into()),
        Map::Mission(path, _) => Path::new(path).parent().map(|p| p.to_owned()),
        Map::Surface(dir, _) => Some(dir.clone()),
        _ => None,
    };
    let builders = opts.builders;
    let surface = match opts.map {
        Map::Surface(_, kind) => Some(kind),
        _ => None,
    };
    // Frozen setup already supplied the simulation. Keep the mission name
    // as a hint for the renderer's checked roster lookup in that case.
    #[cfg(feature = "graphics")]
    let want_visuals = surface.is_some() || (opts.placements.is_some() && input.is_none());
    #[cfg(feature = "graphics")]
    let stock_member = match &opts.map {
        Map::Mission(_, name) if !builders && !want_visuals => Some(name.clone()),
        _ => None,
    };
    let restoring =
        opts.recover.is_some() || opts.load.is_some() || matches!(opts.mode, Mode::Replay(_));
    let checkpoint_map = (restoring && input.is_none()).then(|| opts.map.clone());
    let mut library = None;
    let (start, mut playback, mission) = if let Some(start) = input {
        (start, None, None)
    } else {
        let (land, mission) = match opts.map {
            Map::Flat if builders => (Land::basin(), None),
            Map::Surface(dir, kind) => {
                let data = Archive::open(&dir)?;
                let (m, land) = data.mission(kind.name())?;
                library = Some(data);
                (land, Some(m))
            }
            Map::Mission(dir, name) if builders => {
                let data = Archive::open(Path::new(&dir))?;
                let (m, land) = data.mission(&name)?;
                library = Some(data);
                (land, Some(m))
            }
            other => terrain(other)?,
        };
        let (start, playback) = if let Some(file) = file {
            match file {
                Input::Recovery(bytes) => (
                    Start::Recover(Box::new(Recovery::decode(land, &bytes)?)),
                    None,
                ),
                Input::Recording(reader) => {
                    let (game, reader) = replay::Replay::open(land, reader)?;
                    (Start::new(game), Some(reader))
                }
                Input::Save(bytes) => (Start::new(Session::restore(land, &bytes)?), None),
            }
        } else {
            let seed = opts.seed.unwrap_or(2510);
            let players = opts.players.unwrap_or(2);
            let session = if let (Some(data), Some(m)) = (&library, &mission) {
                if let Some(kind) = surface {
                    let mut s = kind.start(data, land, m, seed)?;
                    if opts.pad_cargo.is_some() || opts.pad_carriers != 0 {
                        if !kind.supports_pad() {
                            return Err("this mission has no buildable transport pad".into());
                        }
                        s = s.with_pad_manifest(opts.pad_cargo.unwrap_or(0), opts.pad_carriers)?;
                    }
                    if let Some(amount) = opts.ucs7_cargo {
                        s = s.with_ucs7_cargo(amount)?;
                    }
                    if opts.ed4_cargo.is_some() || opts.ed4_carriers != 0 {
                        s = s.with_ed4_manifest(opts.ed4_cargo.unwrap_or(0), opts.ed4_carriers)?;
                    }
                    if let Some([hull, weapon]) = &opts.factory_design {
                        let name = campaign
                            .as_deref()
                            .ok_or("factory selection needs a campaign")?;
                        let funding = opts.history.factory_research(data, name, opts.selected)?;
                        let params = data.parameters()?;
                        let design = params.ground_design(&funding.queue, hull, weapon)?;
                        s = s.with_factory_design(&params, &funding.queue, design.ids)?;
                        let _ = writeln!(
                            io::stderr(),
                            "Factory   {} + {}   {} credits   {} ticks",
                            design.hull,
                            design.weapon,
                            design.price(),
                            design.ticks()
                        );
                    }
                    if opts
                        .players
                        .is_some_and(|n| usize::from(n) != s.next_sequences().len())
                    {
                        return Err("player count differs from the selected mission".into());
                    }
                    s
                } else {
                    let params = data.parameters()?;
                    let mut s = skirmish::installed_builders(land, m, &params, players, seed)?;
                    if let Some(credits) = opts.credits {
                        s = s.with_builder_funds(credits)?;
                    }
                    if let Some([hull, gun]) = &opts.factory_design {
                        use moon2510::research::{Mode, Queue};
                        let design =
                            params.ground_design(&Queue::new(2, Mode::Skirmish)?, hull, gun)?;
                        s.with_builder_design_slots(&params, design.ids, opts.factory_slots)?
                    } else {
                        s
                    }
                }
            } else if let (Some(path), Some(m)) = (opts.placements, &mission) {
                Deployment::read(land, m, &archive(path)?.parameters()?, seed)?.start(players)?
            } else if builders {
                skirmish::builders(players, seed)?
            } else {
                let starts = mission.as_ref().map(|m| {
                    m.starts()
                        .iter()
                        .map(|s| Pos { x: s.x, y: s.y })
                        .collect::<Vec<_>>()
                });
                skirmish::start_match(land, players, starts.as_deref(), seed)?
            };
            let session = if let Some(teams) = opts.teams {
                session.with_teams(&teams)?
            } else {
                session
            };
            (
                Start::new(if opts.fog {
                    session.with_fog()?
                } else {
                    session
                }),
                None,
            )
        };
        (start, playback, mission)
    };
    let game = start.game();
    if browsing
        && restoring
        && (game.objective() != Objective::None || builders != game.world().builder_skirmish())
    {
        return Err("Expected a skirmish file matching the --builders setting".into());
    }
    let mut alternatives = 0;
    if let Some(settings) = preview {
        host_settings::verify(game, &settings)?;
        if implicit_slot {
            // Fetch selected the lowest open bit. Explicit and graphical
            // choices are fixed, even if another guest beats us to a seat.
            alternatives = settings.open & settings.open.saturating_sub(1);
        }
        opts.settings = host_settings::Source::Preview {
            bots: settings.bots,
        };
    }
    if game.next_sequences().len() < 2 && playback.is_none() {
        return Err("skirmish requires at least two machines".into());
    }
    if builders && !game.world().builder_skirmish() {
        return Err("expected a builder skirmish recording or checkpoint".into());
    }
    if let Some(kind) = surface
        && !kind.accepts(game)
    {
        return Err(format!("expected a {} recording or checkpoint", kind.name()).into());
    }
    if restoring && let (Some(kind), Some(data), Some(m)) = (surface, &library, &mission) {
        kind.check_deployment(data, m, game)?;
    }
    if opts.detour && !matches!(game.objective(),Objective::Ucs(m) if m.tunnel().is_some()) {
        return Err("--detour requires a UCS mission 1 game with tunnel entrances".into());
    }
    // Standalone recordings can use any supported ammunition level.
    // Campaign loads must match the equipment earned at mission start.
    let world = game.world();
    if opts
        .ed4_cargo
        .is_some_and(|amount| world.ed4_cargo() != amount)
        || opts.ed4_carriers != 0 && world.ed4_carriers() != opts.ed4_carriers
    {
        return Err("transport requires campaign ED4".into());
    }
    if opts
        .ucs7_cargo
        .is_some_and(|amount| world.ucs7_cargo() != amount)
    {
        return Err("transport requires campaign UCS7".into());
    }
    if let Some((x, y, _)) = opts.camera {
        let land = world.land();
        if x >= land.width() || y >= land.height() {
            return Err(format!(
                "--camera tile ({x}, {y}) is outside the {} by {} replay map",
                land.width(),
                land.height()
            )
            .into());
        }
    }
    let default_slot = u8::from(game.objective() != Objective::None);
    let host = MachineId(opts.host_slot.unwrap_or(default_slot));
    let player = Player(if let Some(slot) = opts.perspective {
        if game.objective() != Objective::None || playback.is_none() {
            return Err("--perspective requires a skirmish replay".into());
        }
        if !world.players().any(|p| p.0 == slot) {
            return Err(format!("player {slot} is absent from this recording").into());
        }
        slot
    } else if matches!(opts.mode, Mode::Join(_)) {
        options::join_slot(opts.slot, host.0, game.next_sequences().len())?
    } else if matches!(opts.mode, Mode::Play)
        && let Some(slot) = opts.slot
    {
        // Local control is independent of the host slot. Check the restored
        // objective too, since a mission can share terrain with a skirmish.
        if game.objective() != Objective::None {
            return Err("play --slot requires a skirmish save".into());
        }
        if !world.players().any(|p| p.0 == slot) {
            return Err(format!("player {slot} is absent from this save").into());
        }
        slot
    } else {
        host.0
    });
    if opts.pad_cargo.is_some_and(|n| world.pad_cargo() != n)
        || opts.pad_carriers != 0 && world.pad_carriers() != opts.pad_carriers
    {
        return Err("a constructed pad requires a supported campaign mission".into());
    }
    if (world.ed4_cargo() != 0
        || world.ed4_carriers() != 0
        || world.ucs7_cargo() != 0
        || world.pad_cargo() != 0
        || world.pad_carriers() != 0)
        && let Some(name) = campaign.as_deref()
    {
        let data = library.as_ref().ok_or("shipment requires installed data")?;
        opts.history
            .check_manifest(data, name, opts.selected, world)?;
    }
    if player == Player(1) && campaign.is_some() {
        if world.pad_cargo() != 0 || world.pad_carriers() != 0 {
            let _ = writeln!(
                io::stderr(),
                "Pad shipment   {} credits   {} undelivered   {} carriers   {} aboard",
                world.pad_cargo(),
                world.pad_in_transit(),
                world.pad_carriers(),
                world.pad_carriers_in_transit()
            );
        } else if world.ucs7_cargo() != 0 {
            let _ = writeln!(
                io::stderr(),
                "UCS7 shipment   {} credits   {} in transit",
                world.ucs7_cargo(),
                world.ucs7_in_transit()
            );
        } else if world.ed4_cargo() != 0 || world.ed4_carriers() != 0 {
            let _ = writeln!(
                io::stderr(),
                "ED4 shipment   {} credits   {} in transit   {} carriers   {} aboard",
                world.ed4_cargo(),
                world.ed4_in_transit(),
                world.ed4_carriers(),
                world.ed4_carriers_in_transit()
            );
        }
    }
    if let Some(map) = &checkpoint_map {
        validate_builder_checkpoint(map, game)?;
    }
    if let Some(race) = world.factory_race()
        && !world.builder_skirmish()
        && opts.factory_design.is_none()
    {
        let data = library.as_ref().ok_or("installed factory data required")?;
        let params = data.parameters()?;
        let valid = if let Some(ids) = world.factory_design() {
            if !world.matches_factory_economy(&params)? {
                return Err("factory economy does not match installed parameters".into());
            }
            if let Some(name) = campaign.as_deref() {
                let state = opts.history.factory_research(data, name, opts.selected)?;
                let design = params.ground_design_by_id(&state.queue, ids)?;
                world.matches_factory_design(&design)
            } else {
                params
                    .installed_ground_designs(ids)?
                    .any(|d| d.race == race && world.matches_factory_design(&d))
            }
        } else {
            world.matches_default_factory_design(&params)?
        };
        if !valid {
            return Err("factory design does not match installed parameters and research".into());
        }
    }
    drop(library);
    let mut remaining = if playback.is_some() {
        u32::MAX
    } else {
        let default = if default_slot == 1 || world.builder_skirmish() {
            4000
        } else {
            200
        };
        let default = surface.map_or(default, Surface::turns);
        options::turn_limit(opts.turns, opts.window, default)
    };
    let settings = if let Some(map) = advertised
        && game.objective() == Objective::None
        // Custom saves may retain idle machines without a player. The
        // preview would offer them as playable seats. Keep manual joins.
        && (opts.load.is_none() || world.players().count() == game.next_sequences().len())
    {
        // A pinned installed save may supply the construction rules
        // itself even when the host omitted --builders.
        let map = match (map, world.builder_skirmish()) {
            (SkirmishMap::Mission, true) => SkirmishMap::Builders,
            (SkirmishMap::Flat, true) => SkirmishMap::Basin,
            _ => map,
        };
        LobbySettings::Advertise {
            map,
            seed: opts.load.is_none().then_some(opts.seed.unwrap_or(2510)),
            turns: remaining,
        }
    } else if let host_settings::Source::Preview { bots } = opts.settings {
        LobbySettings::Preview {
            turns: remaining,
            bots,
            alternatives,
        }
    } else {
        LobbySettings::Manual { turns: remaining }
    };
    #[cfg(feature = "graphics")]
    let recovery_tick = matches!(&start, Start::Recover(_)).then(|| start.game().world().tick());
    let connection = connect(
        &opts.mode, settings, &opts.bots, player, host, start, progress,
    );
    // Release UI socket handles on errors too, even if the connection
    // diagnostic stays on screen until the player dismisses it.
    progress.handoff()?;
    let (mut game, peer, player) = connection?;
    // Count from the agreed opening, including a negotiated rollback.
    // An explicit shorter guest run still permits a planned early exit.
    if matches!(opts.mode, Mode::Join(_))
        && let Some(limit) = peer.as_ref().and_then(Peer::turn_limit)
    {
        let turns = opts.turns.unwrap_or(limit).min(limit);
        if turns != remaining {
            let _ = writeln!(io::stderr(), "Using host turn limit {limit}");
        }
        remaining = turns;
    }
    // Check the opening against the local terrain and equipment before
    // fast-forwarding. Skipped turns never reach the HUD or trace.
    if let Some(reader) = &mut playback {
        if let Some(start) = opts.from_tick {
            reader.advance_to(&mut game, start)?;
        }
        if let Some(end) = opts.to_tick {
            let tick = game.world().tick();
            let span = end.checked_sub(tick).ok_or_else(|| {
                format!("requested tick {end} is before replay checkpoint at tick {tick}")
            })?;
            remaining = u32::try_from(span / moon2510::session::TICKS_PER_TURN as u64)?;
        }
    }
    let mut state = Match {
        save: opts.save,
        history: opts.history,
        game,
        player,
        peer,
        recovery: None,
        recording: None,
        remaining,
        detour: opts.detour,
        auto: playback.is_some() || opts.auto || matches!(opts.mode, Mode::Demo),
        playback,
        trace: if opts.trace { Trace::On } else { Trace::Off },
    };
    state.open_outputs(opts.autosave, opts.record)?;
    if implicit_slot {
        let _ = writeln!(io::stderr(), "Joined slot {}", player.0);
    }
    Ok(Prepared {
        #[cfg(feature = "graphics")]
        rolled_back_from: recovery_tick.filter(|&tick| tick > state.game.world().tick()),
        state,
        #[cfg(feature = "graphics")]
        yaw: opts.yaw,
        #[cfg(feature = "graphics")]
        sound: opts.sound,
        #[cfg(feature = "graphics")]
        wd_dir,
        #[cfg(feature = "graphics")]
        mission: mission.filter(|_| want_visuals),
        #[cfg(feature = "graphics")]
        stock_member,
    })
}

fn main() -> ExitCode {
    match run() {
        Ok(()) => ExitCode::SUCCESS,
        Err(e) => {
            let _ = writeln!(io::stderr(), "moon2510: {e}");
            ExitCode::FAILURE
        }
    }
}
