//! Resolve archive names locally. A match always uses the actual mission
//! and active starts, never a catalogue index or a translated display label.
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
    browsing: bool,
}

fn file_name(name: &str) -> &str {
    name.rsplit(['/', '\\']).next().unwrap_or(name)
}

pub(super) fn map_label(opts: &Options) -> String {
    let name = match &opts.map {
        Map::Mission(_, name) | Map::Loose(name) => file_name(name),
        _ if opts.builders => return "Basin / Builders".into(),
        Map::Flat => return "Flat".into(),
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
    let suffix = if opts.builders { " / Builders" } else { "" };
    stem.chars()
        .take(25 - suffix.len())
        .map(|c| match c {
            'ü' | 'Ü' => 'u',
            'ä' | 'Ä' => 'a',
            'ö' | 'Ö' => 'o',
            ' ' => ' ',
            c if c.is_ascii_graphic() => c,
            _ => '?',
        })
        .chain(suffix.chars())
        .collect()
}

impl Catalog {
    pub(super) fn open(opts: &mut Options) -> Result<Self> {
        let mut maps = Vec::new();
        match &opts.map {
            Map::Browse(path) => {
                let dir = path.to_str().ok_or("Invalid archive path")?.to_owned();
                maps = host_settings::catalog(path, opts.builders, &Progress::default())?;
                let count = opts.players.unwrap_or(2);
                let selected = maps
                    .iter()
                    .position(|m| m.capacity >= count)
                    .ok_or("No skirmish maps have enough player starts")?;
                opts.map = Map::Mission(dir, maps[selected].name.clone());
                return Ok(Self {
                    maps,
                    selected,
                    browsing: true,
                });
            }
            Map::Mission(path, name)
                if opts.recover.is_none() && opts.load.is_none() && !opts.builders =>
            {
                let (mission, land) = archive(path)?.mission(name)?;
                maps.push(Entry {
                    name: name.clone(),
                    capacity: mission.starts().len().min(16) as u8,
                    terrain: super::terrain_id(&land),
                });
            }
            _ => {}
        }
        Ok(Self {
            maps,
            selected: 0,
            browsing: false,
        })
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
            browsing: true,
            maps: [("a", 14), ("b", 2), ("c", 8), ("d", 4)]
                .into_iter()
                .map(|(name, capacity)| Entry {
                    name: name.into(),
                    capacity,
                    terrain: 0,
                })
                .collect(),
        };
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
