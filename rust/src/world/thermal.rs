//! CActive::own_take_shot and CActive::cool in src/unitbase.cpp.
//! Heat is measured above a fixed zero ambient temperature.
use super::Unit;

#[cfg(test)]
mod tests;

const COOLING_PERIOD: u8 = 10;

impl Unit {
    /// Current temperature and the highest temperature this hull can survive.
    pub fn temperature(&self) -> Option<(u16, u16)> {
        let limit = self.combat.max_temperature;
        (limit > 0).then_some((self.temperature, limit))
    }

    pub(super) fn take_heat(&mut self, damage: u16) {
        // All supported thermal beams have shield-draining harm flags.
        let heat = self.penetration(damage, 5);
        if heat == 0 {
            return;
        }
        let total = u32::from(self.temperature) + u32::from(heat);
        if total > u32::from(self.combat.max_temperature) {
            self.hp = 0;
        } else {
            self.temperature = total as u16;
            if self.cooling == 0 {
                self.cooling = COOLING_PERIOD;
            }
        }
    }

    pub(super) fn cool(&mut self) {
        if self.cooling > 0 {
            self.cooling -= 1;
            if self.cooling == 0 {
                self.temperature -= 1;
                if self.temperature > 0 {
                    self.cooling = COOLING_PERIOD;
                }
            }
        }
    }

    pub(super) fn valid_temperature(&self, tick: u64) -> bool {
        if self.temperature == 0 {
            return self.cooling == 0;
        }
        self.temperature <= self.combat.max_temperature
            && (1..=COOLING_PERIOD).contains(&self.cooling)
            && tick > u64::from(COOLING_PERIOD - self.cooling)
    }
}
