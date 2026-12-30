use super::*;
use crate::replay::{self, Recorder};
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource};
use std::io::Write;

fn opening() -> Session {
    start(false)
}

fn start(pad: bool) -> Session {
    let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
    let building = Combat {
        max_hp: 100,
        armor: 0,
        sight: 1,
        travel: Travel::Instant,
        electronics: None,
        shield: None,
        weapon: None,
    };
    let soldier = Combat {
        weapon: Some(Weapon {
            rounds: 1,
            electric_beam: false,
            burst_hold: None,
            magazine: None,
            damage: 50,
            delay: 3,
            range: 5.into(),
            harm: 2,
        }),
        ..building
    };
    let plan = |demand| Plan {
        footprint: crate::mesh::Footprint::SINGLE,
        combat: building,
        price: 500,
        ticks: 10,
        demand,
    };
    let kit = ConquestKit {
        plant: plan(0),
        factory: plan(50),
        capacity: 200,
        reach: 8,
        builder: building,
        vehicle: Product {
            combat: soldier,
            price: 1000,
            ticks: 20,
        },
    };
    if pad {
        w.allow_ucs_pad(Plan {
            ticks: 500,
            combat: Combat {
                max_hp: 300,
                sight: 2,
                ..building
            },
            ..plan(0)
        })
        .unwrap();
    }
    let human = w.spawn(Player(1), Pos { x: 6, y: 8 }).unwrap();
    w.set_initial_profile(human, soldier, 100).unwrap();
    w.outpost(
        Pos { x: 27, y: 27 },
        false,
        crate::mesh::Footprint::decode(0xc800).unwrap(),
    )
    .unwrap();
    let dormant = [3, 4, 5].map(|x| {
        w.outpost(Pos { x, y: 2 }, true, crate::mesh::Footprint::SINGLE)
            .unwrap()
    });
    Session::start_conquest(
        w,
        kit,
        [Combat {
            travel: Travel::Vehicle { straight: 1 },
            ..soldier
        }; 3],
        [
            Pos { x: 8, y: 8 },
            Pos { x: 8, y: 9 },
            Pos { x: 22, y: 24 },
            Pos { x: 25, y: 25 },
        ],
        dormant,
    )
    .unwrap()
    .with_fog()
    .unwrap()
}

// Fixed orders keep both armies alive through the reinforcement wave,
// including when the demo AI learns to attack earlier.
fn factory_turn(game: &Session) -> crate::turns::Turn<Command> {
    let t = game.world().tick();
    let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
    let mut orders = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
    let mut submit = |cmd| host.submit(orders.issue(cmd).unwrap()).unwrap();
    if (70..120).contains(&t) && t.is_multiple_of(10) {
        let (x, y) = [(7, 7), (8, 7), (9, 7), (9, 8), (9, 9)][((t - 70) / 10) as usize];
        let builder = game.world().units().find(|u| u.is_builder()).unwrap();
        submit(Command::Construct {
            unit: builder.id(),
            at: Pos { x, y },
            building: if t == 70 {
                Building::PowerPlant
            } else {
                Building::Factory
            },
        });
    }
    if t == 120 {
        assert_eq!(game.world().spare_power(Player(1)), Some(0));
        for u in game.world().units().filter(|u| u.is_factory()) {
            assert!(game.world().powered(u.id()));
            submit(Command::Produce { unit: u.id() });
        }
    }
    host.seal().unwrap()
}

#[test]
fn landing_zone_charges_once_and_releases_the_site_on_loss() {
    const OWNER: Player = Player(1);
    const PAD: Building = Building::LandingZone;
    let mut w = opening().world().clone();
    let land = w.land().clone();
    w.deploy_constructor(Pos { x: 8, y: 8 });
    let unit = w.constructor_id.unwrap();
    let construct = |x| Command::Construct {
        unit,
        building: PAD,
        at: Pos { x, y: 7 },
    };
    let initial = w.credits(OWNER);
    assert_eq!(w.issue(OWNER, construct(7)), Err(Error::WrongUnitType));
    w.landing = Some(Plan {
        ticks: 500,
        combat: Combat {
            max_hp: 300,
            sight: 2,
            ..w.kit.unwrap().plant.combat
        },
        ..w.kit.unwrap().plant
    });
    w.issue(OWNER, construct(7)).unwrap();
    assert_eq!(w.issue(OWNER, construct(8)), Err(Error::Busy));
    assert_eq!(w.credits(OWNER), initial - 500);
    let check_plan_required = |w: &World| {
        let mut bad = w.clone();
        bad.landing = None;
        assert!(World::restore(land.clone(), &bad.snapshot()).is_err());
    };
    for _ in 0..499 {
        w.step().unwrap();
    }
    assert_eq!(w.ucs_pad(), None);
    assert_eq!(w.unit(unit).unwrap().construction().unwrap().2, 1);
    check_plan_required(&w);
    let mut cancelled = w.clone();
    cancelled.units.get_mut(&unit).unwrap().hp = 0;
    cancelled.step().unwrap();
    let cancelled = World::restore(land.clone(), &cancelled.snapshot()).unwrap();
    assert_eq!(cancelled.credits(OWNER), initial - 500);
    assert_eq!(cancelled.completed_buildings(OWNER, PAD), Some(0));
    assert_eq!(cancelled.ucs_pad(), None);
    check_plan_required(&cancelled);

    let mut resumed = World::restore(land.clone(), &w.snapshot()).unwrap();
    w.step().unwrap();
    resumed.step().unwrap();
    assert_eq!(w.snapshot(), resumed.snapshot());
    let pad = w.ucs_pad().unwrap();
    assert_eq!(w.unit(pad).unwrap().hp(), 300);
    assert!(w.powered(pad));
    assert_eq!(w.unit(pad).unwrap().production(), None);
    assert_eq!(w.issue(OWNER, construct(8)), Err(Error::Busy));
    assert_eq!(w.credits(OWNER), initial - 500);
    check_plan_required(&w);
    let mut bad = w.clone();
    bad.accounts[1].building_orders[PAD as usize] = 0;
    assert!(World::restore(land.clone(), &bad.snapshot()).is_err());
    let mut w = World::restore(land.clone(), &w.snapshot()).unwrap();
    w.units.get_mut(&pad).unwrap().hp = 0;
    w.step().unwrap();
    assert_eq!(w.ucs_pad(), None);
    w.issue(OWNER, construct(7)).unwrap();
    for _ in 0..500 {
        w.step().unwrap();
    }
    let w = World::restore(land, &w.snapshot()).unwrap();
    assert!(w.ucs_pad().unwrap() > pad);
    assert_eq!(w.credits(OWNER), initial - 1000);
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_paid_landing_zones() -> std::io::Result<()> {
    let dir = std::env::var_os("MOON_WD").unwrap();
    let data = crate::archive::Archive::open(std::path::Path::new(&dir))?;
    let params = data.parameters()?;
    for n in [3, 4, 6] {
        let (mission, land) = data.mission(&format!("!ds_ucsmission{n}"))?;
        let launch = match n {
            3 => Session::ucs_conquest,
            4 => Session::ucs_siege,
            _ => Session::ucs6,
        };
        let game = launch(land, &mission, &params, &data, 12)?.with_pad_cargo(1001)?;
        let mut w = game.world().clone();
        // UCS3 grants its constructor only once the player reaches the base.
        if n == 3 {
            let start = mission.starts().iter().find(|s| s.slot == 1).unwrap();
            w.deploy_constructor(Pos {
                x: start.x,
                y: start.y,
            });
        }
        let builder = w.constructor_id.unwrap();
        assert_eq!(w.ucs_pad(), None);
        let zone = Building::LandingZone;
        let p = w.unit(builder).unwrap().pos();
        let at = (p.y - 1..=p.y + 1)
            .flat_map(|y| (p.x - 1..=p.x + 1).map(move |x| Pos { x, y }))
            .find(|at| w.can_place(builder, zone, *at))
            .unwrap();
        let balance = w.credits(Player(1));
        w.issue(
            Player(1),
            Command::Construct {
                unit: builder,
                building: zone,
                at,
            },
        )
        .unwrap();
        for _ in 0..500 {
            w.step().unwrap();
        }
        let pad = w.ucs_pad().unwrap();
        let w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert_eq!(w.ucs_pad(), Some(pad));
        assert_eq!(w.credits(Player(1)), balance - 500);
        let mut w = w;
        for _ in 0..60 {
            w.step().unwrap();
        }
        let w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert_eq!(w.credits(Player(1)), balance + 501);
        assert_eq!(w.pad_in_transit(), 0);
    }
    Ok(())
}

#[test]
fn replay_concurrent_ucs_factories_and_reinforcements() {
    let mut game = opening();
    let land = game.world().land().clone();
    let mut log = Vec::new();
    let mut ticks = Vec::new();
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let mut checkpoint = None;
    while game.world().tick() < 780 {
        let t = game.world().tick();
        let turn = factory_turn(&game);
        let report = game.advance(turn.clone()).unwrap();
        tape.record(&turn, &report).unwrap();
        ticks.extend(report);
        if t == 125 {
            let world = game.world();
            assert_eq!(world.credits(Player(1)), 8500);
            assert_eq!(
                world
                    .units()
                    .filter(|u| u.production() == Some((1, 10)))
                    .count(),
                4
            );
            checkpoint = Some(game.save());
            for edit in 0..4 {
                let mut forged = world.clone();
                match edit {
                    0 => forged.accounts[1].production[0].paid -= 1,
                    1 => forged.credits[1] += 1,
                    2 => forged.constructor_id = None,
                    _ => {
                        forged.accounts[1].building_orders = [u32::MAX; Building::WITH_PAD.len()];
                        forged.kit.as_mut().unwrap().factory.price = u32::MAX;
                    }
                }
                assert!(World::restore(land.clone(), &forged.snapshot()).is_err());
            }
        }
        if t == 135 {
            assert_eq!(game.world().conquest_counts(Player(1)), (6, 5));
            assert_eq!(
                game.world()
                    .units()
                    .filter(|u| u.anti_air_damage().is_some())
                    .count(),
                4
            );
        }
        // Retain the uninterrupted recording while replacing the live
        // session with its portable form at every turn boundary.
        let save = game.save();
        game = Session::restore(land.clone(), &save).unwrap();
        assert_eq!(game.save(), save);
    }
    let w = game.world();
    assert_eq!(w.conquest_counts(Player(0)), (6, 1));
    let jets: Vec<_> = w.units().filter(|u| u.is_aircraft()).collect();
    assert_eq!(jets.len(), 6);
    assert_eq!(
        jets.iter()
            .filter(|u| u.anti_air_damage().is_some())
            .count(),
        4
    );
    assert!(jets.iter().any(|u| u.airborne()));
    assert!(!w.valid_conquest_wave(None));
    for edit in 0..3 {
        let mut forged = w.clone();
        match edit {
            0 => forged.ucs_sortie = None,
            1 => forged.ucs_sortie.as_mut().unwrap().1 = 7,
            _ => forged.units.get_mut(&jets[1].id()).unwrap().air.weapon = AirWeapon::Shared,
        }
        assert!(World::restore(land.clone(), &forged.snapshot()).is_err());
    }
    let recording = tape.finish().unwrap();
    let mut played = Vec::new();
    let end = replay::play(land, &recording[..], |tick| played.push(tick)).unwrap();
    assert_eq!(ticks, played);
    assert_eq!(game.save(), end.save());
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let write = |name: &str, bytes: &[u8]| {
            std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                .unwrap()
                .write_all(bytes)
                .unwrap();
        };
        for tick in ticks {
            writeln!(log, "{tick}").unwrap();
        }
        write("conquest.txt", &log);
        write("conquest-mid.save", &checkpoint.unwrap());
        write("conquest.rec", &recording);
        write("conquest.save", &game.save());
    }
}

#[test]
#[ignore = "release-mode sweep of every byte at the constructor, factory and wave boundaries"]
fn conquest_save_sweep() {
    use crate::session::checksum;
    let mut game = opening();
    let land = game.world().land().clone();
    let mut checked = 0;
    let mut loaded = 0;
    let predict = |s: &mut Session| {
        let mut host = Host::resume(s.next_turn(), s.next_sequences()).unwrap();
        let commands = match s.objective() {
            crate::objective::Objective::Conquest(c) => {
                crate::skirmish::conquest_orders(s.world(), Player(1), c)
            }
            _ => panic!("wrong objective"),
        };
        let mut source = OrderSource::new(MachineId(1), s.next_sequences()[1]).unwrap();
        for cmd in commands {
            host.submit(source.issue(cmd).unwrap()).unwrap();
        }
        s.advance(host.seal().unwrap()).unwrap();
    };
    for end in [65, 115, 135, 765] {
        while game.world().tick() < end {
            game.advance(factory_turn(&game)).unwrap();
        }
        if end == 135 {
            assert_eq!(
                game.world()
                    .units()
                    .filter(|u| u.production() == Some((1, 5)))
                    .count(),
                4
            );
        }
        let mut bytes = game.save();
        let size = bytes.len() - 8;
        for i in 0..size {
            let original = bytes[i];
            for changed in 0..=u8::MAX {
                if original == changed {
                    continue;
                }
                checked += 1;
                bytes[i] = changed;
                let sum = checksum(&bytes[..size]);
                bytes[size..].copy_from_slice(&sum.to_le_bytes());
                let Ok(mut branch) = Session::restore(land.clone(), &bytes) else {
                    continue;
                };
                loaded += 1;
                assert_eq!(branch.save(), bytes);
                if !branch.finished() {
                    predict(&mut branch);
                }
                let save = branch.save();
                let next = Session::restore(land.clone(), &save);
                assert!(
                    next.is_ok(),
                    "tick {end} byte {i} changed {original} to {changed}"
                );
            }
            bytes[i] = original;
        }
    }
    eprintln!("Restored {loaded} of {checked} altered UCS3 saves and reloaded the next turn");
    assert!(loaded > 0 && loaded < checked);
}

#[test]
fn occupied_contact_still_activates_ucs3_enemy_sight() {
    let mut w = opening().world().clone();
    let contact = Pos { x: 16, y: 10 };
    let human = w.units().find(|u| u.player() == Player(1)).unwrap().id();
    w.issue(
        Player(1),
        Command::Move {
            unit: human,
            to: contact,
        },
    )
    .unwrap();
    for _ in 0..16 {
        w.step().unwrap();
    }
    assert_eq!(w.unit(human).unwrap().pos(), contact);
    assert!(!w.explored(Player(0), contact));
    w.deploy_constructor(Pos { x: 6, y: 8 });
    w.send_wave(Pos { x: 30, y: 10 }, contact, &[0, 1, 2]);
    let mut resumed = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    for _ in 0..32 {
        w.step().unwrap();
        resumed.step().unwrap();
    }
    assert_eq!(w.snapshot(), resumed.snapshot());
    assert!(w.explored(Player(0), contact));
}

#[test]
fn saved_outposts_check_signed_offsets_and_overlap_before_using_geometry() {
    use crate::mesh::Footprint;
    let w = opening().world().clone();
    let restored = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    let wing = Pos { x: 28, y: 27 };
    assert_eq!(restored.unit_at(wing).unwrap().pos(), Pos { x: 27, y: 27 });
    for (pos, mask) in [
        (Pos { x: 0, y: 0 }, 0xf000_0013),
        (Pos { x: 2, y: 2 }, 0xc800),
    ] {
        let mut forged = w.clone();
        let target = forged
            .units
            .values_mut()
            .find(|u| u.is_outpost() && !u.is_dormant())
            .unwrap();
        target.pos = pos;
        target.role = Role::Outpost {
            dormant: false,
            footprint: Footprint::decode(mask).unwrap(),
        };
        // The second anchor is free but the east wing covers a dormant outpost.
        assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
    }
    let mut building = w;
    building.deploy_constructor(Pos { x: 29, y: 27 });
    let unit = building.units().find(|u| u.is_builder()).unwrap().id();
    assert_eq!(
        building.issue(
            Player(1),
            Command::Construct {
                unit,
                building: Building::PowerPlant,
                at: wing
            }
        ),
        Err(Error::Occupied)
    );
}

#[test]
fn custom_ucs_queue_survives_resume_and_does_not_change_the_starting_force() {
    let mut w = opening().world().clone();
    let land = w.land().clone();
    let before = w.kit.unwrap().vehicle;
    let mut custom = before;
    custom.price += 10;
    custom.ticks = 8;
    custom.combat.travel = Travel::Vehicle { straight: 7 };
    let ids = [0, 1 << 16];
    w.select_factory_design(ids, custom, false).unwrap();
    w.deploy_constructor(Pos { x: 8, y: 8 });
    let unit = w.constructor_id.unwrap();
    for (x, building) in [(7, Building::PowerPlant), (9, Building::Factory)] {
        w.issue(
            Player(1),
            Command::Construct {
                unit,
                building,
                at: Pos { x, y: 8 },
            },
        )
        .unwrap();
        for _ in 0..10 {
            w.step().unwrap();
        }
    }
    let factory = w.units().find(|u| u.is_factory()).unwrap().id();
    let credits = w.credits(Player(1));
    w.issue(Player(1), Command::Produce { unit: factory })
        .unwrap();
    w.step().unwrap();
    let mut restored = World::restore(land.clone(), &w.snapshot()).unwrap();
    assert_eq!(restored.factory_design(), Some(ids));
    for _ in 1..custom.ticks {
        w.step().unwrap();
        restored.step().unwrap();
        assert_eq!(w.snapshot(), restored.snapshot());
    }
    assert_eq!(w.credits(Player(1)), credits - custom.price);
    assert_eq!(w.units().next().unwrap().combat, before.combat);
    assert_eq!(w.units().last().unwrap().combat, custom.combat);
    assert!(w.units().last().unwrap().anti_air_damage().is_none());
    World::restore(land.clone(), &w.snapshot()).unwrap();
    restored.kit.as_mut().unwrap().vehicle.price += 1;
    assert!(World::restore(land.clone(), &restored.snapshot()).is_err());
    w.kit.as_mut().unwrap().vehicle.combat.travel = Travel::Vehicle { straight: 8 };
    assert!(World::restore(land, &w.snapshot()).is_err());
}

fn pad_turn(g: &Session) -> crate::turns::Turn<Command> {
    let mut host = Host::resume(g.next_turn(), g.next_sequences()).unwrap();
    let w = g.world();
    if w.tick() == 70 {
        let unit = w.units().find(|u| u.is_builder()).unwrap().id();
        let mut src = OrderSource::new(MachineId(1), g.next_sequences()[1]).unwrap();
        host.submit(
            src.issue(Command::Construct {
                unit,
                building: Building::LandingZone,
                at: Pos { x: 7, y: 7 },
            })
            .unwrap(),
        )
        .unwrap();
    }
    host.seal().unwrap()
}

#[test]
fn relay_interchange() {
    assert!(start(true).with_pad_manifest(1, 1).is_err());
    assert!(start(false).with_pad_cargo(1).is_err());
    for amount in [0, 5001, u32::MAX] {
        assert!(start(true).with_pad_cargo(amount).is_err());
    }
    let game = start(true).with_pad_cargo(5000).unwrap();
    assert!(game.fork().with_pad_cargo(1).is_err());
    assert_eq!(game.world().pad_eta(), None);
    assert_eq!(game.world().pad_in_transit(), 5000);
    let end = crate::interchange::mission_with_orders(game, "relay", 615, |g| {
        let w = g.world();
        match w.tick() {
            570 => assert_eq!(w.pad_eta(), Some(60)),
            615 => assert_eq!(w.pad_eta(), Some(15)),
            625 => assert_eq!(w.pad_in_transit(), 5000),
            630 => assert_eq!(w.pad_in_transit(), 0),
            _ => (),
        }
        pad_turn(g)
    });
    assert_eq!(end.world().credits(Player(1)), 19500);
    assert_eq!(end.world().pad_cargo(), 5000);
    assert!(end.with_pad_cargo(1).is_err());
}

#[test]
fn pad_interchange() {
    let game = start(true);
    let end = crate::interchange::mission_with_orders(game, "pad", 555, pad_turn);
    let w = end.world();
    let pad = w.ucs_pad().unwrap();
    assert_eq!(w.unit(pad).unwrap().pos(), Pos { x: 7, y: 7 });
    assert!(w.powered(pad));
    assert_eq!(w.credits(Player(1)), 15_000 - 500);
}

#[test]
fn ucs_factory_interchange() {
    // Four producers share one product. All four orders are paid and
    // unfinished when another target loads the checkpoint at tick 130.
    let game = opening();
    let mut chosen = game.world().kit.unwrap().vehicle;
    chosen.price = 715;
    chosen.ticks = 18;
    chosen.combat.max_hp = 317;
    chosen.combat.travel = Travel::Vehicle { straight: 7 };
    let ids = [9 << 16, (13 << 16) + 2];
    let game = game.with_test_factory(ids, chosen, false);
    let end = crate::interchange::mission_with_orders(game, "walker", 130, factory_turn);
    let w = end.world();
    assert_eq!(w.factory_design(), Some(ids));
    assert_eq!(w.credits(Player(1)), 12500 - 4 * chosen.price);
    assert_eq!(
        w.units()
            .filter(|u| u.player == Player(1) && u.combat == chosen.combat)
            .count(),
        4
    );
}
