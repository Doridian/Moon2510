//! Decorative scenery from a verified public placement roster. These
//! positions are never unit IDs, movement obstacles or selectable targets.
use super::{
    Archive, Mission, Model, Models, Parameters, Picture, Player, Result, geometry, sheet,
};
use moon2510::{
    mesh::{Footprint, Mesh},
    mission::Layer,
    world::Pos,
};
use std::collections::{BTreeMap, BTreeSet};

const MAX_TREES: usize = 4096;
const TREE_BUDGET: usize = 2 * 1024 * 1024;
pub(super) type Trees = BTreeMap<String, Vec<(Pos, u8)>>;

// The verified PA_TREE families have ordinary one-tile NET meshes.
// Avoid interpreting other scenery (walls, bridges or pickups) as plants.
fn species(entry: &str) -> Option<&str> {
    let suffix = entry.strip_prefix("PA_TREE")?;
    (suffix.len() == 2 && matches!(suffix.parse::<u8>(), Ok(10..=24 | 30..=39))).then_some(suffix)
}

pub(super) fn placements(params: &Parameters, mission: &Mission) -> Trees {
    let mut trees = Trees::new();
    let mut used = BTreeSet::new();
    for p in mission.placements() {
        if p.at.layer != Layer::Surface || !p.parts.is_empty() || p.entry.len() != 9 {
            continue;
        }
        let key = p.entry.to_ascii_uppercase();
        let Some(id) = species(&key) else { continue };
        let Some(mesh) = params.mesh_name(&key) else {
            continue;
        };
        if !matches!(params.kind(&key), Some(0x201 | 0x20201))
            || !mesh.eq_ignore_ascii_case(&format!("NET{id}"))
        {
            continue;
        }
        let at = Pos {
            x: p.at.x,
            y: p.at.y,
        };
        if used.insert(at) {
            trees
                .entry(mesh.to_owned())
                .or_default()
                .push((at, p.facing));
            if used.len() == MAX_TREES {
                break;
            }
        }
    }
    trees
}

fn tree(data: &Archive, name: &str) -> Result<Model> {
    let bytes = data.mesh_bytes(name)?;
    if Mesh::parse(&bytes)?.footprint(64)? != Footprint::SINGLE {
        return Err("unsupported tree footprint".into());
    }
    let mesh = geometry::parse(&bytes)?;
    // Fit all bearings to one tile. Keep only the intact, unowned image
    // with the original canopy alpha, shared by every copy of this tree.
    Model::build(&mesh.nodes, true, |texture| {
        let bytes = data.texture(texture)?;
        let sheet = sheet::parse(&bytes, Player(0))?;
        if sheet.lamp || sheet.per_player {
            return Err("unsupported tree surface".into());
        }
        let image = &sheet.images[0];
        Ok(Picture::new(image.size, image.pixels.to_vec()))
    })
}

impl Models {
    pub(super) fn add_foliage(&mut self, data: &Archive, trees: Trees, available: &mut usize) {
        // Reserve only the bytes used by decoded species, after the base
        // catalog and before optional replacements or damage frames.
        let mut remaining = (*available).min(TREE_BUDGET);
        for (name, sites) in trees {
            if remaining == 0 {
                break;
            }
            let Ok(model) = tree(data, &name) else {
                continue;
            };
            let Some(left) = remaining.checked_sub(model.bytes()) else {
                continue;
            };
            remaining = left;
            *available -= model.bytes();
            let index = self.meshes.len();
            self.meshes.push(model);
            self.foliage
                .extend(sites.into_iter().map(|(at, facing)| (at, facing, index)));
        }
    }

    pub(in crate::display) fn foliage(
        &self,
    ) -> impl ExactSizeIterator<Item = (Pos, u8, usize)> + '_ {
        self.foliage.iter().copied()
    }
}

#[cfg(test)]
mod tests {
    use super::super::{Artwork, Deployment, Facing, Session, project};
    use super::*;
    use crate::display::facing::placed_angle;

    #[test]
    fn only_verified_tree_families_are_decorations() {
        for id in ["10", "24", "30", "39"] {
            assert_eq!(species(&format!("PA_TREE{id}")), Some(id));
        }
        for key in [
            "PA_TREE09",
            "PA_TREE25",
            "PA_TREE40",
            "PA_TREE110",
            "UCSWALL",
            "NEAAMMO",
        ] {
            assert_eq!(species(key), None);
        }
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_aegeansea_trees_share_meshes_and_survive_restore() -> Result<()> {
        let data = Archive::open(std::path::Path::new(&std::env::var("MOON_WD")?))?;
        let (mission, land) = data.mission("aegeansea")?;
        let params = data.parameters()?;
        let game = Deployment::read(land.clone(), &mission, &params, 12)?
            .start(4)?
            .with_fog()?;
        let save = game.save();
        let models = Models::with_art(&data, &game, &mission, &Artwork::default())?;
        let trees = models.foliage().collect::<Vec<_>>();
        assert_eq!(trees.len(), 710);
        assert_eq!(
            trees.iter().map(|t| t.0).collect::<BTreeSet<_>>().len(),
            710
        );
        let indices = trees.iter().map(|t| t.2).collect::<BTreeSet<_>>();
        assert_eq!(indices.len(), 25);
        assert!(
            game.world()
                .units()
                .filter_map(|u| models.resolve(u, game.world()))
                .all(|idx| !indices.contains(&idx))
        );
        assert!(
            indices
                .iter()
                .map(|&i| models.meshes[i].bytes())
                .sum::<usize>()
                <= TREE_BUDGET
        );
        for &i in &indices {
            let m = &models.meshes[i];
            assert!(m.damage.is_empty());
            assert!(
                m.batches.iter().any(|(_, image)| image
                    .pixels
                    .as_chunks::<4>()
                    .0
                    .iter()
                    .any(|p| p[3] == 0))
            );
            let [cx, cy, _, scale] = m.bounds;
            for angle in [0, 64, 128, 192].map(placed_angle) {
                let facing = Facing {
                    hull: angle,
                    turret: angle,
                };
                for &[x, y, z, ..] in &m.vertices {
                    let [u, v, _] = project([x, y, z, 0., 0.], facing);
                    assert!(((u - cx) * scale).abs() < 0.5);
                    assert!(((v - cy) * scale + 0.09).abs() < 0.5);
                }
            }
        }
        assert_eq!(game.save(), save);
        let restored = Session::restore(land, &save)?;
        let reloaded = Models::with_art(&data, &restored, &mission, &Artwork::default())?;
        assert!(reloaded.foliage().eq(trees));
        assert_eq!(restored.save(), save);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_mare_nectaris_skips_other_scenery_and_missing_trees() -> Result<()> {
        let data = Archive::open(std::path::Path::new(&std::env::var("MOON_WD")?))?;
        let (mission, land) = data.mission("marenectaris")?;
        let game = Deployment::read(land, &mission, &data.parameters()?, 12)?.start(5)?;
        let mut models = Models::with_art(&data, &game, &mission, &Artwork::default())?;
        assert_eq!(models.foliage().len(), 0);
        let count = models.meshes.len();
        let site = (Pos { x: 4, y: 5 }, 64);
        let mut available = TREE_BUDGET;
        models.add_foliage(
            &data,
            Trees::from([
                ("missing_tree".into(), vec![site]),
                ("net24".into(), vec![(Pos { x: 5, y: 6 }, 192)]),
            ]),
            &mut available,
        );
        assert!(models.foliage().eq([(Pos { x: 5, y: 6 }, 192, count)]));
        Ok(())
    }
}
