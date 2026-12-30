//! Local estimate over explored terrain. Orders and saves never store this path.
use super::{Layer, Player, Pos, UnitId, World};
use crate::world::travel::diagonal;

#[derive(Debug, Clone, Eq, PartialEq)]
pub struct RoutePreview {
    /// Steps after the current cell, including the destination.
    pub steps: Vec<Pos>,
    /// Travel from rest, ignoring combat stops and future traffic.
    pub ticks: u64,
}

impl World {
    /// Preview an individual surface combatant's route. Unexplored
    /// shortcuts are unavailable even if the simulation could use them.
    pub fn known_route(&self, viewer: Player, id: UnitId, to: Pos) -> Option<RoutePreview> {
        let unit = self.unit(id)?;
        if unit.player != viewer
            || unit.layer != Layer::Surface
            || unit.pos == to
            || !self.can_attack_move(id)
        {
            return None;
        }
        self.known_travel(viewer, id, unit.pos)?.ticks?;
        self.known_travel(viewer, id, to)?.ticks?;

        // A sighted corner identifies a structure for the simulation.
        // Only individual cells actually drawn may affect this preview.
        let mut blocked = vec![false; self.land.points().len()];
        for other in self
            .units()
            .filter(|u| u.layer == Layer::Surface && !u.airborne())
        {
            for at in self.known_reservations(viewer, other) {
                if other.player == viewer || self.visible(viewer, at) {
                    blocked[self.index(at)] = true;
                }
            }
        }
        if blocked[self.index(to)] {
            return None;
        }
        // Mark unknown corners as obstacles before searching, including
        // the two intervening cells needed to take a diagonal step.
        if self.tracks_exploration() || self.land.border() == 0 {
            for y in 0..self.land.height() {
                for x in 0..self.land.width() {
                    let at = Pos { x, y };
                    if !self.explored_corners(viewer, at) {
                        blocked[self.index(at)] = true;
                    }
                }
            }
        }
        let mut previous = vec![unit.pos; blocked.len()];
        self.travel_with_steps(
            unit,
            &blocked,
            |at| at == to,
            |from, at| previous[self.index(at)] = from,
        )?;
        let mut steps = Vec::new();
        let mut ticks = 0;
        let mut at = to;
        while at != unit.pos {
            steps.push(at);
            let from = previous[self.index(at)];
            let straight = self.step_ticks_at(unit, from);
            ticks += u64::from(if from.x != at.x && from.y != at.y {
                diagonal(straight)
            } else {
                straight
            });
            at = from;
        }
        steps.reverse();
        Some(RoutePreview { steps, ticks })
    }
}
