//! A dual-purpose mount shares its ammunition and mechanical cooldown.
//! A dedicated anti-air mount reloads independently even while idle.
use super::*;

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub(crate) enum AirWeapon {
    #[default]
    None,
    Shared,
    Separate(Weapon),
}

impl Weapon {
    // Scripted kits must be valid before their first delivery. A projectile
    // that only collides with ground units cannot serve as an AA weapon.
    pub(super) fn valid_anti_air(self) -> bool {
        matches!(
            self.effect,
            Effect::Direct
                | Effect::Traced
                | Effect::Beam(_)
                | Effect::AirPlasma
                | Effect::GuidedAir
                | Effect::PointRocket(RocketKind::Original | RocketKind::Updated)
        ) && self.valid()
    }
}

impl Combat {
    pub(super) fn valid_shared_gun(self) -> bool {
        self.weapon
            .is_some_and(|gun| !gun.effect.air_only() && gun.valid_anti_air())
    }
}

#[derive(Clone, Copy, Debug, Default)]
pub(super) struct AirDefense {
    pub(super) weapon: AirWeapon,
    pub(super) reload: u8,
    pub(super) rounds: u16,
    pub(super) ammo_ticks: u16,
}
impl AirDefense {
    pub(super) fn separate(self) -> Option<Weapon> {
        if let AirWeapon::Separate(w) = self.weapon {
            Some(w)
        } else {
            None
        }
    }
    pub(super) fn tick(&mut self, fired: bool, rank: u8) {
        let Some(w) = self.separate() else { return };
        self.reload = if fired {
            w.at_rank(rank).delay
        } else {
            self.reload.saturating_sub(1)
        };
        if fired && let Some(m) = w.magazine {
            m.spend(&mut self.rounds, &mut self.ammo_ticks);
        }
    }
}

impl Unit {
    pub(super) fn arena_gun(&self) -> bool {
        matches!(
            self.role,
            Role::Vehicle {
                kind: VehicleKind::Arena,
                ..
            }
        )
    }
    pub fn can_attack_ground(&self) -> bool {
        self.combat.weapon.is_some() || self.arena_gun()
    }
    pub fn can_attack(&self, target: &Unit) -> bool {
        if target.airborne() {
            self.air.weapon != AirWeapon::None
        } else {
            self.can_attack_ground()
        }
    }
    fn anti_air(&self) -> Option<Weapon> {
        match self.air.weapon {
            AirWeapon::None => None,
            AirWeapon::Shared => self.combat.weapon.map(|mut gun| {
                if self.grid_kind() == Some(GridKind::EdHeavy) {
                    gun.damage = grid::FLANK_DAMAGE;
                }
                gun
            }),
            AirWeapon::Separate(w) => Some(w),
        }
    }
    pub fn anti_air_damage(&self) -> Option<u16> {
        self.anti_air().map(|w| w.at_rank(self.rank()).damage)
    }
    fn anti_air_weapon_range(&self) -> Option<WeaponRange> {
        self.anti_air().map(|w| w.range.at_rank(self.rank()))
    }
    /// Geometric reach from the current tile, independent of ammo, reload,
    /// visibility and the presence of a target.
    pub fn anti_air_reaches(&self, at: Pos) -> bool {
        self.anti_air_weapon_range()
            .is_some_and(|range| range.includes(self.closest_tile(at), at))
    }

    pub fn anti_air_range(&self) -> Option<u16> {
        self.anti_air_weapon_range().map(WeaponRange::tiles)
    }
    pub fn anti_air_reload(&self) -> Option<u8> {
        self.anti_air().map(|_| {
            if self.air.separate().is_some() {
                self.air.reload
            } else {
                self.reload_ticks()
            }
        })
    }
    /// A shared mount spends the primary weapon's ammunition and reload.
    pub fn shared_anti_air(&self) -> bool {
        self.air.weapon == AirWeapon::Shared
    }

    /// As for ammo_timer, zero when the magazine is full or absent.
    pub fn anti_air_ammo_timer(&self) -> u16 {
        if self.shared_anti_air() {
            self.ammo_timer()
        } else {
            self.air.ammo_ticks
        }
    }

    pub fn anti_air_ammo(&self) -> Option<(u16, u16)> {
        let m = self.anti_air()?.magazine?;
        Some((
            if self.air.separate().is_some() {
                self.air.rounds
            } else {
                self.rounds
            },
            m.capacity,
        ))
    }

    pub(super) fn range_against(&self, target: &Unit) -> WeaponRange {
        if target.airborne()
            && let Some(range) = self.anti_air_weapon_range()
        {
            range
        } else {
            self.weapon_range()
        }
    }
    pub(super) fn valid_air(&self, tick: u64) -> bool {
        if matches!(self.role, Role::Building(Building::Tower, _)) {
            return self.shared_anti_air()
                && self.air.reload == 0
                && self.air.rounds == 0
                && self.air.ammo_ticks == 0
                && self.combat.weapon.is_some_and(|w| {
                    w.effect == Effect::Traced && w.magazine.is_none() && w.valid_anti_air()
                });
        }
        if self.air.weapon == AirWeapon::None {
            return true;
        }
        let Some(w) = self.anti_air().filter(|gun| gun.valid_anti_air()) else {
            return false;
        };
        if w.effect.air_only() && self.air.weapon == AirWeapon::Shared {
            return false;
        }
        if let Role::Grid(site, _) = self.role {
            return self.air.weapon == site.kind.air();
        }
        if let Role::Lc(site, _) = self.role {
            return site.guns > 0
                && self.air.weapon == AirWeapon::Shared
                && self.combat.weapon.is_some();
        }
        // Ground vehicles carry their mounts through tunnel gates.
        // Only flight itself is restricted to the surface.
        if !matches!(
            self.role,
            Role::Vehicle {
                kind: VehicleKind::Profiled,
                ..
            }
        ) {
            return false;
        }
        if self.air.weapon == AirWeapon::Shared {
            return true;
        }
        self.air.reload <= w.delay
            && (tick != 0 || self.air.reload == 0)
            && Magazine::valid_state(w.magazine, self.air.rounds, self.air.ammo_ticks, tick)
    }
}

impl World {
    // Ground ion guns cannot destroy hulls on their own. Count grounded
    // aircraft too since they can take off. A factory may still launch a
    // ground attacker, including after a vehicle collects more resources.
    pub(super) fn aviation_stalemate(&self) -> bool {
        let mut aircraft = 0u16;
        let mut guns = 0u16;
        let mut producer = false;
        let mut grid = None;
        for u in self.units() {
            if u.belt_empty() && !self.can_resupply(u)
                || u.grid_kind().is_some_and(|k| k.guns() != 0)
                    && !grid
                        .get_or_insert_with(|| self.potential_grid_power(None))
                        .contains(&u.id)
                || u.electronics_permanent()
                || u.lc_guns() != 0 && !self.can_power_lc_tower(u)
            {
                continue;
            }
            if u.can_attack_ground() && !u.ion_weapon() {
                return false;
            }
            producer |= self.combat_production(u).is_some();
            let owner = 1u16 << self.team(u.player).unwrap_or(u.player.0);
            if u.is_aircraft() {
                aircraft |= owner;
            }
            if u.air.weapon != AirWeapon::None {
                guns |= owner;
            }
        }
        if guns != 0 && aircraft != 0 && (guns | aircraft).count_ones() > 1 {
            return false;
        }
        // Only inspect exits once we know no existing weapon can end the game.
        if !producer {
            return true;
        }
        let mut mineable = None;
        !self.units().any(|u| {
            let Some((queued, _)) = self.combat_production(u) else {
                return false;
            };
            if u.electronics_permanent()
                || !self.can_power_factory(u)
                || !self.factory_exit_possible(u.id, None)
            {
                return false;
            }
            if queued > 0 {
                return true;
            }
            if !self.potential_spare_id() {
                return false;
            }
            let funds = self.potential_credits(u.player);
            let cost = u64::from(self.vehicle_cost(u.id));
            funds >= cost || funds + self.harvest_bound(u.player, &mut mineable) >= cost
        })
    }

    // Consider all deposits for a potential hauler, even if the current
    // route is blocked. A teammate can unload only at their own factory.
    fn harvest_bound(&self, player: Player, mineable: &mut Option<u64>) -> u64 {
        let collectors = self.team_mask(player)
            & self
                .units()
                .filter(|u| u.is_factory() && !self.is_airfield(u.id))
                .fold(0u16, |mask, u| mask | 1 << u.player.0);
        let mut available = None;
        for u in self.units().filter(|u| {
            u.building().is_none() && !u.is_aircraft() && !u.is_ship() && !u.electronics_permanent()
        }) {
            if collectors & (1 << u.player.0) == 0 {
                continue;
            }
            let funds = available
                .get_or_insert_with(|| *mineable.get_or_insert_with(|| self.possible_ore(None)));
            *funds += u64::from(u.cargo());
        }
        available.unwrap_or(0)
    }

    pub(crate) fn configure_aviation(
        &mut self,
        id: UnitId,
        rotor: Option<bool>,
        weapon: AirWeapon,
    ) -> Result<(), Error> {
        if self.tick != 0 || !self.generic_skirmish() {
            return Err(Error::InvalidProfile);
        }
        let mut unit = self.unit(id).ok_or(Error::UnknownUnit)?.clone();
        unit.flight = rotor.map(Flight::new);
        unit.air = AirDefense {
            weapon,
            ..AirDefense::default()
        };
        unit.air.rounds = unit
            .air
            .separate()
            .and_then(|w| w.magazine)
            .map_or(0, |m| m.capacity);
        if !unit.valid_air(0) || !self.valid_flight(&unit) {
            return Err(Error::InvalidProfile);
        }
        self.units.insert(id, unit);
        Ok(())
    }

    // A grounded aircraft can become untargetable on liftoff. Cancel the
    // obsolete order before horizontal movement, including progress toward a chase.
    pub(super) fn clear_invalid_targets(&mut self) {
        let stale: Vec<_> = self
            .units()
            .filter_map(|u| {
                let Order::Attack(id) = u.order() else {
                    return None;
                };
                let target = self.unit(id)?;
                (!u.can_attack(target)
                    && !self.lc4_can_capture(u, id)
                    && !self.salvage_action(u, target))
                .then_some(u.id)
            })
            .collect();
        for id in stale {
            if let Some(u) = self.units.get_mut(&id)
                && let Role::Vehicle { order, .. } = &mut u.role
            {
                *order = Order::Idle;
                u.check = None;
                u.travel_progress = 0;
            }
        }
    }
}

#[cfg(test)]
mod tests;
