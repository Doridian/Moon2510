//! Visual geometry only. Mesh occupancy and simulation use the integer
//! header in the library. See tools/msh.py for the static pose reference.
use moon2510::archive::Archive;
use moon2510::mesh::Mesh;
use std::io::{self, ErrorKind, Result};

#[derive(Clone, Copy, Debug)]
pub struct Vertex {
    pub position: [f32; 3],
    pub normal: [f32; 3],
    pub uv: [f32; 2],
}

#[derive(Clone, Debug)]
pub struct Node {
    pub vertices: Vec<Vertex>,
    pub faces: Vec<[u16; 3]>,
    pub texture: String,
    pub attachments: [Option<[f32; 3]>; 4],
}

type Matrix = [f32; 16];
const IDENTITY: Matrix = [
    1., 0., 0., 0., 0., 1., 0., 0., 0., 0., 1., 0., 0., 0., 0., 1.,
];
const HEADER: usize = 0x368;

fn invalid(reason: &str) -> io::Error {
    io::Error::new(ErrorKind::InvalidData, reason)
}

struct Reader<'a>(&'a [u8]);

impl<'a> Reader<'a> {
    fn take(&mut self, n: usize) -> Result<&'a [u8]> {
        let (data, rest) = self
            .0
            .split_at_checked(n)
            .ok_or_else(|| invalid("short geometry stream"))?;
        self.0 = rest;
        Ok(data)
    }
    fn word(&mut self) -> Result<u32> {
        Ok(u32::from_le_bytes(
            self.take(4)?.try_into().expect("four bytes"),
        ))
    }
    fn array(&mut self, stride: usize) -> Result<&'a [u8]> {
        let count = self.word()? as usize;
        self.take(
            count
                .checked_mul(stride)
                .ok_or_else(|| invalid("oversized mesh array"))?,
        )
    }
}

fn floats<const N: usize>(data: &[u8]) -> Result<[f32; N]> {
    let mut values = [0.; N];
    if data.len() != N * 4 {
        return Err(invalid("wrong mesh vector size"));
    }
    for (value, bytes) in values.iter_mut().zip(data.as_chunks::<4>().0) {
        *value = f32::from_le_bytes(*bytes);
        if !value.is_finite() {
            return Err(invalid("nonfinite mesh vector"));
        }
    }
    Ok(values)
}

fn key<const N: usize>(data: &[u8], frame: usize) -> Result<Option<[f32; N]>> {
    let count = data.len() / (N * 4);
    if count == 0 {
        return Ok(None);
    }
    let at = frame.min(count - 1) * N * 4;
    floats(&data[at..at + N * 4]).map(Some)
}

// Row vectors. The child matrix acts before its inherited transform.
fn compose(child: Matrix, parent: Matrix) -> Matrix {
    std::array::from_fn(|i| {
        (0..4)
            .map(|k| child[(i / 4) * 4 + k] * parent[k * 4 + i % 4])
            .sum()
    })
}

fn transform(m: &Matrix, v: [f32; 3], point: bool) -> Result<[f32; 3]> {
    let result = std::array::from_fn(|i| {
        v[0] * m[i] + v[1] * m[i + 4] + v[2] * m[i + 8] + if point { m[i + 12] } else { 0. }
    });
    if result
        .iter()
        .any(|v| !v.is_finite() || v.abs() > 1_000_000.)
    {
        return Err(invalid("mesh transform outside display range"));
    }
    Ok(result)
}

fn mount(header: &[u8], index: usize, matrix: &Matrix) -> Result<Option<[f32; 3]>> {
    // MI slots 5..8 in the fixed-point slot table.
    let at = 0x1d8 + 8 * (index + 4);
    let v: [i16; 3] = std::array::from_fn(|axis| {
        let i = at + axis * 2;
        i16::from_le_bytes([header[i], header[i + 1]])
    });
    if v.contains(&i16::MIN) {
        return Ok(None);
    }
    transform(matrix, v.map(|x| f32::from(x) / 256.), true).map(Some)
}

fn vertex(blocks: &[u8], i: usize, matrix: &Matrix) -> Result<Vertex> {
    // The ten fields of each group of four vertices are stored by lane.
    let base = i / 4 * 160 + i % 4 * 4;
    let mut v = [0.; 8];
    for (k, value) in v.iter_mut().enumerate() {
        let at = base + k * 16;
        *value = floats::<1>(&blocks[at..at + 4])?[0];
    }
    let position = transform(matrix, [v[0], v[1], v[2]], true)?;
    let normal = transform(matrix, [v[3], v[4], v[5]], false)?;
    let len = normal.iter().map(|v| v * v).sum::<f32>().sqrt();
    let normal = if len > 0. {
        normal.map(|n| n / len)
    } else {
        [0., 0., 1.]
    };
    Ok(Vertex {
        position,
        normal,
        uv: [v[6], v[7]],
    })
}

pub fn read(data: &Archive, name: &str) -> Result<Vec<Node>> {
    parse(&data.mesh_bytes(name)?)
}

fn parse(bytes: &[u8]) -> Result<Vec<Node>> {
    if Mesh::parse(bytes)?.is_tree() {
        return Err(invalid("tree mesh has no standalone geometry"));
    }
    let (header, body) = bytes.split_at(HEADER);
    let mut r = Reader(body);
    let closes = r.word()? as usize;
    let mut stack = Vec::new();
    let mut matrix = IDENTITY;
    let mut nodes = Vec::new();
    loop {
        if nodes.len() >= 4096 {
            return Err(invalid("too many mesh nodes"));
        }
        let count = r.word()? as usize;
        let blocks = r.array(160)?;
        if count > 65536 || count.div_ceil(4) != blocks.len() / 160 {
            return Err(invalid("invalid mesh vertex count"));
        }
        let flags = r.word()?;
        let name = r.array(1)?;
        if name.len() > 1024 || name.contains(&0) {
            return Err(invalid("invalid node texture name"));
        }
        let texture = name.iter().copied().map(char::from).collect();
        let triangles = r.array(8)?;
        let scales = r.array(12)?;
        let translations = r.array(12)?;
        let rotations = r.array(64)?;
        let animation = r.word()? as usize;
        let position = floats::<3>(r.take(12)?)?;
        r.take(1)?; // barrel ID, at rest
        let more = r.word()?;
        for _ in 0..flags & 255 {
            matrix = stack
                .pop()
                .ok_or_else(|| invalid("mesh hierarchy underflow"))?;
        }
        // Match GeometryMesh::is_whole in src/mesh.cpp.
        if animation >= 4 {
            return Err(invalid("unknown mesh animation"));
        }
        if flags & 0x800 != 0 {
            if stack.len() >= 10 {
                return Err(invalid("mesh hierarchy too deep"));
            }
            stack.push(matrix);
            let frame = header[19 - animation].saturating_sub(1) as usize;
            let viewer_faced = flags & 0x100 != 0;
            let mut base = IDENTITY;
            let shift = if viewer_faced {
                position
            } else {
                key(translations, frame)?.unwrap_or(position)
            };
            base[12..15].copy_from_slice(&shift);
            matrix = compose(base, matrix);
            if !viewer_faced {
                if let Some(rotation) = key(rotations, frame)? {
                    matrix = compose(rotation, matrix);
                }
                if let Some([x, y, z]) = key(scales, frame)? {
                    let mut scale = IDENTITY;
                    scale[0] = x;
                    scale[5] = y;
                    scale[10] = z;
                    matrix = compose(scale, matrix);
                }
            }
            if !matrix.iter().all(|x| x.is_finite()) {
                return Err(invalid("nonfinite mesh matrix"));
            }
        }
        let vertices = (0..count)
            .map(|i| vertex(blocks, i, &matrix))
            .collect::<Result<Vec<_>>>()?;
        let mut faces = Vec::with_capacity(triangles.len() / 8);
        for face in triangles.as_chunks::<8>().0 {
            let indices =
                std::array::from_fn(|i| u16::from_le_bytes([face[2 * i], face[2 * i + 1]]));
            if indices.iter().any(|&i| usize::from(i) >= count) {
                return Err(invalid("mesh index out of range"));
            }
            faces.push(indices);
        }
        let mut attachments = [None; 4];
        for (i, slot) in attachments.iter_mut().enumerate() {
            if flags & (0x1000 << i) != 0 {
                *slot = mount(header, i, &matrix)?;
            }
        }
        nodes.push(Node {
            vertices,
            faces,
            texture,
            attachments,
        });
        if more == 0 {
            break;
        }
    }
    if !r.0.is_empty() || closes != stack.len() + 1 {
        return Err(invalid("unbalanced or trailing geometry"));
    }
    Ok(nodes)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn static_pose_and_invalid_node_boundaries() {
        let mut data = vec![0; HEADER];
        data[..4].copy_from_slice(b"MESH");
        data[4] = 1;
        data[19] = 2;
        data[0x1f8..0x1fa].copy_from_slice(&128i16.to_le_bytes());
        let word = |d: &mut Vec<u8>, n: u32| d.extend(n.to_le_bytes());
        word(&mut data, 2); // one transform and the root
        word(&mut data, 3);
        word(&mut data, 1);
        let block = data.len();
        data.resize(block + 160, 0);
        data[block + 4..block + 8].copy_from_slice(&1f32.to_le_bytes());
        data[block + 24..block + 28].copy_from_slice(&1f32.to_le_bytes());
        word(&mut data, 0x1800); // child with first mount
        word(&mut data, 0);
        word(&mut data, 1);
        let index = data.len();
        data.extend([0, 0, 1, 0, 2, 0, 1, 0]);
        word(&mut data, 0);
        word(&mut data, 2);
        for n in [0f32, 0., 0., 1., 2., 3.] {
            data.extend(n.to_le_bytes());
        }
        word(&mut data, 0);
        word(&mut data, 0);
        data.extend([0; 17]);
        let nodes = parse(&data).unwrap();
        assert_eq!(nodes[0].faces, [[0, 1, 2]]);
        assert_eq!(nodes[0].vertices[1].position, [2., 2., 3.]);
        assert_eq!(nodes[0].attachments[0], Some([1.5, 2., 3.]));
        for cut in 0..data.len() {
            assert!(parse(&data[..cut]).is_err());
        }
        for (offset, value) in [(HEADER, 1), (block + 160, 1), (index, 3)] {
            let mut bad = data.clone();
            bad[offset] = value;
            assert!(parse(&bad).is_err());
        }
        data[block..block + 4].copy_from_slice(&f32::NAN.to_le_bytes());
        assert!(parse(&data).is_err());
    }

    #[test]
    #[ignore = "set MOON_WD to the local WDFiles directory"]
    fn installed_models() -> Result<()> {
        let root = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&root))?;
        let mut counts = [0usize; 4];
        let mut mounts = 0;
        let mut errors = 0;
        for name in data.meshes() {
            if data.mesh(name)?.is_tree() {
                continue;
            }
            let nodes = match read(&data, name) {
                Ok(nodes) => nodes,
                Err(e) => {
                    errors += 1;
                    if errors < 15 {
                        eprintln!("{name}: {e}");
                    }
                    continue;
                }
            };
            counts[0] += 1;
            for node in nodes {
                counts[1] += 1;
                mounts += node.attachments.iter().flatten().count();
                counts[2] += node.vertices.len();
                counts[3] += node.faces.len();
            }
        }
        eprintln!(
            "{} geometry meshes, {} nodes, {} vertices, {} triangles",
            counts[0], counts[1], counts[2], counts[3]
        );
        assert_eq!(errors, 0);
        assert!(counts.iter().all(|n| *n > 0));
        let model = read(&data, data.parameters()?.mesh_name("UCSU4L1").unwrap())?;
        for node in &model {
            if !node.texture.to_ascii_uppercase().ends_with("SIDECOLOR.TEX") {
                assert!(!data.texture(&node.texture)?.is_empty());
            }
            assert!(node.vertices.iter().all(|v| {
                v.normal
                    .iter()
                    .chain(v.position.iter())
                    .chain(v.uv.iter())
                    .all(|x| x.is_finite())
            }));
        }
        assert!(
            model
                .iter()
                .all(|n| n.attachments.iter().all(Option::is_none))
        );
        eprintln!("Read {mounts} mount positions");
        assert!(mounts > 0);
        Ok(())
    }
}
