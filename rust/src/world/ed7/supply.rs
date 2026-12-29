//! Two ED7 couriers carry the weight of available rounds. Apply one
//! complete magazine per craft in stable unit order.
use super::*;
use crate::parameters::SupplyAmmo;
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
            return Err(crate::session::invalid("unsupported ED7 supply load"));
        }
        Ok(c)
    }
}

#[derive(Debug, Clone)]
pub(in crate::world) struct Supply {
    depot: UnitId,
    aircraft: [UnitId; 2],
    cargo: [u16; 2],
    product: Option<Clip>,
    // Full magazines and destroyed vehicles have no entry.
    spent: BTreeMap<UnitId, [u16; 2]>,
}
impl Supply {
    pub(super) fn new([depot, a, b]: [UnitId; 3]) -> Self {
        Self {
            depot,
            aircraft: [a, b],
            cargo: [ROOM; 2],
            product: None,
            spent: BTreeMap::new(),
        }
    }
    fn clip(&self, u: &Unit, air: bool) -> Option<Clip> {
        if u.player != HUMAN
            || u.id.get() <= BUILDER
            || u.combat.weapon.is_none()
            || u.building().is_some()
        {
            return None;
        }
        if u.id.get() <= INITIAL {
            return Some(STANDARD);
        }
        if u.air.separate().is_some() {
            return air.then_some(STANDARD);
        }
        if !air || u.shared_anti_air() {
            self.product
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
        self.spent.remove(&id);
        if let Some(i) = self.aircraft.iter().position(|&v| v == id) {
            self.cargo[i] = 0;
        }
    }
    pub(super) fn write(&self, b: &mut Vec<u8>) {
        for id in [self.depot, self.aircraft[0], self.aircraft[1]] {
            b.extend(id.get().to_le_bytes());
        }
        for n in self.cargo {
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
    }
    pub(super) fn read(r: &mut snapshot::Reader<'_>, limit: usize) -> Result<Self, Error> {
        let mut s = Self::new([r.id()?, r.id()?, r.id()?]);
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
        Ok(s)
    }

    fn stations(&self) -> (UnitId, [UnitId; 2]) {
        (self.depot, self.aircraft)
    }
    pub(super) fn validate(&self, w: &World) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let external = w
            .factory_design
            .and_then(|_| w.recipe?.vehicle.combat.weapon)
            .filter(|weapon| weapon.magazine.is_none());
        // World::issue locks the defenders through the briefing. Each
        // vehicle can then fire only one mount per tick, after deliveries.
        let fire_ticks = w.tick.saturating_sub(878);
        if self.depot.get() >= BUILDER
            || w.unit(self.depot).is_some_and(|u| !u.is_outpost())
            || self.aircraft[0] >= self.aircraft[1]
            || self.aircraft.contains(&self.depot)
            || self.product.is_some_and(|m| !m.valid())
            || self.product.map(|m| m.cost) != external.map(|gun| gun.rounds)
            || w.tick == 0 && (!self.spent.is_empty() || self.cargo != [ROOM; 2])
            || w.units()
                .any(|u| u.player == HUMAN && u.is_aircraft() != self.aircraft.contains(&u.id))
        {
            return Err(bad);
        }
        for (id, amount) in self.aircraft.into_iter().zip(self.cargo) {
            if id.get() >= BUILDER
                || amount > ROOM
                || match w.unit(id) {
                    None => amount != 0,
                    Some(_) => fire_ticks <= 1 && amount != ROOM,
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
    pub(in crate::world) fn matches_ed7_supply(&self, opening: &World) -> bool {
        let (Some(d), Some(initial)) = (&self.dam, &opening.dam) else {
            return false;
        };
        let s = &d.supply;
        s.stations() == initial.supply.stations()
            && self
                .units()
                .filter(|u| {
                    u.id == s.depot
                        || s.aircraft.contains(&u.id)
                        || (BUILDER + 1..=INITIAL).contains(&u.id.get())
                })
                .all(|u| {
                    opening.unit(u.id).is_some_and(|placed| {
                        u.combat == placed.combat
                            && u.air.weapon == placed.air.weapon
                            && u.flight.map(|f| f.rotor) == placed.flight.map(|f| f.rotor)
                            && (u.id != s.depot
                                || (u.pos == placed.pos && u.footprint() == placed.footprint()))
                    })
                })
    }

    pub fn ed7_depot(&self) -> Option<UnitId> {
        let id = self.dam.as_ref()?.supply.depot;
        self.unit(id).map(Unit::id)
    }
    pub fn ed7_payload(&self, id: UnitId) -> Option<u16> {
        self.unit(id)?;
        let s = &self.dam.as_ref()?.supply;
        Some(s.cargo[s.aircraft.iter().position(|&v| v == id)?])
    }
    /// Rounds missing from primary and separate AA guns, in that order.
    pub fn ed7_stock(&self, id: UnitId) -> Option<[u16; 2]> {
        let s = &self.dam.as_ref()?.supply;
        let u = self.unit(id)?;
        if s.clip(u, false).is_none() && s.clip(u, true).is_none() {
            return None;
        }
        Some(s.spent.get(&id).copied().unwrap_or_default())
    }
    /// Payload needed for each missing magazine. Ammunition weight
    /// depends on the selected weapon and can be zero.
    pub(crate) fn ed7_load_weight(&self, id: UnitId, air: bool) -> Option<u16> {
        let s = &self.dam.as_ref()?.supply;
        let u = self.unit(id)?;
        let slot = Supply::index(u, air);
        s.spent.get(&id)?[slot].checked_mul(s.clip(u, air)?.weight)
    }

    pub fn ed7_empty(&self, id: UnitId, air: bool) -> bool {
        self.dam
            .as_ref()
            .is_some_and(|d| self.unit(id).is_some_and(|u| d.supply.dry(u, air)))
    }
    pub(crate) fn set_ed7_product(&mut self, m: Option<SupplyAmmo<'_>>) -> std::io::Result<()> {
        let d = self
            .dam
            .as_mut()
            .ok_or_else(|| crate::session::invalid("missing ED7 supply"))?;
        d.supply.product = m.map(Clip::try_from).transpose()?;
        Ok(())
    }
    pub(in crate::world) fn matches_ed7_product(&self, m: Option<SupplyAmmo<'_>>) -> bool {
        self.dam.as_ref().is_some_and(|d| {
            m.map(Clip::try_from)
                .transpose()
                .is_ok_and(|c| d.supply.product == c)
        })
    }
    pub(in crate::world) fn ed7_deliver(&mut self) {
        let Some(d) = &mut self.dam else {
            return;
        };
        let s = &mut d.supply;
        for (i, id) in s.aircraft.into_iter().enumerate() {
            let Some(plane) = self.units.get(&id) else {
                continue;
            };
            let at = plane.pos;
            if self
                .units
                .get(&s.depot)
                .is_some_and(|depot| at.distance(depot.closest_tile(at)) <= 2)
            {
                s.cargo[i] = ROOM;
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
                    let m = s.clip(u, slot == 1)?;
                    let weight = n.checked_mul(m.weight)?;
                    (weight <= s.cargo[i]).then_some((
                        n <= m.size - m.cost,
                        std::cmp::Reverse(n),
                        id,
                        slot,
                        weight,
                    ))
                })
                .min();
            if let Some((_, _, id, slot, weight)) = target {
                s.cargo[i] -= weight;
                let spent = s.spent.get_mut(&id).expect("selected deficit");
                spent[slot] = 0;
                if *spent == [0, 0] {
                    s.spent.remove(&id);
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
        let mut w = super::super::tests::start().world().clone();
        for _ in 0..1200 {
            w.advance_clock().unwrap();
        }
        w
    }
    #[test]
    fn deliveries_retain_independent_deficits_and_cargo_on_restore() {
        let mut w = battle();
        let tank = id(87);
        let plane = id(82);
        let unit = w.unit(tank).unwrap().clone();
        let s = &mut w.dam.as_mut().unwrap().supply;
        for _ in 0..50 {
            s.debit(&unit, false);
        }
        s.debit(&unit, true);
        assert!(w.ed7_empty(tank, false));
        assert!(!w.ed7_empty(tank, true));
        assert_eq!(w.ed7_stock(tank), Some([100, 2]));
        w.ed7_deliver();
        assert_eq!(w.ed7_stock(tank), Some([100, 2]));
        w.units.get_mut(&plane).unwrap().pos = Pos { x: 1, y: 9 };
        w.refresh_vision();
        w.ed7_deliver();
        assert_eq!(w.ed7_payload(plane), Some(400));
        assert_eq!(w.ed7_stock(tank), Some([0, 2]));
        let saved = w.snapshot();
        let mut recovered = World::restore(w.land().clone(), &saved).unwrap();
        for game in [&mut w, &mut recovered] {
            game.advance_clock().unwrap();
            game.ed7_deliver();
            assert_eq!(game.ed7_stock(tank), Some([0, 0]));
            assert_eq!(game.ed7_payload(plane), Some(398));
            game.units.get_mut(&plane).unwrap().pos = Pos { x: 1, y: 8 };
            game.ed7_deliver();
            assert_eq!(game.ed7_payload(plane), Some(500));
        }
        assert_eq!(w.snapshot(), recovered.snapshot());
    }

    #[test]
    fn installed_opening_binds_stations_and_supplied_guns() {
        let start = super::super::tests::start();
        let initial = start.world();
        let mut w = initial.clone();
        w.units.get_mut(&id(82)).unwrap().pos = Pos { x: 1, y: 9 };
        assert!(w.matches_air_roster(initial));
        w.units.get_mut(&id(82)).unwrap().flight = Some(Flight::new(true));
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
        let mut w = super::super::tests::start().world().clone();
        w.advance_clock().unwrap();
        let restore = |w: &World| World::restore(w.land().clone(), &w.snapshot());
        assert!(restore(&w).is_ok());
        w.dam.as_mut().unwrap().supply.cargo[0] -= 2;
        assert!(restore(&w).is_err());
        w.dam.as_mut().unwrap().supply.cargo[0] = ROOM;
        w.dam.as_mut().unwrap().supply.spent.insert(id(87), [2, 0]);
        assert!(restore(&w).is_err());
        while w.tick < 879 {
            w.advance_clock().unwrap();
        }
        assert!(restore(&w).is_ok());
        w.dam.as_mut().unwrap().supply.spent.insert(id(87), [2, 2]);
        assert!(restore(&w).is_err());
    }

    #[test]
    fn reject_invalid_payload_and_unreachable_debts() {
        let mut w = battle();
        let reject =
            |game: &World| assert!(World::restore(game.land().clone(), &game.snapshot()).is_err());
        w.dam.as_mut().unwrap().supply.cargo[0] = 501;
        reject(&w);
        w.dam.as_mut().unwrap().supply.cargo[0] = 500;
        for (n, debt) in [
            (87, [1, 0]),
            (87, [0, 102]),
            (82, [0, 2]),
            (200, [0, 2]),
            (87, [0, 0]),
        ] {
            let s = &mut w.dam.as_mut().unwrap().supply;
            s.spent.clear();
            s.spent.insert(id(n), debt);
            reject(&w);
        }
    }
}
