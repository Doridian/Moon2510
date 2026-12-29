//! LS_UCS_M06 keeps its five convoy handles even after GiveTo.
//! Issued IDs never get recycled when a truck is destroyed.
use super::*;

const ED: Player = Player(0);
const UCS: Player = Player(1);
const LC: Player = Player(2);
pub(super) const TRUCKS: Player = Player(3);

#[derive(Clone, Debug)]
pub(super) struct Rescue {
    pub(super) points: [Pos; 50],
    pub(super) profiles: [Combat; 4],
    pub(super) initial: u32,
    pub(super) convoy: u32,
    pub(super) transferred: bool,
    pub(super) wave: u32,
    // Transient casualty notices consumed by the objective on this tick.
    pub(super) losses: (bool, bool),
}

impl Rescue {
    fn destination(&self, cruiser: bool) -> Pos {
        let mut at = self.points[7];
        if cruiser {
            at.x = at.x.saturating_add(10);
        }
        at
    }

    fn arrival(&self, id: UnitId) -> Option<usize> {
        if self.convoy == 0 {
            return None;
        }
        match id.get().checked_sub(self.convoy)? {
            0..=4 => Some(0),
            5..=12 => Some(1),
            13..=20 => Some(2),
            _ if self.wave != 0 && id.get().checked_sub(self.wave).is_some_and(|n| n < 6) => {
                Some(3)
            }
            _ => None,
        }
    }
}

impl World {
    pub(super) fn ucs6_pending_arrivals(&self) -> u32 {
        match &self.rescue {
            Some(r) if r.convoy == 0 => 27,
            Some(r) if r.wave == 0 => 6,
            _ => 0,
        }
    }

    // shore_tiles searches the whole surface. Keep enough dry cells for
    // both arrivals even if every paid unit launches and every hovercraft
    // comes ashore. Check only on deployment, restore and paid orders.
    pub(super) fn reserve_ucs6_space(&self, extra: usize) -> Result<(), Error> {
        let pending = self.ucs6_pending_arrivals() as usize;
        if pending == 0 {
            return Ok(());
        }
        let committed = self
            .units()
            .map(|u| {
                let tiles = u
                    .reserved_tiles()
                    .filter(|p| !u.is_outpost() || self.standable(*p))
                    .count();
                tiles + u.production().map_or(0, |(queued, _)| usize::from(queued))
            })
            .sum::<usize>();
        let border = self.land.border();
        let mut dry = (border..self.land.height() - border)
            .flat_map(|y| (border..self.land.width() - border).map(move |x| Pos { x, y }))
            .filter(|&p| self.standable(p));
        dry.nth(committed + pending + extra - 1)
            .map(|_| ())
            .ok_or(Error::Occupied)
    }

    pub fn ucs6(&self) -> bool {
        self.rescue.is_some()
    }
    pub fn ucs6_point(&self, i: usize) -> Option<Pos> {
        self.rescue.as_ref()?.points.get(i).copied()
    }
    pub fn ucs6_arrival(&self, u: &Unit) -> Option<usize> {
        self.rescue.as_ref()?.arrival(u.id)
    }
    pub fn ucs6_trucks(&self) -> [Option<UnitId>; 5] {
        std::array::from_fn(|i| {
            let first = self.rescue.as_ref()?.convoy;
            if first == 0 {
                return None;
            }
            UnitId::new(first.checked_add(i as u32)?).filter(|id| self.units.contains_key(id))
        })
    }
    pub(crate) fn ucs6_losses(&self) -> (bool, bool) {
        self.rescue.as_ref().map_or((false, false), |r| r.losses)
    }

    pub(crate) fn set_ucs6(
        &mut self,
        kit: ConquestKit,
        profiles: [Combat; 4],
        points: [Pos; 50],
        builder: Pos,
    ) -> Result<(), Error> {
        if self.tick != 0
            || self.scenario != Scenario::Skirmish
            || self.participants != 7
            || self.recipe.is_some()
            || !kit.valid()
        {
            return Err(Error::InvalidProfile);
        }
        self.scenario = Scenario::UcsConquest;
        self.kit = Some(kit);
        self.deploy_constructor(builder);
        if self
            .constructor_id
            .and_then(|id| self.unit(id))
            .map(Unit::pos)
            != Some(builder)
        {
            return Err(Error::InvalidProfile);
        }
        self.rescue = Some(Rescue {
            profiles,
            points,
            initial: self.last_id,
            convoy: 0,
            wave: 0,
            transferred: false,
            losses: (false, false),
        });
        for i in 0..3 {
            self.credits[i] = self.starting_credits(i);
        }
        self.start_exploration(false)?;
        self.validate_conquest(kit)
    }

    pub(super) fn ucs6_can_rally(&self, u: &Unit, to: Pos) -> bool {
        self.rescue.as_ref().is_some_and(|r| {
            r.arrival(u.id)
                .is_some_and(|slot| r.destination(slot == 3) == to)
        })
    }

    pub(crate) fn ucs6_issues_match(&self, convoy: bool, transferred: bool, wave: bool) -> bool {
        self.rescue.as_ref().is_some_and(|r| {
            (r.convoy != 0) == convoy && r.transferred == transferred && (r.wave != 0) == wave
        })
    }

    pub(crate) fn ucs6_convoy(&mut self) {
        self.ucs6_column(false);
    }
    pub(crate) fn ucs6_wave(&mut self) {
        self.ucs6_column(true);
    }

    fn ucs6_column(&mut self, cruisers: bool) {
        let Some(r) = &self.rescue else { return };
        if cruisers != r.transferred || (if cruisers { r.wave } else { r.convoy }) != 0 {
            return;
        }
        let entry = r.points[6];
        let profiles = r.profiles;
        let to = r.destination(cruisers);
        let count = if cruisers { 6 } else { 21 };
        if self.spare_ids().is_none()
            || self.shore_tiles(entry, count as usize).len() != count as usize
        {
            return;
        }
        let first = self.last_id + 1;
        for i in 0..count as u16 {
            let (owner, slot, x, y) = match i {
                _ if cruisers => (LC, 3, entry.x + i / 2, entry.y),
                0..=4 => (TRUCKS, 0, entry.x + 1 + i, entry.y),
                5..=12 => (ED, 1, entry.x + i - 5, entry.y + 3),
                _ => (ED, 2, entry.x + i - 13, entry.y - 3),
            };
            let at = self.shore_tiles(Pos { x, y }, 1)[0];
            let id = self
                .place_vehicle(owner, at, false)
                .expect("reserved arrival");
            self.apply_profile(id, profiles[slot]);
            if let Role::Vehicle { order, .. } =
                &mut self.units.get_mut(&id).expect("new vehicle").role
            {
                *order = Order::Rally(to);
            }
        }
        let r = self.rescue.as_mut().expect("UCS6");
        if cruisers {
            r.wave = first;
        } else {
            r.convoy = first;
            self.credits[3] = 0;
        }
        self.refresh_vision();
    }

    pub(crate) fn ucs6_transfer(&mut self) {
        let Some(r) = &mut self.rescue else { return };
        if r.convoy == 0 || r.transferred {
            return;
        }
        r.transferred = true;
        for id in self.ucs6_trucks().into_iter().flatten() {
            self.units.get_mut(&id).expect("live truck").player = UCS;
        }
        self.refresh_vision();
    }

    pub(super) fn validate_ucs6(&self) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let r = self.rescue.as_ref().ok_or(bad)?;
        let entry = r.points[6];
        let mut expected =
            u64::from(r.initial) + u64::from(self.accounts[1].production[0].launched);
        for kind in [
            Building::PowerPlant,
            Building::Factory,
            Building::LandingZone,
        ] {
            expected += u64::from(self.completed_buildings(UCS, kind).ok_or(bad)?);
        }
        if r.initial < 3
            || self.constructor_id.map(UnitId::get) != Some(r.initial)
            || self.credits[2] != self.starting_credits(2)
            || self.credits[3] != 0
            || self.participants != if r.convoy == 0 { 7 } else { 15 }
            || r.transferred && r.convoy == 0
            || r.wave != 0 && !r.transferred
            || (r.convoy != 0 && (r.convoy <= r.initial || self.tick == 0))
            || (r.wave != 0 && u64::from(r.wave) < u64::from(r.convoy) + 21)
            || r.points
                .iter()
                .any(|p| p.x >= self.land.width() || p.y >= self.land.height())
            || entry.y < 3
            || entry.y.saturating_add(3) >= self.land.height()
            || entry.x.saturating_add(7) >= self.land.width()
            || !self.standable(r.destination(true))
            || !self.standable(r.destination(false))
            || r.profiles
                .iter()
                .enumerate()
                .any(|(i, p)| !p.valid(false) || (i == 0) != p.weapon.is_none())
        {
            return Err(bad);
        }
        for (first, count) in [(r.convoy, 21), (r.wave, 6)] {
            if first != 0 {
                if u64::from(first) + count - 1 > u64::from(self.last_id) {
                    return Err(bad);
                }
                expected += count;
            }
        }
        if r.convoy != 0 && !r.transferred && self.ucs6_trucks().contains(&None) {
            return Err(bad);
        }
        if expected != u64::from(self.last_id) {
            return Err(bad);
        }
        self.reserve_ucs6_space(0).map_err(|_| bad)?;
        for u in self.units() {
            if u.is_dormant() || u.arena_gun() {
                return Err(bad);
            }
            if let Some(slot) = r.arrival(u.id) {
                let owner = match slot {
                    0 if r.transferred => UCS,
                    0 => TRUCKS,
                    3 => LC,
                    _ => ED,
                };
                if u.player != owner
                    || !matches!(u.role, Role::Vehicle { .. })
                    || u.combat != r.profiles[slot]
                {
                    return Err(bad);
                }
                // Neutral trucks receive only the convoy rally. Arrival
                // within the script's three-cell stop radius clears it.
                if owner == TRUCKS
                    && match u.order() {
                        Order::Idle => u.pos.distance(r.destination(false)) > 3,
                        Order::Rally(to) => to != r.destination(false),
                        _ => true,
                    }
                {
                    return Err(bad);
                }
            } else if u.player == TRUCKS
                || (u.id.get() > r.initial && (u.player != UCS || u.is_outpost()))
            {
                return Err(bad);
            }
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    // The outposts leave two empty rows. After the constructor, only
    // four more cells are available before the two arrivals reserve 27.
    fn crowded() -> World {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        for x in (0..16).step_by(4) {
            for y in [2, 4, 8, 12] {
                let shape = Footprint::decode(if y == 2 { 0xff00 } else { 0xffff }).unwrap();
                w.hostile_outpost(Player((x / 4 % 3) as u8), Pos { x, y }, false, shape)
                    .unwrap();
            }
        }
        let armed = Combat {
            weapon: Some(Weapon::test_gun()),
            ..Combat::STOCK
        };
        let plant = Plan {
            footprint: Footprint::SINGLE,
            combat: Combat::STOCK,
            price: 20,
            ticks: 1,
            demand: 0,
        };
        let kit = ConquestKit {
            plant,
            factory: Plan {
                footprint: Footprint::decode(0xc000).unwrap(),
                demand: 10,
                ..plant
            },
            capacity: 100,
            reach: 8,
            builder: Combat::STOCK,
            vehicle: Product {
                combat: armed,
                price: 25,
                ticks: 10,
            },
        };
        let mut points = [Pos { x: 2, y: 12 }; 50];
        points[6] = Pos { x: 8, y: 5 };
        w.set_ucs6(
            kit,
            [Combat::STOCK, armed, armed, armed],
            points,
            Pos { x: 1, y: 1 },
        )
        .unwrap();
        w
    }

    #[test]
    fn only_scripted_spawns_and_neutral_orders_survive() {
        let mut w = crowded();
        let empty = Pos { x: 0, y: 0 };
        for player in [ED, UCS, LC, TRUCKS] {
            assert_eq!(w.spawn(player, empty), Err(Error::WrongUnitType));
            assert_eq!(w.spawn_factory(player, empty), Err(Error::WrongUnitType));
        }
        w.advance_clock().unwrap();
        w.ucs6_convoy();
        let truck = w.ucs6_trucks()[2].unwrap();
        let before = w.snapshot();
        assert_eq!(
            w.issue(TRUCKS, Command::Stop { unit: truck }),
            Err(Error::WrongUnitType)
        );
        assert_eq!(
            w.issue(
                TRUCKS,
                Command::Move {
                    unit: truck,
                    to: empty
                }
            ),
            Err(Error::WrongUnitType)
        );
        assert_eq!(w.snapshot(), before);
        for bad in [Order::Move(empty), Order::Idle, Order::Rally(empty)] {
            let Role::Vehicle { order, .. } = &mut w.units.get_mut(&truck).unwrap().role else {
                unreachable!()
            };
            *order = bad;
            assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
        }
        let mut w = World::restore(w.land().clone(), &before).unwrap();
        w.ucs6_transfer();
        w.issue(
            UCS,
            Command::Move {
                unit: truck,
                to: empty,
            },
        )
        .unwrap();
        World::restore(w.land().clone(), &w.snapshot()).unwrap();
    }

    #[test]
    fn sites_and_queues_leave_room_for_both_columns() {
        let mut w = crowded();
        let unit = w.constructor_id.unwrap();
        let construct = |building, x, y| Command::Construct {
            unit,
            building,
            at: Pos { x, y },
        };
        w.issue(UCS, construct(Building::PowerPlant, 0, 1)).unwrap();
        w.step().unwrap();
        w.issue(UCS, construct(Building::Factory, 2, 1)).unwrap();
        assert!(w.reserve_ucs6_space(1).is_ok());
        assert_eq!(w.reserve_ucs6_space(2), Err(Error::Occupied));
        w.step().unwrap();
        let factory = w.unit_at(Pos { x: 2, y: 1 }).unwrap().id();
        let before = w.snapshot();
        assert_eq!(
            w.issue(UCS, construct(Building::Factory, 1, 0)),
            Err(Error::Occupied)
        );
        assert_eq!(w.snapshot(), before);
        let build = Command::Produce { unit: factory };
        w.issue(UCS, build).unwrap();
        let full = w.snapshot();
        assert_eq!(w.issue(UCS, build), Err(Error::Occupied));
        assert_eq!(w.snapshot(), full);
        let mut forged = w.clone();
        forged
            .units
            .get_mut(&factory)
            .unwrap()
            .producer_mut()
            .unwrap()
            .1
            .queued += 1;
        forged.accounts[1].production[0].paid += 1;
        forged.credits[1] -= forged.vehicle_cost(factory);
        assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());

        let mut w = World::restore(w.land().clone(), &full).unwrap();
        for _ in 0..10 {
            w.step().unwrap();
        }
        assert_eq!(w.unit(factory).unwrap().production(), Some((0, 0)));
        w.ucs6_convoy();
        assert_eq!(w.ucs6_pending_arrivals(), 6);
        assert_eq!(w.issue(UCS, build), Err(Error::Occupied));
        w.ucs6_transfer();
        w.ucs6_wave();
        assert_eq!(w.ucs6_pending_arrivals(), 0);
        assert!(w.shore_tiles(Pos { x: 8, y: 5 }, 1).is_empty());
        World::restore(w.land().clone(), &w.snapshot()).unwrap();
    }
}
