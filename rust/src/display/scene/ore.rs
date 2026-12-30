//! Mineral outcrops on textured ground. Shape and placement depend only on
//! the cell, so mining shrinks a seam without rearranging its rocks.
use super::{Canvas, Pos};

type Point = [f32; 2];

fn chip(c: &mut Canvas, [x, y]: Point, r: f32, metal: u32) {
    let left = [x - r, y + 0.25 * r];
    let top = [x - 0.2 * r, y - 0.8 * r];
    let right = [x + r, y - 0.1 * r];
    let foot = [x + 0.4 * r, y + 0.7 * r];
    c.tri(left, right, [x + 1.2 * r, y + 0.8 * r], 0x392d24);
    c.tri(left, top, right, metal);
    c.tri(left, right, foot, 0x905637);
}

pub(super) fn draw(c: &mut Canvas, at: Pos, [x, y]: Point, size: f32, resources: u8) {
    if resources == 0 {
        return;
    }
    let key = u32::from(at.x) | u32::from(at.y) << 16;
    let mut bits = (key ^ key.rotate_right(11)).wrapping_mul(0x9e37_79b9);
    let palette = (bits >> 16) % 3;
    let mut sample = || {
        bits = bits.wrapping_mul(1664525).wrapping_add(1013904223);
        (bits >> 16) as f32 / 65536.
    };
    let [cx, cy] = [0.30 + 0.36 * sample(), 0.26 + 0.42 * sample()];
    let rich = f32::from(resources) / 255.;
    let w = 0.15 + 0.08 * rich + 0.04 * sample();
    let h = 0.11 + 0.06 * rich + 0.05 * sample();
    let tile = |u: f32, v: f32| [x + u * size, y + v * size];
    let rock = |u, v| tile(cx + u * w, cy + v * h);
    let left = rock(-1., sample() * 0.6 - 0.2);
    let peak = rock(sample() - 0.55, -1.);
    let right = rock(1., sample() * 0.8 - 0.45);
    let base = rock(sample() - 0.4, 0.95);
    let toe = rock(1.2, 0.92);
    if size < 16. {
        // Broaden the glint into a whole face at strategic zoom.
        c.tri(left, right, toe, 0x432d22);
        c.tri(left, peak, right, 0xffda80);
        c.tri(left, right, base, 0xbf763a);
        return;
    }

    let [gold, copper, rust] = match palette {
        0 => [0xe4b160, 0xb47845, 0x81503a],
        1 => [0xdda062, 0xbb6a3e, 0x75432d],
        _ => [0xecc16b, 0xb68348, 0x805638],
    };
    let nw = rock(-0.78, -0.45 - 0.4 * sample());
    let se = rock(0.62 + 0.23 * sample(), 0.64);
    let sw = rock(-0.78 + 0.24 * sample(), 0.68);
    let ridge = rock(0.6 * sample() - 0.3, 0.2 * sample() - 0.25);

    // Cast a short shadow southeast. Let the terrain texture show through.
    let start = c.vertices.len();
    c.tri(left, right, toe, 0x211c19);
    c.tri(left, toe, rock(-0.05, 1.32), 0x211c19);
    for v in &mut c.vertices[start..] {
        v.color[3] = 0.68;
    }
    c.tri(left, nw, ridge, copper);
    c.tri(nw, peak, ridge, 0xffdc8d);
    c.tri(peak, right, ridge, gold);
    c.tri(right, se, ridge, rust);
    c.tri(se, base, ridge, 0x533b30);
    c.tri(base, sw, ridge, copper);
    c.tri(sw, left, ridge, rust);
    if size >= 32. {
        let vein = rock(0.12, 0.52);
        c.tri(peak, ridge, rock(0.38, -0.26), 0xffedb4);
        c.tri(ridge, vein, sw, gold);
    }

    // Scatter fragments toward the available space in this tile.
    let dx = if cx < 0.5 { 1. } else { -1. };
    let dy = if cy < 0.5 { 1. } else { -1. };
    let r = size * (0.052 + rich * 0.064);
    let side = tile(
        cx + dx * (0.24 + 0.1 * sample()),
        cy + 0.36 * sample() - 0.16,
    );
    chip(c, side, r, gold);
    if rich > 0.18 + sample() * 0.48 {
        let end = tile(
            cx + 0.34 * sample() - 0.17,
            cy + dy * (0.23 + 0.12 * sample()),
        );
        chip(c, end, r * 0.75, 0xe3aa65);
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn fragments_and_shadows_stay_inside_the_tile_at_every_detail_level() {
        let mut c = Canvas::new(1200, 740);
        let origin = [600., 370.];
        for size in [8., 16., 32., 92.] {
            for i in 0..512u16 {
                let at = Pos {
                    x: i,
                    y: u16::MAX - i,
                };
                for amount in [0, 1, 100, 255] {
                    c.vertices.clear();
                    draw(&mut c, at, origin, size, amount);
                    assert_eq!(c.vertices.is_empty(), amount == 0);
                    assert!(c.vertices.len() <= if size < 16. { 9 } else { 51 });
                    for v in &c.vertices {
                        let [x, y] = v.pos;
                        assert!(0. < x && x < 2. * size / c.w);
                        assert!(0. < -y && -y < 2. * size / c.h);
                    }
                }
            }
        }
    }

    #[test]
    fn adjacent_seams_vary_and_mining_keeps_the_outcrop_in_place() {
        let mesh = |x, amount| {
            let mut c = Canvas::new(1200, 740);
            draw(&mut c, Pos { x, y: 12 }, [40., 20.], 46., amount);
            c.vertices.into_iter().map(|v| v.pos).collect::<Vec<_>>()
        };
        let rich = mesh(7, 255);
        assert_eq!(rich, mesh(7, 255));
        assert_ne!(rich, mesh(8, 255));
        let poor = mesh(7, 1);
        assert!(poor.len() < rich.len());
        // The shadow's first edge spans the outcrop from left to right.
        assert!(rich[0][0] < poor[0][0] && poor[1][0] < rich[1][0]);
    }
}
