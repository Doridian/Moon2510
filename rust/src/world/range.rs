//! Planar firing range. Positions are tile centers, so the original
//! flat_distance in weapon.cpp is always a whole number of half tiles.
//! Keep fractional reach separate from a vehicle's grid movement cost.
use super::{Pos, RANGE, Unit};

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub(crate) struct WeaponRange {
    half: u16,
    scaled: bool,
}

impl WeaponRange {
    /// The half-tile tolerance is applied only at the point of firing.
    /// Rounding down a quarter tile here is exact for tile-center shots.
    pub(crate) fn from_parameters(tiles: u64, scaled: bool) -> Option<Self> {
        let half = if scaled {
            tiles.checked_mul(3)? / 2
        } else {
            tiles.checked_mul(2)?
        };
        let half = u16::try_from(half).ok()?;
        (1..=510).contains(&half).then_some(Self { half, scaled })
    }

    pub(crate) fn from_half_tiles(half: u16) -> Option<Self> {
        (1..=510).contains(&half).then_some(Self {
            half,
            scaled: false,
        })
    }

    // A scaled and an ordinary gun can have identical opening reach but
    // gain different amounts on promotion. Preserve this in the profile.
    const SCALED: u16 = 1 << 15;

    pub(super) fn scaled(self) -> bool {
        self.scaled
    }

    pub(super) fn encode(self) -> u16 {
        self.half | if self.scaled { Self::SCALED } else { 0 }
    }

    pub(super) fn decode(bits: u16) -> Option<Self> {
        let mut range = Self::from_half_tiles(bits & !Self::SCALED)?;
        range.scaled = bits & Self::SCALED != 0;
        // floor(3*n/2) can never leave a remainder of two modulo three.
        (!range.scaled || range.half % 3 != 2).then_some(range)
    }

    pub(super) fn at_rank(self, rank: u8) -> Self {
        let bonus = match rank {
            0 | 1 => return self,
            2..=4 => 1,
            _ => 2,
        };
        // Weapon::weapon_range adds column five before multiplying by
        // 3/4 for kinds 8 and 17. Recover the whole input exactly from
        // floor(3*n/2), including the discarded quarter tile.
        let half = if self.scaled {
            let tiles = (2 * self.half).div_ceil(3);
            (tiles + bonus) * 3 / 2
        } else {
            self.half + 2 * bonus
        };
        Self {
            half,
            scaled: self.scaled,
        }
    }

    pub(super) fn half_tiles(self) -> u16 {
        self.half
    }

    pub(crate) fn tiles(self) -> u16 {
        self.half.div_ceil(2)
    }

    pub(super) fn half_distance(a: Pos, b: Pos) -> u32 {
        let dx = u32::from(a.x.abs_diff(b.x));
        let dy = u32::from(a.y.abs_diff(b.y));
        2 * dx.max(dy) + dx.min(dy)
    }

    pub(super) fn includes(self, a: Pos, b: Pos) -> bool {
        Self::half_distance(a, b) <= u32::from(self.half) + 1
    }
}

impl From<u8> for WeaponRange {
    fn from(tiles: u8) -> Self {
        Self {
            half: 2 * u16::from(tiles),
            scaled: false,
        }
    }
}

impl Unit {
    pub(super) fn weapon_range(&self) -> WeaponRange {
        self.combat.weapon.map_or(
            WeaponRange {
                half: 2 * RANGE,
                scaled: false,
            },
            |w| w.range.at_rank(self.rank()),
        )
    }

    /// Geometric ground weapon reach from the current tile. Uses the same
    /// half-tile tolerance as firing, even for scaled gun ranges.
    pub fn ground_reaches(&self, at: Pos) -> bool {
        self.can_attack_ground() && self.reaches_from(self.closest_tile(at), at)
    }

    pub(super) fn reaches_from(&self, from: Pos, target: Pos) -> bool {
        self.weapon_range().includes(from, target)
    }

    /// How far outside firing range a target lies, rounded up to tiles.
    /// Zero means a direct shot from the current tile is in range.
    pub(crate) fn firing_gap(&self, target: &Unit) -> u32 {
        WeaponRange::half_distance(self.pos, target.closest_tile(self.pos))
            .saturating_sub(u32::from(self.range_against(target).half_tiles()) + 1)
            .div_ceil(2)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::land::Land;
    use crate::world::{Command, Player, World};

    #[test]
    fn tile_centers_match_fixed_point_range() {
        let a = Pos { x: 0, y: 0 };
        for distance in 1..=32 {
            for scaled in [false, true] {
                let reach = WeaponRange::from_parameters(distance, scaled).unwrap();
                let fixed = distance * if scaled { 192 } else { 256 };
                for x in 0..=33u16 {
                    for y in 0..=33u16 {
                        let delta = u64::from(x.max(y)) * 256 + u64::from(x.min(y)) * 128;
                        assert_eq!(reach.includes(a, Pos { x, y }), delta <= fixed + 128);
                    }
                }
            }
        }
        assert_eq!(WeaponRange::from_parameters(0, false), None);
        assert_eq!(WeaponRange::from_parameters(256, false), None);
        assert_eq!(WeaponRange::from_parameters(u64::MAX, true), None);
    }

    #[test]
    fn ranked_reach_preserves_scaling_and_half_tile_rounding() {
        for scaled in [false, true] {
            let end = if scaled { 340 } else { 255 };
            for base in 1..=end {
                let range = WeaponRange::from_parameters(base, scaled).unwrap();
                assert_eq!(WeaponRange::decode(range.encode()), Some(range));
                for (rank, extra) in [(0, 0), (1, 0), (2, 1), (4, 1), (5, 2), (8, 2)] {
                    let fixed = (base + extra) * if scaled { 192 } else { 256 };
                    assert_eq!(u64::from(range.at_rank(rank).half_tiles()), fixed / 128);
                }
            }
        }
        for bits in [0, 511, 0x8000, 0x8002, 0x8005, 0xffff] {
            assert_eq!(WeaponRange::decode(bits), None);
        }
    }

    #[test]
    fn pursuit_and_fire_agree_at_the_diagonal_boundary() {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 1);
        let from = Pos { x: 2, y: 2 };
        let at = Pos { x: 5, y: 5 };
        let unit = w.spawn(Player(0), from).unwrap();
        let target = w.spawn(Player(1), at).unwrap();
        w.issue(Player(0), Command::Attack { unit, target })
            .unwrap();
        assert!(!w.unit(unit).unwrap().reaches_from(from, at));
        w.fire();
        assert!(w.shots().is_empty());
        w.step().unwrap();
        let pos = w.unit(unit).unwrap().pos();
        assert_ne!(pos, from);
        assert!(w.unit(unit).unwrap().reaches_from(pos, at));
        assert_eq!(w.shots(), &[(pos, at)]);
        w.step().unwrap();
        assert_eq!(w.unit(unit).unwrap().pos(), pos);
    }
}
