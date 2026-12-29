//! UCS4 shares the construction ledger with UCS3. Its last sixteen vehicles
//! arrive on mission orders and must never count as factory production.
use super::*;

#[derive(Clone, Copy, Debug)]
pub(super) struct Convoy {
    pub(super) profiles: [Combat; 2],
    pub(super) first: Option<UnitId>,
    pub(super) launcher: Weapon,
}

impl World {
    pub fn siege(&self) -> bool {
        self.convoy.is_some()
    }

    pub(crate) fn set_siege(
        &mut self,
        kit: ConquestKit,
        escorts: [Combat; 2],
        launcher: Weapon,
        at: Pos,
    ) -> Result<(), Error> {
        if self.tick != 0
            || self.scenario != Scenario::Skirmish
            || self.participants != 1
            || self.recipe.is_some()
            || !kit.valid()
            || self.gates.len() != 1
            || !escorts.iter().all(|p| p.valid(false) && p.weapon.is_some())
        {
            return Err(Error::InvalidProfile);
        }
        let id = self.place(
            Player(1),
            at,
            Role::Builder {
                order: Order::Idle,
                site: None,
            },
        )?;
        self.apply_profile(id, kit.builder);
        self.scenario = Scenario::UcsConquest;
        self.kit = Some(kit);
        self.constructor_id = Some(id);
        self.convoy = Some(Convoy {
            profiles: escorts,
            first: None,
            launcher,
        });
        self.register_air_roster()?;
        for slot in 0..2 {
            self.credits[slot] = self.starting_credits(slot);
        }
        self.start_exploration(false)?;
        self.validate_conquest(kit)
    }

    pub(crate) fn convoy_first(&self) -> Option<UnitId> {
        self.convoy?.first
    }

    pub fn siege_escort(&self, id: UnitId) -> Option<usize> {
        let n = id.get().checked_sub(self.convoy_first()?.get())?;
        (n < 16).then_some(n as usize)
    }

    pub(crate) fn arrive_convoy(&mut self, entry: Pos, gate: Pos) -> Option<UnitId> {
        let convoy = self.convoy?;
        if convoy.first.is_some() || self.spare_ids()? < 16 || !self.gates.contains(&gate) {
            return None;
        }
        let places = self.arrival_tiles(entry);
        // Keep all sixteen IDs consecutive. A crowded entry retries next tick.
        if places.len() < 16 {
            return None;
        }
        let first = UnitId::new(self.last_id + 1)?;
        for (i, at) in places.into_iter().take(16).enumerate() {
            let id = self
                .place_vehicle(Player(1), at, false)
                .expect("reserved surface arrival");
            self.apply_profile(id, convoy.profiles[(i % 4) / 2]);
            let u = self.units.get_mut(&id).expect("new escort");
            if i % 4 >= 2 {
                u.air.weapon = AirWeapon::Separate(convoy.launcher);
                u.air.rounds = convoy.launcher.magazine.map_or(0, |m| m.capacity);
            }
            if let Role::Vehicle { order, .. } = &mut u.role {
                *order = Order::Enter(gate);
            }
        }
        self.convoy.as_mut()?.first = Some(first);
        self.refresh_vision();
        Some(first)
    }

    pub(crate) fn clear_siege_force(&mut self, dormant: bool) {
        let remove: BTreeSet<_> = self
            .units()
            .filter(|u| u.player == Player(0) && u.is_dormant() == dormant)
            .map(Unit::id)
            .collect();
        self.units.retain(|id, _| !remove.contains(id));
        self.clear_dead_targets(&remove);
        self.refresh_vision();
    }

    pub(super) fn validate_convoy(&self, c: Convoy) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let builder = self.constructor_id.ok_or(bad)?;
        if !(Combat {
            weapon: Some(c.launcher),
            ..Combat::STOCK
        })
        .valid(false)
            || self.gates.len() != 1
            || self.tick == 0 && self.last_id != builder.get()
            || !c
                .profiles
                .iter()
                .all(|p| p.valid(false) && p.weapon.is_some())
            || self.units().any(|u| {
                u.player == Player(0) && u.id >= builder || u.player == Player(1) && u.id < builder
            })
        {
            return Err(bad);
        }
        if let Some(first) = c.first {
            if first <= builder
                || first
                    .get()
                    .checked_add(15)
                    .is_none_or(|last| last > self.last_id)
            {
                return Err(bad);
            }
            for n in 0..16 {
                let u = self
                    .unit(UnitId::new(first.get() + n).ok_or(bad)?)
                    .ok_or(bad)?;
                if u.player != Player(1)
                    || u.combat != c.profiles[(n as usize % 4) / 2]
                    || !u.can_enter()
                {
                    return Err(bad);
                }
            }
        }
        Ok(())
    }
}

impl World {
    // A scripted convoy needs to vacate the lower landing. Pick an
    // unclaimed staging tile in its connected region, leaving room for
    // the rest of the column. Player-issued Enter orders still stop.
    pub(super) fn park_escort(&mut self, id: UnitId) {
        if self.siege_escort(id).is_none() {
            return;
        }
        let gate = self.units[&id].pos;
        let movers = BTreeMap::from([(gate, id)]);
        let claimed: BTreeSet<_> = self
            .units()
            .filter(|u| u.layer == Layer::Tunnel)
            .filter_map(|u| match u.order() {
                Order::Move(to) => Some(to),
                _ => None,
            })
            .collect();
        let destination = self
            .movement_regions_for(Domain::Tunnel, Player(1), &movers)
            .into_iter()
            .flatten()
            .filter(|&p| p != gate && !claimed.contains(&p))
            .min_by_key(|&p| p.distance(gate).abs_diff(7));
        if let Some(to) = destination
            && let Role::Vehicle { order, .. } =
                &mut self.units.get_mut(&id).expect("live escort").role
        {
            *order = Order::Move(to);
        }
    }

    pub(crate) fn rally_armed(&mut self, to: Pos) {
        for u in self.units.values_mut() {
            if u.player == Player(0)
                && u.layer == Layer::Surface
                && u.combat.weapon.is_some()
                && let Role::Vehicle { order, .. } = &mut u.role
            {
                *order = Order::Rally(to);
                u.check = None;
            }
        }
    }
}

#[cfg(test)]
mod tests;
