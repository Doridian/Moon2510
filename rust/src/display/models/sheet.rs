//! Installed model textures. Borrow the top level of each selected image
//! so the catalog can check its budget before copying any pixels.
use super::{Player, Result};
use crate::display::terrain::Reader;

pub(in crate::display) struct Image<'a> {
    pub(in crate::display) size: [u32; 2],
    pub(in crate::display) pixels: &'a [u8],
}

pub(super) struct Sheet<'a> {
    pub(super) images: Vec<Image<'a>>,
    pub(super) per_player: bool,
    pub(super) lamp: bool,
}

pub(in crate::display) fn image<'a>(r: &mut Reader<'a>, flags: u32) -> Result<Image<'a>> {
    if flags & 2 == 0 || r.word()? != 0x8888 {
        return Err("expected RGBA unit texture".into());
    }
    let w = if flags & 0x0100_0000 != 0 {
        r.word()?
    } else {
        1
    };
    let h = if flags & 0x0200_0000 != 0 {
        r.word()?
    } else {
        1
    };
    let mips = if flags & 4 != 0 { r.word()? } else { 1 };
    if !(1..=512).contains(&w) || !(1..=512).contains(&h) || !(1..=10).contains(&mips) {
        return Err("invalid unit texture dimensions".into());
    }
    r.take((flags & 0xf_0000).count_ones() as usize * 4)?;
    let mut count = (w * h) as usize;
    let pixels = r.take(count * 4)?;
    for _ in 1..mips {
        count /= 4;
        if count == 0 {
            return Err("invalid unit texture mip count".into());
        }
        r.take(count * 4)?;
    }
    Ok(Image {
        size: [w, h],
        pixels,
    })
}

pub(super) fn parse(bytes: &[u8], player: Player) -> Result<Sheet<'_>> {
    let mut r = Reader(bytes);
    let flags = r.texture_header()?;
    let mut count = 1;
    let mut dimensions = [1; 3];
    for (n, bit) in dimensions
        .iter_mut()
        .zip([0x8000_0000, 0x4000_0000, 0x1000_0000])
    {
        if flags & bit != 0 {
            *n = r.word()?;
            if *n == 0 || *n > 64 / count {
                return Err("invalid unit image count".into());
            }
            count *= *n;
        }
    }
    // Texture::image packs damage into the low bits of the image index.
    // At animation frame zero, (4, 2, 1) therefore uses images 0 and 1.
    let [animation, damage, players] = dimensions;
    let per_player = players == 16;
    let start = if per_player {
        u32::from(player.0) * animation * damage
    } else {
        0
    };
    let levels = match (damage, players) {
        (2 | 4, 1 | 16) => damage,
        _ => 1,
    };
    let selected = start..start + levels;
    let mut images = Vec::new();
    let mut lamp = false;
    for index in 0..count {
        let header = if count == 1 {
            flags
        } else {
            r.texture_header()?
        };
        let frame = image(&mut r, header)?;
        if index == 0 {
            // Texture::find_flags reads the first image, even on a player
            // sheet. Only unlit surfaces with full alpha are light cards.
            lamp = header & 0x400 != 0 && header & 0x60 != 0;
        }
        if selected.contains(&index) {
            images.push(frame);
        }
    }
    if !r.0.is_empty() {
        return Err("trailing unit texture data".into());
    }
    let size = images.first().ok_or("missing player image")?.size;
    if images.iter().any(|frame| frame.size != size) {
        images.truncate(1);
    }
    Ok(Sheet {
        images,
        per_player,
        lamp,
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    fn words(data: &mut Vec<u8>, values: &[u32]) {
        data.extend(values.iter().flat_map(|v| v.to_le_bytes()));
    }

    fn header(a: u32, b: u32, c: u32) -> Vec<u8> {
        let mut data = Vec::new();
        words(&mut data, &[0x584554, 1, 0xd000_0000, a, b, c]);
        data
    }

    fn frames(a: u32, b: u32, c: u32) -> Vec<u8> {
        let mut data = header(a, b, c);
        for index in 0..a * b * c {
            words(&mut data, &[0x584554, 1, 2, 0x8888, index]);
        }
        data
    }

    #[test]
    fn only_the_damage_dimension_adds_levels() -> Result<()> {
        for (a, b, c, first, levels) in [
            (4, 1, 1, 0, 1),
            (1, 4, 1, 0, 4),
            (4, 2, 1, 0, 2),
            (1, 1, 16, 7, 1),
            (2, 2, 16, 28, 2),
            (1, 4, 16, 28, 4),
            (1, 3, 16, 21, 1),
            (1, 2, 8, 0, 1),
        ] {
            let data = frames(a, b, c);
            let sheet = parse(&data, Player(7))?;
            assert_eq!(sheet.per_player, c == 16);
            assert_eq!(sheet.images.len(), levels);
            for (i, image) in sheet.images.iter().enumerate() {
                assert_eq!(image.pixels, &[first + i as u8, 0, 0, 0]);
            }
        }
        Ok(())
    }

    #[test]
    fn flat_images_and_mismatched_levels_keep_the_intact_pixels() -> Result<()> {
        let mut data = Vec::new();
        words(&mut data, &[0x584554, 1, 2, 0x8888, 11]);
        let sheet = parse(&data, Player(0))?;
        assert_eq!(sheet.images.len(), 1);
        assert_eq!(sheet.images[0].pixels, &data[16..]);

        let mut pair = header(1, 2, 1);
        pair.extend(data);
        words(&mut pair, &[0x584554, 1, 0x0100_0002, 0x8888, 2, 22, 33]);
        let sheet = parse(&pair, Player(0))?;
        assert_eq!(sheet.images.len(), 1);
        assert_eq!(sheet.images[0].pixels, &[11, 0, 0, 0]);
        Ok(())
    }

    #[test]
    fn skipped_images_still_require_valid_headers_and_mips() {
        let mut data = frames(4, 2, 1);
        let last = data.len() - 20;
        data[last] = 0;
        assert!(parse(&data, Player(0)).is_err());
        data.truncate(last);
        words(&mut data, &[0x584554, 1, 6, 0x8888, 2, 0]);
        assert!(parse(&data, Player(0)).is_err());
        let mut colors = frames(1, 4, 16);
        assert!(parse(&colors, Player(16)).is_err());
        colors.push(0);
        assert!(parse(&colors, Player(0)).is_err());
        assert!(parse(&header(2, 4, 16), Player(0)).is_err());
        assert!(parse(&header(1, 0, 1), Player(0)).is_err());
    }
}
