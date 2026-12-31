//! A guest needs the host's starting state even when its local map has a
//! different name and the first map with matching terrain is a decoy.
//! On recovery, the checkpoint supplies the units and only terrain matters.
use moon2510::archive::Archive;
use moon2510::peer::Recovery;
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
    fn new(case: &str) -> Self {
        let dir = std::env::temp_dir().join(format!("moon-find-map-{case}-{}", std::process::id()));
        fs::create_dir(&dir).unwrap();
        let game = Self { dir, polls: 3000 };
        for (folder, mut bytes) in [
            ("host", maps::archive(true)),
            ("guest", maps::archive(false)),
            ("wrong", maps::decoy_only()),
            ("flat", maps::archive(true)),
        ] {
            // Raise the first height after the LND3 header so substituting
            // built-in flat land would fail verification on both peers.
            if folder != "flat" {
                assert_eq!(&bytes[8..12], b"LD\0\x03");
                bytes[8 + 24] += 1;
            }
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
        if matches!(args[0], "host" | "demo")
            && !args.contains(&"--recover")
            && !args.contains(&"--load")
        {
            cmd.args([
                "--mission",
                "host",
                "HostField",
                "--fog",
                "--teams",
                "5,2",
                "--seed",
                "12",
            ]);
        }
        if matches!(args[0], "host" | "join") {
            cmd.args(["--auto", "--autosave", &format!("{name}.resume")]);
        }
        if args[0] != "replay" {
            cmd.args(["--record", &format!("{name}.rec")]);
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

    fn listen(&mut self, name: &'static str, args: &[&str], slot: u8) -> (Client, String) {
        let mut host = self.launch(name, args);
        let ready = format!("Host slot {slot}. Open guest slots {}", 1 - slot);
        loop {
            let log = self.log(name);
            if log.contains(&ready) {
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
            self.pause(name);
        }
    }

    fn replay(&mut self, name: &'static str, recording: &str, reference: &str) {
        let client = self.launch(name, &["replay", recording, "--mission", "guest", "ZLocal"]);
        self.finish(client, 0);
        for ext in ["trace", "save"] {
            assert_eq!(
                self.read(name, ext),
                self.read(reference, ext),
                "{name} {ext}"
            );
        }
    }

    fn recover(&mut self, bundle: &str, local: &Session) {
        // Slot zero takes over using just ADecoy, which failed as a fresh
        // opening. Slot one still has HostField under another local name.
        let (host, addr) = self.listen(
            "rehost",
            &[
                "host",
                "127.0.0.1:0",
                "--recover",
                bundle,
                "--browse",
                "wrong",
                "--turns",
                "5",
            ],
            0,
        );
        let join = |folder| {
            [
                "join",
                addr.as_str(),
                "--slot",
                "1",
                "--recover",
                "host.resume",
                "--browse",
                folder,
                "--turns",
                "5",
            ]
        };
        // An identical mission name and starts on different terrain must
        // fail before occupying the sole guest slot or opening outputs.
        let rejected = self.launch("mismatch", &join("flat"));
        self.finish(rejected, 1);
        let log = self.log("mismatch");
        assert!(log.contains("No skirmish map with terrain"), "{log}");
        assert!(self.read("mismatch", "trace").is_empty());
        for ext in ["save", "rec", "resume"] {
            assert!(!self.dir.join(format!("mismatch.{ext}")).exists());
        }
        assert!(!self.log("rehost").contains("Accepted slot"));
        let guest = self.launch("rejoin", &join("host"));
        self.finish(guest, 0);
        self.finish(host, 0);
        for ext in ["trace", "save", "rec", "resume"] {
            assert_eq!(self.read("rehost", ext), self.read("rejoin", ext), "{ext}");
        }
        let land = local.world().land().clone();
        let tape = self.read("rehost", "rec");
        let (initial, _) = Replay::open(land.clone(), tape.as_slice()).unwrap();
        assert_eq!(initial.save(), self.read("guest", "save"));
        let end = Recovery::decode(land, &self.read("rehost", "resume")).unwrap();
        assert_eq!(end.latest().save(), self.read("rehost", "save"));
        self.replay("resumed", "rehost.rec", "rehost");

        let demo = self.launch("full", &["demo", "--turns", "12"]);
        self.finish(demo, 0);
        let mut trace = self.read("host", "trace");
        trace.extend(self.read("rehost", "trace"));
        assert_eq!(
            trace.split_inclusive(|&b| b == b'\n').count(),
            12 * TICKS_PER_TURN
        );
        assert_eq!(trace, self.read("full", "trace"));
        assert_eq!(self.read("rehost", "save"), self.read("full", "save"));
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
fn saved_join_from_host_matches_installed_and_loose_terrain() {
    let installed = ["--mission", "host", "HostField"];
    let loose = ["--land", "local map.lnd"];
    for (case, host_map, guest_map, wrong_map, terrain_error) in [
        (
            "installed-host",
            installed.as_slice(),
            loose.as_slice(),
            ["--land", "flat.lnd"].as_slice(),
            "save belongs to a different map",
        ),
        (
            "loose-host",
            loose.as_slice(),
            // This catalogue has the correct terrain and different starts.
            ["--browse", "wrong"].as_slice(),
            ["--browse", "flat"].as_slice(),
            "No skirmish map with terrain",
        ),
        (
            "pinned-guest",
            loose.as_slice(),
            ["--mission", "guest", "ADecoy"].as_slice(),
            ["--mission", "flat", "HostField"].as_slice(),
            "save belongs to a different map",
        ),
    ] {
        let mut game = Match::new(case);
        let mut land = maps::land();
        fs::write(game.dir.join("flat.lnd"), &land).unwrap();
        land[24] += 1; // Same raised corner as the installed fixture.
        fs::write(game.dir.join("local map.lnd"), land).unwrap();

        // Both saves have identical terrain, teams, fog, seed and tick.
        // The decoy's different starts must still fail the full state check.
        let data = Archive::open(&game.dir.join("guest")).unwrap();
        let checkpoint = |member| {
            let mut session = opening(&data, member);
            let turn = moon2510::turns::Host::new(2).unwrap().seal().unwrap();
            session.advance(turn).unwrap();
            session.save()
        };
        let saved = checkpoint("ZLocal");
        fs::write(game.dir.join("host-input.save"), &saved).unwrap();
        fs::write(game.dir.join("guest-input.save"), &saved).unwrap();
        fs::write(game.dir.join("decoy.save"), checkpoint("ADecoy")).unwrap();
        let mut args = vec![
            "host",
            "127.0.0.1:0",
            "--load",
            "host-input.save",
            "--turns",
            "3",
        ];
        args.extend_from_slice(host_map);
        let (host, addr) = game.listen("host", &args, 0);
        let join = |game: &Match, name, file: &str, map: &[&str]| {
            let mut args = vec!["join", &addr, "--from-host", "--load", file];
            args.extend_from_slice(map);
            game.launch(name, &args)
        };
        for (name, file, map, error) in [
            ("terrain", "guest-input.save", wrong_map, terrain_error),
            ("state", "decoy.save", guest_map, "Starting state differs"),
        ] {
            let rejected = join(&game, name, file, map);
            game.finish(rejected, 1);
            let log = game.log(name);
            assert!(log.contains(error), "{log}");
            assert!(game.read(name, "trace").is_empty());
            for ext in ["save", "rec", "resume"] {
                assert!(!game.dir.join(format!("{name}.{ext}")).exists());
            }
            assert!(!game.log("host").contains("Accepted slot"));
        }
        let guest = join(&game, "guest", "guest-input.save", guest_map);
        game.finish(guest, 0);
        game.finish(host, 0);
        for ext in ["trace", "save", "rec", "resume"] {
            assert_eq!(
                game.read("host", ext),
                game.read("guest", ext),
                "{case} {ext}"
            );
        }
        assert_eq!(
            game.read("guest", "trace")
                .split_inclusive(|&b| b == b'\n')
                .count(),
            3 * TICKS_PER_TURN
        );
        let (initial, _) = Replay::open(
            data.mission("ZLocal").unwrap().1,
            game.read("guest", "rec").as_slice(),
        )
        .unwrap();
        assert_eq!(initial.save(), saved);
    }
}

#[test]
fn interchange_find_map_skips_a_matching_terrain_with_different_starts() {
    let mut game = Match::new("fresh");
    let (host, addr) = game.listen(
        "host",
        &["host", "127.0.0.1:0", "--host-slot", "1", "--turns", "7"],
        1,
    );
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
    assert!(!game.dir.join("wrong.resume").exists());
    assert!(!game.log("host").contains("Accepted slot"));

    let guest = game.launch(
        "guest",
        &["join", &addr, "--from-host", "--browse", "guest"],
    );
    game.finish(guest, 0);
    game.finish(host, 0);
    for ext in ["trace", "save", "rec", "resume"] {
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
    game.replay("local", "host.rec", "guest");

    let builds = native::native_outputs();
    let resume = game.read("guest", "resume");
    let bundle = if let Some(paths) = &builds {
        let [_, checkpoint, _] = native::roles(paths);
        let foreign = fs::read(checkpoint.join("find-map.resume")).unwrap();
        assert_eq!(foreign, resume);
        fs::write(game.dir.join("foreign.resume"), foreign).unwrap();
        "foreign.resume"
    } else {
        "guest.resume"
    };
    game.recover(bundle, &local);

    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let dir = PathBuf::from(dir);
        fs::write(dir.join("find-map.rec"), &recording).unwrap();
        fs::write(dir.join("find-map.save"), &save).unwrap();
        fs::write(dir.join("find-map.trace"), &trace).unwrap();
        fs::write(dir.join("find-map.resume"), &resume).unwrap();
        for ext in ["rec", "save", "trace"] {
            fs::write(
                dir.join(format!("find-map-recovered.{ext}")),
                game.read("rehost", ext),
            )
            .unwrap();
        }
    }
    if let Some(paths) = builds {
        let [source, checkpoint, reference] = native::roles(&paths);
        let input = fs::read(source.join("find-map.rec")).unwrap();
        assert_eq!(input, recording);
        assert_eq!(fs::read(checkpoint.join("find-map.save")).unwrap(), save);
        assert_eq!(fs::read(reference.join("find-map.trace")).unwrap(), trace);
        fs::write(game.dir.join("foreign.rec"), input).unwrap();
        game.replay("foreign", "foreign.rec", "guest");
        let recovered = fs::read(source.join("find-map-recovered.rec")).unwrap();
        assert_eq!(recovered, game.read("rehost", "rec"));
        for ext in ["save", "trace"] {
            let expected = fs::read(reference.join(format!("find-map-recovered.{ext}"))).unwrap();
            assert_eq!(expected, game.read("rehost", ext), "{ext}");
        }
        fs::write(game.dir.join("foreign-resumed.rec"), recovered).unwrap();
        game.replay("foreign-resumed", "foreign-resumed.rec", "rehost");
    }
}
