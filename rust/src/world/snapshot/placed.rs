//! Immutable products on public placement maps. The opening ID separates
//! deployed units from later purchases, including vehicles lost in combat.
use super::{Error, QUEUE_LIMIT, Reader, World, write_product};
use crate::world::{CourierDesign, PlacedProduct, PlacedProducts, Player, placed::FactoryOrders};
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
            bytes.push(entry.capacity.unwrap_or_default());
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
                capacity: match input.take()? {
                    [0] => None,
                    [n] => Some(n),
                },
                product: input.product()?,
            };
            by_slot.insert(slot, entry);
        }
        let size = u32::from_le_bytes(input.take()?);
        if size < u32::from(count) || size > opening || size as usize > world.land.points().len() {
            return Err(Error::InvalidSnapshot);
        }
        let mut orders = BTreeMap::new();
        for _ in 0..size {
            let id = input.id()?;
            let [owner] = input.take()?;
            if id.get() > opening
                || !by_slot.contains_key(&owner)
                || orders.last_key_value().is_some_and(|(&prev, _)| prev >= id)
            {
                return Err(Error::InvalidSnapshot);
            }
            orders.insert(
                id,
                FactoryOrders {
                    owner: Player(owner),
                    paid: u32::from_le_bytes(input.take()?),
                    launched: u32::from_le_bytes(input.take()?),
                    courier: None,
                    courier_paid: 0,
                    courier_launched: 0,
                },
            );
        }
        for record in orders.values_mut() {
            let updated = match input.take()? {
                [0] => continue,
                [1] => false,
                [2] => true,
                _ => return Err(Error::InvalidSnapshot),
            };
            record.courier = Some(CourierDesign::stock(by_slot[&record.owner.0].side, updated));
            record.courier_paid = u32::from_le_bytes(input.take()?);
            record.courier_launched = u32::from_le_bytes(input.take()?);
        }
        let count = u32::from_le_bytes(input.take()?) as usize;
        if count > world.units.len() {
            return Err(Error::InvalidSnapshot);
        }
        let mut couriers = BTreeMap::new();
        let mut previous = None;
        for _ in 0..count {
            let id = input.id()?;
            let source = input.id()?;
            let tick = u64::from_le_bytes(input.take()?);
            if id.get() <= opening
                || world.unit(id).is_none()
                || couriers
                    .last_key_value()
                    .is_some_and(|(&prev, _)| id <= prev)
                || previous.is_some_and(|last| (tick, source) <= last)
            {
                return Err(Error::InvalidSnapshot);
            }
            previous = Some((tick, source));
            couriers.insert(id, (source, tick));
        }
        Ok(Self {
            deliveries: crate::world::delivery::Deliveries::read(input, world)?,
            couriers,
            opening,
            by_slot,
            orders,
        })
    }

    pub(super) fn write_orders(&self, bytes: &mut Vec<u8>) {
        bytes.extend((self.orders.len() as u32).to_le_bytes());
        for (&id, orders) in &self.orders {
            bytes.extend(id.get().to_le_bytes());
            bytes.push(orders.owner.0);
            bytes.extend(orders.paid.to_le_bytes());
            bytes.extend(orders.launched.to_le_bytes());
        }
    }

    pub(super) fn write_couriers(&self, bytes: &mut Vec<u8>) {
        for record in self.orders.values() {
            if let Some(design) = record.courier {
                bytes.push(if design.product.price == 800 { 2 } else { 1 });
                bytes.extend(record.courier_paid.to_le_bytes());
                bytes.extend(record.courier_launched.to_le_bytes());
            } else {
                bytes.push(0);
            }
        }
        bytes.extend((self.couriers.len() as u32).to_le_bytes());
        for (&id, &(source, tick)) in &self.couriers {
            bytes.extend(id.get().to_le_bytes());
            bytes.extend(source.get().to_le_bytes());
            bytes.extend(tick.to_le_bytes());
        }
        self.deliveries.write(bytes);
    }

    // Verify each production clock independently. Neither idle factories
    // nor unrelated casualties can account for purchases at another site.
    pub(super) fn validate_orders(&self, world: &World, mut spent: [u32; 16]) -> Result<(), Error> {
        self.deliveries.validate(world, self)?;
        let mut live = BTreeMap::new();
        for &(source, birth) in self.couriers.values() {
            let (n, previous) = live.entry(source).or_insert((0u32, 0u64));
            let design = self
                .orders
                .get(&source)
                .and_then(|r| r.courier)
                .ok_or(Error::InvalidSnapshot)?;
            if birth.saturating_sub(*previous) < u64::from(design.product.ticks) {
                return Err(Error::InvalidSnapshot);
            }
            *previous = birth;
            *n += 1;
        }
        let mut launched = [0u32; 16];
        let mut issued = world.last_id - self.opening;
        for (&id, record) in &self.orders {
            let slot = usize::from(record.owner.0);
            let product = self.by_slot[&record.owner.0].product;
            let outstanding = record
                .paid
                .checked_sub(record.launched)
                .ok_or(Error::InvalidSnapshot)?;
            if outstanding > u32::from(QUEUE_LIMIT) {
                return Err(Error::InvalidSnapshot);
            }
            let mut work = u64::from(product.ticks) * u64::from(record.launched);
            let mut ticks = product.ticks;
            let mut pending = outstanding;
            let mut last_birth = 0;
            if let Some(design) = record.courier {
                let (alive, birth) = live.get(&id).copied().unwrap_or_default();
                last_birth = birth;
                let waiting = record
                    .courier_paid
                    .checked_sub(record.courier_launched)
                    .ok_or(Error::InvalidSnapshot)?;
                if waiting > 1
                    || waiting != 0 && outstanding != 0
                    || design.side != 3 && record.paid != 0
                    || alive > record.courier_launched
                    || (waiting != 0 || design.side != 3) && world.repeat_production(id)
                {
                    return Err(Error::InvalidSnapshot);
                }
                let cost = design
                    .product
                    .price
                    .checked_mul(record.courier_paid)
                    .ok_or(Error::InvalidSnapshot)?;
                spent[slot] = spent[slot]
                    .checked_sub(cost)
                    .ok_or(Error::InvalidSnapshot)?;
                issued = issued
                    .checked_sub(record.courier_launched)
                    .ok_or(Error::InvalidSnapshot)?;
                work += u64::from(design.product.ticks) * u64::from(record.courier_launched);
                if waiting != 0 {
                    ticks = design.product.ticks;
                    pending = waiting;
                }
            }
            if let Some(site) = world.unit(id) {
                let (queued, remaining) = site.production().ok_or(Error::InvalidSnapshot)?;
                if pending != u32::from(queued) || remaining > ticks {
                    return Err(Error::InvalidSnapshot);
                }
                if queued != 0 {
                    let elapsed = u64::from(ticks - remaining);
                    if elapsed > world.tick.saturating_sub(last_birth) {
                        return Err(Error::InvalidSnapshot);
                    }
                    work += elapsed;
                }
            } else {
                // Combat removes a lost producer before the launch phase.
                work += 1;
            }
            if work > world.tick {
                return Err(Error::InvalidSnapshot);
            }
            let charge = product
                .price
                .checked_mul(record.paid)
                .ok_or(Error::InvalidSnapshot)?;
            spent[slot] = spent[slot]
                .checked_sub(charge)
                .ok_or(Error::InvalidSnapshot)?;
            issued = issued
                .checked_sub(record.launched)
                .ok_or(Error::InvalidSnapshot)?;
            launched[slot] += record.launched;
        }
        if issued != 0 || spent != [0; 16] {
            return Err(Error::InvalidSnapshot);
        }
        for unit in world.units().filter(|unit| unit.id.get() > self.opening) {
            if self.couriers.contains_key(&unit.id) {
                continue;
            }
            let count = &mut launched[usize::from(unit.player.0)];
            *count = count.checked_sub(1).ok_or(Error::InvalidSnapshot)?;
        }
        Ok(())
    }
}
