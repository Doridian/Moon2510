//! Defend the allied garrison, then use ordinary movement orders to
//! bring the convoy into the script's exit radius.
use super::*;
use crate::objective::Ed3;

pub fn escort_orders(w: &World, player: Player, m: Ed3) -> Vec<Command> {
    let ed = player == Player(1);
    if !m.enabled()[0] || m.goals().contains(&2) || m.outcome().is_some() {
        return vec![];
    }
    let mut orders = Vec::new();
    let enemies: Vec<_> = w
        .visible_units(player)
        .filter(|u| u.player() != player)
        .collect();
    let allies: Vec<_> = w
        .units()
        .filter(|u| u.player() == player && w.ed3_allied(u))
        .collect();
    let mut reserved = Vec::new();
    let mut convoy = Vec::new();
    let mut reform = Vec::new();
    for u in w
        .units()
        .filter(|u| u.player() == player && !u.is_outpost())
    {
        let unit = u.id();
        if w.truck(u) {
            if u.pos().distance(m.exit()) > 8
                && (u.command().is_none() || w.tick().is_multiple_of(500))
            {
                convoy.push(unit);
            }
            continue;
        }
        if w.repairer(u) {
            if let Some(Command::Move { to, .. }) = u.command() {
                reserved.push(to);
                continue;
            }
            let mut damaged = allies
                .iter()
                .copied()
                .filter(|b| w.disabled(b) || b.hp() < b.max_hp())
                .collect::<Vec<_>>();
            damaged.sort_by_key(|b| (!w.disabled(b), u.pos().distance(b.pos()), b.id()));
            if let Some(to) = damaged
                .into_iter()
                .find_map(|b| w.repair_position(u, b, &reserved))
            {
                reserved.push(to);
                if to != u.pos() {
                    orders.push(Command::Move { unit, to });
                }
            }
            continue;
        }
        if u.weapon_damage().is_none() {
            continue;
        }
        let target = enemies
            .iter()
            .copied()
            .filter(|b| {
                let gap = u.firing_gap(b);
                if ed {
                    !b.is_outpost() && (b.weapon_damage().is_some() || !m.enemy_ai()) && gap <= 22
                } else {
                    gap == 0 || m.enemy_ai() && gap <= 4
                }
            })
            .min_by_key(|b| {
                let gap = u.firing_gap(b);
                (
                    gap > 0,
                    b.weapon_damage().is_none(),
                    gap,
                    !w.ed3_allied(b),
                    b.hp(),
                    b.id(),
                )
            });
        if let Some(b) = target {
            let order = Command::Attack {
                unit,
                target: b.id(),
            };
            if u.command() != Some(order) {
                orders.push(order);
            }
        } else if ed
            && u.command().is_none()
            && w.tick().is_multiple_of(100)
            && u.pos().distance(m.sites()[1]) > 13
        {
            reform.push(unit);
        }
    }
    if !convoy.is_empty() {
        orders.extend(formation(w, player, &convoy, m.exit()));
    }
    if !reform.is_empty() {
        orders.extend(formation(w, player, &reform, m.sites()[1]));
    }
    orders.truncate(ORDERS_PER_MACHINE as usize);
    orders
}
