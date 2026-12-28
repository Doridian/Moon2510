//! The ED4 map supplies a landing zone, plant and two independent bases.
//! Remember the original IDs even after destruction. Their construction
//! was free, but every queued vehicle must still have been paid for.
use super::*;

#[derive(Debug, Clone, Copy)]
pub(super) struct Opening {
    pub(super) profiles: [Combat; 2],
    pub(super) sites: [(UnitId, Footprint); 4],
}

impl Opening {
    pub(super) fn shape(self, id: UnitId) -> Option<Footprint> {
        self.sites.into_iter().find(|s| s.0 == id).map(|s| s.1)
    }
}

impl World {
    pub fn ed4(&self) -> bool {
        self.scenario == Scenario::Ed4
    }

    pub(crate) fn ed4_facility(
        &mut self,
        at: Pos,
        kind: Option<Building>,
        profile: Combat,
        footprint: Footprint,
    ) -> Result<UnitId, Error> {
        let role = match kind {
            None => Role::Outpost {
                dormant: false,
                footprint,
            },
            Some(Building::Base) => {
                Role::Producer(Building::Base, Production::default(), footprint)
            }
            Some(Building::PowerPlant) => Role::Building(Building::PowerPlant, footprint),
            _ => return Err(Error::WrongUnitType),
        };
        let id = self.place(Player(1), at, role)?;
        self.set_initial_profile(id, profile, 100)?;
        Ok(id)
    }

    pub(crate) fn set_ed4(
        &mut self,
        recipe: Recipe,
        profiles: [Combat; 2],
        builder: UnitId,
    ) -> Result<(), Error> {
        let mut sites: Vec<_> = self
            .units()
            .filter(|u| u.player == Player(1) && u.building().is_some())
            .collect();
        sites.sort_by_key(|u| (!u.is_outpost(), !u.is_power_plant(), u.id));
        let opening = Opening {
            profiles,
            sites: sites
                .into_iter()
                .map(|u| (u.id, u.footprint()))
                .collect::<Vec<_>>()
                .try_into()
                .map_err(|_| Error::InvalidProfile)?,
        };
        self.start_ed_construction(recipe, builder)?;
        self.scenario = Scenario::Ed4;
        self.opening = Some(opening);
        self.finish_ed_setup()
    }

    pub(super) fn validate_opening(&self) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let start = self.opening.ok_or(bad)?;
        let builder = self.constructor_id.ok_or(bad)?;
        if start.sites[2].0 >= start.sites[3].0
            || !start
                .profiles
                .iter()
                .all(|c| c.valid(false) && c.weapon.is_some())
        {
            return Err(bad);
        }
        for (index, (id, shape)) in start.sites.into_iter().enumerate() {
            if id >= builder || start.sites[..index].iter().any(|s| s.0 == id) {
                return Err(bad);
            }
            if let Some(u) = self.unit(id)
                && (u.player != Player(1)
                    || u.footprint() != shape
                    || !matches!(
                        (index, &u.role),
                        (0, Role::Outpost { dormant: false, .. })
                            | (1, Role::Building(Building::PowerPlant, _))
                            | (2 | 3, Role::Producer(Building::Base, ..))
                    ))
            {
                return Err(bad);
            }
        }
        for u in self.units() {
            if u.player == Player(1) {
                if u.id < builder && start.shape(u.id).is_none() {
                    return Err(bad);
                }
            } else if u.id > builder {
                if !start.profiles.contains(&u.combat) {
                    return Err(bad);
                }
            } else if u.combat.weapon.is_some() {
                return Err(bad);
            }
        }
        Ok(())
    }

    pub(crate) fn send_ed4_wave(&mut self, entry: Pos, rear: Pos, target: Pos, n: usize) {
        let Some(start) = self.opening else { return };
        // Search afresh after each arrival so overlapping areas never
        // reserve the same tile. IDs follow the script's alternating calls.
        for _ in 0..n {
            for (at, profile) in [entry, rear].into_iter().zip(start.profiles) {
                if self.require_spare_id().is_ok()
                    && let Some(p) = self.shore_tiles(at, 1).first()
                    && let Ok(id) = self.place_vehicle(Player(0), *p, false)
                {
                    self.apply_profile(id, profile);
                }
            }
        }
        self.rally_armed(target);
        self.refresh_vision();
    }
}

#[cfg(test)]
mod tests;
