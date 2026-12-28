//! Local defense while the installed mission directs the larger assaults.
use crate::{
    objective::Lc10,
    turns::ORDERS_PER_MACHINE,
    world::{Command, Player, World},
};
const LC: Player = Player(1);
pub fn lc10_orders(w: &World, p: Player, goal: Lc10) -> Vec<Command> {
    if !goal.may_order(p) || !w.tick().is_multiple_of(if p == LC { 20 } else { 100 }) {
        return vec![];
    }
    let own = || {
        w.units()
            .filter(|u| u.player() == p && !w.lc10_scripted(u.id()))
    };
    let mut orders = vec![];
    if p == LC {
        let mut funds = w.credits(p);
        let mut count = own().filter(|u| u.building().is_none()).count();
        for producer in own().filter(|u| u.production() == Some((0, 0))) {
            if count >= 150 {
                break;
            }
            let unit = producer.id();
            let price = w.vehicle_cost(unit);
            if price <= funds && w.powered(unit) {
                orders.push(Command::Produce { unit });
                funds -= price;
                count += 1;
            }
        }
    }
    let targets = w
        .visible_units(p)
        // The UCS bot fights the LC army. It leaves the scripted ED
        // finale alone. A human UCS player can still intercept the convoy.
        .filter(|u| u.player() != p && !w.lc10_scripted(u.id()))
        .collect::<Vec<_>>();
    let mut rank = 0i16;
    let mut focus = std::collections::BTreeMap::new();
    for u in own().filter(|u| {
        u.building().is_none()
            && u.weapon_damage().is_some()
            && u.layer() == crate::mission::Layer::Surface
    }) {
        rank += 1;
        let best = targets
            .iter()
            .filter(|e| u.can_attack(e) && u.firing_gap(e) <= if p == LC { 3 } else { 4 })
            .min_by_key(|e| {
                (
                    e.building().is_some(),
                    u.firing_gap(e),
                    if p == LC {
                        focus.get(&e.id()).copied().unwrap_or(0) / 8
                    } else {
                        0
                    },
                    e.hp(),
                    e.id(),
                )
            });
        if let Some(e) = best {
            *focus.entry(e.id()).or_insert(0u16) += 1;
            let cmd = Command::Attack {
                unit: u.id(),
                target: e.id(),
            };
            if u.command() != Some(cmd) {
                orders.push(cmd);
            }
        } else if p == LC
            && u.command().is_none()
            && w.tick().is_multiple_of(500)
            && let Some(hold) = w.lc10_point(12)
        {
            // Clear the factory exits. Form a screen west of the rear base.
            let dest = crate::world::Pos {
                x: hold.x.saturating_add_signed(rank % 10 - 14),
                y: hold.y.saturating_add_signed(rank / 10 - 7),
            };
            if (u.pos().x.abs_diff(dest.x) > 4 || u.pos().y.abs_diff(dest.y) > 4)
                && w.can_stand(u, dest)
                && w.visible_unit_at(p, dest).is_none()
            {
                orders.push(Command::Move {
                    unit: u.id(),
                    to: dest,
                });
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
    fn installed_lc10_assault() -> std::io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_lcmission10")?;
        let params = data.parameters()?;
        for fog in [true, false] {
            let mut game = Session::lc10(land.clone(), &mission, &params, &data, 12)?;
            if fog {
                game = game.with_fog()?;
            }
            let mut previous = [0; 5];
            while !game.finished() && game.world().tick() < 96_000 {
                let Objective::Lc10(goal) = game.objective() else {
                    unreachable!()
                };
                let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
                for p in [Player(0), LC] {
                    let mut source =
                        OrderSource::new(MachineId(p.0), game.next_sequences()[usize::from(p.0)])
                            .unwrap();
                    for cmd in lc10_orders(game.world(), p, goal) {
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
                let state = w.lc10_issued();
                if previous != state || w.tick().is_multiple_of(30000) || game.finished() {
                    previous = state;
                    let bytes = game.save();
                    game = Session::restore(land.clone(), &bytes)?;
                    assert!(game.save() == bytes);
                }
            }
            let Objective::Lc10(goal) = game.objective() else {
                unreachable!()
            };

            assert_eq!(goal.outcome(), Some(true));
        }
        Ok(())
    }
}
