//! Keep inherited courier flights and reloads intact across host changes.
//! Rebuild assignments from orders and service progress every turn.
use super::{Command, ORDERS_PER_MACHINE, Player, Unit, World};
use crate::world::{Pos, UnitId};
use std::collections::BTreeSet;

fn stationary(world: &World, site: &Unit) -> bool {
    if site.building().is_some() {
        return true;
    }
    if site.travel_progress() != 0 {
        return false;
    }
    match site.command() {
        None => true,
        Some(Command::Attack { target, .. }) => world.unit(target).is_some_and(|enemy| {
            world.visible_unit(site.player(), enemy) && site.firing_gap(enemy) == 0
        }),
        _ => false,
    }
}

fn priority(site: &Unit, stock: u16) -> Option<u8> {
    if site.is_supply_center() {
        return (stock < World::COURIER_ROOM).then_some(2);
    }
    if !site.can_receive_ammo(stock) {
        return None;
    }
    let dry = site.placed_ammo()?.0 == 0 || site.flank_ammo().is_some_and(|(left, _)| left == 0);
    Some(u8::from(!dry))
}

// Recover one disabled center after takeover. Test actual allocation,
// including factory switches already queued, before committing power.
fn restart_depot(world: &World, player: Player, orders: &mut Vec<Command>) {
    let centers = || {
        world
            .units()
            .filter(|u| u.player() == player && u.is_supply_center())
    };
    if orders.len() >= ORDERS_PER_MACHINE as usize || centers().any(|u| world.powered(u.id())) {
        return;
    }
    for site in centers().filter(|u| !world.power_enabled(u.id())) {
        let mut preview = world.clone();
        for &order in orders.iter().filter(|o| matches!(o, Command::Power { .. })) {
            let _ = preview.issue(player, order);
        }
        let unit = site.id();
        let start = Command::Power {
            unit,
            enabled: true,
        };
        if preview.issue(player, start).is_ok() && preview.powered(unit) {
            orders.push(start);
            return;
        }
    }
}

pub(super) fn route(
    world: &World,
    player: Player,
    orders: &mut Vec<Command>,
    claimed: &mut Vec<Pos>,
) -> BTreeSet<UnitId> {
    let mut reserved = BTreeSet::new();
    let mut idle = Vec::new();
    let own = || world.units().filter(|u| u.player() == player);
    for craft in own().filter(|u| world.placed_courier(u.id())) {
        let unit = craft.id();
        if craft.electronics_offline() {
            continue;
        }
        if let Some(Command::Move { to, .. }) = craft.command() {
            claimed.push(to);
            reserved.extend(world.planned_service(unit, to));
        } else if let Some((target, _, _)) = world.courier_service(unit) {
            reserved.insert(target);
        } else if craft.command().is_none() {
            idle.push(craft);
        }
    }
    if idle.iter().any(|craft| {
        world
            .courier_load(craft.id())
            .is_some_and(|n| n < World::COURIER_ROOM)
    }) {
        restart_depot(world, player, orders);
    }
    for craft in idle {
        if orders.len() >= ORDERS_PER_MACHINE as usize {
            break;
        }
        let unit = craft.id();
        let stock = world
            .courier_load(unit)
            .expect("a public courier has cargo");
        let mut candidates: Vec<_> = own()
            .filter(|u| !reserved.contains(&u.id()))
            .filter_map(|site| {
                let rank = priority(site, stock)?;
                if !stationary(world, site) {
                    return None;
                }
                let distance = site.tiles().map(|p| craft.pos().distance(p)).min()?;
                Some((rank, distance, site.id()))
            })
            .collect();
        candidates.sort_unstable();
        for (_, _, id) in candidates {
            let Some(to) = world.supply_landing(player, unit, id) else {
                continue;
            };
            if claimed.contains(&to) {
                continue;
            }
            reserved.insert(id);
            claimed.push(to);
            if to != craft.pos() {
                orders.push(Command::Move { unit, to });
            }
            break;
        }
    }
    reserved
}
