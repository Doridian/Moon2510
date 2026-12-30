//! Local, presentation-only tile selection. Match the four corners and
//! orientation used by tiles.cpp and grounddraw.cpp without drawing from the world's RNG.
use crate::Result;
use moon2510::land::Land;
use moon2510::world::{Player, Pos, World};
use std::collections::BTreeMap;

pub(super) const SIDE: usize = 64;
const COLUMNS: usize = 32;
const MAX_TILES: usize = 512;
pub(super) const WIDTH: usize = SIDE * COLUMNS;
pub(super) const HEIGHT: usize = SIDE * MAX_TILES / COLUMNS;
pub(super) type Corners = [[f32; 2]; 4];

pub(super) struct Terrain {
    pub pixels: Vec<u8>,
    width: usize,
    cells: Vec<Option<Corners>>,
    uniform: [Vec<Corners>; 16],
}

impl Terrain {
    pub fn load(sets: &crate::Archive, land: &Land) -> Result<Self> {
        let (value, data) = if let Some(id) = land.tiles_id() {
            sets.terrain_dat(id)?
        } else {
            sets.terrain_dat_by_name(land.tiles_name().ok_or("land has no tile set")?)?
        };
        let (keys, texture) = tile_set(value, &data)?;
        let sheet = sets.terrain_tex(&texture)?;
        Self::build(land, &keys, &sheet)
    }

    fn build(land: &Land, keys: &[u16], sheet: &[u8]) -> Result<Self> {
        let (pixels, count) = atlas(sheet)?;
        let mut tiles = BTreeMap::<u16, Vec<(usize, usize)>>::new();
        for (index, &key) in keys.iter().take(count).enumerate() {
            let (key, transform) = canonical(key);
            tiles.entry(key).or_default().push((index, transform));
        }
        // Keep a small palette for fog edges. A cell that touches an
        // unexplored grid point may use only the known northwest kind.
        let uniform = std::array::from_fn(|kind| {
            let key = (kind as u16 & 7) * 0o1111;
            let flag = (kind as u16 & 8) << 9;
            tiles
                .get(&(key | flag))
                .or_else(|| tiles.get(&key))
                .into_iter()
                .flatten()
                .map(|&(index, own)| corners(index, own, 0))
                .collect()
        });
        let width = usize::from(land.width());
        let height = usize::from(land.height());
        let mut cells = vec![None; width * height];
        for y in 0..height - 1 {
            for x in 0..width - 1 {
                let i = y * width + x;
                let mut key = 0;
                let points = [i, i + 1, i + width + 1, i + width];
                for corner in points {
                    key = key << 3 | u16::from(land.points()[corner].terrain & 7);
                }
                let (key, transform) = canonical(key);
                let flag = u16::from(land.points()[i].terrain & 8) << 9;
                // The editor retries without the flag if no variant exists.
                if let Some(options) = tiles.get(&(key | flag)).or_else(|| tiles.get(&key)) {
                    let (index, own) = options[(x * 7 + y * 13) % options.len()];
                    let mut uv = corners(index, own, transform);
                    if key == 0o1111 {
                        uv.rotate_right(ridge_turn(points.map(|p| land.points()[p].height)));
                    }
                    cells[i] = Some(uv);
                }
            }
        }
        Ok(Self {
            pixels,
            width,
            cells,
            uniform,
        })
    }

    pub fn known_cell(&self, w: &World, player: Player, at: Pos) -> Option<Corners> {
        let Pos { x, y } = at;
        if !w.fog_enabled() {
            return self.cell(x, y);
        }
        if x + 1 >= w.land().width() || y + 1 >= w.land().height() || !w.explored(player, at) {
            return None;
        }
        if w.explored_corners(player, at) {
            return self.cell(x, y);
        }
        let kind = usize::from(w.land().point(x, y)?.terrain & 15);
        let options = &self.uniform[kind];
        if options.is_empty() {
            return None;
        }
        Some(options[(usize::from(x) * 7 + usize::from(y) * 13) % options.len()])
    }

    fn cell(&self, x: u16, y: u16) -> Option<Corners> {
        self.cells[usize::from(y) * self.width + usize::from(x)]
    }
}

// groundtiles.cpp find_candidates aligns uniform kind 1 with the higher
// edge beside the first peak, in clockwise order starting at northwest.
// Leave the fog palette unrotated until all four heights are known.
fn ridge_turn(height: [u16; 4]) -> usize {
    let mut peak = 0;
    for i in 1..4 {
        if height[i] > height[peak] {
            peak = i;
        }
    }
    let previous = (peak + 3) % 4;
    if height[previous] > height[(peak + 1) % 4] {
        previous
    } else {
        peak
    }
}

// All rotations of the four three-bit terrain kinds and of their reflection.
// The first minimum wins, including for symmetric tiles.
fn canonical(key: u16) -> (u16, usize) {
    let v = u32::from(key & 0xfff);
    let reversed = (v & 7) << 9 | (v & 0x38) << 3 | (v & 0x1c0) >> 3 | v >> 9;
    let mut best = (u16::MAX, 0);
    for (mirror, base) in [v, reversed].into_iter().enumerate() {
        for turn in 0..4 {
            let rotated = (((base | base << 12) >> (3 * turn)) & 0xfff) as u16;
            best = best.min(((key & 0xf000) | rotated, 4 * mirror + turn));
        }
    }
    best
}

fn corners(index: usize, own: usize, transform: usize) -> Corners {
    // Inset by half a texel so linear filtering never crosses atlas seams.
    let left = ((index % COLUMNS * SIDE) as f32 + 0.5) / WIDTH as f32;
    let top = ((index / COLUMNS * SIDE) as f32 + 0.5) / HEIGHT as f32;
    let right = left + (SIDE - 1) as f32 / WIDTH as f32;
    let bottom = top + (SIDE - 1) as f32 / HEIGHT as f32;
    let mut uv = [[left, top], [right, top], [right, bottom], [left, bottom]];
    let turn = if own & 4 == 0 {
        own + 8 - transform
    } else {
        transform + 8 - own
    };
    uv.rotate_right(turn & 3);
    // The reflected rows of the C++ UV table reverse the corner order
    // after rotation. A horizontal flip first swaps the wrong two kinds.
    if (own ^ transform) & 4 != 0 {
        uv.reverse();
    }
    uv
}

pub(super) struct Reader<'a>(pub(super) &'a [u8]);

impl<'a> Reader<'a> {
    pub(super) fn take(&mut self, count: usize) -> Result<&'a [u8]> {
        let (bytes, rest) = self
            .0
            .split_at_checked(count)
            .ok_or("truncated graphics data")?;
        self.0 = rest;
        Ok(bytes)
    }

    pub(super) fn word(&mut self) -> Result<u32> {
        Ok(u32::from_le_bytes(self.take(4)?.try_into()?))
    }

    pub(super) fn texture_header(&mut self) -> Result<u32> {
        if self.take(4)? != b"TEX\0" || self.word()? != 1 {
            return Err("unsupported texture version".into());
        }
        self.word()
    }
}

fn tile_set(value: u32, bytes: &[u8]) -> Result<(Vec<u16>, String)> {
    let mut r = Reader(bytes);
    if value >> 16 == 0 {
        if r.take(4)? != b"TD\0\x04" {
            return Err("bad tile set marker".into());
        }
        let n = r.word()?;
        r.take(n as usize)?;
    } else if value.to_le_bytes() != *b"TD\0\x05" {
        return Err("unsupported tile set version".into());
    }
    r.take(1)?; // lighting index
    let mut keys = Vec::new();
    for _ in 0..=MAX_TILES {
        let key = u16::from_le_bytes(r.take(2)?.try_into()?);
        if key == u16::MAX {
            break;
        }
        keys.push(key);
    }
    let n = r.word()?;
    if keys.is_empty() || !(1..=255).contains(&n) {
        return Err("invalid terrain tile set".into());
    }
    let name = r
        .take(n as usize)?
        .iter()
        .copied()
        .map(char::from)
        .collect();
    r.take(32)?; // minimap palette
    if !r.0.is_empty() {
        return Err("unexpected bytes after tile set".into());
    }
    Ok((keys, name))
}

// Terrain sheets contain up to 512 separate RGBA images. Keep their top
// levels in a single 2D texture, within the minimum supported GPU limits.
fn atlas(bytes: &[u8]) -> Result<(Vec<u8>, usize)> {
    let mut r = Reader(bytes);
    let flags = r.texture_header()?;
    let mut count = 1;
    for bit in [0x8000_0000, 0x4000_0000, 0x1000_0000] {
        if flags & bit != 0 {
            let n = r.word()? as usize;
            if n == 0 || n > MAX_TILES / count {
                return Err("invalid terrain image count".into());
            }
            count *= n;
        }
    }
    let mut pixels = vec![0; WIDTH * HEIGHT * 4];
    for index in 0..count {
        let image = if count == 1 {
            flags
        } else {
            r.texture_header()?
        };
        if image & 0x0300_0002 != 0x0300_0002
            || r.word()? != 0x8888
            || r.word()? != SIDE as u32
            || r.word()? != SIDE as u32
        {
            return Err("expected 64x64 RGBA terrain tiles".into());
        }
        let mips = if image & 4 != 0 { r.word()? } else { 1 };
        if !(1..=7).contains(&mips) {
            return Err("invalid terrain mip count".into());
        }
        r.take((image & 0xf_0000).count_ones() as usize * 4)?;
        let x = index % COLUMNS * SIDE;
        let y = index / COLUMNS * SIDE;
        for row in y..y + SIDE {
            let offset = (row * WIDTH + x) * 4;
            pixels[offset..offset + SIDE * 4].copy_from_slice(r.take(SIDE * 4)?);
        }
        for level in 1..mips {
            r.take((SIDE >> level).pow(2) * 4)?;
        }
    }
    if !r.0.is_empty() {
        return Err("trailing bytes in terrain texture".into());
    }
    Ok((pixels, count))
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn rotations_mirrors_and_ties_match_the_corner_keys() {
        assert_eq!(canonical(0o1234), (0o1234, 0));
        assert_eq!(canonical(0o2341), (0o1234, 1));
        assert_eq!(canonical(0o4321), (0o1234, 4));
        assert_eq!(canonical(0o2143 | 0x1000), (0o1234 | 0x1000, 6));
        assert_eq!(canonical(0o3333), (0o3333, 0));
        let [a, b, c, d] = corners(511, 0, 0);
        assert_eq!(corners(511, 0, 1), [b, c, d, a]);
        assert_eq!(corners(511, 0, 4), [d, c, b, a]);
        assert_eq!(corners(511, 0, 6), [b, a, d, c]);
        assert!(c[0] < 1. && c[1] < 1.);
    }

    #[test]
    fn every_compatible_tile_maps_its_four_corners_to_the_cell_kinds() {
        // Each key packs the NW, NE, SE and SW terrain kinds, three bits
        // per corner. Read them back through the actual texture coordinates.
        let mut groups = BTreeMap::<u16, Vec<(u16, usize)>>::new();
        for raw in 0..=0xfff {
            let (key, transform) = canonical(raw);
            groups.entry(key).or_default().push((raw, transform));
        }
        let identity = corners(0, 0, 0);
        let mut checked = 0;
        let mut wrong = 0;
        for variants in groups.values() {
            for &(tile, own) in variants {
                for &(cell, transform) in variants {
                    let mut mapped = 0;
                    for uv in corners(0, own, transform) {
                        let i = identity.iter().position(|&p| p == uv).unwrap();
                        mapped = mapped << 3 | ((tile >> (9 - 3 * i)) & 7);
                    }
                    checked += 1;
                    wrong += usize::from(mapped != cell);
                }
            }
        }
        assert_eq!(checked, 28_344);
        assert_eq!(wrong, 0);
    }

    #[test]
    fn sheet_pixels_and_cell_lookup_stay_inside_the_atlas() {
        let mut sheet = Vec::new();
        for value in [0x00584554_u32, 1, 0x03000006, 0x8888, 64, 64, 2] {
            sheet.extend(value.to_le_bytes());
        }
        sheet.extend(vec![7; SIDE * SIDE * 4]);
        sheet.extend(vec![9; 32 * 32 * 4]);
        let land = Land::flat(16, 16).unwrap();
        let t = Terrain::build(&land, &[0o3333], &sheet).unwrap();
        assert_eq!(t.cell(0, 0), Some(corners(0, 0, 0)));
        assert_eq!(t.cell(15, 0), None);
        assert_eq!(t.pixels[0], 7);
        assert_eq!(t.pixels[SIDE * 4], 0);
        assert_eq!(t.pixels[WIDTH * 4], 7);
        sheet.pop();
        assert!(atlas(&sheet).is_err());
        sheet[20..24].copy_from_slice(&u32::MAX.to_le_bytes());
        assert!(atlas(&sheet).is_err());
    }

    // Place a single uniform cell on the east edge of a sight cell. Heights
    // are in the NW, NE, SE, SW order used by groundtiles.cpp.
    const EDGE: Pos = Pos { x: 11, y: 4 };

    fn ridge(heights: [u16; 4], kind: u8, key: u16) -> (Land, Terrain) {
        const AREA: usize = 32 * 16;
        let mut bytes = vec![0; 32 + 7 * AREA + 4];
        bytes[0] = 32;
        bytes[4] = 16;
        let nw = usize::from(EDGE.y * 32 + EDGE.x);
        for (i, height) in [nw, nw + 1, nw + 33, nw + 32].into_iter().zip(heights) {
            let start = 32 + 2 * i;
            bytes[start..start + 2].copy_from_slice(&height.to_le_bytes());
            bytes[32 + 3 * AREA + i] = kind;
        }
        let land = Land::parse(&bytes, None).unwrap();
        let mut sheet = Vec::new();
        for value in [0x00584554_u32, 1, 0x03000002, 0x8888, 64, 64] {
            sheet.extend(value.to_le_bytes());
        }
        sheet.extend(vec![255; SIDE * SIDE * 4]);
        let atlas = Terrain::build(&land, &[key], &sheet).unwrap();
        (land, atlas)
    }

    #[test]
    fn uniform_rock_points_along_the_high_edge() {
        let [a, b, c, d] = corners(0, 0, 0);
        for (heights, expected) in [
            ([200, 0, 0, 0], [a, b, c, d]),
            ([0, 200, 0, 0], [d, a, b, c]),
            ([0, 0, 200, 0], [c, d, a, b]),
            ([0, 0, 0, 200], [b, c, d, a]),
            // The first maximum wins. Only a strictly higher predecessor
            // turns the image back one step, including across NW to SW.
            ([0, 200, 0, 200], [d, a, b, c]),
            ([200, 20, 0, 80], [b, c, d, a]),
            ([0, 80, 200, 20], [d, a, b, c]),
            ([80; 4], [a, b, c, d]),
        ] {
            let (_, atlas) = ridge(heights, 1, 0o1111);
            assert_eq!(atlas.cell(EDGE.x, EDGE.y), Some(expected), "{heights:?}");
        }
        // The flagged art and its plain fallback turn alike. Other
        // uniform materials keep their original texture orientation.
        for key in [0o1111 | 0x1000, 0o1111] {
            let (_, atlas) = ridge([0, 0, 200, 0], 9, key);
            assert_eq!(atlas.cell(EDGE.x, EDGE.y), Some([c, d, a, b]));
        }
        let (_, grass) = ridge([0, 0, 200, 0], 3, 0o3333);
        assert_eq!(grass.cell(EDGE.x, EDGE.y), Some([a, b, c, d]));
    }

    #[test]
    fn rock_orientation_waits_for_scouting_and_survives_withdrawal() {
        use moon2510::world::Command;
        let player = Player(0);
        let start = Pos { x: 1, y: 4 };
        let east = Pos { x: 12, y: 4 };
        let [a, b, c, d] = corners(0, 0, 0);
        for (height, known) in [(0, [a, b, c, d]), (200, [d, a, b, c])] {
            let (land, atlas) = ridge([0, height, 0, 0], 1, 0o1111);
            let mut world = World::new(land, 12);
            let unit = world.spawn(player, start).unwrap();
            world.spawn(Player(1), Pos { x: 29, y: 4 }).unwrap();
            world.enable_fog().unwrap();
            assert!(world.visible(player, EDGE) && !world.explored(player, east));
            assert_eq!(atlas.known_cell(&world, player, EDGE), Some([a, b, c, d]));
            for to in [Pos { x: 6, y: 4 }, start] {
                world.issue(player, Command::Move { unit, to }).unwrap();
                for _ in 0..6 {
                    world.step().unwrap();
                }
                assert_eq!(world.visible(player, east), to != start);
                assert!(world.explored_corners(player, EDGE));
                assert_eq!(atlas.known_cell(&world, player, EDGE), Some(known));
            }
        }
    }

    #[test]
    fn atlas_edges_cannot_hint_at_an_unexplored_corner() {
        use moon2510::world::Command;
        let p = Player(0);
        let at = Pos { x: 11, y: 4 };
        let hidden = Pos { x: 12, y: 5 };
        let mut sheet = Vec::new();
        for value in [0x00584554_u32, 1, 0x03000002, 0x8888, 64, 64] {
            sheet.extend(value.to_le_bytes());
        }
        sheet.extend(vec![255; SIDE * SIDE * 4]);
        for kind in [3, 5] {
            let mut data = b"LD\0\x03".to_vec();
            for n in [32u32, 16, 0, 0, 0] {
                data.extend(n.to_le_bytes());
            }
            let n = 32 * 16;
            data.extend(vec![0; 3 * n]);
            let mut terrain = vec![3; n];
            terrain[5 * 32 + 12] = kind;
            data.extend(terrain);
            data.extend(vec![0; 3 * n + 4]);
            let land = Land::parse(&data, None).unwrap();
            let atlas = Terrain::build(&land, &[0o3333], &sheet).unwrap();
            let mut w = World::new(land, 12);
            let start = Pos { x: 1, y: 4 };
            let unit = w.spawn(p, start).unwrap();
            w.spawn(Player(1), Pos { x: 30, y: 14 }).unwrap();
            w.enable_fog().unwrap();
            assert!(w.visible(p, at) && !w.explored(p, hidden));
            let uniform = Some(corners(0, 0, 0));
            assert_eq!(atlas.known_cell(&w, p, at), uniform);
            assert_eq!(atlas.known_cell(&w, p, hidden), None);
            // The atlas lacks a mixed tile. Its absence becomes observable
            // only after scouting, then stays known through the retreat.
            for to in [Pos { x: 6, y: 4 }, start] {
                w.issue(p, Command::Move { unit, to }).unwrap();
                for _ in 0..6 {
                    w.step().unwrap();
                }
                assert!(w.explored(p, hidden));
                assert_eq!(w.visible(p, hidden), to != start);
                assert_eq!(
                    atlas.known_cell(&w, p, at),
                    if kind == 3 { uniform } else { None }
                );
            }
        }
    }

    #[test]
    fn tile_sets_have_an_exact_length_and_version() {
        let mut data = vec![0, 0, 0, 255, 255, 1, 0, 0, 0, b'x'];
        data.extend([0; 32]);
        let td5 = u32::from_le_bytes(*b"TD\0\x05");
        assert_eq!(tile_set(td5, &data).unwrap(), (vec![0], "x".into()));
        assert!(tile_set(0, &data).is_err());
        for n in 0..data.len() {
            assert!(tile_set(td5, &data[..n]).is_err());
        }
    }
}
