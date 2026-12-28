//! Clear-sky LC power. The surface slice uses one grid shared by the
//! surviving controllers. All priority and remainder ties use unit ID.
use super::*;

impl LcSite {
    pub(in crate::world) fn capacity(self) -> u32 {
        u32::from(self.battery_room) << 14
    }
}

impl PlantState {
    pub(super) fn valid_energy(&self, site: LcSite, tick: u64) -> bool {
        let full = site.capacity();
        self.energy <= full
            && (tick != 0 || self.energy == full)
            && (!self.discharging || (1..full).contains(&self.energy))
    }

    fn available(&self, capacity: u32) -> u32 {
        // Building::has_charge and balance_supply. A battery already
        // discharging continues through the final two percent.
        if self.discharging || u64::from(self.energy) * 100 >= u64::from(capacity) * 2 {
            self.energy
        } else {
            0
        }
    }
}

impl Unit {
    /// Stored energy and capacity, in power-ticks.
    pub fn battery(&self) -> Option<(u32, u32)> {
        match &self.role {
            Role::Lc(s, state) if s.kind == 4 => Some((state.energy, s.capacity())),
            _ => None,
        }
    }

    pub fn discharging(&self) -> bool {
        matches!(&self.role, Role::Lc(_, state) if state.discharging)
    }
}

struct Grid {
    powered: BTreeSet<UnitId>,
    surplus: u64,
    deficit: u64,
}

impl World {
    pub fn lc_energy(&self) -> (u64, u64) {
        self.units()
            .filter_map(Unit::battery)
            .fold((0, 0), |(used, total), (energy, capacity)| {
                (used + u64::from(energy), total + u64::from(capacity))
            })
    }

    fn grid(&self) -> Grid {
        let sites = || {
            self.units().filter_map(|u| match &u.role {
                Role::Lc(s, state) => Some((u.id, *s, state)),
                _ => None,
            })
        };
        let panels = sites().map(|(_, s, _)| usize::from(s.panels)).sum();
        let percent = u64::from(self.solar_percent());
        // Building::set_sunlight rounds each panel separately.
        let mut supply: u64 = sites()
            .filter(|(_, s, _)| s.kind == 23)
            .take(panels)
            .map(|(_, s, _)| u64::from(s.generation) * percent / 100)
            .sum();
        // LC8 has both ordinary generators and solar controllers.
        if self.lc8() || self.lc9() || self.lc10() {
            supply += sites()
                .filter(|(_, s, _)| s.kind == 1)
                .map(|(_, s, _)| u64::from(s.generation))
                .sum::<u64>();
        }
        let mut remaining = supply;
        let mut powered = BTreeSet::new();
        if panels != 0 {
            for (_, s, state) in sites().filter(|(_, s, _)| s.kind == 4) {
                remaining += u64::from(state.available(s.capacity()));
            }
        }
        let mut drawn = 0;
        for (id, s, _) in sites() {
            let need = u64::from(s.demand);
            if need <= remaining {
                remaining -= need;
                drawn += need;
                powered.insert(id);
            }
        }
        Grid {
            powered,
            surplus: supply.saturating_sub(drawn),
            deficit: drawn.saturating_sub(supply),
        }
    }

    pub(in crate::world) fn lc_power(&self) -> (BTreeSet<UnitId>, u16) {
        let grid = self.grid();
        (
            grid.powered,
            u16::try_from(grid.surplus).unwrap_or(u16::MAX),
        )
    }

    pub(in crate::world) fn tick_lc_storage(&mut self) {
        if !self.units().any(|u| u.lc_kind() == Some(4)) {
            return;
        }
        let grid = self.grid();
        let discharge = grid.deficit > 0;
        let mut remaining = grid.deficit + grid.surplus;
        let mut batteries = Vec::new();
        for u in self.units.values_mut() {
            let Role::Lc(site, state) = &mut u.role else {
                continue;
            };
            if site.kind != 4 {
                continue;
            }
            let full = site.capacity();
            let limit = if discharge {
                state.available(full)
            } else {
                full - state.energy
            };
            state.discharging = false;
            if limit > 0 && remaining > 0 {
                batteries.push((state, full, limit));
            }
        }
        if batteries.is_empty() {
            return;
        }

        // Building::balance_supply gives the remainder to the first
        // battery. Cap each transfer and redistribute any clipped amount
        // in ID order so no energy is created on an empty battery.
        let count = batteries.len() as u64;
        let share = remaining / count;
        let mut extra = remaining % count;
        for redistribute in [false, true] {
            for (state, full, limit) in &mut batteries {
                let amount = if redistribute {
                    remaining
                } else {
                    share + extra
                };
                extra = 0;
                let moved = amount.min(u64::from(*limit)) as u32;
                *limit -= moved;
                remaining -= u64::from(moved);
                if discharge {
                    state.energy -= moved;
                    state.discharging = (1..*full).contains(&state.energy);
                } else {
                    state.energy += moved;
                }
            }
            if remaining == 0 {
                break;
            }
        }
    }
}
