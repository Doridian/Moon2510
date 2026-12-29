use super::*;
use crate::objective::TutorialLc;
const HOME: Pos = Pos { x: 6, y: 6 };
const CHANNEL: Pos = Pos { x: 13, y: 6 };
fn training() -> Session {
    let setup = start();
    let plans = setup.world().orbit.as_ref().unwrap().plans;
    let product = setup.world().defender.unwrap();
    let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
    for x in 5..=7 {
        w.spawn_profile(LC, Pos { x, y: 5 }, product.combat, 100)
            .unwrap();
        w.spawn_profile(ED, Pos { x: x + 8, y: 6 }, product.combat, 100)
            .unwrap();
    }
    for x in 5..=13 {
        w.outpost(Pos { x, y: 24 }, false, Footprint::SINGLE)
            .unwrap();
    }
    Session::start_tutorial_lc(w, [HOME, CHANNEL], product.combat, plans, product)
        .unwrap()
        .with_fog()
        .unwrap()
}
fn lesson(g: &Session) -> TutorialLc {
    let Objective::TutorialLc(m) = g.objective() else {
        unreachable!()
    };
    m
}
fn actions(g: &Session, t: u64) -> Vec<Command> {
    use Orbital::*;
    let drop = |building, x, y| Command::Orbit {
        building,
        at: Pos { x, y },
    };
    match t {
        605 => vec![drop(Controller, 5, 7)],
        705 => (3..7).map(|x| drop(Panel, x, 8)).collect(),
        805 => vec![drop(Battery, 3, 6)],
        910 => vec![drop(Factory, 9, 6)],
        1010 => vec![drop(Mine, 4, 5)],
        1110..=1160 if t.is_multiple_of(15) => vec![Command::Produce {
            unit: g.world().unit_at(Pos { x: 9, y: 6 }).unwrap().id,
        }],
        1300 if lesson(g).completed() == 6 => (1..=3)
            .map(|i| Command::Attack {
                unit: UnitId::new(i * 2 - 1).unwrap(),
                target: UnitId::new(i * 2).unwrap(),
            })
            .collect(),
        _ => vec![],
    }
}

#[test]
fn tutorial_lc_interchange() {
    let mut game = training();
    let land = game.world().land().clone();
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let mut trace = vec![];
    let mut mid = Vec::new();
    let mut resumed = None::<Session>;
    for t in (0..1500).step_by(5) {
        let orders = batch(&game, actions(&game, t));
        let ticks = game.advance(orders.clone()).unwrap();
        tape.record(&orders, &ticks).unwrap();
        trace.extend(ticks);
        if let Some(other) = &mut resumed {
            assert_eq!(other.advance(orders).unwrap(), ticks);
        }
        match game.world().tick() {
            600 => assert!(!game.world().orbital_unlocked(Orbital::Controller)),
            605 => assert!(game.world().orbital_unlocked(Orbital::Controller)),
            715 => {
                assert_eq!(game.world().orbiting().count(), 4);
                mid = game.save();
                resumed = Some(checkpoint(&game));
            }
            805 => assert_eq!(lesson(&game).completed(), 2),
            1010 => assert!(lesson(&game).enemy_ai()),
            1300 => assert_eq!(lesson(&game).completed(), 6),
            _ => {}
        }
        if game.finished() {
            break;
        }
    }
    assert_eq!(lesson(&game).goals(), [1; 8]);
    assert!(game.finished());
    assert_eq!(game.world().conquest_counts(ED), (0, 9));
    assert!(game.save() == resumed.unwrap().save());
    let saved = checkpoint(&game).save();
    let recording = tape.finish().unwrap();
    let mut replayed = Vec::new();
    let end = replay::play(land, &recording[..], |tick| replayed.push(tick)).unwrap();
    assert_eq!(replayed, trace);
    assert_eq!(end.save(), saved);
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let mut log = Vec::new();
        for tick in trace {
            writeln!(log, "{tick}").unwrap();
        }
        for (name, bytes) in [
            ("training.txt", log),
            ("training.rec", recording),
            ("training-mid.save", mid),
            ("training.save", saved),
        ] {
            std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                .unwrap()
                .write_all(&bytes)
                .unwrap();
        }
    }
}

// A missing army at the panel lesson is replaced by a single starter
// vehicle. Its free arrival must not count as paid factory production.
#[test]
fn rescue_and_lesson_corruption() {
    let mut game = training();
    for t in (0..800).step_by(5) {
        let cmds = actions(&game, t);
        turn(&mut game, cmds);
    }
    let mut goal = game.objective();
    let mut world = game.world().clone();
    world
        .units
        .retain(|_, u| u.player != LC || u.building().is_some());
    world.refresh_vision();
    for _ in 0..5 {
        goal.before_battle(&mut world);
        world.step().unwrap();
    }
    assert_eq!(world.tick(), 805);
    assert_eq!(world.training_grants(), 1);
    assert!(world.training_helper().is_some());
    assert_eq!(world.conquest_counts(LC), (1, 5));
    let restore = |w: &World| World::restore(w.land().clone(), &w.snapshot());
    let copy = restore(&world).unwrap();
    assert_eq!(Objective::decode(&goal.encode(), &copy).unwrap(), goal);
    let mut off_period = goal.encode();
    off_period[2..10].copy_from_slice(&703u64.to_le_bytes());
    assert!(Objective::decode(&off_period, &copy).is_err());
    let mut forged = goal.encode();
    forged[2 + 7 * 8..].copy_from_slice(&800u64.to_le_bytes());
    assert!(Objective::decode(&forged, &copy).is_err());
    world.unlock_lesson(2);
    assert!(Objective::decode(&goal.encode(), &world).is_err());
    world.unlock_lesson(3);
    world
        .orbit
        .as_mut()
        .unwrap()
        .training
        .as_mut()
        .unwrap()
        .grants = 2;
    assert!(restore(&world).is_err());
}

#[test]
fn victory_check_does_not_require_construction_or_building_losses() {
    let game = training();
    let mut world = game.world().clone();
    let mut goal = game.objective();
    world
        .units
        .retain(|_, u| u.player != ED || u.building().is_some());
    world.refresh_vision();
    for _ in 0..99 {
        goal.before_battle(&mut world);
        world.step().unwrap();
    }
    assert!(!goal.complete());
    goal.before_battle(&mut world);
    world.advance_clock().unwrap();
    let Objective::TutorialLc(state) = goal else {
        unreachable!()
    };
    assert_eq!(state.completed(), 0);
    assert!(state.victory());
    assert_eq!(world.conquest_counts(ED), (0, 9));
    assert_eq!(Objective::decode(&goal.encode(), &world).unwrap(), goal);
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_tutorial_lc_rescue_script() -> std::io::Result<()> {
    let data =
        crate::archive::Archive::open(std::path::Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
    let (mission, land) = data.mission("!TutorialLC")?;
    let script = data.script("TutorialLCmis")?;
    let mut vm = crate::eco::tutorial_lc::Lesson::new(&script, &mission)?;
    let game = Session::tutorial_lc(land, &mission, &data.parameters()?, &data, 12)?;
    let mut world = game.world().clone();
    let mut objective = game.objective();
    for _ in 1..=2000 {
        if world.orbital_unlocked(Orbital::Panel) && world.conquest_counts(LC).0 != 0 {
            world
                .units
                .retain(|_, u| u.player != LC || u.building().is_some());
            world.refresh_vision();
        }
        let Objective::TutorialLc(g) = objective else {
            unreachable!()
        };
        for order in crate::skirmish::tutorial_lc_orders(&world, LC, g) {
            world.issue(LC, order).unwrap();
        }
        vm.step(&world)?;
        objective.before_battle(&mut world);
        world.step().unwrap();
        assert_eq!(vm.grants(), world.training_grants());
        if vm.grants() > 0 {
            assert!(world.training_helper().is_some());
            return Ok(());
        }
    }
    panic!("script never requested a replacement");
}
