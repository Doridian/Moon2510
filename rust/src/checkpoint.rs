//! Locate terrain from a checked file header. Keep the same bytes or
//! open recording for full verification, including through graphical setup.
use crate::{Map, Mode, Progress, Result, host_settings, options::Options};
use moon2510::peer::{MAX_RECOVERY, Recovery};
use moon2510::replay::{self, MAX_SAVE};
use moon2510::session::{RULES, SaveHeader, terrain_id};
use std::fs::File;
use std::io::{self, BufReader, Read, Seek};
use std::path::Path;

pub(super) enum Input {
    Save(Vec<u8>),
    Recording(BufReader<File>),
    Recovery(Vec<u8>),
}

impl Input {
    pub(super) fn open(path: &str) -> Result<Self> {
        Self::from_file(path, File::open(path)?)
    }

    pub(super) fn from_file(path: &str, mut file: File) -> Result<Self> {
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

    pub(super) fn checked_header(&mut self) -> Result<SaveHeader> {
        let header = self.header()?;
        if header.rules != RULES {
            return Err(format!(
                "incompatible simulation rules (file {}, client {RULES})",
                header.rules
            )
            .into());
        }

        Ok(header)
    }

    pub(super) fn for_match(opts: &mut Options, progress: &Progress) -> Result<Option<Self>> {
        let mut input = if let Some(path) = &opts.recover {
            Self::Recovery(crate::read_file(path, MAX_RECOVERY)?)
        } else if let Mode::Replay(path) = &opts.mode {
            Self::Recording(BufReader::new(File::open(path)?))
        } else if let Some(path) = &opts.load {
            Self::Save(crate::read_file(path, MAX_SAVE)?)
        } else {
            return Ok(None);
        };
        if let Map::Browse(dir) = &opts.map {
            let id = input.checked_header()?.terrain;
            opts.map = locate(dir, id, progress)?;
        } else if opts.match_builtin {
            let id = input.checked_header()?.terrain;
            if id == terrain_id(&crate::terrain(Map::Flat)?.0) {
                opts.map = Map::Flat;
            }
        }
        Ok(Some(input))
    }
}

pub(super) fn locate(dir: &Path, id: u64, progress: &Progress) -> Result<Map> {
    // A checkpoint already contains all units and starts. Multiple
    // missions on the same terrain need no opening reconstruction.
    let maps = host_settings::catalog(dir, true, None, progress)?;
    let found = maps
        .into_iter()
        .find(|entry| entry.terrain == id)
        .ok_or_else(|| {
            format!("No skirmish map with terrain {id:016x}. Try --mission or --land.")
        })?;
    Ok(Map::Mission(
        dir.to_str().ok_or("Invalid archive path")?.to_owned(),
        found.name,
    ))
}
