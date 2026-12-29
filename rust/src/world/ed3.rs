//! ED relief column. ED's own base and the allied garrison share a
//! player for commands, but count separately in the mission script.
use super::*;
use crate::mesh::Footprint;

#[derive(Clone, Debug)]
pub(crate) struct Ed3Kit {
    pub allies: [UnitId; 3],
    // Electronics damage in excess of the disabling threshold.
    pub disabled: BTreeMap<UnitId, u16>,
    pub repairer: Combat,
    pub builder: Combat,
    pub truck: Combat,
    pub wave: [Combat; 2],
    pub repair_hp: u16,
    pub repair_electronics: u16,
}

#[derive(Clone, Debug)]
pub(super) struct Escort {
    pub kit: Ed3Kit,
    pub initial: u32,
    // First ID in each six-vehicle group. The convoy can arrive after
    // multiple waves. Never infer membership from a mutable position.
    pub crew: Option<UnitId>,
    pub convoy: Option<UnitId>,
}

impl Escort {
    fn arrival(&self, id: UnitId) -> Option<usize> {
        if id.get() <= self.initial {
            return None;
        }
        if id.get().checked_sub(self.crew?.get())? < 6 {
            return Some(usize::from(id.get() == self.crew?.get() + 5));
        }
        if let Some(start) = self.convoy
            && id.get().checked_sub(start.get()).is_some_and(|n| n < 6)
        {
            return Some(2);
        }
        // Wave vehicles always arrive in pairs. The six convoy IDs do
        // not disturb the alternating weapon selection.
        Some(3 + ((id.get() - self.initial - 1) % 2) as usize)
    }

    fn profile(&self, n: usize) -> Combat {
        match n {
            0 => self.kit.repairer,
            1 => self.kit.builder,
            2 => self.kit.truck,
            _ => self.kit.wave[n - 3],
        }
    }
}

impl World {
    pub fn ed3(&self) -> bool {
        self.scenario == Scenario::Ed3
    }
    pub fn ed3_allied(&self, u: &Unit) -> bool {
        self.escort
            .as_ref()
            .is_some_and(|s| s.kit.allies.contains(&u.id))
    }
    pub fn disabled(&self, u: &Unit) -> bool {
        if self.tutorial_ed2() {
            return self.salvage_disabled(u);
        }
        self.escort
            .as_ref()
            .is_some_and(|s| s.kit.disabled.contains_key(&u.id))
    }
    pub fn ed3_arrival(&self, u: &Unit) -> Option<usize> {
        self.escort.as_ref()?.arrival(u.id)
    }
    pub fn repairer(&self, u: &Unit) -> bool {
        self.ed3_arrival(u) == Some(0)
    }
    pub fn truck(&self, u: &Unit) -> bool {
        self.ed3_arrival(u) == Some(2)
    }
    pub(crate) fn ed3_structure(
        &mut self,
        player: Player,
        at: Pos,
        footprint: Footprint,
    ) -> Result<UnitId, Error> {
        if self.tick != 0 || self.scenario != Scenario::Skirmish || self.recipe.is_some() {
            return Err(Error::InvalidProfile);
        }
        self.place(
            player,
            at,
            Role::Outpost {
                dormant: false,
                footprint,
            },
        )
    }
    pub(crate) fn set_ed3(&mut self, kit: Ed3Kit) -> Result<(), Error> {
        if self.tick != 0
            || self.scenario != Scenario::Skirmish
            || self.participants != 3
            || self.recipe.is_some()
        {
            return Err(Error::InvalidProfile);
        }
        self.scenario = Scenario::Ed3;
        self.register_air_roster()?;
        self.escort = Some(Escort {
            kit,
            initial: self.last_id,
            crew: None,
            convoy: None,
        });
        for i in 0..2 {
            self.credits[i] = self.starting_credits(i);
        }
        self.start_exploration(false)?;
        self.validate_ed3()
    }
    pub(crate) fn ed3_ally_ids(&self) -> Option<[UnitId; 3]> {
        Some(self.escort.as_ref()?.kit.allies)
    }
    pub(crate) fn ed3_trucks(&self) -> [Option<UnitId>; 6] {
        std::array::from_fn(|i| {
            let start = self.escort.as_ref()?.convoy?;
            let id = UnitId::new(start.get().checked_add(i as u32)?)?;
            self.unit(id).map(Unit::id)
        })
    }
    pub(crate) fn ed3_groups(&self) -> (bool, bool, u32) {
        let s = self.escort.as_ref().expect("ED3 state");
        let crews = u32::from(s.crew.is_some());
        let trucks = u32::from(s.convoy.is_some());
        (
            crews != 0,
            trucks != 0,
            self.last_id - s.initial - 6 * (crews + trucks),
        )
    }

    pub(super) fn validate_ed3(&self) -> Result<(), Error> {
        let s = self.escort.as_ref().ok_or(Error::InvalidSnapshot)?;
        let k = &s.kit;
        // Reinforcements must never crowd out a later group of six.
        let reserved = 6 * (usize::from(s.crew.is_none()) + usize::from(s.convoy.is_none()));
        if reserved > 0
            && (self.shore_tiles(Pos { x: 0, y: 0 }, reserved).len() != reserved
                || self.spare_ids().is_none_or(|n| n < reserved as u32))
        {
            return Err(Error::InvalidSnapshot);
        }
        if s.initial as usize > self.land.points().len()
            || s.initial > self.last_id
            || self.tick == 0 && self.last_id != s.initial
            || self.income != [0; 16]
            || self
                .credits
                .iter()
                .enumerate()
                .any(|(i, &cash)| cash != self.starting_credits(i))
            || k.repair_hp == 0
            || k.repair_electronics == 0
            || [k.repairer, k.builder, k.truck]
                .iter()
                .any(|p| !p.valid(true))
            || k.wave.iter().any(|p| p.weapon.is_none() || !p.valid(false))
            || k.allies.iter().enumerate().any(|(i, &id)| {
                id.get() > s.initial
                    || k.allies[..i].contains(&id)
                    || self
                        .unit(id)
                        .is_some_and(|u| u.player != Player(1) || !u.is_outpost())
            })
            || k.disabled.iter().any(|(&id, &v)| {
                !(1..=1024).contains(&v) || self.unit(id).is_none_or(|u| !u.is_outpost())
            })
            || s.crew.is_some() != (s.initial != self.last_id)
            || s.crew
                .is_some_and(|id| id.get() != s.initial + 1 || self.last_id - s.initial < 6)
            || s.convoy.is_some_and(|id| {
                id.get() <= s.initial + 6
                    || !(id.get() - s.initial - 1).is_multiple_of(2)
                    || self.last_id.saturating_sub(id.get()) < 5
            })
            || !(self.last_id - s.initial).is_multiple_of(2)
        {
            return Err(Error::InvalidSnapshot);
        }
        self.validate_air_roster(s.initial)?;
        for u in self.units() {
            // Relief, truck and raider waves are ground-only. Neither
            // original nor repaired structures carry a launcher.
            if (u.id.get() > s.initial || u.building().is_some())
                && (u.is_aircraft() || u.air.weapon != AirWeapon::None)
            {
                return Err(Error::InvalidSnapshot);
            }
            match u.role {
                Role::Outpost { dormant: false, .. } if u.id.get() <= s.initial => (),
                Role::Vehicle {
                    kind: VehicleKind::Profiled,
                    cargo: 0,
                    reload,
                    ..
                } if reload == 0 || u.combat.weapon.is_some() => {
                    if let Some(n) = s.arrival(u.id)
                        && (u.combat != s.profile(n) || u.player != Player(u8::from(n < 3)))
                    {
                        return Err(Error::InvalidSnapshot);
                    }
                }
                _ => return Err(Error::InvalidSnapshot),
            }
        }
        Ok(())
    }

    pub(crate) fn ed3_group(&mut self, at: Pos, trucks: bool) -> [Option<UnitId>; 6] {
        // Reserve all six positions before making any change. Script offsets
        // can coincide with buildings or a vehicle left at the entry.
        let mut ids = [None; 6];
        if self.shore_tiles(at, 6).len() != 6 || self.spare_ids().is_none_or(|n| n < 6) {
            return ids;
        }
        for (i, id) in ids.iter_mut().enumerate() {
            let (dx, dy, kind) = match (trucks, i) {
                (true, 5) => (2, 1, 2),
                (true, _) => (i as u16, 0, 2),
                (false, 5) => (5, 0, 1),
                (false, _) => (i as u16, 1, 0),
            };
            let pos = Pos {
                x: at.x + dx,
                y: at.y + dy,
            };
            let entry = if pos.x < self.land.width() && pos.y < self.land.height() {
                pos
            } else {
                at
            };
            let p = self.shore_tiles(entry, 1)[0];
            let placed = self
                .place_vehicle(Player(1), p, false)
                .expect("reserved group slot");
            self.apply_profile(placed, self.escort.as_ref().expect("ED3").profile(kind));
            *id = Some(placed);
        }
        let s = self.escort.as_mut().expect("ED3");
        if trucks {
            s.convoy = ids[0];
        } else {
            s.crew = ids[0];
        }
        self.refresh_vision();
        ids
    }

    pub(crate) fn ed3_wave(&mut self, at: Pos, to: Pos, pairs: usize) {
        let reserved = if self.escort.as_ref().expect("ED3").convoy.is_none() {
            6
        } else {
            0
        };
        let mut spots = self.shore_tiles(at, pairs * 2 + reserved);
        spots.truncate(spots.len().saturating_sub(reserved));
        let profiles = self.escort.as_ref().expect("ED3").kit.wave;
        for pair in spots.as_chunks::<2>().0 {
            if self.spare_ids().is_none_or(|n| n < 2 + reserved as u32) {
                break;
            }
            for (&pos, profile) in pair.iter().zip(profiles) {
                let id = self
                    .place_vehicle(Player(0), pos, false)
                    .expect("free wave slot");
                self.apply_profile(id, profile);
                if let Role::Vehicle { order, .. } =
                    &mut self.units.get_mut(&id).expect("new arrival").role
                {
                    *order = Order::Rally(to);
                }
            }
        }
        self.refresh_vision();
    }

    pub fn repair_position(&self, unit: &Unit, target: &Unit, avoid: &[Pos]) -> Option<Pos> {
        if !self.repairer(unit) || !target.is_outpost() || target.player != unit.player {
            return None;
        }
        target
            .tiles()
            .flat_map(|p| {
                (-1..=1).flat_map(move |dx| {
                    (-1..=1).filter_map(move |dy| {
                        Some(Pos {
                            x: p.x.checked_add_signed(dx)?,
                            y: p.y.checked_add_signed(dy)?,
                        })
                    })
                })
            })
            .filter(|&p| {
                self.standable(p)
                    && !avoid.contains(&p)
                    && (p == unit.pos || self.visible_unit_at(unit.player, p).is_none())
            })
            .min_by_key(|&p| (unit.pos.distance(p), p.y, p.x))
    }

    pub(super) fn tick_repairs(&mut self) {
        let s = self.escort.as_mut().expect("ED3");
        s.kit.disabled.retain(|id, _| self.units.contains_key(id));
        let Some(first) = s.crew else { return };
        let repair_hp = s.kit.repair_hp;
        let repair_electronics = s.kit.repair_electronics;
        for i in 0..5 {
            let Some(u) = UnitId::new(first.get() + i).and_then(|id| self.unit(id)) else {
                continue;
            };
            if u.order() != Order::Idle {
                continue;
            }
            let target = self
                .units()
                .filter(|b| {
                    b.player == u.player
                        && b.is_outpost()
                        && (self.disabled(b) || b.hp < b.max_hp())
                        && b.tiles().any(|p| p.distance(u.pos) <= 1)
                })
                .min_by_key(|b| (!self.disabled(b), !self.ed3_allied(b), b.hp, b.id))
                .map(|b| b.id);
            let Some(id) = target else { continue };
            let b = self.units.get_mut(&id).expect("live structure");
            let disabled = &mut self.escort.as_mut().expect("ED3").kit.disabled;
            if let Some(damage) = disabled.get_mut(&id)
                && (self.tick.is_multiple_of(2) || b.hp == b.max_hp())
            {
                *damage = damage.saturating_sub(repair_electronics);
                if *damage == 0 {
                    disabled.remove(&id);
                }
            } else {
                b.hp = b.hp.saturating_add(repair_hp).min(b.max_hp());
            }
        }
    }
}

#[cfg(test)]
mod tests;
