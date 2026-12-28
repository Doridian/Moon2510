//! PAR research items and the requirements on parameter entries.
//! Numeric references are local to this file and can change between updates.
use super::{BTreeMap, Parameters, Reader, invalid, io};
use std::collections::BTreeSet;

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Research {
    pub id: u32,
    pub name: String,
    /// 0 is shared, 1 UCS, 2 ED, 3 LC.
    pub race: u8,
    pub kind: u8,
    /// File order is the order used by Player::queue_with_needed_items.
    pub prerequisites: Vec<u32>,
    pub campaign_cost: u32,
    pub skirmish_cost: u32,
    /// Base durations before mission divisors and laboratory modifiers.
    pub campaign_ticks: u32,
    pub skirmish_ticks: u32,
}
impl Research {
    /// A self-reference keeps the item off the normal unlock tree. The
    /// mission may still grant it. Do not follow a self-edge recursively.
    pub fn script_only(&self) -> bool {
        self.prerequisites.contains(&self.id)
    }
}

pub(super) struct Catalog {
    items: Vec<Research>,
    names: BTreeMap<String, u32>,
    requirements: BTreeMap<String, Vec<u32>>,
}

impl Parameters {
    pub fn research_items(&self) -> &[Research] {
        &self.research.items
    }
    pub fn research(&self, id: u32) -> Option<&Research> {
        self.research.items.get(id as usize)
    }
    pub fn research_named(&self, name: &str) -> Option<&Research> {
        self.research(*self.research.names.get(&name.to_ascii_lowercase())?)
    }
    /// Direct requirements on an object or data entry. An empty slice
    /// denotes no research requirement, independently of level and race.
    pub fn prerequisites(&self, design: &str) -> Option<&[u32]> {
        let key = design.to_ascii_lowercase();
        self.entries.get(&key)?;
        Some(
            self.research
                .requirements
                .get(&key)
                .map_or(&[], Vec::as_slice),
        )
    }
}
impl Reader<'_> {
    pub(super) fn requirements(&mut self, max_items: usize) -> io::Result<Vec<u32>> {
        let count = self.word()? as usize;
        if count > max_items {
            return Err(invalid("too many research requirements"));
        }
        let len = count
            .checked_mul(4)
            .ok_or_else(|| invalid("parameter word count overflow"))?;
        let mut seen = BTreeSet::new();
        self.consume(len)?
            .as_chunks::<4>()
            .0
            .iter()
            .map(|&b| {
                let n = u32::from_le_bytes(b);
                if count > 1 && !seen.insert(n) {
                    return Err(invalid("duplicate research requirement"));
                }
                Ok(n)
            })
            .collect()
    }
    fn signed_value(&mut self) -> io::Result<u32> {
        let n = self.word()?;
        if n > i32::MAX as u32 {
            return Err(invalid("negative research value"));
        }
        Ok(n)
    }
    fn duration(&mut self) -> io::Result<u32> {
        // ResearchItem::get_time uses signed 32-bit arithmetic.
        self.signed_value()?
            .checked_mul(1200)
            .filter(|&t| t <= i32::MAX as u32)
            .ok_or_else(|| invalid("research duration overflow"))
    }
}

impl Catalog {
    pub(super) const MIN_ITEM_BYTES: usize = 48;
    pub(super) fn read(
        r: &mut Reader<'_>,
        requirements: BTreeMap<String, Vec<u32>>,
    ) -> io::Result<Self> {
        let count = r.word()?;
        r.word()?; // array metadata
        if count as usize > r.0.len() / Self::MIN_ITEM_BYTES
            || requirements.values().flatten().any(|&id| id >= count)
        {
            return Err(invalid("invalid research table or entry reference"));
        }
        let mut names = BTreeMap::new();
        let mut items = Vec::new();
        for id in 0..count {
            if r.word()? != id {
                return Err(invalid("research index mismatch"));
            }
            let race = r.word()?;
            let campaign_cost = r.signed_value()?;
            let skirmish_cost = r.signed_value()?;
            let campaign_ticks = r.duration()?;
            let skirmish_ticks = r.duration()?;
            let key = r.string()?;
            if key.is_empty() || key.len() > 255 || key.contains(&0) {
                return Err(invalid("invalid research name"));
            }
            let name: String = key.iter().copied().map(char::from).collect();
            if names.insert(name.to_ascii_lowercase(), id).is_some() {
                return Err(invalid("duplicate research name"));
            }
            r.string()?; // secondary text
            let kind = r.word()?;
            r.string()?; // optional display mesh
            r.word()?; // mesh pose
            let prerequisites = r.requirements(count as usize)?;
            if race > 3
                || kind > 3
                || prerequisites.iter().any(|&n| n >= count)
                || (campaign_ticks == 0 || skirmish_ticks == 0) && !prerequisites.contains(&id)
            {
                return Err(invalid("invalid research fields"));
            }
            items.push(Research {
                id,
                name,
                race: race as u8,
                kind: kind as u8,
                campaign_cost,
                skirmish_cost,
                campaign_ticks,
                skirmish_ticks,
                prerequisites,
            });
        }
        validate_dependencies(&items)?;
        Ok(Self {
            items,
            names,
            requirements,
        })
    }
}

// Validate after reading every item, since some prerequisites occur later.
// Peel off dependents iteratively so a long chain cannot exhaust the stack.
fn validate_dependencies(items: &[Research]) -> io::Result<()> {
    fn needs(item: &Research) -> impl Iterator<Item = usize> {
        item.prerequisites
            .iter()
            .copied()
            .filter(|&id| id != item.id)
            .map(|id| id as usize)
    }
    let mut dependents = vec![0usize; items.len()];
    for item in items {
        for index in needs(item) {
            let race = items[index].race;
            if race != 0 && race != item.race {
                return Err(invalid("foreign research prerequisite"));
            }
            dependents[index] += 1;
        }
    }
    let mut ready: Vec<_> = (0..items.len()).filter(|&i| dependents[i] == 0).collect();
    while let Some(i) = ready.pop() {
        for index in needs(&items[i]) {
            dependents[index] -= 1;
            if dependents[index] == 0 {
                ready.push(index)
            }
        }
    }
    if dependents.iter().any(|&n| n != 0) {
        return Err(invalid("cyclic research dependencies"));
    }
    Ok(())
}

#[cfg(test)]
pub(super) fn test_table(b: &mut Vec<u8>) {
    for n in [1, u32::MAX, 0, 0, 20, 10, 2, 1, 5] {
        b.extend(n.to_le_bytes());
    }
    b.extend(b"study");
    b.extend([0; 20]);
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::archive::Archive;

    fn file(items: &[(&str, u32, &[u32])]) -> Vec<u8> {
        let mut b = b"PAR\0".to_vec();
        for n in [0, 0, 0, items.len() as u32, u32::MAX] {
            b.extend(n.to_le_bytes())
        }
        for (id, &(name, race, needs)) in items.iter().enumerate() {
            for n in [id as u32, race, 90, 10, 7, 3, name.len() as u32] {
                b.extend(n.to_le_bytes())
            }
            b.extend(name.as_bytes());
            for n in [0, 2, 0, 0, needs.len() as u32] {
                b.extend(n.to_le_bytes())
            }
            for &n in needs {
                b.extend(n.to_le_bytes())
            }
        }
        b
    }
    #[test]
    fn forward_requirements_and_self_gates_preserve_file_order() {
        let b = file(&[("laser", 2, &[2, 1]), ("GATE", 0, &[1]), ("light", 2, &[])]);
        let p = Parameters::parse(&b).unwrap();
        let laser = p.research_named("LaSer").unwrap();
        assert_eq!(p.research(0), Some(laser));
        assert_eq!(
            (
                laser.race,
                laser.kind,
                laser.campaign_cost,
                laser.skirmish_cost
            ),
            (2, 2, 90, 10)
        );
        assert_eq!((laser.campaign_ticks, laser.skirmish_ticks), (8400, 3600));
        assert_eq!(laser.prerequisites, [2, 1]);
        assert!(p.research(1).unwrap().script_only());
        assert!(!laser.script_only());
        assert!(p.research(3).is_none());
        assert!(p.research_named("missing").is_none());
        for i in 0..b.len() {
            assert!(Parameters::parse(&b[..i]).is_err());
        }
    }
    #[test]
    fn reject_inconsistent_research() {
        for entries in [
            vec![("x", 1, &[1][..])],
            vec![("bad", 1, &[1, 1][..]), ("first", 0, &[])],
            vec![("a", 1, &[1][..]), ("b", 2, &[])],
            vec![("a", 1, &[1][..]), ("b", 1, &[2]), ("c", 1, &[0])],
            vec![("foo", 1, &[][..]), ("Foo", 1, &[])],
            vec![("", 1, &[][..])],
            vec![("a\0b", 1, &[][..])],
        ] {
            assert!(Parameters::parse(&file(&entries)).is_err(), "{entries:?}");
        }
        for (offset, value) in [
            (16, u32::MAX),
            (24, 1),
            (28, 4),
            (32, u32::MAX),
            (36, u32::MAX),
            (40, 0),
            (44, 1_800_000),
            (60, 4),
            (72, u32::MAX),
        ] {
            let mut b = file(&[("test", 2, &[])]);
            b[offset..offset + 4].copy_from_slice(&value.to_le_bytes());
            assert!(Parameters::parse(&b).is_err(), "offset {offset}");
        }
    }
    #[test]
    fn design_references_must_exist() {
        use super::super::tests::{entry, group};
        let mut b = group(1);
        let at = b.len() + 4 + 3;
        entry(&mut b, b"gun", &[0; 14], None);
        b.splice(at..at + 4, [1, 0, 0, 0, 0, 0, 0, 0]);
        test_table(&mut b);
        let p = Parameters::parse(&b).unwrap();
        assert_eq!(p.prerequisites("GUN"), Some([0].as_slice()));
        assert_eq!(p.prerequisites("unknown"), None);
        b[at + 4] = 1;
        assert!(Parameters::parse(&b).is_err());
    }
    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_research_catalog() -> io::Result<()> {
        let dir = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let base = Archive::parse(std::fs::read(dir.join("Parameters.wd"))?)?.parameters()?;
        assert_eq!(base.research_items().len(), 270);
        assert_eq!(
            base.research_named("RES_MISSION_PACK1_ONLY").unwrap().id,
            269
        );
        let db = Archive::open(&dir)?.parameters()?;
        let items = db.research_items();
        assert_eq!(items.len(), 276);
        let mut races = [0; 4];
        for (id, item) in items.iter().enumerate() {
            assert_eq!(id, item.id as usize);
            assert_eq!(db.research_named(&item.name), Some(item));
            races[item.race as usize] += 1;
            for &n in &item.prerequisites {
                let p = db.research(n).unwrap();
                assert!(p.race == 0 || p.race == item.race);
            }
        }
        assert_eq!(races, [10, 100, 96, 70]);
        assert_eq!(items.iter().filter(|i| i.script_only()).count(), 7);
        let mission = db.research_named("res_mission_pack1_only").unwrap();
        assert_eq!(mission.id, 275);
        assert!(mission.script_only());
        assert_eq!((mission.campaign_cost, mission.skirmish_ticks), (0, 0));
        let gun = db.research_named("RES_ED_WCH2").unwrap();
        assert_eq!((gun.id, gun.race, gun.kind), (0, 2, 1));
        assert_eq!((gun.campaign_cost, gun.campaign_ticks), (10_000, 6000));
        assert_eq!((gun.skirmish_cost, gun.skirmish_ticks), (3000, 4800));
        assert_eq!(db.prerequisites("edwch2"), Some([0].as_slice()));
        assert_eq!(db.prerequisites("EDWSHR1"), Some([18, 55].as_slice()));
        assert_eq!(db.prerequisites("LCUMO1"), Some([].as_slice()));
        Ok(())
    }
}
