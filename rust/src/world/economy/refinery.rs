//! Each refinery processes its own deliveries in order. Every
//! load has the same value, including the final partial load of a vein.
use super::*;
const HUMAN: Player = Player(1);
pub(super) const STEP: u32 = SALE / World::ED_SALE_TICKS as u32;

#[derive(Clone, Copy, Debug, Default)]
pub(in crate::world) struct Refinery {
    pub(super) queued: u32,
    pub(super) paid: u8,
}

impl Refinery {
    pub(in crate::world) fn unload(&mut self) {
        self.queued += 1;
    }
    pub(super) fn write(self, out: &mut Vec<u8>) {
        out.extend(self.queued.to_le_bytes());
        out.push(self.paid);
    }
    pub(super) fn read(r: &mut snapshot::Reader<'_>) -> Result<Self, Error> {
        let queued = u32::from_le_bytes(r.take()?);
        let paid = r.take::<1>()?[0];
        if paid > World::ED_SALE_TICKS || queued == 0 && paid != 0 {
            return Err(Error::InvalidSnapshot);
        }
        Ok(Self { queued, paid })
    }
}

impl World {
    pub(crate) const ED_SALE_TICKS: u8 = 50;

    /// Loads at this refinery, including the current sale, and the
    /// installments already credited. Powered tick 51 closes a sale.
    pub fn ed_refining_at(&self, id: UnitId) -> Option<(u32, u8)> {
        self.ed_sales.get(&id).map(|r| (r.queued, r.paid))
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
                if r.paid == Self::ED_SALE_TICKS {
                    r.queued -= 1;
                    r.paid = 0;
                } else {
                    r.paid += 1;
                    self.income[1] += STEP;
                    self.credits[1] += STEP;
                }
            }
            r.queued != 0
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
                sum.checked_add(q.queued).ok_or(bad)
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
        let selling = elapsed.saturating_sub(2);
        // Work in different queues cannot be combined to finish one
        // load. Each active installment also uses a tick at its own site.
        let cycle = u64::from(Self::ED_SALE_TICKS) + 1;
        let active_sites = self.ed_sales.len() as u64;
        let idle_sites = u64::from(parallel).checked_sub(active_sites).ok_or(bad)?;
        let closures = self
            .ed_sales
            .values()
            .fold(idle_sites.saturating_mul(selling / cycle), |sum, s| {
                sum.saturating_add(selling.saturating_sub(u64::from(s.paid)) / cycle)
            });
        // Combat and evacuation remove a site before it can pay that tick.
        let interrupted = u64::from(r.queued.min(lost));
        if !completed.is_multiple_of(SALE)
            || u64::from(closed) > closures
            || u64::from(r.retained / STEP) > interrupted.saturating_mul(selling.saturating_sub(1))
            || work > selling.saturating_mul(u64::from(parallel))
            || self.ed_sales.values().any(|s| u64::from(s.paid) > selling)
            || delivered > 0 && elapsed < 2
            || 2 * u64::from(delivered) + cargo > elapsed.saturating_mul(carriers)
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
