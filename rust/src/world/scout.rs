//! Only the cruiser accepts the requested nested equipment (aibuild.cpp).
use super::*;

#[derive(Clone, Copy, Debug)]
pub(super) struct ScoutWave {
    pub(super) cruiser: Combat,
    pub(super) routes: [(Pos, Pos); 2],
}

impl World {
    pub(crate) fn setup_scout_wave(
        &mut self,
        cruiser: Combat,
        routes: [(Pos, Pos); 2],
    ) -> Result<(), Error> {
        if self.gates.is_empty()
            || !cruiser.valid(false)
            || cruiser.weapon.is_none()
            || routes
                .iter()
                .any(|&(a, b)| a == b || !self.standable(a) || !self.standable(b))
        {
            return Err(Error::InvalidProfile);
        }
        self.scout_wave = Some(ScoutWave { cruiser, routes });
        Ok(())
    }

    pub fn ucs_reinforcement(&self, unit: &Unit) -> bool {
        unit.player == Player(0)
            && self
                .scout_wave
                .is_some_and(|wave| unit.matches_combat(wave.cruiser))
    }

    pub(crate) fn send_ucs_wave(&mut self) {
        let Some(ScoutWave { cruiser, routes }) = self.scout_wave else {
            return;
        };
        for _ in 0..10 {
            for (entry, to) in routes {
                let Some(at) = self.arrival_tiles(entry).into_iter().next() else {
                    continue;
                };
                if self.require_spare_id().is_err() {
                    return;
                }
                if let Ok(id) = self.place_vehicle(Player(0), at, false) {
                    self.apply_profile(id, cruiser);
                    if let Role::Vehicle { order, .. } =
                        &mut self.units.get_mut(&id).expect("new arrival").role
                    {
                        *order = Order::Move(to);
                    }
                }
            }
        }
        self.refresh_vision();
    }
}
