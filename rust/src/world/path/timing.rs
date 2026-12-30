//! Minimum travel time for skirmish vehicles with terrain-dependent speeds.
use super::{Pos, Unit, World};
use crate::world::travel::diagonal;
use std::{cmp::Reverse, collections::BinaryHeap};

impl World {
    pub(super) fn travel_search(
        &self,
        unit: &Unit,
        occupied: &[bool],
        reached: impl Fn(Pos) -> bool,
    ) -> Option<(Pos, Pos)> {
        self.travel_with_steps(unit, occupied, reached, |_, _| {})
    }

    // A client preview can record predecessors. Simulation only needs
    // the first step, so its no-op callback needs no extra storage.
    pub(super) fn travel_with_steps(
        &self,
        unit: &Unit,
        occupied: &[bool],
        reached: impl Fn(Pos) -> bool,
        mut record: impl FnMut(Pos, Pos),
    ) -> Option<(Pos, Pos)> {
        let from = unit.pos;
        let domain = unit.domain();
        if !(self.generic_skirmish() || self.builder_skirmish()) || !unit.variable_travel() {
            return self.search_with_steps(domain, from, occupied, reached, record);
        }

        // Dijkstra with a stable tie break. Prefer fewer steps at equal
        // cost and retain discovery order for identical labels. No choice
        // depends on hash iteration or on how the heap treats equal keys.
        let mut best = vec![(u64::MAX, u32::MAX); occupied.len()];
        best[self.index(from)] = (0, 0);
        let mut serial = 0u32;
        let mut queue = BinaryHeap::from([Reverse(((0, 0), serial, from, from))]);
        while let Some(Reverse((cost, _, at, first))) = queue.pop() {
            if best[self.index(at)] != cost {
                continue;
            }
            // A goal is final only on removal. A later route can improve
            // the first path to a cell, including a valid firing position.
            if at != from && reached(at) {
                return Some((first, at));
            }
            let straight = self.step_ticks_at(unit, at);
            for next in self.neighbours(domain, at, occupied) {
                let ticks = if next.x != at.x && next.y != at.y {
                    diagonal(straight)
                } else {
                    straight
                };
                let candidate = (cost.0 + u64::from(ticks), cost.1 + 1);
                let old = &mut best[self.index(next)];
                if candidate < *old {
                    *old = candidate;
                    record(at, next);
                    // At most one insertion per directed edge of a 256² grid.
                    serial += 1;
                    let first = if at == from { next } else { first };
                    queue.push(Reverse((candidate, serial, next, first)));
                }
            }
        }
        None
    }
}
