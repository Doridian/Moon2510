//! Resolve archive names locally. A match always uses the actual mission
//! and active starts or placements, never a catalogue index or a translated display label.
use super::{Map, Options, Result};
use crate::{
    archive,
    host_settings::{self, Entry},
    network_status::Progress,
};

#[derive(Default)]
pub(super) struct Catalog {
    maps: Vec<Entry>,
    selected: usize,
    pub(super) browsing: bool,
    archive_path: Option<String>,
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub(super) struct Choice {
    pub index: usize,
    pub label: String,
    pub capacity: u8,
    pub selected: bool,
}

fn file_name(name: &str) -> &str {
    name.rsplit(['/', '\\']).next().unwrap_or(name)
}

fn label_chars(name: &str) -> impl Iterator<Item = char> + '_ {
    let name = file_name(name);
    let stem = match name.rsplit_once('.') {
        Some((stem, ext)) if ext.eq_ignore_ascii_case("mis") || ext.eq_ignore_ascii_case("lnd") => {
            stem
        }
        _ => name,
    };
    // The bitmap font has a limited alphabet. Preserve the original path
    // for lookup, including spaces, case and non-ASCII characters.
    stem.chars().map(|c| match c {
        'ü' | 'Ü' => 'u',
        'ä' | 'Ä' => 'a',
        'ö' | 'Ö' => 'o',
        ' ' => ' ',
        c if c.is_ascii_graphic() => c,
        _ => '?',
    })
}

pub(super) fn map_label(opts: &Options) -> String {
    let name = match &opts.map {
        Map::Mission(_, name) | Map::Loose(name) => name,
        _ if opts.builders => return "Basin / Builders".into(),
        Map::Flat => return "Flat".into(),
        _ => return "Arena".into(),
    };
    let suffix = if opts.builders {
        " / Builders"
    } else if opts.placements.is_some() {
        " / Placements"
    } else {
        ""
    };
    label_chars(name)
        .take(25 - suffix.len())
        .chain(suffix.chars())
        .collect()
}

impl Catalog {
    pub(super) fn open(opts: &mut Options) -> Result<Self> {
        let mut maps = Vec::new();
        match &opts.map {
            Map::Browse(path) => {
                let dir = path.to_str().ok_or("Invalid archive path")?.to_owned();
                maps = host_settings::catalog(
                    path,
                    opts.builders,
                    opts.placements.as_deref(),
                    &Progress::default(),
                )?;
                let count = opts.players.unwrap_or(2);
                let selected = maps
                    .iter()
                    .position(|m| m.capacity >= count)
                    .ok_or("No skirmish maps support this many players")?;
                opts.map = Map::Mission(dir.clone(), maps[selected].name.clone());
                return Ok(Self {
                    maps,
                    selected,
                    browsing: true,
                    archive_path: Some(dir),
                });
            }
            Map::Mission(path, name)
                if opts.recover.is_none() && opts.load.is_none() && !opts.builders =>
            {
                let (mission, land) = archive(path)?.mission(name)?;
                let terrain = super::terrain_id(&land);
                let capacity = if let Some(params) = &opts.placements {
                    // Only owners with usable units survive deployment.
                    crate::Deployment::read(
                        land,
                        &mission,
                        &archive(params)?.parameters()?,
                        opts.seed.unwrap_or(2510),
                    )?
                    .slots()
                    .len()
                } else {
                    mission.starts().len()
                };
                maps.push(Entry {
                    name: name.clone(),
                    capacity: capacity.min(16) as u8,
                    terrain,
                });
            }
            _ => {}
        }
        Ok(Self {
            maps,
            ..Self::default()
        })
    }

    #[cfg(test)]
    pub(super) fn with_maps(maps: Vec<Entry>, selected: usize) -> Self {
        Self {
            maps,
            selected,
            browsing: true,
            archive_path: None,
        }
    }

    pub(super) fn choices(&self, count: u8) -> Vec<Choice> {
        if !self.browsing {
            return Vec::new();
        }
        self.maps
            .iter()
            .enumerate()
            .filter(|(_, entry)| entry.capacity >= count)
            .map(|(index, entry)| Choice {
                index,
                label: label_chars(&entry.name).collect(),
                capacity: entry.capacity,
                selected: index == self.selected,
            })
            .collect()
    }

    // Read one directory for the lifetime of the picker. Confirmation
    // independently reopens the exact member using the active options.
    pub(super) fn preview_archive(&self) -> Option<crate::Archive> {
        archive(self.archive_path.as_deref()?).ok()
    }

    pub(super) fn member(&self, index: usize) -> Option<&Entry> {
        self.maps.get(index)
    }

    // A list selection names one specific mission, even when another entry
    // shares its terrain or display label. Never cycle past a failed preview.
    fn candidate(&self, opts: &Options, index: usize) -> Result<(Map, super::Session)> {
        let Map::Mission(path, _) = &opts.map else {
            return Err("Select a local map archive.".into());
        };
        if !self.browsing || self.archive_path.as_ref().is_some_and(|dir| dir != path) {
            return Err("Map archive changed. Reopen setup.".into());
        }
        let entry = self.maps.get(index).ok_or("Invalid map selection")?;
        if entry.capacity < opts.players.unwrap_or(2) {
            return Err("This map does not support the current roster.".into());
        }
        let mut candidate = opts.clone();
        candidate.map = Map::Mission(path.clone(), entry.name.clone());
        let game = super::Setup::preview(&candidate)?;
        if super::terrain_id(game.world().land()) != entry.terrain {
            return Err("Terrain changed. Reopen setup.".into());
        }
        Ok((candidate.map, game))
    }

    pub(super) fn choose(&mut self, opts: &mut Options, index: usize) -> Result<super::Session> {
        let (map, game) = self.candidate(opts, index)?;
        opts.map = map;
        self.selected = index;
        Ok(game)
    }

    // Search only on an explicit request. Leave the current option,
    // catalog cursor and preview intact on any error or no match.
    pub(super) fn alternative(&mut self, opts: &mut Options) -> Result<super::Session> {
        for offset in 1..self.maps.len() {
            let index = (self.selected + offset) % self.maps.len();
            if self.maps[index].capacity < opts.players.unwrap_or(2) {
                continue;
            }
            let (map, game) = self.candidate(opts, index)?;
            if game.finished() || super::Setup::placement_advice(opts, &game).is_some() {
                continue;
            }
            opts.map = map;
            self.selected = index;
            return Ok(game);
        }
        Err("No alternative found. Try other teams or players.".into())
    }

    pub(super) fn matching(
        &self,
        opts: &Options,
        settings: &moon2510::peer::HostSettings,
    ) -> Result<(usize, Options, super::Session)> {
        if self.browsing {
            return host_settings::locate(
                opts,
                settings,
                &self.maps,
                Some(self.selected),
                &Progress::default(),
            );
        }
        let mut candidate = opts.clone();
        host_settings::apply(&mut candidate, settings)?;
        let game = super::Setup::preview(&candidate)?;
        host_settings::verify(&game, settings)?;
        Ok((self.selected, candidate, game))
    }

    pub(super) fn select(&mut self, selected: usize) {
        self.selected = selected;
    }

    pub(super) fn capacity(&self) -> u8 {
        self.maps.get(self.selected).map_or(16, |m| m.capacity)
    }

    fn next(&self, opts: &mut Options, forward: bool, from: usize) -> Option<usize> {
        let Map::Mission(_, name) = &mut opts.map else {
            return None;
        };
        let n = self.maps.len();
        let count = opts.players.unwrap_or(2);
        for offset in 1..n {
            let at = (from + if forward { offset } else { n - offset }) % n;
            if self.maps[at].capacity >= count {
                name.clone_from(&self.maps[at].name);
                return Some(at);
            }
        }
        None
    }

    // A map can have enough start markers without enough connected ore
    // sites. Try each candidate once. Invalid data remains an error.
    pub(super) fn preview(
        &mut self,
        opts: &mut Options,
        direction: Option<bool>,
    ) -> Result<super::Session> {
        let mut at = self.selected;
        let mut advance = direction.is_some();
        let mut fallback = None;
        loop {
            if advance {
                let Some(next) = self
                    .next(opts, direction.unwrap_or(true), at)
                    .filter(|index| *index != self.selected)
                else {
                    if let Some((map, game)) = fallback {
                        opts.map = map;
                        return Ok(game);
                    }
                    return Err("No other map supports this roster".into());
                };
                at = next;
            }
            match super::Setup::preview(opts) {
                // Start on a playable map if possible. Players can still
                // inspect isolated starts or fix them by changing teams.
                Ok(game)
                    if direction.is_none()
                        && !opts.builders
                        && !self.maps.is_empty()
                        && game.finished() =>
                {
                    fallback.get_or_insert_with(|| (opts.map.clone(), game));
                    advance = true;
                }
                Ok(game) => {
                    self.selected = at;
                    return Ok(game);
                }
                Err(error)
                    if opts.builders
                        && self.maps.len() > 1
                        && error
                            .downcast_ref::<std::io::Error>()
                            .is_some_and(|e| e.kind() == std::io::ErrorKind::Unsupported) =>
                {
                    advance = true;
                }
                Err(error) => return Err(error),
            }
        }
    }

    pub(super) fn can_cycle(&self, count: u8) -> bool {
        self.maps
            .iter()
            .enumerate()
            .any(|(index, m)| index != self.selected && m.capacity >= count)
    }
}

#[cfg(test)]
use super::map_archives as maps;

#[cfg(test)]
mod tests {
    use super::super::resize;
    use super::*;
    use std::fs;

    #[test]
    fn full_builder_roster_filters_catalog_and_cycles_only_eligible_terrain() -> Result<()> {
        let mut opts = crate::options::parse(
            "skirmish".into(),
            "--builders --mission wd first --players 16"
                .split_whitespace()
                .map(String::from),
        )?;
        let catalog = Catalog::with_maps(
            [("first", 16), ("small", 4), ("second", 16)]
                .into_iter()
                .map(|(name, capacity)| Entry {
                    name: name.into(),
                    capacity,
                    terrain: 1,
                })
                .collect(),
            0,
        );
        assert_eq!(catalog.capacity(), 16);
        assert_eq!(
            catalog
                .choices(16)
                .iter()
                .map(|c| c.index)
                .collect::<Vec<_>>(),
            [0, 2]
        );
        assert!(catalog.can_cycle(16));
        assert_eq!(catalog.next(&mut opts, true, 0), Some(2));
        assert_eq!(map_label(&opts), "second / Builders");
        Ok(())
    }

    #[test]
    fn choices_keep_archive_order_indices_and_full_ascii_stems() {
        assert!(Catalog::default().choices(2).is_empty());
        let mut catalog = Catalog::with_maps(
            [
                ("dir/Short.MIS", 2),
                ("one\\München river crossing north of the city.mis", 6),
                ("dir/Bad\nFontΩ.mis", 3),
                ("two/Munchen river crossing north of the city.MIS", 4),
            ]
            .into_iter()
            .map(|(name, capacity)| Entry {
                name: name.into(),
                capacity,
                terrain: 1,
            })
            .collect(),
            3,
        );
        let label = "Munchen river crossing north of the city";
        assert_eq!(
            catalog.choices(4),
            [
                Choice {
                    index: 1,
                    label: label.into(),
                    capacity: 6,
                    selected: false
                },
                Choice {
                    index: 3,
                    label: label.into(),
                    capacity: 4,
                    selected: true
                },
            ]
        );
        assert_eq!(catalog.choices(2)[2].label, "Bad?Font?");
        assert!(catalog.choices(7).is_empty());
        catalog.browsing = false;
        assert!(catalog.choices(2).is_empty());
    }

    struct MapFile(std::path::PathBuf);

    impl Drop for MapFile {
        fn drop(&mut self) {
            let _ = fs::remove_file(&self.0);
        }
    }

    fn fixture(tag: &str, bytes: Vec<u8>) -> Result<(MapFile, Options)> {
        let file = MapFile(
            std::env::temp_dir().join(format!("moon-catalog-{tag}-{}.wd", std::process::id())),
        );
        fs::write(&file.0, bytes)?;
        let opts = crate::options::parse(
            "skirmish".into(),
            [
                "--browse",
                file.0.to_str().unwrap(),
                "--players",
                "2",
                "--teams",
                "9,4",
                "--seed",
                "712",
                "--fog",
            ]
            .into_iter()
            .map(String::from),
        )?;
        Ok((file, opts))
    }

    #[test]
    fn picking_a_row_then_using_enter_only_changes_the_preview() -> Result<()> {
        use super::super::{Action, KeyCode, Picker, Setup};
        let (_file, opts) = fixture("menu", maps::archive(false))?;
        let mut setup = Setup::new(opts)?;
        let before = setup.preview_save();
        assert_eq!(map_label(&setup.opts), "ADecoy");
        assert!(setup.apply(setup.key(KeyCode::KeyM).unwrap()).is_none());
        let pick = setup.maps.as_ref().unwrap().click([100., 174.]).unwrap();
        assert!(setup.apply(Action::Maps(pick)).is_none());
        assert!(setup.maps.is_none() && setup.error.is_none());
        assert_eq!(map_label(&setup.opts), "ZLocal");
        assert_ne!(setup.preview_save(), before);
        for key in [KeyCode::KeyM, KeyCode::Home, KeyCode::Enter] {
            assert!(setup.apply(setup.key(key).unwrap()).is_none());
        }
        assert!(setup.maps.is_none() && setup.error.is_none());
        assert_eq!(setup.preview_save(), before);
        Ok(())
    }

    #[test]
    fn isolated_starts_can_be_inspected_by_exact_index() -> Result<()> {
        // Split the two starts with a channel wider than the stock gun range.
        let mut islands = maps::archive(false);
        const WATER: usize = 8 + 24 + 5 * 32 * 16 + 4;
        for y in 0..16 {
            for x in 10..=18 {
                let at = WATER + 2 * (y * 32 + x);
                islands[at..at + 2].copy_from_slice(&0x900u16.to_le_bytes());
            }
        }
        let (_file, mut opts) = fixture("isolated", islands)?;
        let mut catalog = Catalog::open(&mut opts)?;
        assert!(catalog.choose(&mut opts, 1)?.finished());
        assert_eq!(catalog.selected, 1);
        assert_eq!(map_label(&opts), "ZLocal");
        // Both missions share this terrain. A failed search must
        // preserve the exact row and the selected preview.
        assert!(catalog.alternative(&mut opts).is_err());
        assert_eq!(catalog.selected, 1);
        assert_eq!(map_label(&opts), "ZLocal");
        Ok(())
    }

    #[test]
    fn alternative_wraps_and_retains_the_same_roster() -> Result<()> {
        let (_file, mut opts) = fixture("wrap", maps::archive(false))?;
        let mut catalog = Catalog::open(&mut opts)?;
        catalog.choose(&mut opts, 1)?;
        let next = catalog.alternative(&mut opts)?;
        assert_eq!(catalog.selected, 0);
        assert_eq!(map_label(&opts), "ADecoy");
        assert_eq!(next.world().team(crate::Player(0)), Some(9));
        assert_eq!(next.world().team(crate::Player(1)), Some(4));
        assert!(next.world().fog_enabled() && !next.finished());
        Ok(())
    }

    #[test]
    fn exact_preview_preserves_the_roster_and_failed_choices_do_not_commit() -> Result<()> {
        let (file, mut opts) = fixture("exact", maps::archive(false))?;
        let path = file.0.to_str().unwrap();
        let mut catalog = Catalog::open(&mut opts)?;
        let first = catalog.choose(&mut opts, 0)?.save();
        let game = catalog.choose(&mut opts, 1)?;
        assert_ne!(game.save(), first);
        assert_eq!(game.world().team(crate::Player(0)), Some(9));
        assert_eq!(game.world().team(crate::Player(1)), Some(4));
        assert!(game.world().fog_enabled());
        assert_eq!(catalog.selected, 1);
        assert_eq!(map_label(&opts), "ZLocal");

        // A different archive must not be substituted for the one browsed.
        let mut other = opts.clone();
        let (copy, _) = fixture("copy", maps::archive(false))?;
        other.map = Map::Mission(
            copy.0.to_str().unwrap().into(),
            catalog.maps[1].name.clone(),
        );
        assert!(catalog.choose(&mut other, 0).is_err());
        assert_eq!(map_label(&other), "ZLocal");
        other.map = Map::Arena;
        assert!(catalog.choose(&mut other, 0).is_err());
        assert!(matches!(other.map, Map::Arena));
        let mut larger = opts.clone();
        resize(&mut larger, 3);
        assert!(catalog.choose(&mut larger, 0).is_err());
        assert_eq!(larger.players, Some(3));
        assert_eq!(map_label(&larger), "ZLocal");
        assert!(catalog.choose(&mut opts, usize::MAX).is_err());

        // A replacement archive may still contain the requested member.
        // A changed corner, a missing mission and corrupt bytes all fail
        // without moving the selection or replacing the options.
        let mut changed = maps::decoy_only();
        assert_eq!(&changed[8..12], b"LD\0\x03");
        changed[8 + 24] += 1;
        for bytes in [changed, maps::archive(true), Vec::new()] {
            fs::write(&file.0, bytes)?;
            assert!(catalog.choose(&mut opts, 0).is_err());
            assert_eq!(catalog.selected, 1);
            assert!(matches!(&opts.map, Map::Mission(dir, name)
                if dir == path && name == &catalog.maps[1].name));
            assert_eq!(opts.teams.as_deref(), Some(&[9, 4][..]));
            assert_eq!(opts.seed, Some(712));
            assert!(opts.fog);
        }
        fs::write(&file.0, maps::archive(false))?;
        assert_eq!(catalog.choose(&mut opts, 0)?.save(), first);
        assert_eq!(catalog.selected, 0);
        Ok(())
    }

    #[test]
    fn map_arrows_respect_roster_and_wrap_in_both_directions() -> Result<()> {
        let mut opts = crate::options::parse(
            "skirmish".into(),
            ["--mission", "maps", "a", "--teams", "0,1"]
                .into_iter()
                .map(String::from),
        )?;
        let mut catalog = Catalog::with_maps(
            [("a", 14), ("b", 2), ("c", 8), ("d", 4)]
                .into_iter()
                .map(|(name, capacity)| Entry {
                    name: name.into(),
                    capacity,
                    terrain: 0,
                })
                .collect(),
            0,
        );
        resize(&mut opts, 8);
        let teams = opts.teams.clone();
        assert!(catalog.can_cycle(8));
        for forward in [true, false] {
            for expected in [2, 0] {
                let index = catalog.next(&mut opts, forward, catalog.selected).unwrap();
                assert_eq!(index, expected);
                catalog.selected = index;
                assert_eq!(opts.players, Some(8));
                assert_eq!(opts.teams, teams);
            }
        }
        resize(&mut opts, 14);
        assert!(!catalog.can_cycle(14));
        assert_eq!(catalog.next(&mut opts, true, catalog.selected), None);
        assert!(matches!(opts.map, Map::Mission(_, ref name) if name == "a"));
        Ok(())
    }
}
