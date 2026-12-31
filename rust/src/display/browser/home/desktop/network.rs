//! Exercise both ends of a match without reading or writing the clipboard.
//! Every socket is local to this machine. Guest entry uses the same parser
//! as Paste and requires an explicit Fetch followed by a separate Join.
use super::*;
use crate::display::browser::setup::Setup;
use moon2510::{turns::OrderNo, world::Player};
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
    let confirmed = first_turn(host.app()?, guest.app()?, &opening)?;
    host.present(events, &confirmed, 0)?;
    guest.present(events, &confirmed, 1)?;
    host.back(&opening)?;
    guest.back(&opening)?;
    if local_files()? != files {
        return Err("network check changed local files".into());
    }
    eprintln!(
        "Two native windows fetched, joined, matched through tick {TICKS_PER_TURN} with both orders and returned to setup."
    );
    Ok(())
}

// These standing orders are legal even if a starting roster lacks a
// particular unit. Distinct effects also catch a seat swap or an echo.
fn first_turn(host: &mut App, guest: &mut App, opening: &[u8]) -> Result<Vec<u8>> {
    host.key(KeyCode::KeyJ)?;
    guest.key(KeyCode::KeyU)?;
    if host.inputs != [Command::GuardIdle { enabled: true }]
        || guest.inputs != [Command::PauseProduction { paused: true }]
    {
        return Err("expected P0 to guard idle units and P1 to pause production".into());
    }
    host.step_once()?;
    guest.step_once()?;
    let confirmed = confirm(host)?;
    if confirmed == opening || confirmed != confirm(guest)? {
        return Err("peers did not advance to the same save".into());
    }
    Ok(confirmed)
}

fn confirm(app: &mut App) -> Result<Vec<u8>> {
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
    let state = app.state.as_ref().ok_or("peer disconnected")?;
    let world = state.game.world();
    if world.tick() != TICKS_PER_TURN as u64
        || state.game.next_sequences() != [OrderNo(1); 2]
        || !world.guard_idle(Player(0))
        || world.guard_idle(Player(1))
        || world.production_paused(Player(0))
        || !world.production_paused(Player(1))
    {
        return Err(format!("P{} did not confirm both first-turn orders", state.player.0).into());
    }
    Ok(state.game.save())
}

#[cfg(test)]
fn first_turn_without_windows(flags: &[&str]) -> Result<Vec<u8>> {
    let setup = || -> Result<Setup> {
        let mut menu = Setup::new(crate::options::parse(
            "skirmish".into(),
            flags.iter().copied().map(String::from),
        )?)?;
        assert!(
            menu.apply(crate::display::browser::setup::Action::Network)
                .is_none()
        );
        Ok(menu)
    };
    let mut host = setup()?;
    let mut guest = setup()?;
    let opening = host.preview_save();
    assert!(guest.preview_save() == opening);
    host.check_host()?;
    let mut host = host.into_waiting().ok_or("missing host admission")?;
    let address = until("host admission", || {
        assert!(host.advance()?.is_none());
        host.refresh_status();
        Ok(host.invite().map(str::to_owned))
    })?;
    guest.check_guest(&address)?;
    let join = guest.key(KeyCode::Enter).ok_or("missing Join action")?;
    assert!(guest.apply(join).is_none());
    let mut guest = guest.into_waiting().ok_or("missing guest admission")?;
    let mut guest = App::new(until("guest launch", || guest.advance())?.state);
    let mut host = App::new(until("host launch", || host.advance())?.state);
    for (app, player) in [(&host, Player(0)), (&guest, Player(1))] {
        let state = app.state.as_ref().ok_or("missing opening")?;
        assert_eq!(state.player, player);
        assert_eq!(state.game.next_sequences(), [OrderNo(0); 2]);
        assert!(state.peer.is_some() && state.game.save() == opening);
        assert!(state.save.is_none() && state.recording.is_none());
    }
    let confirmed = first_turn(&mut host, &mut guest, &opening)?;
    for app in [&host, &guest] {
        assert!(app.inputs.is_empty() && app.undo.is_empty() && app.exchange.is_none());
    }
    Ok(confirmed)
}

#[test]
fn arena_network_first_turn_matches_an_independent_local_turn() -> Result<()> {
    use moon2510::{
        land::Land,
        session::Session,
        skirmish,
        turns::{MachineId, OrderSource, Turn, TurnNo},
    };

    let confirmed = first_turn_without_windows(&["--arena", "--seed", "12", "--fog"])?;
    // Two matching peers could still agree on the wrong turn. Apply the
    // expected orders directly, outside the display and TCP code.
    let mut reference = skirmish::start(Land::arena(), None, 12)?.with_fog()?;
    let mut host = OrderSource::new(MachineId(0), OrderNo(0))?;
    let mut guest = OrderSource::new(MachineId(1), OrderNo(0))?;
    reference.advance(Turn {
        number: TurnNo(0),
        orders: vec![
            host.issue(Command::GuardIdle { enabled: true })?,
            guest.issue(Command::PauseProduction { paused: true })?,
        ],
    })?;
    assert_eq!(confirmed, reference.save());
    let restored = Session::restore(Land::arena(), &confirmed)?;
    assert_eq!(restored.next_turn(), TurnNo(1));
    assert_eq!(restored.next_sequences(), [OrderNo(1); 2]);
    assert_eq!(restored.save(), confirmed);
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_network_first_turn_confirms_both_seats_without_windows() -> Result<()> {
    let dir = std::env::var("MOON_WD")?;
    first_turn_without_windows(&["--browse", &dir, "--placements", &dir])?;
    Ok(())
}
