//! Keep only a lookup key while choosing the intact models. Once the
//! catalog has settled, spend the remaining space on shared damage art.
use super::{
    Archive, Artwork, MODEL_BUDGET, Model, Models, Picture, Player, Result, replacements, sheet,
};
use std::{collections::BTreeMap, sync::Arc};

#[derive(Eq, PartialEq, Ord, PartialOrd)]
pub(super) enum Source {
    Archive(String, u8),
    Pack(String),
}

impl Picture {
    pub(in crate::display) fn new(size: [u32; 2], pixels: Vec<u8>) -> Self {
        Self {
            size,
            pixels,
            lamp: false,
            source: None,
        }
    }

    pub(super) fn installed(key: &str, bytes: &[u8], player: Player) -> Result<Self> {
        let sheet = sheet::parse(bytes, player)?;
        let mut picture = Self::from_sheet(key, &sheet.images[0], sheet.per_player, player);
        picture.lamp = sheet.lamp;
        if sheet.images.len() > 1 {
            let slot = if sheet.per_player { player.0 } else { 0 };
            picture.source = Some(Source::Archive(key.to_owned(), slot));
        }
        Ok(picture)
    }

    fn from_sheet(key: &str, image: &sheet::Image<'_>, per_player: bool, player: Player) -> Self {
        let mut picture = Self::new(image.size, image.pixels.to_vec());
        if per_player && replacements::owner_palette(key) {
            replacements::color_stripes(&mut picture, player);
        }
        picture
    }

    fn reduced(mut self, target: [u32; 2]) -> Self {
        while self.size != target {
            replacements::halve(&mut self.pixels, self.size[0] as usize);
            self.size = self.size.map(|v| v / 2);
        }
        self.pixels.shrink_to_fit();
        self
    }
}

fn reserve(size: [u32; 2], count: usize, budget: usize) -> Option<([u32; 2], usize)> {
    let mut target = size;
    while target[0].max(target[1]) > 256 {
        if target.iter().any(|n| n % 2 != 0) {
            return None;
        }
        target = target.map(|v| v / 2);
    }
    let cost = count * 4 * target[0] as usize * target[1] as usize;
    Some((target, budget.checked_sub(cost)?))
}

impl Source {
    fn load(
        &self,
        data: Option<&Archive>,
        art: &Artwork,
        size: [u32; 2],
        remaining: &mut usize,
    ) -> Option<Arc<[Picture]>> {
        let (key, owner) = match self {
            Self::Archive(name, slot) => (name.as_str(), Player(*slot)),
            Self::Pack(name) => (name.as_str(), Player(0)),
        };
        // Installed meshes use the TEX dimensions even for replacement
        // images. A row of numbered images can also be animation frames.
        let bytes = match data.map(|archive| archive.texture(key)) {
            Some(Ok(bytes)) => Some(bytes),
            Some(Err(e)) if e.kind() == std::io::ErrorKind::NotFound => None,
            Some(Err(_)) => return None,
            None => None,
        };
        let sheet = bytes
            .as_deref()
            .map(|b| sheet::parse(b, owner))
            .transpose()
            .ok()?;
        let count = match (&sheet, self) {
            (Some(s), Self::Pack(_)) if s.per_player => return None,
            (Some(s), _) => s.images.len(),
            (None, Self::Pack(_)) if data.is_none() => 4, // Known Basin surfaces.
            (None, Self::Pack(name)) => art.damage_count(name)?,

            _ => return None,
        };
        if !matches!(count, 2 | 4) {
            return None;
        }
        let (target, next) = reserve(size, count - 1, *remaining)?;
        let mut frames = Vec::with_capacity(count - 1);
        for i in 1..count {
            let picture = match self {
                Self::Archive(..) => {
                    let sheet = sheet.as_ref()?;
                    Picture::from_sheet(key, sheet.images.get(i)?, sheet.per_player, owner)
                }
                Self::Pack(name) => art.damage_frame(name, i)?,
            };
            if picture.size != size {
                return None;
            }
            frames.push(picture.reduced(target));
        }
        *remaining = next;
        Some(frames.into())
    }
}

impl Models {
    pub(super) fn add_damage(&mut self, data: Option<&Archive>, art: &Artwork) {
        let mut remaining = MODEL_BUDGET - self.meshes.iter().map(Model::bytes).sum::<usize>();
        let mut cache = BTreeMap::new();
        for model in &mut self.meshes {
            for (index, (_, picture)) in model.batches.iter_mut().enumerate() {
                let Some(source) = picture.source.take() else {
                    continue;
                };
                let frames =
                    cache
                        .entry((source, picture.size))
                        .or_insert_with_key(|(source, size)| {
                            source.load(data, art, *size, &mut remaining)
                        });
                if let Some(frames) = frames {
                    model.damage.insert(index, frames.clone());
                }
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::models::{Product, design};

    #[test]
    fn only_installed_unlit_full_alpha_surfaces_use_the_lamp_pass() -> Result<()> {
        let pixel = [20, 30, 40, 127];
        assert!(!Picture::new([1, 1], pixel.to_vec()).lamp);
        for (extra, lamp) in [
            (0, false),
            (0x20, false),
            (0x400, false),
            (0x410, false),
            (0x420, true),
            (0x640, true),
        ] {
            let mut bytes = Vec::new();
            for word in [0x584554u32, 1, 2 | extra, 0x8888] {
                bytes.extend(word.to_le_bytes());
            }
            bytes.extend(pixel);
            let picture = Picture::installed("panel.tex", &bytes, Player(0))?;
            assert_eq!(picture.lamp, lamp);
            assert_eq!(picture.pixels, pixel);
        }
        Ok(())
    }

    #[test]
    fn only_named_player_palettes_use_the_hud_color() -> Result<()> {
        let mut bytes = Vec::new();
        for word in [0x584554u32, 1, 0x1000_0000, 16] {
            bytes.extend(word.to_le_bytes());
        }
        for slot in 0..16 {
            for word in [0x584554u32, 1, 2, 0x8888] {
                bytes.extend(word.to_le_bytes());
            }
            bytes.extend([0, 255, 0, slot]);
        }
        for slot in 0..16 {
            let owner = Player(slot);
            let [_, r, g, b] = crate::display::art::team(owner).to_be_bytes();
            for key in [r"Textures\SIDECOLOR.tex", "textures/SideColorB.tex"] {
                let image = Picture::installed(key, &bytes, owner)?;
                assert_eq!(image.pixels, [r, g, b, slot]);
            }
            let other = Picture::installed("MySideColor.tex", &bytes, owner)?;
            assert_eq!(other.pixels, [0, 255, 0, slot]);
        }
        // A single authored texture is not an installed player array.
        let single = Picture::installed("SideColor.tex", &bytes[16..36], Player(2))?;
        assert_eq!(single.pixels, [0, 255, 0, 0]);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_factory_lamps_are_separate_from_hull_surfaces() -> Result<()> {
        let wd = std::path::PathBuf::from(std::env::var_os("MOON_WD").ok_or("missing MOON_WD")?);
        let data = Archive::open(&wd)?;
        let params = data.parameters()?;
        for key in ["EDBFA", "LCBBF", "UCSBFA"] {
            let model = Model::load(&data, &params, &design(key, None), Player(1), None)?;
            assert!(model.batches.iter().any(|(_, p)| !p.lamp), "{key} hull");
            assert!(
                model.batches.iter().any(|(_, p)| {
                    p.lamp
                        && p.pixels
                            .as_chunks::<4>()
                            .0
                            .iter()
                            .any(|rgba| (1..255).contains(&rgba[3]))
                }),
                "{key} lights"
            );
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_lc_player_two_stripes_match_hud() -> Result<()> {
        use moon2510::parameters::{LC_DEFENDER, LC_DEFENDER_GUN};
        let wd = std::path::PathBuf::from(std::env::var_os("MOON_WD").ok_or("missing MOON_WD")?);
        let data = Archive::open(&wd)?;
        let params = data.parameters()?;
        let owner = Player(2);
        let [_, r, g, b] = crate::display::art::team(owner).to_be_bytes();
        for (appearance, key) in [
            (design(LC_DEFENDER, Some(LC_DEFENDER_GUN)), "SideColor.tex"),
            (design("LCBBF", None), "SideColorB.tex"),
        ] {
            let model = Model::load(&data, &params, &appearance, owner, None)?;
            let bytes = data.texture(key)?;
            let sheet = sheet::parse(&bytes, owner)?;
            let source = &sheet.images[0];
            let painted = Picture::installed(key, &bytes, owner)?;
            assert!(
                model
                    .batches
                    .iter()
                    .any(|(_, image)| image.size == source.size && image.pixels == painted.pixels)
            );
            // Each channel should match the HUD at the swatch's original
            // brightness, within half a channel value after rounding.
            let mut colored = false;
            for (raw, pixel) in source
                .pixels
                .as_chunks::<4>()
                .0
                .iter()
                .zip(painted.pixels.as_chunks::<4>().0)
            {
                let low = raw[0].min(raw[1]).min(raw[2]);
                let chroma = raw[0].max(raw[1]).max(raw[2]) - low;
                colored |= chroma > 0;
                assert_eq!(raw[3], pixel[3]);
                for (&value, channel) in pixel.iter().zip([r, g, b]) {
                    let tint = (i32::from(value) - i32::from(low)) * 255;
                    assert!((tint - i32::from(channel) * i32::from(chroma)).abs() <= 127);
                }
            }
            assert!(colored);
        }
        Ok(())
    }

    #[test]
    fn only_whole_sets_fit_the_remaining_budget() {
        let cost = 3 * 256 * 128 * 4;
        assert_eq!(reserve([1024, 512], 3, cost), Some(([256, 128], 0)));
        assert_eq!(reserve([1024, 512], 3, cost - 1), None);
        assert_eq!(reserve([257, 128], 1, MODEL_BUDGET), None);
        assert_eq!(reserve([512, 1], 1, MODEL_BUDGET), None);
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_damage_survives_catalog_selection() -> Result<()> {
        use moon2510::world::Building;
        let wd = std::path::PathBuf::from(std::env::var_os("MOON_WD").ok_or("missing MOON_WD")?);
        let data = Archive::open(&wd)?;
        let load = |art: &Artwork| -> Result<_> {
            let model = Models::load_catalog(
                &data,
                data.parameters()?,
                vec![],
                vec![(
                    Product::Structure(Building::Factory),
                    design("LCBDE", Some("LCCCH1")),
                )],
                art,
            )?;
            Ok(model.meshes.into_iter().next().unwrap())
        };
        let original = load(&Artwork::default())?;
        let pack = Artwork::open(
            std::path::Path::new(env!("CARGO_MANIFEST_DIR"))
                .join("../art/models")
                .as_path(),
        )?;
        let replacement = load(&pack)?;
        assert!(original.vertices != replacement.vertices);
        for model in [&original, &replacement] {
            assert!(model.damage.values().any(|frames| frames.len() == 3));
            for (&index, frames) in &model.damage {
                let base = &model.batches[index].1;
                assert!(
                    frames
                        .iter()
                        .all(|image| image.size.iter().all(|&n| n <= 256))
                );
                assert!(frames.iter().all(|image| image.pixels != base.pixels));
            }
        }
        assert!(
            replacement
                .damage
                .keys()
                .any(|&index| replacement.batches[index].1.size.contains(&1024))
        );
        Ok(())
    }
}
