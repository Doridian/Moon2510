//! Read level grids directly from one WD archive (tools/wd.py, docs/FORMATS.md).
//! Paths are lookup keys only. No files are extracted or opened by member name.

use crate::land::Land;
use crate::mission::{LandRef, Mission};
use crate::parameters::Parameters;
use crate::session::{invalid, take};
use flate2::{Decompress, FlushDecompress, Status};
use std::borrow::Cow;
use std::collections::BTreeSet;
use std::io::{Error, ErrorKind, Result};
use std::ops::Range;

const TAG: &[u8; 3] = b"\xff\xa1\xd0";
const MAGIC: u32 = u32::from_le_bytes(*b"WD\0\x02");
const COMPRESSED: u8 = 1;
const NAME: u8 = 8;
const VALUE: u8 = 16;
const ID: u8 = 32;
const EXTERNAL: u8 = 64;

// A string takes at most 256 bytes including its length. A directory has a
// 16-bit count, with at most three strings and 33 fixed bytes per member.
const MAX_HEADER: usize = 4 + 256 + 4 + 16 + 256;
const MAX_DIRECTORY: usize = 10 + u16::MAX as usize * (3 * 256 + 33);
// The five 256 × 256 grids occupy at most 448 KiB. Leave room for names.
const MAX_LAND: usize = 1024 * 1024;
// Missions contain a variable number of text records. Limit decoded bytes
// even if the directory claims a larger allocation is needed.
const MAX_MISSION: usize = 16 * 1024 * 1024;

pub struct Archive {
    bytes: Vec<u8>,
    levels: Vec<Member>,
    missions: Vec<Member>,
    parameters: Vec<Member>,
    tile_sets: Vec<Member>,
    textures: Vec<Member>,
}

struct Member {
    path: String,
    stored: Range<usize>,
    compressed: bool,
    size: usize,
    value: u32,
    id: Option<[u8; 16]>,
}

// The header has no stored length. Stop at its zlib end marker and report
// exactly how many input bytes that consumed. Never trust the advertised size.
fn inflate(input: &[u8], limit: usize) -> Result<(Vec<u8>, usize)> {
    let mut z = Decompress::new(true);
    let mut output = Vec::new();
    let mut buf = [0; 8192];
    loop {
        let start = z.total_in() as usize;
        let status = z
            .decompress(&input[start..], &mut buf, FlushDecompress::None)
            .map_err(|_| invalid("bad WD zlib stream"))?;
        let end = z.total_in() as usize;
        let produced = z.total_out() as usize - output.len();
        if produced > limit - output.len() {
            return Err(invalid("WD stream exceeds its size limit"));
        }
        output.extend_from_slice(&buf[..produced]);
        if status == Status::StreamEnd {
            return Ok((output, end));
        }
        if start == end && produced == 0 {
            return Err(invalid("incomplete WD zlib stream"));
        }
    }
}

fn unpack(input: &[u8], compressed: bool, limit: usize) -> Result<Cow<'_, [u8]>> {
    if compressed {
        let (out, used) = inflate(input, limit)?;
        if used != input.len() {
            return Err(invalid("extra bytes after WD zlib stream"));
        }
        Ok(Cow::Owned(out))
    } else if input.len() <= limit {
        Ok(Cow::Borrowed(input))
    } else {
        Err(invalid("oversized WD data"))
    }
}

struct Reader<'a>(&'a [u8]);

impl<'a> Reader<'a> {
    fn array<const N: usize>(&mut self) -> Result<[u8; N]> {
        take(&mut self.0)
    }

    fn byte(&mut self) -> Result<u8> {
        Ok(self.array::<1>()?[0])
    }

    fn word(&mut self) -> Result<u32> {
        Ok(u32::from_le_bytes(self.array()?))
    }

    fn string(&mut self) -> Result<&'a [u8]> {
        let n = usize::from(self.byte()?);
        let (bytes, rest) = self
            .0
            .split_at_checked(n)
            .ok_or_else(|| invalid("truncated WD string"))?;
        self.0 = rest;
        Ok(bytes)
    }

    // Same optional fields in the header and directory.
    fn metadata(&mut self, flags: u8) -> Result<(u32, Option<[u8; 16]>)> {
        if flags & NAME != 0 {
            self.string()?;
        }
        let value = if flags & VALUE != 0 { self.word()? } else { 0 };
        let id = if flags & ID != 0 {
            Some(self.array()?)
        } else {
            None
        };
        if flags & EXTERNAL != 0 {
            self.string()?;
        }
        Ok((value, id))
    }
}

fn header(bytes: &[u8]) -> Result<(usize, bool)> {
    if bytes.starts_with(TAG) {
        return Ok((read_header(bytes, false)?, false));
    }
    let (out, used) = inflate(bytes, MAX_HEADER)?;
    if read_header(&out, true)? != out.len() {
        return Err(invalid("extra bytes in WD header"));
    }
    Ok((used, true))
}

fn read_header(bytes: &[u8], compressed: bool) -> Result<usize> {
    let mut header = Reader(bytes);
    if header.array::<3>()? != *TAG {
        return Err(invalid("missing WD tag"));
    }
    let flags = header.byte()?;
    if (flags & COMPRESSED != 0) != compressed || header.metadata(flags)?.0 != MAGIC {
        return Err(invalid("invalid WD header"));
    }
    Ok(bytes.len() - header.0.len())
}

impl Archive {
    /// Validate the directory now and inflate each selected level on demand.
    /// References to members held by other archives are skipped.
    pub fn parse(bytes: Vec<u8>) -> Result<Self> {
        let (body, trailer) = bytes
            .split_last_chunk()
            .ok_or_else(|| invalid("missing WD trailer"))?;
        let back = u32::from_le_bytes(*trailer) as usize;
        let start = bytes
            .len()
            .checked_sub(back)
            .ok_or_else(|| invalid("WD directory outside file"))?;
        let (members_start, compressed) = header(body)?;
        if start < members_start || start > body.len() {
            return Err(invalid("invalid WD directory offset"));
        }
        let data = unpack(&body[start..], compressed, MAX_DIRECTORY)?;
        let mut dir = Reader(&data);
        let _stamp = dir.array::<8>()?;
        let count = u16::from_le_bytes(dir.array()?);
        let mut levels = Vec::new();
        let mut missions = Vec::new();
        let mut parameters = Vec::new();
        let mut tile_sets = Vec::new();
        let mut textures = Vec::new();
        let mut seen = BTreeSet::new();
        for _ in 0..count {
            let path = dir.string()?;
            let flags = dir.byte()?;
            let offset = dir.word()? as usize;
            let stored = dir.word()? as usize;
            let size = dir.word()? as usize;
            let (value, id) = dir.metadata(flags)?;
            if flags & EXTERNAL != 0 {
                continue;
            }
            let compressed = flags & COMPRESSED != 0;
            if offset < members_start || offset > start || stored > start - offset {
                return Err(invalid("WD member outside data area"));
            }
            if !compressed && stored != size {
                return Err(invalid("inconsistent raw WD member size"));
            }
            let terrain = path.get(..9).is_some_and(|p| {
                p.eq_ignore_ascii_case(b"terrains\\") || p.eq_ignore_ascii_case(b"terrains/")
            });
            let (members, limit) = match path.last_chunk::<4>() {
                Some(ext)
                    if terrain
                        && ext.eq_ignore_ascii_case(b".dat")
                        && !path[9..].eq_ignore_ascii_case(b"terrains.dat") =>
                {
                    (&mut tile_sets, 64 * 1024)
                }
                Some(ext) if terrain && ext.eq_ignore_ascii_case(b".tex") => {
                    (&mut textures, 32 * 1024 * 1024)
                }
                Some(ext) if ext.eq_ignore_ascii_case(b".lnd") => (&mut levels, MAX_LAND),
                Some(ext) if ext.eq_ignore_ascii_case(b".mis") => (&mut missions, MAX_MISSION),
                Some(ext) if ext.eq_ignore_ascii_case(b".par") => {
                    (&mut parameters, 16 * 1024 * 1024)
                }
                _ => continue,
            };
            if size > limit {
                return Err(invalid("oversized WD level member"));
            }
            // Preserve every legacy filename byte as in tools/wd.py. Within
            // one archive all stamps tie, so the first copy of a path wins.
            let path = path
                .iter()
                .copied()
                .map(char::from)
                .collect::<String>()
                .replace('/', "\\");
            if seen.insert(path.to_ascii_lowercase()) {
                members.push(Member {
                    path,
                    stored: offset..offset + stored,
                    compressed,
                    size,
                    value,
                    id,
                });
            }
        }
        if !dir.0.is_empty() {
            return Err(invalid("extra bytes in WD directory"));
        }
        Ok(Self {
            bytes,
            levels,
            missions,
            parameters,
            tile_sets,
            textures,
        })
    }

    /// Local .lnd paths in directory order.
    pub fn levels(&self) -> impl Iterator<Item = &str> {
        self.levels.iter().map(|member| member.path.as_str())
    }

    /// Accept a full archive path or an unambiguous basename, optionally
    /// without the extension. ASCII case folding is independent of locale.
    pub fn land(&self, name: &str) -> Result<Land> {
        self.read_land(Self::find(&self.levels, name, ".lnd")?)
    }

    /// The game object table for this specific archive. Do not silently
    /// fall back to a different edition when the named entry is absent.
    pub fn parameters(&self) -> Result<Parameters> {
        let member = Self::find(&self.parameters, "Parameters/Earth2150.par", ".par")?;
        Parameters::parse(&self.contents(member)?)
    }

    pub fn missions(&self) -> impl Iterator<Item = &str> {
        self.missions.iter().map(|member| member.path.as_str())
    }

    /// Resolve the artwork separately so headless peers need only the level.
    pub fn terrain_dat(&self, id: [u8; 16]) -> Result<(u32, Vec<u8>)> {
        let mut matches = self.tile_sets.iter().filter(|m| m.id == Some(id));
        let member = matches
            .next()
            .ok_or_else(|| Error::new(ErrorKind::NotFound, "tile set ID absent from WD archive"))?;
        if matches.next().is_some() {
            return Err(invalid("ambiguous tile set ID"));
        }
        Ok((member.value, self.contents(member)?.into_owned()))
    }

    pub fn terrain_dat_by_name(&self, name: &str) -> Result<(u32, Vec<u8>)> {
        let member = Self::find(&self.tile_sets, &format!("Terrains\\{name}"), ".dat")?;
        Ok((member.value, self.contents(member)?.into_owned()))
    }

    pub fn terrain_tex(&self, name: &str) -> Result<Vec<u8>> {
        let member = Self::find(&self.textures, &format!("Terrains\\{name}"), ".tex")?;
        Ok(self.contents(member)?.into_owned())
    }

    /// A v7 mission selects terrain by ID even if filenames happen to match.
    /// A v6 mission refers to a name in the Levels directory.
    pub fn mission(&self, name: &str) -> Result<(Mission, Land)> {
        let member = Self::find(&self.missions, name, ".mis")?;
        let mission = Mission::parse(&self.contents(member)?, Some(member.value))?;
        let level = match mission.land_ref() {
            LandRef::Name(stem) => {
                Self::find(&self.levels, &format!("Levels\\{stem}.lnd"), ".lnd")?
            }
            LandRef::Id(id) => {
                let mut matched = self.levels.iter().filter(|m| m.id.as_ref() == Some(id));
                let level = matched.next().ok_or_else(|| {
                    Error::new(
                        ErrorKind::NotFound,
                        "mission terrain ID absent from WD archive",
                    )
                })?;
                if matched.next().is_some() {
                    return Err(invalid("ambiguous mission terrain ID"));
                }
                level
            }
        };
        let land = self.read_land(level)?;
        mission.validate_land(&land)?;
        Ok((mission, land))
    }

    fn find<'a>(members: &'a [Member], name: &str, extension: &str) -> Result<&'a Member> {
        let mut key = name.replace('/', "\\").to_ascii_lowercase();
        if !key.ends_with(extension) {
            key.push_str(extension);
        }
        let full = key.contains('\\');
        let mut matches = members.iter().filter(|member| {
            let path = &member.path;
            let target = if full {
                path.as_str()
            } else {
                path.rsplit('\\').next().unwrap_or(path)
            };
            target.eq_ignore_ascii_case(&key)
        });
        let member = matches.next().ok_or_else(|| {
            Error::new(
                ErrorKind::NotFound,
                format!("{name} absent from WD archive"),
            )
        })?;
        if matches.next().is_some() {
            return Err(Error::new(
                ErrorKind::InvalidInput,
                "ambiguous level name, supply its archive path",
            ));
        }
        Ok(member)
    }

    fn contents(&self, member: &Member) -> Result<Cow<'_, [u8]>> {
        let bytes = unpack(
            &self.bytes[member.stored.clone()],
            member.compressed,
            member.size,
        )?;
        if bytes.len() != member.size {
            return Err(invalid("incorrect WD member size"));
        }
        Ok(bytes)
    }

    fn read_land(&self, member: &Member) -> Result<Land> {
        Land::parse(&self.contents(member)?, Some(member.value))
            .map_err(|e| Error::new(ErrorKind::InvalidData, e))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use flate2::{Compression, write::ZlibEncoder};
    use std::io::Write;

    fn pack(bytes: Vec<u8>, compressed: bool) -> Vec<u8> {
        if !compressed {
            return bytes;
        }
        let mut encoder = ZlibEncoder::new(Vec::new(), Compression::fast());
        encoder.write_all(&bytes).unwrap();
        encoder.finish().unwrap()
    }

    // A level larger than an inflate buffer. Use v3 for entries with no
    // metadata value and v4 when the directory carries the file marker.
    fn fixture(compressed: bool, entries: &[(&str, u8)]) -> Vec<u8> {
        let mut header = TAG.to_vec();
        header.push(VALUE | ID | u8::from(compressed));
        header.extend(b"WD\0\x02");
        header.extend([0; 16]);
        let mut bytes = pack(header, compressed);
        let mut dir = vec![0; 8];
        dir.extend((entries.len() as u16).to_le_bytes());
        for &(path, flags) in entries {
            let mission = path.ends_with(".mis");
            let level = if mission {
                crate::mission::tests::fixture(flags & VALUE != 0)
            } else {
                let mut grid = Vec::new();
                if flags & VALUE == 0 {
                    grid.extend(b"LD\0\x03");
                }
                for value in [32_u32, 64, 2, 0] {
                    grid.extend(value.to_le_bytes());
                }
                grid.extend(vec![0; if flags & VALUE == 0 { 4 } else { 16 }]);
                grid.extend(vec![0; 32 * 64 * 7 + 4]);
                grid
            };
            let size = level.len() as u32;
            let stored = pack(level, flags & COMPRESSED != 0);
            dir.push(path.len() as u8);
            dir.extend(path.as_bytes());
            dir.push(flags);
            dir.extend((bytes.len() as u32).to_le_bytes());
            dir.extend((stored.len() as u32).to_le_bytes());
            dir.extend(size.to_le_bytes());
            if flags & NAME != 0 {
                dir.extend(b"\x03abc");
            }
            if flags & VALUE != 0 {
                dir.extend(if mission { b"MD\0\x07" } else { b"LD\0\x04" });
            }
            if flags & ID != 0 {
                dir.extend([7; 16]);
            }
            if flags & EXTERNAL != 0 {
                dir.extend(b"\x04b.wd");
            } else {
                bytes.extend(stored);
            }
        }
        let dir = pack(dir, compressed);
        let back = dir.len() as u32 + 4;
        bytes.extend(dir);
        bytes.extend(back.to_le_bytes());
        bytes
    }

    #[test]
    fn reads_mixed_entries_from_raw_and_compressed_archives() {
        for compressed in [false, true] {
            let data = fixture(
                compressed,
                &[
                    ("Levels\\A.lnd", VALUE | NAME | ID | COMPRESSED),
                    ("levels/a.LND", 0), // first wins
                    ("b.mis", 0),
                    ("linked.lnd", EXTERNAL),
                    ("Levels\\B.LND", 0),
                ],
            );
            let archive = Archive::parse(data).unwrap();
            assert_eq!(
                archive.levels().collect::<Vec<_>>(),
                ["Levels\\A.lnd", "Levels\\B.LND"]
            );
            let a = archive.land("a").unwrap();
            assert_eq!((a.width(), a.height(), a.border()), (32, 64, 2));
            let b = archive.land("levels/b.lnd").unwrap();
            assert_eq!(b.points(), a.points());
            assert_eq!(a.tiles_id(), Some([0; 16]));
            assert_eq!(b.tiles_id(), None);
            assert_eq!(
                archive.land("linked").unwrap_err().kind(),
                ErrorKind::NotFound
            );
        }
    }

    #[test]
    fn mission_uses_the_declared_level_name_or_id() {
        let data = fixture(
            true,
            &[
                ("Levels\\A.lnd", VALUE | ID | COMPRESSED),
                ("Levels\\B.mis", VALUE | COMPRESSED),
                ("Levels\\C.mis", 0),
            ],
        );
        let archive = Archive::parse(data).unwrap();
        assert_eq!(
            archive.missions().collect::<Vec<_>>(),
            ["Levels\\B.mis", "Levels\\C.mis"]
        );
        for name in ["b", "levels/c.MIS"] {
            let (mission, land) = archive.mission(name).unwrap();
            assert_eq!(mission.starts().len(), 2);
            assert_eq!(land, archive.land("a").unwrap());
        }
        let no_id = fixture(false, &[("Levels/A.lnd", VALUE), ("Levels/A.mis", VALUE)]);
        assert_eq!(
            Archive::parse(no_id)
                .unwrap()
                .mission("A")
                .unwrap_err()
                .kind(),
            ErrorKind::NotFound
        );
    }

    #[test]
    fn terrain_artwork_uses_only_local_tile_sets_and_textures() {
        let data = fixture(
            true,
            &[
                ("Terrains/X.dat", ID | COMPRESSED),
                ("Terrains/Terrains.dat", ID),
                ("Terrains/X.tex", 0),
                ("Other/Y.tex", 0),
            ],
        );
        let a = Archive::parse(data).unwrap();
        assert_eq!(
            a.terrain_dat([7; 16]).unwrap(),
            a.terrain_dat_by_name("x").unwrap()
        );
        assert_eq!(
            a.terrain_dat([7; 16]).unwrap().1,
            a.terrain_tex("x").unwrap()
        );
        assert!(a.terrain_tex("Y").is_err());
        assert!(a.terrain_dat([0; 16]).is_err());
        let duplicate = fixture(false, &[("Terrains/A.dat", ID), ("Terrains/B.dat", ID)]);
        assert!(
            Archive::parse(duplicate)
                .unwrap()
                .terrain_dat([7; 16])
                .is_err()
        );
    }

    #[test]
    fn ambiguous_basename_requires_a_path() {
        let archive =
            Archive::parse(fixture(true, &[("Maps/X.lnd", 0), ("Levels/X.lnd", 0)])).unwrap();
        assert_eq!(
            archive.land("x.lnd").unwrap_err().kind(),
            ErrorKind::InvalidInput
        );
        assert!(archive.land("Maps/X").is_ok());
    }

    #[test]
    fn rejects_bad_offsets_counts_and_sizes() {
        let data = fixture(false, &[("x.lnd", COMPRESSED)]);
        let end = data.len();
        let back = u32::from_le_bytes(*data.last_chunk().unwrap()) as usize;
        let dir = end - back;
        let offset = dir + 10 + 1 + 5 + 1;
        for (at, value) in [
            (end - 4, u32::MAX),
            (end - 4, 3),
            (offset, 0),
            (offset, dir as u32),
            (offset + 4, u32::MAX),
            (offset + 8, MAX_LAND as u32 + 1),
        ] {
            let mut bad = data.clone();
            bad[at..at + 4].copy_from_slice(&value.to_le_bytes());
            assert!(Archive::parse(bad).is_err());
        }
        for count in [0, 2] {
            let mut bad = data.clone();
            bad[dir + 8] = count;
            assert!(Archive::parse(bad).is_err());
        }
        for size in [1_u32, MAX_LAND as u32] {
            let mut bad = data.clone();
            bad[offset + 8..offset + 12].copy_from_slice(&size.to_le_bytes());
            assert!(Archive::parse(bad).unwrap().land("x").is_err());
        }
    }

    #[test]
    fn requires_exactly_one_complete_zlib_stream() {
        let mut stream = pack(vec![0; 8192], true);
        for i in 0..stream.len() {
            assert!(unpack(&stream[..i], true, 8192).is_err());
        }
        assert_eq!(unpack(&stream, true, 8192).unwrap().len(), 8192);
        assert!(unpack(&stream, true, 8191).is_err());
        stream.push(0);
        assert!(unpack(&stream, true, 8192).is_err());
    }
}
