use super::{CLIFF, Canvas, Land, Layer, Minimap, Player, Pos, World};

fn ridge(cells: &[(usize, usize)]) -> crate::Result<World> {
    // A 256-wide map samples every fourth tile. Paint solid rock at
    // all four corners of each specified cell to get one-tile cliffs.
    const AREA: usize = 256 * 32;
    let mut bytes = vec![0; 32 + 7 * AREA + 4];
    bytes[..4].copy_from_slice(&256u32.to_le_bytes());
    bytes[4] = 32;
    for &(x, y) in cells {
        let i = 32 + 3 * AREA + 256 * y + x;
        for offset in [0, 1, 256, 257] {
            bytes[i + offset] = 1;
        }
    }
    let mut world = World::new(Land::parse(&bytes, None)?, 12);
    world.spawn(Player(0), Pos { x: 2, y: 6 })?;
    Ok(world)
}

fn cliff_rects(c: &Canvas) -> Vec<[f32; 4]> {
    let color = [16, 8, 0].map(|shift| ((CLIFF >> shift) & 255u32) as f32 / 255.);
    c.vertices
        .as_chunks::<6>()
        .0
        .iter()
        .filter(|q| q[0].color[..3] == color)
        .map(|q| {
            let [x, y] = q[0].pos;
            let [u, v] = q[2].pos;
            [
                (1. + x) * c.w * 0.5,
                (1. - y) * c.h * 0.5,
                (1. + u) * c.w * 0.5,
                (1. - v) * c.h * 0.5,
            ]
        })
        .collect()
}

#[test]
fn narrow_cliff_between_ground_samples_keeps_its_horizontal_extent() -> crate::Result<()> {
    let w = ridge(&[(5, 6), (6, 6)])?;
    assert!(w.standable(Pos { x: 4, y: 4 }));
    assert!(!w.standable(Pos { x: 5, y: 6 }));
    let mut c = Canvas::new(1200, 740);
    let map = Minimap::new(&c, w.land());
    map.terrain(&mut c, &w, Player(0), Layer::Surface);
    let runs = cliff_rects(&c);
    assert_eq!(runs.len(), 1);
    let [left, top, right, bottom] = runs[0];
    assert!((left - (map.x + 5. * map.scale)).abs() < 0.001);
    assert!((right - (map.x + 7. * map.scale)).abs() < 0.001);
    let [_, y] = map.center(Pos { x: 5, y: 6 });
    assert!((top..bottom).contains(&y));
    assert!((bottom - top - 1.).abs() < 0.001);
    Ok(())
}

#[test]
fn single_cliff_tiles_stay_visible_and_clipped_to_their_sample() -> crate::Result<()> {
    let w = ridge(&[(4, 4), (7, 7)])?;
    for (width, height) in [(800, 500), (1200, 740), (2400, 1480)] {
        let mut c = Canvas::new(width, height);
        let map = Minimap::new(&c, w.land());
        map.terrain(&mut c, &w, Player(0), Layer::Surface);
        let runs = cliff_rects(&c);
        assert_eq!(runs.len(), 2);
        let size = map.scale.max(1. / c.scale);
        for tile in [4, 7] {
            let [x, y] = map.center(Pos { x: tile, y: tile });
            assert!(
                runs.iter()
                    .any(|&[l, t, r, b]| (l..r).contains(&x) && (t..b).contains(&y))
            );
        }
        for [left, top, right, bottom] in runs {
            for (lo, hi, start) in [(left, right, map.x), (top, bottom, map.y)] {
                assert!((hi - lo - size).abs() < 0.001);
                assert!(lo >= start + 4. * map.scale - 0.001);
                assert!(hi <= start + 8. * map.scale + 0.001);
            }
        }
    }
    Ok(())
}
