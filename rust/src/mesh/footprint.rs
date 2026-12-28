//! Canonical collision shape for placed structures. The saved word keeps
//! only occupied cells and the anchor. Art and mesh extents stay local.
use super::{Mesh, invalid};
use crate::world::Pos;
use std::io;

const ANCHORS: [u32; 4] = [3, 0, 12, 15];
const USED_BITS: u32 = 0xf000_ffff;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Footprint(u32);

impl Mesh {
    /// GeometryMesh::turn_footprint places the anchor in a corner and
    /// stores the rotated mask in bits 0..15. Bits 24..27 are extents.
    pub fn footprint(&self, facing: u8) -> io::Result<Footprint> {
        let index = usize::from(facing >> 6);
        let raw = self.facings[index];
        if self.tree || raw >> 28 != ANCHORS[index] {
            return Err(invalid("invalid structure footprint"));
        }
        if (raw as u16).is_power_of_two() {
            // Single-tile objects always stand on their placement tile.
            return Ok(Footprint::SINGLE);
        }
        Footprint::decode(raw & USED_BITS)
    }
}

impl Footprint {
    pub const SINGLE: Self = Self(0x8000);

    pub fn raw(self) -> u32 {
        self.0
    }

    pub fn contains(self, anchor: Pos, at: Pos) -> bool {
        let x = i32::from(at.x) - i32::from(anchor.x) + (self.0 >> 30) as i32;
        let y = i32::from(at.y) - i32::from(anchor.y) + ((self.0 >> 28) & 3) as i32;
        (0..4).contains(&x) && (0..4).contains(&y) && self.0 & (0x8000 >> (4 * y + x)) != 0
    }

    pub fn decode(raw: u32) -> io::Result<Self> {
        let cells = raw as u16;
        let anchor = raw >> 28;
        let anchor_bit = 0x8000 >> ((anchor & 3) * 4 + (anchor >> 2));
        if raw & !USED_BITS != 0
            || !ANCHORS.contains(&anchor)
            || cells & anchor_bit == 0
            || (cells.is_power_of_two() && raw != Self::SINGLE.raw())
        {
            return Err(invalid("invalid saved footprint"));
        }
        Ok(Self(raw))
    }

    pub fn offsets(self) -> impl Iterator<Item = (i16, i16)> {
        let x = (self.0 >> 30) as i16;
        let y = ((self.0 >> 28) & 3) as i16;
        let mut cells = self.0 as u16;
        std::iter::from_fn(move || {
            if cells == 0 {
                return None;
            }
            let index = cells.leading_zeros() as i16;
            cells ^= 0x8000 >> index;
            Some((index % 4 - x, index / 4 - y))
        })
    }

    /// Validate every cell before installing a shape, including during
    /// restore. Some fixed platforms extend from shore over water.
    pub fn fits(self, anchor: Pos, width: u16, height: u16, border: u16) -> bool {
        let xs = border..width.saturating_sub(border);
        let ys = border..height.saturating_sub(border);
        self.offsets().all(|(dx, dy)| {
            anchor
                .x
                .checked_add_signed(dx)
                .is_some_and(|x| xs.contains(&x))
                && anchor
                    .y
                    .checked_add_signed(dy)
                    .is_some_and(|y| ys.contains(&y))
        })
    }

    /// Row-major, for stationary structures already validated by fits().
    pub(crate) fn tiles(self, anchor: Pos) -> impl Iterator<Item = Pos> {
        self.offsets().map(move |(dx, dy)| Pos {
            x: anchor
                .x
                .checked_add_signed(dx)
                .expect("validated footprint x"),
            y: anchor
                .y
                .checked_add_signed(dy)
                .expect("validated footprint y"),
        })
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn occupied_tiles_match_mesh_for_every_heading() {
        let mesh = Mesh {
            tree: false,
            facings: [0x3a00_008c, 0x0a00_c800, 0xca00_3100, 0xfa00_0013],
        };
        let at = Pos { x: 10, y: 12 };
        for heading in 0..=255 {
            let shape = mesh.footprint(heading).unwrap();
            assert_eq!(Footprint::decode(shape.raw()).unwrap(), shape);
            assert_eq!(shape.raw() & !USED_BITS, 0);
            let tiles: Vec<_> = shape.tiles(at).collect();
            assert_eq!(tiles.len(), 3);
            assert!(
                tiles
                    .windows(2)
                    .all(|w| (w[0].y, w[0].x) < (w[1].y, w[1].x))
            );
            for y in 9..=15 {
                for x in 7..=13 {
                    assert_eq!(
                        shape.contains(at, Pos { x, y }),
                        tiles.contains(&Pos { x, y })
                    );
                    assert_eq!(
                        tiles.contains(&Pos { x, y }),
                        mesh.occupies(heading, i32::from(x) - 10, i32::from(y) - 12)
                    );
                }
            }
        }
    }

    #[test]
    fn malformed_masks_and_clipped_shapes_fail_closed() {
        for raw in [
            0,
            1,
            0x4000,
            0x4_8000,
            0x3000_0008,
            0xa000_ffff,
            0x3000_8001,
        ] {
            assert!(Footprint::decode(raw).is_err());
        }
        let right = Footprint::decode(0x9000).unwrap();
        let left = Footprint::decode(0xf000_0009).unwrap();
        assert!(right.fits(Pos { x: 1, y: 1 }, 6, 3, 1));
        assert!(!right.fits(Pos { x: 2, y: 1 }, 6, 3, 1));
        assert!(!left.fits(Pos { x: 2, y: 0 }, 6, 3, 0));
        assert!(!right.fits(Pos { x: 65533, y: 3 }, u16::MAX, 8, 0));
        assert!(!left.fits(Pos { x: 4, y: 1 }, 6, 3, 5));
    }
}
