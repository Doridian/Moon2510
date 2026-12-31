//! Show connection progress without moving the event loop onto a socket.
#[cfg(test)]
mod builders;
#[cfg(test)]
mod load;
#[cfg(test)]
mod loose;
mod panel;
#[cfg(test)]
mod reconnect;
use super::*;
use crate::{NetworkStatus, Prepared, Progress, Start, network_status::Monitor};
use std::sync::Mutex;

type Job = JoinHandle<std::result::Result<Prepared, String>>;

pub(super) struct Waiting {
    options: Option<Options>,
    input: Option<Start>,
    job: Option<Job>,
    monitor: Arc<Mutex<Monitor>>,
    shown: NetworkStatus,
    error: Option<String>,
}

impl Waiting {
    // Use the address reported by the active listener. The form can be
    // stale, and the initial "preparing" status has no bound socket yet.
    pub(super) fn invite(&self) -> Option<&str> {
        if self.error.is_some() || !self.shown.hosting || self.shown.open.as_ref()?.is_empty() {
            return None;
        }
        let address = self.shown.address.as_str();
        // Parsing drops an explicit %0 zone. Never copy a host-local scope.
        if address.contains('%') {
            return None;
        }
        let endpoint = address.parse::<std::net::SocketAddr>().ok()?;
        super::shareable(endpoint).then_some(address)
    }

    pub(super) fn copy_hit(&self, c: &Canvas, cursor: [f32; 2]) -> bool {
        self.invite().is_some() && panel::action_hit(c, cursor)
    }

    pub(super) fn refresh_hit(&self, c: &Canvas, cursor: [f32; 2]) -> bool {
        self.error.is_some() && !self.shown.hosting && panel::action_hit(c, cursor)
    }

    pub(super) fn draw_in_setup(&self, c: &mut Canvas, can_fetch: bool, notice: Option<&str>) {
        panel::draw(c, &self.shown, self.error.as_deref(), Some(can_fetch));
        if self.invite().is_some() {
            panel::action(c, "COPY INVITE", notice);
        }
    }

    pub(super) fn new(options: Options) -> Self {
        Self::from_setup(options, None)
    }

    pub(super) fn from_setup(options: Options, input: Option<Start>) -> Self {
        let address = match &options.mode {
            Mode::Host(a) | Mode::Join(a) => a.clone(),
            _ => unreachable!("network mode"),
        };
        let shown = NetworkStatus {
            address,
            hosting: matches!(options.mode, Mode::Host(_)),
            message: "Preparing match".into(),
            ..NetworkStatus::default()
        };
        let mut monitor = Monitor::default();
        monitor.status = shown.clone();
        Self {
            options: Some(options),
            input,
            job: None,
            monitor: Arc::new(Mutex::new(monitor)),
            shown,
            error: None,
        }
    }

    pub(super) fn refresh_status(&mut self) -> bool {
        if let Ok(monitor) = self.monitor.lock()
            && self.shown != monitor.status
        {
            self.shown.clone_from(&monitor.status);
            return true;
        }
        false
    }

    #[cfg(test)]
    pub(super) fn status(&self) -> NetworkStatus {
        self.monitor.lock().unwrap().status.clone()
    }

    // Start only once a window exists. A graphics initialization error
    // must not open a listener or claim a place on a remote host.
    pub(super) fn advance(&mut self) -> Result<Option<Prepared>> {
        if self.job.is_none()
            && let Some(mut options) = self.options.clone()
        {
            // The player can cancel even after the worker has connected.
            // Keep file creation on the accepting side of that boundary.
            options.autosave = None;
            options.record = None;
            let input = self.input.take();
            let progress = Progress(Some(Arc::downgrade(&self.monitor)));
            self.job = Some(
                std::thread::Builder::new()
                    .name("lobby".into())
                    .spawn(move || {
                        crate::prepare_observed(options, None, &progress, input)
                            .map_err(|e| e.to_string())
                    })?,
            );
            return Ok(None);
        }
        if self.job.as_ref().is_some_and(JoinHandle::is_finished) {
            let job = self.job.take().expect("finished connection");
            let options = self.options.take().expect("connection options");
            let mut ready = job.join().map_err(|_| "connection worker failed")??;
            // A path may have been claimed during the wait. Check all names
            // again before opening either file, still using create_new.
            crate::recovery_file::preflight(&options)?;
            ready.state.open_outputs(options.autosave, options.record)?;
            return Ok(Some(ready));
        }
        Ok(None)
    }

    // Record a failed admission on the same screen until the player
    // chooses how to proceed. The completed job must never be restarted.
    pub(super) fn poll_connection(&mut self) -> Option<Prepared> {
        if self.error.is_some() {
            return None;
        }
        match self.advance() {
            Ok(ready) => ready,
            Err(e) => {
                self.error = Some(e.to_string());
                None
            }
        }
    }
}

impl Picker for Waiting {
    type Input = ();
    const QUIT: () = ();

    fn key(&self, key: KeyCode) -> Option<()> {
        (key == KeyCode::Escape).then_some(())
    }

    fn click(&self, canvas: &Canvas, cursor: [f32; 2]) -> Option<()> {
        panel::cancel(canvas, cursor).then_some(())
    }

    fn draw(&self, canvas: &mut Canvas) {
        panel::draw(canvas, &self.shown, self.error.as_deref(), None);
    }

    fn apply(&mut self, (): ()) -> Option<Prepared> {
        None
    }

    fn failure(&self) -> Option<&str> {
        self.error.as_deref()
    }

    fn poll(&mut self, window: &Window, events: &ActiveEventLoop) -> Option<Prepared> {
        if self.error.is_some() {
            events.set_control_flow(ControlFlow::Wait);
            return None;
        }
        if let Some(ready) = self.poll_connection() {
            return Some(ready);
        }
        if self.refresh_status() || self.error.is_some() {
            window.request_redraw();
        }
        events.set_control_flow(ControlFlow::WaitUntil(
            presentation_time() + Duration::from_millis(50),
        ));
        None
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use moon2510::world::Command;

    fn start(address: &str, guest: Option<u8>) -> Waiting {
        let side = if guest.is_some() { "join" } else { "host" };
        let mut flags = format!("{address} --window --arena --teams 0,1,0 --host-slot 1 --fog");
        if let Some(id) = guest {
            flags.push_str(&format!(" --slot {id}"));
        }
        let options =
            crate::options::parse(side.into(), flags.split_whitespace().map(String::from)).unwrap();
        let mut screen = Waiting::new(options);
        assert!(screen.advance().unwrap().is_none());
        screen
    }

    fn until(f: impl Fn() -> bool) {
        for _ in 0..2000 {
            if f() {
                return;
            }
            std::thread::sleep(Duration::from_millis(5));
        }
        panic!("timed out waiting for lobby");
    }

    fn bound(host: &Waiting) -> String {
        until(|| host.monitor.lock().unwrap().status.open.as_deref() == Some(&[0, 2]));
        let state = &host.monitor.lock().unwrap().status;
        assert!(state.hosting);
        assert_eq!(state.teams, [Some(0), Some(1), Some(0)]);
        assert_eq!((state.local, state.host, state.tick), (1, 1, 0));
        assert_ne!(state.address, "127.0.0.1:0");
        state.address.clone()
    }

    // Join a CLI host via the same form actions as a human guest.
    fn join_from_setup(address: &str) -> Waiting {
        use KeyCode::*;
        let opts = crate::options::parse(
            "skirmish".into(),
            "--teams 0,1,0 --fog".split_whitespace().map(String::from),
        )
        .unwrap();
        let mut menu = setup::Setup::new(opts).unwrap();
        let mut press = |key| {
            let action = menu.key(key).unwrap();
            assert!(menu.apply(action).is_none());
        };
        for key in [KeyN, ArrowRight, Tab, Tab] {
            press(key);
        }
        let digits = [
            Digit0, Digit1, Digit2, Digit3, Digit4, Digit5, Digit6, Digit7, Digit8, Digit9,
        ];
        for byte in address.strip_prefix("127.0.0.1:").unwrap().bytes() {
            press(digits[usize::from(byte - b'0')]);
        }
        // Move the host to P1, then rotate the displaced guest from P0 to P2.
        for key in [Tab, ArrowRight, Tab, ArrowRight, Enter] {
            press(key);
        }
        let mut guest = menu.into_waiting().unwrap();
        assert!(guest.advance().unwrap().is_none());
        guest
    }

    #[test]
    fn waiting_guest_can_cancel_rejoin_and_play_a_turn() {
        let host = start("127.0.0.1:0", None);
        let address = bound(&host);
        let mut leaving = start(&address, Some(2));
        until(|| host.monitor.lock().unwrap().status.open.as_deref() == Some(&[0]));
        assert!(leaving.monitor.lock().unwrap().status.open.is_none());
        let job = leaving.job.take().unwrap();
        drop(leaving);
        until(|| job.is_finished());
        assert!(job.join().unwrap().is_err());
        assert_eq!(bound(&host), address);

        let peers = [start(&address, Some(0)), host, join_from_setup(&address)];
        let games = peers.map(|mut side| {
            until(|| side.job.as_ref().unwrap().is_finished());
            side.advance().unwrap().unwrap().state
        });
        let handles = games.map(|mut state| {
            std::thread::spawn(move || {
                let commands = if state.player.0 == 0 {
                    vec![Command::Give {
                        to: crate::Player(2),
                        amount: 100,
                    }]
                } else {
                    vec![]
                };
                state.advance(commands).unwrap();
                assert_eq!(state.game.world().credits(crate::Player(2)), 600);
                state.game.save()
            })
        });
        let [first, second, third] = handles.map(|handle| handle.join().unwrap());
        assert_eq!(first, second);
        assert_eq!(second, third);
    }

    #[test]
    fn waiting_duplicate_reports_the_conflict_and_leaves_original_slot_intact() {
        let host = start("127.0.0.1:0", None);
        let address = bound(&host);
        let original = start(&address, Some(2));
        until(|| host.monitor.lock().unwrap().status.open.as_deref() == Some(&[0]));
        let mut duplicate = start(&address, Some(2));
        until(|| duplicate.job.as_ref().unwrap().is_finished());
        let error = duplicate.advance().err().unwrap().to_string();
        assert!(error.contains("already occupied"), "{error}");
        assert_eq!(
            host.monitor.lock().unwrap().status.open.as_deref(),
            Some(&[0][..])
        );
        assert!(!original.job.as_ref().unwrap().is_finished());
        drop(host);
        until(|| original.job.as_ref().unwrap().is_finished());
    }

    #[test]
    fn waiting_copy_excludes_guests_failed_hosts_and_closed_or_wildcard_addresses() {
        let mut host = start("127.0.0.1:0", None);
        let address = bound(&host);
        assert_eq!(host.invite(), None);
        assert!(host.refresh_status());
        assert_eq!(host.invite(), Some(address.as_str()));
        host.error = Some("Connection failed".into());
        assert_eq!(host.invite(), None);
        host.error = None;
        host.shown.hosting = false;
        assert_eq!(host.invite(), None);
        host.shown.hosting = true;
        for invalid in ["0.0.0.0:2510", "127.0.0.1:0", "bad"] {
            host.shown.address = invalid.into();
            assert_eq!(host.invite(), None);
        }
        host.shown.address = address;
        host.shown.open = Some(vec![]);
        assert_eq!(host.invite(), None);
    }

    #[test]
    fn waiting_copy_accepts_only_shareable_numeric_listener_addresses() {
        let options = crate::options::parse(
            "host".into(),
            ["127.0.0.1:0", "--window", "--arena"]
                .into_iter()
                .map(String::from),
        )
        .unwrap();
        let mut host = Waiting::new(options);
        host.shown.open = Some(vec![1]);
        let canvas = Canvas::new(2400, 1480);
        let copy = [720., 1320.];
        for address in [
            "127.0.0.1:2510",
            "[::1]:2510",
            "[2001:db8:abcd:1234:5678:fedc:ba98:7654]:65535",
            "[2001:0db8:ffff:ffff:ffff:ffff:192.168.100.200]:65535",
        ] {
            host.shown.address = address.into();
            assert_eq!(host.invite(), Some(address));
            assert!(host.copy_hit(&canvas, copy), "{address}");
        }
        for address in [
            "0.0.0.0:2510",
            "224.0.0.1:2510",
            "255.255.255.255:2510",
            "[::]:2510",
            "[::ffff:0.0.0.0]:2510",
            "[::ffff:e000:1]:2510",
            "[::ffff:255.255.255.255]:2510",
            "[ff02::1]:2510",
            "[fe80::1%2]:2510",
            "[::1%0]:2510",
            "[::1]:0",
            "[::1]:65536",
            "::1:2510",
            "[::1]",
            "localhost:2510",
        ] {
            host.shown.address = address.into();
            assert_eq!(host.invite(), None, "{address}");
            assert!(!host.copy_hit(&canvas, copy), "{address}");
        }
    }

    #[test]
    fn waiting_host_can_cancel_without_admitting_anyone() {
        let mut host = start("127.0.0.1:0", None);
        let address = bound(&host);
        let job = host.job.take().unwrap();
        drop(host);
        until(|| job.is_finished());
        assert!(job.join().unwrap().is_err());
        let _rebound = std::net::TcpListener::bind(address).unwrap();
    }
}
