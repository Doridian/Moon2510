//! External ammunition for the ED7 and ED10 defenders. Each helicopter
//! fills one complete magazine per tick, in stable aircraft ID order.
mod couriers;
mod depot;
#[cfg(test)]
mod depot_test;
#[cfg(test)]
mod order_test;
pub(super) use couriers::Workshop;
pub(crate) const COURIER_PRICE: u32 = 800;
pub(crate) const COURIER_TICKS: u16 = 300;
use super::*;
use crate::parameters::SupplyAmmo;
const HUMAN: Player = Player(1);
const ROOM: u16 = 500;
const STANDARD: Clip = Clip {
    size: 100,
    cost: 2,
    weight: 1,
};
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(crate) struct Clip {
    size: u16,
    cost: u16,
    weight: u16,
}
impl Clip {
    fn valid(self) -> bool {
        self.cost > 0
            && self.size >= self.cost
            && self
                .size
                .checked_mul(self.weight)
                .is_some_and(|n| n <= ROOM)
    }
}
impl TryFrom<SupplyAmmo<'_>> for Clip {
    type Error = std::io::Error;
    fn try_from(m: SupplyAmmo<'_>) -> std::io::Result<Self> {
        let c = Self {
            size: m.capacity,
            cost: m.rounds,
            weight: m.weight,
        };
        if !c.valid() || m.price != 0 {
            return Err(crate::session::invalid("unsupported external supply load"));
        }
        Ok(c)
    }
}

#[derive(Debug, Clone)]
pub(in crate::world) struct Supply {
    mission: Scenario,
    shop: Workshop,
    depots: Box<[UnitId]>,
    aircraft: Box<[UnitId]>,
    cargo: Box<[u16]>,
    product: Option<Clip>,
    // Full magazines and destroyed vehicles have no entry.
    spent: BTreeMap<UnitId, [u16; 2]>,
    waiting: BTreeMap<UnitId, depot::Service>,
}
impl Supply {
    pub(super) fn ed7([depot, a, b]: [UnitId; 3], shop: Workshop) -> Self {
        Self {
            shop,
            mission: Scenario::Ed7,
            depots: Box::new([depot]),
            aircraft: Box::new([a, b]),
            cargo: Box::new([ROOM; 2]),
            product: None,
            spent: BTreeMap::new(),
            waiting: BTreeMap::new(),
        }
    }
    // ED10 has a fixed placement order. Reconstruct these IDs on load.
    pub(super) fn ed10(shop: Workshop) -> Self {
        let id = |n| UnitId::new(n).expect("positive ED10 placement");
        Self {
            shop,
            mission: Scenario::Ed10,
            depots: Box::new([22, 23].map(id)),
            aircraft: Box::new([52, 53, 54, 55, 56, 57, 58, 59].map(id)),
            cargo: Box::new([ROOM; 8]),
            product: None,
            spent: BTreeMap::new(),
            waiting: BTreeMap::new(),
        }
    }
    fn defender(mission: Scenario, id: UnitId) -> bool {
        match mission {
            Scenario::Ed7 => (ed7::BUILDER + 1..=ed7::INITIAL).contains(&id.get()),
            Scenario::Ed10 => (32..=51).contains(&id.get()),
            _ => false,
        }
    }
    fn clip(&self, u: &Unit, air: bool) -> Option<Clip> {
        Self::clip_for(self.mission, self.product, u, air)
    }
    fn clip_for(mission: Scenario, product: Option<Clip>, u: &Unit, air: bool) -> Option<Clip> {
        if u.player != HUMAN || u.building().is_some() {
            return None;
        }
        // An autonomous mount pays from its own magazine. Its partner
        // can still need deliveries, even on a fixed opening defender.
        let primary = u.combat.weapon?;
        let gun = match (air, u.air.weapon) {
            (true, AirWeapon::None) => return None,
            (true, AirWeapon::Separate(gun)) => gun,
            _ => primary,
        };
        if gun.magazine.is_some() {
            return None;
        }
        match mission {
            Scenario::Ed7 if u.id.get() <= ed7::INITIAL => {
                return Self::defender(mission, u.id).then_some(STANDARD);
            }
            Scenario::Ed10 if u.id.get() <= ed10::INITIAL => {
                // Both guns in a pair fire together. The paired launcher
                // has the same aggregate capacity and cost as one SR3.
                return ed10::battery(u.id.get()).then_some(if air {
                    STANDARD
                } else {
                    Clip {
                        size: 200,
                        cost: 4,
                        weight: 1,
                    }
                });
            }
            _ => (),
        }
        if u.air.separate().is_some() {
            return air.then_some(STANDARD);
        }
        if !air || u.shared_anti_air() {
            product
        } else {
            None
        }
    }
    fn index(u: &Unit, air: bool) -> usize {
        usize::from(air && !u.shared_anti_air())
    }
    pub(in crate::world) fn dry(&self, u: &Unit, air: bool) -> bool {
        let Some(spent) = self.spent.get(&u.id) else {
            return false;
        };
        self.clip(u, air)
            .is_some_and(|m| spent[Self::index(u, air)] > m.size - m.cost)
    }
    pub(in crate::world) fn debit(&mut self, u: &Unit, air: bool) {
        if let Some(m) = self.clip(u, air) {
            let used = &mut self.spent.entry(u.id).or_default()[Self::index(u, air)];
            *used += m.cost;
            debug_assert!(*used <= m.size);
        }
    }
    pub(in crate::world) fn remove(&mut self, id: UnitId) {
        self.shop.remove(id);
        self.waiting.remove(&id);
        if self.depots.contains(&id) {
            self.waiting.retain(|_, job| job.depot != id);
        }
        self.spent.remove(&id);
        if let Some(i) = self.aircraft.iter().position(|&v| v == id) {
            self.cargo[i] = 0;
        }
    }
    pub(super) fn write(&self, b: &mut Vec<u8>) {
        self.shop.write(b);
        if self.mission == Scenario::Ed7 {
            for id in self.depots.iter().chain(&self.aircraft) {
                b.extend(id.get().to_le_bytes());
            }
        }
        for n in &self.cargo {
            b.extend(n.to_le_bytes());
        }
        b.push(u8::from(self.product.is_some()));
        if let Some(m) = self.product {
            for n in [m.size, m.cost, m.weight] {
                b.extend(n.to_le_bytes());
            }
        }
        b.extend((self.spent.len() as u32).to_le_bytes());
        for (&id, spent) in &self.spent {
            b.extend(id.get().to_le_bytes());
            for n in spent {
                b.extend(n.to_le_bytes());
            }
        }
        self.write_service(b);
    }
    pub(super) fn read(
        r: &mut snapshot::Reader<'_>,
        limit: usize,
        mission: Scenario,
    ) -> Result<Self, Error> {
        let shop = Workshop::read(r, limit)?;
        let mut s = match mission {
            Scenario::Ed7 => Self::ed7([r.id()?, r.id()?, r.id()?], shop),
            Scenario::Ed10 => Self::ed10(shop),
            _ => return Err(Error::InvalidSnapshot),
        };
        for n in &mut s.cargo {
            *n = u16::from_le_bytes(r.take()?);
        }
        let bad = Error::InvalidSnapshot;
        match r.take()? {
            [0] => {}
            [1] => {
                s.product = Some(Clip {
                    size: u16::from_le_bytes(r.take()?),
                    cost: u16::from_le_bytes(r.take()?),
                    weight: u16::from_le_bytes(r.take()?),
                })
            }
            _ => return Err(bad),
        }
        let n = u32::from_le_bytes(r.take()?) as usize;
        if n > limit {
            return Err(bad);
        }
        for _ in 0..n {
            let id = r.id()?;
            let missing = [u16::from_le_bytes(r.take()?), u16::from_le_bytes(r.take()?)];
            if missing == [0, 0]
                || s.spent
                    .last_key_value()
                    .is_some_and(|(&prev, _)| prev >= id)
            {
                return Err(bad);
            }
            s.spent.insert(id, missing);
        }
        s.read_service(r)?;
        Ok(s)
    }

    pub(super) fn validate(&self, w: &World) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let external = w
            .factory_design
            .and_then(|_| w.recipe?.vehicle.combat.weapon)
            .filter(|weapon| weapon.magazine.is_none());
        // World::issue locks the defenders through the briefing. Each
        // vehicle can then fire only one mount per tick, after deliveries.
        let (initial, limit) = match self.mission {
            Scenario::Ed7 => (ed7::INITIAL, ed7::BUILDER),
            Scenario::Ed10 => (ed10::INITIAL, 60),
            _ => return Err(bad),
        };
        self.shop.validate(w, initial)?;
        self.validate_service(w)?;
        let fire_ticks = w.courier_work_ticks();
        if self.mission != w.scenario
            || self.depots.iter().any(|&id| {
                id.get() >= limit
                    || w.unit(id)
                        .is_some_and(|u| !u.is_outpost() || u.player != HUMAN)
                    || self.aircraft.contains(&id)
            })
            || self.aircraft.windows(2).any(|pair| pair[0] >= pair[1])
            || self.product.is_some_and(|m| !m.valid())
            || self.product.map(|m| m.cost) != external.map(|gun| gun.rounds)
            || w.tick == 0 && (!self.spent.is_empty() || self.cargo.iter().any(|&n| n != ROOM))
            || w.units().any(|u| {
                u.player == HUMAN
                    && u.is_aircraft()
                        != (self.aircraft.contains(&u.id) || self.shop.live.contains_key(&u.id))
            })
        {
            return Err(bad);
        }
        for (&id, &amount) in self.aircraft.iter().zip(&self.cargo) {
            if id.get() >= limit
                || amount > ROOM
                || match w.unit(id) {
                    None => amount != 0,
                    Some(u) => {
                        u.player != HUMAN
                            || u.combat != self.shop.profile
                            || !u.flight.is_some_and(|f| f.rotor)
                            || fire_ticks <= 1 && amount != ROOM
                    }
                }
            {
                return Err(bad);
            }
        }
        for (&id, &spent) in &self.spent {
            let u = w.unit(id).ok_or(bad)?;
            let mut volleys = 0;
            for (i, n) in spent.into_iter().enumerate().filter(|(_, n)| *n != 0) {
                let m = self.clip(u, i == 1).ok_or(bad)?;
                if i == 1 && u.shared_anti_air() || n > m.size || !n.is_multiple_of(m.cost) {
                    return Err(bad);
                }
                volleys += u64::from(n / m.cost);
            }
            if volleys > fire_ticks {
                return Err(bad);
            }
        }
        Ok(())
    }
}

impl World {
    // Bind the surviving supply participants to the installed opening.
    // Reloads, flight phases, positions of mobile units and losses can change.
    pub(in crate::world) fn matches_supply(&self, opening: &World) -> bool {
        let (Some(s), Some(initial)) = (&self.supply, &opening.supply) else {
            return false;
        };
        s.shop.profile == initial.shop.profile
            && s.depots == initial.depots
            && s.aircraft == initial.aircraft
            && self
                .units()
                .filter(|u| {
                    s.depots.contains(&u.id)
                        || s.aircraft.contains(&u.id)
                        || Supply::defender(s.mission, u.id)
                })
                .all(|u| {
                    opening.unit(u.id).is_some_and(|placed| {
                        u.combat == placed.combat
                            && u.air.weapon == placed.air.weapon
                            && u.flight.map(|f| f.rotor) == placed.flight.map(|f| f.rotor)
                            && (!s.depots.contains(&u.id)
                                || (u.pos == placed.pos && u.footprint() == placed.footprint()))
                    })
                })
    }

    pub fn supply_depots(&self) -> Vec<UnitId> {
        self.supply
            .iter()
            .flat_map(|s| s.depots.iter().copied())
            .filter(|&id| self.unit(id).is_some())
            .collect()
    }
    pub fn supply_capacity(&self, id: UnitId, air: bool) -> Option<u16> {
        let u = self.unit(id)?;
        self.supply.as_ref()?.clip(u, air).map(|m| m.size)
    }
    pub fn supply_payload(&self, id: UnitId) -> Option<u16> {
        self.unit(id)?;
        let s = self.supply.as_ref()?;
        if let Some(d) = s.shop.live.get(&id) {
            return Some(d.payload);
        }
        Some(s.cargo[s.aircraft.iter().position(|&v| v == id)?])
    }
    /// Rounds missing from primary and separate AA guns, in that order.
    pub fn supply_stock(&self, id: UnitId) -> Option<[u16; 2]> {
        let s = self.supply.as_ref()?;
        let u = self.unit(id)?;
        if s.clip(u, false).is_none() && s.clip(u, true).is_none() {
            return None;
        }
        Some(s.spent.get(&id).copied().unwrap_or_default())
    }
    /// Payload needed for each missing magazine. Ammunition weight
    /// depends on the selected weapon and can be zero.
    pub(crate) fn supply_load_weight(&self, id: UnitId, air: bool) -> Option<u16> {
        let s = self.supply.as_ref()?;
        let u = self.unit(id)?;
        let slot = Supply::index(u, air);
        s.spent.get(&id)?[slot].checked_mul(s.clip(u, air)?.weight)
    }

    pub fn supply_empty(&self, id: UnitId, air: bool) -> bool {
        self.supply
            .as_ref()
            .is_some_and(|d| self.unit(id).is_some_and(|u| d.dry(u, air)))
    }
    pub(crate) fn set_supply_product(&mut self, m: Option<SupplyAmmo<'_>>) -> std::io::Result<()> {
        let d = self
            .supply
            .as_mut()
            .ok_or_else(|| crate::session::invalid("missing ammunition supply"))?;
        d.product = m.map(Clip::try_from).transpose()?;
        Ok(())
    }
    pub(in crate::world) fn matches_supply_product(&self, m: Option<SupplyAmmo<'_>>) -> bool {
        self.supply.as_ref().is_some_and(|d| {
            m.map(Clip::try_from)
                .transpose()
                .is_ok_and(|c| d.product == c)
        })
    }
    pub(in crate::world) fn deliver_ammo(&mut self) {
        let Some(s) = &self.supply else { return };
        // Query the grid only for depots about to service a unit. A
        // helicopter with cargo can still deliver during an outage.
        let powered: Vec<_> = s
            .depots
            .iter()
            .copied()
            .filter(|&id| {
                let Some(d) = self.unit(id) else { return false };
                let near = |&plane: &UnitId| {
                    self.unit(plane)
                        .is_some_and(|u| u.pos.distance(d.closest_tile(u.pos)) <= 2)
                };
                (s.check_due(id)
                    || s.aircraft
                        .iter()
                        .zip(&s.cargo)
                        .any(|(plane, &n)| n < ROOM && near(plane))
                    || s.shop
                        .live
                        .iter()
                        .any(|(plane, load)| load.payload < ROOM && near(plane)))
                    && self.powered(id)
            })
            .collect();
        let s = self.supply.as_mut().expect("ED supply");
        s.service(&self.units, &powered);
        // Every paid aircraft has a larger ID than the opening fleet.
        let opening = s.aircraft.iter().zip(&mut s.cargo);
        let paid = s.shop.live.iter_mut().map(|(id, d)| (id, &mut d.payload));
        for (&id, cargo) in opening.chain(paid) {
            let Some(plane) = self.units.get(&id) else {
                continue;
            };
            let at = plane.pos;
            if powered
                .iter()
                .filter_map(|id| self.units.get(id))
                .any(|depot| at.distance(depot.closest_tile(at)) <= 2)
            {
                *cargo = ROOM;
            }
            let target = s
                .spent
                .iter()
                .flat_map(|(&id, &pair)| {
                    pair.into_iter()
                        .enumerate()
                        .filter_map(move |(slot, n)| (n > 0).then_some((id, slot, n)))
                })
                .filter_map(|(id, slot, n)| {
                    let u = self.units.get(&id)?;
                    if at.distance(u.pos) > 2 {
                        return None;
                    }
                    let m = Supply::clip_for(s.mission, s.product, u, slot == 1)?;
                    let weight = n.checked_mul(m.weight)?;
                    (weight <= *cargo).then_some((
                        n <= m.size - m.cost,
                        std::cmp::Reverse(n),
                        id,
                        slot,
                        weight,
                    ))
                })
                .min();
            if let Some((_, _, id, slot, weight)) = target {
                *cargo -= weight;
                let spent = s.spent.get_mut(&id).expect("selected deficit");
                spent[slot] = 0;
                if *spent == [0, 0] {
                    s.spent.remove(&id);
                    s.waiting.remove(&id);
                }
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    fn id(n: u32) -> UnitId {
        UnitId::new(n).unwrap()
    }
    fn battle() -> World {
        let mut w = ed7::tests::start().world().clone();
        for _ in 0..1200 {
            w.advance_clock().unwrap();
        }
        w
    }

    const AUTONOMOUS: Magazine = Magazine {
        capacity: 1,
        cost: 1,
        period: 2,
    };

    #[test]
    fn ed7_autonomous_primary_keeps_external_launcher_and_rejects_double_debt() {
        let mut w = battle();
        let tank = id(87);
        let u = w.units.get_mut(&tank).unwrap();
        let mut combat = u.combat;
        combat.weapon.as_mut().unwrap().magazine = Some(AUTONOMOUS);
        u.equip(combat, 0);
        u.spend_ammo(true);
        let s = w.supply.as_mut().unwrap();
        s.debit(u, false);
        s.debit(u, true);
        assert_eq!(w.units[&tank].ammo(), Some((0, 1)));
        assert_eq!(w.supply_capacity(tank, false), None);
        assert_eq!(w.supply_capacity(tank, true), Some(100));
        assert_eq!(w.supply_stock(tank), Some([0, 2]));

        let mut saved = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        saved.supply.as_mut().unwrap().spent.insert(tank, [2, 2]);
        assert!(World::restore(saved.land().clone(), &saved.snapshot()).is_err());
    }

    #[test]
    fn ed10_autonomous_launcher_keeps_external_paired_cannons() {
        let mut tank = battle().units[&id(87)].clone();
        tank.id = id(35);
        let mut s = Supply::ed10(Workshop::new(Combat::STOCK));
        assert_eq!(s.clip(&tank, true), Some(STANDARD));
        tank.air.weapon = AirWeapon::Separate(Weapon {
            magazine: Some(AUTONOMOUS),
            ..Weapon::test_gun()
        });
        tank.air.rounds = AUTONOMOUS.capacity;
        tank.air.tick(true, tank.rank());
        s.debit(&tank, true);
        assert_eq!(tank.anti_air_ammo(), Some((0, 1)));
        assert_eq!(s.clip(&tank, true), None);
        assert!(s.spent.is_empty());
        s.debit(&tank, false);
        assert_eq!(s.spent[&tank.id], [4, 0]);
    }

    #[test]
    fn deliveries_retain_independent_deficits_and_cargo_on_restore() {
        let mut w = battle();
        let tank = id(87);
        let plane = id(82);
        let unit = w.unit(tank).unwrap().clone();
        let s = w.supply.as_mut().unwrap();
        for _ in 0..50 {
            s.debit(&unit, false);
        }
        s.debit(&unit, true);
        assert!(w.supply_empty(tank, false));
        assert!(!w.supply_empty(tank, true));
        assert_eq!(w.supply_stock(tank), Some([100, 2]));
        w.deliver_ammo();
        assert_eq!(w.supply_stock(tank), Some([100, 2]));
        w.units.get_mut(&plane).unwrap().pos = Pos { x: 1, y: 9 };
        w.refresh_vision();
        w.deliver_ammo();
        assert_eq!(w.supply_payload(plane), Some(400));
        assert_eq!(w.supply_stock(tank), Some([0, 2]));
        let saved = w.snapshot();
        let mut recovered = World::restore(w.land().clone(), &saved).unwrap();
        for game in [&mut w, &mut recovered] {
            game.advance_clock().unwrap();
            game.deliver_ammo();
            assert_eq!(game.supply_stock(tank), Some([0, 0]));
            assert_eq!(game.supply_payload(plane), Some(398));
            game.units.get_mut(&plane).unwrap().pos = Pos { x: 1, y: 8 };
            game.deliver_ammo();
            assert_eq!(game.supply_payload(plane), Some(500));
        }
        assert_eq!(w.snapshot(), recovered.snapshot());
    }

    #[test]
    fn installed_opening_binds_stations_and_supplied_guns() {
        let start = ed7::tests::start();
        let initial = start.world();
        let mut w = initial.clone();
        w.units.get_mut(&id(82)).unwrap().pos = Pos { x: 1, y: 9 };
        assert!(w.matches_air_roster(initial));
        w.units.get_mut(&id(82)).unwrap().flight = Some(Flight::new(false));
        assert!(!w.matches_air_roster(initial));
        let mut w = initial.clone();
        w.units.get_mut(&id(65)).unwrap().pos = Pos { x: 14, y: 6 };
        assert!(!w.matches_air_roster(initial));
        let mut w = initial.clone();
        w.units
            .get_mut(&id(87))
            .unwrap()
            .combat
            .weapon
            .as_mut()
            .unwrap()
            .damage += 1;
        assert!(!w.matches_air_roster(initial));
    }

    #[test]
    fn no_debits_during_briefing_or_two_guns_in_one_tick() {
        let mut w = ed7::tests::start().world().clone();
        w.advance_clock().unwrap();
        let restore = |w: &World| World::restore(w.land().clone(), &w.snapshot());
        assert!(restore(&w).is_ok());
        w.supply.as_mut().unwrap().cargo[0] -= 2;
        assert!(restore(&w).is_err());
        w.supply.as_mut().unwrap().cargo[0] = ROOM;
        w.supply.as_mut().unwrap().spent.insert(id(87), [2, 0]);
        assert!(restore(&w).is_err());
        while w.tick < 879 {
            w.advance_clock().unwrap();
        }
        assert!(restore(&w).is_ok());
        w.supply.as_mut().unwrap().spent.insert(id(87), [2, 2]);
        assert!(restore(&w).is_err());
    }

    #[test]
    fn reject_invalid_payload_and_unreachable_debts() {
        let mut w = battle();
        let reject =
            |game: &World| assert!(World::restore(game.land().clone(), &game.snapshot()).is_err());
        w.supply.as_mut().unwrap().cargo[0] = 501;
        reject(&w);
        w.supply.as_mut().unwrap().cargo[0] = 500;
        for (n, debt) in [
            (87, [1, 0]),
            (87, [0, 102]),
            (82, [0, 2]),
            (200, [0, 2]),
            (87, [0, 0]),
        ] {
            let s = w.supply.as_mut().unwrap();
            s.spent.clear();
            s.spent.insert(id(n), debt);
            reject(&w);
        }
    }
}
