//! Build a fallback outside the blast radius and save the opening
//! credits for aircraft. The fleet is out of range of the shoreline.
use super::{layout, ucs5::ore};
use crate::objective::Ucs7;
use crate::turns::ORDERS_PER_MACHINE;
use crate::world::{Building, Command, Player, Pos, Unit, World};

const UCS: Player = Player(1);

pub fn ucs7_orders(w: &World, player: Player, mission: Ucs7) -> Vec<Command> {
    if !mission.may_order(player) || mission.outcome().is_some() {
        return vec![];
    }
    let mut orders = vec![];
    if player == UCS
        && let Some(home) = w.ucs7_home()
    {
        economy(w, home, &mut orders);
    }
    let contacts = w
        .visible_units(player)
        .filter(|e| w.hostile(player, e.player()))
        .collect::<Vec<_>>();
    let mut searches = vec![];
    // Fog can hide surviving buildings again by the time the aircraft
    // finish their first pass. Revisit the interior without reading any
    // hidden positions. The incoming fleet still takes priority.
    let sweep =
        player == UCS && w.fog_enabled() && !w.ucs7_fleet_sent() && super::patrol::explored(w, UCS);
    let mut scouts = Vec::new();
    for u in w
        .units()
        .filter(|u| u.player() == player && u.weapon_damage().is_some())
    {
        let unit = u.id();
        let target = contacts
            .iter()
            .filter(|e| u.can_attack(e))
            .filter(|e| {
                if player == UCS {
                    e.building().is_some() || e.is_ship()
                } else {
                    // Preserve the demo garrisons' surface-only targeting.
                    // With only short-range bombers at the airfield, UCS
                    // cannot clear 30 anti-air ships 48 tiles offshore.
                    // Player orders still have the full installed target mask.
                    !e.airborne() && u.firing_gap(e) <= 2
                }
            })
            .min_by_key(|e| (u.firing_gap(e), e.hp(), e.id()));
        let cmd = if let Some(target) = target {
            Command::Attack {
                unit,
                target: target.id(),
            }
        } else if player == UCS && u.is_aircraft() {
            if sweep {
                scouts.push(unit);
                continue;
            }
            let Some(to) = patrol(w, u, &searches) else {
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
    orders.extend(super::patrol::orders(w, player, &scouts));
    orders.truncate(ORDERS_PER_MACHINE as usize);
    orders
}

fn patrol(w: &World, u: &Unit, searches: &[Pos]) -> Option<Pos> {
    if matches!(u.command(),Some(Command::Move{to,..}) if !w.visible(UCS,to)) {
        return None;
    }
    if w.ucs7_fleet_sent() {
        return w.ucs7_point(7);
    }
    let marker = [
        (100, 105),
        (163, 95),
        (90, 59),
        (56, 209),
        (20, 205),
        (97, 218),
        (38, 230),
    ]
    .into_iter()
    .map(|(x, y)| Pos { x, y })
    .find(|&p| !w.explored(UCS, p) && !searches.contains(&p));
    w.scout(u, marker, searches)
}

fn economy(w: &World, home: Pos, orders: &mut Vec<Command>) {
    let own = || w.units().filter(|u| u.player() == UCS);
    let mut budget = w.credits(UCS);
    let plant = Building::PowerPlant;
    if !w.ucs7_has_backup()
        && let Some(builder) = own().find(|u| u.is_builder() && u.construction().is_none())
        && let Some(cost) = w.construction_cost(plant)
    {
        let unit = builder.id();
        if builder.pos().distance(home) < 26 {
            if builder.command().is_none() {
                let to = Pos {
                    x: home.x,
                    y: home.y.saturating_sub(30),
                };
                orders.push(Command::Move { unit, to });
            }
        } else if budget >= cost
            && let Some(at) = layout::placement(w, builder, plant)
        {
            orders.push(Command::Construct {
                unit,
                building: plant,
                at,
            });
        }
        budget = budget.saturating_sub(cost);
    }
    if let Some(unit) = w.ucs7_airfield()
        && w.powered(unit)
        && w.unit(unit).and_then(Unit::production) == Some((0, 0))
        && budget >= w.vehicle_cost(unit)
    {
        orders.push(Command::Produce { unit });
    }
    if !own().any(Unit::is_factory) {
        return;
    }
    let mut claimed = own()
        .filter_map(|u| match u.command() {
            Some(Command::Harvest { at, .. }) => Some(at),
            _ => None,
        })
        .collect::<Vec<_>>();
    for u in own().filter(|u| {
        u.building().is_none()
            && !u.is_builder()
            && !u.is_aircraft()
            && u.weapon_damage().is_none()
            && u.command().is_none()
    }) {
        if let Some(at) = ore(w, u.pos(), home, &claimed) {
            claimed.push(at);
            orders.push(Command::Harvest { unit: u.id(), at });
        }
    }
}

#[cfg(test)]
mod tests {
    const ED: Player = Player(0);
    const LC: Player = Player(2);
    use super::*;
    use crate::{
        archive::Archive,
        objective::Objective,
        session::Session,
        turns::{Host, MachineId, OrderSource},
    };

    #[test]
    #[ignore = "set MOON_WD to local WDFiles and run in release mode"]
    fn installed_ucs7_assault() -> std::io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_ucsmission7")?;
        let params = data.parameters()?;
        for fog in [true, false] {
            let mut game = Session::ucs7(land.clone(), &mission, &params, &data, 12)?;
            if fog {
                game = game.with_fog()?;
            }

            let mut history = (false, false, false);
            while !game.finished() && game.world().tick() < 220_000 {
                let Objective::Ucs7(m) = game.objective() else {
                    unreachable!()
                };
                let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
                for p in [ED, UCS, LC] {
                    let mut source =
                        OrderSource::new(MachineId(p.0), game.next_sequences()[usize::from(p.0)])
                            .unwrap();
                    let commands = ucs7_orders(game.world(), p, m);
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
                let state = (
                    m.controls(),
                    game.world().ucs7_fleet_sent(),
                    game.world().income(UCS) > 0,
                );
                if history != state || game.world().tick().is_multiple_of(10_000) {
                    history = state;
                    let w = game.world();
                    eprintln!(
                        "t={} fog={fog}, credits={} income={} counts {:?}, guns {} goals {:?}",
                        w.tick(),
                        w.credits(UCS),
                        w.income(UCS),
                        [ED, UCS, LC].map(|p| w.conquest_counts(p)),
                        w.armed_count(UCS),
                        m.goals()
                    );
                    let checkpoint = game.save();
                    game = Session::restore(land.clone(), &checkpoint)?;
                    assert_eq!(checkpoint, game.save());
                }
            }
            let Objective::Ucs7(m) = game.objective() else {
                unreachable!()
            };
            eprintln!(
                "UCS7 fog={fog} finish {:?} {:?}",
                m.result_tick(),
                m.goals()
            );

            assert!(game.world().ucs7_fleet_sent());
            assert_eq!(m.goals(), [1, 1, 1]);
            assert_eq!(m.outcome(), Some(true));
            assert_eq!(m.result_tick(), Some(if fog { 41_835 } else { 40_827 }));
            assert_eq!(game.world().conquest_counts(UCS).1, 1);
        }
        Ok(())
    }
}
