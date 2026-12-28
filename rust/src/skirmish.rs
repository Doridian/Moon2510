//! Skirmish setup and a simple opponent. The bot submits ordinary orders
//! once per turn. Its choices are outside the authoritative tick loop.
mod builders;
pub use builders::{builders, installed_builders};
mod conquest;
mod formation;
pub use conquest::conquest_orders;
pub use formation::formation;

use crate::land::Land;
use crate::objective::{EdLesson, Objective};
use crate::session::{Session, invalid};
use crate::turns::ORDERS_PER_MACHINE;
use crate::world::{Building, Command, Player, Pos, Unit, World};
use std::cmp::Reverse;
use std::io;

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
    let cost = world.construction_cost(building)?;
    if budget < cost {
        return None;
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
        let cmd = Command::Construct {
            unit: builder.id(),
            at: Pos { x, y },
            building,
        };
        if building == Building::Mine && world.mine_deposit(Pos { x, y }).is_none() {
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

fn orders(world: &World, player: Player, objective: Objective) -> Vec<Command> {
    let marker = objective.scout_target();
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
    let mut budget = world.credits(player);
    for actor in world.units().filter(|unit| unit.player() == player) {
        if commands.len() == ORDERS_PER_MACHINE as usize {
            break;
        }
        let unit = actor.id();
        if actor.is_builder() {
            if let Some((cmd, cost)) = build_order(world, actor, budget) {
                if waiting(5)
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
        } else if let Some((queued, _)) = actor.production() {
            if actor.building() == Some(Building::Base) && carriers >= 2 {
                continue;
            }
            let cost = world.vehicle_cost(unit);
            if queued == 0 && budget >= cost && world.powered(unit) {
                commands.push(Command::Produce { unit });
                budget -= cost;
            }
        } else if actor.is_carrier() {
            if !waiting(4)
                && refinery
                && let Some(mine) = mine
                && actor.command().is_none()
                && (actor.cargo() > 0 || world.mine_deposit(mine.pos()).is_some())
            {
                commands.push(Command::Harvest {
                    unit,
                    at: mine.pos(),
                });
            }
        } else if actor.building().is_some() || waiting(7) {
            continue;
        } else if let Some(enemy) = world
            .visible_units(player)
            .filter(|u| u.player() != player)
            .min_by_key(|u| {
                (
                    actor.pos().distance(u.pos()),
                    u.building().is_some(),
                    u.id(),
                )
            })
        {
            commands.push(Command::Attack {
                unit,
                target: enemy.id(),
            });
        } else if world.fog_enabled() {
            if let Some(Command::Move { to, .. }) = actor.command()
                && !world.explored(player, to)
                && !world.tick().is_multiple_of(100)
            {
                claimed.push(to);
            } else if let Some(to) = world.scout(actor, marker, &claimed) {
                claimed.push(to);
                commands.push(Command::Move { unit, to });
            }
        }
    }
    commands
}

/// Follow the mission's move orders into the base. The escort screens
/// the southern approach while the command vehicle shelters to the west.
pub fn defense_orders(
    world: &World,
    player: Player,
    mission: crate::objective::Defense,
) -> Vec<Command> {
    let enemies: Vec<_> = world
        .visible_units(player)
        .filter(|u| u.player() != player)
        .collect();
    // Move requests share a single target. Spread each new wave into
    // adjacent slots so the first arrival cannot block the entire column.
    if player == Player(0) && world.tick().is_multiple_of(crate::objective::WAVE_INTERVAL) {
        let mut arrivals = Vec::new();
        let mut rally = mission.target();
        for u in world.units().filter(|u| u.player() == player) {
            if let Some(Command::Move { to, .. }) = u.command()
                && (world.tick() == 0
                    || to == mission.target() && u.pos().distance(mission.entry()) <= 9)
            {
                arrivals.push(u.id());
                rally = to;
            }
        }
        if !arrivals.is_empty() {
            return formation(world, player, &arrivals, rally);
        }
    }
    if player == Player(1) && world.tick() > 0 && enemies.is_empty() {
        // Regroup the escort at the approach before each scheduled wave.
        if world.tick() < crate::objective::DEADLINE - crate::objective::WAVE_INTERVAL
            && world.tick() % crate::objective::WAVE_INTERVAL
                == crate::objective::WAVE_INTERVAL - 500
        {
            let escorts = world
                .units()
                .filter(|u| {
                    u.player() == player && u.building().is_none() && u.id() != mission.tracked()
                })
                .map(Unit::id)
                .collect::<Vec<_>>();
            return formation(
                world,
                player,
                &escorts,
                Pos {
                    x: mission.target().x,
                    y: (mission.target().y + 9).min(mission.entry().y),
                },
            );
        }
        return Vec::new();
    }
    let mut budget = world.credits(player);
    world
        .units()
        .filter(|u| u.player() == player)
        .filter_map(|u| {
            let unit = u.id();
            if let Some((queued, _)) = u.production() {
                if queued == 0 && budget >= world.vehicle_cost(unit) {
                    budget -= world.vehicle_cost(unit);
                    return Some(Command::Produce { unit });
                }
                return None;
            }
            if player == Player(0)
                && let Some(Command::Move { to, .. }) = u.command()
                && u.pos().distance(to) > 2
                && !world.visible_units(player).any(|other| other.pos() == to)
            {
                return None;
            }
            if unit == mission.tracked() && world.tick() == 0 {
                let home = mission.target();
                return formation(
                    world,
                    player,
                    &[unit],
                    Pos {
                        x: home.x.saturating_sub(24),
                        y: home.y,
                    },
                )
                .pop();
            }
            // Keep the command unit behind the line, never pursuing a
            // retreating target out of its own weapon range.
            let command = if let Some(enemy) = enemies
                .iter()
                .filter(|enemy| {
                    unit != mission.tracked() || u.pos().distance(enemy.pos()) <= u.range()
                })
                .min_by_key(|e| {
                    (
                        if player == Player(0) {
                            u.pos().distance(e.pos())
                        } else {
                            u.pos().distance(e.pos()).saturating_sub(u.range())
                        },
                        Reverse(if player == Player(1) {
                            e.weapon_damage().unwrap_or(0)
                        } else {
                            0
                        }),
                        e.id(),
                    )
                }) {
                Command::Attack {
                    unit,
                    target: enemy.id(),
                }
            } else if player == Player(0)
                && !matches!(u.command(), Some(Command::Move { .. }))
                && u.pos().distance(mission.target()) > 1
            {
                Command::Move {
                    unit,
                    to: mission.target(),
                }
            } else {
                return None;
            };
            (Some(command) != u.command()).then_some(command)
        })
        .take(ORDERS_PER_MACHINE as usize)
        .collect()
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::turns::{Host, MachineId, OrderNo, OrderSource};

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
        let session = play(12, 3);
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
        assert_eq!(win.world().winner(), Some(Player(2)));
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
