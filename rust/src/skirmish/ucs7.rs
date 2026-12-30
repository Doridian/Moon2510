//! Clear coastal outposts with walkers. Reserve enough for a powered
//! shipyard beyond the blast radius and a boat for the offshore fleet.
use super::ucs5::ore;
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
    // The two bases span several ridges. Revisit each flank in a loop:
    // an explored sector can still contain structures hidden by night.
    let southern = [
        (56, 194),
        (24, 199),
        (24, 224),
        (48, 225),
        (74, 220),
        (102, 218),
        (120, 198),
    ];
    let northern = [
        (94, 116),
        (95, 62),
        (102, 41),
        (98, 81),
        (117, 114),
        (146, 104),
        (165, 92),
    ];
    let sector = if mission.goals()[0] == 0 {
        southern
    } else {
        northern
    };
    let patrol = sector[(w.tick() / 1800 % sector.len() as u64) as usize];
    let mut scouts = 0;
    for u in w
        .units()
        .filter(|u| u.player() == player && u.weapon_damage().is_some())
    {
        let unit = u.id();
        if player == UCS
            && !u.is_ship()
            && let Some(to) = screen(w, u, mission, &contacts)
        {
            let cmd = Command::Move { unit, to };
            if Some(cmd) != u.command() {
                orders.push(cmd);
            }
            continue;
        }
        let target = contacts
            .iter()
            .filter(|e| u.can_attack(e))
            .filter(|e| {
                if player != UCS {
                    // Garrison pursuit is the same against ground, air and sea.
                    u.firing_gap(e) <= 2
                } else if u.is_ship() {
                    e.is_ship() || u.firing_gap(e) == 0
                } else {
                    !e.is_ship()
                        && (e.building().is_some()
                            || e.weapon_damage().is_some() && u.firing_gap(e) <= 2)
                }
            })
            .min_by_key(|e| {
                (
                    u.firing_gap(e) > 0,
                    e.weapon_damage().is_none(),
                    u.firing_gap(e),
                    e.hp(),
                    e.id(),
                )
            });
        let cmd = if let Some(target) = target {
            Command::Attack {
                unit,
                target: target.id(),
            }
        } else if player == UCS && u.is_ship() && w.ucs7_fleet_sent() {
            Command::Move {
                unit,
                to: w.ucs7_point(7).expect("fleet marker"),
            }
        } else if player == UCS && !u.is_ship() && !w.ucs7_fleet_sent() {
            let to = Pos {
                x: patrol.0 + scouts % 3,
                y: patrol.1 + scouts / 3,
            };
            scouts += 1;
            if !w.standable(to) {
                continue;
            }
            Command::Move { unit, to }
        } else {
            continue;
        };
        if Some(cmd) != u.command() {
            orders.push(cmd);
        }
    }
    orders.truncate(ORDERS_PER_MACHINE as usize);
    orders
}

// Leave firing lanes clear around reinforcement markers while the
// announced wave timer is expiring. Let walkers fire from standoff.
fn screen(w: &World, u: &Unit, mission: Ucs7, contacts: &[&Unit]) -> Option<Pos> {
    reserve(w, u, mission).or_else(|| {
        // In the north reverse exposed walkers toward the eastern flank
        // before a beam can pin them down. The rest of the column
        // covers their withdrawal.
        if mission.goals()[0] == 1
            && u.pos().x < 108
            && contacts
                .iter()
                .any(|e| e.weapon_damage().is_some() && e.firing_gap(u) <= 3)
        {
            let to = Pos {
                x: u.pos().x + 1,
                y: u.pos().y,
            };
            if w.standable(to)
                && w.visible_unit_at_on(UCS, crate::mission::Layer::Surface, to)
                    .is_none()
            {
                return Some(to);
            }
        }
        None
    })
}

fn reserve(w: &World, u: &Unit, mission: Ucs7) -> Option<Pos> {
    let period = u64::from(mission.timers()[0]);
    if period == 0 || !(period.saturating_sub(550)..period).contains(&(w.tick() % period)) {
        return None;
    }
    for (goal, mark) in [(0, 2), (1, 1)] {
        let at = w.ucs7_point(mark)?;
        if mission.goals()[goal] != 0 || u.pos().distance(at) >= 17 {
            continue;
        }
        let p = u.pos();
        let mut dest = None;
        for n in -18i16..=18 {
            for (dx, dy) in [(n, -18), (n, 18), (-18, n), (18, n)] {
                if let (Some(x), Some(y)) =
                    (at.x.checked_add_signed(dx), at.y.checked_add_signed(dy))
                {
                    let q = Pos { x, y };
                    if w.standable(q) && dest.is_none_or(|z| q.distance(p) < p.distance(z)) {
                        dest = Some(q);
                    }
                }
            }
        }
        return dest;
    }
    None
}

fn economy(w: &World, home: Pos, orders: &mut Vec<Command>) {
    let own = || w.units().filter(|u| u.player() == UCS);
    let mut budget = w.credits(UCS);
    if let Some(builder) =
        own().find(|u| u.is_builder() && u.construction().is_none() && u.command().is_none())
        && w.ucs7_harbor().is_none()
    {
        let unit = builder.id();
        // Both anchors touch this coastal work position, within a single
        // power grid and outside the final blast. The eastern exit is wet.
        let coast = Pos { x: 125, y: 163 };
        let kind = if w.ucs7_has_backup() {
            Building::Harbor
        } else {
            Building::PowerPlant
        };
        if builder.pos() != coast {
            orders.push(Command::Move { unit, to: coast });
        } else if w.construction_cost(kind).is_some_and(|p| budget >= p) {
            let at = if kind == Building::PowerPlant {
                Pos { x: 123, y: 163 }
            } else {
                Pos { x: 126, y: 163 }
            };
            if w.can_place(unit, kind, at) {
                orders.push(Command::Construct {
                    unit,
                    building: kind,
                    at,
                });
            }
        }
    }
    if let Some(unit) = w.ucs7_harbor() {
        if !own().any(Unit::is_ship) {
            if w.powered(unit)
                && w.unit(unit).and_then(Unit::production) == Some((0, 0))
                && budget >= w.vehicle_cost(unit)
            {
                orders.push(Command::Produce { unit });
            }
            budget = budget.saturating_sub(w.vehicle_cost(unit));
        }
    } else {
        if !w.ucs7_has_backup() {
            budget = budget.saturating_sub(w.construction_cost(Building::PowerPlant).unwrap_or(0));
        }
        budget = budget.saturating_sub(
            w.construction_cost(Building::Harbor)
                .unwrap_or(0)
                .saturating_add(w.ucs7_boat_price().unwrap_or(0)),
        );
    }
    for factory in
        own().filter(|u| u.is_factory() && u.production() == Some((0, 0)) && w.powered(u.id()))
    {
        let unit = factory.id();
        if budget >= w.vehicle_cost(unit) {
            budget -= w.vehicle_cost(unit);
            orders.push(Command::Produce { unit });
        }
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
    // Park surplus trucks west of the factories when local ore is
    // almost exhausted, leaving launch lanes for the next walkers.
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
        } else if w.income(UCS) > 6000 && u.pos().distance(home) < 14 {
            let to = Pos {
                x: home.x.saturating_sub(18),
                y: home.y + ((u.id().get() % 16) as u16),
            };
            orders.push(Command::Move { unit: u.id(), to });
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
            let w = game.world();
            assert!(w.ucs7_harbor().is_some());
            assert!(w.units().any(|u| u.player() == UCS && u.is_ship()));
            assert!(!w.units().any(|u| u.player() == ED && u.is_ship()));
            assert_eq!(game.world().conquest_counts(UCS).1, 2);
        }
        Ok(())
    }
}
