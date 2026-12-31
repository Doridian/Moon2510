//! The interface's dialogs*.dat file. See src/lookfiles.cpp and src/fontfile.cpp.
//! A piece selects a frame within one texture; its rectangle is in that frame.
use std::collections::BTreeMap;
use std::io::{Error, ErrorKind, Read, Result};

#[derive(Debug, PartialEq)]
pub(in crate::display) struct Dialogs {
    pub size: [u16; 2],
    pub scale: [f32; 2],
    pub textures: Vec<String>,
    pub fonts: Vec<Font>,
    states: BTreeMap<(u8, u16), State>,
}

#[derive(Debug, PartialEq)]
pub(in crate::display) struct Font {
    pub face: String,
    pub height: u16,
    pub weight: u16,
    pub italic: bool,
    pub shadow: [i8; 2],
    pub text_color: u32,
    pub shadow_color: u32,
}

#[derive(Debug, PartialEq)]
pub(in crate::display) struct State {
    pub flags: u32,
    pub values: Vec<i32>,
    // Middle, top, bottom, left, right, TL, TR, BL, BR (src/windowframe.cpp).
    pub pieces: [Option<Piece>; 9],
}

#[derive(Clone, Copy, Debug, PartialEq)]
pub(in crate::display) struct Piece {
    pub texture: usize,
    pub frame: usize,
    pub left: u16,
    pub top: u16,
    pub right: u16,
    pub bottom: u16,
}

fn invalid(message: &'static str) -> Error {
    Error::new(ErrorKind::InvalidData, message)
}

struct Input<'a>(&'a [u8]);

impl Input<'_> {
    fn read<const N: usize>(&mut self) -> Result<[u8; N]> {
        let mut bytes = [0; N];
        self.0.read_exact(&mut bytes)?;
        Ok(bytes)
    }

    fn byte(&mut self) -> Result<u8> {
        Ok(self.read::<1>()?[0])
    }

    fn short(&mut self) -> Result<u16> {
        Ok(u16::from_le_bytes(self.read()?))
    }

    fn string(&mut self, length: u8) -> Result<String> {
        let (bytes, rest) = self
            .0
            .split_at_checked(usize::from(length))
            .ok_or_else(|| invalid("truncated dialog name"))?;
        self.0 = rest;
        if !bytes.iter().all(|b| b.is_ascii_graphic() || *b == b' ') {
            return Err(invalid("invalid dialog name"));
        }
        Ok(bytes.iter().copied().map(char::from).collect())
    }

    fn names(&mut self) -> Result<Vec<String>> {
        let mut names = Vec::new();
        loop {
            let n = self.byte()?;
            if n == 0 {
                return Ok(names);
            }
            let stem = self.string(n)?;
            if names.len() == 256 || stem.contains(['/', '\\', ':']) || stem == "." || stem == ".."
            {
                return Err(invalid("invalid dialog resource list"));
            }
            names.push(stem);
        }
    }

    fn fonts(&mut self) -> Result<Vec<Font>> {
        let mut fonts = Vec::new();
        loop {
            let n = self.byte()?;
            if n == 0xff {
                return Ok(fonts);
            }
            let font = Font {
                face: self.string(n)?,
                height: self.short()?,
                weight: self.short()?,
                italic: self.byte()? != 0,
                shadow: self.read()?.map(|b| b as i8),
                text_color: u32::from_le_bytes(self.read()?),
                shadow_color: u32::from_le_bytes(self.read()?),
            };
            if fonts.len() == 256
                || font.face.is_empty()
                || !(1..=i16::MAX as u16).contains(&font.height)
                || font.weight > 1000
            {
                return Err(invalid("invalid dialog font"));
            }
            fonts.push(font);
        }
    }

    fn piece(&mut self, textures: usize) -> Result<Option<Piece>> {
        let image = self.short()?;
        let piece = Piece {
            texture: usize::from(image & 255),
            frame: usize::from(image >> 8),
            left: self.short()?,
            top: self.short()?,
            right: self.short()?,
            bottom: self.short()?,
        };
        // Unused pieces can still have coordinates, often a zero-height edge.
        if image == u16::MAX {
            return Ok(None);
        }
        if image > i16::MAX as u16
            || piece.texture >= textures
            || piece.left >= piece.right
            || piece.top >= piece.bottom
            || piece.right > i16::MAX as u16
            || piece.bottom > i16::MAX as u16
        {
            return Err(invalid("invalid dialog piece"));
        }
        // The frame count and dimensions are checked against the actual TEX
        // when using this piece. The DAT does not include either bound.
        Ok(Some(piece))
    }
}

impl State {
    pub fn font<'a>(&self, dialogs: &'a Dialogs) -> Option<&'a Font> {
        dialogs
            .fonts
            .get(usize::try_from(*self.values.first()?).ok()?)
    }
}

impl Dialogs {
    pub fn state(&self, look: u8, state: u16) -> Option<&State> {
        self.states.get(&(look, state))
    }

    pub fn parse(bytes: &[u8]) -> Result<Self> {
        let mut r = Input(bytes);
        let size = [r.short()?, r.short()?];
        let scale = [f32::from_le_bytes(r.read()?), f32::from_le_bytes(r.read()?)];
        if size.into_iter().any(|n| n == 0 || n > i16::MAX as u16)
            || scale.into_iter().any(|n| !n.is_finite() || n <= 0.)
        {
            return Err(invalid("invalid dialog design size"));
        }
        let textures = r.names()?;
        r.names()?; // sound stems
        let mut dialogs = Self {
            size,
            scale,
            textures,
            fonts: r.fonts()?,
            states: BTreeMap::new(),
        };
        loop {
            let look = r.byte()?;
            if look == 0xff {
                break;
            }
            if dialogs.state(look, 0).is_some() {
                return Err(invalid("duplicate dialog look"));
            }
            let flags = u32::from_le_bytes(r.read()?);
            // A fixed dimension implies stretching in that direction.
            let flags = flags | ((flags & 3) << 2);
            loop {
                let number = r.short()?;
                if number == u16::MAX {
                    break;
                }
                // The installed HUD has 306 states across all looks.
                if number > i16::MAX as u16 || dialogs.states.len() >= 4096 {
                    return Err(invalid("invalid dialog state"));
                }
                let mut values = Vec::new();
                for _ in 0..r.byte()? {
                    values.push(i32::from_le_bytes(r.read()?));
                }
                let mut state = State {
                    flags,
                    values,
                    pieces: [None; 9],
                };
                if !matches!(state.values.first(), None | Some(-1))
                    && state.font(&dialogs).is_none()
                {
                    return Err(invalid("invalid dialog font index"));
                }
                for piece in &mut state.pieces {
                    *piece = r.piece(dialogs.textures.len())?;
                }
                if dialogs.states.insert((look, number), state).is_some() {
                    return Err(invalid("duplicate dialog state"));
                }
            }
            if dialogs.state(look, 0).is_none() {
                return Err(invalid("dialog look lacks normal state"));
            }
        }
        // Installed looks have one extra 0xff after the end marker.
        if dialogs.states.is_empty() || !matches!(r.0, [] | [0xff]) {
            return Err(invalid("invalid dialog end marker"));
        }
        Ok(dialogs)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn fixture() -> Vec<u8> {
        let mut b = Vec::new();
        b.extend(800_u16.to_le_bytes());
        b.extend(600_u16.to_le_bytes());
        b.extend(1_f32.to_le_bytes());
        b.extend(1.5_f32.to_le_bytes());
        b.extend(b"\x03one\x03two\0\x03tap\0");
        b.extend(b"\x04Test");
        b.extend(13_u16.to_le_bytes());
        b.extend(500_u16.to_le_bytes());
        b.extend([1, 0xff, 1]);
        b.extend(0xff112233_u32.to_le_bytes());
        b.extend(0x77000000_u32.to_le_bytes());
        b.extend([0xff, 6]); // end of fonts, look 6
        b.extend(2_u32.to_le_bytes());
        for number in [0_u16, 4098] {
            b.extend(number.to_le_bytes());
            b.push(1);
            b.extend(if number == 0 { 0_i32 } else { -1 }.to_le_bytes());
            for value in [0x0501_u16, 1, 2, 10, 13] {
                b.extend(value.to_le_bytes());
            }
            for _ in 1..9 {
                b.extend([0xff, 0xff]);
                b.extend([0; 8]);
            }
        }
        b.extend([0xff; 3]); // end of states, end of looks
        b
    }

    #[test]
    fn dialog_styles_keep_frame_and_signed_shadow_offsets() -> Result<()> {
        let mut data = fixture();
        let dialogs = Dialogs::parse(&data)?;
        assert_eq!(dialogs.size, [800, 600]);
        assert_eq!(dialogs.scale, [1., 1.5]);
        assert_eq!(dialogs.textures, ["one", "two"]);
        let state = dialogs.state(6, 0).unwrap();
        assert_eq!(state.flags, 10);
        let font = state.font(&dialogs).unwrap();
        assert_eq!(font.face, "Test");
        assert_eq!(font.shadow, [-1, 1]);
        assert_eq!(font.text_color, 0xff112233);
        assert_eq!(font.shadow_color, 0x77000000);
        assert!(font.italic);
        assert!(dialogs.state(6, 4098).unwrap().font(&dialogs).is_none());
        assert!(dialogs.state(6, 1).is_none());
        let piece = state.pieces[0].unwrap();
        assert_eq!((piece.texture, piece.frame), (1, 5));
        assert_eq!(
            [piece.left, piece.top, piece.right, piece.bottom],
            [1, 2, 10, 13]
        );
        assert!(state.pieces[1..].iter().all(Option::is_none));
        data.push(0xff);
        assert_eq!(Dialogs::parse(&data)?, dialogs);
        Ok(())
    }

    #[test]
    fn refuses_truncation_bad_state_references_and_malformed_rectangles() {
        let bytes = fixture();
        for end in 0..bytes.len() {
            assert!(Dialogs::parse(&bytes[..end]).is_err(), "end {end}");
        }
        let second = bytes.len() - 3 - (2 + 1 + 4 + 90);
        let image = second + 7;
        for (at, value) in [
            (13, b'/'),        // invalid resource stem
            (image, 2),        // texture out of bounds
            (image + 1, 0x80), // negative image
            (image + 6, 1),    // empty width
            (image + 8, 1),    // reversed height
            (image + 3, 0x80), // negative left
        ] {
            let mut bad = bytes.clone();
            bad[at] = value;
            assert!(Dialogs::parse(&bad).is_err(), "offset {at}");
        }
        let mut bad = bytes.clone();
        bad[second..second + 2].fill(0); // duplicate normal state
        assert!(Dialogs::parse(&bad).is_err());
        let mut bad = bytes.clone();
        bad[second + 3..image].copy_from_slice(&1_i32.to_le_bytes());
        assert!(Dialogs::parse(&bad).is_err());
        let mut bad = bytes.clone();
        bad[4..8].copy_from_slice(&f32::NAN.to_le_bytes());
        assert!(Dialogs::parse(&bad).is_err());
        let mut bad = bytes;
        bad.push(0);
        assert!(Dialogs::parse(&bad).is_err());
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_dialog_schemes_resolve_hud_pieces_and_font_styles() -> crate::Result<()> {
        let wd = std::env::var("MOON_WD")?;
        let archive = crate::Archive::open(std::path::Path::new(&wd))?;
        for suffix in ["", "ED", "EDs", "LC", "LCs", "UCS", "UCSs"] {
            let data = archive.interface_file(&format!("dialogs{suffix}.dat"))?;
            let dialogs = Dialogs::parse(&data)?;
            assert_eq!(dialogs.size, [640, 480]);
            assert_eq!(dialogs.scale, [1., 1.]);
            assert_eq!(
                dialogs.states.len(),
                if suffix.is_empty() { 271 } else { 306 }
            );
            if !matches!(suffix, "EDs" | "LC" | "UCSs") {
                continue;
            }
            assert!(
                dialogs
                    .state(0, 0)
                    .unwrap()
                    .pieces
                    .iter()
                    .all(Option::is_some)
            );
            let bar = dialogs.state(23, 0).unwrap();
            assert_eq!(bar.flags, 10);
            for (i, piece) in bar.pieces.iter().enumerate() {
                assert_eq!(piece.is_some(), matches!(i, 0 | 3 | 4));
            }
            let label = dialogs.state(52, 0).unwrap().font(&dialogs).unwrap();
            assert_eq!((label.face.as_str(), label.height), ("Arial", 10));
            assert_eq!(label.weight, if suffix == "LC" { 700 } else { 400 });
            assert_eq!(label.shadow, [0, 0]);
            let message = dialogs.state(50, 0).unwrap().font(&dialogs).unwrap();
            assert_eq!(message.shadow, [1, 1]);
        }
        Ok(())
    }
}
