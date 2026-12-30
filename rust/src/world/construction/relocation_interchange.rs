//! The opening already has two built bases, so replay fixed commands from
//! a world snapshot and compare every tick across a mid-sale restore.
use super::{Building, Command, Land, Player, Pos, World, relocation_tests::opening, sell};
use crate::session::checksum;
use std::{fs, io::Write, path::PathBuf};

const RED: Player = Player(0);
const START: &str = "relocation-start.world";
const MID: &str = "relocation-mid.world";
const END: &str = "relocation.world";
const TRACE: &str = "relocation.txt";

fn p(x: u16, y: u16) -> Pos {
    Pos { x, y }
}

fn advance(w: &mut World, trace: &mut Vec<u8>, ticks: u8) {
    for _ in 0..ticks {
        assert!(!w.finished(), "premature draw at tick {}", w.tick());
        w.step().unwrap();
        writeln!(trace, "{} {:016x}", w.tick(), checksum(&w.snapshot())).unwrap();
    }
}

fn run(land: &Land, start: &[u8], checkpoint: Option<&[u8]>) -> [Vec<u8>; 3] {
    let mut w = World::restore(land.clone(), start).unwrap();
    assert_eq!(w.snapshot(), start);
    let mut trace = Vec::new();
    let [builder, plant, factory, mine, base, refinery] =
        [p(8, 4), p(9, 3), p(4, 3), p(5, 3), p(5, 4), p(5, 5)]
            .map(|at| w.unit_at(at).unwrap().id());
    assert!(!w.powered(factory) && !w.powered(refinery));
    let sell = |unit| Command::Sell {
        unit,
        enabled: true,
    };
    w.issue(RED, sell(plant)).unwrap();
    let half = sell::SALE_TICKS / 2;
    advance(&mut w, &mut trace, half);
    let mid = w.snapshot();
    if let Some(bytes) = checkpoint {
        assert_eq!(mid, bytes);
        w = World::restore(land.clone(), bytes).unwrap();
        assert_eq!(w.snapshot(), mid);
    }
    assert_eq!(
        w.unit(plant).unwrap().sale_ticks(),
        Some(sell::SALE_TICKS - half)
    );
    assert_eq!(w.credits(RED), 1000);
    advance(&mut w, &mut trace, sell::SALE_TICKS - half);
    assert!(w.unit(plant).is_none());
    assert_eq!(w.credits(RED), 1050);

    w.issue(
        RED,
        Command::Move {
            unit: builder,
            to: p(4, 4),
        },
    )
    .unwrap();
    advance(&mut w, &mut trace, 12);
    w.issue(
        RED,
        Command::Construct {
            unit: builder,
            building: Building::PowerPlant,
            at: p(3, 4),
        },
    )
    .unwrap();
    advance(&mut w, &mut trace, 2);
    assert_eq!(
        w.unit_at(p(3, 4)).unwrap().building(),
        Some(Building::PowerPlant)
    );
    assert!(w.powered(factory) && w.powered(refinery));
    assert_eq!(w.credits(RED), 950);

    w.issue(RED, Command::Produce { unit: base }).unwrap();
    advance(&mut w, &mut trace, 2);
    let carrier = w
        .units()
        .find(|u| u.player() == RED && u.is_carrier())
        .unwrap()
        .id();
    w.issue(
        RED,
        Command::Harvest {
            unit: carrier,
            at: p(5, 3),
        },
    )
    .unwrap();
    for (load, paid) in [(100, 0), (0, 100), (50, 100), (0, 150)] {
        advance(&mut w, &mut trace, 1);
        assert_eq!(w.unit(carrier).unwrap().cargo(), load);
        assert_eq!(w.income(RED), paid);
        assert_eq!(w.credits(RED), 900 + paid);
    }
    assert_eq!(w.resources(p(5, 7)), 0);

    for site in [mine, base, refinery] {
        w.issue(RED, sell(site)).unwrap();
    }
    advance(&mut w, &mut trace, sell::SALE_TICKS);
    assert_eq!(w.credits(RED), 1200);
    let before_launch = w.units().count();
    w.issue(RED, Command::Produce { unit: factory }).unwrap();
    advance(&mut w, &mut trace, 2);
    assert_eq!(w.credits(RED), 0);
    let end = w.snapshot();
    let loaded = World::restore(land.clone(), &end).unwrap();
    assert_eq!(loaded.snapshot(), end);
    assert_eq!(loaded.units().count(), before_launch + 1);
    assert!(
        loaded
            .units()
            .any(|u| u.player() == RED && u.weapon_damage().is_some())
    );
    [mid, end, trace]
}

#[test]
fn interchange_plant_relocation() {
    let w = opening(Building::PowerPlant, 150);
    let land = w.land();
    let start = w.snapshot();
    let expected = run(land, &start, None);
    assert_eq!(run(land, &start, Some(&expected[0])), expected);
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let dir = PathBuf::from(dir);
        fs::write(dir.join(START), &start).unwrap();
        for (name, bytes) in [MID, END, TRACE].into_iter().zip(&expected) {
            fs::write(dir.join(name), bytes).unwrap();
        }
    }
    if let Some(mut builds) = crate::interchange::native_outputs() {
        for _ in 0..builds.len() {
            let opening = fs::read(builds[0].join(START)).unwrap();
            let mid = fs::read(builds[1].join(MID)).unwrap();
            let reference = builds.last().unwrap();
            let end = fs::read(reference.join(END)).unwrap();
            let trace = fs::read(reference.join(TRACE)).unwrap();
            assert_eq!(opening, start);
            assert_eq!(run(land, &opening, Some(&mid)), [mid, end, trace]);
            builds.rotate_left(1);
        }
    }
}
