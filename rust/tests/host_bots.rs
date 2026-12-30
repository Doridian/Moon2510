//! Two CLI peers and two host-controlled slots share the same four-player
//! commands, including after the original guest takes over as host.
use moon2510::land::Land;
use moon2510::peer::{Lobby, Recovery, SkirmishMap};
use moon2510::replay::Replay;
use moon2510::session::TICKS_PER_TURN;
use moon2510::skirmish;
use moon2510::turns::MachineId;
use moon2510::world::Player;
use std::fs::{self, File};
use std::net::{SocketAddr, TcpListener};
use std::path::PathBuf;
use std::process::{Child, Command, Stdio};
use std::time::{Duration, Instant};

#[path = "support/native.rs"]
mod native;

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
            .args([
                "--trace",
                "--save",
                &format!("{name}.save"),
                "--record",
                &format!("{name}.rec"),
            ]);
        if !args.contains(&"--from-host") {
            cmd.args(["--arena", "--turns", &turns.to_string()]);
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

    fn pair(
        &mut self,
        label: &str,
        host: &str,
        guest: &str,
        turns: usize,
        recover: Option<[&str; 2]>,
    ) {
        let server = format!("{label}-{host}");
        let client = format!("{label}-{guest}");
        let mut host_args = vec!["host", "127.0.0.1:0", "--bots", "1,3", "--host-slot", host];
        if let Some([host_save, _]) = recover {
            host_args.extend(["--recover", host_save]);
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
        if let Some([_, guest_save]) = recover {
            join_args.extend(["--recover", guest_save]);
        }
        let joining = self.launch(&client, turns, &join_args);
        self.finish(&server, owner, 0);
        self.finish(&client, joining, 0);
        if let Some(inputs) = recover {
            let local = inputs.map(|file| {
                let bytes = fs::read(self.dir.join(file)).unwrap();
                Recovery::decode(Land::arena(), &bytes)
                    .unwrap()
                    .latest()
                    .world()
                    .tick()
            });
            let tick = local[0].min(local[1]);
            for (name, start) in [&server, &client].into_iter().zip(local) {
                let log = self.log(name);
                assert!(
                    log.contains(&format!(
                        "Reconnected at tick {tick}, local recovery file was at tick {start}"
                    )),
                    "{log}"
                );
                assert_eq!(log.contains("Rolled back"), start > tick, "{log}");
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
#[expect(clippy::disallowed_methods, reason = "Inject a fixed transport clock")]
fn from_host_rejects_a_changed_bot_mask_before_claiming_an_open_seat() {
    // Use one listener so the CLI sees the same endpoint throughout. Serve
    // its query before a restart and its join after P15 switches to human.
    // Losing the high bit or falling back to a regular join would admit P2.
    let game = skirmish::start_match(Land::arena(), 16, None, 12).unwrap();
    let opening = || {
        Lobby::new(MachineId(0), &game)
            .unwrap()
            .with_settings(SkirmishMap::Arena, 12, 7)
            .unwrap()
    };
    let mut old = opening().with_bots(&[MachineId(15)]).unwrap();
    let mut current = opening();
    let listener = TcpListener::bind(("127.0.0.1", 0)).unwrap();
    listener.set_nonblocking(true).unwrap();
    let addr = listener.local_addr().unwrap().to_string();
    let mut m = Match::new("stale");
    m.polls = 600;
    let mut guest = m.launch("stale", 7, &["join", &addr, "--from-host", "--slot", "2"]);
    let now = Instant::now();
    let mut connections = 0;
    let error = loop {
        match listener.accept() {
            Ok((stream, _)) => {
                match connections {
                    0 => old.enqueue(stream, now).unwrap(),
                    1 => current.enqueue(stream, now).unwrap(),
                    _ => panic!("unexpected extra connection"),
                }
                connections += 1;
            }
            Err(e) if e.kind() == std::io::ErrorKind::WouldBlock => {}
            Err(e) => panic!("accept failed: {e}"),
        }
        assert!(old.poll(now).is_empty());
        if let Some(result) = current.poll(now).pop() {
            break result.unwrap_err();
        }
        assert!(guest.0.try_wait().unwrap().is_none(), "{}", m.log("stale"));
        m.pause("stale");
    };
    assert!(error.to_string().contains("bot slots"), "{error}");
    assert!(current.open_slots().any(|slot| slot == MachineId(2)));
    m.finish("stale", guest, 1);
    let log = m.log("stale");
    assert!(log.contains("Refresh host settings"), "{log}");
    assert!(m.read("stale", "trace").is_empty());
    for ext in ["save", "rec", "resume", "resume.part"] {
        assert!(!m.dir.join(format!("stale.{ext}")).exists());
    }
}

#[test]
fn ordinary_guest_rehosts_bot_slots_without_changing_the_four_player_match() {
    let mut m = Match::new("handoff");
    let demo = m.launch("demo", FIRST + SECOND, &["demo"]);
    m.finish("demo", demo, 0);
    m.pair("first", "0", "2", FIRST, None);
    m.pair(
        "last",
        "2",
        "0",
        SECOND,
        Some(["first-2.resume", "first-0.resume"]),
    );
    verify(&m, FIRST);
}

fn verify(m: &Match, first: usize) {
    // Each recording has its own opening checkpoint. Verify both against
    // the uninterrupted demo, comparing the order and world hash every tick.
    let tape = m.read("demo", "rec");
    let (mut expected, mut full) = Replay::open(Land::arena(), tape.as_slice()).unwrap();
    let mut trace = Vec::new();
    for (name, limit) in [("first-0", first), ("last-2", SECOND)] {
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
            assert_eq!(game.next_sequences(), expected.next_sequences());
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

// Leave the reader at the first turn after the checkpoint, so the command
// bytes can be compared even though the two replay headers differ.
fn remaining_turns(mut tape: &[u8], tick: u64) -> &[u8] {
    {
        let (mut game, mut replay) = Replay::open(Land::arena(), &mut tape).unwrap();
        replay.advance_to(&mut game, tick).unwrap();
    }
    tape
}

#[test]
fn bot_rollback_interchange() {
    // All four factories can order again on the turn that must be reissued.
    let first = usize::from(moon2510::world::BUILD_TICKS) / TICKS_PER_TURN;
    let mut m = Match::new("rollback");
    let demo = m.launch("demo", first + SECOND, &["demo"]);
    m.finish("demo", demo, 0);
    m.pair("first", "0", "2", first, None);
    m.pair(
        "ahead",
        "0",
        "2",
        1,
        Some(["first-0.resume", "first-2.resume"]),
    );
    let lagged = m.read("first-0", "resume");
    let ahead = m.read("ahead-2", "resume");

    // Model a final acknowledgement reaching only the future host. Keep
    // the two native inputs separate even in a two-platform run.
    let builds = native::native_outputs();
    let inputs = if let Some(paths) = &builds {
        let [old, new, _] = native::roles(paths);
        let guest = fs::read(old.join("bot-lagged.resume")).unwrap();
        let host = fs::read(new.join("bot-ahead.resume")).unwrap();
        assert_eq!(guest, lagged);
        assert_eq!(host, ahead);
        fs::write(m.dir.join("guest.resume"), guest).unwrap();
        fs::write(m.dir.join("host.resume"), host).unwrap();
        ["host.resume", "guest.resume"]
    } else {
        ["ahead-2.resume", "first-0.resume"]
    };
    m.pair("last", "2", "0", SECOND, Some(inputs));
    verify(&m, first);

    let recording = m.read("last-2", "rec");
    let saved = m.read("last-2", "save");
    let (mut game, mut resumed) = Replay::open(Land::arena(), recording.as_slice()).unwrap();
    let tick = game.world().tick();
    assert_eq!(
        remaining_turns(&recording, tick),
        remaining_turns(&m.read("demo", "rec"), tick)
    );
    let previous = game.next_sequences().to_vec();
    let repeated = resumed.advance(&mut game).unwrap().unwrap();
    let original = m.read("ahead-2", "rec");
    let (mut checkpoint, mut turn) = Replay::open(Land::arena(), original.as_slice()).unwrap();
    assert_eq!(turn.advance(&mut checkpoint).unwrap(), Some(repeated));
    assert!(turn.advance(&mut checkpoint).unwrap().is_none());
    assert_eq!(
        game.save(),
        Recovery::decode(Land::arena(), &ahead)
            .unwrap()
            .latest()
            .save()
    );
    for (slot, before) in previous.iter().enumerate() {
        assert!(
            game.next_sequences()[slot] > *before,
            "no orders from slot {slot}"
        );
    }
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let dir = PathBuf::from(dir);
        fs::write(dir.join("bot-lagged.resume"), lagged).unwrap();
        fs::write(dir.join("bot-ahead.resume"), ahead).unwrap();
        fs::write(dir.join("bot-rollback.rec"), &recording).unwrap();
        fs::write(dir.join("bot-rollback.save"), &saved).unwrap();
    }
    if let Some(paths) = &builds {
        let [_, _, reference] = native::roles(paths);
        assert_eq!(
            recording,
            fs::read(reference.join("bot-rollback.rec")).unwrap()
        );
        assert_eq!(
            saved,
            fs::read(reference.join("bot-rollback.save")).unwrap()
        );
    }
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
