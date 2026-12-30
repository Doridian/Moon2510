//! Per-building mining and sales in the ED campaign.
use super::*;
mod transfer;
pub(super) use transfer::Transfer;
mod mine;
#[cfg(test)]
mod transfer_test;
pub(super) use mine::Mine;
#[cfg(test)]
mod mine_test;
mod refinery;
pub(super) use refinery::Refinery;
#[cfg(test)]
mod refinery_test;

// Eight ore units per load, a flat sale price even for the final partial
// load (src/start.cpp and src/buildingticks.cpp).
pub(super) const LOAD: u8 = 8;
pub(super) const SALE: u32 = 250;

impl World {
    pub fn timed_ed_economy(&self) -> bool {
        self.ed_campaign() && !self.ed3()
    }
}

#[derive(Clone, Copy, Debug, Default)]
pub(super) struct Losses {
    pub(super) mined: u32,
    queued: u32,
    retained: u32,
}

impl Losses {
    pub(super) fn mine(&mut self, mine: Option<Mine>) {
        self.mined += u32::from(mine.is_some_and(|m| m.ore != 0));
    }
    pub(super) fn refinery(&mut self, sale: Option<Refinery>) {
        if let Some(r) = sale {
            self.queued += r.loads();
            self.retained += u32::from(r.paid) * refinery::STEP;
        }
    }
}

impl World {
    pub(super) fn ed_initial_carriers(&self) -> u64 {
        if self.ed8() {
            4
        } else if self.ed6() || self.ed10() {
            8
        } else if self.ed7() {
            6
        } else {
            0
        }
    }

    fn ed_site_counts(&self, kind: Building) -> Result<(u32, u32), Error> {
        let supplied = if self.ed6() {
            ed6::Ed6::supplied(kind)
        } else if self.ed7() {
            ed7::supplied(kind)
        } else if self.ed8() {
            ed8::supplied(kind)
        } else if self.ed10() {
            ed10::supplied(kind)
        } else {
            0
        };
        let built = self
            .completed_buildings(Player(1), kind)
            .and_then(|n| n.checked_add(supplied))
            .ok_or(Error::InvalidSnapshot)?;
        let live = self
            .units()
            .filter(|u| u.player == Player(1) && u.building() == Some(kind))
            .count() as u32;
        Ok((
            built,
            built.checked_sub(live).ok_or(Error::InvalidSnapshot)?,
        ))
    }

    // The unit table fixes the order and kind of every record. No
    // separate ID list can introduce duplicate or foreign assignments.
    fn ore_sites(&self) -> impl Iterator<Item = (UnitId, Building)> {
        self.units()
            .filter(|u| u.player == Player(1))
            .filter_map(|u| match u.building()? {
                b @ (Building::Mine | Building::Refinery) => Some((u.id, b)),
                _ => None,
            })
    }

    pub(super) fn write_ed_ore(&self, bytes: &mut Vec<u8>) {
        for n in [
            self.ed_losses.mined,
            self.ed_losses.queued,
            self.ed_losses.retained,
        ] {
            bytes.extend(n.to_le_bytes());
        }
        for (id, kind) in self.ore_sites() {
            if kind == Building::Mine {
                self.ed_mines
                    .get(&id)
                    .copied()
                    .unwrap_or_default()
                    .write(bytes);
            } else {
                self.ed_sales
                    .get(&id)
                    .copied()
                    .unwrap_or_default()
                    .write(bytes);
            }
        }
        self.write_transfers(bytes);
    }

    pub(super) fn read_ed_ore(&mut self, input: &mut snapshot::Reader<'_>) -> Result<(), Error> {
        self.ed_losses = Losses {
            mined: u32::from_le_bytes(input.take()?),
            queued: u32::from_le_bytes(input.take()?),
            retained: u32::from_le_bytes(input.take()?),
        };
        for (id, kind) in self.ore_sites().collect::<Vec<_>>() {
            if kind == Building::Mine {
                let mine = Mine::read(input)?;
                if mine.progress != 0 {
                    self.ed_mines.insert(id, mine);
                }
            } else {
                let sale = Refinery::read(input)?;
                if sale.loads() != 0 {
                    self.ed_sales.insert(id, sale);
                }
            }
        }
        self.read_transfers(input)
    }
}
