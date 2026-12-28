//! Send the escorts to the mission landmark first. The specialist needs
//! a visible, intact building and an uninterrupted capture order.
use super::formation;
use crate::objective::Lc4;
use crate::turns::ORDERS_PER_MACHINE;
use crate::world::{Command, Player, World};

const LC: Player = Player(1);

pub fn lc4_orders(w: &World, player: Player, mission: Lc4) -> Vec<Command> {
    let mut orders = Vec::new();
    if !mission.may_order(player)
        || !mission.deployed()
        || mission.captured()
        || mission.goals().contains(&2)
        || w.lc4_captured()
    {
        return orders;
    }
    let Some(marker) = w.lc4_point(8) else {
        return orders;
    };
    if player == LC
        && w.lc4_can_replace()
        && let Some(unit) = w.lc4_lz()
    {
        orders.push(Command::Produce { unit });
    }
    let targets: Vec<_> = w
        .visible_units(player)
        .filter(|u| w.hostile(player, u.player()) && u.building().is_none())
        .collect();
    let mut advance = Vec::new();
    for u in w
        .units()
        .filter(|u| u.player() == player && u.building().is_none())
    {
        let unit = u.id();
        if player == LC && Some(unit) == w.lc4_hacker() {
            if let Some(hq) = w.visible_unit_at(player, marker)
                && Some(hq.id()) == w.lc4_hq()
            {
                let attack = Command::Attack {
                    unit,
                    target: hq.id(),
                };
                if u.command() != Some(attack) {
                    orders.push(attack)
                }
            } else if mission.discovered() && u.command().is_none() {
                advance.push(unit);
            }
            continue;
        }
        if u.weapon_damage().is_none() || w.lc4_arrival(u) == Some(0) {
            continue;
        }
        // UCS guards defend their perimeter. Keep the LC guns on armed
        // defenders instead of letting them destroy the capture target.
        let target = targets
            .iter()
            .copied()
            .filter(|t| u.can_attack(t) && (player != LC || t.weapon_damage().is_some()))
            .map(|t| (u.firing_gap(t), t))
            .filter(|(gap, _)| *gap <= if player == LC { 10 } else { 2 })
            .min_by_key(|(gap, t)| (*gap != 0, t.hp(), *gap, t.id()));
        if let Some((_, t)) = target {
            let attack = Command::Attack {
                unit,
                target: t.id(),
            };
            if u.command() != Some(attack) {
                orders.push(attack)
            }
        } else if player == LC
            && u.pos().distance(marker) > 6
            && (!matches!(u.command(), Some(Command::Move { .. })) || w.tick().is_multiple_of(200))
        {
            advance.push(unit);
        }
    }
    if !advance.is_empty() {
        orders.extend(formation(w, player, &advance, marker));
    }
    orders.truncate(ORDERS_PER_MACHINE as usize);
    orders
}
