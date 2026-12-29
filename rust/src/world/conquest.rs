//! UCS construction and mission 3 deployment. The one construction vehicle
//! can build a power grid with several factories. Their queues are independent.
use super::*;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(crate) struct ConquestKit {
    pub plant: Plan,
    pub factory: Plan,
    pub capacity: u16,
    pub reach: u16,
    pub builder: Combat,
    pub vehicle: Product,
}

impl ConquestKit {
    pub(super) fn valid(&self) -> bool {
        self.plant.demand == 0
            && self.factory.demand > 0
            && self.capacity >= self.factory.demand
            && self.reach > 0
            && self.builder.valid(true)
            && [self.plant, self.factory].iter().all(|p| {
                p.combat.valid(true)
                    && p.combat.travel == Travel::Instant
                    && p.ticks > 0
                    && p.price > 0
            })
            && self.vehicle.combat.valid(false)
            && self.vehicle.combat.weapon.is_some()
            && self.vehicle.price > 0
            && self.vehicle.ticks > 0
    }

    pub(super) fn plan(&self, kind: Building) -> Option<Plan> {
        match kind {
            Building::Factory => Some(self.factory),
            Building::PowerPlant => Some(self.plant),
            _ => None,
        }
    }
}

impl World {
    pub(crate) fn allow_ucs_pad(&mut self, plan: Plan) -> std::io::Result<()> {
        if self.tick != 0
            || self.scenario != Scenario::Skirmish
            || self.ucs_landing.is_some()
            || !valid_pad(plan)
        {
            return Err(crate::session::invalid("invalid UCS landing zone setup"));
        }
        self.ucs_landing = Some(plan);
        Ok(())
    }

    /// A live UCS landing zone, whether mission-supplied or constructed.
    pub fn ucs_pad(&self) -> Option<UnitId> {
        if self.ucs7() {
            return self.ucs7_pad();
        }
        self.ucs_landing?;
        self.units()
            .find(|u| u.player == Player(1) && u.building() == Some(Building::LandingZone))
            .map(Unit::id)
    }

    pub(crate) fn has_constructor(&self) -> bool {
        self.constructor_id.is_some()
    }
    pub fn conquest(&self) -> bool {
        self.scenario == Scenario::UcsConquest
    }

    pub(super) fn has_account(&self, player: Player) -> bool {
        self.tutorial_ed3() && player == Player(1)
            || self.recipe_for(player).is_some()
            || (self.scenario == Scenario::Lc || self.conquest()) && player == Player(1)
    }

    pub(crate) fn conquest_counts(&self, player: Player) -> (u32, u32) {
        let mut counts = (0, 0);
        for u in self
            .units()
            .filter(|u| u.player == player && !u.is_dormant())
        {
            if u.building().is_some() {
                counts.1 += 1;
            } else {
                counts.0 += 1;
            }
        }
        counts
    }

    pub(crate) fn lost_units(&self) -> u32 {
        self.last_id - self.units.len() as u32
    }

    pub(crate) fn set_conquest(
        &mut self,
        kit: ConquestKit,
        profiles: [Combat; 3],
    ) -> Result<(), Error> {
        if self.tick != 0
            || self.participants != 3
            || self.recipe.is_some()
            || self.scenario != Scenario::Skirmish
            || !kit.valid()
            || !profiles.iter().all(|p| p.valid(false))
        {
            return Err(Error::InvalidProfile);
        }
        self.scenario = Scenario::UcsConquest;
        self.kit = Some(kit);
        self.reinforcements = Some(profiles);
        self.credits[0] = self.starting_credits(0);
        self.credits[1] = self.starting_credits(1);
        self.start_exploration(false)?;
        self.validate_conquest(kit)
    }

    pub(crate) fn deploy_constructor(&mut self, at: Pos) {
        let Some(builder) = self
            .kit
            .map(|kit| kit.builder)
            .or_else(|| self.defection.map(|d| d.builder))
            .or_else(|| self.radar.as_ref().map(|r| r.profiles[2]))
            .or_else(|| self.reinforcements.filter(|_| self.ed1()).map(|p| p[2]))
        else {
            return;
        };
        if self.constructor_id.is_some() || self.require_spare_id().is_err() {
            return;
        }
        for pos in self.arrival_tiles(at) {
            if let Ok(id) = self.place(
                Player(1),
                pos,
                Role::Builder {
                    order: Order::Idle,
                    site: None,
                },
            ) {
                self.apply_profile(id, builder);
                self.constructor_id = Some(id);
                self.refresh_vision();
                break;
            }
        }
    }

    pub(crate) fn activate_outposts(&mut self, ids: [UnitId; 3]) {
        for id in ids {
            if let Some(Unit {
                role: Role::Outpost { dormant, .. },
                ..
            }) = self.units.get_mut(&id)
            {
                *dormant = false;
            }
        }
        self.refresh_vision();
    }

    // A single builder serializes construction. A factory can be lost with
    // paid orders, so aggregate queues by owner before comparing its ledger.
    pub(super) fn validate_conquest(&self, kit: ConquestKit) -> Result<(), Error> {
        if self.coalition.is_some() {
            self.validate_ucs9()?;
        }
        if self.ucs8() {
            self.validate_ucs8()?;
        }
        if self.ucs7() {
            self.validate_ucs7(kit)?;
        }
        if self.ucs6() {
            self.validate_ucs6()?;
        }
        if self.ucs5() {
            self.validate_ucs5()?;
        }
        if let Some(c) = self.convoy {
            self.validate_convoy(c)?;
        }
        let account = &self.accounts[1];
        let vehicle = account.production[0];
        let mut facilities = [0u32; Building::WITH_PAD.len()];
        let mut queued = 0;
        let mut built_units = 0;
        let mut elapsed = 0u64;
        let mut builder = false;
        let bad = Error::InvalidSnapshot;
        if self.constructor_id.is_some_and(|id| {
            self.tick == 0
                && !self.siege()
                && !self.ucs6()
                && !self.ucs7()
                && !self.ucs8()
                && self.coalition.is_none()
                || !self.has_issued(id)
        }) || self.income.iter().enumerate().any(|(slot, &n)| {
            n != 0
                && (!(self.siege()
                    || self.ucs5()
                    || self.ucs6()
                    || self.ucs7()
                    || self.ucs8()
                    || self.coalition.is_some())
                    || slot != 1
                    || !self.ucs5()
                        && !self.ucs6()
                        && !self.ucs7()
                        && !self.ucs8()
                        && self.coalition.is_none()
                        && vehicle.launched == 0)
        }) || self.credits[0] != self.starting_credits(0)
            || self.units().filter(|u| u.is_dormant()).count() > if self.siege() { 42 } else { 3 }
            || !self.ucs7() && account.production[1].paid != 0
            || !self.ucs7() && account.production[1].launched != 0
            || account.building_orders[2..5] != [0; 3]
            || match self.ucs_landing {
                Some(plan) => {
                    !valid_pad(plan)
                        || !(self.siege() || self.ucs6() || self.reinforcements.is_some())
                }
                None => account.building_orders[Building::LandingZone as usize] != 0,
            }
            || self.constructor_id.is_none()
                && (account.building_orders != [0; Building::WITH_PAD.len()]
                    || account.cancelled.is_some())
            || account
                .cancelled
                .is_some_and(|kind| self.plan(kind).is_none())
        {
            return Err(bad);
        }
        for u in self.units() {
            if u.cargo() != 0
                && (!(self.siege()
                    || self.ucs5()
                    || self.ucs6()
                    || self.ucs7()
                    || self.ucs8()
                    || self.coalition.is_some())
                    || u.player != Player(1))
                || u.is_carrier()
                || (self.constructor_id == Some(u.id)) != u.is_builder()
            {
                return Err(bad);
            }
            match (u.player.0, &u.role) {
                (2, Role::Vehicle { .. } | Role::Outpost { .. })
                    if self.ucs5()
                        || self.ucs6()
                        || self.ucs7()
                        || self.ucs8()
                        || self.coalition.is_some() => {}
                (3, Role::Vehicle { .. }) | (1, Role::Outpost { .. })
                    if self.ucs6() || self.ucs7() || self.ucs8() || self.coalition.is_some() => {}
                (3, Role::Outpost { .. }) if self.ucs10() => {}
                (0, Role::Vehicle { .. } | Role::Outpost { .. }) => {}
                (1, Role::Vehicle { .. }) => {
                    if self.ucs7() && u.is_aircraft()
                        || self.siege_escort(u.id).is_some()
                        || self.ucs6_arrival(u) == Some(0)
                        || self.ucs8_arrival(u).is_some()
                    {
                        continue;
                    }
                    if self.constructor_id.is_some_and(|id| u.id > id) {
                        if u.combat != kit.vehicle.combat {
                            return Err(bad);
                        }
                        built_units += 1;
                    }
                }
                (1, Role::Producer(Building::Base, ..)) if self.ucs7_airfield() == Some(u.id) => {}
                (1, Role::Builder { site, .. }) => {
                    if builder || u.combat != kit.builder || account.cancelled.is_some() {
                        return Err(bad);
                    }
                    builder = true;
                    if let Some((kind, at, left, _)) = *site {
                        self.check_site(u, kind, at)
                            .map_err(|_| Error::InvalidSnapshot)?;
                        let ticks = self.plan(kind).ok_or(Error::InvalidSnapshot)?.ticks;
                        if u.order() != Order::Idle || !(1..=ticks).contains(&left) {
                            return Err(bad);
                        }
                        elapsed += u64::from(ticks - left);
                    }
                }
                (
                    1,
                    Role::Building(Building::PowerPlant | Building::LandingZone, _)
                    | Role::Producer(Building::Factory, ..),
                ) => {
                    let kind = u.building().ok_or(Error::InvalidSnapshot)?;
                    let plan = self.plan(kind).ok_or(Error::InvalidSnapshot)?;
                    if self.fleet.as_ref().is_none_or(|f| f.shape(u.id).is_none())
                        && self.ucs10_shape(u.id).is_none()
                        && (u.combat != plan.combat
                            || !self.constructor_id.is_some_and(|id| u.id > id))
                    {
                        return Err(bad);
                    }
                    facilities[kind as usize] += 1;
                    if let Some((n, remaining)) = u.production() {
                        if remaining > kit.vehicle.ticks
                            || n > 0 && u64::from(kit.vehicle.ticks - remaining) > self.tick
                        {
                            return Err(bad);
                        }
                        queued += u32::from(n);
                    }
                }
                _ => return Err(bad),
            }
        }
        let mut spent = u128::from(vehicle.paid) * u128::from(kit.vehicle.price);
        if let Some(f) = &self.fleet {
            spent += u128::from(account.production[1].paid) * u128::from(f.bomber.price);
        }
        let mut destroyed = u64::from(self.constructor_id.is_some() && !builder);
        let mut completed = [0u32; Building::WITH_PAD.len()];
        for (kind, plan) in [
            (Building::PowerPlant, kit.plant),
            (Building::Factory, kit.factory),
        ]
        .into_iter()
        .chain(self.ucs_landing.map(|plan| (Building::LandingZone, plan)))
        {
            let i = kind as usize;
            let total = self
                .completed_buildings(Player(1), kind)
                .ok_or(Error::InvalidSnapshot)?;
            let supplied = if self.ucs10() {
                [7, 15][i]
            } else if self.ucs7() {
                [4, 3][i]
            } else {
                0
            };
            let available = total.checked_add(supplied).ok_or(bad)?;
            if available < facilities[i] || !self.can_repeat(kind) && facilities[i] > 1 {
                return Err(bad);
            }
            completed[i] = available;
            spent += u128::from(account.building_orders[i]) * u128::from(plan.price);
            elapsed += u64::from(total) * u64::from(plan.ticks);
            destroyed += u64::from(available - facilities[i]);
        }
        let cancelled = vehicle
            .paid
            .checked_sub(vehicle.launched)
            .and_then(|n| n.checked_sub(queued))
            .ok_or(Error::InvalidSnapshot)?;
        if spent + u128::from(self.credits[1])
            != u128::from(self.starting_credits(1)) + u128::from(self.income[1])
            || elapsed > self.tick
            || vehicle.paid > 0 && completed[..2].contains(&0)
            || vehicle.launched < built_units
            || destroyed + u64::from(vehicle.launched - built_units) > u64::from(self.lost_units())
            || cancelled
                > (completed[1] - facilities[1]).saturating_mul(u32::from(production::QUEUE_LIMIT))
            || u64::from(vehicle.launched) * u64::from(kit.vehicle.ticks)
                > self.tick.saturating_mul(u64::from(completed[1]))
        {
            return Err(bad);
        }
        Ok(())
    }
}

// Only the surface UCSBLZ profile has been implemented for these missions.
fn valid_pad(p: Plan) -> bool {
    p.price == 500
        && p.ticks == 500
        && p.demand == 0
        && p.footprint == Footprint::SINGLE
        && p.combat
            == Combat {
                max_hp: 300,
                armor: 0,
                sight: 2,
                shield: None,
                weapon: None,
                travel: Travel::Instant,
            }
}

#[cfg(test)]
mod tests;
