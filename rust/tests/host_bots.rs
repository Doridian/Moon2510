//! Two CLI peers and two host-controlled slots share the same four-player
//! commands, including after the original guest takes over as host.
use moon2510::land::Land;
use moon2510::peer::Recovery;
use moon2510::replay::Replay;
use moon2510::session::TICKS_PER_TURN;
use moon2510::world::Player;
use std::fs::{self, File};
use std::net::{SocketAddr, TcpListener};
use std::path::PathBuf;
use std::process::{Child, Command, Stdio};
use std::time::Duration;

const FIRST: usize = 3;
const SECOND: usize = 9;

struct Client(Child);

impl Drop for Client {
    fn drop(&mut self) {
        let _ = self.0.kill();
        let _ = self.0.wait();
    }
}

struct Match {
    dir: PathBuf,
    polls: u32,
}

impl Drop for Match {
    fn drop(&mut self) {
        let _ = fs::remove_dir_all(&self.dir);
    }
}

impl Match {
    fn new(case: &str) -> Self {
        let dir =
            std::env::temp_dir().join(format!("moon-host-bots-{case}-{}", std::process::id()));
        fs::create_dir(&dir).unwrap();
        Self { dir, polls: 3000 }
    }

    fn read(&self, name: &str, ext: &str) -> Vec<u8> {
        fs::read(self.dir.join(format!("{name}.{ext}"))).unwrap()
    }

    fn log(&self, name: &str) -> String {
        String::from_utf8_lossy(&self.read(name, "log")).into_owned()
    }

    fn launch(&self, name: &str, turns: usize, args: &[&str]) -> Client {
        // Files let both peers emit traces concurrently without filling pipes.
        let output = |ext| File::create_new(self.dir.join(format!("{name}.{ext}"))).unwrap();
        let mut cmd = Command::new(env!("CARGO_BIN_EXE_moon2510"));
        cmd.current_dir(&self.dir)
            .stdin(Stdio::null())
            .stdout(output("trace"))
            .stderr(output("log"))
            .args(args)
            .args(["--arena", "--trace", "--turns", &turns.to_string()])
            .args([
                "--save",
                &format!("{name}.save"),
                "--record",
                &format!("{name}.rec"),
            ]);
        if !args.contains(&"--recover") {
            cmd.args([
                "--players",
                "4",
                "--teams",
                "0,1,0,1",
                "--seed",
                "12",
                "--fog",
            ]);
        }
        if args[0] != "demo" {
            cmd.args(["--auto", "--autosave", &format!("{name}.resume")]);
        }
        Client(cmd.spawn().unwrap())
    }

    // Share one bounded wait budget across listener startup and all children.
    fn pause(&mut self, name: &str) {
        assert!(self.polls > 0, "{name} timed out: {}", self.log(name));
        self.polls -= 1;
        std::thread::sleep(Duration::from_millis(10));
    }

    fn finish(&mut self, name: &str, mut client: Client, code: i32) {
        loop {
            if let Some(status) = client.0.try_wait().unwrap() {
                assert_eq!(status.code(), Some(code), "{name}: {}", self.log(name));
                return;
            }
            self.pause(name);
        }
    }

    fn pair(&mut self, label: &str, host: &str, guest: &str, turns: usize, recover: bool) {
        let server = format!("{label}-{host}");
        let client = format!("{label}-{guest}");
        let mut host_args = vec!["host", "127.0.0.1:0", "--bots", "1,3", "--host-slot", host];
        let host_save = format!("first-{host}.resume");
        if recover {
            host_args.extend(["--recover", &host_save]);
        }
        let mut owner = self.launch(&server, turns, &host_args);
        let address = loop {
            let log = self.log(&server);
            if let Some((line, _)) = log.split_once('\n') {
                let addr = line
                    .trim()
                    .strip_prefix("Waiting for 1 peer(s) on ")
                    .expect(&log);
                let bound = addr.parse::<SocketAddr>().unwrap();
                assert!(bound.ip().is_loopback() && bound.port() != 0);
                break addr.to_owned();
            }
            assert!(owner.0.try_wait().unwrap().is_none(), "{log}");
            self.pause(&server);
        };
        let mut join_args = vec!["join", &address, "--slot", guest, "--host-slot", host];
        let guest_save = format!("first-{guest}.resume");
        if recover {
            join_args.extend(["--recover", &guest_save]);
        }
        let joining = self.launch(&client, turns, &join_args);
        self.finish(&server, owner, 0);
        self.finish(&client, joining, 0);
        if recover {
            for name in [&server, &client] {
                let log = self.log(name);
                let tick = FIRST * TICKS_PER_TURN;
                assert!(
                    log.contains(&format!("Reconnected at tick {tick},")),
                    "{log}"
                );
            }
        }
        for ext in ["trace", "rec", "save", "resume"] {
            assert!(
                self.read(&server, ext) == self.read(&client, ext),
                "{label} peers disagree on {ext}"
            );
        }
    }
}

#[test]
fn ordinary_guest_rehosts_bot_slots_without_changing_the_four_player_match() {
    let mut m = Match::new("handoff");
    let demo = m.launch("demo", FIRST + SECOND, &["demo"]);
    m.finish("demo", demo, 0);
    m.pair("first", "0", "2", FIRST, false);
    m.pair("last", "2", "0", SECOND, true);

    // Each recording has its own opening checkpoint. Verify both against
    // the uninterrupted demo, comparing the order and world hash every tick.
    let tape = m.read("demo", "rec");
    let (mut expected, mut full) = Replay::open(Land::arena(), tape.as_slice()).unwrap();
    let mut trace = Vec::new();
    for (name, limit) in [("first-0", FIRST), ("last-2", SECOND)] {
        let tape = m.read(name, "rec");
        let (mut game, mut leg) = Replay::open(Land::arena(), tape.as_slice()).unwrap();
        assert_eq!(game.save(), expected.save());
        assert!(game.world().fog_enabled());
        assert_eq!(game.next_sequences().len(), 4);
        for slot in 0..4 {
            assert_eq!(game.world().team(Player(slot)), Some(slot % 2));
        }
        let mut turns = 0;
        while let Some(ticks) = leg.advance(&mut game).unwrap() {
            assert_eq!(full.advance(&mut expected).unwrap(), Some(ticks));
            turns += 1;
        }
        assert_eq!(turns, limit);
        let save = expected.save();
        assert_eq!(game.save(), save);
        assert_eq!(m.read(name, "save"), save);
        let bundle = Recovery::decode(Land::arena(), &m.read(name, "resume")).unwrap();
        assert_eq!(bundle.latest().save(), save);
        let reported = m.read(name, "trace");
        assert_eq!(
            reported.split_inclusive(|&b| b == b'\n').count(),
            turns * TICKS_PER_TURN
        );
        trace.extend(reported);
    }
    assert!(full.advance(&mut expected).unwrap().is_none());
    assert!(expected.next_sequences().iter().all(|seq| seq.0 > 0));
    assert_eq!(expected.save(), m.read("demo", "save"));
    assert_eq!(trace, m.read("demo", "trace"));
}

#[test]
fn invalid_bot_slots_fail_before_binding_or_creating_match_outputs() {
    let mut m = Match::new("invalid");
    // An attempted bind would produce an unrelated address-in-use error.
    let occupied = TcpListener::bind(("127.0.0.1", 0)).unwrap();
    let address = occupied.local_addr().unwrap().to_string();
    for (name, bots, diagnostic) in [
        ("own", "0", "invalid bot slot"),
        ("outside", "4", "invalid bot slot"),
        ("no-guest", "1,2,3", "at least one network guest"),
    ] {
        let client = m.launch(name, 1, &["host", &address, "--bots", bots]);
        m.finish(name, client, 1);
        let log = m.log(name);
        assert!(
            log.contains(diagnostic) && !log.contains("Waiting for"),
            "{log}"
        );
        assert!(m.read(name, "trace").is_empty());
        for ext in ["save", "rec", "resume", "resume.part"] {
            assert!(!m.dir.join(format!("{name}.{ext}")).exists());
        }
    }
}
