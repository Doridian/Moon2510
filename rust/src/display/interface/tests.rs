use super::*;
use crate::display::{PhysicalSize, gpu, with_assets};
use crate::{options, prepare};

#[test]
fn layer_and_views_icons_preserve_queued_orders_and_use_the_active_layer() -> Result<()> {
    use crate::display::tests::client;
    use moon2510::mission::Layer;
    let mut state = client().state.unwrap();
    state.game = crate::Session::new(crate::terminal::tunnel_fixture(), 2)?;
    let mut app = App::new(state);
    let mut c = Canvas::new(1200, 740);
    c.dock = Some(app.dock);
    app.key(KeyCode::KeyE)?;
    assert!(!app.inputs.is_empty());
    let queued = app.inputs.clone();
    let before = app.state.as_ref().unwrap().game.save();
    for layer in [Layer::Tunnel, Layer::Surface] {
        app.dock_click(&mut c, [144., 720.], MouseButton::Left)?;
        assert_eq!(app.camera.layer, layer);
        assert!(app.selected.is_empty());
        app.running = true;
        app.dock_click(&mut c, [224., 720.], MouseButton::Left)?;
        assert!(app.dock.menu && !app.running);
        assert_eq!(app.dock.roster, selection::roster::Page::VIEWS);
        app.key(KeyCode::Escape)?;
        assert!(!app.dock.menu && app.running);
        assert_eq!(app.inputs, queued);
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
    }
    // A bot viewer has no skirmish view slots. The panel toggle
    // occupies the old full width and the layer button still works.
    app.state.as_mut().unwrap().auto = true;
    let panel = app.dock.panel;
    app.dock_click(&mut c, [224., 720.], MouseButton::Left)?;
    assert_ne!(app.dock.panel, panel);
    assert!(!app.dock.menu);
    app.dock_click(&mut c, [144., 720.], MouseButton::Left)?;
    assert_eq!(app.camera.layer, Layer::Tunnel);
    assert_eq!(app.inputs, queued);
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to the installed WDFiles directory"]
fn installed_compass_option_releases_drawing_and_mouse_input_together() -> Result<()> {
    let data = crate::archive(std::env::var("MOON_WD")?)?;
    let mut app = crate::display::tests::client();
    let before = app.state.as_ref().unwrap().game.save();
    for scheme in ["EDsolid", "UCSsolid", "LC"] {
        app.interface = Some(Arc::new(Interface::load(&data, scheme)?));
        for (width, height) in [(600, 370), (1920, 1080), (900, 1400)] {
            let size = PhysicalSize::new(width, height);
            let layout = Canvas::new(width, height);
            let (center, radius) = layout.compass_geometry();
            app.cursor = center.map(|p| p * layout.scale);
            let mut counts = Vec::new();
            for hidden in [false, true, false] {
                app.dock.hide_compass = hidden;
                let state = app.state.as_ref().unwrap();
                let (mut c, view, cursor) = app.pointer(size, app.visible_world(state));
                assert_eq!(view.on_board(&c, cursor), hidden);
                assert!(!c.over_compass([center[0] - radius - 1., center[1]]));
                app.draw_dock(&mut c, state, [f32::NAN; 2], None);
                counts.push(c.vertices.len());
            }
            // The two textured quads disappear, then return unchanged.
            assert_eq!(counts[0], counts[1] + 12);
            assert_eq!(counts[0], counts[2]);
        }
    }
    assert_eq!(app.state.as_ref().unwrap().game.save(), before);
    Ok(())
}

#[test]
#[ignore = "installed assets and an offscreen GPU"]
fn installed_skirmish_dock_draw_and_pick() -> Result<()> {
    let dir = std::env::var("MOON_WD")?;
    let args = [
        "--window",
        "--mission",
        &dir,
        "aegeansea",
        "--placements",
        &dir,
        "--players",
        "4",
        "--seed",
        "12",
        "--yaw",
        "330",
    ];
    let mut app = with_assets(prepare(options::parse(
        "play".into(),
        args.into_iter().map(String::from),
    )?)?);
    assert!(app.interface.is_some());
    let mut c = gpu::board_canvas();
    let state = app.state.as_ref().unwrap();
    let before = state.game.save();
    app.frame(&mut c, state);
    assert!(c.placements.interface.is_some());
    assert!(c.placements.portrait.is_some());
    assert!(
        c.placements
            .instances
            .values()
            .any(|group| !group.is_empty())
    );
    assert!(c.vertices.iter().any(|v| v.uv[1] >= 2.));
    let png = gpu::board_png(&app, &c)?;
    if let Some(path) = std::env::var_os("MOON_UI_OUTPUT") {
        crate::recovery_file::write_new(std::path::Path::new(&path), &png)?;
    }
    let mut menu = gpu::board_canvas();
    app.configure_dock(&mut menu);
    let bottom = menu.h - 15.;
    assert!(app.dock_click(&mut menu, [20., bottom], MouseButton::Left)?);
    assert!(app.dock.menu);
    app.key(KeyCode::KeyO)?;
    assert_eq!(app.options, Some(0));
    let mut options = gpu::board_canvas();
    app.frame(&mut options, app.state.as_ref().unwrap());
    if let Some(dir) = std::env::var_os("MOON_MENU_OUTPUT") {
        crate::recovery_file::write_new(
            &std::path::Path::new(&dir).join("options.png"),
            &gpu::board_png(&app, &options)?,
        )?;
    }
    app.options_key(KeyCode::Escape)?;
    app.key(KeyCode::Escape)?;
    assert!(app.options.is_none() && !app.dock.menu && app.inputs.is_empty());
    app.key(KeyCode::F7)?;
    let field = app.save_dialog.as_mut().ok_or("missing Save As dialog")?;
    assert!(field.key(KeyCode::KeyA, Some("Aegean Harbor")).is_none());
    let mut saving = gpu::board_canvas();
    app.frame(&mut saving, app.state.as_ref().unwrap());
    app.cursor = [1155., 725.];
    assert!(!app.step_pressed(PhysicalSize::new(1200, 740)));
    if let Some(dir) = std::env::var_os("MOON_MENU_OUTPUT") {
        crate::recovery_file::write_new(
            &std::path::Path::new(&dir).join("save-as.png"),
            &gpu::board_png(&app, &saving)?,
        )?;
    }
    let size = PhysicalSize::new(1200, 740);
    app.cursor = [392., 499.];
    use winit::event::{DeviceId, ElementState, WindowEvent};
    assert!(app.save_event(
        &WindowEvent::MouseInput {
            device_id: DeviceId::dummy(),
            state: ElementState::Pressed,
            button: MouseButton::Left
        },
        size
    ));
    assert!(app.save_dialog.is_none());
    assert_eq!(app.state.as_ref().unwrap().game.save(), before);
    for size in [
        PhysicalSize::new(1200, 740),
        PhysicalSize::new(1920, 1080),
        PhysicalSize::new(960, 780),
        PhysicalSize::new(1024, 768),
        PhysicalSize::new(2560, 1080),
    ] {
        let canvas = Canvas::new(size.width, size.height);
        let cursor = |x: f32, bottom: f32| [x * canvas.scale, (canvas.h - bottom) * canvas.scale];
        let click = |app: &mut App, x, y| {
            app.cursor = cursor(x, y);
            app.click(size, MouseButton::Left)
        };
        app.cursor = cursor(canvas.w - 45., 15.);
        assert!(app.step_pressed(size));
        click(&mut app, canvas.w - 120., 15.)?;
        assert!(app.running);
        click(&mut app, 32., 15.)?;
        assert!(app.dock.menu && !app.running);
        app.cursor = cursor(canvas.w - 45., 15.);
        assert!(!app.step_pressed(size));
        app.key(KeyCode::Space)?;
        assert!(app.dock.menu);
        app.key(KeyCode::Escape)?;
        assert!(!app.dock.menu && app.running);
        click(&mut app, canvas.w - 120., 15.)?;
        assert!(!app.running);
        // On this start the first job is the vehicle command. The same
        // pending order must be issued by keyboard and mouse at every DPI.
        let selected = app.selected.clone();
        let portrait = if app.dock.map { 168. } else { 0. } + 64.;
        let focus = app.camera.focus;
        let following = app.camera.following;
        let inputs = app.inputs.clone();
        app.shift = true;
        click(&mut app, portrait, 120.)?;
        assert!(app.dock.portrait_stats);
        let mut stats = Canvas::new(size.width, size.height);
        app.frame(&mut stats, app.state.as_ref().unwrap());
        assert!(stats.placements.portrait.is_none());
        if size.width == 1200
            && let Some(dir) = std::env::var_os("MOON_MENU_OUTPUT")
        {
            crate::recovery_file::write_new(
                &std::path::Path::new(&dir).join("stats.png"),
                &gpu::board_png(&app, &stats)?,
            )?;
        }
        assert_eq!(app.selected, selected);
        assert_eq!(app.camera.focus, focus);
        assert_eq!(app.camera.following, following);
        assert_eq!(app.inputs, inputs);
        app.shift = false;
        click(&mut app, portrait, 120.)?;
        assert!(!app.dock.portrait_stats);
        assert_eq!(app.selected, selected);
        app.key(KeyCode::KeyB)?;
        let order = app.inputs.clone();
        assert!(!order.is_empty());
        app.key(KeyCode::Backspace)?;
        assert!(app.inputs.is_empty());
        click(&mut app, canvas.w - 435., 175.)?;
        assert_eq!(app.inputs, order);
        app.key(KeyCode::Backspace)?;
        assert!(app.inputs.is_empty());
        click(&mut app, 84., 116.)?;
        assert_eq!(app.selected, selected);
        let state = app.state.as_ref().unwrap();
        let land = state.game.world().land();
        assert!((app.camera.focus[0] - f32::from(land.width()) / 2.).abs() < 0.01);
        assert!((app.camera.focus[1] - f32::from(land.height()) / 2.).abs() < 0.01);
        click(&mut app, 200., 15.)?;
        assert!(!app.dock.panel);
        let on_board = |app: &App, x, y| {
            let (c, v, _) = app.pointer(size, app.state.as_ref().unwrap().game.world());
            v.on_board(&c, [x, canvas.h - y])
        };
        assert!(on_board(&app, 300., 110.));
        let compass = [canvas.w - 60., 56.];
        assert!(!on_board(&app, compass[0], canvas.h - compass[1]));
        assert!(on_board(&app, compass[0] - 43., canvas.h - compass[1]));
        let focus = app.camera.focus;
        app.cursor = compass.map(|v| v * canvas.scale);
        app.click(size, MouseButton::Right)?;
        app.click(size, MouseButton::Left)?;
        assert_eq!(app.camera.focus, focus);
        assert_eq!(app.selected, selected);
        assert!(app.inputs.is_empty());
        assert!(!on_board(&app, 84., 110.));
        click(&mut app, 118., 15.)?;
        assert!(on_board(&app, 84., 110.));
        click(&mut app, 200., 15.)?;
        assert!(!on_board(&app, 300., 110.));
        click(&mut app, 118., 15.)?;
        assert!(app.dock.panel && app.dock.map);
        app.key(KeyCode::Slash)?;
        assert!(
            app.pointer(size, app.state.as_ref().unwrap().game.world())
                .0
                .dock
                .is_none()
        );
        app.key(KeyCode::Slash)?;
        assert!(app.inputs.is_empty());
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
    }
    Ok(())
}

/// Draw a queued purchase and a mixed group with every scheme. Set
/// MOON_MENU_OUTPUT to a directory to look at the pictures.
#[test]
#[ignore = "installed assets and an offscreen GPU"]
fn installed_queue_and_group_panels_draw_in_every_scheme() -> Result<()> {
    let dir = std::env::var("MOON_WD")?;
    let data = crate::archive(dir.clone())?;
    let args = [
        "--window",
        "--mission",
        &dir,
        "aegeansea",
        "--placements",
        &dir,
        "--players",
        "4",
        "--seed",
        "12",
        "--yaw",
        "330",
    ];
    let mut app = with_assets(prepare(options::parse(
        "play".into(),
        args.into_iter().map(String::from),
    )?)?);
    let before = app.state.as_ref().unwrap().game.save();
    let factory = app.selected.clone();
    app.key(KeyCode::KeyB)?;
    assert_eq!(app.inputs.len(), 1);
    let state = app.state.as_ref().unwrap();
    let vehicles: std::collections::BTreeSet<_> = state
        .game
        .world()
        .units()
        .filter(|u| {
            u.player() == state.player && u.building().is_none() && u.layer() == app.camera.layer
        })
        .map(|u| u.id())
        .take(30)
        .collect();
    assert!(vehicles.len() > 1);
    for scheme in ["EDsolid", "UCSsolid", "LC"] {
        app.interface = Some(Arc::new(Interface::load(&data, scheme)?));
        for (name, selected) in [("queue", &factory), ("group", &vehicles)] {
            app.selected = selected.clone();
            let mut c = gpu::board_canvas();
            app.frame(&mut c, app.state.as_ref().unwrap());
            assert!(c.placements.interface.is_some());
            let png = gpu::board_png(&app, &c)?;
            if let Some(dir) = std::env::var_os("MOON_MENU_OUTPUT") {
                crate::recovery_file::write_new(
                    &std::path::Path::new(&dir).join(format!("{scheme}-{name}.png")),
                    &png,
                )?;
            }
        }
    }
    assert_eq!(app.state.as_ref().unwrap().game.save(), before);

    // An LC factory builds either vehicles or one courier. Its panel needs
    // the most room, with both products, repeat and a refund.
    app.inputs.clear();
    app.undo.clear();
    let state = app.state.as_mut().unwrap();
    state.player = crate::Player(2);
    let world = state.game.world();
    let mixed = world
        .units()
        .find(|u| {
            u.player() == state.player && u.is_factory() && world.courier_terms(u.id()).is_some()
        })
        .ok_or("missing LC factory")?;
    app.selected = [mixed.id()].into();
    app.camera.focus = [f32::from(mixed.pos().x), f32::from(mixed.pos().y)];
    app.headings = Default::default();
    app.interface = Some(Arc::new(Interface::load(&data, "LC")?));
    for (name, key) in [("vehicle", KeyCode::KeyB), ("repeat", KeyCode::KeyV)] {
        app.key(key)?;
        let mut c = gpu::board_canvas();
        app.frame(&mut c, app.state.as_ref().unwrap());
        let png = gpu::board_png(&app, &c)?;
        if let Some(dir) = std::env::var_os("MOON_MENU_OUTPUT") {
            crate::recovery_file::write_new(
                &std::path::Path::new(&dir).join(format!("LC-mixed-{name}.png")),
                &png,
            )?;
        }
    }
    Ok(())
}
