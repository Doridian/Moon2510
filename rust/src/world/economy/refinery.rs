//! Each refinery processes its own deliveries in order. Every
//! load has the same value, including the final partial load of a vein.
use super::*;
const HUMAN: Player = Player(1);
pub(super) const STEP: u32 = SALE / World::ED_SALE_TICKS as u32;

#[derive(Clone, Copy, Debug, Default)]
pub(in crate::world) struct Refinery {
    pub(super) queued: u32,
    pub(super) paid: u8,
    // One load can travel inward while earlier loads sell.
    pub(super) unloading: Option<u8>,
}

impl Refinery {
    pub(in crate::world) fn unload(&mut self) -> bool {
        if self.unloading.is_some() {
            return false;
        }
        self.unloading = Some(0);
        true
    }

    pub(super) fn loads(self) -> u32 {
        self.queued + u32::from(self.unloading.is_some())
    }

    // Building::tick_refinery sells before moving the new load. The
    // carrier can use the empty dock again on the last frame.
    fn advance(&mut self) -> u32 {
        let mut income = 0;
        if self.queued != 0 {
            if self.paid == World::ED_SALE_TICKS {
                self.queued -= 1;
                self.paid = 0;
            } else {
                self.paid += 1;
                income = STEP;
            }
        }
        if let Some(ticks) = &mut self.unloading {
            *ticks += 1;
            if *ticks == World::ED_UNLOAD_TICKS {
                self.queued += 1;
                self.unloading = None;
            }
        }
        income
    }

    pub(super) fn write(self, out: &mut Vec<u8>) {
        out.extend(self.queued.to_le_bytes());
        out.push(self.paid);
        out.push(self.unloading.map_or(0, |elapsed| elapsed + 1));
    }
    pub(super) fn read(r: &mut snapshot::Reader<'_>) -> Result<Self, Error> {
        let queued = u32::from_le_bytes(r.take()?);
        let paid = r.take::<1>()?[0];
        let unloading = r.take::<1>()?[0].checked_sub(1);
        if paid > World::ED_SALE_TICKS
            || queued == 0 && paid != 0
            || unloading.is_some_and(|n| n >= World::ED_UNLOAD_TICKS || queued == u32::MAX)
        {
            return Err(Error::InvalidSnapshot);
        }
        Ok(Self {
            queued,
            paid,
            unloading,
        })
    }
}

impl World {
    pub(crate) const ED_SALE_TICKS: u8 = 50;

    // Installed EDBRE mesh, animation 1. Keep replacement art cosmetic.
    pub const ED_UNLOAD_TICKS: u8 = 32;

    /// Elapsed powered ticks since the carrier released the load.
    pub fn ed_unloading_at(&self, id: UnitId) -> Option<u8> {
        self.ed_sales.get(&id)?.unloading
    }

    /// Loads past the dock, including the current sale, and the
    /// installments already credited. Powered tick 51 closes a sale.
    pub fn ed_refining_at(&self, id: UnitId) -> Option<(u32, u8)> {
        self.ed_sales
            .get(&id)
            .filter(|r| r.queued != 0)
            .map(|r| (r.queued, r.paid))
    }

    pub fn ed_refining(&self) -> Option<(u32, u8)> {
        let (&id, _) = self.ed_sales.first_key_value()?;
        if self.ed_sales.len() != 1 {
            return None;
        }
        self.ed_refining_at(id)
    }

    pub(super) fn sell_ed_ore(&mut self, powered: &BTreeSet<UnitId>) {
        self.ed_sales.retain(|id, r| {
            if powered.contains(id) {
                let amount = r.advance();
                self.income[1] += amount;
                self.credits[1] += amount;
            }
            r.loads() != 0
        });
    }

    // Return all unloaded loads for the ore conservation check, including
    // unsettled balances from parallel sales and destroyed sites.
    pub(crate) fn ed_delivered(&self, grant: u64) -> Result<u32, Error> {
        self.validate_ed_mine(grant)?;
        let bad = Error::InvalidSnapshot;
        let r = self.ed_losses;
        let (built, lost) = self.ed_site_counts(Building::Refinery)?;
        if r.queued != 0 && lost == 0
            || !r.retained.is_multiple_of(STEP)
            || u64::from(r.retained) > u64::from(r.queued.min(lost)) * u64::from(SALE)
        {
            return Err(bad);
        }
        let active: u32 = self.ed_sales.values().map(|s| u32::from(s.paid)).sum();
        let completed = self.income[1]
            .checked_sub(r.retained)
            .and_then(|n| n.checked_sub(active * STEP))
            .ok_or(bad)?;
        let closed = completed / SALE;
        let work = u64::from(closed) * (u64::from(Self::ED_SALE_TICKS) + 1)
            + u64::from(active)
            + u64::from(r.retained / STEP);
        let delivered = self
            .ed_sales
            .values()
            .try_fold(closed.checked_add(r.queued).ok_or(bad)?, |sum, q| {
                sum.checked_add(q.loads()).ok_or(bad)
            })?;
        let supplied = self.ed_initial_carriers();
        let elapsed = if supplied != 0 {
            self.tick.saturating_sub(u64::from(Self::ED_MINE_TICKS) - 1)
        } else {
            self.delivery_ticks(grant)?
        };
        let carriers = supplied
            + u64::from(self.accounts[1].production[1].launched)
            + u64::from(self.imported_carriers());
        let cargo = self
            .units()
            .filter(|u| u.player == HUMAN && u.cargo() != 0)
            .count() as u64;
        let parallel = if supplied != 0 { built } else { 1 };
        let first_delivery = self.validate_transfers(elapsed)?;
        let handling = elapsed.saturating_sub(first_delivery);
        let unload = u64::from(Self::ED_UNLOAD_TICKS);
        let selling = handling.saturating_sub(unload);
        // Work in different queues cannot be combined to finish one
        // load. Each active installment also uses a tick at its own site.
        let cycle = u64::from(Self::ED_SALE_TICKS) + 1;
        let active_sites = self.ed_sales.len() as u64;
        let idle_sites = u64::from(parallel).checked_sub(active_sites).ok_or(bad)?;
        let mut closures = idle_sites.saturating_mul(selling / cycle);
        let mut required = 0;
        for site in self.ed_sales.values() {
            let paid = u64::from(site.paid);
            let pending = u64::from(site.unloading.unwrap_or_default());
            let queued = u64::from(site.queued);
            let free = handling.checked_sub(queued * unload + pending).ok_or(bad)?;
            let possible = (free / unload).min(selling.saturating_sub(paid) / cycle);
            closures = closures.saturating_add(possible);
            if queued != 0 {
                // After the first load, the dock only gets ahead of the
                // cashier by 51 - 32 ticks per completed sale. A backlog
                // therefore implies a minimum number of past sales.
                let extra = (queued - 1) * unload + pending;
                let needed = extra.saturating_sub(paid).div_ceil(cycle - unload);
                if needed > possible || paid > selling {
                    return Err(bad);
                }
                required += needed;
            }
        }
        // Combat and evacuation remove a site before it can pay that tick.
        let interrupted = u64::from(r.queued.min(lost));
        if !completed.is_multiple_of(SALE)
            || !(required..=closures).contains(&u64::from(closed))
            || u64::from(r.retained / STEP) > interrupted.saturating_mul(selling.saturating_sub(1))
            || work > selling.saturating_mul(u64::from(parallel))
            || delivered > 0 && elapsed < first_delivery
            || cargo > 0 && elapsed <= u64::from(Self::ED_PICKUP_TICK)
            || first_delivery * u64::from(delivered) + (u64::from(Self::ED_PICKUP_TICK) + 1) * cargo
                > elapsed.saturating_mul(carriers)
        {
            return Err(bad);
        }
        Ok(delivered)
    }

    fn delivery_ticks(&self, grant: u64) -> Result<u64, Error> {
        let bad = Error::InvalidSnapshot;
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
        Ok(self
            .tick
            .saturating_sub(grant)
            .saturating_sub(setup.max(first_pickup - 1)))
    }
}
