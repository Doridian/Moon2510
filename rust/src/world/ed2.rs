//! Second ED mission. The reinforcement marker is offshore. Search
//! through water, but only place vehicles on free, standable tiles.
use super::*;
use std::collections::VecDeque;

impl World {
    pub fn ed2(&self) -> bool {
        self.scenario == Scenario::Ed2
    }

    pub fn ed_campaign(&self) -> bool {
        self.ed1()
            || self.ed2()
            || self.ed3()
            || self.ed4()
            || self.ed5()
            || self.ed6()
            || self.ed7()
            || self.ed8()
            || self.ed9()
            || self.ed10()
    }

    pub(crate) fn set_ed2(
        &mut self,
        recipe: Recipe,
        profiles: [Combat; 3],
        builder: UnitId,
    ) -> Result<(), Error> {
        if !Self::ed2_profiles(profiles) {
            return Err(Error::InvalidProfile);
        }
        self.start_ed_construction(recipe, builder)?;
        self.scenario = Scenario::Ed2;
        self.reinforcements = Some(profiles);
        self.finish_ed_setup()
    }

    pub(super) fn start_ed_construction(
        &mut self,
        recipe: Recipe,
        builder: UnitId,
    ) -> Result<(), Error> {
        if self.tick != 0
            || self.scenario != Scenario::Skirmish
            || self.participants != 3
            || builder.get() != self.last_id
        {
            return Err(Error::InvalidProfile);
        }
        self.enable_constructor(recipe, builder)
    }

    pub(super) fn enable_constructor(
        &mut self,
        recipe: Recipe,
        builder: UnitId,
    ) -> Result<(), Error> {
        if self.recipe.is_some() || !recipe.valid() {
            return Err(Error::InvalidProfile);
        }
        // A skirmish Harvest names a deposit. ED orders must name a mine
        // and belong to a carrier, whose role is assigned during setup.
        if self.units().any(|u| matches!(u.order(), Order::Harvest(_))) {
            return Err(Error::WrongUnitType);
        }
        // Initial soldiers all precede the constructor, so later vehicles
        // can be reconciled with production ledgers after the builder dies.
        let unit = self.units.get_mut(&builder).ok_or(Error::UnknownUnit)?;
        if unit.player != Player(1)
            || unit.combat.weapon.is_some()
            || !matches!(
                unit.role,
                Role::Vehicle {
                    kind: VehicleKind::Arena | VehicleKind::Profiled,
                    order: Order::Idle,
                    ..
                }
            )
        {
            return Err(Error::WrongUnitType);
        }
        unit.role = Role::Builder {
            order: Order::Idle,
            site: None,
        };
        self.constructor_id = Some(builder);
        self.recipe = Some(recipe);
        Ok(())
    }

    pub(super) fn finish_ed_setup(&mut self) -> Result<(), Error> {
        self.credits[0] = self.starting_credits(0);
        self.credits[1] = self.starting_credits(1);
        self.start_exploration(false)?;
        self.validate_construction(0)
    }

    pub(super) fn ed2_profiles(profiles: [Combat; 3]) -> bool {
        profiles
            .iter()
            .all(|p| p.valid(false) && p.weapon.is_some())
    }

    pub(super) fn validate_ed2_air(&self) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let builder = self.constructor_id.ok_or(bad)?;
        let profiles = self.reinforcements.ok_or(bad)?;
        let first = crate::objective::Ed2::WAVE_INTERVAL;
        for u in self.units() {
            let mut gun = AirWeapon::None;
            let aircraft = if u.player == Player(0) && !u.is_outpost() {
                if u.id < builder {
                    // All UCS vehicles already on the map are unarmed supply planes.
                    if u.combat.weapon.is_some() {
                        return Err(bad);
                    }
                    true
                } else {
                    // Production may interleave with waves, so use the distinct
                    // combat profile, never an offset from the last issued ID.
                    if self.tick < first
                        || !profiles.contains(&u.combat)
                        || u.minimum_flight_ticks() > self.tick - first + 1
                    {
                        return Err(bad);
                    }
                    u.combat == profiles[2]
                }
            } else {
                if u.player == Player(1) && u.id > builder && u.combat.weapon.is_some() {
                    gun = self.factory_gun(AirWeapon::None);
                }
                false
            };
            if u.is_aircraft() != aircraft || u.air.weapon != gun {
                return Err(bad);
            }
        }
        Ok(())
    }

    // PartAi::put_on_map_near (src/aibuild.cpp). One traversal yields
    // the same free places as restarting after each successful placement.
    pub(crate) fn shore_tiles(&self, entry: Pos, count: usize) -> Vec<Pos> {
        self.surface_arrivals(entry, count, Domain::Ground)
    }

    pub(super) fn surface_arrivals(&self, entry: Pos, count: usize, domain: Domain) -> Vec<Pos> {
        const DIRECTIONS: [(i16, i16); 8] = [
            (1, 0),
            (-1, 0),
            (0, 1),
            (0, -1),
            (1, 1),
            (-1, 1),
            (1, -1),
            (-1, -1),
        ];
        let (width, height) = (self.land.width(), self.land.height());
        if count == 0 || entry.x >= width || entry.y >= height {
            return Vec::new();
        }
        let index = |p: Pos| usize::from(p.y) * usize::from(width) + usize::from(p.x);
        let mut occupied = vec![false; self.land.points().len()];
        for at in self
            .units()
            .filter(|u| {
                u.layer == Layer::Surface
                    && !(matches!(domain, Domain::Ship { .. }) && u.airborne())
            })
            .flat_map(Unit::reserved_tiles)
        {
            occupied[index(at)] = true;
        }
        let mut seen = vec![false; occupied.len()];
        seen[index(entry)] = true;
        let mut queue = VecDeque::from([entry]);
        let mut places = Vec::new();
        while let Some(p) = queue.pop_front() {
            if self.traversable(domain, p) && !occupied[index(p)] {
                places.push(p);
                if places.len() == count {
                    break;
                }
            }
            for (dx, dy) in DIRECTIONS {
                let (Some(x), Some(y)) = (p.x.checked_add_signed(dx), p.y.checked_add_signed(dy))
                else {
                    continue;
                };
                let next = Pos { x, y };
                if x < width && y < height && !std::mem::replace(&mut seen[index(next)], true) {
                    queue.push_back(next);
                }
            }
        }
        places
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn only_paid_dual_mount_can_attack_the_airborne_wave() {
        let ed = Player(1);
        let ucs = Player(0);
        let mut w = World::new(crate::land::Land::flat(16, 16).unwrap(), 12);
        w.outpost(Pos { x: 1, y: 1 }, false, crate::mesh::Footprint::SINGLE)
            .unwrap();
        let r = crate::world::tests::builder_recipe();
        let tank = w.spawn(ed, Pos { x: 4, y: 6 }).unwrap();
        w.set_initial_profile(tank, r.vehicle.combat, 100).unwrap();
        let builder = w.spawn(ed, Pos { x: 6, y: 6 }).unwrap();
        let mut gunship = r.vehicle;
        gunship.combat.travel = Travel::Vehicle { straight: 7 };
        w.set_ed2(
            r,
            [r.vehicle.combat, r.vehicle.combat, gunship.combat],
            builder,
        )
        .unwrap();
        let mut product = gunship;
        product.price = 721;
        product.ticks = 8;
        w.select_factory_design([9 << 16, (13 << 16) + 1], product, true)
            .unwrap();
        for (building, x) in [(Building::PowerPlant, 5), (Building::Factory, 7)] {
            w.issue(
                ed,
                Command::Construct {
                    unit: builder,
                    at: Pos { x, y: 6 },
                    building,
                },
            )
            .unwrap();
            w.step().unwrap();
            w.step().unwrap();
        }
        let factory = w.units().find(|u| u.is_factory()).unwrap().id();
        w.issue(ed, Command::Produce { unit: factory }).unwrap();
        for _ in 0..product.ticks {
            w.step().unwrap();
        }
        let dual = w.units().last().unwrap().id();
        let at = w.unit(dual).unwrap().pos();
        assert_eq!(w.unit(dual).unwrap().air.weapon, AirWeapon::Shared);
        while w.tick() + 1 < crate::objective::Ed2::WAVE_INTERVAL {
            w.advance_clock().unwrap();
        }
        w.send_wave(at, Pos { x: 1, y: 12 }, &[2]);
        let plane = w.units().last().unwrap().id();
        let restore = |w: &World| World::restore(w.land().clone(), &w.snapshot());
        assert!(restore(&w).is_err()); // wave cannot predate the first timer
        w.step().unwrap();
        let mut w = restore(&w).unwrap();
        for flight in [None, Some(Flight::new(true)), Some(Flight::cruising())] {
            let mut bad = w.clone();
            bad.units.get_mut(&plane).unwrap().flight = flight;
            assert!(restore(&bad).is_err());
        }
        for (id, weapon) in [
            (dual, AirWeapon::None),
            (tank, AirWeapon::Shared),
            (plane, AirWeapon::Shared),
        ] {
            let mut bad = w.clone();
            bad.units.get_mut(&id).unwrap().air.weapon = weapon;
            assert!(restore(&bad).is_err());
        }
        for _ in 1..9 {
            w.step().unwrap();
        }
        let mut w = restore(&w).unwrap();
        assert!(w.unit(plane).unwrap().in_flight());
        assert!(
            w.issue(
                ed,
                Command::Attack {
                    unit: tank,
                    target: plane
                }
            )
            .is_err()
        );
        w.issue(
            ed,
            Command::Attack {
                unit: dual,
                target: plane,
            },
        )
        .unwrap();
        w.issue(
            ucs,
            Command::Attack {
                unit: plane,
                target: dual,
            },
        )
        .unwrap();
        w.step().unwrap();
        for id in [dual, plane] {
            let u = w.unit(id).unwrap();
            assert!(u.hp() < u.max_hp());
        }
        assert_eq!(restore(&w).unwrap().snapshot(), w.snapshot());
    }
}
