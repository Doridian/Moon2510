//! Optional local cursors. The scheme's second line names the sheet
//! (GameInterface, src/gameinterface.cpp). Only the four pointer shapes
//! used by this client are retained, without the click overlays.
use crate::display::terrain::Reader;
use std::collections::BTreeMap;

const COUNT: u32 = 36;
const SIDE: usize = 32;
const STRIDE: usize = 2 * SIDE * 4;

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord)]
pub(in crate::display) enum Kind {
    Pointer,
    Blocked,
    Move,
    Attack,
}

impl Kind {
    // g_cursor_images translates the selection's order into a sheet index.
    fn from_index(index: u32) -> Option<Self> {
        Some(match index {
            0 => Self::Pointer,
            25 => Self::Blocked,
            10 => Self::Move,
            14 => Self::Attack,
            _ => return None,
        })
    }
}

pub(in crate::display) struct Image {
    pub rgba: Vec<u8>,
    pub size: [u16; 2],
    pub hotspot: [u16; 2],
}

struct Animation {
    frames: [Image; 4],
    back: bool,
    duration: u64,
}

pub(in crate::display) struct Cursors {
    images: BTreeMap<Kind, Animation>,
}

impl Cursors {
    pub fn load(data: &crate::Archive, scheme: &str) -> crate::Result<Self> {
        if !matches!(scheme, "EDsolid" | "UCSsolid" | "LC") {
            return Err("unsupported cursor scheme".into());
        }
        let file = data.interface_file(&format!("Interface{scheme}.int"))?;
        let stem = std::str::from_utf8(&file)?
            .lines()
            .nth(1)
            .filter(|s| !s.is_empty() && s.bytes().all(|b| b.is_ascii_alphanumeric()))
            .ok_or("invalid cursor resource name")?;
        Self::decode(&data.interface_file(&format!("{stem}.tex"))?)
    }

    fn decode(bytes: &[u8]) -> crate::Result<Self> {
        let mut r = Reader(bytes);
        if r.texture_header()? != 0x8000_0020 || r.word()? != COUNT {
            return Err("unsupported cursor sheet".into());
        }
        let mut images = BTreeMap::new();
        for index in 0..COUNT {
            // RGBA8888 with both dimensions and all four extra numbers.
            if r.texture_header()? != 0x030f_0022
                || r.word()? != 0x8888
                || r.word()? != 64
                || r.word()? != 64
            {
                return Err("invalid cursor image".into());
            }
            let [x, y, back, ticks] = [r.word()?, r.word()?, r.word()?, r.word()?];
            if x >= SIDE as u32 || y >= SIDE as u32 || back > 1 || ticks > i32::MAX as u32 {
                return Err("invalid cursor hotspot or timing".into());
            }
            let pixels = r.take(2 * SIDE * STRIDE)?;
            let Some(kind) = Kind::from_index(index) else {
                continue;
            };
            let frames = std::array::from_fn(|step| {
                let start = (step / 2 * STRIDE + step % 2 * 4) * SIDE;
                let mut rgba = Vec::with_capacity(SIDE * SIDE * 4);
                for row in 0..SIDE {
                    let offset = start + row * STRIDE;
                    rgba.extend_from_slice(&pixels[offset..offset + SIDE * 4]);
                }
                Image {
                    rgba,
                    size: [SIDE as u16; 2],
                    hotspot: [x as u16, y as u16],
                }
            });
            images.insert(
                kind,
                Animation {
                    frames,
                    back: back != 0,
                    duration: u64::from(ticks.max(1)),
                },
            );
        }
        if !r.0.is_empty() {
            return Err("trailing cursor data".into());
        }
        Ok(Self { images })
    }

    /// `tick` counts displayed frames, like g_frame_count in src/winmain.cpp.
    /// draw_cursor_image (src/screendraw.cpp) loops or reverses at the ends.
    pub fn frame(&self, kind: Kind, tick: u64) -> usize {
        let Some(animation) = self.images.get(&kind) else {
            return 0;
        };
        let step = tick / animation.duration;
        if animation.back {
            [0, 1, 2, 3, 2, 1][(step % 6) as usize]
        } else {
            (step % 4) as usize
        }
    }

    pub fn image(&self, kind: Kind, tick: u64) -> Option<&Image> {
        self.images.get(&kind)?.frames.get(self.frame(kind, tick))
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn sheet() -> Vec<u8> {
        let mut bytes = Vec::new();
        let words = |v: &[u32]| v.iter().flat_map(|w| w.to_le_bytes()).collect::<Vec<_>>();
        bytes.extend(words(&[0x584554, 1, 0x8000_0020, COUNT]));
        for index in 0..COUNT {
            let (back, duration) = if index == 14 { (1, 0) } else { (0, 4) };
            bytes.extend(words(&[
                0x584554,
                1,
                0x030f_0022,
                0x8888,
                64,
                64,
                2,
                4,
                back,
                duration,
            ]));
            for y in 0..64 {
                for x in 0..64 {
                    bytes.extend([x, y, index as u8, 137]);
                }
            }
        }
        bytes
    }

    #[test]
    fn cursor_quadrants_preserve_rgba_and_animation_timing() -> crate::Result<()> {
        let cursors = Cursors::decode(&sheet())?;
        for (kind, index) in [
            (Kind::Pointer, 0),
            (Kind::Blocked, 25),
            (Kind::Move, 10),
            (Kind::Attack, 14),
        ] {
            for (step, x, y) in [(0, 0, 0), (1, 32, 0), (2, 0, 32), (3, 32, 32)] {
                let tick = if kind == Kind::Attack {
                    step
                } else {
                    step * 4 + 3
                };
                let frame = cursors.image(kind, tick).ok_or("missing cursor")?;
                assert_eq!(frame.size, [32; 2]);
                assert_eq!(frame.hotspot, [2, 4]);
                assert_eq!(frame.rgba.len(), 32 * 32 * 4);
                assert_eq!(&frame.rgba[..4], &[x, y, index, 137]);
                assert_eq!(&frame.rgba[4092..], &[x + 31, y + 31, index, 137]);
            }
        }
        assert_eq!(cursors.frame(Kind::Pointer, 16), 0);
        assert_eq!(cursors.frame(Kind::Pointer, u64::MAX), 3);
        assert_eq!([4, 5, 6].map(|t| cursors.frame(Kind::Attack, t)), [2, 1, 0]);
        Ok(())
    }

    #[test]
    fn validates_unused_frames_and_rejects_out_of_bounds_hotspots() {
        let mut bytes = sheet();
        assert!(Cursors::decode(&bytes[..bytes.len() - 1]).is_err());
        bytes.push(0);
        assert!(Cursors::decode(&bytes).is_err());
        bytes.pop();
        let last = bytes.len() - (40 + 64 * 64 * 4);
        for (offset, value) in [
            (12, 37),
            (16 + 24, 32),
            (16 + 28, 32),
            (last + 16, 63),
            (last + 32, 2),
        ] {
            let saved = bytes[offset];
            bytes[offset] = value;
            assert!(Cursors::decode(&bytes).is_err());
            bytes[offset] = saved;
        }
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_schemes_resolve_cursor_hotspots_and_timing() -> crate::Result<()> {
        let data = crate::archive(std::env::var("MOON_WD")?)?;
        for scheme in ["EDsolid", "UCSsolid", "LC"] {
            let cursors = Cursors::load(&data, scheme)?;
            assert_eq!(cursors.images.len(), 4);
            for &kind in cursors.images.keys() {
                let frame = cursors.image(kind, 0).ok_or("missing installed cursor")?;
                assert_eq!(
                    frame.hotspot,
                    if kind == Kind::Pointer {
                        [2, 4]
                    } else {
                        [0, 0]
                    }
                );
                assert!(frame.rgba.as_chunks::<4>().0.iter().any(|p| p[3] > 0));
                assert_eq!(
                    [0, 3, 4, 15, 16].map(|t| cursors.frame(kind, t)),
                    [0, 0, 1, 3, 0]
                );
            }
        }
        Ok(())
    }
}
