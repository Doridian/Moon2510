//! LC10 can rally hundreds of tanks to one marker. Plan their route as
//! a group around terrain and known buildings. Each step still competes
//! for free tiles in ID order. The field is derived, never serialized.
use super::*;
use std::sync::Arc;

#[derive(Debug)]
pub(in crate::world) struct Route {
    to: Pos,
    structures: Vec<bool>,
    distance: Vec<u32>,
}

impl World {
    pub(super) fn prepare_assault(&mut self) {
        let Some(to) = self.units().find_map(|u| match u.order() {
            Order::Rally(p) if u.domain() == Domain::Ground => Some(p),
            _ => None,
        }) else {
            return;
        };
        let mut structures = vec![false; self.land.points().len()];
        for u in self
            .visible_units(Player(0))
            .filter(|u| u.building().is_some())
        {
            for p in u.tiles() {
                structures[self.index(p)] = true;
            }
        }
        if self
            .relief
            .as_ref()
            .and_then(|m| m.route.as_ref())
            .is_some_and(|r| r.to == to && r.structures == structures)
        {
            return;
        }
        let mut distance = vec![u32::MAX; structures.len()];
        let mut queue = VecDeque::new();
        let radius = if structures[self.index(to)] { 1 } else { 0 };
        for y in to.y.saturating_sub(radius)..=to.y.saturating_add(radius) {
            for x in to.x.saturating_sub(radius)..=to.x.saturating_add(radius) {
                let cell = Pos { x, y };
                if self.free(Domain::Ground, cell, &structures) {
                    queue.push_back(cell);
                    distance[self.index(cell)] = 0;
                }
            }
        }
        while let Some(from) = queue.pop_front() {
            let next = distance[self.index(from)] + 1;
            for p in self.nearby(from, &structures) {
                if distance[self.index(p)] > next {
                    distance[self.index(p)] = next;
                    queue.push_back(p);
                }
            }
        }
        self.relief.as_mut().expect("LC10").route = Some(Arc::new(Route {
            to,
            structures,
            distance,
        }));
    }
    fn nearby(&self, from: Pos, occupied: &[bool]) -> impl Iterator<Item = Pos> {
        DIRECTIONS.into_iter().filter_map(move |(x, y)| {
            let p = Pos {
                x: from.x.checked_add_signed(x)?,
                y: from.y.checked_add_signed(y)?,
            };
            self.clear_step(Domain::Ground, from, p, occupied)
                .then_some(p)
        })
    }
    pub(super) fn assault_step(&self, unit: &Unit, to: Pos, known: &[bool]) -> Option<Pos> {
        let route = self.relief.as_ref()?.route.as_ref()?;
        if route.to != to {
            return None;
        }
        let distance = |p: &Pos| route.distance[self.index(*p)];
        let current = distance(&unit.pos);
        self.nearby(unit.pos, known)
            .filter(|p| distance(p) < current)
            .min_by_key(distance)
    }
}
