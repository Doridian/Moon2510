//! Start LC from orbit. Send the first mobile squad to the artifact
//! while leaving the three research buildings intact.
use crate::{
    objective::Lc7,
    turns::ORDERS_PER_MACHINE,
    world::{Command, Orbital, Player, Pos, World},
};

const LC: Player = Player(1);
const ED: Player = Player(0);

pub fn lc7_orders(w: &World, player: Player, m: Lc7) -> Vec<Command> {
    if !m.may_order(player) || m.outcome().is_some() {
        return vec![];
    }
    let mut orders = vec![];
    if player == LC {
        base(w, &mut orders);
    }
    let own = || {
        w.units().filter(|u| {
            u.player() == player && u.weapon_damage().is_some() && u.building().is_none()
        })
    };
    let contacts: Vec<_> = w
        .visible_units(player)
        .filter(|e| e.player() == if player == LC { ED } else { LC })
        .collect();
    // On an open map the artifact is visible from the start. Collect
    // it before the scout arrives. The script then skips ED activation.
    let push = m.enemy_ai() || m.goals()[1] == 1;
    let mut scout = vec![];
    for (i, u) in own().enumerate() {
        let unit = u.id();
        let cmd = if player == LC && (push || !w.fog_enabled()) && i == 0 && m.goals()[1] == 0 {
            let Some(to) = w.lc7_point(10) else { continue };
            Command::Move { unit, to }
        } else if let Some(target) = contacts
            .iter()
            .filter(|e| u.can_attack(e))
            .filter(|e| {
                u.firing_gap(e) <= 2
                    || player == LC && push && (e.building().is_some() || u.firing_gap(e) <= 8)
            })
            .min_by_key(|e| (u.firing_gap(e), e.weapon_damage().is_none(), e.hp(), e.id()))
        {
            Command::Attack {
                unit,
                target: target.id(),
            }
        } else if player == LC && push {
            if matches!(u.command(),Some(Command::Move{to,..}) if !w.explored(LC,to)) {
                continue;
            }
            let marker = [6, 0]
                .into_iter()
                .filter_map(|n| w.lc7_point(n))
                .find(|&p| !w.explored(LC, p));
            let Some(to) = w.scout(u, marker, &scout) else {
                continue;
            };
            scout.push(to);
            Command::Move { unit, to }
        } else {
            continue;
        };
        if u.command() != Some(cmd) {
            orders.push(cmd);
        }
    }
    orders.truncate(ORDERS_PER_MACHINE as usize);
    orders
}

// Keep factory exits facing east. Count orders already in flight so
// recovery mid-delivery does not request the same base a second time.
fn base(w: &World, orders: &mut Vec<Command>) {
    use Orbital::{Battery, Controller, Factory, Panel};
    let own = || w.units().filter(|u| u.player() == LC);
    let mut budget = w.credits(LC);
    let Some(home) = w.lc7_point(11) else { return };
    for (building, total, offset) in [
        (Controller, 1, (-3, 0)),
        (Factory, 1, (3, 0)),
        (Panel, 8, (-6, 0)),
        (Battery, 1, (-3, -4)),
        (Factory, 2, (3, 5)),
        (Factory, 3, (3, -5)),
    ] {
        let count = own()
            .filter(|u| u.lc_kind() == Some(building.kind()))
            .count()
            + w.orbiting().filter(|(k, _, _)| *k == building).count();
        if count >= total {
            continue;
        }
        let Some(cost) = w.orbital_cost(building) else {
            continue;
        };
        if budget < cost {
            break;
        }
        // Replace lost panels only while they can support production.
        // The opening factory can still be in orbit when its panels ship.
        if building == Panel
            && !w.orbiting().any(|(k, _, _)| k == Factory)
            && !own()
                .filter(|u| u.is_factory())
                .any(|f| f.production() != Some((0, 0)) || w.vehicle_cost(f.id()) <= budget - cost)
        {
            break;
        }
        let target = Pos {
            x: home.x.saturating_add_signed(offset.0),
            y: home.y.saturating_add_signed(offset.1),
        };
        let candidates = (home.y.saturating_sub(9)..=home.y + 9)
            .flat_map(|y| (home.x.saturating_sub(9)..=home.x + 9).map(move |x| Pos { x, y }));
        if let Some(at) = candidates
            .filter(|&at| w.can_orbit(building, at))
            .min_by_key(|&at| (at.distance(target), at.y, at.x))
        {
            orders.push(Command::Orbit { building, at });
            budget -= cost;
        }
        break;
    }
    for f in own().filter(|u| u.is_factory() && u.production() == Some((0, 0))) {
        let unit = f.id();
        let cost = w.vehicle_cost(unit);
        if budget >= cost && w.powered(unit) {
            orders.push(Command::Produce { unit });
            budget -= cost;
        }
    }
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
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc7_one_delivery_after_competing_orders() -> std::io::Result<()> {
        use crate::turns::OrderNo;
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_lcmission7")?;
        let mut game =
            Session::lc7(land.clone(), &mission, &data.parameters()?, &data, 12)?.with_fog()?;
        let mut host = Host::new(2).unwrap();
        while game.world().tick() < 35 {
            game.advance(host.seal().unwrap())?;
        }
        let w = game.world();
        let mut orders = vec![];
        base(w, &mut orders);
        let cmd = orders[0];
        let Command::Orbit { building, at } = cmd else {
            panic!("opening requires a delivery")
        };
        let credits = w.credits(LC) - w.orbital_cost(building).unwrap();
        let arrival = w.tick() + u64::from(w.orbital_ticks(building).unwrap());
        let mut lc = OrderSource::new(MachineId(1), OrderNo(0)).unwrap();
        let mut ed = OrderSource::new(MachineId(0), OrderNo(0)).unwrap();
        // The enemy cannot buy from our account. The second LC order
        // conflicts with our reservation even before a unit ID exists.
        for o in [lc.issue(cmd), ed.issue(cmd), lc.issue(cmd)] {
            host.submit(o.unwrap()).unwrap();
        }
        game.advance(host.seal().unwrap())?;
        assert_eq!(game.world().credits(LC), credits);
        assert_eq!(game.world().orbiting().count(), 1);
        assert!(!game.world().can_orbit(building, at));
        let mut restored = Session::restore(land, &game.save())?;
        while game.world().tick() < arrival {
            assert!(!game.world().units().any(|u| u.player() == LC));
            let turn = host.seal().unwrap();
            assert_eq!(game.advance(turn.clone())?, restored.advance(turn)?);
        }
        assert_eq!(game.world().orbiting().count(), 0);
        assert_eq!(game.world().credits(LC), credits);
        let landed = game
            .world()
            .units()
            .filter(|u| u.player() == LC)
            .collect::<Vec<_>>();
        assert_eq!(landed.len(), 1);
        assert_eq!(
            (landed[0].pos(), landed[0].lc_kind()),
            (at, Some(building.kind()))
        );
        assert!(restored.save() == game.save());
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles and run in release mode"]
    fn installed_lc7_assault() -> std::io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_lcmission7")?;
        let params = data.parameters()?;
        for fog in [false, true] {
            let mut game = Session::lc7(land.clone(), &mission, &params, &data, 12)?;
            if fog {
                game = game.with_fog()?;
            }
            let mut previous = (false, false, false);
            while !game.finished() && game.world().tick() < 100_000 {
                let Objective::Lc7(goal) = game.objective() else {
                    unreachable!()
                };
                let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
                for p in [Player(0), LC] {
                    let mut source =
                        OrderSource::new(MachineId(p.0), game.next_sequences()[usize::from(p.0)])
                            .unwrap();
                    for cmd in lc7_orders(game.world(), p, goal) {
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
                    let buildings = |p| {
                        w.units()
                            .filter(|u| u.player() == Player(p) && u.building().is_some())
                            .count()
                    };
                    eprintln!(
                        "LC7 fog={fog} t={} labs and plants={} enemy={} LC={} credits={}",
                        w.tick(),
                        buildings(2),
                        buildings(0),
                        w.units().filter(|u| u.player() == LC).count(),
                        w.credits(LC)
                    );
                    let bytes = game.save();
                    game = Session::restore(land.clone(), &bytes)?;
                    assert!(game.save() == bytes);
                }
            }
            let Objective::Lc7(goal) = game.objective() else {
                unreachable!()
            };
            eprintln!(
                "LC7 fog={fog} finish {:?} {:?}",
                goal.result_tick(),
                goal.goals()
            );
            assert_eq!(goal.outcome(), Some(true));
            assert_eq!(goal.result_tick(), Some(if fog { 91_136 } else { 22_557 }));
            assert_eq!(game.world().credits(LC), 460);
        }
        Ok(())
    }
}
