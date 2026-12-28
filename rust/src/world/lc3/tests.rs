use super::*;
use crate::objective::Objective;
use crate::replay::{self, Recorder};
use crate::session::Session;
use crate::turns::{Host, MachineId, OrderSource};
use std::io::Write;

const ED: Player = Player(0);
const LC: Player = Player(1);

fn plain() -> World {
    World::new(Land::flat(32, 32).unwrap(), 12)
}

#[test]
fn only_explored_structures_remain_targetable() {
    let mut w = plain();
    let at = Pos { x: 23, y: 21 };
    let wing = Pos { x: 24, y: 21 };
    let gun = w
        .outpost(at, false, Footprint::decode(0xc000).unwrap())
        .unwrap();
    assert_eq!(w.unit_at(wing).unwrap().id(), gun);
    let mobile = w.spawn(ED, Pos { x: 25, y: 21 }).unwrap();
    let unit = w.spawn(LC, Pos { x: 1, y: 1 }).unwrap();
    w.set_lc3().unwrap();
    w.enable_fog().unwrap();
    w.step().unwrap();
    assert!(!w.visible_unit(LC, w.unit(gun).unwrap()));
    w.show_lc_area(wing, 0);
    assert!(!w.explored(LC, at));
    assert!(!w.visible(LC, wing));
    assert!(w.visible_unit(LC, w.unit(gun).unwrap()));
    assert!(!w.visible_unit(LC, w.unit(mobile).unwrap()));
    assert_eq!(
        w.issue(LC, Command::Attack { unit, target: gun }),
        Err(Error::WrongUnitType)
    );
    assert_eq!(
        w.issue(LC, Command::Produce { unit }),
        Err(Error::WrongUnitType)
    );
    let saved = w.snapshot();
    let land = w.land().clone();
    assert_eq!(
        World::restore(land.clone(), &saved).unwrap().snapshot(),
        saved
    );
    let reject = |bad: World| assert!(World::restore(land.clone(), &bad.snapshot()).is_err());
    let mut invalid = w.clone();
    invalid.credits[0] -= 1;
    reject(invalid);
    let mut invalid = w.clone();
    invalid.units.get_mut(&gun).unwrap().player = LC;
    reject(invalid);
    let Role::Vehicle { order, .. } = &mut w.units.get_mut(&unit).unwrap().role else {
        unreachable!()
    };
    *order = Order::Attack(gun);
    reject(w);
}

#[test]
fn artillery_interchange() {
    let mut w = plain();
    let land = w.land().clone();
    let anchors = std::array::from_fn(|i| Pos {
        x: 16 + (i % 4) as u16,
        y: 16 + (i / 4) as u16,
    });
    let guns = anchors.map(|at| w.outpost(at, false, Footprint::SINGLE).unwrap());
    let base = w
        .outpost(Pos { x: 20, y: 20 }, false, Footprint::SINGLE)
        .unwrap();
    let unit = w.spawn(LC, Pos { x: 2, y: 2 }).unwrap();
    let armed = Combat {
        weapon: Some(Weapon {
            damage: 500,
            delay: 2,
            range: 32.into(),
            harm: 2,
            burst_hold: None,
            magazine: None,
        }),
        ..w.unit(unit).unwrap().combat
    };
    w.set_initial_profile(unit, armed, 100).unwrap();
    let reveals = [anchors[0], anchors[3], anchors[12], anchors[15]];
    let mut game = Session::start_lc3(w, anchors, reveals)
        .unwrap()
        .with_fog()
        .unwrap();
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let mut mid = Vec::new();
    let mut trace = Vec::new();
    for tick in (0..500).step_by(5) {
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        let target = match tick {
            5..=80 => Some(guns[tick / 5 - 1]),
            295 => Some(base),
            _ => None,
        };
        if let Some(target) = target {
            let w = game.world();
            let enemy = w.unit(target).unwrap();
            assert!(!w.visible(LC, enemy.pos()));
            assert!(w.visible_unit(LC, enemy));
            let mut orders = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
            host.submit(orders.issue(Command::Attack { unit, target }).unwrap())
                .unwrap();
        }
        let turn = host.seal().unwrap();
        let ticks = game.advance(turn.clone()).unwrap();
        tape.record(&turn, &ticks).unwrap();
        trace.extend(ticks);
        if game.world().tick() == 295 {
            let Objective::Lc3(goal) = game.objective() else {
                unreachable!()
            };
            assert_eq!(goal.goals(), [1, 0]);
            assert_eq!(game.world().conquest_counts(ED), (0, 1));
            mid = game.save();
            game = Session::restore(land.clone(), &mid).unwrap();
            assert_eq!(game.save(), mid);
        }
    }
    let Objective::Lc3(goal) = game.objective() else {
        unreachable!()
    };
    assert_eq!(goal.goals(), [1, 1]);
    assert_eq!(goal.result_tick(), Some(496));
    let saved = game.save();
    assert_eq!(
        Session::restore(land.clone(), &saved).unwrap().save(),
        saved
    );
    let recording = tape.finish().unwrap();
    let mut replayed = Vec::new();
    let end = replay::play(land, &recording[..], |tick| replayed.push(tick)).unwrap();
    assert_eq!(trace, replayed);
    assert_eq!(end.save(), saved);
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let mut log = Vec::new();
        for tick in trace {
            writeln!(log, "{tick}").unwrap();
        }
        for (name, bytes) in [
            ("artillery.txt", log),
            ("artillery.rec", recording),
            ("artillery-mid.save", mid),
            ("artillery.save", saved),
        ] {
            std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                .unwrap()
                .write_all(&bytes)
                .unwrap();
        }
    }
}
