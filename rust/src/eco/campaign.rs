//! Campaign setup and player choice, following start_campaign in
//! src/campaignscript.cpp and tick_campaign in src/script.cpp.
//! Bindings come from calls during the first tick. A later player choice
//! may invoke event zero and load a surface mission. Campaign events are
//! separate from the missions reporting results and messages.

use super::{Instance, Natives, Script, TEXTS_AT, machine, native_args};
use crate::session::invalid;
use std::collections::BTreeMap;
use std::io;

mod selection;
pub use selection::CampaignRuntime;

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

/// A mission event requested by the campaign. The caller owns the mission
/// VMs. Missing handlers in a mission are ignored by Instance::event.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct MissionMessage {
    pub level: u8,
    pub slot: u32,
    pub event: usize,
    pub args: [i32; 4],
}

// One call can synchronously reenter the campaign and enqueue up to
// four mission events. Bound both nesting and total work across a save.
const MAX_BROADCASTS: usize = 64;
const MAX_DEPTH: usize = 4;

#[derive(Clone, Debug)]
pub struct Campaign {
    entries: BTreeMap<u32, Entry>,
    levels: Vec<Level>,
    selection_event: bool,
}

impl Campaign {
    pub fn discover(script: &Script) -> io::Result<Self> {
        Ok(CampaignRuntime::start(script)?.campaign().clone())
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
    levels: Vec<Level>,
    menu: selection::Menu,
    registering: bool,
    last_surface: Option<u32>,
    ended: bool,
    broadcasts: usize,
    depth: usize,
    messages: Vec<MissionMessage>,
}

impl Setup<'_> {
    fn begin_broadcast(&mut self) -> io::Result<()> {
        if self.broadcasts >= MAX_BROADCASTS || self.depth >= MAX_DEPTH {
            return Err(invalid("campaign broadcast limit reached"));
        }
        self.broadcasts += 1;
        self.depth += 1;
        Ok(())
    }

    // native_call_event_in_all_scripts in src/natives_mission.cpp invokes
    // the campaign first, using the caller's live script variables. A
    // nested Instance::event would instead start with stale variables.
    fn broadcast(&mut self, event: usize, args: [i32; 4], words: &mut [i32]) -> io::Result<()> {
        self.begin_broadcast()?;
        let script = self.script;
        let entry = script.events()[12 + event];
        if entry != 0 {
            let budget = words[1];
            machine::run(script, entry, words, 0, &args, &mut |index, stack, vars| {
                let count = native_args(index).ok_or_else(|| invalid("unknown campaign native"))?;
                let args = stack
                    .get(..count)
                    .ok_or_else(|| invalid("short campaign call"))?;
                Ok((count, self.call(index, args, vars)?))
            })?;
            if script.states().get(words[0] as usize).is_none() || words[1] != budget {
                return Err(invalid("invalid campaign event state"));
            }
        }
        self.send_to_levels(event, args);
        Ok(())
    }

    fn send_to_levels(&mut self, event: usize, args: [i32; 4]) {
        self.depth -= 1;
        // The engine iterates by level number, including inactive bases.
        for level in 0..4 {
            if let Some(load) = self.levels.iter().find(|l| l.level == level) {
                self.messages.push(MissionMessage {
                    level,
                    slot: load.slot,
                    event: 14 + event,
                    args,
                });
            }
        }
    }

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
    fn call(&mut self, index: u32, args: &[i32], words: &mut [i32]) -> io::Result<i32> {
        match (index, args) {
            // Only eight event slots exist in both script tables.
            (403, [event @ 0..=7, a, b, c, d]) => {
                self.broadcast(*event as usize, [*a, *b, *c, *d], words)?;
            }
            // The five AddMission variants share these fields. The rest
            // describe groups, map coordinates, travel times and next slots.
            // Limits match port/runtime/nativenumbers.cpp.
            (451..=455, [slot @ 0..=999, map, script, text_key, groups, ..])
                if self.registering =>
            {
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
                self.menu
                    .register(slot, *groups, [args[7], args[8], args[9]], &args[10..]);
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
                if self.levels.iter().any(|load| load.level == level) {
                    return Err(invalid("unsupported campaign level reassignment"));
                }
                if level == 0 {
                    self.last_surface = Some(slot);
                }
                self.levels.push(Level {
                    level,
                    slot,
                    player,
                    active: self.participating & (1 << level) != 0,
                });
            }
            // native_end_game_with_film ends the game even when no movie
            // is available. A headless campaign never opens media files.
            (406, [name]) => {
                if *name != 0 {
                    self.text(*name)?;
                }
                self.ended = true;
            }
            (407, []) => return Ok(self.participating),
            (408, [mask]) => {
                self.participating = *mask;
                for level in &mut self.levels {
                    level.active = self.participating & (1 << level.level) != 0;
                }
            }
            // PresentMission keeps the slot through the post-destruction event.
            (437, []) => return Ok(self.last_surface.map_or(-1, |slot| slot as i32)),
            (421 | 422 | 429 | 438..=450, _) => return self.menu.call(index, args),
            // Void presentation and player setup effects. Queries depending
            // on those effects, mission events and custom timers fail closed.
            (405 | 423 | 428 | 431..=434, _) => {}
            _ => {
                return Err(invalid(format!(
                    "unsupported campaign call #{index} or invalid arguments"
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
        emit_calls(&mut script, calls);
        script.code.extend([0xb8, 0, 0, 0, 0, 0xc2, 4, 0]);
        script
    }

    fn emit_calls(script: &mut Script, calls: &[(u32, &[i32])]) {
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
    }

    const ADD: [i32; 10] = [17, TEXTS_AT, TEXTS_AT + 4, TEXTS_AT + 13, 0, 0, 0, 0, 0, 0];

    fn chooser() -> Script {
        let register = |id, groups| {
            let mut entry = ADD;
            entry[0] = id;
            entry[4] = groups;
            entry
        };
        let mut script = setup(&[
            (451, &register(1, 1)),
            (451, &register(3, 2)),
            (451, &register(5, 3)),
            (451, &register(7, 1)),
            (451, &register(9, 1)),
            (445, &[1, 1]),    // Open all groups sharing bit zero.
            (448, &[3, 1, 1]), // Offer only group one under mask three.
            (450, &[3, 1]),    // Offered, but closed.
            (422, &[7, 2]),    // Already resolved.
            (408, &[1]),
            (429, &[1]),
        ]);
        let delay = script.code.len() - 7;
        script.code[delay] = 12;
        script.events[0] = script.code.len() as u32;
        // LoadMission(0, event_arg). Read the slot from the real event
        // frame, so successful selection depends on the actual argument.
        script.code.extend([0x55, 0x8b, 0xec, 0x8b, 0x45, 12, 0x50]);
        script.code.extend([0xb8, 0, 0, 0, 0, 0x50, 0xe8]);
        script.links.insert(script.code.len() as u32, 436);
        script.code.extend([0, 0, 0, 0, 0x5d, 0xc2, 8, 0]);
        script
    }

    #[test]
    fn choose_only_open_offered_unresolved_slots_and_replay_the_vm() -> io::Result<()> {
        let script = chooser();
        let mut game = CampaignRuntime::start(&script)?;
        assert_eq!(game.choices().map(|e| e.slot).collect::<Vec<_>>(), [1, 9]);
        let initial = game.save();
        for slot in [0, 3, 5, 7, u32::MAX] {
            assert!(game.select(slot).is_err());
            assert_eq!(game.save(), initial);
        }
        for slot in [1, 9] {
            let mut selected = CampaignRuntime::restore(&script, &initial)?;
            selected.tick()?;
            selected.select(slot)?;
            assert_eq!(selected.ticks(), 2);
            assert!(selected.campaign().initial_levels().is_empty());
            assert!(selected.levels()[0].active);
            assert_eq!(selected.levels()[0].slot, slot);
            assert!(selected.select(slot).is_err());
            let bytes = selected.save();
            let mut resumed = CampaignRuntime::restore(&script, &bytes)?;
            assert_eq!(resumed.levels(), selected.levels());
            assert!(!resumed.can_choose());
            resumed.tick()?;
            selected.tick()?;
            assert_eq!(resumed.save(), selected.save());
        }
        Ok(())
    }

    #[test]
    fn failed_event_rolls_back_tick_menu_and_level_changes() -> io::Result<()> {
        let mut script = chooser();
        let after_load = script.code.len() - 4;
        script.code[after_load] = 0xff;
        let mut game = CampaignRuntime::start(&script)?;
        let before = game.save();
        assert!(game.select(1).is_err());
        assert!(game.can_choose());
        assert!(game.levels().is_empty());
        assert_eq!(before, game.save());
        Ok(())
    }

    fn two_levels() -> Script {
        let mut second = ADD;
        second[0] = 3;
        let mut script = setup(&[
            (451, &ADD),
            (451, &second),
            (435, &[1, 3, 2]),
            (436, &[0, 17]),
            (408, &[1]),
        ]);
        let delay = script.code.len() - 7;
        script.code[delay] = 12;
        for (index, calls) in [
            (1, &[(408, &[3][..])][..]),
            (2, &[(422, &[17, 1][..]), (429, &[1][..])][..]),
            (3, &[(449, &[3, 1][..]), (450, &[3, 1][..])][..]),
            (0, &[(436, &[0, 3][..])][..]),
        ] {
            script.events[index] = script.code.len() as u32;
            emit_calls(&mut script, calls);
            let words = [2, 3, 3, 4][index];
            script.code.extend([0xb8, 0, 0, 0, 0, 0xc2, 4 * words, 0]);
        }
        script
    }

    #[test]
    fn replay_messages_completion_and_reselection_in_order() -> io::Result<()> {
        let script = two_levels();
        let mut run = CampaignRuntime::start(&script)?;
        assert_eq!(run.outcome(17), Some(0));
        assert_eq!(run.outcome(2), None);
        run.tick()?;
        run.tell_campaign(8, 0)?;
        assert_eq!(run.ticks(), 1);
        run.finish_surface(true)?;
        assert_eq!(run.ticks(), 2);
        assert_eq!(run.outcome(17), Some(1));
        assert!(run.levels()[0].active && run.levels()[0].level == 1);
        assert_eq!(run.choices().map(|e| e.slot).collect::<Vec<_>>(), [3]);
        assert!(run.finish_surface(false).is_err());
        run.select(3)?;
        assert_eq!(run.ticks(), 3);
        assert_eq!(run.levels()[1].slot, 3);
        let saved = run.save();
        let resumed = CampaignRuntime::restore(&script, &saved)?;
        assert_eq!(resumed.levels(), run.levels());
        assert_eq!(resumed.outcome(17), Some(1));
        assert_eq!(saved, resumed.save());
        // Recompute the outer checksum after moving the choice before
        // mission completion, and after forging a non-boolean outcome.
        for (offset, value) in [(36, 0), (35, 2), (21, 255)] {
            let mut forged = saved.clone();
            forged[offset] = value;
            let (data, sum) = forged.split_last_chunk_mut::<8>().unwrap();
            *sum = crate::session::checksum(data).to_le_bytes();
            assert!(CampaignRuntime::restore(&script, &forged).is_err());
        }
        Ok(())
    }

    #[test]
    fn failed_post_destruction_event_leaves_surface_and_clock_intact() -> io::Result<()> {
        let mut script = two_levels();
        script.code[script.events[2] as usize] = 0xff;
        let mut run = CampaignRuntime::start(&script)?;
        let before = run.save();
        assert!(run.finish_surface(true).is_err());
        assert_eq!(before, run.save());
        assert!(!run.levels()[0].active);
        assert_eq!(run.levels().len(), 2);
        Ok(())
    }

    fn broadcaster(event: i32) -> Script {
        let mut script = two_levels();
        script.events[3] = script.code.len() as u32;
        emit_calls(&mut script, &[(403, &[event, 3, -1, 5, 42])]);
        script.code.extend([0xb8, 0, 0, 0, 0, 0xc2, 16, 0]);
        script
    }

    #[test]
    fn nested_broadcast_runs_campaign_first_then_every_loaded_level() -> io::Result<()> {
        let mut script = broadcaster(0);
        script.events[12] = script.code.len() as u32;
        emit_calls(&mut script, &[(403, &[7, 4, 3, 2, 1])]);
        // SetLevelsTakingPart(event_arg_1) using the nested event frame.
        script
            .code
            .extend([0x55, 0x8b, 0xec, 0x8b, 0x45, 12, 0x50, 0xe8]);
        script.links.insert(script.code.len() as u32, 408);
        script.code.extend([0, 0, 0, 0, 0x5d, 0xc2, 20, 0]);

        let mut game = CampaignRuntime::start(&script)?;
        assert!(!game.levels()[0].active);
        game.tell_campaign(1, 2)?;
        assert!(game.levels().iter().all(|l| l.active));
        let expected = [(21, [4, 3, 2, 1]), (14, [3, -1, 5, 42])]
            .into_iter()
            .flat_map(|(event, args)| {
                [(0, 17), (1, 3)].map(|(level, slot)| MissionMessage {
                    level,
                    slot,
                    event,
                    args,
                })
            })
            .collect::<Vec<_>>();
        assert_eq!(game.messages(), expected);
        let restored = CampaignRuntime::restore(&script, &game.save())?;
        assert_eq!(restored.messages(), game.messages());
        assert_eq!(restored.levels(), game.levels());
        Ok(())
    }

    #[test]
    fn payout_order_and_replay_are_checked_even_if_the_vm_ignores_the_balance() -> io::Result<()> {
        for (faction, slot) in [
            ("ucs", 3),
            ("ucs", 4),
            ("ucs", 6),
            ("ed", 4),
            ("ed", 7),
            ("ed", 8),
            ("ed", 9),
            ("lc", 7),
            ("lc", 3),
            ("lc", 4),
            ("lc", 5),
            ("lc", 6),
        ] {
            check_payout(faction, slot)?;
        }
        Ok(())
    }

    fn check_payout(faction: &str, slot: i32) -> io::Result<()> {
        let finish = |game: &mut CampaignRuntime<'_>, amount| match (faction, slot) {
            ("ucs", 3) => game.finish_ucs3(amount),
            ("ucs", 4) => game.finish_ucs4(amount),
            ("ucs", 6) => game.finish_ucs6(amount),
            ("ed", 4) => game.finish_ed4(amount),
            ("ed", 7) => game.finish_ed7(amount),
            ("ed", 8) => game.finish_ed8(amount),
            ("ed", 9) => game.finish_ed9(amount),
            ("lc", 3) => game.finish_lc4(amount),
            ("lc", 4) => game.finish_lc5(amount),
            ("lc", 5) => game.finish_lc6(amount),
            ("lc", 6) => game.finish_lc7(amount),
            ("lc", 7) => game.finish_lc8(amount),
            ("lc", 8) => game.finish_lc9(amount),
            _ => unreachable!(),
        };
        let (number, key) = if faction == "lc" {
            (slot + 1, format!("ds_lc_M0{}01", slot + 1))
        } else {
            (slot, format!("ls_{faction}_m0{slot}"))
        };
        let level = format!("!ds_{faction}mission{number}\0");
        let mut entry = ADD;
        entry[0] = slot;
        entry[1] = TEXTS_AT + 19;
        entry[2] = entry[1] + level.len() as i32;
        let mut script = setup(&[
            (451, &ADD),
            (451, &entry),
            (436, &[1, 17]),
            (436, &[0, slot]),
            (408, &[1]),
        ]);
        assert_eq!(script.strings.len(), 19);
        script.strings.extend(format!("{level}{key}\0").bytes());
        let delay = script.code.len() - 7;
        script.code[delay] = 12;
        // Distinguish the nested callback, the pre-destruction campaign
        // event and the post-destruction one by their outgoing event IDs.
        for (event, id, bytes) in [(12, 1, 20), (1, 2, 12), (2, 3, 12)] {
            script.events[event] = script.code.len() as u32;
            emit_calls(&mut script, &[(403, &[id, 0, 0, 0, 0])]);
            script.code.extend([0xb8, 0, 0, 0, 0, 0xc2, bytes, 0]);
        }
        let mut game = CampaignRuntime::start(&script)?;
        assert!(finish(&mut game, 0).is_err());
        assert!(game.finish_surface(true).is_err());
        if faction == "lc" && slot == 3 {
            assert!(game.tell_campaign(2, 1).is_err());
            assert!(game.tell_campaign(3, 2).is_err());
            game.clone().tell_campaign(2, 2)?;
        }
        game.tell_campaign(slot, 1)?;
        let pending = game.save();
        let mut game = CampaignRuntime::restore(&script, &pending)?;
        assert!(game.tick().is_err());
        assert!(game.tell_campaign(slot, 1).is_err());
        assert!(game.finish_surface(true).is_err());
        // Several campaigns share these slot numbers. Only the registered payout may run.
        if (faction, slot) != ("ucs", 3) {
            assert!(game.finish_ucs3(75).is_err());
        }
        if (faction, slot) != ("ucs", 4) {
            assert!(game.finish_ucs4(75).is_err());
        }
        if (faction, slot) != ("ed", 4) {
            assert!(game.finish_ed4(75).is_err());
        }
        if (faction, slot) != ("ed", 7) {
            assert!(game.finish_ed7(75).is_err());
        }
        if (faction, slot) != ("lc", 3) {
            assert!(game.finish_lc4(75).is_err());
        }
        if (faction, slot) != ("lc", 4) {
            assert!(game.finish_lc5(75).is_err());
        }
        if (faction, slot) != ("lc", 5) {
            assert!(game.finish_lc6(75).is_err());
        }
        if (faction, slot) != ("lc", 6) {
            assert!(game.finish_lc7(75).is_err());
        }
        assert!(finish(&mut game, u32::MAX).is_err());
        assert_eq!(game.save(), pending);
        assert!(game.messages().is_empty());
        finish(&mut game, 75)?;
        assert!(finish(&mut game, 75).is_err());
        let events: Vec<_> = game.messages().iter().map(|m| (m.event, m.level)).collect();
        assert_eq!(
            events,
            [
                (15, 0),
                (15, 1),
                (14, 0),
                (14, 1),
                (16, 0),
                (16, 1),
                (17, 1)
            ]
        );
        assert_eq!(game.ticks(), 1);
        let saved = game.save();
        let resumed = CampaignRuntime::restore(&script, &saved)?;
        assert_eq!(resumed.messages(), game.messages());
        // Only the mission recipients see the balance. Recompute the
        // envelope checksum after altering it or delaying the payout.
        for (from_end, value) in [(20, 76), (25, 1)] {
            let mut forged = saved.clone();
            forged[saved.len() - from_end] = value;
            let (data, sum) = forged.split_last_chunk_mut::<8>().unwrap();
            *sum = crate::session::checksum(data).to_le_bytes();
            assert!(CampaignRuntime::restore(&script, &forged).is_err());
        }
        // A late failure after dispatch must also roll back the messages.
        script.code[script.events[2] as usize] = 0xff;
        let mut game = CampaignRuntime::restore(&script, &pending)?;
        assert!(finish(&mut game, 0).is_err());
        assert!(game.messages().is_empty());
        assert_eq!(game.save(), pending);
        Ok(())
    }

    #[test]
    fn invalid_recursive_or_excessive_broadcasts_roll_back() -> io::Result<()> {
        for (event, recurse) in [(-1, false), (8, false), (0, true), (0, false)] {
            let mut script = broadcaster(event);
            if recurse {
                script.events[12] = script.events[3];
            } else if event == 0 {
                script.events[12] = script.code.len() as u32;
                // Fail after an otherwise valid nested dispatch.
                emit_calls(&mut script, &[(403, &[1; 5]), (5, &[0])]);
            }
            let mut game = CampaignRuntime::start(&script)?;
            let before = game.save();
            let error = game.tell_campaign(1, 2).unwrap_err().to_string();
            if recurse {
                assert!(error.contains("broadcast limit"));
            } else if event == 0 {
                assert!(error.contains("unsupported campaign call #5"));
            } else {
                assert!(error.contains("unsupported campaign call #403"));
            }
            assert_eq!(game.save(), before);
            assert!(game.messages().is_empty());
        }
        let script = broadcaster(7);
        let mut game = CampaignRuntime::start(&script)?;
        for _ in 0..MAX_BROADCASTS {
            game.tell_campaign(1, 2)?;
        }
        let mut restored = CampaignRuntime::restore(&script, &game.save())?;
        assert!(restored.tell_campaign(1, 2).is_err());
        assert_eq!(restored.messages(), game.messages());
        assert_eq!(restored.messages().len(), 2 * MAX_BROADCASTS);
        Ok(())
    }

    #[test]
    fn single_level_ends_without_campaign_outcome_events() -> io::Result<()> {
        let script = chooser();
        let mut run = CampaignRuntime::start(&script)?;
        run.select(1)?;
        run.finish_surface(false)?;
        assert!(run.ended());
        assert_eq!(run.outcome(1), Some(0));
        assert!(run.tick().is_err() && run.tell_campaign(1, 2).is_err());
        assert!(CampaignRuntime::restore(&script, &run.save())?.ended());
        Ok(())
    }

    #[test]
    fn checkpoints_reject_impossible_choice_even_with_a_valid_checksum() -> io::Result<()> {
        use crate::session::checksum;
        let script = chooser();
        let mut game = CampaignRuntime::start(&script)?;
        game.select(1)?;
        let bytes = game.save();
        for len in 0..bytes.len() {
            assert!(CampaignRuntime::restore(&script, &bytes[..len]).is_err());
        }
        let mut other = script.clone();
        other.id += 1;
        assert!(CampaignRuntime::restore(&other, &bytes).is_err());
        for (offset, n) in [(13, u32::MAX), (17, 2), (21, 3), (25, 0)] {
            let mut forged = bytes.clone();
            forged[offset..offset + 4].copy_from_slice(&n.to_le_bytes());
            let (data, sum) = forged.split_last_chunk_mut::<8>().unwrap();
            *sum = checksum(data).to_le_bytes();
            assert!(CampaignRuntime::restore(&script, &forged).is_err());
        }
        Ok(())
    }

    #[test]
    fn sparse_registration_and_final_participation_mask() {
        let mut next = [0; 14];
        next[..10].copy_from_slice(&ADD);
        next[0] = 2;
        next[7..10].copy_from_slice(&[17, 39, 60]);
        let script = setup(&[
            (451, &ADD),
            (455, &next),
            (408, &[4]),
            (435, &[2, 17, 3]),
            (436, &[0, 2]),
            (408, &[1]),
        ]);
        let run = CampaignRuntime::start(&script).unwrap();
        assert_eq!(run.surface_travel_ticks(2, 2), Some(60));
        assert_eq!(run.surface_travel_ticks(17, 2), None);
        let campaign = run.campaign();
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
    fn installed_ucs_defense_result_and_base_messages() -> io::Result<()> {
        use crate::eco::ucs2::Defense;

        let root = std::path::PathBuf::from(std::env::var_os("MOON_WD").expect("set MOON_WD"));
        let archive = Library::open(&root)?;
        let campaign = archive.script("campaignUCS_LS")?;
        let mut game = CampaignRuntime::start(&campaign)?;
        for _ in 0..400 {
            game.tick()?;
        }
        game.tell_campaign(1, 1)?;
        game.finish_surface(true)?;
        game.advance_to_choice(200)?;
        let mut loss = game.clone();
        loss.tell_campaign(2, 2)?;
        assert!(loss.ended() && !loss.can_choose() && loss.messages().is_empty());
        assert!(loss.finish_surface(false).is_err());

        let logic = archive.script("LS_UCS_M02")?;
        let (mission, _) = archive.mission("!ds_ucsmission2")?;
        let mut defense = Defense::new(&logic, &mission)?;
        for _ in 0..60_077 {
            game.tick()?;
            defense.step(5, 0)?;
        }
        assert_eq!(defense.outcome(), Some(true));
        let (first, second) = defense.campaign_message().unwrap();
        game.tell_campaign(first, second)?;
        assert!(game.messages().is_empty());
        game.finish_surface(true)?;
        assert_eq!(game.outcome(2), Some(1));
        assert_eq!(game.messages().len(), 3);

        // Check the actual recipients in isolation. A fresh VM verifies the
        // handler itself, without simulating its prior base economy or AI.
        #[derive(Clone)]
        struct RejectNatives;
        impl Natives for RejectNatives {
            fn call(&mut self, index: u32, _: &[i32], _: &mut [i32]) -> io::Result<i32> {
                Err(invalid(format!("unexpected base native {index}")))
            }
        }
        for (i, msg) in game.messages().iter().enumerate() {
            assert_eq!((msg.level, msg.slot), (1 + i as u8, 30 + i as u32));
            assert_eq!((msg.event, msg.args), (14, [1, 0, 0, 0]));
            let entry = game.campaign().mission(msg.slot).unwrap();
            let script = archive.script(&format!("Scripts/Campaigns/{}", entry.script_name))?;
            assert_eq!(script.events()[msg.event] != 0, i == 0);
            let mut base = Instance::new(&script, 17)?;
            base.event(msg.event, &msg.args, &mut RejectNatives)?;
            assert_eq!(base.variables()[0], if i == 0 { 9 } else { 0 });
        }
        let mut restored = CampaignRuntime::restore(&campaign, &game.save())?;
        assert_eq!(restored.messages(), game.messages());
        assert_eq!(restored.choices().map(|m| m.slot).collect::<Vec<_>>(), [3]);
        assert!(restored.select(4).is_err());
        restored.select(3)?;
        assert!(
            restored
                .levels()
                .iter()
                .any(|l| l.level == 0 && l.slot == 3 && l.active)
        );
        assert!(
            restored
                .levels()
                .iter()
                .any(|l| l.level == 1 && l.slot == 30 && l.active)
        );
        assert_eq!(
            CampaignRuntime::restore(&campaign, &restored.save())?.messages(),
            game.messages()
        );
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_ed_payouts() -> io::Result<()> {
        let root = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let archive = Library::open(&root)?;
        let campaign = archive.script("campaignED_LS")?;
        let mut game = CampaignRuntime::start(&campaign)?;
        game.advance_to_choice(200)?;
        assert!(game.tell_campaign(1, 1).is_err());
        game.select(1)?;
        assert!(game.finish_ed1().is_err());
        let mut loss = game.clone();
        loss.tell_campaign(1, 2)?;
        assert!(loss.ended() && loss.finish_ed1().is_err());
        game.tell_campaign(1, 1)?;
        let pending = game.save();
        let mut game = CampaignRuntime::restore(&campaign, &pending)?;
        assert!(game.finish_surface(true).is_err());
        assert!(game.finish_ucs3(10_000).is_err());
        assert!(game.tick().is_err());
        assert_eq!(game.save(), pending);
        game.finish_ed1()?;
        assert!(game.finish_ed1().is_err());
        assert_eq!(game.outcome(1), Some(1));
        assert_eq!(game.messages().len(), 4);
        for (level, message) in game.messages().iter().enumerate() {
            assert_eq!(message.level as usize, level);
            assert_eq!(message.event, 14);
            assert_eq!(message.args, [3, 10_000, 0, 0]);
        }
        game.advance_to_choice(200)?;
        assert!(game.choices().map(|e| e.slot).eq([2]));
        let resumed = CampaignRuntime::restore(&campaign, &game.save())?;
        assert_eq!(game.messages(), resumed.messages());
        assert!(game.tell_campaign(2, 1).is_err());
        game.select(2)?;
        let mut lost = game.clone();
        lost.tell_campaign(2, 2)?;
        assert!(lost.ended());
        game.tell_campaign(2, 1)?;
        let mut game = CampaignRuntime::restore(&campaign, &game.save())?;
        assert!(game.finish_surface(true).is_err());
        assert!(game.finish_ed1().is_err());
        assert!(game.finish_ucs3(2500).is_err());
        let start = game.messages().len();
        game.finish_ed2(2500)?;
        let broadcasts = &game.messages()[start..];
        assert_eq!(broadcasts.len(), 4);
        assert!(
            broadcasts
                .iter()
                .all(|m| m.event == 14 && m.args == [3, 2500, 0, 0])
        );
        assert_eq!(game.outcome(2), Some(1));
        game.advance_to_choice(200)?;
        assert!(game.choices().map(|e| e.slot).eq([3]));
        let resumed = CampaignRuntime::restore(&campaign, &game.save())?;
        assert_eq!(game.messages(), resumed.messages());
        game.select(3)?;
        game.tell_campaign(3, 1)?;
        game.finish_ed3(3250)?;
        game.advance_to_choice(200)?;
        game.select(4)?;
        ed4_payout(&archive, &campaign, game)
    }

    fn ed4_payout(
        archive: &Library,
        campaign: &Script,
        mut game: CampaignRuntime<'_>,
    ) -> io::Result<()> {
        use crate::eco::ed4::{Counts, Inputs, Siege};
        let entry = game.campaign().mission(4).unwrap();
        let logic = archive.script(&format!("Scripts/Campaigns/{}", entry.script_name))?;
        let (mission, _) = archive.mission(&entry.mission_name)?;
        let mut siege = Siege::new(&logic, &mission)?;
        // Synthetic counts for a built base. Destroy the last enemy building
        // during the intro so both goals can resolve on the first polls.
        let mut input = Inputs {
            human: Counts {
                buildings: 8,
                vehicles: 1,
            },
            enemy: Counts {
                buildings: 1,
                vehicles: 29,
            },
            ..Inputs::default()
        };
        for tick in 1..=1200 {
            game.tick()?;
            siege.step(input)?;
            if tick == 100 {
                input.enemy.buildings = 0;
                siege.casualty(true, input.human)?;
            }
            if siege.outcome().is_some() {
                break;
            }
        }
        assert_eq!(siege.outcome(), Some(true));
        assert!(game.finish_ed4(1234).is_err());
        let mut lost = game.clone();
        lost.tell_campaign(4, 2)?;
        assert!(lost.ended() && lost.finish_ed4(1234).is_err());
        let (slot, status) = siege.campaign_message().unwrap();
        game.tell_campaign(slot, status)?;
        let mut game = CampaignRuntime::restore(campaign, &game.save())?;
        assert!(game.finish_ucs4(1234).is_err());
        let start = game.messages().len();
        let args = siege.finish(1234)?;
        game.finish_ed4(1234)?;
        assert!(game.finish_ed4(1234).is_err());
        let payouts = &game.messages()[start..];
        assert_eq!(payouts.len(), 4);
        for (level, m) in payouts.iter().enumerate() {
            assert_eq!((m.level as usize, m.event, m.args), (level, 14, args));
        }
        assert_eq!(game.outcome(4), Some(1));
        game.advance_to_choice(200)?;
        assert_eq!(game.choices().map(|e| e.slot).collect::<Vec<_>>(), [5]);
        let mut resumed = CampaignRuntime::restore(campaign, &game.save())?;
        assert_eq!(game.messages(), resumed.messages());
        let bases = resumed.bases(archive)?;
        assert_eq!(bases[1].grants, [10_000, 2500, 3250, 1234]);
        assert_eq!(bases[1].cash, 46_984);
        resumed.select(5)?;
        assert!(
            resumed
                .levels()
                .iter()
                .any(|l| l.active && l.level == 0 && l.slot == 5)
        );
        resumed.tell_campaign(5, 1)?;
        resumed.finish_ed5(123)?;
        resumed.advance_to_choice(200)?;
        assert!(resumed.choices().map(|e| e.slot).eq([6]));
        resumed.select(6)?;
        check_ed6(archive, campaign, resumed)
    }

    fn check_ed6(
        archive: &Library,
        campaign: &Script,
        mut resumed: CampaignRuntime<'_>,
    ) -> io::Result<()> {
        use crate::eco::ed6::{Dam, Inputs};
        let map = archive.mission("!ds_edmission6")?.0;
        let code = archive.script("ls_ed_m06")?;
        let mut dam = Dam::new(&code, &map, &archive.parameters()?, archive)?;
        let mut input = Inputs {
            enemy_buildings: 1,
            south_buildings: 125,
            ..Inputs::default()
        };
        let mut loss = resumed.clone();
        assert!(loss.tell_campaign(5, 2).is_err());
        loss.tell_campaign(6, 2)?;
        assert!(loss.ended());
        assert!(resumed.finish_surface(true).is_err());
        for tick in 1..=554 {
            resumed.tick()?;
            let effects = dam.step(input)?;
            if tick == 1 {
                for (slot, truck) in effects.spawns.iter().enumerate() {
                    input.trucks[slot] = Some(truck.at);
                }
            }
            if tick == 70 {
                input.enemy_buildings = 0;
                dam.casualty(true, input.trucks)?;
            }
            if dam.goals()[0] == 1 {
                input.trucks[0] = map.point(7);
                input.trucks[1] = map.point(8);
            }
            if dam.outcome().is_some() {
                break;
            }
        }
        let (slot, status) = dam.campaign_message().unwrap();
        assert_eq!((slot, status), (6, 1));
        resumed.tell_campaign(slot, status)?;
        dam.finish()?;
        let mut run = CampaignRuntime::restore(campaign, &resumed.save())?;
        assert!(run.finish_ucs6(125).is_err());
        assert!(run.finish_ed5(100).is_err());
        assert!(run.finish_surface(false).is_err());
        run.finish_surface(true)?;
        run.advance_to_choice(200)?;
        let run = CampaignRuntime::restore(campaign, &run.save())?;
        assert_eq!(run.outcome(6), Some(1));
        assert!(run.choices().next().is_none());
        assert!(
            run.levels()
                .iter()
                .any(|l| l.active && l.level == 0 && l.slot == 7)
        );
        let bases = run.bases(archive)?;
        assert_eq!(bases[1].grants, [10000, 2500, 3250, 1234, 123]);
        assert_eq!(bases[1].cash, 47107);
        check_ed7(archive, campaign, run)
    }

    fn check_ed7(
        archive: &Library,
        campaign: &Script,
        mut run: CampaignRuntime<'_>,
    ) -> io::Result<()> {
        use crate::eco::ed7::{Inputs, MissionRun};
        // Slot six loads this map automatically. Selection and a second
        // payout must both be rejected before the new script reports.
        assert!(run.select(7).is_err());
        assert!(run.finish_ed7(2142).is_err());
        let (map, _) = archive.mission("!ds_edmission7")?;
        let code = archive.script("ls_ed_m07")?;
        let mut mission = MissionRun::new(&code, &map, &archive.parameters()?, archive)?;
        let input = Inputs {
            human_buildings: 75,
            human_armed: 45,
            enemy_units: 5,
            ucs_units: 4,
            random: 12,
            occupied: [true; 5],
        };
        for _ in 0..41000 {
            run.tick()?;
            mission.step(input)?;
        }
        let mut lost = run.clone();
        let mut destroyed = mission.clone();
        destroyed.casualty(true)?;
        for _ in 41001..=41099 {
            lost.tick()?;
            destroyed.step(Inputs {
                human_buildings: 0,
                ..input
            })?;
        }
        let result = destroyed.campaign_message().unwrap();
        assert_eq!(result, (7, 2));
        lost.tell_campaign(result.0, result.1)?;
        assert!(lost.ended());
        assert!(lost.finish_ed7(2142).is_err());
        for t in 41001..=72085 {
            run.tick()?;
            mission.step(input)?;
            if t == 72000 {
                mission.casualty(false)?;
            }
        }
        let result = mission.campaign_message().unwrap();
        assert_eq!(result, (7, 1));
        run.tell_campaign(result.0, result.1)?;
        let mut resumed = CampaignRuntime::restore(campaign, &run.save())?;
        assert!(resumed.finish_surface(true).is_err());
        let offset = resumed.messages().len();
        let cash = mission.finish(2142)?;
        assert_eq!(cash, [3, 2142, 0, 0]);
        resumed.finish_ed7(cash[1] as u32)?;
        assert!(resumed.finish_ed7(2142).is_err());
        resumed.advance_to_choice(200)?;
        let run = CampaignRuntime::restore(campaign, &resumed.save())?;
        let messages = [(0, 7), (1, 30), (2, 31), (3, 32)].map(|(level, slot)| MissionMessage {
            level,
            slot,
            event: 14,
            args: cash,
        });
        assert_eq!(&run.messages()[offset..], messages);
        assert_eq!(run.outcome(7), Some(1));
        assert!(run.choices().map(|e| e.slot).eq([8]));
        assert_eq!(run.bases(archive)?[1].cash, 47107 + 2142);
        let mut run = run;
        run.select(8)?;
        run.advance_to_choice(200)?;
        assert!(run.finish_ed8(1025).is_err());
        for _ in 0..28330 {
            run.tick()?;
        }
        run.tell_campaign(8, 1)?;
        assert!(run.finish_surface(true).is_err());
        run.finish_ed8(1025)?;
        assert!(run.finish_ed8(1025).is_err());
        run.advance_to_choice(200)?;
        let run = CampaignRuntime::restore(campaign, &run.save())?;
        assert_eq!(run.outcome(8), Some(1));
        assert_eq!(run.bases(archive)?[1].cash, 47107 + 2142 + 1025);
        assert!(
            run.choices().map(|e| e.slot).eq([9]),
            "ED8 levels {:?}",
            run.levels()
        );
        let mut run = run;
        run.select(9)?;
        run.advance_to_choice(200)?;
        for _ in 0..4794 {
            run.tick()?;
        }
        run.tell_campaign(9, 1)?;
        run.finish_ed9(2630)?;
        run.advance_to_choice(200)?;
        let mut run = CampaignRuntime::restore(campaign, &run.save())?;
        assert_eq!(run.outcome(9), Some(1));
        assert_eq!(run.bases(archive)?[1].cash, 47107 + 2142 + 1025 + 2630);
        assert!(run.choices().map(|e| e.slot).eq([10]));
        run.select(10)?;
        run.advance_to_choice(200)?;
        assert!(
            run.levels()
                .iter()
                .any(|l| l.level == 0 && l.slot == 10 && l.active)
        );
        check_terminal(campaign, run, 10)
    }
    fn check_terminal(script: &Script, mut game: CampaignRuntime<'_>, slot: i32) -> io::Result<()> {
        let before = game.save();
        assert!(game.tell_campaign(slot, 1).is_err());
        assert!(game.tell_campaign(slot - 1, 4).is_err());
        assert!(game.finish_surface(true).is_err());
        assert_eq!(game.save(), before);
        let mut loss = game.clone();
        loss.tell_campaign(slot, 2)?;
        assert!(loss.ended());
        game.tell_campaign(slot, 4)?;
        assert!(game.ended());
        assert_ne!(loss.save(), game.save());
        let mut replay = CampaignRuntime::restore(script, &game.save())?;
        assert!(replay.ended());
        assert_eq!(replay.outcome(slot as u32), Some(0));
        assert!(replay.tell_campaign(slot, 4).is_err());
        assert!(replay.finish_surface(true).is_err());
        assert!(replay.select(slot as u32).is_err());
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_lc_payout() -> io::Result<()> {
        let root = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let data = Library::open(&root)?;
        let script = data.script("campaignlc_ds")?;
        let mut game = CampaignRuntime::start(&script)?;
        game.advance_to_choice(200)?;
        assert!(game.tell_campaign(0, 1).is_err());
        game.select(0)?;
        let mut lost = game.clone();
        lost.tell_campaign(0, 2)?;
        assert!(lost.ended());
        game.tell_campaign(0, 1)?;
        let mut game = CampaignRuntime::restore(&script, &game.save())?;
        assert!(game.finish_surface(true).is_err());
        assert!(game.finish_ed2(500).is_err());
        assert!(game.finish_lc(u32::MAX).is_err());
        game.finish_lc(500)?;
        assert_eq!(game.outcome(0), Some(1));
        game.advance_to_choice(200)?;
        assert!(game.choices().map(|entry| entry.slot).eq([1]));
        assert_eq!(game.messages().len(), 4);
        for (level, m) in game.messages().iter().enumerate() {
            assert_eq!(m.level as usize, level);
            assert_eq!(m.event, 14);
            assert_eq!(m.args, [3, 500, 0, 0]);
        }
        assert_eq!(
            game.messages(),
            CampaignRuntime::restore(&script, &game.save())?.messages()
        );
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_lc4_payout_and_loss_slot() -> io::Result<()> {
        use crate::eco::lc4::{Inputs, MissionRun, Occupant};
        let root = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let archive = Library::open(&root)?;
        let script = archive.script("campaignlc_ds")?;
        let mut game = CampaignRuntime::start(&script)?;
        for slot in 0..3 {
            game.advance_to_choice(200)?;
            game.select(slot)?;
            game.tell_campaign(slot as i32, 1)?;
            match slot {
                0 => game.finish_lc(500)?,
                1 => game.finish_lc2(750)?,
                _ => game.finish_lc3(1750)?,
            }
        }
        game.advance_to_choice(200)?;
        assert!(game.choices().map(|e| e.slot).eq([3]));
        assert!(game.tell_campaign(2, 2).is_err());
        game.select(3)?;
        assert!(game.finish_lc4(500).is_err());
        let entry = game.campaign().mission(3).unwrap();
        let (map, _) = archive.mission(&entry.mission_name)?;
        let logic = archive.script(&format!("Scripts/Campaigns/{}", entry.script_name))?;
        let mut mission = MissionRun::new(&logic, &map)?;
        let mut input = Inputs {
            hq: Some(Occupant {
                slot: 1,
                building: true,
            }),
            ..Inputs::default()
        };
        // Empty strike targets. The script starts the ground phase at 297.
        for _ in 0..297 {
            game.tick()?;
            mission.step(input)?;
        }
        let initial = game.save();
        for (slot, result) in [(2, 1), (1, 2), (3, 2), (4, 2)] {
            assert!(game.tell_campaign(slot, result).is_err());
        }
        assert_eq!(game.save(), initial);
        let mut lost = game.clone();
        let mut wiped = mission.clone();
        wiped.lost(false)?;
        for _ in 298..=449 {
            lost.tick()?;
            wiped.step(input)?;
        }
        let (slot, result) = wiped.campaign_message().unwrap();
        assert_eq!((slot, result), (2, 2));
        lost.tell_campaign(slot, result)?;
        assert!(lost.ended() && lost.finish_lc4(500).is_err());
        assert!(CampaignRuntime::restore(&script, &lost.save())?.ended());
        assert_eq!(lost.outcome(2), Some(1));

        input.hq_explored = true;
        input.lc_units = 1;
        // Follow discovery with capture and the last strike on the HQ.
        for tick in 298..=800 {
            if tick == 450 {
                input.hq = Some(Occupant {
                    slot: 3,
                    building: true,
                });
            }
            game.tick()?;
            mission.step(input)?;
            if mission.goals()[2] == 1 && input.hq.take().is_some() {
                mission.lost(true)?;
            }
            if mission.outcome().is_some() {
                break;
            }
        }
        let (slot, result) = mission.campaign_message().unwrap();
        assert_eq!((slot, result), (3, 1));
        game.tell_campaign(slot, result)?;
        let pending = game.save();
        let mut game = CampaignRuntime::restore(&script, &pending)?;
        assert!(game.finish_surface(true).is_err());
        assert!(game.finish_lc3(500).is_err());
        assert!(game.finish_lc4(u32::MAX).is_err());
        assert_eq!(game.save(), pending);
        let offset = game.messages().len();
        let payout = mission.finish(500)?;
        assert_eq!(payout, [3, 500, 0, 0]);
        game.finish_lc4(payout[1] as u32)?;
        assert!(game.finish_lc4(500).is_err());
        game.advance_to_choice(200)?;
        let mut resumed = CampaignRuntime::restore(&script, &game.save())?;
        assert_eq!(resumed.outcome(3), Some(1));
        assert!(resumed.choices().map(|e| e.slot).eq([4]));
        assert_eq!(
            &resumed.messages()[offset..offset + 4],
            [(0, 3), (1, 30), (2, 31), (3, 32)].map(|(level, slot)| MissionMessage {
                level,
                slot,
                event: 14,
                args: [3, 500, 0, 0],
            })
        );
        let bases = resumed.bases(&archive)?;
        assert_eq!(bases[2].grants, [500, 750, 1750, 500]);
        assert_eq!(bases[2].cash, 8500);
        resumed.select(4)?;
        check_lc5(&archive, &script, resumed)
    }

    fn check_lc5(
        archive: &crate::archive::Archive,
        script: &Script,
        mut resumed: CampaignRuntime<'_>,
    ) -> io::Result<()> {
        use crate::eco::lc5::{Inputs, MissionRun};
        let map = archive.mission("!ds_lcmission5")?.0;
        let code = archive.script("ds_lc_m0501")?;
        let mut mission = MissionRun::new(&code, &map)?;
        let mut input = Inputs {
            lc_units: 6,
            lc_armed: 5,
            neutral_buildings: 10,
            ucs_buildings: 1,
            explored: [true, false, false],
            ..Inputs::default()
        };
        for _ in 0..650 {
            resumed.tick()?;
            mission.step(input)?;
        }
        // The same event checks a minimum of ten surviving colony buildings
        // and the destruction of the last hostile building.
        mission.building_lost()?;
        let mut lost = resumed.clone();
        let mut wiped = mission.clone();
        input.ucs_buildings = 0;
        for _ in 651..=778 {
            lost.tick()?;
            resumed.tick()?;
            mission.step(input)?;
            wiped.step(Inputs {
                neutral_buildings: 9,
                ..input
            })?;
        }
        assert_eq!(wiped.campaign_message(), Some((4, 2)));
        assert_eq!(mission.campaign_message(), Some((4, 1)));
        assert!(lost.tell_campaign(2, 2).is_err());
        lost.tell_campaign(4, 2)?;
        assert!(lost.ended());
        assert!(lost.finish_lc5(5000).is_err());
        assert!(resumed.finish_lc5(5000).is_err());
        resumed.tell_campaign(4, 1)?;
        let mut run = CampaignRuntime::restore(script, &resumed.save())?;
        assert!(run.finish_lc4(5000).is_err());
        assert!(run.finish_surface(true).is_err());
        let payout = mission.finish(5000)?;
        assert_eq!(payout, [3, 5000, 0, 0]);
        run.finish_lc5(payout[1] as u32)?;
        run.advance_to_choice(200)?;
        let mut run = CampaignRuntime::restore(script, &run.save())?;
        assert_eq!(run.outcome(4), Some(1));
        assert_eq!(run.choices().map(|e| e.slot).collect::<Vec<_>>(), [5]);
        assert_eq!(run.bases(archive)?[2].cash, 13500);
        run.select(5)?;
        check_lc6(archive, script, run)
    }

    fn check_lc6(
        archive: &crate::archive::Archive,
        script: &Script,
        mut run: CampaignRuntime<'_>,
    ) -> io::Result<()> {
        use crate::eco::lc6::{Inputs, MissionRun};
        let map = archive.mission("!ds_lcmission6")?.0;
        let code = archive.script("ds_lc_m0601")?;
        let mut mission = MissionRun::new(&code, &map)?;
        let mut input = Inputs {
            radar: map.point(0),
            guard_moving: Some(false),
            headquarters: true,
            lc_armed: 10,
            random: 0,
        };
        // Drive both state machines through the release of the radar.
        for _ in 0..167 {
            run.tick()?;
            mission.step(input)?;
        }
        let mut loss = run.clone();
        let mut wiped = mission.clone();
        input.radar = map.point(30);
        for _ in 168..=319 {
            loss.tick()?;
            wiped.step(Inputs {
                headquarters: false,
                ..input
            })?;
            if mission.outcome().is_none() {
                run.tick()?;
                mission.step(input)?;
            }
        }
        let lost = wiped.campaign_message().unwrap();
        assert_eq!(lost, (5, 2));
        assert!(loss.tell_campaign(4, 2).is_err());
        loss.tell_campaign(lost.0, lost.1)?;
        assert!(loss.ended());
        assert!(loss.finish_lc6(10000).is_err());
        assert!(run.finish_lc6(10000).is_err());
        let won = mission.campaign_message().unwrap();
        assert_eq!(won, (5, 1));
        run.tell_campaign(won.0, won.1)?;
        let mut run = CampaignRuntime::restore(script, &run.save())?;
        assert!(run.finish_lc5(10000).is_err());
        assert!(run.finish_surface(true).is_err());
        let payout = mission.finish(10000)?;
        assert_eq!(payout, [3, 10000, 0, 0]);
        run.finish_lc6(payout[1] as u32)?;
        run.advance_to_choice(200)?;
        let run = CampaignRuntime::restore(script, &run.save())?;
        assert_eq!(run.outcome(5), Some(1));
        assert!(run.choices().map(|e| e.slot).eq([6]));
        assert_eq!(run.bases(archive)?[2].cash, 23500);
        check_lc7(archive, script, run)
    }

    fn check_lc7(
        archive: &crate::archive::Archive,
        script: &Script,
        mut run: CampaignRuntime<'_>,
    ) -> io::Result<()> {
        use crate::eco::lc7::{Event, Inputs, MissionRun};
        let map = archive.mission("!ds_lcmission7")?.0;
        let code = archive.script("ds_lc_M0701")?;
        let mut mission = MissionRun::new(&code, &map)?;
        run.select(6)?;
        let mut loss = run.clone();
        let mut empty = mission.clone();
        for _ in 0..6075 {
            loss.tick()?;
            empty.step(Inputs::default())?;
        }
        let lost = empty.campaign_message().unwrap();
        assert_eq!(lost, (6, 2));
        loss.tell_campaign(lost.0, lost.1)?;
        assert!(loss.ended());
        assert!(loss.finish_lc7(30000).is_err());

        // The script can also finish directly when the artifact is
        // collected after the last enemy building was destroyed.
        let mut input = Inputs {
            lc_units: 1,
            lc_buildings: 1,
            ed_buildings: 1,
            ed_cash: 3000,
            labs: [true; 3],
            scout: map.point(2),
            ..Inputs::default()
        };
        run.tick()?;
        let artifact = mission
            .step(input)?
            .into_iter()
            .find_map(|e| match e {
                Event::Artefact(p) => Some(p),
                _ => None,
            })
            .unwrap();
        for _ in 2..=6137 {
            run.tick()?;
            mission.step(input)?;
        }
        mission.casualty(true)?;
        input.ed_buildings = 0;
        for _ in 0..201 {
            run.tick()?;
            mission.step(input)?;
        }
        assert_eq!(mission.goals()[0], 1);
        assert!(mission.pickup(3, artifact)?);
        let won = mission.campaign_message().unwrap();
        assert_eq!(won, (6, 1));
        assert!(run.finish_lc7(14123).is_err());
        run.tell_campaign(won.0, won.1)?;
        let mut run = CampaignRuntime::restore(script, &run.save())?;
        assert!(run.finish_lc6(5000).is_err());
        assert!(run.finish_surface(true).is_err());
        let offset = run.messages().len();
        let payout = mission.finish(14123)?;
        assert_eq!(payout, [3, 14123, 0, 0]);
        run.finish_lc7(payout[1] as u32)?;
        assert!(run.finish_lc7(14123).is_err());
        run.advance_to_choice(200)?;
        let run = CampaignRuntime::restore(script, &run.save())?;
        let expected = [(0, 6), (1, 30), (2, 31), (3, 32)].map(|(level, slot)| MissionMessage {
            level,
            slot,
            event: 14,
            args: [3, 14123, 0, 0],
        });
        assert_eq!(&run.messages()[offset..], expected);
        assert_eq!(run.outcome(6), Some(1));
        assert!(run.choices().map(|e| e.slot).eq([7]));
        assert_eq!(run.bases(archive)?[2].cash, 23500 + 14123);
        check_lc8(archive, script, run)
    }
    fn check_lc8(
        archive: &crate::archive::Archive,
        script: &Script,
        mut run: CampaignRuntime<'_>,
    ) -> io::Result<()> {
        use crate::eco::lc8::{Inputs, MissionRun};
        run.select(7)?;
        let map = archive.mission("!ds_lcmission8")?.0;
        let code = archive.script("ds_lc_m0801")?;
        let mut mission = MissionRun::new(&code, &map)?;
        let mut loss = run.clone();
        loss.tell_campaign(7, 2)?;
        assert!(loss.ended());
        assert!(loss.finish_lc8(100).is_err());
        assert!(run.finish_lc8(100).is_err());
        while mission.tick() < 90093 {
            run.tick()?;
            if mission.tick() == 90092 {
                mission.casualty(false)?;
            }
            mission.step(Inputs {
                lc_buildings: 1,
                ..Inputs::default()
            })?;
        }
        let msg = mission.campaign_message().unwrap();
        assert_eq!(msg, (7, 1));
        run.tell_campaign(msg.0, msg.1)?;
        let mut run = CampaignRuntime::restore(script, &run.save())?;
        let payout = mission.finish(10000)?;
        assert!(run.finish_lc7(10000).is_err());
        run.finish_lc8(payout[1] as u32)?;
        assert!(run.finish_lc8(10000).is_err());
        run.advance_to_choice(200)?;
        let run = CampaignRuntime::restore(script, &run.save())?;
        assert_eq!(run.outcome(7), Some(1));
        assert!(run.choices().map(|e| e.slot).eq([8]));
        assert_eq!(run.bases(archive)?[2].cash, 23500 + 14123 + 10000);
        check_lc9(archive, script, run)
    }
    fn check_lc9(
        archive: &crate::archive::Archive,
        script: &Script,
        mut run: CampaignRuntime<'_>,
    ) -> io::Result<()> {
        use crate::eco::lc9::{Inputs, MissionRun};
        run.select(8)?;
        let map = archive.mission("!ds_lcmission9")?.0;
        let code = archive.script("ds_lc_m0901")?;
        let mut mission = MissionRun::new(&code, &map)?;
        let mut loss = run.clone();
        loss.tell_campaign(8, 2)?;
        assert!(loss.ended());
        assert!(loss.finish_lc9(100).is_err());
        assert!(run.finish_lc9(100).is_err());
        for _ in 1..=45 {
            run.tick()?;
            mission.step(Inputs {
                ions: [true; 3],
                hq: true,
                disabled: true,
                tech: map.point(4),
                ..Inputs::default()
            })?;
        }
        let msg = mission.campaign_message().unwrap();
        assert_eq!(msg, (8, 1));
        run.tell_campaign(msg.0, msg.1)?;
        let mut run = CampaignRuntime::restore(script, &run.save())?;
        let payout = mission.finish(2000)?;
        assert!(run.finish_lc8(2000).is_err());
        run.finish_lc9(payout[1] as u32)?;
        assert!(run.finish_lc9(2000).is_err());
        run.advance_to_choice(200)?;
        let run = CampaignRuntime::restore(script, &run.save())?;
        assert_eq!(run.outcome(8), Some(1));
        assert!(run.choices().map(|e| e.slot).eq([9]));
        assert_eq!(run.bases(archive)?[2].cash, 23500 + 14123 + 10000 + 2000);
        let mut run = run;
        assert!(run.tell_campaign(9, 4).is_err());
        run.select(9)?;
        run.advance_to_choice(200)?;
        check_terminal(script, run, 9)
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_ucs3_payout() -> io::Result<()> {
        use crate::eco::ucs3::{Conquest, Inputs};
        let root = std::path::PathBuf::from(std::env::var_os("MOON_WD").expect("set MOON_WD"));
        let archive = Library::open(&root)?;
        let campaign = archive.script("campaignUCS_LS")?;
        let mut game = CampaignRuntime::start(&campaign)?;
        for (slot, ticks) in [(1, 400), (2, 60_077)] {
            for _ in 0..ticks {
                game.tick()?;
            }
            game.tell_campaign(slot, 1)?;
            game.finish_surface(true)?;
            game.advance_to_choice(200)?;
        }
        assert!(game.tell_campaign(3, 1).is_err());
        game.select(3)?;
        let mut defeat = game.clone();
        defeat.tell_campaign(3, 2)?;
        assert!(defeat.ended());
        assert!(defeat.finish_ucs3(0).is_err());
        let logic = archive.script("LS_UCS_M03")?;
        let (mission, _) = archive.mission("!ds_ucsmission3")?;
        let mut surface = Conquest::new(&logic, &mission)?;
        let mut inputs = Inputs {
            base_explored: true,
            ..Inputs::default()
        };
        inputs.human.buildings = 5;
        for t in 1..=500 {
            game.tick()?;
            surface.step(inputs)?;
            if t == 100 {
                surface.lost(false, inputs.human)?;
            }
            if surface.outcome().is_some() {
                break;
            }
        }
        assert_eq!(surface.outcome(), Some(true));
        let (first, second) = surface.campaign_message().unwrap();
        game.tell_campaign(first, second)?;
        let cash = surface.finish(1800)?;
        let offset = game.messages().len();
        game.finish_ucs3(cash)?;
        game.advance_to_choice(200)?;
        assert_eq!(game.outcome(3), Some(1));
        let messages = [(0, 3), (1, 30), (2, 31), (3, 32)].map(|(level, slot)| MissionMessage {
            level,
            slot,
            event: 14,
            args: [3, 1800, 0, 0],
        });
        assert_eq!(&game.messages()[offset..], messages);
        let mut resumed = CampaignRuntime::restore(&campaign, &game.save())?;
        assert_eq!(resumed.messages(), game.messages());
        assert_eq!(resumed.choices().map(|m| m.slot).collect::<Vec<_>>(), [4]);
        assert!(resumed.select(3).is_err());
        resumed.select(4)?;
        assert!(
            resumed
                .levels()
                .iter()
                .any(|l| l.level == 0 && l.active && l.slot == 4)
        );
        siege_payout(&archive, &campaign, resumed)
    }

    fn siege_payout(
        data: &Library,
        campaign: &Script,
        mut game: CampaignRuntime<'_>,
    ) -> io::Result<()> {
        use crate::eco::ucs4::{Counts, Inputs, Siege};
        let logic = data.script("ls_ucs_m04")?;
        let (mission, _) = data.mission("!ds_ucsmission4")?;
        let mut siege = Siege::new(&logic, &mission)?;
        let input = Inputs {
            human: Counts {
                vehicles: 1,
                buildings: 5,
            },
            escorts: [mission.point(11); 4],
            tunnel_explored: true,
            ..Inputs::default()
        };
        for tick in 1..=1200 {
            game.tick()?;
            siege.step(input)?;
            if tick == 100 {
                siege.lost(true, input.human)?;
            }
            if siege.outcome().is_some() {
                break;
            }
        }
        assert_eq!(siege.outcome(), Some(true));
        let mut lost = game.clone();
        lost.tell_campaign(4, 2)?;
        assert!(lost.ended());
        assert!(lost.finish_ucs4(0).is_err());
        let (first, second) = siege.campaign_message().unwrap();
        game.tell_campaign(first, second)?;
        let pending = game.save();
        let mut game = CampaignRuntime::restore(campaign, &pending)?;
        assert!(game.finish_ucs3(0).is_err());
        assert!(game.finish_surface(true).is_err());
        assert!(game.finish_ucs4(u32::MAX).is_err());
        assert_eq!(game.save(), pending);
        let offset = game.messages().len();
        let args = siege.finish(1234)?;
        game.finish_ucs4(1234)?;
        assert!(game.finish_ucs4(1234).is_err());
        game.advance_to_choice(200)?;
        assert_eq!(game.outcome(4), Some(1));
        let expected = [(0, 4), (1, 30), (2, 31), (3, 32)].map(|(level, slot)| MissionMessage {
            level,
            slot,
            event: 14,
            args,
        });
        assert_eq!(&game.messages()[offset..], expected);
        let restored = CampaignRuntime::restore(campaign, &game.save())?;
        assert_eq!(restored.messages(), game.messages());
        let home = &restored.bases(data)?[0];
        assert_eq!(home.grants, [1800, 1234]);
        assert_eq!(home.cash, 20_000 + 1800 + 1234);
        // Slot five starts automatically. No selection event is dispatched.
        assert!(!restored.ended() && !restored.can_choose());
        assert!(
            restored
                .levels()
                .iter()
                .any(|l| l.level == 0 && l.slot == 5 && l.active)
        );
        ucs5_result(data, campaign, restored)
    }

    fn ucs5_result(
        data: &Library,
        campaign: &Script,
        mut game: CampaignRuntime<'_>,
    ) -> io::Result<()> {
        use crate::eco::ucs5::{Counts, Inputs, MissionRun};
        let entry = game.campaign().mission(5).unwrap();
        let (map, _) = data.mission(&entry.mission_name)?;
        let logic = data.script(&format!("Scripts/Campaigns/{}", entry.script_name))?;
        let mut mission = MissionRun::new(&logic, &map)?;
        let mut inputs = Inputs {
            human: Counts {
                vehicles: 8,
                buildings: 0,
            },
            surface_gate_explored: true,
            rebel_explored: [true; 11],
            rebel_buildings: 1,
            lc_buildings: 1,
        };
        for tick in 1..=2500 {
            game.tick()?;
            mission.step(inputs)?;
            match tick {
                1000 => mission.lost(false, inputs.human)?,
                1800 => {
                    inputs.rebel_buildings = 0;
                    mission.lost(true, inputs.human)?;
                }
                2012 => {
                    inputs.lc_buildings = 0;
                    mission.lost(true, inputs.human)?;
                }
                _ => {}
            }
            if mission.outcome().is_some() {
                break;
            }
        }
        assert_eq!(mission.outcome(), Some(true));
        assert!(game.finish_surface(true).is_err());
        let mut loss = game.clone();
        loss.tell_campaign(5, 2)?;
        assert!(loss.ended() && loss.finish_surface(false).is_err());
        let offset = game.messages().len();
        let (slot, status) = mission.campaign_message().unwrap();
        game.tell_campaign(slot, status)?;
        let pending = game.save();
        let mut game = CampaignRuntime::restore(campaign, &pending)?;
        assert!(game.tick().is_err());
        assert!(game.tell_campaign(5, 1).is_err());
        assert!(game.finish_surface(false).is_err());
        assert!(game.finish_ucs4(100).is_err());
        assert!(game.finish_ucs6(100).is_err());
        assert_eq!(game.save(), pending);
        mission.finish()?;
        game.finish_surface(true)?;
        assert_eq!(game.outcome(5), Some(1));
        game.advance_to_choice(200)?;
        let restored = CampaignRuntime::restore(campaign, &game.save())?;
        assert!(restored.choices().map(|entry| entry.slot).eq([6]));
        // No event 13 payout. After removing the surface, the campaign
        // notifies only the three auxiliary levels.
        let expected = [(1, 30), (2, 31), (3, 32)].map(|(level, slot)| MissionMessage {
            level,
            slot,
            event: 14,
            args: [2, 0, 0, 0],
        });
        assert_eq!(&restored.messages()[offset..], expected);
        let home = &restored.bases(data)?[0];
        assert_eq!(home.grants, [1800, 1234]);
        assert_eq!(home.cash, 20_000 + 1800 + 1234);
        ucs6_result(data, campaign, restored)
    }

    fn ucs6_result(
        data: &Library,
        campaign: &Script,
        mut game: CampaignRuntime<'_>,
    ) -> io::Result<()> {
        use crate::eco::ucs6::{Counts, Inputs, MissionRun};
        let initial = game.save();
        assert!(game.tell_campaign(6, 1).is_err());
        assert!(game.select(7).is_err());
        assert_eq!(game.save(), initial);
        game.select(6)?;
        assert!(
            game.levels()
                .iter()
                .any(|l| l.level == 0 && l.slot == 6 && l.active)
        );
        assert!(game.finish_ucs6(99).is_err());
        let mut lost = game.clone();
        lost.tell_campaign(6, 2)?;
        assert!(lost.ended() && lost.finish_ucs6(99).is_err());
        let entry = game.campaign().mission(6).unwrap();
        let (map, _) = data.mission(&entry.mission_name)?;
        let logic = data.script(&format!("Scripts/Campaigns/{}", entry.script_name))?;
        let mut mission = MissionRun::new(&logic, &map)?;
        // Supply only observations: a surviving human base, five trucks
        // reaching the destination, then the two enemy bases falling.
        let mut input = Inputs {
            human: Counts {
                vehicles: 5,
                buildings: 1,
            },
            ed_buildings: 1,
            lc_buildings: 1,
            ..Inputs::default()
        };
        for tick in 1..=25_000 {
            game.tick()?;
            mission.step(input)?;
            match tick {
                24_244 => input.trucks = [map.point(7); 5],
                24_255 => {
                    input.ed_buildings = 0;
                    mission.lost(true, input.human, input.trucks)?;
                }
                24_400 => input.lc_explored = true,
                24_500 => {
                    input.lc_buildings = 0;
                    mission.lost(true, input.human, input.trucks)?;
                }
                _ => {}
            }
            if mission.outcome().is_some() {
                break;
            }
        }
        assert_eq!(mission.outcome(), Some(true));
        let (slot, status) = mission.campaign_message().unwrap();
        game.tell_campaign(slot, status)?;
        let pending = game.save();
        let mut game = CampaignRuntime::restore(campaign, &pending)?;
        assert!(game.finish_surface(true).is_err());
        assert!(game.finish_ucs4(99).is_err());
        assert_eq!(game.save(), pending);
        let offset = game.messages().len();
        mission.finish(99)?;
        game.finish_ucs6(mission.payout().unwrap())?;
        assert!(game.finish_ucs6(99).is_err());
        game.advance_to_choice(200)?;
        let restored = CampaignRuntime::restore(campaign, &game.save())?;
        assert_eq!(restored.outcome(6), Some(1));
        assert!(restored.choices().map(|e| e.slot).eq([7]));
        // Event 13 pays all four levels before destroying the surface.
        // Only the three bases receive the campaign's following message.
        let destinations = [(0, 6), (1, 30), (2, 31), (3, 32)];
        let messages = |args| {
            destinations.map(|(level, slot)| MissionMessage {
                level,
                slot,
                event: 14,
                args,
            })
        };
        assert_eq!(
            &restored.messages()[offset..offset + 4],
            messages([3, 99, 0, 0])
        );
        assert_eq!(
            &restored.messages()[offset + 4..],
            &messages([4, 0, 0, 0])[1..]
        );
        let home = &restored.bases(data)?[0];
        assert_eq!(home.grants, [1800, 1234, 99]);
        assert_eq!(home.cash, 20_000 + 1800 + 1234 + 99);
        check_ucs7(data, campaign, restored)
    }

    fn check_ucs7(
        data: &Library,
        campaign: &Script,
        mut game: CampaignRuntime<'_>,
    ) -> io::Result<()> {
        use crate::eco::ucs7::{Inputs, MissionRun};
        assert!(game.tell_campaign(7, 1).is_err());
        game.select(7)?;
        let script = data.script("ls_ucs_m07")?;
        assert_eq!(script.events().get(13), Some(&0));
        let mut lost = game.clone();
        assert!(lost.tell_campaign(6, 2).is_err());
        lost.tell_campaign(7, 2)?;
        assert!(lost.ended());
        assert!(game.finish_surface(true).is_err());
        let map = data.mission("!ds_ucsmission7")?.0;
        let mut mission = MissionRun::new(&script, &map, &data.parameters()?, data)?;
        let mut input = Inputs {
            human_buildings: 2,
            ed_buildings: 1,
            lc_buildings: 1,
            ed_ships: 0,
        };
        // Distinct losses let the installed script process both bases.
        // One human building survives the two scripted blasts.
        for tick in 1..=780 {
            game.tick()?;
            let effect = mission.step(input)?;
            match tick {
                348 => input.ed_buildings = 0,
                390 => input.lc_buildings = 0,
                500 => mission.casualty(false, input.human_buildings)?,
                _ => {}
            }
            if effect.kill.is_some() {
                input.human_buildings = 1;
            }
            if tick == 348 || tick == 390 || tick == 737 {
                mission.casualty(true, input.human_buildings)?;
            }
        }
        let (slot, status) = mission.campaign_message().unwrap();
        assert_eq!((slot, status), (7, 1));
        game.tell_campaign(slot, status)?;
        let pending = game.save();
        let mut game = CampaignRuntime::restore(campaign, &pending)?;
        assert!(game.finish_surface(false).is_err());
        assert!(game.finish_ucs6(99).is_err());
        assert_eq!(game.save(), pending);
        let offset = game.messages().len();
        game.finish_surface(true)?;
        game.advance_to_choice(200)?;
        let game = CampaignRuntime::restore(campaign, &game.save())?;
        assert_eq!(game.outcome(7), Some(1));
        assert!(game.choices().map(|e| e.slot).eq([8]));
        assert!(
            game.campaign()
                .mission(8)
                .unwrap()
                .mission_name
                .eq_ignore_ascii_case("!ds_ucsmission8")
        );
        // No event 13. Only the three bases receive the next announcement.
        let expected = [(1, 30), (2, 31), (3, 32)].map(|(level, slot)| MissionMessage {
            level,
            slot,
            event: 14,
            args: [5, 0, 0, 0],
        });
        assert_eq!(&game.messages()[offset..], expected);
        assert_eq!(game.bases(data)?[0].grants, [1800, 1234, 99]);

        let mut game = game;
        game.select(8)?;
        let map = data.mission("!ds_ucsmission8")?.0;
        let script = data.script("ls_ucs_m08")?;
        let mut mission =
            crate::eco::ucs8::MissionRun::new(&script, &map, &data.parameters()?, data)?;
        for t in 1..=2098 {
            game.tick()?;
            mission.step(crate::eco::ucs8::Inputs {
                human_units: 1,
                lc_buildings: 1,
                ..Default::default()
            })?;
            if t == 2096 {
                mission.casualty(crate::eco::ucs8::Loss::Building)?;
            }
        }
        let (slot, status) = mission.campaign_message().expect("UCS8 campaign callback");
        assert_eq!((slot, status), (8, 1));
        game.tell_campaign(slot, status)?;
        let mut game = CampaignRuntime::restore(campaign, &game.save())?;
        game.finish_surface(true)?;
        game.advance_to_choice(200)?;
        let game = CampaignRuntime::restore(campaign, &game.save())?;
        assert_eq!(game.outcome(8), Some(1));
        assert!(
            game.levels()
                .iter()
                .any(|l| l.level == 0 && l.slot == 9 && l.active)
        );
        assert!(!game.can_choose());
        let mut game = game;
        let mut dead = game.clone();
        dead.tell_campaign(9, 2)?;
        assert!(dead.ended());
        for _ in 0..106 {
            game.tick()?;
        }
        game.tell_campaign(9, 1)?;
        game.finish_surface(true)?;
        game.advance_to_choice(200)?;
        let game = CampaignRuntime::restore(campaign, &game.save())?;
        assert_eq!(game.outcome(9), Some(1));
        assert!(!game.can_choose());
        assert!(
            game.levels()
                .iter()
                .any(|l| l.level == 0 && l.slot == 10 && l.active)
        );
        assert_eq!(game.bases(data)?[0].grants, [1800, 1234, 99]);
        check_terminal(campaign, game, 10)
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_campaigns() -> io::Result<()> {
        let root = std::path::PathBuf::from(std::env::var_os("MOON_WD").expect("set MOON_WD"));
        let archive = Library::open(&root)?;
        let mut counts = (0, 0, 0, 0);
        let mut choices = Vec::new();
        for name in archive.scripts() {
            let script = archive.script(name)?;
            if script.events().len() != 20 {
                continue;
            }
            let mut runtime = CampaignRuntime::start(&script)?;
            assert!(!runtime.can_choose());
            runtime.advance_to_choice(200)?;
            let campaign = runtime.campaign();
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
            let before = runtime.save();
            for choice in runtime.choices() {
                let mut branch = CampaignRuntime::restore(&script, &before)?;
                branch.select(choice.slot)?;
                let surface = branch.levels().iter().find(|l| l.level == 0).unwrap();
                assert!(surface.active && surface.slot == choice.slot);
                assert!(!branch.can_choose());
                assert_eq!(branch.levels().len(), campaign.initial_levels().len() + 1);
                let resumed = CampaignRuntime::restore(&script, &branch.save())?;
                assert_eq!(resumed.levels(), branch.levels());
                choices.push((runtime.ticks(), choice.slot));
            }
            for entry in campaign.missions() {
                if !runtime.choices().any(|e| e.slot == entry.slot) {
                    assert!(runtime.clone().select(entry.slot).is_err());
                }
                archive.mission(&format!("Levels\\{}", entry.mission_name))?;
                let mission =
                    archive.script(&format!("Scripts\\Campaigns\\{}", entry.script_name))?;
                assert_eq!(mission.events().len(), 22);
            }
        }
        assert_eq!(counts, (9, 48, 18, 6));
        choices.sort();
        assert_eq!(choices, [(101, 0), (101, 1)]);
        Ok(())
    }
}
