//! A preview describes a fresh opening. Map files, output paths and
//! control choices are always local. Only a later join requests a seat.
use crate::{Map, Mode, Progress, Result, options::Options};
use moon2510::peer::{HostSettings, SkirmishMap, query_settings};
use moon2510::session::{Session, terrain_id};
use std::io::{self, Write};
use std::net::{TcpStream, ToSocketAddrs};
use std::time::Duration;

#[derive(Clone, Copy, Eq, PartialEq)]
pub(super) enum Source {
    Manual,
    Query,
    #[cfg(feature = "graphics")]
    Preview,
}

fn query(addr: &str, progress: &Progress) -> Result<HostSettings> {
    progress.update(|s| s.message = "Checking host settings".into())?;
    let mut err = None;
    for ip in addr.to_socket_addrs()? {
        progress.check()?;
        match TcpStream::connect_timeout(&ip, Duration::from_secs(4)) {
            Ok(stream) => {
                progress.watch(&stream)?;
                let response = query_settings(stream);
                progress.handoff()?;
                return Ok(response?);
            }
            Err(e) => err = Some(e),
        }
    }
    Err(err
        .unwrap_or_else(|| io::Error::other("No host address"))
        .into())
}

pub(super) fn inspect(addr: &str) -> Result<()> {
    let info = query(addr, &Progress::default())?;
    let mut out = io::stdout().lock();
    let map = match info.map {
        SkirmishMap::Flat => "flat",
        SkirmishMap::Arena => "arena",
        SkirmishMap::Basin => "basin",
        SkirmishMap::Loose => "local land",
        SkirmishMap::Mission => "installed mission",
        SkirmishMap::Builders => "installed builders",
    };
    writeln!(out, "Map      {map}")?;
    writeln!(out, "Terrain  {:016x}", info.terrain)?;
    writeln!(out, "Opening  {:016x}", info.checksum)?;
    writeln!(out, "Seed     {}", info.seed)?;
    writeln!(out, "Turns    {}", info.turns)?;
    writeln!(out, "Fog      {}", if info.fog { "on" } else { "off" })?;
    if let Some([hull, gun]) = info.design {
        writeln!(out, "Factory  {hull:08x} + {gun:08x}")?;
    }
    writeln!(out, "Slot  Team  Role")?;
    for slot in 0..info.count {
        let team = info
            .teams
            .as_ref()
            .map_or_else(|| "-".to_string(), |t| t[usize::from(slot)].to_string());
        let role = if slot == info.host {
            "host"
        } else if info.bots & (1 << slot) != 0 {
            "bot"
        } else if info.open & (1 << slot) != 0 {
            "open"
        } else {
            "guest"
        };
        writeln!(out, "P{slot:<5}{team:<6}{role}")?;
    }
    Ok(())
}

pub(super) fn fetch(opts: &mut Options, progress: &Progress) -> Result<HostSettings> {
    let Mode::Join(addr) = &opts.mode else {
        return Err("Host settings require a guest.".into());
    };
    let info = query(addr, progress)?;
    apply(opts, &info)?;
    let slot = opts.slot.unwrap_or(info.open.trailing_zeros() as u8);
    if slot >= info.count || info.open & (1 << slot) == 0 {
        return Err(format!("Guest slot {slot} is not open.").into());
    }
    opts.host_slot = Some(info.host);
    opts.slot = Some(slot);
    opts.turns = Some(info.turns);
    Ok(info)
}

pub(super) fn apply(opts: &mut Options, settings: &HostSettings) -> Result<()> {
    use moon2510::research::{Mode, Queue};
    if opts.load.is_some() || opts.recover.is_some() || !opts.bots.is_empty() {
        return Err("Use a fresh guest setup without local bots.".into());
    }
    if settings.open == 0 {
        return Err("No guest slots are currently available.".into());
    }
    // Local files are never selected by a remote name. Retain the
    // active catalogue and its capacity when using installed maps.
    match (settings.map, &opts.map) {
        (SkirmishMap::Arena, Map::Flat | Map::Arena) => opts.map = Map::Arena,
        (SkirmishMap::Flat | SkirmishMap::Basin, Map::Flat | Map::Arena) => opts.map = Map::Flat,
        (SkirmishMap::Loose, Map::Loose(_)) => {}
        (SkirmishMap::Mission, Map::Mission(..)) if !opts.builders => {}
        (SkirmishMap::Builders, Map::Mission(..)) if opts.builders => {}
        (SkirmishMap::Builders, _) => {
            return Err("Select the host map with --builders and retry.".into());
        }
        (SkirmishMap::Mission | SkirmishMap::Loose, _) => {
            return Err("Select the host map locally and retry.".into());
        }
        _ => return Err("Open a built-in skirmish map and retry.".into()),
    }
    opts.builders = matches!(settings.map, SkirmishMap::Basin | SkirmishMap::Builders);
    opts.players = Some(settings.count);
    opts.teams.clone_from(&settings.teams);
    opts.seed = Some(settings.seed);
    opts.fog = settings.fog;
    opts.factory_design = match (&opts.map, settings.design) {
        (_, None) => None,
        (Map::Mission(dir, _), Some(ids)) if opts.builders => {
            let params = crate::archive(dir)?.parameters()?;
            let design = params.ground_design_by_id(&Queue::new(2, Mode::Skirmish)?, ids)?;
            Some([design.hull.to_owned(), design.weapon.to_owned()])
        }
        _ => return Err("Unexpected factory design from host.".into()),
    };

    Ok(())
}

pub(super) fn verify(game: &Session, settings: &HostSettings) -> Result<()> {
    let terrain = terrain_id(game.world().land());
    if terrain != settings.terrain {
        return Err("Terrain differs. Select the host map locally.".into());
    }
    if !settings.matches(game) {
        return Err("Starting state differs. Check the map and game data.".into());
    }

    Ok(())
}
