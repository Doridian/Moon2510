use super::*;
use crate::objective::Objective;
use crate::replay::{self, Recorder};
use crate::session::Session;
use crate::turns::{MachineId, OrderSource, Turn};
use std::io::Write;

const ED: Player = Player(1);

fn opening() -> Session {
    setup(false)
}

fn setup(blocked: bool) -> Session {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let stock = Combat {
        max_hp: 1000,
        sight: 5,
        armor: 0,
        shield: None,
        travel: Travel::Instant,
        weapon: None,
    };
    let armed = Combat {
        weapon: Some(Weapon {
            rounds: 1,
            damage: 10,
            range: 3.into(),
            delay: 5,
            harm: 2,
            burst_hold: None,
            magazine: None,
        }),
        ..stock
    };
    let plan = |k| Plan {
        footprint: Footprint::SINGLE,
        combat: stock,
        price: 250,
        ticks: 10,
        demand: u16::from(k != Building::PowerPlant),
    };
    let recipe = Recipe {
        buildings: Building::ALL.map(plan),
        vehicle: Product {
            combat: armed,
            price: 250,
            ticks: 15,
        },
        carrier: Product {
            combat: stock,
            price: 150,
            ticks: 10,
        },
        capacity: 2,
        reach: 6,
    };
    let flank = Pos { x: 14, y: 14 };
    w.outpost(Pos { x: 14, y: 12 }, false, Footprint::SINGLE)
        .unwrap();
    if blocked {
        for p in production::exits(Footprint::SINGLE, Pos { x: 2, y: 2 }) {
            w.outpost(p, false, Footprint::SINGLE).unwrap();
        }
    }
    for (x, y, mask, kind) in [
        (2, 2, 0x8000, None),
        (4, 4, 0x8000, Some(Building::PowerPlant)),
        (5, 3, 0xc000, Some(Building::Base)),
        (3, 5, 0x8800, Some(Building::Base)),
    ] {
        w.ed4_facility(Pos { x, y }, kind, stock, Footprint::decode(mask).unwrap())
            .unwrap();
    }
    let id = w.spawn(ED, Pos { x: 7, y: 7 }).unwrap();
    w.set_initial_profile(id, stock, 100).unwrap();
    let mut points = [flank; 10];
    points[7] = Pos { x: 10, y: 9 };
    Session::start_ed4(w, recipe, [armed, Combat { armor: 1, ..armed }], id, points)
        .unwrap()
        .with_fog()
        .unwrap()
}

fn orders(g: &Session) -> Turn<Command> {
    let w = g.world();
    let mut src = OrderSource::new(MachineId(1), g.next_sequences()[1]).unwrap();
    let t = w.tick();
    let mut commands = Vec::new();
    if t == 0 || t == 40 {
        commands.extend(
            w.units()
                .filter(|u| u.production().is_some() && u.is_factory() == (t == 40))
                .map(|u| Command::Produce { unit: u.id() }),
        );
    }
    if let Some(&(x, y, building)) = [
        (6, 7, Building::Factory),
        (7, 6, Building::Factory),
        (8, 7, Building::PowerPlant),
        (7, 8, Building::PowerPlant),
    ]
    .get((t / 10) as usize)
    .filter(|_| t.is_multiple_of(10))
    {
        commands.push(Command::Construct {
            unit: w.constructor_id.unwrap(),
            at: Pos { x, y },
            building,
        });
    }
    Turn {
        number: g.next_turn(),
        orders: commands
            .into_iter()
            .map(|c| src.issue(c).unwrap())
            .collect(),
    }
}

fn reload(g: &Session) -> Session {
    let restored = Session::restore(g.world().land().clone(), &g.save()).unwrap();
    assert!(g.save() == restored.save());
    restored
}

#[test]
fn concurrent_production_checks_each_queue_and_initial_identity() {
    let mut g = opening();
    g.advance(orders(&g)).unwrap();
    let mut w = reload(&g).world().clone();
    let invalid = |v: &World| assert!(World::restore(v.land().clone(), &v.snapshot()).is_err());
    let start = w.opening.unwrap();
    let base = start.sites[2].0;
    assert_eq!(w.unit(base).unwrap().production(), Some((1, 5)));
    w.opening.as_mut().unwrap().sites[2] = start.sites[3];
    invalid(&w);
    w.opening = Some(start);
    w.accounts[1].production[1].paid -= 1;
    w.credits[1] += 150;
    invalid(&w);
    w = g.world().clone();
    w.units
        .get_mut(&base)
        .unwrap()
        .producer_mut()
        .unwrap()
        .1
        .remaining = 0;
    invalid(&w);
    w = g.world().clone();
    w.units.remove(&base);
    // A paid order is cancelled if its base is destroyed.
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_ok());
    w.accounts[1].production[1].paid += 5;
    w.credits[1] -= 750;
    invalid(&w);
}

#[test]
#[ignore = "extended cross-platform ED4 wave test"]
fn expansion_interchange() {
    let mut g = opening();
    let mut tape = Recorder::start(Vec::new(), &g).unwrap();
    let mut mid = None;
    let mut log = Vec::new();
    while g.world().tick() < 10540 {
        let w = g.world();
        match w.tick() {
            5 | 45 => {
                let concurrent = w
                    .units()
                    .filter(|u| u.production().is_some_and(|(n, _)| n > 0))
                    .count();
                assert_eq!(concurrent, 2);
                g = reload(&g);
            }
            10 => assert_eq!(w.units().filter(|u| u.is_carrier()).count(), 2),
            20 => assert!(
                w.units()
                    .filter(|u| u.is_factory())
                    .all(|u| !w.powered(u.id()))
            ),
            55 => assert_eq!(w.armed_count(ED), 2),
            530 => assert!(matches!(g.objective(),Objective::Ed4(e) if e.goals()==[1,0])),
            10525 => {
                mid = Some(g.save());
                g = reload(&g);
            }
            10530 => {
                assert_eq!(w.armed_count(Player(0)), 4);
                assert!(matches!(g.objective(),Objective::Ed4(e) if e.target().is_some()));
                g = reload(&g);
            }
            _ => (),
        }
        let frame = orders(&g);
        let ticks = g.advance(frame.clone()).unwrap();
        tape.record(&frame, &ticks).unwrap();
        for t in ticks {
            writeln!(&mut log, "{t}").unwrap();
        }
    }
    let recording = tape.finish().unwrap();
    let saved = reload(&g).save();
    let played = replay::play(g.world().land().clone(), &recording[..], |_| ()).unwrap();
    assert!(played.save() == saved);
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        for (name, bytes) in [
            ("expansion.rec", recording),
            ("expansion.txt", log),
            ("expansion-mid.save", mid.unwrap()),
            ("expansion.save", saved),
        ] {
            std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                .unwrap()
                .write_all(&bytes)
                .unwrap();
        }
    }
}

#[test]
fn cargo_interchange() {
    let game = opening().with_ed4_cargo(5_000).unwrap();
    assert_eq!(game.world().ed4_in_transit(), 5_000);
    let end = crate::interchange::mission_with_orders(game, "cargo", 50, |g| {
        let mut turn = Turn {
            number: g.next_turn(),
            orders: Vec::new(),
        };
        if g.world().tick() == 60 {
            assert_eq!(g.world().credits(ED), 20_000);
            let unit = g.world().opening.unwrap().sites[2].0;
            let mut source = OrderSource::new(MachineId(1), g.next_sequences()[1]).unwrap();
            turn.orders
                .push(source.issue(Command::Produce { unit }).unwrap());
        }
        turn
    });
    let w = end.world();
    assert_eq!(w.credits(ED), 20_000 - 150);
    assert_eq!(w.units().filter(|u| u.is_carrier()).count(), 1);
    assert_eq!(w.credits(Player(0)), 500_000);
    assert_eq!(w.ed4_cargo(), 5_000);
    assert_eq!(w.ed4_in_transit(), 0);
    assert!(reload(&end).with_ed4_cargo(1).is_err());
}

#[test]
fn cargo_requires_one_launch_and_one_matching_credit() {
    for n in [0, 5001, u32::MAX] {
        assert!(opening().with_ed4_cargo(n).is_err());
    }
    let generic = World::new(Land::flat(16, 16).unwrap(), 1);
    assert!(Session::new(generic, 2).unwrap().with_ed4_cargo(1).is_err());
    let mut late = opening();
    late.advance(orders(&late)).unwrap();
    assert!(late.with_ed4_cargo(5000).is_err());
    let game = opening().with_ed4_cargo(1).unwrap();
    assert!(reload(&game).with_ed4_cargo(2).is_err());
    let mut w = game.world().clone();
    for _ in 1..TRAVEL {
        w.step().unwrap();
    }
    assert_eq!(w.credits(ED), 15_000);
    let restore = |w: &World| World::restore(w.land().clone(), &w.snapshot());
    let mut forged = w.clone();
    forged.opening.as_mut().unwrap().cargo = 5001;
    assert!(restore(&forged).is_err());
    forged = w.clone();
    forged.credits[1] += 1;
    assert!(restore(&forged).is_err());
    forged.opening.as_mut().unwrap().delivered = true;
    assert!(restore(&forged).is_err());
    w = restore(&w).unwrap();
    w.step().unwrap();
    assert_eq!(w.credits(ED), 15_001);
    w = restore(&w).unwrap();
    w.step().unwrap();
    assert_eq!(w.credits(ED), 15_001);
    w.credits[1] += 1;
    assert!(restore(&w).is_err());
    w.credits[1] -= 2;
    w.opening.as_mut().unwrap().delivered = false;
    assert!(restore(&w).is_err());
}

#[test]
fn blocked_shipment_retries_and_destroyed_pad_retains_cargo() {
    let game = setup(true).with_ed4_cargo(4321).unwrap();
    let mut w = game.world().clone();
    for _ in 0..TRAVEL {
        w.step().unwrap();
    }
    let mut forged = w.clone();
    forged.opening.as_mut().unwrap().delivered = true;
    forged.credits[1] += 4321;
    assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
    let mut lost = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    let pad = w.opening.unwrap().sites[0].0;
    lost.units.remove(&pad);
    let wall = w.unit_at(Pos { x: 2, y: 1 }).unwrap().id();
    for state in [&mut lost, &mut w] {
        assert_eq!(state.ed4_in_transit(), 4321);
        assert_eq!(state.credits(ED), 15_000);
        state.units.remove(&wall);
        state.step().unwrap();
        *state = World::restore(state.land().clone(), &state.snapshot()).unwrap();
    }
    assert_eq!(w.ed4_in_transit(), 0);
    assert_eq!(w.credits(ED), 19_321);
    assert_eq!(lost.ed4_in_transit(), 4321);
    assert_eq!(lost.credits(ED), 15_000);
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_ed4_cargo() -> std::io::Result<()> {
    let dir = std::env::var_os("MOON_WD").unwrap();
    let data = crate::archive::Archive::open(std::path::Path::new(&dir))?;
    let (mission, land) = data.mission("!ds_edmission4")?;
    let mut game = Session::ed4(land, &mission, &data.parameters()?, &data, 12)?
        .with_ed4_cargo(5000)?
        .with_fog()?;
    while game.world().tick() < 75 {
        game.advance(Turn {
            number: game.next_turn(),
            orders: Vec::new(),
        })?;
        let w = game.world();
        let pending = if w.tick() < 60 { 5000 } else { 0 };
        assert_eq!(w.ed4_cargo(), 5000);
        assert_eq!(w.ed4_in_transit(), pending);
        assert_eq!(w.credits(ED), 20_000 - pending);
        if matches!(w.tick(), 55 | 60) {
            game = reload(&game);
        }
    }
    Ok(())
}
