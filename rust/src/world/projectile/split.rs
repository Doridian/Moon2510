//! A factory can switch again before an older volley lands. Keep only
//! those dead launchers that still have a projectile on the map.
use super::*;

impl World {
    pub(in crate::world) fn prune_factory_vehicles(&mut self) {
        let Some(split) = &mut self.split else { return };
        if split.vehicles.is_empty() {
            return;
        }
        let airborne: BTreeSet<_> = self.projectiles.iter().map(|shot| shot.source).collect();
        split
            .vehicles
            .retain(|id, _| self.units.contains_key(id) || airborne.contains(id));
    }

    pub(in crate::world) fn validate_factory_vehicles(&self) -> Result<(), Error> {
        let Some(split) = &self.split else {
            return Ok(());
        };
        let recipe = self.recipe.as_ref().ok_or(Error::InvalidSnapshot)?;
        let mut launchers = BTreeMap::new();
        for u in self.units() {
            if matches!(
                u.role,
                Role::Vehicle {
                    kind: VehicleKind::Profiled,
                    ..
                }
            ) {
                launchers.insert(u.id, u.player);
            }
        }
        // read_projectiles has checked that all shots from a single ID
        // agree on the owner. Each launcher counts just once.
        for shot in &self.projectiles {
            launchers.insert(shot.source, shot.owner);
        }
        if split
            .vehicles
            .iter()
            .any(|(id, owner)| launchers.get(id) != Some(owner))
        {
            return Err(Error::InvalidSnapshot);
        }
        let mut counts = [[0u32; 2]; 16];
        for (id, player) in launchers {
            let row = counts
                .get_mut(usize::from(player.0))
                .ok_or(Error::InvalidSnapshot)?;
            row[usize::from(self.alternate_vehicle(id))] += 1;
        }
        for player in self.players() {
            if split.flipped & (1 << player.0) != 0
                && !self
                    .completed_buildings(player, Building::Factory)
                    .is_some_and(|n| n > 0)
            {
                return Err(Error::InvalidSnapshot);
            }
            let ledgers = self.factory_ledgers(player, recipe)?;
            for (known, (_, ledger)) in counts[usize::from(player.0)].into_iter().zip(ledgers) {
                if known > ledger.launched {
                    return Err(Error::InvalidSnapshot);
                }
            }
        }
        Ok(())
    }
}
