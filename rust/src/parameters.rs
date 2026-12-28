//! Object index for mission placements. Follow the two collections in
//! tools/par.py. Skip data groups and fields the current simulation cannot use.
//! All names use the same byte-preserving conversion as the mission reader.
use crate::session::{invalid, take};
use crate::world::{Combat, Weapon};
use std::{collections::BTreeMap, io};

const BUILDING: u32 = 0x0001_0101;
const VEHICLE: u32 = 0x00c0_0101;
const WEAPON: u32 = 0x102;
const AMMUNITION: u32 = 0x10401;

pub struct Parameters {
    // Data entries reserve their names in the same index (src/paramfile.cpp).
    entries: BTreeMap<String, Option<Object>>,
}

struct Object {
    kind: u32,
    // src/unitvalues.h, fields 31 (building purpose) and 38 (vehicle movement).
    purpose: Option<u32>,
    moves: Option<u32>,
    stats: Stats,
}

enum Stats {
    Hull {
        max_hp: u16,
        armor: u8,
    },
    Mount {
        ammo: String,
        kind: u32,
        distance: u32,
        damage: u32,
        loading: u32,
        count: u32,
    },
    Shot {
        distance: u32,
        damage: u32,
        burst: u32,
        bypass: bool,
    },
    Other,
}

struct Reader<'a>(&'a [u8]);
impl<'a> Reader<'a> {
    fn consume(&mut self, n: usize) -> io::Result<&'a [u8]> {
        let (bytes, rest) = self
            .0
            .split_at_checked(n)
            .ok_or_else(|| invalid("short parameter field"))?;
        self.0 = rest;
        Ok(bytes)
    }

    fn word(&mut self) -> io::Result<u32> {
        Ok(u32::from_le_bytes(take(&mut self.0)?))
    }

    fn string(&mut self) -> io::Result<&'a [u8]> {
        let n = self.word()? as usize;
        self.consume(n)
    }

    fn words(&mut self) -> io::Result<()> {
        let count = self.word()? as usize;
        self.consume(
            count
                .checked_mul(4)
                .ok_or_else(|| invalid("parameter word count overflow"))?,
        )?;
        Ok(())
    }

    fn object(&mut self, data_group: bool) -> io::Result<Option<Object>> {
        self.words()?;
        let kinds = self.string()?;
        let mut values = [None; 39];
        let mut ammunition = None;
        for (index, &tag) in kinds.iter().enumerate() {
            if tag != 0 {
                let name = self.string()?;
                if index == 24 {
                    ammunition = Some(name);
                }
            } else {
                let value = self.word()?;
                if let Some(slot) = values.get_mut(index) {
                    *slot = Some(value);
                }
            }
        }
        if data_group {
            return Ok(None);
        }
        if kinds.len() < 14 {
            return Err(invalid("short parameter object"));
        }
        let word =
            |i: usize| values[i].ok_or_else(|| invalid(format!("missing numeric parameter {i}")));
        let kind = word(0)?;
        let purpose = values[31];
        let moves = values[38];
        // tools/par.py KIND_SIZES. Derived classes inherit the whole prefix,
        // including the fields beyond those used in a skirmish.
        if kind & BUILDING == BUILDING {
            if kinds.len() < 82 {
                return Err(invalid("short building entry"));
            }
            if purpose.is_none() {
                return Err(invalid("building has no purpose"));
            }
        }
        if kind & VEHICLE == VEHICLE {
            if kinds.len() < 49 {
                return Err(invalid("short vehicle entry"));
            }
            if moves.is_none() {
                return Err(invalid("vehicle has no movement class"));
            }
        }
        // UnitValue, WeaponValues and AmmunitionValues in src/unitvalues.h,
        // src/weapon.h and src/shot.h. Resolve names after all groups load.
        let stats = if kind & VEHICLE == VEHICLE || kind & BUILDING == BUILDING {
            let max_hp = u16::try_from(word(14)?).map_err(|_| invalid("hit points overflow"))?;
            let armor = word(16)?;
            if max_hp == 0 || armor > 100 {
                return Err(invalid("invalid hit points or armor"));
            }
            Stats::Hull {
                max_hp,
                armor: armor as u8,
            }
        } else if kind == WEAPON {
            if kinds.len() < 37 {
                return Err(invalid("short weapon"));
            }
            let name = ammunition.ok_or_else(|| invalid("missing ammunition name"))?;
            if name.len() > 255 || name.contains(&0) {
                return Err(invalid("invalid ammunition name"));
            }
            let firing = word(26)?;
            if word(27)? & 1 == 0 || !matches!(firing, 1 | 3..=8 | 10..=14 | 17) || name.is_empty()
            {
                Stats::Other
            } else {
                // weapon_values_with_best counts rounds in a burst this way.
                let count = match word(30)? {
                    1 => word(23)?,
                    2 => word(23)? / 2,
                    _ => 1,
                };
                Stats::Mount {
                    ammo: name.iter().copied().map(char::from).collect(),
                    kind: firing,
                    distance: word(28)?,
                    damage: word(29)?,
                    loading: word(31)?,
                    count,
                }
            }
        } else if kind == AMMUNITION {
            if kinds.len() < 36 {
                return Err(invalid("short ammunition"));
            }
            Stats::Shot {
                distance: word(29)?,
                damage: word(33)?,
                burst: word(28)?,
                bypass: word(32)? & 1 != 0,
            }
        } else {
            Stats::Other
        };
        Ok(Some(Object {
            kind,
            purpose,
            moves,
            stats,
        }))
    }
}

impl Parameters {
    pub fn parse(bytes: &[u8]) -> io::Result<Self> {
        let mut r = Reader(bytes);
        if r.consume(4)? != b"PAR\0" {
            return Err(invalid("invalid parameter header"));
        }
        r.word()?;
        let groups = r.word()?;
        r.word()?;
        let mut entries = BTreeMap::new();
        for _ in 0..groups {
            r.word()?;
            let data_group = matches!(r.word()?, 7..=10);
            for _ in 0..r.word()? {
                let name = r.string()?;
                if (!data_group && (name.is_empty() || name.len() > 255)) || name.contains(&0) {
                    return Err(invalid("invalid parameter name"));
                }
                // ParameterNameTable ignores case. Fold only ASCII so lookup
                // is independent of the host's locale and preserves other bytes.
                let key = name
                    .iter()
                    .map(|b| char::from(b.to_ascii_lowercase()))
                    .collect();
                if entries.insert(key, r.object(data_group)?).is_some() {
                    return Err(invalid("duplicate parameter entry"));
                }
            }
        }
        // Validate item framing as well. A truncated second collection must
        // not look like a complete, compatible rules database.
        let items = r.word()?;
        r.word()?;
        for _ in 0..items {
            r.consume(24)?;
            r.string()?;
            r.string()?;
            r.word()?;
            r.string()?;
            r.word()?;
            r.words()?;
        }
        if !matches!(r.0, [] | [0]) {
            return Err(invalid("trailing data in parameters"));
        }
        Ok(Self { entries })
    }

    fn object(&self, name: &str) -> Option<&Object> {
        self.entries.get(&name.to_ascii_lowercase())?.as_ref()
    }

    pub(crate) fn combat(&self, name: &str, parts: &[String]) -> io::Result<Combat> {
        let object = self
            .object(name)
            .ok_or_else(|| invalid("unknown placement"))?;
        let Stats::Hull { max_hp, armor } = object.stats else {
            return Err(invalid("placement has no hull"));
        };
        // A vehicle currently fires one ground weapon. Search its slots in
        // mission order, including equipment on a mount (src/objectfiles.cpp).
        let mut profile = Combat {
            max_hp,
            armor,
            weapon: None,
        };
        if object.kind & VEHICLE == VEHICLE {
            for part in parts.iter().flat_map(|slot| slot.split('@')) {
                if let Some(mount) = self.object(part)
                    && let Some(weapon) = self.weapon(&mount.stats)?
                {
                    profile.weapon = Some(weapon);
                    break;
                }
            }
        }
        Ok(profile)
    }

    fn weapon(&self, stats: &Stats) -> io::Result<Option<Weapon>> {
        let Stats::Mount {
            ammo,
            kind,
            distance,
            damage,
            loading,
            count,
        } = stats
        else {
            return Ok(None);
        };
        let Some(Stats::Shot {
            distance: extra,
            damage: hit,
            burst,
            bypass,
        }) = self.object(ammo).map(|o| &o.stats)
        else {
            return Err(invalid("ground weapon references invalid ammunition"));
        };
        // Rank zero. Collapse a burst into one hit. Weapon::weapon_range
        // scales kinds 8 and 17 by 3/4, with half a tile of tolerance.
        let mut range = u64::from(*distance) + u64::from(*extra);
        if matches!(kind, 8 | 17) {
            range = (range * 3 + 2) / 4;
        }
        let volley = damage
            .checked_add(*hit)
            .and_then(|n| n.checked_mul(*count))
            .ok_or_else(|| invalid("weapon damage overflow"))?;
        let delay = u64::from(*loading) + u64::from(*burst);
        if !(1..=255).contains(&range)
            || !(1..=255).contains(&delay)
            || !(1..=65535).contains(&volley)
        {
            return Err(invalid("invalid weapon range, delay or damage"));
        }
        Ok(Some(Weapon {
            range: range as u16,
            delay: delay as u8,
            damage: volley as u16,
            bypass: *bypass,
        }))
    }

    pub fn kind(&self, name: &str) -> Option<u32> {
        self.object(name).map(|o| o.kind)
    }

    pub fn is_factory(&self, name: &str) -> bool {
        // BUILDING_FACTORY and BUILDING_FACTORY_LC (src/buildingkind.h).
        self.object(name)
            .is_some_and(|o| o.kind & BUILDING == BUILDING && matches!(o.purpose, Some(6 | 0x21)))
    }

    pub fn drives_on_land(&self, name: &str) -> bool {
        self.object(name).is_some_and(|o| {
            o.kind & VEHICLE == VEHICLE && o.moves.is_some_and(|bits| (bits >> 3) & 7 <= 1)
        })
    }
}

#[cfg(test)]
pub(crate) mod tests {
    use super::*;

    pub(crate) fn fixture() -> Vec<u8> {
        table(&[
            (b"a", BUILDING, 82, 6, 0),
            (b"b", VEHICLE, 49, 0, 8),
            (b"c", VEHICLE, 49, 0, 24),
        ])
    }

    fn group(count: u32) -> Vec<u8> {
        let mut bytes = b"PAR\0".to_vec();
        for n in [0u32, 1, u32::MAX, 0, 1, count] {
            bytes.extend(n.to_le_bytes());
        }
        bytes
    }

    fn entry(bytes: &mut Vec<u8>, name: &[u8], fields: &[u32], ammo: Option<&[u8]>) {
        bytes.extend((name.len() as u32).to_le_bytes());
        bytes.extend(name);
        bytes.extend(0u32.to_le_bytes());
        bytes.extend((fields.len() as u32).to_le_bytes());
        let mut tags = vec![0; fields.len()];
        if ammo.is_some() {
            tags[24] = 1;
        }
        bytes.extend(tags);
        for (i, word) in fields.iter().enumerate() {
            if i == 24
                && let Some(s) = ammo
            {
                bytes.extend((s.len() as u32).to_le_bytes());
                bytes.extend(s);
            } else {
                bytes.extend(word.to_le_bytes());
            }
        }
    }

    fn table(entries: &[(&[u8], u32, usize, u32, u32)]) -> Vec<u8> {
        let mut bytes = group(entries.len() as u32);
        for &(name, kind, width, purpose, moves) in entries {
            let mut fields = vec![0u32; width];
            fields[0] = kind;
            fields[14] = if kind == BUILDING { 200 } else { 100 };
            fields[31] = purpose;
            fields[38] = moves;
            entry(&mut bytes, name, &fields, None);
        }
        bytes.extend(1u32.to_le_bytes());
        bytes.extend(u32::MAX.to_le_bytes());
        bytes.extend([0; 48]); // fixed item with empty strings and word list
        bytes
    }

    pub(crate) fn armed_fixture(bypass: bool, hit: u32, ammo: &[u8]) -> Vec<u8> {
        let mut bytes = group(4);
        let mut hull = [0; 49];
        hull[0] = VEHICLE;
        hull[14] = 32000;
        hull[16] = 25;
        entry(&mut bytes, b"hull", &hull, None);
        let mut base = [0; 82];
        base[0] = BUILDING;
        base[14] = 900;
        base[16] = 50;
        base[31] = 6;
        entry(&mut bytes, b"base", &base, None);
        let mut gun = [0; 37];
        gun[0] = WEAPON;
        gun[23] = 4;
        gun[25..32].copy_from_slice(&[u32::MAX, 8, 1, 6, 7, 2, 8]);
        entry(&mut bytes, b"gun", &gun, Some(ammo));
        let mut round = [0; 36];
        round[0] = AMMUNITION;
        round[28] = 3;
        round[29] = 2;
        round[32] = 2 | u32::from(bypass);
        round[33] = hit;
        entry(&mut bytes, b"round", &round, None);
        bytes.extend([0; 8]);
        bytes
    }

    #[test]
    fn reject_impossible_hulls_and_bad_ammunition() {
        for (i, value) in [(14, 0), (14, 65536), (16, 101)] {
            let mut hull = [0; 49];
            hull[0] = VEHICLE;
            hull[14] = 100;
            hull[i] = value;
            let mut bytes = group(1);
            entry(&mut bytes, b"hull", &hull, None);
            bytes.extend([0; 8]);
            assert!(Parameters::parse(&bytes).is_err());
        }
        for (hit, ammo) in [
            (u32::MAX, "round"),
            (40000, "round"),
            (10, "base"),
            (10, "absent"),
        ] {
            let p = Parameters::parse(&armed_fixture(false, hit, ammo.as_bytes())).unwrap();
            assert!(p.combat("hull", &["gun".into()]).is_err());
        }
    }

    #[test]
    fn entry_names_fold_ascii_only_and_reject_collisions() {
        let data = table(&[
            (b"FaCtOrY", BUILDING, 82, 0x21, 0),
            (b"Car\xc4", VEHICLE, 49, 0, 0),
        ]);
        let p = Parameters::parse(&data).unwrap();
        assert_eq!(p.kind("factory"), Some(BUILDING));
        assert!(p.is_factory("FACTORY"));
        assert!(p.drives_on_land("cARÄ"));
        assert_eq!(p.kind("carä"), None);
        let duplicate = table(&[(b"a", BUILDING, 82, 6, 0), (b"A", VEHICLE, 49, 0, 0)]);
        assert!(Parameters::parse(&duplicate).is_err());
    }

    #[test]
    fn data_groups_reserve_names_without_creating_objects() {
        let mut bytes = fixture();
        bytes[8..12].copy_from_slice(&2u32.to_le_bytes());
        // Insert a type 7 shield data group before the object group.
        let mut group = Vec::new();
        for n in [0u32, 7, 1, 1] {
            group.extend(n.to_le_bytes());
        }
        group.push(b'Z');
        group.extend(0u32.to_le_bytes());
        group.extend(5u32.to_le_bytes());
        group.extend([0; 25]); // five type tags and five words
        bytes.splice(16..16, group);
        let p = Parameters::parse(&bytes).unwrap();
        assert_eq!(p.kind("z"), None);
        assert!(p.is_factory("A"));
        bytes[32] = b'A';
        assert!(Parameters::parse(&bytes).is_err());
    }

    #[test]
    fn reject_short_records_even_when_the_used_fields_fit() {
        for (kind, width) in [(BUILDING, 81), (VEHICLE, 48), (0x4c00101, 48)] {
            assert!(Parameters::parse(&table(&[(b"x", kind, width, 6, 0)])).is_err());
        }
        let derived = table(&[(b"h", 0x4c00101, 60, 0, 8)]);
        assert!(Parameters::parse(&derived).unwrap().drives_on_land("H"));
    }

    #[test]
    fn land_and_factory_masks() {
        let mut data = fixture();
        let p = Parameters::parse(&data).unwrap();
        assert!(p.is_factory("a"));
        assert!(!p.drives_on_land("a"));
        assert!(p.drives_on_land("b"));
        assert!(!p.drives_on_land("c"));
        assert_eq!(p.kind("missing"), None);
        for n in 0..data.len() {
            assert!(Parameters::parse(&data[..n]).is_err());
        }
        data.push(0);
        assert!(Parameters::parse(&data).is_ok());
        data.push(0);
        assert!(Parameters::parse(&data).is_err());
    }

    #[test]
    fn invalid_counts_and_kinds() {
        let mut data = fixture();
        data[28..32].fill(255);
        assert!(Parameters::parse(&data).is_err());
        let mut data = fixture();
        data[41] = 1;
        assert!(Parameters::parse(&data).is_err());
    }
}
