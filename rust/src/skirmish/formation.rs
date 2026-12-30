//! Group moves compile into independent orders. Nothing about the selection
//! or its layout needs to be trusted, sent over the wire, or saved.
use crate::mission::Layer;
use crate::turns::ORDERS_PER_MACHINE;
use crate::world::{Command, Domain, Player, Pos, UnitId, World};
use std::collections::{BTreeMap, BTreeSet};

/// Use the lowest eligible IDs if the selection exceeds the turn budget.
/// A move to a unit's own tile replaces any previous order too.
pub fn formation(world: &World, player: Player, selected: &[UnitId], target: Pos) -> Vec<Command> {
    arrange(world, player, selected, target, None)
}

/// Local formations can aim into unexplored terrain. The simulation
/// checks each destination against the real terrain at the turn boundary.
pub fn planned_formation(
    world: &World,
    player: Player,
    selected: &[UnitId],
    target: Pos,
) -> Vec<Command> {
    arrange(world, player, selected, target, world.planning_sight())
}

fn arrange(
    world: &World,
    player: Player,
    selected: &[UnitId],
    target: Pos,
    sight: Option<&World>,
) -> Vec<Command> {
    if world.finished() || target.x >= world.land().width() || target.y >= world.land().height() {
        return Vec::new();
    }
    let selection: BTreeSet<_> = selected.iter().copied().collect();
    // Apply the budget globally by ID. A shared domain means that the
    // same connected tiles are reachable, even at different step speeds.
    let mut groups = BTreeMap::<(Domain, bool), BTreeMap<Pos, UnitId>>::new();
    for unit in selection
        .into_iter()
        .filter_map(|id| world.unit(id))
        .filter(|u| u.player() == player && u.building().is_none() && u.construction().is_none())
        .take(ORDERS_PER_MACHINE as usize)
    {
        groups
            .entry((unit.domain(), unit.airborne()))
            .or_default()
            .insert(unit.pos(), unit.id());
    }
    let mut orders = BTreeMap::new();
    let mut claimed = BTreeMap::<(Layer, bool), BTreeSet<Pos>>::new();
    for ((domain, _), units) in groups {
        let taken = claimed
            .entry((domain.layer(), domain == Domain::Air))
            .or_default();
        let planned = formation_on(world, player, domain, &units, target, taken, sight);
        taken.extend(planned.values().copied());
        orders.extend(planned);
    }
    orders
        .into_iter()
        .map(|(unit, to)| Command::Move { unit, to })
        .collect()
}

fn formation_on(
    world: &World,
    player: Player,
    domain: Domain,
    units: &BTreeMap<Pos, UnitId>,
    target: Pos,
    claimed: &BTreeSet<Pos>,
    sight: Option<&World>,
) -> BTreeMap<UnitId, Pos> {
    let mut orders = BTreeMap::new();
    for mut region in world.formation_regions(domain, player, units, sight) {
        let mut movers: Vec<_> = region
            .iter()
            .copied()
            .filter(|at| units.contains_key(at))
            .collect();
        // A grounded aircraft can start directly beneath a selected
        // aircraft in flight. Reservations remove destinations only.
        // Keep both movers even when the first group claims their tile.
        if !claimed.is_empty() {
            region.retain(|p| !claimed.contains(p));
        }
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
    fn two_selected_aircraft_at_one_tile_get_distinct_orders() {
        use crate::world::{AirWeapon, Combat, Travel};
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        let combat = Combat {
            max_hp: 100,
            armor: 0,
            sight: 5,
            max_temperature: 0,
            electronics: None,
            shield: None,
            travel: Travel::vehicle(2),
            weapon: None,
        };
        let at = p(5, 4);
        let lower = w.spawn_profile(OURS, at, combat, 100).unwrap();
        let upper = w.spawn_profile(OURS, p(4, 4), combat, 100).unwrap();
        for id in [lower, upper] {
            w.configure_aviation(id, Some(false), AirWeapon::None)
                .unwrap();
        }
        w.enable_fog().unwrap();
        w.issue(
            OURS,
            Command::Move {
                unit: upper,
                to: at,
            },
        )
        .unwrap();
        for _ in 0..14 {
            w.step().unwrap();
        }
        assert_eq!(w.unit_at(at).unwrap().id(), lower);
        assert_eq!(w.visible_aircraft_at(OURS, at).unwrap().id(), upper);
        for target in [at, p(8, 4)] {
            let commands = formation(&w, OURS, &[lower, upper], target);
            assert_eq!(commands, formation(&w, OURS, &[upper, lower], target));
            let [
                Command::Move { unit: a, to: x },
                Command::Move { unit: b, to: y },
            ] = commands[..]
            else {
                panic!("missing formation commands")
            };
            assert_eq!([a, b], [lower, upper]);
            assert_ne!(x, y);
            let mut moved = w.clone();
            for command in commands {
                moved.issue(OURS, command).unwrap();
            }
            let mut restored = World::restore(w.land().clone(), &moved.snapshot()).unwrap();
            for _ in 0..50 {
                moved.step().unwrap();
                restored.step().unwrap();
            }
            assert_eq!(moved.snapshot(), restored.snapshot());
            assert_eq!(moved.unit(lower).unwrap().pos(), x);
            assert_eq!(moved.unit(upper).unwrap().pos(), y);
        }
    }

    #[test]
    fn mixed_shore_groups_share_vacancies_and_keep_compatible_ranks() {
        use crate::world::{Combat, Travel};
        let mut w = World::new(Land::arena(), 7);
        let a = w.spawn(OURS, p(1, 2)).unwrap();
        let dry = w.spawn(OURS, p(3, 3)).unwrap();
        let shallow = w.spawn(OURS, p(3, 4)).unwrap();
        let b = w.spawn(OURS, p(1, 3)).unwrap();
        for (unit, speed, deep) in [(a, 2, 4), (shallow, 2, 0), (b, 3, 5)] {
            let profile = Combat {
                max_hp: 100,
                armor: 0,
                sight: 2,
                travel: Travel::Amphibious {
                    straight: speed,
                    rough: speed,
                    shallow: speed + 1,
                    deep,
                    paved: 0,
                    shore: 0,
                },
                max_temperature: 0,
                electronics: None,
                shield: None,
                weapon: None,
            };
            w.set_initial_profile(unit, profile, 100).unwrap();
        }
        let inland = p(25, 3);
        w.spawn(THEIRS, inland).unwrap();
        w.enable_fog().unwrap();
        let lake = p(11, 4);
        let ids = [a, dry, shallow, b];
        let plan = |target| {
            let orders = formation(&w, OURS, &ids, target);
            assert_eq!(
                orders,
                formation(&w, OURS, &[b, shallow, dry, a, b], target)
            );
            let mut slots = BTreeSet::new();
            let mut destinations = BTreeMap::new();
            for &cmd in &orders {
                let Command::Move { unit, to } = cmd else {
                    panic!()
                };
                assert!(slots.insert(to));
                assert!(w.can_stand(w.unit(unit).unwrap(), to));
                destinations.insert(unit, to);
            }
            assert_eq!(destinations.len(), ids.len());
            destinations
        };
        // Ground gets first choice regardless of unit ID. The distant
        // enemy occupying that tile has not been spotted.
        assert!(!w.visible(OURS, inland));
        assert_eq!(plan(inland)[&dry], inland);
        let bank = p(9, 4);
        assert_eq!(plan(bank)[&shallow], bank);

        // Same reach, different speeds. The pair retains its shape.
        let destinations = plan(lake);
        assert_eq!(destinations[&a], lake);
        assert_eq!(destinations[&b], p(11, 5));
        assert!(!w.can_stand(w.unit(shallow).unwrap(), lake));
        assert!(!w.standable(destinations[&shallow]));
        assert!(w.standable(destinations[&dry]));
        for (&unit, &to) in &destinations {
            w.issue(OURS, Command::Move { unit, to }).unwrap();
        }
        for _ in 0..96 {
            w.step().unwrap();
        }
        for (id, ticks) in [(a, 4), (b, 5), (dry, 1), (shallow, 3)] {
            let u = w.unit(id).unwrap();
            assert_eq!(u.pos(), destinations[&id]);
            assert_eq!(w.step_ticks(u), ticks);
        }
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
