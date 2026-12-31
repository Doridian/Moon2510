//! Earned ranks for profiled skirmish vehicles. The base profile remains
//! unchanged so it still identifies the placement or factory product.
use super::{Role, Unit, VehicleKind, Weapon};

// CActive::count_destroyed checks the table only after a hostile kill.
// Its first threshold is zero. Promote on the first kill and cap at 8
// even when the count reaches the table's final sentinel (1020).
const PROMOTIONS: [u16; 8] = [1, 4, 12, 28, 60, 124, 252, 508];
const MAX_RANK: u8 = PROMOTIONS.len() as u8;

pub(super) fn earliest_kills(rank: u8) -> Option<u16> {
    match rank {
        0 => Some(0),
        _ => PROMOTIONS.get(usize::from(rank - 1)).copied(),
    }
}

// harm_of in src/weapon.cpp applies the bonus to each shot. The resolved Rust
// profile folds any fixed mount bonus into the round's base damage.
pub(super) fn ranked_damage(base_total: u16, rounds: u16, rank: u8) -> u16 {
    if rank == 0 || rounds == 0 || !base_total.is_multiple_of(rounds) {
        return base_total;
    }
    let base = u32::from(base_total / rounds);
    let shot = base + base * u32::from(rank.min(MAX_RANK)) / 10;
    // Cap per round so even a saturated volley still divides exactly.
    shot.min(u32::from(u16::MAX / rounds)) as u16 * rounds
}

impl Weapon {
    pub(super) fn at_rank(mut self, rank: u8) -> Self {
        self.damage = ranked_damage(self.damage, self.rounds, rank);
        // The profile includes a sustained shot's full hold in the delay.
        // This also applies to direct shots with a nonzero hold. Only
        // the loading portion gets the rank discount (src/weapon.cpp).
        let loading = self.delay.saturating_sub(self.burst_hold.unwrap_or(0));
        self.delay -= (u16::from(loading) * u16::from(rank.min(MAX_RANK)) / 10) as u8;
        self
    }
}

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
    use crate::world::{AirWeapon, Beam, Combat, Effect, IonSpeed, Player, Pos, RocketKind, World};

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
                // CActive::own_sight_range adds column four once.
                assert_eq!(u.sight(), base.sight + u8::from(u.kills() >= 28));
                if u.kills() < kills {
                    assert_eq!(u.rank(), previous);
                }
            }
            assert_eq!(u.kills(), kills);
            assert_eq!((u.rank(), u.max_hp(), u.hp()), (rank, hp, hp));
            assert_eq!(earliest_kills(rank), Some(kills.min(508)));
            assert_eq!(u.combat, base);
        }
        assert_eq!(earliest_kills(9), None);
        assert_eq!(earliest_kills(u8::MAX), None);
    }

    #[test]
    fn ranked_mare_nectaris_weapons_keep_their_hold_and_load_faster() {
        // LCWSL2 has 12 loading ticks plus 9 ticks of sustained fire.
        let beam = Weapon {
            effect: Effect::Beam(Beam::Electric),
            range: 6.into(),
            damage: 60,
            delay: 21,
            burst_hold: Some(9),
            harm: 5,
            ..Weapon::test_gun()
        };
        assert_eq!(beam.at_rank(0), beam);
        assert_eq!(
            beam.at_rank(1),
            Weapon {
                damage: 66,
                delay: 20,
                ..beam
            }
        );
        assert_eq!(
            beam.at_rank(8),
            Weapon {
                damage: 108,
                delay: 12,
                ..beam
            }
        );

        // Each LCWSR3 launcher fires two independent 20-damage rounds.
        let launcher = Weapon {
            effect: Effect::PointRocket(RocketKind::Updated),
            range: 8.into(),
            damage: 40,
            rounds: 2,
            delay: 18,
            burst_hold: Some(0),
            ..Weapon::test_gun()
        };
        assert_eq!(
            launcher.at_rank(1),
            Weapon {
                damage: 44,
                delay: 17,
                ..launcher
            }
        );
        assert_eq!(
            launcher.at_rank(8),
            Weapon {
                damage: 72,
                delay: 4,
                ..launcher
            }
        );
    }

    #[test]
    fn rank_bonuses_round_each_shot_and_bound_large_volleys() {
        assert_eq!(ranked_damage(50, 2, 1), 54);
        assert_eq!(ranked_damage(146, 2, 1), 160);
        assert_eq!(ranked_damage(60_000, 4, 8), 65_532);
        assert_eq!(ranked_damage(u16::MAX, 1, 8), u16::MAX);
        assert_eq!(ranked_damage(u16::MAX, u16::MAX, 8), u16::MAX);
        assert_eq!(ranked_damage(25, 0, 8), 25);
        assert_eq!(ranked_damage(25, 2, 8), 25);
        assert_eq!(ranked_damage(0, 0, u8::MAX), 0);
    }

    #[test]
    fn rank_discount_never_shortens_a_hold_or_removes_the_last_loading_tick() {
        let direct = Weapon {
            delay: u8::MAX,
            ..Weapon::test_gun()
        };
        assert_eq!(direct.at_rank(8).delay, 51);
        assert_eq!(direct.at_rank(u8::MAX), direct.at_rank(8));
        let held = Weapon {
            delay: 25,
            burst_hold: Some(20),
            ..direct
        };
        assert_eq!(
            held.at_rank(8),
            Weapon {
                delay: 21,
                damage: 45,
                ..held
            }
        );
        for delay in [0, 19, 20, 21] {
            assert_eq!(Weapon { delay, ..held }.at_rank(8).delay, delay);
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
