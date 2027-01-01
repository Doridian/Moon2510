//! Skirmish setup and a simple opponent. The bot submits ordinary orders
//! once per turn. Its choices are outside the authoritative tick loop.
mod builders;
pub use builders::{builders, installed_builders};
mod siege;
mod tutorial_ed3;
mod tutorial_ucs;
mod ucs10;
mod ucs5;
mod ucs6;
mod ucs7;
mod ucs8;
mod ucs9;
pub use siege::siege_orders;
pub use tutorial_ed3::tutorial_ed3_orders;
pub use tutorial_ucs::tutorial_ucs_orders;
pub use ucs5::ucs5_orders;
pub use ucs6::ucs6_orders;
pub use ucs7::ucs7_orders;
pub use ucs8::ucs8_orders;
pub use ucs9::ucs9_orders;
pub use ucs10::ucs10_orders;
mod conquest;
mod defense;
mod ed10;
mod ed4;
mod ed5;
mod ed6;
mod ed7;
mod ed8;
mod ed9;
mod passage;
mod salvage;
pub use ed5::ed5_orders;
pub use ed6::ed6_orders;
pub use ed7::ed7_orders;
pub use ed8::ed8_orders;
pub use ed9::ed9_orders;
pub use ed10::ed10_orders;
pub use passage::passage_orders;
pub use salvage::salvage_orders;
mod escort;
pub use ed4::ed4_orders;
mod formation;
pub use escort::escort_orders;
mod layout;
mod lc;
mod lc10;
mod lc4;
mod lc5;
mod lc6;
mod lc7;
mod tutorial_lc;
pub use tutorial_lc::tutorial_lc_orders;
mod lc8;
mod lc9;
pub use lc4::lc4_orders;
pub use lc5::lc5_orders;
pub use lc6::lc6_orders;
pub use lc7::lc7_orders;
pub use lc8::lc8_orders;
pub use lc9::lc9_orders;
pub use lc10::lc10_orders;
mod ore;
mod patrol;
mod relief;
mod resume;
mod split;
mod supply;
#[cfg(test)]
mod targeting;
pub use conquest::conquest_orders;
pub use defense::defense_orders;
pub use formation::{formation, planned_formation};
pub use lc::{lc_orders, lc2_orders, lc3_orders};

use crate::land::Land;
use crate::objective::{EdLesson, Objective};
use crate::session::{Session, invalid};
use crate::turns::ORDERS_PER_MACHINE;
use crate::world::{Building, Command, FireObstruction, Player, Pos, Unit, World};
use std::cmp::Reverse;
use std::io;

// A burst spends its ammunition at launch. An empty gun can still
// land subsequent pulses if the same contact stays visible and in range.
fn keep_beam(unit: &Unit, contacts: &[&Unit]) -> bool {
    unit.sustaining_beam()
        && matches!(unit.command(), Some(Command::Attack { target, .. })
        if contacts.iter().any(|e| {
            e.id() == target && unit.can_attack(e) && unit.firing_gap(e) == 0
        }))
}

/// Give a requested delivery a site. Spend from the surface balance
/// before the rest of the economy queues vehicles. A replacement must
/// be paid for in full if the original pad is destroyed.
pub fn delivery_order(game: &Session, player: Player) -> Option<Command> {
    let w = game.world();
    let building = Building::LandingZone;
    if player != Player(1)
        || w.pad_in_transit() == 0 && w.pad_carriers_in_transit() == 0
        || w.pad_eta().is_some()
        || w.credits(player) < w.construction_cost(building)?
    {
        return None;
    }
    let active = match game.objective() {
        Objective::Ed5(m) => m.may_order(player),
        Objective::Ed6(m) => m.may_order(player),
        Objective::Ed8(m) => m.may_order(player),
        Objective::Ed9(m) => m.may_order(player),
        Objective::Ed10(m) => m.may_order(player),
        Objective::Ucs6(m) => m.may_order(player),
        Objective::Siege(m) => m.goals()[1] == 0,
        Objective::Conquest(m) => m.goals()[0] != 0,
        _ => w.ed2(),
    };
    if !active {
        return None;
    }
    let builder = w
        .units()
        .find(|u| u.player() == player && u.is_builder() && u.construction().is_none())?;
    let at = layout::placement(w, builder, building)?;
    Some(Command::Construct {
        unit: builder.id(),
        building,
        at,
    })
}

/// The longest continuous dry row. Prefer the centre of the map, then the
/// uppermost and leftmost run. Both vehicles start facing into that lane.
fn lane(world: &World) -> io::Result<[Pos; 2]> {
    let land = world.land();
    let mut best = None;
    let mut score = (0, Reverse(u16::MAX));
    for y in 0..land.height() {
        let mut length = 0;
        for x in 0..land.width() {
            if !world.standable(Pos { x, y }) {
                length = 0;
                continue;
            }
            length += 1;
            let candidate = (length, Reverse(y.abs_diff(land.height() / 2)));
            if length >= 4 && candidate > score {
                score = candidate;
                best = Some([
                    Pos {
                        x: x + 1 - length,
                        y,
                    },
                    Pos { x, y },
                ]);
            }
        }
    }
    best.ok_or_else(|| invalid("map has no dry starting lane four tiles long"))
}

fn distance(a: Pos, b: Pos) -> u32 {
    u32::from(a.x.abs_diff(b.x)) + u32::from(a.y.abs_diff(b.y))
}

// Each tie resolves toward the opposing base or centre, then by row and column.
fn vacancy(world: &World, near: Pos, toward: Pos, taken: &[Pos]) -> io::Result<Pos> {
    let land = world.land();
    (0..land.height())
        .flat_map(|y| (0..land.width()).map(move |x| Pos { x, y }))
        .filter(|p| world.standable(*p) && !taken.contains(p))
        .min_by_key(|p| (distance(*p, near), distance(*p, toward)))
        .ok_or_else(|| invalid("not enough dry ground to place all players"))
}

pub fn start(land: Land, starts: Option<[Pos; 2]>, seed: u64) -> io::Result<Session> {
    start_match(land, 2, starts.as_ref().map(|s| s.as_slice()), seed)
}

// Equal integer distances around the playable rectangle, clockwise from
// the upper-left corner. Land dimensions are bounded by 256.
fn perimeter(land: &Land, slot: u8, players: u8) -> Pos {
    let b = land.border();
    let w = land.width() - 2 * b - 1;
    let h = land.height() - 2 * b - 1;
    let along = 2 * (w + h) * u16::from(slot) / u16::from(players);
    let (x, y) = if along < w {
        (along, 0)
    } else if along < w + h {
        (w, along - w)
    } else if along < 2 * w + h {
        (2 * w + h - along, h)
    } else {
        (0, 2 * (w + h) - along)
    };
    Pos { x: b + x, y: b + y }
}

/// Place each player's factory, then its vehicle in slot order. Reserve
/// every valid mission start before relocating blocked or duplicate points.
pub fn start_match(
    land: Land,
    players: u8,
    starts: Option<&[Pos]>,
    seed: u64,
) -> io::Result<Session> {
    if !(2..=16).contains(&players) {
        return Err(invalid("skirmishes need 2 to 16 players"));
    }
    let centre = Pos {
        x: land.width() / 2,
        y: land.height() / 2,
    };
    let mut world = World::new(land, seed);
    let mut bases = match starts {
        Some(points) => points
            .get(..usize::from(players))
            .ok_or_else(|| invalid("too few mission starting points"))?
            .to_vec(),
        None if players == 2 => lane(&world)?.to_vec(),
        None => (0..players)
            .map(|slot| perimeter(world.land(), slot, players))
            .collect(),
    };
    let toward = |bases: &[Pos], i: usize| if players == 2 { bases[1 - i] } else { centre };
    for i in 0..bases.len() {
        if !world.standable(bases[i]) || bases[..i].contains(&bases[i]) {
            bases[i] = vacancy(&world, bases[i], toward(&bases, i), &bases)?;
        }
    }
    let mut taken = bases.clone();
    for (slot, &factory) in bases.iter().enumerate() {
        let player = Player(slot as u8);
        let vehicle = vacancy(&world, factory, toward(&bases, slot), &taken)?;
        taken.push(vehicle);
        world
            .spawn_factory(player, factory)
            .map_err(|e| invalid(e.to_string()))?;
        world
            .spawn(player, vehicle)
            .map_err(|e| invalid(e.to_string()))?;
    }
    Session::new(world, players)
}

// Probe the actual placement rules. Start north and try the cardinal tiles
// before the diagonals to leave a clear diagonal approach to the factory.
fn build_order(world: &World, builder: &Unit, budget: u32) -> Option<(Command, u32)> {
    if builder.construction().is_some() {
        return None;
    }
    let building = [
        Building::PowerPlant,
        Building::Base,
        Building::Mine,
        Building::Refinery,
        Building::Factory,
    ]
    .into_iter()
    .find(|&kind| {
        world.construction_cost(kind).is_some()
            && world
                .units()
                .filter(|u| u.player() == builder.player() && u.building() == Some(kind))
                .count()
                < if world.conquest() && kind == Building::Factory {
                    4
                } else {
                    1
                }
    })?;
    build_site(world, builder, budget, building)
}

fn build_site(
    world: &World,
    builder: &Unit,
    budget: u32,
    building: Building,
) -> Option<(Command, u32)> {
    let cost = world.construction_cost(building)?;
    if budget < cost {
        return None;
    }
    if world.construction_footprint(building)? != crate::mesh::Footprint::SINGLE {
        let Some(at) = layout::placement(world, builder, building) else {
            let to = layout::relocate(world, builder, building)?;
            return Some((
                Command::Move {
                    unit: builder.id(),
                    to,
                },
                0,
            ));
        };
        return Some((
            Command::Construct {
                unit: builder.id(),
                building,
                at,
            },
            cost,
        ));
    }
    let pos = builder.pos();
    // Mirror the initial layout so every Basin mine reaches the same seams.
    let east = if world.builder_skirmish() && pos.x >= world.land().width() / 2 {
        -1
    } else {
        1
    };
    let south = if world.builder_skirmish() && pos.y >= world.land().height() / 2 {
        -1
    } else {
        1
    };
    for (dx, dy) in [
        (0, -1),
        (1, 0),
        (0, 1),
        (-1, 0),
        (1, -1),
        (1, 1),
        (-1, 1),
        (-1, -1),
    ] {
        let (Some(x), Some(y)) = (
            pos.x.checked_add_signed(east * dx),
            pos.y.checked_add_signed(south * dy),
        ) else {
            continue;
        };
        let at = Pos { x, y };
        let cmd = Command::Construct {
            unit: builder.id(),
            at,
            building,
        };
        if resume::basin(world) {
            if world.can_place(builder.id(), building, at)
                && (building != Building::Mine
                    || world.visible_mine_deposit(builder.player(), at).is_some())
            {
                return Some((cmd, cost));
            }
            continue;
        }
        if building == Building::Mine && world.mine_deposit(at).is_none() {
            continue;
        }
        if world.clone().issue(builder.player(), cmd).is_ok() {
            return Some((cmd, cost));
        }
    }
    None
}

/// Queue one reinforcement per idle factory. Attack the nearest enemy,
/// preferring vehicles and then the lowest ID on ties.
pub fn bot(world: &World, player: Player) -> Vec<Command> {
    orders(world, player, Objective::None)
}

/// Wait for the credit comparison to start before moving ore, and finish
/// the training quota before attacking. Only the mission demo waits.
pub fn mission_bot(game: &Session, player: Player) -> Vec<Command> {
    orders(game.world(), player, game.objective())
}

/// Use an existing ED ore route after reserving workers for mission orders.
/// A stopped carrier can still deliver its cargo after the last pickup.
fn haul_ore<'a>(
    world: &World,
    workers: impl IntoIterator<Item = &'a Unit>,
    commands: &mut Vec<Command>,
) {
    let own = || world.units().filter(|u| u.player() == Player(1));
    let Some(mine) = own().find(|u| u.building() == Some(Building::Mine)) else {
        return;
    };
    if !own().any(|u| u.building() == Some(Building::Refinery)) {
        return;
    }
    let at = mine.pos();
    let available = world.mine_available(at);
    for u in workers {
        if commands.len() >= ORDERS_PER_MACHINE as usize {
            break;
        }
        if u.player() == Player(1)
            && u.is_carrier()
            && u.command().is_none()
            && (available || u.cargo() != 0)
        {
            commands.push(Command::Harvest { unit: u.id(), at });
        }
    }
}

fn orders(world: &World, player: Player, objective: Objective) -> Vec<Command> {
    let ed = world.ed_campaign();
    let marker = match objective {
        Objective::Ed1(e) => {
            if player == Player(0) && !e.enemy_ai() || e.goals()[1] != 0 {
                return Vec::new();
            }
            Some(e.base())
        }
        Objective::Ed2(e) => {
            if player == Player(0) && !e.enemy_ai() || e.goals()[0] != 0 {
                return Vec::new();
            }
            e.point(1)
        }
        _ => objective.scout_target(),
    };
    let scout =
        !ed || player == Player(1) && !matches!(objective,Objective::Ed1(e) if e.goals()[0]!=0);
    let waiting = |goal| {
        matches!(
            objective.ed_lesson(goal),
            Some(EdLesson::Waiting | EdLesson::Active)
        )
    };
    let carriers = world
        .units()
        .filter(|u| u.player() == player && u.is_carrier())
        .count();
    let mine = world
        .units()
        .find(|u| u.player() == player && u.building() == Some(Building::Mine));
    let refinery = world
        .units()
        .any(|u| u.player() == player && u.building() == Some(Building::Refinery));
    let mut commands = Vec::new();
    let mut claimed = Vec::new();
    if world.finished() {
        return commands;
    }
    // Reserve takeover orders before a full army can fill the turn.
    // Stop sales in unit order so a retained factory can produce immediately.
    if world.builder_skirmish() {
        let spent = resume::cash_in(world, player);
        commands.extend(
            world
                .units()
                .filter(|u| u.player() == player)
                .filter(|u| u.sale_ticks().is_some() != (spent == Some(u.id())))
                .map(|u| Command::Sell {
                    unit: u.id(),
                    enabled: spent == Some(u.id()),
                }),
        );
    }
    if world.production_paused(player) {
        commands.push(Command::PauseProduction { paused: false });
    }
    if world.builder_skirmish() || world.placed_faction(player).is_some() {
        commands.extend(world.restore_power_orders(player));
    }
    // After exploration, sweep both ends of the attack route. Even
    // after losing our base, raiders can be camping there. Only visit
    // the five sites the script revealed, never unseen enemy positions.
    let relief = if let Objective::Ed2(e) = objective
        && player == Player(1)
        && !world
            .units()
            .any(|u| u.player() == player && (u.is_builder() || u.is_factory()))
    {
        if e.wave_period() != 0 {
            e.point(4)
        } else {
            let leg = world.tick() / (crate::objective::Ed2::WAVE_INTERVAL / 2);
            e.point(if leg.is_multiple_of(2) {
                4
            } else {
                (leg / 2 % 4) as usize
            })
        }
    } else {
        None
    };
    let mut returning = Vec::new();
    let check_routes = objective == Objective::None && world.generic_skirmish();
    let check_fire = check_routes || objective == Objective::None && world.builder_skirmish();
    let mut budget = world.credits(player);
    let priority = resume::priority(world, player);
    if check_routes && let Some((order, remaining)) = relief::funding(world, player) {
        commands.push(order);
        budget = remaining;
    }
    // An earlier builder or carrier order could spend the last affordable tank.
    if let Some(reserved) = split::fallback(world, player, budget, &mut commands) {
        budget -= reserved;
    }
    let deliveries = if check_routes {
        supply::route(world, player, &mut commands, &mut claimed)
    } else {
        Default::default()
    };
    let workers = if check_routes {
        ore::workers(world, player, &mut commands)
    } else {
        Default::default()
    };
    let patrolling = check_fire && world.fog_enabled() && patrol::explored(world, player);
    let mut scouts = Vec::new();
    let mut regions = std::collections::BTreeMap::new();
    for actor in world.units().filter(|unit| unit.player() == player) {
        if commands.len() == ORDERS_PER_MACHINE as usize {
            break;
        }
        // Replacing an active order discards the rest of a paid burst.
        // The firing check already requires a live, visible target in range.
        if check_fire && actor.sustaining_beam() {
            continue;
        }
        let unit = actor.id();
        // A scout order interrupts a flight or resets a partly paid refill.
        if world.placed_courier(unit) || deliveries.contains(&unit) || workers.contains(&unit) {
            continue;
        }
        if actor.is_builder() {
            if let Some((cmd, cost)) = resume::build(world, actor, budget, priority) {
                if (waiting(5) || objective.is_ed1())
                    && matches!(
                        cmd,
                        Command::Construct {
                            building: Building::Factory,
                            ..
                        }
                    )
                {
                    continue;
                }
                commands.push(cmd);
                budget -= cost;
            }
            continue;
        }
        if let Some((queued, _)) = actor.production() {
            if world.is_airfield(unit) {
                continue;
            }
            if priority != resume::Priority::Normal && actor.building() == Some(Building::Base) {
                // An inherited repeat can spend the reserve as
                // soon as the existing carrier leaves the queue.
                if world.repeat_production(unit) {
                    commands.push(Command::RepeatProduction {
                        unit,
                        enabled: false,
                    });
                }
                continue;
            }
            if queued != 0 || actor.building() == Some(Building::Base) && carriers >= 2 {
                continue;
            }
            let cost = world.vehicle_cost(unit);
            // Even an empty repeat queue could spend a teammate's gift
            // on the next tick. Vehicles in the doorway can still move.
            if check_routes && !world.factory_exit_possible(unit, Some(player)) {
                if world.repeat_production(unit) {
                    commands.push(Command::RepeatProduction {
                        unit,
                        enabled: false,
                    });
                }
            } else if budget >= cost && world.powered(unit) {
                commands.push(Command::Produce { unit });
                budget -= cost;
            }
            continue;
        }
        if actor.is_carrier() {
            if !waiting(4)
                && refinery
                && let Some(mine) = mine
                && actor.command().is_none()
                && (actor.cargo() > 0 || world.mine_available(mine.pos()))
            {
                commands.push(Command::Harvest {
                    unit,
                    at: mine.pos(),
                });
            }
            continue;
        }
        if actor.building().is_some() || waiting(7) || ed && actor.weapon_damage().is_none() {
            continue;
        }
        let mut nearest = |skip_ridges: bool| {
            world
                .visible_units(player)
                .filter(|u| u.player() != player && actor.can_attack(u))
                .filter(|u| !check_fire || actor.worth_firing_at(u))
                .filter(|u| !world.has_teams() || world.hostile(player, u.player()))
                .filter(|target| {
                    !check_fire
                        || (actor.layer() == target.layer()
                            && (actor.firing_gap(target) == 0
                                || regions
                                    .entry(actor.domain())
                                    .or_insert_with(|| world.firing_regions(actor))
                                    .reaches(actor, target)))
                })
                .filter(|target| {
                    !skip_ridges
                        || !matches!(
                            world.fire_obstruction(player, unit, target.id()),
                            Some(FireObstruction::Terrain(_))
                        )
                })
                // The garrison defends each position. Seeing an intruder from
                // one outpost does not send every guard across the map.
                .filter(|u| {
                    !ed || player == Player(1)
                        || actor.firing_gap(u) == 0
                        || actor.pos().distance(u.closest_tile(actor.pos()))
                            <= u16::from(actor.sight())
                })
                .min_by_key(|u| {
                    (
                        // Keep the ED2 assault on local targets when distant
                        // reinforcements become visible.
                        // At equal range, still prefer an armed opponent.
                        if objective.is_ed2() && player == Player(1) {
                            actor.firing_gap(u)
                        } else {
                            0
                        },
                        ed && u.weapon_damage().is_none(),
                        actor.pos().distance(u.closest_tile(actor.pos())),
                        u.building().is_some(),
                        u.id(),
                    )
                })
        };
        let enemy = nearest(false);
        let mut target = enemy.map(Unit::id);
        if check_fire && let Some(enemy) = enemy {
            if let Some(Command::Move { to, .. }) = actor.command()
                && !claimed.contains(&to)
                && world.approaching_post(actor, enemy, to)
            {
                claimed.push(to);
                continue;
            }
            // Prefer a clear shot now. If there is no known route around
            // a ridge, pursue another visible contact before waiting.
            if let Some(block) = world.fire_obstruction(player, unit, enemy.id()) {
                if let Some(clear) = world.advance_target(actor) {
                    target = Some(clear);
                } else if let Some(to) = world.firing_post(actor, enemy, block, &claimed) {
                    claimed.push(to);
                    commands.push(Command::Move { unit, to });
                    continue;
                } else if matches!(block, FireObstruction::Terrain(_)) {
                    target = nearest(true).map(Unit::id).or(target);
                }
            }
        }
        if let Some(target) = target {
            let cmd = Command::Attack { unit, target };
            if !ed || actor.command() != Some(cmd) {
                commands.push(cmd);
            }
        } else {
            if check_routes
                && let Some(to) = regions
                    .get_mut(&actor.domain())
                    .and_then(|map| map.reserve_bank(actor))
            {
                let advance = Command::AttackMove { unit, to };
                if actor.command() != Some(advance) {
                    commands.push(advance);
                }
                continue;
            }
            if patrolling {
                if !matches!(actor.command(), Some(Command::Attack { .. })) {
                    scouts.push(unit);
                }
            } else if world.fog_enabled() && scout {
                if let Some(Command::Move { to, .. }) = actor.command()
                    && !world.explored(player, to)
                    && !world.tick().is_multiple_of(100)
                {
                    claimed.push(to);
                } else if let Some(to) = world.scout(actor, marker, &claimed) {
                    claimed.push(to);
                    commands.push(Command::Move { unit, to });
                    continue;
                } else if relief.is_some_and(|home| actor.pos().distance(home) > 8) {
                    returning.push(unit);
                } else if check_fire && !matches!(actor.command(), Some(Command::Attack { .. })) {
                    // Whatever is still unexplored lies out of reach.
                    scouts.push(unit);
                }
            }
            // A hovercraft can leave the waters a ship can fire across.
            if check_routes && matches!(actor.command(), Some(Command::Attack { .. })) {
                commands.push(Command::Stop { unit });
            }
        }
    }
    if !scouts.is_empty() {
        commands.extend(patrol::orders(world, player, &scouts));
        commands.truncate(ORDERS_PER_MACHINE as usize);
    }
    if let Some(home) = relief
        && !returning.is_empty()
        && world.tick().is_multiple_of(100)
    {
        commands.extend(formation(world, player, &returning, home));
        commands.truncate(ORDERS_PER_MACHINE as usize);
    }
    commands
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::turns::{Host, MachineId, OrderNo, OrderSource};

    #[test]
    fn parked_capture_worker_leaves_the_last_load_for_a_spare_carrier() {
        // Exercise the two planners with a single timed mine and two
        // carriers, without playing the entire radar mission.
        let ed = Player(1);
        let hq = Pos { x: 22, y: 12 };
        let mine = Pos { x: 13, y: 11 };
        let mut w = World::new(Land::flat(32, 32).unwrap().with_deposit(13, 9, 3), 12);
        let recipe = crate::world::tests::builder_recipe();
        let gun = recipe.vehicle.combat;
        w.outpost(hq, false, crate::mesh::Footprint::SINGLE)
            .unwrap();
        w.spawn_profile(ed, Pos { x: 1, y: 1 }, gun, 100).unwrap();
        w.set_ed1(recipe, [gun, gun, recipe.carrier.combat])
            .unwrap();
        w.step().unwrap();
        w.deploy_constructor(Pos { x: 12, y: 12 });
        let unit = w.units().find(|u| u.is_builder()).unwrap().id();
        for (building, at) in [
            (Building::PowerPlant, Pos { x: 11, y: 12 }),
            (Building::Base, Pos { x: 12, y: 11 }),
            (Building::Mine, mine),
            (Building::Refinery, Pos { x: 13, y: 12 }),
        ] {
            w.issue(ed, Command::Construct { unit, at, building })
                .unwrap();
            w.step().unwrap();
            w.step().unwrap();
        }
        let base = w
            .units()
            .find(|u| u.player() == ed && u.building() == Some(Building::Base))
            .unwrap()
            .id();
        for _ in 0..2 {
            w.issue(ed, Command::Produce { unit: base }).unwrap();
            w.step().unwrap();
            w.step().unwrap();
        }
        let [worker, spare]: [_; 2] = w
            .units()
            .filter(|u| u.is_carrier())
            .map(Unit::id)
            .collect::<Vec<_>>()
            .try_into()
            .unwrap();
        let to = Pos { x: 21, y: 12 };
        w.issue(ed, Command::Move { unit: worker, to }).unwrap();
        for _ in 0..World::ED_MINE_TICKS {
            w.step().unwrap();
        }
        assert_eq!(w.unit(worker).unwrap().pos(), to);
        assert_eq!(w.mine_deposit(mine), None);
        assert_eq!(w.ed_mining(), Some((World::ED_MINE_TICKS, 3)));
        let mut orders = vec![];
        let idle = ed8::capture(&w, &mut orders, [hq].into_iter());
        haul_ore(&w, idle, &mut orders);
        assert_eq!(
            orders,
            [Command::Harvest {
                unit: spare,
                at: mine
            }]
        );
        w.issue(ed, orders[0]).unwrap();
    }

    #[test]
    fn scouts_choose_the_same_route_when_unseen_enemies_change_position() {
        let orders = |at| {
            let mut world = World::new(Land::flat(32, 32).unwrap(), 7);
            world.spawn(Player(0), Pos { x: 4, y: 4 }).unwrap();
            world.spawn(Player(1), at).unwrap();
            world.enable_fog().unwrap();
            bot(&world, Player(0))
        };
        let opening = orders(Pos { x: 16, y: 4 });
        assert!(matches!(opening.as_slice(), [Command::Move { .. }]));
        assert_eq!(opening, orders(Pos { x: 30, y: 25 }));
        assert!(matches!(
            orders(Pos { x: 9, y: 4 }).as_slice(),
            [Command::Attack { .. }]
        ));
    }

    #[test]
    fn large_armies_stay_within_the_turn_budget() {
        let mut world = World::new(Land::flat(32, 32).unwrap(), 7);
        for i in 0..300 {
            world
                .spawn(
                    Player(0),
                    Pos {
                        x: i % 32,
                        y: i / 32,
                    },
                )
                .unwrap();
        }
        world.spawn(Player(1), Pos { x: 30, y: 30 }).unwrap();
        assert_eq!(bot(&world, Player(0)).len(), ORDERS_PER_MACHINE as usize);
        world
            .issue(Player(0), Command::PauseProduction { paused: true })
            .unwrap();
        let orders = bot(&world, Player(0));
        assert_eq!(orders.len(), ORDERS_PER_MACHINE as usize);
        assert_eq!(orders[0], Command::PauseProduction { paused: false });
        assert!(world.production_paused(Player(0)));
        world.issue(Player(0), orders[0]).unwrap();
        assert!(!world.production_paused(Player(0)));
    }

    #[test]
    fn overlap_and_invalid_starts_find_distinct_dry_tiles() {
        let map = Land::flat(16, 16).unwrap();
        let starts = [Pos { x: u16::MAX, y: 4 }; 2];
        let session = start(map, Some(starts), 7).unwrap();
        let w = session.world();
        let positions = w.units().map(|unit| unit.pos()).collect::<Vec<_>>();
        assert_eq!(positions.len(), 4);
        for (i, pos) in positions.iter().enumerate() {
            assert!(w.standable(*pos));
            assert!(!positions[..i].contains(pos));
        }
    }

    #[test]
    fn relocation_preserves_the_other_factory() {
        let bad = Pos { x: 16, y: 0 };
        let valid = Pos { x: 15, y: 0 };
        let session = start(Land::flat(16, 16).unwrap(), Some([bad, valid]), 1).unwrap();
        let factory = session
            .world()
            .units()
            .find(|u| u.is_factory() && u.player() == Player(1))
            .unwrap();
        assert_eq!(factory.pos(), valid);
    }

    fn play(seed: u64, players: u8) -> Session {
        let mut session = start_match(Land::flat(32, 16).unwrap(), players, None, seed).unwrap();
        let mut host = Host::new(players).unwrap();
        let mut sources: Vec<_> = (0..players)
            .map(|i| OrderSource::new(MachineId(i), OrderNo(0)).unwrap())
            .collect();
        let mut produced = false;
        for _ in 0..80 {
            for (slot, source) in sources.iter_mut().enumerate() {
                for command in bot(session.world(), Player(slot as u8)) {
                    host.submit(source.issue(command).unwrap()).unwrap();
                }
            }
            session.advance(host.seal().unwrap()).unwrap();
            let w = session.world();
            if w.tick() == 5 && players == 2 {
                assert_eq!(w.units().nth(1).unwrap().pos(), Pos { x: 6, y: 8 });
            }
            produced |= w.units().any(|u| u.id().get() > 2 * u32::from(players));
            if w.finished() {
                break;
            }
        }
        assert!(produced);
        assert!(session.world().finished());
        assert!(bot(session.world(), Player(0)).is_empty());
        session
    }

    #[test]
    fn full_matches_through_host_and_replica() {
        let draw = play(1, 2);
        assert_eq!(draw.world().winner(), None);
        assert_eq!(draw.world().units().count(), 2);
        assert!(draw.world().units().all(|u| u.is_factory()));
        assert!(draw.world().players().all(|p| draw.world().credits(p) == 0));
        let win = play(12, 2);
        assert_eq!(win.world().winner(), Some(Player(0)));
        assert_eq!(win.world().tick(), 185);
    }

    #[test]
    fn three_way_draw_and_five_way_win_preserve_machine_slots() {
        let session = play(9, 3);
        let world = session.world();
        assert_eq!(
            world.players().collect::<Vec<_>>(),
            [Player(0), Player(1), Player(2)]
        );
        assert!(world.finished());
        assert_eq!(session.next_sequences().len(), 3);
        assert_eq!(world.winner(), None);
        assert_eq!(world.tick(), 140);
        let win = play(12, 5);
        assert_eq!(win.world().winner(), Some(Player(0)));
        assert_eq!(win.world().tick(), 245);
        assert_eq!(win.world().players().count(), 5);
        assert_eq!(win.next_sequences().len(), 5);
    }

    #[test]
    fn permanently_blocked_factories_draw_even_with_funds() {
        // A seven-point border leaves only four usable tiles.
        let mut bytes = vec![0; 32 + 16 * 16 * 7 + 4];
        bytes[0] = 16;
        bytes[4] = 16;
        bytes[8] = 7;
        let mut w = World::new(Land::parse(&bytes, None).unwrap(), 1);
        for i in 0..4 {
            assert!(!w.finished());
            w.spawn_factory(
                Player(i),
                Pos {
                    x: 7 + u16::from(i % 2),
                    y: 7 + u16::from(i / 2),
                },
            )
            .unwrap();
        }
        assert!(w.finished());
        assert_eq!(w.winner(), None);
    }

    #[test]
    fn slot_limits_and_fixed_ids() {
        let land = Land::flat(32, 16).unwrap();
        for n in [0, 1, 17] {
            assert!(start_match(land.clone(), n, None, 1).is_err());
        }
        let starts = [Pos { x: 0, y: 0 }, Pos { x: 4, y: 4 }, Pos { x: 6, y: 6 }];
        assert!(start_match(land.clone(), 4, Some(&starts), 1).is_err());
        let session = start_match(land.clone(), 3, Some(&starts), 1).unwrap();
        assert_eq!(
            session
                .world()
                .units()
                .filter(|u| u.is_factory())
                .map(|u| u.pos())
                .collect::<Vec<_>>(),
            starts
        );
        let all = start_match(land, 16, None, 1).unwrap();
        assert_eq!(all.world().units().count(), 32);
        for (i, unit) in all.world().units().enumerate() {
            assert_eq!(unit.id().get() as usize, i + 1);
            assert_eq!(unit.player(), Player((i / 2) as u8));
            assert_eq!(unit.is_factory(), i % 2 == 0);
        }
    }
}
