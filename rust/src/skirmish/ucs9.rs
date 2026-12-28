//! The ED column attacks from the north while UCS builds up to the west.
use super::build_order;
use crate::objective::Ucs9;
use crate::turns::ORDERS_PER_MACHINE;
use crate::world::{Command, Player, Pos, World};
#[cfg(test)]
const HUMAN: Player = Player(1);

pub fn ucs9_orders(w: &World, player: Player, mission: Ucs9) -> Vec<Command> {
    if !mission.may_order(player) || mission.outcome().is_some() {
        return vec![];
    }
    coalition_orders(w, player)
}

pub(super) fn coalition_orders(w: &World, player: Player) -> Vec<Command> {
    let commander = w.ucs9_commander();
    let own = || w.units().filter(|u| u.player() == player);
    let mut budget = w.credits(player);
    let factories = own().filter(|u| u.is_factory()).count();
    let contacts = w
        .visible_units(player)
        .filter(|u| w.hostile(player, u.player()))
        .collect::<Vec<_>>();
    let mut searches = vec![];
    let mut orders = vec![];
    for u in own() {
        let unit = u.id();
        if u.is_builder() {
            if factories < 2
                && let Some((cmd, cost)) = build_order(w, u, budget)
            {
                budget -= cost;
                orders.push(cmd)
            }
            continue;
        }
        if u.is_factory()
            && w.powered(unit)
            && u.production() == Some((0, 0))
            && budget >= w.vehicle_cost(unit)
        {
            budget -= w.vehicle_cost(unit);
            orders.push(Command::Produce { unit });
            continue;
        }
        if u.weapon_damage().is_none() {
            continue;
        }
        let guard = commander == Some(unit);
        let target = contacts
            .iter()
            .filter(|e| u.can_attack(e))
            .filter(|e| {
                if guard {
                    u.firing_gap(e) == 0
                } else if player == Player(0) {
                    u.firing_gap(e) <= 3
                } else {
                    true
                }
            })
            .min_by_key(|e| {
                // With full map knowledge, chasing every distant armed
                // arrival can keep the column marching back and forth.
                let gap = u.firing_gap(e);
                (
                    gap > 0,
                    gap.saturating_sub(5),
                    e.weapon_damage().is_none(),
                    gap,
                    e.hp(),
                    e.id(),
                )
            });
        let cmd = if let Some(t) = target {
            Command::Attack {
                unit,
                target: t.id(),
            }
        } else if !guard && player != Player(0) {
            if matches!(u.command(),Some(Command::Move{to,..}) if !w.visible(player,to)) {
                continue;
            }
            let marker = [
                (134, 185),
                (149, 197),
                (118, 207),
                (157, 221),
                (119, 224),
                (141, 237),
                (177, 212),
                (106, 194),
                (165, 235),
            ]
            .into_iter()
            .map(|(x, y)| Pos { x, y })
            .find(|&p| !w.explored(player, p) && !searches.contains(&p));
            let Some(to) = w.scout(u, marker, &searches) else {
                continue;
            };
            searches.push(to);
            Command::Move { unit, to }
        } else {
            continue;
        };
        if u.command() != Some(cmd) {
            orders.push(cmd)
        }
    }
    orders.truncate(ORDERS_PER_MACHINE as usize);
    orders
}

#[cfg(test)]
mod tests {
    const GOLAN: Player = Player(0);
    const ED: Player = Player(2);
    use super::*;
    use crate::{
        archive::Archive,
        objective::Objective,
        session::Session,
        turns::{Host, MachineId, OrderSource},
    };

    #[test]
    #[ignore = "set MOON_WD to local WDFiles and run in release mode"]
    fn installed_ucs9_assault() -> std::io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_ucsmission9")?;
        let params = data.parameters()?;
        for fog in [true, false] {
            let mut game = Session::ucs9(land.clone(), &mission, &params, &data, 12)?;
            if fog {
                game = game.with_fog()?;
            }

            while !game.finished() && game.world().tick() < 50000 {
                let Objective::Ucs9(m) = game.objective() else {
                    unreachable!()
                };
                let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
                for p in [GOLAN, HUMAN, ED] {
                    let mut source =
                        OrderSource::new(MachineId(p.0), game.next_sequences()[usize::from(p.0)])
                            .unwrap();
                    let commands = ucs9_orders(game.world(), p, m);
                    for cmd in commands {
                        assert!(m.may_order(p));
                        if let Command::Harvest { at, .. } = cmd {
                            assert!(game.world().visible(p, at));
                        }
                        if let Command::Attack { target, .. } = cmd {
                            let w = game.world();
                            let enemy = w.unit(target).unwrap();
                            assert!(w.visible_unit(p, enemy));
                        }
                        host.submit(source.issue(cmd).unwrap()).unwrap();
                    }
                }
                game.advance(host.seal().unwrap())?;
                if matches!(game.world().tick(), 105 | 6000 | 12000) {
                    let bytes = game.save();
                    game = Session::restore(land.clone(), &bytes)?;
                    assert_eq!(bytes, game.save());
                }
            }
            assert!(
                game.objective().complete(),
                "fog {fog}: {:?}",
                game.objective()
            );
        }
        Ok(())
    }
}
