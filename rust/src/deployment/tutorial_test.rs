//! Exercise the real import and command paths with a small invented mission.
//! CI can compare the resulting recording and its embedded per-tick reports.
use super::*;
use crate::mission::tests::fixture_with_body;
use crate::objective::PowerLesson;
use crate::parameters::tests::ed_fixture;
use crate::replay::{self, Recorder};
use crate::skirmish;
use crate::turns::{Host, MachineId, OrderNo, OrderSource};
use crate::world::{Building, Command};
use std::io::Write;

fn scenario() -> Session {
    let mut bytes = fixture_with_body(
        true,
        &[],
        &[
            b"6,8,0,0,2,100,0,0,-1 builder",
            b"18,8,0,0,1,100,0,0,-1 hull # gun",
        ],
    );
    // Reassign the sparse fixture's second start from slot 15 to slot 1.
    let slots = 4 + 16 + 13;
    bytes[21..25].copy_from_slice(&250_u32.to_le_bytes()); // ore in the synthetic level
    bytes.copy_within(slots + 15 * 6..slots + 16 * 6, slots + 6);
    bytes[slots + 15 * 6] = 0;
    bytes[slots + 10..slots + 12].copy_from_slice(&[18, 8]);
    let mission = Mission::parse(&bytes, None).unwrap();
    let params = Parameters::parse(&ed_fixture()).unwrap();
    Deployment::read(
        Land::flat(32, 64).unwrap().with_deposit(6, 11, 250),
        &mission,
        &params,
        43,
    )
    .unwrap()
    .start_ed_tutorial(&params)
    .unwrap()
    .with_fog()
    .unwrap()
}

#[test]
fn delayed_power_plant_waits_for_the_next_state_call() {
    let mut game = scenario();
    let mut host = Host::new(2).unwrap();
    let mut source = OrderSource::new(MachineId(1), OrderNo(0)).unwrap();
    while game.world().tick() < 865 {
        if game.world().tick() == 405 {
            let command = skirmish::bot(game.world(), Player(1))[0];
            host.submit(source.issue(command).unwrap()).unwrap();
        }
        if game.world().tick() == 805 {
            assert!(game.world().units().any(|u| u.is_power_plant()));
            game = Session::restore(game.world().land().clone(), &game.save()).unwrap();
        }
        game.capture_frames();
        for (i, tick) in game
            .advance(host.seal().unwrap())
            .unwrap()
            .iter()
            .enumerate()
        {
            let progress = match tick.number {
                0..=702 => PowerLesson::Waiting,
                703..=864 => PowerLesson::Active,
                _ => PowerLesson::Complete,
            };
            assert_eq!(game.frame_objective(i).power_lesson(), Some(progress));
        }
    }
    assert!(Session::restore(game.world().land().clone(), &game.save()).is_ok());
}

#[test]
fn ed_construction_to_goal() {
    let mut game = scenario();
    let mut peer = scenario();
    let land = game.world().land().clone();
    let mut host = Host::new(2).unwrap();
    let mut source = OrderSource::new(MachineId(1), OrderNo(0)).unwrap();
    let mut recorder = Recorder::start(Vec::new(), &game).unwrap();
    let mut trace = Vec::new();
    let mut milestones = Vec::new();
    while !game.finished() {
        let world = game.world();
        let tick = world.tick();
        assert!(tick < 5000, "tutorial stalled");
        let builder = world.units().find(|u| u.is_builder()).unwrap();
        let human = Player(1);
        match tick {
            200 | 450 | 550 | 650 => {
                let (kind, _, remaining) = builder.construction().unwrap();
                let (wanted, left) = match tick {
                    200 => (Building::PowerPlant, 200),
                    450 => (Building::Base, 50),
                    550 => (Building::Mine, 50),
                    _ => (Building::Refinery, 50),
                };
                assert_eq!((kind, remaining), (wanted, left));
                milestones.push(tick);
            }
            1200 => {
                assert_eq!(world.units().filter(|u| u.is_carrier()).count(), 2);
                assert_eq!(world.resources(Pos { x: 6, y: 11 }), 250);
                assert_eq!(world.credits(human), 20_000 - 83 - 3 * 40 - 2 * 50);
                milestones.push(tick);
            }
            1800 => {
                let factory = world.units().find(|u| u.is_factory()).unwrap();
                assert!(world.powered(factory.id()));
                assert_eq!(world.spare_power(human), Some(2));
                assert_eq!(world.resources(Pos { x: 6, y: 11 }), 0);
                assert_eq!(
                    world.credits(human),
                    20_000 - 83 - 3 * 40 - 2 * 50 + 250 - 94 - 73
                );
                milestones.push(tick);
            }
            _ => {}
        }
        // Recreate one peer at every possible checkpoint. Retain the other
        // continuously, including the wait between the last kill and timer.
        peer = Session::restore(land.clone(), &peer.save()).unwrap();
        peer.capture_frames();
        for command in skirmish::mission_bot(&game, human) {
            if let Command::Attack { unit, .. } = command {
                assert_ne!(builder.id(), unit);
                assert_eq!(world.unit(unit).unwrap().weapon_damage(), Some(18));
            }
            host.submit(source.issue(command).unwrap()).unwrap();
        }
        let turn = host.seal().unwrap();
        let ticks = game.advance(turn.clone()).unwrap();
        assert_eq!(peer.advance(turn.clone()).unwrap(), ticks);
        assert_eq!(peer.save(), game.save());
        recorder.record(&turn, &ticks).unwrap();
        trace.extend(ticks);
    }
    assert_eq!(milestones, [200, 450, 550, 650, 1200, 1800]);
    for goal in 0..=7 {
        assert_eq!(
            game.objective().ed_lesson(goal),
            Some(PowerLesson::Complete)
        );
    }
    assert!(game.objective().found_base());
    assert!(game.objective().complete());
    let tape = recorder.finish().unwrap();
    let mut replayed = Vec::new();
    let replay = replay::play(land, &tape[..], |t| replayed.push(t)).unwrap();
    assert_eq!(trace, replayed);
    assert_eq!(replay.save(), game.save());
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let dir = std::path::Path::new(&dir);
        for (name, bytes) in [("tutorial.rec", tape), ("tutorial.save", game.save())] {
            std::fs::File::create_new(dir.join(name))
                .unwrap()
                .write_all(&bytes)
                .unwrap();
        }
    }
}

#[test]
fn carrier_can_deliver_the_last_load_after_a_stop_and_restore() {
    let mut game = scenario();
    let mut host = Host::new(2).unwrap();
    let mut source = OrderSource::new(MachineId(1), OrderNo(0)).unwrap();
    let player = Player(1);
    while game.world().tick() < 1200 {
        for cmd in skirmish::mission_bot(&game, player) {
            host.submit(source.issue(cmd).unwrap()).unwrap();
        }
        game.advance(host.seal().unwrap()).unwrap();
    }
    let mut w = game.world().clone();
    let mine = w
        .units()
        .find(|u| u.building() == Some(Building::Mine))
        .unwrap()
        .pos();
    let unit = w.units().find(|u| u.is_carrier()).unwrap().id();
    let target = w.units().find(|u| u.player() != player).unwrap().id();
    let ore = w.mine_deposit(mine).unwrap();
    assert!(w.issue(player, Command::Attack { unit, target }).is_err());
    assert!(w.issue(player, Command::Harvest { unit, at: ore }).is_err());
    let collect = Command::Harvest { unit, at: mine };
    w.issue(player, collect).unwrap();
    let balance = w.credits(player);
    while w.resources(ore) != 0 {
        assert!(w.tick() < 1260);
        w.step().unwrap();
        w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    }
    assert_eq!(w.unit(unit).unwrap().cargo(), 50);
    assert_eq!(w.credits(player), balance + 200);
    w.issue(player, Command::Stop { unit }).unwrap();
    w.step().unwrap();
    w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
    assert_eq!(w.unit(unit).unwrap().cargo(), 50);
    w.issue(player, collect).unwrap();
    for _ in 0..20 {
        w.step().unwrap();
    }
    assert_eq!(w.unit(unit).unwrap().cargo(), 0);
    assert_eq!(w.unit(unit).unwrap().command(), None);
    assert_eq!(w.credits(player), balance + 250);
    assert!(w.issue(player, collect).is_err());
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_ok());
}

#[test]
fn mine_prefers_nearest_deposit_then_row_and_column() {
    let mine = Pos { x: 8, y: 8 };
    let land = Land::flat(16, 16).unwrap().with_deposit(13, 8, 100);
    assert!(World::new(land.clone(), 1).mine_deposit(mine).is_none());
    let land = land
        .with_deposit(6, 10, 100)
        .with_deposit(10, 6, 100)
        .with_deposit(7, 6, 100);
    assert_eq!(
        World::new(land.clone(), 1).mine_deposit(mine),
        Some(Pos { x: 7, y: 6 })
    );
    let land = land.with_deposit(9, 9, 5);
    assert_eq!(
        World::new(land, 1).mine_deposit(mine),
        Some(Pos { x: 9, y: 9 })
    );
}
