//! Approach along the western edge, attack the garrison, then send the
//! observer to contact the friendly base. Only fire on live contacts.
use super::formation;
use crate::{
    objective::Lc5,
    turns::ORDERS_PER_MACHINE,
    world::{Command, Player, Pos, TICKS_PER_SECOND, World},
};

const LC: Player = Player(1);

pub fn lc5_orders(w: &World, player: Player, mission: Lc5) -> Vec<Command> {
    let mut orders = Vec::new();
    if !mission.may_order(player) || mission.outcome().is_some() {
        return orders;
    }
    let Some(meeting) = w.lc5_point(2) else {
        return orders;
    };
    let elapsed = w.tick().saturating_sub(u64::from(w.lc5_contact()));
    let route = [(44, 42), (29, 36), (25, 21), (45, 22), (52, 46), (27, 57)];
    let (x, y) = route[(elapsed / 1700 % route.len() as u64) as usize];
    // Early contact activates the UCS defenders before the cruisers have
    // ammunition for a second engagement. Use the western approach while
    // the observer waits at home, then patrol both sides of the settlement.
    let minute = u64::from(TICKS_PER_SECOND) * 60;
    let destination = if w.tick() < 950 {
        Pos { x: 26, y: 98 }
    } else if !w.lc5_contacted() {
        Pos { x: 39, y: 33 }
    } else {
        Pos { x, y }
    };
    if player == LC
        && !w.lc5_contacted()
        && w.tick() >= 15 * minute
        && let Some(u) = w
            .units()
            .find(|u| u.player() == LC && u.building().is_none() && u.weapon_damage().is_none())
        && u.command().is_none()
    {
        orders.push(Command::Move {
            unit: u.id(),
            to: meeting,
        });
    }
    let contacts: Vec<_> = w
        .visible_units(player)
        .filter(|t| w.hostile(player, t.player()))
        .collect();
    let mut column = Vec::new();
    for u in w
        .units()
        .filter(|u| u.player() == player && u.building().is_none() && u.weapon_damage().is_some())
    {
        let unit = u.id();
        let target = contacts
            .iter()
            .copied()
            .filter(|t| u.can_attack(t))
            .map(|t| (u.firing_gap(t), t))
            .filter(|(gap, t)| {
                if player == LC {
                    (t.building().is_some() && (w.tick() > 5 * minute || *gap == 0))
                        || *gap <= 14 && t.weapon_damage().is_some()
                } else {
                    *gap <= 3
                }
            })
            .min_by_key(|(gap, t)| (*gap != 0, t.weapon_damage().is_none(), *gap, t.hp(), t.id()));
        if let Some((_, enemy)) = target {
            let cmd = Command::Attack {
                unit,
                target: enemy.id(),
            };
            if u.command() != Some(cmd) {
                orders.push(cmd);
            }
        } else if player == LC
            && u.pos().distance(destination) > 2
            && (!matches!(u.command(), Some(Command::Move { .. })) || w.tick().is_multiple_of(200))
        {
            column.push(unit);
        }
    }
    if !column.is_empty() {
        orders.extend(formation(w, player, &column, destination));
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
    fn installed_lc5_assault() -> std::io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_lcmission5")?;
        let params = data.parameters()?;
        for fog in [true, false] {
            let mut game = Session::lc5(land.clone(), &mission, &params, &data, 12)?;
            if fog {
                game = game.with_fog()?;
            }
            let mut previous = (false, false, false);
            while !game.finished() && game.world().tick() < 100_000 {
                let Objective::Lc5(goal) = game.objective() else {
                    unreachable!()
                };
                let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
                for p in [Player(0), LC] {
                    let mut source =
                        OrderSource::new(MachineId(p.0), game.next_sequences()[usize::from(p.0)])
                            .unwrap();
                    for cmd in lc5_orders(game.world(), p, goal) {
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
                let state = (goal.controls(), goal.contacted(), goal.enemy_ai());
                if previous != state || w.tick().is_multiple_of(5000) || game.finished() {
                    previous = state;
                    let buildings = |p| {
                        w.units()
                            .filter(|u| u.player() == Player(p) && u.building().is_some())
                            .count()
                    };
                    eprintln!(
                        "LC5 fog={fog} t={} allied={} enemy={} LC={} contact={}",
                        w.tick(),
                        buildings(2),
                        buildings(0),
                        w.units().filter(|u| u.player() == LC).count(),
                        w.lc5_contact()
                    );
                    let bytes = game.save();
                    game = Session::restore(land.clone(), &bytes)?;
                    assert!(game.save() == bytes);
                }
            }
            let Objective::Lc5(goal) = game.objective() else {
                unreachable!()
            };
            eprintln!(
                "LC5 fog={fog} finish {:?} {:?}",
                goal.result_tick(),
                goal.goals()
            );
            assert_eq!(goal.outcome(), Some(true));
        }
        Ok(())
    }
}
