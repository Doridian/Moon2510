//! Approach Golan first from the east with the four mission units. The
//! escorts defend the technician without putting conventional fire on HQ.
use crate::{
    objective::Lc9,
    turns::ORDERS_PER_MACHINE,
    world::{Command, Player, World},
};
const LC: Player = Player(1);
pub fn lc9_orders(w: &World, p: Player, goal: Lc9) -> Vec<Command> {
    if !goal.may_order(p) || !(w.tick() == 35 || w.tick().is_multiple_of(100)) {
        return vec![];
    }
    let contacts = w
        .visible_units(p)
        .filter(|u| u.player() != p)
        .collect::<Vec<_>>();
    let mut orders = vec![];
    if p == LC
        && let (Some(lo), Some(hi)) = (w.lc9_point(4), w.lc9_point(5))
    {
        let hq = contacts.iter().find(|u| Some(u.id()) == w.lc9_hq());
        if goal.goals()[4] == 0
            && let Some(unit) = w.lc9_tech()
            && let Some(u) = w.unit(unit)
            && u.command().is_none()
            && !w.lc9_at_hq()
        {
            orders.push(Command::Move { unit, to: hi });
        }
        if goal.goals()[3] == 0 {
            for (i, unit) in w
                .lc9_ions()
                .into_iter()
                .enumerate()
                .filter_map(|(i, v)| v.map(|v| (i, v)))
            {
                let Some(u) = w.unit(unit) else { continue };
                let cmd = if let Some(target) = hq {
                    Command::Attack {
                        unit,
                        target: target.id(),
                    }
                } else {
                    let mut to = lo;
                    to.x += i as u16;
                    Command::Move { unit, to }
                };
                if u.command() != Some(cmd) {
                    orders.push(cmd);
                }
            }
        }
    }
    for u in w.units().filter(|u| {
        u.player() == p
            && u.building().is_none()
            && u.weapon_damage().is_some()
            && !w.lc9_is_ion(u.id())
    }) {
        let unit = u.id();
        let target = contacts
            .iter()
            .filter(|e| {
                u.can_attack(e)
                    && e.building().is_none()
                    && e.weapon_damage().is_some()
                    && u.firing_gap(e) < 8
            })
            .min_by_key(|e| (u.firing_gap(e), e.hp(), e.id()));
        if let Some(e) = target {
            let cmd = Command::Attack {
                unit,
                target: e.id(),
            };
            if u.command() != Some(cmd) {
                orders.push(cmd);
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
    fn installed_lc9_assault() -> std::io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_lcmission9")?;
        let params = data.parameters()?;
        for fog in [true, false] {
            let mut game = Session::lc9(land.clone(), &mission, &params, &data, 12)?;
            if fog {
                game = game.with_fog()?;
            }
            let mut previous = (false, false, false);
            while !game.finished() && game.world().tick() < 25_000 {
                let Objective::Lc9(goal) = game.objective() else {
                    unreachable!()
                };
                let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
                for p in [Player(0), LC] {
                    let mut source =
                        OrderSource::new(MachineId(p.0), game.next_sequences()[usize::from(p.0)])
                            .unwrap();
                    for cmd in lc9_orders(game.world(), p, goal) {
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
                let state = (goal.controls(), goal.goals()[4] == 1, goal.enemy_ai());
                if previous != state || w.tick().is_multiple_of(1000) || game.finished() {
                    previous = state;
                    let bytes = game.save();
                    game = Session::restore(land.clone(), &bytes)?;
                    assert!(game.save() == bytes);
                }
            }
            let Objective::Lc9(goal) = game.objective() else {
                unreachable!()
            };
            assert_eq!(goal.result_tick(), Some(1661));
            assert_eq!(goal.goals(), [1; 5]);
            assert_eq!(goal.outcome(), Some(true));
        }
        Ok(())
    }
}
