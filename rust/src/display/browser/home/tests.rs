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
    home.prefs = Preferences::default();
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
