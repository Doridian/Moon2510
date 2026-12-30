//! A four-slot arena match resumes under another host, with alliances
//! carried by the checkpoint and recording.
use moon2510::land::Land;
use moon2510::session::{Session, TICKS_PER_TURN};
use moon2510::world::Player;
use std::cell::Cell;
use std::fs::{self, File};
use std::net::SocketAddr;
use std::path::PathBuf;
use std::process::{Child, Command, Stdio};
use std::time::Duration;

#[path = "support/native.rs"]
mod native;

const OPENING: [&str; 5] = ["--seed", "12", "--teams", "0,1,0,1", "--fog"];
const PREFIX: usize = 2;
const TURNS: usize = 62;

struct Client {
    name: String,
    child: Child,
}

impl Drop for Client {
    fn drop(&mut self) {
        let _ = self.child.kill();
        let _ = self.child.wait();
    }
}

struct Match {
    dir: PathBuf,
    polls: Cell<u32>,
}

impl Drop for Match {
    fn drop(&mut self) {
        let _ = fs::remove_dir_all(&self.dir);
    }
}

impl Match {
    fn new() -> Self {
        let dir = std::env::temp_dir().join(format!("moon-teams-{}", std::process::id()));
        fs::create_dir(&dir).unwrap();
        Self {
            dir,
            polls: Cell::new(3000),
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
            .args(["--arena", "--trace", "--save", &format!("{name}.save")]);
        if args[0] != "replay" {
            cmd.args(["--record", &format!("{name}.rec")]);
        }
        Client {
            name: name.to_owned(),
            child: cmd.spawn().unwrap(),
        }
    }

    fn read(&self, name: &str, ext: &str) -> Vec<u8> {
        fs::read(self.dir.join(format!("{name}.{ext}"))).unwrap()
    }

    fn log(&self, name: &str) -> String {
        String::from_utf8_lossy(&self.read(name, "log")).into_owned()
    }

    // One bounded wait budget covers startup, rejected joins and all turns.
    fn pause(&self, name: &str) {
        let left = self.polls.get();
        assert!(left > 0, "{name} timed out: {}", self.log(name));
        self.polls.set(left - 1);
        std::thread::sleep(Duration::from_millis(10));
    }

    fn finish(&self, mut client: Client, code: i32) {
        while client.child.try_wait().unwrap().is_none() {
            self.pause(&client.name);
        }
        let status = client.child.wait().unwrap();
        assert_eq!(
            status.code(),
            Some(code),
            "{}: {}",
            client.name,
            self.log(&client.name)
        );
    }

    fn leg(&self, name: &str, host: usize, turns: usize) {
        let start = |slot: usize, addr: &str| {
            let player = slot.to_string();
            let owner = host.to_string();
            let limit = turns.to_string();
            let load = format!("first-{slot}.save");
            let mut args = if slot == host {
                vec!["host", addr]
            } else {
                vec!["join", addr, "--slot", &player]
            };
            args.extend(["--auto", "--host-slot", &owner, "--turns", &limit]);
            if name == "first" {
                args.extend(OPENING);
            } else {
                args.extend(["--load", &load]);
            }
            self.launch(&format!("{name}-{slot}"), &args)
        };
        let mut server = start(host, "127.0.0.1:0");
        let addr = loop {
            let log = self.log(&server.name);
            if let Some((line, _)) = log.split_once('\n') {
                let address = line
                    .trim()
                    .strip_prefix("Waiting for 3 peer(s) on ")
                    .expect(&log);
                assert!(address.parse::<SocketAddr>().unwrap().ip().is_loopback());
                break address.to_owned();
            }
            assert!(server.child.try_wait().unwrap().is_none(), "{log}");
            self.pause(&server.name);
        };

        if name == "first" {
            // Identical seed, fog, slot count and map. Only the alliances differ.
            let wrong = self.launch(
                "wrong",
                &[
                    "join", &addr, "--slot", "1", "--auto", "--seed", "12", "--teams", "0,1,1,0",
                    "--fog",
                ],
            );
            self.finish(wrong, 1);
            let log = self.log("wrong");
            assert!(log.contains("different starting state or map"), "{log}");
        }
        let mut peers = vec![server];
        for slot in (0..4).rev().filter(|&slot| slot != host) {
            peers.push(start(slot, &addr));
        }
        for peer in peers {
            self.finish(peer, 0);
        }

        let source = format!("{name}-{host}");
        let replay = format!("{name}-replay");
        self.finish(
            self.launch(&replay, &["replay", &format!("{source}.rec")]),
            0,
        );
        for ext in ["trace", "save", "rec"] {
            let expected = self.read(&source, ext);
            for slot in 0..4 {
                assert_eq!(
                    self.read(&format!("{name}-{slot}"), ext),
                    expected,
                    "{name} slot {slot} {ext}"
                );
            }
            if ext != "rec" {
                assert_eq!(self.read(&replay, ext), expected, "{name} replay {ext}");
            }
        }
    }
}

#[test]
fn team_skirmish_interchange_after_a_host_change() {
    let m = Match::new();
    for (name, turns) in [("demo", TURNS), ("prefix", PREFIX)] {
        let limit = turns.to_string();
        let mut args = vec!["demo", "--turns", &limit];
        args.extend(OPENING);
        m.finish(m.launch(name, &args), 0);
    }
    m.leg("first", 0, PREFIX);
    for ext in ["trace", "save", "rec"] {
        assert_eq!(m.read("first-0", ext), m.read("prefix", ext), "{ext}");
    }
    let checkpoint = Session::restore(Land::arena(), &m.read("first-0", "save")).unwrap();
    assert_eq!(checkpoint.next_sequences().len(), 4);
    let w = checkpoint.world();
    assert_eq!(w.tick(), (PREFIX * TICKS_PER_TURN) as u64);
    assert!(w.fog_enabled());
    assert_eq!(w.winning_team(), None);
    for slot in 0..4 {
        assert_eq!(w.team(Player(slot)), Some(slot % 2));
    }

    // Resume each slot from a different build where possible. The new
    // host keeps its locally generated state as an independent reference.
    let native = native::native_outputs();
    if let Some(paths) = &native {
        for (slot, dir) in native::roles(paths).into_iter().enumerate() {
            let bytes = fs::read(dir.join("teams-mid.save")).unwrap();
            assert_eq!(bytes, m.read("first-3", "save"));
            fs::write(m.dir.join(format!("first-{slot}.save")), bytes).unwrap();
        }
    }
    m.leg("last", 3, TURNS - PREFIX);
    let mut trace = m.read("first-0", "trace");
    let resumed = m.read("last-3", "trace");
    assert!(!resumed.is_empty());
    trace.extend(resumed);
    assert_eq!(trace, m.read("demo", "trace"));
    let save = m.read("last-3", "save");
    assert_eq!(save, m.read("demo", "save"));
    // Only the winning turn reveals private economies. The same terminal
    // rows must appear on both hosts, all guests and the verified replay.
    let report = |name: &str| {
        m.log(name)
            .split_once("Skirmish results\n")
            .map(|(_, rows)| rows.to_owned())
    };
    let summary = report("demo").expect("expected completed team game");
    assert_eq!(summary.lines().count(), 5);
    assert_eq!(report("prefix"), None);
    assert_eq!(report("first-replay"), None);
    assert_eq!(report("last-replay").as_ref(), Some(&summary));
    for slot in 0..4 {
        assert_eq!(report(&format!("first-{slot}")), None);
        assert_eq!(report(&format!("last-{slot}")).as_ref(), Some(&summary));
    }
    let outputs = [
        ("teams.results", summary.into_bytes()),
        ("teams-mid.save", m.read("first-3", "save")),
        ("teams.save", m.read("last-3", "save")),
        ("teams.rec", m.read("last-3", "rec")),
        ("teams.trace", trace),
    ];
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        for (file, bytes) in &outputs {
            fs::write(PathBuf::from(&dir).join(file), bytes).unwrap();
        }
    }
    if let Some(paths) = native {
        for dir in paths {
            for (file, bytes) in &outputs {
                assert!(
                    fs::read(dir.join(file)).unwrap() == *bytes,
                    "mismatch in {} {file}",
                    dir.display()
                );
            }
        }
    }
    let game = Session::restore(Land::arena(), &save).unwrap();
    let mut survivors = game.world().units().map(|u| u.player().0 % 2);
    let winner = survivors
        .next()
        .filter(|&team| survivors.all(|t| t == team));
    assert_eq!(game.world().winning_team(), winner);
    if winner.is_some() {
        assert!(game.finished());
    }
}
