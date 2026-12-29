//! UCS3 demo orders. Both sides use the same command budget as a peer.
use super::{build_order, formation};
use crate::objective::Conquest;
use crate::turns::ORDERS_PER_MACHINE;
use crate::world::{Building, Command, Player, Unit, World};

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
    // The fifth structure triggers the incoming sortie. Start the first
    // production run early, reserving enough cash to finish construction.
    if human {
        let buildings = owned().filter(|u| u.building().is_some()).count();
        let reserve = if built {
            0
        } else {
            world
                .construction_cost(Building::Factory)
                .unwrap_or(0)
                .saturating_mul(5usize.saturating_sub(buildings) as u32)
        };
        let mut training = owned()
            .any(|u| u.production().is_some_and(|(_, ticks)| ticks > 0) && world.powered(u.id()));
        for factory in owned()
            .filter(|u| u.is_factory() && u.production() == Some((0, 0)) && world.powered(u.id()))
        {
            let unit = factory.id();
            let cost = world.vehicle_cost(unit);
            if budget.saturating_sub(reserve) >= cost {
                orders.push(Command::Produce { unit });
                budget -= cost;
                training = true;
            }
        }
        if !built
            && (buildings < 4 || !training)
            && let Some(builder) = owned().find(|u| u.is_builder())
            && let Some((cmd, _)) = build_order(world, builder, budget)
        {
            orders.push(cmd);
        }
    }
    let mut interceptors = Vec::new();
    let enemies = world
        .visible_units(player)
        .filter(|u| u.player() != player && !u.is_dormant())
        .collect::<Vec<_>>();
    for u in owned() {
        let unit = u.id();
        if human && !mission.enemy_ai() && u.anti_air_damage().is_some() {
            interceptors.push(unit);
            continue;
        }
        if u.weapon_damage().is_none() {
            continue;
        }
        if let Some(target) = enemies.iter().filter(|e| u.can_attack(e)).min_by_key(|e| {
            if human && e.airborne() {
                return (false, false, 0, false, e.hp(), e.id());
            }
            (
                true,
                e.weapon_damage().is_none(),
                u.firing_gap(e),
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
    if !interceptors.is_empty() && world.tick().is_multiple_of(100) {
        orders.extend(formation(world, player, &interceptors, mission.contact()));
    }
    orders.truncate(ORDERS_PER_MACHINE as usize);
    orders
}
