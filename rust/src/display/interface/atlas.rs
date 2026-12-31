//! Keep every HUD image in its own tile. Dialog pieces can crop each
//! frame independently, including a partial repeat of an earlier crop.
use super::{Interface, dialogs::Dialogs};
use crate::display::{Canvas, Vertex, models::sheet::image, terrain::Reader};
use crate::{Archive, Result};
use std::sync::Arc;

const SIDE: u32 = 1024;
const TILE: u32 = 64;
const COLS: u32 = 512 / TILE;

#[derive(Debug)]
pub(in crate::display) struct Sheet {
    pub size: [u32; 2],
    pub pixels: Vec<u8>,
}

#[derive(Clone, Copy, Debug)]
pub(super) struct Sprite {
    pub size: [u32; 2],
    origin: [u32; 2],
}

impl Sprite {
    pub fn crop(self, rect: [u16; 4]) -> Option<Self> {
        let [l, t, r, b] = rect.map(u32::from);
        if l >= r || t >= b || r > self.size[0] || b > self.size[1] {
            return None;
        }
        Some(Self {
            size: [r - l, b - t],
            origin: [self.origin[0] + l, self.origin[1] + t],
        })
    }

    pub fn draw(self, c: &mut Canvas, [x, y, w, h]: [f32; 4]) {
        self.quad(c, [[x, y], [x + w, y], [x + w, y + h], [x, y + h]]);
    }

    pub fn quad(self, c: &mut Canvas, corners: [[f32; 2]; 4]) {
        // Sample between texel centers. Bilinear filtering must never
        // reach across a crop boundary, even on one-pixel frame edges.
        let [x, y] = self.origin;
        let [w, h] = self.size;
        let l = (x as f32 + 0.5) / SIDE as f32;
        let r = ((x + w) as f32 - 0.5) / SIDE as f32;
        let t = 2. + (y as f32 + 0.5) / SIDE as f32;
        let b = 2. + ((y + h) as f32 - 0.5) / SIDE as f32;
        let uv = [[l, t], [r, t], [r, b], [l, b]];
        for i in [0, 1, 2, 0, 2, 3] {
            let [x, y] = corners[i];
            c.vertices.push(Vertex {
                pos: [2. * x / c.w - 1., 1. - 2. * y / c.h],
                uv: uv[i],
                color: [1.; 4],
                depth_ratio: 1.,
            });
        }
    }
}

struct Atlas {
    pixels: Vec<u8>,
    used: u32,
}

impl Atlas {
    fn new() -> Self {
        Self {
            pixels: vec![0; (SIDE * SIDE * 4) as usize],
            used: 0,
        }
    }

    fn texture(&mut self, bytes: &[u8]) -> Result<Vec<Sprite>> {
        let mut r = Reader(bytes);
        let flags = r.texture_header()?;
        // An animation has an outer header and a TEX for each frame.
        // The one translucent UCS page is a standalone TEX instead.
        let animation = flags & 0x8000_0000 != 0;
        let count = if animation { r.word()? } else { 1 };
        if count == 0 || count > COLS * COLS - self.used || (animation && flags & !0x8000_0020 != 0)
        {
            return Err("invalid interface texture collection".into());
        }
        let mut sprites = Vec::new();
        for slot in self.used..self.used + count {
            let header = if animation {
                r.texture_header()?
            } else {
                flags
            };
            if header & 0xf000_0000 != 0 {
                return Err("unexpected nested interface texture".into());
            }
            let frame = image(&mut r, header)?;
            let [w, h] = frame.size;
            if w > TILE || h > TILE {
                return Err("interface frame exceeds atlas tile".into());
            }
            let x = slot % COLS * TILE;
            let y = slot / COLS * TILE;
            for (row, bytes) in frame.pixels.chunks_exact(w as usize * 4).enumerate() {
                let start = ((y as usize + row) * SIDE as usize + x as usize) * 4;
                self.pixels[start..start + bytes.len()].copy_from_slice(bytes);
            }
            sprites.push(Sprite {
                size: frame.size,
                origin: [x, y],
            });
        }
        if !r.0.is_empty() {
            return Err("trailing interface texture data".into());
        }
        self.used += count;
        Ok(sprites)
    }
}

impl Interface {
    pub(in crate::display) fn load(data: &Archive, scheme: &str) -> Result<Self> {
        if !matches!(scheme, "EDsolid" | "UCSsolid" | "LC") {
            return Err("unsupported interface scheme".into());
        }
        let file = data.interface_file(&format!("Interface{scheme}.int"))?;
        let mut lines = std::str::from_utf8(&file)?.lines();
        let dialog = lines.next().ok_or("missing dialog name")?;
        let dial = lines.nth(1).ok_or("missing compass name")?;
        if [dialog, dial]
            .iter()
            .any(|s| s.is_empty() || !s.bytes().all(|b| b.is_ascii_alphanumeric()))
        {
            return Err("invalid interface resource name".into());
        }
        let dialogs = Dialogs::parse(&data.interface_file(&format!("{dialog}.dat"))?)?;
        let mut atlas = Atlas::new();
        let mut texture = |stem: &str| atlas.texture(&data.interface_file(&format!("{stem}.tex"))?);
        let mut textures = Vec::new();
        for stem in &dialogs.textures {
            textures.push(texture(stem)?);
        }
        let compass = texture(dial)?;
        if textures.is_empty() || compass.len() != 2 {
            return Err("missing interface textures or compass frames".into());
        }
        let mut sheet = Sheet {
            size: [SIDE; 2],
            pixels: atlas.pixels,
        };
        let font = super::font::Font::load(&mut sheet);
        let sheet = Arc::new(sheet);
        Ok(Self {
            dialogs,
            textures,
            sheet,
            compass,
            font,
            cursors: super::cursors::Cursors::load(data, scheme).ok(),
            background: None,
        })
    }
}

impl Interface {
    // Retain the font and controls when a particular screen is unavailable.
    // The lower half of this atlas is reserved for one menu image.
    pub(in crate::display) fn page(data: &Archive, page: u8, scheme: &str) -> Result<Self> {
        let mut ui = Self::load(data, scheme)?;
        if let Ok(image) = super::backdrop::load(data, page) {
            let dst = Arc::get_mut(&mut ui.sheet).expect("new interface has no other users");
            let stride = SIDE as usize * 4;
            for (i, row) in image.pixels.as_chunks::<{ 640 * 4 }>().0.iter().enumerate() {
                let offset = (512 + i) * stride;
                dst.pixels[offset..offset + row.len()].copy_from_slice(row);
            }
            ui.background = Some((
                Sprite {
                    size: image.size,
                    origin: [0, 512],
                },
                page,
            ));
        }
        Ok(ui)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn words(values: &[u32]) -> Vec<u8> {
        values.iter().flat_map(|v| v.to_le_bytes()).collect()
    }

    #[test]
    fn final_tile_preserves_alpha_and_nested_crops_use_texel_centers() -> Result<()> {
        let mut atlas = Atlas::new();
        atlas.used = 62;
        let mut pair = words(&[0x584554, 1, 0x8000_0020, 2]);
        let mut page = words(&[0x584554, 1, 0x0300_0022, 0x8888, 64, 64]);
        page.resize(page.len() + 64 * 64 * 4, 0);
        pair.extend(&page);
        pair.extend(&page);
        pair.last_chunk_mut::<4>()
            .unwrap()
            .copy_from_slice(&[1, 2, 3, 4]);
        let sprites = atlas.texture(&pair)?;
        assert_eq!(
            atlas.pixels[..(511 * SIDE as usize + 512) * 4].last_chunk::<4>(),
            Some(&[1, 2, 3, 4])
        );
        assert!(atlas.texture(&page).is_err());
        let corner = sprites[1].crop([60, 62, 64, 64]).unwrap();
        assert!(corner.crop([0, 0, 5, 1]).is_none());
        assert!(corner.crop([0, 1, 4, 1]).is_none());
        let edge = corner.crop([2, 1, 4, 2]).unwrap();
        assert_eq!(edge.size, [2, 1]);
        let mut c = Canvas::new(1200, 740);
        edge.draw(&mut c, [0., 0., 600., 370.]);
        assert_eq!(c.vertices.len(), 6);
        assert_eq!(c.vertices[0].pos, [-1., 1.]);
        assert_eq!(c.vertices[2].pos, [0., 0.]);
        assert_eq!(
            c.vertices[0].uv,
            [510.5 / SIDE as f32, 2. + 511.5 / SIDE as f32]
        );
        assert_eq!(
            c.vertices[2].uv,
            [511.5 / SIDE as f32, 2. + 511.5 / SIDE as f32]
        );
        Ok(())
    }

    #[test]
    fn single_image_rejects_truncation_oversized_frames_and_bad_counts() -> Result<()> {
        let mut atlas = Atlas::new();
        let mut page = words(&[0x584554, 1, 0x0300_0022, 0x8888, 32, 32]);
        page.resize(page.len() + 32 * 32 * 4, 255);
        assert_eq!(atlas.texture(&page)?[0].size, [32; 2]);
        assert!(atlas.texture(&page[..page.len() - 1]).is_err());
        page.push(0);
        assert!(atlas.texture(&page).is_err());
        let mut wide = words(&[0x584554, 1, 0x0300_0002, 0x8888, 65, 1]);
        wide.resize(wide.len() + 65 * 4, 0);
        assert!(atlas.texture(&wide).is_err());
        for count in [0, 64, u32::MAX] {
            assert!(
                atlas
                    .texture(&words(&[0x584554, 1, 0x8000_0000, count]))
                    .is_err()
            );
        }
        assert_eq!(atlas.used, 1);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_interface_frames_include_both_compass_images() -> Result<()> {
        let data = crate::archive(std::env::var("MOON_WD")?)?;
        for (scheme, pages) in [
            ("EDsolid", &[4usize, 32, 3][..]),
            ("UCSsolid", &[5, 32, 1]),
            ("LC", &[4, 32]),
        ] {
            let skin = Interface::load(&data, scheme)?;
            assert!(skin.textures.iter().map(Vec::len).eq(pages.iter().copied()));
            assert_eq!(skin.sheet.size, [SIDE; 2]);
            assert_eq!(skin.sheet.pixels.len(), (SIDE * SIDE * 4) as usize);
            assert_eq!(skin.compass.len(), 2);
            assert!(skin.compass.iter().all(|sprite| sprite.size == [64; 2]));
        }
        Ok(())
    }
}
