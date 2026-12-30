use super::*;
use Building::{Base, Factory, Mine, PowerPlant, Refinery};

fn build(w: &mut World, unit: UnitId, building: Building, at: Pos) {
    w.issue(BLUE, Command::Construct { unit, building, at })
        .unwrap();
    advance(w, w.construction_ticks(building).unwrap().into());
}

#[test]
fn signed_factory_reserves_the_wing_then_produces_and_takes_hits_at_its_edge() {
    let (mut w, unit, enemy) = construction_world();
    let shape = Footprint::decode(0xf000_0077).unwrap();
    let recipe = w.recipe.as_mut().unwrap();
    recipe.reach = 6;
    recipe.vehicle.ticks = 2;
    recipe.buildings[Factory as usize].footprint = shape;
    build(&mut w, unit, PowerPlant, pos(4, 5));
    let at = pos(7, 5);
    let wing = pos(5, 4);
    assert!(w.can_place(unit, Factory, at));
    assert!(!w.can_place_from(unit, wing, Factory, at));
    assert!(!w.can_place_from(unit, pos(3, 4), Factory, at));
    assert!(w.site_tiles(Factory, pos(1, 4)).is_none());
    let cost = w.credits(BLUE);
    w.issue(
        BLUE,
        Command::Construct {
            unit,
            building: Factory,
            at,
        },
    )
    .unwrap();
    assert_eq!(w.credits(BLUE), cost - 1750);
    assert_eq!(w.issue(BLUE, Command::Stop { unit }), Err(Error::Busy));
    assert_eq!(w.spawn(RED, wing), Err(Error::Occupied));
    assert!(!w.arrival_tiles(at).contains(&wing));
    w.issue(
        RED,
        Command::Move {
            unit: enemy,
            to: wing,
        },
    )
    .unwrap();
    w.step().unwrap();
    assert_eq!(w.unit(enemy).unwrap().pos(), pos(4, 2));
    let save = w.snapshot();
    let mut resumed = World::restore(w.land().clone(), &save).unwrap();
    let builder = resumed.unit(unit).unwrap();
    assert_eq!(builder.tiles().count(), 1);
    assert_eq!(builder.reserved_tiles().count(), 7);
    assert_eq!(builder.construction_tiles().next(), Some(wing));
    for _ in 0..2 {
        w.step().unwrap();
        resumed.step().unwrap();
        assert_eq!(w.snapshot(), resumed.snapshot());
    }
    let factory = w.unit_at(wing).unwrap();
    assert_eq!(factory.pos(), at);
    assert_eq!(factory.footprint(), shape);
    assert_eq!(factory.closest_tile(pos(4, 2)), wing);
    let id = factory.id();
    // Close all exits within one square of the anchor.
    for x in 6..=8 {
        for y in 4..=6 {
            if w.unit_at(pos(x, y)).is_none() {
                w.spawn(RED, pos(x, y)).unwrap();
            }
        }
    }
    w.issue(
        RED,
        Command::Attack {
            unit: enemy,
            target: id,
        },
    )
    .unwrap();
    w.issue(BLUE, Command::Produce { unit: id }).unwrap();
    w.step().unwrap();
    assert_eq!(w.shots(), &[(pos(4, 2), wing)]);
    w.step().unwrap();
    assert_eq!(w.unit_at(pos(5, 3)).unwrap().player(), BLUE);
    let loaded = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    assert_eq!(loaded.unit_at(wing).unwrap().id(), id);
}

#[test]
fn pending_and_completed_sites_reject_clipped_wet_or_occupied_cells_on_restore() {
    let (mut w, unit, enemy) = construction_world();
    let shape = Footprint::decode(0xf000_0077).unwrap();
    w.recipe.as_mut().unwrap().buildings[Factory as usize].footprint = shape;
    let at = pos(7, 5);
    let wing = pos(5, 4);
    let mut bytes = vec![0; 32 + 7 * 256 + 4];
    bytes[0] = 16;
    bytes[4] = 16;
    bytes[32 + 5 * 256 + 4 + 2 * (16 * 4 + 5)] = 1;
    let wet = Land::parse(&bytes, None).unwrap();
    let dry = w.land().clone();
    let mut flooded = World::restore(wet.clone(), &w.snapshot()).unwrap();
    let command = Command::Construct {
        unit,
        building: Factory,
        at,
    };
    assert!(flooded.site_tiles(Factory, at).is_none());
    assert_eq!(flooded.issue(BLUE, command), Err(Error::Blocked));
    w.issue(BLUE, command).unwrap();
    for _ in 0..2 {
        let save = w.snapshot();
        assert!(World::restore(wet.clone(), &save).is_err());
        let mut forged = w.clone();
        forged.units.get_mut(&enemy).unwrap().pos = wing;
        assert!(World::restore(dry.clone(), &forged.snapshot()).is_err());
        let mut forged = w.clone();
        if let Role::Builder {
            site: Some((_, at, _, _)),
            ..
        } = &mut forged.units.get_mut(&unit).unwrap().role
        {
            at.x = 1;
        } else {
            let id = forged.unit_at(at).unwrap().id();
            forged.units.get_mut(&id).unwrap().pos.x = 1;
        }
        assert!(World::restore(dry.clone(), &forged.snapshot()).is_err());
        let offset = save
            .windows(4)
            .position(|b| b == shape.raw().to_le_bytes())
            .unwrap();
        let mut bad = save;
        bad[offset..offset + 4].fill(0);
        assert!(World::restore(dry.clone(), &bad).is_err());
        advance(&mut w, 3);
    }
}

#[test]
fn two_distinct_anchors_cannot_reserve_an_overlapping_wing() {
    let mut w = world();
    let red = w.spawn(RED, pos(2, 4)).unwrap();
    let blue = w.spawn(BLUE, pos(7, 3)).unwrap();
    let mut recipe = builder_recipe();
    recipe.buildings[PowerPlant as usize].footprint = Footprint::decode(0xee00).unwrap();
    w.set_builders(recipe).unwrap();
    let plant = |unit, at| Command::Construct {
        unit,
        building: PowerPlant,
        at,
    };
    w.issue(RED, plant(red, pos(3, 4))).unwrap();
    assert_eq!(w.issue(BLUE, plant(blue, pos(4, 3))), Err(Error::Occupied));
    assert_eq!(w.credits(BLUE), 1500);
    w.issue(BLUE, plant(blue, pos(8, 3))).unwrap();
    w.step().unwrap();
    World::restore(w.land().clone(), &w.snapshot()).unwrap();
    if let Role::Builder {
        site: Some((_, at, _, _)),
        ..
    } = &mut w.units.get_mut(&blue).unwrap().role
    {
        *at = pos(4, 3);
    }
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
}

#[test]
fn carrier_uses_the_near_edges_of_both_docks() {
    let (mut w, unit, _) = construction_world();
    let recipe = w.recipe.as_mut().unwrap();
    recipe.reach = 8;
    for kind in [Mine, Refinery] {
        recipe.buildings[kind as usize].footprint = Footprint::decode(0xf000_0007).unwrap();
    }
    let land = w.land().clone().with_deposit(7, 2, 80);
    let mut w = World::restore(land.clone(), &w.snapshot()).unwrap();
    let mine = pos(7, 3);
    build(&mut w, unit, PowerPlant, pos(3, 5));
    build(&mut w, unit, Base, pos(3, 4));
    build(&mut w, unit, Mine, mine);
    build(&mut w, unit, Refinery, pos(7, 5));
    w.issue(
        BLUE,
        Command::Move {
            unit,
            to: pos(4, 6),
        },
    )
    .unwrap();
    let base = w.unit_at(pos(3, 4)).unwrap().id();
    w.issue(BLUE, Command::Produce { unit: base }).unwrap();
    advance(&mut w, 6);
    let truck = w.units().find(|u| u.is_carrier()).unwrap().id();
    w.issue(
        BLUE,
        Command::Harvest {
            unit: truck,
            at: mine,
        },
    )
    .unwrap();
    w.step().unwrap();
    assert_eq!(w.unit(truck).unwrap().pos(), pos(4, 3));
    assert_eq!(w.unit(truck).unwrap().cargo(), 80);
    let mut w = World::restore(land, &w.snapshot()).unwrap();
    w.step().unwrap();
    assert_eq!(w.unit(truck).unwrap().pos(), pos(4, 4));
    assert_eq!(w.income(BLUE), 80);
    assert_eq!(w.unit(truck).unwrap().cargo(), 0);
}

#[test]
fn plain_factory_keeps_its_footprint_when_only_the_opponent_builds() {
    let mut w = world();
    let builder = w.spawn(BLUE, pos(4, 4)).unwrap();
    let mover = w.spawn(RED, pos(8, 7)).unwrap();
    let factory = w.spawn_factory(RED, pos(10, 10)).unwrap();
    let mut recipe = builder_recipe();
    recipe.buildings[Factory as usize].footprint = Footprint::decode(0xf000_0077).unwrap();
    w.set_construction(builder, recipe).unwrap();
    let mut resumed = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    // Masks for constructed buildings come from the recipe. Re-encoding
    // alone cannot catch applying the wrong mask to a plain factory.
    assert_eq!(resumed.snapshot(), w.snapshot());
    for game in [&mut w, &mut resumed] {
        game.issue(
            RED,
            Command::Move {
                unit: mover,
                to: pos(8, 9),
            },
        )
        .unwrap();
        advance(game, 2);
        assert_eq!(game.unit(factory).unwrap().footprint(), Footprint::SINGLE);
        assert_eq!(game.unit(mover).unwrap().pos(), pos(8, 9));
    }
    assert_eq!(resumed.snapshot(), w.snapshot());
}

#[test]
fn ed_construction_cannot_restore_an_outpost_in_place_of_a_paid_base() {
    let mut w = world();
    w.outpost(pos(11, 13), false, Footprint::SINGLE).unwrap();
    let unit = w.spawn(BLUE, pos(4, 4)).unwrap();
    let mut recipe = builder_recipe();
    recipe.buildings[Base as usize].footprint = Footprint::decode(0xf000_0077).unwrap();
    w.set_ed2(recipe, [recipe.vehicle.combat; 3], unit).unwrap();
    let at = pos(7, 5);
    build(&mut w, unit, Base, at);
    let restored = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    let id = restored.unit_at(pos(5, 4)).unwrap().id();
    assert_eq!(restored.unit(id).unwrap().production(), Some((0, 0)));
    w.units.get_mut(&id).unwrap().role = Role::Outpost {
        dormant: false,
        footprint: Footprint::SINGLE,
    };
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
}

#[test]
fn construction_interchange() {
    use crate::replay::{self, Recorder};
    use crate::session::Session;
    use crate::turns::{Host, MachineId, OrderSource};
    use std::io::Write;

    let mut w = world();
    let red = w.spawn(RED, pos(4, 4)).unwrap();
    let blue = w.spawn(BLUE, pos(8, 3)).unwrap();
    let mut recipe = builder_recipe();
    let shape = Footprint::decode(0xf000_0077).unwrap();
    let factory = &mut recipe.buildings[Factory as usize];
    factory.footprint = shape;
    factory.ticks = 8;
    w.set_builders(recipe).unwrap();
    let at = pos(7, 5);
    let wing = pos(5, 4);
    let rival = pos(8, 5);
    let other = pos(11, 4);
    let construct = |unit, building, at| Command::Construct { unit, building, at };
    let land = w.land().clone();
    let mut game = Session::new(w, 2).unwrap().with_fog().unwrap();
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let mut trace = Vec::new();
    let mut mid = Vec::new();
    for tick in [0, 5, 10, 15, 20] {
        let w = game.world();
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        let mut submit = |player: Player, command| {
            let mut source = OrderSource::new(
                MachineId(player.0),
                game.next_sequences()[usize::from(player.0)],
            )
            .unwrap();
            host.submit(source.issue(command).unwrap()).unwrap();
        };
        match tick {
            0 => submit(RED, construct(red, PowerPlant, pos(4, 5))),
            5 => {
                // Submit blue first. Both anchors are clear, but the wings
                // overlap. Machine order gives red the only reservation.
                assert!(w.can_place(blue, Factory, rival));
                assert!(w.can_place(red, Factory, at));
                submit(BLUE, construct(blue, Factory, rival));
                submit(RED, construct(red, Factory, at));
            }
            10 => {
                let builder = w.unit(red).unwrap();
                assert_eq!(builder.construction(), Some((Factory, at, 3)));
                assert_eq!(builder.reserved_tiles().count(), 7);
                assert_eq!(builder.construction_tiles().next(), Some(wing));
                assert_eq!(w.unit(blue).unwrap().construction(), None);
                assert_eq!((w.credits(RED), w.credits(BLUE)), (1300, 1500));
                assert!(!w.can_place(blue, Factory, rival));
                submit(RED, Command::Stop { unit: red });
            }
            15 => {
                let factory = w.unit_at(wing).unwrap();
                assert_eq!(factory.pos(), at);
                assert_eq!(factory.footprint(), shape);
                submit(RED, Command::Produce { unit: factory.id() });
            }
            20 => {
                // A new vehicle leaves from the wing. Blue starts a valid
                // replacement site but its constructor dies before completion.
                let tank = w.unit_at(pos(5, 3)).unwrap();
                assert_eq!(tank.player(), RED);
                assert_eq!(w.credits(RED), 250);
                assert!(w.can_place(blue, Factory, other));
                submit(
                    RED,
                    Command::Attack {
                        unit: tank.id(),
                        target: blue,
                    },
                );
                submit(BLUE, construct(blue, Factory, other));
            }
            _ => unreachable!(),
        }
        let turn = host.seal().unwrap();
        let ticks = game.advance(turn.clone()).unwrap();
        tape.record(&turn, &ticks).unwrap();
        trace.extend(ticks);
        if tick == 5 {
            mid = game.save();
            game = Session::restore(land.clone(), &mid).unwrap();
            assert_eq!(game.save(), mid);
        }
    }
    let w = game.world();
    assert_eq!(w.winner(), Some(RED));
    assert!(w.unit(blue).is_none());
    assert_eq!(w.accounts[1].cancelled, Some(Factory));
    assert_eq!(w.credits(BLUE), 1400);
    assert!(shape.tiles(other).all(|p| w.unit_at(p).is_none()));
    let recording = tape.finish().unwrap();
    let mut replayed = Vec::new();
    let end = replay::play(land.clone(), &recording[..], |tick| replayed.push(tick)).unwrap();
    let saved = game.save();
    assert_eq!(trace, replayed);
    assert_eq!(end.save(), saved);
    assert_eq!(Session::restore(land, &saved).unwrap().save(), saved);
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let write = |name: &str, bytes: &[u8]| {
            std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                .unwrap()
                .write_all(bytes)
                .unwrap();
        };
        let mut log = Vec::new();
        for tick in trace {
            writeln!(log, "{tick}").unwrap();
        }
        write("sites.txt", &log);
        write("sites.rec", &recording);
        write("sites-mid.save", &mid);
        write("sites.save", &saved);
    }
}

#[test]
fn a_factory_wing_cannot_cross_a_cliff_even_with_a_clear_anchor() {
    let mut data = vec![0; 32 + 7 * 16 * 16 + 4];
    data[0] = 16;
    data[4] = 16;
    let peak = 32 + 2 * (5 * 16 + 5);
    data[peak] = 180;
    let mut w = World::new(Land::parse(&data, None).unwrap(), 12);
    w.spawn(BLUE, pos(2, 2)).unwrap();
    w.spawn(RED, pos(13, 12)).unwrap();
    let mut recipe = builder_recipe();
    recipe.buildings[Factory as usize].footprint = Footprint::decode(0xf000_0077).unwrap();
    w.set_builders(recipe).unwrap();
    let at = pos(7, 5);
    assert!(w.standable(at));
    assert!(!w.standable(pos(5, 4)));
    assert!(w.site_tiles(Factory, at).is_none());
    assert!(w.site_tiles(Factory, pos(8, 5)).is_some());
}
