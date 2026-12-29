//! The ED4 map supplies a landing zone, plant and two independent bases.
//! Remember the original IDs even after destruction. Their construction
//! was free, but every queued vehicle must still have been paid for.
use super::*;

// ED campaign AddMission travel time and Transport::own_give_command.
// Model the flight in ticks without the visual ascent and descent.
const TRAVEL: u64 = 60;
const CAPACITY: u16 = 5_000;

#[derive(Debug, Clone, Copy)]
pub(super) struct Opening {
    pub(super) profiles: [Combat; 2],
    pub(super) sites: [(UnitId, Footprint); 4],
    pub(super) cargo: u16,
    pub(super) delivered: bool,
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

    /// Home credits committed at launch, including any already delivered.
    pub fn ed4_cargo(&self) -> u32 {
        self.opening.map_or(0, |s| u32::from(s.cargo))
    }

    /// A pending load stays with the transport if the landing zone is lost.
    pub fn ed4_in_transit(&self) -> u32 {
        self.opening
            .filter(|s| !s.delivered)
            .map_or(0, |s| u32::from(s.cargo))
    }

    pub(crate) fn load_ed4_cargo(&mut self, credits: u32) -> bool {
        let Some(s) = &mut self.opening else {
            return false;
        };
        if self.tick != 0 || s.cargo != 0 || !(1..=u32::from(CAPACITY)).contains(&credits) {
            return false;
        }
        s.cargo = credits as u16;
        true
    }

    // Use the production exit convention in place of a mesh landing socket.
    // Check after movement, casualties, construction and vehicle launches.
    fn can_unload(&self, pad: UnitId, reserve_sites: bool) -> bool {
        self.tick >= TRAVEL
            && self.unit(pad).is_some_and(|unit| {
                production::exits(unit.footprint(), unit.pos).any(|at| {
                    self.standable(at)
                        && !self.units().any(|u| {
                            !u.airborne()
                                && u.layer == Layer::Surface
                                && (u.occupies(at)
                                    || reserve_sites && u.construction_tiles().any(|p| p == at))
                        })
                })
            })
    }

    pub(super) fn tick_ed4_cargo(&mut self) {
        if let Some(s) = self.opening
            && s.cargo != 0
            && !s.delivered
            && self.can_unload(s.sites[0].0, true)
        {
            self.credits[1] += u32::from(s.cargo);
            self.opening = Some(Opening {
                delivered: true,
                ..s
            });
        }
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
            cargo: 0,
            delivered: false,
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
        let pad = start.sites[0].0;
        // At the earliest possible arrival, occupied exits rule out a receipt.
        // A new construction order may reserve the last exit after delivery.
        if start.cargo > CAPACITY
            || start.delivered && (start.cargo == 0 || self.tick < TRAVEL)
            || start.cargo != 0 && !start.delivered && self.can_unload(pad, true)
            || start.delivered && self.tick == TRAVEL && !self.can_unload(pad, false)
            || self.tick == 0 && self.unit(pad).is_none()
            || start.sites[2].0 >= start.sites[3].0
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
