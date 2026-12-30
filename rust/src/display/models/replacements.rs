//! Only the render catalog consults replacement files. Index actual names once
//! so archive strings never become paths, even on case-sensitive hosts.
mod basin;
use super::{Archive, Picture, Player, Result, geometry};
use std::collections::BTreeMap;
use std::fs;
use std::io::{BufReader, Read};
use std::path::{Path, PathBuf};

const SOURCE: &str = concat!(env!("CARGO_MANIFEST_DIR"), "/../art/models");
const LIMIT: u64 = 16 * 1024 * 1024;
type Files = BTreeMap<String, PathBuf>;

fn files(dir: &Path, suffix: &str) -> Result<Files> {
    let mut paths = Files::new();
    for entry in fs::read_dir(dir)? {
        let entry = entry?;
        let path = entry.path();
        if entry.file_type()?.is_file()
            && path
                .extension()
                .is_some_and(|ext| ext.eq_ignore_ascii_case(suffix))
            && let Some(name) = path.file_stem().and_then(|v| v.to_str())
            && paths
                .insert(name.to_ascii_lowercase(), path.clone())
                .is_some()
        {
            return Err("ambiguous model filename".into());
        }
    }
    Ok(paths)
}

fn stem(key: &str) -> String {
    let file = key.rsplit(['/', '\\']).next().unwrap_or_default();
    file.rsplit_once('.')
        .map_or(file, |v| v.0)
        .to_ascii_lowercase()
}

pub(super) fn owner_palette(key: &str) -> bool {
    matches!(stem(key).as_str(), "sidecolor" | "sidecolorb")
}

// Keep the source mask's neutral wear, shading and alpha. Installed
// palettes and replacement artwork can use different hues than the HUD.
pub(super) fn color_stripes(picture: &mut Picture, owner: Player) {
    let [_, r, g, b] = crate::display::art::team(owner).to_be_bytes();
    for [red, green, blue, _] in picture.pixels.as_chunks_mut::<4>().0 {
        let low = (*red).min(*green).min(*blue);
        let chroma = (*red).max(*green).max(*blue) - low;
        [*red, *green, *blue] =
            [r, g, b].map(|v| low + ((u16::from(v) * u16::from(chroma) + 127) / 255) as u8);
    }
}

#[derive(Default)]
pub(super) struct Artwork {
    meshes: Files,
    images: Files,
}

impl Artwork {
    pub(super) fn discover() -> Self {
        if let Some(path) = std::env::var_os("MOON_MODELS") {
            return if path == "off" || path.is_empty() {
                Self::default()
            } else {
                Self::open(Path::new(&path)).unwrap_or_default()
            };
        }
        if let Ok(exe) = std::env::current_exe()
            && let Some(dir) = exe.parent()
            && let Ok(art) = Self::open(&dir.join("../share/moon2510/models"))
        {
            return art;
        }
        Self::open(Path::new(SOURCE)).unwrap_or_default()
    }

    pub(super) fn open(dir: &Path) -> Result<Self> {
        Ok(Self {
            meshes: files(&dir.join("meshes"), "msh")?,
            images: files(&dir.join("Textures"), "png")?,
        })
    }

    pub(super) fn hull(&self, data: &Archive, name: &str) -> Result<geometry::Geometry> {
        let path = self.meshes.get(&stem(name)).ok_or("no replacement hull")?;
        let mut bytes = Vec::new();
        if fs::File::open(path)?
            .take(LIMIT + 1)
            .read_to_end(&mut bytes)? as u64
            > LIMIT
        {
            return Err("oversized replacement hull".into());
        }
        Ok(geometry::replacement(data, name, &bytes)?)
    }

    fn image(&self, key: &str, player: Player) -> Option<&PathBuf> {
        let stem = stem(key);
        let frame = if stem == "sidecolorb" { player.0 } else { 0 };
        self.images
            .get(&format!("{stem}_{frame:03}"))
            .or_else(|| self.images.get(&stem))
    }

    // For a texture unique to the pack, tools/models.py::small creates
    // a TEX damage array from the complete sequence of numbered PNGs.
    pub(super) fn damage_count(&self, name: &str) -> Option<usize> {
        let prefix = format!("{name}_");
        let mut count = 0;
        for (key, _) in self.images.range(prefix.clone()..) {
            let Some(suffix) = key.strip_prefix(&prefix) else {
                break;
            };
            if suffix.len() != 3 || !suffix.bytes().all(|b| b.is_ascii_digit()) {
                continue;
            }
            if count >= 4 || suffix.parse::<usize>().ok()? != count {
                return None;
            }
            count += 1;
        }
        matches!(count, 2 | 4).then_some(count)
    }

    pub(super) fn damage_frame(&self, name: &str, index: usize) -> Option<Picture> {
        let path = self.images.get(&format!("{name}_{index:03}"))?;
        read_image(fs::File::open(path).ok()?).ok()
    }

    pub(super) fn picture(&self, key: &str, player: Player) -> Option<Result<Picture>> {
        let path = self.image(key, player)?;
        Some(
            fs::File::open(path)
                .map_err(Into::into)
                .and_then(read_image)
                .map(|mut image| {
                    if owner_palette(key) {
                        color_stripes(&mut image, player);
                    } else {
                        let name = stem(key);
                        if self.images.contains_key(&format!("{name}_001"))
                            && self.images.contains_key(&format!("{name}_000"))
                        {
                            image.source = Some(super::damage::Source::Pack(name));
                        }
                    }
                    image
                }),
        )
    }
}

fn decode(input: impl Read + std::io::Seek) -> Result<Picture> {
    let mut decoder = png::Decoder::new(BufReader::new(input));
    decoder.set_limits(png::Limits {
        bytes: 32 * 1024 * 1024,
    });
    let mut reader = decoder.read_info()?;
    let info = reader.info();
    if info.animation_control.is_some()
        || info.bit_depth != png::BitDepth::Eight
        || !matches!(info.color_type, png::ColorType::Rgb | png::ColorType::Rgba)
        || ![info.width, info.height]
            .iter()
            .all(|n| n.is_power_of_two() && *n <= 2048)
    {
        return Err("invalid replacement image".into());
    }
    let mut pixels = vec![0; reader.output_buffer_size().ok_or("image too large")?];
    let frame = reader.next_frame(&mut pixels)?;
    reader.finish()?;
    if frame.color_type == png::ColorType::Rgb {
        pixels = pixels
            .as_chunks::<3>()
            .0
            .iter()
            .flat_map(|p| [p[0], p[1], p[2], 255])
            .collect();
    }
    let mut size = [frame.width, frame.height];
    if size.contains(&2048) {
        if size.contains(&1) {
            return Err("unsupported image aspect ratio".into());
        }
        halve(&mut pixels, size[0] as usize);
        size = size.map(|v| v / 2);
    }
    Ok(Picture::new(size, pixels))
}

// Match the alpha-weighted box filter of port/render/levels.cpp.
pub(super) fn halve(pixels: &mut Vec<u8>, width: usize) {
    let row = width * 4;
    for i in 0..pixels.len() / 16 {
        let base = (i / (width / 2)) * 2 * row + (i % (width / 2)) * 8;
        let offsets = [base, base + 4, base + row, base + row + 4];
        let alpha = offsets.map(|p| u32::from(pixels[p + 3]));
        let sum = alpha.iter().sum::<u32>();
        let (weights, divisor) = if sum == 0 { ([1; 4], 4) } else { (alpha, sum) };
        for c in 0..3 {
            let weighted = offsets
                .iter()
                .zip(weights)
                .map(|(p, w)| u32::from(pixels[p + c]) * w)
                .sum::<u32>();
            pixels[4 * i + c] = ((weighted + divisor / 2) / divisor) as u8;
        }
        pixels[4 * i + 3] = ((sum + 2) / 4) as u8;
    }
    pixels.truncate(pixels.len() / 4);
}

fn read_image(file: fs::File) -> Result<Picture> {
    let mut bytes = Vec::new();
    if file.take(LIMIT + 1).read_to_end(&mut bytes)? as u64 > LIMIT {
        return Err("oversized replacement file".into());
    }
    decode(std::io::Cursor::new(bytes))
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn only_contiguous_pack_damage_arrays_are_eligible() {
        let mut art = Artwork::default();
        for (index, expected) in [(0, None), (1, Some(2)), (3, None), (2, Some(4)), (4, None)] {
            art.images.insert(format!("hull_{index:03}"), "body".into());
            assert_eq!(art.damage_count("hull"), expected);
        }
    }

    #[test]
    fn alpha_weight_and_key_selection() {
        let mut pixels = vec![0, 1, 2, 255, 250, 0, 0, 0, 252, 0, 0, 0, 254, 0, 0, 0];
        halve(&mut pixels, 2);
        assert_eq!(pixels, [0, 1, 2, 64]);
        let mut art = Artwork::default();
        art.images.insert("sidecolorb_009".into(), "blue".into());
        art.images.insert("wall_000".into(), "new".into());
        assert_eq!(
            art.image(r"dir\SideColorB.tex", Player(9)),
            Some(&"blue".into())
        );
        assert!(art.image("SideColorB.bmp", Player(1)).is_none());
        assert_eq!(art.image("DIR/WALL.tex", Player(9)), Some(&"new".into()));
        assert!(decode(std::io::Cursor::new([0; 16])).is_err());
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_catalog_keeps_original_when_texture_fails() -> Result<()> {
        use super::super::{Model, Models, Product, design};
        use moon2510::world::Building;
        let data = Archive::open(Path::new(
            &std::env::var_os("MOON_WD").ok_or("missing MOON_WD")?,
        ))?;
        let params = data.parameters()?;
        let mut art = Artwork::open(Path::new(SOURCE))?;
        let hull = design("LCBDE", Some("LCCCH1"));
        let original = Model::load(&data, &params, &hull, Player(1), None)?;
        let rendered = |art: &Artwork| {
            let mut models = Models::catalog(
                vec![],
                vec![(Product::Structure(Building::Factory), hull.clone())],
                |d, p| Model::load(&data, &params, d, p, None),
                |d, p| Model::load(&data, &params, d, p, Some(art)).ok(),
            );
            models.meshes.remove(0)
        };
        let upgraded = rendered(&art);
        assert!(upgraded.vertices != original.vertices);
        assert!(upgraded.batches.iter().any(|(_, p)| p.size.contains(&1024)));
        assert!(upgraded.vertices.iter().any(|v| v[10] == 1.));
        let corrupt = art.meshes["lcbde"].clone();
        art.images.insert("lcbden_000".into(), corrupt);
        assert!(rendered(&art).vertices == original.vertices);
        art.meshes
            .insert("lcbde".into(), art.meshes["edbhq"].clone());
        assert!(rendered(&art).vertices == original.vertices);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_artwork_is_local_to_each_peer() -> Result<()> {
        use super::super::Models;
        use moon2510::session::Session;
        let data = Archive::open(Path::new(
            &std::env::var_os("MOON_WD").ok_or("missing MOON_WD")?,
        ))?;
        let (mission, land) = data.mission("!ds_lcmission1")?;
        let mut a =
            Session::lc(land.clone(), &mission, &data.parameters()?, &data, 12)?.with_fog()?;
        let mut b = Session::restore(land, &a.save())?;
        let old = Models::with_art(&data, &a, &mission, &Artwork::default())?;
        let new = Models::with_art(&data, &b, &mission, &Artwork::open(Path::new(SOURCE))?)?;
        assert_eq!(old.initial, new.initial);
        assert_eq!(old.meshes.len(), new.meshes.len());
        assert!(
            old.meshes
                .iter()
                .zip(new.meshes)
                .any(|(a, b)| a.vertices != b.vertices)
        );
        for _ in 0..50 {
            let turn = crate::local_turn(&a, Player(1), crate::automatic_orders(&a, Player(1)))?;
            assert_eq!(a.advance(turn.clone())?, b.advance(turn)?);
        }
        assert!(a.save() == b.save());
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_buildings() -> Result<()> {
        let data = Archive::open(Path::new(
            &std::env::var_os("MOON_WD").ok_or("missing MOON_WD")?,
        ))?;
        let art = Artwork::open(Path::new(SOURCE))?;
        let mut images = std::collections::BTreeSet::new();
        for name in art.meshes.keys() {
            let hull = art.hull(&data, name)?;
            let model = super::super::Model::build(&hull.nodes, false, |key| {
                if let Some(image) = art.picture(key, Player(1)) {
                    images.insert(key.to_owned());
                    image
                } else {
                    Picture::installed(key, &data.texture(key)?, Player(1))
                }
            })
            .map_err(|e| format!("could not render {name}: {e}"))?;
            assert!(
                model
                    .batches
                    .iter()
                    .all(|(_, image)| image.size.iter().all(|n| *n <= 1024))
            );
        }
        eprintln!(
            "{} meshes, {} distinct replacement texture keys",
            art.meshes.len(),
            images.len()
        );
        assert!(art.meshes.len() >= 77 && images.len() > 20);
        Ok(())
    }
}
