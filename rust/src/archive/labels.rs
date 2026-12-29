//! Optional, presentation-only names from the installation's language tables.
//! Never use translated labels for ordering, validation or saved identifiers.
use super::{Archive, Reader, Result, invalid};
use std::collections::BTreeMap;

pub(super) const MAX_BYTES: usize = 8 * 1024 * 1024;
const MAX_PAIRS: usize = 65_536;
const MAX_TABLES: usize = 128;
const MAX_KEY: usize = 256;

/// Short, single-line names. Missing entries have no invented translation.
#[derive(Default)]
pub struct Labels(BTreeMap<String, String>);

impl Labels {
    /// Match a project or object by its PAR key, as in src/researchlines.cpp
    /// and src/entryname.h. Use the original key if no translation exists.
    pub fn get(&self, par_key: &str) -> Option<&str> {
        if par_key.is_empty() || par_key.len() > MAX_KEY {
            return None;
        }
        self.0
            .get(&par_key.to_ascii_lowercase())
            .map(String::as_str)
    }

    /// Optional suffix used by src/production.cpp for the first equipment
    /// mount. Pass the first PAR entry of its group, even for an upgrade.
    pub fn short(&self, group_key: &str) -> Option<&str> {
        if group_key.is_empty() || group_key.len() > MAX_KEY {
            return None;
        }
        self.get(&format!("short{group_key}"))
    }

    // src/language.cpp::load_language_table and tools/lan.py. Lengths
    // count bytes for keys, and UTF-16 code units for version 2 values.
    fn read(&mut self, bytes: &[u8], remaining: &mut usize) -> Result<()> {
        let mut reader = Reader(bytes);
        if reader.array::<4>()? != *b"LAN\0" {
            return Err(invalid("invalid language table"));
        }
        let width = match reader.word()? {
            1 => 1,
            2 => 2,
            _ => return Err(invalid("unsupported language table version")),
        };
        let count = reader.word()? as usize;
        *remaining = remaining
            .checked_sub(count)
            .ok_or_else(|| invalid("too many language entries"))?;
        fn string<'a>(reader: &mut Reader<'a>, unit: usize) -> Result<&'a [u8]> {
            let n = (reader.word()? as usize)
                .checked_mul(unit)
                .ok_or_else(|| invalid("language string length overflow"))?;
            let (bytes, rest) = reader
                .0
                .split_at_checked(n)
                .ok_or_else(|| invalid("truncated language string"))?;
            reader.0 = rest;
            Ok(bytes)
        }
        for _ in 0..count {
            let key = string(&mut reader, 1)?;
            let raw = string(&mut reader, width)?;
            // Most lines are unrelated UI, dialogue, or mission briefings.
            if key.len() <= 9
                || key.len() > MAX_KEY + 9
                || !key[..9].eq_ignore_ascii_case(b"translate")
                || !key.is_ascii()
            {
                continue;
            }
            let name = std::str::from_utf8(&key[9..])
                .expect("ASCII")
                .to_ascii_lowercase();
            // Later entries replace earlier entries even when intentionally blank.
            self.0.remove(&name);
            if raw.len() > 256 * width {
                continue;
            }
            let text: String = if width == 1 {
                raw.iter().copied().map(char::from).collect()
            } else {
                char::decode_utf16(
                    raw.as_chunks::<2>()
                        .0
                        .iter()
                        .copied()
                        .map(u16::from_le_bytes),
                )
                .collect::<std::result::Result<_, _>>()
                .map_err(|_| invalid("invalid UTF-16 label"))?
            };
            if !text.trim().is_empty() && !text.chars().any(char::is_control) {
                self.0.insert(name, text);
            }
        }
        if !reader.0.is_empty() {
            return Err(invalid("extra bytes after language table"));
        }
        Ok(())
    }
}

impl Archive {
    /// Load Language/*.lan members in case-insensitive filename order.
    /// Returns an empty index if no tables are installed. The caller may
    /// use `unwrap_or_default()` for optional text on malformed installs.
    pub fn labels(&self) -> Result<Labels> {
        let mut tables = Vec::new();
        for member in &self.members {
            if member.extension == ".lan"
                && member.path.split_once('\\').is_some_and(|(dir, file)| {
                    dir.eq_ignore_ascii_case("Language") && !file.contains('\\')
                })
            {
                if tables.len() == MAX_TABLES {
                    return Err(invalid("too many language tables"));
                }
                tables.push(member);
            }
        }
        tables.sort_by_cached_key(|m| m.path.to_ascii_lowercase());
        let mut labels = Labels::default();
        let mut pairs = MAX_PAIRS;
        let mut remaining = MAX_BYTES;
        for table in tables {
            let member = self.resolve(table)?;
            remaining = remaining
                .checked_sub(member.size.max(member.stored.len()))
                .ok_or_else(|| invalid("oversized language tables"))?;
            labels.read(&self.contents(member)?, &mut pairs)?;
        }
        Ok(labels)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::archive::{TAG, VALUE};

    fn table(wide: bool, entries: &[(&str, &str)]) -> Vec<u8> {
        let mut bytes = b"LAN\0".to_vec();
        bytes.extend((1 + u32::from(wide)).to_le_bytes());
        bytes.extend((entries.len() as u32).to_le_bytes());
        for (key, text) in entries {
            bytes.extend((key.len() as u32).to_le_bytes());
            bytes.extend(key.as_bytes());
            if wide {
                bytes.extend((text.encode_utf16().count() as u32).to_le_bytes());
                bytes.extend(text.encode_utf16().flat_map(u16::to_le_bytes));
            } else {
                bytes.extend((text.chars().count() as u32).to_le_bytes());
                bytes.extend(text.chars().map(|c| c as u8));
            }
        }
        bytes
    }

    fn fixture(entries: &[(&str, Vec<u8>)]) -> Archive {
        let mut bytes = TAG.to_vec();
        bytes.push(VALUE);
        bytes.extend(b"WD\0\x02");
        let mut dir = vec![0; 8];
        dir.extend((entries.len() as u16).to_le_bytes());
        for (key, data) in entries {
            dir.push(key.len() as u8);
            dir.extend(key.as_bytes());
            dir.push(0);
            dir.extend((bytes.len() as u32).to_le_bytes());
            dir.extend((data.len() as u32).to_le_bytes().repeat(2));
            bytes.extend(data);
        }
        bytes.extend(&dir);
        bytes.extend((dir.len() as u32 + 4).to_le_bytes());
        Archive::parse(bytes).unwrap()
    }

    #[test]
    fn overlay_order_case_and_missing_entries() -> Result<()> {
        let labels = fixture(&[
            (
                "Language/Z.LAN",
                table(
                    false,
                    &[
                        ("translateBeta", "final"),
                        ("translateBlank", ""),
                        ("translateFirst", "Café"),
                    ],
                ),
            ),
            (
                "language/a.lan",
                table(
                    true,
                    &[
                        ("translateBETA", "earlier"),
                        ("translateBlank", "old"),
                        ("translateDelta", "δ 🚀"),
                        ("translateShortTest", "short"),
                        ("translateLines", "one\ntwo"),
                    ],
                ),
            ),
            ("other/ignored.lan", vec![0]),
        ])
        .labels()?;
        assert_eq!(labels.get("beta"), Some("final"));
        assert_eq!(labels.get("First"), Some("Café"));
        assert_eq!(labels.get("DELTA"), Some("δ 🚀"));
        assert_eq!(labels.short("test"), Some("short"));
        assert_eq!(labels.get("Lines"), None);
        assert_eq!(labels.get("blank"), None);
        assert_eq!(labels.get("absent"), None);
        assert_eq!(fixture(&[]).labels()?.get("beta"), None);
        Ok(())
    }

    #[test]
    fn malformed_or_oversized_tables_fail_on_lookup() {
        let mut good = table(true, &[("translateAlpha", "x")]);
        for end in 0..good.len() {
            assert!(
                fixture(&[("Language/t.lan", good[..end].to_vec())])
                    .labels()
                    .is_err()
            );
        }
        let mut archive = fixture(&[("Language/t.lan", good.clone())]);
        archive.members[0].size = MAX_BYTES + 1;
        assert!(archive.labels().is_err());
        for (field, n) in [
            (0, 0),
            (4, 3),
            (8, u32::MAX),
            (12, u32::MAX),
            (30, u32::MAX),
        ] {
            let mut bad = good.clone();
            bad[field..field + 4].copy_from_slice(&n.to_le_bytes());
            assert!(fixture(&[("Language/t.lan", bad)]).labels().is_err());
        }
        good.push(0);
        assert!(
            fixture(&[("Language/t.lan", good.clone())])
                .labels()
                .is_err()
        );
        good.pop();
        *good.last_mut().unwrap() = 0xd8;
        assert!(fixture(&[("Language/t.lan", good)]).labels().is_err());
    }

    #[test]
    #[ignore = "requires MOON_WD"]
    fn installed_labels() -> Result<()> {
        let data = Archive::open(&std::path::PathBuf::from(
            std::env::var_os("MOON_WD").unwrap(),
        ))?;
        let params = data.parameters()?;
        let labels = data.labels()?;
        // Exercise both the original table and the version 2.1 additions.
        for key in ["RES_ED_MOBART", "RES_LCMINEUPD", "RES_UCS_WCH2"] {
            let item = params.research_named(key).expect("installed project");
            assert!(labels.get(&item.name).is_some(), "{key}");
        }
        for key in ["EDUHT3", "UCSBPP", "LCBPP"] {
            assert!(params.kind(key).is_some());
            assert!(labels.get(key).is_some(), "{key}");
        }
        Ok(())
    }
}
