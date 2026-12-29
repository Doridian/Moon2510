//! ED5 starts with a conflict between two computer players. The human
//! enters that conflict at the scripted change of allegiance.
use super::*;

const AMBUSH: u32 = 20;

#[derive(Clone, Copy, Debug)]
pub(super) struct Defection {
    pub(super) profiles: [Combat; 4],
    pub(super) builder: Combat,
    pub(super) hq: [UnitId; 2],
    pub(super) initial: u32,
    pub(super) switched: bool,
    // Consumed by the objective immediately after each volley. A replacement
    // leaving a factory in the same tick must not mask a casualty.
    pub(super) losses: (bool, bool),
}

impl World {
    pub fn ed5(&self) -> bool {
        self.scenario == Scenario::Ed5
    }

    pub(crate) fn set_ed5(
        &mut self,
        recipe: Recipe,
        profiles: [Combat; 4],
        builder: Combat,
        hq: [UnitId; 2],
    ) -> Result<(), Error> {
        if self.tick != 0
            || self.scenario != Scenario::Skirmish
            || self.participants != 7
            || self.recipe.is_some()
            || !recipe.valid()
        {
            return Err(Error::InvalidProfile);
        }
        self.scenario = Scenario::Ed5;
        self.recipe = Some(recipe);
        self.defection = Some(Defection {
            profiles,
            builder,
            hq,
            initial: self.last_id,
            switched: false,
            losses: (false, false),
        });
        self.credits[2] = self.starting_credits(2);
        self.finish_ed_setup()
    }

    pub fn hostile(&self, a: Player, b: Player) -> bool {
        if self.ucs10() {
            return matches!((a.0, b.0), (0, 1..=3) | (1..=3, 0));
        }
        if self.ucs8() || self.ucs9() {
            return matches!((a.0, b.0), (0, 1 | 2) | (1 | 2, 0));
        }
        if self.ed6() || self.ed7() || self.lc7() {
            return matches!((a.0, b.0), (1, 0 | 2) | (0 | 2, 1));
        }
        if self.tutorial_ed2() || self.ed8() || self.ed9() || self.lc6() {
            return matches!((a.0, b.0), (1, 0) | (0, 1));
        }
        if self.lc5() {
            return match (a.0, b.0) {
                (0, 1) | (1, 0) => true,
                (2, 0) | (0, 2) => self.lc5_contacted(),
                _ => false,
            };
        }
        if self.lc4_allied() && a == Player(1) && b == Player(0) {
            return false;
        }
        if let Some(r) = &self.rescue {
            // The convoy remains neutral. ED and LC break their truce on arrival.
            return a != b && a.0 < 3 && b.0 < 3 && (a.0 == 1 || b.0 == 1 || r.convoy != 0);
        }
        match &self.defection {
            None => a != b,
            Some(d) => match (a.0, b.0) {
                (0, 2) | (2, 0) => true,
                (0, 1) | (1, 0) => d.switched,
                _ => false,
            },
        }
    }

    pub fn ed5_ambushed(&self) -> bool {
        self.defection.is_some_and(|d| self.last_id > d.initial)
    }

    pub fn ed5_switched(&self) -> bool {
        self.defection.is_some_and(|d| d.switched)
    }

    pub(crate) fn ed5_switch(&mut self) {
        // No current hostile pair becomes friendly. Existing orders stand.
        if let Some(d) = &mut self.defection {
            d.switched = true;
        }
    }

    pub fn ed5_hq(&self) -> Option<[UnitId; 2]> {
        self.defection.map(|d| d.hq)
    }

    pub(crate) fn ed5_losses(&self) -> (bool, bool) {
        self.defection.map_or((false, false), |d| d.losses)
    }

    pub fn ed5_builder_granted(&self) -> bool {
        self.ed5() && self.has_constructor()
    }

    pub(crate) fn ed5_builder(&mut self, at: Pos) {
        if self.ed5_switched()
            && !self.has_constructor()
            && let Some(&pos) = self.shore_tiles(at, 1).first()
        {
            self.deploy_constructor(pos);
        }
    }

    pub fn ed5_ambusher(&self, u: &Unit) -> Option<usize> {
        let d = self.defection?;
        let i = u.id.get().checked_sub(d.initial)?.checked_sub(1)?;
        (i < AMBUSH).then_some(i as usize)
    }

    pub fn ed5_arrival(&self, u: &Unit) -> Option<usize> {
        let d = self.defection?;
        if u.player != Player(0) || u.id.get() <= d.initial {
            return None;
        }
        if let Some(i) = self.ed5_ambusher(u) {
            return Some(i % 2);
        }
        [0, 2, 3].into_iter().find(|&i| d.profiles[i] == u.combat)
    }

    pub(crate) fn ed5_ambush(&mut self, points: &[Pos; 25]) {
        let Some(d) = self.defection.filter(|d| self.last_id == d.initial) else {
            return;
        };
        let start = points[4];
        // The script requests two columns of ten. Resolve an occupied
        // anchor separately so a blocked column cannot displace the other.
        for i in 0..AMBUSH as u16 {
            let at = Pos {
                x: start.x.saturating_add(i % 2),
                y: start.y.saturating_add(i / 2),
            };
            let at = if self.standable(at) { at } else { start };
            let Some(&pos) = self.shore_tiles(at, 1).first() else {
                break;
            };
            if !self.ed5_spawn(pos, points[5], d.profiles[usize::from(i % 2)]) {
                break;
            }
        }
        self.refresh_vision();
    }

    pub(crate) fn send_ed5_wave(&mut self, entry: Pos, to: Pos, triples: usize) {
        let Some(d) = self.defection else { return };
        let positions = self.shore_tiles(entry, triples.saturating_mul(3));
        for (at, i) in positions.into_iter().zip([0, 2, 3].into_iter().cycle()) {
            if !self.ed5_spawn(at, to, d.profiles[i]) {
                break;
            }
        }
        self.refresh_vision();
    }

    fn ed5_spawn(&mut self, at: Pos, to: Pos, combat: Combat) -> bool {
        if self.require_spare_id().is_err() {
            return false;
        }
        let role = Role::Vehicle {
            order: Order::Rally(to),
            kind: VehicleKind::Profiled,
            cargo: 0,
            reload: 0,
        };
        let Ok(id) = self.place(Player(0), at, role) else {
            return false;
        };
        self.apply_profile(id, combat);
        true
    }

    pub(super) fn validate_ed5(&self) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let d = self.defection.ok_or(bad)?;
        let added = self.last_id.checked_sub(d.initial).ok_or(bad)?;
        if !d.builder.valid(true)
            || !d
                .profiles
                .iter()
                .all(|p| p.valid(false) && p.weapon.is_some())
            || d.hq[0] == d.hq[1]
            || d.initial < 3
            || d.initial as usize > self.land.points().len()
            || added != 0 && self.tick == 0
            || d.switched && added == 0
            || self.constructor_id.is_some_and(|id| {
                !d.switched || id.get().checked_sub(d.initial) != Some(AMBUSH + 1)
            })
        {
            return Err(bad);
        }
        // Only the scripted ambush can allocate IDs before the builder.
        // Keep a dry tile for each arrival even if all hovercraft return
        // to land before the grant.
        if !self.has_constructor() {
            let required = match added {
                0 => AMBUSH as usize + 1,
                AMBUSH => 1,
                _ => return Err(bad),
            };
            let returning = self.units().filter(|u| !self.standable(u.pos)).count();
            let count = required + returning;
            if self.shore_tiles(Pos { x: 0, y: 0 }, count).len() < count {
                return Err(bad);
            }
        }
        for (player, id) in [Player(0), Player(2)].into_iter().zip(d.hq) {
            if id.get() > d.initial
                || self
                    .unit(id)
                    .is_some_and(|u| u.player != player || !u.is_outpost())
            {
                return Err(bad);
            }
        }
        for u in self.units().filter(|u| u.id.get() > d.initial) {
            let valid = match u.player {
                Player(0) => self
                    .ed5_arrival(u)
                    .is_some_and(|i| u.combat == d.profiles[i]),
                Player(1) => self
                    .constructor_id
                    .is_some_and(|id| u.id > id || (u.id == id && u.combat == d.builder)),
                _ => false,
            };
            if !valid {
                return Err(bad);
            }
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests;
