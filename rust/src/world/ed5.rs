//! ED5 starts with a conflict between two computer players. The human
//! enters that conflict at the scripted change of allegiance.
use super::*;

const AMBUSH: u32 = 20;

// The ED5 opening supplies nine enemy and three allied support aircraft,
// plus ten human and two enemy dual-purpose guns. Retain their original
// IDs even after death. Later paid vehicles never inherit these roles.
#[derive(Clone, Copy, Debug)]
pub(super) struct AirRoster {
    support: [u32; 12],
    dual: [u32; 12],
    launcher: Weapon,
}

impl AirRoster {
    fn new(world: &World, launcher: Weapon) -> Result<Self, Error> {
        let ids = |f: fn(&Unit) -> bool| {
            let mut out = [0; 12];
            for (i, u) in world.units().filter(|u| f(u)).enumerate() {
                *out.get_mut(i).ok_or(Error::InvalidProfile)? = u.id.get();
            }
            Ok(out)
        };
        Ok(Self {
            support: ids(Unit::is_aircraft)?,
            dual: ids(|u| u.air.weapon == AirWeapon::Shared)?,
            launcher,
        })
    }

    pub(super) fn write(&self, b: &mut Vec<u8>) {
        for id in self.support.into_iter().chain(self.dual) {
            b.extend(id.to_le_bytes());
        }
        b.push(
            (u8::from(self.launcher.magazine.is_some()) << 2)
                | (u8::from(self.launcher.burst_hold.is_some()) << 4),
        );
        snapshot::write_weapon(b, self.launcher);
    }

    pub(super) fn read(input: &mut snapshot::Reader<'_>) -> Result<Self, Error> {
        let mut support = [0; 12];
        let mut dual = [0; 12];
        for id in support.iter_mut().chain(&mut dual) {
            *id = u32::from_le_bytes(input.take()?);
        }
        let [flags] = input.take()?;
        if flags & !(4 | 16) != 0 {
            return Err(Error::InvalidSnapshot);
        }
        Ok(Self {
            support,
            dual,
            launcher: input.weapon(flags)?,
        })
    }

    fn valid(&self, initial: u32) -> bool {
        let canonical = |ids: &[u32]| {
            ids.iter().all(|&id| id <= initial)
                && ids
                    .windows(2)
                    .all(|p| p[1] == 0 || p[0] != 0 && p[0] < p[1])
        };
        canonical(&self.support)
            && canonical(&self.dual)
            && !self
                .support
                .iter()
                .any(|&id| id != 0 && self.dual.contains(&id))
    }
}

#[derive(Clone, Copy, Debug)]
pub(super) struct Defection {
    pub(super) profiles: [Combat; 4],
    pub(super) builder: Combat,
    pub(super) air: AirRoster,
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
        launcher: Weapon,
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
            air: AirRoster::new(self, launcher)?,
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
        if self.has_teams() {
            return self.team_mask(a) & self.team_mask(b) == 0;
        }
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
        let d = self.defection.as_ref()?;
        let i = u.id.get().checked_sub(d.initial)?.checked_sub(1)?;
        (i < AMBUSH).then_some(i as usize)
    }

    pub fn ed5_arrival(&self, u: &Unit) -> Option<usize> {
        let d = self.defection.as_ref()?;
        if u.player != Player(0) || u.id.get() <= d.initial {
            return None;
        }
        if let Some(i) = self.ed5_ambusher(u) {
            return Some(i % 2);
        }
        [0, 2, 3].into_iter().find(|&i| d.profiles[i] == u.combat)
    }

    pub(crate) fn ed5_ambush(&mut self, points: &[Pos; 25]) {
        if self
            .defection
            .as_ref()
            .is_none_or(|d| self.last_id != d.initial)
        {
            return;
        }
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
            if !self.ed5_spawn(pos, points[5], usize::from(i % 2)) {
                break;
            }
        }
        self.refresh_vision();
    }

    pub(crate) fn send_ed5_wave(&mut self, entry: Pos, to: Pos, triples: usize) {
        let positions = self.shore_tiles(entry, triples.saturating_mul(3));
        for (at, i) in positions.into_iter().zip([0, 2, 3].into_iter().cycle()) {
            if !self.ed5_spawn(at, to, i) {
                break;
            }
        }
        self.refresh_vision();
    }

    fn ed5_spawn(&mut self, at: Pos, to: Pos, i: usize) -> bool {
        let Some(d) = self.defection else {
            return false;
        };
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
        self.apply_profile(id, d.profiles[i]);
        let u = self.units.get_mut(&id).expect("new ED5 arrival");
        match i {
            1 | 3 => {
                u.flight = Some(Flight::new(true));
                u.air.weapon = AirWeapon::Shared;
            }
            2 => {
                u.air.weapon = AirWeapon::Separate(d.air.launcher);
                u.air.rounds = d.air.launcher.magazine.map_or(0, |m| m.capacity);
            }
            _ => {}
        }
        true
    }

    // Only the objective knows the contact and grant ticks. Takeoff can
    // start on the arrival tick, never earlier while waiting for that poll.
    pub(crate) fn valid_ed5_arrivals(&self, ambush: u32, first_wave: Option<u32>) -> bool {
        self.units()
            .filter(|u| self.ed5_arrival(u).is_some())
            .all(|u| {
                let arrival = if self.ed5_ambusher(u).is_some() {
                    ambush
                } else if let Some(t) = first_wave {
                    t
                } else {
                    return false;
                };
                arrival != 0
                    && self
                        .tick
                        .checked_sub(u64::from(arrival - 1))
                        .is_some_and(|age| age > 0 && age >= u.minimum_flight_ticks())
            })
    }

    pub(super) fn validate_ed5(&self) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let d = self.defection.ok_or(bad)?;
        let added = self.last_id.checked_sub(d.initial).ok_or(bad)?;
        if !d.builder.valid(true)
            || !d.air.valid(d.initial)
            || !d.air.launcher.valid_anti_air()
            || [1, 3].iter().any(|&i| {
                !matches!(d.profiles[i].travel, Travel::Vehicle { .. })
                    || !d.profiles[i].valid_shared_gun()
            })
            || d.profiles
                .iter()
                .enumerate()
                .any(|(i, p)| d.profiles[..i].contains(p))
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
        for u in self.units() {
            let id = u.id.get();
            let mut expected = AirWeapon::None;
            let mut rotor = false;
            if id <= d.initial {
                if d.air.support.contains(&id) {
                    if u.player == Player(1) || u.combat.weapon.is_some() {
                        return Err(bad);
                    }
                    rotor = true;
                } else if d.air.dual.contains(&id) {
                    if u.player == Player(2) {
                        return Err(bad);
                    }
                    expected = AirWeapon::Shared;
                }
            } else if u.player == Player(0) {
                let i = self.ed5_arrival(u).ok_or(bad)?;
                if u.combat != d.profiles[i]
                    || self.constructor_id == Some(u.id)
                    || !matches!(
                        u.role,
                        Role::Vehicle {
                            kind: VehicleKind::Profiled,
                            cargo: 0,
                            ..
                        }
                    )
                {
                    return Err(bad);
                }
                // A reinforcement batch is a sequence of complete or
                // map-truncated triples. A surviving second or third slot
                // fixes the immediately preceding IDs even after casualties.
                if i >= 2 {
                    let prefix: &[usize] = if i == 2 { &[0] } else { &[2, 0] };
                    for (offset, &slot) in prefix.iter().enumerate() {
                        let prev = UnitId::new(id - 1 - offset as u32).ok_or(bad)?;
                        if self.constructor_id.is_none_or(|builder| prev <= builder)
                            || self
                                .unit(prev)
                                .is_some_and(|v| self.ed5_arrival(v) != Some(slot))
                        {
                            return Err(bad);
                        }
                    }
                }
                match i {
                    1 | 3 => {
                        rotor = true;
                        expected = AirWeapon::Shared;
                    }
                    2 => expected = AirWeapon::Separate(d.air.launcher),
                    _ => {}
                }
            } else if u.player != Player(1)
                || self.constructor_id.is_none_or(|builder| {
                    u.id < builder || u.id == builder && u.combat != d.builder
                })
            {
                return Err(bad);
            } else if self.constructor_id != Some(u.id) && u.combat.weapon.is_some() {
                expected = self.factory_gun(AirWeapon::None);
            }
            if u.air.weapon != expected || u.is_aircraft() != rotor {
                return Err(bad);
            }
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests;
