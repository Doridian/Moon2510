//! Breadth-first search over the surface, one tile per tick. Replan from the
//! current occupancy each tick so there is no cached route to invalidate or save.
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
                blocked[self.index(unit.pos)] = true;
            }
            if let Some((_, at, _)) = unit.construction() {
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
        let mut occupied = vec![false; self.land.points().len()];
        for other in self.visible_units(player) {
            occupied[self.index(other.pos)] = true;
            if let Some((_, at, _)) = other.construction() {
                occupied[self.index(at)] = true;
            }
        }
        let available = |at: Pos| !claimed.contains(&at) && !self.explored(player, at);
        if let Some(goal) = marker.filter(|&p| available(p))
            && let Some((_, end)) = self.search(unit.pos, &occupied, |p| p == goal)
        {
            return Some(end);
        }
        self.search(unit.pos, &occupied, available)
            .map(|(_, end)| end)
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
        for unit in self.units() {
            occupied[self.index(unit.pos)] = true;
            if let Some((_, site, _)) = unit.construction() {
                occupied[self.index(site)] = true;
            }
        }
        // Reserve the start and end of each move for this whole tick. Smaller
        // IDs get first choice. All chasers see the target's start position.
        let factories = self.factories();
        let docks = self.all_docks();
        let mut steps = Vec::new();
        for unit in self.units() {
            let step = match unit.order() {
                Order::Idle => continue,
                Order::Harvest(_) if unit.is_carrier() => docks[usize::from(unit.player.0)]
                    .and_then(|d| {
                        let dock = if unit.cargo() == 0 {
                            d.mine
                        } else {
                            d.refinery
                        };
                        self.next_step(unit.pos, &[dock], 1, &occupied)
                    }),
                // Search for the closest reachable unloading tile. A blocked
                // factory can't hide another one behind it in the ID list.
                Order::Harvest(_) if unit.cargo() != 0 => self.next_step(
                    unit.pos,
                    &factories[usize::from(unit.player.0)],
                    1,
                    &occupied,
                ),
                Order::Rally(to) => {
                    self.next_step(unit.pos, &[to], rally_range(unit, to, &occupied), &occupied)
                }
                Order::Move(to) | Order::Harvest(to) => {
                    self.next_step(unit.pos, &[to], 0, &occupied)
                }
                Order::Attack(target) => {
                    let at = self.units[&target].pos;
                    if unit.reaches_from(unit.pos, at) {
                        None
                    } else {
                        self.search(unit.pos, &occupied, |p| unit.reaches_from(p, at))
                            .map(|(first, _)| first)
                    }
                }
            };
            if let Some(next) = step {
                occupied[self.index(next)] = true;
                steps.push((unit.id, next));
            }
        }
        for (id, next) in steps {
            self.units
                .get_mut(&id)
                .expect("all movers still present before combat")
                .pos = next;
        }
        for unit in self.units.values_mut() {
            let arrived = match unit.order() {
                Order::Move(to) => unit.pos == to,
                Order::Rally(to) => unit.pos.distance(to) <= rally_range(unit, to, &occupied),
                _ => false,
            };
            if arrived
                && let Role::Vehicle { order, .. } | Role::Builder { order, .. } = &mut unit.role
            {
                *order = Order::Idle;
            }
        }
    }
}
