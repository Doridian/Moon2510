//! LC scenario. Sites are fixed at deployment. A controller connects a
//! limited number of solar panels to one storage grid, drawn in ID order.
mod energy;
#[cfg(test)]
mod placed_test;

use super::production::Production;
use super::*;
use crate::mesh::Footprint;

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub(crate) struct LcSite {
    pub footprint: Footprint,
    pub kind: i32,
    pub guns: u8,
    pub generation: u16,
    pub demand: u16,
    pub panels: u16,
    pub battery_room: u16,
    pub loading_ticks: u16,
    pub sale_ticks: u16,
}

#[derive(Clone, Debug, Default)]
pub(super) struct PlantState {
    pub queue: Production,
    pub reload: u8,
    pub mining: u16,
    pub selling: u16,
    pub energy: u32,
    pub discharging: bool,
}

#[derive(Clone, Copy, Debug)]
pub(super) struct LcKit {
    /// The opening defense has scripted reinforcements. The second
    /// mission starts with both armies and receives no reinforcements.
    pub profiles: Option<[Combat; 6]>,
    pub initial: u32,
    pub factories: u16,
    pub mines: u16,
}

impl LcSite {
    pub(crate) fn valid_placed(self, combat: Combat) -> bool {
        self.valid(combat)
            && match self.kind {
                0 => {
                    self.guns > 0
                        && combat.valid_shared_gun()
                        && matches!(
                            combat.weapon,
                            Some(Weapon {
                                effect: Effect::Traced | Effect::PointRocket(_),
                                rounds: 1,
                                magazine: None,
                                burst_hold: Some(0),
                                ..
                            })
                        )
                }
                2 | 4 | 23 => self.guns == 0,
                8 => {
                    self.guns == 0
                        && self.demand == 50
                        && crate::parameters::valid_lc_supply_shape(self.footprint)
                }
                _ => false,
            }
    }

    pub(super) fn valid(self, c: Combat) -> bool {
        c.valid(self.guns == 0)
            && c.travel == Travel::Instant
            // LC sites use the synchronized, immediate firing path.
            && c.weapon.is_none_or(|gun| !gun.effect.projectile(false))
            && self.guns <= 2
            && (self.guns != 0) == c.weapon.is_some()
            && (self.guns == 0 || self.kind == 0)
            && (self.generation != 0) == matches!(self.kind, 1 | 23)
            && (self.panels != 0) == (self.kind == 2)
            && (self.battery_room != 0) == (self.kind == 4)
            && if self.kind == 31 {
                self.sale_ticks > 0 && self.loading_ticks > self.sale_ticks
            } else {
                self.sale_ticks == 0 && self.loading_ticks == 0
            }
    }
}

impl Unit {
    pub fn lc_guns(&self) -> u8 {
        match self.role {
            Role::Lc(site, _) => site.guns,
            _ => 0,
        }
    }

    pub fn lc_kind(&self) -> Option<i32> {
        if let Role::Lc(site, _) = self.role {
            Some(site.kind)
        } else {
            None
        }
    }

    pub(super) fn producer_mut(&mut self) -> Option<(Building, &mut Production)> {
        match &mut self.role {
            Role::Producer(k, q, _) => Some((*k, q)),
            Role::Lc(site, state) if site.kind == 33 => Some((Building::Factory, &mut state.queue)),
            _ => None,
        }
    }
}

impl World {
    // Reserve dry cells and IDs for later scripted groups, even if
    // airborne or amphibious units return to free ground tiles.
    pub(super) fn has_arrival_space(&self, reserve: usize) -> bool {
        let needed = self.units().flat_map(Unit::tiles).count() + reserve;
        self.last_id.checked_add(reserve as u32).is_some()
            && (0..self.land.height())
                .flat_map(|y| (0..self.land.width()).map(move |x| Pos { x, y }))
                .filter(|&at| self.standable(at))
                .take(needed)
                .count()
                == needed
    }

    pub fn lc(&self) -> bool {
        self.scenario == Scenario::Lc || self.lc_outposts()
    }

    /// These missions use static outposts without a production grid.
    pub fn lc_outposts(&self) -> bool {
        self.lc3() || self.lc_scripted_side()
    }

    pub(crate) fn lc_scripted_side(&self) -> bool {
        matches!(self.scenario, Scenario::Lc4 | Scenario::Lc5 | Scenario::Lc6)
    }

    pub(super) fn lc1(&self) -> bool {
        self.lc_kit.as_ref().is_some_and(|k| k.profiles.is_some())
    }

    pub(super) fn production_gun(&self) -> AirWeapon {
        self.factory_gun(if self.ucs3() || self.lc1() || self.lc2() {
            AirWeapon::Shared
        } else {
            AirWeapon::None
        })
    }

    pub fn lc2(&self) -> bool {
        !self.lc8()
            && !self.lc9()
            && !self.lc10()
            && self.lc_kit.is_some_and(|k| k.profiles.is_none())
    }
    pub fn last_issued(&self) -> u32 {
        self.last_id
    }
    pub fn research_centers(&self) -> u32 {
        self.units().filter(|u| u.lc_kind() == Some(12)).count() as u32
    }

    pub(crate) fn spawn_lc_site(
        &mut self,
        player: Player,
        at: Pos,
        site: LcSite,
        combat: Combat,
        percent: u8,
    ) -> Result<UnitId, Error> {
        if self.tick != 0
            || !self.generic_skirmish()
            || self.script_placement
            || self.recipe.is_some()
            || self.tunnels_enabled()
            || !site.valid_placed(combat)
            || !site.footprint.fits(
                at,
                self.land.width(),
                self.land.height(),
                self.land.border(),
            )
            || site
                .footprint
                .tiles(at)
                .any(|p| !self.standable(p) || self.land.bridge(p.x, p.y).is_some())
        {
            return Err(Error::InvalidProfile);
        }
        if !(1..=100).contains(&percent) {
            return Err(Error::InvalidInitialHp);
        }
        self.require_spare_id()?;
        let state = PlantState {
            energy: site.capacity(),
            ..PlantState::default()
        };
        let id = self.place(player, at, Role::Lc(site, state))?;
        let floor = self.ambient_temperature(combat.max_temperature);
        let unit = self.units.get_mut(&id).expect("new LC site");
        unit.equip_initial(combat, percent, floor);
        if site.guns != 0 {
            unit.load_placed_belt();
            unit.air.weapon = AirWeapon::Shared;
        }
        self.refresh_vision();
        Ok(id)
    }

    pub(super) fn placed_lc_site(&self, unit: &Unit) -> bool {
        let Role::Lc(site, state) = &unit.role else {
            return false;
        };
        self.generic_skirmish()
            && !self.script_placement
            && self.recipe.is_none()
            && !self.tunnels_enabled()
            && site.valid_placed(unit.combat)
            && (if site.guns != 0 {
                unit.air.weapon == AirWeapon::Shared
            } else {
                unit.air.weapon == AirWeapon::None
            })
            && state.valid_energy(*site, self.tick)
            && state.queue.queued == 0
            && state.queue.remaining == 0
            && state.mining == 0
            && state.selling == 0
            && (state.reload == 0
                || site.guns != 0
                    && state.reload <= unit.fire_delay()
                    && self.tick > u64::from(unit.fire_delay() - state.reload))
            && unit
                .tiles()
                .all(|p| self.standable(p) && self.land.bridge(p.x, p.y).is_none())
    }

    pub(crate) fn lc_structure(
        &mut self,
        at: Pos,
        site: LcSite,
        combat: Combat,
    ) -> Result<UnitId, Error> {
        if self.tick != 0 || self.scenario != Scenario::Skirmish || !site.valid(combat) {
            return Err(Error::InvalidProfile);
        }
        // read_object_line (src/objectfiles.cpp) sets placed batteries to
        // 100% after reset_by_kind sets the construction default of 25%.
        let state = PlantState {
            energy: site.capacity(),
            ..PlantState::default()
        };
        let id = self.place(Player(1), at, Role::Lc(site, state))?;
        self.apply_profile(id, combat);
        self.refresh_vision();
        Ok(id)
    }

    pub(crate) fn set_lc(
        &mut self,
        defender: Product,
        profiles: Option<[Combat; 6]>,
    ) -> Result<(), Error> {
        if self.tick != 0
            || self.scenario != Scenario::Skirmish
            || self.participants != 3
            || self.recipe.is_some()
        {
            return Err(Error::InvalidProfile);
        }
        self.scenario = Scenario::Lc;
        self.defender = Some(defender);
        let count = |kind| self.units().filter(|u| u.lc_kind() == Some(kind)).count() as u16;
        self.lc_kit = Some(LcKit {
            profiles,
            initial: self.last_id,
            factories: count(33),
            mines: count(31),
        });
        if self.lc2() {
            self.register_air_roster()?;
        }
        if profiles.is_some() || self.lc2() {
            // Deployment checks every integral gun against the archive.
            // Each mount shares its ammunition and cooldown across both domains.
            for u in self.units.values_mut() {
                if matches!(u.role, Role::Lc(s, _) if s.guns > 0) {
                    u.air.weapon = AirWeapon::Shared;
                }
            }
        }
        self.credits[0] = 0;
        self.credits[1] = 0;
        self.validate_lc(0)
    }

    pub(crate) fn lc_attack(&mut self, target: Pos, origins: [Pos; 2], repeats: u8) {
        let Some(profiles) = self.lc_kit.and_then(|k| k.profiles) else {
            return;
        };
        for _ in 0..repeats {
            for at in origins {
                for (slot, (at, combat)) in self
                    .shore_tiles(at, 6)
                    .into_iter()
                    .zip(profiles)
                    .enumerate()
                {
                    if self.require_spare_id().is_err() {
                        break;
                    }
                    let Ok(id) = self.place_vehicle(Player(0), at, false) else {
                        break;
                    };
                    self.apply_profile(id, combat);
                    if slot == 5 {
                        self.units.get_mut(&id).expect("new LC1 raider").flight =
                            Some(Flight::new(true));
                    }
                }
            }
        }
        self.lc_rally(target);
        self.refresh_vision();
    }

    pub(crate) fn lc_rally(&mut self, target: Pos) {
        for u in self
            .units
            .values_mut()
            .filter(|u| u.player == Player(0) && u.combat.weapon.is_some())
        {
            if let Role::Vehicle { order, .. } = &mut u.role {
                *order = Order::Rally(target);
                u.check = None;
            }
        }
    }

    pub(crate) fn lc_clear_ed(&mut self) {
        self.units.retain(|_, u| {
            if u.player == Player(0) {
                return false;
            }
            u.check = None;
            if let Role::Vehicle { order, .. } = &mut u.role
                && matches!(order, Order::Attack(_))
            {
                *order = Order::Idle;
                u.travel_progress = 0;
            }
            true
        });
        self.refresh_vision();
    }

    pub(super) fn lc_target(&self, tower: &Unit) -> Option<(UnitId, Pos)> {
        if let Some(target) = tower.check.and_then(|c| self.unit(c.target))
            && tower.layer == target.layer
            && tower.can_attack(target)
            && self.visible_unit(tower.player, target)
        {
            let from = tower.closest_tile(target.pos);
            if tower.reaches_from(from, target.pos) {
                return Some((target.id, from));
            }
        }
        self.units()
            .filter(|u| {
                u.player == Player(0)
                    && tower.layer == u.layer
                    && tower.can_attack(u)
                    && self.visible_unit(Player(1), u)
            })
            .filter_map(|u| {
                let from = tower.closest_tile(u.pos);
                tower.reaches_from(from, u.pos).then_some((
                    WeaponRange::half_distance(from, u.pos),
                    u.id,
                    from,
                ))
            })
            .min()
            .map(|(_, id, from)| (id, from))
    }

    // Building::find_resource_tile searches x before y within three tiles.
    // A load is sold over multiple powered ticks, with any integer remainder
    // paid on the following tick (Building::sell).
    pub(super) fn tick_lc_mines(&mut self) {
        let powered = self.lc_power().0;
        for u in self.units.values_mut() {
            let Role::Lc(site, state) = &mut u.role else {
                continue;
            };
            if site.kind != 31 || !powered.contains(&u.id) {
                continue;
            }
            if state.selling != 0 {
                state.selling -= 1;
                let sale = u32::from(site.sale_ticks);
                let credit = if state.selling == 0 {
                    economy::SALE % sale
                } else {
                    economy::SALE / sale
                };
                self.credits[1] += credit;
                self.income[1] += credit;
            }
            state.mining += 1;
            if state.mining != site.loading_ticks {
                continue;
            }
            state.mining = 0;
            let p = u.pos;
            'ore: for x in p.x.saturating_sub(3)..=p.x + 3 {
                for y in p.y.saturating_sub(3)..=p.y + 3 {
                    let at = Pos { x, y };
                    let Some(point) = self.land.point(x, y) else {
                        continue;
                    };
                    let left = self.remaining.get(&at).copied().unwrap_or(point.resources);
                    if left == 0 {
                        continue;
                    }
                    self.remaining
                        .insert(at, left.saturating_sub(economy::LOAD));
                    state.selling = site.sale_ticks + 1;
                    break 'ore;
                }
            }
        }
    }
}

impl World {
    fn lc_arrivals(&self) -> Option<u32> {
        self.last_id
            .checked_sub(self.lc_kit?.initial)?
            .checked_sub(self.accounts[1].production[0].launched)
    }

    /// Rallies are script orders. Player commands can replace them with
    /// normal moves, but cannot redirect them or create new rallies.
    pub(crate) fn valid_lc_waves(
        &self,
        requested: u32,
        target: Option<Pos>,
        cleared: bool,
    ) -> bool {
        let (Some(kit), Some(arrivals)) = (self.lc_kit, self.lc_arrivals()) else {
            return false;
        };
        let mut survivors = 0;
        for u in self.units().filter(|u| u.player == Player(0)) {
            if u.id.get() > kit.initial {
                survivors += 1;
            } else if cleared {
                return false;
            }
            if matches!(u.order(), Order::Rally(to) if Some(to) != target) {
                return false;
            }
        }
        if survivors > arrivals || arrivals > requested {
            return false;
        }
        if arrivals == requested {
            return true;
        }
        // A failed placement requires a full map. shore_tiles checks every
        // dry cell. Allow each initial object its maximum 4x4 footprint
        // and one tile per later vehicle, even for objects lost since then.
        let capacity = (kit.initial as usize * 15).saturating_add(self.last_id as usize);
        let dry = (0..self.land.height())
            .flat_map(|y| (0..self.land.width()).filter(move |&x| self.standable(Pos { x, y })));
        dry.count() <= capacity
    }

    pub(super) fn validate_lc(&self, deaths: u32) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let orbit = self.has_orbit();
        let mixed = self.tutorial_lc() || self.lc2() || self.lc8() || self.lc9() || self.lc10();
        self.validate_lc10()?;
        self.validate_lc9()?;
        self.validate_lc8()?;
        let (initial, plants, mine_count, profiles) = if orbit {
            let (initial, plants, mine_count) = self.validate_lc7()?;
            (initial, plants, mine_count, None)
        } else {
            let kit = self.lc_kit.ok_or(bad)?;
            (
                kit.initial,
                u32::from(kit.factories),
                u32::from(kit.mines),
                kit.profiles,
            )
        };
        if self.lc2() {
            self.validate_air_roster(initial)?;
        }
        let d = self.defender.ok_or(bad)?;
        let a = &self.accounts[1];
        let ledger = a.production[0];
        let lost_labs = if mixed || orbit {
            0
        } else {
            3u32.checked_sub(self.research_centers()).ok_or(bad)?
        };
        if initial as usize > self.land.points().len()
            || !orbit && (if mixed { 2 } else { 4 }) + plants + mine_count > initial
            || d.price == 0
            || d.ticks == 0
            || !d.combat.valid(false)
            || d.combat.weapon.is_none()
            || profiles.is_some_and(|ps| ps.iter().any(|p| !p.valid(false) || p.weapon.is_none()))
            || profiles.is_some_and(|ps| {
                !matches!(ps[5].travel, Travel::Vehicle { .. }) || ps[..5].contains(&ps[5])
            })
            || a.cancelled.is_some()
            || a.building_orders != [0; Building::WITH_PAD.len()]
            || a.production[1].paid != 0
            || a.production[1].launched != 0
            || !orbit
                && !self.lc8()
                && !self.lc9()
                && !self.lc10()
                && self
                    .lc_arrivals()
                    .is_none_or(|n| n > 288 || (self.lc2() && n != 0))
        {
            return Err(bad);
        }
        let mut factories = 0;
        let mut mines = 0;
        let mut queued = 0u32;
        let mut survivors = 0;
        let period = u64::from(d.ticks);
        let mut launch_capacity = 0u64;
        let mut last_rotor = initial;
        for u in self.units() {
            if let Some(ps) = &profiles {
                let rotor = u.player == Player(0) && u.id.get() > initial && u.combat == ps[5];
                // Each rotorcraft is preceded by five ground arrivals. Truncated
                // blocks on a full map can omit the aircraft, never the tanks.
                if rotor {
                    if u.id.get() - last_rotor < 6 {
                        return Err(bad);
                    }
                    last_rotor = u.id.get();
                }
                if u.is_aircraft() != rotor
                    || u.player == Player(0) && u.air.weapon != AirWeapon::None
                {
                    return Err(bad);
                }
            }
            match (u.player, &u.role) {
                (Player(1), Role::Lc(s, state)) => {
                    if !s.valid(u.combat)
                        || (profiles.is_some() || self.lc2())
                            && s.guns > 0
                            && u.air.weapon != AirWeapon::Shared
                        || !state.valid_energy(*s, self.tick)
                        || !orbit && u.id.get() > initial
                        || state.reload > u.fire_delay()
                        || self.tick == 0 && state.reload != 0
                    {
                        return Err(bad);
                    }
                    let q = &state.queue;
                    if q.queued > production::QUEUE_LIMIT
                        || q.queued == 0 && q.remaining != 0
                        || q.remaining > d.ticks
                        || q.queued > 0 && s.kind != 33
                    {
                        return Err(bad);
                    }
                    // Count complete production periods per factory. The
                    // active order has already used some of this time, even
                    // if it is finished and waiting for a free exit.
                    if s.kind == 33 {
                        let spent = if q.queued == 0 {
                            0
                        } else {
                            d.ticks - q.remaining
                        };
                        let available = self.tick.checked_sub(u64::from(spent)).ok_or(bad)?;
                        launch_capacity = launch_capacity.saturating_add(available / period);
                    }
                    queued += u32::from(q.queued);
                    factories += u32::from(s.kind == 33);
                    mines += u32::from(s.kind == 31);
                    if s.kind == 31 {
                        if state.mining >= s.loading_ticks
                            || u64::from(state.mining) > self.tick
                            || state.selling != 0
                                && (u32::from(state.mining) + u32::from(state.selling)
                                    != u32::from(s.sale_ticks) + 1
                                    || self.tick
                                        < u64::from(s.loading_ticks) + u64::from(state.mining))
                        {
                            return Err(bad);
                        }
                    } else if state.selling != 0 || state.mining != 0 {
                        return Err(bad);
                    }
                }
                (_, Role::Vehicle { .. }) if self.training_helper() == Some(u.id) => {}
                (_, Role::Vehicle { .. })
                    if self.lc9_arrival(u).is_some() || self.lc10_arrival(u).is_some() => {}
                (Player(0), Role::Vehicle { .. }) if self.lc8() && u.id.get() > initial => {}
                (Player(0 | 2), _) if orbit => {}
                (Player(0), Role::Outpost { dormant: false, .. })
                    if mixed && u.id.get() <= initial => {}
                (
                    Player(0 | 1),
                    Role::Vehicle {
                        kind: VehicleKind::Profiled,
                        cargo: 0,
                        ..
                    },
                ) if mixed && u.id.get() <= initial => {}
                (
                    Player(1),
                    Role::Vehicle {
                        kind: VehicleKind::Profiled,
                        cargo: 0,
                        ..
                    },
                ) if u.id.get() > initial
                    && u.combat == d.combat
                    && !u.is_aircraft()
                    && u.air.weapon == self.production_gun() =>
                {
                    survivors += 1
                }
                (
                    Player(0),
                    Role::Vehicle {
                        kind: VehicleKind::Profiled,
                        cargo: 0,
                        ..
                    },
                ) if u.combat.weapon.is_some()
                    && (u.id.get() <= initial
                        || profiles.is_some_and(|ps| ps.contains(&u.combat))) => {}
                _ => return Err(bad),
            }
        }
        let lost_factories = plants.checked_sub(factories).ok_or(bad)?;
        // Lost factories may have been active right up to this tick.
        launch_capacity = launch_capacity
            .saturating_add((self.tick / period).saturating_mul(u64::from(lost_factories)));
        let lost_mines = mine_count.checked_sub(mines).ok_or(bad)?;
        let canceled = ledger
            .paid
            .checked_sub(ledger.launched)
            .and_then(|n| n.checked_sub(queued))
            .ok_or(bad)?;
        if ledger.launched < survivors
            || ledger.launched - survivors
                > deaths.saturating_sub(lost_factories + lost_mines + lost_labs)
            || lost_factories + lost_mines + lost_labs > deaths
            || canceled > lost_factories.saturating_mul(u32::from(production::QUEUE_LIMIT))
            || u64::from(ledger.launched) > launch_capacity
        {
            return Err(bad);
        }
        Ok(())
    }

    pub(super) fn validate_lc_income(&self, loads: u32) -> Result<(), Error> {
        let mut lost = if let Some(kit) = self.lc_kit {
            u32::from(kit.mines)
        } else {
            self.orbital_mines()?
        };
        let mut unpaid = 0u32;
        for u in self.units() {
            if let Role::Lc(site, state) = &u.role
                && site.kind == 31
            {
                lost -= 1;
                if state.selling != 0 {
                    let rate = economy::SALE / u32::from(site.sale_ticks);
                    unpaid += economy::SALE - rate * u32::from(site.sale_ticks + 1 - state.selling);
                }
            }
        }
        let available = u64::from(self.starting_credits(1)) + u64::from(self.income[1]);
        let paid = u64::from(self.accounts[1].production[0].paid);
        let charge = u64::from(self.defender.ok_or(Error::InvalidSnapshot)?.price);
        if loads
            .checked_mul(economy::SALE)
            .and_then(|v| v.checked_sub(unpaid))
            .and_then(|v| v.checked_sub(self.income[1]))
            .is_none_or(|v| v > lost.saturating_mul(economy::SALE))
            || available
                .checked_sub(paid * charge)
                .and_then(|v| v.checked_sub(self.orbital_cost_total()?))
                != Some(u64::from(self.credits[1]))
            || (0..16).any(|i| {
                i != 1 && (self.credits[i] != self.starting_credits(i) || self.income[i] != 0)
            })
        {
            return Err(Error::InvalidSnapshot);
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests;

#[cfg(test)]
#[path = "lc/assault_test.rs"]
mod assault_test;
