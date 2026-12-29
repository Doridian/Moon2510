//! Follow each lesson using the same orbital reservations as manual play.
use crate::{
    objective::TutorialLc,
    turns::ORDERS_PER_MACHINE,
    world::{Command, Orbital, Player, Pos, World},
};
const LC: Player = Player(1);

pub fn tutorial_lc_orders(w: &World, p: Player, m: TutorialLc) -> Vec<Command> {
    if !m.may_order(p) || !w.tick().is_multiple_of(20) {
        return vec![];
    }
    let Some(home) = w.tutorial_lc_home() else {
        return vec![];
    };
    let own = || w.units().filter(|u| u.player() == p);
    let mut orders = Vec::new();
    if p == LC {
        use Orbital::{Battery, Controller, Factory, Mine, Panel};
        for (kind, n, dx, dy) in [
            (Controller, 1, -2, 0),
            (Panel, 4, -4, 0),
            (Battery, 1, -2, -3),
            (Factory, 1, 3, 0),
            (Mine, 1, 0, 4),
        ] {
            if !w.orbital_unlocked(kind) {
                break;
            }
            let arrived = own().filter(|u| u.lc_kind() == Some(kind.kind())).count();
            if arrived + w.orbiting().filter(|(k, _, _)| *k == kind).count() >= n {
                continue;
            }
            let center = Pos {
                x: home.x.saturating_add_signed(dx),
                y: home.y.saturating_add_signed(dy),
            };
            let area = (home.y.saturating_sub(9)..=home.y.saturating_add(9)).flat_map(|y| {
                (home.x.saturating_sub(9)..=home.x.saturating_add(9)).map(move |x| Pos { x, y })
            });
            if let Some(at) = area.filter(|&at| w.can_orbit(kind, at)).min_by_key(|at| {
                let score = if kind == Mine { w.resources(*at) } else { 0 };
                (
                    std::cmp::Reverse(score),
                    at.x.abs_diff(center.x) + at.y.abs_diff(center.y),
                )
            }) {
                orders.push(Command::Orbit { building: kind, at });
            }
            break;
        }
        if m.completed() >= 5
            && w.conquest_counts(LC).0 < m.tank_target() + 2
            && let Some(factory) = own().find(|u| {
                u.production() == Some((0, 0))
                    && w.powered(u.id())
                    && w.vehicle_cost(u.id()) <= w.credits(p)
            })
        {
            orders.push(Command::Produce { unit: factory.id() });
        }
    }
    let contacts = w
        .visible_units(p)
        .filter(|e| e.player() != p && e.building().is_none())
        .collect::<Vec<_>>();
    let mut claimed = vec![];
    for (i, u) in own().filter(|u| u.building().is_none()).enumerate() {
        let unit = u.id();
        let push = p == LC && m.completed() == 6;
        let cmd = if let Some(e) = contacts
            .iter()
            .filter(|e| u.can_attack(e) && (push || u.firing_gap(e) == 0))
            .min_by_key(|e| (u.firing_gap(e), e.hp(), e.id()))
        {
            Command::Attack {
                unit,
                target: e.id(),
            }
        } else if push {
            if matches!(u.command(),Some(Command::Move{to,..}) if !w.explored(LC,to)) {
                continue;
            }
            // Spread out into the southeast channel. Avoid looking up
            // unexplored enemy positions, even on the automated route.
            let marker = Pos {
                x: home.x.saturating_add(21 + (i % 3) as u16),
                y: home.y.saturating_add(26 + (i / 3) as u16),
            };
            let Some(to) = w.scout(u, Some(marker), &claimed) else {
                continue;
            };
            claimed.push(to);
            Command::Move { unit, to }
        } else {
            continue;
        };
        if Some(cmd) != u.command() {
            orders.push(cmd)
        }
    }
    orders.truncate(ORDERS_PER_MACHINE as usize);
    orders
}
