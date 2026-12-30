//! Optional building artwork for the built-in Basin. Its construction
//! masks, prices and unit designs never come from this directory.
use super::{Artwork, LIMIT, Picture, Result, fs, geometry, stem};
use crate::display::models::{Model, Models, Product, builders::Kind, design};
use moon2510::{session::Session, world::Building};
use std::io::Read;

const STRUCTURES: [(Building, &str); 3] = [
    (Building::Base, "EDBBA"),
    (Building::PowerPlant, "EDBPP"),
    (Building::Refinery, "EDBRE"),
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

impl Models {
    pub(in crate::display) fn basin(game: &Session) -> Option<Self> {
        let world = game.world();
        if !world.builder_skirmish() || world.factory_race().is_some() {
            return None;
        }
        Artwork::discover().basin_catalog(game)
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

    pub(in crate::display::models) fn basin_catalog(&self, game: &Session) -> Option<Models> {
        // Only these known structures have a mapping on Basin. Resolve each
        // mesh once, then apply the normal catalog budget and per-slot tint.
        let mut products = Vec::new();
        let mut geometry = std::collections::BTreeMap::new();
        for (building, name) in STRUCTURES {
            let Ok(mesh) = self.basin_geometry(name) else {
                continue;
            };
            geometry.insert(name, mesh);
            for player in game.world().players() {
                let product = Product::Skirmish(player, Kind::Structure(building));
                products.push((product, design(name, None)));
            }
        }
        let models = Models::catalog(
            Vec::new(),
            products,
            |appearance, owner| {
                let mesh = &geometry[appearance.hull.as_str()];
                Model::build(&mesh.nodes, false, |texture| {
                    self.picture(texture, owner)
                        .unwrap_or_else(|| trim(texture))
                })
            },
            |_, _| None,
        );
        (!models.meshes.is_empty()).then_some(models)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use moon2510::{skirmish, world::Player};

    #[test]
    fn missing_pack_keeps_basin_playable_with_symbols() -> Result<()> {
        let game = skirmish::builders(2, 12)?;
        assert!(Artwork::default().basin_catalog(&game).is_none());
        Ok(())
    }

    #[test]
    #[ignore = "requires the repository art/models directory"]
    fn offscreen_triangle_basin_building_pack_survives_missing_parts() -> Result<()> {
        let game = skirmish::builders(4, 12)?.with_fog()?;
        let saved = game.save();
        let mut art = Artwork::open(std::path::Path::new(super::super::SOURCE))?;
        let models = art.basin_catalog(&game).expect("bundled structures");
        for (kind, name) in STRUCTURES {
            let mut indices = std::collections::BTreeSet::new();
            for player in game.world().players() {
                let index = models
                    .preview_index(player, kind)
                    .unwrap_or_else(|| panic!("missing {name} for {player:?}"));
                assert!(indices.insert(index));
                assert!(!models.meshes[index].vertices.is_empty());
            }
        }
        assert_eq!(models.preview_index(Player(0), Building::Mine), None);
        drop(models);
        art.meshes.remove("edbba");
        art.images.retain(|key, _| !key.starts_with("edbpp"));
        let restored = Session::restore(game.world().land().clone(), &saved)?;
        let partial = art.basin_catalog(&restored).unwrap();
        for owner in game.world().players() {
            assert!(partial.preview_index(owner, Building::Refinery).is_some());
            assert_eq!(partial.preview_index(owner, Building::Base), None);
            assert_eq!(partial.preview_index(owner, Building::PowerPlant), None);
        }
        assert_eq!(saved, restored.save());
        Ok(())
    }
}
