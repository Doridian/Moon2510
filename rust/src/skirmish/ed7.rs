//! Concentrate the defenders between the base and each approach. The
//! raiders retain the script's orders until they find a nearby target.
use super::{ed6, formation};
use crate::objective::Ed7;
use crate::turns::ORDERS_PER_MACHINE;
use crate::world::{Building, Command, Player, Pos, World};

const ED: Player = Player(1);
#[cfg(test)]
const ENEMY: Player = Player(0);

pub fn ed7_orders(w: &World, player: Player, m: Ed7) -> Vec<Command> {
    if !m.may_order(player) || m.outcome().is_some() {
        return vec![];
    }
    let mut commands = vec![];
    if player == ED {
        expand(w, &mut commands);
        ed6::economy(w, &mut commands, 175);
    }
    let enemies: Vec<_> = w
        .visible_units(player)
        .filter(|u| w.hostile(player, u.player()))
        .collect();
    // After the fifth mixed wave divide the column in time to reach
    // the eastern approach. Base membership on stable IDs across losses.
    let split = w.tick() >= 32_000;
    // Estimate the damage already committed by ready guns this turn.
    // Prefer finishing a contact over piling more shots onto a lethal volley.
    let mut assigned = std::collections::BTreeMap::new();
    let mut groups = [vec![], vec![]];
    for u in w
        .units()
        .filter(|u| u.player() == player && u.weapon_damage().is_some())
    {
        let unit = u.id();
        let target = enemies
            .iter()
            .copied()
            .filter(|e| u.can_attack(e))
            .filter(|e| {
                u.firing_gap(e) == 0
                    || (player != ED && u.command().is_none() && u.firing_gap(e) <= 2)
                    || player == ED && (u.firing_gap(e) <= 28 || !split || w.tick() >= 72_000)
            })
            .min_by_key(|e| {
                (
                    u.firing_gap(e),
                    if player == ED {
                        let hp = u32::from(e.hp()) + u32::from(e.shield().map_or(0, |s| s.0));
                        let taken = *assigned.get(&e.id()).unwrap_or(&0);
                        if hp > taken {
                            hp - taken
                        } else {
                            10_000 + taken
                        }
                    } else {
                        10 * u32::from(e.building().is_none())
                            + u32::from(u.pos().distance(e.pos()))
                    },
                    e.id(),
                )
            });
        if let Some(e) = target {
            if player == ED && u.firing_gap(e) == 0 && u.reload_ticks() < 5 {
                // The installed AA rockets hit aircraft for 30, the laser bypasses
                // armor and each of the two cannon rounds deals 12 against tanks.
                *assigned.entry(e.id()).or_insert(0) += if e.airborne() {
                    30
                } else if u.weapon_damage() == Some(240) {
                    240
                } else {
                    24
                };
            }
            let order = Command::Attack {
                unit,
                target: e.id(),
            };
            if u.command() != Some(order) {
                commands.push(order);
            }
        } else if player == ED && u.command().is_none() && w.tick().is_multiple_of(100) {
            let east = split && u.id().get().is_multiple_of(2);
            if w.ed7_point(if east { 13 } else { 5 })
                .is_some_and(|p| u.pos().distance(p) > 5)
            {
                groups[usize::from(east)].push(unit);
            }
        }
    }
    for (ids, idx) in groups.iter().zip([5, 13]) {
        if !ids.is_empty()
            && let Some(to) = w.ed7_point(idx)
        {
            commands.extend(formation(w, player, ids, to));
        }
    }
    commands.truncate(ORDERS_PER_MACHINE as usize);
    commands
}

// The northwest deposit needs local power and a refinery before
// the idle carriers from the first two bases can work it.
fn expand(w: &World, commands: &mut Vec<Command>) {
    let Some(builder) = w.units().find(|u| u.player() == ED && u.is_builder()) else {
        return;
    };
    let Some(goal) = w.ed7_point(25) else { return };
    let unit = builder.id();
    if w.tick() > 20_000 || builder.command().is_some() || builder.construction().is_some() {
        return;
    }
    let p = builder.pos();
    if p.distance(goal) > 1 {
        commands.push(Command::Move { unit, to: goal });
        return;
    }
    for building in [Building::PowerPlant, Building::Mine, Building::Refinery] {
        if w.units().any(|u| {
            u.player() == ED && u.building() == Some(building) && u.pos().distance(goal) <= 7
        }) {
            continue;
        }
        let best = (p.y.saturating_sub(4)..=p.y.saturating_add(4))
            .flat_map(|y| {
                (p.x.saturating_sub(4)..=p.x.saturating_add(4)).map(move |x| Pos { x, y })
            })
            .filter(|&at| w.can_place(unit, building, at))
            .min_by_key(|at| at.distance(goal));
        if let Some(at) = best {
            commands.push(Command::Construct { unit, building, at });
        }
        break;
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
    fn installed_ed7_assault() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_edmission7")?;
        let params = data.parameters()?;
        for fog in [true, false] {
            let mut game = Session::ed7(land.clone(), &mission, &params, &data, 12)?;
            if fog {
                game = game.with_fog()?;
            }
            let mut prev = (false, false, false);
            while !game.finished() && game.world().tick() < 95_000 {
                let Objective::Ed7(m) = game.objective() else {
                    unreachable!()
                };
                let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
                for p in [ENEMY, ED, Player(2)] {
                    let mut source =
                        OrderSource::new(MachineId(p.0), game.next_sequences()[usize::from(p.0)])
                            .unwrap();
                    for cmd in ed7_orders(game.world(), p, m) {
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
                let Objective::Ed7(m) = game.objective() else {
                    unreachable!()
                };
                let w = game.world();
                let now = (m.controls(), m.enemy_ai(), m.ucs_ai());
                if now != prev || game.finished() || w.tick().is_multiple_of(3000) {
                    eprintln!(
                        "ED7 fog={fog} t={} {now:?} armies {:?} {:?} {:?} funds {} goals {:?}",
                        w.tick(),
                        w.conquest_counts(ENEMY),
                        w.conquest_counts(ED),
                        w.conquest_counts(Player(2)),
                        w.credits(ED),
                        m.goals()
                    );
                    let checkpoint = game.save();
                    game = Session::restore(land.clone(), &checkpoint)?;
                    assert!(game.save() == checkpoint);
                    prev = now;
                }
            }
            let Objective::Ed7(m) = game.objective() else {
                unreachable!()
            };
            eprintln!("ED7 fog={fog} result at {:?}", m.result_tick());
            assert_eq!(m.outcome(), Some(true));
            assert!(game.world().conquest_counts(ED).1 > 0);
            assert!(
                game.world().conquest_counts(ENEMY).0 + game.world().conquest_counts(Player(2)).0
                    < 10
            );
        }
        Ok(())
    }
}
