//! Share base queues with haulers, keeping the blueprint after losses.
use super::*;
use production::Ledger;
#[derive(Clone, Copy, Debug)]
pub(super) struct Delivery {
    launched: u64,
    pub(super) payload: u16,
}
#[derive(Clone, Debug)]
pub(in crate::world) struct Workshop {
    pub(super) profile: Combat,
    orders: Ledger,
    pending: BTreeSet<UnitId>,
    pub(super) live: BTreeMap<UnitId, Delivery>,
}
impl Workshop {
    pub(in crate::world) fn new(profile: Combat) -> Self {
        Self {
            profile,
            orders: Ledger::default(),
            pending: BTreeSet::new(),
            live: BTreeMap::new(),
        }
    }
    pub(super) fn remove(&mut self, id: UnitId) {
        self.pending.remove(&id);
        self.live.remove(&id);
    }
    pub(super) fn write(&self, b: &mut Vec<u8>) {
        snapshot::write_combat(b, self.profile);
        b.extend(self.orders.paid.to_le_bytes());
        b.extend(self.orders.launched.to_le_bytes());
        b.extend((self.pending.len() as u32).to_le_bytes());
        for id in &self.pending {
            b.extend(id.get().to_le_bytes());
        }
        b.extend((self.live.len() as u32).to_le_bytes());
        for (id, order) in &self.live {
            b.extend(id.get().to_le_bytes());
            b.extend(order.launched.to_le_bytes());
            b.extend(order.payload.to_le_bytes());
        }
    }
    pub(super) fn read(r: &mut snapshot::Reader<'_>, limit: usize) -> Result<Self, Error> {
        let bad = Error::InvalidSnapshot;
        let mut shop = Self::new(r.combat()?);
        shop.orders.paid = u32::from_le_bytes(r.take()?);
        shop.orders.launched = u32::from_le_bytes(r.take()?);
        let n = u32::from_le_bytes(r.take()?);
        if n as usize > limit
            || shop
                .orders
                .launched
                .checked_add(n)
                .is_none_or(|k| k > shop.orders.paid)
        {
            return Err(bad);
        }
        for _ in 0..n {
            let id = r.id()?;
            if shop.pending.last().is_some_and(|&prev| prev >= id) {
                return Err(bad);
            }
            shop.pending.insert(id);
        }
        let count = u32::from_le_bytes(r.take()?);
        if count > shop.orders.launched || count as usize > limit - n as usize {
            return Err(bad);
        }
        for _ in 0..count {
            let id = r.id()?;
            if shop
                .live
                .last_key_value()
                .is_some_and(|(&prev, _)| prev >= id)
            {
                return Err(bad);
            }
            shop.live.insert(
                id,
                Delivery {
                    launched: u64::from_le_bytes(r.take()?),
                    payload: u16::from_le_bytes(r.take()?),
                },
            );
        }
        Ok(shop)
    }
    pub(super) fn validate(&self, w: &World, initial: u32) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        if !self.profile.valid(false)
            || self.profile.weapon.is_some()
            || !matches!(self.profile.travel, Travel::Vehicle { .. })
            || w.tick < w.courier_unlock() && self.orders.paid != 0
            || self.orders.launched > w.last_id.saturating_sub(initial)
        {
            return Err(bad);
        }
        for &id in &self.pending {
            let base = w.unit(id).ok_or(bad)?;
            if base.player != HUMAN
                || !matches!(base.role, Role::Producer(Building::Base, ..))
                || !matches!(base.production(), Some((1, remaining)) if remaining <= COURIER_TICKS)
            {
                return Err(bad);
            }
        }
        // IDs increase with launch time. Two bases can finish on the same tick.
        let mut earliest = w.courier_unlock() + u64::from(COURIER_TICKS);
        for (&id, d) in &self.live {
            let u = w.unit(id).ok_or(bad)?;
            if id.get() <= initial
                || d.launched < earliest
                || d.launched > w.tick
                || d.payload > ROOM
                || d.launched == w.tick && d.payload != ROOM
                || u.player != HUMAN
                || u.combat != self.profile
                || u.air.weapon != AirWeapon::None
                || !u.flight.is_some_and(|f| f.rotor)
            {
                return Err(bad);
            }
            earliest = d.launched;
        }
        Ok(())
    }
}

impl World {
    fn courier_unlock(&self) -> u64 {
        match self.scenario {
            Scenario::Ed7 => 878,
            Scenario::Ed10 => 1324,
            _ => u64::MAX,
        }
    }
    pub(in crate::world) fn courier_work_ticks(&self) -> u64 {
        self.tick.saturating_sub(self.courier_unlock())
    }
    // Only the owner uses this to plan orders. A blocked launch or an
    // outage can leave a paid helicopter in production for many turns.
    pub(crate) fn replacement_courier(&self) -> Option<UnitId> {
        let s = self.supply.as_ref()?;
        if s.spent.is_empty()
            || !s.shop.live.is_empty()
            || !s.shop.pending.is_empty()
            || s.aircraft.iter().any(|id| self.unit(*id).is_some())
        {
            return None;
        }
        self.units()
            .find(|u| {
                u.player == HUMAN
                    && matches!(u.role, Role::Producer(Building::Base, ..))
                    && u.production() == Some((0, 0))
                    && self.powered(u.id)
            })
            .map(Unit::id)
    }

    pub fn courier_cost(&self) -> Option<u32> {
        self.supply.as_ref().map(|_| COURIER_PRICE)
    }
    pub fn courier_ticks(&self) -> Option<u16> {
        self.supply.as_ref().map(|_| COURIER_TICKS)
    }
    pub fn courier_terms(&self, id: UnitId) -> Option<(u32, u16)> {
        if let Some(d) = self.placed_courier_design(id) {
            return Some((d.product.price, d.product.ticks));
        }
        let site = self.unit(id)?;
        (self.supply.is_some()
            && site.player == HUMAN
            && matches!(site.role, Role::Producer(Building::Base, ..)))
        .then_some((COURIER_PRICE, COURIER_TICKS))
    }

    pub fn courier_queued(&self, id: UnitId) -> bool {
        if let Some(orders) = self
            .placed_products
            .as_ref()
            .and_then(|t| t.orders.get(&id))
        {
            return orders.courier_paid > orders.courier_launched && self.unit(id).is_some();
        }
        self.supply
            .as_ref()
            .is_some_and(|s| s.shop.pending.contains(&id))
    }
    pub(in crate::world) fn courier_profile(&self) -> Option<Combat> {
        Some(self.supply.as_ref()?.shop.profile)
    }
    pub(in crate::world) fn courier_ledger(&self) -> Ledger {
        self.supply
            .as_ref()
            .map_or_else(Ledger::default, |s| s.shop.orders)
    }
    pub(in crate::world) fn paid_courier(&self, id: UnitId) -> bool {
        self.supply
            .as_ref()
            .is_some_and(|s| s.shop.live.contains_key(&id))
    }
    pub(in crate::world) fn courier_age(&self, id: UnitId) -> Option<u64> {
        self.tick
            .checked_sub(self.supply.as_ref()?.shop.live.get(&id)?.launched)
    }
    pub(in crate::world) fn record_courier_order(&mut self, id: UnitId) {
        let shop = &mut self.supply.as_mut().expect("ED supply base").shop;
        shop.pending.insert(id);
        shop.orders.paid += 1;
    }
    pub(in crate::world) fn record_courier_launch(&mut self, base: UnitId, id: UnitId) {
        let shop = &mut self.supply.as_mut().expect("ED supply base").shop;
        shop.pending.remove(&base);
        shop.orders.launched += 1;
        shop.live.insert(
            id,
            Delivery {
                launched: self.tick,
                payload: ROOM,
            },
        );
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn commissioned_couriers_deliver_by_id_and_cannot_fly_before_launch() {
        let game = ed7::tests::start();
        let mut w = game.world().clone();
        while w.tick < 880 {
            w.advance_clock().unwrap();
        }
        let bases: Vec<_> = w
            .units()
            .filter(|u| matches!(u.role, Role::Producer(Building::Base, ..)))
            .map(Unit::id)
            .collect();
        let restore = |w: &World| World::restore(w.land().clone(), &w.snapshot());
        // Submit orders in reverse ID order. Producer IDs settle simultaneous
        // completions, then aircraft IDs settle simultaneous deliveries.
        for &unit in [bases[3], bases[0]].iter() {
            w.issue(HUMAN, Command::ProduceCourier { unit }).unwrap();
        }
        let mut wrong_base = w.clone();
        let pending = &mut wrong_base.supply.as_mut().unwrap().shop.pending;
        pending.remove(&bases[3]);
        pending.insert(bases[1]);
        assert!(restore(&wrong_base).is_err());
        let mut w = restore(&w).unwrap();
        for _ in 0..COURIER_TICKS {
            w.advance_clock().unwrap();
            w.tick_factories();
        }
        let mut w = restore(&w).unwrap();
        let [first, second] = [ed7::INITIAL + 1, ed7::INITIAL + 2].map(|n| UnitId::new(n).unwrap());
        assert_eq!(w.supply_payload(first), Some(ROOM));
        assert_eq!(w.supply_payload(second), Some(ROOM));
        let mut premature = w.clone();
        premature.units.get_mut(&first).unwrap().flight = Some(Flight::decode([1, 1, 1]).unwrap());
        assert!(restore(&premature).is_err());
        let mut short = w.clone();
        short
            .supply
            .as_mut()
            .unwrap()
            .shop
            .live
            .get_mut(&first)
            .unwrap()
            .payload -= 2;
        assert!(restore(&short).is_err());
        let mut early = w.clone();
        early
            .supply
            .as_mut()
            .unwrap()
            .shop
            .live
            .get_mut(&second)
            .unwrap()
            .launched -= 1;
        assert!(restore(&early).is_err());

        let tank = UnitId::new(87).unwrap();
        w.supply.as_mut().unwrap().debit(&w.units[&tank], false);
        for (id, x) in [(first, 1), (second, 2)] {
            w.units.get_mut(&id).unwrap().pos = Pos { x, y: 9 };
        }
        w.refresh_vision();
        w.advance_clock().unwrap();
        w.deliver_ammo();
        let resumed = restore(&w).unwrap();
        assert!(resumed.matches_air_roster(game.world()));
        assert_eq!(resumed.supply_stock(tank), Some([0, 0]));
        assert_eq!(resumed.supply_payload(first), Some(498));
        assert_eq!(resumed.supply_payload(second), Some(500));
    }
}
