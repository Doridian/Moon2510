//! Surface tactics for the UCS defense mission. Every action is a normal
//! player order; only visible enemies and ore are considered.
use super::formation;
use crate::objective::{DEADLINE, Defense, WAVE_INTERVAL};
use crate::turns::ORDERS_PER_MACHINE;
use crate::world::{Command, Player, Pos, Unit, World};
use std::cmp::Reverse;

const UCS: Player = Player(1);
const LC: Player = Player(0);
const MUSTER: u64 = 500;
const REVIEW: u64 = 50;
// The eastern flank is open ground. Look for ore along the route and
// within a normal scout's eight-tile view beyond the waypoint.
const SCOUT_RADIUS: u16 = 32;
const MINING_RADIUS: u16 = SCOUT_RADIUS + 8;

/// Honor the mission's LC movement orders and use idle UCS escorts to earn
/// reinforcements before the timed attacks start.
pub fn defense_orders(world: &World, player: Player, mission: Defense) -> Vec<Command> {
    let enemies: Vec<_> = world
        .visible_units(player)
        .filter(|u| u.player() != player)
        .collect();
    let allies: Vec<_> = world.units().filter(|u| u.player() == player).collect();
    if player == LC {
        return advance(world, mission, &allies, &enemies);
    }
    if player != UCS {
        return Vec::new();
    }
    let mut orders = Vec::new();
    let mut budget = world.credits(UCS);
    for f in allies.iter().filter(|u| u.is_factory()) {
        let cost = world.vehicle_cost(f.id());
        if f.production().is_some_and(|(queued, _)| queued == 0) && budget >= cost {
            budget -= cost;
            orders.push(Command::Produce { unit: f.id() });
        }
    }
    if world.tick() > 0 && enemies.is_empty() {
        regroup(world, mission, &allies, &mut orders);
    } else {
        for u in allies.into_iter().filter(|u| u.building().is_none()) {
            if let Some(order) = defend(world, mission, u, &enemies)
                && u.command() != Some(order)
            {
                orders.push(order);
            }
        }
    }
    orders.truncate(ORDERS_PER_MACHINE as usize);
    orders
}

fn advance(world: &World, mission: Defense, allies: &[&Unit], enemies: &[&Unit]) -> Vec<Command> {
    // Preserve the script's move requests but spread a new wave into
    // adjacent slots so the first arrival cannot block the entire column.
    if world.tick().is_multiple_of(WAVE_INTERVAL) {
        let mut arrivals = Vec::new();
        let mut rally = mission.target();
        for u in allies {
            if let Some(Command::Move { to, .. }) = u.command()
                && (world.tick() == 0
                    || to == mission.target() && u.pos().distance(mission.entry()) <= 9)
            {
                arrivals.push(u.id());
                rally = to;
            }
        }
        if !arrivals.is_empty() {
            return formation(world, LC, &arrivals, rally);
        }
    }
    allies
        .iter()
        .filter_map(|u| {
            if let Some(Command::Move { to, .. }) = u.command()
                && u.pos().distance(to) > 2
                && !world.visible_units(LC).any(|other| other.pos() == to)
            {
                return None;
            }
            let unit = u.id();
            let order = if let Some(e) = enemies
                .iter()
                .min_by_key(|e| (u.pos().distance(e.pos()), e.id()))
            {
                Command::Attack {
                    unit,
                    target: e.id(),
                }
            } else if !matches!(u.command(), Some(Command::Move { .. }))
                && u.pos().distance(mission.target()) > 1
            {
                Command::Move {
                    unit,
                    to: mission.target(),
                }
            } else {
                return None;
            };
            (Some(order) != u.command()).then_some(order)
        })
        .take(ORDERS_PER_MACHINE as usize)
        .collect()
}

// The approach is from the south. Support from eight tiles north of the
// target keeps the centre within the command vehicle's ten-tile range.
fn support(home: Pos) -> Pos {
    Pos {
        x: home.x,
        y: home.y.saturating_sub(8),
    }
}

fn regroup(world: &World, mission: Defense, allies: &[&Unit], orders: &mut Vec<Command>) {
    let tick = world.tick();
    let home = mission.target();
    let escorts = || {
        allies
            .iter()
            .copied()
            .filter(|u| u.id() != mission.tracked() && u.building().is_none())
    };
    if tick < DEADLINE - WAVE_INTERVAL && tick % WAVE_INTERVAL == WAVE_INTERVAL - MUSTER {
        // Keep the screen a little more than a tank's range ahead of the factories.
        let to = Pos {
            x: home.x,
            y: home.y.saturating_add(12).min(mission.entry().y),
        };
        orders.extend(formation(
            world,
            UCS,
            &escorts().map(Unit::id).collect::<Vec<_>>(),
            to,
        ));
    } else if tick < WAVE_INTERVAL - MUSTER
        && tick.is_multiple_of(REVIEW)
        && allies.iter().any(|u| u.is_factory())
    {
        // Reconnoitre the eastern flank during the first lull. Harvest
        // only visible veins and never recall another vehicle from its job.
        let scout = Pos {
            x: home
                .x
                .saturating_add(SCOUT_RADIUS)
                .min(world.land().width() - 1),
            y: home.y,
        };
        if !world.explored(UCS, scout)
            && let Some(u) = escorts().max_by_key(|u| u.pos().x)
            && u.command().is_none()
        {
            orders.extend(formation(world, UCS, &[u.id()], scout));
            return;
        }
        let free = escorts().filter(|u| u.command().is_none()).collect();
        harvest(world, home, allies, free, orders);
    } else if tick.is_multiple_of(REVIEW)
        && let Some(u) = world.unit(mission.tracked())
        && u.command().is_none()
        && u.pos().y < support(home).y
        && u.shield()
            .is_some_and(|(charge, max)| charge >= max.div_ceil(2))
    {
        orders.extend(formation(world, UCS, &[u.id()], support(home)));
    }
}

fn harvest(
    world: &World,
    home: Pos,
    allies: &[&Unit],
    mut free: Vec<&Unit>,
    orders: &mut Vec<Command>,
) {
    for y in home.y.saturating_sub(MINING_RADIUS)
        ..=home
            .y
            .saturating_add(MINING_RADIUS)
            .min(world.land().height() - 1)
    {
        for x in home.x.saturating_sub(MINING_RADIUS)
            ..=home
                .x
                .saturating_add(MINING_RADIUS)
                .min(world.land().width() - 1)
        {
            let at = Pos { x, y };
            if free.is_empty() {
                return;
            }
            if !world.visible(UCS, at)
                || world.resources(at) == 0
                || !world.standable(at)
                || allies
                    .iter()
                    .any(|u| matches!(u.command(), Some(Command::Harvest { at: p, .. }) if p == at))
            {
                continue;
            }
            if let Some((i, _)) = free
                .iter()
                .enumerate()
                .min_by_key(|(_, u)| u.pos().distance(at))
            {
                orders.push(Command::Harvest {
                    unit: free.swap_remove(i).id(),
                    at,
                });
            }
        }
    }
}

fn defend(world: &World, mission: Defense, u: &Unit, enemies: &[&Unit]) -> Option<Command> {
    let unit = u.id();
    let home = mission.target();
    if unit == mission.tracked() {
        // Withdraw beyond the heavy cannon's 20-tile reach on contact.
        let retreat = Pos {
            x: home.x,
            y: home.y.saturating_sub(24),
        };
        if world.tick() == 0 {
            return formation(world, UCS, &[unit], support(home)).pop();
        }
        if enemies.iter().any(|e| e.range() > u.range()) && u.pos().y > retreat.y.saturating_add(3)
        {
            return formation(world, UCS, &[unit], retreat).pop();
        }
    }
    let command_range = world.unit(mission.tracked()).map_or(0, Unit::range);
    enemies
        .iter()
        .filter(|e| unit != mission.tracked() || u.firing_gap(e) == 0)
        .min_by_key(|e| {
            // Prefer a shot now to chasing a distant unit. Close an extra
            // three tiles for artillery. Focus fire on high damage rates,
            // finishing weakened units first among comparable threats.
            let damage = e.weapon_damage().unwrap_or(0);
            let rate = u32::from(damage) * 100 / u32::from(e.fire_delay().max(1));
            let hp = u32::from(e.hp()) + u32::from(e.shield().map_or(0, |s| s.0));
            let gap = u.firing_gap(e);
            (
                gap + if e.range() > command_range { 0 } else { 3 },
                Reverse(rate),
                hp,
                e.id(),
            )
        })
        .map(|e| Command::Attack {
            unit,
            target: e.id(),
        })
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::land::Land;
    use crate::world::{Combat, Weapon};

    #[test]
    fn hidden_ore_does_not_change_scout_orders_and_visible_ore_funds_production() {
        let home = Pos { x: 8, y: 24 };
        let east = Pos { x: 40, y: 24 };
        let entry = Pos { x: 62, y: 62 };
        let setup = |ore| {
            let land = Land::flat(64, 64)
                .unwrap()
                .with_deposit(east.x, east.y, ore);
            let mut w = World::new(land, 1);
            w.spawn(LC, entry).unwrap();
            let command = w.spawn(UCS, home).unwrap();
            let factory = w.spawn_factory(UCS, Pos { x: 9, y: 24 }).unwrap();
            let scout = w.spawn(UCS, Pos { x: 10, y: 24 }).unwrap();
            w.enable_fog().unwrap();
            let mission = Defense::new(&w, command, entry, home).unwrap();
            for _ in 0..REVIEW {
                w.step().unwrap();
            }
            (w, mission, factory, scout)
        };
        let (mut w, mission, factory, scout) = setup(100);
        let orders = defense_orders(&w, UCS, mission);
        assert_eq!(orders, defense_orders(&setup(0).0, UCS, mission));
        assert_eq!(
            orders,
            [
                Command::Produce { unit: factory },
                Command::Move {
                    unit: scout,
                    to: east
                }
            ]
        );
        let issue = |w: &mut World, orders: Vec<Command>| {
            for order in orders {
                w.issue(UCS, order).unwrap();
            }
            for _ in 0..REVIEW {
                w.step().unwrap();
            }
        };
        issue(&mut w, orders);
        let orders = defense_orders(&w, UCS, mission);
        let resumed = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert_eq!(orders, defense_orders(&resumed, UCS, mission));
        assert_eq!(
            orders,
            [
                Command::Produce { unit: factory },
                Command::Harvest {
                    unit: scout,
                    at: east
                }
            ]
        );
        issue(&mut w, orders);
        assert_eq!(w.income(UCS), 100);
        assert_eq!(w.resources(east), 0);
    }

    #[test]
    fn commander_withdraws_escorts_target_artillery_and_lc_keeps_marching() {
        let mut w = World::new(Land::flat(64, 64).unwrap(), 1);
        let home = Pos { x: 32, y: 32 };
        let entry = Pos { x: 32, y: 60 };
        let command = w.spawn(UCS, support(home)).unwrap();
        let escort = w.spawn(UCS, home).unwrap();
        w.spawn(LC, Pos { x: 33, y: 32 }).unwrap();
        let gun = w.spawn(LC, Pos { x: 35, y: 32 }).unwrap();
        let combat = Combat {
            travel: crate::world::Travel::Instant,
            max_hp: 100,
            armor: 0,
            sight: 2,
            shield: None,
            weapon: Some(Weapon {
                burst_hold: None,
                damage: 50,
                range: 20.into(),
                delay: 5,
                harm: 2,
                magazine: None,
            }),
        };
        w.set_initial_profile(gun, combat, 100).unwrap();
        let mission = Defense::new(&w, command, entry, home).unwrap();
        w.issue(
            LC,
            Command::Move {
                unit: gun,
                to: entry,
            },
        )
        .unwrap();
        w.step().unwrap();
        assert_eq!(
            defense_orders(&w, UCS, mission),
            [
                Command::Move {
                    unit: command,
                    to: Pos { x: 32, y: 8 }
                },
                Command::Attack {
                    unit: escort,
                    target: gun
                }
            ]
        );
        assert!(
            !defense_orders(&w, LC, mission)
                .iter()
                .any(|order| matches!(order, Command::Attack {unit,..} if *unit==gun))
        );
    }
}
