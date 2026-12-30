//! A single mine works independently of its carrier. The last load
//! stays at the mine until collected, even after its vein is empty.
use super::*;

#[derive(Clone, Copy, Default, Debug)]
pub(in crate::world) struct Mine {
    pub(in crate::world) progress: u16,
    pub(in crate::world) ore: u8,
    pub(in crate::world) abandoned: u32,
}

impl Mine {
    pub(in crate::world) fn ready(self) -> bool {
        self.progress == World::ED_MINE_TICKS
    }

    pub(in crate::world) fn collect(&mut self) -> u8 {
        self.progress = 0;
        std::mem::take(&mut self.ore)
    }

    pub(in crate::world) fn lose(&mut self) {
        self.abandoned += u32::from(self.collect() != 0);
    }

    pub(in crate::world) fn write(self, out: &mut Vec<u8>) {
        out.extend(self.progress.to_le_bytes());
        out.push(self.ore);
        out.extend(self.abandoned.to_le_bytes());
    }

    pub(in crate::world) fn read(r: &mut snapshot::Reader<'_>) -> Result<Self, Error> {
        let m = Self {
            progress: u16::from_le_bytes(r.take()?),
            ore: r.take::<1>()?[0],
            abandoned: u32::from_le_bytes(r.take()?),
        };
        if m.progress > World::ED_MINE_TICKS
            || m.ore > LOAD
            || (m.progress >= World::ED_EXTRACTION_TICKS) != (m.ore != 0)
        {
            return Err(Error::InvalidSnapshot);
        }
        Ok(m)
    }
}

impl World {
    pub const ED_EXTRACTION_TICKS: u16 = 160;
    // EDBMI animation 1 has 32 frames. Keep the simulation independent
    // of the presence of a renderer and of replacement artwork.
    pub const ED_MINE_TICKS: u16 = Self::ED_EXTRACTION_TICKS + 32;

    fn ed_mine_site(&self) -> Option<&Unit> {
        self.units()
            .find(|u| u.player == Player(1) && u.building() == Some(Building::Mine))
    }

    /// Powered ticks in the cycle and ore held at the mine.
    pub fn ed_mining(&self) -> Option<(u16, u8)> {
        if !self.timed_ed_economy() {
            return None;
        }
        self.ed_mine_site()?;
        Some((self.ed_mine.progress, self.ed_mine.ore))
    }

    pub fn ed_deposits(&self, at: Pos) -> impl Iterator<Item = Pos> {
        let xs = at.x.saturating_sub(3)..=at.x.saturating_add(3).min(self.land.width() - 1);
        let ys = at.y.saturating_sub(3)..=at.y.saturating_add(3).min(self.land.height() - 1);
        xs.flat_map(move |x| ys.clone().map(move |y| Pos { x, y }))
            .filter(|&p| self.resources(p) != 0)
    }

    pub fn mine_available(&self, at: Pos) -> bool {
        self.ed_mine.ore > 0 && self.ed_mine_site().is_some_and(|u| u.pos == at)
            || self.mine_deposit(at).is_some()
    }

    pub(in crate::world) fn tick_ed_mine(&mut self) {
        if self.ed_mine.ready() {
            return;
        }
        let Some(mine) = self.ed_mine_site() else {
            return;
        };
        if !self.powered(mine.id) {
            return;
        }
        if self.ed_mine.ore == 0 {
            let Some(at) = self.mine_deposit(mine.pos) else {
                return;
            };
            if self.ed_mine.progress + 1 == Self::ED_EXTRACTION_TICKS {
                let left = self.resources(at);
                self.ed_mine.ore = left.min(LOAD);
                self.remaining.insert(at, left - self.ed_mine.ore);
            }
        }
        self.ed_mine.progress += 1;
    }

    pub(super) fn validate_ed_mine(&self, grant: u64) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let m = self.ed_mine;
        let site = self.ed_mine_site();
        let completed = |kind| self.completed_buildings(Player(1), kind).ok_or(bad);
        let built = completed(Building::Mine)?;
        let lost = built.checked_sub(u32::from(site.is_some())).ok_or(bad)?;
        let mut extracted = 0u32;
        for (&at, &left) in &self.remaining {
            // Without an earlier mine every touched vein must belong
            // to the current site, including newly exhausted ones.
            if lost == 0 && !site.is_some_and(|u| u.pos.distance(at) <= 3) {
                return Err(bad);
            }
            let original = self.land.point(at.x, at.y).ok_or(bad)?.resources;
            extracted += u32::from((original - left).div_ceil(LOAD));
        }
        if m.abandoned > lost
            || m.progress > 0 && site.is_none()
            || (m.progress != 0 || extracted != 0)
                && (built == 0 || !self.ed4() && completed(Building::PowerPlant)? == 0)
            || m.progress > 0
                && m.ore == 0
                && !site.is_some_and(|u| self.mine_deposit(u.pos).is_some())
        {
            return Err(bad);
        }
        // A lost load may have been extracted but never lifted. Every
        // pickup needed all 192 ticks, even cargo later lost in combat.
        let picked = extracted
            .checked_sub(m.abandoned)
            .and_then(|n| n.checked_sub(u32::from(m.ore != 0)))
            .ok_or(bad)?;
        let work = u64::from(picked) * u64::from(Self::ED_MINE_TICKS)
            + u64::from(m.abandoned) * u64::from(Self::ED_EXTRACTION_TICKS)
            + u64::from(m.progress);
        let recipe = self.recipe_for(Player(1)).ok_or(bad)?;
        if work
            > self
                .tick
                .saturating_sub(grant)
                .saturating_sub(self.mine_setup(recipe))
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
