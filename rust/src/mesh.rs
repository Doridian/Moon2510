//! Collision data in the fixed header of an installed MESH v1. Vertex
//! buffers and animation have no bearing on the occupied mission cells.
use crate::session::invalid;
use std::io;

mod footprint;
pub use footprint::Footprint;

const HEADER: usize = 0x368;
const FACINGS: usize = 0x1a8;

#[derive(Debug, Clone, Copy)]
pub struct Mesh {
    tree: bool,
    facings: [u32; 4],
}

// GeometryMesh::turn_footprint. Cell zero is the high bit. Heading 64
// is the identity rotation, with the anchor in the upper left.
fn rotate(mask: u16) -> [u16; 4] {
    let mut out = [0; 4];
    for i in 0..16 {
        if mask & (0x8000 >> i) == 0 {
            continue;
        }
        let (x, y) = (i % 4, i / 4);
        for (dest, cell) in out
            .iter_mut()
            .zip([y + 4 * (3 - x), i, 4 * x + 3 - y, 15 - i])
        {
            *dest |= 0x8000 >> cell;
        }
    }
    out
}

impl Mesh {
    pub fn parse(bytes: &[u8]) -> io::Result<Self> {
        let header = bytes
            .first_chunk::<HEADER>()
            .ok_or_else(|| invalid("short mesh header"))?;
        let word =
            |i: usize| u32::from_le_bytes([header[i], header[i + 1], header[i + 2], header[i + 3]]);
        if &header[..4] != b"MESH" || word(4) != 1 || word(8) > 1 {
            return Err(invalid("unsupported mesh header"));
        }
        let tree = word(8) == 1;
        let facings = std::array::from_fn(|i| word(FACINGS + 4 * i));
        if !tree && rotate(word(12) as u16) != facings.map(|mask| mask as u16) {
            return Err(invalid("inconsistent mesh footprint rotations"));
        }
        Ok(Self { tree, facings })
    }

    pub fn is_tree(&self) -> bool {
        self.tree
    }

    /// Offsets from the placed object's tile. One-tile units use their
    /// position directly, even when the mesh cell is off centre.
    pub fn occupies(&self, facing: u8, dx: i32, dy: i32) -> bool {
        if (self.facings[0] as u16).is_power_of_two() {
            return dx == 0 && dy == 0;
        }
        let mask = self.facings[usize::from(facing >> 6)];
        let x = dx.saturating_add((mask >> 30) as i32);
        let y = dy.saturating_add(((mask >> 28) & 3) as i32);
        (0..4).contains(&x) && (0..4).contains(&y) && mask & (0x8000 >> (4 * y + x)) != 0
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn header(mask: u16) -> [u8; HEADER] {
        let mut data = [0u8; HEADER];
        data[..4].copy_from_slice(b"MESH");
        data[4] = 1;
        data[12..14].copy_from_slice(&mask.to_le_bytes());
        for (i, (cells, anchor)) in rotate(mask)
            .into_iter()
            .zip([0x30, 0, 0xc0, 0xf0])
            .enumerate()
        {
            let at = FACINGS + i * 4;
            data[at..at + 2].copy_from_slice(&cells.to_le_bytes());
            data[at + 3] = anchor;
        }
        data
    }

    #[test]
    fn l_shaped_building_turns_around_its_anchor() {
        let mesh = Mesh::parse(&header(0xc800)).unwrap();
        for (heading, (x, y)) in [(0, (1, -1)), (64, (1, 1)), (128, (-1, 1)), (192, (-1, -1))] {
            for facing in [heading, heading + 63] {
                assert!(mesh.occupies(facing, 0, 0));
                assert!(mesh.occupies(facing, x, 0));
                assert!(mesh.occupies(facing, 0, y));
                assert!(!mesh.occupies(facing, x, y));
                assert!(!mesh.occupies(facing, i32::MAX, i32::MIN));
            }
        }
        let unit = Mesh::parse(&header(1)).unwrap();
        assert!(unit.occupies(64, 0, 0));
        assert!(!unit.occupies(64, 3, 3));
    }

    #[test]
    fn malformed_header_cannot_change_a_tile_lookup() {
        let bytes = header(0x1234);
        for n in 0..HEADER {
            assert!(Mesh::parse(&bytes[..n]).is_err());
        }
        for i in [0, 4, 12, FACINGS, FACINGS + 13] {
            let mut bad = bytes;
            bad[i] ^= 1;
            assert!(Mesh::parse(&bad).is_err());
        }
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_mesh_headers() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = crate::archive::Archive::open(std::path::Path::new(&dir))?;
        let mut counts = [0; 2];
        for name in data.meshes() {
            let mesh = data
                .mesh(name)
                .map_err(|e| invalid(format!("{name}: {e}")))?;
            counts[usize::from(mesh.is_tree())] += 1;
        }
        eprintln!("Read {} geometry and {} tree headers", counts[0], counts[1]);
        assert!(counts.into_iter().all(|n| n > 0));
        Ok(())
    }
}
