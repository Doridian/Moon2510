//! ED4 starts with a plant and two bases, but no armed troops.
use super::layout;
use crate::objective::Ed4;
use crate::turns::ORDERS_PER_MACHINE;
use crate::world::{Building, Command, Player, World};

const ED: Player = Player(1);
const UCS: Player = Player(0);

pub fn ed4_orders(w: &World, player: Player, mission: Ed4) -> Vec<Command> {
    if mission.goals()[1] != 0 || player == UCS && !mission.enemy_ai() {
        return Vec::new();
    }
    let own = || w.units().filter(|u| u.player() == player);
    let enemies: Vec<_> = w
        .visible_units(player)
        .filter(|u| u.player() != player)
        .collect();
    let mut commands = vec![];
    let mut searches = vec![];
    if player == ED {
        economy(w, mission, &mut commands);
    }
    for (rank, u) in own().filter(|u| u.weapon_damage().is_some()).enumerate() {
        let unit = u.id();
        let target = enemies
            .iter()
            .filter(|e| u.can_attack(e) && (player == ED || u.firing_gap(e) <= 2))
            .min_by_key(|e| {
                (
                    u.firing_gap(e),
                    e.weapon_damage().is_none(),
                    e.building().is_none(),
                    e.hp(),
                    e.id(),
                )
            });
        let cmd = if let Some(e) = target {
            Command::Attack {
                unit,
                target: e.id(),
            }
        } else if player == ED {
            // The briefing marks four UCS sites as explored. When scouting
            // runs out of new tiles, revisit them to find buildings back in fog.
            let patrol = mission.point(rank % 4).filter(|_| w.fog_enabled());
            if matches!(u.command(), Some(Command::Move { to, .. }) if !w.explored(ED, to) || Some(to) == patrol)
            {
                continue;
            }
            let marker = [3, 2, 1, 0, 5, 4]
                .into_iter()
                .filter_map(|i| mission.point(i))
                .find(|&p| !w.explored(ED, p));
            let Some(to) = w.scout(u, marker, &searches).or(patrol) else {
                continue;
            };
            if to == u.pos() {
                continue;
            }
            searches.push(to);
            Command::Move { unit, to }
        } else {
            continue;
        };
        if u.command() != Some(cmd) {
            commands.push(cmd);
        }
    }
    commands.truncate(ORDERS_PER_MACHINE as usize);
    commands
}

fn economy(w: &World, mission: Ed4, commands: &mut Vec<Command>) {
    let own = || w.units().filter(|u| u.player() == ED);
    let count = |kind| {
        own()
            .filter(|u| u.building() == Some(kind) && !u.is_outpost())
            .count()
    };
    // The eighth building triggers attacks on both fronts. Send the light
    // tanks ahead and start mining once both southern approaches have
    // been explored or are within a tank's normal daylight sight radius.
    let staged = mission.goals()[0] != 0
        || count(Building::Mine) != 0
        || [4, 5].into_iter().all(|i| {
            mission.point(i).is_some_and(|at| {
                w.explored(ED, at)
                    || own().any(|u| {
                        u.weapon_damage().is_some()
                            && u.pos().distance(at) <= 4 * u16::from(u.sight())
                    })
            })
        });
    let mut budget = w.credits(ED);
    if let Some(builder) = own().find(|u| u.is_builder())
        && builder.construction().is_none()
    {
        let next = [
            (Building::Factory, 2),
            (Building::PowerPlant, 2),
            (Building::Mine, usize::from(staged)),
            (Building::Refinery, usize::from(staged)),
        ]
        .into_iter()
        .find(|&(k, n)| count(k) < n);
        if let Some((k, _)) = next
            && let Some(cost) = w.construction_cost(k)
            && budget >= cost
        {
            let unit = builder.id();
            if let Some(at) = layout::placement(w, builder, k) {
                commands.push(Command::Construct {
                    unit,
                    at,
                    building: k,
                });
                budget -= cost;
            } else if let Some(to) = layout::relocate(w, builder, k) {
                commands.push(Command::Move { unit, to });
            }
        }
    }
    let mut carriers = own().filter(|u| u.is_carrier()).count();

    for f in own() {
        if !f.is_factory()
            && let Some((n, _)) = f.production()
        {
            carriers += usize::from(n);
        }
    }
    let mine = own().find(|u| u.building() == Some(Building::Mine));
    let refinery = count(Building::Refinery) > 0;
    // Reserve enough to open the ore route, including one carrier from
    // each base, before allocating more credits to the factories.
    let works = [Building::Mine, Building::Refinery]
        .into_iter()
        .filter(|&kind| count(kind) == 0)
        .filter_map(|kind| w.construction_cost(kind))
        .fold(0u32, u32::saturating_add);
    let carrier_cost = own()
        .find(|u| u.production().is_some() && !u.is_factory())
        .map_or(0, |u| w.vehicle_cost(u.id()));
    for u in own() {
        let unit = u.id();
        if u.production() == Some((0, 0)) && w.powered(unit) {
            let cost = w.vehicle_cost(unit);
            if budget < cost {
                continue;
            }
            if u.is_factory() {
                let reserve = works.saturating_add(
                    carrier_cost.saturating_mul(2u32.saturating_sub(carriers as u32)),
                );
                if budget - cost < reserve {
                    continue;
                }
            } else {
                if !refinery || mine.is_none() || carriers >= 2 {
                    continue;
                }
                carriers += 1;
            }
            budget -= cost;
            commands.push(Command::Produce { unit });
        } else if u.is_carrier()
            && refinery
            && let Some(m) = mine
            && u.command().is_none()
            && (u.cargo() > 0 || w.mine_deposit(m.pos()).is_some())
        {
            commands.push(Command::Harvest { unit, at: m.pos() });
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::archive::Archive;
    use crate::objective::Objective;
    use crate::session::Session;
    use crate::turns::{Host, MachineId, OrderSource};
    use std::io;

    #[test]
    #[ignore = "set MOON_WD to local WDFiles and run in release mode"]
    fn installed_ed4_assault() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_edmission4")?;
        let params = data.parameters()?;
        for fog in [true, false] {
            let mut game = Session::ed4(land.clone(), &mission, &params, &data, 12)?;
            if fog {
                game = game.with_fog()?;
            }
            let (mut built, mut wave, mut cargo) = (false, false, false);
            while !game.finished() && game.world().tick() < 125_000 {
                let Objective::Ed4(m) = game.objective() else {
                    unreachable!()
                };
                let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
                for p in [UCS, ED] {
                    let mut source =
                        OrderSource::new(MachineId(p.0), game.next_sequences()[usize::from(p.0)])
                            .unwrap();
                    for cmd in ed4_orders(game.world(), p, m) {
                        if let Command::Attack { target, .. } = cmd {
                            assert!(
                                game.world()
                                    .visible_unit(p, game.world().unit(target).unwrap())
                            );
                        }
                        host.submit(source.issue(cmd).unwrap()).unwrap();
                    }
                }
                game.advance(host.seal().unwrap())?;
                let Objective::Ed4(m) = game.objective() else {
                    unreachable!()
                };
                let loading = game.world().units().any(|u| u.cargo() != 0);
                if !built && m.goals()[0] == 1 || !wave && m.target().is_some() || !cargo && loading
                {
                    eprintln!(
                        "ED4 fog={fog} t={} goals {:?} wave {:?} cargo {loading}",
                        game.world().tick(),
                        m.goals(),
                        m.target()
                    );
                    let checkpoint = game.save();
                    game = Session::restore(land.clone(), &checkpoint)?;
                    assert_eq!(game.save(), checkpoint);
                    built |= m.goals()[0] == 1;
                    wave |= m.target().is_some();
                    cargo |= loading;
                }
            }
            let Objective::Ed4(m) = game.objective() else {
                unreachable!()
            };
            eprintln!(
                "ED4 fog={fog} end {:?}, credits {}, remaining armies {:?} {:?}",
                m.result_tick(),
                game.world().credits(ED),
                game.world().conquest_counts(ED),
                game.world().conquest_counts(UCS)
            );
            assert!(built && cargo);
            assert_eq!(m.outcome(), Some(true));
        }
        Ok(())
    }
}
