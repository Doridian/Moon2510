//! Surface corners shared by the visible tiles. Like src/terrain.cpp,
//! one tile is 256 height units and the default plane is at eight tiles.
use super::Visibility;
use moon2510::world::{Player, Pos, World};

const FLAT: u16 = 0x800;

pub(super) struct Heightfield {
    origin: [f32; 2],
    cols: usize,
    rows: usize,
    corners: Vec<f32>,
}

impl Heightfield {
    /// Tile bounds are half open. Include the final row and column of corners
    /// so adjacent views agree even when their tile ranges do not overlap.
    pub(super) fn new(world: &World, player: Player, bounds: [u16; 4]) -> Self {
        let land = world.land();
        let [left, top, right, bottom] = bounds;
        let left = left.min(land.width());
        let top = top.min(land.height());
        let right = right.clamp(left, land.width());
        let bottom = bottom.clamp(top, land.height());
        let cols = usize::from(right - left) + 1;
        let rows = usize::from(bottom - top) + 1;
        let mut corners = Vec::with_capacity(cols * rows);
        let b = land.border();
        let known = |x, y| {
            (b..land.width() - b).contains(&x)
                && (b..land.height() - b).contains(&y)
                && Visibility::at(world, player, Pos { x, y }) != Visibility::Unseen
        };
        let surface = |x, y| {
            if !known(x, y) {
                return None;
            }
            let p = land.point(x, y)?;
            Some(p.height.max(p.water))
        };
        for y in top..=bottom {
            for x in left..=right {
                // At the fog or map edge, extend the closest known tile
                // touching this corner. Never read an unknown point, even
                // to interpolate the far side of a visible tile.
                let z = surface(x, y)
                    .or_else(|| surface(x.checked_sub(1)?, y))
                    .or_else(|| surface(x, y.checked_sub(1)?))
                    .or_else(|| surface(x.checked_sub(1)?, y.checked_sub(1)?))
                    .unwrap_or(FLAT);
                corners.push(f32::from(z) / 256.);
            }
        }
        // A bridge is a whole tile, not a single ground point. Include
        // adjacent known deck tiles that touch the edge of this cache.
        for deck in land.bridges() {
            if deck.x + 1 < left
                || deck.x > right
                || deck.y + 1 < top
                || deck.y > bottom
                || !known(deck.x, deck.y)
            {
                continue;
            }
            for y in deck.y.max(top)..=(deck.y + 1).min(bottom) {
                for x in deck.x.max(left)..=(deck.x + 1).min(right) {
                    let index = usize::from(y - top) * cols + usize::from(x - left);
                    corners[index] = f32::from(deck.height) / 256.;
                }
            }
        }
        Self {
            origin: [f32::from(left), f32::from(top)],
            cols,
            rows,
            corners,
        }
    }

    /// Absolute height in tiles. Integer map coordinates are corners.
    /// Match Canvas::textured_cell's two planes across the NW–SE diagonal.
    pub(super) fn sample(&self, [x, y]: [f32; 2]) -> f32 {
        let x = (x - self.origin[0]).clamp(0., (self.cols - 1) as f32);
        let y = (y - self.origin[1]).clamp(0., (self.rows - 1) as f32);
        let i = x as usize;
        let j = y as usize;
        let u = x - i as f32;
        let v = y - j as f32;
        let east = (i + 1).min(self.cols - 1);
        let south = (j + 1).min(self.rows - 1);
        let nw = self.corners[j * self.cols + i];
        let se = self.corners[south * self.cols + east];
        if u >= v {
            let ne = self.corners[j * self.cols + east];
            nw + u * (ne - nw) + v * (se - ne)
        } else {
            let sw = self.corners[south * self.cols + i];
            nw + v * (sw - nw) + u * (se - sw)
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use moon2510::land::Land;

    const VIEWER: Player = Player(0);

    fn world(heights: impl Fn(u16, u16) -> (u16, u16)) -> World {
        let mut data = b"LD\0\x03".to_vec();
        for n in [32_u32, 16, 0, 0, 0] {
            data.extend(n.to_le_bytes());
        }
        let mut water = Vec::new();
        for y in 0..16 {
            for x in 0..32 {
                let (ground, liquid) = heights(x, y);
                data.extend(ground.to_le_bytes());
                water.extend(liquid.to_le_bytes());
            }
        }
        data.extend([0; 3 * 32 * 16 + 4]);
        data.extend(water);
        let mut world = World::new(Land::parse(&data, None).unwrap(), 12);
        world.spawn(VIEWER, Pos { x: 1, y: 4 }).unwrap();
        world.spawn(Player(1), Pos { x: 15, y: 4 }).unwrap();
        world
    }

    #[test]
    fn shared_edges_and_triangle_planes_match_the_surface_mesh() {
        let w = world(|x, y| match (x, y) {
            (7, 4) => (9 * 256, 0),
            (7, 5) => (6 * 256, 10 * 256),
            (6, 5) => (11 * 256, 0),
            _ => (FLAT, 0),
        });
        let west = Heightfield::new(&w, VIEWER, [6, 4, 7, 5]);
        let east = Heightfield::new(&w, VIEWER, [7, 2, 12, 6]);
        assert_eq!(west.sample([6., 4.]), 8.);
        assert_eq!(west.sample([6.5, 4.5]), 9.);
        assert_eq!(west.sample([6.75, 4.25]), 9.);
        assert_eq!(west.sample([6.25, 4.75]), 10.);
        for y in [4., 4.25, 4.75, 5.] {
            assert_eq!(west.sample([7., y]), east.sample([7., y]));
        }
        assert_eq!(west.sample([7., 5.]), 10.);
        assert_eq!(west.sample([8., 6.]), 10.);
    }

    #[test]
    fn unknown_cliffs_and_water_do_not_move_visible_edges() {
        let mut w = world(|x, _| match x {
            12 => (8191, 0),
            13 => (0, 4096),
            _ => (9 * 256, 0),
        });
        w.enable_fog().unwrap();
        let near = Heightfield::new(&w, VIEWER, [11, 3, 14, 6]);
        let far = Heightfield::new(&w, Player(1), [11, 3, 14, 6]);
        assert_eq!(near.sample([11.5, 4.5]), 9.);
        assert_eq!(near.sample([12., 4.]), 9.);
        assert_eq!(near.sample([13., 4.]), 8.);
        assert_eq!(far.sample([12., 4.]), 8191. / 256.);
        assert_eq!(far.sample([13., 4.]), 16.);
    }

    #[test]
    fn outer_corners_and_empty_caches_are_well_defined() {
        let w = world(|_, _| (2049, 0));
        for bounds in [[0, 0, 32, 16], [32, 16, 32, 16], [33, 17, 20, 10]] {
            let field = Heightfield::new(&w, VIEWER, bounds);
            assert_eq!(field.sample([32., 16.]), 2049. / 256.);
        }
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_bridge_deck_is_flat_and_hidden_from_the_enemy() -> crate::Result<()> {
        let data = crate::Archive::open(std::path::Path::new(&std::env::var("MOON_WD")?))?;
        let (_, land) = data.mission("!ds_edmission3")?;
        let height = f32::from(land.bridge(22, 197).unwrap().height) / 256.;
        let mut w = World::new(land, 12);
        w.spawn(VIEWER, Pos { x: 22, y: 197 })?;
        w.spawn(Player(1), Pos { x: 135, y: 97 })?;
        w.enable_fog()?;
        let bounds = [22, 197, 23, 198];
        let visible = Heightfield::new(&w, VIEWER, bounds);
        let hidden = Heightfield::new(&w, Player(1), bounds);
        assert_eq!(visible.corners, [height; 4]);
        assert_eq!(visible.sample([22.5, 197.5]), height);
        assert_eq!(hidden.corners, [8.; 4]);
        Ok(())
    }
}
