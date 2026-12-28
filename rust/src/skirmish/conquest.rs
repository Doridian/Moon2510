//! UCS3 demo orders. Both sides use the same command budget as a peer.
use super::{build_order, formation};
use crate::objective::Conquest;
use crate::turns::ORDERS_PER_MACHINE;
use crate::world::{Command, Player, Unit, World};

pub fn conquest_orders(world: &World, player: Player, mission: Conquest) -> Vec<Command> {
    let human = player == Player(1);
    if !human && !mission.enemy_ai() {
        return Vec::new();
    }
    let owned = || world.units().filter(|u| u.player() == player);
    if human && mission.goals()[0] == 0 {
        if world.tick().is_multiple_of(100) && !world.explored(player, mission.base()) {
            let ids = owned().map(Unit::id).collect::<Vec<_>>();
            return formation(world, player, &ids, mission.base());
        }
        return Vec::new();
    }
    let mut budget = world.credits(player);
    let mut orders = Vec::new();
    let mut searches = Vec::new();
    let built = mission.goals()[2] != 0;
    let enemies = world
        .visible_units(player)
        .filter(|u| u.player() != player && !u.is_dormant())
        .collect::<Vec<_>>();
    for u in owned() {
        if orders.len() == ORDERS_PER_MACHINE as usize {
            break;
        }
        let unit = u.id();
        if u.is_builder() {
            if !built && let Some((cmd, cost)) = build_order(world, u, budget) {
                orders.push(cmd);
                budget -= cost;
            }
            continue;
        }
        if u.is_factory()
            && built
            && u.production() == Some((0, 0))
            && world.powered(unit)
            && budget >= world.vehicle_cost(unit)
        {
            orders.push(Command::Produce { unit });
            budget -= world.vehicle_cost(unit);
            continue;
        }
        if u.weapon_damage().is_none() {
            continue;
        }
        if let Some(target) = enemies.iter().min_by_key(|e| {
            (
                e.weapon_damage().is_none(),
                u.pos().distance(e.pos()).saturating_sub(u.range()),
                e.building().is_some(),
                e.hp(),
                e.id(),
            )
        }) {
            let cmd = Command::Attack {
                unit,
                target: target.id(),
            };
            if u.command() != Some(cmd) {
                orders.push(cmd);
            }
        } else if world.fog_enabled() {
            if let Some(Command::Move { to, .. }) = u.command()
                && !world.explored(player, to)
                && !world.tick().is_multiple_of(100)
            {
                searches.push(to);
            } else if let Some(to) = world.scout(u, Some(mission.contact()), &searches) {
                orders.push(Command::Move { unit, to });
                searches.push(to);
            }
        }
    }
    orders
}
