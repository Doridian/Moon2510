//! Both opening products, the current choice per slot and the subset of
//! purchases and launches made with the alternate design.
use super::*;

impl Split {
    pub(super) fn write(&self, bytes: &mut Vec<u8>) {
        bytes.push(self.slots);
        write_product(bytes, self.original.vehicle);
        bytes.push(self.flipped);
        for ledger in self.alternate {
            bytes.extend(ledger.paid.to_le_bytes());
            bytes.extend(ledger.launched.to_le_bytes());
        }
        bytes.extend((self.vehicles.len() as u32).to_le_bytes());
        for (id, player) in &self.vehicles {
            bytes.extend(id.get().to_le_bytes());
            bytes.push(player.0);
        }
    }

    pub(super) fn read(input: &mut Reader<'_>, recipe: Recipe, w: &World) -> Result<Self, Error> {
        let [slots] = input.take()?;
        let original = Recipe {
            vehicle: input.product()?,
            ..recipe
        };
        let mut split = Split::new(slots, original);
        [split.flipped] = input.take()?;
        if w.participants & !0xf != 0 {
            return Err(Error::InvalidSnapshot);
        }
        for (i, ledger) in split.alternate.iter_mut().enumerate() {
            ledger.paid = u32::from_le_bytes(input.take()?);
            ledger.launched = u32::from_le_bytes(input.take()?);
            if ledger.launched > ledger.paid || ledger.paid != 0 && w.participants & (1 << i) == 0 {
                return Err(Error::InvalidSnapshot);
            }
        }
        let count = u32::from_le_bytes(input.take()?);
        if count > w.last_id || count as usize > input.0.len() / 5 {
            return Err(Error::InvalidSnapshot);
        }
        let mut last = 0;
        for _ in 0..count {
            let id = input.id()?;
            let [slot] = input.take()?;
            if id.get() <= last
                || id.get() > w.last_id
                || slot >= 4
                || w.participants & (1 << slot) == 0
            {
                return Err(Error::InvalidSnapshot);
            }
            split.vehicles.insert(id, Player(slot));
            last = id.get();
        }
        Ok(split)
    }
}
