//! The ED4 map supplies a landing zone, plant and two independent bases.
//! Remember the original IDs even after destruction. Their construction
//! was free, but every queued vehicle must still have been paid for.
use super::*;

#[derive(Debug, Clone, Copy)]
pub(super) struct Opening {
    pub(super) profiles: [Combat; 2],
    // Unarmed UCS supply planes. Keep their placement IDs through losses.
    pub(super) support: [u32; 9],
    pub(super) sites: [(UnitId, Footprint); 4],
    pub(super) cargo: u16,
    pub(super) carriers: u8,
    pub(super) arrivals: [Option<UnitId>; 2],
    // Zero until the first delivery. A second vehicle needs a later tick.
    pub(super) receipt: u64,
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
            .filter(|s| s.receipt == 0)
            .map_or(0, |s| u32::from(s.cargo))
    }

    pub fn ed4_carriers(&self) -> u8 {
        self.opening.as_ref().map_or(0, |s| s.carriers)
    }

    pub(super) fn ed4_unloaded(&self) -> u8 {
        self.opening
            .as_ref()
            .map_or(0, |s| s.arrivals.iter().flatten().count() as u8)
    }

    pub fn ed4_carriers_in_transit(&self) -> u8 {
        self.ed4_carriers().saturating_sub(self.ed4_unloaded())
    }

    /// Index in the original loading order. Keep issued IDs after death.
    pub fn ed4_carrier_id(&self, load_index: usize) -> Option<UnitId> {
        *self.opening.as_ref()?.arrivals.get(load_index)?
    }

    pub(crate) fn load_ed4_manifest(&mut self, credits: u32, carriers: u8) -> bool {
        if self.tick != 0
            || credits == 0 && carriers == 0
            || credits > CARGO_CAPACITY_CREDITS
            || carriers > 2
            || self.spare_ids().is_none_or(|n| n < u32::from(carriers))
        {
            return false;
        }
        let Some(s) = self
            .opening
            .as_mut()
            .filter(|s| s.cargo == 0 && s.carriers == 0)
        else {
            return false;
        };
        s.cargo = credits as u16;
        s.carriers = carriers;
        true
    }

    pub(super) fn tick_ed4_cargo(&mut self) {
        let remaining = self.ed4_carriers_in_transit();
        if self.tick < TRAVEL || remaining == 0 && self.ed4_in_transit() == 0 {
            return;
        }
        let Some(mut s) = self.opening else { return };
        let Some(at) = self.unloading_tile(s.sites[0].0, true) else {
            return;
        };
        if remaining != 0 {
            // Transport::let_vehicle_go pops the last vehicle loaded.
            let Ok(id) = self.place_vehicle(Player(1), at, true) else {
                return;
            };
            self.apply_profile(id, self.recipe.expect("ED4 production").carrier.combat);
            s.arrivals[usize::from(remaining - 1)] = Some(id);
        }
        if s.receipt == 0 {
            self.credits[1] += u32::from(s.cargo);
        }
        s.receipt = self.tick;
        self.opening = Some(s);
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
        let mut support = [0; 9];
        for (i, u) in self.units().filter(|u| u.is_aircraft()).enumerate() {
            *support.get_mut(i).ok_or(Error::InvalidProfile)? = u.id.get();
        }
        let opening = Opening {
            support,
            cargo: 0,
            carriers: 0,
            arrivals: [None; 2],
            receipt: 0,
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

    /// A carrier could have landed and hasn't. The clock runs on to the end
    /// of the turn after a victory without unloading, so this is only valid
    /// once the objective is decided. Session::restore checks that.
    pub(crate) fn missed_ed4_unload(&self) -> bool {
        self.opening.is_some_and(|s| {
            self.tick >= TRAVEL
                && self.tick != s.receipt
                && (self.ed4_carriers_in_transit() != 0 || self.ed4_in_transit() != 0)
                && self.unloading_tile(s.sites[0].0, true).is_some()
        })
    }

    fn validate_manifest(&self, s: Opening, builder: UnitId) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let pad = s.sites[0].0;
        let landed = self.ed4_unloaded();
        let pending = self.ed4_carriers_in_transit();
        if u32::from(s.cargo) > CARGO_CAPACITY_CREDITS
            || s.carriers > 2
            || landed > s.carriers
            || s.receipt > self.tick
            || s.receipt != 0 && s.receipt < TRAVEL + u64::from(landed.saturating_sub(1))
            || s.carriers != 0 && (landed != 0) != (s.receipt != 0)
            || s.carriers == 0 && s.cargo == 0 && s.receipt != 0
            || self.tick == 0 && self.unit(pad).is_none()
        {
            return Err(bad);
        }
        let mut previous = builder;
        for (i, arrival) in s.arrivals.into_iter().enumerate().rev() {
            if arrival.is_some() != (pending..s.carriers).contains(&(i as u8)) {
                return Err(bad);
            }
            if let Some(id) = arrival {
                if id <= previous
                    || !self.has_issued(id)
                    || self
                        .unit(id)
                        .is_some_and(|u| u.player != Player(1) || !u.is_carrier())
                {
                    return Err(bad);
                }
                previous = id;
            }
        }
        // Unload happens last in the tick, after combat and other spawns.
        if s.receipt != 0 && s.receipt == self.tick {
            let zone = self.unit(pad).ok_or(bad)?;
            if landed != 0 {
                let last = self.unit(previous).ok_or(bad)?;
                if last.id.get() != self.last_id
                    || last.hp != last.max_hp()
                    || last.cargo() != 0
                    || !production::exits(zone.footprint(), zone.pos).any(|at| at == last.pos)
                {
                    return Err(bad);
                }
            } else if self.unloading_tile(pad, false).is_none() {
                return Err(bad);
            }
        }
        Ok(())
    }

    pub(super) fn validate_opening(&self) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let start = self.opening.ok_or(bad)?;
        let builder = self.constructor_id.ok_or(bad)?;
        self.validate_manifest(start, builder)?;
        if start.sites[2].0 >= start.sites[3].0
            || start
                .support
                .iter()
                .any(|&id| id >= builder.get() || start.sites.iter().any(|s| s.0.get() == id))
            || start
                .support
                .windows(2)
                .any(|ids| ids[1] != 0 && (ids[0] == 0 || ids[0] >= ids[1]))
            || start.profiles[0] == start.profiles[1]
            || !start.profiles[1].valid_shared_gun()
            || !matches!(start.profiles[1].travel, Travel::Vehicle { .. })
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
            let mut plane = false;
            let mut air = AirWeapon::None;
            if u.player == Player(1) {
                if u.id < builder && start.shape(u.id).is_none() {
                    return Err(bad);
                }
                if u.id > builder && u.combat.weapon.is_some() {
                    air = self.factory_gun(AirWeapon::None);
                }
            } else if u.id > builder {
                if u.combat == start.profiles[1] {
                    plane = true;
                    air = AirWeapon::Shared;
                } else if u.combat != start.profiles[0] {
                    return Err(bad);
                }
            } else {
                if u.combat.weapon.is_some() {
                    return Err(bad);
                }
                plane = start.support.contains(&u.id.get());
            }
            if u.air.weapon != air || u.is_aircraft() != plane || !self.valid_flight(u) {
                return Err(bad);
            }
        }
        Ok(())
    }

    // Reinforcements can start taking off on the first wave's tick.
    pub(crate) fn valid_ed4_arrivals(&self, first_wave: Option<u64>) -> bool {
        let Some(builder) = self.constructor_id else {
            return false;
        };
        self.units()
            .filter(|u| u.player == Player(0) && u.id > builder)
            .all(|u| {
                first_wave.is_some_and(|start| {
                    self.tick >= start && self.tick - start + 1 >= u.minimum_flight_ticks()
                })
            })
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
                    if profile == start.profiles[1] {
                        let plane = self.units.get_mut(&id).expect("new ED4 aircraft");
                        plane.flight = Some(Flight::new(false));
                        plane.air.weapon = AirWeapon::Shared;
                    }
                }
            }
        }
        self.rally_armed(target);
        self.refresh_vision();
    }
}

#[cfg(test)]
mod tests;
