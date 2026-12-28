//! Object index for mission placements. Follow the two collections in
//! tools/par.py. Skip data groups and fields the current simulation cannot use.
//! All names use the same byte-preserving conversion as the mission reader.
use crate::session::{invalid, take};
use std::{collections::BTreeMap, io};

const BUILDING: u32 = 0x0001_0101;
const VEHICLE: u32 = 0x00c0_0101;

pub struct Parameters {
    // Data entries reserve their names in the same index (src/paramfile.cpp).
    entries: BTreeMap<String, Option<Object>>,
}

struct Object {
    kind: u32,
    // src/unitvalues.h, fields 31 (building purpose) and 38 (vehicle movement).
    purpose: Option<u32>,
    moves: Option<u32>,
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
        let mut values = [None; 3];
        for (index, &tag) in kinds.iter().enumerate() {
            if tag != 0 {
                self.string()?;
            } else {
                let value = self.word()?;
                match index {
                    0 => values[0] = Some(value),
                    31 => values[1] = Some(value),
                    38 => values[2] = Some(value),
                    _ => {}
                }
            }
        }
        if data_group {
            return Ok(None);
        }
        if kinds.len() < 14 {
            return Err(invalid("short parameter object"));
        }
        let [Some(kind), purpose, moves] = values else {
            return Err(invalid("missing parameter kind"));
        };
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
        Ok(Some(Object {
            kind,
            purpose,
            moves,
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

    fn table(entries: &[(&[u8], u32, usize, u32, u32)]) -> Vec<u8> {
        let mut bytes = b"PAR\0".to_vec();
        for n in [0u32, 1, u32::MAX, 0, 1, entries.len() as u32] {
            bytes.extend(n.to_le_bytes());
        }
        for &(name, kind, width, purpose, moves) in entries {
            bytes.extend((name.len() as u32).to_le_bytes());
            bytes.extend(name);
            bytes.extend(0u32.to_le_bytes());
            bytes.extend((width as u32).to_le_bytes());
            bytes.extend(vec![0; width]);
            let mut fields = vec![0u32; width];
            fields[0] = kind;
            fields[31] = purpose;
            fields[38] = moves;
            for word in fields {
                bytes.extend(word.to_le_bytes());
            }
        }
        bytes.extend(1u32.to_le_bytes());
        bytes.extend(u32::MAX.to_le_bytes());
        bytes.extend([0; 48]); // fixed item with empty strings and word list
        bytes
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
