//! Opt-in native lifecycle check. Winit must start on the main thread on
//! macOS, so a libtest worker cannot exercise the real window handoff.
use super::{Home, Picker, Preferences, Screen};
use crate::{
    Result,
    display::{browser::Browser, *},
};

mod network;

pub(crate) fn check_menu(dir: String, network: bool) -> Result<()> {
    let mut check = Check {
        dir: Some(dir),
        network,
        result: None,
    };
    let mut builder = EventLoop::builder();
    #[cfg(target_os = "linux")]
    {
        // winit's Wayland backend ignores with_visible(false). Presenting
        // either test frame would map the window onto the user's desktop.
        use winit::platform::x11::EventLoopBuilderExtX11;
        if std::env::var_os("DISPLAY").is_none_or(|value| value.is_empty()) {
            return Err("Hidden menu checks need X11, Xwayland or xvfb-run on Linux.".into());
        }
        builder.with_x11();
    }
    builder.build()?.run_app(&mut check)?;
    check.result.ok_or("window did not resume")?
}

struct Check {
    dir: Option<String>,
    network: bool,
    result: Option<Result<()>>,
}

impl ApplicationHandler for Check {
    fn resumed(&mut self, events: &ActiveEventLoop) {
        if let Some(dir) = self.dir.take() {
            self.result = Some(if self.network {
                network::run(events, dir)
            } else {
                round_trip(events, dir)
            });
        }
        events.exit();
    }
    fn window_event(&mut self, _: &ActiveEventLoop, _: WindowId, _: WindowEvent) {}
}

fn require_frame(gpu: &mut gpu::Gpu, canvas: &Canvas) -> Result<()> {
    if canvas.placements.interface.is_none() {
        return Err("installed interface not loaded".into());
    }
    if !gpu.draw(canvas)? {
        return Err("native surface unavailable or occluded".into());
    }
    Ok(())
}

fn page(browser: &mut Browser<Home>) -> Result<()> {
    let (window, renderer) = browser.view.as_mut().ok_or("missing menu surface")?;
    if window.is_visible() == Some(true) {
        return Err("menu check opened a visible window".into());
    }
    let size = window.inner_size();
    let mut c = Canvas::new(size.width, size.height);
    renderer.set_menu_model(browser.menu.model())?;
    browser.menu.draw(&mut c);
    require_frame(renderer, &c)
}

fn local_files() -> Result<BTreeSet<std::path::PathBuf>> {
    let mut files = BTreeSet::new();
    for entry in std::fs::read_dir(".")? {
        let path = entry?.path();
        if path.extension().is_some_and(|ext| {
            ["save", "resume", "rec", "profile", "part"]
                .iter()
                .any(|&kind| ext.eq_ignore_ascii_case(kind))
        }) {
            files.insert(path);
        }
    }
    Ok(files)
}

fn match_frame(
    events: &ActiveEventLoop,
    app: &mut App,
    window: &Window,
    opening: &[u8],
) -> Result<()> {
    let state = app.state.as_ref().ok_or("missing game state")?;
    if app.running || !app.inputs.is_empty() || state.game.save() != opening {
        return Err("menu input changed the paused match".into());
    }
    if window.is_visible() == Some(true) {
        return Err("match check opened a visible window".into());
    }
    #[cfg(feature = "sound")]
    if app.sound.is_some() {
        return Err("match check started audio".into());
    }
    let size = window.inner_size();
    let mut c = Canvas::new(size.width, size.height);
    app.frame(&mut c, state);
    if c.dock.is_none() || c.placements.instances.values().all(Vec::is_empty) {
        return Err("missing 3D scene or dock".into());
    }
    app.pointer_style.update(events, window, &c);
    require_frame(app.gpu.as_mut().ok_or("missing game surface")?, &c)
}

fn match_menu(
    events: &ActiveEventLoop,
    app: &mut App,
    window: &Window,
    opening: &[u8],
) -> Result<()> {
    match_frame(events, app, window, opening)?;
    let size = window.inner_size();
    let c = Canvas::new(size.width, size.height);
    let click = |app: &mut App, [x, y]: [f32; 2]| {
        let device_id = winit::event::DeviceId::dummy();
        app.window_event(
            events,
            window.id(),
            WindowEvent::CursorMoved {
                device_id,
                position: (f64::from(x * c.scale), f64::from(y * c.scale)).into(),
            },
        );
        for state in [ElementState::Pressed, ElementState::Released] {
            app.window_event(
                events,
                window.id(),
                WindowEvent::MouseInput {
                    device_id,
                    state,
                    button: MouseButton::Left,
                },
            );
        }
        match_frame(events, app, window, opening)
    };
    // Optional rows shift the commands. Check the real hit area before
    // dispatching a press so the check can never select Quick Save.
    let choose = |app: &mut App, key| -> Result<()> {
        if !app.dock.menu {
            return Err("expected an open match menu".into());
        }
        let mut probe = Canvas::new(size.width, size.height);
        for i in 0..16 {
            let point = [130., c.h - 59. - i as f32 * 34.];
            if app.menu(&mut probe, point) == Some(key) {
                return click(app, point);
            }
        }
        Err(format!("missing match menu command {key:?}").into())
    };
    let menu = [32., c.h - 16.];
    click(app, menu)?;
    choose(app, KeyCode::KeyO)?;
    if app.options.is_none() || app.dock.menu {
        return Err("could not open match options".into());
    }
    let rows = if cfg!(feature = "sound") { 9. } else { 8. };
    let option = |index: f32| {
        [
            c.w * 0.5 - 120.,
            c.h * 0.5 + 33. + (index - rows * 0.5) * 46.,
        ]
    };
    let map = app.dock.map;
    click(app, option(2.))?;
    if app.dock.map == map {
        return Err("minimap toggle did not change".into());
    }
    click(app, option(2.))?;
    click(app, option(rows - 1.))?;
    if app.options.is_some() || app.dock.map != map {
        return Err("could not restore options and return to menu".into());
    }
    choose(app, KeyCode::F7)?;
    if app.save_dialog.is_none() || app.dock.menu {
        return Err("missing named save dialog".into());
    }
    click(app, [c.w * 0.5 - 208., c.h * 0.5 + 129.])?;
    if app.save_dialog.is_some() || app.dock.menu || app.notice.is_some() {
        return Err("could not cancel named save".into());
    }
    click(app, menu)?;
    choose(app, KeyCode::End)?;
    if app.dock.leave != interface::Leave::Confirm {
        return Err("missing leave confirmation".into());
    }
    click(app, [c.w * 0.5 + 108., c.h * 0.5 + 43.])
}

fn hidden(events: &ActiveEventLoop, dir: String) -> Result<(Browser<Home>, Arc<Window>)> {
    let mut menu = Home::new(dir)?;
    // Do not depend on the last player's profile, start audio, or save.
    menu.name = "Window check".into();
    menu.prefs = Preferences::default();
    menu.theme(0);
    let attributes = Window::default_attributes()
        .with_visible(false)
        .with_active(false)
        .with_inner_size(PhysicalSize::new(1200, 740));
    let window = Arc::new(events.create_window(attributes)?);
    let renderer = gpu::Gpu::new(window.clone(), None, None)?;
    let mut browser = Browser {
        wheel: Default::default(),
        modifier: false,
        skin: None,
        menu,
        cursor: NO_CURSOR,
        cursor_size: None,
        view: Some((window.clone(), renderer)),
        app: None,
        error: None,
    };
    page(&mut browser)?;
    Ok((browser, window))
}

fn round_trip(events: &ActiveEventLoop, dir: String) -> Result<()> {
    use KeyCode::{Enter, Escape, KeyS};
    let files = local_files()?;
    let (mut browser, window) = hidden(events, dir)?;
    for key in [KeyS, Enter] {
        let action = browser.menu.key(key).ok_or("missing setup action")?;
        if browser.menu.apply(action).is_some() {
            return Err("unexpected launch".into());
        }
        page(&mut browser)?;
    }
    let Screen::Setup(setup) = &browser.menu.screen else {
        return Err("missing skirmish setup".into());
    };
    let opening = setup.preview_save();
    let show = browser
        .menu
        .key(KeyCode::KeyM)
        .ok_or("missing map action")?;
    if browser.menu.apply(show).is_some() || browser.menu.scroll(1).is_none() {
        return Err("expected a scrollable map list".into());
    }
    let device_id = winit::event::DeviceId::dummy();
    browser.input(
        events,
        WindowEvent::CursorMoved {
            device_id,
            position: winit::dpi::PhysicalPosition::new(16., 16.),
        },
    )?;
    browser.input(
        events,
        WindowEvent::MouseWheel {
            device_id,
            delta: MouseScrollDelta::LineDelta(0., -1.),
            phase: winit::event::TouchPhase::Moved,
        },
    )?;
    page(&mut browser)?;
    let cancel = browser.menu.key(Escape).ok_or("missing map cancel")?;
    if browser.menu.apply(cancel).is_some() || browser.menu.scroll(1).is_some() {
        return Err("map list did not close".into());
    }
    let start = browser.menu.key(Enter).ok_or("missing launch action")?;
    let ready = browser.menu.apply(start).ok_or("cannot start local game")?;
    if ready.state.game.save() != opening {
        return Err("setup and match differ".into());
    }
    if ready.sound.is_some() || ready.state.save.is_some() || ready.state.recording.is_some() {
        return Err("unexpected audio or output requested for window check".into());
    }
    browser.launch(ready)?;
    let app = browser.app.as_mut().ok_or("missing skirmish")?;
    if app.window.as_ref().map(|w| w.id()) != Some(window.id()) {
        return Err("window changed during launch".into());
    }
    match_menu(events, app, &window, &opening)?;
    browser.return_to_menu()?;
    let Screen::Setup(setup) = &browser.menu.screen else {
        return Err("lost setup after match".into());
    };
    if setup.preview_save() != opening {
        return Err("match changed rematch preview".into());
    }
    page(&mut browser)?;
    let back = browser.menu.key(Escape).ok_or("missing back action")?;
    browser.menu.apply(back);
    if !matches!(browser.menu.screen, Screen::Home) {
        return Err("could not return to home".into());
    }
    page(&mut browser)?;
    if local_files()? != files {
        return Err("window check changed local save or profile files".into());
    }
    eprintln!(
        "Native window presented home, player, setup, 3D match, options, save cancel, leave, setup and home. Opening preserved."
    );
    Ok(())
}
