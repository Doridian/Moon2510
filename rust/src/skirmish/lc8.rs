//! Hold both tunnel approaches with factory reinforcements, then sweep
//! the UCS surface base. Only visible units are eligible attack targets.
use crate::{
    mission::Layer,
    objective::Lc8,
    turns::ORDERS_PER_MACHINE,
    world::{Command, Player, World},
};
const LC: Player = Player(1);
pub fn lc8_orders(w: &World, p: Player, m: Lc8) -> Vec<Command> {
    if !m.may_order(p) || !w.tick().is_multiple_of(50) {
        return vec![];
    }
    let mut orders = vec![];
    let own = || w.units().filter(|u| u.player() == p);
    if p == LC {
        let mut budget = w.credits(p);
        let mut n = own().filter(|u| u.building().is_none()).count();
        for u in own().filter(|u| u.production() == Some((0, 0))) {
            if n >= 25 {
                break;
            }
            let unit = u.id();
            let price = w.vehicle_cost(unit);
            if price <= budget && w.powered(unit) {
                orders.push(Command::Produce { unit });
                budget -= price;
                n += 1;
            }
        }
    }
    let mut lower = own()
        .filter(|u| {
            u.layer() == Layer::Tunnel || matches!(u.command(), Some(Command::Enter { .. }))
        })
        .count();
    let mut claimed = vec![];
    for layer in [Layer::Tunnel, Layer::Surface] {
        let contacts = w
            .visible_units_on(p, layer)
            .filter(|e| e.player() != p)
            .collect::<Vec<_>>();
        for (i, u) in own()
            .filter(|u| u.layer() == layer && u.building().is_none() && u.weapon_damage().is_some())
            .enumerate()
        {
            let unit = u.id();
            if matches!(u.command(), Some(Command::Enter { .. }))
                || p != LC && layer == Layer::Tunnel
            {
                continue;
            }
            let cmd = if p == LC && layer == Layer::Surface && lower < 10 && unit.get() > 153 {
                let Some(to) = w.gates().nth(lower % 2) else {
                    continue;
                };
                lower += 1;
                Command::Enter { unit, to }
            } else if let Some(enemy) = contacts
                .iter()
                .filter(|e| u.can_attack(e) && (p == LC || u.firing_gap(e) <= 3))
                .min_by_key(|e| (u.firing_gap(e), e.weapon_damage().is_none(), e.hp(), e.id()))
            {
                Command::Attack {
                    unit,
                    target: enemy.id(),
                }
            } else if p != LC {
                continue;
            } else if layer == Layer::Tunnel {
                let Some(to) = w.lc8_point(10 + (i % 2) + (if i >= 6 { 2 } else { 0 })) else {
                    continue;
                };
                if u.pos().distance(to) <= 1 {
                    continue;
                }
                Command::Move { unit, to }
            } else if w.fog_enabled() && w.tick() >= 14000 && (i >= 4 || w.tick() >= 89000) {
                // Patrol the colony and its approaches between attacks. Under
                // fog a stationary enemy can remain on already explored tiles.
                let k = (w.tick() / 1600) as usize;
                let route = [3, 4, 7, 6, 5, 3, 0, 1, 4, 6, 5, 2];
                let Some(to) = w.lc8_point(route[(i + k) % route.len()]) else {
                    continue;
                };
                if u.pos().distance(to) <= 2 {
                    continue;
                }
                Command::Move { unit, to }
            } else if w.fog_enabled() {
                if matches!(u.command(),Some(Command::Move{to,..}) if !w.explored(p,to)) {
                    continue;
                }
                let marker = [0, 1, 2]
                    .into_iter()
                    .filter_map(|i| w.lc8_point(i))
                    .find(|&t| !w.explored(p, t));
                let Some(to) = w.scout(u, marker, &claimed) else {
                    continue;
                };
                claimed.push(to);
                Command::Move { unit, to }
            } else {
                continue;
            };
            if u.command() != Some(cmd) {
                orders.push(cmd)
            }
        }
    }
    orders.truncate(ORDERS_PER_MACHINE as usize);
    orders
}
#[cfg(test)]
mod tests {
    use super::*;
    use crate::{
        archive::Archive,
        objective::Objective,
        session::Session,
        turns::{Host, MachineId, OrderSource},
    };

    #[test]
    #[ignore = "set MOON_WD to local WDFiles and run in release mode"]
    fn installed_lc8_assault() -> std::io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_lcmission8")?;
        let params = data.parameters()?;
        for fog in [true, false] {
            let mut game = Session::lc8(land.clone(), &mission, &params, &data, 12)?;
            if fog {
                game = game.with_fog()?;
            }
            let mut previous = (false, false, false);
            while !game.finished() && game.world().tick() < 130_000 {
                let Objective::Lc8(goal) = game.objective() else {
                    unreachable!()
                };
                let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
                for p in [Player(0), LC] {
                    let mut source =
                        OrderSource::new(MachineId(p.0), game.next_sequences()[usize::from(p.0)])
                            .unwrap();
                    for cmd in lc8_orders(game.world(), p, goal) {
                        assert!(goal.may_order(p));
                        if let Command::Attack { target, .. } = cmd {
                            let w = game.world();
                            let t = w.unit(target).unwrap();
                            assert!(w.hostile(p, t.player()) && w.visible_unit(p, t));
                        }
                        host.submit(source.issue(cmd).unwrap()).unwrap();
                    }
                }
                game.advance(host.seal().unwrap())?;
                let w = game.world();
                let state = (goal.controls(), goal.goals()[1] == 1, goal.enemy_ai());
                if previous != state || w.tick().is_multiple_of(5000) || game.finished() {
                    previous = state;
                    if w.tick() == 10000 {
                        assert!(
                            w.units()
                                .any(|u| u.player() == LC && u.layer() == Layer::Tunnel)
                        );
                    }
                    let bytes = game.save();
                    game = Session::restore(land.clone(), &bytes)?;
                    assert!(game.save() == bytes);
                }
            }
            let Objective::Lc8(goal) = game.objective() else {
                unreachable!()
            };
            eprintln!(
                "LC8 fog={fog} finish {:?} {:?}",
                goal.result_tick(),
                goal.goals()
            );
            assert_eq!(goal.outcome(), Some(true));
            assert_eq!(goal.result_tick(), Some(if fog { 98_808 } else { 90_093 }));
            assert_eq!(game.world().lc8_waves().count(), 14);
        }
        Ok(())
    }
}
