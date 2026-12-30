//! NameIndex::add_file and find_file, restricted to WD data used by this port.

use super::*;
use std::collections::{BTreeMap, BTreeSet};
use std::fs::{self, File};
use std::io::{Read, Seek, SeekFrom};
use std::path::{Path, PathBuf};
use std::sync::Mutex;
use unicode_normalization::UnicodeNormalization;

// Filesystems can return composed or decomposed spellings of the same
// basename. Normalize before ASCII folding, but open the original path.
fn add_archive(files: &mut BTreeMap<(String, String), PathBuf>, path: PathBuf) -> Result<()> {
    let name: String = path
        .file_name()
        .and_then(|s| s.to_str())
        .ok_or_else(|| invalid(format!("non-Unicode WD archive filename: {path:?}")))?
        .nfc()
        .collect();
    match files.entry((name.to_ascii_uppercase(), name)) {
        std::collections::btree_map::Entry::Occupied(old) => Err(invalid(format!(
            "duplicate WD archive filename after NFC normalization: {:?} and {path:?}",
            old.get()
        ))),
        std::collections::btree_map::Entry::Vacant(slot) => {
            slot.insert(path);
            Ok(())
        }
    }
}

// Keep open handles, never paths supplied by a WD member. Large unrelated
// archives (sounds, textures) cost only a directory scan.
pub(super) enum Source {
    Memory(Vec<u8>),
    Disk(Mutex<File>),
}

impl Source {
    pub(super) fn read(&self, range: Range<usize>) -> Result<Cow<'_, [u8]>> {
        match self {
            Self::Memory(bytes) => Ok(Cow::Borrowed(&bytes[range])),
            Self::Disk(file) => {
                let mut file = file
                    .lock()
                    .map_err(|_| Error::other("WD file lock poisoned"))?;
                file.seek(SeekFrom::Start(range.start as u64))?;
                let mut buf = vec![0; range.len()];
                file.read_exact(&mut buf)?;
                Ok(Cow::Owned(buf))
            }
        }
    }

    fn entries(&self, index: usize, len: usize) -> Result<Vec<Member>> {
        let end = len
            .checked_sub(4)
            .ok_or_else(|| invalid("missing WD trailer"))?;
        let back = Reader(&self.read(end..len)?).word()? as usize;
        let start = len
            .checked_sub(back)
            .ok_or_else(|| invalid("WD directory outside file"))?;
        let (first, compressed) = header(&self.read(0..end.min(MAX_HEADER + 1024))?)?;
        if start < first || start > end || end - start > MAX_DIRECTORY + 64 * 1024 {
            return Err(invalid("invalid WD directory offset"));
        }
        directory(index, &self.read(start..end)?, compressed, first..start)
    }
}

impl Archive {
    /// Validate the directory now and inflate selected members on demand.
    /// References to other archives are skipped in isolated mode.
    pub fn parse(bytes: Vec<u8>) -> Result<Self> {
        let len = bytes.len();
        let source = Source::Memory(bytes);
        let mut seen = BTreeSet::new();
        let mut members = source.entries(0, len)?;
        members.retain(|m| m.link.is_none() && seen.insert(m.path.to_ascii_lowercase()));
        Ok(Self {
            sources: vec![source],
            members,
            displaced: Vec::new(),
        })
    }

    /// Index regular *.wd files directly in WDFiles. Newest directory stamp
    /// wins. Ties use NFC basenames in ASCII uppercase order, then exact
    /// NFC order. Non-Unicode and duplicate NFC basenames are rejected.
    pub fn open(dir: &Path) -> Result<Self> {
        let mut files = BTreeMap::new();
        for entry in fs::read_dir(dir)? {
            let entry = entry?;
            let path = entry.path();
            if path
                .extension()
                .is_some_and(|ext| ext.eq_ignore_ascii_case("wd"))
                && entry.file_type()?.is_file()
            {
                if files.len() >= 256 {
                    return Err(invalid("too many WD archives"));
                }
                add_archive(&mut files, path)?;
            }
        }
        if files.is_empty() {
            return Err(Error::new(ErrorKind::NotFound, "no WD archives"));
        }
        let mut sources = Vec::new();
        let mut names = BTreeMap::<String, Member>::new();
        let mut displaced = BTreeMap::<(String, [u8; 16]), Member>::new();
        let mut count = 0;
        for path in files.into_values() {
            let file = File::open(&path)?;
            let len = usize::try_from(file.metadata()?.len())
                .map_err(|_| invalid("WD archive too large"))?;
            let source = Source::Disk(Mutex::new(file));
            let members = source
                .entries(sources.len(), len)
                .map_err(|e| Error::new(e.kind(), format!("{}: {e}", path.display())))?;
            count += members.len();
            if count > 131_072 {
                return Err(invalid("too many WD members"));
            }
            for mut member in members {
                let key = member.path.to_ascii_lowercase();
                let Some(named) = names.get_mut(&key) else {
                    names.insert(key, member);
                    continue;
                };
                if member.stamp > named.stamp {
                    std::mem::swap(named, &mut member);
                }
                // The engine stores an older, distinct ID under >GUID. Keep
                // its original name here to detect ambiguous IDs safely.
                if let (Some(a), Some(b)) = (member.id, named.id)
                    && a != b
                {
                    let alt = (key, a);
                    if displaced
                        .get(&alt)
                        .is_none_or(|old| old.stamp < member.stamp)
                    {
                        displaced.insert(alt, member);
                    }
                }
            }
            sources.push(source);
        }
        // A later update may restore a previously displaced ID.
        displaced.retain(|(name, id), _| names[name].id != Some(*id));
        Ok(Self {
            sources,
            members: names.into_values().collect(),
            displaced: displaced.into_values().collect(),
        })
    }

    fn id_member(&self, id: [u8; 16], extension: &str) -> Result<&Member> {
        let mut matches = self
            .members
            .iter()
            .chain(&self.displaced)
            .filter(|m| m.extension == extension && m.id == Some(id));
        let member = matches
            .next()
            .ok_or_else(|| Error::new(ErrorKind::NotFound, "WD member ID not found"))?;
        if matches.next().is_some() {
            return Err(invalid("ambiguous WD member ID"));
        }
        Ok(member)
    }

    pub(super) fn by_id(&self, id: [u8; 16], extension: &str) -> Result<&Member> {
        self.resolve(self.id_member(id, extension)?)
    }

    pub(super) fn resolve<'a>(&'a self, mut member: &'a Member) -> Result<&'a Member> {
        for _ in 0..8 {
            let Some(link) = &member.link else {
                return Ok(member);
            };
            member = if let Some(text) = link.strip_prefix('>') {
                self.id_member(guid(text)?, member.extension)?
            } else {
                self.members
                    .iter()
                    .find(|m| m.extension == member.extension && m.path.eq_ignore_ascii_case(link))
                    .ok_or_else(|| Error::new(ErrorKind::NotFound, "WD link target not found"))?
            };
        }
        if member.link.is_some() {
            return Err(invalid("too many WD links"));
        }
        Ok(member)
    }
}

// The first three Windows GUID fields are little-endian on disk.
fn guid(text: &str) -> Result<[u8; 16]> {
    let hex = text.replace('-', "");
    if hex.len() != 32 || !hex.bytes().all(|b| b.is_ascii_hexdigit()) {
        return Err(invalid("invalid WD GUID"));
    }
    let mut id = u128::from_str_radix(&hex, 16)
        .map_err(|_| invalid("invalid WD GUID"))?
        .to_be_bytes();
    id[..4].reverse();
    id[4..6].reverse();
    id[6..8].reverse();
    Ok(id)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn archive_keys_fold_after_composition_and_keep_case_only_ties() -> Result<()> {
        // Exercise both spellings even on filesystems that expose only one.
        let mut files = BTreeMap::new();
        for name in ["e\u{301}.wd", "a.wd", "F.wd", "A.wd"] {
            add_archive(&mut files, name.into())?;
        }
        let duplicate = add_archive(&mut files, "é.wd".into()).unwrap_err();
        assert_eq!(duplicate.kind(), ErrorKind::InvalidData);
        assert!(
            duplicate
                .to_string()
                .contains("duplicate WD archive filename")
        );
        let order: Vec<_> = files.values().map(|path| path.to_str().unwrap()).collect();
        assert_eq!(order, ["A.wd", "a.wd", "F.wd", "e\u{301}.wd"]);
        Ok(())
    }

    #[cfg(any(unix, windows))]
    #[test]
    fn a_non_unicode_archive_name_cannot_enter_the_overlay() {
        use std::ffi::OsString;
        #[cfg(unix)]
        let path = {
            use std::os::unix::ffi::OsStringExt;
            OsString::from_vec(b"\xff.wd".to_vec())
        };
        #[cfg(windows)]
        let path = {
            use std::os::windows::ffi::OsStringExt;
            OsString::from_wide(&[0xd800, 0x2e, 0x77, 0x64])
        };
        let error = add_archive(&mut BTreeMap::new(), path.into()).unwrap_err();
        assert_eq!(error.kind(), ErrorKind::InvalidData);
        assert!(
            error
                .to_string()
                .contains("non-Unicode WD archive filename")
        );
    }
}
