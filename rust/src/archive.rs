//! Read from one WD archive or a WDFiles overlay (tools/wd.py, docs/FORMATS.md).
//! Paths are lookup keys only. No files are extracted or opened by member name.

use crate::eco::{MAX_IMAGE, Script};
use crate::land::Land;
use crate::mission::{LandRef, Mission};
use crate::parameters::Parameters;
use crate::session::{invalid, take};
use flate2::{Decompress, FlushDecompress, Status};
use std::borrow::Cow;
use std::io::{Error, ErrorKind, Result};
use std::ops::Range;

mod interface;
mod labels;
mod library;
pub use labels::Labels;
use library::Source;

/// An index of all supported members in a WDFiles directory. The same
/// lookup API works for an isolated archive loaded with [Archive::parse].
pub type Library = Archive;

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
const MAX_EFFECT_PACK: usize = 64 * 1024;
const MAX_EFFECT_WAVE: usize = 2 * 1024 * 1024;

pub struct Archive {
    sources: Vec<Source>,
    members: Vec<Member>,
    // Named copies superseded by a newer, differently identified member
    // remain reachable by ID, but must not appear in lists or name lookup.
    displaced: Vec<Member>,
}

struct Member {
    path: String,
    extension: &'static str,
    source: usize,
    stamp: u64,
    link: Option<String>,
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
    if flags & EXTERNAL != 0 {
        header.string()?;
    }
    Ok(bytes.len() - header.0.len())
}

// Map Windows filename bytes one-to-one as in tools/wd.py.
fn path_string(bytes: &[u8]) -> String {
    bytes
        .iter()
        .copied()
        .map(char::from)
        .collect::<String>()
        .replace('/', "\\")
}

fn valid_key(key: &[u8]) -> bool {
    !key.iter().any(|b| b.is_ascii_control() || *b == b':')
        && key
            .split(|&b| matches!(b, b'/' | b'\\'))
            .all(|part| !matches!(part, b"" | b"." | b".."))
}

// Scope the index itself so an external WD link, including a GUID,
// cannot redirect a presentation asset outside its archive namespace.
fn rooted_path(path: &[u8], root: &[u8]) -> bool {
    let Some((prefix, rest)) = path.split_at_checked(root.len()) else {
        return false;
    };
    prefix.eq_ignore_ascii_case(root)
        && rest.len() > 5
        && matches!(rest[0], b'/' | b'\\')
        && valid_key(&rest[1..rest.len() - 4])
}

fn directory(
    source: usize,
    data: &[u8],
    compressed: bool,
    area: Range<usize>,
) -> Result<Vec<Member>> {
    let data = unpack(data, compressed, MAX_DIRECTORY)?;
    let mut dir = Reader(&data);
    let stamp = u64::from_le_bytes(dir.array()?);
    let count = u16::from_le_bytes(dir.array()?);
    let mut entries = Vec::new();
    for _ in 0..count {
        let path = dir.string()?;
        let flags = dir.byte()?;
        let offset = dir.word()? as usize;
        let stored = dir.word()? as usize;
        let size = dir.word()? as usize;
        let (value, id) = dir.metadata(flags)?;
        let compressed = flags & COMPRESSED != 0;
        let (link, stored) = if flags & EXTERNAL != 0 {
            (Some(path_string(dir.string()?)), 0..0)
        } else {
            if offset < area.start || offset > area.end || stored > area.end - offset {
                return Err(invalid("WD member outside data area"));
            }
            if !compressed && stored != size {
                return Err(invalid("inconsistent raw WD member size"));
            }
            (None, offset..offset + stored)
        };
        let terrain = path.get(..9).is_some_and(|p| {
            p.eq_ignore_ascii_case(b"terrains\\") || p.eq_ignore_ascii_case(b"terrains/")
        });
        let (extension, limit) = match path.last_chunk::<4>() {
            Some(ext)
                if terrain
                    && ext.eq_ignore_ascii_case(b".dat")
                    && !path[9..].eq_ignore_ascii_case(b"terrains.dat") =>
            {
                (".dat", 64 * 1024)
            }
            Some(ext)
                if (terrain
                    || path.get(..9).is_some_and(|p| {
                        p.eq_ignore_ascii_case(b"textures\\")
                            || p.eq_ignore_ascii_case(b"textures/")
                    }))
                    && ext.eq_ignore_ascii_case(b".tex") =>
            {
                (".tex", 32 * 1024 * 1024)
            }
            Some(ext) if ext.eq_ignore_ascii_case(b".wpk") && rooted_path(path, b"Sounds") => {
                (".wpk", MAX_EFFECT_PACK)
            }
            Some(ext) if ext.eq_ignore_ascii_case(b".wav") && rooted_path(path, b"Wave22kH") => {
                (".wav", MAX_EFFECT_WAVE)
            }
            Some(ext) if ext.eq_ignore_ascii_case(b".lan") => (".lan", labels::MAX_BYTES),
            Some(ext) if ext.eq_ignore_ascii_case(b".lnd") => (".lnd", MAX_LAND),
            Some(ext) if ext.eq_ignore_ascii_case(b".msh") => (".msh", 16 * 1024 * 1024),
            Some(ext) if ext.eq_ignore_ascii_case(b".mis") => (".mis", MAX_MISSION),
            Some(ext) if ext.eq_ignore_ascii_case(b".par") => (".par", 16 * 1024 * 1024),
            _ if path
                .last_chunk::<6>()
                .is_some_and(|ext| ext.eq_ignore_ascii_case(b".ecomp")) =>
            {
                (".ecomp", MAX_IMAGE)
            }
            Some(ext) if rooted_path(path, b"Interface") => {
                let Some(kind) = interface::kind(ext) else {
                    continue;
                };
                (kind, interface::MAX_BYTES)
            }
            _ => continue,
        };
        // Bound compressed input independently of its advertised output.
        // Bound optional language, sound and interface assets on demand
        // so an oversized asset does not prevent loading simulation data.
        if !matches!(extension, ".lan" | ".wpk" | ".wav")
            && !interface::KINDS.contains(&extension)
            && (size > limit || stored.len() > limit + 64 * 1024)
        {
            return Err(invalid("oversized WD member"));
        }
        entries.push(Member {
            path: path_string(path),
            extension,
            source,
            stamp,
            link,
            stored,
            compressed,
            size,
            value,
            id,
        });
    }
    if !dir.0.is_empty() {
        return Err(invalid("extra bytes in WD directory"));
    }
    Ok(entries)
}

impl Archive {
    fn paths(&self, extension: &'static str) -> impl Iterator<Item = &str> {
        self.members
            .iter()
            .filter(move |m| m.extension == extension)
            .map(|m| m.path.as_str())
    }

    /// Indexed .lnd paths, in directory order for isolated archives.
    pub fn levels(&self) -> impl Iterator<Item = &str> {
        self.paths(".lnd")
    }

    /// Accept a full archive path or an unambiguous basename, optionally
    /// without the extension. ASCII case folding is independent of locale.
    pub fn land(&self, name: &str) -> Result<Land> {
        self.read_land(self.find(name, ".lnd")?)
    }

    /// The game object table for this index. Each construction plan requires
    /// its own collision header, even when no other meshes are installed.
    pub fn parameters(&self) -> Result<Parameters> {
        let member = self.find("Parameters/Earth2150.par", ".par")?;
        let mut params = Parameters::parse(&self.contents(member)?)?;
        params.read_footprints(self);
        Ok(params)
    }

    /// The raw node stream is for presentation. Simulation lookups use
    /// only the fixed header returned by mesh().
    pub fn mesh_bytes(&self, name: &str) -> Result<Vec<u8>> {
        let member = self.find(name, ".msh")?;
        Ok(self.contents(member)?.into_owned())
    }

    /// Node names can contain paths and source image extensions. Only the
    /// texture stem is used, always within the Textures archive namespace.
    pub fn texture(&self, name: &str) -> Result<Vec<u8>> {
        let file = name.rsplit(['/', '\\']).next().unwrap_or_default();
        let stem = file.rsplit_once('.').map_or(file, |(s, _)| s);
        if stem.is_empty() || stem == "." || stem == ".." {
            return Err(invalid("empty texture key"));
        }
        let member = self.find(&format!("Textures\\{stem}.tex"), ".tex")?;
        Ok(self.contents(member)?.into_owned())
    }

    pub fn meshes(&self) -> impl Iterator<Item = &str> {
        self.paths(".msh")
    }

    /// Resolve bare collision keys under Meshes, like resource 0x1201 in
    /// src/meshes.cpp. An explicit archive path still selects that member.
    pub fn mesh(&self, name: &str) -> Result<crate::mesh::Mesh> {
        let member = if name.contains(['/', '\\']) {
            self.find(name, ".msh")?
        } else {
            self.find(&format!("Meshes\\{name}"), ".msh")?
        };
        crate::mesh::Mesh::parse(&self.contents(member)?)
    }

    /// Read a named pack from Sounds, without its .wpk extension.
    pub fn effect_pack(&self, stem: &str) -> Result<Vec<u8>> {
        if stem.contains(['/', '\\']) {
            return Err(Error::new(
                ErrorKind::InvalidInput,
                "expected a sound pack stem",
            ));
        }
        self.effect("Sounds", stem, ".wpk", MAX_EFFECT_PACK)
    }

    /// Read a pack's relative wave filename, including its .wav extension.
    pub fn effect_wave(&self, path: &str) -> Result<Vec<u8>> {
        let Some((stem, _)) = path
            .rsplit_once('.')
            .filter(|(_, ext)| ext.eq_ignore_ascii_case("wav"))
        else {
            return Err(Error::new(ErrorKind::InvalidInput, "expected a .wav path"));
        };
        self.effect("Wave22kH", stem, ".wav", MAX_EFFECT_WAVE)
    }

    fn effect(&self, root: &str, stem: &str, ext: &str, limit: usize) -> Result<Vec<u8>> {
        // WD name bytes map to at most two UTF-8 bytes each.
        if stem.len() > 2 * 255 || !valid_key(stem.as_bytes()) {
            return Err(Error::new(
                ErrorKind::InvalidInput,
                "invalid WD effect name",
            ));
        }
        let member = self.find(&format!("{root}\\{stem}{ext}"), ext)?;
        if member.size > limit || member.stored.len() > limit + 64 * 1024 {
            return Err(invalid("oversized WD sound effect"));
        }
        Ok(self.contents(member)?.into_owned())
    }

    pub fn missions(&self) -> impl Iterator<Item = &str> {
        self.paths(".mis")
    }

    pub fn scripts(&self) -> impl Iterator<Item = &str> {
        self.paths(".ecomp")
    }

    pub fn script(&self, name: &str) -> Result<Script> {
        let member = self.find(name, ".ecomp")?;
        Script::parse(&self.contents(member)?)
    }

    /// Resolve the artwork separately so headless peers need only the level.
    pub fn terrain_dat(&self, id: [u8; 16]) -> Result<(u32, Vec<u8>)> {
        let member = self.by_id(id, ".dat")?;
        Ok((member.value, self.contents(member)?.into_owned()))
    }

    pub fn terrain_dat_by_name(&self, name: &str) -> Result<(u32, Vec<u8>)> {
        let member = self.find(&format!("Terrains\\{name}"), ".dat")?;
        Ok((member.value, self.contents(member)?.into_owned()))
    }

    pub fn terrain_tex(&self, name: &str) -> Result<Vec<u8>> {
        let member = self.find(&format!("Terrains\\{name}"), ".tex")?;
        Ok(self.contents(member)?.into_owned())
    }

    /// A v7 mission selects terrain by ID even if filenames happen to match.
    /// A v6 mission refers to a name in the Levels directory.
    pub fn mission(&self, name: &str) -> Result<(Mission, Land)> {
        let member = self.find(name, ".mis")?;
        let mission = Mission::from_member(&self.contents(member)?, member.value, &member.path)?;
        let level = match mission.land_ref() {
            LandRef::Name(stem) => self.find(&format!("Levels\\{stem}.lnd"), ".lnd")?,
            LandRef::Id(id) => self.by_id(*id, ".lnd")?,
        };
        let land = self
            .read_land(level)?
            .with_bridges(mission.bridges())
            .with_lava(mission.is_lava());
        mission.validate_land(&land)?;
        Ok((mission, land))
    }

    fn find(&self, name: &str, extension: &str) -> Result<&Member> {
        let mut key = name.replace('/', "\\").to_ascii_lowercase();
        if !key.ends_with(extension) {
            key.push_str(extension);
        }
        let full = key.contains('\\');
        let mut matches = self.members.iter().filter(|member| {
            if member.extension != extension {
                return false;
            }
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
                "ambiguous member name, supply its archive path",
            ));
        }
        self.resolve(member)
    }

    fn contents(&self, member: &Member) -> Result<Cow<'_, [u8]>> {
        let data = self.sources[member.source].read(member.stored.clone())?;
        let bytes = match data {
            Cow::Borrowed(data) => unpack(data, member.compressed, member.size)?,
            Cow::Owned(data) if member.compressed => {
                Cow::Owned(unpack(&data, true, member.size)?.into_owned())
            }
            Cow::Owned(data) => Cow::Owned(data),
        };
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
pub(crate) mod tests {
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
    pub(super) fn fixture(compressed: bool, entries: &[(&str, u8)]) -> Vec<u8> {
        stamped(compressed, entries, 0, 7, "b.wd")
    }

    pub(crate) fn builder_archive(extra_art: bool) -> Archive {
        // A three-cell L with four rotated masks and corner anchors.
        let mut mesh = [0; 0x368];
        mesh[..4].copy_from_slice(b"MESH");
        mesh[4] = 1;
        mesh[12..14].copy_from_slice(&0xc800u16.to_le_bytes());
        for (i, mask) in [0x3000_008cu32, 0xc800, 0xc000_3100, 0xf000_0013]
            .into_iter()
            .enumerate()
        {
            let at = 0x1a8 + 4 * i;
            mesh[at..at + 4].copy_from_slice(&mask.to_le_bytes());
        }
        let par = crate::parameters::tests::ed_table(true);
        let mut entries: Vec<(&str, &[u8])> = vec![
            ("Parameters/Earth2150.par", &par),
            ("Meshes/plant.msh", &mesh),
            ("Meshes/factory.msh", &mesh),
            ("Meshes/base.msh", &mesh),
            ("Meshes/mine.msh", &mesh),
            ("Meshes/refinery.msh", &mesh),
        ];
        if extra_art {
            entries.push(("Meshes/hull.msh", &mesh));
            entries.push(("Meshes/UCSBPP.msh", b"bad"));
            // The builder interchange test compares every save with and
            // without these unrelated files sharing gameplay basenames.
            entries.push(("Preview/MINE.msh", &mesh));
            entries.push(("Preview/plant.msh", b"preview"));
            entries.push(("Other/PLANT.MSH", b"other"));
        }
        let mut bytes = TAG.to_vec();
        bytes.push(VALUE);
        bytes.extend(b"WD\0\x02");
        let mut dir = vec![0; 8];
        dir.extend((entries.len() as u16).to_le_bytes());
        for (path, body) in entries {
            dir.push(path.len() as u8);
            dir.extend(path.as_bytes());
            dir.push(0);
            dir.extend((bytes.len() as u32).to_le_bytes());
            dir.extend((body.len() as u32).to_le_bytes().repeat(2));
            bytes.extend(body);
        }
        bytes.extend(&dir);
        bytes.extend((dir.len() as u32 + 4).to_le_bytes());
        Archive::parse(bytes).unwrap()
    }

    #[test]
    fn installed_recipes_require_only_their_own_collision_headers() -> Result<()> {
        let mut archive = builder_archive(true);
        let params = archive.parameters()?;
        assert_eq!(
            params.ed_recipe()?.buildings[0].footprint.raw(),
            0x3000_008c
        );
        let bad = params.conquest_kit().unwrap_err();
        assert!(bad.to_string().contains("ucsbpp"), "{bad}");

        // A broken anchor passes MESH rotation checks but cannot become
        // a construction mask. The error survives dropping the archive.
        let at = archive.find("Meshes/mine", ".msh")?.stored.start + 0x1ab;
        let Source::Memory(bytes) = &mut archive.sources[0] else {
            unreachable!()
        };
        bytes[at] = 0;
        let params = archive.parameters()?;
        drop(archive);
        let bad = params.ed_recipe().unwrap_err();
        assert_eq!(bad.kind(), ErrorKind::InvalidData);
        assert!(bad.to_string().contains("mine"), "{bad}");
        Ok(())
    }

    #[test]
    fn collision_keys_ignore_unrelated_duplicates_but_explicit_paths_still_work() -> Result<()> {
        let mut data = builder_archive(true);
        for key in ["PLANT", "Plant.MSH", "meshes/plant", r"MESHES\PLANT.MSH"] {
            assert_eq!(data.mesh(key)?.footprint(0)?.raw(), 0x3000_008c);
        }
        assert_eq!(
            data.mesh("Preview/plant").unwrap_err().kind(),
            ErrorKind::InvalidData
        );
        assert_eq!(data.mesh_bytes(r"preview\PLANT")?, b"preview");
        assert_eq!(
            data.mesh_bytes("plant").unwrap_err().kind(),
            ErrorKind::InvalidInput
        );
        data.members
            .retain(|m| !m.path.eq_ignore_ascii_case(r"Meshes\plant.msh"));
        assert_eq!(data.mesh("plant").unwrap_err().kind(), ErrorKind::NotFound);
        Ok(())
    }

    #[test]
    fn a_unique_preview_header_cannot_replace_a_missing_building() -> Result<()> {
        let mut data = builder_archive(true);
        data.members
            .retain(|m| !m.path.eq_ignore_ascii_case(r"Meshes\mine.msh"));
        // The sole remaining match is valid and available for local art.
        assert_eq!(data.mesh("preview/mine")?.footprint(0)?.raw(), 0x3000_008c);
        assert_eq!(data.mesh_bytes("mine")?, data.mesh_bytes("Preview/MINE")?);
        assert_eq!(data.mesh("mine").unwrap_err().kind(), ErrorKind::NotFound);
        let error = data.parameters()?.ed_recipe().unwrap_err();
        assert_eq!(error.kind(), ErrorKind::NotFound);
        assert!(error.to_string().contains("mine"), "{error}");
        Ok(())
    }

    #[test]
    fn absent_building_headers_never_infer_a_single_tile_from_optional_art() -> Result<()> {
        for extra_art in [false, true] {
            let mut archive = builder_archive(extra_art);
            archive
                .members
                .retain(|m| m.extension != ".msh" || m.path.ends_with("hull.msh"));
            let params = archive.parameters()?;
            assert!(params.ed_vehicle_design(false).is_ok());
            let bad = params.ed_recipe().unwrap_err();
            assert_eq!(bad.kind(), ErrorKind::NotFound);
            assert!(bad.to_string().contains("plant"), "{bad}");
        }
        Ok(())
    }

    pub(super) fn stamped(
        compressed: bool,
        entries: &[(&str, u8)],
        stamp: u64,
        id: u8,
        link: &str,
    ) -> Vec<u8> {
        let mut header = TAG.to_vec();
        header.push(VALUE | ID | u8::from(compressed));
        header.extend(b"WD\0\x02");
        header.extend([0; 16]);
        let mut bytes = pack(header, compressed);
        let mut dir = stamp.to_le_bytes().to_vec();
        dir.extend((entries.len() as u16).to_le_bytes());
        for &(path, flags) in entries {
            let mission = path.ends_with(".mis");
            let level = if mission {
                crate::mission::tests::fixture(flags & VALUE != 0)
            } else if path.to_ascii_lowercase().ends_with(".ecomp") {
                crate::eco::tests::fixture()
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
                dir.extend([id; 16]);
            }
            if flags & EXTERNAL != 0 {
                dir.push(link.len() as u8);
                dir.extend(link.as_bytes());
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
    fn equal_stamp_overlays_choose_the_same_terrain_for_nfc_and_nfd_filenames() -> Result<()> {
        use crate::session::terrain_id;
        use std::fs;

        let root = std::env::temp_dir().join(format!("moon-wd-nfc-{}", std::process::id()));
        fs::create_dir(&root)?;
        let flat = fixture(false, &[("Levels/A.lnd", 0)]);
        let mut raised = flat.clone();
        // The raw WD and LND3 headers are each 24 bytes. Change the first
        // height, keeping the member path, archive stamp and size identical.
        assert_eq!(&raised[24..28], b"LD\0\x03");
        raised[48] = 1;
        let expected = terrain_id(&Archive::parse(flat.clone())?.land("A")?);
        assert_ne!(
            expected,
            terrain_id(&Archive::parse(raised.clone())?.land("A")?)
        );
        for (form, name) in [("nfc", "é.wd"), ("nfd", "e\u{301}.wd")] {
            let dir = root.join(form);
            fs::create_dir(&dir)?;
            fs::write(dir.join(name), &raised)?;
            fs::write(dir.join("F.wd"), &flat)?;
            let land = Library::open(&dir)?.land("A")?;
            assert_eq!(terrain_id(&land), expected, "{form}");
        }
        fs::remove_dir_all(root)
    }

    #[test]
    fn overlay_uses_stamps_and_preserves_displaced_ids_across_archives() {
        use std::fs;
        let dir = std::env::temp_dir().join(format!("moon-wd-{}", std::process::id()));
        fs::create_dir(&dir).unwrap();
        // Two different versions of A. The v6 mission uses the winning
        // name, while the v7 mission still needs the displaced ID 07...07.
        let old = stamped(true, &[("Levels/A.lnd", ID | COMPRESSED)], 10, 7, "");
        let new = stamped(
            false,
            &[("levels/a.LND", ID | VALUE), ("Tie.lnd", 0)],
            20,
            8,
            "",
        );
        let missions = stamped(
            true,
            &[("Same.mis", 0), ("Specific.mis", VALUE), ("TIE.LND", VALUE)],
            20,
            7,
            "",
        );
        fs::write(dir.join("z.wd"), missions).unwrap();
        fs::write(dir.join("ignore.txt"), b"not an archive").unwrap();
        for (first, second) in [(&new, &old), (&old, &new)] {
            fs::write(dir.join("a.WD"), first).unwrap();
            fs::write(dir.join("b.wd"), second).unwrap();
            let lib = Library::open(&dir).unwrap();
            assert_eq!(
                lib.levels().collect::<Vec<_>>(),
                ["levels\\a.LND", "Tie.lnd"]
            );
            assert_eq!(lib.land("Tie").unwrap().tiles_id(), None);
            let current = lib.mission("SAME").unwrap().1;
            assert_eq!(current, lib.land("LEVELS/A").unwrap().with_lava(true));
            assert_eq!(current.tiles_id(), Some([0; 16]));
            assert_eq!(lib.mission("specific").unwrap().1.tiles_id(), None);
        }
        fs::write(
            dir.join("other.wd"),
            fixture(false, &[("elsewhere/a.lnd", ID)]),
        )
        .unwrap();
        let lib = Library::open(&dir).unwrap();
        assert_eq!(lib.land("a").unwrap_err().kind(), ErrorKind::InvalidInput);
        assert_eq!(
            lib.mission("specific").unwrap_err().kind(),
            ErrorKind::InvalidData
        );
        drop(lib);
        fs::remove_dir_all(dir).unwrap();
    }

    #[test]
    fn overlay_follows_only_bounded_in_index_links() {
        use std::fs;
        let dir = std::env::temp_dir().join(format!("moon-links-{}", std::process::id()));
        fs::create_dir(&dir).unwrap();
        fs::write(
            dir.join("base.wd"),
            fixture(false, &[("Levels/A.lnd", ID | VALUE)]),
        )
        .unwrap();
        for (name, target) in [
            ("alias", "levels/a.LND"),
            ("guid", ">07070707-0707-0707-0707-070707070707"),
            ("loop", "loop.lnd"),
            ("missing", "../outside.lnd"),
        ] {
            fs::write(
                dir.join(format!("{name}.wd")),
                stamped(false, &[(&format!("{name}.lnd"), EXTERNAL)], 1, 0, target),
            )
            .unwrap();
        }
        let lib = Library::open(&dir).unwrap();
        assert_eq!(lib.land("alias").unwrap(), lib.land("guid").unwrap());
        assert_eq!(lib.land("loop").unwrap_err().kind(), ErrorKind::InvalidData);
        assert_eq!(lib.land("missing").unwrap_err().kind(), ErrorKind::NotFound);
        drop(lib);
        fs::write(dir.join("bad.wd"), [0xff; 4]).unwrap();
        assert!(Library::open(&dir).is_err());
        fs::remove_dir_all(dir).unwrap();
    }

    #[test]
    fn scripts_are_local_in_directory_order_and_require_unique_names() {
        let archive = Archive::parse(fixture(
            true,
            &[
                ("Scripts/Units/A.ecoMP", COMPRESSED),
                ("Scripts/Units/B.ecomp", 0),
                ("scripts/units/a.ECOMP", 0),
                ("Scripts/Campaigns/A.ecoMP", 0),
                ("Scripts/Units/C.ecoMP", EXTERNAL),
            ],
        ))
        .unwrap();
        assert_eq!(
            archive.scripts().collect::<Vec<_>>(),
            [
                "Scripts\\Units\\A.ecoMP",
                "Scripts\\Units\\B.ecomp",
                "Scripts\\Campaigns\\A.ecoMP",
            ]
        );
        let full = archive.script("scripts/units/A").unwrap();
        assert_eq!(full.id(), archive.script("b.ecoMP").unwrap().id());
        assert_eq!(
            archive.script("a").unwrap_err().kind(),
            ErrorKind::InvalidInput
        );
        assert_eq!(archive.script("c").unwrap_err().kind(), ErrorKind::NotFound);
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
            let level = archive.land("a").unwrap();
            assert!(!level.is_lava());
            assert!(mission.is_lava());
            assert_eq!(land, level.with_lava(true));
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
    fn effects_resolve_only_scoped_archive_paths() {
        let a = Archive::parse(fixture(
            true,
            &[
                ("Sounds/Hit.WPK", COMPRESSED),
                (r"wave22KH\FX\Hit.wav", 0),
                ("Wave44KH/other.wav", 0),
                ("Elsewhere/other.wpk", 0),
                ("Wave22kH/../escape.wav", 0),
                ("Sounds/../escape.wpk", 0),
            ],
        ))
        .unwrap();
        let bytes = a.effect_pack("HIT").unwrap();
        assert!(!bytes.is_empty());
        assert_eq!(a.effect_wave("fx/hit.WAV").unwrap(), bytes);
        assert_eq!(a.effect_wave(r"FX\hit.wav").unwrap(), bytes);
        assert_eq!(a.members.len(), 2);
        assert!(a.effect_pack("other").is_err());
        for key in ["", "..", "../escape", r"Sounds\Hit", "/Hit", "C:Hit"] {
            assert_eq!(
                a.effect_pack(key).unwrap_err().kind(),
                ErrorKind::InvalidInput
            );
        }
        for key in [
            "hit.wav",
            "other.wav",
            "fx/hit",
            "/fx/hit.wav",
            r"C:\fx\hit.wav",
            "fx/./hit.wav",
            "../escape.wav",
            "fx//hit.wav",
            ".wav",
            "hit\0.wav",
        ] {
            assert!(a.effect_wave(key).is_err(), "{key}");
        }
    }

    #[test]
    fn oversized_effects_fail_only_on_demand() {
        for (key, limit) in [
            ("Sounds/hit.wpk", MAX_EFFECT_PACK),
            ("Wave22kH/hit.wav", MAX_EFFECT_WAVE),
        ] {
            let mut bytes = fixture(false, &[(key, COMPRESSED), ("Levels/A.lnd", 0)]);
            let dir = bytes.len() - u32::from_le_bytes(*bytes.last_chunk().unwrap()) as usize;
            let size = dir + 10 + 1 + key.len() + 1 + 8;
            bytes[size..size + 4].copy_from_slice(&(limit as u32 + 1).to_le_bytes());
            let a = Archive::parse(bytes).unwrap();
            assert!(a.land("A").is_ok());
            let result = if key.ends_with(".wpk") {
                a.effect_pack("hit")
            } else {
                a.effect_wave("hit.wav")
            };
            assert_eq!(result.unwrap_err().to_string(), "oversized WD sound effect");
        }
    }

    #[test]
    fn effect_links_follow_overlays_without_leaving_the_sound_roots() {
        use std::fs;
        let dir = std::env::temp_dir().join(format!("moon-effects-{}", std::process::id()));
        fs::create_dir(&dir).unwrap();
        fs::write(
            dir.join("a.wd"),
            fixture(false, &[("Wave22KH/Fx.wav", VALUE), ("Other/fx.wav", ID)]),
        )
        .unwrap();
        fs::write(
            dir.join("b.wd"),
            stamped(true, &[("wave22kh/fx.wav", COMPRESSED)], 5, 8, ""),
        )
        .unwrap();
        for (name, link) in [
            ("inside", "Wave22KH/Fx.wav"),
            ("outside", "Other/fx.wav"),
            ("guid", ">07070707-0707-0707-0707-070707070707"),
        ] {
            let path = format!("Wave22KH/{name}.wav");
            fs::write(
                dir.join(format!("{name}.wd")),
                stamped(false, &[(&path, EXTERNAL)], 10, 0, link),
            )
            .unwrap();
        }
        let a = Archive::open(&dir).unwrap();
        let inside = a.effect_wave("inside.wav").unwrap();
        assert!(inside.starts_with(b"LD\0\x03"));
        assert_eq!(inside, a.effect_wave("fx.wav").unwrap());
        for name in ["outside.wav", "guid.wav"] {
            assert_eq!(a.effect_wave(name).unwrap_err().kind(), ErrorKind::NotFound);
        }
        drop(a);
        fs::remove_dir_all(dir).unwrap();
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
