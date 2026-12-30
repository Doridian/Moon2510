//! Advance on the briefing markers, then search remaining unexplored ground.
//! LC raiders follow scripted AttackOnPoint orders until they see local targets.
use super::layout;
use crate::objective::Ed10;
use crate::turns::ORDERS_PER_MACHINE;
use crate::world::{Building, Command, Player, World};

const ED: Player = Player(1);
#[cfg(test)]
const LC: Player = Player(0);

pub fn ed10_orders(w: &World, player: Player, mission: Ed10) -> Vec<Command> {
    if !mission.may_order(player) || mission.outcome().is_some() {
        return vec![];
    }
    let own = || w.units().filter(|u| u.player() == player);
    let mut commands = vec![];
    let mut searches = vec![];
    let assigned = if player == ED {
        if own().filter(|u| u.is_factory()).count() < 8
            && let Some(unit) = own()
                .find(|u| u.is_builder() && u.construction().is_none() && u.command().is_none())
            && w.construction_cost(Building::Factory)
                .is_some_and(|cost| w.credits(ED) >= cost)
        {
            let building = Building::Factory;
            if let Some(at) = layout::placement(w, unit, building) {
                commands.push(Command::Construct {
                    unit: unit.id(),
                    at,
                    building,
                });
            } else if let Some(to) = layout::relocate(w, unit, building) {
                commands.push(Command::Move {
                    unit: unit.id(),
                    to,
                });
            }
        }
        super::ed6::economy(w, &mut commands, 75);
        super::ed7::supply(w, &mut commands)
    } else {
        Vec::new()
    };
    let enemies = w
        .visible_units(player)
        .filter(|u| u.player() != player)
        .collect::<Vec<_>>();
    // Once contact is lost, repeat a sweep along the two approach routes.
    // Even fully explored ground can hide a raid that moved after scouting.
    let mut scouts = Vec::new();
    let mut intercept = Vec::new();
    // Converge on the ground approach before each raid, then cover
    // the units still arriving. The mission timer clears when fewer
    // than ten structures remain. Never scout a hidden unit by ID.
    let eta = u64::from(mission.timers()[1]).saturating_sub(w.tick());
    let mobilize = player == ED && ((1..=3_000).contains(&eta) || eta >= 14_500 - 1_800);
    for u in own().filter(|u| u.weapon_damage().is_some()) {
        let unit = u.id();
        if super::keep_beam(u, &enemies) {
            continue;
        }
        let empty = if player == ED {
            [w.supply_empty(unit, false), w.supply_empty(unit, true)]
        } else {
            [false; 2]
        };
        let target = enemies
            .iter()
            .filter(|e| u.can_attack(e) && !empty[usize::from(e.airborne())])
            .filter(|e| {
                if mobilize {
                    return e.weapon_damage().is_some()
                        || u.firing_gap(e) == 0 && e.building().is_none();
                }
                u.firing_gap(e) <= 2
                    || player == ED
                        && (e.weapon_damage().is_some()
                            || !w.fog_enabled()
                            // Keep vehicles clearing their own stronghold.
                            // Chasing distant buildings pulls the front apart
                            // and leaves both depots active for the next wave.
                            || u.pos().distance(e.pos()) <= 16)
            })
            .min_by_key(|e| {
                let unarmed = e.weapon_damage().is_none();
                let laser = player == ED && u.thermal_weapon();
                let mut score = u.firing_gap(e);
                // Prefer nearby armed contacts. The heavy LC cannon
                // can destroy an ED tank in two shots, so close with
                // it even if another target is already in reach.
                if unarmed {
                    score += if player == ED { 3 } else { 10 };
                }
                if laser && e.weapon_damage().unwrap_or(0) < 1_000 {
                    score += 10;
                }
                if player == ED && !e.airborne() && u.anti_air_damage().is_some() && !empty[1] {
                    score += 1;
                }
                // Use the hull rating, without reading enemy heat.
                let toughness = if laser && !e.airborne() {
                    e.temperature().map_or(e.hp(), |(_, limit)| limit)
                } else {
                    e.hp()
                };
                (score, unarmed, e.building().is_none(), toughness, e.id())
            });
        let cmd = if let Some(e) = target {
            Command::Attack {
                unit,
                target: e.id(),
            }
        } else if player == ED
            && let Some(Command::Attack { target, .. }) = u.command()
            && enemies
                .iter()
                .any(|e| e.id() == target && empty[usize::from(e.airborne())])
        {
            Command::Stop { unit }
        } else if mobilize {
            intercept.push(unit);
            continue;
        } else if player == ED {
            if enemies.is_empty()
                && (12..14).all(|i| w.ed10_point(i).is_some_and(|at| w.explored(ED, at)))
            {
                scouts.push(unit);
                continue;
            }
            if matches!(u.command(), Some(Command::Move { to, .. }) if !w.explored(ED, to)) {
                continue;
            }

            if !w.tick().is_multiple_of(50) {
                continue;
            }
            let marker = (12..14)
                .filter_map(|i| w.ed10_point(i))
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
            commands.push(cmd)
        }
    }
    if !intercept.is_empty()
        && w.tick().is_multiple_of(200)
        && let Some(at) = w.ed10_point(13)
    {
        commands.extend(super::formation(w, ED, &intercept, at));
    }
    if !scouts.is_empty() && w.tick().is_multiple_of(250) {
        let leg = (w.tick() / 2500) as usize;
        for (idx, group) in scouts.chunks(scouts.len().div_ceil(2)).enumerate() {
            let route = if idx == 0 {
                [12, 14, 3, 7]
            } else {
                [19, 13, 9, 5]
            };
            if let Some(at) = w.ed10_point(route[leg % 4]) {
                commands.extend(super::formation(w, ED, group, at))
            }
        }
    }
    // Give the tanks time to reach both groups of buildings before the
    // first raid. Scout the briefing markers once with spare couriers
    // while the others continue supplying the advance.
    if player == ED && w.fog_enabled() && w.tick() == 9_000 {
        for (u, i) in own()
            .filter(|u| w.supply_payload(u.id()) == Some(500) && u.command().is_none())
            .zip([7, 9, 11, 3, 6, 0, 2])
        {
            if !assigned.contains(&u.id())
                && let Some(to) = w.ed10_point(i)
                && u.pos() != to
            {
                commands.push(Command::Move { unit: u.id(), to });
            }
        }
    }
    commands.truncate(ORDERS_PER_MACHINE as usize);
    commands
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
    fn installed_ed10_assault() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_edmission10")?;
        let params = data.parameters()?;
        for fog in [true, false] {
            let mut game = Session::ed10(land.clone(), &mission, &params, &data, 12)?;
            if fog {
                game = game.with_fog()?;
            }
            let mut prev = (false, false);
            while !game.finished() && game.world().tick() < 82_000 {
                let Objective::Ed10(m) = game.objective() else {
                    unreachable!()
                };
                let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
                for p in [LC, ED] {
                    let mut source =
                        OrderSource::new(MachineId(p.0), game.next_sequences()[usize::from(p.0)])
                            .unwrap();
                    let mut flights = std::collections::BTreeSet::new();
                    for cmd in ed10_orders(game.world(), p, m) {
                        if let Command::Move { unit, .. } = cmd
                            && game.world().supply_payload(unit).is_some()
                        {
                            assert!(flights.insert(unit), "duplicate courier order for {unit:?}");
                        }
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
                let Objective::Ed10(m) = game.objective() else {
                    unreachable!()
                };
                let w = game.world();
                let now = (m.controls(), m.timers()[1] != 0);
                if now != prev || game.finished() || w.tick().is_multiple_of(2500) {
                    eprintln!(
                        "ED10 fog={fog} t={} {now:?} armies {:?} {:?} {:?} goals {:?}",
                        w.tick(),
                        w.conquest_counts(LC),
                        w.conquest_counts(ED),
                        (
                            w.credits(ED),
                            w.units()
                                .filter(|u| u.player() == ED && u.weapon_damage().is_some())
                                .count()
                        ),
                        m.goals()
                    );
                    let checkpoint = game.save();
                    game = Session::restore(land.clone(), &checkpoint)?;
                    assert!(game.save() == checkpoint);
                    prev = now;
                }
            }
            let Objective::Ed10(m) = game.objective() else {
                unreachable!()
            };
            eprintln!("ED10 fog={fog} result at {:?}", m.result_tick());
            assert_eq!(m.outcome(), Some(true));
        }
        Ok(())
    }
}
