//! Each supported mission has a single refinery at a time. Deliveries are FIFO and every
//! load has the same value, including the final partial load of a vein.
use super::*;
const HUMAN: Player = Player(1);
const STEP: u32 = SALE / World::ED_SALE_TICKS as u32;

#[derive(Clone, Copy, Debug, Default)]
pub(in crate::world) struct Refinery {
    queued: u32,
    paid: u8,
    // Retain the count of loads abandoned by destroyed refineries and
    // the installments already credited for their interrupted sales.
    abandoned: u32,
    retained: u32,
}

impl Refinery {
    pub(in crate::world) fn unload(&mut self) {
        self.queued += 1;
    }
    pub(in crate::world) fn lose(&mut self) {
        self.abandoned += self.queued;
        self.retained += u32::from(self.paid) * STEP;
        self.queued = 0;
        self.paid = 0;
    }
    pub(in crate::world) fn write(self, out: &mut Vec<u8>) {
        out.extend(self.queued.to_le_bytes());
        out.push(self.paid);
        out.extend(self.abandoned.to_le_bytes());
        out.extend(self.retained.to_le_bytes());
    }
    pub(in crate::world) fn read(r: &mut snapshot::Reader<'_>) -> Result<Self, Error> {
        Ok(Self {
            queued: u32::from_le_bytes(r.take()?),
            paid: r.take::<1>()?[0],
            abandoned: u32::from_le_bytes(r.take()?),
            retained: u32::from_le_bytes(r.take()?),
        })
    }
}

impl World {
    pub(crate) const ED_SALE_TICKS: u8 = 50;

    /// Loads still at the refinery (including the active sale), and
    /// installments received on the active load. Tick 51 closes the sale.
    pub fn ed_refining(&self) -> Option<(u32, u8)> {
        let r = self.ed_sales;
        (r.queued != 0).then_some((r.queued, r.paid))
    }

    fn ed_refinery(&self) -> Option<UnitId> {
        self.units()
            .find(|u| u.player == HUMAN && u.building() == Some(Building::Refinery))
            .map(Unit::id)
    }

    pub(in crate::world) fn sell_ed_ore(&mut self) {
        if self.ed_sales.queued == 0 || !self.ed_refinery().is_some_and(|id| self.powered(id)) {
            return;
        }
        let r = &mut self.ed_sales;
        if r.paid == Self::ED_SALE_TICKS {
            r.queued -= 1;
            r.paid = 0;
        } else {
            r.paid += 1;
            self.income[1] += STEP;
            self.credits[1] += STEP;
        }
    }

    // Return all unloaded loads for the ore conservation check. They
    // no longer occupy a carrier, even before the first installment.
    pub(crate) fn ed_delivered(&self, grant: u64) -> Result<u32, Error> {
        self.validate_ed_mine(grant)?;
        let bad = Error::InvalidSnapshot;
        let r = self.ed_sales;
        let live = self.ed_refinery().is_some();
        let lost = self
            .completed_buildings(HUMAN, Building::Refinery)
            .ok_or(bad)?
            .checked_sub(u32::from(live))
            .ok_or(bad)?;
        if r.paid > Self::ED_SALE_TICKS
            || r.queued == 0 && r.paid != 0
            || r.queued != 0 && !live
            || r.abandoned != 0 && lost == 0
            || !r.retained.is_multiple_of(STEP)
            || u64::from(r.retained) > u64::from(r.abandoned.min(lost)) * u64::from(SALE)
        {
            return Err(bad);
        }
        let paid = u32::from(r.paid) * STEP;
        let completed = self.income[1]
            .checked_sub(r.retained)
            .and_then(|sum| sum.checked_sub(paid))
            .ok_or(bad)?;
        let closed = completed / SALE;
        let work = u64::from(closed) * (u64::from(Self::ED_SALE_TICKS) + 1)
            + u64::from(r.paid)
            + u64::from(r.retained / STEP);
        let delivered = closed
            .checked_add(r.abandoned)
            .and_then(|n| n.checked_add(r.queued))
            .ok_or(bad)?;
        // Count only the sites the single builder has to construct.
        // ED4 supplies power and bases. A carrier arriving from home
        // can replace local production after its landing pad is ready.
        let recipe = self.recipe_for(HUMAN).ok_or(bad)?;
        let ticks = |kind| u64::from(recipe.plan(kind).ticks);
        let launched = u64::from(self.accounts[1].production[1].launched);
        let imported = u64::from(self.imported_carriers());
        let mine = self.mine_setup(recipe);
        let local = if self.ed4() { 0 } else { ticks(Building::Base) };
        let production = (mine + local + ticks(Building::Refinery))
            .max(mine - ticks(Building::Mine) + local + u64::from(recipe.carrier.ticks));
        let setup = if imported == 0 {
            production
        } else {
            let pad = if self.ed4() {
                0
            } else {
                u64::from(self.landing.ok_or(bad)?.ticks)
            };
            let arrival = (mine + ticks(Building::Refinery) + pad).max(pad + TRAVEL);
            if launched > 0 {
                arrival.min(production)
            } else {
                arrival
            }
        };
        let first_pickup = mine + u64::from(Self::ED_MINE_TICKS);
        let elapsed = self
            .tick
            .saturating_sub(grant)
            .saturating_sub(setup.max(first_pickup - 1));
        let carriers = launched + imported;
        let cargo = self
            .units()
            .filter(|u| u.player == HUMAN && u.cargo() != 0)
            .count() as u64;
        // Picking up and unloading require separate ticks. The first
        // installment follows unloading, even at adjacent docks.
        if !completed.is_multiple_of(SALE)
            || work > elapsed.saturating_sub(2)
            || 2 * u64::from(delivered) + cargo > elapsed.saturating_mul(carriers)
        {
            return Err(bad);
        }
        Ok(delivered)
    }
}
