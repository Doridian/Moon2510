//! Surface lighting for dry atlas tiles. Terrain heights live at shared grid
//! points, so the normal at a corner must be independent of the tile drawing it.
use crate::display::light::Light;
use moon2510::world::{Player, Pos, World};

/// Multipliers in texture corner order, clockwise from the northwest.
pub(super) fn corners(w: &World, player: Player, at: Pos, light: Light) -> [f32; 4] {
    let land = w.land();
    let b = land.border();
    let fog = w.fog_enabled();
    let sample = |dx, dy| {
        let x = at.x.checked_add_signed(dx)?;
        let y = at.y.checked_add_signed(dy)?;
        // Static heights remain known in explored cells. Never use a height
        // from beyond the fog edge to shade the last visible strip of land.
        if !(b..land.width() - b).contains(&x)
            || !(b..land.height() - b).contains(&y)
            || fog && !w.explored(player, Pos { x, y })
        {
            return None;
        }
        let p = land.point(x, y)?;
        (p.height >= p.water).then_some(f32::from(p.height))
    };

    // Read each of the twelve points at most once for all four normals.
    let nw = sample(0, 0);
    if nw.is_none() {
        return [1.; 4];
    }
    let ne = sample(1, 0);
    let se = sample(1, 1);
    let sw = sample(0, 1);
    let shade = |center: Option<f32>, [west, east, north, south]: [Option<f32>; 4]| {
        let Some(z) = center else { return 1. };
        let dx = east.unwrap_or(z) - west.unwrap_or(z);
        let dy = south.unwrap_or(z) - north.unwrap_or(z);
        if dx == 0. && dy == 0. {
            return 1.;
        }
        // terrain.cpp uses (west - east, north - south, 256) at each
        // corner. Subtract flat-ground exposure since the scene already
        // applies the sky tint, and soften the contrast in moonlight.
        let [x, y, up] = light.direction;
        let length = (dx * dx + dy * dy + 256. * 256.).sqrt();
        let exposure = ((256. * up - dx * x - dy * y) / length).clamp(0., 1.);
        (1. + 0.30 * light.sun[1] * (exposure - up)).clamp(0.80, 1.20)
    };
    [
        shade(nw, [sample(-1, 0), ne, sample(0, -1), sw]),
        shade(ne, [nw, sample(2, 0), sample(1, -1), se]),
        shade(se, [sw, sample(2, 1), ne, sample(1, 2)]),
        shade(sw, [sample(-1, 1), se, nw, sample(0, 2)]),
    ]
}

#[cfg(test)]
mod tests {
    use super::*;
    use moon2510::land::Land;

    const VIEWER: Player = Player(0);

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

    #[test]
    fn a_ramp_follows_the_light_and_weakens_at_night() {
        let w = terrain(0, |x, _| 64 * x, 0);
        let at = Pos { x: 5, y: 8 };
        let east = Light {
            direction: [0.8, 0., 0.6],
            ..Light::default()
        };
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
    }
}
