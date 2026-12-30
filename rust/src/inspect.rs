//! Read-only verification of game files. Only the checked opening header
//! is used to locate terrain. Print a result after verifying the entire file.
use crate::{Land, Map, Progress, Result, Session, host_settings, terrain_id};
use moon2510::peer::{MAX_RECOVERY, Recovery};
use moon2510::replay::{self, MAX_SAVE};
use moon2510::session::{RULES, SaveHeader};
use std::fs::File;
use std::io::{self, BufReader, Read, Seek, Write};

const USAGE: &str = "inspect FILE [--browse WDFILES | --mission WDFILES NAME | --land FILE]";

enum Input {
    Save(Vec<u8>),
    Recording(BufReader<File>),
    Recovery(Vec<u8>),
}

impl Input {
    fn open(path: &str) -> Result<Self> {
        let mut file = File::open(path)?;
        let mut tag = [0; 4];
        file.read_exact(&mut tag)?;
        file.rewind()?;
        match &tag {
            b"M25S" => Ok(Self::Save(crate::read_limited(
                file,
                path.as_ref(),
                MAX_SAVE,
            )?)),
            b"M25B" => Ok(Self::Recovery(crate::read_limited(
                file,
                path.as_ref(),
                MAX_RECOVERY,
            )?)),
            b"M25R" => Ok(Self::Recording(BufReader::new(file))),
            _ => Err("Expected a Rust save, recording or recovery file".into()),
        }
    }

    fn header(&mut self) -> io::Result<SaveHeader> {
        match self {
            Self::Save(bytes) => SaveHeader::read(bytes),
            Self::Recovery(bytes) => Recovery::header(bytes),
            Self::Recording(reader) => {
                let header = replay::header(&mut *reader)?;
                reader.rewind()?;
                Ok(header)
            }
        }
    }

    fn verify(self, land: Land) -> io::Result<(&'static str, Session)> {
        match self {
            Self::Save(bytes) => Ok(("save", Session::restore(land, &bytes)?)),
            Self::Recovery(bytes) => {
                Ok(("recovery", Recovery::decode(land, &bytes)?.into_latest()))
            }
            Self::Recording(reader) => Ok(("recording", replay::play(land, reader, |_| {})?)),
        }
    }
}

fn terrain(id: u64, map: Option<Map>) -> Result<(Map, Land, String)> {
    let map = match map {
        Some(Map::Browse(dir)) => {
            // A checkpoint already contains all units and starts. Multiple
            // missions on the same terrain need no opening reconstruction.
            let maps = host_settings::catalog(&dir, true, &Progress::default())?;
            let found = maps
                .into_iter()
                .find(|entry| entry.terrain == id)
                .ok_or_else(|| {
                    format!("No skirmish map with terrain {id:016x}. Try --mission or --land.")
                })?;
            Map::Mission(
                dir.to_str().ok_or("Invalid archive path")?.to_owned(),
                found.name,
            )
        }
        Some(map) => map,
        None => {
            for (map, land, name) in [
                (Map::Arena, Land::arena(), "Arena"),
                (Map::Flat, Land::basin(), "Basin"),
                (Map::Flat, Land::flat(32, 16)?, "Flat"),
            ] {
                if terrain_id(&land) == id {
                    return Ok((map, land, name.to_owned()));
                }
            }
            return Err(format!(
                "Terrain {id:016x} needs --browse WDFILES, --mission WDFILES NAME or --land FILE"
            )
            .into());
        }
    };
    let label = match &map {
        Map::Mission(_, name) | Map::Loose(name) => name.escape_default().to_string(),
        _ => return Err(USAGE.into()),
    };
    let (land, _) = crate::terrain(map.clone())?;
    Ok((map, land, label))
}

pub(super) fn run(args: impl Iterator<Item = String>) -> Result<()> {
    let args: Vec<String> = args.collect();
    let (path, flags) = args.split_first().ok_or(USAGE)?;
    let map = match flags {
        [] => None,
        [flag, dir] if flag == "--browse" => Some(Map::Browse(dir.into())),
        [flag, file] if flag == "--land" => Some(Map::Loose(file.clone())),
        [flag, dir, name] if flag == "--mission" => Some(Map::Mission(dir.clone(), name.clone())),
        _ => return Err(USAGE.into()),
    };
    let mut input = Input::open(path)?;
    let header = input.header()?;
    if header.rules != RULES {
        return Err(format!(
            "incompatible simulation rules (file {}, client {RULES})",
            header.rules
        )
        .into());
    }
    let (map, land, label) = terrain(header.terrain, map)?;
    let (kind, game) = input.verify(land)?;
    crate::validate_builder_checkpoint(&map, &game)?;
    let save = game.save();
    let state = u64::from_le_bytes(*save.last_chunk().expect("save ends in a checksum"));
    let mut out = io::stdout().lock();
    writeln!(out, "Kind    {kind}")?;
    writeln!(out, "Rules   {RULES}")?;
    writeln!(out, "Terrain {:016x}", header.terrain)?;
    writeln!(out, "Source  {label}")?;
    writeln!(out, "Players {}", game.next_sequences().len())?;
    writeln!(out, "Turn    {}", game.next_turn().0)?;
    writeln!(out, "Tick    {}", game.world().tick())?;
    writeln!(out, "State   {state:016x}")?;
    Ok(())
}
