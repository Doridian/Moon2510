//! Find a path on one layer at a time. Replan when a step can finish
//! using current occupancy. No cached route or reservation needs saving.
mod firing;
mod preview;
pub use preview::RoutePreview;
#[cfg(test)]
mod layers;
#[cfg(test)]
mod obstacle_test;
#[cfg(test)]
mod preview_test;
pub(super) mod relief;
mod room;
mod timing;
#[cfg(test)]
mod timing_test;
use super::{Domain, FireObstruction, Order, Player, Pos, Role, Unit, UnitId, World};
use crate::mission::Layer;
use std::collections::{BTreeMap, VecDeque};

// Prefer cardinal steps over diagonals, clockwise within each group.
pub(super) const DIRECTIONS: [(i16, i16); 8] = [
    (0, -1),
    (1, 0),
    (0, 1),
    (-1, 0),
    (1, -1),
    (1, 1),
    (-1, 1),
    (-1, -1),
];

// Air and surface occupancy are independent. Both plan against the same
// start positions, including when aircraft and vehicles chase each other.
#[derive(Default)]
struct Lane {
    occupied: Vec<bool>,
    views: BTreeMap<u8, Vec<bool>>,
    requests: BTreeMap<UnitId, Pos>,
}

impl World {
    pub(super) fn index(&self, pos: Pos) -> usize {
        usize::from(pos.y) * usize::from(self.land.width()) + usize::from(pos.x)
    }

    fn free(&self, domain: Domain, pos: Pos, occupied: &[bool]) -> bool {
        self.traversable(domain, pos) && !occupied[self.index(pos)]
    }

    /// Surface-only construction planners.
    pub(crate) fn movement_regions<T>(
        &self,
        player: Player,
        movers: &BTreeMap<Pos, T>,
    ) -> Vec<Vec<Pos>> {
        self.movement_regions_for(Domain::Ground, player, movers)
    }

    /// Components containing selected movers. A diagonal move requires
    /// both intervening tiles to be free, so cardinal steps alone find
    /// exactly the same connected tiles. Moving members can vacate a tile.
    pub(crate) fn movement_regions_for<T>(
        &self,
        domain: Domain,
        player: Player,
        movers: &BTreeMap<Pos, T>,
    ) -> Vec<Vec<Pos>> {
        self.formation_regions(domain, player, movers, None)
    }

    pub(crate) fn formation_regions<T>(
        &self,
        domain: Domain,
        player: Player,
        movers: &BTreeMap<Pos, T>,
        sight: Option<&World>,
    ) -> Vec<Vec<Pos>> {
        let mut blocked = self.obstacle_cells(
            player,
            domain.layer(),
            domain == Domain::Air,
            |at| movers.contains_key(&at),
            sight,
        );
        let blind = sight.filter(|_| domain.layer() == Layer::Surface && domain != Domain::Air);
        let mut regions = Vec::new();
        for &at in movers.keys() {
            if blocked[self.index(at)] {
                continue;
            }
            blocked[self.index(at)] = true;
            let mut region = vec![at];
            let mut cursor = 0;
            while cursor < region.len() {
                let pos = region[cursor];
                cursor += 1;
                for &(dx, dy) in &DIRECTIONS[..4] {
                    let (Some(x), Some(y)) =
                        (pos.x.checked_add_signed(dx), pos.y.checked_add_signed(dy))
                    else {
                        continue;
                    };
                    let next = Pos { x, y };
                    if (blind.is_some_and(|w| w.unknown_ground(player, next))
                        || self.traversable(domain, next))
                        && !blocked[self.index(next)]
                    {
                        blocked[self.index(next)] = true;
                        region.push(next);
                    }
                }
            }
            regions.push(region);
        }
        regions
    }

    fn next_step(&self, unit: &Unit, goals: &[Pos], range: u16, occupied: &[bool]) -> Option<Pos> {
        let reached = |p: Pos| goals.iter().any(|goal| p.distance(*goal) <= range);
        if goals.is_empty() || reached(unit.pos) || (range == 0 && occupied[self.index(goals[0])]) {
            return None;
        }
        self.travel_search(unit, occupied, reached)
            .map(|(first, _)| first)
    }

    /// A detour can briefly leave weapon range. Replacing the move with
    /// an attack there would send the bot back to the blocked position.
    pub(crate) fn approaching_post(&self, actor: &Unit, target: &Unit, to: Pos) -> bool {
        let player = actor.player();
        self.traces_surface(actor, target)
            && actor.firing_gap(target) > 0
            && target.tiles().all(|at| self.visible(player, at))
            && self.clear_post(actor, target, to)
            && self.known_route(player, actor.id, to).is_some()
    }

    fn clear_post(&self, actor: &Unit, target: &Unit, at: Pos) -> bool {
        let end = target.closest_tile(at);
        actor.reaches_target_from(at, target)
            && self.visible_lane(actor.player(), at, end)
            && self.first_contact(actor, at, end).is_none()
    }

    /// A friendly may move away next tick, so only sidestep it. For a
    /// ridge, search the explored ground for a reachable firing position.
    pub(crate) fn firing_post(
        &self,
        actor: &Unit,
        target: &Unit,
        obstruction: FireObstruction,
        claimed: &[Pos],
    ) -> Option<Pos> {
        let player = actor.player();
        if !self.can_attack_move(actor.id) || self.unknown_ground(player, actor.pos) {
            return None;
        }
        let mut occupied =
            self.obstacle_cells(player, Layer::Surface, false, |_| false, Some(self));
        self.block_unknown_surface(player, &mut occupied);
        // fire_obstruction has already established full target visibility.
        // Each prospective firing line still requires its own live sight.
        let clear = |at| !claimed.contains(&at) && self.clear_post(actor, target, at);
        match obstruction {
            FireObstruction::Friendly(_) => self
                .neighbours(actor.domain(), actor.pos, &occupied)
                .find(|&at| clear(at)),
            FireObstruction::Terrain(_) => self
                .travel_search(actor, &occupied, clear)
                .map(|(_, end)| end),
        }
    }

    /// Both legs must be reachable through explored ground. Paths
    /// are reversible, so a worker that can reach both the deposit and
    /// a factory perimeter can also carry the load back from the deposit.
    pub(crate) fn ore_route(&self, worker: &Unit, docks: &[Pos]) -> Option<Pos> {
        let player = worker.player();
        if self.unknown_ground(player, worker.pos) {
            return None;
        }
        let ore = |at| self.visible(player, at) && self.resources(at) > 0 && self.standable(at);
        let dock = |at: Pos| docks.iter().any(|&p| at.distance(p) <= 1);
        let mut blocked = self.obstacle_cells(player, Layer::Surface, false, |_| false, Some(self));
        self.block_unknown_surface(player, &mut blocked);
        if !dock(worker.pos) {
            self.travel_search(worker, &blocked, dock)?;
        }
        if ore(worker.pos) {
            return Some(worker.pos);
        }
        self.travel_search(worker, &blocked, ore).map(|(_, at)| at)
    }

    /// Find a route using only occupancy the player can see. Prefer the
    /// mission marker, then the closest reachable unexplored square.
    pub(crate) fn scout(&self, unit: &Unit, marker: Option<Pos>, claimed: &[Pos]) -> Option<Pos> {
        let player = unit.player();
        let layer = unit.layer();
        let occupied = self.known_obstacles(player, layer, unit.is_aircraft(), |_| false);
        let available = |at: Pos| !claimed.contains(&at) && !self.explored_on(player, layer, at);
        if let Some(goal) = marker.filter(|&p| available(p))
            && let Some((_, end)) = self.search(unit.domain(), unit.pos, &occupied, |p| p == goal)
        {
            return Some(end);
        }
        self.search(unit.domain(), unit.pos, &occupied, available)
            .map(|(_, end)| end)
    }

    // The upper pad blocks movement until the gate opens. Path planners
    // in fog may use only the sites known to the moving player.
    fn mark_shaft(&self, occupied: &mut [bool], layer: Layer, viewer: Option<Player>) {
        if layer == Layer::Surface
            && let Some(at) = self.shaft_site()
            && viewer.is_none_or(|p| p == Player(1) || self.visible(p, at))
        {
            occupied[self.index(at)] = true;
        }
    }

    fn known_obstacles(
        &self,
        player: Player,
        layer: Layer,
        air: bool,
        vacating: impl Fn(Pos) -> bool,
    ) -> Vec<bool> {
        self.obstacle_cells(player, layer, air, vacating, None)
    }

    fn obstacle_cells(
        &self,
        player: Player,
        layer: Layer,
        air: bool,
        vacating: impl Fn(Pos) -> bool,
        sight: Option<&World>,
    ) -> Vec<bool> {
        let mut occupied = vec![false; self.land.points().len()];
        if !air {
            self.mark_shaft(&mut occupied, layer, Some(player));
        }
        for unit in self
            .units()
            .filter(|u| u.layer == layer && u.airborne() == air)
        {
            let leaving = vacating(unit.pos);
            for at in self.known_reservations(player, unit) {
                // A visible corner identifies the building, but planning
                // must not outline the rest of its footprint in fog.
                if unit.player != player && sight.is_some_and(|w| !w.visible_on(player, layer, at))
                {
                    continue;
                }
                if !leaving || !unit.occupies(at) {
                    occupied[self.index(at)] = true;
                }
            }
        }
        occupied
    }

    // A destination or obstacle under fog cannot influence the route.
    // Commit only one step, checking actual collisions including the two
    // intervening cells of a diagonal and earlier movers' reservations.
    fn clear_step(&self, domain: Domain, from: Pos, to: Pos, occupied: &[bool]) -> bool {
        self.free(domain, to, occupied)
            && (from.x == to.x
                || from.y == to.y
                || self.free(domain, Pos { x: from.x, y: to.y }, occupied)
                    && self.free(domain, Pos { x: to.x, y: from.y }, occupied))
    }

    fn neighbours<'a>(
        &'a self,
        domain: Domain,
        pos: Pos,
        occupied: &'a [bool],
    ) -> impl Iterator<Item = Pos> + 'a {
        DIRECTIONS.into_iter().filter_map(move |(dx, dy)| {
            let next = Pos {
                x: pos.x.checked_add_signed(dx)?,
                y: pos.y.checked_add_signed(dy)?,
            };
            self.clear_step(domain, pos, next, occupied).then_some(next)
        })
    }

    fn search(
        &self,
        domain: Domain,
        from: Pos,
        occupied: &[bool],
        reached: impl Fn(Pos) -> bool,
    ) -> Option<(Pos, Pos)> {
        self.search_with_steps(domain, from, occupied, reached, |_, _| {})
    }

    fn search_with_steps(
        &self,
        domain: Domain,
        from: Pos,
        occupied: &[bool],
        reached: impl Fn(Pos) -> bool,
        mut record: impl FnMut(Pos, Pos),
    ) -> Option<(Pos, Pos)> {
        let mut seen = vec![false; occupied.len()];
        let mut queue = VecDeque::from([(from, from)]);
        while let Some((pos, first)) = queue.pop_front() {
            for next in self.neighbours(domain, pos, occupied) {
                if seen[self.index(next)] {
                    continue;
                }
                record(pos, next);
                let first = if pos == from { next } else { first };
                if reached(next) {
                    return Some((first, next));
                }
                seen[self.index(next)] = true;
                queue.push_back((next, first));
            }
        }
        None
    }

    pub(super) fn move_units(&mut self) {
        self.tick_flight();
        // Resolve both layers before any gate transfer. A vehicle
        // crossing between them gets one movement step per tick.
        for layer in [Layer::Surface, Layer::Tunnel] {
            if self
                .units()
                .any(|u| u.layer() == layer && u.order() != Order::Idle)
            {
                self.move_layer(layer);
            }
        }
        self.use_gates();
        self.tick_lc4();
    }

    pub(super) fn attack_position(&self, unit: &Unit, p: Pos, enemy: &Unit) -> bool {
        if self.lc4_can_capture(unit, enemy.id)
            || self.tutorial_ed2() && unit.weapon_damage().is_none()
        {
            enemy.tiles().any(|at| p.distance(at) == 1)
        } else {
            unit.reaches_target_from(p, enemy)
        }
    }

    fn move_layer(&mut self, layer: Layer) {
        if self.lc10() && layer == Layer::Surface {
            self.prepare_assault();
        }
        let width = usize::from(self.land.width());
        let mut lanes = [Lane::default(), Lane::default()];
        let size = self.land.points().len();
        lanes[0].occupied.resize(size, false);
        self.mark_shaft(&mut lanes[0].occupied, layer, None);
        // ED waves screen a base. UCS scripts request the exact marker unless
        // it becomes occupied. Re-evaluate at every step, including reservations.
        let vicinity = self.ed_campaign();
        let rescue = self.ucs6();
        let last = self.last_id;
        let rally_range =
            |unit: &Unit, to: Pos, blocked: &[bool], raid: Option<&super::lc4::Lc4>| {
                if raid.is_some_and(|r| r.marker(unit.id, last).is_some()) {
                    return 1;
                }
                // A convoy stops within three tiles on each axis. Even at
                // the corners its script distance is 3 + floor(3/2) < 5.
                if rescue && unit.player == super::Player(3) {
                    return 3;
                }
                if vicinity || blocked[usize::from(to.y) * width + usize::from(to.x)] {
                    unit.range().min(4)
                } else {
                    0
                }
            };
        for u in self.units().filter(|u| u.layer() == layer) {
            let occupied = &mut lanes[usize::from(u.airborne())].occupied;
            if occupied.is_empty() {
                occupied.resize(size, false);
            }
            for at in u.reserved_tiles() {
                occupied[self.index(at)] = true;
            }
        }
        // Reserve the start and end of each move for this whole tick. Smaller
        // IDs get first choice. All chasers see the target's start position.
        let factories = self.factories();
        let docks = self.all_docks();
        // Offline units still occupy their tiles. Freeze the entire order,
        // including arrival at a waypoint already in range.
        let active = |u: &Unit| u.layer() == layer && !u.electronics_offline();
        if self.fog_enabled() {
            for unit in self.units().filter(|u| {
                active(u) && u.order() != Order::Idle && u.travel_progress + 1 >= self.step_ticks(u)
            }) {
                lanes[usize::from(unit.airborne())]
                    .views
                    .entry(unit.player.0)
                    .or_insert_with(|| {
                        self.known_obstacles(unit.player, layer, unit.airborne(), |_| false)
                    });
            }
        }
        let mut steps = Vec::new();
        for unit in self.units().filter(|u| active(u)) {
            let order = unit.order();
            if order == Order::Idle
                || unit.is_aircraft() && !unit.in_flight()
                || self.ed_transfers.contains_key(&unit.id)
            {
                continue;
            }
            if matches!(order, Order::Enter(to) if unit.pos == to)
                || matches!(order, Order::AttackMove(to) if unit.pos == to)
                || matches!(order, Order::AttackMove(_) | Order::Patrol { .. })
                    && self.advance_target(unit).is_some()
                || matches!(order, Order::Attack(target) if self.attack_position(unit,unit.pos,&self.units[&target]))
            {
                // Waiting on a gate or firing cannot bank movement time.
                if unit.travel_progress != 0 {
                    steps.push((unit.id, unit.pos, 0));
                }
                continue;
            }
            // Progress follows the mover, including while redirecting it.
            // Wait for the minimum step time before paying for a path search.
            let elapsed = unit.travel_progress + 1;
            if elapsed < self.step_ticks(unit) {
                steps.push((unit.id, unit.pos, elapsed));
                continue;
            }
            let Lane {
                occupied,
                views,
                requests,
            } = &mut lanes[usize::from(unit.airborne())];
            let known = views.get(&unit.player.0).unwrap_or(occupied);
            let mut movement = |to| {
                self.next_step(unit, &[to], 0, known)
                    .or_else(|| self.make_room(unit, to, known, requests))
            };
            let step = match order {
                Order::Idle => continue,
                Order::Harvest(at) if unit.is_carrier() && !self.tutorial_ucs() => docks
                    [usize::from(unit.player.0)]
                .iter()
                .find(|d| d.mine.at == at)
                .and_then(|d| {
                    let dock = if unit.cargo() == 0 {
                        d.mine
                    } else {
                        d.refinery
                    };
                    if dock.adjacent(unit.pos) {
                        return None;
                    }
                    self.travel_search(unit, known, |p| dock.adjacent(p))
                        .map(|(first, _)| first)
                }),
                // Search for the closest reachable unloading tile. A blocked
                // factory can't hide another one behind it in the ID list.
                Order::Harvest(_) if unit.cargo() != 0 => {
                    self.next_step(unit, &factories[usize::from(unit.player.0)], 1, known)
                }
                Order::Rally(to) if self.lc10() && unit.domain() == Domain::Ground => {
                    self.assault_step(unit, to, known)
                }
                Order::Rally(to) => self.next_step(
                    unit,
                    &[to],
                    rally_range(unit, to, known, self.raid.as_ref()),
                    known,
                ),
                Order::Move(to)
                | Order::AttackMove(to)
                | Order::Patrol { to, .. }
                | Order::Enter(to) => movement(to),
                Order::Route(route) => movement(route.destination()),
                Order::Harvest(to) => self.next_step(unit, &[to], 0, known),
                Order::Attack(target) => {
                    let enemy = &self.units[&target];
                    self.travel_search(unit, known, |p| self.attack_position(unit, p, enemy))
                        .map(|(first, _)| first)
                }
            };
            if let Some(next) =
                step.filter(|&p| self.clear_step(unit.domain(), unit.pos, p, occupied))
            {
                if unit.pos.x != next.x
                    && unit.pos.y != next.y
                    && elapsed < self.diagonal_ticks(unit)
                {
                    steps.push((unit.id, unit.pos, elapsed));
                } else {
                    occupied[self.index(next)] = true;
                    for (&slot, view) in views {
                        if slot == unit.player.0 || self.visible_on(Player(slot), layer, next) {
                            view[self.index(next)] = true;
                        }
                    }
                    steps.push((unit.id, next, 0));
                }
            } else if unit.travel_progress != 0 {
                steps.push((unit.id, unit.pos, 0));
            }
        }
        for lane in &mut lanes {
            self.ask_to_move(std::mem::take(&mut lane.requests), &lane.occupied);
        }
        for (id, next, elapsed) in steps {
            let unit = self
                .units
                .get_mut(&id)
                .expect("all movers still present before combat");
            unit.pos = next;
            unit.travel_progress = elapsed;
        }
        let fog = self.fog_enabled();
        let route = self.ucs5_route();
        for unit in self.units.values_mut().filter(|u| active(u)) {
            let arrived = match unit.order() {
                Order::Route(route) => unit.pos == route.destination(),
                Order::Move(to) | Order::Patrol { to, .. } => unit.pos == to,
                Order::Rally(to) => {
                    let Lane {
                        views, occupied, ..
                    } = &lanes[usize::from(unit.airborne())];
                    let blocked = if fog {
                        views.get(&unit.player.0).map(Vec::as_slice)
                    } else {
                        Some(occupied.as_slice())
                    };
                    unit.pos == to
                        || blocked.is_some_and(|grid| {
                            unit.pos.distance(to) <= rally_range(unit, to, grid, self.raid.as_ref())
                        })
                }
                _ => false,
            };
            if arrived
                && let Role::Vehicle { order, .. } | Role::Builder { order, .. } = &mut unit.role
            {
                // Reverse patrols on arrival, before this tick can be saved.
                // A replacement order, including Stop, cancels the route.
                *order = match (unit.player, *order, route) {
                    (_, Order::Route(route), _) => route.arrived(),
                    (_, Order::Patrol { to, back }, _) => Order::Patrol { to: back, back: to },
                    (Player(0), Order::Rally(p), Some((via, to))) if p == via => Order::Rally(to),
                    _ => Order::Idle,
                };
                unit.travel_progress = 0;
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::land::Land;
    use crate::skirmish::formation;
    use crate::world::{Building, Command, tests::builder_recipe};

    #[test]
    fn seeing_a_builder_does_not_disclose_a_hidden_site_to_formations_or_routes() {
        let (us, them) = (Player(0), Player(1));
        let mut w = World::new(Land::flat(32, 16).unwrap(), 12);
        let builder = w.spawn(us, Pos { x: 1, y: 6 }).unwrap();
        let enemy = w.spawn(them, Pos { x: 15, y: 5 }).unwrap();
        let mut recipe = builder_recipe();
        recipe.buildings[Building::Mine as usize].ticks = 30;
        w.set_builders(recipe).unwrap();
        w.enable_fog().unwrap();
        let factory = Pos { x: 1, y: 5 };
        for (building, at) in [
            (Building::PowerPlant, Pos { x: 2, y: 6 }),
            (Building::Factory, factory),
        ] {
            w.issue(
                us,
                Command::Construct {
                    unit: builder,
                    building,
                    at,
                },
            )
            .unwrap();
            for _ in 0..w.construction_ticks(building).unwrap() {
                w.step().unwrap();
            }
        }
        let unit = w.unit_at(factory).unwrap().id();
        w.issue(us, Command::Produce { unit }).unwrap();
        for _ in 0..w.vehicle_ticks(unit) {
            w.step().unwrap();
        }
        let start = Pos { x: 1, y: 4 };
        let unit = w.unit_at(start).unwrap().id();
        let to = Pos { x: 16, y: 5 };
        let preview = |world: &World| formation(world, us, &[builder, unit], Pos { x: 16, y: 6 });
        let orders = preview(&w);
        assert!(orders.contains(&Command::Move { unit, to }));
        assert!(w.visible_unit(us, w.unit(enemy).unwrap()));
        assert!(!w.explored(us, to));
        let mut clear = w.clone();
        w.issue(
            them,
            Command::Construct {
                unit: enemy,
                building: Building::Mine,
                at: to,
            },
        )
        .unwrap();
        assert_eq!(preview(&w), orders);
        for world in [&mut w, &mut clear] {
            world.issue(us, Command::Move { unit, to }).unwrap();
        }
        while !w.visible(us, to) {
            w.step().unwrap();
            clear.step().unwrap();
            assert_eq!(w.unit(unit).unwrap().pos(), clear.unit(unit).unwrap().pos());
            assert!(w.tick() < 20);
        }
        // The revealed reservation blocks the exact destination immediately.
        let at = w.unit(unit).unwrap().pos();
        assert_ne!(at, start);
        w.step().unwrap();
        clear.step().unwrap();
        assert_eq!(w.unit(unit).unwrap().pos(), at);
        assert_ne!(clear.unit(unit).unwrap().pos(), at);
    }

    #[test]
    fn only_visible_tiles_of_an_unfinished_foundation_block_a_foreign_route() {
        let (us, them) = (Player(0), Player(1));
        let mut w = World::new(Land::flat(32, 16).unwrap(), 12);
        w.spawn(us, Pos { x: 1, y: 4 }).unwrap();
        let unit = w.spawn(them, Pos { x: 11, y: 4 }).unwrap();
        let mut recipe = builder_recipe();
        recipe.buildings[Building::Mine as usize].footprint =
            crate::mesh::Footprint::decode(0xc000).unwrap();
        w.set_builders(recipe).unwrap();
        w.enable_fog().unwrap();
        let at = Pos { x: 11, y: 5 };
        let hidden = Pos { x: 12, y: 5 };
        w.issue(
            them,
            Command::Construct {
                unit,
                building: Building::Mine,
                at,
            },
        )
        .unwrap();
        assert!(w.visible(us, at) && !w.visible(us, hidden));
        let blocked = |player| {
            let known = w.known_obstacles(player, Layer::Surface, false, |_| false);
            [at, hidden].map(|p| known[w.index(p)])
        };
        assert_eq!(blocked(us), [true, false]);
        assert_eq!(blocked(them), [true, true]);
        let builder = w.unit_at(Pos { x: 1, y: 4 }).unwrap().id();
        let from = Pos { x: 12, y: 6 };
        assert!(w.can_place_from(builder, from, Building::Factory, hidden));
        assert!(!w.can_place_from(builder, from, Building::Factory, at));
    }

    #[test]
    fn a_hidden_builder_still_reserves_visible_cells_for_both_teammates() {
        let (us, them, ally) = (Player(0), Player(1), Player(2));
        let mut w = World::new(Land::flat(32, 16).unwrap(), 12);
        let builder = w.spawn(us, Pos { x: 3, y: 7 }).unwrap();
        let constructor = Pos { x: 9, y: 9 };
        let enemy = w.spawn(them, constructor).unwrap();
        let teammate = w.spawn(ally, Pos { x: 26, y: 14 }).unwrap();
        let mut recipe = builder_recipe();
        recipe.buildings[Building::Mine as usize].footprint =
            crate::mesh::Footprint::decode(0xf000_0077).unwrap();
        w.set_builders(recipe).unwrap();
        w.set_teams(&[0, 1, 0]).unwrap();
        w.enable_fog().unwrap();

        // The two 3x2 sites overlap at x=6. Our sight stops at x=7
        // on these rows, leaving the other anchor and builder hidden.
        let ours = Pos { x: 6, y: 9 };
        let wing = Pos { x: 7, y: 9 };
        let anchor = Pos { x: 8, y: 9 };
        assert!(w.can_place(builder, Building::Mine, ours));
        w.issue(
            them,
            Command::Construct {
                unit: enemy,
                building: Building::Mine,
                at: anchor,
            },
        )
        .unwrap();
        w.step().unwrap();
        let restored = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        for world in [&w, &restored] {
            assert!(!world.can_place(builder, Building::Mine, ours));
            for (viewer, unit) in [(us, builder), (ally, teammate)] {
                assert!(!world.visible_unit(viewer, world.unit(enemy).unwrap()));
                let known = world.known_obstacles(viewer, Layer::Surface, false, |_| false);
                let cells = [ours, wing, anchor, constructor];
                assert_eq!(
                    cells.map(|p| world.visible(viewer, p)),
                    [true, true, false, false]
                );
                assert_eq!(
                    cells.map(|p| known[world.index(p)]),
                    [true, true, false, false]
                );
                let from = Pos { x: 8, y: 10 };
                assert!(!world.can_place_from(unit, from, Building::Factory, wing));
                assert!(world.can_place_from(unit, from, Building::Factory, anchor));
                assert!(world.can_place_from(unit, from, Building::Factory, constructor));
            }
        }
    }

    #[test]
    fn a_hidden_factory_does_not_stop_a_column_at_its_spawn() {
        let target = Pos { x: 59, y: 8 };
        let start = Pos { x: 3, y: 8 };
        let setup = |enemy| {
            let mut w = World::new(Land::flat(64, 16).unwrap(), 55);
            let id = w.spawn(Player(0), start).unwrap();
            w.spawn_factory(Player(1), enemy).unwrap();
            w.enable_fog().unwrap();
            w.issue(
                Player(0),
                Command::Move {
                    unit: id,
                    to: target,
                },
            )
            .unwrap();
            (w, id)
        };
        let (mut w, id) = setup(target);
        let (mut other, _) = setup(Pos { x: 60, y: 14 });
        assert!(!w.visible(Player(0), target));
        while !w.visible(Player(0), target) {
            w.step().unwrap();
            other.step().unwrap();
            assert_eq!(w.unit(id).unwrap().pos(), other.unit(id).unwrap().pos());
            assert!(w.tick() < 64);
        }
        let at = w.unit(id).unwrap().pos();
        assert_ne!(at, start);
        assert_ne!(at, target);
        for _ in 0..10 {
            w.step().unwrap();
            assert_eq!(w.unit(id).unwrap().pos(), at);
        }
    }
}
