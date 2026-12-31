//! Optional local type for the installed interface. No font file enters a
//! save, the wire protocol or the art archive.
use super::Sheet;
use crate::display::{Canvas, Vertex};
use std::collections::BTreeMap;

const SIDE: usize = 1024;
const HALF: usize = SIDE / 2;
const EM: f32 = 32.;

// As in port/platform/font.cpp, prefer the installed Arial face. Keep the
// search to well-known system locations, independent of archive strings.
#[cfg(windows)]
const PATHS: &[&str] = &[
    r"C:\Windows\Fonts\arialbd.ttf",
    r"C:\Windows\Fonts\LiberationSans-Bold.ttf",
];

#[cfg(not(windows))]
const PATHS: &[&str] = &[
    "/System/Library/Fonts/Supplemental/Arial Bold.ttf",
    "/Library/Fonts/Arial Bold.ttf",
    "/usr/share/fonts/truetype/msttcorefonts/Arial_Bold.ttf",
    "/usr/share/fonts/truetype/msttcorefonts/arialbd.ttf",
    "/usr/share/fonts/TTF/arialbd.ttf",
    "/Library/Fonts/LiberationSans-Bold.ttf",
    "/usr/share/fonts/truetype/liberation2/LiberationSans-Bold.ttf",
    "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
    "/usr/share/fonts/liberation-sans-fonts/LiberationSans-Bold.ttf",
    "/usr/share/fonts/liberation/LiberationSans-Bold.ttf",
    "/usr/share/fonts/TTF/LiberationSans-Bold.ttf",
];

struct Glyph {
    offset: [f32; 2],
    size: [f32; 2],
    advance: f32,
    uv: [f32; 4],
}

pub(super) struct Font {
    glyphs: BTreeMap<char, Glyph>,
}

impl Font {
    pub(super) fn load(sheet: &mut Sheet) -> Option<Self> {
        if sheet.size != [SIDE as u32; 2] || sheet.pixels.len() != SIDE * SIDE * 4 {
            return None;
        }
        PATHS.iter().find_map(|path| {
            let bytes = std::fs::read(path).ok()?;
            let settings = fontdue::FontSettings {
                scale: EM,
                load_substitutions: false,
                ..Default::default()
            };
            let face = fontdue::Font::from_bytes(bytes, settings).ok()?;
            Self::bake(sheet, &face)
        })
    }

    fn bake(sheet: &mut Sheet, face: &fontdue::Font) -> Option<Self> {
        // A transparent white gutter around each glyph preserves the tint
        // under bilinear filtering, including the edges of the reserved area.
        for row in sheet
            .pixels
            .as_chunks_mut::<{ SIDE * 4 }>()
            .0
            .iter_mut()
            .take(HALF)
        {
            for pixel in row[HALF * 4..].as_chunks_mut::<4>().0 {
                pixel.copy_from_slice(&[255, 255, 255, 0]);
            }
        }
        let mut glyphs = BTreeMap::new();
        let (mut x, mut y, mut next_row) = (HALF + 1, 1, 1);
        let extra = "…–—‘’“”•€ŒœŠšŽžŸĄąĆćĘęŁłŃńŚśŹźŻż";
        for ch in (' '..='~').chain('\u{a0}'..='ÿ').chain(extra.chars()) {
            if !face.has_glyph(ch) {
                if ch.is_ascii() {
                    return None;
                }
                continue;
            }
            let (m, coverage) = face.rasterize(ch, EM);
            let (w, h) = (m.width, m.height);
            if x + w >= SIDE {
                x = HALF + 1;
                y = next_row;
            }
            if x + w >= SIDE || y + h >= HALF {
                if ch.is_ascii() {
                    return None;
                }
                break;
            }
            for j in 0..h {
                let start = ((y + j) * SIDE + x) * 4;
                for i in 0..w {
                    sheet.pixels[start + 4 * i + 3] = coverage[j * w + i];
                }
            }
            let s = 1. / SIDE as f32;
            glyphs.insert(
                ch,
                Glyph {
                    offset: [m.xmin as f32, -m.ymin as f32 - h as f32],
                    size: [w as f32, h as f32],
                    advance: m.advance_width,
                    uv: [
                        x as f32 * s,
                        2. + y as f32 * s,
                        (x + w) as f32 * s,
                        2. + (y + h) as f32 * s,
                    ],
                },
            );
            x += w + 2;
            next_row = next_row.max(y + h + 2);
        }
        Some(Self { glyphs })
    }

    pub(super) fn label(
        &self,
        c: &mut Canvas,
        [x, y, w, h]: [f32; 4],
        text: &str,
        color: u32,
    ) -> bool {
        self.sized(c, [x, y, w, h], text, color, 16.)
    }

    pub(super) fn sized(
        &self,
        c: &mut Canvas,
        [x, y, w, h]: [f32; 4],
        text: &str,
        color: u32,
        size: f32,
    ) -> bool {
        // Measure the ink, including bearings and descenders. Validate the
        // whole label before drawing so fallback never mixes two faces.
        let (mut left, mut top) = (f32::INFINITY, f32::INFINITY);
        let (mut right, mut bottom) = (f32::NEG_INFINITY, f32::NEG_INFINITY);
        let mut pen = 0.;
        for ch in text.chars() {
            let Some(g) = self.glyphs.get(&ch) else {
                return false;
            };
            let [dx, dy] = g.offset;
            if g.size[0] > 0. && g.size[1] > 0. {
                left = left.min(pen + dx);
                top = top.min(dy);
                right = right.max(pen + dx + g.size[0]);
                bottom = bottom.max(dy + g.size[1]);
            }
            pen += g.advance;
        }
        if right <= left || bottom <= top || ![x, y, w, h].into_iter().all(f32::is_finite) {
            return false;
        }
        // Fit and snap in physical pixels, with room for one shadow pass.
        let shadow = c.scale.round().max(1.);
        let scale = (size * c.scale / EM)
            .min(((w - 4.) * c.scale - shadow) / (right - left))
            .min(((h - 2.) * c.scale - shadow) / (bottom - top));
        if scale <= 0. {
            return false;
        }
        let ox = (x + w * 0.5) * c.scale - ((left + right) * scale + shadow) * 0.5;
        let oy = (y + h * 0.5) * c.scale - ((top + bottom) * scale + shadow) * 0.5;
        for (shift, rgb) in [(shadow, 0x090a09), (0., color)] {
            let [_, r, g, b] = rgb.to_be_bytes();
            let tint = [r, g, b, 255].map(|n| f32::from(n) / 255.);
            pen = 0.;
            for ch in text.chars() {
                let glyph = &self.glyphs[&ch];
                let [dx, dy] = glyph.offset;
                let [gw, gh] = glyph.size;
                let l = ox + (pen + dx) * scale;
                let t = oy + dy * scale;
                pen += glyph.advance;
                if gw == 0. || gh == 0. {
                    continue;
                }
                let [l, t, r, b] =
                    [l, t, l + gw * scale, t + gh * scale].map(|v| (v.round() + shift) / c.scale);
                let [u, v, s, z] = glyph.uv;
                let corners = [[l, t, u, v], [r, t, s, v], [r, b, s, z], [l, b, u, z]];
                for i in [0, 1, 2, 0, 2, 3] {
                    let [x, y, u, v] = corners[i];
                    c.vertices.push(Vertex {
                        pos: [2. * x / c.w - 1., 1. - 2. * y / c.h],
                        uv: [u, v],
                        color: tint,
                        depth_ratio: 1.,
                    });
                }
            }
        }
        true
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn label_centers_the_ink_and_falls_back_as_a_whole() {
        let glyph = |advance, width| Glyph {
            offset: [-1., -24.],
            size: [width, 26.],
            advance,
            uv: [0.6, 2.1, 0.62, 2.12],
        };
        let font = Font {
            glyphs: BTreeMap::from([('W', glyph(30., 28.)), ('i', glyph(9., 6.))]),
        };
        for [w, h] in [[1200, 740], [1920, 1080], [2400, 1480]] {
            let mut c = Canvas::new(w, h);
            let rect = [101., 61., 60., 22.];
            assert!(!font.label(&mut c, rect, "Wi?", 0));
            assert!(!font.label(&mut c, rect, "", 0));
            assert!(c.vertices.is_empty());
            assert!(font.label(&mut c, rect, "Wi", 0xff0000));
            assert_eq!(c.vertices.len(), 24);
            assert_eq!(c.vertices[12].color, [1., 0., 0., 1.]);
            assert_ne!(c.vertices[0].color, c.vertices[12].color);
            let mut bounds = [f32::INFINITY, f32::INFINITY, 0_f32, 0_f32];
            for vertex in &c.vertices {
                let [x, y] = vertex.pos;
                let px = (x + 1.) * w as f32 * 0.5;
                let py = (1. - y) * h as f32 * 0.5;
                assert!((px - px.round()).abs() < 0.001 && (py - py.round()).abs() < 0.001);
                bounds[0] = bounds[0].min(px);
                bounds[1] = bounds[1].min(py);
                bounds[2] = bounds[2].max(px);
                bounds[3] = bounds[3].max(py);
            }
            let [left, top, right, bottom] = bounds;
            assert!((left + right - 262. * c.scale).abs() < 1.01);
            assert!((top + bottom - 144. * c.scale).abs() < 1.01);
        }
    }

    #[test]
    fn system_font_stays_within_its_atlas_quadrant_when_available() {
        let mut sheet = Sheet {
            size: [SIDE as u32; 2],
            pixels: Vec::new(),
        };
        assert!(Font::load(&mut sheet).is_none());
        if !PATHS
            .iter()
            .any(|path| std::path::Path::new(path).is_file())
        {
            return;
        }
        sheet.pixels.resize(SIDE * SIDE * 4, 17);
        let font = Font::load(&mut sheet).unwrap();
        assert!(font.glyphs[&'W'].advance > font.glyphs[&'i'].advance);
        for (y, row) in sheet
            .pixels
            .as_chunks::<{ SIDE * 4 }>()
            .0
            .iter()
            .enumerate()
        {
            let end = if y < HALF { HALF } else { SIDE };
            assert!(row[..4 * end].iter().all(|b| *b == 17));
        }
        let mut c = Canvas::new(1200, 740);
        assert!(font.label(&mut c, [12., 10., 86., 24.], "Été 50%", 0xffffff));
        assert_eq!(c.vertices.len(), 6 * 12);
        for v in &c.vertices {
            let [u, v] = v.uv;
            assert!((0.5..1.).contains(&u) && (2.0..2.5).contains(&v));
        }
        let [u, v, s, z] = font.glyphs[&'W'].uv;
        let [l, t, r, b] = [u, v - 2., s, z - 2.].map(|n| (n * SIDE as f32) as usize);
        let alpha = |x, y| sheet.pixels[(y * SIDE + x) * 4 + 3];
        assert!((t..b).any(|y| (l..r).any(|x| alpha(x, y) > 0)));
        assert!((t..b).all(|y| alpha(l - 1, y) == 0 && alpha(r, y) == 0));
        assert!((l..r).all(|x| alpha(x, t - 1) == 0 && alpha(x, b) == 0));
    }
}
