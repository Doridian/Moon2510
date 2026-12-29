//! Research readiness for PAR designs. PlayerResearch::start_research
//! opens the first entry of a group. Each upgrade replaces its immediate
//! predecessor (open_group_entries and replace_by_next_level).
use super::{BTreeSet, Parameters, invalid, io};
use crate::research::Queue;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum DesignKind {
    Hull,
    Weapon,
    Ammunition,
    Building,
    Equipment,
    Shield,
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct DesignStatus<'a> {
    pub name: &'a str,
    pub kind: DesignKind,
    /// Zero-based position within this PAR group.
    pub level: u32,
    /// Research covers this entry and every earlier level, even if replaced.
    pub unlocked: bool,
    /// Highest consecutively unlocked level in this group.
    pub best: bool,
    /// Outstanding direct grants, including those of preceding levels.
    /// IDs retain first occurrence order. Queued and script-only items stay
    /// here until granted. Queue::enqueue handles the research item's own tree.
    /// An upgrade with no trigger can stay locked even with no missing IDs.
    /// Use `unlocked` or `best` to filter available designs.
    pub missing: Vec<u32>,
}

pub(in crate::parameters) struct Series {
    index: u32,
    side: u8,
    kind: DesignKind,
    names: Vec<String>,
}

impl Series {
    pub(in crate::parameters) fn new(index: u32, side: u32, group: u32) -> Option<Self> {
        let kind = match group {
            1 => DesignKind::Hull,
            2 => DesignKind::Weapon,
            3 => DesignKind::Ammunition,
            4 => DesignKind::Building,
            6 => DesignKind::Equipment,
            7 => DesignKind::Shield,
            _ => return None,
        };
        if side > 3 || side == 0 && !matches!(kind, DesignKind::Ammunition | DesignKind::Shield) {
            return None;
        }
        Some(Self {
            index,
            side: side as u8,
            kind,
            names: Vec::new(),
        })
    }

    pub(in crate::parameters) fn push(&mut self, name: &[u8]) {
        self.names
            .push(name.iter().copied().map(char::from).collect());
    }

    fn statuses<'a>(
        &'a self,
        db: &'a Parameters,
        queue: &Queue,
    ) -> impl Iterator<Item = DesignStatus<'a>> {
        let mut seen = BTreeSet::new();
        let mut missing = Vec::new();
        let mut reachable = true;
        self.names.iter().enumerate().map(move |(level, name)| {
            let needs = db
                .prerequisites(name)
                .expect("parsed design belongs to this catalog");
            // Only a grant can trigger an upgrade. A later entry with no
            // requirements never opens, even if its predecessor is available.
            if level != 0 && needs.is_empty() {
                reachable = false;
            }
            for &id in needs {
                if !queue.has(id) && seen.insert(id) {
                    missing.push(id);
                }
            }
            let unlocked = reachable && missing.is_empty();
            let best = unlocked
                && !self
                    .names
                    .get(level + 1)
                    .and_then(|name| db.prerequisites(name))
                    .is_some_and(|ids| !ids.is_empty() && ids.iter().all(|&id| queue.has(id)));
            DesignStatus {
                name,
                kind: self.kind,
                level: level as u32,
                unlocked,
                best,
                missing: missing.clone(),
            }
        })
    }
}

impl Parameters {
    /// ProductionRecord IDs are group ordinal in the high word and level
    /// in the low word. Never truncate an oversized PAR index into an alias.
    pub(in crate::parameters) fn design_levels(
        &self,
    ) -> impl Iterator<Item = (u32, u8, DesignKind, &str)> {
        self.research.series.iter().flat_map(|series| {
            series
                .names
                .iter()
                .enumerate()
                // No upgrade event can open a later level without needs.
                .take_while(|(level, name)| {
                    *level == 0
                        || self
                            .prerequisites(name)
                            .is_some_and(|needs| !needs.is_empty())
                })
                .filter_map(move |(level, name)| {
                    let group = u16::try_from(series.index).ok()?;
                    let level = u16::try_from(level).ok()?;
                    Some((
                        (u32::from(group) << 16) | u32::from(level),
                        series.side,
                        series.kind,
                        name.as_str(),
                    ))
                })
        })
    }

    /// Design research for the queue's faction, in PAR group and level order.
    /// Neutral ammunition and shields are shared. Reports the technology
    /// implied by the current grant set. Map-specific building restrictions,
    /// mount compatibility and production capacity are separate checks.
    ///
    /// C++ advances an upgrade only on the grant that completes its research.
    /// A queue snapshot has no grant chronology, so out-of-order script grants
    /// can yield a lower in-game level than this report.
    pub fn designs<'a>(
        &'a self,
        queue: &Queue,
    ) -> io::Result<impl Iterator<Item = DesignStatus<'a>>> {
        if !queue.matches_catalog(self.research_items()) {
            return Err(invalid("queue and design research catalogs differ"));
        }
        Ok(self
            .research
            .series
            .iter()
            .filter(move |s| s.side == 0 || s.side == queue.race())
            .flat_map(move |s| s.statuses(self, queue)))
    }

    /// As in [Self::designs], with case-insensitive ASCII lookup. Foreign
    /// groups and data entries that never appear in design lists return None.
    pub fn design_status<'a>(
        &'a self,
        name: &str,
        queue: &Queue,
    ) -> io::Result<Option<DesignStatus<'a>>> {
        Ok(self
            .designs(queue)?
            .find(|entry| entry.name.eq_ignore_ascii_case(name)))
    }
}
