//! LC campaign slot two. Both armies are deployed before play. The ED
//! emplacements are static objectives and neither side has a production queue.
use super::*;

#[cfg(test)]
mod tests;

impl World {
    pub fn lc3(&self) -> bool {
        self.scenario == Scenario::Lc3
    }

    pub(crate) fn set_lc3(&mut self) -> Result<(), Error> {
        if self.tick != 0
            || self.scenario != Scenario::Skirmish
            || self.recipe.is_some()
            || self.participants != 3
        {
            return Err(Error::InvalidProfile);
        }
        self.scenario = Scenario::Lc3;
        self.register_air_roster()?;
        self.credits[..2].fill(0);
        self.start_exploration(false)?;
        for unit in self.units() {
            self.validate_order(unit, unit.order())?;
        }
        self.validate_lc3()
    }

    pub(super) fn validate_lc3(&self) -> Result<(), Error> {
        self.validate_air_roster(self.last_id)?;
        if self.last_id as usize > self.land.points().len()
            || self.income != [0; 16]
            || self
                .credits
                .iter()
                .enumerate()
                .any(|(i, &balance)| balance != self.starting_credits(i))
        {
            return Err(Error::InvalidSnapshot);
        }
        for u in self.units() {
            match (u.player, &u.role) {
                (Player(0), Role::Outpost { dormant: false, .. }) => {}
                (
                    Player(0 | 1),
                    Role::Vehicle {
                        kind: VehicleKind::Profiled,
                        cargo: 0,
                        reload,
                        ..
                    },
                ) if *reload == 0 || u.combat.weapon.is_some() => {}
                _ => return Err(Error::InvalidSnapshot),
            }
        }
        Ok(())
    }
}
