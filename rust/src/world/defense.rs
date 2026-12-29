//! Scripted reinforcements. Profiles come from the initial deployment and
//! remain part of the world checksum across saves and host transfers.
use super::{AirWeapon, Combat, Error, Flight, Order, Player, Pos, Role, Scenario, UnitId, World};
use super::{
    Layer, Product,
    quake::{Gun, Quake},
};
use std::collections::BTreeSet;

impl World {
    pub(crate) fn set_defense(
        &mut self,
        profiles: [Combat; 3],
        defender: Product,
    ) -> Result<(), Error> {
        if self.tick() != 0
            || self.participants != 3
            || self.recipe.is_some()
            || self.scenario != Scenario::Skirmish
            || defender.ticks == 0
            || defender.price == 0
            || !defender.combat.valid(false)
            || !profiles.iter().all(|p| p.valid(false))
            || self
                .units()
                .any(|u| u.player == Player(0) && u.is_factory())
        {
            return Err(Error::InvalidProfile);
        }
        self.scenario = Scenario::UcsDefense;
        self.reinforcements = Some(profiles);
        self.defender = Some(defender);
        for slot in 0..2 {
            self.credits[slot] = self.starting_credits(slot);
        }
        Ok(())
    }

    // The shaft builder is placed last at UCS2 startup. Later friendly
    // IDs can only come from a paid ground queue. Enemy arrivals use the
    // script profiles and share the ID sequence, so check ownership first.
    pub(super) fn validate_defender_production(
        &self,
        paid_outside_queue: u32,
        deaths: u32,
    ) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let initial = self.shaft.ok_or(bad)?.builder;
        let product = self.defender.ok_or(bad)?;
        let period = u64::from(product.ticks);
        let mut live = 0;
        // A lost factory might have been producing until this tick.
        let mut capacity = u64::from(deaths).saturating_mul(self.tick / period);
        for u in self.units().filter(|u| u.player == Player(1)) {
            if u.id > initial {
                if !matches!(
                    u.role,
                    Role::Vehicle {
                        kind: super::VehicleKind::Profiled,
                        ..
                    }
                ) || u.combat != product.combat
                {
                    return Err(bad);
                }
                live += 1;
            } else if let Some((queued, remaining)) = u.production() {
                let spent = if queued == 0 {
                    0
                } else {
                    period.checked_sub(u64::from(remaining)).ok_or(bad)?
                };
                capacity =
                    capacity.saturating_add(self.tick.checked_sub(spent).ok_or(bad)? / period);
            }
        }
        // Each casualty can explain at most one missing vehicle or a
        // destroyed factory's entire prepaid queue.
        let lost = paid_outside_queue.checked_sub(live).ok_or(bad)?;
        if lost > deaths.saturating_mul(u32::from(super::production::QUEUE_LIMIT))
            || u64::from(live) > capacity
        {
            return Err(bad);
        }
        Ok(())
    }

    // During UCS2 only vehicles can be created. The change in this
    // counter tracks vehicle losses even if a factory finishes on that tick.
    pub(crate) fn missing_vehicles(&self) -> usize {
        self.last_id as usize - self.units().filter(|u| u.building().is_none()).count()
    }

    pub(crate) fn is_defense(&self) -> bool {
        self.scenario == Scenario::UcsDefense
    }

    /// Both initial campaign requests and timed waves use the same bounded
    /// search. Ties within a ring resolve by row, then column.
    pub(crate) fn arrival_tiles(&self, at: Pos) -> Vec<Pos> {
        self.arrival_tiles_on(Layer::Surface, at)
    }

    fn arrival_tiles_on(&self, layer: Layer, at: Pos) -> Vec<Pos> {
        let occupied: BTreeSet<_> = self
            .units()
            .filter(|u| u.layer() == layer)
            .flat_map(|u| u.reserved_tiles())
            .collect();
        let mut places = Vec::new();
        for y in at.y.saturating_sub(8)..=at.y.saturating_add(8) {
            for x in at.x.saturating_sub(8)..=at.x.saturating_add(8) {
                let p = Pos { x, y };
                if self.standable_on(layer, p)
                    && !occupied.contains(&p)
                    && (layer == Layer::Tunnel || self.shaft_site() != Some(p))
                {
                    places.push(p);
                }
            }
        }
        places.sort_unstable_by_key(|p| (p.distance(at), p.y, p.x));
        places
    }

    pub(crate) fn setup_quake(
        &mut self,
        entry: Pos,
        target: Pos,
        profiles: [Combat; 2],
    ) -> Result<(), Error> {
        if self.tick != 0 || self.shaft.is_none() || entry == target {
            return Err(Error::InvalidProfile);
        }
        self.quake = Some(Quake::new(entry, target, profiles));
        if !self.valid_quake() {
            self.quake = None;
            return Err(Error::InvalidProfile);
        }
        Ok(())
    }

    pub fn quake_target(&self, id: super::UnitId) -> Option<Pos> {
        self.quake
            .filter(|_| self.quake_gun(id) && self.unit(id).is_some())
            .map(|q| q.target)
    }

    pub(crate) fn send_tunnel_wave(&mut self) {
        let Some(mut q) = self.quake else { return };
        let places = self.arrival_tiles_on(Layer::Tunnel, q.entry);
        for (i, at) in places.into_iter().take(6).enumerate() {
            if self.require_spare_id().is_err() {
                break;
            }
            let role = Role::Vehicle {
                kind: super::VehicleKind::Profiled,
                reload: 0,
                cargo: 0,
                order: Order::Move(q.target),
            };
            let Ok(id) = self.place_on(Player(0), at, role, Layer::Tunnel) else {
                break;
            };
            self.apply_profile(id, q.profiles[usize::from(i >= 3)]);
            if i < 3 {
                q.guns[i] = Some(Gun::new(id));
            }
        }
        self.quake = Some(q);
        self.refresh_vision();
    }

    /// Fill the nearest free tiles in stable order. A fully blocked spawn
    /// cannot displace a current unit or overwrite a reserved vehicle ID.
    pub(crate) fn send_wave(&mut self, at: Pos, destination: Pos, wave: &[usize]) {
        let Some(profiles) = self.reinforcements else {
            return;
        };
        if wave.is_empty() {
            return;
        }
        let places = if self.ed2() {
            self.shore_tiles(at, wave.len())
        } else {
            self.arrival_tiles(at)
        };
        let previous = self.last_id;
        for (at, &index) in places.into_iter().zip(wave) {
            if self.require_spare_id().is_err() {
                break;
            }
            let Ok(id) = self.place_vehicle(Player(0), at, false) else {
                break;
            };
            self.apply_profile(id, profiles[index]);
            if self.ed2() && index == 2 {
                self.units.get_mut(&id).expect("new ED2 aircraft").flight =
                    Some(super::Flight::new(false));
            }
            if let Role::Vehicle { order, .. } =
                &mut self.units.get_mut(&id).expect("new arrival").role
            {
                *order = Order::Rally(destination);
            }
        }
        if self.ucs3() && self.last_id > previous {
            let count = self.last_id - previous;
            let first = UnitId::new(previous + 1).expect("issued UCS3 aircraft");
            self.ucs_sortie = Some((first, count as u8));
            for (i, (_, u)) in self.units.range_mut(first..).enumerate() {
                u.flight = Some(Flight::new(false));
                if i % 3 != 1 {
                    u.air.weapon = AirWeapon::Shared;
                }
            }
        }
        self.defense_sortie(previous);
        self.refresh_vision();
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::land::Land;

    #[test]
    fn ucs_wave_approaches_newly_occupied_marker_but_player_moves_stay_exact() {
        use crate::world::Command;
        let mut w = World::new(Land::flat(16, 16).unwrap(), 7);
        let entry = Pos { x: 1, y: 8 };
        let to = Pos { x: 13, y: 8 };
        let blocker = w.spawn(Player(1), Pos { x: 13, y: 7 }).unwrap();
        let guard = w.spawn(Player(0), Pos { x: 1, y: 1 }).unwrap();
        let mut combat = w.unit(guard).unwrap().combat;
        combat.weapon = Some(crate::world::Weapon::test_gun());
        w.set_defense(
            [combat; 3],
            Product {
                combat,
                price: 100,
                ticks: 20,
            },
        )
        .unwrap();
        w.send_wave(entry, to, &[0]);
        let raider = w.units().last().unwrap().id();
        w.step().unwrap();
        let mut clear = w.clone();
        w.issue(Player(1), Command::Move { unit: blocker, to })
            .unwrap();
        w.step().unwrap();
        w.issue(Player(0), Command::Move { unit: guard, to })
            .unwrap();
        for _ in 0..16 {
            clear.step().unwrap();
            w.step().unwrap();
            w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        }
        assert_eq!(clear.unit(raider).unwrap().pos(), to);
        assert_eq!(w.unit(blocker).unwrap().pos(), to);
        let attacker = w.unit(raider).unwrap();
        assert!((1..=attacker.range()).contains(&attacker.pos().distance(to)));
        assert_eq!(attacker.command(), None);
        assert_eq!(w.unit(guard).unwrap().pos(), Pos { x: 1, y: 1 });
    }

    #[test]
    fn blocked_entry_keeps_existing_units_and_consumes_ids_only_for_arrivals() {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 2510);
        let entry = Pos { x: 0, y: 0 };
        let target = Pos { x: 15, y: 15 };
        let vacancy = Pos { x: 8, y: 8 };
        let unit = w.spawn(Player(1), target).unwrap();
        let profile = w.unit(unit).unwrap().combat;
        for p in w.arrival_tiles(entry) {
            if p != vacancy {
                w.spawn(Player(0), p).unwrap();
            }
        }
        w.set_defense(
            [profile; 3],
            Product {
                combat: profile,
                price: 100,
                ticks: 20,
            },
        )
        .unwrap();
        assert_eq!(w.arrival_tiles(entry), [vacancy]);
        let before = w.last_id;
        w.send_wave(entry, target, &[1, 0, 2]);
        assert_eq!(w.last_id, before + 1);
        assert_eq!(w.units().last().unwrap().pos(), vacancy);
        assert!(w.arrival_tiles(entry).is_empty());
        let snapshot = w.snapshot();
        w.send_wave(entry, target, &[2]);
        assert_eq!(w.snapshot(), snapshot);
    }
}
