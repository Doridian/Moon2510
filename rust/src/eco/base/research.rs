//! Translate auxiliary script permissions against the currently installed
//! parameter table. Numeric research IDs are local to each PAR revision.
use super::{Base, Permission};
use crate::{
    parameters::Parameters,
    research::{Mode, Queue},
    session::invalid,
};
use std::{collections::BTreeSet, io};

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
                let (name, enable) = match effect {
                    Permission::AddResearch {
                        player: recipient,
                        key,
                    } if *recipient == player => (key, None),
                    Permission::Research { key, enabled } if b.player == player => {
                        (key, Some(*enabled))
                    }
                    _ => continue,
                };
                let Some(item) = params.research_named(name) else {
                    unknown.insert(name.clone());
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
    use super::*;
    use crate::{archive::Archive, eco::campaign::CampaignRuntime};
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
