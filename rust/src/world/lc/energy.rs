//! Clear-sky LC power. Campaign controllers share a single grid. Placed
//! skirmish sites share only with their owner. All ties use unit ID.
use super::*;

impl LcSite {
    pub(in crate::world) fn capacity(self) -> u32 {
        u32::from(self.battery_room) << 14
    }
}

impl PlantState {
    pub(in crate::world) fn valid_energy(&self, site: LcSite, tick: u64) -> bool {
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

impl Grid {
    fn power(self) -> (BTreeSet<UnitId>, u16) {
        (
            self.powered,
            u16::try_from(self.surplus).unwrap_or(u16::MAX),
        )
    }
}

impl World {
    pub fn lc_energy(&self) -> (u64, u64) {
        self.units()
            .filter_map(Unit::battery)
            .fold((0, 0), |(used, total), (energy, capacity)| {
                (used + u64::from(energy), total + u64::from(capacity))
            })
    }

    // Upper bound for draw detection. Darkness is temporary, but lost
    // controllers cannot be rebuilt. Without panels a battery cannot
    // recharge. Ignore competing loads here since combat can remove them.
    pub(in crate::world) fn can_power_lc_tower(&self, unit: &Unit) -> bool {
        let Role::Lc(gun, _) = unit.role else {
            return false;
        };
        self.can_power_lc_load(unit.player, gun.demand)
    }

    pub(in crate::world) fn can_power_lc_load(&self, player: Player, demand: u16) -> bool {
        if demand == 0 {
            return true;
        }
        let sites = || {
            self.units().filter_map(|u| match &u.role {
                Role::Lc(s, state) if u.player == player => Some((s, state)),
                _ => None,
            })
        };
        let slots = sites().map(|(s, _)| usize::from(s.panels)).sum();
        if slots == 0 {
            return false;
        }
        let peak: u64 = sites()
            .filter(|(s, _)| s.kind == 23)
            .take(slots)
            .map(|(s, _)| u64::from(s.generation))
            .sum();
        let stored = sites()
            .filter(|(s, _)| s.kind == 4)
            .map(|(s, state)| {
                u64::from(if peak == 0 {
                    state.available(s.capacity())
                } else {
                    s.capacity()
                })
            })
            .sum::<u64>();
        peak + stored >= u64::from(demand)
    }

    fn grid(&self, owner: Option<Player>) -> Grid {
        let sites = || {
            self.units().filter_map(|u| match &u.role {
                Role::Lc(s, state) if owner.is_none_or(|p| p == u.player) => {
                    Some((u.id, *s, state))
                }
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
        // Consume in global unit order. A powered factory reserves
        // its full load while idle or paused. Manual switch-off frees it.
        for unit in self.units().filter(|u| owner.is_none_or(|p| u.player == p)) {
            let id = unit.id;
            let need = match unit.role {
                Role::Lc(_, _) if unit.power_off => continue,
                Role::Lc(site, _) => u64::from(site.demand),
                Role::Producer(Building::Factory, ..)
                    if owner.is_some()
                        && !unit.power_off
                        && self.placed_faction(unit.player) == Some(3) =>
                {
                    u64::from(self.placed_factory_demand(id).expect("profiled LC factory"))
                }
                _ => continue,
            };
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
        self.grid(None).power()
    }

    pub(in crate::world) fn lc_grid_for(&self, player: Player) -> (BTreeSet<UnitId>, u16) {
        if !self.generic_skirmish() {
            return (BTreeSet::new(), 0);
        }
        self.grid(Some(player)).power()
    }

    // Scan once even when a skirmish has no LC sites. The owner list is
    // independent of the units so storage can update one grid at a time.
    fn placed_lc_owners(&self, storage_only: bool) -> impl Iterator<Item = Player> + use<> {
        let mut owners = [false; 16];
        if self.generic_skirmish() {
            for u in self.units() {
                if u.lc_kind().is_some_and(|kind| !storage_only || kind == 4) {
                    owners[usize::from(u.player.0)] = true;
                }
            }
        }
        (0..16)
            .zip(owners)
            .filter_map(|(id, present)| present.then_some(Player(id)))
    }

    pub(in crate::world) fn placed_lc_power(&self) -> BTreeSet<UnitId> {
        self.placed_lc_owners(false)
            .flat_map(|p| self.grid(Some(p)).powered)
            .collect()
    }

    pub(in crate::world) fn tick_placed_storage(&mut self) {
        for owner in self.placed_lc_owners(true) {
            self.balance_storage(Some(owner));
        }
    }

    pub(in crate::world) fn tick_lc_storage(&mut self) {
        if !self.units().any(|u| u.lc_kind() == Some(4)) {
            return;
        }
        self.balance_storage(None);
    }

    fn balance_storage(&mut self, owner: Option<Player>) {
        let grid = self.grid(owner);
        let discharge = grid.deficit > 0;
        let mut remaining = grid.deficit + grid.surplus;
        let mut batteries = Vec::new();
        for u in self.units.values_mut() {
            let Role::Lc(site, state) = &mut u.role else {
                continue;
            };
            if site.kind != 4 || owner.is_some_and(|p| p != u.player) {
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

#[cfg(test)]
mod tests {
    use super::*;

    const A: Player = Player(0);
    const B: Player = Player(1);

    fn place(w: &mut World, player: Player, kind: i32, amount: u16) -> UnitId {
        let site = LcSite {
            footprint: Footprint::SINGLE,
            kind,
            guns: u8::from(kind == 0),
            demand: if kind == 0 { amount } else { 0 },
            panels: if kind == 2 { amount } else { 0 },
            battery_room: if kind == 4 { amount } else { 0 },
            generation: if kind == 23 { amount } else { 0 },
            loading_ticks: 0,
            sale_ticks: 0,
        };
        let combat = Combat {
            weapon: (kind == 0).then_some(Weapon {
                effect: Effect::Traced,
                burst_hold: Some(0),
                ..Weapon::test_gun()
            }),
            ..Combat::STOCK
        };
        let at = Pos {
            x: 1 + w.last_issued() as u16,
            y: 3,
        };
        w.spawn_lc_site(player, at, site, combat, 100).unwrap()
    }

    fn ally(w: &mut World) {
        w.spawn(Player(2), Pos { x: 14, y: 14 }).unwrap();
        w.set_teams(&[0, 0, 1]).unwrap();
    }

    #[test]
    fn placed_defenses_only_prevent_a_draw_with_attainable_supply() {
        for mobile in [false, true] {
            for (generation, demand, draw) in
                [(0, 10, true), (9, 10, true), (10, 10, false), (0, 0, false)]
            {
                let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
                if generation != 0 {
                    place(&mut w, A, 2, 1);
                    place(&mut w, A, 23, generation);
                }
                let gun = place(&mut w, A, 0, demand);
                if mobile {
                    w.spawn_profile(B, Pos { x: 5, y: 3 }, Combat::STOCK, 100)
                        .unwrap();
                } else {
                    place(&mut w, B, 2, 1);
                }
                w.tick = 7296;
                assert_eq!(w.solar_percent(), 0);
                assert_eq!(w.powered(gun), demand == 0);
                assert_eq!(w.finished(), draw);
                assert_eq!(
                    World::restore(w.land().clone(), &w.snapshot())
                        .unwrap()
                        .finished(),
                    draw
                );
            }
        }
    }

    #[test]
    fn placed_panel_slots_and_consumer_priority_follow_each_owners_ids() {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        let controller = place(&mut w, A, 2, 1);
        place(&mut w, B, 2, 1);
        place(&mut w, A, 23, 11);
        place(&mut w, A, 23, 100); // no free slot on A's controller
        place(&mut w, B, 23, 30);
        let first = place(&mut w, A, 0, 8);
        let ally_gun = place(&mut w, B, 0, 6);
        let skipped = place(&mut w, A, 0, 6);
        let last = place(&mut w, A, 0, 3);
        ally(&mut w);

        let (a, surplus) = w.lc_grid_for(A);
        assert_eq!(surplus, 0);
        assert!(a.contains(&first) && a.contains(&last));
        assert!(!a.contains(&skipped) && !a.contains(&ally_gun));
        let (b, surplus) = w.lc_grid_for(B);
        assert_eq!(surplus, 24);
        assert!(b.contains(&ally_gun));
        assert!(a.is_disjoint(&b));
        assert_eq!(w.placed_lc_power(), &a | &b);
        w.units.remove(&controller);
        let powered = w.placed_lc_power();
        assert!(!powered.contains(&first) && !powered.contains(&last));
        assert!(powered.contains(&ally_gun));
    }

    #[test]
    fn allied_storage_balances_once_per_tick_with_opposite_daytime_flows() {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        let controller = place(&mut w, A, 2, 1);
        place(&mut w, B, 2, 1);
        place(&mut w, A, 23, 3);
        place(&mut w, B, 23, 30);
        let gun = place(&mut w, A, 0, 10);
        place(&mut w, B, 0, 7);
        let first = place(&mut w, A, 4, 1);
        let other = place(&mut w, B, 4, 1);
        let second = place(&mut w, A, 4, 1);
        ally(&mut w);
        let storage = |w: &World| {
            [first, other, second].map(|id| {
                let u = w.unit(id).unwrap();
                let (energy, full) = u.battery().unwrap();
                (full - energy, u.discharging())
            })
        };

        w.tick = 7295;
        w.step().unwrap();
        assert_eq!(w.solar_percent(), 0);
        assert_eq!(storage(&w), [(5, true), (7, true), (5, true)]);
        let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        w.tick = 16383;
        w.step().unwrap();
        assert_eq!(w.solar_percent(), 100);
        assert_eq!(w.lc_grid_for(B).1, 23);
        assert!(w.placed_lc_power().contains(&gun));
        // A owes seven more, paid 4+3 by its own batteries. B refills.
        assert_eq!(storage(&w), [(9, true), (0, false), (8, true)]);
        w.units.remove(&controller);
        w.step().unwrap();
        assert!(!w.placed_lc_power().contains(&gun));
        assert_eq!(storage(&w), [(9, false), (0, false), (8, false)]);
    }
}
