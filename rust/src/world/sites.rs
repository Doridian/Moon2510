//! Construction plans keep their supplied orientation. Commands and power
//! or ore calculations use the anchor, while occupancy covers the whole mask.
use super::*;
impl World {
    pub fn construction_footprint(&self, building: Building) -> Option<Footprint> {
        Some(self.plan(building)?.footprint)
    }

    /// Dry tiles within the playable border. Does not check occupancy.
    pub fn site_tiles(
        &self,
        building: Building,
        at: Pos,
    ) -> Option<impl Iterator<Item = Pos> + use<>> {
        let shape = self.construction_footprint(building)?;
        (shape.fits(
            at,
            self.land.width(),
            self.land.height(),
            self.land.border(),
        ) && shape.tiles(at).all(|p| {
            self.standable(p) && self.land.bridge(p.x, p.y).is_none() && !self.gates.contains(&p)
        }) && (building != Building::Harbor
            || production::exits(shape, at).any(|p| {
                self.fleet
                    .as_ref()
                    .is_some_and(|f| self.can_place_combat(f.boat.combat, p))
            })))
        .then(|| shape.tiles(at))
    }

    /// Placement preview considers visible occupancy and ignores cost.
    pub fn can_place(&self, builder: UnitId, building: Building, at: Pos) -> bool {
        self.unit(builder)
            .is_some_and(|u| self.can_place_from(builder, u.pos, building, at))
    }

    /// Test a possible work position after the builder vacates its own tile.
    pub fn can_place_from(&self, builder: UnitId, from: Pos, building: Building, at: Pos) -> bool {
        self.unit(builder).is_some_and(|u| {
            u.construction().is_none() && self.site_from(u, from, building, at, true).is_ok()
        })
    }

    pub(super) fn check_site(
        &self,
        builder: &Unit,
        building: Building,
        at: Pos,
    ) -> Result<(), Error> {
        self.site_from(builder, builder.pos, building, at, false)
    }

    pub fn can_repeat(&self, building: Building) -> bool {
        building == Building::Tower && self.tower.is_some()
            || self.ed7() && matches!(building, Building::Mine | Building::Refinery)
            || self.conquest() && building == Building::Factory
            || (self.ucs7() || self.ucs10()) && building == Building::PowerPlant
            || (self.ed4() || self.ed5() || self.ed6() || self.ed7() || self.ed8() || self.ed10())
                && matches!(building, Building::Factory | Building::PowerPlant)
    }

    fn site_from(
        &self,
        builder: &Unit,
        from: Pos,
        building: Building,
        at: Pos,
        preview: bool,
    ) -> Result<(), Error> {
        if !builder.is_builder() || !self.has_account(builder.player) {
            return Err(Error::WrongUnitType);
        }
        let shape = self
            .construction_footprint(building)
            .ok_or(Error::WrongUnitType)?;
        if !self.standable(from)
            || shape.contains(at, from)
            || !self
                .site_tiles(building, at)
                .is_some_and(|mut cells| cells.any(|p| from.distance(p) == 1))
        {
            return Err(Error::Blocked);
        }
        if self
            .units()
            .filter(|u| u.layer == Layer::Surface && !u.airborne() && u.id != builder.id)
            .any(|u| {
                let overlaps = |p| p == from || shape.contains(at, p);
                if preview {
                    self.known_reservations(builder.player, u).any(overlaps)
                } else {
                    u.reserved_tiles().any(overlaps)
                }
            })
        {
            return Err(Error::Occupied);
        }
        if !self.can_repeat(building)
            && self.units().any(|u| {
                u.player == builder.player && !u.is_outpost() && u.building() == Some(building)
            })
        {
            return Err(Error::Busy);
        }
        Ok(())
    }

    // Saved plans are authoritative. Restore the per-role masks in one pass
    // before iterating any signed offsets or validating dependent orders.
    pub(super) fn restore_sites(&mut self) -> Result<(), Error> {
        let shapes =
            Building::WITH_PAD.map(|k| self.construction_footprint(k).unwrap_or(Footprint::SINGLE));
        // One side can build from plans while the other has ordinary
        // single-tile factories. Only reconstruct masks for plan owners.
        let owners: [bool; 16] = std::array::from_fn(|i| self.has_account(Player(i as u8)));
        let mut occupied = BTreeSet::new();
        let fits = |shape: Footprint, at| {
            shape.fits(
                at,
                self.land.width(),
                self.land.height(),
                self.land.border(),
            )
        };
        for unit in self.units.values_mut() {
            if !owners[usize::from(unit.player.0)] {
                continue;
            }
            match &mut unit.role {
                Role::Building(k, shape) | Role::Producer(k, _, shape) => {
                    *shape = self
                        .opening
                        .and_then(|s| s.shape(unit.id))
                        .or_else(|| self.fleet.as_ref().and_then(|s| s.shape(unit.id)))
                        .or_else(|| self.rcc.as_ref().and_then(|s| s.shape(unit.id)))
                        .or_else(|| self.finale.as_ref().and_then(|s| s.shape(unit.id)))
                        .or_else(|| self.coalition.as_ref().and_then(|c| c.shape(unit.id)))
                        .or_else(|| self.demolition.as_ref().and_then(|s| s.shape(unit.id)))
                        .or_else(|| self.dam.as_ref().and_then(|s| s.shape(unit.id)))
                        .unwrap_or(shapes[*k as usize])
                }
                Role::Builder {
                    site: Some((k, at, _, shape)),
                    ..
                } => {
                    *shape = shapes[*k as usize];
                    if !fits(*shape, *at) {
                        return Err(Error::InvalidSnapshot);
                    }
                }
                _ => (),
            }
        }
        for u in self.units() {
            if !fits(u.footprint(),u.pos)
                || u.building().is_some() && u.tiles().any(|p|self.gates.contains(&p))
                || u.construction_tiles().any(|p|self.land.bridge(p.x,p.y).is_some())
                || u.building().is_some() && !u.is_outpost() && u.tiles().any(|p|self.land.bridge(p.x,p.y).is_some())
                // Only preplaced platforms may extend over water.
                || !u.reserved_tiles().all(|p| occupied.insert((u.layer,u.airborne(),p)) && (u.is_outpost() || self.can_stand(u,p)))
            {
                return Err(Error::InvalidSnapshot);
            }
        }
        // A reactor may reference another site's anchor. Check the grid
        // only once every footprint is safe to iterate.
        if self
            .units()
            .any(|u| u.grid_site().is_some() && !self.placed_grid_site(u))
        {
            return Err(Error::InvalidSnapshot);
        }
        Ok(())
    }
}
