//! Surface liquid. The surrounding terrain pass applies daylight and fog.
use super::{Canvas, Player, Pos, Vertex, Visibility, World, terrain};
use std::f32::consts::TAU;

mod ripples;

type Color = [f32; 4];

fn depth(w: &World, player: Player, at: Pos, dx: i16, dy: i16) -> Option<u16> {
    let x = at.x.checked_add_signed(dx)?;
    let y = at.y.checked_add_signed(dy)?;
    let land = w.land();
    let b = land.border();
    if !(b..land.width() - b).contains(&x)
        || !(b..land.height() - b).contains(&y)
        || Visibility::at(w, player, Pos { x, y }) == Visibility::Unseen
        || land.bridge(x, y).is_some()
    {
        return None;
    }
    let p = land.point(x, y)?;
    Some(p.water.saturating_sub(p.height))
}

// The same four anchors contribute to a corner from every incident tile.
// Missing observations don't count as dry land, which would invent a bank.
fn shade(depths: [Option<u16>; 4], x: f32, y: f32, lava: bool) -> Color {
    let mut sum = 0;
    let mut count = 0;
    let mut bank = false;
    for d in depths.into_iter().flatten() {
        bank |= d == 0;
        sum += u32::from(d);
        count += 1;
    }
    // Ground types 9 and 10 start at 256 height units. Ease into the
    // abyss color so even much deeper channels keep a little variation.
    let d = sum as f32 / count.max(1) as f32;
    let t = d / (d + 256.) * if bank { 0.28 } else { 1. };
    if lava {
        let glint = (x * 0.83 + y * 1.53).sin() * 0.022 + (x * 1.18 - y * 0.51).cos() * 0.016;
        [0.43 + 0.55 * t + glint, 0.10 + 0.19 * t + glint, 0.045, 1.]
    } else {
        // Keep broad variations in the water color below the frequency
        // of the tile mesh. Fine specular detail comes from the wavelets.
        let swell = (x * 0.47 + y * 0.79 + (y * 0.46).cos()).sin();
        let glint = swell * 0.016 + (x * 0.73 - y * 0.31).cos() * 0.011;
        [
            0.19 - 0.15 * t + glint,
            0.52 - 0.39 * t + glint,
            0.53 - 0.20 * t + glint,
            1.,
        ]
    }
}

fn emit(c: &mut Canvas, [x, y]: [f32; 2], color: Color, uv: [f32; 2]) {
    c.vertices.push(Vertex {
        depth_ratio: 1.,
        pos: [2. * x / c.w - 1., 1. - 2. * y / c.h],
        color,
        uv,
    });
}

// terrain.cpp fades the bed over one tile of depth. Average only the wet
// observations at this corner, so a bank or fog edge cannot brighten it.
fn bed_color(depths: [Option<u16>; 4]) -> Color {
    let mut clear = 0u16;
    let mut wet = 0u16;
    for d in depths.into_iter().flatten().filter(|&d| d != 0) {
        clear += 256u16.saturating_sub(d);
        wet += 1;
    }
    let clarity = f32::from(clear) / f32::from(256 * wet.max(1));
    [0.43, 0.82, 0.96, 0.46 * clarity]
}

fn vertex(c: &mut Canvas, pos: [f32; 2], color: Color) {
    emit(c, pos, color, [-1.; 2]);
}

// A short broken crest. The ends fade out before reaching the next tile.
fn crest(c: &mut Canvas, [x, y]: [f32; 2], [dx, dy]: [f32; 2], width: f32, color: Color) {
    let mut clear = color;
    clear[3] = 0.;
    let (u, v) = if dx.abs() > dy.abs() {
        (0., width)
    } else {
        (width, 0.)
    };
    for sign in [-1., 1.] {
        vertex(c, [x + sign * dx, y + sign * dy], clear);
        vertex(c, [x + u, y + v], color);
        vertex(c, [x - u, y - v], color);
    }
}

#[derive(Clone, Copy)]
enum Bank {
    Water,
    Land,
}

// Split a shore tile into four quadrants. In each, trace a half bank, a
// rounded inlet between two banks, or a cape around a dry diagonal. The
// last case carries the wash between perpendicular banks on adjacent tiles.
fn shore(
    bank: Bank,
    c: &mut Canvas,
    at: Pos,
    [x, y]: [f32; 2],
    size: f32,
    sides: [Option<u16>; 4],
    diagonals: [Option<u16>; 4],
) {
    let across = |d| match bank {
        Bank::Water => d == Some(0),
        Bank::Land => matches!(d, Some(1..)),
    };
    for i in 0..4 {
        let a = across(sides[i]);
        let b = across(sides[(i + 3) % 4]);
        if !a && !b && !across(diagonals[i]) {
            continue;
        }
        // Rotate one northwest quadrant clockwise. Each axis points
        // inwards, so neither side ever paints into another cell.
        let rotate = |u, v| match i {
            0 => [u, v],
            1 => [1. - v, u],
            2 => [1. - u, 1. - v],
            _ => [v, 1. - u],
        };
        let emit = |c: &mut Canvas, [u, v]: [f32; 2], color| {
            super::ground::vertex(c, at, [x + u * size, y + v * size], [u, v], color);
        };
        let sand = |[u, v]: [f32; 2]| {
            let px = f32::from(at.x) + u;
            let py = f32::from(at.y) + v;
            let fleck = (px * 8.17 - py * 7.43).cos();
            let grain = 0.04 * fleck;
            ([0.54 + grain, 0.46 + grain, 0.29, 1.], fleck)
        };
        let section = |t: f32| {
            let s = 1. - t;
            let profile = |d: f32| match (a, b) {
                (true, false) => rotate(0.5 * t, d),
                (false, true) => rotate(d, 0.5 * t),
                (true, true) => rotate(d + (0.5 - d) * s * s, d + (0.5 - d) * t * t),
                (false, false) => rotate(d * s * (1. + t), d * t * (1. + s)),
            };
            // Sample at the dry rim in map space. Width and highlights
            // agree at shared edges, even next to a frozen explored cell.
            let [u, v] = profile(0.);
            let px = f32::from(at.x) + u;
            let py = f32::from(at.y) + v;
            let swell = (px * 3.13 + py * 2.81).sin();
            let (color, fleck) = sand([u, v]);
            let width = 0.145 + swell * 0.036 + fleck * 0.023;
            let grain = 0.04 * fleck;
            let rim = (0., color);
            match bank {
                Bank::Water => [
                    rim,
                    (width * 0.65, [0.39, 0.48, 0.36, 0.76]),
                    (width, [0.72, 0.85, 0.76, 0.48 + 0.18 * fleck]),
                    (width + 0.15, [0.35, 0.72, 0.66, 0.]),
                ],
                // Carry the damp sand over the dry rim. Fade into the
                // local ground texture well before the walkable center.
                Bank::Land => [
                    rim,
                    (width * 0.43, [0.62 + grain, 0.54 + grain, 0.35, 0.74]),
                    (width, [0.73, 0.64, 0.43, 0.37 + 0.12 * swell]),
                    (width + 0.13, [0.7, 0.6, 0.41, 0.]),
                ],
            }
            .map(|(d, color)| (profile(d), color))
        };
        let steps = if a == b { 4 } else { 2 };
        let mut prev = section(0.);
        for j in 1..=steps {
            let next = section(j as f32 / steps as f32);
            if a && b {
                // Match the quarter-tile samples of the two straight
                // banks sharing this corner, including their sand tint.
                let corner = rotate(0., 0.);
                let put = |c: &mut Canvas, uv| emit(c, uv, sand(uv).0);
                let first = prev[0];
                let last = next[0];
                if j == 1 || j == steps {
                    let mid = if j == 1 {
                        rotate(0.25, 0.)
                    } else {
                        rotate(0., 0.25)
                    };
                    put(c, mid);
                    emit(c, first.0, first.1);
                    emit(c, last.0, last.1);
                    put(c, mid);
                    let inner = if j == 1 { last } else { first };
                    emit(c, inner.0, inner.1);
                    put(c, corner);
                } else {
                    put(c, corner);
                    emit(c, first.0, first.1);
                    emit(c, last.0, last.1);
                }
            }
            for k in 0..3 {
                for (pos, color) in [
                    prev[k],
                    next[k],
                    next[k + 1],
                    prev[k],
                    next[k + 1],
                    prev[k + 1],
                ] {
                    emit(c, pos, color);
                }
            }
            prev = next;
        }
    }
}

pub(super) fn beach(
    c: &mut Canvas,
    w: &World,
    player: Player,
    at: Pos,
    origin: [f32; 2],
    size: f32,
) {
    if size < 16. || w.land().is_lava() || depth(w, player, at, 0, 0) != Some(0) {
        return;
    }
    let sample = |(dx, dy)| depth(w, player, at, dx, dy);
    let sides = [(0, -1), (1, 0), (0, 1), (-1, 0)].map(sample);
    let diagonals = [(-1, -1), (1, -1), (1, 1), (-1, 1)].map(sample);
    shore(Bank::Land, c, at, origin, size, sides, diagonals);
}

pub(super) fn draw(
    c: &mut Canvas,
    w: &World,
    player: Player,
    at: Pos,
    [x, y]: [f32; 2],
    size: f32,
    bed: Option<terrain::Corners>,
) {
    let Some(d @ 1..) = depth(w, player, at, 0, 0) else {
        return;
    };
    let lava = w.land().is_lava();
    let sides = [(0, -1), (1, 0), (0, 1), (-1, 0)].map(|(dx, dy)| depth(w, player, at, dx, dy));
    let diagonals =
        [(-1, -1), (1, -1), (1, 1), (-1, 1)].map(|(dx, dy)| depth(w, player, at, dx, dy));
    let samples = |i: usize| [Some(d), sides[i], sides[(i + 3) % 4], diagonals[i]];
    let corners = [0, 1, 2, 3].map(|i| {
        let u = if i == 0 || i == 3 { 0. } else { 1. };
        let v = if i < 2 { 0. } else { 1. };
        let color = shade(samples(i), f32::from(at.x) + u, f32::from(at.y) + v, lava);
        ([u, v], color)
    });
    // Blend over the opaque wave field but below the crests and foam.
    // Both zoom levels use the same shared corner weights and atlas LOD.
    let seabed = |c: &mut Canvas| {
        if let Some(uv) = bed.filter(|_| !lava) {
            let colors = [0, 1, 2, 3].map(|i| bed_color(samples(i)));
            if colors.iter().any(|v| v[3] > 0.) {
                c.textured_cell(x, y, size, uv, colors);
            }
        }
    };

    // Match the C++ 4096-tick loop. Remembered water stays still.
    let visible = w.visible(player, at);
    let fraction = if visible {
        (w.tick() & 4095) as f32 / 4096.
    } else {
        0.
    };
    let screen = |[u, v]: [f32; 2]| [x + u * size, y + v * size];
    // Only the opaque water surface uses two negative map coordinates
    // and carries the animation fraction in the alpha channel.
    let surface = |c: &mut Canvas, ([u, v], mut color): ([f32; 2], Color)| {
        let uv = if lava {
            [-1.; 2]
        } else {
            color[3] = fraction;
            [-2. - (f32::from(at.x) + u), -2. - (f32::from(at.y) + v)]
        };
        emit(c, screen([u, v]), color, uv);
    };
    if size < 16. {
        for i in [0, 1, 2, 0, 2, 3] {
            surface(c, corners[i]);
        }
        seabed(c);
        return;
    }
    let phase = fraction * TAU;
    let px = f32::from(at.x) + 0.5;
    let py = f32::from(at.y) + 0.5;
    let wave = if lava {
        (px * 1.4 + py * 2.2 + phase * 7.).sin()
    } else {
        (px * 0.71 + py * 1.29 + phase * 17.).sin()
    };
    let mut center = shade([Some(d); 4], px, py, lava);
    // A deep center surrounded by four pale corners draws an X in
    // every one-cell channel. Blend the shared samples through the
    // center and leave only the moving highlight local to this cell.
    for (channel, value) in center[..3].iter_mut().enumerate() {
        if lava {
            *value += wave * 0.017;
        } else {
            *value =
                corners.iter().map(|(_, color)| color[channel]).sum::<f32>() * 0.25 + wave * 0.004;
        }
    }
    for i in 0..4 {
        surface(c, corners[i]);
        surface(c, corners[(i + 1) % 4]);
        surface(c, ([0.5; 2], center));
    }

    if !lava {
        seabed(c);
        // Both tiles must see the same strip of open water around a
        // shared edge. At a bank or fog boundary both ends taper locally.
        let links = [(-1, 3, 0, 3), (1, 1, 1, 2)].map(|(dx, side, north, south)| {
            visible
                && [
                    sides[0],
                    sides[2],
                    sides[side],
                    diagonals[north],
                    diagonals[south],
                ]
                .into_iter()
                .all(|d| matches!(d, Some(1..)))
                && at
                    .x
                    .checked_add_signed(dx)
                    .is_some_and(|x| w.visible(player, Pos { x, y: at.y }))
        });
        ripples::draw(c, at, [x, y], size, phase, links);
        shore(Bank::Water, c, at, [x, y], size, sides, diagonals);
        return;
    }

    let key = u32::from(at.x) | u32::from(at.y) << 16;
    let mut bits = (key ^ key.rotate_right(11)).wrapping_mul(0x9e37_79b9);
    let mut sample = || {
        bits = bits.wrapping_mul(1664525).wrapping_add(1013904223);
        (bits >> 16) as f32 / 65536.
    };
    let shine = [1., 0.76, 0.21, 0.85];
    for (i, side) in sides.into_iter().enumerate() {
        if side != Some(0) {
            continue;
        }
        let [a, b] = screen(corners[i].0);
        let [u, v] = screen(corners[(i + 1) % 4].0);
        let (dx, dy) = (u - a, v - b);
        let t = 0.42 + 0.16 * sample();
        let inset = 0.055 + 0.015 * wave;
        crest(
            c,
            [a + dx * t - dy * inset, b + dy * t + dx * inset],
            [dx * 0.4, dy * 0.4],
            (size * 0.025).clamp(0.6, 1.8),
            shine,
        );
    }
    let count = if size >= 46. {
        3
    } else {
        usize::from(sample() > 0.36)
    };
    for i in 0..count {
        let drift = (sample() * TAU + phase * 11.).sin();
        let u = 0.26 + sample() * 0.48 + 0.045 * drift;
        let v = (i as f32 + 0.3 + sample() * 0.4) / count as f32 + 0.035 * wave;
        let mut color = shine;
        color[3] *= 0.36 + 0.19 * drift;
        crest(
            c,
            [x + u * size, y + v * size],
            [
                size * (0.09 + sample() * 0.11),
                size * 0.13 * (sample() - 0.5),
            ],
            (size * 0.012).clamp(0.6, 1.4),
            color,
        );
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use moon2510::{land::Land, world::Command};

    fn lake() -> crate::Result<World> {
        let mut w = World::new(Land::arena(), 4);
        w.spawn(Player(0), Pos { x: 4, y: 3 })?;
        w.spawn(Player(1), Pos { x: 27, y: 7 })?;
        Ok(w)
    }

    #[test]
    fn seabed_fades_with_known_depth_before_the_wave_crests() -> crate::Result<()> {
        let tint = |depth| bed_color([Some(depth); 4])[3];
        assert!(tint(5) > tint(128) && tint(128) > tint(255));
        assert_eq!(tint(256), 0.);
        assert_eq!(tint(1000), 0.);
        assert_eq!(bed_color([None, Some(0), Some(128), None])[3], tint(128));
        let w = lake()?;
        let uv = [[0.1, 0.1], [0.2, 0.1], [0.2, 0.2], [0.1, 0.2]];
        for size in [10., 64.] {
            let paint = |x, bed| {
                let mut c = Canvas::new(1200, 740);
                draw(&mut c, &w, Player(0), Pos { x, y: 3 }, [0., 0.], size, bed);
                c.vertices
                    .into_iter()
                    .map(|v| (v.pos, v.color, v.uv))
                    .collect::<Vec<_>>()
            };
            let plain = paint(11, None);
            let mut textured = paint(11, Some(uv));
            let start = if size < 16. { 6 } else { 12 };
            let left: Vec<_> = textured.drain(start..start + 6).collect();
            assert_eq!(textured, plain);
            assert_eq!(left[0].2, uv[0]);
            assert!(left.iter().all(|v| (0.0..0.5).contains(&v.1[3])));
            let right = paint(12, Some(uv));
            assert_eq!(left[1].1, right[start].1);
            assert_eq!(left[2].1, right[start + 5].1);
        }
        Ok(())
    }

    #[test]
    fn hidden_depth_cannot_change_seabed_coverage() -> crate::Result<()> {
        const AREA: usize = 32 * 16;
        let player = Player(0);
        let at = Pos { x: 12, y: 3 };
        let hidden = Pos { x: 12, y: 4 };
        let render = |neighbor: u16, fog| -> crate::Result<_> {
            let mut bytes = vec![0; 32 + AREA * 7 + 4];
            bytes[0] = 32;
            bytes[4] = 16;
            for (tile, d) in [(at, 96u16), (hidden, neighbor)] {
                let i = 32 + AREA * 5 + 4 + 2 * usize::from(tile.y * 32 + tile.x);
                bytes[i..i + 2].copy_from_slice(&d.to_le_bytes());
            }
            let mut w = World::new(Land::parse(&bytes, None)?, 12);
            w.spawn(player, Pos { x: 4, y: 3 })?;
            if fog {
                w.enable_fog()?;
            }
            assert!(w.visible(player, at));
            assert_eq!(w.visible(player, hidden), !fog);
            let mut c = Canvas::new(1200, 740);
            let uv = [[0.2; 2]; 4];
            draw(&mut c, &w, player, at, [0., 0.], 32., Some(uv));
            let bed: Vec<_> = c
                .vertices
                .iter()
                .filter(|v| v.uv == uv[0])
                .map(|v| v.color)
                .collect();
            assert_eq!(bed.len(), 6);
            Ok(bed)
        };
        assert_eq!(render(8, true)?, render(700, true)?);
        assert_ne!(render(8, false)?, render(700, false)?);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_san_francisco_bay_shallows_use_only_known_atlas_tiles() -> crate::Result<()> {
        use super::super::{Layer, View};
        let dir = std::path::PathBuf::from(std::env::var_os("MOON_WD").ok_or("missing MOON_WD")?);
        let data = crate::Archive::open(&dir)?;
        let (mission, land) = data.mission("San Francisco Bay")?;
        let atlas = terrain::Terrain::load(&data, &land)?;
        let mut w = World::new(land, 12);
        let player = Player(0);
        let at = Pos { x: 102, y: 21 };
        let start = mission.starts().first().ok_or("missing start")?;
        w.spawn(
            player,
            Pos {
                x: start.x,
                y: start.y,
            },
        )?;
        assert!(matches!(depth(&w, player, at, 0, 0), Some(1..=255)));
        let uv = atlas.known_cell(&w, player, at).unwrap();
        let view = View {
            projection: None,
            layer: Layer::Surface,
            x: -64. * f32::from(at.x),
            y: -64. * f32::from(at.y),
            size: 64.,
            minimap: None,
            offsets: Default::default(),
            survivors: Default::default(),
        };
        let draw_tile = |world: &World, art: Option<&terrain::Terrain>| {
            let mut c = Canvas {
                w: 64.,
                h: 64.,
                no_hud: true,
                ..Canvas::new(1200, 740)
            };
            view.terrain(&mut c, world, player, art);
            c.vertices
                .into_iter()
                .filter(|v| v.uv[0] >= 0.)
                .map(|v| v.uv)
                .collect::<Vec<_>>()
        };
        assert_eq!(
            draw_tile(&w, Some(&atlas)),
            [uv[0], uv[1], uv[2], uv[0], uv[2], uv[3]]
        );
        assert!(draw_tile(&w, None).is_empty());
        w.enable_fog()?;
        assert!(!w.explored(player, at));
        assert!(draw_tile(&w, Some(&atlas)).is_empty());
        Ok(())
    }

    #[test]
    fn adjacent_tiles_share_colors_and_low_zoom_uses_just_two_triangles() -> crate::Result<()> {
        let mut w = lake()?;
        w.step()?;
        for size in [10., 16., 60.] {
            let mut a = Canvas::new(1200, 740);
            let mut b = Canvas::new(1200, 740);
            draw(
                &mut a,
                &w,
                Player(0),
                Pos { x: 11, y: 3 },
                [0., 0.],
                size,
                None,
            );
            draw(
                &mut b,
                &w,
                Player(0),
                Pos { x: 12, y: 3 },
                [size, 0.],
                size,
                None,
            );
            if size < 16. {
                assert_eq!(a.vertices.len(), 6);
            }
            let count = if size < 16. { 6 } else { 12 };
            for (tile, x) in [(&a, -13.), (&b, -14.)] {
                let (water, overlays) = tile.vertices.split_at(count);
                assert_eq!(water[0].uv, [x, -5.]);
                assert!(water.iter().all(|v| v.color[3] == 1. / 4096.));
                if size >= 16. {
                    assert!(
                        water
                            .iter()
                            .skip(2)
                            .step_by(3)
                            .all(|v| v.uv == [x - 0.5, -5.5])
                    );
                }
                // Foam, sand and wavelets keep their ordinary alpha.
                assert!(overlays.iter().all(|v| v.uv[1] >= -1.));
            }
            let edge = 2. * size / a.w - 1.;
            let samples = |c: &Canvas| {
                let mut v: Vec<_> = c
                    .vertices
                    .iter()
                    .filter(|v| v.pos[0] == edge)
                    .map(|v| (v.pos[1], v.color, v.uv))
                    .collect();
                v.sort_by(|a, b| a.0.total_cmp(&b.0));
                v.dedup();
                v
            };
            // Two base colors plus a complete wash profile where the
            // northern bank crosses the shared edge at normal zoom.
            assert_eq!(samples(&a).len(), if size < 16. { 2 } else { 6 });
            assert_eq!(samples(&a), samples(&b));
        }
        Ok(())
    }

    #[test]
    fn a_narrow_channel_has_no_dark_center_spot() -> crate::Result<()> {
        let w = lake()?;
        let mut c = Canvas::new(1200, 740);
        draw(
            &mut c,
            &w,
            Player(0),
            Pos { x: 16, y: 5 },
            [0., 0.],
            96.,
            None,
        );
        let fan = c.vertices[..12].as_chunks::<3>().0;
        for ch in 0..3 {
            let mean = fan.iter().map(|tri| tri[0].color[ch]).sum::<f32>() * 0.25;
            assert!((fan[0][2].color[ch] - mean).abs() < 0.0041);
        }
        Ok(())
    }

    #[test]
    fn a_dry_diagonal_rounds_the_corner_and_matches_both_banks() {
        // One dry cell surrounded clockwise by three wet cells.
        // Use logical coordinates. Canvas::new scales a physical 128px
        // window up to the minimum 1200px layout.
        let [mut cape, mut north, mut west] = std::array::from_fn(|_| Canvas {
            w: 128.,
            h: 128.,
            ..Canvas::new(1200, 740)
        });
        let wet = Some(256);
        let dry = Some(0);
        shore(
            Bank::Water,
            &mut cape,
            Pos { x: 4, y: 4 },
            [64., 64.],
            64.,
            [wet; 4],
            [dry, wet, wet, wet],
        );
        shore(
            Bank::Water,
            &mut north,
            Pos { x: 4, y: 3 },
            [64., 0.],
            64.,
            [wet, wet, wet, dry],
            [wet; 4],
        );
        shore(
            Bank::Water,
            &mut west,
            Pos { x: 3, y: 4 },
            [0., 64.],
            64.,
            [dry, wet, wet, wet],
            [wet; 4],
        );
        let edge = |c: &Canvas, axis: usize| {
            let mut v: Vec<_> = c
                .vertices
                .iter()
                .filter(|v| v.pos[axis] == 0.)
                .map(|v| (v.pos[1 - axis], v.color))
                .collect();
            v.sort_by(|a, b| a.0.total_cmp(&b.0));
            v.dedup();
            v
        };
        assert_eq!(edge(&cape, 0).len(), 4);
        assert_eq!(edge(&cape, 1).len(), 4);
        assert_eq!(edge(&cape, 0), edge(&west, 0));
        assert_eq!(edge(&cape, 1), edge(&north, 1));
        assert!(cape.vertices.iter().any(|v| v.pos[0] > 0. && v.pos[1] < 0.));
        assert!(
            cape.vertices
                .iter()
                .all(|v| (0.0..=0.5).contains(&v.pos[0]) && (-0.5..=0.).contains(&v.pos[1]))
        );
    }

    #[test]
    fn sand_blends_into_known_land_without_crossing_the_fog() -> crate::Result<()> {
        let mut w = lake()?;
        let viewer = Player(0);
        let mut c = Canvas {
            w: 128.,
            h: 128.,
            ..Canvas::new(1200, 740)
        };
        // The inlet at x=10 and straight bank at x=11 meet at a tile edge.
        for x in [10, 11] {
            c.vertices.clear();
            let dry = Pos { x, y: 2 };
            let wet = Pos { x, y: 3 };
            for (at, size) in [(dry, 15.), (wet, 64.), (Pos { x: 2, y: 1 }, 64.)] {
                beach(&mut c, &w, viewer, at, [0., 0.], size);
                assert!(c.vertices.is_empty());
            }
            beach(&mut c, &w, viewer, dry, [0., 0.], 64.);
            assert!(!c.vertices.is_empty());
            assert!(
                c.vertices
                    .iter()
                    .all(|v| (-1.0..=0.).contains(&v.pos[0]) && (0.0..0.5).contains(&v.pos[1]))
            );
            let mut sea = Canvas {
                w: 128.,
                h: 128.,
                ..Canvas::new(1200, 740)
            };
            draw(&mut sea, &w, viewer, wet, [0., 64.], 64., None);
            for v in c.vertices.iter().filter(|v| v.pos[1] == 0.) {
                assert!(
                    sea.vertices
                        .iter()
                        .any(|p| p.pos == v.pos && p.color == v.color && p.uv == v.uv)
                );
            }
        }
        w.enable_fog()?;
        c.vertices.clear();
        let hidden = Pos { x: 17, y: 4 };
        assert!(!w.explored(viewer, hidden));
        beach(&mut c, &w, viewer, hidden, [0., 0.], 64.);
        assert!(c.vertices.is_empty());
        Ok(())
    }

    #[test]
    fn no_wash_on_dry_unseen_or_missing_ground() -> crate::Result<()> {
        let mut w = lake()?;
        w.enable_fog()?;
        let mut c = Canvas::new(128, 128);
        let player = Player(0);
        let dry = Pos { x: 10, y: 2 };
        let hidden = Pos { x: 12, y: 4 };
        assert_eq!(depth(&w, player, dry, 0, 0), Some(0));
        assert_eq!(depth(&w, player, hidden, 0, 0), None);
        assert_eq!(depth(&w, player, dry, 0, -3), None);
        for at in [dry, hidden] {
            draw(&mut c, &w, player, at, [0., 0.], 32., None);
        }
        shore(
            Bank::Water,
            &mut c,
            Pos { x: 12, y: 3 },
            [0., 0.],
            32.,
            [None, Some(256), None, Some(128)],
            [None; 4],
        );
        assert!(c.vertices.is_empty());
        Ok(())
    }

    #[test]
    fn unseen_depths_are_ignored_and_explored_water_stays_still() -> crate::Result<()> {
        let mut w = lake()?;
        let owner = Player(0);
        let at = Pos { x: 12, y: 3 };
        let unit = w.unit_at(Pos { x: 4, y: 3 }).unwrap().id();
        w.enable_fog()?;
        assert!(w.visible(owner, at));
        assert_eq!(depth(&w, owner, at, 0, 1), None);
        let sample = |w: &World, size| {
            let mut c = Canvas::new(1200, 740);
            draw(&mut c, w, owner, at, [100., 200.], size, None);
            c.vertices
                .into_iter()
                .map(|v| (v.pos, v.color, v.uv))
                .collect::<Vec<_>>()
        };
        let before = sample(&w, 64.);
        assert_eq!(sample(&w, 64.), before);
        w.step()?;
        assert_ne!(sample(&w, 64.), before);
        w.issue(
            owner,
            Command::Move {
                unit,
                to: Pos { x: 1, y: 3 },
            },
        )?;
        for _ in 0..4 {
            w.step()?;
        }
        assert!(w.explored(owner, at) && !w.visible(owner, at));
        let frozen = |w: &World| [10., 64.].map(|size| sample(w, size));
        let remembered = frozen(&w);
        for (tile, count) in remembered.iter().zip([6, 12]) {
            assert_eq!(tile[0].2, [-14., -5.]);
            assert!(
                tile[..count]
                    .iter()
                    .all(|(_, color, uv)| color[3] == 0. && uv[1] <= -2.)
            );
        }
        w.step()?;
        assert_eq!(frozen(&w), remembered);
        Ok(())
    }

    #[test]
    fn deeper_water_darkens_while_molten_channels_glow() {
        let tint = |d, lava| shade([Some(d); 4], 1., 2., lava);
        assert!(tint(64, false)[1] > tint(512, false)[1]);
        assert!(tint(64, true)[0] < tint(512, true)[0]);
        assert_eq!(
            tint(256, false),
            shade([Some(256), None, None, None], 1., 2., false)
        );
    }
}
