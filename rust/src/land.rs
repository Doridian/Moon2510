//! Simulation grids from a level's .lnd (src/levelfile.cpp and docs/FORMATS.md).
//! Coordinates are local to this level, including its impassable border.

use crate::mission::Bridge;
use std::{collections::BTreeMap, fmt};

mod cliffs;
mod rough;
mod water;
pub(crate) use water::WaterDepth;

const LND3: u32 = u32::from_le_bytes(*b"LD\0\x03");
const LND4: u32 = u32::from_le_bytes(*b"LD\0\x04");
const HEIGHT_MASK: u16 = 0x1fff;

/// A grid point. Four neighbouring points define the corners of a cell.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Point {
    pub height: u16,
    /// The low 13 bits hold the water (or lava) surface height.
    pub water: u16,
    /// Tunnel kind below 0x40, absent at 0x40, forbidden at 0x41.
    pub tunnel: u8,
    /// Terrain kind in the low three bits, with the other flags preserved.
    pub terrain: u8,
    pub resources: u8,
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Land {
    width: u16,
    height: u16,
    border: u16,
    lava: bool,
    tiles: Tiles,
    points: Vec<Point>,
    grades: Vec<cliffs::Grade>,
    uneven_surface: bool,
    bridges: BTreeMap<(u16, u16), Bridge>,
}

// Only a recognized climate affects simulation. Artwork stays local.
#[derive(Clone, Debug, PartialEq, Eq)]
enum Tiles {
    Generated,
    Name(String),
    Id([u8; 16]),
}

#[derive(Debug, PartialEq, Eq)]
pub enum LandError {
    Magic(u32),
    Dimensions(u32, u32),
    Border(u32),
    Height(u16),
    Truncated,
    TrailingBytes(usize),
}

impl fmt::Display for LandError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::Magic(magic) => write!(f, "unexpected land file marker {magic:#010x}"),
            Self::Dimensions(w, h) => write!(f, "invalid land dimensions {w} × {h}"),
            Self::Border(n) => write!(f, "land border of {n} leaves no interior"),
            Self::Height(z) => write!(f, "ground height {z} exceeds the surface layer"),
            Self::Truncated => f.write_str("incomplete land file"),
            Self::TrailingBytes(n) => write!(f, "{n} extra bytes after land grids"),
        }
    }
}

impl std::error::Error for LandError {}

fn dimensions(w: u32, h: u32) -> Result<(u16, u16), LandError> {
    let valid = |n: u32| (16..=256).contains(&n) && n & 15 == 0;
    if !valid(w) || !valid(h) {
        return Err(LandError::Dimensions(w, h));
    }
    Ok((w as u16, h as u16))
}

fn take<'a>(input: &mut &'a [u8], n: usize) -> Result<&'a [u8], LandError> {
    let (bytes, rest) = input.split_at_checked(n).ok_or(LandError::Truncated)?;
    *input = rest;
    Ok(bytes)
}

fn word(input: &mut &[u8]) -> Result<u32, LandError> {
    let (bytes, rest) = input.split_first_chunk().ok_or(LandError::Truncated)?;
    *input = rest;
    Ok(u32::from_le_bytes(*bytes))
}

fn name<'a>(input: &mut &'a [u8]) -> Result<&'a [u8], LandError> {
    let len = word(input)?;
    take(input, len as usize)
}

impl Land {
    /// Pass the WD index value for an archive member, including zero. With
    /// no index, recognise a loose v3 file by its marker, otherwise try v4.
    pub fn parse(mut bytes: &[u8], value: Option<u32>) -> Result<Self, LandError> {
        let version = match value {
            Some(v) if v >> 16 != 0 => {
                if v != LND4 {
                    return Err(LandError::Magic(v));
                }
                LND4
            }
            None if !bytes.starts_with(&LND3.to_le_bytes()) => LND4,
            _ => {
                let magic = word(&mut bytes)?;
                if magic != LND3 {
                    return Err(LandError::Magic(magic));
                }
                LND3
            }
        };
        let (width, height) = dimensions(word(&mut bytes)?, word(&mut bytes)?)?;
        let border = word(&mut bytes)?;
        if border >= u32::from(width.min(height) / 2) {
            return Err(LandError::Border(border));
        }
        name(&mut bytes)?; // level name or translation key
        let tiles = if version == LND3 {
            let key = name(&mut bytes)?;
            if key.is_empty() || key.len() > 255 || key.contains(&0) {
                Tiles::Generated
            } else {
                Tiles::Name(key.iter().copied().map(char::from).collect())
            }
        } else {
            let (id, rest) = bytes.split_first_chunk().ok_or(LandError::Truncated)?;
            bytes = rest;
            Tiles::Id(*id)
        };

        // At most 256 × 256 points. Check all five grids before allocating.
        let n = usize::from(width) * usize::from(height);
        let heights = take(&mut bytes, 2 * n)?;
        let tunnels = take(&mut bytes, n)?;
        let terrain = take(&mut bytes, n)?;
        let resources = take(&mut bytes, n)?;
        let _map_base_height = word(&mut bytes)?; // for minimap colours
        let water = take(&mut bytes, 2 * n)?;
        if !bytes.is_empty() {
            return Err(LandError::TrailingBytes(bytes.len()));
        }

        let mut points = Vec::with_capacity(n);
        for i in 0..n {
            let height = u16::from_le_bytes([heights[2 * i], heights[2 * i + 1]]);
            // A position packs the layer above the height (src/groundobjects.cpp).
            if height > HEIGHT_MASK {
                return Err(LandError::Height(height));
            }
            points.push(Point {
                height,
                water: u16::from_le_bytes([water[2 * i], water[2 * i + 1]]) & HEIGHT_MASK,
                tunnel: tunnels[i],
                terrain: terrain[i],
                resources: resources[i],
            });
        }
        Ok(Self {
            bridges: BTreeMap::new(),
            lava: false,
            width,
            height,
            border: border as u16,
            tiles,
            grades: cliffs::classify(width, &points),
            uneven_surface: points
                .iter()
                .any(|p| p.height.max(p.water) != points[0].height.max(points[0].water)),
            points,
        })
    }

    /// A borderless map with the surface defaults of Level::make_flat.
    pub fn flat(width: u16, height: u16) -> Result<Self, LandError> {
        dimensions(width.into(), height.into())?;
        let point = Point {
            height: 0x800,
            water: 0,
            tunnel: 0x40,
            terrain: 3,
            resources: 0,
        };
        Ok(Self {
            bridges: BTreeMap::new(),
            lava: false,
            width,
            height,
            border: 0,
            tiles: Tiles::Generated,
            grades: Vec::new(),
            uneven_surface: false,
            points: vec![point; usize::from(width) * usize::from(height)],
        })
    }

    #[cfg(test)]
    pub(crate) fn with_tunnel(mut self, x: u16, y: u16) -> Self {
        assert!(x < self.width && y < self.height);
        self.points[usize::from(y) * usize::from(self.width) + usize::from(x)].tunnel = 0;
        self
    }

    #[cfg(test)]
    pub(crate) fn with_deposit(mut self, x: u16, y: u16, ore: u8) -> Self {
        assert!(x < self.width && y < self.height);
        self.points[usize::from(y) * usize::from(self.width) + usize::from(x)].resources = ore;
        self
    }

    /// Synthetic test arena. Two offset lakes leave a dry crossing and
    /// clear outer routes. Rotate the northern half to give both sides
    /// the same approaches, shoreline and resource deposits.
    pub fn arena() -> Self {
        const NORTH: [&[u8; 32]; 8] = [
            b"ggGGG..rrRrr....gGGgg..rrrr..gGG",
            b"gGG..rrRRRr..ggggGGGg.rRRRrr..gg",
            b"GG..rRR..rssssgGGg...rRooRrr..gg",
            b"G...rrr.ss~~~~ssgg..rRRoRr...ggG",
            b"gg....gs~~~ww~~sssg..rrr..gGGGgg",
            b"gg.oo.Ggs~~wwwww~~ss...gggGGg...",
            b"..rroGGG.ss~~~ssssgggGGG..gg..rr",
            b"..rrr.Gggg..sss..ggGGRoRr...rrRr",
        ];
        let mut land = Self::flat(32, 16).expect("valid arena dimensions");
        for (i, &symbol) in NORTH.into_iter().flatten().enumerate() {
            let (terrain, height, water, resources) = match symbol {
                b'.' => (3, 0x800, 0, 0),
                b'g' => (7, 0x7c0, 0, 0),
                b'G' => (4, 0x840, 0, 0),
                b'r' => (2, 0x8c0, 0, 0),
                b'R' => (1, 0x980, 0, 0),
                b'o' => (1, 0x900, 0, 160),
                b's' => (5, 0x780, 0, 0),
                b'~' => (6, 0x6c0, 0x780, 0),
                b'w' => (6, 0x500, 0x780, 0),
                _ => unreachable!("unknown arena symbol"),
            };
            let point = Point {
                terrain,
                height,
                water,
                resources,
                tunnel: 0x40,
            };
            land.points[i] = point;
            land.points[32 * 16 - 1 - i] = point;
        }
        land
    }

    /// Extend the blockade test terrain south to the UCS7 landing pad.
    #[cfg(test)]
    pub(crate) fn airlift() -> Self {
        let mut land = Self::flat(64, 128).unwrap();
        land.points[..64 * 64].copy_from_slice(&Self::basin().points);
        land
    }

    /// Four mirrored starts around a crossing. Keep the middle lanes dry
    /// and distribute exactly the same ore around each starting builder.
    pub fn basin() -> Self {
        let mut land = Self::flat(64, 64).expect("valid basin dimensions");
        for (i, point) in land.points.iter_mut().enumerate() {
            let x = i % 64;
            let y = i / 64;
            let (x, y) = (x.min(63 - x), y.min(63 - y));
            let (near, far) = (x.min(y), x.max(y));
            let noise = (near * 19 + far * 7 + x * y * 3) % 13;
            let bank = near.abs_diff(15).pow(2) * 2 + far.abs_diff(24).pow(2);
            let (terrain, height, water, resources) = match (near, far) {
                (10..=12, 12..=13) if near + far < 25 => (1, 0x840, 0, 180),
                (27..=28, 28..=29) => (1, 0x900, 0, 250),
                _ if bank + noise < 35 => (6, 0x640, 0x780, 0),
                _ if bank < 46 => (5, 0x780, 0, 0),
                (0..=2, _) | (19..=22, 20..=23) => (2, 0x900, 0, 0),
                _ if noise < 5 => (4, 0x810, 0, 0),
                _ if noise < 9 => (7, 0x800, 0, 0),
                _ => (3, 0x800, 0, 0),
            };
            *point = Point {
                terrain,
                height,
                water,
                resources,
                tunnel: 0x40,
            };
        }
        land
    }

    // A flat grid cannot block a level shot. Synthetic Arena and Basin
    // heights are decorative. Decks can add a ridge even on a flat grid.
    pub(crate) fn screens_fire(&self) -> bool {
        self.uneven_surface || !self.bridges.is_empty()
    }

    pub fn width(&self) -> u16 {
        self.width
    }

    pub fn height(&self) -> u16 {
        self.height
    }

    pub fn border(&self) -> u16 {
        self.border
    }

    pub fn tiles_id(&self) -> Option<[u8; 16]> {
        match self.tiles {
            Tiles::Id(id) => Some(id),
            _ => None,
        }
    }

    pub fn tiles_name(&self) -> Option<&str> {
        match &self.tiles {
            Tiles::Name(name) => Some(name),
            _ => None,
        }
    }

    /// Climate from the level's stock tile reference. Resolve it without
    /// opening local graphics archives so headless peers get the same value.
    /// Custom and generated terrain has no ambient heat.
    pub fn climate(&self) -> Option<u8> {
        const PREFIX: [u8; 15] = [
            0xea, 0xea, 0xea, 0xea, 0x50, 0x21, 0x50, 0x21, 0, 1, 0, 0, 0, 0, 0,
        ];
        match &self.tiles {
            Tiles::Id(id) if id[..15] == PREFIX && id[15] < 8 => Some(id[15]),
            Tiles::Name(name) => {
                let (prefix, rest) = name.as_bytes().split_at_checked(5)?;
                let (&digit, suffix) = rest.split_first()?;
                if prefix.eq_ignore_ascii_case(b"teren")
                    && (b'1'..=b'8').contains(&digit)
                    && (suffix.is_empty() || suffix.eq_ignore_ascii_case(b".dat"))
                {
                    Some(digit - b'1')
                } else {
                    None
                }
            }
            _ => None,
        }
    }

    #[cfg(test)]
    pub(crate) fn with_climate(mut self, class: u8) -> Self {
        assert!(class < 8);
        self.tiles = Tiles::Name(format!("teren{}", class + 1));
        self
    }

    /// The mission supplies the liquid type. Standalone levels default to water.
    pub fn is_lava(&self) -> bool {
        self.lava
    }

    pub(crate) fn with_lava(mut self, lava: bool) -> Self {
        self.lava = lava;
        self
    }

    /// Immutable mission overlay in row-major order. The water grid and
    /// the terrain below the deck retain their original heights.
    pub fn bridges(&self) -> impl Iterator<Item = &Bridge> {
        self.bridges.values()
    }

    pub fn bridge(&self, x: u16, y: u16) -> Option<&Bridge> {
        self.bridges.get(&(y, x))
    }

    pub(crate) fn with_bridges(mut self, parts: &[Bridge]) -> Self {
        self.bridges = parts.iter().map(|b| ((b.y, b.x), b.clone())).collect();
        self
    }

    /// In file order, starting at (0, 0) and moving across each row.
    pub fn points(&self) -> &[Point] {
        &self.points
    }

    pub fn point(&self, x: u16, y: u16) -> Option<Point> {
        if x >= self.width || y >= self.height {
            return None;
        }
        Some(self.points[usize::from(y) * usize::from(self.width) + usize::from(x)])
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    // Rectangular to catch a swapped stride, with one distinctive point (2, 1).
    fn fixture(version: u8) -> Vec<u8> {
        let mut data = Vec::new();
        if version == 3 {
            data.extend(b"LD\0\x03");
        }
        for n in [32_u32, 16, 7, 3] {
            data.extend(n.to_le_bytes());
        }
        data.extend(b"abc");
        if version == 3 {
            data.extend(b"\x02\0\0\0xy");
        } else {
            data.extend([42; 16]);
        }
        const N: usize = 32 * 16;
        const I: usize = 32 + 2;
        let mut heights = [0; 2 * N];
        heights[2 * I..2 * I + 2].copy_from_slice(&[0x34, 0x12]);
        data.extend(heights);
        for marker in [0x41, 0x8e, 55] {
            let mut grid = [0; N];
            grid[I] = marker;
            data.extend(grid);
        }
        data.extend(1234_u32.to_le_bytes());
        let mut water = [0; 2 * N];
        water[2 * I..2 * I + 2].copy_from_slice(&[0x67, 0xe5]);
        data.extend(water);
        data
    }

    #[test]
    fn loose_and_indexed_versions_have_the_same_grid() {
        let v3 = fixture(3);
        let v4 = fixture(4);
        let land = Land::parse(&v3, None).unwrap();
        assert_eq!(land, Land::parse(&v3, Some(0)).unwrap());
        assert_eq!(land, Land::parse(&v3, Some(0xffff)).unwrap());
        let other = Land::parse(&v4, Some(LND4)).unwrap();
        assert_eq!(other, Land::parse(&v4, None).unwrap());
        assert_eq!(land.tiles_name(), Some("xy"));
        assert_eq!(other.tiles_id(), Some([42; 16]));
        assert_eq!(land.points(), other.points());
        assert_eq!(
            crate::session::terrain_id(&land),
            crate::session::terrain_id(&other)
        );
        assert_eq!((land.width(), land.height(), land.border()), (32, 16, 7));
        let marked = Point {
            height: 0x1234,
            water: 0x567,
            tunnel: 0x41,
            terrain: 0x8e,
            resources: 55,
        };
        assert_eq!(land.point(2, 1), Some(marked));
        assert_eq!(land.points()[34], marked);
        assert_eq!(land.point(32, 0), None);
        assert_eq!(land.point(0, 16), None);
        assert_eq!(land.point(u16::MAX, u16::MAX), None);
    }

    #[test]
    fn stock_climate_identity_is_shared_by_name_and_id() {
        use crate::session::terrain_id;
        let flat = Land::flat(16, 16).unwrap();
        let mut ids = std::collections::BTreeSet::from([terrain_id(&flat)]);
        for class in 0..8 {
            let mut land = flat.clone();
            land.tiles = Tiles::Id([
                0xea, 0xea, 0xea, 0xea, 0x50, 0x21, 0x50, 0x21, 0, 1, 0, 0, 0, 0, 0, class,
            ]);
            assert_eq!(land.climate(), Some(class));
            let identity = terrain_id(&land);
            assert!(ids.insert(identity));
            assert_eq!(terrain_id(&flat.clone().with_climate(class)), identity);
            land.tiles = Tiles::Name(format!("TeReN{}.DaT", class + 1));
            assert_eq!(terrain_id(&land), identity);
            assert!(ids.insert(terrain_id(&land.with_lava(true))));
        }
    }

    #[test]
    fn unknown_tile_references_do_not_change_simulation() {
        let mut land = Land::flat(16, 16).unwrap();
        let same = crate::session::terrain_id(&land);
        assert_eq!(land.climate(), None);
        for key in [
            "",
            "teren",
            "teren0",
            "teren9",
            "teren01",
            "teren11.dat",
            "xteren1",
            "teren3.dat.bak",
            "teren4 ",
            "éren1",
        ] {
            land.tiles = Tiles::Name(key.into());
            assert_eq!(land.climate(), None, "{key}");
            assert_eq!(crate::session::terrain_id(&land), same);
        }
        let mut id = [
            0xea, 0xea, 0xea, 0xea, 0x50, 0x21, 0x50, 0x21, 0, 1, 0, 0, 0, 0, 0, 8,
        ];
        land.tiles = Tiles::Id(id);
        assert_eq!(land.climate(), None);
        id[15] = 0;
        for i in 0..15 {
            let mut other = id;
            other[i] ^= 1;
            land.tiles = Tiles::Id(other);
            assert_eq!(land.climate(), None);
            assert_eq!(crate::session::terrain_id(&land), same);
        }
    }

    #[test]
    fn index_value_controls_where_to_read_magic() {
        assert_eq!(Land::parse(&fixture(4), Some(0)), Err(LandError::Magic(32)));
        assert_eq!(
            Land::parse(&fixture(3), Some(LND3)),
            Err(LandError::Magic(LND3))
        );
        assert!(Land::parse(&fixture(3), Some(LND4)).is_err());
        assert!(Land::parse(&fixture(4), Some(0x0500444c)).is_err());
    }

    #[test]
    fn rejects_every_truncation_and_trailing_data() {
        for (version, value) in [(3, Some(0)), (4, Some(LND4))] {
            let mut data = fixture(version);
            for end in 0..data.len() {
                assert_eq!(Land::parse(&data[..end], value), Err(LandError::Truncated));
            }
            data.push(0);
            assert_eq!(Land::parse(&data, value), Err(LandError::TrailingBytes(1)));
        }
    }

    #[test]
    fn validate_before_narrowing_or_allocating() {
        for (offset, value) in [
            (0, 65568_u32),
            (4, 17),
            (8, 8),
            (8, u32::MAX),
            (12, u32::MAX),
        ] {
            let mut data = fixture(4);
            data[offset..offset + 4].copy_from_slice(&value.to_le_bytes());
            assert!(Land::parse(&data, None).is_err());
        }
        let mut data = fixture(4);
        let first_height = 16 + 3 + 16;
        data[first_height + 1] = 0x20;
        assert_eq!(Land::parse(&data, None), Err(LandError::Height(0x2000)));
    }

    #[test]
    fn bridge_decks_connect_shores_and_bind_saves_without_draining_the_water() {
        use crate::{
            session::{Session, terrain_id},
            world::{Command, Error, Player, Pos, World},
        };
        let mut dry = Land::flat(16, 16).unwrap();
        for row in dry.points.as_chunks_mut::<16>().0 {
            row[8].water = 0x900;
        }
        let at = Pos { x: 8, y: 7 };
        let deck = Bridge {
            entry: "test".into(),
            x: 8,
            y: 7,
            facing: 0,
            height: 0xa00,
            kind: 255,
        };
        let cross = dry.clone().with_bridges(std::slice::from_ref(&deck));
        let other = dry.clone().with_bridges(&[Bridge {
            entry: "other".into(),
            ..deck.clone()
        }]);
        let raised = dry.clone().with_bridges(&[Bridge {
            height: deck.height + 1,
            ..deck
        }]);
        assert_ne!(terrain_id(&cross), terrain_id(&raised));
        assert_eq!(terrain_id(&cross), terrain_id(&other));
        assert_ne!(terrain_id(&cross), terrain_id(&dry));
        assert_eq!(cross.points(), dry.points());
        let mut w = World::new(cross.clone(), 0);
        assert_eq!(w.spawn_factory(Player(0), at), Err(Error::Blocked));
        assert!(w.standable(at));
        assert!(!w.standable(Pos { x: 8, y: 8 }));
        let from = Pos { x: 7, y: 7 };
        let to = Pos { x: 9, y: 7 };
        let unit = w.spawn(Player(0), from).unwrap();
        w.spawn(Player(1), Pos { x: 15, y: 15 }).unwrap();
        let save = Session::new(w.clone(), 2).unwrap().save();
        assert!(Session::restore(dry, &save).is_err());
        assert!(Session::restore(raised, &save).is_err());
        assert!(Session::restore(other, &save).is_ok());
        w.issue(Player(0), Command::Move { unit, to }).unwrap();
        w.step().unwrap();
        assert_eq!(w.unit(unit).unwrap().pos(), at);
        let mut resumed = World::restore(cross, &w.snapshot()).unwrap();
        w.step().unwrap();
        resumed.step().unwrap();
        assert_eq!(w.unit(unit).unwrap().pos(), to);
        assert_eq!(w.snapshot(), resumed.snapshot());
    }

    #[test]
    fn arena_has_rotational_symmetry_and_clear_starting_routes() {
        let arena = Land::arena();
        assert_eq!((arena.width(), arena.height(), arena.border()), (32, 16, 0));
        assert!(arena.points().iter().eq(arena.points().iter().rev()));
        assert!(arena.points().iter().any(|p| p.water > p.height));
        assert!(arena.points().iter().any(|p| p.resources > 0));
        for y in 0..16 {
            for x in 0..32 {
                let p = arena.point(x, y).unwrap();
                if matches!(x, 0 | 31) || matches!(y, 0 | 7 | 8 | 15) || p.resources > 0 {
                    assert!(p.height >= p.water);
                }
            }
        }
    }

    #[test]
    fn flat_map_allows_the_full_grid() {
        let land = Land::flat(256, 256).unwrap();
        assert_eq!(land.points().len(), 65536);
        assert_eq!(land.border(), 0);
        assert_eq!(
            land.point(255, 255),
            Some(Point {
                height: 0x800,
                water: 0,
                tunnel: 0x40,
                terrain: 3,
                resources: 0,
            })
        );
        assert!(Land::flat(0, 16).is_err());
        assert!(Land::flat(16, 272).is_err());
        assert!(Land::flat(16, 17).is_err());
    }
}
