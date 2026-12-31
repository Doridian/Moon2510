//! Exercise both ends of a match without reading or writing the clipboard.
//! Every socket is local to this machine. Guest entry uses the same parser
//! as Paste and requires an explicit Fetch followed by a separate Join.
use super::*;
use crate::display::browser::setup::Setup;
use std::time::Duration;

struct Side {
    browser: Browser<Home>,
    window: Arc<Window>,
}

impl Side {
    fn new(events: &ActiveEventLoop, dir: String) -> Result<Self> {
        let (browser, window) = hidden(events, dir)?;
        let mut side = Self { browser, window };
        for key in [KeyCode::KeyM, KeyCode::Enter] {
            side.press(key)?;
            page(&mut side.browser)?;
        }
        Ok(side)
    }

    fn setup(&mut self) -> Result<&mut Setup> {
        match &mut self.browser.menu.screen {
            Screen::Setup(setup) => Ok(setup),
            _ => Err("missing network setup".into()),
        }
    }

    fn press(&mut self, key: KeyCode) -> Result<()> {
        let menu = &mut self.browser.menu;
        let action = menu
            .key(key)
            .ok_or_else(|| format!("missing network action {key:?}"))?;
        if menu.apply(action).is_some() {
            return Err("network action launched a local match".into());
        }
        Ok(())
    }

    fn poll(&mut self, events: &ActiveEventLoop) -> Result<bool> {
        if self.browser.app.is_some() {
            return Ok(true);
        }
        let Some(ready) = self.browser.menu.poll(&self.window, events) else {
            self.setup()?.check_progress()?;
            return Ok(false);
        };
        if ready.sound.is_some()
            || ready.state.save.is_some()
            || ready.state.recording.is_some()
            || ready.state.peer.is_none()
            || ready.state.auto
        {
            return Err("expected a manual peer without output files or audio".into());
        }
        self.browser.launch(ready)?;
        Ok(true)
    }

    fn app(&mut self) -> Result<&mut App> {
        let app = self.browser.app.as_mut().ok_or("missing network game")?;
        if app.window.as_ref().map(|w| w.id()) != Some(self.window.id()) {
            return Err("window changed during network launch".into());
        }
        Ok(app)
    }

    fn present(&mut self, events: &ActiveEventLoop, bytes: &[u8], seat: u8) -> Result<()> {
        let window = self.window.clone();
        let app = self.app()?;
        if app.state.as_ref().is_none_or(|s| s.player.0 != seat) {
            return Err(format!("expected seat {seat}").into());
        }
        match_frame(events, app, &window, bytes)
    }

    fn back(&mut self, opening: &[u8]) -> Result<()> {
        let app = self.app()?;
        app.ask_leave();
        app.leave_key(KeyCode::Enter);
        self.browser.return_to_menu()?;
        if self.setup()?.preview_save() != opening {
            return Err("network match changed the opening preview".into());
        }
        page(&mut self.browser)
    }
}

fn until<T>(stage: &str, mut poll: impl FnMut() -> Result<Option<T>>) -> Result<T> {
    let start = presentation_time();
    loop {
        if let Some(value) = poll()? {
            return Ok(value);
        }
        if start.elapsed() > Duration::from_secs(30) {
            return Err(format!("timed out during {stage}").into());
        }
        std::thread::sleep(Duration::from_millis(10));
    }
}

pub(super) fn run(events: &ActiveEventLoop, dir: String) -> Result<()> {
    let files = local_files()?;
    let mut host = Side::new(events, dir.clone())?;
    let mut guest = Side::new(events, dir)?;
    let opening = host.setup()?.preview_save();
    host.setup()?.check_host()?;
    let address = until("host admission", || {
        if host.poll(events)? {
            return Err("unexpected guest".into());
        }
        Ok(host.setup()?.check_progress()?.0.map(str::to_owned))
    })?;
    page(&mut host.browser)?;
    guest.setup()?.check_guest(&address)?;
    guest.press(KeyCode::KeyF)?;
    if !guest.setup()?.check_progress()?.1 {
        return Err("guest did not request settings".into());
    }
    until("guest preview", || {
        if guest.poll(events)? {
            return Err("preview started a match".into());
        }
        Ok((!guest.setup()?.check_progress()?.1).then_some(()))
    })?;
    if guest.setup()?.preview_save() != opening {
        return Err("guest preview differs from host".into());
    }
    page(&mut guest.browser)?;
    guest.press(KeyCode::Enter)?;
    page(&mut guest.browser)?;
    until("peer launch", || {
        let a = host.poll(events)?;
        let b = guest.poll(events)?;
        Ok((a && b).then_some(()))
    })?;
    host.present(events, &opening, 0)?;
    guest.present(events, &opening, 1)?;
    for side in [&mut host, &mut guest] {
        side.app()?.step_once()?;
    }
    for side in [&mut host, &mut guest] {
        let app = side.app()?;
        until("turn confirmation", || {
            Ok(app
                .exchange
                .as_ref()
                .ok_or("missing turn exchange")?
                .is_finished()
                .then_some(()))
        })?;
        app.finish_exchange()?;
        app.show_frame(TICKS_PER_TURN);
    }
    let game = &host.app()?.state.as_ref().ok_or("host disconnected")?.game;
    let tick = game.world().tick();
    let confirmed = game.save();
    if tick != TICKS_PER_TURN as u64 || opening == confirmed {
        return Err("turn did not advance".into());
    }
    host.present(events, &confirmed, 0)?;
    guest.present(events, &confirmed, 1)?;
    host.back(&opening)?;
    guest.back(&opening)?;
    if local_files()? != files {
        return Err("network check changed local files".into());
    }
    eprintln!(
        "Two native windows fetched, joined, matched through tick {tick} and returned to setup."
    );
    Ok(())
}
