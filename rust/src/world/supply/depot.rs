//! Park next to a supply center. C++ enters the building, waits twenty
//! ticks, then checks power on the next tick (src/vehicletick.cpp).
use super::*;

const INTERVAL: u8 = 21;

#[derive(Clone, Copy, Debug)]
pub(super) struct Service {
    pub(super) depot: UnitId,
    remaining: u8,
}

impl World {
    pub(in crate::world) fn is_supply_depot(&self, id: UnitId) -> bool {
        self.supply.as_ref().is_some_and(|s| s.depots.contains(&id))
    }

    /// Number of ticks before the parked vehicle checks the grid again.
    pub fn depot_wait(&self, id: UnitId) -> Option<u8> {
        Some(self.supply.as_ref()?.waiting.get(&id)?.remaining)
    }

    pub(in crate::world) fn cancel_service(&mut self, id: UnitId) {
        if let Some(s) = &mut self.supply {
            s.waiting.remove(&id);
        }
    }
}

impl Supply {
    pub(super) fn check_due(&self, depot: UnitId) -> bool {
        self.waiting
            .values()
            .any(|job| job.depot == depot && job.remaining == 1)
    }

    // At overlapping perimeters prefer the lowest surviving depot ID.
    // Keep the same queue during an outage.
    fn station(&self, units: &BTreeMap<UnitId, Unit>, id: UnitId) -> Option<UnitId> {
        let u = units.get(&id)?;
        if u.order() != Order::Idle {
            return None;
        }
        self.depots.iter().copied().find(|depot| {
            units
                .get(depot)
                .is_some_and(|d| u.pos.distance(d.closest_tile(u.pos)) == 1)
        })
    }

    pub(super) fn service(&mut self, units: &BTreeMap<UnitId, Unit>, powered: &[UnitId]) {
        let mut completed = Vec::new();
        for &id in self.spent.keys() {
            let Some(depot) = self.station(units, id) else {
                self.waiting.remove(&id);
                continue;
            };
            if let Some(job) = self.waiting.get_mut(&id)
                && job.depot == depot
            {
                job.remaining -= 1;
                if job.remaining == 0 {
                    if powered.contains(&depot) {
                        completed.push(id);
                    } else {
                        job.remaining = INTERVAL;
                    }
                }
            } else {
                self.waiting.insert(
                    id,
                    Service {
                        depot,
                        remaining: INTERVAL,
                    },
                );
            }
        }
        for id in completed {
            self.spent.remove(&id);
            self.waiting.remove(&id);
        }
    }

    pub(super) fn write_service(&self, bytes: &mut Vec<u8>) {
        bytes.extend((self.waiting.len() as u32).to_le_bytes());
        for (&id, job) in &self.waiting {
            bytes.extend(id.get().to_le_bytes());
            bytes.extend(job.depot.get().to_le_bytes());
            bytes.push(job.remaining);
        }
    }

    pub(super) fn read_service(&mut self, r: &mut snapshot::Reader<'_>) -> Result<(), Error> {
        let count = u32::from_le_bytes(r.take()?) as usize;
        if count > self.spent.len() {
            return Err(Error::InvalidSnapshot);
        }
        for _ in 0..count {
            let id = r.id()?;
            let depot = r.id()?;
            let [remaining] = r.take()?;
            if !(1..=INTERVAL).contains(&remaining)
                || !self.spent.contains_key(&id)
                || self
                    .waiting
                    .last_key_value()
                    .is_some_and(|(&prev, _)| prev >= id)
            {
                return Err(Error::InvalidSnapshot);
            }
            self.waiting.insert(id, Service { depot, remaining });
        }
        Ok(())
    }

    pub(super) fn validate_service(&self, w: &World) -> Result<(), Error> {
        // A tank first fires after the briefing. Service can start on
        // the following tick, before the next simultaneous volley.
        for (&id, job) in &self.waiting {
            if self.station(&w.units, id) != Some(job.depot)
                || w.courier_work_ticks() < 2 + u64::from(INTERVAL - job.remaining)
            {
                return Err(Error::InvalidSnapshot);
            }
        }
        Ok(())
    }
}
