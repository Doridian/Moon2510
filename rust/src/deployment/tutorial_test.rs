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
    bytes.copy_within(slots + 15 * 6..slots + 16 * 6, slots + 6);
    bytes[slots + 15 * 6] = 0;
    let mission = Mission::parse(&bytes, None).unwrap();
    let params = Parameters::parse(&ed_fixture()).unwrap();
    Deployment::read(Land::flat(32, 64).unwrap(), &mission, &params, 43)
        .unwrap()
        .start_ed_tutorial(&params)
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
        assert!(tick < 2000, "tutorial stalled");
        let builder = world.units().find(|u| u.is_builder()).unwrap();
        let human = Player(1);
        match tick {
            200 | 450 | 550 | 650 | 900 => {
                let (kind, _, remaining) = builder.construction().unwrap();
                let (wanted, left) = match tick {
                    200 => (Building::PowerPlant, 200),
                    450 => (Building::Base, 50),
                    550 => (Building::Mine, 50),
                    650 => (Building::Refinery, 50),
                    _ => (Building::Factory, 200),
                };
                assert_eq!((kind, remaining), (wanted, left));
                milestones.push(tick);
            }
            1200 => {
                let factory = world.units().find(|u| u.is_factory()).unwrap();
                assert!(world.powered(factory.id()));
                assert_eq!(world.spare_power(human), Some(2));
                assert_eq!(world.credits(human), 20_000 - 83 - 3 * 40 - 94 - 73);
                assert_eq!(factory.production(), Some((1, 221)));
                milestones.push(tick);
            }
            _ => {}
        }
        // Recreate one peer at every possible checkpoint. Retain the other
        // continuously, including the wait between the last kill and timer.
        peer = Session::restore(land.clone(), &peer.save()).unwrap();
        peer.capture_frames();
        for command in skirmish::bot(world, human) {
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
    assert_eq!(milestones, [200, 450, 550, 650, 900, 1200]);
    for goal in 0..=3 {
        assert_eq!(
            game.objective().ed_lesson(goal),
            Some(PowerLesson::Complete)
        );
    }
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
