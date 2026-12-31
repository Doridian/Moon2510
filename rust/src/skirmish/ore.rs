//! Keep existing routes on takeover. Start one route with a spare
//! unarmed ground vehicle on public maps with profiled factories.
use super::{Command, Player, Unit, World};
use crate::mission::Layer;
use crate::world::UnitId;
use std::collections::BTreeSet;

#[cfg(test)]
mod installed;

pub(super) fn workers(world: &World, owner: Player, orders: &mut Vec<Command>) -> BTreeSet<UnitId> {
    let mut working = BTreeSet::new();
    if world.placed_faction(owner).is_none() {
        return working;
    }
    let own = || world.units().filter(|u| u.player() == owner);
    let docks: Vec<_> = own()
        .filter(|u| u.is_factory() && !world.is_airfield(u.id()))
        .flat_map(Unit::tiles)
        .collect();
    if docks.is_empty() {
        return working;
    }
    for u in own() {
        if matches!(u.command(), Some(Command::Harvest { .. })) {
            working.insert(u.id());
        }
    }
    if !working.is_empty() || orders.len() >= crate::turns::ORDERS_PER_MACHINE as usize {
        return working;
    }
    let mut workers: Vec<_> = own()
        .filter(|u| {
            u.building().is_none()
                && !u.is_aircraft()
                && !u.is_ship()
                && !u.is_carrier()
                && !u.is_builder()
                && u.layer() == Layer::Surface
                && !u.electronics_offline()
                && !u.can_attack_ground()
                && u.anti_air_damage().is_none()
        })
        .collect();
    workers.sort_by_key(|u| (u.cargo() == 0, u.id()));
    for worker in workers {
        if let Some(at) = world.ore_route(worker, &docks) {
            let unit = worker.id();
            orders.push(Command::Harvest { unit, at });
            working.insert(unit);
            break;
        }
    }
    working
}
