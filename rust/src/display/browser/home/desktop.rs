//! Opt-in native lifecycle check. Winit must start on the main thread on
//! macOS, so a libtest worker cannot exercise the real window handoff.
use super::{Home, Picker, Preferences, Screen};
use crate::{
    Result,
    display::{browser::Browser, *},
};

pub(crate) fn check_menu(dir: String) -> Result<()> {
    let mut check = Check {
        dir: Some(dir),
        result: None,
    };
    EventLoop::new()?.run_app(&mut check)?;
    check.result.ok_or("window did not resume")?
}

struct Check {
    dir: Option<String>,
    result: Option<Result<()>>,
}

impl ApplicationHandler for Check {
    fn resumed(&mut self, events: &ActiveEventLoop) {
        if let Some(dir) = self.dir.take() {
            self.result = Some(round_trip(events, dir));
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
    let size = window.inner_size();
    let mut c = Canvas::new(size.width, size.height);
    renderer.set_menu_model(browser.menu.model())?;
    browser.menu.draw(&mut c);
    require_frame(renderer, &c)
}

fn round_trip(events: &ActiveEventLoop, dir: String) -> Result<()> {
    use KeyCode::{Enter, Escape, KeyS};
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
    let start = browser.menu.key(Enter).ok_or("missing launch action")?;
    let ready = browser.menu.apply(start).ok_or("cannot start local game")?;
    if ready.state.game.save() != opening {
        return Err("setup and match differ".into());
    }
    browser.launch(ready)?;
    let app = browser.app.as_mut().ok_or("missing skirmish")?;
    if app.window.as_ref().map(|w| w.id()) != Some(window.id()) {
        return Err("window changed during launch".into());
    }
    let size = window.inner_size();
    let mut c = Canvas::new(size.width, size.height);
    app.frame(&mut c, app.state.as_ref().ok_or("missing game state")?);
    if c.dock.is_none() || c.placements.instances.values().all(Vec::is_empty) {
        return Err("missing 3D scene or dock".into());
    }
    app.pointer_style.update(events, &window, &c);
    require_frame(app.gpu.as_mut().ok_or("missing game surface")?, &c)?;
    app.ask_leave();
    app.leave_key(Enter);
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
    eprintln!(
        "Native window presented home, player, setup, 3D match, setup and home. Opening preserved."
    );
    Ok(())
}
