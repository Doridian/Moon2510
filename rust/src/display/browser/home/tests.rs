use super::*;
use crate::display::{gpu, tests::client, with_assets};

fn press(home: &mut Home, key: KeyCode) -> Option<Prepared> {
    let action = home.key(key).expect("expected active shortcut");
    home.apply(action)
}

fn render(home: &Home, name: &str) -> Result<()> {
    let mut c = gpu::board_canvas();
    home.draw(&mut c);
    assert!(c.placements.interface.is_some());
    assert!(c.vertices.iter().any(|v| v.uv[1] >= 2.));
    assert!(
        c.vertices
            .iter()
            .all(|v| v.pos.into_iter().all(f32::is_finite))
    );
    if let Some(dir) = std::env::var_os("MOON_MENU_OUTPUT") {
        let png = gpu::board_png(&client(), &c)?;
        crate::recovery_file::write_new(
            &std::path::Path::new(&dir).join(format!("{name}.png")),
            &png,
        )?;
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to the game's installed WDFiles directory"]
fn installed_main_menu_returns_from_local_skirmish() -> Result<()> {
    use KeyCode::*;
    let mut home = super::Home::new(std::env::var("MOON_WD")?)?;
    home.prefs = Preferences::default();
    home.theme(0);
    render(&home, "home")?;
    press(&mut home, KeyO);
    render(&home, "settings")?;
    press(&mut home, ArrowDown);
    press(&mut home, Enter);
    assert_eq!(home.prefs.scheme(), "EDsolid");
    press(&mut home, ArrowDown);
    press(&mut home, Enter);
    assert_eq!(home.prefs.yaw, 30);
    press(&mut home, Escape);
    press(&mut home, KeyS);
    assert!(matches!(home.screen, Screen::Player(_)));
    render(&home, "player")?;
    let initial = home.typed("Z").unwrap();
    home.apply(initial);
    press(&mut home, Enter);
    assert_eq!(home.name, "Z");
    assert!(matches!(home.screen, Screen::Setup(_)), "{:?}", home.error);
    render(&home, "setup")?;
    press(&mut home, KeyM);
    render(&home, "maps")?;
    press(&mut home, Escape);
    press(&mut home, KeyT);
    render(&home, "teams")?;
    press(&mut home, Escape);
    press(&mut home, KeyN);
    render(&home, "network")?;
    press(&mut home, Escape);
    let Screen::Setup(setup) = &home.screen else {
        panic!("expected local setup")
    };
    let expected = setup.preview_save();
    let ready = press(&mut home, Enter).ok_or("no game launched")?;
    assert_eq!(expected, ready.state.game.save());
    assert_eq!(ready.state.remaining, crate::options::NO_LIMIT);
    assert_eq!(ready.yaw, Some(30));
    let mut app = with_assets(ready);
    home.configure(&mut app);
    assert_eq!(app.dock.leave, interface::Leave::Playing);
    app.ask_leave();
    app.leave_key(Escape);
    assert_eq!(app.dock.leave, interface::Leave::Playing);
    assert_eq!(app.state.as_ref().unwrap().game.save(), expected);
    app.ask_leave();
    app.leave_key(Enter);
    assert_eq!(app.dock.leave, interface::Leave::Accepted);
    drop(crate::display::result(app)?);
    home.returned();
    let Screen::Setup(setup) = &home.screen else {
        panic!("lost setup")
    };
    assert_eq!(setup.preview_save(), expected);
    press(&mut home, Escape);
    assert!(matches!(home.screen, Screen::Home));
    press(&mut home, KeyR);
    render(&home, "resume")?;
    press(&mut home, Escape);
    assert!(matches!(home.screen, Screen::Home));
    press(&mut home, KeyI);
    assert!(
        matches!(home.screen, Screen::Mission(_)),
        "{:?}",
        home.error
    );
    press(&mut home, Escape);
    assert!(matches!(home.screen, Screen::Home));
    press(&mut home, KeyQ);
    assert!(!home.quit);
    press(&mut home, KeyY);
    assert!(home.quit);
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to installed WDFiles"]
fn installed_main_menu_sixteen_builders_keep_their_preview_on_return() -> Result<()> {
    use KeyCode::*;
    let dir = std::env::var("MOON_WD")?;
    let mut home = super::Home::new(dir.clone())?;
    assert!(Preferences::default().builders);
    home.prefs = Preferences {
        builders: false,
        ..Preferences::default()
    };
    for key in [KeyO, Enter, Escape, KeyS, Enter, KeyM, KeyCode::Home] {
        assert!(press(&mut home, key).is_none());
    }
    assert!(home.prefs.builders);
    let maps = crate::host_settings::catalog(
        std::path::Path::new(&dir),
        true,
        None,
        &crate::Progress::default(),
    )?;
    let index = maps
        .iter()
        .filter(|m| m.capacity >= 2)
        .position(|m| m.name.to_lowercase().contains("marenectaris"))
        .ok_or("missing public builder map")?;
    for _ in 0..index {
        press(&mut home, ArrowDown);
    }
    for key in [
        Enter, ArrowDown, ArrowLeft, ArrowDown, ArrowDown, ArrowRight,
    ] {
        assert!(press(&mut home, key).is_none());
    }
    render(&home, "builders")?;
    press(&mut home, KeyP);
    press(&mut home, End);
    render(&home, "seats")?;
    press(&mut home, Enter);
    let direct = crate::prepare(options::parse(
        "play".into(),
        [
            "--window",
            "--mission",
            &dir,
            "marenectaris",
            "--builders",
            "--fog",
            "--players",
            "16",
            "--seed",
            "2510",
        ]
        .into_iter()
        .map(String::from),
    )?)?;
    let opening = direct.state.game.save();
    let ready = press(&mut home, Enter).ok_or("builder start unavailable")?;
    assert_eq!(ready.state.player, crate::Player(15));
    assert!(ready.state.game.save() == opening);
    assert!(ready.state.recording.is_none());
    home.returned();
    let Screen::Setup(setup) = &home.screen else {
        panic!("lost setup")
    };
    assert!(setup.preview_save() == opening);
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to the installed WDFiles directory"]
fn installed_main_menu_replay_controls_and_profile_hitboxes() -> Result<()> {
    use crate::display::{art::HealthBars, scene::OrderDisplay};
    use KeyCode::*;
    let mut home = super::Home::new(std::env::var("MOON_WD")?)?;
    home.name = "Sample".into();
    home.prefs = Preferences::default();
    press(&mut home, KeyO);
    let last = home.settings_count() - 1;
    assert_eq!(last, 14 + usize::from(cfg!(feature = "sound")));
    for (w, h) in [(1200, 740), (1024, 768), (1920, 1080), (2560, 1080)] {
        let c = Canvas::new(w, h);
        for i in 0..=last {
            let [x, y, w, h] = Preferences::rect(&c, i);
            let center = [(x + w / 2.) * c.scale, (y + h / 2.) * c.scale];
            assert!(matches!(home.click(&c,center),Some(Input::Set(j,true)) if i==j));
        }
    }
    press(&mut home, ArrowUp);
    assert!(home.key(ArrowLeft).is_none());
    press(&mut home, ArrowUp);
    assert!(home.key(ArrowRight).is_none());
    assert!(matches!(home.key(KeyCode::F5), Some(Input::Set(i,true)) if i==last - 1));
    let c = Canvas::new(1200, 740);
    let [x, y, w, h] = Preferences::rect(&c, 9);
    let toggle = home.click(&c, [x + w / 2., y + h / 2.]).unwrap();
    home.apply(toggle);
    assert!(home.prefs.edge_scroll);
    press(&mut home, ArrowLeft);
    assert!(!home.prefs.edge_scroll);
    press(&mut home, ArrowRight);
    let scaled = Canvas::new(2400, 1480);
    let [x, y, w, h] = Preferences::rect(&scaled, last - 4);
    let point = [x + w / 2., y + h / 2.].map(|n| n * scaled.scale);
    home.apply(home.click(&scaled, point).unwrap());
    assert!(home.prefs.hide_compass);
    press(&mut home, ArrowDown);
    press(&mut home, ArrowRight);
    assert_eq!(home.prefs.order_display, OrderDisplay::All);
    press(&mut home, Tab);
    press(&mut home, Enter);
    assert_eq!(home.prefs.health_bars, HealthBars::Damaged);
    render(&home, "profile-settings")?;
    press(&mut home, Escape);
    crate::display::watch_test::replay("menu", |mut app, saves| {
        home.configure(&mut app);
        assert!(app.edge.enabled);
        assert!(app.dock.hide_compass);
        assert_eq!(app.order_display, OrderDisplay::All);
        assert_eq!(app.health_bars, HealthBars::Damaged);
        assert!(app.interface.is_some());
        app.submit()?;
        let mut c = gpu::board_canvas();
        app.frame(&mut c, app.state.as_ref().unwrap());
        assert!(c.dock.is_some() && c.placements.portrait.is_none());
        if let Some(dir) = std::env::var_os("MOON_MENU_OUTPUT") {
            let png = gpu::board_png(&app, &c)?;
            crate::recovery_file::write_new(&std::path::Path::new(&dir).join("replay.png"), &png)?;
        }
        let size = crate::display::PhysicalSize::new(1200, 740);
        app.cursor = [1155., 725.];
        assert!(app.step_pressed(size));
        app.key(KeyH)?;
        assert!(app.replay_clean());
        assert!(!app.step_pressed(size));
        app.key(KeyH)?;
        assert!(app.step_pressed(size));
        app.cursor = [420., 630.];
        app.click(size, crate::display::MouseButton::Left)?;
        assert_eq!(app.state.as_ref().unwrap().player, crate::Player(1));
        assert_eq!(app.state.as_ref().unwrap().game.save(), saves[0]);
        assert!(app.inputs.is_empty());
        Ok(())
    })
}
