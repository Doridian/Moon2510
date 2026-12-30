use super::*;
use crate::interchange::breakout_land;
use crate::objective::{Objective, Ucs5};
use crate::replay::{self, Recorder};
use crate::session::Session;
use crate::turns::{MachineId, OrderSource, Turn};
use std::io::Write;

const GATE: Pos = Pos { x: 77, y: 184 };
const POST: Pos = Pos { x: 74, y: 190 };
const BASE: Pos = Pos { x: 79, y: 190 };

fn opening() -> Session {
    let mut w = World::new(breakout_land(), 12);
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
    // Each rival owns a building near the tunnel. Farther north LC
    // engages the rebel convoy before controls are enabled.
    for (owner, at) in [(REBEL, POST), (LC, BASE)] {
        let id = w
            .hostile_outpost(owner, at, false, Footprint::SINGLE)
            .unwrap();
        w.set_initial_profile(id, structure, 100).unwrap();
    }
    let guard = w.spawn(LC, Pos { x: 50, y: 150 }).unwrap();
    w.set_initial_profile(guard, soldier, 100).unwrap();
    w.setup_tunnels(&[GATE]).unwrap();
    for x in (69..77).rev() {
        let id = w.spawn_tunnel(HUMAN, Pos { x, y: 184 }).unwrap();
        w.set_initial_profile(id, soldier, 100).unwrap();
    }
    let mut points = [Pos { x: 51, y: 150 }; 20];
    points[0] = GATE;
    points[1] = Pos { x: 69, y: 184 };
    points[2] = Pos { x: 58, y: 160 };
    points[3] = Pos { x: 65, y: 165 };
    points[16] = POST;
    points[17] = Pos { x: 34, y: 151 };
    points[18] = Pos { x: 37, y: 150 };
    points[19] = Pos { x: 37, y: 155 };
    let profiles = std::array::from_fn(|i| Combat {
        armor: i as _,
        ..soldier
    });
    Session::start_ucs5(w, kit, profiles, points)
        .unwrap()
        .with_fog()
        .unwrap()
}
fn mission(game: &Session) -> Ucs5 {
    let Objective::Ucs5(s) = game.objective() else {
        panic!("expected UCS5")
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

fn reload(game: &Session) -> Session {
    let saved = game.save();
    let restored = Session::restore(game.world().land().clone(), &saved).unwrap();
    assert_eq!(restored.save(), saved);
    restored
}

#[test]
fn protected_opening_and_ownership() {
    let mut g = opening();
    assert_eq!(g.next_sequences().len(), 3);
    let unit = g.world().units().find(|u| u.player == HUMAN).unwrap().id;
    // The order consumes its sequence but cannot stop a locked scene.
    g.advance(turn(&g, HUMAN, [Command::Stop { unit }]))
        .unwrap();
    assert_eq!(g.next_sequences()[1].0, 1);
    let g = reload(&g);
    assert_eq!(g.world().unit(unit).unwrap().layer, Layer::Surface);
    let mut w = g.world().clone();
    w.credits[2] -= 1;
    assert!(World::restore(breakout_land(), &w.snapshot()).is_err());
    w.credits[2] += 1;
    w.units.get_mut(&unit).unwrap().player = LC;
    assert!(World::restore(breakout_land(), &w.snapshot()).is_err());
}

#[test]
#[ignore = "three-sided campaign replay"]
fn breakout_interchange() {
    let mut g = opening();
    let mut tape = Recorder::start(Vec::new(), &g).unwrap();
    let mut mid = None;
    let mut log = Vec::new();
    while !g.finished() && g.world().tick() < 3000 {
        let t = g.world().tick();
        if t == 410 {
            assert_eq!(g.world().armed_count(REBEL), 12);
            mid = Some(g.save());
        }
        if matches!(t, 10 | 400 | 410 | 700 | 900 | 1650 | 1700 | 1800) {
            g = reload(&g);
        }
        let m = mission(&g);
        let w = g.world();
        let unit = w
            .units()
            .find(|u| u.player == HUMAN && u.weapon_damage().is_some())
            .unwrap()
            .id;
        let cmd = w
            .unit_at(if m.cleared() { BASE } else { POST })
            .filter(|_| m.controls())
            .map(|v| Command::Attack { unit, target: v.id });
        let frame = turn(&g, HUMAN, cmd);
        let ticks = g.advance(frame.clone()).unwrap();
        tape.record(&frame, &ticks).unwrap();
        for t in ticks {
            writeln!(&mut log, "{t}").unwrap();
        }
    }
    assert_eq!(mission(&g).outcome(), Some(true), "{:?}", mission(&g));
    assert_eq!(g.world().conquest_counts(REBEL), (0, 0));
    assert_eq!(g.world().conquest_counts(LC), (6, 0));
    let recording = tape.finish().unwrap();
    let saved = reload(&g).save();
    let played = replay::play(g.world().land().clone(), &recording[..], |_| ()).unwrap();
    assert!(played.save() == saved);
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        for (name, bytes) in [
            ("breakout.rec", recording),
            ("breakout.txt", log),
            ("breakout-mid.save", mid.unwrap()),
            ("breakout.save", saved),
        ] {
            std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                .unwrap()
                .write_all(&bytes)
                .unwrap();
        }
    }
}

#[test]
fn bot_restores_power_to_two_paid_factory_queues() {
    let mut g = opening();
    while !mission(&g).controls() {
        assert!(g.world().tick() < 2500);
        g.advance(turn(&g, HUMAN, [])).unwrap();
    }
    let mut w = g.world().clone();
    let unit = w.units().find(|u| u.is_builder()).unwrap().id();
    for (building, x, y) in [
        (Building::PowerPlant, 89, 194),
        (Building::Factory, 90, 193),
        (Building::Factory, 91, 194),
    ] {
        w.issue(
            HUMAN,
            Command::Construct {
                unit,
                building,
                at: Pos { x, y },
            },
        )
        .unwrap();
        for _ in 0..10 {
            w.step().unwrap();
        }
    }
    let factories: Vec<_> = w.units().filter(|u| u.is_factory()).map(Unit::id).collect();
    assert_eq!(factories.len(), 2);
    for &unit in &factories {
        w.issue(HUMAN, Command::Produce { unit }).unwrap();
    }
    let plant = w.units().find(|u| u.is_power_plant()).unwrap().id();
    w.units.remove(&plant);
    w.step().unwrap();
    for &id in &factories {
        assert_eq!(w.unit(id).unwrap().production(), Some((1, 10)));
    }
    for cmd in crate::skirmish::ucs5_orders(&w, HUMAN, mission(&g)) {
        w.issue(HUMAN, cmd).unwrap();
    }
    for _ in 0..10 {
        w.step().unwrap();
    }
    for id in factories {
        assert_eq!(w.unit(id).unwrap().production(), Some((1, 9)));
    }
}
