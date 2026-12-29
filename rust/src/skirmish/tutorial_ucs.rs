//! Follow the UCS lesson gates with ordinary visible-world orders.
use super::{Building, Command, Player, Pos, World, build_order};
use crate::objective::TutorialUcs;

pub fn tutorial_ucs_orders(w: &World, p: Player, lesson: TutorialUcs) -> Vec<Command> {
    if p != Player(1) || lesson.outcome().is_some() {
        return Vec::new();
    }
    let mut out = Vec::new();
    let own = || w.units().filter(|u| u.player() == p);
    let mut budget = w.credits(p);
    let goal = lesson.active();
    let mut reserved = Vec::new();
    for u in own() {
        let unit = u.id();
        if u.is_builder() {
            if let Some((cmd, price)) = build_order(w, u, budget) {
                budget -= price;
                out.push(cmd);
            }
        } else if let Some((queued, _)) = u.production() {
            let price = w.vehicle_cost(unit);
            let (needed, present) = match (u.building(), goal) {
                (Some(Building::Base), Some(4)) => (2, own().filter(|v| v.is_carrier()).count()),
                (Some(Building::Factory), Some(7..=9)) => {
                    (5, own().filter(|v| v.range() > 0).count())
                }
                _ => continue,
            };
            if needed > present + usize::from(queued) && price <= budget && w.powered(unit) {
                out.push(Command::Produce { unit });
                budget -= price;
            }
        } else if u.is_carrier() {
            if let Some(Command::Harvest { at, .. }) = u.command() {
                reserved.push(at);
            } else if goal == Some(5) {
                let pos = u.pos();
                if let Some(at) = (0..w.land().height())
                    .flat_map(|y| (0..w.land().width()).map(move |x| Pos { x, y }))
                    .filter(|&at| {
                        w.visible(p, at)
                            && w.resources(at) > 0
                            && w.standable(at)
                            && !reserved.contains(&at)
                    })
                    .min_by_key(|&at| pos.distance(at))
                {
                    out.push(Command::Harvest { unit, at });
                    reserved.push(at);
                }
            }
        } else if u.range() > 0 && matches!(goal, Some(8 | 9)) {
            let Some(to) = w.tutorial_ucs_target() else {
                continue;
            };
            let cmd = if goal == Some(8) && !w.fog_enabled() {
                Command::Move { unit, to }
            } else if let Some(enemy) = w
                .visible_units(p)
                .filter(|v| v.player() != p && v.building().is_none() && u.can_attack(v))
                .min_by_key(|v| u.pos().distance(v.pos()))
            {
                Command::Attack {
                    unit,
                    target: enemy.id(),
                }
            } else {
                Command::Move { unit, to }
            };
            if u.command() != Some(cmd) {
                out.push(cmd);
            }
        }
    }
    out
}
