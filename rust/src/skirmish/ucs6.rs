//! Build and mine around the starting camp until the convoy arrives.
//! The three commanders use ordinary visible contacts and movement orders.
use super::{build_order, formation, ucs5::ore};
use crate::{
    objective::Ucs6,
    turns::ORDERS_PER_MACHINE,
    world::{Command, Player, Pos, World},
};
use std::cmp::Reverse;
const UCS: Player = Player(1);
const ED: Player = Player(0);
const LC: Player = Player(2);

pub fn ucs6_orders(w: &World, player: Player, mission: Ucs6) -> Vec<Command> {
    if !mission.may_order(player) || mission.outcome().is_some() {
        return vec![];
    }
    let Some(base) = w.ucs6_point(8) else {
        return vec![];
    };
    let Some(meeting) = w.ucs6_point(7) else {
        return vec![];
    };
    let own = || w.units().filter(|u| u.player() == player);
    let mut budget = w.credits(player);
    let mut orders = vec![];
    let mut column = vec![];
    let mut searches = vec![];
    let mut claimed = own()
        .filter_map(|u| match u.command() {
            Some(Command::Harvest { at, .. }) => Some(at),
            _ => None,
        })
        .collect::<Vec<_>>();
    let factories = own().filter(|u| u.is_factory()).count();
    let enemy = if mission.transferred() { LC } else { ED };
    let goal = if mission.transferred() {
        // Scouting can reveal this whole district during the ED battle.
        // Sweep LC even where there are no more dark cells to explore.
        let sweep = [
            Pos { x: 152, y: 109 },
            Pos { x: 164, y: 95 },
            Pos { x: 146, y: 90 },
            Pos { x: 141, y: 113 },
            Pos { x: 168, y: 116 },
        ];
        let elapsed = w
            .tick()
            .saturating_add(38_000)
            .saturating_sub(u64::from(mission.timer()));
        sweep[(elapsed / 3000 % sweep.len() as u64) as usize]
    } else {
        meeting
    };
    let contacts = w
        .visible_units(player)
        .filter(|u| w.hostile(player, u.player()))
        .collect::<Vec<_>>();
    for u in own() {
        let unit = u.id();
        if u.is_builder() {
            if factories < 2
                && let Some((cmd, cost)) = build_order(w, u, budget)
            {
                budget -= cost;
                orders.push(cmd);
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
        if u.building().is_some() || w.ucs6_arrival(u) == Some(0) {
            continue;
        }
        if player == UCS && !mission.convoy() {
            if factories > 0
                && !matches!(u.command(), Some(Command::Harvest { .. }))
                && let Some(at) = ore(w, u.pos(), base, &claimed)
            {
                claimed.push(at);
                orders.push(Command::Harvest { unit, at });
            }
            continue;
        }
        if u.weapon_damage().is_none() {
            continue;
        }
        // On an open map distant emplacements are always visible. Clear
        // threats within each eight-tile band before crossing the map.
        let target = contacts
            .iter()
            .filter(|v| {
                if player == UCS {
                    v.weapon_damage().is_some() && u.firing_gap(v) <= 12
                        || v.player() == enemy && v.building().is_some()
                } else {
                    u.firing_gap(v) <= 2
                }
            })
            .min_by_key(|v| {
                (
                    if w.fog_enabled() {
                        0
                    } else {
                        u.firing_gap(v) / 8
                    },
                    Reverse(v.weapon_damage()),
                    u.firing_gap(v),
                    v.hp(),
                    v.id(),
                )
            });
        let cmd = if let Some(v) = target {
            Command::Attack {
                unit,
                target: v.id(),
            }
        } else if player == UCS {
            if mission.transferred() || !w.explored(player, goal) && u.pos().distance(goal) > 12 {
                let regroup = match u.command() {
                    Some(Command::Move { .. }) => w.tick().is_multiple_of(500),
                    None if mission.transferred() => w.tick().is_multiple_of(100),
                    _ => true,
                };
                if regroup {
                    column.push(unit);
                }
                continue;
            }
            if let Some(Command::Move { to, .. }) = u.command()
                && !w.explored(player, to)
            {
                searches.push(to);
                continue;
            }
            let Some(to) = w.scout(u, Some(goal), &searches) else {
                continue;
            };
            searches.push(to);
            Command::Move { unit, to }
        } else {
            continue;
        };
        if u.command() != Some(cmd) {
            orders.push(cmd);
        }
    }
    if !column.is_empty() {
        orders.extend(formation(w, player, &column, goal));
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
    fn installed_ucs6_assault() -> std::io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_ucsmission6")?;
        let params = data.parameters()?;
        for fog in [false, true] {
            let mut game = Session::ucs6(land.clone(), &mission, &params, &data, 12)?;
            if fog {
                game = game.with_fog()?;
            }

            let mut history = (false, false, false);
            while !game.finished() && game.world().tick() < 110_000 {
                let Objective::Ucs6(m) = game.objective() else {
                    unreachable!()
                };
                let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
                for p in [ED, UCS, LC] {
                    let mut source =
                        OrderSource::new(MachineId(p.0), game.next_sequences()[usize::from(p.0)])
                            .unwrap();
                    let commands = ucs6_orders(game.world(), p, m);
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
                let state = (m.controls(), m.transferred(), game.world().income(UCS) > 0);
                if history != state || game.world().tick().is_multiple_of(10_000) {
                    history = state;
                    let checkpoint = game.save();
                    game = Session::restore(land.clone(), &checkpoint)?;
                    assert_eq!(checkpoint, game.save());
                }
            }
            let Objective::Ucs6(m) = game.objective() else {
                unreachable!()
            };
            eprintln!(
                "UCS6 fog={fog} finish {:?} {:?}",
                m.result_tick(),
                m.goals()
            );

            assert!(game.world().ucs6_trucks().into_iter().flatten().count() >= 3);
            assert_eq!(history, (true, true, true));
            assert_eq!(m.goals(), [1, 1, 1, 1, 0, 1]);
            assert_eq!(m.outcome(), Some(true));
        }
        Ok(())
    }
}
