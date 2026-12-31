//! Level setup from .mis v6/v7 (src/misheader.cpp, src/misbody.cpp, tools/mis.py).

use crate::land::Land;
use crate::session::{invalid, take};
use std::collections::BTreeMap;
use std::io::{Error, ErrorKind, Result};

const MIS6: u32 = u32::from_le_bytes(*b"MD\0\x06");
const MIS7: u32 = u32::from_le_bytes(*b"MD\0\x07");

/// A v6 level name (without directory and extension) or a v7 WD index ID.
#[derive(Clone, Debug, PartialEq, Eq)]
pub enum LandRef {
    Name(String),
    Id([u8; 16]),
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Start {
    pub slot: u8,
    pub race: u8,
    pub x: u16,
    pub y: u16,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq, PartialOrd, Ord)]
pub enum Layer {
    Surface,
    Tunnel,
}

/// Coordinates relative to the level's origin.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Location {
    pub x: u16,
    pub y: u16,
    pub layer: Layer,
}

/// One surface tile from a named bridge record (src/objectfiles.cpp).
/// Coordinates are relative to this level, as for ordinary placements.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Bridge {
    pub entry: String,
    pub x: u16,
    pub y: u16,
    pub facing: u8,
    pub height: u16,
    /// The editor stores the intermediate span marker as signed -1.
    pub kind: u8,
}

impl Bridge {
    fn parse(line: &[u8], width: u16, height: u16) -> Option<Self> {
        let rest = line.strip_prefix(b"bridge")?;
        if !rest.first()?.is_ascii_whitespace() {
            return None;
        }
        let rest = rest.trim_ascii_start();
        let (name, fields) = rest.split_at(rest.iter().position(u8::is_ascii_whitespace)?);
        if name.len() > 255 || name.iter().any(u8::is_ascii_control) || name.contains(&b',') {
            return None;
        }
        let mut fields = fields.split(|&b| b == b',');
        let mut read = || {
            std::str::from_utf8(fields.next()?.trim_ascii())
                .ok()?
                .parse::<i32>()
                .ok()
        };
        let x = u16::try_from(read()?).ok()?;
        let y = u16::try_from(read()?).ok()?;
        let facing = u8::try_from(read()?).ok()?;
        let z = u16::try_from(read()?).ok()?;
        let kind = match read()? {
            -1 => u8::MAX,
            k @ 0..=3 => k as u8,
            _ => return None,
        };
        // The high three bits of the elevation encode the layer.
        if fields.next().is_some()
            || x >= width
            || y >= height
            || z > 0x1fff
            || !facing.is_multiple_of(64)
        {
            return None;
        }
        Some(Self {
            entry: name.iter().copied().map(char::from).collect(),
            x,
            y,
            facing,
            height: z,
            kind,
        })
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum PlacementKind {
    Vehicle,
    Building,
}

impl PlacementKind {
    /// Value zero of a parameters entry includes the bits of each base
    /// class (MAKES_A in src/objectkind.h). Ignore unrelated or conflicting kinds.
    pub fn from_parameter_kind(kind: u32) -> Option<Self> {
        const VEHICLE: u32 = 0x00c0_0101;
        const BUILDING: u32 = 0x0001_0101;
        match (kind & VEHICLE == VEHICLE, kind & BUILDING == BUILDING) {
            (true, false) => Some(Self::Vehicle),
            (false, true) => Some(Self::Building),
            _ => None,
        }
    }
}

/// A text placement before resolving its parameters entry. The same
/// format also describes scenery, so a player number alone implies no owner.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Placement {
    pub at: Location,
    pub facing: u8,
    pub player: u8,
    pub entry: String,
    /// Up to four attachment names in slot order, including any @ suffix.
    pub parts: Vec<String>,
    /// Hit points and electronics as percentages.
    pub hp: u8,
    pub electronics: u8,
    /// Generator level in its parameter group, or -1 for no shield.
    pub shield: i8,
    /// Linked tiles. The building kind determines how to resolve these.
    pub links: [Option<(u16, u16)>; 2],
}

impl Placement {
    // src/objectfiles.cpp::read_object_line. Both layouts end with one
    // number and an entry name, optionally followed by '#' and equipment.
    fn parse(line: &[u8], width: u16, height: u16) -> Option<Self> {
        let mut halves = line.rsplitn(2, |&b| b == b',');
        let mut words = halves
            .next()?
            .split(u8::is_ascii_whitespace)
            .filter(|s| !s.is_empty());
        let prefix = halves.next()?.split(|&b| b == b',');
        let mut values = [-1_i32; 13];
        let mut count = 0;
        for field in prefix.chain(std::iter::once(words.next()?)) {
            *values.get_mut(count)? = std::str::from_utf8(field.trim_ascii()).ok()?.parse().ok()?;
            count += 1;
        }
        if !matches!(count, 9 | 13) {
            return None;
        }
        let [
            x,
            y,
            layer,
            angle,
            player,
            hp,
            _,
            electronics,
            shield,
            x1,
            y1,
            x2,
            y2,
        ] = values;
        if layer < 0 || !(0..16).contains(&player) {
            return None;
        }
        let tile = |x: i32, y: i32| {
            let (x, y) = (u16::try_from(x).ok()?, u16::try_from(y).ok()?);
            ((1..width.min(255)).contains(&x) && (1..height.min(255)).contains(&y))
                .then_some((x, y))
        };
        let (x, y) = tile(x, y)?;
        let mut links = [None; 2];
        for (link, (lx, ly)) in links.iter_mut().zip([(x1, y1), (x2, y2)]) {
            if lx != -1 {
                *link = Some(tile(lx, ly)?);
            }
        }
        let name = |word: &[u8]| {
            (word.len() <= 255 && !word.contains(&0) && word != b"#")
                .then(|| word.iter().copied().map(char::from).collect::<String>())
        };
        let entry = name(words.next()?)?;
        let mut parts = Vec::new();
        if let Some(separator) = words.next() {
            if separator != b"#" {
                return None;
            }
            for word in words {
                if parts.len() == 4 {
                    return None;
                }
                parts.push(name(word)?);
            }
        }
        Some(Self {
            at: Location {
                x,
                y,
                layer: if layer == 0 {
                    Layer::Surface
                } else {
                    Layer::Tunnel
                },
            },
            facing: angle.try_into().ok()?,
            player: player as u8,
            entry,
            parts,
            hp: hp.clamp(0, 100) as u8,
            electronics: electronics.clamp(0, 100) as u8,
            shield: shield.clamp(-1, 2) as i8,
            links,
        })
    }
}

// The editor writes two water modes. Only mode 1 enables ship production
// (src/editordialogs.cpp, src/constructioncontrols.cpp).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Liquid {
    Water,
    NavigableWater,
    Lava,
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Mission {
    hidden: bool,
    land: LandRef,
    width: u16,
    height: u16,
    resources: u32,
    liquid: Liquid,
    starts: Vec<Start>,
    points: BTreeMap<u32, Location>,
    placements: Vec<Placement>,
    bridges: Vec<Bridge>,
    skipped_objects: usize,
}

fn string<'a>(bytes: &mut &'a [u8]) -> Result<&'a [u8]> {
    let n = u32::from_le_bytes(take(bytes)?) as usize;
    let (value, rest) = bytes
        .split_at_checked(n)
        .ok_or_else(|| invalid("truncated mission string"))?;
    *bytes = rest;
    Ok(value)
}

impl Mission {
    /// Archive members prefixed with ! carry scripted deployments.
    pub fn is_hidden(&self) -> bool {
        self.hidden
    }

    pub(crate) fn from_member(bytes: &[u8], value: u32, path: &str) -> Result<Self> {
        let mut mission = Self::parse(bytes, Some(value))?;
        mission.hidden = path.rsplit('\\').next().is_some_and(|s| s.starts_with('!'));
        Ok(mission)
    }

    /// Read setup data without instantiating objects. Reject terrain changes
    /// until they can be applied.
    pub fn parse(mut bytes: &[u8], value: Option<u32>) -> Result<Self> {
        let by_id = match value {
            Some(MIS7) => true,
            Some(v) if v >> 16 != 0 => return Err(invalid("unsupported mission version")),
            None if !bytes.starts_with(&MIS6.to_le_bytes()) => true,
            _ => {
                if u32::from_le_bytes(take(&mut bytes)?) != MIS6 {
                    return Err(invalid("incorrect mission marker"));
                }
                false
            }
        };
        let _name = string(&mut bytes)?;
        let land = if by_id {
            LandRef::Id(take(&mut bytes)?)
        } else {
            let name = string(&mut bytes)?;
            if name.is_empty() || name.len() > 255 || name.contains(&0) {
                return Err(invalid("invalid level name"));
            }
            LandRef::Name(name.iter().copied().map(char::from).collect())
        };
        let liquid = match take(&mut bytes)? {
            [0] => Liquid::Water,
            [1] => Liquid::NavigableWater,
            [2] => Liquid::Lava,
            _ => return Err(invalid("invalid mission liquid type")),
        };
        let resources = u32::from_le_bytes(take(&mut bytes)?);
        let width = u16::from_le_bytes(take(&mut bytes)?);
        let height = u16::from_le_bytes(take(&mut bytes)?);
        let _flags = u32::from_le_bytes(take(&mut bytes)?);
        if [width, height]
            .iter()
            .any(|&n| !(16..=256).contains(&n) || n & 15 != 0)
        {
            return Err(invalid("invalid mission dimensions"));
        }
        let mut starts = Vec::new();
        for slot in 0..16 {
            let flags = u32::from_le_bytes(take(&mut bytes)?);
            let [x, y] = take(&mut bytes)?;
            // Coordinates are unsigned bytes. On a 256-wide grid 0xff is
            // a column, and inactive slots can retain arbitrary coordinates.
            if flags & 1 == 0 {
                continue;
            }
            let (x, y) = (u16::from(x), u16::from(y));
            if x >= width || y >= height {
                return Err(invalid("player start outside mission grid"));
            }
            starts.push(Start {
                slot,
                race: ((flags >> 2) & 3) as u8,
                x,
                y,
            });
        }
        if u16::from_le_bytes(take(&mut bytes)?) != 0 {
            return Err(Error::new(
                ErrorKind::Unsupported,
                "mission changes the terrain grids",
            ));
        }
        let mut points = BTreeMap::new();
        for _ in 0..u16::from_le_bytes(take(&mut bytes)?) {
            let number = u32::from_le_bytes(take(&mut bytes)?);
            let [x, y, flags, _] = take(&mut bytes)?;
            let (x, y) = (u16::from(x), u16::from(y));
            // ReadMisBody skips out-of-level points. The last valid
            // definition of each point number wins.
            if x < width && y < height {
                let layer = if flags & 1 == 0 {
                    Layer::Surface
                } else {
                    Layer::Tunnel
                };
                points.insert(number, Location { x, y, layer });
            }
        }
        let mut placements = Vec::new();
        let mut bridges = BTreeMap::new();
        let mut skipped_objects = 0;
        loop {
            let line = string(&mut bytes)?;
            if line.is_empty() {
                break;
            }
            if let Some(part) = Bridge::parse(line, width, height) {
                // Some maps use two scenery entries for the same span.
                // Keep one tile and reject incompatible geometry.
                match bridges.entry((part.y, part.x)) {
                    std::collections::btree_map::Entry::Vacant(slot) => {
                        slot.insert(part);
                    }
                    std::collections::btree_map::Entry::Occupied(slot) => {
                        let tile = slot.get();
                        if (tile.height, tile.facing, tile.kind)
                            != (part.height, part.facing, part.kind)
                        {
                            return Err(invalid("conflicting bridge records"));
                        }
                    }
                }
            } else if let Some(object) = Placement::parse(line, width, height) {
                placements.push(object);
            } else {
                skipped_objects += 1;
            }
        }
        if !bytes.is_empty() {
            return Err(invalid("extra bytes after mission objects"));
        }
        Ok(Self {
            land,
            width,
            height,
            resources,
            liquid,
            starts,
            points,
            placements,
            bridges: bridges.into_values().collect(),
            skipped_objects,
            hidden: false,
        })
    }

    pub fn land_ref(&self) -> &LandRef {
        &self.land
    }

    pub fn width(&self) -> u16 {
        self.width
    }

    pub fn height(&self) -> u16 {
        self.height
    }

    pub fn resources(&self) -> u32 {
        self.resources
    }

    pub fn is_lava(&self) -> bool {
        self.liquid == Liquid::Lava
    }

    /// Active starts in ascending slot order. Slots can be sparse.
    pub fn starts(&self) -> &[Start] {
        &self.starts
    }

    pub fn point(&self, number: u32) -> Option<Location> {
        self.points.get(&number).copied()
    }

    /// Script point definitions in ascending number order.
    pub fn points(&self) -> impl Iterator<Item = (u32, Location)> {
        self.points.iter().map(|(&number, &at)| (number, at))
    }

    pub fn placements(&self) -> &[Placement] {
        &self.placements
    }

    /// Unique bridge tiles in row-major order. Scenery keys are unresolved.
    pub fn bridges(&self) -> &[Bridge] {
        &self.bridges
    }

    /// Malformed or unsupported object lines.
    pub fn skipped_objects(&self) -> usize {
        self.skipped_objects
    }

    /// Resolve placement names against a parameters index. Only vehicles
    /// and buildings with known kinds are yielded, in original file order.
    pub fn units_by_kind(
        &self,
        lookup: impl Fn(&str) -> Option<u32>,
    ) -> impl Iterator<Item = (PlacementKind, &Placement)> {
        self.placements
            .iter()
            .filter_map(move |p| Some((PlacementKind::from_parameter_kind(lookup(&p.entry)?)?, p)))
    }

    /// Confirm the matched level has the dimensions and resource sum that
    /// its mission declares, before players are assigned to starting points.
    pub fn validate_land(&self, land: &Land) -> Result<()> {
        if self.width != land.width() || self.height != land.height() {
            return Err(invalid("mission and terrain dimensions differ"));
        }
        let resources: u32 = land.points().iter().map(|p| u32::from(p.resources)).sum();
        if self.resources != resources {
            return Err(invalid("mission and terrain resource totals differ"));
        }
        Ok(())
    }
}

#[cfg(test)]
pub(crate) mod tests {
    use super::*;

    pub(crate) fn fixture(by_id: bool) -> Vec<u8> {
        fixture_with_body(by_id, &[(0, 0)], &[b"abc"])
    }

    pub(crate) fn fixture_with_body(
        by_id: bool,
        points: &[(u32, u32)],
        objects: &[&[u8]],
    ) -> Vec<u8> {
        let mut bytes = Vec::new();
        if !by_id {
            bytes.extend(b"MD\0\x06");
        }
        bytes.extend(0_u32.to_le_bytes());
        if by_id {
            bytes.extend([7; 16]);
        } else {
            bytes.extend(b"\x01\0\0\0a");
        }
        bytes.push(2);
        bytes.extend(0_u32.to_le_bytes());
        bytes.extend(32_u16.to_le_bytes());
        bytes.extend(64_u16.to_le_bytes());
        bytes.extend(1_u32.to_le_bytes());
        for slot in 0..16 {
            let (flags, x, y): (u32, u8, u8) = match slot {
                2 => (0b1001, 3, 5),
                4 => (0b1110, 3, 5), // race and objects alone don't set a start
                15 => (0b1111, 10, 61),
                _ => (0, 0xff, 0xff),
            };
            bytes.extend(flags.to_le_bytes());
            bytes.extend([x, y]);
        }
        bytes.extend(0_u16.to_le_bytes());
        bytes.extend((points.len() as u16).to_le_bytes());
        for (number, value) in points {
            bytes.extend(number.to_le_bytes());
            bytes.extend(value.to_le_bytes());
        }
        for line in objects {
            bytes.extend((line.len() as u32).to_le_bytes());
            bytes.extend(*line);
        }
        bytes.extend(0_u32.to_le_bytes());
        bytes
    }

    #[test]
    fn last_in_bounds_point_wins_and_layer_uses_one_bit() {
        let data = fixture_with_body(
            true,
            &[
                (91, 0),
                (4, 0xfffe_3f1f),
                (91, 0x0001_0908),
                (91, 0x20),   // column 32
                (42, 0x4000), // row 64
            ],
            &[],
        );
        let m = Mission::parse(&data, Some(MIS7)).unwrap();
        assert_eq!(
            m.point(91),
            Some(Location {
                x: 8,
                y: 9,
                layer: Layer::Tunnel
            })
        );
        assert_eq!(
            m.point(4),
            Some(Location {
                x: 31,
                y: 63,
                layer: Layer::Surface
            })
        );
        assert_eq!(m.point(42), None);
        assert_eq!(m.points().map(|(n, _)| n).collect::<Vec<_>>(), [4, 91]);
    }

    #[test]
    fn classify_placements_from_parameters_in_file_order() {
        let data = fixture_with_body(
            false,
            &[],
            &[
                b"10, 7, 0, 64, 2, 103, 0, -1, -1 rover # arm@tool radio",
                b"11, 9, 0, 0, 0, 100, 0, 100, -1 stone",
                b"13,7,1,192,15,72,0,81,-1,14,7,10,8 gate",
                b"13, 7, 0, 0, 15, 100, 0, 0, -1 \xfcnknown",
            ],
        );
        let m = Mission::parse(&data, Some(0)).unwrap();
        assert_eq!(m.placements().len(), 4);
        assert_eq!(m.placements()[3].entry, "ünknown");
        assert_eq!(m.skipped_objects(), 0);
        let units = m
            .units_by_kind(|name| match name {
                "rover" => Some(0x02c0_0101), // BuilderVehicle
                "stone" => Some(0x201),
                "gate" => Some(0x0001_0101),
                _ => None,
            })
            .collect::<Vec<_>>();
        assert_eq!(units.len(), 2);
        let (kind, rover) = units[0];
        assert_eq!(kind, PlacementKind::Vehicle);
        assert_eq!(rover.parts, ["arm@tool", "radio"]);
        assert_eq!((rover.hp, rover.electronics), (100, 0));
        assert_eq!(rover.links, [None, None]);
        let (kind, gate) = units[1];
        assert_eq!(kind, PlacementKind::Building);
        assert_eq!(
            gate.at,
            Location {
                x: 13,
                y: 7,
                layer: Layer::Tunnel
            }
        );
        assert_eq!((gate.facing, gate.player), (192, 15));
        assert_eq!(gate.links, [Some((14, 7)), Some((10, 8))]);
        assert_eq!(PlacementKind::from_parameter_kind(u32::MAX), None);
    }

    #[test]
    fn bad_object_lines_cannot_shift_the_next_record() {
        let data = fixture_with_body(
            true,
            &[],
            &[
                b"bridge span 3,4,0,0,0",
                b"3,4,0,0,16,100,0,0,-1 invalid-player",
                b"3,4,-1,0,1,100,0,0,-1 negative-layer",
                b"3,4,0,0,1,100,0,0,-1,32,0,-1,-1 invalid-link",
                b"3,4,0,0,1,100,0,0,-1,1,2 missing-link",
                b"3,4,0,0,1,100,0,0,-1 too-many # a b c d e",
                b"2147483648,4,0,0,1,100,0,0,-1 overflow",
                b"3,4,0,0,1,100,0,0,-1",
                b"3,4,2,0,1,100,0,0,-1 valid",
            ],
        );
        let m = Mission::parse(&data, Some(MIS7)).unwrap();
        assert_eq!(m.skipped_objects(), 7);
        assert_eq!(m.bridges().len(), 1);
        assert_eq!(m.placements().len(), 1);
        assert_eq!(m.placements()[0].at.layer, Layer::Tunnel);
        assert_eq!(m.placements()[0].entry, "valid");
    }

    #[test]
    fn bridge_tiles_are_unique_and_reject_conflicting_geometry() {
        let tile = b"bridge span 3, 4, 64, 8191, -1";
        for modern in [false, true] {
            let bytes = fixture_with_body(
                modern,
                &[],
                &[
                    tile,
                    b"bridge second 3,4,64,8191,-1",
                    b"bridge ramp\xe9 31,3,192,0,3",
                ],
            );
            let m = Mission::parse(&bytes, None).unwrap();
            assert_eq!(m.skipped_objects(), 0);
            assert!(m.placements().is_empty());
            assert_eq!(
                m.bridges(),
                &[
                    Bridge {
                        entry: "rampé".into(),
                        x: 31,
                        y: 3,
                        facing: 192,
                        height: 0,
                        kind: 3
                    },
                    Bridge {
                        entry: "span".into(),
                        x: 3,
                        y: 4,
                        facing: 64,
                        height: 8191,
                        kind: 255
                    },
                ]
            );
            for conflict in [
                b"bridge other 3,4,64,8189,-1".as_slice(),
                b"bridge other 3,4,0,8191,-1",
                b"bridge other 3,4,64,8191,3",
            ] {
                let bytes = fixture_with_body(modern, &[], &[tile, conflict]);
                assert!(Mission::parse(&bytes, None).is_err());
            }
        }
    }

    #[test]
    fn malformed_bridges_cannot_open_water_tiles() {
        let bytes = fixture_with_body(
            true,
            &[],
            &[
                b"bridge span 32,1,0,0,1",
                b"bridge span 1,64,0,0,1",
                b"bridge span -1,1,0,0,1",
                b"bridge span 1,1,256,0,1",
                b"bridge span 1,1,0,8192,1",
                b"bridge span 1,1,0,-1,1",
                b"bridge span 1,1,0,0,4",
                b"bridge span 1,1,0,0,1,2",
                b"bridge span 1,1,0,0",
                b"bridge s\0pan 1,1,0,0,-1",
                b"bridge span 4294967297,1,0,0,-1",
            ],
        );
        let mission = Mission::parse(&bytes, None).unwrap();
        assert!(mission.bridges().is_empty());
        assert_eq!(mission.skipped_objects(), 11);
    }

    #[test]
    fn sparse_slots_keep_their_numbers_and_races() {
        let v6 = Mission::parse(&fixture(false), None).unwrap();
        let v7 = Mission::parse(&fixture(true), None).unwrap();
        assert_eq!(v6.land_ref(), &LandRef::Name("a".into()));
        assert_eq!(v7.land_ref(), &LandRef::Id([7; 16]));
        assert!(v7.is_lava());
        assert_eq!(v6.starts(), v7.starts());
        assert_eq!(
            v7.starts(),
            &[
                Start {
                    slot: 2,
                    race: 2,
                    x: 3,
                    y: 5
                },
                Start {
                    slot: 15,
                    race: 3,
                    x: 10,
                    y: 61
                },
            ]
        );
        assert!(v7.validate_land(&Land::flat(32, 64).unwrap()).is_ok());
        assert!(v7.validate_land(&Land::flat(64, 32).unwrap()).is_err());
        let mut different_total = v7;
        different_total.resources = 1;
        assert!(
            different_total
                .validate_land(&Land::flat(32, 64).unwrap())
                .is_err()
        );
    }

    #[test]
    fn water_modes_are_distinct_and_unknown_liquids_are_rejected() {
        let mut data = fixture(true);
        let liquid = 4 + 16;
        data[liquid] = 0;
        let water = Mission::parse(&data, Some(MIS7)).unwrap();
        data[liquid] = 1;
        let navigable = Mission::parse(&data, Some(MIS7)).unwrap();
        assert!(!water.is_lava() && !navigable.is_lava());
        assert_ne!(water, navigable);
        data[liquid] = 3;
        assert!(Mission::parse(&data, Some(MIS7)).is_err());
    }

    #[test]
    fn active_starts_validate_both_unsigned_coordinates() {
        let mut data = fixture(true);
        let dimensions = 4 + 16 + 1 + 4;
        let slots = dimensions + 8;
        let xy = slots + 2 * 6 + 4;
        for coords in [[255, 5], [3, 255], [255, 255]] {
            data[xy..xy + 2].copy_from_slice(&coords);
            assert!(Mission::parse(&data, Some(MIS7)).is_err());
        }
        data[dimensions..dimensions + 4].copy_from_slice(&[0, 1, 0, 1]);
        let mission = Mission::parse(&data, Some(MIS7)).unwrap();
        let first = mission.starts()[0];
        assert_eq!((first.slot, first.x, first.y), (2, 255, 255));
    }

    #[test]
    fn rejects_malformed_missions() {
        for (by_id, value) in [(true, MIS7), (false, 0)] {
            let mut data = fixture(by_id);
            for n in 0..data.len() {
                assert!(Mission::parse(&data[..n], Some(value)).is_err());
            }
            data.push(1);
            assert!(Mission::parse(&data, Some(value)).is_err());
        }
        let mut data = fixture(true);
        assert!(Mission::parse(&data, Some(MIS6)).is_err());
        let slots = 4 + 16 + 13;
        data[slots + 2 * 6 + 4] = 32;
        assert!(Mission::parse(&data, Some(MIS7)).is_err());
        let mut data = fixture(true);
        data[slots + 16 * 6] = 1;
        assert_eq!(
            Mission::parse(&data, Some(MIS7)).unwrap_err().kind(),
            ErrorKind::Unsupported
        );
    }
}
