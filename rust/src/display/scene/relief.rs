//! Surface lighting for dry ground and atlas tiles. Terrain heights live at shared grid
//! points, so the normal at a corner must be independent of the tile drawing it.
use crate::display::light::Light;
use moon2510::world::{Player, Pos, World};

const REACH: usize = 6;
const MAX_HEIGHT: f32 = 8191.; // 13-bit surface heights in the level file

#[derive(Clone, Copy)]
struct Step {
    dx: i16,
    dy: i16,
    rise: f32,
    weight: f32,
}

// Like terrain.cpp, walk towards the sun one grid point at a time along
// the longer axis. Bound the work at low sun angles and soften the last
// shadowed corners rather than cutting a hard line six tiles away.
fn ray([x, y, up]: [f32; 3]) -> Option<[Step; REACH]> {
    let major = x.abs().max(y.abs());
    if major == 0. || up <= 0. {
        return None;
    }
    Some(std::array::from_fn(|i| {
        let distance = (i + 1) as f32 / major;
        Step {
            dx: (distance * x).round() as i16,
            dy: (distance * y).round() as i16,
            rise: distance * up * 256.,
            weight: (REACH - i) as f32 / REACH as f32,
        }
    }))
}

/// Corner brightness for a single surface frame and viewer.
pub(super) struct Relief<'a> {
    world: &'a World,
    player: Player,
    light: Light,
    ray: Option<[Step; REACH]>,
    // The board traverses tiles row by row. Each column needs only two
    // rows, tagged by absolute y so gaps in the atlas cannot reuse a value.
    columns: Vec<[Option<(u16, f32)>; 2]>,
}

impl<'a> Relief<'a> {
    pub(super) fn new(world: &'a World, player: Player, light: Light) -> Self {
        Self {
            world,
            player,
            light,
            ray: ray(light.direction),
            columns: vec![[None; 2]; usize::from(world.land().width())],
        }
    }

    fn sample(&self, at: Pos, dx: i16, dy: i16) -> Option<f32> {
        let land = self.world.land();
        let b = land.border();
        let x = at.x.checked_add_signed(dx)?;
        let y = at.y.checked_add_signed(dy)?;
        // Static heights remain known in explored cells. Never use a height
        // from beyond the fog edge to shade the last visible strip of land.
        if !(b..land.width() - b).contains(&x)
            || !(b..land.height() - b).contains(&y)
            || land.bridge(x, y).is_some()
            || self.world.fog_enabled() && !self.world.explored(self.player, Pos { x, y })
        {
            return None;
        }
        let p = land.point(x, y)?;
        (p.height >= p.water).then_some(f32::from(p.height))
    }

    fn sunlight(&self, at: Pos, z: f32) -> f32 {
        let Some(steps) = &self.ray else { return 1. };
        let mut shade = 0.0_f32;
        for step in steps {
            if shade >= step.weight || z + step.rise >= MAX_HEIGHT {
                break;
            }
            // A ray stops at the first missing or submerged point. A ridge
            // behind an unknown gap must not cast a shadow across the gap.
            let Some(height) = self.sample(at, step.dx, step.dy) else {
                break;
            };
            let above = height - z - step.rise;
            shade = shade.max(step.weight * (above / 64.).clamp(0., 1.));
        }
        1. - shade
    }

    fn corner(&mut self, at: Pos) -> Option<f32> {
        let column = usize::from(at.x);
        let row = usize::from(at.y & 1);
        if let Some((y, value)) = self.columns.get(column)?[row]
            && y == at.y
        {
            return Some(value);
        }
        let z = self.sample(at, 0, 0)?;
        let height = |dx, dy| self.sample(at, dx, dy).unwrap_or(z);
        let dx = height(1, 0) - height(-1, 0);
        let dy = height(0, 1) - height(0, -1);
        // The sun illuminates the local normal only where no higher ground
        // blocks it. Keep the ambient sky tint applied by View::terrain.
        let [x, y, up] = self.light.direction;
        let length = (dx * dx + dy * dy + 256. * 256.).sqrt();
        let exposure = ((256. * up - dx * x - dy * y) / length).clamp(0., 1.);
        let direct = exposure * self.sunlight(at, z);
        let value = (1. + 0.30 * self.light.sun[1] * (direct - up)).clamp(0.80, 1.20);
        self.columns[column][row] = Some((at.y, value));
        Some(value)
    }

    /// Multipliers in texture corner order, clockwise from the northwest.
    pub(super) fn corners(&mut self, at: Pos) -> [f32; 4] {
        let Some(nw) = self.corner(at) else {
            return [1.; 4];
        };
        let Pos { x, y } = at;
        [
            nw,
            self.corner(Pos { x: x + 1, y }).unwrap_or(1.),
            self.corner(Pos { x: x + 1, y: y + 1 }).unwrap_or(1.),
            self.corner(Pos { x, y: y + 1 }).unwrap_or(1.),
        ]
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use moon2510::land::Land;

    const VIEWER: Player = Player(0);

    fn corners(w: &World, player: Player, at: Pos, light: Light) -> [f32; 4] {
        Relief::new(w, player, light).corners(at)
    }

    fn terrain(border: u32, height: impl Fn(u16, u16) -> u16, water: u16) -> World {
        let mut data = b"LD\0\x03".to_vec();
        for n in [32, 16, border, 0, 0] {
            data.extend(n.to_le_bytes());
        }
        for y in 0..16 {
            for x in 0..32 {
                data.extend(height(x, y).to_le_bytes());
            }
        }
        data.extend([0; 3 * 32 * 16 + 4]); // tunnels, terrain, resources and minimap height
        for _ in 0..32 * 16 {
            data.extend(water.to_le_bytes());
        }
        World::new(Land::parse(&data, None).unwrap(), 12)
    }

    fn east() -> Light {
        Light {
            direction: [0.8, 0., 0.6],
            ..Light::default()
        }
    }

    #[test]
    fn the_lee_of_a_ridge_fades_with_distance_and_follows_the_sun() {
        let w = terrain(0, |x, _| if x == 14 { 4096 } else { 2048 }, 0);
        let mut relief = Relief::new(&w, VIEWER, east());
        let mut level = |x| relief.corners(Pos { x, y: 8 })[0];
        let near = level(12);
        let far = level(8);
        assert!(near < far && far < 1.);
        assert_eq!(level(7), 1.);
        // The ground two tiles west of the ridge has a flat local normal.
        let at = Pos { x: 12, y: 8 };
        for direction in [[-0.8, 0., 0.6], [0., 0., 1.], [1., 0., 0.]] {
            let light = Light {
                direction,
                ..east()
            };
            assert_eq!(corners(&w, VIEWER, at, light)[0], 1.);
        }
        let night = Light {
            direction: east().direction,
            ..Light::phase(0)
        };
        let moon = corners(&w, VIEWER, at, night)[0];
        assert!(near < moon && moon < 1.);
    }

    #[test]
    fn the_ray_must_clear_the_slope_and_cannot_cross_water() {
        // With this sun direction the ray gains 192 height units per tile.
        let shade = |peak, gap| {
            let w = terrain(
                0,
                |x, _| match x {
                    10 => gap,
                    12 => peak,
                    _ => 2048,
                },
                1024,
            );
            corners(&w, VIEWER, Pos { x: 8, y: 6 }, east())[0]
        };
        assert_eq!(shade(2048 + 4 * 192 - 1, 2048), 1.);
        assert!(shade(4096, 2048) < 1.);
        assert_eq!(shade(4096, 0), 1.);
    }

    #[test]
    fn diagonal_shadows_share_corners_even_when_rows_are_skipped() {
        let w = terrain(0, |x, y| if (x, y) == (12, 6) { 4096 } else { 2048 }, 0);
        let light = Light {
            direction: [0.5, -0.5, std::f32::consts::FRAC_1_SQRT_2],
            ..Light::default()
        };
        let mut relief = Relief::new(&w, VIEWER, light);
        let mut tile = |x, y| relief.corners(Pos { x, y });
        let shade = tile(9, 7)[2];
        assert!(shade < 1.);
        assert_eq!(tile(10, 7)[3], shade);
        assert_eq!(tile(9, 8)[1], shade);
        assert_eq!(tile(10, 8)[0], shade);
        assert_eq!(tile(10, 12)[0], 1.);
        assert_eq!(tile(10, 8)[0], shade);
    }

    #[test]
    fn a_ramp_follows_the_light_and_weakens_at_night() {
        let w = terrain(0, |x, _| 64 * x, 0);
        let at = Pos { x: 5, y: 8 };
        let east = east();
        let west = Light {
            direction: [-0.8, 0., 0.6],
            ..east
        };
        let night = Light {
            direction: east.direction,
            ..Light::phase(0)
        };
        let dim = corners(&w, VIEWER, at, east);
        let bright = corners(&w, VIEWER, at, west);
        let moon = corners(&w, VIEWER, at, night);
        assert_eq!(dim, [dim[0]; 4]);
        for i in 0..4 {
            assert!(0.8 <= dim[i] && dim[i] < moon[i] && moon[i] < 1.);
            assert!(1. < bright[i] && bright[i] <= 1.2);
        }
    }

    #[test]
    fn adjacent_tiles_agree_at_both_ends_of_every_edge() {
        let w = terrain(0, |x, y| x * x + 2 * y * y + x * y, 0);
        let shade = |x, y| corners(&w, VIEWER, Pos { x, y }, Light::default());
        let [nw, ne, se, sw] = shade(10, 8);
        assert_ne!(nw, se);
        assert_eq!([nw, ne], [shade(10, 7)[3], shade(10, 7)[2]]);
        assert_eq!([ne, se], [shade(11, 8)[0], shade(11, 8)[3]]);
        assert_eq!([sw, se], [shade(10, 9)[0], shade(10, 9)[1]]);
        assert_eq!([nw, sw], [shade(9, 8)[1], shade(9, 8)[2]]);
    }

    #[test]
    fn flat_land_stays_neutral_at_map_edges_borders_and_shores() {
        let edge = terrain(0, |_, _| 2048, 0);
        let border = terrain(1, |x, _| if x == 0 { 8191 } else { 2048 }, 0);
        let shore = terrain(0, |x, _| if x == 0 { 0 } else { 2048 }, 1024);
        let light = Light::phase(64);
        for (w, x, y) in [
            (&edge, 0, 0),
            (&edge, 31, 15),
            (&edge, u16::MAX, u16::MAX),
            (&border, 1, 1),
            (&shore, 1, 4),
            (&shore, 0, 4),
        ] {
            assert_eq!(corners(w, VIEWER, Pos { x, y }, light), [1.; 4]);
        }
    }

    #[test]
    fn an_unexplored_cliff_cannot_cast_a_gradient_into_known_ground() {
        let mut w = terrain(0, |x, _| if x < 12 { 2048 } else { 8191 }, 0);
        w.spawn(VIEWER, Pos { x: 1, y: 4 }).unwrap();
        w.spawn(Player(1), Pos { x: 15, y: 4 }).unwrap();
        w.enable_fog().unwrap();
        let light = Light::default();
        assert!(w.visible(VIEWER, Pos { x: 11, y: 4 }));
        assert!(!w.explored(VIEWER, Pos { x: 12, y: 4 }));
        for x in 10..=12 {
            assert_eq!(corners(&w, VIEWER, Pos { x, y: 4 }, light), [1.; 4]);
        }
        let at = Pos { x: 10, y: 4 };
        assert_ne!(corners(&w, Player(1), at, light), [1.; 4]);
        // Neither of these corners is adjacent to the ridge. Only a ray
        // from the player who explored it should see the obstruction.
        let flat = Pos { x: 8, y: 4 };
        assert_eq!(corners(&w, VIEWER, flat, east()), [1.; 4]);
        assert!(corners(&w, Player(1), flat, east())[0] < 1.);
    }
}
