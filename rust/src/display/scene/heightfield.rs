//! Surface corners shared by the visible tiles. Like src/terrain.cpp,
//! one tile is 256 height units and the default plane is at eight tiles.
use super::Visibility;
use moon2510::world::{Player, Pos, World};

const FLAT: u16 = 0x800;
const RISE: u16 = 64;
// Beyond this distance even sea level reaches the default fog plane.
const REACH: u16 = FLAT / RISE;

pub(super) struct Heightfield {
    origin: [f32; 2],
    cols: usize,
    rows: usize,
    corners: Vec<f32>,
}

fn known_corners(world: &World, player: Player, [left, top, right, bottom]: [u16; 4]) -> Vec<f32> {
    let land = world.land();
    let cols = usize::from(right - left) + 1;
    let rows = usize::from(bottom - top) + 1;
    let mut corners = vec![f32::INFINITY; cols * rows];
    let b = land.border();
    let known = |x, y| {
        (b..land.width() - b).contains(&x)
            && (b..land.height() - b).contains(&y)
            && Visibility::at(world, player, Pos { x, y }) != Visibility::Unseen
    };
    let mut paint = |x: u16, y: u16, height: u16| {
        for v in y.max(top)..=(y + 1).min(bottom) {
            for u in x.max(left)..=(x + 1).min(right) {
                corners[usize::from(v - top) * cols + usize::from(u - left)] =
                    f32::from(height) / 256.;
            }
        }
    };
    // Row-major overwrites give each corner its own point, falling back
    // to west, north, then northwest. Each tile needs one visibility check.
    for y in top.saturating_sub(1)..=bottom {
        for x in left.saturating_sub(1)..=right {
            if known(x, y)
                && let Some(p) = land.point(x, y)
            {
                paint(x, y, p.height.max(p.water));
            }
        }
    }
    // A bridge is a whole tile. Known decks override all touching corners.
    for deck in land.bridges() {
        if deck.x + 1 >= left
            && deck.x <= right
            && deck.y + 1 >= top
            && deck.y <= bottom
            && known(deck.x, deck.y)
        {
            paint(deck.x, deck.y, deck.height);
        }
    }
    corners
}

// An abrupt rise to the default fog plane can hide visible low ground.
// Two sweeps compute the lowest known height plus a quarter tile per grid
// step (Manhattan distance), without a neighbour search at every corner.
fn limit_rise(heights: &mut [f32], cols: usize) {
    let rise = f32::from(RISE) / 256.;
    for i in 0..heights.len() {
        if i >= cols {
            heights[i] = heights[i].min(heights[i - cols] + rise);
        }
        if !i.is_multiple_of(cols) {
            heights[i] = heights[i].min(heights[i - 1] + rise);
        }
    }
    for i in (0..heights.len()).rev() {
        if i + cols < heights.len() {
            heights[i] = heights[i].min(heights[i + cols] + rise);
        }
        if !(i + 1).is_multiple_of(cols) {
            heights[i] = heights[i].min(heights[i + 1] + rise);
        }
    }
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
        let mut corners = known_corners(world, player, [left, top, right, bottom]);
        if corners.contains(&f32::INFINITY) {
            // Include all possible sources even at the edge of the view.
            let x = left.saturating_sub(REACH);
            let y = top.saturating_sub(REACH);
            let end_x = (right + REACH).min(land.width());
            let end_y = (bottom + REACH).min(land.height());
            let stride = usize::from(end_x - x) + 1;
            let start = usize::from(top - y) * stride + usize::from(left - x);
            let flat = f32::from(FLAT) / 256.;
            let mut ceiling = known_corners(world, player, [x, y, end_x, end_y]);
            if ceiling.iter().any(|&z| z < flat) {
                limit_rise(&mut ceiling, stride);
            }
            for (i, z) in corners.iter_mut().enumerate() {
                if *z == f32::INFINITY {
                    *z = flat.min(ceiling[start + i / cols * stride + i % cols]);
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
    fn low_ground_at_the_fog_edge_stays_pickable_without_reading_hidden_heights() {
        use super::super::{Camera, Canvas};
        let c = Canvas::new(1200, 740);
        let tile = Pos { x: 11, y: 4 };
        let make = |hidden| {
            let mut w = world(|x, _| (if x >= 13 { hidden } else { 4 * 256 }, 0));
            w.enable_fog().unwrap();
            assert!(w.visible(VIEWER, tile));
            assert!(!w.explored(VIEWER, Pos { x: 13, y: 4 }));
            w
        };
        let low = make(4 * 256);
        let high = make(15 * 256);
        let field = |w| Heightfield::new(w, VIEWER, [0, 0, 32, 16]);
        let surface = field(&low);
        assert_eq!(surface.corners, field(&high).corners);
        assert_eq!(surface.sample([12., 4.]), 4.);
        assert_eq!(surface.sample([13., 4.]), 4.25);
        // The right-hand cache has no visible tiles. Its shared edge must
        // still match the left-hand cache and the full view.
        for bounds in [[8, 3, 14, 6], [14, 3, 18, 6]] {
            let part = Heightfield::new(&low, VIEWER, bounds);
            for y in [3., 4., 4.5, 6.] {
                assert_eq!(part.sample([14., y]), surface.sample([14., y]));
            }
        }
        for w in [&low, &high] {
            let mut camera = Camera::new(w, VIEWER);
            camera.perspective = true;
            camera.yaw = std::f32::consts::FRAC_PI_2;
            camera.focus = [11.5, 4.5];
            for zoom in [0.4, 1., 5.] {
                camera.zoom = zoom;
                let view = camera.view(&c, w);
                assert_eq!(view.pick(&c, w, view.center(tile)), Some(tile));
            }
        }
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
