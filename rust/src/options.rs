//! Command line validation happens before any archive or socket is opened.
use super::{PathBuf, Result, Surface, host_settings::Source};

pub(super) const HELP: &str = "Moon2510 | Rust skirmish
  moon2510 menu WDFILES         Open the game menu (requires graphics)
  moon2510 menu --check WDFILES Exercise a hidden native window from menu to game and back
  moon2510 menu --check-network WDFILES Test two hidden match windows on loopback
  moon2510 skirmish             Set up local or network play (requires graphics)
                                Defaults to --arena. Builders default to the basin.
                                Choose terrain with --browse, --mission or --land.
                                Use --builders or --placements PARAMS with --browse or --mission.
                                Use --autosave or --recover to open network setup.
                                Use --load FILE to resume a checkpoint.
                                For --load or --recover, specify the original terrain or
                                use --browse WDFILES to find it. The save supplies players,
                                teams, seed and fog.
  moon2510 demo                 Run bots to victory or the turn limit
  moon2510 play                 Command your side against bots
  moon2510 host IP:PORT         Accept trusted peers
  moon2510 inspect FILE         Verify a save, recording or recovery file and show its final tick
                                Finds built-in terrain automatically. Otherwise use --browse
                                WDFILES, --mission WDFILES NAME or --land FILE.
  moon2510 inspect-host IP:PORT Preview a skirmish and open slots without joining
  moon2510 join IP:PORT         Connect to a host
  moon2510 join IP:PORT --from-host [--load FILE]
                                Use the host's settings and first open slot or request --slot N.
                                For a saved skirmish, supply your copy of the host's save
                                with --load FILE. Use --recover separately to reconnect.
                                Built-in maps are automatic. Use --land FILE for loose terrain.
                                Use --browse WDFILES to find the hosted map locally or
                                --mission WDFILES NAME to specify it. Add --builders
                                for installed builder games. Use --placements PARAMS
                                only for new skirmishes with placed units.
  moon2510 replay FILE          Verify a recording, optionally showing a range of ticks.
                                Use equal --from-tick and --to-tick values with --save FILE
                                to extract a checkpoint at that tick.
  moon2510 builder-designs WDFILES   List installed skirmish factory choices
  moon2510 maps ARCHIVE         List missions, starts and terrain fingerprints
  moon2510 scripts ARCHIVE      Validate ECO scripts and list entry points
  moon2510 campaigns WDFILES    Show registered missions and choices
  moon2510 journal WDFILES CAMPAIGN FILE  Validate and list campaign victories
  moon2510 research WDFILES CAMPAIGN [--journal FILE] [--select SLOT] [--plan KEY | --design NAME | --designs | --vehicles]
  moon2510 research WDFILES CAMPAIGN [--journal FILE] ACTION --save-journal NEW
    ACTION    --queue KEY, --cancel KEY, --hold KEY, --release KEY, --pause or --resume
  moon2510 audit WDFILES [NAME] Check mission startup requests
  moon2510 verify-ed WDFILES            Compare the ED lessons with the installed script
  moon2510 verify-tutorial-ed1 WDFILES  Check ED bridge, tunnels and airlift
  moon2510 verify-tutorial-ed2 WDFILES  Check ED recycle and capture
  moon2510 verify-tutorial-ed3 WDFILES  Check the ED transport tutorial
  moon2510 verify-tutorial-lc WDFILES   Check the LC tutorial
  moon2510 verify-tutorial-ucs WDFILES  Check the UCS tutorial
  moon2510 verify-ed1 WDFILES           Check the ED assault and mining mission
  moon2510 verify-ed2 WDFILES           Check the ED attack on the UCS base
  moon2510 verify-ed3 WDFILES           Check the ED repair and escort mission
  moon2510 verify-ed4 WDFILES           Check the ED expansion and UCS assault
  moon2510 verify-ed5 WDFILES           Check the ED alliance and relief force
  moon2510 verify-ed6 WDFILES           Check the ED dam mission
  moon2510 verify-ed7 WDFILES           Check the ED dam defense
  moon2510 verify-ed8 WDFILES           Check command center capture
  moon2510 verify-ed9 WDFILES           Check the radar escort
  moon2510 verify-ed10 WDFILES          Check the final assault
  moon2510 verify-lc WDFILES            Check the LC research defense
  moon2510 verify-lc2 WDFILES           Check the LC assault on ED
  moon2510 verify-lc3 WDFILES           Check the LC artillery assault
  moon2510 verify-lc4 WDFILES           Check the LC headquarters capture
  moon2510 verify-lc5 WDFILES           Check the LC colony rescue
  moon2510 verify-lc6 WDFILES           Check the LC radar escort
  moon2510 verify-lc7 WDFILES           Check the LC artifact recovery
  moon2510 verify-lc8 WDFILES           Check the LC surface and tunnel defense
  moon2510 verify-lc9 WDFILES           Check the LC ion tank escort
  moon2510 verify-lc10 WDFILES          Check the LC campaign finale
  moon2510 verify-ucs WDFILES           Compare the UCS surface route with the installed script
  moon2510 verify-ucs-tunnels WDFILES   Check the UCS underground detour
  moon2510 verify-ucs2 WDFILES          Check UCS defense waves and outcome
  moon2510 verify-ucs3 WDFILES          Check UCS capture, production and mission results
  moon2510 verify-ucs4 WDFILES          Verify UCS siege and tunnel convoy
  moon2510 verify-ucs5 WDFILES          Verify the three-sided UCS breakout
  moon2510 verify-ucs6 WDFILES          Verify the convoy rescue and scouting loss
  moon2510 verify-ucs7 WDFILES          Verify the naval mission
  moon2510 verify-ucs8 WDFILES          Verify the Golan mission
  moon2510 verify-ucs9 WDFILES          Verify the ED alliance mission
  moon2510 verify-ucs10 WDFILES         Check the Golan finale

  --players N                   Participants, 2 to 16 (scripted missions set their own count)
  --teams 0,1,0,1               New skirmish team IDs (0 to 15) in player slot order
                                Sets --players if omitted. Use at least two teams.
  --slot N                      Guest ID (required for 3+ players unless using --from-host)
                                With play --load, control this saved skirmish player (default 0).
  --host-slot N                 Host player ID on all peers (default 0, scripted games 1)
  --bots 1,3                    Give these skirmish slots to host-controlled bots
                                Host or skirmish setup only. Use distinct IDs from 0 to 15.
                                Include bots in the total for --players.
  --arena                       Synthetic map with water and deposits
  --builders                    Start with builders on Basin (2 to 4 players).
                                Installed maps support 2 to 16 where space allows.
                                Use --mission WDFILES NAME or skirmish --browse WDFILES.
  --fog                         Limit visibility to friendly sight on a new map
  --browse WDFILES              Choose a map in skirmish or play/demo --window
                                With --load, --recover, replay or join --from-host,
                                find matching installed terrain even without --window.
                                Add --builders for installed builder skirmishes.
  --campaign WDFILES SCRIPT     Start the active mission or choose in a local window
  --select SLOT                 Choose an offered campaign mission directly
  --pad-cargo N     Reserve 1-5000 credits for delivery to a constructed pad
  --ucs7-cargo N    Send 1-5000 credits to UCS7 from the home base
  --pad-carriers N  Send one or two available ED home carriers to a constructed pad
  --ed4-carriers N  Bring one or two starting home carriers to ED4
  --ed4-cargo N     Ship 1 to 5000 home credits on entry to ED4
  --factory-design HULL GUN     Choose the factory vehicle for a new match.
                                Use --builders with --mission WDFILES NAME or
                                skirmish --builders --browse WDFILES.
                                Also available with --campaign for ED1-2, ED4-10,
                                UCS2-10, LC1-2 or LC7-10.
  --factory-slots 0,2           Apply --factory-design to these installed builder
                                slots (0 to 15, including bots). Other slots start
                                with the default vehicle. Omit for a shared design.
  --credits N                   Starting credits with --builders on an installed map:
                                5000, 10000, 20000 (default), 30000, 50000 or 100000
  --tutorial WDFILES                    ED construction, scouting and combat
  --tutorial-ed1 WDFILES                ED bridge, tunnels and airlift lesson
  --tutorial-ed2 WDFILES                ED recycle and capture lesson
  --tutorial-ed3 WDFILES                ED training, transport a builder and 5000 credits
  --tutorial-lc WDFILES                 LC construction, scouting and combat
  --tutorial-ucs WDFILES                UCS training, build a base and clear ED vehicles
  --ed1 WDFILES                 ED mission 1, assault and mining
  --ed2 WDFILES                 ED mission 2, attack the UCS base
  --ed3 WDFILES                 ED mission 3, repair the base and escort the trucks
  --ed4 WDFILES                 ED mission 4, expand and destroy the UCS base
  --ed5 WDFILES                 ED mission 5, defend the allied base
  --ed6 WDFILES                 ED mission 6, destroy the dam
  --ed7 WDFILES                 ED mission 7, defend the dam
  --ed8 WDFILES                 ED mission 8, capture four command centers
  --ed9 WDFILES                 ED mission 9, escort radar units
  --ed10 WDFILES                ED mission 10, final assault
  --lc WDFILES                  LC mission 1, defend three research centers
  --lc2 WDFILES                 LC mission 2, destroy the ED base
  --lc3 WDFILES                 LC mission 3, clear artillery and destroy ED buildings
  --lc4 WDFILES                 LC mission 4, capture the UCS headquarters
  --lc5 WDFILES                 LC mission 5, protect the colony
  --lc6 WDFILES                 LC mission 6, rescue the radar vehicle
  --lc7 WDFILES                 LC mission 7, recover the artifact
  --lc8 WDFILES                 LC mission 8, defend against UCS
  --lc9 WDFILES                 LC mission 9, disable Golan
  --lc10 WDFILES                LC mission 10, hold the line
  --ucs WDFILES                 UCS mission 1, surface route
  --ucs2 WDFILES                UCS mission 2, surface defense
  --ucs3 WDFILES                UCS mission 3, capture and build
  --ucs4 WDFILES                UCS mission 4, siege and tunnel convoy
  --ucs5 WDFILES                UCS mission 5, breakout against two rivals
  --ucs6 WDFILES                UCS mission 6, intercept and protect the convoy
  --ucs7 WDFILES                UCS mission 7, repel the fleet
  --ucs8 WDFILES                UCS mission 8, protect both commanders
  --ucs9 WDFILES                UCS mission 9, defend the ED alliance
  --ucs10 WDFILES               UCS mission 10, save the coalition
  --journal FILE                Resume a campaign from its victory journal
  --save-journal FILE           Create a new journal after a campaign victory
  --after SAVE                  Follow a result, repeat in mission order
  --mission ARCHIVE NAME        Use the first N active mission starts
  --placements PARAMS.wd        Start from placed vehicles, ships and factories
  --land FILE                   Use a loose .lnd with generated starts
  --seed N                      Initial seed (default 2510)
  --detour                      Have the UCS mission 1 bot scout underground
  --auto                        Have a bot issue local network commands
  --turns N                     Stop after N more turns (no limit in a window, else the
                                default depends on mission)
  --from-tick N                 Replay from this confirmed tick (default recording start)
  --to-tick N                   Replay through this confirmed tick (default recording end)
                                Both are absolute multiples of 5 within the recording.
                                --trace prints ticks strictly after the start through the end.
  --screenshot TICK FILE.png    Capture a replay at any absolute tick, including between
                                turns (graphics feature). Verifies the full recording.
                                --trace and --save cover the full replay. Incompatible
                                with --window, --from-tick and --to-tick.
  --frames FIRST LAST           Verify the full replay before writing raw 1280x768
                                RGBA8 frames to stdout at 60 fps (graphics feature).
                                Includes both absolute ticks, even between turns,
                                with 3 frames per tick. --save writes the final state.
                                Cannot combine with --trace, --window, --screenshot,
                                --from-tick or --to-tick.
  --effects WDFILES OUTPUT.wav  Write sound effects for the --frames range to a new
                                WAV file using the installed WDFiles directory.
  --no-hud                      Hide the HUD in exports or skirmish replay windows (H).
                                Hide the HUD, selection, minimap, orders and unit bars.
                                Keep the replay perspective, fog and tactical art.
  --perspective N               View a skirmish replay from player N (0 to 15).
                                Requires --window, --screenshot or --frames.
  --camera X Y ZOOM             Start a replay centered on zero-based tile X Y.
                                Use zoom 0.4 to 5.0 with --window, --screenshot or --frames.
  --yaw DEG                     Set the initial camera rotation clockwise in whole degrees
                                from 0 to 359 in a game window, screenshot or frame export.
  --record FILE                 Write a new recording
  --save FILE                   Write a new checkpoint on exit
  --load FILE                   Resume a checkpoint using the same terrain
  --autosave FILE               Update a fresh network recovery file each turn
  --recover FILE                Reconnect at the latest shared turn on new sockets
  --window                      Open the tactical view (graphics feature)
  --sound WDFILES               Play sound effects from the installed WDFiles directory.
                                Use with skirmish or --window. Build with --features sound.
  --trace                       Print tick, world hash and order hash

Outside skirmish setup and --from-host the default map is a flat 32 x 16 grid.
TCP has no authentication or encryption.";

#[derive(Clone)]
pub(super) enum Mode {
    Demo,
    Play,
    Host(String),
    Join(String),
    Replay(String),
}

/// Use the actual session size, including for checkpoints and recovery.
pub(super) fn join_slot(slot: Option<u8>, host: u8, count: usize) -> Result<u8> {
    if usize::from(host) >= count {
        return Err("host slot outside this match".into());
    }
    match slot {
        Some(id) if id != host && usize::from(id) < count => Ok(id),
        None if count == 2 => Ok(u8::from(host == 0)),
        _ => {
            let guests = (0..count)
                .filter(|&id| id != usize::from(host))
                .map(|id| id.to_string())
                .collect::<Vec<_>>()
                .join(", ");
            Err(format!("join requires --slot N with a non-host player ID ({guests})").into())
        }
    }
}

fn team_ids(value: &str) -> Result<Vec<u8>> {
    let mut teams = Vec::new();
    for part in value.split(',') {
        let id = part
            .parse::<u8>()
            .ok()
            .filter(|&id| id < 16)
            .ok_or("--teams requires comma-separated IDs from 0 to 15")?;
        teams.push(id);
    }
    if !(2..=16).contains(&teams.len()) {
        return Err("--teams requires 2 to 16 player slots".into());
    }
    if teams.iter().all(|&id| id == teams[0]) {
        return Err("--teams requires at least two distinct teams".into());
    }
    Ok(teams)
}

fn bot_slots(value: &str) -> Result<Vec<u8>> {
    let mut slots = Vec::new();
    for part in value.split(',') {
        let id = part
            .parse::<u8>()
            .ok()
            .filter(|&id| id < 16 && part.bytes().all(|b| b.is_ascii_digit()))
            .ok_or("--bots requires comma-separated slot IDs from 0 to 15")?;
        if slots.contains(&id) {
            return Err(format!("--bots repeats slot {id}").into());
        }
        slots.push(id);
    }
    slots.sort_unstable();
    Ok(slots)
}

fn factory_slots(value: &str) -> Result<u16> {
    let mut mask = 0u16;
    for part in value.split(',') {
        let slot = part
            .parse::<u8>()
            .ok()
            .filter(|&slot| slot < 16 && part.len() == 1 + usize::from(slot >= 10))
            .ok_or("--factory-slots requires comma-separated slot IDs from 0 to 15")?;
        let bit = 1 << slot;
        if mask & bit != 0 {
            return Err(format!("--factory-slots repeats slot {slot}").into());
        }
        mask |= bit;
    }
    Ok(mask)
}

fn replay_tick(flag: &str, value: &str) -> Result<u64> {
    let step = moon2510::session::TICKS_PER_TURN as u64;
    let max = u64::from(u32::MAX) * step;
    let tick = value
        .parse::<u64>()
        .ok()
        .filter(|&n| n <= max && value.bytes().all(|b| b.is_ascii_digit()))
        .ok_or_else(|| format!("{flag} requires a tick from 0 to {max}"))?;
    if matches!(flag, "--from-tick" | "--to-tick") && !tick.is_multiple_of(step) {
        return Err(format!("{flag} requires a multiple of {step} from 0 to {max}").into());
    }
    Ok(tick)
}

#[derive(Clone)]
pub(super) enum Map {
    Flat,
    Arena,
    Loose(String),
    Mission(String, String),
    Campaign(String, String),
    Surface(PathBuf, Surface),
    Browse(PathBuf),
}

/// A game in a window goes on until it is decided or the player leaves.
pub(super) const NO_LIMIT: u32 = u32::MAX;

#[derive(Clone)]
pub(super) struct Options {
    pub(super) mode: Mode,
    pub(super) setup: bool,
    pub(super) settings: Source,
    pub(super) map: Map,
    pub(super) match_builtin: bool,
    pub(super) seed: Option<u64>,
    pub(super) turns: Option<u32>,
    pub(super) from_tick: Option<u64>,
    pub(super) to_tick: Option<u64>,
    pub(super) screenshot: Option<(u64, String)>,
    pub(super) frames: Option<(u64, u64)>,
    pub(super) effects: Option<(String, String)>,
    pub(super) no_hud: bool,
    pub(super) perspective: Option<u8>,
    pub(super) camera: Option<(u16, u16, f32)>,
    pub(super) yaw: Option<u16>,
    pub(super) players: Option<u8>,
    pub(super) teams: Option<Vec<u8>>,
    pub(super) bots: Vec<u8>,
    pub(super) slot: Option<u8>,
    pub(super) host_slot: Option<u8>,
    pub(super) placements: Option<String>,
    pub(super) after: Vec<PathBuf>,
    pub(super) journal: Option<PathBuf>,
    pub(super) save_journal: Option<PathBuf>,
    pub(super) history: crate::journal::Journal,
    pub(super) selected: Option<u32>,
    pub(super) ed4_carriers: u8,
    pub(super) ed4_cargo: Option<u32>,
    pub(super) ucs7_cargo: Option<u32>,
    pub(super) pad_cargo: Option<u32>,
    pub(super) pad_carriers: u8,
    pub(super) factory_design: Option<[String; 2]>,
    pub(super) factory_slots: u16,
    pub(super) credits: Option<u32>,
    pub(super) builders: bool,
    pub(super) auto: bool,
    pub(super) detour: bool,
    pub(super) fog: bool,
    pub(super) record: Option<String>,
    pub(super) save: Option<String>,
    pub(super) load: Option<String>,
    pub(super) autosave: Option<PathBuf>,
    pub(super) recover: Option<PathBuf>,
    pub(super) trace: bool,
    pub(super) window: bool,
    pub(super) sound: Option<String>,
}

/// Command-line runs stop at their default so that scripts end. A window
/// has a player in front of it and only stops at a limit they asked for.
pub(super) fn turn_limit(asked: Option<u32>, window: bool, default: u32) -> u32 {
    asked.unwrap_or(if window { NO_LIMIT } else { default })
}

#[cfg(feature = "graphics")]
impl Options {
    pub(super) fn campaign_picker(&self) -> bool {
        self.window
            && matches!(self.map, Map::Campaign(..))
            && matches!(self.mode, Mode::Play | Mode::Demo)
            && self.load.is_none()
            && self.selected.is_none()
    }
}

pub(super) fn parse(first: String, mut args: impl Iterator<Item = String>) -> Result<Options> {
    let mut param = || args.next().ok_or("missing address or path");
    let setup = first == "skirmish";
    let mode = match first.as_str() {
        "demo" => Mode::Demo,
        "play" | "skirmish" => Mode::Play,
        "host" | "join" => {
            let address = param()?;
            if address.is_empty() || address.starts_with("--") {
                return Err(format!("{first} requires IP:PORT before any flags").into());
            }
            if first == "host" {
                Mode::Host(address)
            } else {
                Mode::Join(address)
            }
        }
        "replay" => {
            let file = param()?;
            if file.is_empty() || file.starts_with("--") {
                return Err("replay requires FILE before any flags".into());
            }
            Mode::Replay(file)
        }
        _ => return Err(format!("unknown mode {first}\n{HELP}").into()),
    };
    let mut opts = Options {
        mode,
        setup,
        settings: Source::Manual,
        map: Map::Flat,
        match_builtin: false,
        seed: None,
        turns: None,
        from_tick: None,
        to_tick: None,
        screenshot: None,
        frames: None,
        effects: None,
        no_hud: false,
        perspective: None,
        camera: None,
        yaw: None,
        players: None,
        teams: None,
        bots: Vec::new(),
        slot: None,
        host_slot: None,
        placements: None,
        after: Vec::new(),
        journal: None,
        save_journal: None,
        history: Default::default(),
        selected: None,
        ed4_carriers: 0,
        ed4_cargo: None,
        ucs7_cargo: None,
        pad_cargo: None,
        pad_carriers: 0,
        factory_design: None,
        factory_slots: 0,
        credits: None,
        builders: false,
        auto: false,
        detour: false,
        fog: false,
        record: None,
        save: None,
        load: None,
        autosave: None,
        recover: None,
        trace: false,
        window: setup,
        sound: None,
    };
    while let Some(flag) = args.next() {
        let require_value = setup
            || matches!(opts.mode, Mode::Join(_) | Mode::Replay(_))
            || matches!(
                flag.as_str(),
                "--factory-design" | "--factory-slots" | "--browse" | "--placements" | "--sound"
            );
        let mut value = || {
            args.next()
                .filter(|v| !(require_value && (v.is_empty() || v.starts_with("--"))))
                .ok_or_else(|| format!("missing value for {flag}"))
        };
        match flag.as_str() {
            // Skirmish setup shares these options with direct launches.
            "--placements" if opts.placements.is_none() => opts.placements = Some(value()?),
            "--builders" if !opts.builders => opts.builders = true,
            "--factory-design" if opts.factory_design.is_none() => {
                opts.factory_design = Some([value()?, value()?]);
            }
            "--credits" if opts.credits.is_none() => {
                let credits = value()?.parse()?;
                if !moon2510::world::BUILDER_FUNDS.contains(&credits) {
                    return Err("--credits takes 5000, 10000, 20000, 30000, 50000 or 100000".into());
                }
                opts.credits = Some(credits);
            }
            "--factory-slots" if opts.factory_slots == 0 => {
                opts.factory_slots = factory_slots(&value()?)?;
            }
            "--arena" if matches!(opts.map, Map::Flat) => opts.map = Map::Arena,
            "--browse" if matches!(opts.map, Map::Flat) => opts.map = Map::Browse(value()?.into()),
            "--mission" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Mission(value()?, value()?)
            }
            "--land" if matches!(opts.map, Map::Flat) => opts.map = Map::Loose(value()?),
            "--players" => opts.players = Some(value()?.parse()?),
            "--teams" if opts.teams.is_none() => opts.teams = Some(team_ids(&value()?)?),
            "--bots" if opts.bots.is_empty() => opts.bots = bot_slots(&value()?)?,
            "--seed" => opts.seed = Some(value()?.parse()?),
            "--turns" => opts.turns = Some(value()?.parse()?),
            "--effects" => {
                if !matches!(opts.mode, Mode::Replay(_)) {
                    return Err("--effects only applies to replay --frames".into());
                }
                if opts.effects.is_some() {
                    return Err("duplicate --effects".into());
                }
                let wd = value()?;
                let output = value()?;
                if wd.trim().is_empty() || output.trim().is_empty() {
                    return Err("--effects requires a WDFiles directory and an output file".into());
                }
                opts.effects = Some((wd, output));
            }
            "--no-hud" => {
                if !matches!(opts.mode, Mode::Replay(_)) {
                    return Err("--no-hud only applies to replay".into());
                }
                if opts.no_hud {
                    return Err("duplicate --no-hud".into());
                }
                opts.no_hud = true;
            }
            "--camera" => {
                if !matches!(opts.mode, Mode::Replay(_)) {
                    return Err("--camera only applies to replay".into());
                }
                if opts.camera.is_some() {
                    return Err("duplicate --camera".into());
                }
                let tile = |s: &str| {
                    s.parse::<u16>()
                        .ok()
                        .filter(|_| s.bytes().all(|b| b.is_ascii_digit()))
                        .ok_or("--camera requires unsigned decimal tile coordinates")
                };
                let x = tile(&value()?)?;
                let y = tile(&value()?)?;
                let zoom = value()?
                    .parse::<f64>()
                    .ok()
                    .filter(|z| (0.4..=5.).contains(z))
                    .ok_or("--camera requires a zoom from 0.4 to 5.0")?;
                opts.camera = Some((x, y, zoom as f32));
            }
            "--yaw" => {
                if opts.yaw.is_some() {
                    return Err("duplicate --yaw".into());
                }
                let degrees = value()?;
                opts.yaw = Some(
                    degrees
                        .parse::<u16>()
                        .ok()
                        .filter(|&n| n < 360 && degrees.bytes().all(|b| b.is_ascii_digit()))
                        .ok_or("--yaw requires whole degrees from 0 to 359")?,
                );
            }
            "--perspective" => {
                if !matches!(opts.mode, Mode::Replay(_)) {
                    return Err("--perspective only applies to replay".into());
                }
                if opts.perspective.is_some() {
                    return Err("duplicate --perspective".into());
                }
                let id = value()?;
                opts.perspective = Some(
                    id.parse::<u8>()
                        .ok()
                        .filter(|&n| n < 16 && id.bytes().all(|b| b.is_ascii_digit()))
                        .ok_or("--perspective requires a player ID from 0 to 15")?,
                );
            }
            "--from-tick" | "--to-tick" | "--screenshot" | "--frames" => {
                if !matches!(opts.mode, Mode::Replay(_)) {
                    return Err(format!("{flag} only applies to replay").into());
                }
                if flag == "--frames" {
                    if opts.frames.is_some() {
                        return Err("duplicate --frames".into());
                    }
                    let first = replay_tick(&flag, &value()?)?;
                    let last = replay_tick(&flag, &value()?)?;
                    if first > last {
                        return Err("--frames FIRST must not exceed LAST".into());
                    }
                    opts.frames = Some((first, last));
                    continue;
                }
                if flag == "--screenshot" {
                    if opts.screenshot.is_some() {
                        return Err("duplicate --screenshot".into());
                    }
                    let tick = replay_tick(&flag, &value()?)?;
                    let file = value()?;
                    if file.trim().is_empty() {
                        return Err("--screenshot requires an output file".into());
                    }
                    opts.screenshot = Some((tick, file));
                    continue;
                }
                let bound = if flag == "--from-tick" {
                    &mut opts.from_tick
                } else {
                    &mut opts.to_tick
                };
                if bound.is_some() {
                    return Err(format!("duplicate {flag}").into());
                }
                *bound = Some(replay_tick(&flag, &value()?)?);
            }
            "--record" => opts.record = Some(value()?),
            "--save" => opts.save = Some(value()?),
            "--load" if opts.load.is_none() || !(setup || matches!(opts.mode, Mode::Join(_))) => {
                opts.load = Some(value()?)
            }
            "--autosave" => opts.autosave = Some(value()?.into()),
            "--recover" => opts.recover = Some(value()?.into()),
            "--trace" => opts.trace = true,
            "--window" => opts.window = true,
            "--sound" => {
                if opts.sound.is_some() {
                    return Err("duplicate --sound".into());
                }
                let dir = value()?;
                if dir.trim().is_empty() {
                    return Err("--sound requires a WDFiles directory".into());
                }
                opts.sound = Some(dir);
            }
            "--fog" => opts.fog = true,
            _ if opts.setup => return Err(format!("skirmish setup does not accept {flag}").into()),
            "--from-host"
                if opts.settings == Source::Manual && matches!(opts.mode, Mode::Join(_)) =>
            {
                opts.settings = Source::Query
            }
            "--host-slot" => opts.host_slot = Some(value()?.parse()?),
            "--journal" if opts.journal.is_none() => opts.journal = Some(value()?.into()),
            "--save-journal" if opts.save_journal.is_none() => {
                opts.save_journal = Some(value()?.into())
            }
            "--after" => opts.after.push(value()?.into()),
            "--lc" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Lc)
            }
            "--lc4" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Lc4)
            }
            "--lc5" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Lc5)
            }
            "--lc6" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Lc6)
            }
            "--lc7" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Lc7)
            }
            "--lc10" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Lc10)
            }
            "--lc8" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Lc8)
            }
            "--lc9" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Lc9)
            }
            "--lc3" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Lc3)
            }
            "--lc2" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Lc2)
            }
            "--ed5" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Ed5)
            }
            "--ed10" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Ed10)
            }
            "--tutorial-ed2" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Salvage)
            }
            "--tutorial-ed1" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Passage)
            }
            "--ed9" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Ed9)
            }
            "--ed8" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Ed8)
            }
            "--ed6" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Ed6)
            }
            "--ed7" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Ed7)
            }
            "--ed4" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Ed4)
            }
            "--ed3" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Ed3)
            }
            "--ed2" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Ed2)
            }
            "--ed1" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Ed1)
            }
            "--ucs6" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Ucs6)
            }
            "--ucs10" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Ucs10)
            }
            "--tutorial-ucs" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::TutorialUcs)
            }
            "--tutorial-ed3" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::TutorialEd3)
            }
            "--ucs9" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Ucs9)
            }
            "--ucs8" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Ucs8)
            }
            "--ucs7" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Ucs7)
            }
            "--ucs5" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Ucs5)
            }
            "--ucs4" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Ucs4)
            }
            "--ucs3" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Ucs3)
            }
            "--ucs2" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Ucs2)
            }
            "--ucs" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Ucs1)
            }
            "--tutorial-lc" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::TutorialLc)
            }
            "--tutorial" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Surface(value()?.into(), Surface::Tutorial)
            }
            "--select" if opts.selected.is_none() => opts.selected = Some(value()?.parse()?),
            "--campaign" if matches!(opts.map, Map::Flat) => {
                opts.map = Map::Campaign(value()?, value()?)
            }
            "--pad-carriers" if opts.pad_carriers == 0 => {
                opts.pad_carriers = value()?.parse()?;
                if !(1..=2).contains(&opts.pad_carriers) {
                    return Err("--pad-carriers must be 1 or 2".into());
                }
            }
            "--ed4-carriers" if opts.ed4_carriers == 0 => {
                opts.ed4_carriers = value()?.parse()?;
                if !(1..=2).contains(&opts.ed4_carriers) {
                    return Err("--ed4-carriers must be 1 or 2".into());
                }
            }
            flag @ ("--ed4-cargo" | "--ucs7-cargo" | "--pad-cargo")
                if opts.ed4_cargo.is_none()
                    && opts.ucs7_cargo.is_none()
                    && opts.pad_cargo.is_none() =>
            {
                let amount = value()?.parse::<u32>()?;
                if !(1..=moon2510::world::CARGO_CAPACITY_CREDITS).contains(&amount) {
                    return Err(format!("{flag} must be between 1 and 5000").into());
                }
                if flag == "--pad-cargo" {
                    opts.pad_cargo = Some(amount);
                } else if flag == "--ucs7-cargo" {
                    opts.ucs7_cargo = Some(amount);
                } else {
                    opts.ed4_cargo = Some(amount);
                }
            }
            "--slot" if opts.slot.is_none() || matches!(opts.mode, Mode::Join(_)) => {
                opts.slot = Some(value()?.parse()?)
            }
            "--auto" => opts.auto = true,
            "--detour" => opts.detour = true,
            _ => return Err(format!("unknown or conflicting option {flag}").into()),
        }
    }
    if let (Some(start), Some(end)) = (opts.from_tick, opts.to_tick)
        && start > end
    {
        return Err("--from-tick must not exceed --to-tick".into());
    }
    let exporting = opts.screenshot.is_some() || opts.frames.is_some();
    if opts.sound.is_some() && (!opts.window || exporting) {
        return Err(
            "--sound requires skirmish or --window without --screenshot or --frames".into(),
        );
    }
    if opts.no_hud && opts.window == exporting {
        return Err("--no-hud requires a replay window or an offscreen export".into());
    }
    if opts.effects.is_some() && opts.frames.is_none() {
        return Err("--effects requires replay --frames FIRST LAST".into());
    }
    if opts.frames.is_some()
        && (opts.trace
            || opts.window
            || opts.screenshot.is_some()
            || opts.from_tick.is_some()
            || opts.to_tick.is_some())
    {
        return Err("--frames cannot be used with --trace, --window, --screenshot, --from-tick or --to-tick".into());
    }
    if !opts.window && !exporting {
        if opts.yaw.is_some() {
            return Err("--yaw requires --window, --screenshot or --frames".into());
        }
        if opts.camera.is_some() {
            return Err("--camera requires --window, --screenshot or --frames".into());
        }
        if opts.perspective.is_some() {
            return Err("--perspective requires --window, --screenshot or --frames".into());
        }
    }
    if opts.screenshot.is_some()
        && (opts.window || opts.from_tick.is_some() || opts.to_tick.is_some())
    {
        return Err("--screenshot cannot be used with --window, --from-tick or --to-tick".into());
    }
    for (flag, output) in [
        (
            "--screenshot",
            opts.screenshot.as_ref().map(|(_, file)| file),
        ),
        ("--effects", opts.effects.as_ref().map(|(_, file)| file)),
    ] {
        let Some(output) = output else { continue };
        // Compare relative names consistently, including a leading "./".
        let path = |file: &str| {
            let mut p = PathBuf::from(".").join(file);
            if cfg!(any(windows, target_os = "macos")) {
                p.as_mut_os_string().make_ascii_lowercase();
            }
            p
        };
        if opts
            .save
            .as_ref()
            .is_some_and(|save| path(save) == path(output))
        {
            return Err(format!("{flag} and --save require different output files").into());
        }
    }
    let from_host = opts.settings == Source::Query;
    if from_host {
        if opts.recover.is_some() {
            return Err("--from-host cannot be combined with --recover".into());
        }
        if !matches!(
            opts.map,
            Map::Flat | Map::Loose(_) | Map::Mission(..) | Map::Browse(_)
        ) {
            return Err(
                "--from-host requires a skirmish with no map flag, --land, --mission or --browse"
                    .into(),
            );
        }
        if opts.builders && !matches!(opts.map, Map::Mission(..) | Map::Browse(_)) {
            return Err("use --builders with --from-host only for --mission WDFILES NAME or --browse WDFILES".into());
        }
        if opts.teams.is_some()
            || opts.host_slot.is_some()
            || opts.players.is_some()
            || opts.seed.is_some()
            || opts.turns.is_some()
            || opts.fog
            || opts.factory_design.is_some()
            || opts.factory_slots != 0
            || opts.credits.is_some()
            || !opts.bots.is_empty()
            || opts.detour
        {
            return Err("--from-host takes the roster, seed, turn limit, fog and factory design from the host".into());
        }
        if opts.slot.is_some_and(|slot| slot >= 16) {
            return Err("--slot must be between 0 and 15".into());
        }
    }
    if opts.setup {
        if opts.builders && !matches!(opts.map, Map::Flat | Map::Mission(..) | Map::Browse(_)) {
            return Err("use skirmish --builders alone, with --mission or with --browse".into());
        }
        if !opts.builders && matches!(opts.map, Map::Flat) {
            // A guest can have saved the Flat grid selected by a headless host.
            // Only an omitted map may be resolved from the checkpoint header.
            opts.match_builtin = opts.load.is_some() || opts.recover.is_some();
            opts.map = Map::Arena;
        }
    }
    let fresh =
        opts.load.is_none() && opts.recover.is_none() && !matches!(opts.mode, Mode::Replay(_));
    // Saved matches and host previews use the directory to locate a map.
    // Only a fresh local match opens an interactive map picker.
    let picker = fresh && !from_host && matches!(opts.map, Map::Browse(_));
    let restricted_roster =
        matches!(opts.map, Map::Campaign(..) | Map::Surface(..)) || !opts.setup && picker;
    if !opts.bots.is_empty()
        && (restricted_roster || !opts.setup && !matches!(opts.mode, Mode::Host(_)))
    {
        return Err("--bots requires host or skirmish setup with a skirmish map".into());
    }
    if let Some(teams) = &opts.teams {
        if restricted_roster
            || matches!(opts.mode, Mode::Replay(_))
            || opts.load.is_some()
            || opts.recover.is_some()
        {
            return Err("--teams only applies to new skirmishes".into());
        }
        let count = teams.len() as u8;
        if opts.players.is_some_and(|n| n != count) {
            return Err("--teams must specify one team ID per player in --players".into());
        }
        opts.players = Some(count);
    }
    if opts.detour
        && (matches!(opts.mode, Mode::Replay(_)) || !(opts.auto || matches!(opts.mode, Mode::Demo)))
    {
        return Err("--detour requires demo or --auto".into());
    }
    if (opts.autosave.is_some() || opts.recover.is_some())
        && !opts.setup
        && !matches!(opts.mode, Mode::Host(_) | Mode::Join(_))
    {
        return Err("--autosave and --recover require host, join or skirmish setup".into());
    }
    if opts.recover.is_some()
        && (opts.load.is_some()
            || opts.players.is_some()
            || opts.placements.is_some()
            || opts.seed.is_some()
            || opts.fog)
    {
        return Err("--recover already specifies the match, players, seed and visibility".into());
    }
    if (opts.ucs7_cargo.is_some() || opts.pad_cargo.is_some()) && opts.ed4_carriers != 0
        || (opts.ucs7_cargo.is_some() || opts.ed4_cargo.is_some() || opts.ed4_carriers != 0)
            && opts.pad_carriers != 0
    {
        return Err("choose one transport route for this mission".into());
    }
    let fresh_campaign = fresh && !opts.builders && matches!(opts.map, Map::Campaign(..));
    let fresh_builders = fresh
        && opts.builders
        && (matches!(opts.map, Map::Mission(..))
            || opts.setup && matches!(opts.map, Map::Browse(_)));
    if opts.factory_slots != 0 {
        if !fresh_builders || opts.factory_design.is_none() {
            return Err(
                "--factory-slots requires --factory-design in a new installed builder skirmish"
                    .into(),
            );
        }
        let players = opts.players.unwrap_or(2);
        if players < 16 && opts.factory_slots >> players != 0 {
            return Err("--factory-slots includes a slot outside the player roster".into());
        }
    }
    if opts.credits.is_some() && !fresh_builders {
        return Err(
            "--credits requires a new --builders match with --mission or skirmish --browse".into(),
        );
    }
    if opts.factory_design.is_some() && !fresh_campaign && !fresh_builders {
        return Err("--factory-design requires a fresh campaign mission or a new --builders match with --mission or skirmish --browse".into());
    }
    if (opts.pad_cargo.is_some()
        || opts.pad_carriers != 0
        || opts.ucs7_cargo.is_some()
        || opts.ed4_cargo.is_some()
        || opts.ed4_carriers != 0)
        && !fresh_campaign
    {
        return Err("Cargo options require a fresh campaign mission".into());
    }
    if (opts.journal.is_some() || opts.save_journal.is_some())
        && !matches!(opts.map, Map::Campaign(..))
    {
        return Err("journals require --campaign WDFILES SCRIPT".into());
    }
    if opts.save_journal.is_some() && opts.builders {
        return Err("a skirmish cannot produce a campaign victory".into());
    }
    if opts.journal.is_some() && !opts.after.is_empty() {
        return Err("choose --journal or --after".into());
    }
    if !opts.after.is_empty() && !matches!(opts.map, Map::Campaign(..)) {
        return Err("--after requires --campaign".into());
    }
    if opts.selected.is_some() && !matches!(opts.map, Map::Campaign(..)) {
        return Err("--select needs --campaign WDFILES SCRIPT".into());
    }
    if opts.placements.is_some()
        && (!fresh
            || opts.builders
            || !(matches!(opts.map, Map::Mission(..))
                || (opts.setup || from_host) && matches!(opts.map, Map::Browse(_))))
    {
        return Err("--placements requires a new --mission or a skirmish or --from-host map search without --builders".into());
    }
    if picker && (!opts.window || !matches!(opts.mode, Mode::Play | Mode::Demo)) {
        return Err(
            "for new matches use --browse WDFILES with skirmish, join --from-host or play/demo --window".into(),
        );
    }
    if !opts.builders
        && restricted_roster
        && opts.players.is_some_and(|n| match opts.map {
            Map::Surface(_, surface) => n != surface.players(),
            Map::Campaign(..) => !(2..=4).contains(&n),
            _ => n != 2,
        })
    {
        return Err(
            "UCS10 requires four players, UCS5-9, ED5-9 and TutorialED2 require three, other scripted missions have two"
                .into(),
        );
    }
    if opts.players.is_some_and(|n| !(2..=16).contains(&n)) {
        return Err("expected 2 to 16 players".into());
    }
    if opts.builders
        && !matches!(opts.map, Map::Mission(..) | Map::Browse(_))
        && opts.players.is_some_and(|n| n > 4)
    {
        return Err("Basin and campaign builder matches allow 2 to 4 players. For larger matches use --builders with --mission or skirmish --browse".into());
    }
    if opts.sound.is_some() && !cfg!(feature = "sound") {
        return Err("--sound needs a build with --features sound (includes graphics)".into());
    }
    if opts.window && !cfg!(feature = "graphics") {
        let option = if opts.setup { "skirmish" } else { "--window" };
        return Err(format!("{option} needs a build with --features graphics").into());
    }
    if let Some(slot) = opts.slot
        && !matches!(opts.mode, Mode::Join(_))
    {
        if !matches!(opts.mode, Mode::Play)
            || opts.load.is_none()
            || matches!(opts.map, Map::Campaign(..) | Map::Surface(..))
        {
            return Err("--slot requires join or play --load with a skirmish save".into());
        }
        if slot >= 16 {
            return Err("--slot must be between 0 and 15".into());
        }
    }
    if opts.builders
        && !opts.setup
        && !from_host
        && (picker
            || !matches!(
                opts.map,
                Map::Flat | Map::Mission(..) | Map::Campaign(..) | Map::Browse(_)
            )
            || opts.placements.is_some())
    {
        return Err("use --builders alone, with --mission or with --campaign".into());
    }
    if opts.players.is_some() && (opts.load.is_some() || matches!(opts.mode, Mode::Replay(_))) {
        return Err("a replay or checkpoint specifies the player count".into());
    }
    if (opts.auto || opts.host_slot.is_some())
        && !matches!(opts.mode, Mode::Host(_) | Mode::Join(_))
    {
        return Err("--auto and --host-slot are for host and join".into());
    }
    if matches!(opts.mode, Mode::Replay(_))
        && (opts.record.is_some()
            || opts.load.is_some()
            || opts.turns.is_some()
            || opts.seed.is_some())
    {
        return Err("replay takes its starting state and turn count from the recording".into());
    }
    if opts.load.is_some() && opts.seed.is_some() {
        return Err("a checkpoint already contains the random state".into());
    }
    if opts.fog && (opts.load.is_some() || matches!(opts.mode, Mode::Replay(_))) {
        return Err("the checkpoint or replay already defines fog of war".into());
    }
    if opts.screenshot.is_some() && !cfg!(feature = "graphics") {
        return Err("--screenshot needs a build with --features graphics".into());
    }
    if opts.frames.is_some() && !cfg!(feature = "graphics") {
        return Err("--frames needs a build with --features graphics".into());
    }
    Ok(opts)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn sound_uses_a_local_directory_for_interactive_windows() {
        assert!(
            parse("play".into(), std::iter::empty())
                .unwrap()
                .sound
                .is_none()
        );
        for launch in [
            "skirmish",
            "skirmish --browse maps",
            "demo --window",
            "play --window --browse maps",
            "host addr --window",
            "join addr --window --from-host",
            "replay rec --window --from-tick 5",
        ] {
            let mut args = launch.split_whitespace().chain(["--sound", "World Data"]);
            let result = parse(args.next().unwrap().into(), args.map(str::to_owned));
            if cfg!(feature = "sound") {
                let opts = result.unwrap();
                assert!(opts.window);
                assert_eq!(opts.sound.as_deref(), Some("World Data"));
                assert!(opts.effects.is_none());
            } else {
                let error = result.err().unwrap().to_string();
                assert!(error.contains("--features sound"), "{launch} {error}");
            }
        }
    }

    #[test]
    fn sound_rejects_headless_exports_and_invalid_paths_before_feature_checks() {
        for launch in [
            "demo --sound data",
            "play --sound data",
            "host addr --sound data",
            "join addr --sound data",
            "replay rec --sound data",
            "replay rec --screenshot 5 out.png --sound data",
            "replay rec --sound data --frames 0 5 --effects data out.wav",
            "replay rec --window --sound data --frames 0 5",
            "replay rec --screenshot 5 out.png --sound data --window",
            "skirmish --sound",
            "demo --sound --window",
            "play --window --sound data --sound other",
        ] {
            let mut args = launch.split_whitespace().map(str::to_owned);
            let error = parse(args.next().unwrap(), args).err().unwrap().to_string();
            assert!(
                error.contains("--sound") && !error.contains("--features"),
                "{launch} {error}"
            );
        }
        for dir in ["", "   "] {
            let args = ["--window", "--sound", dir].into_iter().map(str::to_owned);
            let error = parse("play".into(), args).err().unwrap().to_string();
            assert!(error.contains("--sound") && !error.contains("--features"));
        }
    }

    #[test]
    fn replay_frame_effects_keep_separate_archive_and_output_paths() {
        let replay =
            |args: &[&str]| parse("replay".into(), args.iter().copied().map(str::to_owned));
        assert_eq!(replay(&["match.rec"]).unwrap().effects, None);
        for args in [
            [
                "match.rec",
                "--effects",
                "World Data",
                "match audio.wav",
                "--frames",
                "2",
                "9",
                "--no-hud",
            ],
            [
                "match.rec",
                "--frames",
                "2",
                "9",
                "--no-hud",
                "--effects",
                "World Data",
                "match audio.wav",
            ],
        ] {
            let result = replay(&args);
            if cfg!(feature = "graphics") {
                let opts = result.unwrap();
                assert_eq!(opts.frames, Some((2, 9)));
                assert!(opts.no_hud);
                assert_eq!(
                    opts.effects,
                    Some(("World Data".into(), "match audio.wav".into()))
                );
            } else {
                assert!(
                    result
                        .err()
                        .unwrap()
                        .to_string()
                        .contains("--features graphics")
                );
            }
        }
        for (wd, output) in [
            ("", "clip.wav"),
            ("   ", "clip.wav"),
            ("data", ""),
            ("data", "   "),
        ] {
            assert!(
                replay(&["rec", "--frames", "1", "2", "--effects", wd, output])
                    .err()
                    .unwrap()
                    .to_string()
                    .contains("--effects")
            );
        }
    }

    #[test]
    fn effects_require_one_complete_flag_and_replay_frames() {
        for args in [
            "replay rec --effects data out.wav",
            "replay rec --window --effects data out.wav",
            "replay rec --screenshot 5 out.png --effects data out.wav",
            "replay rec --frames 0 5 --effects",
            "replay rec --frames 0 5 --effects data",
            "replay rec --effects --frames 0 5",
            "replay rec --effects data --frames 0 5",
            "replay rec --frames 0 5 --effects wd out.wav --effects wd new.wav",
            "replay rec --frames 0 5 --effects wd out.wav --save ./out.wav",
            "play --effects wd out.wav",
            "demo --effects wd out.wav",
            "skirmish --effects wd out.wav",
            "host addr --effects wd out.wav",
            "join addr --effects wd out.wav",
        ] {
            let mut words = args.split_whitespace().map(str::to_owned);
            let error = parse(words.next().unwrap(), words)
                .err()
                .unwrap()
                .to_string();
            assert!(error.contains("--effects"), "{args} {error}");
        }
    }

    #[test]
    fn replay_views_can_hide_the_hud_and_keep_the_camera_and_perspective() {
        let replay =
            |args: &str| parse("replay".into(), args.split_whitespace().map(str::to_owned));
        assert!(!replay("rec").unwrap().no_hud);
        for export in ["--window", "--screenshot 7 frame.png", "--frames 3 8"] {
            let result = replay(&format!(
                "rec --no-hud {export} --perspective 1 --camera 8 4 2.5"
            ));
            if cfg!(feature = "graphics") {
                let opts = result.unwrap();
                assert!(opts.no_hud);
                assert_eq!(opts.camera, Some((8, 4, 2.5)));
                assert_eq!(opts.perspective, Some(1));
                assert!(!replay(&format!("rec {export}")).unwrap().no_hud);
            } else {
                assert!(
                    result
                        .err()
                        .unwrap()
                        .to_string()
                        .contains("--features graphics")
                );
            }
        }
    }

    #[test]
    fn no_hud_requires_a_single_flag_and_one_replay_output() {
        for args in [
            "replay rec --no-hud",
            "replay rec --screenshot 2 image.png --no-hud --window",
            "replay rec --window --no-hud --frames 1 2",
            "replay rec --no-hud --frames 1 2 --no-hud",
            "play --no-hud",
            "demo --no-hud",
            "skirmish --no-hud",
            "host addr --no-hud",
            "join addr --no-hud",
        ] {
            let mut words = args.split_whitespace().map(str::to_owned);
            let error = parse(words.next().unwrap(), words)
                .err()
                .unwrap()
                .to_string();
            assert!(error.contains("--no-hud"), "{args} {error}");
        }
    }

    #[test]
    fn replay_frames_are_inclusive_and_keep_graphical_options_and_final_save() {
        let replay =
            |args: &str| parse("replay".into(), args.split_whitespace().map(str::to_owned));
        assert_eq!(replay("rec").unwrap().frames, None);
        for (first, last) in [(0, 0), (3, 3), (1, 14), (0, 21_474_836_475)] {
            let result = replay(&format!(
                "rec --perspective 2 --frames {first} {last} --camera 8 4 2.5 --save final.save"
            ));
            if cfg!(feature = "graphics") {
                let opts = result.unwrap();
                assert_eq!(opts.frames, Some((first, last)));
                assert_eq!(opts.perspective, Some(2));
                assert_eq!(opts.camera, Some((8, 4, 2.5)));
                assert_eq!(opts.save.as_deref(), Some("final.save"));
                assert_eq!((opts.from_tick, opts.to_tick), (None, None));
                assert!(!opts.window && !opts.trace && opts.screenshot.is_none());
            } else {
                let error = result.err().unwrap().to_string();
                assert!(error.contains("--frames") && error.contains("--features graphics"));
            }
        }
    }

    #[test]
    fn frames_rejects_invalid_ticks_and_conflicting_output_before_graphics_check() {
        let reject = |args: &str| {
            let mut words = args.split_whitespace().map(str::to_owned);
            let error = parse(words.next().unwrap(), words)
                .err()
                .unwrap()
                .to_string();
            assert!(
                error.contains("--frames") && !error.contains("--features graphics"),
                "{args} {error}"
            );
        };
        for tick in [
            "-1",
            "+1",
            "1.0",
            "１２",
            "21474836476",
            "18446744073709551616",
        ] {
            reject(&format!("replay rec --frames {tick} 21474836475"));
            reject(&format!("replay rec --frames 0 {tick}"));
        }
        for args in [
            "replay rec --frames",
            "replay rec --frames 4",
            "replay rec --frames 1 --save final.save",
            "replay rec --frames 7 6",
            "replay rec --frames 0 1 --frames 0 1",
            "replay rec --frames 0 1 --trace",
            "replay rec --window --frames 0 1",
            "replay rec --frames 0 1 --screenshot 1 image.png",
            "replay rec --from-tick 0 --frames 0 1",
            "replay rec --frames 0 1 --to-tick 5",
            "play --frames 0 1",
            "demo --frames 0 1",
            "skirmish --frames 0 1",
            "host addr --frames 0 1",
            "join addr --frames 0 1",
        ] {
            reject(args);
        }
    }

    #[test]
    fn yaw_is_optional_for_live_windows_and_replay_views() {
        assert_eq!(parse("play".into(), std::iter::empty()).unwrap().yaw, None);
        for (launch, degrees) in [
            ("skirmish --yaw 0", 0),
            ("play --yaw 045 --window", 45),
            ("demo --window --yaw 270", 270),
            ("host addr --window --yaw 180", 180),
            ("join addr --window --from-host --yaw 90", 90),
            ("replay rec --window --yaw 1", 1),
            ("replay rec --yaw 359 --screenshot 7 view.png", 359),
            ("replay rec --camera 1 2 3 --frames 0 5 --yaw 120", 120),
        ] {
            let mut args = launch.split_whitespace().map(str::to_owned);
            let result = parse(args.next().unwrap(), args);
            if cfg!(feature = "graphics") {
                assert_eq!(result.unwrap().yaw, Some(degrees), "{launch}");
            } else {
                let error = result.err().unwrap().to_string();
                assert!(error.contains("--features graphics"), "{launch} {error}");
            }
        }
    }

    #[test]
    #[cfg(feature = "graphics")]
    fn yaw_reaches_the_window_without_changing_the_saved_match() {
        let prepare = |args: &str| {
            let options = parse("play".into(), args.split_whitespace().map(str::to_owned)).unwrap();
            crate::prepare(options).unwrap()
        };
        let default = prepare("--window --fog");
        let rotated = prepare("--window --fog --yaw 235");
        assert_eq!(default.yaw, None);
        assert_eq!(rotated.yaw, Some(235));
        assert_eq!(default.state.game.save(), rotated.state.game.save());
    }

    #[test]
    fn yaw_rejects_invalid_degrees_duplicates_and_headless_runs() {
        let reject = |mode: &str, args: &[&str]| {
            let error = parse(mode.into(), args.iter().copied().map(str::to_owned))
                .err()
                .unwrap()
                .to_string();
            assert!(error.contains("--yaw"), "{mode} {args:?} {error}");
        };
        for angle in ["", " ", "-1", "+1", "1.0", "1e2", "９０", "360", "65536"] {
            reject("play", &["--window", "--yaw", angle]);
        }
        reject("demo", &["--window", "--yaw"]);
        reject("play", &["--yaw", "0", "--window", "--yaw", "10"]);
        reject("play", &["--yaw", "90"]);
        reject("replay", &["rec", "--yaw", "90", "--trace"]);
    }

    #[test]
    fn replay_camera_accepts_zoom_limits_and_graphical_outputs() {
        let replay =
            |args: &str| parse("replay".into(), args.split_whitespace().map(str::to_owned));
        assert_eq!(replay("rec").unwrap().camera, None);
        for (args, camera) in [
            ("rec --camera 0 001 0.4 --window --from-tick 5", (0, 1, 0.4)),
            ("rec --window --camera 65535 0 5.0", (65535, 0, 5.)),
            (
                "rec --perspective 2 --screenshot 7 frame.png --camera 8 12 1.25",
                (8, 12, 1.25),
            ),
        ] {
            let result = replay(args);
            if cfg!(feature = "graphics") {
                assert_eq!(result.unwrap().camera, Some(camera));
            } else {
                assert!(
                    result
                        .err()
                        .unwrap()
                        .to_string()
                        .contains("--features graphics")
                );
            }
        }
    }

    #[test]
    fn camera_rejects_bad_coordinates_zoom_and_non_graphical_replays() {
        let reject = |mode: &str, args: &[&str]| {
            let error = parse(mode.into(), args.iter().copied().map(str::to_owned))
                .err()
                .unwrap()
                .to_string();
            assert!(error.contains("--camera"), "{mode} {args:?} {error}");
        };
        for coordinate in ["", " ", "-1", "+1", "1.5", "65536", "１２"] {
            reject(
                "replay",
                &["rec", "--window", "--camera", coordinate, "1", "1"],
            );
            reject(
                "replay",
                &["rec", "--window", "--camera", "1", coordinate, "1"],
            );
        }
        for zoom in [
            "",
            " ",
            "x",
            "0",
            "-1",
            "0.399999999",
            "5.00000001",
            "NaN",
            "inf",
            "-inf",
            "1e999",
        ] {
            reject("replay", &["rec", "--window", "--camera", "1", "1", zoom]);
        }
        for args in [
            "replay rec --window --camera",
            "replay rec --window --camera 1",
            "replay rec --camera 1 2 --window",
            "replay rec --window --camera 1 2 1 --camera 1 2 1",
            "replay rec --camera 1 2 1 --trace",
            "play --window --camera 1 2 1",
            "demo --window --camera 1 2 1",
            "skirmish --camera 1 2 1",
            "host addr --window --camera 1 2 1",
            "join addr --window --camera 1 2 1",
        ] {
            let mut words = args.split_whitespace();
            reject(words.next().unwrap(), &words.collect::<Vec<_>>());
        }
    }

    #[test]
    fn replay_perspective_accepts_any_player_id_with_graphical_output() {
        let replay =
            |args: &str| parse("replay".into(), args.split_whitespace().map(str::to_owned));
        assert_eq!(replay("rec").unwrap().perspective, None);
        for (args, id) in [
            ("rec --perspective 0 --window --from-tick 10", 0),
            ("rec --window --perspective 03", 3),
            ("rec --screenshot 7 view.png --perspective 15 --trace", 15),
        ] {
            let result = replay(args);
            if cfg!(feature = "graphics") {
                let opts = result.unwrap();
                assert_eq!(opts.perspective, Some(id));
                assert_eq!(opts.slot, None);
            } else {
                assert!(
                    result
                        .err()
                        .unwrap()
                        .to_string()
                        .contains("--features graphics")
                );
            }
        }
    }

    #[test]
    fn perspective_rejects_bad_ids_and_is_separate_from_network_slots() {
        for id in ["", " ", "-1", "+1", "16", "256", "1.0", "1,2", "２"] {
            let args = ["rec", "--window", "--perspective", id];
            let error = parse("replay".into(), args.into_iter().map(str::to_owned))
                .err()
                .unwrap()
                .to_string();
            assert!(error.contains("--perspective"), "{id:?} {error}");
        }
        for args in [
            "replay rec --perspective 1 --trace",
            "replay rec --window --perspective",
            "replay rec --perspective --window",
            "replay rec --perspective 0 --window --perspective 0",
            "replay rec --screenshot 2 frame.png --perspective 1 --slot 1",
            "play --window --perspective 0",
            "demo --window --perspective 1",
            "skirmish --perspective 1",
            "host addr --window --perspective 1",
            "join addr --window --perspective 1",
        ] {
            let mut words = args.split_whitespace().map(str::to_owned);
            let error = parse(words.next().unwrap(), words)
                .err()
                .unwrap()
                .to_string();
            assert!(!error.contains("--features graphics"), "{args} {error}");
        }
        let join = parse(
            "join".into(),
            ["addr", "--slot", "1"].into_iter().map(str::to_owned),
        )
        .unwrap();
        assert_eq!((join.slot, join.perspective), (Some(1), None));
    }

    #[test]
    fn replay_screenshot_accepts_exact_ticks_and_keeps_full_replay_outputs() {
        assert!(
            parse("replay".into(), ["rec".into()].into_iter())
                .unwrap()
                .screenshot
                .is_none()
        );
        for (value, expected) in [
            ("0", 0),
            ("0003", 3),
            ("5", 5),
            ("21474836475", 21_474_836_475),
        ] {
            let args = [
                "rec",
                "--trace",
                "--screenshot",
                value,
                "my frame.png",
                "--browse",
                "data",
                "--save",
                "final.save",
            ];
            let result = parse("replay".into(), args.into_iter().map(str::to_owned));
            if cfg!(feature = "graphics") {
                let opts = result.unwrap();
                assert_eq!(opts.screenshot, Some((expected, "my frame.png".into())));
                assert_eq!((opts.from_tick, opts.to_tick), (None, None));
                assert!(opts.trace && !opts.window && matches!(opts.map, Map::Browse(_)));
                assert_eq!(opts.save.as_deref(), Some("final.save"));
            } else {
                let error = result.err().unwrap().to_string();
                assert!(error.contains("--screenshot") && error.contains("--features graphics"));
            }
        }
    }

    #[test]
    fn screenshot_rejects_invalid_arguments_before_checking_graphics() {
        let reject = |mode: &str, args: &[&str]| {
            let result = parse(mode.into(), args.iter().copied().map(str::to_owned));
            let error = result.err().unwrap().to_string();
            assert!(
                !error.contains("--features graphics"),
                "{mode} {args:?} {error}"
            );
        };
        for tick in [
            "",
            "-1",
            "+1",
            "1.5",
            " 1",
            "1 ",
            "３",
            "21474836476",
            "18446744073709551616",
        ] {
            reject("replay", &["rec", "--screenshot", tick, "frame.png"]);
        }
        for file in ["", "  ", "--trace", "--window"] {
            reject("replay", &["rec", "--screenshot", "3", file]);
        }
        for args in [
            "replay rec --screenshot",
            "replay rec --screenshot 7",
            "replay rec --screenshot 3 a.png --screenshot 4 b.png",
            "replay rec --window --screenshot 0 a.png",
            "replay rec --screenshot 7 a.png --from-tick 0",
            "replay rec --to-tick 10 --screenshot 7 a.png",
            "replay rec --save a.png --screenshot 0 a.png",
            "replay rec --screenshot 7 ./a.png --save a.png",
            "play --screenshot 7 a.png",
            "demo --screenshot 7 a.png",
            "skirmish --screenshot 7 a.png",
            "host addr --screenshot 7 a.png",
            "join addr --screenshot 7 a.png",
        ] {
            let mut words = args.split_whitespace();
            reject(words.next().unwrap(), &words.collect::<Vec<_>>());
        }
    }

    #[test]
    fn replay_tick_bounds_are_absolute_optional_and_can_coincide() {
        let replay =
            |args: &str| parse("replay".into(), args.split_whitespace().map(str::to_owned));
        let plain = replay("rec").unwrap();
        assert_eq!((plain.from_tick, plain.to_tick), (None, None));
        let start = replay("rec --from-tick 0").unwrap();
        assert_eq!((start.from_tick, start.to_tick), (Some(0), None));
        let end = replay("rec --to-tick 21474836475").unwrap();
        assert_eq!((end.from_tick, end.to_tick), (None, Some(21_474_836_475)));
        let range = replay("rec --to-tick 50 --trace --from-tick 15 --browse data").unwrap();
        assert_eq!((range.from_tick, range.to_tick), (Some(15), Some(50)));
        assert!(range.trace && matches!(range.map, Map::Browse(_)));
        let snapshot = replay("rec --from-tick 25 --to-tick 25 --save state").unwrap();
        assert_eq!((snapshot.from_tick, snapshot.to_tick), (Some(25), Some(25)));
        assert_eq!(snapshot.save.as_deref(), Some("state"));
        let window = replay("rec --window --from-tick 10 --to-tick 20");
        if cfg!(feature = "graphics") {
            assert!(window.unwrap().window);
        } else {
            assert!(
                window
                    .err()
                    .unwrap()
                    .to_string()
                    .contains("--features graphics")
            );
        }
    }

    #[test]
    fn replay_tick_bounds_reject_malformed_or_conflicting_flags() {
        let reject = |args: &str| {
            let mut parts = args.split_whitespace().map(str::to_owned);
            assert!(parse(parts.next().unwrap(), parts).is_err(), "{args}");
        };
        for flag in ["--from-tick", "--to-tick"] {
            for value in [
                "",
                "-5",
                "+5",
                "NaN",
                "5.0",
                "1",
                "21474836480",
                "18446744073709551616",
            ] {
                reject(&format!("replay rec {flag} {value}"));
            }
            reject(&format!("replay rec {flag} 5 {flag} 5"));
            reject(&format!("replay {flag}"));
            for launch in ["play", "demo", "host addr", "join addr", "skirmish"] {
                reject(&format!("{launch} {flag} 5"));
            }
        }
        reject("replay rec --from-tick 10 --to-tick 5");
        reject("replay rec --to-tick 0 --from-tick 5");
        for conflict in [
            "--turns 1",
            "--seed 5",
            "--record out",
            "--load save",
            "--players 2",
            "--fog",
        ] {
            reject(&format!("replay rec --from-tick 0 --to-tick 10 {conflict}"));
        }
    }

    #[test]
    fn local_skirmish_setup_requires_graphics_and_defaults_to_arena() {
        let direct = parse("play".into(), std::iter::empty()).unwrap();
        assert!(!direct.setup && !direct.window && matches!(direct.map, Map::Flat));
        let setup = |args: &str| {
            parse(
                "skirmish".into(),
                args.split_whitespace().map(str::to_owned),
            )
        };
        if !cfg!(feature = "graphics") {
            let error = setup("").err().unwrap().to_string();
            assert!(error.contains("skirmish") && error.contains("--features graphics"));
            return;
        }
        let o = setup("").unwrap();
        assert!(o.setup && o.window && matches!(o.mode, Mode::Play));
        assert!(!o.builders && matches!(o.map, Map::Arena));
        let o = setup("--builders --teams 1,2,1,2 --fog --seed 123").unwrap();
        assert!(o.builders && o.fog && matches!(o.map, Map::Flat));
        assert_eq!(o.players, Some(4));
        assert_eq!(o.teams, Some(vec![1, 2, 1, 2]));
        assert_eq!(o.seed, Some(123));
        let o = setup("--window --arena --players 3 --trace --record rec --save game --turns 60")
            .unwrap();
        assert!(o.setup && o.window && o.trace && matches!(o.map, Map::Arena));
        assert_eq!(o.players, Some(3));
        assert_eq!(o.turns, Some(60));
        assert_eq!(o.record.as_deref(), Some("rec"));
        assert_eq!(o.save.as_deref(), Some("game"));
    }

    #[test]
    fn local_skirmish_setup_rejects_other_modes_and_invalid_presets() {
        for args in [
            "--mission data",
            "--mission data --arena",
            "--land",
            "--browse",
            "--browse data --recover old --players 2",
            "--recover old --browse data --fog",
            "--placements params",
            "--mission data map --placements params --placements other",
            "--browse data --teams 0,1 --players 3",
            "--campaign data name",
            "--ed1 data",
            "--load",
            "--load file --load other",
            "--recover",
            "--autosave",
            "--slot 1",
            "--host-slot 1",
            "--auto",
            "--players 1",
            "--teams 0,1 --players 3",
        ] {
            let result = parse(
                "skirmish".into(),
                args.split_whitespace().map(str::to_owned),
            );
            assert!(result.is_err(), "{args}");
        }
    }

    #[test]
    fn skirmish_setup_accepts_only_one_terrain_source() {
        let sources = [
            "--arena",
            "--browse data",
            "--mission data map",
            "--land map.lnd",
        ];
        for first in sources {
            for second in sources {
                let args = format!("{first} {second}");
                let result = parse(
                    "skirmish".into(),
                    args.split_whitespace().map(str::to_owned),
                );
                let error = result.err().unwrap().to_string();
                assert!(!error.contains("--features graphics"), "{args} {error}");
            }
        }
    }

    #[test]
    fn builder_setup_rejects_incompatible_terrain_and_rosters() {
        for args in [
            "--builders --builders",
            "--builders --arena",
            "--arena --builders",
            "--builders --land map.lnd",
            "--land map.lnd --builders",
            "--builders --campaign data name",
            "--builders --mission data map --placements params",
            "--builders --browse data --recover old --seed 12",
            "--builders --recover old --mission data map --players 2",
            "--builders --players 5",
            "--builders --browse data --players 1",
            "--mission data map --builders --players 17",
            "--builders --browse data --players 17",
            "--builders --browse data --teams 0,1,0,1,0 --factory-design a b --factory-slots 5",
        ] {
            let error = parse(
                "skirmish".into(),
                args.split_whitespace().map(str::to_owned),
            )
            .err()
            .unwrap()
            .to_string();
            assert!(!error.contains("--features graphics"), "{args} {error}");
        }
    }

    #[cfg(feature = "graphics")]
    #[test]
    fn builder_setup_accepts_installed_maps_and_recovers_by_name() {
        let setup = |args: &str| {
            parse(
                "skirmish".into(),
                args.split_whitespace().map(str::to_owned),
            )
            .unwrap()
        };
        let browse = setup("--builders --browse data --teams 0,1,0,1 --fog --autosave next");
        assert!(browse.setup && browse.builders && browse.fog);
        assert!(matches!(browse.map, Map::Browse(dir) if dir == std::path::Path::new("data")));
        assert_eq!(browse.players, Some(4));
        assert_eq!(browse.teams, Some(vec![0, 1, 0, 1]));
        assert_eq!(browse.autosave, Some("next".into()));
        let wide = setup("--builders --browse data --teams 0,1,0,1,0 --factory-design a b");
        assert_eq!(wide.players, Some(5));
        assert_eq!(wide.factory_design, Some(["a".into(), "b".into()]));
        assert_eq!(wide.factory_slots, 0);
        let split = setup(
            "--builders --browse data --players 16 --factory-design a b --factory-slots 15,8,4",
        );
        assert_eq!(split.factory_slots, 0x8110);
        assert_eq!(
            setup("--builders --browse data --players 16").players,
            Some(16)
        );
        assert_eq!(
            setup("--mission data map --builders --players 5").players,
            Some(5)
        );
        let pinned = setup("--mission data map --builders --players 2");
        assert!(pinned.setup && pinned.builders);
        assert_eq!(pinned.players, Some(2));
        let recovered = setup("--recover old --builders --mission data map");
        assert!(recovered.setup && recovered.builders && recovered.players.is_none());
        assert_eq!(recovered.recover, Some("old".into()));
        for opts in [pinned, recovered] {
            assert!(matches!(opts.map, Map::Mission(dir, name) if dir == "data" && name == "map"));
        }
    }

    #[cfg(feature = "graphics")]
    #[test]
    fn skirmish_setup_preserves_selected_map_and_match_options() {
        for source in ["--browse data", "--mission data map", "--land map.lnd"] {
            let args = format!("{source} --teams 0,1,0 --players 3 --fog --autosave next");
            let opts = parse(
                "skirmish".into(),
                args.split_whitespace().map(str::to_owned),
            )
            .unwrap();
            assert!(opts.setup && opts.window && opts.fog && !opts.builders);
            assert_eq!(opts.players, Some(3));
            assert_eq!(opts.teams, Some(vec![0, 1, 0]));
            assert_eq!(opts.autosave, Some("next".into()));
            match opts.map {
                Map::Browse(dir) => assert_eq!(format!("--browse {}", dir.display()), source),
                Map::Mission(path, name) => assert_eq!(format!("--mission {path} {name}"), source),
                Map::Loose(path) => assert_eq!(format!("--land {path}"), source),
                _ => panic!("wrong terrain for {source}"),
            }
        }
    }

    #[cfg(feature = "graphics")]
    #[test]
    fn skirmish_recovery_retains_pinned_terrain() {
        for source in ["--mission data map", "--land map.lnd"] {
            let args = format!("--recover old {source}");
            let opts = parse(
                "skirmish".into(),
                args.split_whitespace().map(str::to_owned),
            )
            .unwrap();
            assert_eq!(opts.recover, Some("old".into()));
            assert!(opts.setup && opts.players.is_none() && opts.seed.is_none());
            assert!(matches!(opts.map, Map::Mission(..) | Map::Loose(_)));
        }
    }

    #[test]
    fn checkpoint_setup_requires_graphics_and_keeps_the_arena_default() {
        let args = || ["--load", "checkpoint"].into_iter().map(str::to_owned);
        let direct = parse("play".into(), args()).unwrap();
        assert!(!direct.setup && !direct.window && matches!(direct.map, Map::Flat));
        assert_eq!(direct.load.as_deref(), Some("checkpoint"));
        let setup = parse("skirmish".into(), args());
        if cfg!(feature = "graphics") {
            let opts = setup.unwrap();
            assert!(opts.setup && opts.window && matches!(opts.map, Map::Arena));
            assert_eq!(opts.load.as_deref(), Some("checkpoint"));
            assert!(opts.autosave.is_none() && opts.recover.is_none() && opts.bots.is_empty());
        } else {
            assert!(
                setup
                    .err()
                    .unwrap()
                    .to_string()
                    .contains("--features graphics")
            );
        }
    }

    #[cfg(feature = "graphics")]
    #[test]
    fn checkpoint_setup_keeps_pinned_terrain_and_launch_controls() {
        for terrain in [
            "--arena",
            "--builders",
            "--mission data map",
            "--builders --mission data map",
            "--land map.lnd",
        ] {
            let args = format!(
                "{terrain} --load old --bots 1 --autosave next --turns 8 --record rec --save game"
            );
            let opts = parse(
                "skirmish".into(),
                args.split_whitespace().map(str::to_owned),
            )
            .unwrap();
            assert!(opts.setup && opts.window);
            assert_eq!(opts.builders, terrain.starts_with("--builders"));
            match opts.map {
                Map::Arena => assert_eq!(terrain, "--arena"),
                Map::Flat => assert_eq!(terrain, "--builders"),
                Map::Mission(dir, name) => {
                    assert!(terrain.ends_with(&format!("--mission {dir} {name}")))
                }
                Map::Loose(path) => assert_eq!(terrain, format!("--land {path}")),
                _ => panic!("unexpected checkpoint terrain for {terrain}"),
            }
            assert_eq!(opts.load.as_deref(), Some("old"));
            assert_eq!(opts.bots, [1]);
            assert_eq!(opts.autosave, Some("next".into()));
            assert_eq!(opts.turns, Some(8));
            assert_eq!(opts.record.as_deref(), Some("rec"));
            assert_eq!(opts.save.as_deref(), Some("game"));
            assert!(opts.players.is_none() && opts.teams.is_none() && opts.seed.is_none());
        }
    }

    #[cfg(feature = "graphics")]
    #[test]
    fn checkpoint_setup_rejects_map_conflicts_and_match_overrides() {
        for preset in [
            "--browse data --arena",
            "--builders --browse data --mission data map",
            "--recover old",
            "--fog",
            "--teams 0,1",
            "--players 2",
            "--seed 2510",
            "--mission data map --placements units",
        ] {
            let args = format!("--load checkpoint {preset}");
            let result = parse(
                "skirmish".into(),
                args.split_whitespace().map(str::to_owned),
            );
            assert!(result.is_err(), "{args}");
        }
    }

    #[test]
    fn network_files_require_setup_or_a_network_launch() {
        for flag in ["--autosave", "--recover"] {
            for mode in ["play", "demo"] {
                assert!(
                    parse(mode.into(), [flag, "state"].into_iter().map(str::to_owned)).is_err()
                );
            }
            let result = parse(
                "skirmish".into(),
                [flag, "state"].into_iter().map(str::to_owned),
            );
            if cfg!(feature = "graphics") {
                let opts = result.unwrap();
                assert!(opts.setup && opts.window && matches!(opts.map, Map::Arena));
                assert_eq!(opts.autosave.is_some(), flag == "--autosave");
                assert_eq!(opts.recover.is_some(), flag == "--recover");
            } else {
                assert!(
                    result
                        .err()
                        .unwrap()
                        .to_string()
                        .contains("--features graphics")
                );
            }
        }
    }

    #[cfg(feature = "graphics")]
    #[test]
    fn network_setup_keeps_terrain_and_fresh_outputs_when_recovering() {
        let args = "--recover old --builders --autosave next --record rec --save game --turns 8";
        let opts = parse(
            "skirmish".into(),
            args.split_whitespace().map(str::to_owned),
        )
        .unwrap();
        assert!(opts.setup && opts.window && opts.builders && matches!(opts.map, Map::Flat));
        assert_eq!(opts.recover, Some("old".into()));
        assert_eq!(opts.autosave, Some("next".into()));
        assert_eq!(opts.record.as_deref(), Some("rec"));
        assert_eq!(opts.save.as_deref(), Some("game"));
        assert_eq!(opts.turns, Some(8));
        assert!(opts.players.is_none() && opts.teams.is_none() && opts.seed.is_none());
    }

    #[test]
    fn network_setup_recovery_rejects_new_match_settings() {
        for (preset, reason) in [
            ("--fog", "--recover already specifies"),
            ("--teams 0,1", "--teams only applies"),
            ("--players 2", "--recover already specifies"),
            ("--seed 2510", "--recover already specifies"),
            ("--load save", "--recover already specifies"),
            ("--placements units", "--recover already specifies"),
        ] {
            let args = format!("--recover state {preset}");
            let error = parse(
                "skirmish".into(),
                args.split_whitespace().map(str::to_owned),
            )
            .err()
            .unwrap()
            .to_string();
            assert!(error.contains(reason), "{preset} {error}");
        }
    }

    #[test]
    fn host_bot_slots_are_ordered_without_inferring_a_roster() {
        for args in [
            "addr --bots 15,0 --host-slot 2",
            "addr --arena --bots 0,15 --load save --host-slot 2",
            "addr --recover old --host-slot 2 --bots 15,0",
        ] {
            let opts = parse("host".into(), args.split_whitespace().map(str::to_owned)).unwrap();
            assert_eq!(opts.bots, [0, 15]);
            assert_eq!(opts.players, None);
            assert_eq!(opts.host_slot, Some(2));
        }
        let args = "addr --mission data map --builders --auto --teams 0,1,0,1 --bots 1,3";
        let opts = parse("host".into(), args.split_whitespace().map(str::to_owned)).unwrap();
        assert_eq!(opts.bots, [1, 3]);
        assert_eq!(opts.players, Some(4));
        assert!(opts.auto);
        let plain = parse("host".into(), ["addr".to_owned()].into_iter()).unwrap();
        assert!(plain.bots.is_empty());
    }

    #[cfg(feature = "graphics")]
    #[test]
    fn setup_keeps_bots_for_new_and_recovered_skirmishes() {
        for args in [
            "--bots 1 --fog --players 3",
            "--browse data --builders --teams 0,1,0 --bots 1",
            "--bots 1 --mission data map --autosave next",
            "--land map.lnd --bots 1 --recover old",
        ] {
            let opts = parse(
                "skirmish".into(),
                args.split_whitespace().map(str::to_owned),
            )
            .unwrap();
            assert!(opts.setup && opts.window);
            assert_eq!(opts.bots, [1]);
        }
    }

    #[test]
    fn bots_require_distinct_valid_slots_and_a_skirmish_host() {
        for value in [
            "", ",1", "1,", "1,,3", "1, 2", "x", "+1", "-1", "16", "256", "1,1", "1,3,01",
        ] {
            let args = ["addr", "--bots", value].into_iter().map(str::to_owned);
            assert!(parse("host".into(), args).is_err(), "{value}");
        }
        for args in [
            "host addr --bots",
            "host addr --bots 1 --bots 3",
            "skirmish --bots 1 --bots 3",
            "host addr --campaign data name --bots 1",
            "host addr --bots 1 --campaign data name --builders",
            "host addr --bots 1 --ed1 data",
            "join addr --bots 1",
            "play --bots 1",
            "demo --bots 1",
            "replay file --bots 1",
        ] {
            let mut parts = args.split_whitespace().map(str::to_owned);
            let error = parse(parts.next().unwrap(), parts)
                .err()
                .unwrap()
                .to_string();
            assert!(error.contains("--bots"), "{args} {error}");
        }
    }

    #[test]
    fn skirmish_teams_follow_player_slot_order() {
        for args in [
            "demo --teams 15,1,15,1 --fog",
            "play --arena --players 4 --teams 15,1,15,1",
            "host addr --teams 15,1,15,1 --builders --players 4",
            "join addr --slot 3 --mission data map --builders --teams 15,1,15,1",
        ] {
            let mut parts = args.split_whitespace().map(str::to_owned);
            let opts = parse(parts.next().unwrap(), parts).unwrap();
            assert_eq!(opts.players, Some(4));
            assert_eq!(opts.teams, Some(vec![15, 1, 15, 1]));
        }
    }

    #[test]
    fn teams_require_a_valid_roster_for_a_new_skirmish() {
        for args in [
            "demo --teams 0",
            "demo --teams 0,0,0",
            "demo --teams 0,16",
            "demo --teams 0,-1",
            "demo --teams 0,,1",
            "demo --teams 0,1,",
            "demo --teams 0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0",
            "demo --teams 0,1 --teams 1,0",
            "demo --teams 0,1 --players 3",
            "demo --players 2 --teams 0,1,0",
            "demo --builders --teams 0,1,0,1,0",
            "demo --teams 0,1 --campaign data name --builders",
            "demo --teams 0,1 --ed1 data",
            "play --teams 0,1 --window --browse data",
            "play --teams 0,1 --load save",
            "host addr --teams 0,1 --recover state",
            "replay file --teams 0,1",
        ] {
            let mut parts = args.split_whitespace().map(str::to_owned);
            assert!(parse(parts.next().unwrap(), parts).is_err(), "{args}");
        }
    }

    #[test]
    fn from_host_preserves_local_controls_and_leaves_the_slot_open() {
        let join = |s: &str| parse("join".into(), s.split_whitespace().map(str::to_owned)).unwrap();
        assert!(join("addr").settings == Source::Manual);
        let opts = join(
            "addr --auto --record rec --from-host --save checkpoint --trace --autosave resume",
        );
        assert!(opts.settings == Source::Query && opts.auto && opts.trace && !opts.setup);
        assert!(matches!(opts.mode, Mode::Join(ref addr) if addr == "addr"));
        assert!(matches!(opts.map, Map::Flat) && !opts.builders);
        assert!(opts.players.is_none() && opts.seed.is_none() && opts.turns.is_none());
        assert!(opts.slot.is_none() && opts.host_slot.is_none());
        assert_eq!(opts.record.as_deref(), Some("rec"));
        assert_eq!(opts.save.as_deref(), Some("checkpoint"));
        assert_eq!(opts.autosave, Some("resume".into()));
        let loose = join("addr --from-host --land custom.lnd --slot 15");
        assert_eq!(loose.slot, Some(15));
        assert!(matches!(loose.map, Map::Loose(path) if path == "custom.lnd"));
        for (args, builders) in [
            ("addr --from-host --mission data map", false),
            ("addr --builders --mission data map --from-host", true),
        ] {
            let opts = join(args);
            assert_eq!(opts.builders, builders);
            assert!(matches!(opts.map, Map::Mission(dir, name) if dir == "data" && name == "map"));
        }
        if cfg!(feature = "graphics") {
            assert!(join("addr --from-host --window").window);
        }
    }

    #[test]
    fn from_host_can_find_an_installed_map_with_or_without_a_window() {
        for (args, builders) in [
            ("addr --from-host --browse data", false),
            ("addr --builders --browse data --from-host", true),
        ] {
            for (flag, window) in [("", false), (" --window", true)] {
                let args = format!("{args}{flag}");
                let result = parse("join".into(), args.split_whitespace().map(str::to_owned));
                if window && !cfg!(feature = "graphics") {
                    assert!(
                        result
                            .err()
                            .unwrap()
                            .to_string()
                            .contains("--features graphics")
                    );
                    continue;
                }
                let opts = result.unwrap();
                assert!(opts.settings == Source::Query && !opts.setup);
                assert_eq!(opts.builders, builders);
                assert_eq!(opts.window, window);
                assert!(
                    matches!(opts.map, Map::Browse(dir) if dir == std::path::Path::new("data"))
                );
            }
        }
    }

    #[test]
    fn placed_rosters_use_local_parameters_on_setup_and_automatic_join() {
        for map in ["--mission dir map", "--browse dir"] {
            for args in [
                format!("{map} --placements params"),
                format!("--placements params {map}"),
            ] {
                let guest = format!("addr --from-host {args}");
                let opts =
                    parse("join".into(), guest.split_whitespace().map(str::to_owned)).unwrap();
                assert!(opts.settings == Source::Query && !opts.builders);
                assert_eq!(opts.placements.as_deref(), Some("params"));
                #[cfg(feature = "graphics")]
                {
                    let opts = parse(
                        "skirmish".into(),
                        args.split_whitespace().map(str::to_owned),
                    )
                    .unwrap();
                    assert!(opts.setup && !opts.builders);
                    assert_eq!(opts.placements.as_deref(), Some("params"));
                }
            }
        }
    }

    #[test]
    fn from_host_accepts_the_shared_save_and_local_terrain() {
        for (source, builders) in [
            ("", false),
            ("--land map.lnd", false),
            ("--mission data map", false),
            ("--mission data map --builders", true),
            ("--browse data", false),
            ("--browse data --builders", true),
        ] {
            for args in [
                format!("addr --from-host {source} --load common"),
                format!("addr --load common {source} --from-host"),
            ] {
                let opts =
                    parse("join".into(), args.split_whitespace().map(str::to_owned)).unwrap();
                assert!(opts.settings == Source::Query && !opts.setup);
                assert_eq!(opts.load.as_deref(), Some("common"));
                assert_eq!(opts.builders, builders);
                assert!(opts.slot.is_none() && opts.host_slot.is_none());
                assert!(opts.players.is_none() && opts.turns.is_none() && opts.seed.is_none());
                let terrain = source.strip_suffix(" --builders").unwrap_or(source);
                match opts.map {
                    Map::Flat => assert!(source.is_empty()),
                    Map::Loose(file) => assert_eq!(format!("--land {file}"), terrain),
                    Map::Mission(dir, name) => {
                        assert_eq!(format!("--mission {dir} {name}"), terrain)
                    }
                    Map::Browse(dir) => assert_eq!(format!("--browse {}", dir.display()), terrain),
                    _ => panic!("unexpected terrain for {args}"),
                }
            }
        }
        let args = "addr --slot 3 --from-host --auto --load common --record rec --autosave next";
        let opts = parse("join".into(), args.split_whitespace().map(str::to_owned)).unwrap();
        assert_eq!(opts.slot, Some(3));
        assert!(opts.auto);
        assert_eq!(opts.record.as_deref(), Some("rec"));
        assert_eq!(opts.autosave, Some("next".into()));
    }

    #[test]
    fn from_host_rejects_match_overrides_in_either_order() {
        for flag in [
            "--teams 0,1",
            "--host-slot 0",
            "--players 2",
            "--seed 2510",
            "--turns 0",
            "--fog",
            "--arena",
            "--builders",
            "--builders --land map.lnd",
            "--builders --mission dir map --factory-design hull gun",
            "--placements params",
            "--placements params --land map.lnd",
            "--builders --browse dir --placements params",
            "--bots 1",
            "--load",
            "--load save --load other",
            "--mission dir map --placements params --load save",
            "--browse dir --load save --placements params",
            "--recover state",
            "--campaign dir script",
            "--ed1 data",
            "--browse",
            "--browse data --browse data",
            "--browse data --mission data map",
            "--browse data --land map.lnd",
            "--browse data --players 2",
            "--browse data --builders --factory-design hull gun",
            "--browse data --recover state",
            "--auto --detour",
            "--slot 16",
            "--from-host",
        ] {
            for args in [
                format!("addr --from-host {flag}"),
                format!("addr {flag} --from-host"),
                format!("addr --from-host --load save {flag}"),
                format!("addr {flag} --load save --from-host"),
            ] {
                assert!(
                    parse("join".into(), args.split_whitespace().map(str::to_owned)).is_err(),
                    "{args}"
                );
            }
        }
        for args in [
            "play --from-host",
            "demo --from-host",
            "skirmish --from-host",
            "host addr --from-host",
            "replay file --from-host",
            "join --from-host",
            "join addr --mission data --from-host",
            "join addr --from-host --land --fog",
        ] {
            let mut parts = args.split_whitespace().map(str::to_owned);
            assert!(parse(parts.next().unwrap(), parts).is_err(), "{args}");
        }
    }

    #[test]
    fn local_slot_requires_a_saved_skirmish_and_does_not_change_guest_rules() {
        let args = |line: &str| {
            let mut args = line.split_whitespace().map(str::to_owned);
            parse(args.next().unwrap(), args)
        };
        let local = args("play --slot 3 --builders --load game").unwrap();
        assert_eq!(local.slot, Some(3));
        assert_eq!(local.host_slot, None);
        for line in [
            "play --slot 0",
            "play --load game --slot 16",
            "play --load game --slot 1 --slot 2",
            "play --load game --slot 1 --host-slot 0",
            "play --load game --slot 1 --ucs data",
            "demo --load game --slot 1",
            "host addr --load game --slot 1",
        ] {
            assert!(args(line).is_err(), "{line}");
        }
        let guest = args("join addr --load game --slot 0 --host-slot 2").unwrap();
        assert_eq!(
            join_slot(guest.slot, guest.host_slot.unwrap(), 3).unwrap(),
            0
        );
        assert!(join_slot(guest.slot, 0, 3).is_err());
    }

    #[test]
    fn only_two_player_joins_have_a_default_slot() {
        assert_eq!(join_slot(None, 0, 2).unwrap(), 1);
        assert_eq!(join_slot(None, 1, 2).unwrap(), 0);
        assert_eq!(join_slot(Some(0), 1, 4).unwrap(), 0);
        assert_eq!(join_slot(Some(3), 1, 4).unwrap(), 3);
        for slot in [None, Some(1), Some(4)] {
            let error = join_slot(slot, 1, 4).unwrap_err().to_string();
            assert!(error.contains("--slot") && error.contains("(0, 2, 3)"));
        }
        assert_eq!(
            join_slot(None, 3, 3).unwrap_err().to_string(),
            "host slot outside this match"
        );
    }

    #[test]
    fn restored_joins_use_the_checkpoint_player_count() {
        for flag in ["--load", "--recover"] {
            let args = ["addr", flag, "save"].into_iter().map(str::to_owned);
            let opts = parse("join".into(), args).unwrap();
            assert!(opts.players.is_none());
            assert!(join_slot(opts.slot, 0, 3).is_err());
        }
    }

    #[test]
    fn stored_matches_find_terrain_with_or_without_builders() {
        for launch in [
            "play --load save",
            "demo --load save --window",
            "host addr --load save --bots 1",
            "join addr --load save --slot 1",
            "host addr --recover state --bots 1",
            "join addr --recover state --auto",
            "skirmish --load save --bots 1",
            "skirmish --recover state --bots 1",
            "replay rec",
            "replay rec --window",
        ] {
            for builders in ["", "--builders"] {
                let args = format!("{launch} --browse data {builders}");
                let mut parts = args.split_whitespace().map(str::to_owned);
                let result = parse(parts.next().unwrap(), parts);
                let window = launch.starts_with("skirmish") || launch.contains("--window");
                if window && !cfg!(feature = "graphics") {
                    let error = result.err().unwrap().to_string();
                    assert!(error.contains("--features graphics"), "{args} {error}");
                    continue;
                }
                let opts = result.unwrap();
                assert_eq!(opts.window, window);
                assert_eq!(opts.builders, !builders.is_empty());
                assert_eq!(opts.load.is_some(), launch.contains("--load"));
                assert_eq!(opts.recover.is_some(), launch.contains("--recover"));
                assert_eq!(
                    matches!(opts.mode, Mode::Replay(_)),
                    launch.starts_with("replay")
                );
                assert!(
                    matches!(opts.map, Map::Browse(dir) if dir == std::path::Path::new("data"))
                );
                assert!(opts.players.is_none() && opts.teams.is_none() && opts.seed.is_none());
            }
        }
    }

    #[test]
    fn terrain_lookup_rejects_conflicts_and_new_match_settings() {
        for launch in [
            "play --load save",
            "host addr --recover state",
            "replay rec",
        ] {
            for conflict in [
                "--arena",
                "--mission data name",
                "--land map.lnd",
                "--browse other",
                "--teams 0,1",
                "--players 2",
                "--seed 5",
                "--fog",
                "--placements par",
                "--builders --factory-design hull gun",
            ] {
                let args = format!("{launch} --browse data {conflict}");
                let mut parts = args.split_whitespace().map(str::to_owned);
                assert!(parse(parts.next().unwrap(), parts).is_err(), "{args}");
            }
        }
        for args in [
            "play --recover old --browse data",
            "demo --recover old --browse data",
            "host addr --recover old --browse data --load old",
            "join addr --browse data --load save --bots 1",
            "replay rec --browse data --turns 5",
            "replay rec --browse --builders",
        ] {
            let mut parts = args.split_whitespace().map(str::to_owned);
            assert!(parse(parts.next().unwrap(), parts).is_err(), "{args}");
        }
    }

    #[test]
    fn fresh_manual_browser_requires_local_graphics_and_a_standalone_mission() {
        let check = |args: &str| {
            let mut parts = args.split_whitespace().map(str::to_string);
            parse(parts.next().unwrap(), parts)
        };
        for mode in ["play", "demo"] {
            let result = check(&format!("{mode} --window --browse data --fog --turns 6"));
            if cfg!(feature = "graphics") {
                let o = result.unwrap();
                assert!(matches!(o.map, Map::Browse(dir) if dir == std::path::Path::new("data")));
                assert!(o.fog && o.window && o.turns == Some(6));
            } else {
                assert!(result.err().unwrap().to_string().contains("graphics"));
            }
        }
        for args in [
            "play --browse data",
            "play --window --browse",
            "host addr --window --browse data",
            "join addr --browse data",
            "join addr --builders --browse data",
            "join addr --window --browse data",
            "play --browse data --window --builders",
            "play --browse data --window --players 3",
            "play --browse data --window --select 1",
            "play --browse data --window --after file",
            "play --browse data --window --campaign data name",
            "play --arena --window --browse data",
        ] {
            assert!(check(args).is_err(), "{args}");
        }
    }

    #[test]
    fn script_only_sides_have_no_peer_slot() {
        for (flag, map) in [
            ("--lc4", Surface::Lc4),
            ("--lc5", Surface::Lc5),
            ("--lc6", Surface::Lc6),
            ("--lc7", Surface::Lc7),
            ("--tutorial", Surface::Tutorial),
            ("--tutorial-ed1", Surface::Passage),
            ("--tutorial-ed3", Surface::TutorialEd3),
            ("--tutorial-ucs", Surface::TutorialUcs),
            ("--tutorial-lc", Surface::TutorialLc),
            ("--lc8", Surface::Lc8),
            ("--lc9", Surface::Lc9),
            ("--lc10", Surface::Lc10),
        ] {
            let launch = |n: &str| {
                parse(
                    "host".to_owned(),
                    ["addr", flag, "wd", "--players", n]
                        .into_iter()
                        .map(str::to_owned),
                )
            };
            assert!(matches!(
                launch("2").unwrap().map,
                Map::Surface(_, s) if s==map
            ));
            assert!(launch("3").is_err());
        }
    }

    #[test]
    fn ucs10_requires_four_players() {
        for n in ["2", "3", "4"] {
            assert_eq!(
                parse(
                    "host".into(),
                    ["addr", "--ucs10", "wd", "--players", n]
                        .into_iter()
                        .map(str::to_owned)
                )
                .is_ok(),
                n == "4"
            );
        }
    }
    #[test]
    fn three_sided_script_requires_its_own_peer_count() {
        for flag in [
            "--ucs5",
            "--ucs6",
            "--ucs7",
            "--ucs8",
            "--ucs9",
            "--ed5",
            "--ed6",
            "--ed7",
            "--ed8",
            "--ed9",
            "--tutorial-ed2",
        ] {
            let check = |n: &str| {
                parse(
                    "host".to_owned(),
                    ["addr", flag, "wd", "--players", n]
                        .into_iter()
                        .map(str::to_owned),
                )
            };
            assert!(check("3").is_ok());
            assert!(check("2").is_err());
            assert!(check("4").is_err());
        }
    }

    #[cfg(feature = "graphics")]
    #[test]
    fn campaign_picker_only_intercepts_fresh_local_choices() {
        let enters = |args: &str| {
            let mut args = args.split_whitespace().map(str::to_owned);
            let first = args.next().unwrap();
            parse(
                first,
                args.chain(
                    ["--campaign", "data", "name"]
                        .into_iter()
                        .map(str::to_owned),
                ),
            )
            .unwrap()
            .campaign_picker()
        };
        assert!(enters("play --window --fog --save test"));
        assert!(enters("demo --after first --builders --window"));
        assert!(enters(
            "play --window --journal first --save-journal second"
        ));
        for other in [
            "demo",
            "demo --window --select 0",
            "play --window --load save",
            "host addr --window",
            "join addr --window",
            "replay rec --window",
        ] {
            assert!(!enters(other), "{other}");
        }
    }

    #[test]
    fn campaign_design_requires_a_new_scripted_launch() {
        let check = |args: &str| parse("demo".into(), args.split_whitespace().map(str::to_owned));
        let choice = "--campaign data campaignED_LS --factory-design EDUHT1 EDWART";
        assert_eq!(
            check(choice).unwrap().factory_design,
            Some(["EDUHT1".into(), "EDWART".into()])
        );
        assert_eq!(
            check(&format!("{choice} --pad-cargo 50"))
                .unwrap()
                .pad_cargo,
            Some(50)
        );
        for tail in ["--builders", "--load file", "--factory-design a b"] {
            assert!(check(&format!("{choice} {tail}")).is_err());
        }
        assert!(check("--ed1 data --factory-design EDUHT1 EDWART").is_err());
        assert!(check("--campaign data campaignED_LS --factory-design EDUHT1").is_err());
    }

    #[test]
    fn installed_builder_design_works_for_direct_and_graphical_launches() {
        for args in [
            "demo --builders --mission data map --factory-design EDUHT1 EDWART",
            "play --factory-design EDUHT1 EDWART --mission data map --builders",
            "host addr --builders --mission data map --factory-design EDUHT1 EDWART --teams 0,1,0 --bots 2",
            "join addr --mission data map --factory-design EDUHT1 EDWART --builders --slot 1",
            "skirmish --builders --browse data --factory-design EDUHT1 EDWART",
            "skirmish --factory-design EDUHT1 EDWART --builders --mission data map",
        ] {
            let mut words = args.split_whitespace().map(str::to_owned);
            let mode = words.next().unwrap();
            let setup = mode == "skirmish";
            let result = parse(mode, words);
            if setup && !cfg!(feature = "graphics") {
                assert!(
                    result
                        .err()
                        .unwrap()
                        .to_string()
                        .contains("--features graphics"),
                    "{args}"
                );
                continue;
            }
            let opts = result.unwrap();
            assert!(opts.builders);
            assert_eq!(opts.setup, setup);
            assert_eq!(opts.factory_slots, 0);
            assert_eq!(
                opts.factory_design,
                Some(["EDUHT1".into(), "EDWART".into()])
            );
            let mut words = args.split_whitespace().map(str::to_owned);
            let mode = words.next().unwrap();
            let slots = ["--factory-slots", "1"].map(String::from);
            let selected = parse(mode, words.chain(slots)).unwrap();
            assert_eq!(selected.factory_design, opts.factory_design);
            assert_eq!(selected.factory_slots, 0b10);
        }
    }

    #[test]
    fn installed_builders_allow_wide_rosters_with_shared_or_split_factory_designs() {
        let check = |args: &str| {
            let mut words = args.split_whitespace().map(str::to_owned);
            parse(words.next().unwrap(), words)
        };
        for players in 2..=16 {
            let mission = format!("demo --builders --mission data map --players {players}");
            assert_eq!(check(&mission).unwrap().players, Some(players));
            let basin = format!("demo --builders --players {players}");
            assert_eq!(check(&basin).is_ok(), players <= 4);
        }
        for (launch, players) in [
            ("play --players 5", 5),
            ("demo --teams 0,1,0,1,0,1,0,1", 8),
            ("host addr --players 16 --bots 1,15", 16),
            ("join addr --players 16 --slot 15", 16),
        ] {
            let args = format!("{launch} --builders --mission data map --factory-design a b");
            let opts = check(&args).unwrap();
            assert_eq!(opts.players, Some(players));
            assert_eq!(opts.factory_design, Some(["a".into(), "b".into()]));
            assert_eq!(opts.factory_slots, 0);
            let last = players - 1;
            let split = check(&format!("{args} --factory-slots 0,{last}")).unwrap();
            assert_eq!(split.factory_design, opts.factory_design);
            assert_eq!(split.factory_slots, 1 | (1u16 << last));
            assert!(check(&format!("{args} --factory-slots {players}")).is_err());
        }
        for args in [
            "demo --builders --players 5 --campaign data name",
            "demo --builders --mission data map --players 1",
            "demo --builders --mission data map --players 17",
            "host addr --builders --teams 0,1,0,1,0",
        ] {
            assert!(check(args).is_err(), "{args}");
        }
    }

    #[test]
    fn factory_slots_are_independent_of_teams_bots_and_flag_order() {
        let parse_host = |args: &str| {
            let args = format!("addr --builders --mission data map {args}");
            parse("host".into(), args.split_whitespace().map(str::to_owned))
        };
        let opts =
            parse_host("--factory-slots 2,0 --factory-design a b --teams 0,1,1 --bots 2").unwrap();
        assert_eq!(opts.factory_slots, 0b0101);
        assert_eq!(opts.players, Some(3));
        assert_eq!(opts.bots, [2]);
        let all = parse_host("--players 4 --factory-design a b --factory-slots 0,1,2,3").unwrap();
        assert_eq!(all.factory_slots, 0b1111);
        let all = parse_host("--factory-slots 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15 --players 16 --factory-design a b").unwrap();
        assert_eq!(all.factory_slots, u16::MAX);
    }

    #[test]
    fn factory_slots_require_distinct_in_roster_ids_and_an_installed_builder_design() {
        let check = |args: &str| {
            let mut words = args.split_whitespace().map(str::to_owned);
            parse(words.next().unwrap(), words)
        };
        let prefix = "demo --builders --mission data map --factory-design a b --factory-slots";
        for tail in [
            "",
            "4",
            "16 --players 16",
            "15 --players 15",
            "15,15 --players 16",
            "08 --players 16",
            "010 --players 16",
            "+15 --players 16",
            "255",
            "-1",
            "+1",
            ",0",
            "0,",
            "0,,1",
            "0,a",
            "2,2",
            "0 --factory-slots 1",
            "0,2 --players 2",
            "3 --teams 0,1,0",
        ] {
            assert!(check(&format!("{prefix} {tail}")).is_err(), "{tail}");
        }
        for args in [
            "demo --builders --mission data map",
            "play --campaign data name --factory-design a b",
            "demo --builders --factory-design a b",
            "demo --mission data map --factory-design a b",
            "play --builders --mission data map --load old --factory-design a b",
            "host addr --builders --mission data map --recover old --factory-design a b",
            "join addr --from-host --builders --mission data map",
            "replay file --builders --mission data map --factory-design a b",
            "skirmish --builders --browse data",
        ] {
            let error = check(&format!("{args} --factory-slots 0")).err().unwrap();
            assert!(!error.to_string().contains("--features graphics"), "{args}");
        }
    }

    #[test]
    fn builder_design_requires_fresh_installed_terrain_and_no_cargo() {
        for args in [
            "demo --builders",
            "demo --mission data map",
            "demo --builders --campaign data name",
            "demo --builders --mission data map --placements params",
            "demo --builders --mission data map --pad-cargo 5",
            "demo --builders --mission data map --ed4-carriers 1",
            "play --builders --mission data map --load old",
            "host addr --builders --mission data map --recover old",
            "replay rec --builders --mission data map",
            "skirmish --builders",
            "skirmish --browse data",
            "skirmish --builders --mission data map --recover old",
            "skirmish --builders --mission data map --load old",
            "skirmish --builders --browse data --factory-design X Y",
        ] {
            let mut words = args.split_whitespace().map(str::to_owned);
            let mode = words.next().unwrap();
            let design = ["--factory-design", "EDUHT1", "EDWART"].map(String::from);
            let error = parse(mode, words.chain(design)).err().unwrap().to_string();
            assert!(!error.contains("--features graphics"), "{args} {error}");
        }
        for tail in ["", "EDUHT1", "EDUHT1 --fog", "--fog EDWART"] {
            let args = format!("--builders --mission data map --factory-design {tail}");
            assert!(parse("demo".into(), args.split_whitespace().map(str::to_owned)).is_err());
        }
    }

    #[test]
    fn constructed_pad_reservation_is_exclusive() {
        let check = |args: &str| parse("demo".into(), args.split_whitespace().map(str::to_owned));
        let prefix = "--campaign data campaignED_LS --select 2 --pad-cargo";
        assert_eq!(
            check(&format!("{prefix} 5000")).unwrap().pad_cargo,
            Some(5000)
        );
        for tail in [
            "0",
            "5001",
            "1 --load f",
            "1 --builders",
            "1 --pad-cargo 1",
            "1 --ucs7-cargo 999",
            "1 --ed4-cargo 10",
            "1 --ed4-carriers 1",
        ] {
            assert!(check(&format!("{prefix} {tail}")).is_err());
        }
        assert!(check("--ed2 data --pad-cargo 1000").is_err());
        let trucks = "--campaign data campaignED_LS --select 2 --pad-carriers";
        for opt in [
            "0",
            "3",
            "2 --pad-carriers 1",
            "1 --load f",
            "1 --ed4-cargo 1",
            "2 --ed4-carriers 1",
            "1 --ucs7-cargo 1",
        ] {
            assert!(check(&format!("{trucks} {opt}")).is_err());
        }
        assert_eq!(check(&format!("{trucks} 2")).unwrap().pad_carriers, 2);
        assert_eq!(
            check(&format!("{prefix} 123 --pad-carriers 1"))
                .unwrap()
                .pad_carriers,
            1
        );
    }

    #[test]
    fn ucs7_accepts_one_credit_shipment_at_launch() {
        let check = |args: &str| parse("demo".into(), args.split_whitespace().map(str::to_owned));
        let prefix = "--campaign data campaignUCS_LS --select 7 --ucs7-cargo";
        for n in [1, 5000] {
            assert_eq!(check(&format!("{prefix} {n}")).unwrap().ucs7_cargo, Some(n));
        }
        for tail in [
            "0",
            "5001",
            "1 --load file",
            "1 --builders",
            "1 --ucs7-cargo 2",
            "1 --ed4-cargo 2",
            "1 --ed4-carriers 1",
        ] {
            assert!(check(&format!("{prefix} {tail}")).is_err());
        }
        assert!(check("--ucs7 data --ucs7-cargo 50").is_err());
    }

    #[test]
    fn ed4_cargo_needs_a_fresh_campaign_mission() {
        let check = |args: &str| parse("demo".into(), args.split_whitespace().map(str::to_owned));
        let carriers = "--campaign data campaignED_LS --select 4 --ed4-carriers";
        for suffix in [
            "0",
            "3",
            "256",
            "-1",
            "1 --load file",
            "2 --builders",
            "1 --ed4-carriers 2",
        ] {
            assert!(check(&format!("{carriers} {suffix}")).is_err());
        }
        for n in 1..=2 {
            assert_eq!(
                check(&format!("{carriers} {n} --ed4-cargo 5000"))
                    .unwrap()
                    .ed4_carriers,
                n
            );
        }
        let choice = "--campaign data campaignED_LS --select 4 --ed4-cargo";
        for amount in [1, 5000] {
            assert_eq!(
                check(&format!("{choice} {amount}")).unwrap().ed4_cargo,
                Some(amount)
            );
        }
        for tail in [
            "0",
            "5001",
            "-1",
            "1 --load file",
            "1 --builders",
            "1 --ed4-cargo 2",
        ] {
            assert!(check(&format!("{choice} {tail}")).is_err());
        }
        assert!(check("--ed4 data --ed4-cargo 500").is_err());
    }

    #[test]
    fn journals_require_a_campaign_and_unambiguous_history() {
        let check = |args: &str| parse("demo".into(), args.split_whitespace().map(str::to_owned));
        for args in [
            "--journal one",
            "--save-journal two",
            "--campaign data name --journal one --after old",
            "--campaign data name --journal one --journal two",
            "--campaign data name --save-journal one --save-journal two",
            "--campaign data name --save-journal one --builders",
        ] {
            assert!(check(args).is_err(), "{args}");
        }
        for args in [
            "--campaign data name --journal one --save-journal two",
            "--after old --save-journal two --campaign data name --select 2",
            "--journal one --builders --campaign data name",
        ] {
            assert!(check(args).is_ok(), "{args}");
        }
    }

    #[test]
    fn builder_maps_can_be_selected_in_either_order() {
        let options = |args: &[&str]| parse("demo".to_string(), args.iter().map(|s| s.to_string()));
        for args in [
            ["--builders", "--mission", "data", "map"],
            ["--mission", "data", "map", "--builders"],
        ] {
            let o = options(&args).unwrap();
            assert!(o.builders && matches!(o.map, Map::Mission(..)));
        }
        for args in [
            &["--builders", "--players", "5"][..],
            &["--select", "2"],
            &["--ucs3", "data", "--players", "3"],
            &["--ucs3", "data", "--builders"],
            &["--ed1", "data", "--builders"],
            &["--lc", "data", "--players", "3"],
            &["--lc", "data", "--builders"],
            &["--ed2", "data", "--players", "4"],
            &["--ed2", "data", "--ed1", "data"],
            &["--ed1", "data", "--ucs3", "data"],
            &["--ed1", "data", "--players", "3"],
            &["--after", "file"],
            &["--builders", "--tutorial", "data"],
            &["--builders", "--arena"],
            &[
                "--builders",
                "--placements",
                "params",
                "--mission",
                "data",
                "map",
            ],
            &[
                "--campaign",
                "data",
                "name",
                "--select",
                "2",
                "--select",
                "3",
            ],
        ] {
            assert!(options(args).is_err(), "{args:?}");
        }
        let chain = options(&[
            "--campaign",
            "data",
            "title",
            "--after",
            "a",
            "--after",
            "b",
            "--after",
            "c",
            "--after",
            "d",
            "--select",
            "5",
            "--builders",
        ])
        .unwrap();
        assert_eq!(chain.after, ["a", "b", "c", "d"].map(PathBuf::from));
        let o = options(&["--select", "1", "--campaign", "data", "name", "--builders"]).unwrap();
        assert!(o.builders && o.selected == Some(1) && matches!(o.map, Map::Campaign(..)));
    }
}
