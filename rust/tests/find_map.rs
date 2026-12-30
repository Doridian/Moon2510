//! A guest needs the host's starting state even when its local map has a
//! different name and the first map with matching terrain is a decoy.
use moon2510::archive::Archive;
use moon2510::replay::Replay;
use moon2510::session::{Session, TICKS_PER_TURN};
use moon2510::skirmish;
use moon2510::world::Pos;
use std::fs::{self, File};
use std::net::SocketAddr;
use std::path::PathBuf;
use std::process::{Child, Command, Stdio};
use std::time::Duration;

#[path = "support/skirmish_maps.rs"]
mod maps;
#[path = "support/native.rs"]
mod native;

struct Client {
    name: &'static str,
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
    polls: u32,
}

impl Drop for Match {
    fn drop(&mut self) {
        let _ = fs::remove_dir_all(&self.dir);
    }
}

impl Match {
    fn new() -> Self {
        let dir = std::env::temp_dir().join(format!("moon-find-map-{}", std::process::id()));
        fs::create_dir(&dir).unwrap();
        let game = Self { dir, polls: 3000 };
        for (folder, bytes) in [
            ("host", maps::archive(true)),
            ("guest", maps::archive(false)),
            ("wrong", maps::decoy_only()),
        ] {
            let path = game.dir.join(folder);
            fs::create_dir(&path).unwrap();
            fs::write(path.join("Maps.wd"), bytes).unwrap();
        }
        game
    }

    fn launch(&self, name: &'static str, args: &[&str]) -> Client {
        let output = |ext| File::create_new(self.dir.join(format!("{name}.{ext}"))).unwrap();
        let mut cmd = Command::new(env!("CARGO_BIN_EXE_moon2510"));
        cmd.current_dir(&self.dir)
            .stdin(Stdio::null())
            .stdout(output("trace"))
            .stderr(output("log"))
            .args(args)
            .args(["--trace", "--save", &format!("{name}.save")]);
        if args[0] != "replay" {
            cmd.args(["--auto", "--record", &format!("{name}.rec")]);
        }
        Client {
            name,
            child: cmd.spawn().unwrap(),
        }
    }

    fn read(&self, name: &str, ext: &str) -> Vec<u8> {
        fs::read(self.dir.join(format!("{name}.{ext}"))).unwrap()
    }

    fn log(&self, name: &str) -> String {
        String::from_utf8_lossy(&self.read(name, "log")).into_owned()
    }

    fn pause(&mut self, name: &str) {
        assert!(self.polls > 0, "{name} timed out: {}", self.log(name));
        self.polls -= 1;
        std::thread::sleep(Duration::from_millis(10));
    }

    fn finish(&mut self, mut client: Client, code: i32) {
        loop {
            if let Some(status) = client.child.try_wait().unwrap() {
                assert_eq!(
                    status.code(),
                    Some(code),
                    "{}: {}",
                    client.name,
                    self.log(client.name)
                );
                return;
            }
            self.pause(client.name);
        }
    }

    fn listen(&mut self) -> (Client, String) {
        let mut host = self.launch(
            "host",
            &[
                "host",
                "127.0.0.1:0",
                "--mission",
                "host",
                "HostField",
                "--fog",
                "--teams",
                "5,2",
                "--host-slot",
                "1",
                "--seed",
                "12",
                "--turns",
                "7",
            ],
        );
        loop {
            let log = self.log("host");
            if log.contains("Host slot 1. Open guest slots 0") {
                let addr: SocketAddr = log
                    .lines()
                    .find_map(|line| line.strip_prefix("Waiting for 1 peer(s) on "))
                    .expect(&log)
                    .parse()
                    .unwrap();
                assert!(addr.ip().is_loopback() && addr.port() != 0);
                return (host, addr.to_string());
            }
            assert!(host.child.try_wait().unwrap().is_none(), "{log}");
            self.pause("host");
        }
    }

    fn replay(&mut self, name: &'static str, recording: &str) {
        let client = self.launch(name, &["replay", recording, "--mission", "guest", "ZLocal"]);
        self.finish(client, 0);
        for ext in ["trace", "save"] {
            assert_eq!(
                self.read(name, ext),
                self.read("guest", ext),
                "{name} {ext}"
            );
        }
    }
}

fn opening(data: &Archive, name: &str) -> Session {
    let (mission, land) = data.mission(name).unwrap();
    let starts: Vec<_> = mission
        .starts()
        .iter()
        .map(|s| Pos { x: s.x, y: s.y })
        .collect();
    skirmish::start_match(land, 2, Some(&starts), 12)
        .unwrap()
        .with_teams(&[5, 2])
        .unwrap()
        .with_fog()
        .unwrap()
}

#[test]
fn interchange_find_map_skips_a_matching_terrain_with_different_starts() {
    let mut game = Match::new();
    let (host, addr) = game.listen();
    let wrong = game.launch(
        "wrong",
        &["join", &addr, "--from-host", "--browse", "wrong"],
    );
    game.finish(wrong, 1);
    let log = game.log("wrong");
    assert!(log.contains("Starting state differs"), "{log}");
    assert!(game.read("wrong", "trace").is_empty());
    assert!(!game.dir.join("wrong.save").exists());
    assert!(!game.dir.join("wrong.rec").exists());
    assert!(!game.log("host").contains("Accepted slot"));

    let guest = game.launch(
        "guest",
        &["join", &addr, "--from-host", "--browse", "guest"],
    );
    game.finish(guest, 0);
    game.finish(host, 0);
    for ext in ["trace", "save", "rec"] {
        assert_eq!(game.read("host", ext), game.read("guest", ext), "{ext}");
    }
    // A replay restores its opening from the tape. Independently verify
    // which local starts were used, even though both maps can play the tape.
    let data = Archive::open(&game.dir.join("guest")).unwrap();
    let decoy = opening(&data, "ADecoy");
    let local = opening(&data, "ZLocal");
    assert_eq!(local.world().land(), decoy.world().land());
    assert_ne!(local.save(), decoy.save());
    let recording = game.read("host", "rec");
    let (initial, _) = Replay::open(local.world().land().clone(), recording.as_slice()).unwrap();
    assert_eq!(initial.save(), local.save());
    let trace = game.read("host", "trace");
    assert_eq!(
        std::str::from_utf8(&trace).unwrap().lines().count(),
        7 * TICKS_PER_TURN
    );
    let save = game.read("host", "save");
    game.replay("local", "host.rec");

    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let dir = PathBuf::from(dir);
        fs::write(dir.join("find-map.rec"), &recording).unwrap();
        fs::write(dir.join("find-map.save"), &save).unwrap();
        fs::write(dir.join("find-map.trace"), &trace).unwrap();
    }
    if let Some(paths) = native::native_outputs() {
        let [source, checkpoint, reference] = native::roles(&paths);
        let input = fs::read(source.join("find-map.rec")).unwrap();
        assert_eq!(input, recording);
        assert_eq!(fs::read(checkpoint.join("find-map.save")).unwrap(), save);
        assert_eq!(fs::read(reference.join("find-map.trace")).unwrap(), trace);
        fs::write(game.dir.join("foreign.rec"), input).unwrap();
        game.replay("foreign", "foreign.rec");
    }
}
