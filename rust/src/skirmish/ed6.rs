//! Hide the trucks west of the base before sending them south. Only the ground
//! faction's buildings block the extraction.
use crate::objective::Ed6;
use crate::turns::ORDERS_PER_MACHINE;
use crate::world::{Building, Command, Player, Pos, UnitId, World};

const ED: Player = Player(1);
const ENEMY: Player = Player(0);

pub fn ed6_orders(w: &World, player: Player, m: Ed6) -> Vec<Command> {
    if !m.may_order(player) || m.outcome().is_some() {
        return vec![];
    }
    let mut commands = vec![];
    let mut searches = vec![];
    if player == ED {
        if m.enabled()[2] {
            for (id, i) in w.ed6_trucks().into_iter().flatten().zip([7, 8]) {
                if let Some(to) = w.ed6_point(i)
                    && let Some(u) = w.unit(id)
                    && u.pos().distance(to) > 1
                    && u.command().is_none()
                {
                    commands.push(Command::Move { unit: id, to });
                }
            }
        } else {
            for (unit, y) in w.ed6_trucks().into_iter().flatten().zip([24, 26, 28]) {
                let to = crate::world::Pos { x: 50, y };
                if w.unit(unit)
                    .is_some_and(|u| u.pos().distance(to) > 2 && u.command().is_none())
                {
                    commands.push(Command::Move { unit, to });
                }
            }
            economy(w, &mut commands, 75);
        }
    }
    let enemies: Vec<_> = w
        .visible_units(player)
        .filter(|u| w.hostile(player, u.player()))
        .collect();
    for u in w
        .units()
        .filter(|u| u.player() == player && u.weapon_damage().is_some())
    {
        let unit = u.id();
        let target = enemies
            .iter()
            .filter(|e| u.can_attack(e))
            .filter(|e| {
                u.firing_gap(e) <= 2
                    || player == ED && e.player() == ENEMY && e.building().is_some()
            })
            .min_by_key(|e| (u.firing_gap(e), e.weapon_damage().is_none(), e.hp(), e.id()));
        let cmd = if let Some(e) = target {
            Command::Attack {
                unit,
                target: e.id(),
            }
        } else if player == ED && !m.enabled()[2] {
            if matches!(u.command(),Some(Command::Move{to,..}) if !w.explored(ED,to)) {
                continue;
            }
            let marker = [7, 8, 11, 12, 10]
                .into_iter()
                .filter_map(|i| w.ed6_point(i))
                .find(|&p| !w.explored(ED, p));
            let Some(to) = w.scout(u, marker, &searches) else {
                continue;
            };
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

pub(super) fn economy(w: &World, commands: &mut Vec<Command>, limit: usize) {
    let own = || w.units().filter(|u| u.player() == ED);
    // The builder already has first claim on this turn's credits.
    // Replace a lost supply fleet before spending the rest on tanks.
    let mut budget = w.credits(ED);
    for command in commands.iter() {
        if let Command::Construct { building, .. } = command {
            budget = budget.saturating_sub(w.construction_cost(*building).unwrap_or_default());
        }
    }
    if let Some(cost) = w.courier_cost()
        && budget >= cost
        && let Some(unit) = w.replacement_courier()
    {
        commands.push(Command::ProduceCourier { unit });
        budget -= cost;
    }
    let mut count = own().filter(|u| u.weapon_damage().is_some()).count();
    let mut factories = own().filter(|u| u.is_factory()).collect::<Vec<_>>();
    // The western ED7 approach needs reinforcements before the next
    // mixed wave. Preserve ID order on ties and on other maps.
    if let Some(entry) = w.ed7_point(5) {
        factories.sort_by_key(|u| u.pos().distance(entry));
    }
    for f in factories {
        let cost = w.vehicle_cost(f.id());
        if count < limit && budget >= cost && f.production() == Some((0, 0)) && w.powered(f.id()) {
            commands.push(Command::Produce { unit: f.id() });
            budget -= cost;
            count += 1;
        }
    }
    let carriers = || own().filter(|u| u.is_carrier());
    let mut idle = carriers().filter(|u| u.command().is_none()).peekable();
    if idle.peek().is_none() || !own().any(|u| u.building() == Some(Building::Refinery)) {
        return;
    }
    let mut routes: Vec<_> = own()
        .filter(|m| m.building() == Some(Building::Mine))
        .map(|m| {
            let at = m.pos();
            let id = m.id();
            // An unpowered mine can still release a completed load.
            let working = w.mine_available(at) && w.powered(id);
            let pickup = if working && w.mine_deposit(at).is_some() {
                Pickup::Mining
            } else if working || matches!(w.ed_mining_at(id), Some((World::ED_MINE_TICKS, _))) {
                Pickup::Last
            } else {
                Pickup::None
            };
            let assigned = carriers()
                .filter(|u| matches!(u.command(), Some(Command::Harvest { at: p, .. }) if p == at))
                .count();
            Route {
                id,
                at,
                assigned,
                pickup,
            }
        })
        .collect();
    for u in idle {
        if let Some(at) = assign(&mut routes, u.pos(), u.cargo() != 0) {
            commands.push(Command::Harvest { unit: u.id(), at });
        }
    }
}

enum Pickup {
    Mining,
    Last,
    None,
}

struct Route {
    id: UnitId,
    at: Pos,
    assigned: usize,
    pickup: Pickup,
}

fn assign(routes: &mut [Route], from: Pos, loaded: bool) -> Option<Pos> {
    // A loaded carrier can deliver via an exhausted mine. Send at most
    // one empty carrier for a final load and spread the rest evenly.
    let pickup = |r: &Route| match r.pickup {
        Pickup::Mining => true,
        Pickup::Last => r.assigned == 0,
        Pickup::None => false,
    };
    let route = routes
        .iter_mut()
        .filter(|r| loaded || pickup(r))
        .min_by_key(|r| (!pickup(r), r.assigned, from.distance(r.at), r.id))?;
    route.assigned += 1;
    Some(route.at)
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
    fn carriers_share_working_mines_and_collect_the_last_load_once() {
        let from = Pos { x: 8, y: 9 };
        let near = Pos { x: 8, y: 8 };
        let far = Pos { x: 18, y: 8 };
        let mut routes = [
            Route {
                id: UnitId::new(1).unwrap(),
                at: near,
                assigned: 1,
                pickup: Pickup::Mining,
            },
            Route {
                id: UnitId::new(2).unwrap(),
                at: far,
                assigned: 0,
                pickup: Pickup::Mining,
            },
        ];
        for expected in [far, near, far] {
            assert_eq!(assign(&mut routes, from, false), Some(expected));
        }
        routes[0].pickup = Pickup::None;
        routes[0].assigned = 0;
        routes[1].pickup = Pickup::Last;
        routes[1].assigned = 0;
        assert_eq!(assign(&mut routes, from, true), Some(far));
        assert_eq!(assign(&mut routes, from, false), None);
        assert_eq!(assign(&mut routes, from, true), Some(near));
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles and run in release mode"]
    fn installed_ed6_assault() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_edmission6")?;
        let params = data.parameters()?;
        for fog in [true, false] {
            let mut game = Session::ed6(land.clone(), &mission, &params, &data, 12)?;
            if fog {
                game = game.with_fog()?;
            }
            let mut prev = (false, false, [false; 2]);
            while !game.finished() && game.world().tick() < 150_000 {
                let Objective::Ed6(m) = game.objective() else {
                    unreachable!()
                };
                let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
                for p in [ENEMY, ED, Player(2)] {
                    let mut source =
                        OrderSource::new(MachineId(p.0), game.next_sequences()[usize::from(p.0)])
                            .unwrap();
                    for cmd in ed6_orders(game.world(), p, m) {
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
                let Objective::Ed6(m) = game.objective() else {
                    unreachable!()
                };
                let w = game.world();
                let now = (m.controls(), m.enabled()[2], w.ed6_parked());
                if now != prev || game.finished() || w.tick().is_multiple_of(5000) {
                    eprintln!(
                        "ED6 fog={fog} t={} {now:?} armies {:?} {:?} {:?} goals {:?}",
                        w.tick(),
                        w.conquest_counts(ENEMY),
                        w.conquest_counts(ED),
                        w.conquest_counts(Player(2)),
                        m.goals()
                    );
                    let checkpoint = game.save();
                    game = Session::restore(land.clone(), &checkpoint)?;
                    assert!(game.save() == checkpoint);
                    prev = now;
                }
            }
            let Objective::Ed6(m) = game.objective() else {
                unreachable!()
            };
            eprintln!("ED6 fog={fog} result at {:?}", m.result_tick());
            assert_eq!(m.outcome(), Some(true));
            assert_eq!(m.result_tick(), Some(if fog { 30_854 } else { 31_157 }));
            assert_eq!(game.world().ed6_parked(), [true; 2]);
        }
        Ok(())
    }
}
