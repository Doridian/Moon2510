//! LC campaign opening. Respond to visible threats and send newly
//! produced defenders to the research compound between attacks.
use super::formation;
use crate::objective::Lc;
use crate::turns::ORDERS_PER_MACHINE;
use crate::world::{Command, Player, Unit, World};

const ED: Player = Player(0);
const LC: Player = Player(1);
const RESEARCH: i32 = 12;

pub fn lc_orders(world: &World, player: Player, mission: Lc) -> Vec<Command> {
    if !mission.enemy_ai() || mission.goals().contains(&2) {
        return Vec::new();
    }
    let mut orders = Vec::new();
    let owned = || world.units().filter(|u| u.player() == player);
    let opponents: Vec<_> = world
        .visible_units(player)
        .filter(|u| u.player() != player)
        .collect();
    if player == ED {
        for u in owned() {
            let unit = u.id();
            // Only interrupt the scripted advance for a local engagement.
            let target = opponents
                .iter()
                .copied()
                .filter(|e| u.can_attack(e))
                .filter(|e| {
                    u.firing_gap(e) == 0
                        || u.pos().distance(e.closest_tile(u.pos())) <= u16::from(u.sight())
                })
                .min_by_key(|e| {
                    (
                        e.lc_kind() != mission.preferred_kind(),
                        u.firing_gap(e),
                        e.weapon_damage().is_none(),
                        e.hp(),
                        e.id(),
                    )
                });
            let order = if let Some(e) = target {
                Command::Attack {
                    unit,
                    target: e.id(),
                }
            } else if u.command().is_none()
                && u.pos().distance(mission.target()) > 4
                && world.visible_unit_at(ED, mission.target()).is_none()
            {
                Command::Move {
                    unit,
                    to: mission.target(),
                }
            } else {
                continue;
            };
            if Some(order) != u.command() {
                orders.push(order);
            }
        }
    } else if player == LC {
        let mut credits = world.credits(LC);
        let mut deploy = Vec::new();
        let labs: Vec<_> = owned().filter(|u| u.lc_kind() == Some(RESEARCH)).collect();
        for u in owned() {
            let unit = u.id();
            if u.is_factory()
                && u.production() == Some((0, 0))
                && world.powered(unit)
                && credits >= world.vehicle_cost(unit)
            {
                orders.push(Command::Produce { unit });
                credits -= world.vehicle_cost(unit);
            }
            if u.lc_kind().is_some() || u.weapon_damage().is_none() {
                continue;
            }
            if let Some(e) = opponents
                .iter()
                .filter(|e| u.can_attack(e))
                .min_by_key(|e| {
                    let gap = u.firing_gap(e);
                    let distance = labs
                        .iter()
                        .map(|lab| lab.pos().distance(e.pos()))
                        .min()
                        .unwrap_or(u16::MAX);
                    (gap, distance, e.hp(), e.id())
                })
            {
                let cmd = Command::Attack {
                    unit,
                    target: e.id(),
                };
                if u.command() != Some(cmd) {
                    orders.push(cmd);
                }
            } else if u.command().is_none()
                && world.tick().is_multiple_of(100)
                && labs.iter().all(|lab| lab.pos().distance(u.pos()) > 8)
            {
                deploy.push(unit);
            }
        }
        if !deploy.is_empty()
            && let Some(center) = labs.get(labs.len() / 2).map(|u| Unit::pos(u))
        {
            orders.extend(formation(world, LC, &deploy, center));
        }
    }
    orders.truncate(ORDERS_PER_MACHINE as usize);
    orders
}

/// LC sorties look for the base with only the player's own vision. ED
/// units hold position between timed attack orders unless a threat is near.
pub fn lc2_orders(world: &World, player: Player, mission: crate::objective::Lc2) -> Vec<Command> {
    if !mission.enabled() || mission.goal() != 0 {
        return vec![];
    }
    assault(world, player)
}

pub fn lc3_orders(world: &World, player: Player, mission: crate::objective::Lc3) -> Vec<Command> {
    if !mission.enabled()[0] || mission.goals().contains(&2) || mission.outcome().is_some() {
        return vec![];
    }
    assault(world, player)
}

fn assault(world: &World, player: Player) -> Vec<Command> {
    let opponents: Vec<_> = world
        .visible_units(player)
        .filter(|u| u.player() != player)
        .collect();
    let mut orders = Vec::new();
    let mut credits = world.credits(player);
    let mut searches = Vec::new();
    for u in world.units().filter(|u| u.player() == player) {
        if orders.len() == ORDERS_PER_MACHINE as usize {
            break;
        }
        let unit = u.id();
        if u.is_factory()
            && u.production() == Some((0, 0))
            && world.powered(unit)
            && credits >= world.vehicle_cost(unit)
        {
            orders.push(Command::Produce { unit });
            credits -= world.vehicle_cost(unit);
        }
        // LC3's paired observers search for artillery. Keep LC2's lone
        // observer in reserve against dedicated flak, and leave supply craft
        // (one tile of sight) under direct player control.
        let observer = player == LC && world.lc3() && u.is_aircraft() && u.sight() > 1;
        if u.is_outpost()
            || !observer && u.weapon_damage().is_none() && u.anti_air_damage().is_none()
        {
            continue;
        }
        let target = opponents
            .iter()
            .copied()
            .filter(|e| u.can_attack(e))
            .map(|e| (u.firing_gap(e), e))
            .filter(|&(gap, _)| player == LC || gap <= 4)
            .min_by_key(|&(gap, e)| {
                (
                    gap != 0,
                    e.weapon_damage().is_none(),
                    gap,
                    e.building().is_none(),
                    e.hp(),
                    e.id(),
                )
            });
        if let Some((_, e)) = target {
            let cmd = Command::Attack {
                unit,
                target: e.id(),
            };
            if u.command() != Some(cmd) {
                orders.push(cmd);
            }
        } else if player == LC && world.fog_enabled() {
            if let Some(Command::Move { to, .. }) = u.command()
                && !world.explored(player, to)
                && !world.tick().is_multiple_of(100)
            {
                searches.push(to);
            } else if let Some(to) = world.scout(u, None, &searches) {
                orders.push(Command::Move { unit, to });
                searches.push(to);
            }
        }
    }
    orders
}
