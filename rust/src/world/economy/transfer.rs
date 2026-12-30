//! Carrier mount motion, measured from reservation. The carrier can
//! receive another order after handoff but cannot move until retracted.
use super::*;

#[derive(Clone, Copy, Debug)]
pub(in crate::world) struct Transfer {
    pub(in crate::world) site: UnitId,
    pub(in crate::world) elapsed: u8,
}

impl Transfer {
    fn handoff(self, w: &World) -> u8 {
        if w.units[&self.site].building() == Some(Building::Mine) {
            World::ED_PICKUP_TICK
        } else {
            World::ED_DELIVERY_TICK
        }
    }
}

impl World {
    // EDSCA1 reaches out for 24 frames to take, 23 to give. The
    // next tick changes state and the following tick moves the load.
    pub const ED_PICKUP_TICK: u8 = 26;
    pub const ED_DELIVERY_TICK: u8 = 25;
    pub const ED_TRANSFER_TICKS: u8 = 50;

    /// The site and elapsed ticks, including the return stroke.
    pub fn ed_transfer_at(&self, carrier: UnitId) -> Option<(UnitId, u8)> {
        self.ed_transfers.get(&carrier).map(|t| (t.site, t.elapsed))
    }

    pub(in crate::world) fn redirect_transfer(&mut self, carrier: UnitId) {
        if let Some(t) = self.ed_transfers.get(&carrier)
            && t.elapsed < t.handoff(self)
        {
            self.ed_transfers.remove(&carrier);
        }
    }

    pub(in crate::world) fn reserve_transfer(&mut self, carrier: UnitId, site: UnitId) {
        if self.ed_transfers.values().any(|t| t.site == site)
            || self.ed_unloading_at(site).is_some()
        {
            return;
        }
        self.ed_transfers
            .insert(carrier, Transfer { site, elapsed: 0 });
    }

    // Run after movement, combat and site work. A carrier finishing on
    // this tick cannot also start a new transfer on the same tick.
    pub(in crate::world) fn advance_transfers(&mut self) -> BTreeSet<UnitId> {
        let mut busy = BTreeSet::new();
        for (id, mut t) in std::mem::take(&mut self.ed_transfers) {
            busy.insert(id);
            t.elapsed += 1;
            if t.elapsed == t.handoff(self) {
                let Role::Vehicle { cargo, .. } =
                    &mut self.units.get_mut(&id).expect("live carrier").role
                else {
                    unreachable!("only carriers reserve docks");
                };
                if *cargo == 0 {
                    *cargo = self
                        .ed_mines
                        .remove(&t.site)
                        .expect("reserved mine load")
                        .ore;
                } else {
                    let accepted = self.ed_sales.entry(t.site).or_default().unload();
                    assert!(accepted, "reserved dock is empty");
                    *cargo = 0;
                }
            }
            if t.elapsed < Self::ED_TRANSFER_TICKS {
                self.ed_transfers.insert(id, t);
            }
        }
        busy
    }

    fn carrier_ids(&self) -> impl Iterator<Item = UnitId> {
        self.units()
            .filter(|u| u.player == Player(1) && u.is_carrier())
            .map(|u| u.id)
    }

    pub(super) fn write_transfers(&self, bytes: &mut Vec<u8>) {
        for id in self.carrier_ids() {
            if let Some(t) = self.ed_transfers.get(&id) {
                bytes.push(t.elapsed + 1);
                bytes.extend(t.site.get().to_le_bytes());
            } else {
                bytes.push(0);
            }
        }
    }

    pub(super) fn read_transfers(&mut self, input: &mut snapshot::Reader<'_>) -> Result<(), Error> {
        let mut sites = BTreeSet::new();
        for id in self.carrier_ids().collect::<Vec<_>>() {
            if let Some(elapsed) = input.take::<1>()?[0].checked_sub(1) {
                let site = input.id()?;
                if elapsed >= Self::ED_TRANSFER_TICKS || !sites.insert(site) {
                    return Err(Error::InvalidSnapshot);
                }
                self.ed_transfers.insert(id, Transfer { site, elapsed });
            }
        }
        Ok(())
    }
}

impl World {
    // All times are inclusive from the earliest possible reservation.
    // A destroyed site releases the carrier before normal retraction.
    pub(super) fn validate_transfers(&self, elapsed: u64) -> Result<u64, Error> {
        let bad = Error::InvalidSnapshot;
        let (_, lost_mines) = self.ed_site_counts(Building::Mine)?;
        let reach = u64::from(if lost_mines == 0 {
            Self::ED_TRANSFER_TICKS
        } else {
            Self::ED_PICKUP_TICK
        }) + 1;
        for (&carrier, &t) in &self.ed_transfers {
            let u = &self.units[&carrier];
            let site = self.unit(t.site).ok_or(bad)?;
            if site.player != Player(1)
                || !harvest::Dock::new(site).adjacent(u.pos)
                || u.travel_progress != 0
            {
                return Err(bad);
            }
            let before = t.elapsed < t.handoff(self);
            let age = u64::from(t.elapsed) + 1;
            if age > elapsed || before && !matches!(u.order(), Order::Harvest(_)) {
                return Err(bad);
            }
            match site.building() {
                Some(Building::Mine) => {
                    if before {
                        if u.order() != Order::Harvest(site.pos)
                            || u.cargo() != 0
                            || !self.ed_mines.get(&site.id).is_some_and(|m| m.ready())
                        {
                            return Err(bad);
                        }
                    } else if u.cargo() == 0
                        || self.ed_mines.get(&site.id).is_some_and(|m| {
                            m.progress > u16::from(t.elapsed - Self::ED_PICKUP_TICK)
                        })
                    {
                        return Err(bad);
                    }
                }
                Some(Building::Refinery) => {
                    let staging = t.elapsed.checked_sub(Self::ED_DELIVERY_TICK);
                    if reach + age > elapsed
                        || (u.cargo() != 0) != before
                        || !match (self.ed_unloading_at(t.site), staging) {
                            (None, None) => true,
                            (Some(n), Some(max)) => n <= max,
                            _ => false,
                        }
                    {
                        return Err(bad);
                    }
                }
                _ => return Err(bad),
            }
        }
        Ok(reach + u64::from(Self::ED_DELIVERY_TICK) + 1)
    }
}
