//! ED and UCS emplacements have fixed supply links and no player build plan.
//! Only the resolved site and the gun clock persist. Rebuild connectivity
//! from the surviving sites so a save cannot claim an extra power source.
mod energy;

use super::*;

pub(super) const FLANK_DAMAGE: u16 = 15;

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u8)]
pub enum GridKind {
    EdPlant = 0,
    EdTower = 1,
    UcsPlant = 2,
    UcsReactor = 3,
    UcsRelay = 4,
    UcsTower = 5,
    UcsTriple = 6,
    UcsQuad = 7,
    EdHeavy = 8,
    EdSupply = 9,
    UcsSupply = 10,
}

impl GridKind {
    pub fn ed(self) -> bool {
        matches!(
            self,
            Self::EdPlant | Self::EdTower | Self::EdHeavy | Self::EdSupply
        )
    }

    pub fn guns(self) -> u8 {
        match self {
            Self::EdTower | Self::UcsTower => 1,
            Self::UcsTriple | Self::EdHeavy => 3,
            Self::UcsQuad => 4,
            _ => 0,
        }
    }

    pub fn demand(self) -> u16 {
        match self {
            Self::EdTower | Self::UcsTower | Self::UcsTriple | Self::EdHeavy => 20,
            Self::UcsQuad | Self::EdSupply | Self::UcsSupply => 50,
            _ => 0,
        }
    }

    pub(super) fn air(self) -> AirWeapon {
        if self.guns() > 0 && self != Self::EdTower {
            AirWeapon::Shared
        } else {
            AirWeapon::None
        }
    }
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub(crate) struct GridSite {
    pub footprint: Footprint,
    pub kind: GridKind,
    // Keep the anchor even after the parent disappears. A reactor cannot
    // migrate to another plant on the same network.
    pub parent: Option<Pos>,
}

impl GridSite {
    pub(crate) fn valid(self, combat: Combat) -> bool {
        self.parent.is_some() == (self.kind == GridKind::UcsReactor)
            && [0, 64, 128, 192]
                .into_iter()
                .any(|angle| self.kind.footprint(angle).ok() == Some(self.footprint))
            && combat.travel == Travel::Instant
            && if self.kind.guns() == 0 {
                combat.valid(true)
            } else {
                combat.valid_tower()
                    && (self.kind != GridKind::EdHeavy
                        || combat.weapon.is_some_and(|w| {
                            w.damage == 30 && w.range == 8.into() && w.delay == 20
                        }))
            }
    }

    fn fits(self, world: &World, at: Pos) -> bool {
        self.footprint.fits(
            at,
            world.land.width(),
            world.land.height(),
            world.land.border(),
        ) && self
            .footprint
            .tiles(at)
            .all(|p| world.standable(p) && world.land.bridge(p.x, p.y).is_none())
            && self.parent.is_none_or(|parent| {
                world.standable(parent)
                    && parent != at
                    && WeaponRange::half_distance(parent, at) <= 7
            })
    }
}

impl Unit {
    /// A supply center needs power but has neither a gun nor a production queue.
    pub fn is_supply_center(&self) -> bool {
        matches!(
            self.grid_kind(),
            Some(GridKind::EdSupply | GridKind::UcsSupply)
        ) || self.lc_kind() == Some(8)
    }

    pub fn grid_kind(&self) -> Option<GridKind> {
        self.grid_site().map(|site| site.kind)
    }

    pub(crate) fn grid_site(&self) -> Option<GridSite> {
        if let Role::Grid(site, _) = self.role {
            Some(site)
        } else {
            None
        }
    }
}

impl World {
    fn allows_grid_sites(&self) -> bool {
        self.generic_skirmish()
            && !self.script_placement
            && self.recipe.is_none()
            && !self.tunnels_enabled()
    }

    pub(crate) fn spawn_grid_site(
        &mut self,
        player: Player,
        at: Pos,
        site: GridSite,
        combat: Combat,
        percent: u8,
    ) -> Result<UnitId, Error> {
        if self.tick != 0
            || !self.allows_grid_sites()
            || !site.valid(combat)
            || !site.fits(self, at)
        {
            return Err(Error::InvalidProfile);
        }
        if !(1..=100).contains(&percent) {
            return Err(Error::InvalidInitialHp);
        }
        self.require_spare_id()?;
        let id = self.place(player, at, Role::Grid(site, 0))?;
        let floor = self.ambient_temperature(combat.max_temperature);
        let unit = self.units.get_mut(&id).expect("new grid site");
        unit.equip_initial(combat, percent, floor);
        unit.air.weapon = site.kind.air();
        unit.load_placed_belt();
        self.refresh_vision();
        Ok(id)
    }

    pub(super) fn placed_grid_site(&self, unit: &Unit) -> bool {
        let Role::Grid(site, reload) = unit.role else {
            return false;
        };
        self.allows_grid_sites()
            && site.valid(unit.combat)
            && site.fits(self, unit.pos)
            && unit.air.weapon == site.kind.air()
            && unit.air.reload == 0
            && unit.air.rounds == 0
            && unit.air.ammo_ticks == 0
            && (reload == 0
                || site.kind.guns() != 0
                    && reload <= unit.fire_delay()
                    && self.tick > u64::from(unit.fire_delay() - reload))
    }
}

#[cfg(test)]
mod heavy_test;
#[cfg(test)]
mod supply_test;
#[cfg(test)]
mod tests;
