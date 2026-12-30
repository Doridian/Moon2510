//! The ED column attacks from the north while UCS builds up to the west.
use super::build_order;
use crate::objective::Ucs9;
use crate::turns::ORDERS_PER_MACHINE;
use crate::world::{Command, Player, Pos, Unit, World};

const HUMAN: Player = Player(1);
// The first Golan wave arrives after two periods. Later waves repeat
// every period. Use the clock to plan patrols even without a sighting.
const WAVE: u64 = 6000;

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
    let assault = w.ucs9() && player != Player(0);
    let screen = assault && w.fog_enabled();
    // Cover ED for two waves, then advance the lasers together to the
    // northern edge of the assault. Isolated tanks cannot strip a shield
    // quickly enough to overheat the vehicle behind it.
    let hold_north = screen && player != HUMAN && w.tick() < 5 * WAVE;
    let plan_scouts = hold_north
        && contacts.is_empty()
        && own().any(|u| u.weapon_damage().is_some() && !u.thermal_weapon() && !en_route(w, u));
    let mut rank = 0u16;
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
        let slot = rank;
        if screen && !guard {
            rank += 1;
        }
        // Walkers outrange Golan but need sight to use that advantage.
        // Back the exposed rank away between shots. Always protect the commander.
        if screen
            && player == HUMAN
            && (guard || u.reload_ticks() > 1)
            && let Some(to) = withdraw(w, u, &contacts)
        {
            let cmd = Command::Move { unit, to };
            if u.command() != Some(cmd) {
                orders.push(cmd);
            }
            continue;
        }
        let cover = hold_north && u.thermal_weapon();
        if screen && super::keep_beam(u, &contacts) {
            continue;
        }
        let target = contacts
            .iter()
            .filter(|e| u.can_attack(e))
            .filter(|e| {
                if guard {
                    u.firing_gap(e) == 0
                } else if cover {
                    u.firing_gap(e) == 0 || e.weapon_damage().is_some() && u.firing_gap(e) <= 35
                } else if player == Player(0) {
                    u.firing_gap(e) <= 3
                } else {
                    true
                }
            })
            .min_by_key(|e| {
                // Let the long-range walkers intercept visible reinforcements.
                // Shorter-range ED guns should only divert for nearby threats.
                let gap = u.firing_gap(e);
                (
                    assault && (e.weapon_damage().is_none() || player != HUMAN && gap > 30),
                    gap > 0,
                    gap.saturating_sub(5),
                    e.weapon_damage().is_none(),
                    gap,
                    u32::from(e.hp())
                        + if screen {
                            u32::from(e.shield().map_or(0, |s| s.0))
                        } else {
                            0
                        },
                    e.id(),
                )
            });
        let cmd = if let Some(t) = target {
            Command::Attack {
                unit,
                target: t.id(),
            }
        } else if cover {
            // Keep the column's scout lanes in formation order. The
            // gun crews scout the flanks while the laser tanks hold.
            if plan_scouts && !en_route(w, u) {
                scout(w, u, &mut searches);
            }
            let to = Pos {
                x: 132 + slot % 3,
                y: if w.tick() < 4 * WAVE { 120 } else { 185 } + slot / 3,
            };
            if !w.standable(to) || u.pos().distance(to) <= 3 {
                continue;
            }
            Command::Move { unit, to }
        } else if screen && player == HUMAN && !guard && (6 * WAVE..7 * WAVE).contains(&w.tick()) {
            // Revisit explored ground where passing vehicles can hide
            // at night. Two walkers sweep west before rejoining ED.
            let (x, y) = if rank <= 2 && w.tick() % WAVE < WAVE / 2 {
                (118, 207)
            } else {
                (132, 110)
            };
            let to = Pos {
                x: x + rank % 3,
                y: y + rank / 3,
            };
            if !w.standable(to) || u.pos().distance(to) <= 2 {
                continue;
            }
            Command::Move { unit, to }
        } else if !guard && player != Player(0) {
            if en_route(w, u) {
                continue;
            }
            let Some(to) = scout(w, u, &mut searches) else {
                continue;
            };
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

fn en_route(w: &World, u: &Unit) -> bool {
    matches!(u.command(), Some(Command::Move { to, .. }) if !w.visible(u.player(), to))
}

fn scout(w: &World, u: &Unit, searches: &mut Vec<Pos>) -> Option<Pos> {
    let player = u.player();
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
    let to = w.scout(u, marker, searches)?;
    searches.push(to);
    Some(to)
}

fn withdraw(w: &World, u: &Unit, contacts: &[&Unit]) -> Option<Pos> {
    let pos = u.pos();
    let enemy = contacts
        .iter()
        .filter(|e| e.can_attack(u) && e.firing_gap(u) <= 3)
        .min_by_key(|e| e.pos().distance(pos))?
        .pos();
    (pos.y.saturating_sub(4)..=pos.y + 4)
        .flat_map(|y| (pos.x.saturating_sub(4)..=pos.x + 4).map(move |x| Pos { x, y }))
        .filter(|&p| {
            w.visible(HUMAN, p)
                && w.standable(p)
                && p.distance(enemy) > pos.distance(enemy)
                && w.visible_unit_at_on(HUMAN, u.layer(), p).is_none()
        })
        .max_by_key(|&p| {
            (
                p.distance(enemy),
                std::cmp::Reverse(p.distance(pos)),
                std::cmp::Reverse(p.x),
            )
        })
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
