//! UCS5. The scripted column marches while control is locked. Once the
//! constructor arrives, the human escorts head east for the rebel base,
//! then north for LC. The AI garrisons engage contacts near their posts.
use super::{build_order, formation};
use crate::mission::Layer;
use crate::objective::Ucs5;
use crate::turns::ORDERS_PER_MACHINE;
use crate::world::{Command, Player, Pos, Unit, World};
use std::cmp::Reverse;

const REBELS: Player = Player(0);
const UCS: Player = Player(1);
const LC: Player = Player(2);

pub fn ucs5_orders(w: &World, player: Player, mission: Ucs5) -> Vec<Command> {
    if !mission.controls()
        || player == REBELS && !mission.enemy_ai()
        || player == LC && !mission.lc_ai()
        || mission.outcome().is_some()
    {
        return Vec::new();
    }
    let mut budget = w.credits(player);
    let mut orders = vec![];
    let mut searches = vec![];
    let mut column = vec![];
    let contacts = w
        .visible_units_on(player, Layer::Surface)
        .filter(|u| u.player() != player)
        .collect::<Vec<_>>();
    let (enemy, marker) = if mission.cleared() {
        (LC, 4)
    } else {
        (REBELS, 16)
    };
    let own = || w.units().filter(|u| u.player() == player);
    let factories = own().filter(|u| u.is_factory()).count();
    // Assemble at the last bend (13) before the artillery can engage.
    // Keep waiting while the factories are busy or a tank is still on
    // the first 64 tiles of the road from the starting ore field (18).
    let forming = player == UCS
        && mission.cleared()
        && own().any(|u| {
            (u.weapon_damage().is_some()
                && mission.point(18).is_some_and(|p| u.pos().distance(p) <= 64))
                || u.production().is_some_and(|(n, _)| {
                    w.powered(u.id()) && (n > 0 || budget >= w.vehicle_cost(u.id()))
                })
        });
    let Some(objective) = mission.point(if forming { 13 } else { marker }) else {
        return Vec::new();
    };
    let mut claimed = own()
        .filter_map(|u| match u.command() {
            Some(Command::Harvest { at, .. }) => Some(at),
            _ => None,
        })
        .collect::<Vec<_>>();
    for u in own() {
        let unit = u.id();
        if u.layer() == Layer::Tunnel {
            if player == UCS && u.command().is_none() {
                orders.push(Command::Enter {
                    unit,
                    to: mission.gate(),
                });
            }
            continue;
        }
        if u.is_builder() {
            // Two surviving factories can still have their paid queues
            // paused after a raid destroys the power plant.
            if (factories < 2 || !own().any(Unit::is_power_plant))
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
        if u.weapon_damage().is_none() {
            continue;
        }
        // Start the eastern attack once both factories can replace losses.
        // Leave the long guns at home to cover the crossing from point 17.
        if player == UCS && !mission.cleared() && (factories < 2 || u.range() > 10) {
            continue;
        }
        if forming {
            // The LC cruisers can cross the water and reach the ore field.
            // Defend before mining, without chasing them offshore.
            if let Some(target) = contacts
                .iter()
                .filter(|t| t.weapon_damage().is_some() && u.firing_gap(t) == 0)
                .min_by_key(|t| (t.hp(), t.id()))
            {
                let cmd = Command::Attack {
                    unit,
                    target: target.id(),
                };
                if u.command() != Some(cmd) {
                    orders.push(cmd);
                }
                continue;
            }

            if matches!(u.command(), Some(Command::Harvest { .. })) {
                continue;
            }
            if let Some(base) = mission.point(18)
                && let Some(at) = ore(w, u.pos(), base, &claimed)
            {
                claimed.push(at);
                orders.push(Command::Harvest { unit, at });
            } else if u.pos().distance(objective) > 4 && regroup(w, u, objective, 4, 500) {
                column.push(unit);
            }
            continue;
        }
        // Push through the wall of buildings to spot the guns behind
        // it. Stopping to shoot the wall leaves the column under fire
        // from beyond its sight radius.
        let screen = mission.cleared() && u.pos().y > objective.y + 10;
        let target = contacts
            .iter()
            .filter(|e| {
                if player != UCS {
                    return u.firing_gap(e) <= 2;
                }
                e.weapon_damage().is_some() && u.firing_gap(e) <= 12
                    || !screen && e.player() == enemy && e.building().is_some()
            })
            .min_by_key(|e| {
                let threat = if player == UCS {
                    e.weapon_damage()
                } else {
                    None
                };
                (
                    Reverse(threat),
                    u.firing_gap(e),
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
        } else if player == UCS {
            // The opening camera may have explored the whole objective.
            // Travel there even if a scout would choose a closer dark tile.
            if screen || !mission.cleared() && u.pos().distance(objective) > 32 {
                if regroup(w, u, objective, 8, 200) {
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
            // Sweep the northern end of LC's peninsula after entry.
            let mut next = objective;
            if mission.cleared() {
                next.y = next.y.saturating_sub(32);
            }
            let Some(to) = w.scout(u, Some(next), &searches) else {
                continue;
            };
            searches.push(to);
            Command::Move { unit, to }
        } else {
            continue;
        };
        if Some(cmd) != u.command() {
            orders.push(cmd);
        }
    }
    if !column.is_empty() {
        orders.extend(formation(w, player, &column, objective));
    }
    orders.truncate(ORDERS_PER_MACHINE as usize);
    orders
}

// Retain a useful move between periodic formation updates. Refresh a
// stalled destination as traffic clears on the approach.
fn regroup(w: &World, u: &Unit, at: Pos, radius: u16, period: u64) -> bool {
    !matches!(u.command(), Some(Command::Move { to, .. }) if to.distance(at) <= radius)
        || w.tick().is_multiple_of(period)
}

// Newly produced walkers collect local ore while later orders finish.
// Never send the column back to mine after crossing the assembly point.
pub(super) fn ore(w: &World, from: Pos, base: Pos, claimed: &[Pos]) -> Option<Pos> {
    const RADIUS: u16 = 12;
    if from.distance(base) > RADIUS + 2 {
        return None;
    }
    (base.y.saturating_sub(RADIUS)..=base.y + RADIUS)
        .flat_map(|y| (base.x.saturating_sub(RADIUS)..=base.x + RADIUS).map(move |x| Pos { x, y }))
        .filter(|&p| {
            w.visible(UCS, p)
                && w.resources(p) > 0
                && w.standable(p)
                && !claimed.contains(&p)
                && !w
                    .visible_unit_at_on(UCS, Layer::Surface, p)
                    .is_some_and(|o| o.building().is_some())
        })
        .min_by_key(|&p| (from.distance(p), p.y, p.x))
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
    fn installed_ucs5_assault() -> std::io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_ucsmission5")?;
        let params = data.parameters()?;
        for fog in [true, false] {
            let mut game = Session::ucs5(land.clone(), &mission, &params, &data, 12)?;
            if fog {
                game = game.with_fog()?;
            }
            let mut defended = false;
            let mut history = (false, false, false);
            while !game.finished() && game.world().tick() < 48_000 {
                let Objective::Ucs5(m) = game.objective() else {
                    unreachable!()
                };
                let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
                for p in [REBELS, UCS, LC] {
                    let mut source =
                        OrderSource::new(MachineId(p.0), game.next_sequences()[usize::from(p.0)])
                            .unwrap();
                    for cmd in ucs5_orders(game.world(), p, m) {
                        assert!(m.controls());
                        if let Command::Harvest { at, .. } = cmd {
                            assert!(game.world().visible(p, at));
                        }
                        if let Command::Attack { target, .. } = cmd {
                            let w = game.world();
                            let enemy = w.unit(target).unwrap();
                            assert!(w.visible_unit(p, enemy));
                            defended |= p == UCS && w.ucs5_arrival(enemy) == Some(2);
                        }
                        host.submit(source.issue(cmd).unwrap()).unwrap();
                    }
                }
                game.advance(host.seal().unwrap())?;
                let state = (m.controls(), m.cleared(), game.world().income(UCS) > 0);
                if history != state {
                    history = state;
                    let checkpoint = game.save();
                    game = Session::restore(land.clone(), &checkpoint)?;
                    assert_eq!(checkpoint, game.save());
                }
            }
            let Objective::Ucs5(m) = game.objective() else {
                unreachable!()
            };
            eprintln!(
                "UCS5 fog={fog} finish {:?} {:?}",
                m.result_tick(),
                m.goals()
            );
            assert!(defended);
            assert_eq!(history, (true, true, true));
            assert_eq!(m.goals(), [1, 1]);
            assert_eq!(m.outcome(), Some(true));
        }
        Ok(())
    }
}
