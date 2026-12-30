//! Resolve archive names locally. A match always uses the actual mission
//! and active starts, never a catalogue index or a translated display label.
use super::{Map, Options, Result};
use crate::archive;

#[derive(Default)]
pub(super) struct Catalog {
    maps: Vec<(String, u8)>,
    selected: usize,
}

fn file_name(name: &str) -> &str {
    name.rsplit(['/', '\\']).next().unwrap_or(name)
}

pub(super) fn map_label(opts: &Options) -> String {
    let name = match &opts.map {
        Map::Mission(_, name) | Map::Loose(name) => file_name(name),
        _ if opts.builders => return "Basin / Builders".into(),
        _ => return "Arena".into(),
    };
    let stem = match name.rsplit_once('.') {
        Some((stem, ext)) if ext.eq_ignore_ascii_case("mis") || ext.eq_ignore_ascii_case("lnd") => {
            stem
        }
        _ => name,
    };
    // The bitmap font has a limited alphabet. Preserve the original path
    // for lookup, including spaces, case and non-ASCII characters.
    stem.chars()
        .take(25)
        .map(|c| match c {
            'ü' | 'Ü' => 'u',
            'ä' | 'Ä' => 'a',
            'ö' | 'Ö' => 'o',
            ' ' => ' ',
            c if c.is_ascii_graphic() => c,
            _ => '?',
        })
        .collect()
}

impl Catalog {
    pub(super) fn open(opts: &mut Options) -> Result<Self> {
        let mut maps = Vec::new();
        match &opts.map {
            Map::Browse(path) => {
                let dir = path.to_str().ok_or("Invalid archive path")?.to_owned();
                let data = archive(path)?;
                for name in data.missions().filter(|n| !file_name(n).starts_with('!')) {
                    let Ok((m, _)) = data.mission(name) else {
                        continue;
                    };
                    let capacity = m.starts().len().min(16) as u8;
                    if capacity >= 2 {
                        maps.push((name.to_owned(), capacity));
                    }
                }
                maps.sort_by_cached_key(|(name, _)| (name.to_ascii_lowercase(), name.clone()));
                let count = opts.players.unwrap_or(2);
                let selected = maps
                    .iter()
                    .position(|(_, cap)| *cap >= count)
                    .ok_or("No skirmish maps have enough player starts")?;
                opts.map = Map::Mission(dir, maps[selected].0.clone());
                return Ok(Self { maps, selected });
            }
            Map::Mission(path, name) if opts.recover.is_none() => {
                let (mission, _) = archive(path)?.mission(name)?;
                maps.push((name.clone(), mission.starts().len().min(16) as u8));
            }
            _ => {}
        }
        Ok(Self { maps, selected: 0 })
    }

    pub(super) fn capacity(&self) -> u8 {
        self.maps.get(self.selected).map_or(16, |m| m.1)
    }

    pub(super) fn next(&self, opts: &mut Options, forward: bool) -> Option<usize> {
        let Map::Mission(_, name) = &mut opts.map else {
            return None;
        };
        let n = self.maps.len();
        let count = opts.players.unwrap_or(2);
        for offset in 1..n {
            let at = (self.selected + if forward { offset } else { n - offset }) % n;
            if self.maps[at].1 >= count {
                name.clone_from(&self.maps[at].0);
                return Some(at);
            }
        }
        None
    }

    pub(super) fn select(&mut self, index: usize) {
        self.selected = index;
    }

    pub(super) fn can_cycle(&self, count: u8) -> bool {
        self.maps
            .iter()
            .enumerate()
            .any(|(index, (_, cap))| index != self.selected && *cap >= count)
    }
}

#[cfg(test)]
mod tests {
    use super::super::resize;
    use super::*;
    #[test]
    fn map_arrows_respect_roster_and_wrap_in_both_directions() -> Result<()> {
        let mut opts = crate::options::parse(
            "skirmish".into(),
            ["--mission", "maps", "a", "--teams", "0,1"]
                .into_iter()
                .map(String::from),
        )?;
        let mut catalog = Catalog {
            selected: 0,
            maps: vec![
                ("a".into(), 14),
                ("b".into(), 2),
                ("c".into(), 8),
                ("d".into(), 4),
            ],
        };
        resize(&mut opts, 8);
        let teams = opts.teams.clone();
        assert!(catalog.can_cycle(8));
        for forward in [true, false] {
            for expected in [2, 0] {
                let index = catalog.next(&mut opts, forward).unwrap();
                assert_eq!(index, expected);
                catalog.select(index);
                assert_eq!(opts.players, Some(8));
                assert_eq!(opts.teams, teams);
            }
        }
        resize(&mut opts, 14);
        assert!(!catalog.can_cycle(14));
        assert_eq!(catalog.next(&mut opts, true), None);
        assert!(matches!(opts.map, Map::Mission(_, ref name) if name == "a"));
        Ok(())
    }
}
