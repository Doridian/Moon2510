//! The relief force scouts the valley, intercepts the ambush, then
//! searches for enemy installations. Each side sees only its own contacts.
use super::{formation, layout};
use crate::objective::Ed5;
use crate::turns::ORDERS_PER_MACHINE;
use crate::world::{Building, Command, Player, Unit, World};

const ED: Player = Player(1);
const ENEMY: Player = Player(0);

pub fn ed5_orders(w: &World, player: Player, m: Ed5) -> Vec<Command> {
    if !m.may_order(player) || m.outcome().is_some() {
        return vec![];
    }
    let own = || w.units().filter(|u| u.player() == player);
    let force = || own().filter(|u| u.weapon_damage().is_some());
    if player == ED && !m.contact() {
        if force().any(|u| u.command().is_some()) {
            return vec![];
        }
        let ids = force().map(Unit::id).collect::<Vec<_>>();
        return m
            .point(3)
            .map_or_else(Vec::new, |to| formation(w, ED, &ids, to));
    }
    let mut commands = Vec::new();
    let mut searches = Vec::new();
    let enemies: Vec<_> = w
        .visible_units(player)
        .filter(|u| w.hostile(player, u.player()))
        .collect();
    if player == ED && w.ed5_builder_granted() {
        produce(w, &mut commands);
    }
    for u in force() {
        let unit = u.id();
        let ambusher = w.ed5_ambusher(u);
        if player == ENEMY && !m.enemy_ai() && ambusher.is_none() {
            continue;
        }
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
        } else if let Some(i) = ambusher {
            // Each column was sent via point 5 to a different set of buildings.
            if m.point(5).is_some_and(|p| u.pos().distance(p) > 5) && u.command().is_some() {
                continue;
            }
            let start = 8 + 5 * (i % 2);
            let Some(to) = (start..start + 5).filter_map(|n| m.point(n)).find(|&p| {
                !w.visible(player, p) || w.unit_at(p).is_some_and(|e| w.hostile(player, e.player()))
            }) else {
                continue;
            };
            if let Some(enemy) = w.visible_unit_at(player, to)
                && u.can_attack(enemy)
            {
                Command::Attack {
                    unit,
                    target: enemy.id(),
                }
            } else {
                Command::Move { unit, to }
            }
        } else if player == ED {
            if matches!(u.command(),Some(Command::Move{to,..}) if !w.explored(ED,to)) {
                continue;
            }
            let marker = [4, 5, 18, 19, 24]
                .into_iter()
                .filter_map(|n| m.point(n))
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
    if player == ED && w.ed5_builder_granted() {
        super::haul_ore(w, own(), &mut commands);
    }
    commands
}

fn produce(w: &World, commands: &mut Vec<Command>) {
    let own = || w.units().filter(|u| u.player() == ED);
    let mut budget = w.credits(ED);
    if let Some(builder) = own().find(|u| u.is_builder() && u.construction().is_none())
        && let Some(building) = [Building::PowerPlant, Building::Factory]
            .into_iter()
            .find(|&k| !own().any(|u| u.building() == Some(k)))
        && let Some(cost) = w.construction_cost(building)
        && budget >= cost
    {
        let unit = builder.id();
        if let Some(at) = layout::placement(w, builder, building) {
            commands.push(Command::Construct { unit, building, at });
            budget -= cost;
        } else if let Some(to) = layout::relocate(w, builder, building) {
            commands.push(Command::Move { unit, to });
        }
    }
    for f in own().filter(|u| u.is_factory() && u.production() == Some((0, 0)) && w.powered(u.id()))
    {
        let cost = w.vehicle_cost(f.id());
        if budget >= cost {
            commands.push(Command::Produce { unit: f.id() });
            budget -= cost;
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
    fn installed_ed5_assault() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_edmission5")?;
        let params = data.parameters()?;
        for fog in [true, false] {
            let mut game = Session::ed5(land.clone(), &mission, &params, &data, 12)?;
            if fog {
                game = game.with_fog()?;
            }
            let mut prev = (false, false, false, false, false);
            while !game.finished() && game.world().tick() < 150_000 {
                let Objective::Ed5(m) = game.objective() else {
                    unreachable!()
                };
                let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
                for p in [ENEMY, ED, Player(2)] {
                    let mut source =
                        OrderSource::new(MachineId(p.0), game.next_sequences()[usize::from(p.0)])
                            .unwrap();
                    for cmd in ed5_orders(game.world(), p, m) {
                        if let Command::Attack { unit, target } = cmd {
                            let w = game.world();
                            let enemy = w.unit(target).unwrap();
                            assert!(w.visible_unit(p, enemy));
                            assert!(w.unit(unit).unwrap().can_attack(enemy));
                        }
                        host.submit(source.issue(cmd).unwrap()).unwrap();
                    }
                }
                game.advance(host.seal().unwrap())?;
                let Objective::Ed5(m) = game.objective() else {
                    unreachable!()
                };
                let w = game.world();
                let now = (
                    m.controls(),
                    m.contact(),
                    w.ed5_switched(),
                    w.ed5_builder_granted(),
                    m.target().is_some(),
                );
                if now != prev || game.finished() || w.tick().is_multiple_of(5000) {
                    eprintln!(
                        "ED5 fog={fog} t={} {now:?} armies {:?} {:?} {:?} goals {:?}",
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
            let Objective::Ed5(m) = game.objective() else {
                unreachable!()
            };
            eprintln!("ED5 fog={fog} result at {:?}", m.result_tick());
            assert_eq!(m.outcome(), Some(true));
        }
        Ok(())
    }
}
