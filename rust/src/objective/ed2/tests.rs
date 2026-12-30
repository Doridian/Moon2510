use super::*;
use crate::land::Land;
use crate::objective::Objective;
use crate::parameters::{Parameters, tests::ed_fixture};
use crate::replay::{self, Recorder};
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource};
use crate::world::{Building, Combat, Command, Weapon};
use std::io::Write;

const ENTRY: Pos = Pos { x: 27, y: 27 };

fn opening() -> Session {
    opening_on(Land::flat(32, 32).unwrap(), false)
}

fn opening_on(land: Land, pad: bool) -> Session {
    let mut w = World::new(land, 12);
    for x in 1..=9 {
        w.outpost(Pos { x, y: 2 }, false, crate::mesh::Footprint::SINGLE)
            .unwrap();
    }
    // An unarmed UCS transport at the landing marker counts toward
    // victory thresholds but can neither fire nor block the entire wave.
    let supply = w.spawn(ENEMY, ENTRY).unwrap();
    let soldier = |damage| Combat {
        travel: crate::world::Travel::Instant,
        max_hp: 150,
        armor: 0,
        sight: 4,
        max_temperature: 0,
        electronics: None,
        shield: None,
        weapon: Some(Weapon {
            rounds: 1,
            effect: crate::world::Effect::Direct,
            burst_hold: None,
            damage,
            range: 10.into(),
            delay: 2,
            harm: 2,
            magazine: None,
        }),
    };
    let plane = Combat {
        travel: crate::world::Travel::Vehicle { straight: 7 },
        ..soldier(30)
    };
    w.set_initial_profile(
        supply,
        Combat {
            weapon: None,
            ..plane
        },
        100,
    )
    .unwrap();
    w.configure_aviation(supply, Some(false), crate::world::AirWeapon::None)
        .unwrap();
    let gun = w.spawn(HUMAN, Pos { x: 1, y: 1 }).unwrap();
    w.set_initial_profile(gun, soldier(2000), 100).unwrap();
    let builder = w.spawn(HUMAN, Pos { x: 16, y: 16 }).unwrap();
    let r = Parameters::parse(&ed_fixture())
        .unwrap()
        .timed_ed_recipe()
        .unwrap();
    if pad {
        w.allow_ed_pad(crate::world::Plan {
            ticks: 500,
            price: 500,
            demand: 0,
            footprint: crate::mesh::Footprint::SINGLE,
            combat: Combat {
                max_hp: 300,
                sight: 2,
                armor: 0,
                weapon: None,
                max_temperature: 10_000,
                electronics: None,
                shield: None,
                travel: crate::world::Travel::Instant,
            },
        })
        .unwrap();
    }
    let mut points = [Pos { x: 28, y: 3 }; 9];
    points[5] = ENTRY;
    points[7] = Pos { x: 3, y: 23 };
    points[8] = Pos { x: 21, y: 4 };
    Session::start_ed2(w, r, [soldier(10), soldier(20), plane], points, builder)
        .unwrap()
        .with_fog()
        .unwrap()
}

#[test]
fn landing_interchange() {
    // Exercise the combination of a non-default tank and an unfinished
    // landing zone. Neither choice may overwrite the other on load.
    let ids = [5 << 16, 8 << 16];
    let mut tank = Parameters::parse(&ed_fixture())
        .unwrap()
        .ed_recipe()
        .unwrap()
        .vehicle;
    tank.price = 721;
    tank.combat.travel = crate::world::Travel::Vehicle { straight: 7 };
    let game = opening_on(Land::flat(32, 32).unwrap(), true).with_test_factory(ids, tank, false);
    let end = crate::interchange::mission_with_orders(game, "landing", 495, |g| {
        let w = g.world();
        let mut host = Host::resume(g.next_turn(), g.next_sequences()).unwrap();
        if w.tick() == 5 {
            let mut src = OrderSource::new(MachineId(1), g.next_sequences()[1]).unwrap();
            let unit = w.units().find(|u| u.is_builder()).unwrap().id();
            host.submit(
                src.issue(Command::Construct {
                    unit,
                    building: Building::LandingZone,
                    at: Pos { x: 16, y: 15 },
                })
                .unwrap(),
            )
            .unwrap();
        }
        host.seal().unwrap()
    });
    let w = end.world();
    assert_eq!(w.factory_design(), Some(ids));
    assert_eq!(w.credits(HUMAN), 15_500);
    assert_eq!(
        w.unit(w.ed_pad().unwrap()).unwrap().pos(),
        Pos { x: 16, y: 15 }
    );
}

fn mission(game: &Session) -> Ed2 {
    let Objective::Ed2(e) = game.objective() else {
        panic!()
    };
    e
}

#[test]
fn siege_replays_wave_and_base_defeat() {
    let mine = Pos { x: 17, y: 15 };
    let vein = Pos { x: 17, y: 13 };
    let land = Land::flat(32, 32).unwrap().with_deposit(vein.x, vein.y, 11);
    let mut game = opening_on(land.clone(), false);
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let mut ticks = Vec::new();
    let mut checkpoint = None;
    let mut delivery = None;
    while !game.finished() && game.world().tick() < 7000 {
        let w = game.world();
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        let build = |building, at| {
            Some(Command::Construct {
                unit: w.units().find(|u| u.is_builder()).unwrap().id(),
                building,
                at,
            })
        };
        let cmd = match w.tick() {
            // Hold at eight buildings until the wave, then drop below
            // the two distinct count thresholds on consecutive polls.
            0 | 6690 | 6750 | 6755 | 6760 => Some(Command::Attack {
                unit: w
                    .units()
                    .find(|u| u.player() == HUMAN && u.weapon_damage().is_some())
                    .unwrap()
                    .id(),
                target: w.units().find(|u| u.is_outpost()).unwrap().id(),
            }),
            5 => build(Building::PowerPlant, Pos { x: 15, y: 16 }),
            405 => build(Building::Base, Pos { x: 16, y: 15 }),
            505 => build(Building::Mine, mine),
            605 => build(Building::Refinery, Pos { x: 17, y: 16 }),
            705 => Some(Command::Produce {
                unit: w
                    .units()
                    .find(|u| u.player() == HUMAN && u.building() == Some(Building::Base))
                    .unwrap()
                    .id(),
            }),
            // Reserve the mine just before the wave and the native checkpoint.
            6660 => {
                assert_eq!(w.ed_mining(), Some((World::ED_MINE_TICKS, 8)));
                assert_eq!(w.resources(vein), 3);
                Some(Command::Harvest {
                    unit: w.units().find(|u| u.is_carrier()).unwrap().id(),
                    at: mine,
                })
            }
            _ => None,
        };
        if let Some(cmd) = cmd {
            let mut src = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
            host.submit(src.issue(cmd).unwrap()).unwrap();
        }
        let turn = host.seal().unwrap();
        let report = game.advance(turn.clone()).unwrap();
        tape.record(&turn, &report).unwrap();
        ticks.extend(report);
        let w = game.world();
        let e = mission(&game);
        match w.tick() {
            100 => assert!(w.explored(HUMAN, e.point(1).unwrap())),
            690 => {
                assert_eq!(e.enabled(), [true]);
                assert_eq!(e.wave_period(), WAVE);
                assert_eq!(w.conquest_counts(ENEMY), (1, 8));
                assert!(w.units().any(|u| u.is_power_plant()));
            }
            6685 => {
                assert_eq!(w.random_state(), 12);
                let carrier = w.units().find(|u| u.is_carrier()).unwrap();
                let (site, elapsed) = w.ed_transfer_at(carrier.id()).unwrap();
                assert_eq!(w.unit(site).unwrap().pos(), mine);
                assert!(elapsed < World::ED_PICKUP_TICK);
                assert_eq!(carrier.cargo(), 0);
                assert_eq!(w.ed_refining(), None);
                assert_eq!(w.income(HUMAN), 0);
                assert_eq!(w.ed_mining(), Some((World::ED_MINE_TICKS, 8)));
                let bytes = game.save();
                game = Session::restore(land.clone(), &bytes).unwrap();
                assert_eq!(game.save(), bytes);
                checkpoint = Some((bytes, elapsed));
            }
            6690 => {
                assert_eq!(w.conquest_counts(ENEMY), (7, 8));
                let state = 12 * 214013 + 2531011;
                assert_eq!(w.random_state(), state);
                let target = e.point(7 + ((state >> 16) % 2) as usize).unwrap();
                let wave = w
                    .units()
                    .filter(|u| u.player() == ENEMY && u.weapon_damage().is_some());
                for (u, damage) in wave.zip([10, 20, 10, 20, 30, 30]) {
                    assert_eq!(u.weapon_damage(), Some(damage));
                    assert_eq!(u.airborne(), damage == 30);
                    assert_eq!(
                        u.command(),
                        Some(Command::Move {
                            unit: u.id(),
                            to: target
                        })
                    );
                }
                let bytes = game.save();
                game = Session::restore(land.clone(), &bytes).unwrap();
                assert_eq!(game.save(), bytes);
            }
            6700 => {
                // The wave and both restores preserve the pickup clock.
                let elapsed = checkpoint.as_ref().unwrap().1;
                let carrier = w.units().find(|u| u.is_carrier()).unwrap();
                let (site, progress) = w.ed_transfer_at(carrier.id()).unwrap();
                assert_eq!(w.unit(site).unwrap().pos(), mine);
                assert_eq!(progress, elapsed + 15);
                assert_eq!(carrier.cargo(), 8);
                assert_eq!(
                    w.ed_mining(),
                    Some((u16::from(progress - World::ED_PICKUP_TICK), 0))
                );
            }
            6725 => {
                let carrier = w.units().find(|u| u.is_carrier()).unwrap();
                let (site, elapsed) = w.ed_transfer_at(carrier.id()).unwrap();
                assert_eq!(w.unit(site).unwrap().building(), Some(Building::Refinery));
                assert!(elapsed < World::ED_DELIVERY_TICK);
                assert_eq!(carrier.cargo(), 8);
                assert_eq!(w.ed_unloading_at(site), None);
                delivery = Some((site, elapsed));
            }
            6750 => {
                assert_eq!(e.wave_period(), 0);
                assert_eq!(e.goals(), [0]);
                let (site, elapsed) = delivery.unwrap();
                let carrier = w.units().find(|u| u.is_carrier()).unwrap();
                assert_eq!(carrier.cargo(), 0);
                assert_eq!(w.ed_transfer_at(carrier.id()), Some((site, elapsed + 25)));
                assert_eq!(
                    w.ed_unloading_at(site),
                    Some(elapsed + 25 - World::ED_DELIVERY_TICK)
                );
                assert_eq!(w.income(HUMAN), 0);
            }
            6785 => {
                let (site, elapsed) = delivery.unwrap();
                let paid = elapsed + 60 - World::ED_DELIVERY_TICK - World::ED_UNLOAD_TICKS;
                let carrier = w.units().find(|u| u.is_carrier()).unwrap();
                assert_eq!(w.ed_transfer_at(carrier.id()), None);
                assert_eq!(w.ed_unloading_at(site), None);
                assert_eq!(w.ed_refining_at(site), Some((1, paid)));
                assert_eq!(w.income(HUMAN), u32::from(paid) * 5);
            }
            _ => (),
        }
    }
    assert_eq!(mission(&game).outcome(), Some(true));
    assert_eq!(mission(&game).result_tick(), Some(6851));
    // The first sale closed. The final three ore are still in the mine.
    let w = game.world();
    assert_eq!(w.income(HUMAN), 250);
    assert_eq!(w.ed_refining(), None);
    assert_eq!(w.resources(vein), 0);
    assert!(matches!(w.ed_mining(), Some((160..=191, 3))));
    assert_eq!(
        Session::restore(land.clone(), &game.save()).unwrap().save(),
        game.save()
    );
    let (checkpoint, _) = checkpoint.unwrap();
    let recording = tape.finish().unwrap();
    let mut trace = Vec::new();
    let end = replay::play(land, &recording[..], |tick| trace.push(tick)).unwrap();
    assert_eq!(ticks, trace);
    assert_eq!(end.save(), game.save());
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let write = |name: &str, bytes: &[u8]| {
            std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                .unwrap()
                .write_all(bytes)
                .unwrap();
        };
        let mut log = Vec::new();
        for tick in ticks {
            writeln!(log, "{tick}").unwrap();
        }
        write("siege.txt", &log);
        write("siege.rec", &recording);
        write("siege-mid.save", &checkpoint);
        write("siege.save", &game.save());
    }
}

#[test]
fn offshore_search_skips_occupied_marker_and_loss_is_delayed() {
    let game = opening();
    let mut w = game.world().clone();
    let mut e = mission(&game);
    assert_eq!(
        w.shore_tiles(ENTRY, 4),
        [
            Pos { x: 28, y: 27 },
            Pos { x: 26, y: 27 },
            Pos { x: 27, y: 28 },
            Pos { x: 27, y: 26 }
        ]
    );
    w.evacuate_ed();
    while w.tick() < 711 {
        e.step(&mut w);
        w.step().unwrap();
        assert_eq!(e.outcome(), (w.tick() == 711).then_some(false));
    }
    let bytes = e.encode();
    assert_eq!(Objective::decode(&bytes, &w).unwrap(), Objective::Ed2(e));
    for offset in [1, 2, 3, 11] {
        let mut bad = bytes.clone();
        bad[offset] = 255;
        assert!(Objective::decode(&bad, &w).is_err());
    }
}

#[test]
fn victory_poll_can_share_its_tick_with_a_final_wave() {
    let game = opening();
    let mut w = game.world().clone();
    let mut e = mission(&game);
    let unit = w
        .units()
        .find(|u| u.player() == HUMAN && u.weapon_damage().is_some())
        .unwrap()
        .id();
    let targets = w
        .units()
        .filter(|u| u.is_outpost())
        .take(5)
        .map(|u| u.id())
        .collect::<Vec<_>>();
    for target in targets {
        w.issue(HUMAN, Command::Attack { unit, target }).unwrap();
        for _ in 0..3 {
            w.step().unwrap();
        }
    }
    for p in &e.points[..5] {
        w.show_ed_area(*p, 7);
    }
    w.send_wave(ENTRY, e.points[7], &[0; 7]);
    assert_eq!(w.conquest_counts(ENEMY), (8, 4));
    while w.tick() < 13 * WAVE - 1 {
        w.advance_clock().unwrap();
    }
    e.step(&mut w);
    w.advance_clock().unwrap();
    assert_eq!(e.outcome(), Some(true));
    assert_eq!(w.conquest_counts(ENEMY), (14, 4));
    assert_eq!(
        Objective::decode(&e.encode(), &w).unwrap(),
        Objective::Ed2(e)
    );
}
