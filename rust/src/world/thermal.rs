//! CActive::own_take_shot and CActive::cool in src/unitbase.cpp.
//! Refresh the floor after processing shots on a weather tick.
use super::{Unit, World};

#[cfg(test)]
mod tests;
#[cfg(test)]
mod weather_test;

impl World {
    pub(super) fn refresh_temperature(&mut self) {
        if !self.tick.is_multiple_of(256) {
            return;
        }
        let light = self.ambient_temperature(345);
        for unit in self.units.values_mut() {
            let floor = unit.heat_floor(light);
            if unit.temperature <= floor {
                unit.temperature = floor;
                unit.cooling = 0;
            } else if unit.cooling == 0 {
                unit.cooling = COOLING_PERIOD;
            }
        }
    }
}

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

    fn heat_floor(&self, light: u16) -> u16 {
        (u32::from(light) * u32::from(self.combat.max_temperature) / 345) as u16
    }

    pub(super) fn cool(&mut self, light: u16) {
        if self.cooling > 0 {
            self.cooling -= 1;
            if self.cooling == 0 {
                self.temperature -= 1;
                if self.temperature > self.heat_floor(light) {
                    self.cooling = COOLING_PERIOD;
                }
            }
        }
    }

    pub(super) fn valid_temperature(&self, world: &World) -> bool {
        let tick = world.tick;
        let limit = self.combat.max_temperature;
        let floor = world.ambient_temperature(limit);
        if self.temperature == floor {
            return self.cooling == 0;
        }
        // At dusk a hull at the old floor has just begun cooling. A
        // warmer hull can already be partway through its countdown.
        if tick.is_multiple_of(256) && self.temperature <= world.temperature_before_refresh(limit) {
            return self.temperature > floor && self.cooling == COOLING_PERIOD;
        }
        self.temperature > floor
            && self.temperature <= self.combat.max_temperature
            && (1..=COOLING_PERIOD).contains(&self.cooling)
            && tick > u64::from(COOLING_PERIOD - self.cooling)
    }
}
