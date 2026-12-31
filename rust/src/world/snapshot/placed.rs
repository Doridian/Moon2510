//! Immutable products on public placement maps. The opening ID separates
//! deployed units from later purchases, including vehicles lost in combat.
use super::{Error, QUEUE_LIMIT, Reader, World, write_product};
use crate::world::{PlacedProduct, PlacedProducts};
use std::collections::BTreeMap;

impl PlacedProducts {
    pub(super) fn write(&self, bytes: &mut Vec<u8>) {
        bytes.extend(self.opening.to_le_bytes());
        bytes.push(self.by_slot.len() as u8);
        for (&slot, entry) in &self.by_slot {
            bytes.extend([slot, entry.side, u8::from(entry.dual)]);
            for id in entry.ids {
                bytes.extend(id.to_le_bytes());
            }
            bytes.extend(entry.repair.to_le_bytes());
            write_product(bytes, entry.product);
        }
    }

    pub(super) fn read(input: &mut Reader<'_>, world: &World) -> Result<Self, Error> {
        let opening = u32::from_le_bytes(input.take()?);
        let [count] = input.take()?;
        if opening == 0
            || opening > world.last_id
            || count == 0
            || u32::from(count) > world.participants.count_ones()
        {
            return Err(Error::InvalidSnapshot);
        }
        let mut by_slot = BTreeMap::new();
        for _ in 0..count {
            let [slot, side] = input.take()?;
            if slot >= 16
                || world.participants & (1 << slot) == 0
                || by_slot
                    .last_key_value()
                    .is_some_and(|(&prev, _)| prev >= slot)
            {
                return Err(Error::InvalidSnapshot);
            }
            let entry = PlacedProduct {
                side,
                dual: input.flag()?,
                ids: [
                    u32::from_le_bytes(input.take()?),
                    u32::from_le_bytes(input.take()?),
                ],
                repair: u16::from_le_bytes(input.take()?),
                product: input.product()?,
            };
            by_slot.insert(slot, entry);
        }
        Ok(Self { opening, by_slot })
    }

    // Only launches create IDs after deployment. Orders paid for but
    // neither launched nor queued can only belong to destroyed factories.
    pub(super) fn validate_orders(&self, world: &World, paid: [u32; 16]) -> Result<(), Error> {
        let mut lost = self.opening;
        let mut missing_players = world.participants;
        let mut survivors = [0u64; 16];
        let mut factories = [false; 16];
        let mut capacity = [0u64; 16];
        for unit in world.units() {
            let slot = usize::from(unit.player.0);
            if unit.id.get() > self.opening {
                survivors[slot] += 1;
                continue;
            }
            lost -= 1;
            missing_players &= !(1 << slot);
            if let Some((queued, remaining)) = unit.production() {
                let ticks = world.vehicle_ticks(unit.id);
                // validate_construction checked each head against the clock.
                // Even a blocked exit has consumed its full build time.
                let progress = if queued == 0 { 0 } else { ticks - remaining };
                let completed = (world.tick - u64::from(progress)) / u64::from(ticks);
                capacity[slot] = capacity[slot].saturating_add(completed);
                factories[slot] = true;
            }
        }
        let launches = u64::from(world.last_id - self.opening);
        let total: u64 = paid.into_iter().map(u64::from).sum();
        let forfeited = total.checked_sub(launches).ok_or(Error::InvalidSnapshot)?;
        let limit = u64::from(QUEUE_LIMIT);
        let mut missing = 0u64;
        let mut possible_launches = 0u64;
        let mut possible_forfeits = 0u64;
        let mut fastest = 0u64;
        for (&slot, entry) in &self.by_slot {
            let i = usize::from(slot);
            missing_players &= !(1 << i);
            let orders = u64::from(paid[i]);
            // Destruction precedes launches on each tick. A lost factory
            // could also have taken a full queue with it.
            let prior = world.tick.saturating_sub(1) / u64::from(entry.product.ticks);
            let extra = orders.saturating_sub(capacity[i]);
            let live_extra = survivors[i].saturating_sub(capacity[i]);
            if survivors[i] > orders || live_extra > 0 && prior == 0 {
                return Err(Error::InvalidSnapshot);
            }
            // A factory required to explain one owner's purchases cannot
            // cover another owner's missing queue.
            let required = u64::from(!factories[i])
                .max(extra.div_ceil(prior.saturating_add(limit)))
                .max(live_extra.div_ceil(prior.max(1)));
            missing += required;
            possible_forfeits += (orders - survivors[i]).min(required * limit);
            possible_launches +=
                orders.min(capacity[i].saturating_add(required.saturating_mul(prior)));
            fastest = fastest.max(prior);
        }
        // The identities of any other opening casualties are unknown.
        // Allow each the fastest build time and a full outstanding queue.
        // An eliminated player without a production profile accounts
        // for at least one loss that could never have been a factory.
        let spare = u64::from(lost)
            .checked_sub(missing + u64::from(missing_players.count_ones()))
            .ok_or(Error::InvalidSnapshot)?;
        if forfeited > possible_forfeits + spare * limit
            || launches > possible_launches.saturating_add(spare.saturating_mul(fastest))
        {
            return Err(Error::InvalidSnapshot);
        }
        Ok(())
    }
}
