//! Local menu preferences only. Names are labels, never file paths.
//! All versions store a count, then each name length, flags, style, yaw
//! in 30-degree steps and ASCII name. A little-endian CRC covers it all.
//! Version 2 uses the six previously reserved flag bits for display choices.
//! Version 3 inserts an edge scrolling flag before each name.
//! Version 4 also stores hide compass, order display and health bars in
//! bits 1, 2-3 and 4-5 of that byte. Bits 6-7 remain reserved.
use super::Preferences;
use crate::display::{art::HealthBars, scene::OrderDisplay};
use crate::{Result, recovery_file::write_new};
use std::{
    fs,
    io::{ErrorKind, Read},
    path::{Path, PathBuf},
};

const FILE: &str = "moon2510.profile";
const MAGIC: &[u8] = b"Moon2510Profile";
const VERSION: u8 = 4;
const LIMIT: usize = 8;
const NAME: usize = 24;
const MAX_BYTES: usize = MAGIC.len() + 2 + LIMIT * (5 + NAME) + 4;
type Entry = (String, Preferences);

pub(super) struct Profiles {
    path: PathBuf,
    entries: Vec<Entry>,
    // Keep the original bytes for conflict detection, including the version.
    source: Option<Vec<u8>>,
}

fn valid_name(name: &str) -> bool {
    (1..=NAME).contains(&name.len())
        && name.trim_matches(' ') == name
        && name
            .bytes()
            .all(|b| b.is_ascii_alphanumeric() || matches!(b, b' ' | b'-' | b'_'))
}

fn checksum(bytes: &[u8]) -> [u8; 4] {
    let mut crc = flate2::Crc::new();
    crc.update(bytes);
    crc.sum().to_le_bytes()
}

fn encode(entries: &[Entry]) -> Vec<u8> {
    let mut bytes = MAGIC.to_vec();
    bytes.extend([VERSION, entries.len() as u8]);
    for (name, p) in entries {
        let flags = u8::from(p.builders)
            | (u8::from(p.sound) << 1)
            | (u8::from(p.overhead) << 2)
            | (u8::from(p.symbols) << 3)
            | (u8::from(p.hide_map) << 4)
            | (u8::from(p.hide_panel) << 5)
            | (u8::from(p.no_tips) << 6)
            | (u8::from(p.system_cursor) << 7);
        let orders = match p.order_display {
            OrderDisplay::Selection => 0,
            OrderDisplay::All => 1,
            OrderDisplay::Off => 2,
        };
        let bars = match p.health_bars {
            HealthBars::Context => 0,
            HealthBars::Damaged => 1,
            HealthBars::Owned => 2,
            HealthBars::Hidden => 3,
        };
        bytes.extend([
            name.len() as u8,
            flags,
            p.style as u8,
            (p.yaw / 30) as u8,
            u8::from(p.edge_scroll) | (u8::from(p.hide_compass) << 1) | (orders << 2) | (bars << 4),
        ]);
        bytes.extend(name.as_bytes());
    }
    bytes.extend(checksum(&bytes));
    bytes
}

fn decode(bytes: &[u8]) -> Option<Vec<Entry>> {
    let (data, crc) = bytes.split_last_chunk::<4>()?;
    let (&[version, count], mut rest) = data.strip_prefix(MAGIC)?.split_first_chunk::<2>()?;
    if !(1..=VERSION).contains(&version)
        || !(1..=LIMIT).contains(&usize::from(count))
        || checksum(data) != *crc
    {
        return None;
    }
    let mut entries: Vec<Entry> = Vec::new();
    for _ in 0..count {
        let (&[len, flags, style, yaw], data) = rest.split_first_chunk::<4>()?;
        let (&hud, data) = if version >= 3 {
            data.split_first()?
        } else {
            (&0, data)
        };
        if version == 3 && hud > 1 {
            return None;
        }
        let order_display = match (hud >> 2) & 3 {
            0 => OrderDisplay::Selection,
            1 => OrderDisplay::All,
            2 => OrderDisplay::Off,
            _ => return None,
        };
        // Reject reserved bits along with unknown health bar modes.
        let health_bars = match hud >> 4 {
            0 => HealthBars::Context,
            1 => HealthBars::Damaged,
            2 => HealthBars::Owned,
            3 => HealthBars::Hidden,
            _ => return None,
        };
        let (raw, next) = data.split_at_checked(usize::from(len))?;
        let name = std::str::from_utf8(raw).ok()?;
        if !valid_name(name)
            || entries
                .iter()
                .any(|(other, _)| other.eq_ignore_ascii_case(name))
            || (version == 1 && flags & !3 != 0)
            || style >= 4
            || yaw >= 12
        {
            return None;
        }
        entries.push((
            name.to_owned(),
            Preferences {
                builders: flags & 1 != 0,
                style: usize::from(style),
                yaw: u16::from(yaw) * 30,
                sound: flags & 2 != 0,
                overhead: flags & 4 != 0,
                symbols: flags & 8 != 0,
                hide_map: flags & 16 != 0,
                hide_panel: flags & 32 != 0,
                no_tips: flags & 64 != 0,
                system_cursor: flags & 128 != 0,
                edge_scroll: hud & 1 != 0,
                hide_compass: hud & 2 != 0,
                order_display,
                health_bars,
            },
        ));
        rest = next;
    }
    rest.is_empty().then_some(entries)
}

fn read(path: &Path) -> Result<Option<Vec<u8>>> {
    let meta = match fs::symlink_metadata(path) {
        Ok(meta) => meta,
        Err(e) if e.kind() == ErrorKind::NotFound => return Ok(None),
        Err(e) => return Err(e.into()),
    };
    if !meta.is_file() || meta.len() > MAX_BYTES as u64 {
        return Err("Expected a small regular moon2510.profile file".into());
    }
    let mut bytes = Vec::new();
    fs::File::open(path)?
        .take(MAX_BYTES as u64 + 1)
        .read_to_end(&mut bytes)?;
    if bytes.len() > MAX_BYTES {
        return Err("Profile file exceeds its size limit".into());
    }
    Ok(Some(bytes))
}

impl Profiles {
    pub(super) fn open(dir: &Path) -> Result<Self> {
        let path = dir.join(FILE);
        let source = read(&path)?;
        let entries = match source.as_deref() {
            None => Vec::new(),
            Some(bytes) => decode(bytes).ok_or("Invalid or unsupported moon2510.profile file")?,
        };
        Ok(Self {
            path,
            entries,
            source,
        })
    }

    pub(super) fn entries(&self) -> &[(String, Preferences)] {
        &self.entries
    }

    pub(super) fn save(&mut self, name: &str, prefs: &Preferences) -> Result<()> {
        let name = name.trim_matches(' ');
        if !valid_name(name) {
            return Err("Use 1-24 letters A-Z, digits, spaces, hyphens or underscores".into());
        }
        if prefs.style >= 4 || prefs.yaw >= 360 || !prefs.yaw.is_multiple_of(30) {
            return Err("Invalid profile preferences".into());
        }
        let mut next = self.entries.clone();
        next.retain(|(other, _)| !other.eq_ignore_ascii_case(name));
        if next.len() == LIMIT {
            return Err("All eight profiles are in use".into());
        }
        next.insert(0, (name.to_owned(), prefs.clone()));
        let bytes = encode(&next);
        if self.source.is_none() {
            // A first save must never replace a file that appeared after open.
            write_new(&self.path, &bytes)?;
        } else {
            self.replace(&bytes)?;
        }
        self.entries = next;
        self.source = Some(bytes);
        Ok(())
    }

    fn replace(&self, bytes: &[u8]) -> Result<()> {
        // The exclusive temporary name serializes menu writers. Recheck
        // the exact canonical file while holding it, just before rotation.
        let part = self.path.with_extension("profile.part");
        write_new(&part, bytes).map_err(|e| {
            // Another menu may be writing. After a crash nobody is.
            if e.kind() == std::io::ErrorKind::AlreadyExists {
                format!(
                    "Another save is unfinished. If no other menu is open, delete {}",
                    part.display()
                )
            } else {
                e.to_string()
            }
        })?;
        let result = read(&self.path).and_then(|previous| {
            if previous != self.source {
                return Err("Profiles changed on disk. Reopen the menu to reload them.".into());
            }
            fs::rename(&part, &self.path)?;
            Ok(())
        });
        if result.is_err() {
            let _ = fs::remove_file(part);
        }
        result
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    struct Temp(PathBuf);

    impl Temp {
        fn new(tag: &str) -> Result<Self> {
            let dir =
                std::env::temp_dir().join(format!("moon-profile-{tag}-{}", std::process::id()));
            fs::create_dir(&dir)?;
            Ok(Self(dir))
        }
    }

    impl Drop for Temp {
        fn drop(&mut self) {
            let _ = fs::remove_dir_all(&self.0);
        }
    }

    #[test]
    fn legacy_profiles_upgrade_only_on_save_and_detect_competing_upgrades() -> Result<()> {
        let dir = Temp::new("upgrade")?;
        let path = dir.0.join(FILE);
        let mut original = b"Moon2510Profile\x01".to_vec();
        original.push(2);
        original.extend([1, 3, 2, 11, b'A']);
        original.extend([1, 0, 0, 0, b'B']);
        original.extend(checksum(&original));
        fs::write(&path, &original)?;
        let mut profiles = Profiles::open(&dir.0)?;
        let mut stale = Profiles::open(&dir.0)?;
        let first = Preferences {
            builders: true,
            sound: true,
            style: 2,
            yaw: 330,
            ..Default::default()
        };
        assert_eq!(
            profiles.entries(),
            &[
                ("A".to_owned(), first.clone()),
                (
                    "B".to_owned(),
                    Preferences {
                        builders: false,
                        ..Preferences::default()
                    }
                )
            ]
        );
        assert_eq!(fs::read(&path)?, original);
        // Even when every preference is identical, the file version changed.
        profiles.save("A", &first)?;
        let upgraded = fs::read(&path)?;
        assert!(upgraded.starts_with(b"Moon2510Profile\x04"));
        assert!(stale.save("C", &first).is_err());
        assert_eq!(fs::read(&path)?, upgraded);
        let second = Preferences {
            system_cursor: true,
            edge_scroll: true,
            ..Default::default()
        };
        profiles.save("B", &second)?;
        assert_eq!(
            Profiles::open(&dir.0)?.entries(),
            &[("B".to_owned(), second), ("A".to_owned(), first)]
        );
        Ok(())
    }

    #[test]
    fn display_flags_are_independent_and_reserved_in_version_one() {
        for flags in 0..=u8::MAX {
            let prefs = Preferences {
                builders: flags & 1 != 0,
                sound: flags & 2 != 0,
                overhead: flags & 4 != 0,
                symbols: flags & 8 != 0,
                hide_map: flags & 16 != 0,
                hide_panel: flags & 32 != 0,
                no_tips: flags & 64 != 0,
                system_cursor: flags & 128 != 0,
                ..Default::default()
            };
            let entries = vec![("P".into(), prefs)];
            let bytes = encode(&entries);
            assert_eq!(bytes[MAGIC.len() + 3], flags);
            let mut previous = b"Moon2510Profile\x02".to_vec();
            previous.extend([1, 1, flags, 0, 0, b'P']);
            previous.extend(checksum(&previous));
            assert_eq!(decode(&previous).as_ref(), Some(&entries));
            assert_eq!(decode(&bytes), Some(entries));
            let mut legacy = b"Moon2510Profile\x01".to_vec();
            legacy.extend([1, 1, flags, 0, 0, b'P']);
            legacy.extend(checksum(&legacy));
            assert_eq!(decode(&legacy).is_some(), flags < 4);
        }
    }

    #[test]
    fn hud_modes_round_trip_and_legacy_scroll_cannot_set_new_bits() {
        let orders = [
            OrderDisplay::Selection,
            OrderDisplay::All,
            OrderDisplay::Off,
        ];
        let bars = [
            HealthBars::Context,
            HealthBars::Damaged,
            HealthBars::Owned,
            HealthBars::Hidden,
        ];
        for hud in 0..=u8::MAX {
            for version in [3, 4] {
                let mut bytes = MAGIC.to_vec();
                bytes.extend([version, 1, 1, 0, 0, 0, hud, b'P']);
                bytes.extend(checksum(&bytes));
                if (version == 3 && hud > 1) || hud >= 64 || hud & 12 == 12 {
                    assert!(decode(&bytes).is_none(), "v{version} hud={hud}");
                    continue;
                }
                let prefs = Preferences {
                    edge_scroll: hud & 1 != 0,
                    hide_compass: hud & 2 != 0,
                    order_display: orders[usize::from((hud >> 2) & 3)],
                    health_bars: bars[usize::from(hud >> 4)],
                    builders: false,
                    ..Default::default()
                };
                let entries = vec![("P".into(), prefs)];
                assert_eq!(decode(&bytes).as_ref(), Some(&entries));
                if version == 3 {
                    bytes.truncate(bytes.len() - 4);
                    bytes[MAGIC.len()] = 4;
                    bytes.extend(checksum(&bytes));
                }
                assert_eq!(encode(&entries), bytes);
            }
        }
    }

    #[test]
    fn profiles_reopen_in_selection_order_and_update_at_capacity() -> Result<()> {
        let dir = Temp::new("selection")?;
        let mut profiles = Profiles::open(&dir.0)?;
        assert!(profiles.entries().is_empty());
        assert!(!dir.0.join(FILE).exists());
        for i in 0..LIMIT {
            let name = format!("Pilot {i:018}");
            let prefs = Preferences {
                builders: i & 1 != 0,
                style: i % 4,
                yaw: i as u16 * 30,
                sound: i & 2 != 0,
                edge_scroll: i & 4 != 0,
                hide_compass: i & 2 != 0,
                order_display: OrderDisplay::All,
                health_bars: HealthBars::Owned,
                ..Default::default()
            };
            profiles.save(&format!(" {name} "), &prefs)?;
            assert_eq!(profiles.entries()[0], (name, prefs));
        }
        assert_eq!(fs::metadata(dir.0.join(FILE))?.len(), MAX_BYTES as u64);
        assert!(profiles.save("Ninth", &Preferences::default()).is_err());
        let prefs = Preferences {
            builders: true,
            style: 3,
            yaw: 330,
            sound: true,
            ..Default::default()
        };
        let name = "PILOT 000000000000000000";
        profiles.save(name, &prefs)?;
        let copy = Profiles::open(&dir.0)?;
        assert_eq!(copy.entries(), profiles.entries());
        assert_eq!(copy.entries().len(), LIMIT);
        assert_eq!(copy.entries()[0], (name.to_owned(), prefs));
        assert_eq!(copy.entries()[1].0, "Pilot 000000000000000007");
        Ok(())
    }

    #[test]
    fn malformed_names_or_preferences_never_touch_disk() -> Result<()> {
        let dir = Temp::new("invalid")?;
        let mut profiles = Profiles::open(&dir.0)?;
        for name in [
            "",
            "   ",
            "../save",
            "a\\b",
            "Bob\n",
            "a:b",
            "Ä",
            &"x".repeat(25),
        ] {
            assert!(profiles.save(name, &Preferences::default()).is_err());
        }
        for (style, yaw) in [(4, 0), (0, 29), (0, 360), (usize::MAX, u16::MAX)] {
            let prefs = Preferences {
                style,
                yaw,
                ..Default::default()
            };
            assert!(profiles.save("Name", &prefs).is_err());
        }
        assert!(profiles.entries().is_empty());
        assert_eq!(fs::read_dir(&dir.0)?.count(), 0);
        Ok(())
    }

    #[test]
    fn truncated_or_malformed_profiles_fail_closed() -> Result<()> {
        let dir = Temp::new("corrupt")?;
        let path = dir.0.join(FILE);
        let prefs = Preferences::default();
        let bytes = encode(&[("A".into(), prefs.clone())]);
        for n in 0..bytes.len() {
            assert!(decode(&bytes[..n]).is_none());
        }
        let mut broken = bytes.clone();
        broken[MAGIC.len() + 7] = b'B';
        for bad in [
            broken,
            vec![0; MAX_BYTES + 1],
            encode(&[("a".into(), prefs.clone()), ("A".into(), prefs.clone())]),
            encode(&[(" A".into(), prefs)]),
        ] {
            fs::write(&path, &bad)?;
            assert!(Profiles::open(&dir.0).is_err());
            assert_eq!(fs::read(&path)?, bad);
        }
        // Even correctly checksummed records must have canonical fields.
        let n = MAGIC.len() + 1;
        for (index, value) in [
            (n - 1, 0),
            (n - 1, 5),
            (n, 9),
            (n + 1, 0),
            (n + 3, 4),
            (n + 4, 12),
            (n + 5, 12),
        ] {
            let mut bad = bytes[..bytes.len() - 4].to_vec();
            bad[index] = value;
            bad.extend(checksum(&bad));
            assert!(decode(&bad).is_none());
        }
        Ok(())
    }

    #[test]
    fn competing_saves_and_unrelated_files_are_preserved() -> Result<()> {
        let dir = Temp::new("conflict")?;
        let path = dir.0.join(FILE);
        let part = dir.0.join("moon2510.profile.part");
        let mut one = Profiles::open(&dir.0)?;
        let mut two = Profiles::open(&dir.0)?;
        let prefs = Preferences::default();
        one.save("A-1", &prefs)?;
        assert!(two.save("B", &prefs).is_err());
        assert!(two.entries().is_empty());
        let mut two = Profiles::open(&dir.0)?;
        one.save("C_2", &prefs)?;
        assert!(two.save("B", &prefs).is_err());
        assert_eq!(two.entries().len(), 1);
        assert_eq!(Profiles::open(&dir.0)?.entries(), one.entries());
        assert!(!part.exists());
        fs::write(&part, b"unrelated")?;
        let error = one.save("B", &prefs).unwrap_err().to_string();
        assert!(error.contains("moon2510.profile.part"), "{error}");
        assert_eq!(fs::read(&part)?, b"unrelated");
        fs::remove_file(&part)?;
        fs::write(&path, b"unrelated")?;
        assert!(one.save("B", &prefs).is_err());
        assert_eq!(fs::read(&path)?, b"unrelated");
        fs::remove_file(&path)?;
        assert!(one.save("B", &prefs).is_err());
        assert!(!path.exists());
        Ok(())
    }

    #[cfg(unix)]
    #[test]
    fn symlinks_are_never_profile_files() -> Result<()> {
        let dir = Temp::new("link")?;
        let mut store = Profiles::open(&dir.0)?;
        let prefs = Preferences::default();
        store.save("First", &prefs)?;
        let path = dir.0.join(FILE);
        let other = dir.0.join("other");
        fs::rename(&path, &other)?;
        std::os::unix::fs::symlink(&other, &path)?;
        assert!(Profiles::open(&dir.0).is_err());
        assert!(store.save("Second", &prefs).is_err());
        assert!(path.is_symlink());
        assert_eq!(fs::read(&other)?, encode(store.entries()));
        Ok(())
    }
}
