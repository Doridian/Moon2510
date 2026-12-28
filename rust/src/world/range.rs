//! Planar firing range. Positions are tile centers, so the original
//! flat_distance in weapon.cpp is always a whole number of half tiles.
//! Keep fractional reach separate from a vehicle's grid movement cost.
use super::{Pos, RANGE, Unit};

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub(crate) struct WeaponRange(u16);

impl WeaponRange {
    /// The half-tile tolerance is applied only at the point of firing.
    /// Rounding down a quarter tile here is exact for tile-center shots.
    pub(crate) fn from_parameters(tiles: u64, scaled: bool) -> Option<Self> {
        let half = if scaled {
            tiles.checked_mul(3)? / 2
        } else {
            tiles.checked_mul(2)?
        };
        Self::from_half_tiles(half.try_into().ok()?)
    }

    pub(crate) fn from_half_tiles(half: u16) -> Option<Self> {
        (1..=510).contains(&half).then_some(Self(half))
    }

    pub(super) fn half_tiles(self) -> u16 {
        self.0
    }

    pub(crate) fn tiles(self) -> u16 {
        self.0.div_ceil(2)
    }

    fn includes(self, a: Pos, b: Pos) -> bool {
        let dx = u32::from(a.x.abs_diff(b.x));
        let dy = u32::from(a.y.abs_diff(b.y));
        2 * dx.max(dy) + dx.min(dy) <= u32::from(self.0) + 1
    }
}

impl From<u8> for WeaponRange {
    fn from(tiles: u8) -> Self {
        Self(2 * u16::from(tiles))
    }
}

impl Unit {
    pub(super) fn reaches_from(&self, from: Pos, target: Pos) -> bool {
        self.combat
            .weapon
            .map_or(WeaponRange(2 * RANGE), |w| w.range)
            .includes(from, target)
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
