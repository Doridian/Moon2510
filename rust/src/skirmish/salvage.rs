//! Practice the available special actions with ordinary, visible targets.
use crate::world::{Command, Player, Pos, World};

pub fn salvage_orders(w: &World, p: Player) -> Vec<Command> {
    if p != Player(1) {
        return vec![];
    }
    let mut commands = Vec::new();
    let mut selected = Vec::new();
    for u in w
        .units()
        .filter(|u| u.player() == p && u.command().is_none())
    {
        if w.salvage_sellable(u.id()) {
            commands.push(Command::Produce { unit: u.id() });
            continue;
        }
        if let Some(t) = w
            .visible_units(p)
            .filter(|t| w.salvage_action(u, t))
            .min_by_key(|t| (u.pos().distance(t.pos()), t.id()))
        {
            commands.push(Command::Attack {
                unit: u.id(),
                target: t.id(),
            });
        } else if matches!(u.id().get(), 8 | 10) {
            selected.push(u.id());
        }
    }
    // The military depots south of the first camera point and the northern
    // command center near the second are both identified by the briefing.
    if commands.is_empty() && w.units().all(|u| u.command().is_none()) && !selected.is_empty() {
        let to = if w.salvage_stage() == 2 {
            Pos { x: 54, y: 68 }
        } else {
            Pos { x: 31, y: 41 }
        };
        for unit in selected {
            commands.push(Command::Move { unit, to });
        }
    }
    commands
}
