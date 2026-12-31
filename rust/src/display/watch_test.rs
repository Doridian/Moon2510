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

pub(super) fn replay(case: &str, test: impl FnOnce(App, &[Vec<u8>]) -> Result<()>) -> Result<()> {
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
    let path =
        std::env::temp_dir().join(format!("moon-watch-{case}-{}.replay", std::process::id()));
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
    let result = test(App::new(state), &saves);
    fs::remove_file(path)?;
    result
}

#[test]
fn replay_switches_camera_and_fog_on_the_presented_tick() -> Result<()> {
    replay("camera", switch_camera)
}

fn switch_camera(mut app: App, saves: &[Vec<u8>]) -> Result<()> {
    // Simulate two installed product labels and a missing local design.
    use scene::FactoryLabel::Owner;
    app.factory_keys = BTreeMap::from([
        (Owner(0), "Scout + gun".into()),
        (Owner(1), "Tank + rockets".into()),
    ]);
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
    Ok(())
}

#[test]
fn clean_replay_disables_hidden_controls_but_keeps_camera_and_review_keys() -> Result<()> {
    replay("clean", |mut app, saves| {
        let size = PhysicalSize::new(2400, 1480);
        let frame = |app: &App| {
            let mut c = Canvas::new(size.width, size.height);
            app.frame(&mut c, app.state.as_ref().unwrap());
            assert_eq!(c.no_hud, app.replay_clean());
            c
        };
        // At this zoom the full-frame board projects the opening vehicle
        // into the spot occupied by the NEXT viewer button at normal HUD.
        app.camera.focus = [0., 0.];
        app.camera.zoom = 3.35;
        let unit = app.single().unwrap();
        let map = [1100., 112.];
        let next = [210., 710.];
        let step = [2240., 1340.];
        let hud = frame(&app);
        assert!(!hud.no_hud);
        assert_eq!(app.watch_hit(&hud, next), Some(KeyCode::BracketRight));
        let world = app.state.as_ref().unwrap().game.world();
        assert!(app.board_view(&hud, world).minimap_focus(map).is_some());
        app.cursor = step;
        assert!(app.step_pressed(size));

        app.key(KeyCode::KeyH)?;
        let clean = frame(&app);
        assert!(clean.no_hud);
        assert_eq!(app.watch_hit(&clean, next), None);
        assert_eq!(
            app.turn_bar_hit(&clean, step.map(|p| p / clean.scale)),
            None
        );
        assert!(!app.step_pressed(size));
        app.selected.clear();
        app.cursor = next.map(|v| v * clean.scale);
        let state = app.state.as_ref().unwrap();
        let world = app.visible_world(state);
        let (c, view, at) = app.pointer(size, world);
        assert!(c.no_hud);
        assert_eq!(view.minimap_focus(map), None);
        let pos = world.unit(unit).unwrap().pos();
        assert_eq!(view.pick(&c, world, at), Some(pos));
        assert_eq!(view.center(pos), app.board_view(&clean, world).center(pos));
        app.select_button(size, ElementState::Pressed)?;
        assert!(app.drag_start.is_none());
        app.select_button(size, ElementState::Released)?;
        assert!(app.selected.is_empty());
        assert_eq!(app.state.as_ref().unwrap().player, Player(0));

        app.cursor = map.map(|v| v * clean.scale);
        let focus = app.camera.focus;
        app.select_button(size, ElementState::Pressed)?;
        assert!(!app.panning_map);
        app.select_button(size, ElementState::Released)?;
        assert_eq!(app.camera.focus, focus);
        app.cursor = [1710., 1340.]; // 8x speed button
        let speed = app.speed;
        app.click(size, MouseButton::Left)?;
        assert_eq!(app.speed, speed);

        // Wheel zoom and middle drag can use the former minimap area.
        // On a full-frame board their anchor is the true viewport center.
        app.camera.focus = [18.5, 8.5];
        let tile = Pos { x: 24, y: 5 };
        let world = app.state.as_ref().unwrap().game.world();
        let point = app.board_view(&clean, world).center(tile);
        assert!(app.board_view(&hud, world).over_minimap(point));
        app.cursor = point.map(|p| p * clean.scale);
        let anchored = |app: &App| {
            let world = app.state.as_ref().unwrap().game.world();
            let (_, view, cursor) = app.pointer(size, world);
            for (actual, expected) in view.center(tile).into_iter().zip(cursor) {
                assert!((actual - expected).abs() < 0.01);
            }
        };
        let zoom = app.camera.zoom;
        app.scroll(size, 1.);
        assert!(app.camera.zoom > zoom);
        anchored(&app);
        app.middle_button(size, true);
        assert!(app.grab.is_some());
        app.cursor[0] -= 120.;
        app.cursor[1] += 80.;
        app.pan_board(size);
        anchored(&app);
        app.middle_button(size, false);

        app.submit()?;
        app.key(KeyCode::Period)?;
        app.key(KeyCode::BracketRight)?;
        let state = app.state.as_ref().unwrap();
        assert_eq!(state.player, Player(1));
        assert_eq!(app.visible_world(state).tick(), 2);
        assert!(app.inspecting_tick && frame(&app).no_hud);
        app.key(KeyCode::Enter)?;
        assert!(app.running);
        app.key(KeyCode::F1)?;
        assert!(app.help_open && !frame(&app).no_hud);
        app.key(KeyCode::Tab)?;
        assert!(app.help_open && !app.help_more);
        assert!(app.inspecting_tick && !app.running);
        app.present(app.next + Duration::from_secs(2))?;
        assert_eq!(app.visible_world(app.state.as_ref().unwrap()).tick(), 2);
        app.key(KeyCode::Escape)?;
        assert!(!app.help_open && frame(&app).no_hud);
        app.key(KeyCode::KeyH)?;
        let restored = frame(&app);
        assert!(!restored.no_hud);
        assert_eq!(app.watch_hit(&restored, next), Some(KeyCode::BracketRight));
        app.cursor = step;
        assert!(app.step_pressed(size));
        assert_eq!(app.state.as_ref().unwrap().game.save(), saves[0]);
        assert!(app.inputs.is_empty());
        Ok(())
    })
}

#[test]
fn h_still_places_a_base_in_live_builder_matches() -> Result<()> {
    let mut state = client().state.unwrap();
    state.game = moon2510::skirmish::builders(2, 12)?;
    let mut app = App::new(state);
    app.key(KeyCode::KeyH)?;
    assert_eq!(app.placing, Some(Building::Base));
    assert!(!app.replay_clean());
    assert!(app.inputs.is_empty());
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

/// Play the release CLI's Arena recording through the debug client. Compare
/// the world behind each presented frame, including the four intermediate
/// ticks of a turn. Local geometry and framebuffer pixels are not portable.
#[test]
#[ignore = "set MOON_TEST_OUTPUT to the release match.rec, ticks.txt and final.save directory"]
fn native_presented_ticks() -> Result<()> {
    use moon2510::session::checksum;
    use std::fmt::Write;
    use std::path::PathBuf;

    let dir =
        PathBuf::from(std::env::var_os("MOON_TEST_OUTPUT").ok_or("missing output directory")?);
    let tape = BufReader::new(File::open(dir.join("match.rec"))?);
    let (game, playback) = Replay::open(Land::arena(), tape)?;
    let mut state = client().state.unwrap();
    state.auto = true;
    state.remaining = u32::MAX;
    state.playback = Some(playback);
    state.game = game;
    let mut app = App::new(state);
    app.model = models::Models::built_in(&app.state.as_ref().unwrap().game).map(Arc::new);
    assert!(app.model.is_some(), "enable built-in Arena models");
    // Vary the starting side and viewport. Exercise both HUD modes and both
    // model paths on every runner, at different points in the recording.
    let (width, height, side) = match std::env::consts::OS {
        "windows" => (1253, 787, 1),
        "macos" => (2400, 1480, 2),
        _ => (1280, 768, 0),
    };
    for _ in 0..side {
        app.key(KeyCode::BracketRight)?;
    }
    assert_eq!(app.state.as_ref().unwrap().player, Player(side));
    let mut presented = String::new();
    let mut modes = [[false; 2]; 2];
    let mut turn = u64::from(side);
    while !app.state.as_ref().unwrap().finished() {
        app.submit()?;
        if app.state.as_ref().unwrap().finished() {
            break;
        }
        if turn.is_multiple_of(2) {
            app.key(KeyCode::KeyH)?;
        }
        app.key(KeyCode::F10)?;
        for index in 0..TICKS_PER_TURN {
            app.show_frame(index);
            let state = app.state.as_ref().unwrap();
            let mut c = Canvas::new(width, height);
            app.frame(&mut c, state);
            let modeled = !c.placements.instances.is_empty();
            assert!(!c.vertices.is_empty());
            assert_eq!(c.no_hud, app.replay_hud_hidden);
            let world = app.visible_world(state);
            // An eliminated team may have no remaining vision. Such a
            // frame must not reveal enemies, even with models enabled.
            if world.fog_enabled() && world.visible_units(state.player).next().is_none() {
                assert!(!modeled, "hidden model at tick {}", world.tick());
            } else {
                assert_eq!(
                    modeled,
                    !app.symbols_only,
                    "tick {} viewer {:?}",
                    world.tick(),
                    state.player
                );
                modes[usize::from(c.no_hud)][usize::from(modeled)] = true;
            }
            writeln!(
                presented,
                "{} {:016x}",
                world.tick(),
                checksum(&world.snapshot())
            )?;
        }
        turn += 1;
    }
    assert_eq!(modes, [[true; 2]; 2]);
    assert!(app.inputs.is_empty());
    assert_eq!(
        app.state.as_ref().unwrap().game.save(),
        fs::read(dir.join("final.save"))?
    );
    // Replay verifies the order column separately on each advance.
    let trace = fs::read_to_string(dir.join("ticks.txt"))?;
    let mut expected = String::new();
    for line in trace.lines() {
        let (frame, _) = line.rsplit_once(' ').ok_or("invalid release trace")?;
        writeln!(expected, "{frame}")?;
    }
    assert_eq!(presented, expected);
    fs::write(dir.join("presented.txt"), presented)?;
    Ok(())
}
