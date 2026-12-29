//! Translate auxiliary script permissions against the currently installed
//! parameter table. Numeric research IDs are local to each PAR revision.
use super::{Archive, Base, CampaignRuntime, Permission};
use crate::{
    parameters::Parameters,
    research::{Mode, Queue},
    session::invalid,
};
use std::{collections::BTreeSet, io, rc::Rc};

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ResearchEvent {
    /// One-based base tick, or zero for broadcasts during campaign setup.
    pub tick: u32,
    pub effect: ResearchEffect,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum ResearchEffect {
    SetCash(u32),
    AddCash(u32),
    Grant(String),
    Enable(String, bool),
}

impl CampaignRuntime<'_> {
    /// Cash and research inputs for one persistent player, including grants
    /// from other bases. Ties follow level then VM order, with messages
    /// delivered before that level's tick. At most three times MAX_CALLS
    /// effects can be emitted, one per native call.
    pub fn research_events(&self, data: &Archive, player: u8) -> io::Result<Vec<ResearchEvent>> {
        if !(1..=3).contains(&player) {
            return Err(invalid("invalid base research player"));
        }
        Ok(self.replay_bases(data, Some(player))?.1)
    }
}

// Keep effects inside the transaction cloned by Instance::invoke, including
// rollback on failed script calls. Sleeping and unrelated wakes copy no keys.
#[derive(Clone, Default)]
pub(super) struct Trace {
    pub(super) player: Option<u8>,
    pub(super) tick: u32,
    pub(super) events: Rc<Vec<ResearchEvent>>,
}

impl Trace {
    pub(super) fn record(&mut self, player: u8, effect: ResearchEffect) {
        if self.player == Some(player) {
            Rc::make_mut(&mut self.events).push(ResearchEvent {
                tick: self.tick,
                effect,
            });
        }
    }

    pub(super) fn permission(&mut self, owner: u8, permission: &Permission) {
        let Some(player) = self.player else { return };
        if let Some((name, enable)) = research_for(permission, owner, player) {
            let effect = match enable {
                Some(on) => ResearchEffect::Enable(name.to_owned(), on),
                None => ResearchEffect::Grant(name.to_owned()),
            };
            self.record(player, effect);
        }
    }
}

fn research_for(permission: &Permission, owner: u8, player: u8) -> Option<(&str, Option<bool>)> {
    match permission {
        Permission::AddResearch {
            player: recipient,
            key,
        } if *recipient == player => Some((key, None)),
        Permission::Research { key, enabled } if owner == player => Some((key, Some(*enabled))),
        _ => None,
    }
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct BaseResearch {
    pub queue: Queue,
    /// Older campaign scripts also mention keys absent in newer tables.
    pub unknown: BTreeSet<String>,
}

impl BaseResearch {
    /// Rebuild a player's permissions and initial grants. A different
    /// faction's base can grant an item to this player, but can only
    /// enable or disable its own projects.
    pub fn replay(params: &Parameters, bases: &[Base], player: u8) -> io::Result<Self> {
        let mut queue = Queue::new(player, Mode::Campaign).map_err(|e| invalid(e.to_string()))?;
        let mut unknown = BTreeSet::new();
        let items = params.research_items();
        for b in bases {
            for effect in &b.permissions {
                let Some((name, enable)) = research_for(effect, b.player, player) else {
                    continue;
                };
                let Some(item) = params.research_named(name) else {
                    unknown.insert(name.to_owned());
                    continue;
                };
                match enable {
                    Some(on) => queue.set_enabled(items, item.id, on),
                    None => queue.grant(items, item.id),
                }
                .map_err(|e| invalid(e.to_string()))?;
            }
        }
        Ok(Self { queue, unknown })
    }
}

#[cfg(test)]
mod tests {
    use super::super::{Level, MAX_CALLS, Mission, MissionMessage, Runner, Script};
    use super::*;
    use crate::mission::tests::fixture;
    use ResearchEffect::*;

    #[test]
    fn deliveries_precede_the_vm_and_failed_wakes_rollback() -> io::Result<()> {
        // State #557 sets cash to 19. Event 14 calls #558 to add seven.
        let mut script = Script {
            variables_size: 8,
            states: vec![0],
            events: vec![0; 22],
            ..Script::default()
        };
        for (index, value) in [(557, 19), (558, 7)] {
            script
                .code
                .extend([0xb8, value, 0, 0, 0, 0x50, 0xb8, 2, 1, 0, 0, 0x50, 0xe8]);
            script.links.insert(script.code.len() as u32, index);
            script.code.extend([0, 0, 0, 0, 0xc3]);
        }
        script.events[14] = 18;
        let level = Level {
            level: 2,
            slot: 31,
            player: Some(2),
            active: true,
        };
        let msg = MissionMessage {
            level: 2,
            slot: 31,
            event: 14,
            args: [0; 4],
        };
        let mission = Mission::parse(&fixture(true), None)?;
        let mut runner = Runner::new(&script, &mission, level, true)?;
        runner.host.trace.player = Some(2);
        runner.deliver(0, msg)?;
        runner.deliver(1, msg)?;
        runner.advance(1)?;
        runner.deliver(2, msg)?;
        runner.advance(2)?;
        runner.host.calls = MAX_CALLS;
        assert!(runner.deliver(3, msg).is_err());
        let (base, trace) = runner.finish();
        assert_eq!((base.cash, base.grants), (19, vec![7, 7, 7]));
        assert_eq!(
            trace,
            [
                (0, AddCash(7)),
                (1, AddCash(7)),
                (1, SetCash(19)),
                (2, AddCash(7)),
                (2, SetCash(19))
            ]
            .map(|(tick, effect)| ResearchEvent { tick, effect })
        );

        // A native can succeed before a bad opcode aborts the VM transaction.
        script.code[17] = 0xff;
        let mut invalid = Runner::new(&script, &mission, level, true)?;
        invalid.host.trace.player = Some(2);
        assert!(invalid.advance(1).is_err());
        let (base, trace) = invalid.finish();
        assert_eq!(base.cash, 0);
        assert!(trace.is_empty());
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_openings_and_cross_level_grants() -> io::Result<()> {
        let wd = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&wd))?;
        for (name, cash, grants, permissions) in [
            ("campaignUCS_LS", 20000, 45, 29),
            ("campaignED_LS", 30000, 20, 46),
            ("campaignlc_ds", 5000, 18, 37),
        ] {
            let script = data.script(name)?;
            let mut run = CampaignRuntime::start(&script)?;
            let home = run.base_home().unwrap();
            assert!(run.research_events(&data, 0).is_err());
            assert!(run.research_events(&data, 4).is_err());
            assert!(run.research_events(&data, home)?.is_empty());
            run.tick()?;
            let events = run.research_events(&data, home)?;
            assert_eq!(events[0].effect, SetCash(cash));
            assert!(events.iter().all(|e| e.tick == 1));
            assert_eq!(
                events
                    .iter()
                    .filter(|e| matches!(e.effect, Grant(_)))
                    .count(),
                grants
            );
            assert_eq!(
                events
                    .iter()
                    .filter(|e| matches!(e.effect, Enable(..)))
                    .count(),
                permissions
            );
            if home == 3 {
                // Level 3 grants a key after level 1's own setup.
                let ucs = run.research_events(&data, 1)?;
                assert_eq!(ucs[0].effect, SetCash(10000));
                assert_eq!(
                    ucs.last().unwrap().effect,
                    Grant("RES_MISSION_PACK1_ONLY".into())
                );
                assert_eq!(ucs.len(), 33);
            }
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_research_from_all_bases() -> io::Result<()> {
        let wd = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&wd))?;
        let params = data.parameters()?;
        let script = data.script("campaignlc_ds")?;
        let mut run = CampaignRuntime::start(&script)?;
        run.advance_to_choice(200)?;
        run.select(0)?;
        let bases = run.bases(&data)?;
        let pack = params.research_named("RES_MISSION_PACK1_ONLY").unwrap().id;
        for id in 1..=3 {
            let state = BaseResearch::replay(&params, &bases, id)?;
            assert!(state.queue.has(pack));
            assert!(!state.queue.is_enabled(params.research_items(), pack));
            if id == 3 {
                assert!(state.unknown.contains("RES_LC_ULU1"));
                assert!(
                    state
                        .queue
                        .has(params.research_named("res_lc_ulu2").unwrap().id)
                );
                assert!(!state.queue.is_enabled(
                    params.research_items(),
                    params.research_named("RES_LC_ULU3").unwrap().id
                ));
            }
            let restored = CampaignRuntime::restore(&script, &run.save())?;
            assert_eq!(
                state,
                BaseResearch::replay(&params, &restored.bases(&data)?, id)?
            );
        }
        assert!(BaseResearch::replay(&params, &bases, 4).is_err());
        Ok(())
    }
}
