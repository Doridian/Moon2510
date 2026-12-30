//! Surface and tunnel tactics for the UCS defense mission. Every action is a normal
//! player order; only visible enemies and ore are considered.
use super::formation;
use crate::mission::Layer;
use crate::objective::{DEADLINE, Defense, WAVE_INTERVAL};
use crate::turns::ORDERS_PER_MACHINE;
use crate::world::{Command, Player, Pos, Unit, World};
use std::cmp::Reverse;

const UCS: Player = Player(1);
const LC: Player = Player(0);
const MUSTER: u64 = 500;
const REVIEW: u64 = 50;
// Cover the tunnel attack at 25,000 and return for the next surface muster.
const TUNNEL_WATCH: std::ops::Range<u64> = 21_000..25_000;
const RETURN: u64 = 28_000;
const SQUAD: usize = 4;
// The eastern flank is open ground. Look for ore along the route and
// within a normal scout's eight-tile view beyond the waypoint.
const SCOUT_RADIUS: u16 = 32;
const MINING_RADIUS: u16 = SCOUT_RADIUS + 8;

/// Honor the mission's LC movement orders and use idle UCS escorts to earn
/// reinforcements before the timed attacks start.
pub fn defense_orders(world: &World, player: Player, mission: Defense) -> Vec<Command> {
    let enemies: Vec<_> = world
        .visible_units_on(player, Layer::Surface)
        .filter(|u| u.player() != player)
        .collect();
    let mut allies: Vec<_> = world
        .units()
        .filter(|u| u.player() == player && u.layer() == Layer::Surface && !u.is_builder())
        .collect();
    if player == LC {
        return advance(world, mission, &allies, &enemies);
    }
    if player != UCS {
        return Vec::new();
    }
    let mut orders = Vec::new();
    let mut budget = world.credits(UCS);
    if world.tunnels_enabled() {
        if let Some(gate) = world.gates().next() {
            guard_tunnel(world, mission, gate, &mut allies, &mut orders);
        } else if budget >= World::SHAFT_PRICE
            && let Some(unit) = world.shaft_builder()
            && let Some(at) = world.shaft_tiles(unit).max_by_key(|p| (p.y, p.x))
        {
            // Commission the southeast landing beside the constructor
            // before allocating the remaining balance to factories.
            budget -= World::SHAFT_PRICE;
            orders.push(Command::Shaft { unit, at });
        }
    }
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

/// Send an escort through the paid shaft during a lull. Ownership, current
/// orders and the visible layer determine membership after a save or reload.
fn guard_tunnel(
    world: &World,
    mission: Defense,
    gate: Pos,
    surface: &mut Vec<&Unit>,
    orders: &mut Vec<Command>,
) {
    let lower: Vec<_> = world
        .units()
        .filter(|u| u.player() == UCS && u.layer() == Layer::Tunnel)
        .collect();
    let mut committed = lower.len();
    surface.retain(|u| {
        if matches!(u.command(), Some(Command::Enter { .. })) {
            committed += 1;
            return false;
        }
        true
    });
    if TUNNEL_WATCH.contains(&world.tick()) && committed < SQUAD {
        let mut escorts = surface
            .iter()
            .copied()
            .filter(|u| u.id() != mission.tracked() && u.building().is_none() && u.cargo() == 0)
            .collect::<Vec<_>>();
        escorts.sort_by_key(|u| {
            let damage = u32::from(u.weapon_damage().unwrap_or_default()) * 100
                / u32::from(u.fire_delay().max(1));
            (
                Reverse(damage),
                Reverse(u.hp()),
                u.pos().distance(gate),
                u.id(),
            )
        });
        escorts.truncate(SQUAD - committed);
        surface.retain(|u| !escorts.iter().any(|e| e.id() == u.id()));
        orders.extend(escorts.iter().map(|u| Command::Enter {
            unit: u.id(),
            to: gate,
        }));
    }
    let enemies: Vec<_> = world
        .visible_units_on(UCS, Layer::Tunnel)
        .filter(|u| u.player() == LC)
        .collect();
    for u in lower {
        let unit = u.id();
        if let Some(attack) = defend(world, mission, u, &enemies) {
            if u.command() != Some(attack) {
                orders.push(attack);
            }
        } else if world.tick() >= RETURN {
            let leave = Command::Enter { unit, to: gate };
            if u.command() != Some(leave) {
                orders.push(leave);
            }
        } else if u.pos() == gate && u.command().is_none() {
            // Clear the landing and watch the junction below the factories.
            let to = Pos {
                x: gate.x.saturating_add(3),
                y: gate.y.saturating_sub(2),
            };
            orders.extend(formation(world, UCS, &[unit], to));
        }
    }
    // Give the next returning escort a free landing on the surface.
    if (RETURN..5 * WAVE_INTERVAL - MUSTER).contains(&world.tick()) {
        surface.retain(|u| {
            if u.pos() == gate && u.id() != mission.tracked() {
                if u.command().is_none() {
                    orders.extend(formation(world, UCS, &[u.id()], mission.target()));
                }
                return false;
            }
            true
        });
    }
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
                && !world
                    .visible_units_on(LC, Layer::Surface)
                    .any(|other| other.pos() == to)
            {
                return None;
            }
            let unit = u.id();
            let order = if let Some(e) = enemies
                .iter()
                .filter(|e| u.can_attack(e))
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
        // Intercept the column a heavy cannon's range ahead of the factories.
        let to = Pos {
            x: home.x,
            y: home.y.saturating_add(20).min(mission.entry().y),
        };
        let (mut cover, mut front) = (Vec::new(), Vec::new());
        for u in escorts() {
            if u.anti_air_damage().is_some() {
                cover.push(u.id());
            } else {
                front.push(u.id());
            }
        }
        // Once the ground force can screen every remaining launcher with
        // a squad to spare, hold the launchers one rank back in gun range.
        if front.len() >= cover.len() + SQUAD {
            let rear = Pos {
                x: to.x,
                y: to.y.saturating_sub(6).max(home.y),
            };
            orders.extend(formation(world, UCS, &cover, rear));
        } else {
            front.extend(cover);
        }
        orders.extend(formation(world, UCS, &front, to));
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
        // Withdraw from artillery and bombers the commander cannot engage.
        let retreat = Pos {
            x: home.x,
            y: home.y.saturating_sub(24),
        };
        if world.tick() == 0 {
            return formation(world, UCS, &[unit], support(home)).pop();
        }
        if enemies
            .iter()
            .any(|e| e.range() > u.range() || e.airborne() && !u.can_attack(e))
            && u.pos().y > retreat.y.saturating_add(3)
        {
            return formation(world, UCS, &[unit], retreat).pop();
        }
    }
    let command_range = world.unit(mission.tracked()).map_or(0, Unit::range);
    enemies
        .iter()
        .filter(|e| u.can_attack(e))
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
    fn reserve_shaft_payment_before_queueing_a_vehicle() {
        use crate::world::{Product, Travel};
        let gate = Pos { x: 9, y: 9 };
        let entry = Pos { x: 25, y: 28 };
        let home = Pos { x: 13, y: 12 };
        let land = Land::flat(32, 32).unwrap().with_tunnel(gate.x, gate.y);
        let mut world = World::new(land, 12);
        let unit = world.spawn(UCS, home).unwrap();
        let factory = world.spawn_factory(UCS, Pos { x: 12, y: 12 }).unwrap();
        world.spawn(LC, entry).unwrap();
        let combat = Combat {
            travel: Travel::Instant,
            max_hp: 100,
            armor: 0,
            sight: 1,
            max_temperature: 0,
            electronics: None,
            shield: None,
            weapon: None,
        };
        let builder = world.setup_shaft(Pos { x: 8, y: 8 }, combat).unwrap();
        world
            .set_defense(
                [combat; 3],
                Product {
                    combat,
                    price: 3600,
                    ticks: 300,
                },
            )
            .unwrap();
        world.enable_fog().unwrap();
        let mission = Defense::new(&world, unit, entry, home).unwrap();
        let orders = defense_orders(&world, UCS, mission);
        let build = Command::Shaft {
            unit: builder,
            at: gate,
        };
        assert!(orders.contains(&build));
        assert!(!orders.contains(&Command::Produce { unit: factory }));
        for order in orders {
            world.issue(UCS, order).unwrap();
        }
        assert_eq!(world.credits(UCS), 4000 - World::SHAFT_PRICE);
        assert!(!defense_orders(&world, UCS, mission).contains(&build));
    }

    #[test]
    fn tunnel_contact_only_draws_fire_from_visible_same_layer_escorts() {
        let gate = Pos { x: 7, y: 7 };
        let entry = Pos { x: 29, y: 27 };
        let home = Pos { x: 7, y: 16 };
        let setup = |x| {
            let land = (5..=25).fold(Land::flat(32, 32).unwrap(), |l, x| l.with_tunnel(x, 7));
            let mut world = World::new(land, 12);
            world.spawn(LC, entry).unwrap();
            let command = world.spawn(UCS, home).unwrap();
            world.spawn(UCS, gate).unwrap();
            world.setup_tunnels(&[gate]).unwrap();
            let unit = world.spawn_tunnel(UCS, Pos { x: 6, y: 7 }).unwrap();
            let target = world.spawn_tunnel(LC, Pos { x, y: 7 }).unwrap();
            world.enable_fog().unwrap();
            let mission = Defense::new(&world, command, entry, home).unwrap();
            (world, mission, Command::Attack { unit, target })
        };
        let (world, mission, attack) = setup(8);
        let (hidden, other, _) = setup(23);
        let mut orders = defense_orders(&hidden, UCS, other);
        let (far, _, _) = setup(24);
        assert_eq!(orders, defense_orders(&far, UCS, other));
        assert!(!orders.contains(&attack));
        orders.insert(0, attack);
        assert_eq!(defense_orders(&world, UCS, mission), orders);
        // The underground column retains its scripted point orders.
        assert_eq!(
            defense_orders(&world, LC, mission),
            defense_orders(&hidden, LC, other)
        );
    }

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
    fn ground_escorts_do_not_chase_a_bomber_after_liftoff() {
        use crate::world::{AirWeapon, Travel};
        let mut w = World::new(Land::flat(64, 64).unwrap(), 12);
        let home = Pos { x: 32, y: 32 };
        let command = w.spawn(UCS, support(home)).unwrap();
        let escort = w.spawn(UCS, home).unwrap();
        let aircraft = w
            .spawn_profile(
                LC,
                Pos { x: 35, y: 32 },
                Combat {
                    max_hp: 500,
                    armor: 0,
                    sight: 5,
                    weapon: None,
                    max_temperature: 0,
                    electronics: None,
                    shield: None,
                    travel: Travel::Vehicle { straight: 2 },
                },
                100,
            )
            .unwrap();
        w.configure_aviation(aircraft, Some(false), AirWeapon::None)
            .unwrap();
        let mission = Defense::new(&w, command, Pos { x: 32, y: 60 }, home).unwrap();
        let attack = Command::Attack {
            unit: escort,
            target: aircraft,
        };
        assert!(defense_orders(&w, UCS, mission).contains(&attack));
        w.issue(
            LC,
            Command::Move {
                unit: aircraft,
                to: Pos { x: 48, y: 32 },
            },
        )
        .unwrap();
        for _ in 0..10 {
            w.step().unwrap();
        }
        assert!(w.unit(aircraft).unwrap().airborne());
        let orders = defense_orders(&w, UCS, mission);
        assert!(orders.contains(&Command::Move {
            unit: command,
            to: Pos { x: 32, y: 8 },
        }));
        assert!(
            !orders
                .iter()
                .any(|cmd| matches!(cmd, Command::Attack{target,..} if *target==aircraft))
        );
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
            max_temperature: 0,
            electronics: None,
            shield: None,
            weapon: Some(Weapon {
                rounds: 1,
                effect: crate::world::Effect::Direct,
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
