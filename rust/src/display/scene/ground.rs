//! Dry ground without an installed atlas. A corner has the same four
//! incident cells in the same order whichever tile is being drawn.
use super::{Canvas, Player, Pos, Vertex, World};
use crate::display::light::Light;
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

fn corner(cells: [Option<Point>; 4], light: Light) -> [f32; 3] {
    let mut sum = [0u16; 3];
    let mut count = 0;
    for p in cells.into_iter().flatten() {
        let color = SOIL[usize::from(p.terrain & 7)];
        for (channel, value) in sum.iter_mut().zip(color) {
            *channel += u16::from(value);
        }
        count += 1;
    }

    // Both endpoints must be known dry ground. Missing heights at a
    // shoreline or sight boundary must not produce a fictitious slope.
    let [nw, ne, sw, se] = cells;
    let rise = |a: Option<Point>, b: Option<Point>| match (a, b) {
        (Some(a), Some(b)) => f32::from(b.height) - f32::from(a.height),
        _ => 0.,
    };
    let dx = rise(nw, ne) + rise(sw, se);
    let dy = rise(nw, sw) + rise(ne, se);
    let [x, y, _] = light.direction;
    let shade = 1. - ((x * dx + y * dy) / 2048.).clamp(-0.25, 0.25) * light.sun[1];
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
    let corners = [
        [sample(-1, -1), n, west, center],
        [n, sample(1, -1), center, e],
        [center, e, s, sample(1, 1)],
        [west, center, sample(-1, 1), s],
    ]
    .map(|cells| corner(cells, c.placements.light));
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

#[cfg(test)]
mod tests {
    use super::*;
    use moon2510::land::Land;

    const VIEWER: Player = Player(0);

    fn samples(w: &World, at: Pos, size: f32) -> Vec<([f32; 2], [f32; 4])> {
        let mut c = Canvas::new(1200, 740);
        draw(&mut c, w, VIEWER, at, [37., 68.], size);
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
}
