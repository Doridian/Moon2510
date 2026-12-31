mod ridges;

use super::bot;
use crate::land::Land;
use crate::mesh::Footprint;
use crate::world::{Beam, Combat, Command, Effect, Player, Pos, Travel, UnitId, Weapon, World};

const US: Player = Player(1);
const THEM: Player = Player(0);

fn pos(x: u16, y: u16) -> Pos {
    Pos { x, y }
}

// A north-south channel with a deep crossing at the midpoint.
fn channel(east: usize) -> World {
    const AREA: usize = 32 * 32;
    let mut bytes = vec![0; 32 + 7 * AREA + 4];
    bytes[0] = 32;
    bytes[4] = 32;
    for y in 0..32 {
        for x in 10..=east {
            let i = 32 + 5 * AREA + 4 + 2 * (y * 32 + x);
            let level: u16 = if y == 8 { 500 } else { 100 };
            bytes[i..i + 2].copy_from_slice(&level.to_le_bytes());
        }
    }
    World::new(Land::parse(&bytes, None).unwrap(), 12)
}

fn spawn(w: &mut World, at: Pos, travel: Travel) -> UnitId {
    armed(w, at, travel, Weapon::test_gun())
}

fn armed(w: &mut World, at: Pos, travel: Travel, weapon: Weapon) -> UnitId {
    w.spawn_profile(
        US,
        at,
        Combat {
            max_hp: 100,
            armor: 0,
            sight: 2,
            travel,
            max_temperature: 0,
            electronics: None,
            shield: None,
            weapon: Some(weapon),
        },
        100,
    )
    .unwrap()
}

const ALLY: Player = Player(2);

fn screened_duels() -> [(World, UnitId, UnitId); 2] {
    let traced = Weapon {
        range: 7.into(),
        effect: Effect::Traced,
        burst_hold: Some(0),
        ..Weapon::test_gun()
    };
    let beam = Weapon {
        effect: Effect::Beam(Beam::Electric),
        burst_hold: Some(9),
        delay: 21,
        harm: 5,
        damage: 50,
        ..traced
    };
    [traced, beam].map(|weapon| {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        let unit = armed(&mut w, pos(2, 6), Travel::vehicle(1), weapon);
        let target = w.spawn(THEM, pos(8, 6)).unwrap();
        w.spawn(ALLY, pos(3, 6)).unwrap();
        w.set_teams(&[0, 1, 1]).unwrap();
        assert_eq!(w.friendly_cover(US, unit, target), Some(pos(3, 6)));
        (w, unit, target)
    })
}

fn bot_turn(w: &mut World, expected: Command) {
    let mut resumed = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    let batch = bot(w, US);
    assert_eq!(batch, bot(&resumed, US));
    assert!(
        batch.contains(&expected),
        "expected {expected:?} in {batch:?}"
    );
    for cmd in batch {
        w.issue(US, cmd).unwrap();
        resumed.issue(US, cmd).unwrap();
    }
    for _ in 0..crate::session::TICKS_PER_TURN {
        w.step().unwrap();
        resumed.step().unwrap();
    }
    assert_eq!(w.snapshot(), resumed.snapshot());
}

#[test]
fn bot_prefers_a_farther_clear_shot_over_a_screened_target() {
    for (mut w, unit, near) in screened_duels() {
        let target = w.spawn(THEM, pos(2, 13)).unwrap();
        bot_turn(&mut w, Command::Attack { unit, target });
        assert_eq!(w.unit(unit).unwrap().pos(), pos(2, 6));
        assert_eq!(w.unit(near).unwrap().hp(), 100);
        assert_eq!(w.unit(target).unwrap().hp(), 75);
    }
}

#[test]
fn bot_finishes_a_beam_before_switching_to_a_closer_contact() {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let weapon = Weapon {
        range: 7.into(),
        effect: Effect::Beam(Beam::Electric),
        burst_hold: Some(9),
        delay: 21,
        harm: 5,
        damage: 50,
        ..Weapon::test_gun()
    };
    let unit = armed(&mut w, pos(2, 6), Travel::vehicle(1), weapon);
    let target = w.spawn(THEM, pos(8, 6)).unwrap();
    let other = w.spawn(THEM, pos(2, 13)).unwrap();
    w.issue(
        THEM,
        Command::Move {
            unit: other,
            to: pos(2, 9),
        },
    )
    .unwrap();
    bot_turn(&mut w, Command::Attack { unit, target });
    assert_eq!(w.unit(target).unwrap().hp(), 75);
    let restored = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    assert!(bot(&restored, US).is_empty());
    assert!(bot(&w, US).is_empty());
    w.step().unwrap();
    assert_eq!(w.unit(target).unwrap().hp(), 50);
    assert_eq!(
        bot(&w, US),
        [Command::Attack {
            unit,
            target: other
        }]
    );
}

#[test]
fn bot_steps_north_before_south_then_fires_on_the_next_turn() {
    for (base, unit, target) in screened_duels() {
        for to in [pos(2, 5), pos(2, 7)] {
            let mut w = base.clone();
            if to == pos(2, 7) {
                // North is occupied and east is the original blocker.
                w.spawn(ALLY, pos(2, 5)).unwrap();
            }
            bot_turn(&mut w, Command::Move { unit, to });
            assert_eq!(w.unit(unit).unwrap().pos(), to);
            assert_eq!(w.unit(target).unwrap().hp(), 100);
            assert_eq!(w.friendly_cover(US, unit, target), None);
            bot_turn(&mut w, Command::Attack { unit, target });
            assert_eq!(w.unit(target).unwrap().hp(), 75);
        }
    }
}

#[test]
fn bot_keeps_attack_when_no_adjacent_tile_opens_a_lane() {
    for (mut w, unit, target) in screened_duels() {
        // North and south are walkable but both lines cross the allied wall.
        w.spawn(ALLY, pos(3, 5)).unwrap();
        w.spawn(ALLY, pos(3, 7)).unwrap();
        bot_turn(&mut w, Command::Attack { unit, target });
        assert_eq!(w.unit(unit).unwrap().pos(), pos(2, 6));
        assert_eq!(w.unit(target).unwrap().hp(), 100);
    }
}

const BOAT: Travel = Travel::Ship {
    shallow: 1,
    deep: 1,
};

#[test]
fn clear_map_ship_and_tank_meet_at_the_same_shore_after_restore() {
    for (tank_y, shore_y) in [(5, 5), (15, 11)] {
        let mut w = channel(18);
        let ship = spawn(&mut w, pos(10, 5), BOAT);
        let tank = w.spawn(THEM, pos(28, tank_y)).unwrap();
        // Neither side can attack the other's starting tile. Without
        // simultaneous approaches both bots stay idle in a live match.
        assert!(!w.finished());
        for (a, b) in [(ship, tank), (tank, ship)] {
            let actor = w.unit(a).unwrap();
            assert!(!w.firing_regions(actor).reaches(actor, w.unit(b).unwrap()));
        }
        let players = [US, THEM];
        let orders = players.map(|player| bot(&w, player));
        assert_eq!(
            orders[0],
            [Command::AttackMove {
                unit: ship,
                to: pos(17, shore_y)
            }]
        );
        assert_eq!(
            orders[1],
            [Command::AttackMove {
                unit: tank,
                to: pos(19, shore_y)
            }]
        );
        for (player, batch) in players.into_iter().zip(orders) {
            w.issue(player, batch[0]).unwrap();
        }
        for _ in 0..crate::session::TICKS_PER_TURN {
            w.step().unwrap();
        }
        let mut resumed = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        for _ in 0..2 {
            for player in players {
                let batch = bot(&w, player);
                assert_eq!(batch, bot(&resumed, player));
                for cmd in batch {
                    w.issue(player, cmd).unwrap();
                    resumed.issue(player, cmd).unwrap();
                }
            }
            for _ in 0..crate::session::TICKS_PER_TURN {
                w.step().unwrap();
                resumed.step().unwrap();
            }
            assert_eq!(w.snapshot(), resumed.snapshot());
        }
        assert!(w.units().any(|u| u.hp() < u.max_hp()));
    }
}

#[test]
fn fogged_ship_scouts_independently_of_hidden_tank_positions() {
    let orders = |enemy| {
        let mut w = channel(18);
        spawn(&mut w, pos(10, 5), BOAT);
        w.spawn(THEM, enemy).unwrap();
        w.enable_fog().unwrap();
        assert!(!w.visible(US, enemy));
        let commands = bot(&w, US);
        assert!(matches!(commands.as_slice(), [Command::Move { .. }]));
        commands
    };
    assert_eq!(orders(pos(28, 5)), orders(pos(3, 28)));
}

#[test]
fn clear_map_bots_meet_across_a_channel_only_within_gun_range() {
    let starts = [pos(3, 5), pos(24, 5)];
    let opening = |east| {
        super::start(channel(east).land().clone(), Some(starts), 12)
            .unwrap()
            .world()
            .clone()
    };
    let mut w = opening(10);
    let players = [THEM, US];
    for turn in 0..3 {
        let orders = players.map(|player| bot(&w, player));
        for (player, batch) in players.into_iter().zip(orders) {
            if turn == 0 {
                let bank = pos(if player == THEM { 9 } else { 11 }, 5);
                assert!(matches!(
                    batch.as_slice(),
                    [Command::Produce { .. }, Command::AttackMove { to, .. }] if *to == bank
                ));
            }
            for order in batch {
                w.issue(player, order).unwrap();
            }
        }
        for _ in 0..crate::session::TICKS_PER_TURN {
            w.step().unwrap();
        }
    }
    assert!(
        w.units()
            .any(|u| u.building().is_none() && u.hp() < u.max_hp())
    );

    let wide = opening(14);
    assert!(wide.finished());
    for player in players {
        assert!(bot(&wide, player).is_empty());
    }
}

#[test]
fn the_bank_has_distinct_posts_and_never_replaces_fog_scouting() {
    let mut w = channel(10);
    let a = w.spawn(US, pos(4, 5)).unwrap();
    let b = w.spawn(US, pos(3, 5)).unwrap();
    w.spawn(THEM, pos(23, 5)).unwrap();
    assert_eq!(
        bot(&w, US),
        [
            Command::AttackMove {
                unit: a,
                to: pos(9, 5)
            },
            Command::AttackMove {
                unit: b,
                to: pos(9, 4)
            },
        ]
    );
    w.enable_fog().unwrap();
    w.show_ed_area(pos(16, 16), 32);
    assert!(
        bot(&w, US)
            .iter()
            .all(|cmd| matches!(cmd, Command::Move { .. }))
    );
}

#[test]
fn a_distant_factory_or_an_allied_vehicle_does_not_draw_the_bot_to_the_bank() {
    let mut w = channel(10);
    w.spawn(US, pos(4, 5)).unwrap();
    w.spawn_factory(THEM, pos(24, 5)).unwrap();
    w.spawn(Player(2), pos(23, 5)).unwrap();
    w.set_teams(&[0, 1, 1]).unwrap();
    assert!(bot(&w, US).is_empty());
}

#[test]
fn allied_spotter_reveals_targets_without_becoming_one() {
    let ally = Player(2);
    let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
    let unit = w.spawn(US, pos(4, 4)).unwrap();
    let spotter = w.spawn(ally, pos(16, 4)).unwrap();
    let enemy = pos(24, 4);
    let target = w.spawn(THEM, enemy).unwrap();
    w.enable_fog().unwrap();
    assert!(!w.visible(US, enemy));
    w.set_teams(&[0, 1, 1]).unwrap();
    for (player, unit) in [(US, unit), (ally, spotter)] {
        let attack = Command::Attack { unit, target };
        assert_eq!(bot(&w, player), [attack]);
        w.issue(player, attack).unwrap();
    }
}

#[test]
fn scouts_search_beyond_allied_sight_without_tracking_hidden_enemies() {
    let orders = |enemy| {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
        let unit = w.spawn(US, pos(4, 4)).unwrap();
        w.spawn(Player(2), pos(8, 4)).unwrap();
        w.spawn(THEM, enemy).unwrap();
        w.set_teams(&[0, 1, 1]).unwrap();
        w.enable_fog().unwrap();
        let commands = bot(&w, US);
        let [Command::Move { unit: scout, to }] = commands.as_slice() else {
            panic!("expected a scouting order");
        };
        assert_eq!(*scout, unit);
        assert!(!w.explored(US, *to));
        assert!(!w.explored(Player(2), *to));
        w.issue(US, commands[0]).unwrap();
        commands
    };
    assert_eq!(orders(pos(24, 4)), orders(pos(30, 25)));
}

#[test]
fn islands_have_separate_ground_routes_but_hovercraft_cross() {
    let mut w = channel(14);
    let tank = w.spawn(US, pos(9, 5)).unwrap();
    let hover = spawn(
        &mut w,
        pos(8, 5),
        Travel::Amphibious {
            straight: 1,
            rough: 1,
            shallow: 1,
            deep: 1,
            paved: 0,
            shore: 0,
        },
    );
    let island = w.spawn(THEM, pos(15, 5)).unwrap();
    let local = w.spawn(THEM, pos(2, 14)).unwrap();
    assert_eq!(
        bot(&w, US),
        [
            Command::Attack {
                unit: tank,
                target: local
            },
            Command::Attack {
                unit: hover,
                target: island
            },
        ]
    );
}

#[test]
fn fog_does_not_create_a_crossing_to_a_closer_enemy() {
    let mut w = channel(14);
    let unit = w.spawn(US, pos(9, 5)).unwrap();
    let across = w.spawn(THEM, pos(15, 5)).unwrap();
    let target = w.spawn(THEM, pos(2, 5)).unwrap();
    w.enable_fog().unwrap();
    // Both targets are visible. Treating the unexplored end of the
    // channel as passable would strand the tank chasing the nearer one.
    assert!(w.visible(US, pos(15, 5)) && w.visible(US, pos(2, 5)));
    assert!(!w.explored(US, pos(12, 20)));
    bot_turn(&mut w, Command::Attack { unit, target });
    assert!(w.unit(target).unwrap().hp() < 100);
    assert_eq!(w.unit(across).unwrap().hp(), 100);
}

#[test]
fn mixed_fleet_bombards_the_reachable_edge_of_a_dry_target() {
    let mut w = channel(14);
    let ship = spawn(&mut w, pos(10, 2), BOAT);
    let shallow = spawn(
        &mut w,
        pos(11, 2),
        Travel::Ship {
            shallow: 1,
            deep: 0,
        },
    );
    // The nearest vehicle is inland, four tiles beyond the last wet cell.
    // The distant platform's west end at x=16 is in reach from x=13.
    let inland = w.spawn(THEM, pos(17, 2)).unwrap();
    let target = w
        .outpost(pos(19, 13), false, Footprint::decode(0xf000_000f).unwrap())
        .unwrap();
    w.issue(
        US,
        Command::Attack {
            unit: shallow,
            target: inland,
        },
    )
    .unwrap();
    let orders = bot(&w, US);
    assert_eq!(
        orders,
        [
            Command::Attack { unit: ship, target },
            Command::Stop { unit: shallow }
        ]
    );
    let hp = w.unit(target).unwrap().hp();
    for order in orders {
        w.issue(US, order).unwrap();
    }
    for _ in 0..20 {
        w.step().unwrap();
    }
    assert!(w.unit(target).is_none_or(|u| u.hp() < hp));
}

#[test]
fn hidden_platform_cannot_reveal_a_blocked_channel() {
    let orders = |block| {
        let mut w = channel(11);
        let ship = spawn(&mut w, pos(10, 2), BOAT);
        w.spawn(US, pos(8, 27)).unwrap();
        let target = w.spawn(THEM, pos(9, 27)).unwrap();
        if block {
            w.outpost(pos(9, 15), false, Footprint::decode(0xc000).unwrap())
                .unwrap();
        }
        w.enable_fog().unwrap();
        assert!(!w.visible(US, pos(9, 15)));
        let result = bot(&w, US);
        assert_eq!(
            result.first(),
            Some(&Command::Attack { unit: ship, target })
        );
        result
    };
    assert_eq!(orders(false), orders(true));
}

#[test]
fn patrol_revisits_hidden_cells_without_reading_enemy_positions() {
    fn orders(enemy: Pos) -> Vec<Command> {
        let mut w = World::new(Land::flat(64, 64).unwrap(), 5);
        w.spawn(US, pos(56, 56)).unwrap();
        w.spawn(THEM, enemy).unwrap();
        w.enable_fog().unwrap();
        w.show_ed_area(pos(32, 32), 64);
        assert!(!w.visible(US, enemy));
        let patrol = bot(&w, US);
        for &order in &patrol {
            w.issue(US, order).unwrap();
        }
        w.step().unwrap();
        assert!(bot(&w, US).is_empty());
        for _ in 1..100 {
            w.step().unwrap();
        }
        let restored = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert!(matches!(bot(&w, US).as_slice(), [Command::Attack { .. }]));
        assert_eq!(bot(&w, US), bot(&restored, US));
        patrol
    }
    let patrol = orders(pos(2, 6));
    let [Command::Move { to, .. }] = patrol.as_slice() else {
        panic!("no patrol order after exploring the whole map");
    };
    assert_eq!(patrol, orders(*to));
}

// An even number of rows once tied each row to a single edge, which left
// two corners of a square map out of every sweep.
#[test]
fn patrol_sweeps_both_ends_of_every_row() {
    let mut w = World::new(Land::flat(64, 64).unwrap(), 5);
    let scout = w.spawn(US, pos(32, 32)).unwrap();
    w.spawn(THEM, pos(2, 6)).unwrap();
    let mut ends = std::collections::BTreeSet::new();
    for _ in 0..=64 * 12 * 8 / 100 {
        for order in super::patrol::orders(&w, US, &[scout]) {
            let Command::Move { to, .. } = order else {
                panic!("a patrol only moves")
            };
            ends.insert((to.x, to.y));
        }
        for _ in 0..100 {
            w.step().unwrap();
        }
    }
    let rows = [8, 24, 40, 56];
    assert!(
        ends.into_iter()
            .eq([0, 63].into_iter().flat_map(|x| rows.map(|y| (x, y))))
    );
}

// The far bank can't be reached or seen, so the map never counts as
// explored. The tank still has to go on looking on its own side.
#[test]
fn unreachable_ground_does_not_end_the_search() {
    let mut w = channel(20);
    let tank = w.spawn(US, pos(29, 26)).unwrap();
    // An aircraft can still cross, so this isn't a draw.
    let pilot = spawn(&mut w, pos(27, 28), Travel::vehicle(1));
    w.configure_aviation(pilot, Some(false), crate::world::AirWeapon::None)
        .unwrap();
    w.spawn(THEM, pos(4, 3)).unwrap();
    w.enable_fog().unwrap();
    w.show_ed_area(pos(28, 8), 14);
    w.show_ed_area(pos(28, 22), 14);
    assert!(!w.explored(US, pos(2, 16)));
    assert!(w.scout(w.unit(tank).unwrap(), None, &[]).is_none());
    assert!(!w.finished());
    assert!(
        bot(&w, US)
            .iter()
            .any(|c| matches!(c, Command::Move { unit, .. } if *unit == tank))
    );
}

#[test]
fn patrol_respects_islands_and_dry_aircraft_destinations() {
    use crate::world::AirWeapon;
    let mut w = channel(20);
    let tank = w.spawn(US, pos(29, 26)).unwrap();
    let pilot = spawn(&mut w, pos(27, 28), Travel::vehicle(1));
    w.configure_aviation(pilot, Some(false), AirWeapon::None)
        .unwrap();
    w.spawn(THEM, pos(4, 3)).unwrap();
    w.enable_fog().unwrap();
    w.show_ed_area(pos(16, 16), 32);
    let commands = bot(&w, US);
    let target = |id| {
        commands
            .iter()
            .find_map(|&cmd| match cmd {
                Command::Move { unit, to } if unit == id => Some(to),
                _ => None,
            })
            .unwrap()
    };
    assert!(target(tank).x > 20);
    assert!(w.standable(target(pilot)));
    assert_ne!(target(tank), target(pilot));
}
