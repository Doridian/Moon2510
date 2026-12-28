//! Group moves compile into independent orders. Nothing about the selection
//! or its layout needs to be trusted, sent over the wire, or saved.
use crate::mission::Layer;
use crate::turns::ORDERS_PER_MACHINE;
use crate::world::{Command, Player, Pos, UnitId, World};
use std::collections::{BTreeMap, BTreeSet};

/// Use the lowest eligible IDs if the selection exceeds the turn budget.
/// A move to a unit's own tile replaces any previous order too.
pub fn formation(world: &World, player: Player, selected: &[UnitId], target: Pos) -> Vec<Command> {
    if world.finished() || target.x >= world.land().width() || target.y >= world.land().height() {
        return Vec::new();
    }
    let selection: BTreeSet<_> = selected.iter().copied().collect();
    // Apply the budget globally by ID before assigning each layer's
    // formation. Coincident tiles on separate layers are independent.
    let mut groups = BTreeMap::<Layer, BTreeMap<Pos, UnitId>>::new();
    for unit in selection
        .into_iter()
        .filter_map(|id| world.unit(id))
        .filter(|u| u.player() == player && u.building().is_none() && u.construction().is_none())
        .take(ORDERS_PER_MACHINE as usize)
    {
        groups
            .entry(unit.layer())
            .or_default()
            .insert(unit.pos(), unit.id());
    }
    let mut orders = BTreeMap::new();
    for (layer, units) in groups {
        orders.extend(formation_on(world, player, layer, &units, target));
    }
    orders
        .into_iter()
        .map(|(unit, to)| Command::Move { unit, to })
        .collect()
}

fn formation_on(
    world: &World,
    player: Player,
    layer: Layer,
    units: &BTreeMap<Pos, UnitId>,
    target: Pos,
) -> BTreeMap<UnitId, Pos> {
    let mut orders = BTreeMap::new();
    for mut region in world.movement_regions_on(layer, player, units) {
        let mut movers: Vec<_> = region
            .iter()
            .copied()
            .filter(|at| units.contains_key(at))
            .collect();
        let n = movers.len();
        // Translate compact groups without changing their shape. Reject a
        // partial fit rather than folding several destinations onto one tile.
        let left = movers
            .iter()
            .map(|p| p.x)
            .min()
            .expect("region has a mover");
        let top = movers
            .iter()
            .map(|p| p.y)
            .min()
            .expect("region has a mover");
        let width = movers.iter().map(|p| p.x - left).max().unwrap_or_default();
        let height = movers.iter().map(|p| p.y - top).max().unwrap_or_default();
        let centre = Pos {
            x: left + width / 2,
            y: top + height / 2,
        };
        let mut slots = Vec::new();
        // Leave lanes through dense ranks. Without them the outside
        // vehicles can seal an empty central slot before its owner arrives.
        let spacing = if n >= 4
            && 2 * n > usize::from(width + 1) * usize::from(height + 1)
            && centre != target
        {
            2
        } else {
            1
        };
        let (width, height) = (width * spacing, height * spacing);
        if width.max(height) <= 2 * (n as u16).isqrt()
            && width < world.land().width()
            && height < world.land().height()
        {
            let x = target
                .x
                .saturating_sub(width / 2)
                .min(world.land().width() - 1 - width);
            let y = target
                .y
                .saturating_sub(height / 2)
                .min(world.land().height() - 1 - height);
            for at in &movers {
                let to = Pos {
                    x: x + (at.x - left) * spacing,
                    y: y + (at.y - top) * spacing,
                };
                if units.contains_key(&to) && to != *at || !region.contains(&to) {
                    break;
                }
                slots.push(to);
            }
        }
        if slots.len() == n {
            orders.extend(
                movers
                    .into_iter()
                    .zip(slots)
                    .map(|(at, to)| (units[&at], to)),
            );
            continue;
        }

        // Blocked or dispersed: choose the nearest n reachable tiles. Keep
        // occupants of chosen tiles there to avoid swaps and order cycles.
        if region.len() > n {
            region.select_nth_unstable_by_key(n, |&p| {
                let off_grid = n >= 4 && ((p.x ^ target.x) | (p.y ^ target.y)) & 1 != 0;
                // Prefer one-cell lanes between ranks. Near the selection,
                // favour vacancies so the front can move out of a narrow pass.
                let penalty = 12 * u32::from(off_grid) + 4 * u32::from(units.contains_key(&p));
                (squared(p, target) + penalty * n as u32, p)
            });
            region.truncate(n);
        }
        region.retain(|p| {
            if let Some(&id) = units.get(p) {
                orders.insert(id, *p);
                false
            } else {
                true
            }
        });
        movers.retain(|at| !orders.contains_key(&units[at]));
        // Fill farthest slots first, matching the leading units to the
        // front so a column won't stop with the front blocking the rear.
        region.sort_unstable_by_key(|&p| (std::cmp::Reverse(squared(p, centre)), p));
        for to in region {
            let (i, _) = movers
                .iter()
                .enumerate()
                .min_by_key(|(_, at)| (squared(**at, to), units[*at]))
                .expect("one mover per slot");
            orders.insert(units[&movers.swap_remove(i)], to);
        }
    }
    orders
}

fn squared(a: Pos, b: Pos) -> u32 {
    u32::from(a.x.abs_diff(b.x)).pow(2) + u32::from(a.y.abs_diff(b.y)).pow(2)
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::land::Land;
    use crate::replay::{self, Recorder};
    use crate::session::Session;
    use crate::turns::{Host, MachineId, OrderNo, OrderSource};

    const OURS: Player = Player(0);
    const THEIRS: Player = Player(1);

    fn p(x: u16, y: u16) -> Pos {
        Pos { x, y }
    }

    #[test]
    fn overlapping_groups_plan_and_reserve_independent_slots_on_each_layer() {
        let land = (1..=12).fold(Land::flat(16, 16).unwrap(), |land, x| {
            land.with_tunnel(x, 4)
        });
        let mut world = World::new(land, 7);
        world.setup_tunnels(&[p(8, 4)]).unwrap();
        let a = world.spawn(OURS, p(2, 4)).unwrap();
        let b = world.spawn_tunnel(OURS, p(2, 4)).unwrap();
        let c = world.spawn_tunnel(OURS, p(3, 4)).unwrap();
        let d = world.spawn(OURS, p(3, 4)).unwrap();
        world.enable_fog().unwrap();
        let selected = [c, b, d, a, b];
        let commands = formation(&world, OURS, &selected, p(8, 4));
        let expected = [(a, 8), (b, 8), (c, 9), (d, 9)];
        assert_eq!(
            commands,
            expected.map(|(unit, x)| Command::Move { unit, to: p(x, 4) })
        );
        let split = formation(&world, OURS, &[c, a], p(8, 8));
        assert_eq!(
            split,
            [
                Command::Move {
                    unit: a,
                    to: p(8, 8)
                },
                Command::Move {
                    unit: c,
                    to: p(8, 4)
                }
            ]
        );
        for command in commands {
            world.issue(OURS, command).unwrap();
        }
        for _ in 0..14 {
            world.step().unwrap();
        }
        for (id, x) in expected {
            assert_eq!(world.unit(id).unwrap().pos(), p(x, 4));
        }
    }

    #[test]
    fn preserves_offsets_and_filters_stale_duplicate_and_foreign_ids() {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 7);
        let first = w.spawn(OURS, p(1, 2)).unwrap();
        let second = w.spawn(OURS, p(1, 4)).unwrap();
        let building = w.spawn_factory(OURS, p(2, 2)).unwrap();
        let enemy = w.spawn(THEIRS, p(14, 12)).unwrap();
        let target = p(10, 7);
        let expected = [
            Command::Move {
                unit: first,
                to: p(10, 6),
            },
            Command::Move {
                unit: second,
                to: p(10, 8),
            },
        ];
        assert_eq!(formation(&w, OURS, &[first, second], target), expected);
        assert_eq!(
            formation(
                &w,
                OURS,
                &[
                    enemy,
                    second,
                    second,
                    UnitId::new(800).unwrap(),
                    building,
                    first
                ],
                target
            ),
            expected
        );
        let stop = formation(&w, OURS, &[first, second], p(1, 3));
        assert_eq!(
            stop,
            [
                Command::Move {
                    unit: first,
                    to: p(1, 2)
                },
                Command::Move {
                    unit: second,
                    to: p(1, 4)
                }
            ]
        );
    }

    #[test]
    fn no_hidden_unit_leak_through_slot_assignment() {
        let orders = |enemy| {
            let mut w = World::new(Land::flat(32, 32).unwrap(), 7);
            let a = w.spawn(OURS, p(0, 0)).unwrap();
            let b = w.spawn(OURS, p(1, 0)).unwrap();
            w.spawn(THEIRS, enemy).unwrap();
            w.enable_fog().unwrap();
            formation(&w, OURS, &[a, b], p(26, 26))
        };
        assert_eq!(orders(p(26, 26)), orders(p(31, 31)));
    }

    #[test]
    fn one_tile_corridor_and_diagonally_isolated_shore() {
        let mut bytes = vec![0; 32 + 16 * 16 * 7 + 4];
        bytes[0] = 16;
        bytes[4] = 16;
        for y in 0..16 {
            for x in 0..16 {
                if !(y == 5 && x <= 10 || y == 6 && x >= 11) {
                    bytes[32 + 16 * 16 * 5 + 4 + 2 * (y * 16 + x)] = 1;
                }
            }
        }
        let mut w = World::new(Land::parse(&bytes, None).unwrap(), 7);
        let mut ids: Vec<_> = [0, 2, 1].map(|x| w.spawn(OURS, p(x, 5)).unwrap()).into();
        ids.push(w.spawn(OURS, p(11, 6)).unwrap());
        w.spawn_factory(THEIRS, p(15, 6)).unwrap();
        let mut shift = w.clone();
        for cmd in formation(&w, OURS, &ids[..3], p(2, 5)) {
            shift.issue(OURS, cmd).unwrap();
        }
        for _ in 0..16 {
            shift.step().unwrap();
        }
        assert!(
            ids[..3]
                .iter()
                .all(|id| shift.unit(*id).unwrap().command().is_none())
        );
        let orders = formation(&w, OURS, &ids, p(15, 6));
        let targets: BTreeSet<_> = orders
            .iter()
            .filter_map(|cmd| match cmd {
                Command::Move { to, .. } => Some(*to),
                _ => None,
            })
            .collect();
        assert_eq!(
            targets,
            BTreeSet::from([p(8, 5), p(9, 5), p(10, 5), p(14, 6)])
        );
        for &cmd in &orders {
            w.issue(OURS, cmd).unwrap();
        }
        for _ in 0..32 {
            w.step().unwrap();
        }
        for cmd in orders {
            let Command::Move { unit, to } = cmd else {
                unreachable!()
            };
            assert_eq!(w.unit(unit).unwrap().pos(), to);
        }
    }

    #[test]
    fn dense_ranks_leave_lanes_at_corner_and_replay_as_ordinary_moves() {
        let land = Land::flat(16, 16).unwrap();
        let mut w = World::new(land.clone(), 13);
        let ids: Vec<_> = (0..16)
            .map(|i| w.spawn(OURS, p(1 + i % 4, 1 + i / 4)).unwrap())
            .collect();
        w.spawn(THEIRS, p(0, 15)).unwrap();
        let orders = formation(&w, OURS, &ids, p(15, 15));
        assert_eq!(orders.len(), ids.len());
        let mut game = Session::new(w, 2).unwrap();
        let mut rec = Recorder::start(Vec::new(), &game).unwrap();
        let mut host = Host::new(2).unwrap();
        let mut commands = OrderSource::new(MachineId(0), OrderNo(0)).unwrap();
        for &cmd in &orders {
            host.submit(commands.issue(cmd).unwrap()).unwrap();
        }
        for _ in 0..8 {
            let turn = host.seal().unwrap();
            let ticks = game.advance(turn.clone()).unwrap();
            rec.record(&turn, &ticks).unwrap();
        }
        for cmd in orders {
            let Command::Move { unit, to } = cmd else {
                unreachable!()
            };
            assert_eq!(game.world().unit(unit).unwrap().pos(), to);
        }
        let tape = rec.finish().unwrap();
        let peer = replay::play(land, &tape[..], |_| {}).unwrap();
        assert_eq!(game.save(), peer.save());
    }

    #[test]
    fn turn_limit_keeps_lowest_ids_and_excludes_stationary_vehicles() {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 2);
        let ids: Vec<_> = (0..300)
            .map(|i| w.spawn(OURS, p(i % 32, i / 32)).unwrap())
            .collect();
        let mut reversed = ids.clone();
        reversed.reverse();
        let orders = formation(&w, OURS, &reversed, p(25, 17));
        let limit = ORDERS_PER_MACHINE as usize;
        assert_eq!(orders.len(), limit);
        let mut seen = BTreeSet::new();
        for (cmd, id) in orders.iter().zip(&ids) {
            let Command::Move { unit, to } = cmd else {
                unreachable!()
            };
            assert_eq!(unit, id);
            assert!(seen.insert(to));
            assert!(
                !ids[limit..]
                    .iter()
                    .any(|id| w.unit(*id).unwrap().pos() == *to)
            );
        }
    }
}
