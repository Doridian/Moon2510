use super::*;
use crate::objective::Objective;
use crate::replay::{self, Recorder};
use crate::session::Session;
use crate::turns::{MachineId, OrderSource, Turn};
use std::io::Write;

const ED: Player = Player(1);

fn opening() -> Session {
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
