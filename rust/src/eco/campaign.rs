//! Campaign setup, following start_campaign in src/campaignscript.cpp.
//! Bindings come from calls during the first tick. A later player choice
//! may invoke event zero and load a surface mission.

use super::{Instance, Natives, Script, TEXTS_AT};
use crate::session::invalid;
use std::collections::BTreeMap;
use std::io;

/// Relative WD names as passed to AddMission, without adding extensions.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Entry {
    pub slot: u32,
    pub mission_name: String,
    pub script_name: String,
}

/// A LoadMission request. Level zero is the surface. Loaded levels can
/// remain inactive until a later SetLevelsTakingPart call.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Level {
    pub level: u8,
    pub slot: u32,
    pub player: Option<u8>,
    pub active: bool,
}

#[derive(Clone, Debug)]
pub struct Campaign {
    entries: BTreeMap<u32, Entry>,
    levels: Vec<Level>,
    selection_event: bool,
}

impl Campaign {
    pub fn discover(script: &Script) -> io::Result<Self> {
        if script.handlers().len() != 3 || script.events().len() != 20 {
            return Err(invalid("expected a campaign script"));
        }
        let mut host = Setup {
            script,
            participating: 0,
            campaign: Self {
                entries: BTreeMap::new(),
                levels: Vec::new(),
                selection_event: script.events()[0] != 0,
            },
        };
        Instance::new(script, 0)?.tick(&mut host)?;
        for load in &mut host.campaign.levels {
            load.active = host.participating & (1 << load.level) != 0;
        }
        Ok(host.campaign)
    }

    /// Only registered slots, in ascending order. Slots may be sparse.
    pub fn missions(&self) -> impl ExactSizeIterator<Item = &Entry> {
        self.entries.values()
    }

    pub fn mission(&self, slot: u32) -> Option<&Entry> {
        self.entries.get(&slot)
    }

    /// Script requests in execution order, before any player selection.
    pub fn initial_levels(&self) -> &[Level] {
        &self.levels
    }

    pub fn has_selection_event(&self) -> bool {
        self.selection_event
    }
}

#[derive(Clone)]
struct Setup<'a> {
    script: &'a Script,
    participating: i32,
    campaign: Campaign,
}

impl Setup<'_> {
    fn text(&self, address: i32) -> io::Result<&[u8]> {
        let offset = address
            .checked_sub(TEXTS_AT)
            .and_then(|offset| u32::try_from(offset).ok())
            .ok_or_else(|| invalid("invalid campaign text address"))?;
        self.script.string(offset)
    }

    fn name(&self, address: i32) -> io::Result<String> {
        let bytes = self.text(address)?;
        if bytes.len() > 255
            || bytes.iter().any(|b| b.is_ascii_control() || *b == b':')
            || bytes
                .split(|&b| matches!(b, b'/' | b'\\'))
                .any(|part| matches!(part, b"" | b"." | b".."))
        {
            return Err(invalid("invalid relative campaign resource name"));
        }
        Ok(bytes.iter().copied().map(char::from).collect())
    }
}

impl Natives for Setup<'_> {
    fn call(&mut self, index: u32, args: &[i32], _: &mut [i32]) -> io::Result<i32> {
        match (index, args) {
            // The five AddMission variants share these fields. The rest
            // describe groups, map coordinates, travel times and next slots.
            // Limits match port/runtime/nativenumbers.cpp.
            (451..=455, [slot @ 0..=999, map, script, text_key, ..]) => {
                let slot = *slot as u32;
                self.text(*text_key)?;
                let entry = Entry {
                    slot,
                    mission_name: self.name(*map)?,
                    script_name: self.name(*script)?,
                };
                if self.campaign.entries.insert(slot, entry).is_some() {
                    return Err(invalid("unsupported campaign slot reassignment"));
                }
            }
            (435 | 436, [level @ 0..=3, slot, rest @ ..]) => {
                let level = *level as u8;
                let slot = *slot as u32;
                let player = match rest {
                    [] | [-1] => None,
                    [n @ 0..=15] => Some(*n as u8),
                    _ => return Err(invalid("invalid campaign level player")),
                };
                if self.campaign.mission(slot).is_none() {
                    return Err(invalid("campaign loaded an unregistered slot"));
                }
                if self.campaign.levels.iter().any(|load| load.level == level) {
                    return Err(invalid("unsupported campaign level reassignment"));
                }
                self.campaign.levels.push(Level {
                    level,
                    slot,
                    player,
                    active: false,
                });
            }
            (407, []) => return Ok(self.participating),
            (408, [mask]) => self.participating = *mask,
            // Void calls for presentation, player setup and mission offers.
            // No query of those effects is supported during discovery.
            (405 | 423 | 428 | 429 | 431..=434 | 445 | 449 | 450, _) => {}
            _ => {
                return Err(invalid(format!(
                    "unsupported campaign setup call #{index} or invalid arguments"
                )));
            }
        }
        Ok(0)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::archive::Library;

    fn setup(calls: &[(u32, &[i32])]) -> Script {
        let mut script = Script {
            variables_size: 8,
            events: vec![0; 20],
            handlers: vec![0; 3],
            states: vec![0],
            strings: b"Map\0Dir\\T\xe9st\0Title\0".to_vec(),
            ..Script::default()
        };
        for &(native, args) in calls {
            assert_eq!(super::super::native_args(native), Some(args.len()));
            for arg in args.iter().rev() {
                script.code.push(0xb8);
                script.code.extend(arg.to_le_bytes());
                script.code.push(0x50);
            }
            script.code.push(0xe8);
            script.links.insert(script.code.len() as u32, native);
            script.code.extend([0; 4]);
        }
        script.code.extend([0xb8, 0, 0, 0, 0, 0xc2, 4, 0]);
        script
    }

    const ADD: [i32; 10] = [17, TEXTS_AT, TEXTS_AT + 4, TEXTS_AT + 13, 0, 0, 0, 0, 0, 0];

    #[test]
    fn sparse_registration_and_final_participation_mask() {
        let mut next = [0; 14];
        next[..10].copy_from_slice(&ADD);
        next[0] = 2;
        let script = setup(&[
            (451, &ADD),
            (455, &next),
            (408, &[4]),
            (435, &[2, 17, 3]),
            (436, &[0, 2]),
            (408, &[1]),
        ]);
        let campaign = Campaign::discover(&script).unwrap();
        assert_eq!(
            campaign.missions().map(|e| e.slot).collect::<Vec<_>>(),
            [2, 17]
        );
        assert!(campaign.mission(0).is_none());
        let entry = campaign.mission(17).unwrap();
        assert_eq!(entry.mission_name, "Map");
        assert_eq!(entry.script_name, "Dir\\Tést");
        assert_eq!(
            campaign.initial_levels(),
            [
                Level {
                    level: 2,
                    slot: 17,
                    player: Some(3),
                    active: false
                },
                Level {
                    level: 0,
                    slot: 2,
                    player: None,
                    active: true
                },
            ]
        );
        assert!(!campaign.has_selection_event());
    }

    #[test]
    fn registration_alone_does_not_load_a_level() {
        let mut script = setup(&[(451, &ADD)]);
        script.events[0] = script.code.len() as u32;
        script.code.extend([0xb8, 0, 0, 0, 0, 0xc2, 8, 0]);
        let campaign = Campaign::discover(&script).unwrap();
        assert!(campaign.has_selection_event());
        assert!(campaign.initial_levels().is_empty());
        script.events.push(0);
        assert!(Campaign::discover(&script).is_err());
    }

    #[test]
    fn reject_invalid_setup_and_unsupported_calls() {
        for (index, value) in [(0, 1000), (1, 0), (2, i32::MIN), (3, i32::MAX)] {
            let mut bad = ADD;
            bad[index] = value;
            assert!(Campaign::discover(&setup(&[(451, &bad)])).is_err());
        }
        let mut traversal = setup(&[(451, &ADD)]);
        traversal.strings[..3].copy_from_slice(b"../");
        assert!(Campaign::discover(&traversal).is_err());
        for call in [
            (451, &ADD[..]),
            (436, &[4, 17]),
            (436, &[0, 0]),
            (435, &[2, 17, 16]),
            (5, &[2]),
        ] {
            assert!(Campaign::discover(&setup(&[(451, &ADD), call])).is_err());
        }
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_campaigns() -> io::Result<()> {
        let root = std::path::PathBuf::from(std::env::var_os("MOON_WD").expect("set MOON_WD"));
        let archive = Library::open(&root)?;
        let mut counts = (0, 0, 0, 0);
        for name in archive.scripts() {
            let script = archive.script(name)?;
            if script.events().len() != 20 {
                continue;
            }
            let campaign = Campaign::discover(&script)?;
            counts.0 += 1;
            counts.1 += campaign.missions().len();
            counts.2 += campaign.initial_levels().len();
            if campaign
                .initial_levels()
                .iter()
                .any(|l| l.level == 0 && l.active)
            {
                counts.3 += 1;
            } else {
                assert!(campaign.has_selection_event());
            }
            for entry in campaign.missions() {
                archive.mission(&format!("Levels\\{}", entry.mission_name))?;
                let mission =
                    archive.script(&format!("Scripts\\Campaigns\\{}", entry.script_name))?;
                assert_eq!(mission.events().len(), 22);
            }
        }
        assert_eq!(counts, (9, 48, 18, 6));
        Ok(())
    }
}
