//! Dry ground and cliff faces. Fallback soil blends the same four
//! incident cells in the same order whichever tile is being drawn.
use super::{Canvas, Player, Pos, Vertex, World};
use moon2510::land::Point;

const SOIL: [[u8; 3]; 8] = [
    [132, 116, 83],
    [130, 141, 146], // high slate
    [92, 107, 118],
    [126, 112, 71], // dry scrub
    [51, 86, 60],   // forest
    [170, 133, 76], // sandy bank
    [108, 91, 66],
    [107, 128, 80], // sage
];

fn corner(cells: [Option<Point>; 4], shade: f32) -> [f32; 3] {
    let mut sum = [0u16; 3];
    let mut count = 0;
    for p in cells.into_iter().flatten() {
        let color = SOIL[usize::from(p.terrain & 7)];
        for (channel, value) in sum.iter_mut().zip(color) {
            *channel += u16::from(value);
        }
        count += 1;
    }

    sum.map(|v| f32::from(v) * shade / (255. * count as f32))
}

// Negative U values below -1 distinguish generated surfaces from plain
// colors and installed atlas tiles in the shared vertex buffer.
pub(super) fn vertex(c: &mut Canvas, at: Pos, [x, y]: [f32; 2], [u, v]: [f32; 2], color: [f32; 4]) {
    c.vertices.push(Vertex {
        pos: [2. * x / c.w - 1., 1. - 2. * y / c.h],
        color,
        uv: [-2. - (f32::from(at.x) + u), f32::from(at.y) + v],
    });
}

pub(super) fn draw(
    c: &mut Canvas,
    w: &World,
    player: Player,
    at: Pos,
    [left, top]: [f32; 2],
    size: f32,
    shade: [f32; 4],
) {
    let land = w.land();
    let border = land.border();
    let sample = |dx, dy| {
        let x = at.x.checked_add_signed(dx)?;
        let y = at.y.checked_add_signed(dy)?;
        if !(border..land.width() - border).contains(&x)
            || !(border..land.height() - border).contains(&y)
            || w.fog_enabled() && !w.explored(player, Pos { x, y })
            || land.bridge(x, y).is_some()
        {
            return None;
        }
        let p = land.point(x, y)?;
        (p.height >= p.water).then_some(p)
    };
    let Some(here) = sample(0, 0) else { return };
    let [n, e, s, west] = [sample(0, -1), sample(1, 0), sample(0, 1), sample(-1, 0)];
    let center = Some(here);
    let cells = [
        [sample(-1, -1), n, west, center],
        [n, sample(1, -1), center, e],
        [center, e, s, sample(1, 1)],
        [west, center, sample(-1, 1), s],
    ];
    let corners: [_; 4] = std::array::from_fn(|i| corner(cells[i], shade[i]));
    // The mean reproduces a bilinear sample at the center. Painting
    // the raw tile kind there would draw a cross on narrow banks.
    let middle = std::array::from_fn(|i| corners.iter().map(|rgb| rgb[i]).sum::<f32>() * 0.25);
    let points = [
        (0., 0., corners[0]),
        (1., 0., corners[1]),
        (1., 1., corners[2]),
        (0., 1., corners[3]),
        (0.5, 0.5, middle),
    ];
    for i in [0, 1, 4, 1, 2, 4, 2, 3, 4, 3, 0, 4] {
        let (u, v, [r, g, b]) = points[i];
        let x = left + u * size;
        let y = top + v * size;
        vertex(c, at, [x, y], [u, v], [r, g, b, 1.]);
    }
}

// Called only for dry interior ground after the bridge and water passes
// have been ruled out. Both installed and fallback textures show through.
pub(super) fn cliff(
    c: &mut Canvas,
    w: &World,
    player: Player,
    at @ Pos { x, y }: Pos,
    [left, top]: [f32; 2],
    size: f32,
) {
    // A known anchor alone cannot disclose the other three corners used
    // by the simulation. Use the same knowledge as Terrain::known_cell.
    if x + 1 >= w.land().width()
        || y + 1 >= w.land().height()
        || w.fog_enabled()
            && [(x, y), (x + 1, y), (x + 1, y + 1), (x, y + 1)]
                .into_iter()
                .any(|(x, y)| !w.explored(player, Pos { x, y }))
        || w.standable(at)
    {
        return;
    }

    // Break up continuous ridges with short, overlapping strata. Vary
    // the silhouette by cell without sampling unobserved neighbours.
    let mut seed = u32::from(x) * 193 + u32::from(y) * 997;
    let mut noise = || {
        seed = seed.wrapping_mul(1_664_525).wrapping_add(1_013_904_223);
        (seed >> 24) as f32 / 255.
    };
    let point = |u: f32, v: f32| [left + u * size, top + v * size];
    let start = c.vertices.len();
    let count = if size < 16. { 2 } else { 5 };
    for i in 0..count {
        let (u, v, r, h) = match i {
            0 => (0.35 + noise() * 0.28, 0.51, 0.34, 0.39),
            1 => (0.68 + noise() * 0.06, 0.55 + noise() * 0.18, 0.25, 0.26),
            2 => (0.21, 0.43 + noise() * 0.34, 0.2, 0.18),
            3 => (0.28 + noise() * 0.45, 0.81 + noise() * 0.06, 0.15, 0.11),
            _ => (0.82, 0.21 + noise() * 0.1, 0.11, 0.09),
        };
        let west = point(u - r, v + h * (noise() - 0.5));
        let east = point(u + r, v + h * (noise() - 0.5));
        let peak = point(u - r * noise() * 0.6, v - h * (0.67 + noise() * 0.32));
        let edge = point(u + r * (0.2 + noise() * 0.55), v - h * 0.61);
        let ridge = point(u + r * (noise() - 0.5), v - h * 0.13);
        let toe = point(u + r * 0.62, v + h * 0.59);
        let foot = point(u - r * 0.5, v + h * (0.48 + noise() * 0.35));
        c.tri(west, peak, ridge, 0xc6bba3);
        c.tri(peak, edge, ridge, 0xa39887);
        c.tri(edge, east, ridge, 0x6f695c);
        c.tri(west, ridge, foot, 0x605949);
        c.tri(foot, ridge, toe, 0x403c39);
        c.tri(ridge, east, toe, 0x29282a);
        c.tri(foot, toe, point(u + r * 0.2, v + h), 0x211e1a);
        if size >= 16. {
            c.tri(west, peak, [peak[0], peak[1] + size * h * 0.12], 0xe6d9bc);
        }
    }
    for v in &mut c.vertices[start..] {
        v.color[3] = 0.73;
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use moon2510::land::Land;

    const VIEWER: Player = Player(0);

    fn samples(w: &World, at: Pos, size: f32) -> Vec<([f32; 2], [f32; 4])> {
        let mut c = Canvas::new(1200, 740);
        let shade = super::super::relief::Relief::new(w, VIEWER, c.placements.light).corners(at);
        draw(&mut c, w, VIEWER, at, [37., 68.], size, shade);
        c.vertices.into_iter().map(|v| (v.uv, v.color)).collect()
    }

    #[test]
    fn arena_edges_match_in_color_and_map_coordinates_at_every_zoom() -> crate::Result<()> {
        let mut w = World::new(Land::arena(), 12);
        w.spawn(VIEWER, Pos { x: 0, y: 0 })?;
        let before = w.snapshot();
        let mut shared = std::collections::BTreeMap::new();
        for y in 0..w.land().height() {
            for x in 0..w.land().width() {
                let at = Pos { x, y };
                let tile = samples(&w, at, 72.);
                assert_eq!(tile, samples(&w, at, 8.));
                if !w.standable(at) {
                    assert!(tile.is_empty());
                    continue;
                }
                assert_eq!(tile.len(), 12);
                let fan = tile.as_chunks::<3>().0;
                for (i, (dx, dy)) in [(0, 0), (1, 0), (1, 1), (0, 1)].into_iter().enumerate() {
                    let key = (x + dx, y + dy);
                    let (uv, color) = fan[i][0];
                    assert_eq!(uv, [-2. - f32::from(key.0), f32::from(key.1)]);
                    assert_eq!(fan[i][1], fan[(i + 1) % 4][0]);
                    assert_eq!(fan[i][2], fan[0][2]);
                    assert_eq!(*shared.entry(key).or_insert(color), color);
                }
                for ch in 0..3 {
                    let mean = fan.iter().map(|tri| tri[0].1[ch]).sum::<f32>() * 0.25;
                    assert_eq!(fan[0][2].1[ch], mean);
                }
            }
        }
        assert_eq!(w.snapshot(), before);
        Ok(())
    }

    fn ridge(fog: bool, steep: bool) -> crate::Result<World> {
        let mut bytes = b"LD\0\x03".to_vec();
        for n in [32u32, 16, 0, 0, 0] {
            bytes.extend(n.to_le_bytes());
        }
        let high = |i: usize| steep && i % 32 >= 12;
        for i in 0..512 {
            bytes.extend(if high(i) { 4096u16 } else { 2048u16 }.to_le_bytes());
        }
        bytes.extend([0; 512]);
        bytes.extend((0..512).map(|i| if high(i) { 1 } else { 4 }));
        bytes.extend([0; 3 * 512 + 4]);
        let mut w = World::new(Land::parse(&bytes, None)?, 12);
        w.spawn(VIEWER, Pos { x: 1, y: 4 })?;
        if fog {
            w.enable_fog()?;
        }
        Ok(w)
    }

    #[test]
    fn hidden_rock_and_height_do_not_change_the_last_known_tile() -> crate::Result<()> {
        let edge = Pos { x: 11, y: 4 };
        let flat = ridge(true, false)?;
        let cliff = ridge(true, true)?;
        let known = samples(&cliff, edge, 32.);
        assert_eq!(known.len(), 12);
        assert_eq!(known, samples(&flat, edge, 32.));
        assert!(samples(&cliff, Pos { x: 12, y: 4 }, 32.).is_empty());
        assert_ne!(known, samples(&ridge(false, true)?, edge, 32.));
        Ok(())
    }

    fn ledge(w: &World, at: Pos, size: f32) -> Vec<([f32; 2], [f32; 4])> {
        let mut c = Canvas::new(1200, 740);
        cliff(&mut c, w, VIEWER, at, [600., 370.], size);
        c.vertices.into_iter().map(|v| (v.pos, v.color)).collect()
    }

    #[test]
    fn a_cliff_appears_only_after_scouting_its_far_corners() -> crate::Result<()> {
        use moon2510::world::Command;
        let edge = Pos { x: 11, y: 4 };
        let rock = Pos { x: 12, y: 4 };
        let start = Pos { x: 1, y: 4 };
        let mut w = ridge(false, true)?;
        let unit = w.unit_at(start).unwrap().id();
        w.spawn(Player(1), Pos { x: 1, y: 14 })?;
        w.enable_fog()?;
        assert!(w.visible(VIEWER, edge) && !w.explored(VIEWER, rock));
        let flat = ridge(true, false)?;
        let known = ridge(false, true)?;
        for size in [8., 32.] {
            assert_eq!(ledge(&w, edge, size), ledge(&flat, edge, size));
            assert!(ledge(&w, edge, size).is_empty());
        }
        for to in [Pos { x: 6, y: 4 }, start] {
            w.issue(VIEWER, Command::Move { unit, to })?;
            for _ in 0..6 {
                w.step()?;
            }
            assert_eq!(w.visible(VIEWER, rock), to != start);
            for at in [edge, rock] {
                for size in [8., 32.] {
                    let face = ledge(&w, at, size);
                    assert_eq!(face, ledge(&known, at, size));
                    assert!(!face.is_empty());
                    for ([x, y], _) in face {
                        assert!((0.0..=2. * size / 1200. + 1e-6).contains(&x));
                        assert!((0.0..=2. * size / 740. + 1e-6).contains(&-y));
                    }
                }
            }
        }
        Ok(())
    }

    #[test]
    fn synthetic_arena_rocks_remain_walkable_without_cliff_art() {
        let w = World::new(Land::arena(), 12);
        for y in 0..w.land().height() {
            for x in 0..w.land().width() {
                let at = Pos { x, y };
                let p = w.land().point(x, y).unwrap();
                if p.height >= p.water {
                    assert!(w.standable(at));
                    assert!(ledge(&w, at, 32.).is_empty());
                }
            }
        }
    }
}
