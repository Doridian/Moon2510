use super::{tests::client, *};
use moon2510::{
    land::Land,
    replay::{Recorder, Replay},
    session::Session,
    turns::{Host, MachineId, OrderNo, OrderSource},
    world::{Player, Pos},
};
use std::fs::{self, File};
use std::io::BufReader;

#[test]
fn replay_switches_camera_and_fog_on_the_presented_tick() -> Result<()> {
    let land = Land::flat(48, 16)?;
    let mut world = World::new(land.clone(), 12);
    let mut host = Host::new(3)?;
    // Separate sight circles. Each new camera has a different position on
    // the displayed frame than at the already verified turn boundary.
    for (slot, x, destination) in [(0, 2, 10), (1, 23, 31), (2, 44, 36)] {
        let unit = world.spawn(Player(slot), Pos { x, y: 8 })?;
        let mut source = OrderSource::new(MachineId(slot), OrderNo(0))?;
        host.submit(source.issue(Command::Move {
            unit,
            to: Pos {
                x: destination,
                y: 8,
            },
        })?)?;
    }
    let mut game = Session::new(world, 3)?.with_fog()?;
    let path = std::env::temp_dir().join(format!("moon-watch-{}.replay", std::process::id()));
    let mut recording = Recorder::start(File::create_new(&path)?, &game)?;
    let mut saves = Vec::new();
    for _ in 0..3 {
        let turn = host.seal()?;
        let ticks = game.advance(turn.clone())?;
        recording.record(&turn, &ticks)?;
        saves.push(game.save());
    }
    drop(recording.finish()?);
    let (game, playback) = Replay::open(land, BufReader::new(File::open(&path)?))?;
    let mut state = client().state.unwrap();
    state.game = game;
    state.playback = Some(playback);
    state.auto = true;
    let mut app = App::new(state);
    // Simulate two installed product labels and a missing local design.
    app.factory_keys = BTreeMap::from([(0, "Scout + gun".into()), (1, "Tank + rockets".into())]);
    let initial = app.single().unwrap();
    // No verified frame history exists before the first turn.
    app.key(KeyCode::Period)?;
    assert!(app.inspecting_tick && !app.running);
    assert_eq!(app.state.as_ref().unwrap().game.world().tick(), 0);
    app.key(KeyCode::Enter)?;
    assert!(!app.inspecting_tick && app.running);
    app.submit()?;
    assert!(app.headings.moving());
    assert_ne!(app.headings.offset(initial, 0.), [0.; 2]);
    assert_ne!(app.headings.get(initial), facing::Facing::default());
    app.groups[1].insert(initial);
    app.drag_start = Some([80., 90.]);
    app.camera.focus = [0., 0.];
    for (key, slot) in [
        (KeyCode::BracketLeft, 2),
        (KeyCode::BracketRight, 0),
        (KeyCode::BracketRight, 1),
        (KeyCode::BracketRight, 2),
    ] {
        let previous = app.state.as_ref().unwrap().player;
        app.key(key)?;
        let state = app.state.as_ref().unwrap();
        assert_eq!(state.player, Player(slot));
        assert_eq!(
            app.factory_label(state),
            [Some("Scout + gun"), Some("Tank + rockets"), None][usize::from(slot)]
        );
        assert_eq!(state.game.save(), saves[0]);
        let world = app.visible_world(state);
        assert_eq!(world.tick(), 1);
        let home = scene::Camera::home(state, app.frame_index);
        assert_eq!(app.camera.focus, home.focus);
        assert_eq!(app.camera.layer, home.layer);
        assert!(app.drag_start.is_none());
        assert!(app.groups.iter().all(BTreeSet::is_empty));
        assert!(!app.headings.moving());
        let old = world.units().find(|u| u.player() == previous).unwrap();
        assert!(!world.explored(state.player, old.pos()));
        assert!(!facing::seen(
            world,
            state.player,
            app.camera.layer,
            old.pos()
        ));
        assert_eq!(app.headings.offset(old.id(), 0.), [0.; 2]);
        assert_eq!(app.headings.get(old.id()), facing::Facing::default());
        let own = world.units().find(|u| u.player() == state.player).unwrap();
        assert!(app.selected.iter().all(|&id| id == own.id()));
        assert!(facing::seen(
            world,
            state.player,
            app.camera.layer,
            own.pos()
        ));
    }
    let size = PhysicalSize::new(2400, 1480);
    for (x, slot) in [(440., 0), (196., 2)] {
        app.cursor = [x, 1420.];
        app.select_button(size, ElementState::Pressed)?;
        app.select_button(size, ElementState::Released)?;
        assert_eq!(app.state.as_ref().unwrap().player, Player(slot));
    }
    app.show_frame(1);
    assert!(app.headings.moving());
    app.key(KeyCode::Enter)?;
    assert!(app.inspecting_tick && !app.running);
    for (key, tick) in [
        (KeyCode::Comma, 1),
        (KeyCode::Comma, 0),
        (KeyCode::Period, 1),
        (KeyCode::Period, 2),
        (KeyCode::Period, 3),
        (KeyCode::Period, 4),
        (KeyCode::Period, 5),
        (KeyCode::Period, 5),
        (KeyCode::Comma, 4),
    ] {
        app.key(key)?;
        app.present(app.next + Duration::from_secs(2))?;
        let state = app.state.as_ref().unwrap();
        assert_eq!(app.visible_world(state).tick(), tick);
        assert_eq!(state.game.save(), saves[0]);
        assert!(!app.headings.moving());
    }
    app.key(KeyCode::Enter)?;
    assert!(app.running && !app.inspecting_tick);
    app.present(app.next)?;
    assert_eq!(app.visible_world(app.state.as_ref().unwrap()).tick(), 5);
    for save in &saves[1..] {
        app.submit()?;
        assert_eq!(app.state.as_ref().unwrap().game.save(), *save);
    }
    let state = app.state.unwrap();
    assert_eq!(state.player, Player(2));
    state.playback.unwrap().verify_tail(&state.game)?;
    fs::remove_file(path)?;
    Ok(())
}

#[test]
fn brackets_do_not_change_live_manual_or_automatic_skirmishes() -> Result<()> {
    for auto in [false, true] {
        let mut state = client().state.unwrap();
        state.game = state.game.with_fog()?;
        state.auto = auto;
        let save = state.game.save();
        let mut app = App::new(state);
        let selected = app.selected.clone();
        app.camera.focus = [15., 6.];
        for key in [
            KeyCode::PageUp,
            KeyCode::PageDown,
            KeyCode::BracketLeft,
            KeyCode::BracketRight,
            KeyCode::Comma,
            KeyCode::Period,
        ] {
            assert!(!app.inspecting_tick);
            app.key(key)?;
            let state = app.state.as_ref().unwrap();
            assert_eq!(state.player, Player(0));
            assert_eq!(state.game.save(), save);
            assert_eq!(app.camera.focus, [15., 6.]);
            assert_eq!(app.selected, selected);
            assert!(app.inputs.is_empty());
        }
    }
    Ok(())
}
