//! Win a corridor for the radar truck. The UCS guards engage armed
//! intruders while LC sends its escort to intercept visible threats.
use super::formation;
use crate::{
    objective::Lc6,
    turns::ORDERS_PER_MACHINE,
    world::{Command, Player, Pos, World},
};

const LC: Player = Player(1);

pub fn lc6_orders(w: &World, player: Player, mission: Lc6) -> Vec<Command> {
    let mut orders = Vec::new();
    if !mission.may_order(player) || mission.outcome().is_some() {
        return orders;
    }
    let (Some(exit), Some(meeting)) = (w.lc6_point(30), w.lc6_point(0)) else {
        return orders;
    };
    // Use the opening orders before the camera takes over to approach
    // from the east. Marching directly south runs into the UCS gun line.
    let fighters = || {
        w.units()
            .filter(|u| u.player() == LC && u.building().is_none() && u.weapon_damage().is_some())
    };
    if !w.lc6_released() {
        if player == LC && w.tick() == 0 {
            let escort: Vec<_> = fighters().map(|u| u.id()).collect();
            return formation(w, LC, &escort, Pos { x: 111, y: 130 });
        }
        return orders;
    }
    // The guard occupies the only exit. Clear it before telling the
    // truck to return. The objective marker alone grants no targeting.
    if player == LC
        && let Some(guard) = w.lc6_guard().and_then(|id| w.unit(id))
        && w.visible_unit(LC, guard)
    {
        for u in fighters().filter(|u| u.can_attack(guard)) {
            let attack = Command::Attack {
                unit: u.id(),
                target: guard.id(),
            };
            if u.command() != Some(attack) {
                orders.push(attack)
            }
        }
        orders.truncate(ORDERS_PER_MACHINE as usize);
        return orders;
    }
    let contacts: Vec<_> = w
        .visible_units(player)
        .filter(|t| {
            w.hostile(player, t.player())
                && t.building().is_none()
                && (t.weapon_damage().is_some() || t.airborne())
        })
        .collect();
    let mut escort = Vec::new();
    for u in w
        .units()
        .filter(|u| u.player() == player && u.building().is_none())
    {
        let unit = u.id();
        if player == LC && Some(unit) == w.lc6_target() {
            let cmd = Command::Move { unit, to: exit };
            if u.pos() != exit && u.command() != Some(cmd) {
                orders.push(cmd)
            }
            continue;
        }
        if u.weapon_damage().is_none() && u.anti_air_damage().is_none() {
            continue;
        }
        let threat = contacts
            .iter()
            .copied()
            .filter(|t| u.can_attack(t))
            .map(|t| (u.firing_gap(t), t))
            .filter(|(gap, _)| *gap <= if player == LC { 8 } else { 2 })
            .min_by_key(|(gap, t)| (*gap != 0, *gap, t.hp(), t.id()));
        if let Some((_, t)) = threat {
            let cmd = Command::Attack {
                unit,
                target: t.id(),
            };
            if u.command() != Some(cmd) {
                orders.push(cmd)
            }
        } else if player == LC
            && u.pos().distance(meeting) > 5
            && (!matches!(u.command(), Some(Command::Move { .. })) || w.tick().is_multiple_of(200))
        {
            escort.push(unit);
        }
    }
    if !escort.is_empty() {
        orders.extend(formation(w, player, &escort, meeting))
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
    fn installed_lc6_assault() -> std::io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_lcmission6")?;
        let params = data.parameters()?;
        for fog in [true, false] {
            let mut game = Session::lc6(land.clone(), &mission, &params, &data, 12)?;
            if fog {
                game = game.with_fog()?;
            }
            let mut previous = (false, false, false);
            while !game.finished() && game.world().tick() < 40_000 {
                let Objective::Lc6(goal) = game.objective() else {
                    unreachable!()
                };
                let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
                for p in [Player(0), LC] {
                    let mut source =
                        OrderSource::new(MachineId(p.0), game.next_sequences()[usize::from(p.0)])
                            .unwrap();
                    for cmd in lc6_orders(game.world(), p, goal) {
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
                let state = (goal.controls(), w.lc6_guard().is_some(), goal.enemy_ai());
                if previous != state || w.tick().is_multiple_of(5000) || game.finished() {
                    previous = state;
                    eprintln!(
                        "LC6 fog={fog} t={} released={} truck {:?} guard {:?}",
                        w.tick(),
                        w.lc6_released(),
                        w.lc6_target()
                            .and_then(|id| w.unit(id))
                            .map(|u| (u.pos(), u.hp())),
                        w.lc6_guard()
                            .and_then(|id| w.unit(id))
                            .map(|u| (u.pos(), u.hp()))
                    );
                    let bytes = game.save();
                    game = Session::restore(land.clone(), &bytes)?;
                    assert!(game.save() == bytes);
                }
            }
            let Objective::Lc6(goal) = game.objective() else {
                unreachable!()
            };
            eprintln!(
                "LC6 fog={fog} finish {:?} {:?}",
                goal.result_tick(),
                goal.goals()
            );
            assert_eq!(goal.outcome(), Some(true));
        }
        Ok(())
    }
}
