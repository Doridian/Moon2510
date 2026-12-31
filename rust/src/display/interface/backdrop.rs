//! Menu pages are six filtered tiles in row order. Window::set_tiled_image
//! (src/imageframe.cpp) skips two pixels on each edge. The 0xd8f3 crop
//! in src/panels.cpp then rounds 216/255 of 756 and 243/255 of 504 to
//! exactly 640 × 480.
use super::Sheet;
use crate::display::{models::sheet::image, terrain::Reader};
use crate::{Archive, Result};

const WIDTH: usize = 640;
const HEIGHT: usize = 480;
const TILE: usize = 256;
const SEAM: usize = 2;
const SPAN: usize = TILE - 2 * SEAM;

pub(in crate::display) fn load(data: &Archive, page: u8) -> Result<Sheet> {
    let bytes = data.interface_file(&format!("Bkg{page:02x}.tex"))?;
    decode(&bytes)
}

fn decode(bytes: &[u8]) -> Result<Sheet> {
    let mut r = Reader(bytes);
    if r.texture_header()? != 0x8000_0000 || r.word()? != 6 {
        return Err("expected six menu background tiles".into());
    }
    let mut pixels = vec![0; WIDTH * HEIGHT * 4];
    for i in 0..6 {
        let flags = r.texture_header()?;
        if flags != 0x0300_0002 {
            return Err("unsupported menu background tile".into());
        }
        let tile = image(&mut r, flags)?;
        if tile.size != [TILE as u32; 2] {
            return Err("invalid menu background dimensions".into());
        }
        let x = i % 3 * SPAN;
        let y = i / 3 * SPAN;
        let len = (WIDTH - x).min(SPAN) * 4;
        for row in 0..(HEIGHT - y).min(SPAN) {
            let from = ((row + SEAM) * TILE + SEAM) * 4;
            let to = ((row + y) * WIDTH + x) * 4;
            pixels[to..to + len].copy_from_slice(&tile.pixels[from..from + len]);
        }
    }
    if !r.0.is_empty() {
        return Err("trailing menu background data".into());
    }
    Ok(Sheet {
        size: [WIDTH as u32, HEIGHT as u32],
        pixels,
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn tiled_background_removes_seams_and_crops_the_last_row_and_column() -> Result<()> {
        let mut bytes = Vec::new();
        let words = |v: &[u32]| v.iter().flat_map(|n| n.to_le_bytes()).collect::<Vec<_>>();
        bytes.extend(words(&[0x584554, 1, 0x8000_0000, 6]));
        for tile in 0..6 {
            bytes.extend(words(&[0x584554, 1, 0x0300_0002, 0x8888, 256, 256]));
            for y in 0..=255 {
                for x in 0..=255 {
                    bytes.extend([tile, x, y, 255]);
                }
            }
        }
        let picture = decode(&bytes)?;
        assert_eq!(picture.size, [640, 480]);
        let pixel = |x: usize, y: usize| picture.pixels.as_chunks::<4>().0[y * 640 + x];
        assert_eq!(pixel(0, 0), [0, 2, 2, 255]);
        assert_eq!(pixel(251, 251), [0, 253, 253, 255]);
        assert_eq!(pixel(252, 251), [1, 2, 253, 255]);
        assert_eq!(pixel(251, 252), [3, 253, 2, 255]);
        assert_eq!(pixel(252, 252), [4, 2, 2, 255]);
        assert_eq!(pixel(639, 479), [5, 137, 229, 255]);
        assert!(decode(&bytes[..bytes.len() - 1]).is_err());
        bytes.push(0);
        assert!(decode(&bytes).is_err());
        bytes.pop();
        bytes[32..36].copy_from_slice(&255u32.to_le_bytes());
        assert!(decode(&bytes).is_err());
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_menu_stills_include_skirmish_and_network_lobbies() -> Result<()> {
        let data = crate::archive(std::env::var("MOON_WD")?)?;
        for page in [0, 0xa3, 0x84, 0x85, 0x86, 0x87] {
            let picture = load(&data, page)?;
            assert_eq!(picture.size, [640, 480]);
            assert!(picture.pixels.as_chunks::<4>().0.iter().any(|p| p[0] > 64));
        }
        Ok(())
    }
}
