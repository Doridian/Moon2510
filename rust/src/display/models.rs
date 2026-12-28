//! Static tactical models. Geometry and textures come from the local install
//! and are never serialized or used to identify a unit in the simulation.
use super::terrain::Reader;
use crate::{Archive, Result, geometry};
use moon2510::objective::Objective;
use moon2510::world::{Player, UnitId};
use std::collections::BTreeMap;
use std::ops::Range;

pub(super) struct Model {
    pub unit: UnitId,
    // Orthographic position including depth, light and UV. Precomputed once.
    pub vertices: Vec<[f32; 8]>,
    pub batches: Vec<(Range<u32>, Picture)>,
}

pub(super) struct Picture {
    pub size: [u32; 2],
    pub pixels: Vec<u8>,
}

#[derive(Clone, Copy)]
pub(super) struct Placement {
    pub split: usize,
    pub rect: [f32; 4],
}

impl Model {
    /// These two deployments explicitly identify their command vehicle.
    /// Ordinary skirmish units carry no visual design ID.
    pub fn load(
        data: &Archive,
        objective: Objective,
        unit: UnitId,
        player: Player,
    ) -> Result<Self> {
        let (hull, weapon) = match objective {
            Objective::Ucs(_) => ("UCSU4L1".into(), Some("UCSWDHP2".into())),
            Objective::Defense(_) => {
                let (mission, _) = data.mission("!ds_ucsmission2")?;
                let script = data.script("ls_ucs_m02")?;
                let setup = moon2510::eco::startup::audit(&script, &mission)?;
                let first = setup
                    .spawns
                    .first()
                    .filter(|s| s.player == 1)
                    .ok_or("missing command vehicle")?;
                (first.hull.clone(), first.parts[0].clone())
            }
            _ => return Err("no model for this objective".into()),
        };
        let params = data.parameters()?;
        let read = |key: &str| -> Result<_> {
            let name = params.mesh_name(key).ok_or("missing unit mesh name")?;
            Ok(geometry::read(data, name)?)
        };
        let mut nodes = read(&hull)?;
        if let Some(weapon) = weapon
            && let Some(offset) = nodes.iter().find_map(|node| node.attachments[0])
        {
            let mut turret = read(&weapon)?;
            for v in turret.iter_mut().flat_map(|node| &mut node.vertices) {
                for (x, d) in v.position.iter_mut().zip(offset) {
                    *x += d;
                }
            }
            nodes.extend(turret);
        }
        Self::build(unit, &nodes, |name| {
            Picture::read(&data.texture(name)?, player)
        })
    }

    fn build(
        unit: UnitId,
        nodes: &[geometry::Node],
        mut texture: impl FnMut(&str) -> Result<Picture>,
    ) -> Result<Self> {
        let mut groups = BTreeMap::new();
        let mut count = 0;
        for node in nodes.iter().filter(|n| !n.faces.is_empty()) {
            count += node.faces.len();
            if count > 100_000 || node.texture.len() > 255 {
                return Err("unit geometry exceeds display limits".into());
            }
            groups
                .entry(node.texture.to_ascii_lowercase())
                .or_insert_with(Vec::new)
                .push(node);
        }
        if count == 0 || groups.len() > 16 {
            return Err("invalid unit geometry or texture count".into());
        }
        let mut vertices = Vec::with_capacity(count * 3);
        let mut batches = Vec::new();
        let mut lo = [f32::INFINITY; 3];
        let mut hi = [f32::NEG_INFINITY; 3];
        for (name, nodes) in groups {
            let start = vertices.len() as u32;
            for node in nodes {
                for &index in node.faces.iter().flatten() {
                    let v = node
                        .vertices
                        .get(usize::from(index))
                        .ok_or("invalid unit face")?;
                    let out = project(v);
                    if !out.iter().all(|n| n.is_finite()) {
                        return Err("invalid projected model".into());
                    }
                    for i in 0..3 {
                        lo[i] = lo[i].min(out[i]);
                        hi[i] = hi[i].max(out[i]);
                    }
                    vertices.push(out);
                }
            }
            batches.push((start..vertices.len() as u32, texture(&name)?));
        }
        // Fit in one tactical tile and leave the top fifth for status strips.
        let span = ((hi[0] - lo[0]) / 0.98).max((hi[1] - lo[1]) / 0.77);
        if !span.is_finite() || span < 0.0001 || !(hi[2] - lo[2]).is_finite() {
            return Err("degenerate unit mesh".into());
        }
        for v in &mut vertices {
            v[0] = (v[0] - lo[0] - (hi[0] - lo[0]) * 0.5) / span;
            v[1] = (v[1] - lo[1] - (hi[1] - lo[1]) * 0.5) / span + 0.09;
            v[2] = 0.05 + 0.9 * ((v[2] - lo[2]) / (hi[2] - lo[2]).max(0.001));
        }
        Ok(Self {
            unit,
            vertices,
            batches,
        })
    }
}

// tools/review_models.js uses yaw 45 degrees, elevation 44.44, Z up
// and negated mesh Y. Keep a little extra ambient light at map scale.
fn project(v: &geometry::Vertex) -> [f32; 8] {
    let [x, y, z] = v.position;
    let [nx, ny, nz] = v.normal;
    let [u, v] = v.uv;
    let k = std::f32::consts::FRAC_1_SQRT_2;
    let (s, c) = 44.44_f32.to_radians().sin_cos();
    let d = (x - y) * k;
    let sun = (-0.397 * nx + 0.695 * ny + 0.6 * nz).clamp(0., 1.);
    let light = 0.55 + 0.65 * sun;
    [
        -(x + y) * k,
        s * d - c * z,
        -c * d - s * z,
        light,
        light,
        0.55 + 0.55 * sun,
        u,
        v,
    ]
}

impl Picture {
    // Textures use a flat, animated, damage or player image array. Read
    // intact, stationary equipment and the owning player's side color.
    fn read(bytes: &[u8], player: Player) -> Result<Self> {
        let mut r = Reader(bytes);
        let flags = r.texture_header()?;
        let mut count = 1;
        let mut selected = 0;
        for bit in [0x8000_0000, 0x4000_0000, 0x1000_0000] {
            if flags & bit != 0 {
                let n = r.word()?;
                if n == 0 || n > 64 / count {
                    return Err("invalid unit image count".into());
                }
                if bit == 0x1000_0000 && n == 16 {
                    selected = u32::from(player.0) * count;
                }
                count *= n;
            }
        }
        let mut result = None;
        for index in 0..count {
            let image = if count == 1 {
                flags
            } else {
                r.texture_header()?
            };
            if image & 2 == 0 || r.word()? != 0x8888 {
                return Err("expected RGBA unit texture".into());
            }
            let w = if image & 0x0100_0000 != 0 {
                r.word()?
            } else {
                1
            };
            let h = if image & 0x0200_0000 != 0 {
                r.word()?
            } else {
                1
            };
            let mips = if image & 4 != 0 { r.word()? } else { 1 };
            if !(1..=512).contains(&w) || !(1..=512).contains(&h) || !(1..=10).contains(&mips) {
                return Err("invalid unit texture dimensions".into());
            }
            r.take((image & 0xf_0000).count_ones() as usize * 4)?;
            let mut pixels = (w * h) as usize;
            let rgba = r.take(pixels * 4)?;
            if index == selected {
                result = Some(Self {
                    size: [w, h],
                    pixels: rgba.to_vec(),
                });
            }
            for _ in 1..mips {
                pixels /= 4;
                if pixels == 0 {
                    return Err("invalid unit texture mip count".into());
                }
                r.take(pixels * 4)?;
            }
        }
        if !r.0.is_empty() {
            return Err("trailing unit texture data".into());
        }
        result.ok_or_else(|| "missing player image".into())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::geometry::{Node, Vertex};

    #[test]
    fn malformed_texture_or_mip_is_rejected_and_team_image_is_selected() -> Result<()> {
        let mut data = Vec::<u8>::new();
        for word in [0x584554u32, 1, 0x10000000, 16] {
            data.extend(word.to_le_bytes());
        }
        for i in 0..16 {
            for word in [0x584554u32, 1, 0x03000006, 0x8888, 2, 2, 2] {
                data.extend(word.to_le_bytes());
            }
            data.extend([i; 20]);
        }
        let picture = Picture::read(&data, Player(2))?;
        assert_eq!(picture.size, [2, 2]);
        assert_eq!(picture.pixels, [2; 16]);
        for n in 0..data.len() {
            assert!(Picture::read(&data[..n], Player(2)).is_err());
        }
        data[12] = 255;
        assert!(Picture::read(&data, Player(2)).is_err());
        Ok(())
    }

    #[test]
    fn projection_fits_one_tile_and_leaves_status_bars_clear() -> Result<()> {
        let id = UnitId::new(1).unwrap();
        let mut node = Node {
            texture: "test".into(),
            vertices: [[1., 2., 0.], [-3., 0., 1.], [2., 20., 3.]]
                .map(|position| Vertex {
                    position,
                    normal: [0., 0., 1.],
                    uv: [0., 0.],
                })
                .into(),
            faces: vec![[0, 1, 2]],
            attachments: [None; 4],
        };
        let build = |node: &Node| {
            Model::build(id, std::slice::from_ref(node), |_| {
                Ok(Picture {
                    size: [1, 1],
                    pixels: vec![255; 4],
                })
            })
        };
        let model = build(&node)?;
        assert_eq!(model.vertices.len(), 3);
        for v in model.vertices {
            assert!(v[0].abs() <= 0.5);
            assert!((-0.3..=0.48).contains(&v[1]));
            assert!((0.0..1.0).contains(&v[2]));
        }
        node.faces[0][1] = u16::MAX;
        assert!(build(&node).is_err());
        node.faces[0] = [0; 3];
        assert!(build(&node).is_err());
        Ok(())
    }
}
