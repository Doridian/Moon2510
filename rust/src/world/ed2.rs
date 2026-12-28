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
