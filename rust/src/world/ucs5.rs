//! Lost Souls UCS5. The rival UCS commander, the player and LC have
//! independent sight, unit ownership and bank balances.
use super::*;

const REBEL: Player = Player(0);
const HUMAN: Player = Player(1);
const LC: Player = Player(2);
const BUILDER: Pos = Pos { x: 90, y: 194 };
const ESCORTS: u32 = 8;
const REBELS: u32 = 12;

#[derive(Clone, Copy, Debug)]
pub(super) struct Rebellion {
    pub(super) profiles: [Combat; 4],
    pub(super) initial: u32,
    // First ID and actual count of each LC arrival, even after loss.
    pub(super) waves: [(u32, u8); 2],
    pub(super) via: Pos,
    pub(super) to: Pos,
}

impl World {
    pub fn ucs5(&self) -> bool {
        self.rebellion.is_some()
    }

    pub(crate) fn set_ucs5(
        &mut self,
        kit: ConquestKit,
        profiles: [Combat; 4],
        gate: Pos,
        via: Pos,
        to: Pos,
    ) -> Result<(), Error> {
        if self.tick != 0
            || self.scenario != Scenario::Skirmish
            || self.participants != 7
            || self.recipe.is_some()
            || !kit.valid()
            || !self.gates.contains(&gate)
        {
            return Err(Error::InvalidProfile);
        }
        self.scenario = Scenario::UcsConquest;
        self.kit = Some(kit);
        self.rebellion = Some(Rebellion {
            profiles,
            initial: self.last_id,
            waves: [(0, 0); 2],
            via,
            to,
        });
        for u in self.units.values_mut().filter(|u| u.player == HUMAN) {
            let Role::Vehicle { order, .. } = &mut u.role else {
                return Err(Error::InvalidProfile);
            };
            *order = Order::Enter(gate);
        }
        for i in 0..3 {
            self.credits[i] = self.starting_credits(i);
        }
        self.start_exploration(false)?;
        self.validate_conquest(kit)
    }

    pub(crate) fn ucs5_route(&self) -> Option<(Pos, Pos)> {
        self.rebellion.map(|r| (r.via, r.to))
    }

    pub fn ucs5_arrival(&self, u: &Unit) -> Option<usize> {
        let r = self.rebellion?;
        let n = u.id.get().checked_sub(r.initial)?.checked_sub(1)?;
        match u.player {
            REBEL if n < REBELS => Some((n % 2) as usize),
            LC => r.waves.into_iter().find_map(|(first, count)| {
                let offset = u.id.get().checked_sub(first)?;
                (offset < u32::from(count)).then_some(2 + (offset % 2) as usize)
            }),
            _ => None,
        }
    }

    pub(super) fn ucs5_can_rally(&self, u: &Unit) -> bool {
        self.ucs5_arrival(u).is_some() && u.layer == Layer::Surface
    }

    pub(crate) fn ucs5_issues_match(
        &self,
        rebels: bool,
        intervention: bool,
        cleared: bool,
    ) -> bool {
        let Some(r) = self.rebellion else {
            return false;
        };
        // Every issued ID belongs to a placement, a scripted request
        // or a completed purchase. Keep casualties in the same count.
        let mut expected = u64::from(r.initial)
            + u64::from(rebels) * u64::from(REBELS)
            + u64::from(self.has_constructor());
        for ((_, count), due) in r.waves.into_iter().zip([intervention, cleared]) {
            if !due && count != 0 {
                return false;
            }
            expected += u64::from(count);
        }
        for kind in [Building::PowerPlant, Building::Factory] {
            let Some(n) = self.completed_buildings(HUMAN, kind) else {
                return false;
            };
            expected += u64::from(n);
        }
        expected + u64::from(self.accounts[1].production[0].launched) == u64::from(self.last_id)
    }

    pub(super) fn validate_ucs5(&self) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let r = self.rebellion.ok_or(bad)?;
        if r.initial < ESCORTS + 2
            || r.initial > self.last_id
            || self.tick == 0 && r.initial != self.last_id
            || self.gates.len() != 1
            || !self.standable(r.via)
            || !self.standable(r.to)
            || r.to == r.via
            || self.credits[2] != self.starting_credits(2)
            || self
                .constructor_id
                .is_some_and(|id| id.get().checked_sub(r.initial) != Some(REBELS + 1))
            || self.tick == 0
                && self
                    .shore_tiles(BUILDER, (ESCORTS + REBELS + 1) as usize)
                    .len()
                    != (ESCORTS + REBELS + 1) as usize
            || !r
                .profiles
                .iter()
                .all(|p| p.valid(false) && p.weapon.is_some())
        {
            return Err(bad);
        }
        let mut previous = self.constructor_id.map_or(self.last_id, UnitId::get);
        for ((first, count), limit) in r.waves.into_iter().zip([20, 6]) {
            if first == 0 && count == 0 {
                continue;
            }
            if first <= previous || count == 0 || count > limit {
                return Err(bad);
            }
            previous = first.checked_add(u32::from(count) - 1).ok_or(bad)?;
            if previous > self.last_id {
                return Err(bad);
            }
        }
        for u in self.units() {
            if u.is_dormant() {
                return Err(bad);
            }
            if u.id.get() <= r.initial {
                let escort = u.id.get() > r.initial - ESCORTS;
                if escort != (u.player == HUMAN)
                    || escort
                        && (u.combat.weapon.is_none() || !matches!(u.role, Role::Vehicle { .. }))
                    || self.tick == 0 && escort != (u.layer == Layer::Tunnel)
                {
                    return Err(bad);
                }
            } else if u.player == HUMAN {
                if !self.constructor_id.is_some_and(|id| u.id >= id)
                    || r.waves.iter().any(|&(first, count)| {
                        u.id.get()
                            .checked_sub(first)
                            .is_some_and(|n| n < u32::from(count))
                    })
                {
                    return Err(bad);
                }
            } else if !matches!(u.role, Role::Vehicle { .. })
                || r.profiles[self.ucs5_arrival(u).ok_or(bad)?] != u.combat
            {
                return Err(bad);
            }
        }
        Ok(())
    }

    pub(crate) fn ucs5_rebels(&mut self, entry: Pos, via: Pos, to: Pos) {
        if self.ucs5_route() != Some((via, to)) {
            return;
        }
        self.ucs5_wave(REBEL, entry, [via; 2], REBELS as usize / 2);
    }

    pub(crate) fn ucs5_lc(&mut self, entry: Pos, to: [Pos; 2], pairs: usize) {
        let before = self.last_id;
        self.ucs5_wave(LC, entry, to, pairs);
        if self.last_id > before
            && let Some(r) = &mut self.rebellion
        {
            r.waves[usize::from(pairs == 3)] = (before + 1, (self.last_id - before) as u8);
        }
    }

    fn ucs5_wave(&mut self, owner: Player, entry: Pos, to: [Pos; 2], pairs: usize) {
        let Some(r) = self.rebellion else { return };
        let count = (pairs * 2).min(self.spare_ids().unwrap_or(0) as usize);
        for (i, p) in self.shore_tiles(entry, count).into_iter().enumerate() {
            let slot = i % 2;
            let Ok(id) = self.place_vehicle(owner, p, false) else {
                break;
            };
            self.apply_profile(id, r.profiles[if owner == REBEL { slot } else { 2 + slot }]);
            if let Role::Vehicle { order, .. } =
                &mut self.units.get_mut(&id).expect("new arrival").role
            {
                *order = Order::Rally(to[slot]);
            }
        }
        self.refresh_vision();
    }

    pub(crate) fn ucs5_builder(&mut self) {
        if let Some(at) = self.shore_tiles(BUILDER, 1).first() {
            self.deploy_constructor(*at);
        }
    }

    pub(crate) fn clear_ucs5_rebels(&mut self) -> bool {
        let dead: BTreeSet<_> = self
            .units()
            .filter(|u| u.player == REBEL)
            .map(Unit::id)
            .collect();
        self.units.retain(|id, _| !dead.contains(id));
        self.clear_dead_targets(&dead);
        self.refresh_vision();
        !dead.is_empty()
    }
}

impl World {
    // During the opening scene there are no player commands. The LC
    // garrison and the rebel column still respond to sighted opponents.
    pub(crate) fn ucs5_contact(&mut self) {
        let mut orders = Vec::new();
        for u in self.units().filter(|u| {
            u.weapon_damage().is_some() && (u.player == LC || self.ucs5_arrival(u).is_some())
        }) {
            let opponent = if u.player == LC { REBEL } else { LC };
            if let Some(v) = self
                .visible_units(u.player)
                .filter(|v| {
                    v.player == opponent
                        && v.layer() == u.layer()
                        && (opponent == LC || self.ucs5_arrival(v).is_some())
                        && u.pos.distance(v.pos) <= 4 * u16::from(u.sight())
                })
                .min_by_key(|v| (u.firing_gap(v), v.building().is_some(), v.hp, v.id))
            {
                let cmd = Command::Attack {
                    unit: u.id,
                    target: v.id,
                };
                if u.command() != Some(cmd) {
                    orders.push((u.player, cmd));
                }
            }
        }
        for (p, cmd) in orders {
            let _ = self.issue(p, cmd);
        }
    }
}

#[cfg(test)]
mod tests;
