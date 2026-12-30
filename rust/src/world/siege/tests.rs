use super::*;
use crate::interchange::convoy_land;
use crate::objective::{Objective, Siege};
use crate::replay::{self, Recorder};
use crate::session::Session;
use crate::turns::{MachineId, OrderSource, Turn};
use std::io::Write;

const ED: Player = Player(0);
const UCS: Player = Player(1);
const ENTRY: Pos = Pos { x: 31, y: 31 };
const GATE: Pos = Pos { x: 5, y: 18 };
const BASE: Pos = Pos { x: 10, y: 7 };

fn opening(crowded: bool) -> Session {
    let mut w = World::new(convoy_land(), 12);
    let structure = Combat {
        max_hp: 100,
        sight: 8,
        armor: 0,
        max_temperature: 0,
        electronics: None,
        shield: None,
        travel: Travel::Instant,
        weapon: None,
    };
    let soldier = Combat {
        weapon: Some(Weapon {
            rounds: 1,
            damage: 250,
            range: 10.into(),
            delay: 2,
            harm: 2,
            effect: crate::world::Effect::Direct,
            burst_hold: None,
            magazine: None,
        }),
        ..structure
    };
    let plan = |demand| Plan {
        footprint: Footprint::SINGLE,
        combat: structure,
        price: 250,
        ticks: 10,
        demand,
    };
    let kit = ConquestKit {
        plant: plan(0),
        factory: plan(1),
        capacity: 4,
        reach: 6,
        builder: structure,
        vehicle: Product {
            combat: soldier,
            price: 500,
            ticks: 10,
        },
    };
    let guard = w.spawn(ED, Pos { x: 11, y: 9 }).unwrap();
    w.set_initial_profile(guard, soldier, 100).unwrap();
    w.outpost(BASE, false, Footprint::SINGLE).unwrap();
    w.outpost(Pos { x: 6, y: 19 }, true, Footprint::SINGLE)
        .unwrap();
    if crowded {
        // Only fifteen free cells in the entry's 9x9 corner. Destroying
        // one more building lets the whole convoy arrive on the next tick.
        for x in [23, 27] {
            for y in [23, 27] {
                w.outpost(Pos { x, y }, true, Footprint::decode(0xffff).unwrap())
                    .unwrap();
            }
        }
        for y in [23, 24] {
            w.outpost(Pos { x: 31, y }, true, Footprint::SINGLE)
                .unwrap();
        }
    }
    w.setup_tunnels(&[GATE]).unwrap();
    Session::start_siege(
        w,
        kit,
        [
            soldier,
            Combat {
                armor: 10,
                ..soldier
            },
        ],
        Weapon::test_gun(),
        Pos { x: 6, y: 8 },
        [
            ENTRY,
            GATE,
            Pos { x: 10, y: 8 },
            Pos { x: 11, y: 8 },
            Pos { x: 12, y: 8 },
            Pos { x: 13, y: 8 },
        ],
    )
    .unwrap()
    .with_fog()
    .unwrap()
}

fn siege(game: &Session) -> Siege {
    let Objective::Siege(s) = game.objective() else {
        panic!("expected UCS4")
    };
    s
}

fn turn(
    game: &Session,
    player: Player,
    commands: impl IntoIterator<Item = Command>,
) -> Turn<Command> {
    let mut src = OrderSource::new(
        MachineId(player.0),
        game.next_sequences()[usize::from(player.0)],
    )
    .unwrap();
    Turn {
        number: game.next_turn(),
        orders: commands
            .into_iter()
            .map(|c| src.issue(c).unwrap())
            .collect(),
    }
}

fn opening_orders(w: &World) -> Option<Command> {
    let t = w.tick();
    match t {
        0 | 10 | 20 | 30 | 40 => {
            let (x, y) = [(5, 7), (6, 7), (7, 7), (7, 8), (7, 9)][(t / 10) as usize];
            Some(Command::Construct {
                unit: w.units().find(|u| u.is_builder()).unwrap().id(),
                at: Pos { x, y },
                building: if t == 0 {
                    Building::PowerPlant
                } else {
                    Building::Factory
                },
            })
        }
        50 => Some(Command::Produce {
            unit: w.unit_at(Pos { x: 6, y: 7 }).unwrap().id(),
        }),
        70 => Some(Command::Attack {
            unit: tank(w),
            target: w.unit_at(BASE).unwrap().id(),
        }),
        _ => None,
    }
}

fn tank(w: &World) -> UnitId {
    w.units()
        .find(|u| u.player() == UCS && u.weapon_damage().is_some())
        .unwrap()
        .id()
}

fn reload(game: &Session) -> Session {
    let saved = game.save();
    let restored = Session::restore(game.world().land().clone(), &saved).unwrap();
    assert_eq!(restored.save(), saved);
    restored
}

// The objective stores flags, attack index, six positions, convoy ID and
// six transition dates. Exercise semantic checks independently of framing.
fn corrupt(game: &Session, offset: usize) {
    let mut state = game.objective().encode();
    assert_eq!(state[0], 13);
    state[offset] ^= 1;
    assert!(
        Objective::decode(&state, game.world()).is_err(),
        "field {offset} at {}",
        game.world().tick()
    );
}

#[test]
fn crowded_entry_delays_all_sixteen_without_reserving_ids() {
    let mut game = opening(true);
    while game.world().tick() < 185 {
        game.advance(turn(&game, UCS, opening_orders(game.world())))
            .unwrap();
    }
    assert_eq!(siege(&game).goals(), [1, 1]);
    assert_eq!(game.world().arrival_tiles(ENTRY).len(), 15);
    let last = game.world().last_id;
    game.advance(turn(&game, UCS, None)).unwrap();
    game = reload(&game);
    assert_eq!(game.world().last_id, last);
    assert_eq!(siege(&game).escorts(), [None; 16]);
    corrupt(&game, 27);
    corrupt(&game, 39);
    let at = Pos { x: 31, y: 23 };
    let attack = Command::Attack {
        unit: tank(game.world()),
        target: game.world().unit_at(at).unwrap().id(),
    };
    game.advance(turn(&game, UCS, [attack])).unwrap();
    for _ in 0..12 {
        if game.world().convoy_first().is_some() {
            break;
        }
        game.advance(turn(&game, UCS, None)).unwrap();
    }
    let w = game.world();
    assert!(w.unit_at(at).is_none_or(|u| u.player() == UCS));
    assert_eq!(w.last_id, last + 16);
    assert_eq!(
        siege(&reload(&game)).escorts(),
        std::array::from_fn(|i| UnitId::new(last + 1 + i as u32))
    );
    let mut bad = w.clone();
    let launcher = UnitId::new(last + 3).unwrap();
    assert_eq!(
        w.units().filter(|u| u.anti_air_damage().is_some()).count(),
        8
    );
    bad.units.get_mut(&launcher).unwrap().air = AirDefense::default();
    assert!(World::restore(w.land().clone(), &bad.snapshot()).is_err());
    let mut bad = w.clone();
    bad.convoy.as_mut().unwrap().first = UnitId::new(last + 2);
    assert!(World::restore(w.land().clone(), &bad.snapshot()).is_err());
    let mut bad = w.clone();
    bad.units.remove(&UnitId::new(last + 8).unwrap());
    assert!(World::restore(w.land().clone(), &bad.snapshot()).is_err());
}

#[test]
fn timer_attack_then_defeat_waits_for_next_poll() {
    let mut game = opening(false);
    while game.world().tick() < 4070 {
        let input = if game.world().tick() < 70 {
            opening_orders(game.world())
        } else {
            None
        };
        game.advance(turn(&game, UCS, input)).unwrap();
        if game.world().tick() == 4065 {
            assert_eq!(siege(&game).timer(), 4066);
            assert_eq!(siege(&game).target(), None);
            assert_eq!(game.world().random_state(), 12);
            game = reload(&game);
        }
    }
    let s = siege(&game);
    assert_eq!(s.timer(), 8066);
    assert_eq!(game.world().random_state(), 12 * 214_013 + 2_531_011);
    assert_eq!(s.target(), Some(Pos { x: 11, y: 8 }));
    assert!(s.enemy_ai());
    corrupt(&game, 71);
    let guard = game
        .world()
        .units()
        .find(|u| u.player() == ED && u.building().is_none())
        .unwrap()
        .id();
    let targets: Vec<_> = game
        .world()
        .units()
        .filter(|u| u.player() == UCS)
        .map(Unit::id)
        .collect();
    assert_eq!(targets.len(), 7);
    for target in targets {
        let attack = Command::Attack {
            unit: guard,
            target,
        };
        game.advance(turn(&game, ED, [attack])).unwrap();
    }
    game = reload(&game);
    assert_eq!(game.world().tick(), 4105);
    assert_eq!(game.world().conquest_counts(UCS), (0, 0));
    assert!(!game.finished());
    game.advance(turn(&game, ED, None)).unwrap();
    assert_eq!(siege(&game).outcome(), Some(false));
    assert_eq!(siege(&reload(&game)).result_tick(), Some(4106));
    assert_eq!(game.world().tick(), 4110);
    corrupt(&game, 63);
}

#[test]
fn convoy_interchange() {
    let mut game = opening(false);
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let mut trace = Vec::new();
    let mut mid = None;
    while !game.finished() && game.world().tick() < 1000 {
        let t = game.world().tick();
        let s = siege(&game);
        let mut orders: Vec<_> = opening_orders(game.world()).into_iter().collect();
        match t {
            65 => assert_eq!(s.enabled(), [true, false]),
            70 => assert_eq!(s.goals(), [1, 0]),
            185 => {
                assert_eq!(s.goals(), [1, 1]);
                assert_eq!(s.escorts(), [None; 16]);
                assert_eq!(game.world().conquest_counts(ED), (0, 0));
                game = reload(&game);
            }
            190 => {
                assert!(s.escorts().iter().all(Option::is_some));
                orders.extend(
                    s.escorts()
                        .into_iter()
                        .flatten()
                        .map(|unit| Command::Stop { unit }),
                );
            }
            495 => {
                // The first proximity poll at tick 489 has failed.
                assert!(!s.cleared());
                assert!(game.world().units().any(Unit::is_dormant));
                orders.extend(
                    s.escorts()
                        .into_iter()
                        .flatten()
                        .map(|unit| Command::Enter { unit, to: GATE }),
                );
            }
            500 => {
                mid = Some(game.save());
                game = reload(&game);
                for field in [7, 27, 31, 39, 47, 55, 63, 71] {
                    corrupt(&game, field);
                }
            }
            520 => {
                // The next 31-tick poll clears the dormant base.
                assert!(s.cleared());
                assert!(!game.world().units().any(Unit::is_dormant));
            }
            _ => (),
        }
        let frame = turn(&game, UCS, orders);
        let ticks = game.advance(frame.clone()).unwrap();
        tape.record(&frame, &ticks).unwrap();
        trace.extend(ticks);
    }
    let s = siege(&game);
    assert_eq!(s.outcome(), Some(true));
    assert_eq!(s.result_tick(), Some(742));
    assert!(s.cleared());
    assert!(!game.world().units().any(Unit::is_dormant));
    assert!(game.world().explored_on(UCS, Layer::Tunnel, GATE));
    assert_eq!(game.world().tick(), 745);
    assert!(game.advance(turn(&game, UCS, None)).is_err());
    let saved = reload(&game).save();
    let recording = tape.finish().unwrap();
    let mut played = Vec::new();
    let replayed = replay::play(convoy_land(), &recording[..], |tick| played.push(tick)).unwrap();
    assert_eq!(played, trace);
    assert_eq!(replayed.save(), saved);
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let mut log = Vec::new();
        for tick in trace {
            writeln!(log, "{tick}").unwrap();
        }
        for (name, bytes) in [
            ("convoy.rec", recording),
            ("convoy.txt", log),
            ("convoy-mid.save", mid.unwrap()),
            ("convoy.save", saved),
        ] {
            std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                .unwrap()
                .write_all(&bytes)
                .unwrap();
        }
    }
}
