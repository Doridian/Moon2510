//! Previews describe a fresh opening or a shared save. Files, paths and
//! control choices are always local. Only a later join requests a seat.
use crate::{Map, Mode, Progress, Result, options::Options};
use moon2510::peer::{HostSettings, SkirmishMap, query_settings};
use moon2510::session::{Session, terrain_id};
use std::io::{self, Write};
use std::net::{TcpStream, ToSocketAddrs};
use std::time::Duration;

#[cfg(test)]
mod tests;

#[derive(Clone, Copy, Eq, PartialEq)]
pub(super) enum Source {
    Manual,
    Query,
    // Host-controlled machines seen during setup, never local bot orders.
    Preview { bots: u16 },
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
        SkirmishMap::Placements => "installed placements",
    };
    writeln!(out, "Map      {map}")?;
    writeln!(out, "Terrain  {:016x}", info.terrain)?;
    writeln!(out, "Opening  {:016x}", info.checksum)?;
    if let Some(tick) = info.saved_tick {
        writeln!(out, "Saved tick  {tick}")?;
    } else {
        writeln!(out, "Seed     {}", info.seed)?;
    }
    if info.turns == crate::options::NO_LIMIT {
        writeln!(out, "Turns    no limit")?;
    } else {
        writeln!(out, "Turns    {}", info.turns)?;
    }
    if info.funds != 0 {
        writeln!(out, "Credits  {}", info.funds)?;
    }
    writeln!(out, "Fog      {}", if info.fog { "on" } else { "off" })?;
    if let Some([hull, gun]) = info.design {
        writeln!(out, "Factory  {hull:08x} + {gun:08x}")?;
        if info.factory_slots != 0 {
            let slots = (0..info.count)
                .filter(|&s| info.factory_slots & (1 << s) != 0)
                .map(|s| format!("P{s}"))
                .collect::<Vec<_>>()
                .join(", ");
            if info.saved_tick.is_some() {
                writeln!(out, "Initial  {slots} (lines may have changed)")?;
            } else {
                writeln!(out, "Used by  {slots} (other slots use the default)")?;
            }
        }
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
    let slot = match opts.slot {
        Some(id) => id,
        None if info.open == 0 => return Err("No guest slots are currently available.".into()),
        None => info.open.trailing_zeros() as u8,
    };
    if slot >= info.count || info.open & (1 << slot) == 0 {
        return Err(format!("Guest slot {slot} is not open.").into());
    }
    if opts.load.is_some() || info.saved_tick.is_some() {
        apply_saved(opts, &info)?;
    } else if let Map::Browse(path) = &opts.map {
        check_variant(opts, &info)?;
        progress.update(|s| s.message = "Finding local skirmish map".into())?;
        let maps = catalog(path, opts.builders, opts.placements.as_deref(), progress)?;
        let (_, matched, _) = locate(opts, &info, &maps, None, progress)?;
        *opts = matched;
    } else {
        apply(opts, &info)?;
    }
    opts.host_slot = Some(info.host);
    opts.slot = Some(slot);
    opts.turns = Some(info.turns);
    Ok(info)
}

// Keep the local save authoritative. Input::for_match reads it once,
// resolves --browse by its terrain ID and verifies it before admission.
fn apply_saved(opts: &mut Options, info: &HostSettings) -> Result<()> {
    if opts.load.is_none() {
        return Err("Host is resuming a saved game. Supply --load with the same save.".into());
    }
    if info.saved_tick.is_none() {
        return Err("Host is starting a fresh game. Omit --load.".into());
    }
    check_placements(opts, info)?;
    match (&opts.map, info.map) {
        (Map::Flat, SkirmishMap::Arena) => opts.map = Map::Arena,
        (Map::Flat, SkirmishMap::Basin) => opts.builders = true,
        (Map::Flat, SkirmishMap::Flat) => {}
        // A checkpoint supplies the starts and units. The two sides can
        // resolve its terrain from different containers. Restore and verify
        // still compare the terrain ID and the complete saved opening.
        (Map::Loose(_), SkirmishMap::Loose | SkirmishMap::Mission)
        | (Map::Mission(..) | Map::Browse(_), SkirmishMap::Loose)
            if !opts.builders => {}
        (Map::Mission(..) | Map::Browse(_), _) => check_variant(opts, info)?,
        _ => return Err("Select the host map locally for the shared save.".into()),
    }
    Ok(())
}

pub(super) fn apply(opts: &mut Options, settings: &HostSettings) -> Result<()> {
    use moon2510::research::{Mode, Queue};
    if settings.saved_tick.is_some() {
        return Err("Host is resuming a saved game. Supply --load with the same save.".into());
    }
    if opts.load.is_some() || opts.recover.is_some() || !opts.bots.is_empty() {
        return Err("Use a fresh guest setup without local bots.".into());
    }
    if settings.open == 0 {
        return Err("No guest slots are currently available.".into());
    }
    check_placements(opts, settings)?;
    // Local files are never selected by a remote name. Retain the
    // active catalogue and its capacity when using installed maps.
    match (settings.map, &opts.map) {
        (SkirmishMap::Arena, Map::Flat | Map::Arena) => opts.map = Map::Arena,
        (SkirmishMap::Flat | SkirmishMap::Basin, Map::Flat | Map::Arena) => opts.map = Map::Flat,
        (SkirmishMap::Loose, Map::Loose(_)) => {}
        (SkirmishMap::Mission | SkirmishMap::Placements, Map::Mission(..)) if !opts.builders => {}
        (SkirmishMap::Builders, Map::Mission(..)) if opts.builders => {}
        (SkirmishMap::Builders, _) => {
            return Err("Select the host map with --builders and retry.".into());
        }
        (SkirmishMap::Mission | SkirmishMap::Placements | SkirmishMap::Loose, _) => {
            return Err("Select the host map locally and retry.".into());
        }
        _ => return Err("Open a built-in skirmish map and retry.".into()),
    }
    opts.builders = matches!(settings.map, SkirmishMap::Basin | SkirmishMap::Builders);
    opts.players = Some(settings.count);
    // Setup previews the new roster locally before adopting the host's
    // network seats. Keep the local controller only if it still exists.
    opts.host_slot = opts.host_slot.filter(|&slot| slot < settings.count);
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
    opts.factory_slots = settings.factory_slots;
    opts.credits = (settings.funds != 0).then_some(settings.funds);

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

/// Local names never leave the machine. Terrain can be shared by missions
/// with different start markers, so a matching ID only narrows the search.
pub(crate) struct Entry {
    pub(crate) name: String,
    pub(crate) capacity: u8,
    pub(crate) terrain: u64,
}

pub(crate) fn catalog(
    dir: &std::path::Path,
    builders: bool,
    placements: Option<&str>,
    progress: &Progress,
) -> Result<Vec<Entry>> {
    let data = crate::archive(dir)?;
    let params = if let Some(path) = placements {
        Some(crate::archive(path)?.parameters()?)
    } else {
        None
    };
    let mut entries = Vec::new();
    for name in data.missions() {
        progress.check()?;
        if name
            .rsplit(['/', '\\'])
            .next()
            .unwrap_or(name)
            .starts_with('!')
        {
            continue;
        }
        let Ok((mission, land)) = data.mission(name) else {
            continue;
        };
        let terrain = terrain_id(&land);
        let capacity = if let Some(params) = &params {
            // A marker does not guarantee a deployable vehicle or factory.
            let Ok(roster) = crate::Deployment::read(land, &mission, params, 0) else {
                continue;
            };
            roster.slots().len().min(16) as u8
        } else if builders {
            // Installed builders use perimeter preferences after the last
            // marker. Preparing the opening checks the actual building sites.
            16
        } else {
            mission.starts().len().min(16) as u8
        };
        if capacity >= 2 {
            entries.push(Entry {
                name: name.to_owned(),
                capacity,
                terrain,
            });
        }
    }
    entries.sort_by_cached_key(|m| (m.name.to_ascii_lowercase(), m.name.clone()));
    Ok(entries)
}

fn check_placements(opts: &Options, info: &HostSettings) -> Result<()> {
    match (info.map, opts.placements.is_some()) {
        (SkirmishMap::Placements, true) if !opts.builders => Ok(()),
        (SkirmishMap::Placements, _) => Err(
            "Host uses placed units. Supply --placements PARAMS with --browse or --mission.".into(),
        ),
        (_, true) => Err("Host does not use placed units. Omit --placements and retry.".into()),
        _ => Ok(()),
    }
}

fn check_variant(opts: &Options, info: &HostSettings) -> Result<()> {
    check_placements(opts, info)?;
    match info.map {
        SkirmishMap::Mission | SkirmishMap::Placements if !opts.builders => Ok(()),
        SkirmishMap::Builders if opts.builders => Ok(()),
        SkirmishMap::Mission => Err("Host uses standard units. Omit --builders and retry.".into()),
        SkirmishMap::Builders => Err("Host uses construction. Add --builders and retry.".into()),
        _ => Err("The host is not using an installed map. Omit --browse.".into()),
    }
}

pub(crate) fn locate(
    local: &Options,
    info: &HostSettings,
    entries: &[Entry],
    current: Option<usize>,
    progress: &Progress,
) -> Result<(usize, Options, Session)> {
    check_variant(local, info)?;
    let dir = match &local.map {
        Map::Browse(path) => path.to_str().ok_or("Invalid archive path")?,
        Map::Mission(path, _) => path,
        _ => return Err("Select a local map archive.".into()),
    };
    let mut mismatch = None;
    // Keep the visible map if the exact opening matches. Otherwise
    // consider each eligible local name once in stable catalogue order.
    let candidates = current
        .into_iter()
        .chain((0..entries.len()).filter(|&i| Some(i) != current));
    for i in candidates {
        progress.check()?;
        let Some(entry) = entries.get(i) else {
            continue;
        };
        if entry.terrain != info.terrain || entry.capacity < info.count {
            continue;
        }
        let mut opts = local.clone();
        opts.map = Map::Mission(dir.to_owned(), entry.name.clone());
        apply(&mut opts, info)?;
        let mut preview = opts.clone();
        preview.mode = Mode::Demo;
        preview.settings = Source::Manual;
        preview.record = None;
        preview.autosave = None;
        preview.save = None;
        preview.setup = false;
        preview.window = false;
        let opening = crate::prepare(preview).and_then(|prepared| {
            verify(&prepared.state.game, info)?;
            Ok(prepared.state.game)
        });
        match opening {
            Ok(game) => return Ok((i, opts, game)),
            Err(error) => mismatch = Some(error),
        }
    }
    Err(mismatch
        .unwrap_or_else(|| "No local skirmish map matches the host terrain and roster.".into()))
}
