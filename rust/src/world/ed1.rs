//! Surface rules specific to the first ED Lost Souls mission.
use super::*;
mod mine;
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
    pub fn ed1(&self) -> bool {
        self.scenario == Scenario::Ed1
    }

    pub(crate) fn set_ed1(&mut self, recipe: Recipe, profiles: [Combat; 3]) -> Result<(), Error> {
        if self.tick != 0
            || self.scenario != Scenario::Skirmish
            || self.participants != 3
            || self.recipe.is_some()
            || !recipe.valid()
            || !Self::ed1_profiles(profiles)
        {
            return Err(Error::InvalidProfile);
        }
        self.scenario = Scenario::Ed1;
        self.recipe = Some(recipe);
        self.reinforcements = Some(profiles);
        self.credits[0] = self.starting_credits(0);
        self.credits[1] = self.starting_credits(1);
        self.start_exploration(false)?;
        self.validate_construction(0)
    }

    pub(super) fn ed1_profiles(profiles: [Combat; 3]) -> bool {
        profiles[..2]
            .iter()
            .all(|p| p.valid(false) && p.weapon.is_some())
            && profiles[2].valid(true)
    }

    // KillArea covers the whole ED1 surface. Clear pending sites and all
    // hostile target references even when the script ends inside the turn.
    pub(crate) fn evacuate_ed(&mut self) {
        self.ed1_sales.lose();
        self.ed1_mine.lose();
        self.units.retain(|_, u| {
            if u.player == Player(1) {
                if let Some((kind, _, _)) = u.construction() {
                    self.accounts[1].cancelled = Some(kind);
                }
                return false;
            }
            if let Role::Vehicle { order, .. } = &mut u.role
                && matches!(order, Order::Attack(_))
            {
                *order = Order::Idle;
                u.travel_progress = 0;
                u.check = None;
            }
            true
        });
        self.refresh_vision();
    }
}

impl Unit {
    pub(crate) fn matches_combat(&self, combat: Combat) -> bool {
        self.combat == combat
    }
}
