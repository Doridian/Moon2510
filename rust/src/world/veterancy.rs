//! Earned ranks for profiled skirmish vehicles. The base profile remains
//! unchanged so it still identifies the placement or factory product.
use super::{Role, Unit, VehicleKind};

// CActive::count_destroyed checks the table only after a hostile kill.
// Its first threshold is zero. Promote on the first kill and cap at 8
// even when the count reaches the table's final sentinel (1020).
const PROMOTIONS: [u16; 8] = [1, 4, 12, 28, 60, 124, 252, 508];

impl Unit {
    /// Hostile kills credited to this vehicle, including those at top rank.
    pub fn kills(&self) -> u16 {
        self.kills
    }

    pub fn rank(&self) -> u8 {
        PROMOTIONS.partition_point(|&threshold| threshold <= self.kills) as u8
    }

    pub(super) fn can_earn_kills(&self) -> bool {
        matches!(
            self.role,
            Role::Vehicle {
                kind: VehicleKind::Profiled,
                ..
            }
        ) && (self.air.separate().is_some() || self.combat.weapon.is_some() && !self.ion_weapon())
    }

    pub(super) fn veteran_max_hp(&self) -> u16 {
        // EXPERIENCE_PARAM0..8 column 1 adds ten percent per rank.
        let base = u32::from(self.combat.max_hp);
        let maximum = base + base * u32::from(self.rank()) / 10;
        maximum.min(u32::from(u16::MAX)) as u16
    }

    pub(super) fn credit_kill(&mut self) {
        if self.hp == 0 || !self.can_earn_kills() {
            return;
        }
        let before = self.veteran_max_hp();
        self.kills = self.kills.saturating_add(1);
        let after = self.veteran_max_hp();
        if before != after {
            self.hp = (u32::from(self.hp) * u32::from(after) / u32::from(before)) as u16;
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::land::Land;
    use crate::world::{AirWeapon, Combat, Effect, IonSpeed, Player, Pos, Weapon, World};

    fn vehicle(max_hp: u16, weapon: Option<Weapon>, air: AirWeapon) -> Unit {
        let mut world = World::new(Land::flat(16, 16).unwrap(), 12);
        let combat = Combat {
            max_hp,
            weapon,
            ..Combat::STOCK
        };
        let id = world
            .spawn_profile(Player(0), Pos { x: 4, y: 4 }, combat, 100)
            .unwrap();
        world.configure_aviation(id, None, air).unwrap();
        world.unit(id).unwrap().clone()
    }

    #[test]
    fn promotion_thresholds_and_bonus_use_the_original_hull() {
        let mut u = vehicle(107, Some(Weapon::test_gun()), AirWeapon::None);
        let base = u.combat;
        for (kills, rank, hp) in [
            (0, 0, 107),
            (1, 1, 117),
            (4, 2, 128),
            (12, 3, 139),
            (28, 4, 149),
            (60, 5, 160),
            (124, 6, 171),
            (252, 7, 181),
            (508, 8, 192),
            (1020, 8, 192),
        ] {
            for _ in u.kills()..kills {
                let previous = u.rank();
                u.credit_kill();
                if u.kills() < kills {
                    assert_eq!(u.rank(), previous);
                }
            }
            assert_eq!(u.kills(), kills);
            assert_eq!((u.rank(), u.max_hp(), u.hp()), (rank, hp, hp));
            assert_eq!(u.combat, base);
        }
    }

    #[test]
    fn promotion_preserves_fraction_with_integer_rounding_and_saturates() {
        let mut u = vehicle(500, Some(Weapon::test_gun()), AirWeapon::None);
        u.hp = 251;
        u.credit_kill();
        assert_eq!((u.hp(), u.max_hp()), (276, 550));
        u.credit_kill();
        u.credit_kill();
        assert_eq!(u.hp(), 276);
        u.credit_kill();
        assert_eq!((u.hp(), u.max_hp()), (301, 600));

        let mut large = vehicle(60_000, Some(Weapon::test_gun()), AirWeapon::None);
        large.hp = 59_999;
        large.credit_kill();
        assert_eq!((large.hp(), large.max_hp()), (65_533, u16::MAX));
        large.kills = u16::MAX;
        large.credit_kill();
        assert_eq!(
            (large.kills(), large.rank(), large.hp()),
            (u16::MAX, 8, 65_533)
        );
    }

    #[test]
    fn only_profiled_vehicles_with_a_lethal_mount_can_earn_kills() {
        let ion = Weapon {
            effect: Effect::Ion(IonSpeed::Updated),
            harm: 5,
            burst_hold: Some(0),
            ..Weapon::test_gun()
        };
        for weapon in [None, Some(ion)] {
            let mut unarmed = vehicle(100, weapon, AirWeapon::None);
            assert!(!unarmed.can_earn_kills());
            unarmed.credit_kill();
            assert_eq!(unarmed.kills(), 0);
            let mut aa = vehicle(100, weapon, AirWeapon::Separate(Weapon::test_gun()));
            assert!(aa.can_earn_kills());
            aa.credit_kill();
            assert_eq!(aa.rank(), 1);
        }
        let mut world = World::new(Land::flat(16, 16).unwrap(), 12);
        let arena = world.spawn(Player(0), Pos { x: 4, y: 4 }).unwrap();
        assert!(!world.unit(arena).unwrap().can_earn_kills());
    }
}
