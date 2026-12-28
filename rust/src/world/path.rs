//! Breadth-first search over the surface. Replan when a step can finish
//! using current occupancy. No cached route or reservation needs saving.
mod room;
use super::{Order, Player, Pos, Role, Unit, World};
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

impl World {
    fn index(&self, pos: Pos) -> usize {
        usize::from(pos.y) * usize::from(self.land.width()) + usize::from(pos.x)
    }

    fn free(&self, pos: Pos, occupied: &[bool]) -> bool {
        self.standable(pos) && !occupied[self.index(pos)]
    }

    /// Components containing selected movers. A diagonal move requires
    /// both intervening tiles to be free, so cardinal steps alone find
    /// exactly the same connected tiles. Moving members can vacate a tile.
    pub(crate) fn movement_regions<T>(
        &self,
        player: Player,
        movers: &BTreeMap<Pos, T>,
    ) -> Vec<Vec<Pos>> {
        let mut blocked = vec![false; self.land.points().len()];
        for unit in self.visible_units(player) {
            if !movers.contains_key(&unit.pos) {
                for p in unit.tiles() {
                    blocked[self.index(p)] = true;
                }
            }
            for at in unit.construction_tiles() {
                blocked[self.index(at)] = true;
            }
        }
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
                    if self.free(next, &blocked) {
                        blocked[self.index(next)] = true;
                        region.push(next);
                    }
                }
            }
            regions.push(region);
        }
        regions
    }

    fn next_step(&self, from: Pos, goals: &[Pos], range: u16, occupied: &[bool]) -> Option<Pos> {
        let reached = |p: Pos| goals.iter().any(|goal| p.distance(*goal) <= range);
        if goals.is_empty() || reached(from) || (range == 0 && occupied[self.index(goals[0])]) {
            return None;
        }
        self.search(from, occupied, reached).map(|(first, _)| first)
    }

    /// Find a route using only occupancy the player can see. Prefer the
    /// mission marker, then the closest reachable unexplored square.
    pub(crate) fn scout(&self, unit: &Unit, marker: Option<Pos>, claimed: &[Pos]) -> Option<Pos> {
        let player = unit.player();
        let occupied = self.known_obstacles(player);
        let available = |at: Pos| !claimed.contains(&at) && !self.explored(player, at);
        if let Some(goal) = marker.filter(|&p| available(p))
            && let Some((_, end)) = self.search(unit.pos, &occupied, |p| p == goal)
        {
            return Some(end);
        }
        self.search(unit.pos, &occupied, available)
            .map(|(_, end)| end)
    }

    fn known_obstacles(&self, player: Player) -> Vec<bool> {
        let mut occupied = vec![false; self.land.points().len()];
        for at in self.visible_units(player).flat_map(Unit::reserved_tiles) {
            occupied[self.index(at)] = true;
        }
        occupied
    }

    // A destination or obstacle under fog cannot influence the route.
    // Commit only one step, checking actual collisions including the two
    // intervening cells of a diagonal and earlier movers' reservations.
    fn clear_step(&self, from: Pos, to: Pos, occupied: &[bool]) -> bool {
        self.free(to, occupied)
            && (from.x == to.x
                || from.y == to.y
                || self.free(Pos { x: from.x, y: to.y }, occupied)
                    && self.free(Pos { x: to.x, y: from.y }, occupied))
    }

    fn search(
        &self,
        from: Pos,
        occupied: &[bool],
        reached: impl Fn(Pos) -> bool,
    ) -> Option<(Pos, Pos)> {
        let mut seen = vec![false; occupied.len()];
        let mut queue = VecDeque::from([(from, from)]);
        while let Some((pos, first)) = queue.pop_front() {
            for (dx, dy) in DIRECTIONS {
                let Some(x) = pos.x.checked_add_signed(dx) else {
                    continue;
                };
                let Some(y) = pos.y.checked_add_signed(dy) else {
                    continue;
                };
                let next = Pos { x, y };
                if !self.free(next, occupied) || seen[self.index(next)] {
                    continue;
                }
                // Neither land nor vehicles allow cutting a corner.
                if dx != 0
                    && dy != 0
                    && (!self.free(Pos { x, y: pos.y }, occupied)
                        || !self.free(Pos { x: pos.x, y }, occupied))
                {
                    continue;
                }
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
        if self.units().all(|unit| unit.order() == Order::Idle) {
            return;
        }
        let width = usize::from(self.land.width());
        let mut occupied = vec![false; width * usize::from(self.land.height())];
        // ED waves screen a base. UCS scripts request the exact marker unless
        // it becomes occupied. Re-evaluate at every step, including reservations.
        let vicinity = self.ed_campaign();
        let rally_range = |unit: &Unit, to: Pos, blocked: &[bool]| {
            if vicinity || blocked[usize::from(to.y) * width + usize::from(to.x)] {
                unit.range().min(4)
            } else {
                0
            }
        };
        for at in self.units().flat_map(Unit::reserved_tiles) {
            occupied[self.index(at)] = true;
        }
        // Reserve the start and end of each move for this whole tick. Smaller
        // IDs get first choice. All chasers see the target's start position.
        let factories = self.factories();
        let docks = self.all_docks();
        let mut views = BTreeMap::new();
        if self.fog_enabled() {
            for unit in self
                .units()
                .filter(|u| u.order() != Order::Idle && u.travel_progress + 1 >= u.travel_ticks())
            {
                views
                    .entry(unit.player.0)
                    .or_insert_with(|| self.known_obstacles(unit.player));
            }
        }
        let mut steps = Vec::new();
        let mut requests = BTreeMap::new();
        for unit in self.units() {
            let order = unit.order();
            if order == Order::Idle {
                continue;
            }
            if let Order::Attack(target) = order
                && unit.reaches_target_from(unit.pos, &self.units[&target])
            {
                // No movement time can be banked while firing.
                if unit.travel_progress != 0 {
                    steps.push((unit.id, unit.pos, 0));
                }
                continue;
            }
            // Progress follows the mover, including while redirecting it.
            // Wait for the minimum step time before paying for a path search.
            let elapsed = unit.travel_progress + 1;
            if elapsed < unit.travel_ticks() {
                steps.push((unit.id, unit.pos, elapsed));
                continue;
            }
            let known = views.get(&unit.player.0).unwrap_or(&occupied);
            let step = match order {
                Order::Idle => continue,
                Order::Harvest(_) if unit.is_carrier() => docks[usize::from(unit.player.0)]
                    .and_then(|d| {
                        let dock = if unit.cargo() == 0 {
                            d.mine
                        } else {
                            d.refinery
                        };
                        if dock.adjacent(unit.pos) {
                            return None;
                        }
                        self.search(unit.pos, known, |p| dock.adjacent(p))
                            .map(|(first, _)| first)
                    }),
                // Search for the closest reachable unloading tile. A blocked
                // factory can't hide another one behind it in the ID list.
                Order::Harvest(_) if unit.cargo() != 0 => {
                    self.next_step(unit.pos, &factories[usize::from(unit.player.0)], 1, known)
                }
                Order::Rally(to) => {
                    self.next_step(unit.pos, &[to], rally_range(unit, to, known), known)
                }
                Order::Move(to) => self
                    .next_step(unit.pos, &[to], 0, known)
                    .or_else(|| self.make_room(unit, to, known, &mut requests)),
                Order::Harvest(to) => self.next_step(unit.pos, &[to], 0, known),
                Order::Attack(target) => {
                    let enemy = &self.units[&target];
                    self.search(unit.pos, known, |p| unit.reaches_target_from(p, enemy))
                        .map(|(first, _)| first)
                }
            };
            if let Some(next) = step.filter(|&p| self.clear_step(unit.pos, p, &occupied)) {
                if unit.pos.x != next.x && unit.pos.y != next.y && elapsed < unit.diagonal_ticks() {
                    steps.push((unit.id, unit.pos, elapsed));
                } else {
                    occupied[self.index(next)] = true;
                    for (&slot, view) in &mut views {
                        if slot == unit.player.0 || self.visible(Player(slot), next) {
                            view[self.index(next)] = true;
                        }
                    }
                    steps.push((unit.id, next, 0));
                }
            } else if unit.travel_progress != 0 {
                steps.push((unit.id, unit.pos, 0));
            }
        }
        self.ask_to_move(requests, &occupied);
        for (id, next, elapsed) in steps {
            let unit = self
                .units
                .get_mut(&id)
                .expect("all movers still present before combat");
            unit.pos = next;
            unit.travel_progress = elapsed;
        }
        let fog = self.fog_enabled();
        for unit in self.units.values_mut() {
            let arrived = match unit.order() {
                Order::Move(to) => unit.pos == to,
                Order::Rally(to) => {
                    let blocked = if fog {
                        views.get(&unit.player.0).map(Vec::as_slice)
                    } else {
                        Some(occupied.as_slice())
                    };
                    unit.pos == to
                        || blocked.is_some_and(|grid| {
                            unit.pos.distance(to) <= rally_range(unit, to, grid)
                        })
                }
                _ => false,
            };
            if arrived
                && let Role::Vehicle { order, .. } | Role::Builder { order, .. } = &mut unit.role
            {
                *order = Order::Idle;
                unit.travel_progress = 0;
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::land::Land;
    use crate::world::Command;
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
