//! Change hosts during construction, then verify the CLI's saves, recordings
//! and per-tick traces against the same three bots running offline.
use moon2510::land::Land;
use moon2510::session::{Session, TICKS_PER_TURN};
use std::cell::Cell;
use std::fs::{self, File};
use std::net::SocketAddr;
use std::path::PathBuf;
use std::process::{Child, Command, Stdio};
use std::time::Duration;

const PREFIX: usize = 3;
const TURNS: usize = 40;

struct Match {
    dir: PathBuf,
    polls_left: Cell<u32>,
}

// File output lets all peers write long traces concurrently, even with
// small pipe buffers. Kill and reap any children left by a failed assertion.
struct Client(Child);

impl Drop for Client {
    fn drop(&mut self) {
        let _ = self.0.kill();
        let _ = self.0.wait();
    }
}

impl Drop for Match {
    fn drop(&mut self) {
        let _ = fs::remove_dir_all(&self.dir);
    }
}

impl Match {
    fn new() -> Self {
        let dir = std::env::temp_dir().join(format!("moon-builders-{}", std::process::id()));
        fs::create_dir(&dir).unwrap();
        Self {
            dir,
            // All processes share a bounded wait, including host startup.
            polls_left: Cell::new(3000),
        }
    }

    fn launch(&self, name: &str, args: &[&str]) -> Client {
        let output = |ext| File::create_new(self.dir.join(format!("{name}.{ext}"))).unwrap();
        let mut cmd = Command::new(env!("CARGO_BIN_EXE_moon2510"));
        cmd.current_dir(&self.dir)
            .stdin(Stdio::null())
            .stdout(output("trace"))
            .stderr(output("log"))
            .args(args)
            .args(["--builders", "--trace", "--save", &format!("{name}.save")]);
        if args[0] != "replay" {
            cmd.args(["--record", &format!("{name}.rec")]);
            if !args.contains(&"--load") {
                cmd.args(["--players", "3", "--seed", "12", "--fog"]);
            }
        }
        Client(cmd.spawn().unwrap())
    }

    fn log(&self, name: &str) -> String {
        fs::read_to_string(self.dir.join(format!("{name}.log"))).unwrap()
    }

    fn poll(&self, name: &str, process: &mut Client) -> bool {
        if let Some(status) = process.0.try_wait().unwrap() {
            assert!(status.success(), "{name}: {status} {}", self.log(name));
            return true;
        }
        let left = self.polls_left.get();
        assert!(left > 0, "{name} timed out: {}", self.log(name));
        self.polls_left.set(left - 1);
        std::thread::sleep(Duration::from_millis(10));
        false
    }

    fn run(&self, name: &str, args: &[&str]) {
        let mut process = self.launch(name, args);
        while !self.poll(name, &mut process) {}
    }

    fn compare(&self, actual: &str, expected: &str, ext: &str) {
        let read = |name| fs::read(self.dir.join(format!("{name}.{ext}"))).unwrap();
        let (a, b) = (read(actual), read(expected));
        if a != b {
            let byte = a.iter().zip(&b).take_while(|(x, y)| x == y).count();
            panic!("{actual}.{ext} differs from {expected}.{ext} at byte {byte}");
        }
    }

    fn leg(&self, name: &str, host: usize, turns: usize) {
        let start = |slot: usize, addr: &str| {
            let id = slot.to_string();
            let host_id = host.to_string();
            let limit = turns.to_string();
            let checkpoint = format!("first-{slot}.save");
            let mut args = if slot == host {
                vec!["host", addr]
            } else {
                vec!["join", addr, "--slot", &id]
            };
            args.extend(["--host-slot", &host_id, "--auto", "--turns", &limit]);
            if name != "first" {
                args.extend(["--load", &checkpoint]);
            }
            self.launch(&format!("{name}-{slot}"), &args)
        };
        let mut server = start(host, "127.0.0.1:0");
        let label = format!("{name}-{host}");
        let addr = loop {
            let log = self.log(&label);
            if let Some((line, _)) = log.split_once('\n') {
                let address = line
                    .trim()
                    .strip_prefix("Waiting for 2 peer(s) on ")
                    .expect(&log);
                assert!(address.parse::<SocketAddr>().unwrap().ip().is_loopback());
                break address.to_owned();
            }
            assert!(
                !self.poll(&label, &mut server),
                "host exited before listening"
            );
        };
        let mut peers = vec![(host, server)];
        for slot in (0..3).rev().filter(|&slot| slot != host) {
            peers.push((slot, start(slot, &addr)));
        }
        while !peers.is_empty() {
            peers.retain_mut(|(slot, p)| !self.poll(&format!("{name}-{slot}"), p));
        }
        for slot in 0..3 {
            for ext in ["trace", "rec", "save"] {
                self.compare(&format!("{name}-{slot}"), name, ext);
            }
        }
        let replay = format!("{name}-replay");
        self.run(&replay, &["replay", &format!("{name}-{host}.rec")]);
        for ext in ["trace", "save"] {
            self.compare(&replay, name, ext);
        }
    }
}

#[test]
fn three_builders_handoff_in_fog() {
    let game = Match::new();
    game.run("full", &["demo", "--turns", &TURNS.to_string()]);
    game.run("first", &["demo", "--turns", &PREFIX.to_string()]);
    let remaining = TURNS - PREFIX;
    let limit = remaining.to_string();
    game.run("last", &["demo", "--load", "first.save", "--turns", &limit]);
    game.leg("first", 0, PREFIX);
    game.leg("last", 2, remaining);
    game.compare("last", "full", "save");

    let trace = |name| fs::read_to_string(game.dir.join(format!("{name}.trace"))).unwrap();
    let full = trace("full");
    let actual = trace("first-0") + &trace("last-2");
    assert_eq!(full.lines().count(), TURNS * TICKS_PER_TURN);
    assert_eq!(actual.lines().count(), full.lines().count());
    for (observed, expected) in actual.lines().zip(full.lines()) {
        assert_eq!(observed, expected);
    }

    let load =
        |name| Session::restore(Land::basin(), &fs::read(game.dir.join(name)).unwrap()).unwrap();
    let first = load("first-0.save");
    let start = first.world();
    assert!(start.fog_enabled());
    assert_eq!(start.tick(), (PREFIX * TICKS_PER_TURN) as u64);
    assert_eq!(
        start.units().filter(|u| u.construction().is_some()).count(),
        3
    );
    let last = load("last-2.save");
    let w = last.world();
    assert_eq!(w.players().count(), 3);
    for p in w.players() {
        assert!(w.income(p) > 0, "no delivery by {p:?}");
        assert!(
            w.units()
                .any(|u| u.player() == p && u.weapon_damage().is_some()),
            "no armed vehicle for {p:?}"
        );
    }
}
