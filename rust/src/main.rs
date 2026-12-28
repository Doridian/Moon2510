//! Front ends share the same match driver and fixed-tick command path.
mod campaigns;
#[cfg(feature = "graphics")]
mod display;
#[cfg(feature = "graphics")]
mod geometry;
mod recovery_file;
mod scriptcheck;
mod terminal;

use moon2510::archive::Archive;
use moon2510::deployment::Deployment;
use moon2510::land::Land;
use moon2510::mission::Mission;
use moon2510::objective::Objective;
use moon2510::peer::{MAX_RECOVERY, Peer, Recovery};
use moon2510::replay::{self, Recorder};
use moon2510::session::{Session, terrain_id};
use moon2510::skirmish;
use moon2510::turns::{Host, MachineId, OrderSource, Turn};
use moon2510::world::{Command, Player, Pos};
use recovery_file::RecoveryFile;
use std::error::Error;
use std::fs::File;
use std::io::{BufReader, BufWriter, Read, Write};
use std::net::{TcpListener, TcpStream};
use std::path::{Path, PathBuf};
use std::process::ExitCode;
use std::time::Duration;

type Result<T> = std::result::Result<T, Box<dyn Error>>;

mod options;
use options::{HELP, Map, Mode, parse};

fn read_file(path: impl AsRef<Path>, limit: usize) -> Result<Vec<u8>> {
    let path = path.as_ref();
    let mut bytes = Vec::new();
    File::open(path)?
        .take(limit as u64 + 1)
        .read_to_end(&mut bytes)?;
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
        println!(
            "{}x{}  {} starts  {identity:016x}{extra}  {name}",
            mission.width(),
            mission.height(),
            mission.starts().len()
        );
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
        Map::Tutorial(_) | Map::Ucs(_) | Map::Defense(_) | Map::Conquest(_) | Map::Campaign(..) => {
            return Err("expected a mission library".into());
        }
    })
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

fn connect(
    mode: &Mode,
    player: Player,
    host: MachineId,
    start: Start,
) -> Result<(Session, Option<Peer>)> {
    let count = start.game().next_sequences().len();
    let local_tick = start.game().world().tick();
    let recovering = matches!(start, Start::Recover(_));
    if usize::from(host.0) >= count {
        return Err("host slot outside this match".into());
    }
    let timeout = Some(Duration::from_secs(300));
    let (peer, game) = match mode {
        Mode::Host(addr) => {
            let listener = TcpListener::bind(addr)?;
            let guests = count - 1;
            eprintln!("Waiting for {guests} peer(s) on {}", listener.local_addr()?);
            let mut streams = Vec::with_capacity(guests);
            for _ in 0..guests {
                let (stream, _) = listener.accept()?;
                stream.set_read_timeout(timeout)?;
                streams.push(stream);
            }
            match start {
                Start::Game(game) => (Peer::host_as(streams, host, &game)?, *game),
                Start::Recover(state) => Peer::recover_as(streams, host, *state)?,
            }
        }
        Mode::Join(addr) => {
            if player.0 == host.0 || usize::from(player.0) >= count {
                return Err("join requires a non-host player slot in this match".into());
            }
            let stream = TcpStream::connect(addr)?;
            stream.set_read_timeout(timeout)?;
            let me = MachineId(player.0);
            match start {
                Start::Game(game) => (Peer::join_host(stream, me, host, &game)?, *game),
                Start::Recover(state) => Peer::rejoin(stream, me, host, *state)?,
            }
        }
        _ => {
            return match start {
                Start::Game(game) => Ok((*game, None)),
                Start::Recover(_) => Err("network recovery requires host or join".into()),
            };
        }
    };
    if recovering {
        let tick = game.world().tick();
        eprintln!("Reconnected at tick {tick}, local recovery file was at tick {local_tick}");
        if tick < local_tick {
            eprintln!("Rolled back the last turn. Reissue any orders after tick {tick}.");
        }
    }
    Ok((game, Some(peer)))
}

fn automatic_orders(game: &Session, player: Player) -> Vec<Command> {
    if let Objective::Conquest(c) = game.objective() {
        return skirmish::conquest_orders(game.world(), player, c);
    }
    if let Objective::Defense(d) = game.objective() {
        return skirmish::defense_orders(game.world(), player, d);
    }
    // The other scripted scenarios start with stationary opponents.
    if game.objective() != Objective::None && player == Player(0) {
        Vec::new()
    } else if game.objective().is_ucs() {
        let Some((unit, to)) = game.objective().destination() else {
            return Vec::new();
        };
        let command = Command::Move { unit, to };
        if game
            .world()
            .unit(unit)
            .is_some_and(|u| u.player() == player && u.pos() != to && u.command() != Some(command))
        {
            vec![command]
        } else {
            Vec::new()
        }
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

/// Terminal, graphical client and bots share one order and recording path.
struct Match {
    game: Session,
    player: Player,
    peer: Option<Peer>,
    recovery: Option<RecoveryFile>,
    playback: Option<replay::Replay<BufReader<File>>>,
    recording: Option<Recorder<BufWriter<File>>>,
    remaining: u32,
    auto: bool,
    trace: bool,
}

impl Match {
    fn finished(&self) -> bool {
        self.remaining == 0 || (self.playback.is_none() && self.game.finished())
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
            let commands = if self.auto {
                automatic_orders(&self.game, self.player)
            } else {
                commands
            };
            let local;
            let (turn, ticks) = if let Some(peer) = &mut self.peer {
                let ticks = match peer.advance(&mut self.game, &commands) {
                    Ok(ticks) => ticks,
                    Err(error) => {
                        let tick = self.game.world().tick();
                        if let Some(path) = &self.recovery {
                            eprintln!(
                                "Reconnect with --recover {:?} and the same map",
                                path.path()
                            );
                        }
                        if let Some(writer) = self.recording.take()
                            && let Err(e) = writer.finish()
                        {
                            eprintln!("Could not finish recording: {e}");
                        }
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
                if let Some(file) = &self.recovery {
                    file.update(peer, &self.game)?;
                }
                (peer.last_turn().ok_or("missing confirmed turn")?, ticks)
            } else {
                local = local_turn(&self.game, self.player, commands)?;
                let ticks = self.game.advance(local.clone())?;
                (&local, ticks)
            };
            if let Some(writer) = &mut self.recording {
                writer.record(turn, &ticks)?;
            }
            ticks
        };
        if self.trace {
            for tick in ticks {
                println!("{tick}");
            }
        }
        self.remaining -= 1;
        Ok(())
    }

    fn terminal(mut self) -> Result<Self> {
        while !self.finished() {
            if !self.auto
                && let Some(text) = self.game.objective_text()
            {
                eprintln!("{text}");
            }
            let commands = if self.auto || self.game.world().finished() {
                Vec::new()
            } else if let Some(commands) = terminal::prompt(self.game.world(), self.player)? {
                commands
            } else {
                break;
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
            println!("{HELP}");
            return Ok(());
        }
        "scripts" | "verify-ed" | "verify-ucs" | "verify-ucs2" | "verify-ucs3" | "campaigns" => {
            let path = args.next().ok_or("expected a data path")?;
            if args.next().is_some() {
                return Err("expected a single data path".into());
            }
            return match first.as_str() {
                "scripts" => scriptcheck::list(&archive(path)?),
                "campaigns" => campaigns::list(&Archive::open(Path::new(&path))?),
                "verify-ucs2" => scriptcheck::defense::verify(Path::new(&path)),
                "verify-ucs3" => scriptcheck::conquest::verify(Path::new(&path)),
                "verify-ucs" => scriptcheck::ucs(Path::new(&path)),
                _ => scriptcheck::ed(Path::new(&path)),
            };
        }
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
    if let Map::Campaign(dir, name) = opts.map {
        opts.map = campaigns::choose(dir, &name, opts.selected, opts.builders, &opts.after)?;
    }
    #[cfg(feature = "graphics")]
    let wd_dir = match &opts.map {
        Map::Mission(path, _) if Path::new(path).is_dir() => Some(path.into()),
        Map::Mission(path, _) => Path::new(path).parent().map(|p| p.to_owned()),
        Map::Tutorial(dir) | Map::Ucs(dir) | Map::Defense(dir) | Map::Conquest(dir) => {
            Some(dir.clone())
        }
        _ => None,
    };
    let builders = opts.builders;
    let tutorial = matches!(opts.map, Map::Tutorial(_));
    let ucs = matches!(opts.map, Map::Ucs(_));
    let defense = matches!(opts.map, Map::Defense(_));
    let conquest = matches!(opts.map, Map::Conquest(_));
    let mut conquest_data = None;
    #[cfg(feature = "graphics")]
    let want_visuals =
        tutorial || ucs || defense || conquest || (!builders && opts.placements.is_some());
    let mut defense_script = None;
    let placement_path = opts.placements.map(PathBuf::from);
    let (land, mission, params) = match opts.map {
        Map::Flat if builders => (Land::basin(), None, None),
        map if tutorial || ucs || builders || defense || conquest => {
            let (dir, name) = match map {
                Map::Tutorial(dir) => (dir, String::from("Levels/!TutorialED.mis")),
                Map::Ucs(dir) => (dir, String::from("Levels/!ds_ucsmission1.mis")),
                Map::Defense(dir) => (dir, String::from("Levels/!ds_ucsmission2.mis")),
                Map::Conquest(dir) => (dir, String::from("Levels/!ds_ucsmission3.mis")),
                Map::Mission(path, name) => (PathBuf::from(path), name),
                _ => return Err("expected a mission and its WDFiles directory".into()),
            };
            let data = Archive::open(&dir)?;
            let (mission, land) = data.mission(&name)?;
            let params = if opts.load.is_some()
                || opts.recover.is_some()
                || matches!(opts.mode, Mode::Replay(_))
            {
                None
            } else {
                if defense {
                    defense_script = Some(data.script("ls_ucs_m02")?);
                }
                Some(data.parameters()?)
            };
            if conquest && params.is_some() {
                conquest_data = Some(data);
            }
            (land, Some(mission), params)
        }
        other => {
            let (land, mission) = terrain(other)?;
            let params = placement_path
                .map(|path| -> Result<_> { Ok(archive(path)?.parameters()?) })
                .transpose()?;
            (land, mission, params)
        }
    };
    let (start, playback) = if let Some(path) = opts.recover {
        let bytes = read_file(path, MAX_RECOVERY)?;
        (
            Start::Recover(Box::new(Recovery::decode(land, &bytes)?)),
            None,
        )
    } else if let Mode::Replay(ref path) = opts.mode {
        let (game, reader) = replay::Replay::open(land, BufReader::new(File::open(path)?))?;
        (Start::new(game), Some(reader))
    } else if let Some(path) = opts.load {
        (
            Start::new(Session::restore(
                land,
                &read_file(&path, replay::MAX_SAVE)?,
            )?),
            None,
        )
    } else {
        let seed = opts.seed.unwrap_or(2510);
        let players = opts.players.unwrap_or(2);
        let session = if let (Some(params), Some(m)) = (params, &mission) {
            if let Some(data) = conquest_data {
                Session::ucs_conquest(land, m, &params, &data, seed)?
            } else if let Some(script) = defense_script {
                Session::ucs_defense(land, m, &params, &script, seed)?
            } else if builders {
                skirmish::installed_builders(land, m, &params, players, seed)?
            } else if ucs {
                Deployment::ucs(land, m, &params, seed)?
            } else {
                let deployment = Deployment::read(land, m, &params, seed)?;
                if tutorial {
                    deployment.start_ed_tutorial(&params)?
                } else {
                    deployment.start(players)?
                }
            }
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
        (
            Start::new(if opts.fog {
                session.with_fog()?
            } else {
                session
            }),
            None,
        )
    };
    let game = start.game();
    if game.next_sequences().len() < 2 && playback.is_none() {
        return Err("skirmish requires at least two machines".into());
    }
    if builders && !game.world().builder_skirmish() {
        return Err("expected a builder skirmish recording or checkpoint".into());
    }
    if conquest && !game.objective().is_conquest() {
        return Err("expected UCS mission 3".into());
    }
    if defense && !game.objective().is_defense() {
        return Err("expected UCS mission 2".into());
    }
    if ucs && !matches!(game.objective(), Objective::Ucs(_)) {
        return Err("expected a UCS mission 1 recording or checkpoint".into());
    }
    if tutorial && !game.objective().is_ed() {
        return Err("expected a tutorial recording or checkpoint".into());
    }
    let default_slot = u8::from(game.objective() != Objective::None);
    let host = MachineId(opts.host_slot.unwrap_or(default_slot));
    let player = Player(if matches!(opts.mode, Mode::Join(_)) {
        opts.slot.unwrap_or(u8::from(host.0 == 0))
    } else {
        host.0
    });
    let (game, peer) = connect(&opts.mode, player, host, start)?;
    let recovery = if let Some(path) = opts.autosave {
        Some(RecoveryFile::create(
            path,
            peer.as_ref().ok_or("missing network peer")?,
            &game,
        )?)
    } else {
        None
    };
    let recording = opts
        .record
        .map(|path| Recorder::start(BufWriter::new(File::create_new(path)?), &game))
        .transpose()?;
    let state = Match {
        game,
        player,
        peer,
        recovery,
        recording,
        remaining: if playback.is_some() {
            u32::MAX
        } else {
            opts.turns.unwrap_or(if defense || conquest {
                14_000
            } else if default_slot == 1 || builders {
                4000
            } else {
                200
            })
        },
        auto: playback.is_some() || opts.auto || matches!(opts.mode, Mode::Demo),
        playback,
        trace: opts.trace,
    };
    #[cfg(feature = "graphics")]
    let state = if opts.window {
        display::run(
            state,
            wd_dir.as_deref(),
            mission.as_ref().filter(|_| want_visuals),
        )?
    } else {
        state.terminal()?
    };
    #[cfg(not(feature = "graphics"))]
    let state = state.terminal()?;
    if let Some(writer) = state.recording {
        writer.finish()?;
    }
    let game = state.game;
    if let Some(path) = opts.save {
        File::create_new(path)?.write_all(&game.save())?;
    }
    let world = game.world();
    let result = match world.winner() {
        _ if game.objective().is_ucs() || game.objective().complete() => {
            game.objective_text().ok_or("missing mission description")?
        }
        _ if !game.finished() => "in progress".into(),
        Some(p) => format!("player {} won", p.0),
        None => "draw".into(),
    };
    eprintln!(
        "Tick {}, {} surviving units, {result}",
        world.tick(),
        world.units().count()
    );
    Ok(())
}

fn main() -> ExitCode {
    match run() {
        Ok(()) => ExitCode::SUCCESS,
        Err(e) => {
            eprintln!("moon2510: {e}");
            ExitCode::FAILURE
        }
    }
}
