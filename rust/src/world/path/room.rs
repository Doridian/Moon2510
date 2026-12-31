//! A small surface counterpart of Vehicle::make_room. Only exact moves that
//! failed normal routing can ask for space. Never push a chain of vehicles.
use super::{Order, Pos, Role, Unit, World};
use crate::world::UnitId;
use std::collections::BTreeMap;

fn offset(p: Pos, dx: i16, dy: i16) -> Option<Pos> {
    Some(Pos {
        x: p.x.checked_add_signed(dx)?,
        y: p.y.checked_add_signed(dy)?,
    })
}

// An incoming route yields exactly as its current move would. Keep
// the remaining destinations intact while the mover steps into a bay.
fn lane_order(unit: &Unit) -> Order {
    match unit.order() {
        Order::Route(route) => Order::Move(route.destination()),
        other => other,
    }
}

fn going_to(unit: &Unit, to: Pos) -> bool {
    matches!(lane_order(unit), Order::Move(p) | Order::Enter(p) if p == to)
}

impl World {
    pub(super) fn make_room(
        &self,
        unit: &Unit,
        to: Pos,
        known: &[bool],
        requests: &mut BTreeMap<UnitId, Pos>,
    ) -> Option<Pos> {
        let from = unit.pos;
        let layer = unit.layer();
        if from == to {
            return None;
        }
        // A free route may end at a friend. Approach a side first rather
        // than asking it to move from across the map or cutting a corner.
        if from.x != to.x && from.y != to.y {
            if !known[self.index(to)]
                || !self.units().any(|u| {
                    u.layer() == layer
                        && u.airborne() == unit.airborne()
                        && (!u.is_aircraft() || u.in_flight())
                        && u.player == unit.player
                        && u.pos == to
                        && u.building().is_none()
                        && u.construction().is_none()
                        && !self.shaft_busy(u.id())
                        && !self.quake_gun(u.id())
                        && !u.electronics_offline()
                        && (u.order() == Order::Idle || going_to(u, from))
                })
            {
                return None;
            }
            return self
                .travel_search(unit, known, |p| {
                    p.x.abs_diff(to.x) + p.y.abs_diff(to.y) == 1
                })
                .map(|(first, _)| first);
        }

        // Scan one straight lane only. The first known obstacle must be
        // a friend who is idle or trying to pass us in the opposite direction.
        let dx = (to.x as i16 - from.x as i16).signum();
        let dy = (to.y as i16 - from.y as i16).signum();
        let first = offset(from, dx, dy)?;
        let mut at = first;
        while self.free(unit.domain(), at, known) {
            if at == to {
                return None;
            }
            at = offset(at, dx, dy)?;
        }
        let other = self.units().find(|u| {
            u.layer() == layer
                && u.airborne() == unit.airborne()
                && (!u.is_aircraft() || u.in_flight())
                && u.pos == at
                && u.player == unit.player
                && u.building().is_none()
                && u.construction().is_none()
                && !self.shaft_busy(u.id())
                && !self.quake_gun(u.id())
                && !u.electronics_offline()
        })?;
        let idle = match lane_order(other) {
            Order::Idle => true,
            Order::Move(end) | Order::Enter(end)
                if dx != 0 && end.y == from.y && (end.x as i16 - from.x as i16) * dx <= 0 =>
            {
                false
            }
            Order::Move(end) | Order::Enter(end)
                if dy != 0 && end.x == from.x && (end.y as i16 - from.y as i16) * dy <= 0 =>
            {
                false
            }
            _ => return None,
        };
        let advance = (first != at).then_some(first);
        // Take an available bay before reaching the oncoming vehicle.
        // Waiting until contact can leave the only bay behind both units.
        if first != at && (idle || to == at || going_to(other, from)) {
            return advance;
        }

        // A single passing bay is enough for through traffic. If the
        // passer stops here the yielding vehicle also needs an exit.
        let side = |pos, yielding: &Unit, passer: &Unit| {
            let clear = |p| {
                self.visible_on(unit.player, layer, p) && self.free(yielding.domain(), p, known)
            };
            for sign in [-1, 1] {
                let shift = |p| offset(p, dy.abs() * sign, dx.abs() * sign);
                if let Some(p) = shift(pos)
                    && clear(p)
                    && (idle || !going_to(passer, pos) || shift(passer.pos).is_some_and(clear))
                {
                    return Some(p);
                }
            }
            None
        };
        if idle {
            let p = side(at, other, unit)?;
            if !requests
                .iter()
                .any(|(id, &other)| other == p && self.units[id].player == unit.player)
            {
                requests.entry(other.id).or_insert(p);
            }
            None
        } else if unit.id < other.id && side(at, other, unit).is_some() {
            // With two choices the lower ID keeps the lane.
            advance
        } else {
            side(from, unit, other).or(advance)
        }
    }

    // Give an idle ally an ordinary one-square order for the next tick.
    // It pays its own full step cost and normal occupancy checks. A human
    // order can replace this one at any point, including during travel.
    pub(super) fn ask_to_move(&mut self, requests: BTreeMap<UnitId, Pos>, occupied: &[bool]) {
        for (id, to) in requests {
            if occupied[self.index(to)] {
                continue;
            }
            let u = self.units.get_mut(&id).expect("same movers before combat");
            if let Role::Vehicle { order, .. } | Role::Builder { order, .. } = &mut u.role {
                *order = Order::Move(to);
                u.interrupt_fire();
            }
        }
    }
}

#[cfg(test)]
mod tests;
