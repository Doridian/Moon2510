//! Overheat enemy structures, then send support vehicles
//! to the centers shown by the second briefing.
use crate::objective::Ed8;
use crate::turns::ORDERS_PER_MACHINE;
use crate::world::{Command, Player, Pos, Unit, World};
const ED: Player = Player(1);
#[cfg(test)]
const ENEMY: Player = Player(0);

// Return only unassigned workers. A unit already parked beside its
// target needs no move order but must stay idle until the capture poll.
pub(super) fn capture<'a>(
    w: &'a World,
    commands: &mut Vec<Command>,
    points: impl Iterator<Item = Pos>,
) -> Vec<&'a Unit> {
    let mut workers = w
        .units()
        .filter(|u| u.player() == ED && (u.is_carrier() || u.is_builder()))
        .collect::<Vec<_>>();
    for p in points {
        let seen = w.visible_unit_at(ED, p);
        if seen.is_some_and(|u| u.player() == ED) {
            continue;
        }
        let Some((idx, &u)) = workers
            .iter()
            .enumerate()
            .min_by_key(|(_, u)| u.pos().distance(p))
        else {
            break;
        };
        workers.remove(idx);
        let to = if let Some(center) = seen {
            let mut best = None;
            for tile in center.tiles() {
                for (x, y) in [(0, 1), (1, 0), (-1, 0), (0, -1)] {
                    let q = Pos {
                        x: tile.x.wrapping_add_signed(x),
                        y: tile.y.wrapping_add_signed(y),
                    };
                    if (u.pos() == q || w.visible_unit_at(ED, q).is_none()) && w.standable(q) {
                        let candidate = (u.pos().distance(q), q);
                        if best.is_none_or(|v| candidate < v) {
                            best = Some(candidate)
                        }
                    }
                }
            }
            let Some((_, q)) = best else { continue };
            q
        } else {
            Pos {
                x: p.x,
                y: p.y.saturating_add(3),
            }
        };
        let c = Command::Move { unit: u.id(), to };
        if u.command() != Some(c) && (u.command().is_some() || to != u.pos()) {
            commands.push(c)
        }
    }
    workers
}

pub fn ed8_orders(w: &World, player: Player, m: Ed8) -> Vec<Command> {
    if !m.may_order(player) || m.outcome().is_some() {
        return vec![];
    }
    let mut commands = vec![];
    let mut searches = vec![];
    let mut patrols = [const { Vec::new() }; 7];
    if player == ED {
        if m.enabled()[2] {
            capture(w, &mut commands, (10..14).filter_map(|i| w.ed8_point(i)));
        } else {
            // Large buildings take many volleys to overheat even at
            // midday. Keep all available factories supplied.
            super::ed6::economy(w, &mut commands, 75);
        }
    }
    let enemies = w
        .visible_units(player)
        .filter(|u| w.hostile(player, u.player()))
        .filter(|u| player != ED || u.building().is_some() || u.weapon_damage().is_some())
        .collect::<Vec<_>>();
    // With a complete map, converge on the district around the fourth
    // briefing marker. Under fog, stay close to local contacts instead
    // of crossing the map each time a scout reveals a new structure.
    let front = if player == ED && !w.fog_enabled() {
        w.ed8_point(3).and_then(|marker| {
            enemies
                .iter()
                .filter(|e| e.building().is_some())
                .min_by_key(|e| (e.pos().distance(marker), e.id()))
                .map(|e| e.pos())
        })
    } else {
        None
    };
    // With only local sightings, keep the outer tanks close to their
    // scouts. On an open map they can intercept a raid farther out.
    let intercept = if w.fog_enabled() { 24 } else { 32 };
    for u in w
        .units()
        .filter(|u| u.player() == player && u.weapon_damage().is_some())
    {
        let unit = u.id();
        let current = match u.command() {
            Some(Command::Attack { target, .. }) => Some(target),
            _ => None,
        };
        if super::keep_beam(u, &enemies) {
            continue;
        }
        let target = enemies
            .iter()
            .filter(|e| {
                u.can_attack(e)
                    && (player != ED || e.building().is_some() || u.firing_gap(e) <= intercept)
            })
            .min_by_key(|e| {
                if player != ED {
                    return (
                        u32::from(u.pos().distance(e.pos()).saturating_sub(u.range())),
                        u32::from(e.weapon_damage().is_none()),
                        false,
                        u32::from(e.hp()),
                        e.id(),
                    );
                }
                // Engage the fast gunships before their tanks arrive. Nearby
                // defenders converge on the raid, then resume the siege.
                let class = if e.airborne() {
                    0
                } else if e.building().is_none() {
                    1
                } else {
                    2
                };
                let cost = if e.airborne() || !u.thermal_weapon() {
                    u32::from(e.hp())
                } else {
                    // Only the hull's fixed limit is known to an attacker.
                    u32::from(e.temperature().map_or(e.hp(), |(_, limit)| limit))
                        + u32::from(e.shield().map_or(0, |s| s.0))
                };
                // Keep firing at structures already in range. Units on
                // the move approach the same group of buildings.
                let mut gap = u.firing_gap(e);
                if gap > 0
                    && e.building().is_some()
                    && let Some(at) = front
                {
                    gap = 1 + u32::from(e.pos().distance(at));
                }
                (
                    class,
                    gap,
                    !e.airborne() && current != Some(e.id()),
                    cost,
                    e.id(),
                )
            });
        let cmd = if let Some(e) = target {
            Command::Attack {
                unit,
                target: e.id(),
            }
        } else if player == ED && !m.enabled()[2] {
            if matches!(u.command(),Some(Command::Move{to,..}) if !w.explored(ED,to)) {
                continue;
            }
            // The briefing explores the seven markers. Fog can still
            // hide structures there once the first scouts move on.
            if matches!(u.command(), Some(Command::Move { .. })) && !w.tick().is_multiple_of(250) {
                continue;
            }
            let Some(to) = w.scout(u, None, &searches) else {
                let leg = ((w.tick() / 2500) % 7) as usize;
                patrols[(unit.get() as usize % 7 + leg) % 7].push(unit);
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
    for (i, patrol) in patrols.iter().enumerate() {
        if !patrol.is_empty()
            && let Some(point) = w.ed8_point(i)
        {
            commands.extend(super::formation(w, ED, patrol, point));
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
    fn installed_ed8_assault() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_edmission8")?;
        let params = data.parameters()?;
        let mut results = Vec::new();
        for fog in [true, false] {
            let mut game = Session::ed8(land.clone(), &mission, &params, &data, 12)?;
            if fog {
                game = game.with_fog()?;
            }
            let mut prev = (false, false);
            while !game.finished() && game.world().tick() < 82_005 {
                let Objective::Ed8(m) = game.objective() else {
                    unreachable!()
                };
                let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
                for p in [ENEMY, ED, Player(2)] {
                    let mut source =
                        OrderSource::new(MachineId(p.0), game.next_sequences()[usize::from(p.0)])
                            .unwrap();
                    for cmd in ed8_orders(game.world(), p, m) {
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
                let Objective::Ed8(m) = game.objective() else {
                    unreachable!()
                };
                let w = game.world();
                let now = (m.controls(), m.enabled()[2]);
                if now != prev || game.finished() || w.tick().is_multiple_of(2500) {
                    eprintln!(
                        "ED8 fog={fog} t={} {now:?} armies {:?} {:?} {:?} goals {:?}",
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
            let Objective::Ed8(m) = game.objective() else {
                unreachable!()
            };
            eprintln!("ED8 fog={fog} result at {:?}", m.result_tick());
            assert_eq!(m.outcome(), Some(true));
            results.push(m.result_tick());
        }
        assert_eq!(results, [Some(52_570), Some(67_518)]);
        Ok(())
    }
}
