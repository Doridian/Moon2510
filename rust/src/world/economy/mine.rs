//! ED mines hold one load each. A vein is selected when digging
//! starts and can run out before another mine finishes its cycle.
use super::*;

#[derive(Clone, Copy, Default, Debug)]
pub(in crate::world) struct Mine {
    pub(super) progress: u16,
    pub(in crate::world) ore: u8,
    pub(super) target: Option<Pos>,
}

impl Mine {
    pub(in crate::world) fn ready(self) -> bool {
        self.progress == World::ED_MINE_TICKS
    }

    pub(super) fn write(self, out: &mut Vec<u8>) {
        out.extend(self.progress.to_le_bytes());
        out.push(self.ore);
        if let Some(at) = self.target {
            out.extend(at.x.to_le_bytes());
            out.extend(at.y.to_le_bytes());
        }
    }

    pub(super) fn read(r: &mut snapshot::Reader<'_>) -> Result<Self, Error> {
        let progress = u16::from_le_bytes(r.take()?);
        let ore = r.take::<1>()?[0];
        if progress > World::ED_MINE_TICKS
            || ore > LOAD
            || (progress >= World::ED_EXTRACTION_TICKS) != (ore != 0)
        {
            return Err(Error::InvalidSnapshot);
        }
        let target = if progress > 0 && ore == 0 {
            Some(r.pos()?)
        } else {
            None
        };
        Ok(Self {
            progress,
            ore,
            target,
        })
    }
}

impl World {
    pub const ED_EXTRACTION_TICKS: u16 = 160;
    // EDBMI animation 1 has 32 frames. Keep this timing independent of artwork.
    pub const ED_MINE_TICKS: u16 = Self::ED_EXTRACTION_TICKS + 32;

    /// Powered ticks and ore held at the specified mine.
    pub fn ed_mining_at(&self, id: UnitId) -> Option<(u16, u8)> {
        let u = self.unit(id)?;
        if !self.timed_ed_economy() || u.player != Player(1) || u.building() != Some(Building::Mine)
        {
            return None;
        }
        Some(
            self.ed_mines
                .get(&id)
                .map_or((0, 0), |m| (m.progress, m.ore)),
        )
    }

    /// Convenience for missions with a single mine.
    pub fn ed_mining(&self) -> Option<(u16, u8)> {
        let mut mines = self.ore_sites().filter(|s| s.1 == Building::Mine);
        let (id, _) = mines.next()?;
        if mines.next().is_some() {
            return None;
        }
        self.ed_mining_at(id)
    }

    pub fn ed_deposits(&self, at: Pos) -> impl Iterator<Item = Pos> {
        let xs = at.x.saturating_sub(3)..=at.x.saturating_add(3).min(self.land.width() - 1);
        let ys = at.y.saturating_sub(3)..=at.y.saturating_add(3).min(self.land.height() - 1);
        xs.flat_map(move |x| ys.clone().map(move |y| Pos { x, y }))
            .filter(|&p| self.resources(p) != 0)
    }

    pub fn mine_available(&self, at: Pos) -> bool {
        self.ed_mines
            .iter()
            .any(|(id, m)| m.ore != 0 && self.unit(*id).is_some_and(|u| u.pos == at))
            || self.mine_deposit(at).is_some()
    }

    pub(in crate::world) fn tick_ed_ore(&mut self) {
        let powered = self.powered_economy_sites(Player(1));
        self.sell_ed_ore(&powered);
        for id in powered {
            let mine = &self.units[&id];
            if mine.building() != Some(Building::Mine) {
                continue;
            }
            let mut m = self.ed_mines.get(&id).copied().unwrap_or_default();
            if m.ready() {
                continue;
            }
            if m.progress == 0 {
                let Some(at) = self.mine_deposit(mine.pos) else {
                    continue;
                };
                m.target = Some(at);
            }
            m.progress += 1;
            if m.progress == Self::ED_EXTRACTION_TICKS {
                let at = m.target.take().expect("digging requires a target");
                let left = self.resources(at);
                if left == 0 {
                    // A lower ID may already have taken the last ore.
                    self.ed_mines.remove(&id);
                    continue;
                }
                m.ore = left.min(LOAD);
                self.remaining.insert(at, left - m.ore);
            }
            self.ed_mines.insert(id, m);
        }
    }

    pub(super) fn validate_ed_mine(&self, grant: u64) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let (built, lost) = self.ed_site_counts(Building::Mine)?;
        let supplied = self.ed_initial_carriers() != 0;
        let mut extracted = 0u32;
        for (&at, &left) in &self.remaining {
            if lost == 0
                && !self
                    .ore_sites()
                    .any(|(id, b)| b == Building::Mine && self.units[&id].pos.distance(at) <= 3)
            {
                return Err(bad);
            }
            let original = self.land.point(at.x, at.y).ok_or(bad)?.resources;
            extracted += u32::from((original - left).div_ceil(LOAD));
        }
        let abandoned = self.ed_losses.mined;
        if abandoned > lost
            || (!self.ed_mines.is_empty() || extracted != 0)
                && (built == 0
                    || !self.ed4() && !supplied && !self.ordered_building(Building::PowerPlant))
        {
            return Err(bad);
        }
        let recipe = self.recipe_for(Player(1)).ok_or(bad)?;
        let elapsed = self.tick.saturating_sub(grant).saturating_sub(if supplied {
            0
        } else {
            self.mine_setup(recipe)
        });
        let mut picked = extracted.checked_sub(abandoned).ok_or(bad)?;
        let mut work = u64::from(abandoned) * u64::from(Self::ED_EXTRACTION_TICKS);
        for (&id, m) in &self.ed_mines {
            if u64::from(m.progress) > elapsed {
                return Err(bad);
            }
            if let Some(at) = m.target {
                let pos = self.units[&id].pos;
                if pos.distance(at) > 3
                    || self.land.point(at.x, at.y).is_none_or(|v| v.resources == 0)
                    // A rival may have exhausted this target. An earlier
                    // vein that still has ore could never have been skipped.
                    || self.mine_deposit(pos).is_some_and(|p| (p.x,p.y) < (at.x,at.y))
                    || !supplied && self.resources(at)==0
                {
                    return Err(bad);
                }
            }
            if m.ore != 0 {
                // The global histogram alone cannot distinguish two
                // loads swapped between disjoint mining areas.
                let pos = self.units[&id].pos;
                if !self.remaining.iter().any(|(&at, &left)| {
                    if pos.distance(at) > 3 {
                        return false;
                    }
                    self.land.point(at.x, at.y).is_some_and(|p| {
                        let removed = p.resources - left;
                        if m.ore == LOAD {
                            removed >= LOAD
                        } else {
                            removed % LOAD == m.ore
                        }
                    })
                }) {
                    return Err(bad);
                }
                picked = picked.checked_sub(1).ok_or(bad)?;
            }
            work += u64::from(m.progress);
        }
        work += u64::from(picked) * u64::from(Self::ED_MINE_TICKS);
        let parallel = if supplied { built } else { 1 };
        if work > elapsed.saturating_mul(u64::from(parallel))
            || picked > 0 && elapsed < u64::from(Self::ED_MINE_TICKS)
            || abandoned > 0 && elapsed < u64::from(Self::ED_EXTRACTION_TICKS)
        {
            return Err(bad);
        }
        Ok(())
    }

    pub(super) fn mine_setup(&self, recipe: &Recipe) -> u64 {
        let plant = if self.ed4() {
            0
        } else {
            u64::from(recipe.plan(Building::PowerPlant).ticks)
        };
        plant + u64::from(recipe.plan(Building::Mine).ticks)
    }
}
