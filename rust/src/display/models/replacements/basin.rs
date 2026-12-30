//! Optional building artwork for the built-in Basin. Its construction
//! masks, prices and unit designs never come from this directory.
use super::{Artwork, LIMIT, Picture, Result, fs, geometry, stem};
use crate::display::models::{Model, Models, Product, builders::Kind, design};
use moon2510::{
    session::Session,
    world::{Building, Player},
};
use std::{collections::BTreeMap, io::Read, sync::Arc};

const STRUCTURES: [(Building, &str, &str); 3] = [
    (Building::Base, "EDBBA", "edbban"),
    (Building::PowerPlant, "EDBPP", "edbpp"),
    (Building::Refinery, "EDBRE", "edbren"),
];

// Two small detail surfaces in the repository's meshes still name
// installed textures. Use local steel slats and banded metal on Basin
// only. Missing hull or team artwork still falls back to a symbol.
fn trim(texture: &str) -> Result<Picture> {
    let stripes: [[u8; 3]; 8] = match stem(texture).as_str() {
        "edslot" => [
            [33, 36, 40],
            [42, 46, 48],
            [51, 54, 55],
            [58, 60, 60],
            [75, 78, 77],
            [102, 106, 103],
            [153, 153, 139],
            [70, 76, 76],
        ],
        "edbt" => [
            [70, 66, 59],
            [100, 91, 74],
            [157, 141, 110],
            [182, 166, 131],
            [149, 135, 107],
            [118, 109, 93],
            [90, 82, 68],
            [48, 48, 45],
        ],
        _ => return Err("missing building texture".into()),
    };
    let pixels = stripes
        .into_iter()
        .flat_map(|[r, g, b]| [r, g, b, 255].repeat(8))
        .collect();
    Ok(Picture {
        size: [8, 8],
        pixels,
    })
}

// Reuse the wear and dark stripes from the local mask. The pack's
// default faction colors differ from the built-in skirmish slot colors.
fn color_stripes(picture: &mut Picture, owner: Player) {
    let [_, r, g, b] = crate::display::art::team(owner).to_be_bytes();
    for [red, green, blue, _] in picture.pixels.as_chunks_mut::<4>().0 {
        let low = (*red).min(*green).min(*blue);
        let chroma = (*red).max(*green).max(*blue) - low;
        [*red, *green, *blue] =
            [r, g, b].map(|v| low + ((u16::from(v) * u16::from(chroma) + 127) / 255) as u8);
    }
}

impl Models {
    pub(in crate::display) fn built_in(game: &Session) -> Option<Self> {
        let world = game.world();
        if std::env::var_os("MOON_MODELS").is_some_and(|v| v == "off" || v.is_empty()) {
            return None;
        }
        let mut models = Self::default();
        if world.builder_skirmish() && world.factory_race().is_none() {
            return Some(Artwork::discover().basin_catalog(game));
        }
        if !world.stock_skirmish() || world.land() != &moon2510::land::Land::arena() {
            return None;
        }
        models.add_skirmish_models(world);
        (!models.meshes.is_empty()).then_some(models)
    }
}

impl Artwork {
    fn basin_geometry(&self, name: &str) -> Result<geometry::Geometry> {
        let path = self
            .meshes
            .get(&name.to_ascii_lowercase())
            .ok_or("missing building")?;
        let mut bytes = Vec::new();
        fs::File::open(path)?
            .take(LIMIT + 1)
            .read_to_end(&mut bytes)?;
        if bytes.len() as u64 > LIMIT {
            return Err("oversized building mesh".into());
        }
        Ok(geometry::parse(&bytes)?)
    }

    // Keep the three optional frames together so damage never makes a
    // structure jump back to its intact appearance partway through a fight.
    fn damage_frames(
        &self,
        key: &str,
        size: [u32; 2],
        remaining: &mut usize,
    ) -> Option<Arc<[Picture; 3]>> {
        self.images.get(&format!("{key}_000"))?;
        let mut reduced = size;
        while reduced.into_iter().max()? > 256 {
            if reduced.contains(&1) {
                return None;
            }
            reduced = reduced.map(|v| v / 2);
        }
        let next = remaining.checked_sub(3 * 4 * reduced[0] as usize * reduced[1] as usize)?;
        let frame = |i| {
            let path = self.images.get(&format!("{key}_{i:03}"))?;
            let mut image = super::read_image(fs::File::open(path).ok()?).ok()?;
            if image.size != size {
                return None;
            }
            while image.size != reduced {
                super::halve(&mut image.pixels, image.size[0] as usize);
                image.size = image.size.map(|v| v / 2);
            }
            Some(image)
        };
        let frames = [frame(1)?, frame(2)?, frame(3)?];
        *remaining = next;
        Some(Arc::new(frames))
    }

    pub(in crate::display::models) fn basin_catalog(&self, game: &Session) -> Models {
        // Only these known structures have a mapping on Basin. Resolve each
        // mesh once, then apply the normal catalog budget and per-slot tint.
        let mut products = Vec::new();
        let mut geometry = BTreeMap::new();
        let mut surfaces = BTreeMap::new();
        for (building, name, key) in STRUCTURES {
            let Ok(mesh) = self.basin_geometry(name) else {
                continue;
            };
            geometry.insert(name, (mesh, key));
            for player in game.world().players() {
                let product = Product::Skirmish(player, Kind::Structure(building));
                products.push((product, design(name, None)));
            }
        }
        let mut models = Models::catalog(
            Vec::new(),
            products,
            |appearance, owner| {
                let (mesh, key) = &geometry[appearance.hull.as_str()];
                let mut batch = 0;
                Model::build(&mesh.nodes, false, |texture| {
                    let mut picture = self
                        .picture(texture, owner)
                        .unwrap_or_else(|| trim(texture))?;
                    let surface = stem(texture);
                    if surface == "sidecolorb" {
                        color_stripes(&mut picture, owner);
                    } else if surface == *key {
                        surfaces.insert(*key, (batch, picture.size));
                    }
                    batch += 1;
                    Ok(picture)
                })
            },
            |_, _| None,
        );
        // Give every intact model priority, including vehicles. Only the
        // base material changes. The team stripes retain their own batch.
        models.add_skirmish_models(game.world());
        let mut remaining = crate::display::models::MODEL_BUDGET
            - models.meshes.iter().map(Model::bytes).sum::<usize>();
        for (building, _, key) in STRUCTURES {
            if let Some(&(batch, size)) = surfaces.get(key)
                && let Some(frames) = self.damage_frames(key, size, &mut remaining)
            {
                for owner in game.world().players() {
                    if let Some(index) = models.preview_index(owner, building) {
                        models.meshes[index].damage.insert(batch, frames.clone());
                    }
                }
            }
        }
        models
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use moon2510::skirmish;

    #[test]
    fn team_stripes_use_the_hud_palette_and_keep_shading_and_alpha() {
        for slot in 0..4 {
            let owner = Player(slot);
            let mut sample = Picture {
                size: [2, 1],
                pixels: vec![255, 255, 0, 160, 32, 32, 32, 200],
            };
            color_stripes(&mut sample, owner);
            let [_, r, g, b] = crate::display::art::team(owner).to_be_bytes();
            assert_eq!(sample.pixels, [r, g, b, 160, 32, 32, 32, 200]);
        }
    }

    #[test]
    fn damage_thresholds_use_lost_health_without_overflow() -> Result<()> {
        let game = skirmish::builders(2, 12)?;
        let models = Artwork::default().basin_catalog(&game);
        let model = &models.meshes[models.preview_index(Player(0), Building::Mine).unwrap()];
        let intact = model.instance([0.; 4], Default::default());
        for (hp, expected) in [
            (101, 0),
            (100, 0),
            (75, 0),
            (74, 1),
            (50, 1),
            (49, 2),
            (25, 2),
            (24, 3),
            (0, 3),
        ] {
            let instance = intact.with_health(hp, 100);
            assert_eq!(instance.damage, expected, "HP {hp}");
            assert_eq!(instance.preview().damage, 0);
            assert_eq!(instance.constructing(0.2).damage, 0);
        }
        assert_eq!(intact.with_health(0, 0).damage, 0);
        assert_eq!(intact.with_health(1, u16::MAX).damage, 3);
        Ok(())
    }

    #[test]
    fn missing_pack_keeps_basin_playable_with_symbols() -> Result<()> {
        let game = skirmish::builders(2, 12)?;
        let models = Artwork::default().basin_catalog(&game);
        assert!(models.preview_index(Player(0), Building::Base).is_none());
        assert!(models.preview_index(Player(0), Building::Mine).is_some());
        Ok(())
    }

    #[test]
    #[ignore = "requires the repository art/models directory"]
    fn offscreen_triangle_basin_building_pack_survives_missing_parts() -> Result<()> {
        let game = skirmish::builders(4, 12)?.with_fog()?;
        let saved = game.save();
        let mut art = Artwork::open(std::path::Path::new(super::super::SOURCE))?;
        let models = art.basin_catalog(&game);
        assert_eq!(models.meshes.len(), 36);
        for (kind, name, _) in STRUCTURES {
            let mut shared = None;
            let mut indices = std::collections::BTreeSet::new();
            for player in game.world().players() {
                let index = models
                    .preview_index(player, kind)
                    .unwrap_or_else(|| panic!("missing {name} for {player:?}"));
                assert!(indices.insert(index));
                let mesh = &models.meshes[index];
                assert!(!mesh.vertices.is_empty());
                assert_eq!(mesh.damage.len(), 1, "{name}");
                let frames = mesh.damage.values().next().unwrap();
                assert!(Arc::ptr_eq(shared.get_or_insert(frames), frames));
                assert!(frames.iter().all(|p| p.size == [256, 256]));
            }
        }
        assert!(models.preview_index(Player(0), Building::Mine).is_some());
        drop(models);
        art.meshes.remove("edbba");
        art.images.retain(|key, _| !key.starts_with("edbpp"));
        let restored = Session::restore(game.world().land().clone(), &saved)?;
        art.images.remove("edbren_002");
        let partial = art.basin_catalog(&restored);
        for owner in game.world().players() {
            let intact = partial.preview_index(owner, Building::Refinery).unwrap();
            assert!(partial.meshes[intact].damage.is_empty());
            assert_eq!(partial.preview_index(owner, Building::Base), None);
            assert_eq!(partial.preview_index(owner, Building::PowerPlant), None);
        }
        assert_eq!(saved, restored.save());
        Ok(())
    }
}
