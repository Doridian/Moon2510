use super::*;
use crate::objective::Objective;
use crate::replay::{self, Recorder};
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource};
use std::io::Write;

const HUMAN: Player = Player(1);

fn opening() -> Session {
    let mut w = World::new(Land::flat(32, 32).unwrap().with_deposit(8, 8, 17), 12);
    let plain = Combat {
        max_hp: 100,
        armor: 0,
        sight: 3,
        shield: None,
        weapon: None,
    };
    let armed = |damage| Combat {
        weapon: Some(Weapon {
            damage,
            delay: 5,
            range: 8.into(),
            harm: 2,
            magazine: None,
        }),
        ..plain
    };
    let enemy = w.spawn(Player(0), Pos { x: 13, y: 11 }).unwrap();
    w.set_initial_profile(enemy, armed(40), 100).unwrap();
    for (kind, x, y, demand) in [
        (2, 5, 5, 0),
        (23, 6, 5, 0),
        (12, 5, 6, 1),
        (12, 5, 7, 1),
        (12, 5, 8, 1),
        (31, 8, 9, 10),
        (33, 6, 9, 20),
        (0, 10, 10, 15),
    ] {
        let site = LcSite {
            footprint: if kind == 33 || kind == 0 {
                Footprint::decode(0xc800).unwrap()
            } else {
                Footprint::SINGLE
            },
            kind,
            demand,
            guns: if kind == 0 { 2 } else { 0 },
            generation: if kind == 23 { 100 } else { 0 },
            panels: u16::from(kind == 2),
            loading_ticks: if kind == 31 { 22 } else { 0 },
            sale_ticks: if kind == 31 { 7 } else { 0 },
        };
        w.lc_structure(
            Pos { x, y },
            site,
            if kind == 0 { armed(60) } else { plain },
        )
        .unwrap();
    }
    let points = [(5, 5), (6, 9), (10, 10), (26, 26), (26, 3)].map(|(x, y)| Pos { x, y });
    Session::start_lc(
        w,
        Product {
            combat: armed(8),
            price: 700,
            ticks: 1200,
        },
        [armed(14); 6],
        points,
    )
    .unwrap()
    .with_fog()
    .unwrap()
}

#[test]
fn defend_lc_research_through_first_wave() {
    let mut game = opening();
    let land = game.world().land().clone();
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let mut checkpoint = None;
    let mut ticks = Vec::new();
    game.capture_frames();
    while game.world().tick() < 7220 {
        let w = game.world();
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        if w.tick() == 5 {
            assert_eq!(w.credits(HUMAN), 3000);
            assert_eq!(w.spare_power(HUMAN), Some(52));
            let unit = w.units().find(|u| u.is_factory()).unwrap().id();
            let mut src = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
            host.submit(src.issue(Command::Produce { unit }).unwrap())
                .unwrap();
        }
        let turn = host.seal().unwrap();
        let report = game.advance(turn.clone()).unwrap();
        tape.record(&turn, &report).unwrap();
        ticks.extend(report);
        let Objective::Lc(goal) = game.objective() else {
            panic!()
        };
        let w = game.world();
        match w.tick() {
            25 => {
                assert_eq!(w.resources(Pos { x: 8, y: 8 }), 9);
                assert_eq!(w.income(HUMAN), 105);
                assert_eq!(w.credits(HUMAN), 2405);
                let save = game.save();
                game = Session::restore(land.clone(), &save).unwrap();
                game.capture_frames();
                checkpoint = Some(save);
            }
            75 => {
                assert_eq!(w.resources(Pos { x: 8, y: 8 }), 0);
                assert_eq!(w.income(HUMAN), 750);
                assert_eq!(w.credits(HUMAN), 3050);
            }
            95 => {
                let shots = game.frame(3).shots();
                assert_eq!(shots.len(), 2);
                assert_eq!(shots[0], shots[1]);
                assert_eq!(shots[0].0, Pos { x: 11, y: 10 });
                assert!(w.units().all(|u| u.player() == HUMAN));
            }
            195 => assert_eq!(goal.timers(), [7195, 0]),
            1205 => assert_eq!(w.units().filter(|u| u.building().is_none()).count(), 1),
            7195 => {
                assert_eq!(goal.wave(), 1);
                assert_eq!(goal.timers(), [14195, 9195]);
                assert_eq!(w.random_state(), 12 * 214013 + 2531011);
                assert_eq!(w.units().filter(|u| u.player() == Player(0)).count(), 36);
                let save = game.save();
                game = Session::restore(land.clone(), &save).unwrap();
                assert_eq!(save, game.save());
            }
            _ => (),
        }
    }
    let recording = tape.finish().unwrap();
    let mut trace = Vec::new();
    let end = replay::play(land, &recording[..], |tick| trace.push(tick)).unwrap();
    assert_eq!(ticks, trace);
    assert_eq!(game.save(), end.save());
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
        write("lc.txt", &log);
        write("lc.rec", &recording);
        write("lc-mid.save", &checkpoint.unwrap());
        write("lc.save", &game.save());
    }
}

#[test]
fn controller_loss_stops_production_and_research_loss_ends_defense() {
    let game = opening();
    let mut w = game.world().clone();
    let mut objective = game.objective();
    let id = |kind| w.units().find(|u| u.lc_kind() == Some(kind)).unwrap().id();
    let (factory, controller, lab) = (id(33), id(2), id(12));
    objective.before_battle(&mut w);
    w.step().unwrap();
    w.issue(HUMAN, Command::Produce { unit: factory }).unwrap();
    w.units.remove(&controller);
    w.units.remove(&lab);
    assert!(!w.powered(factory));
    assert_eq!(
        w.issue(HUMAN, Command::Produce { unit: factory }),
        Err(Error::NoPower)
    );
    while w.tick() < 246 {
        objective.before_battle(&mut w);
        w.step().unwrap();
        let Objective::Lc(e) = objective else {
            panic!()
        };
        assert_eq!(e.outcome(), (w.tick() == 246).then_some(false));
    }
    assert_eq!(w.unit(factory).unwrap().production(), Some((1, 1200)));
    let Objective::Lc(e) = objective else {
        panic!()
    };
    assert_eq!(e.goals(), [2, 0]);
    assert_eq!(w.income(HUMAN), 0);
    let snapshot = w.snapshot();
    World::restore(w.land().clone(), &snapshot).unwrap();
    for edit in 0..4 {
        let mut bad = w.clone();
        match edit {
            0 => bad.credits[1] += 1,
            1 => bad.accounts[1].production[0].paid = 0,
            2 => bad.lc_kit.as_mut().unwrap().initial = 0,
            _ => bad.income[1] = 250,
        }
        assert!(World::restore(w.land().clone(), &bad.snapshot()).is_err());
    }
}
