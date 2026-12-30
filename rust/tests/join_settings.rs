//! Exercise inspect-host and join --from-host against a real CLI lobby.
//! Only the host and the independent demo get the match parameters.
use moon2510::land::Land;
use moon2510::peer::Recovery;
use moon2510::replay::Replay;
use moon2510::session::{Session, TICKS_PER_TURN};
use moon2510::skirmish::start_match;
use moon2510::turns::{Host, MachineId, OrderNo, OrderSource};
use moon2510::world::{Player, World};
use std::fs::{self, File};
use std::net::SocketAddr;
use std::path::PathBuf;
use std::process::{Child, Command, Stdio};
use std::time::Duration;

const SEED: u64 = 0x8000_0001_0000_000b;
const TURNS: usize = 7;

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

struct Lobby {
    dir: PathBuf,
    map: &'static str,
    load: Option<&'static str>,
    polls: u32,
}

impl Drop for Lobby {
    fn drop(&mut self) {
        let _ = fs::remove_dir_all(&self.dir);
    }
}

impl Lobby {
    fn new(map: &'static str, load: Option<&'static str>) -> Self {
        let dir = std::env::temp_dir().join(format!(
            "moon-invite{map}-{}-{}",
            load.unwrap_or("fresh"),
            std::process::id()
        ));
        fs::create_dir(&dir).unwrap();
        Self {
            dir,
            map,
            load,
            polls: 3000,
        }
    }

    fn launch(&self, name: &'static str, args: &[&str]) -> Client {
        let file = |ext| File::create_new(self.dir.join(format!("{name}.{ext}"))).unwrap();
        let mut cmd = Command::new(env!("CARGO_BIN_EXE_moon2510"));
        cmd.current_dir(&self.dir)
            .stdin(Stdio::null())
            .stdout(file("out"))
            .stderr(file("log"))
            .args(args);
        if matches!(args[0], "host" | "demo") {
            cmd.args([self.map, "--turns", &TURNS.to_string()]);
            if let Some(file) = self.load {
                cmd.args(["--load", file]);
            } else {
                cmd.args(["--teams", "0,1,0,1", "--fog", "--seed", &SEED.to_string()]);
            }
        }
        if matches!(args[0], "host" | "join") {
            cmd.args(["--auto", "--autosave", &format!("{name}.resume")]);
        }
        if args[0] != "inspect-host" {
            cmd.args([
                "--trace",
                "--record",
                &format!("{name}.rec"),
                "--save",
                &format!("{name}.save"),
            ]);
        }
        Client {
            name,
            child: cmd.spawn().unwrap(),
        }
    }

    fn bytes(&self, name: &str, ext: &str) -> Vec<u8> {
        fs::read(self.dir.join(format!("{name}.{ext}"))).unwrap()
    }

    fn log(&self, name: &str) -> String {
        String::from_utf8_lossy(&self.bytes(name, "log")).into_owned()
    }

    // Bound the entire test, including a guest waiting for missing peers.
    fn pause(&mut self, name: &str) {
        assert!(
            self.polls > 0,
            "{name} timed out: {}",
            ["demo", "host", "first", "last"]
                .into_iter()
                .filter(|id| self.dir.join(format!("{id}.log")).exists())
                .map(|id| format!("{id}: {}", self.log(id)))
                .collect::<Vec<_>>()
                .join("\n")
        );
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

    fn wait_for(&mut self, host: &mut Client, message: &str) -> String {
        loop {
            let log = self.log(host.name);
            if log.contains(message) {
                return log;
            }
            assert!(host.child.try_wait().unwrap().is_none(), "{log}");
            self.pause(host.name);
        }
    }

    fn listen(&mut self) -> (Client, String) {
        let demo = self.launch("demo", &["demo"]);
        self.finish(demo, 0);
        let mut host = self.launch(
            "host",
            &["host", "127.0.0.1:0", "--bots", "1", "--host-slot", "2"],
        );
        let log = self.wait_for(&mut host, "Host slot 2. Open guest slots 0, 3");
        let addr: SocketAddr = log
            .lines()
            .find_map(|line| line.strip_prefix("Waiting for 2 peer(s) on "))
            .expect(&log)
            .parse()
            .unwrap();
        assert!(addr.ip().is_loopback() && addr.port() != 0);
        (host, addr.to_string())
    }

    fn unavailable(&mut self, name: &'static str, addr: &str, slot: &str) {
        self.refused(
            name,
            &["join", addr, "--from-host", "--slot", slot],
            &format!("Guest slot {slot} is not open"),
        );
    }

    fn refused(&mut self, name: &'static str, args: &[&str], expected: &str) {
        let client = self.launch(name, args);
        self.finish(client, 1);
        let log = self.log(name);
        assert!(log.contains(expected), "{log}");
        assert!(self.bytes(name, "out").is_empty());
        for ext in ["save", "rec", "resume", "resume.part"] {
            assert!(!self.dir.join(format!("{name}.{ext}")).exists());
        }
    }

    fn auto_join(&self, name: &'static str, addr: &str) -> Client {
        let mut args = vec!["join", addr, "--from-host"];
        if let Some(file) = self.load {
            args.extend(["--load", file]);
        }
        self.launch(name, &args)
    }

    fn complete(&mut self, host: Client, first: Client, addr: &str, land: Land) {
        let last = self.auto_join("last", addr);
        for client in [host, first, last] {
            self.finish(client, 0);
        }
        let recording = self.bytes("demo", "rec");
        let (mut game, mut replay) = Replay::open(land.clone(), recording.as_slice()).unwrap();
        let w = game.world();
        let start = w.tick();
        if let Some(file) = self.load {
            assert_eq!(game.save(), fs::read(self.dir.join(file)).unwrap());
            assert_eq!(start, TICKS_PER_TURN as u64);
        } else {
            assert_eq!(start, 0);
            assert_eq!(w.random_state(), (SEED ^ (SEED >> 32)) as u32);
        }
        assert_eq!(w.builder_skirmish(), self.map == "--builders");
        assert!(w.fog_enabled());
        for slot in 0..4 {
            assert_eq!(w.team(Player(slot)), Some(slot % 2));
        }
        for _ in 0..TURNS {
            assert!(replay.advance(&mut game).unwrap().is_some());
        }
        assert!(replay.advance(&mut game).unwrap().is_none());
        assert_eq!(game.world().tick(), start + (TURNS * TICKS_PER_TURN) as u64);
        assert_eq!(game.save(), self.bytes("demo", "save"));
        let trace = String::from_utf8(self.bytes("demo", "out")).unwrap();
        assert_eq!(trace.lines().count(), TURNS * TICKS_PER_TURN);
        let autosave = self.bytes("host", "resume");
        let recovery = Recovery::decode(land, &autosave).unwrap();
        assert_eq!(recovery.latest().save(), game.save());
        for name in ["host", "first", "last"] {
            assert_eq!(self.bytes(name, "out"), trace.as_bytes(), "{name} trace");
            assert_eq!(self.bytes(name, "save"), game.save(), "{name} save");
            assert_eq!(self.bytes(name, "rec"), recording, "{name} recording");
            assert_eq!(self.bytes(name, "resume"), autosave, "{name} autosave");
        }
    }
}

#[test]
fn inspect_leaves_the_first_seat_free_and_auto_join_skips_unavailable_slots() {
    let mut lobby = Lobby::new("--arena", None);
    let (mut host, addr) = lobby.listen();
    let inspect = lobby.launch("inspect", &["inspect-host", &addr]);
    lobby.finish(inspect, 0);
    let report = String::from_utf8(lobby.bytes("inspect", "out")).unwrap();
    assert!(report.to_ascii_lowercase().contains("arena"), "{report}");
    assert!(report.contains(&SEED.to_string()), "{report}");
    assert!(!report.contains("Saved tick"), "{report}");
    // The demo save is a valid Arena game, but this lobby starts fresh.
    lobby.refused(
        "unexpected",
        &["join", &addr, "--from-host", "--load", "demo.save"],
        "--load",
    );
    assert!(!lobby.log("host").contains("Accepted slot"));

    let first = lobby.auto_join("first", &addr);
    lobby.wait_for(&mut host, "Accepted slot 0");
    lobby.unavailable("claimed", &addr, "0");
    lobby.unavailable("bot", &addr, "1");
    lobby.complete(host, first, &addr, Land::arena());
    assert!(
        lobby
            .log("first")
            .lines()
            .any(|line| line == "Joined slot 0")
    );
    assert!(
        lobby
            .log("last")
            .lines()
            .any(|line| line == "Joined slot 3")
    );
}

#[test]
fn shared_save_preview_checks_the_checkpoint_before_claiming_a_slot() {
    let mut lobby = Lobby::new("--arena", Some("shared.save"));
    // The same map, seed, roster and tick can have different command histories.
    let checkpoint = |submit: bool| {
        let mut game = start_match(Land::arena(), 4, None, SEED)
            .unwrap()
            .with_teams(&[0, 1, 0, 1])
            .unwrap()
            .with_fog()
            .unwrap();
        let mut host = Host::new(4).unwrap();
        if submit {
            let mut source = OrderSource::new(MachineId(0), OrderNo(0)).unwrap();
            for cmd in moon2510::skirmish::bot(game.world(), Player(0)) {
                host.submit(source.issue(cmd).unwrap()).unwrap();
            }
        }
        game.advance(host.seal().unwrap()).unwrap();
        game.save()
    };
    let shared = checkpoint(true);
    let stale = checkpoint(false);
    assert_ne!(shared, stale);
    fs::write(lobby.dir.join("shared.save"), &shared).unwrap();
    fs::write(lobby.dir.join("stale.save"), &stale).unwrap();

    let (mut host, addr) = lobby.listen();
    let inspect = lobby.launch("inspect", &["inspect-host", &addr]);
    lobby.finish(inspect, 0);
    let report = String::from_utf8(lobby.bytes("inspect", "out")).unwrap();
    let saved_tick = format!("Saved tick  {TICKS_PER_TURN}");
    assert!(report.lines().any(|s| s == saved_tick), "{report}");
    assert!(
        !report.contains("Seed") && !report.contains("shared.save"),
        "{report}"
    );
    for expected in [
        "Map arena",
        &format!("Turns {TURNS}"),
        "Fog on",
        "P0 0 open",
        "P1 1 bot",
        "P2 0 host",
        "P3 1 open",
    ] {
        assert!(
            report
                .lines()
                .any(|s| s.split_whitespace().eq(expected.split_whitespace())),
            "{report}"
        );
    }

    lobby.refused("missing", &["join", &addr, "--from-host"], "--load");
    lobby.refused(
        "mismatch",
        &["join", &addr, "--load", "stale.save", "--from-host"],
        "Starting state differs",
    );
    assert!(!lobby.log("host").contains("Accepted slot"));
    let first = lobby.auto_join("first", &addr);
    lobby.wait_for(&mut host, "Accepted slot 0");
    lobby.complete(host, first, &addr, Land::arena());
    for (name, slot) in [("first", 0), ("last", 3)] {
        assert!(
            lobby
                .log(name)
                .lines()
                .any(|s| s == format!("Joined slot {slot}"))
        );
    }
    assert_eq!(lobby.bytes("shared", "save"), shared);
    assert_eq!(lobby.bytes("stale", "save"), stale);
}

#[test]
fn sparse_shared_save_keeps_manual_admission_and_exact_state_checks() {
    let mut lobby = Lobby::new("--arena", Some("sparse.save"));
    // Machine 1 has no player. The host reserves its empty input stream
    // for a bot, retaining all four sequence counters through the restart.
    let land = Land::arena();
    let roster = start_match(land.clone(), 4, None, SEED).unwrap();
    let mut world = World::new(land.clone(), SEED);
    for unit in roster
        .world()
        .units()
        .filter(|u| u.is_factory() && u.player() != Player(1))
    {
        world.spawn_factory(unit.player(), unit.pos()).unwrap();
    }
    let mut game = Session::new(world, 4).unwrap();
    game.advance(Host::new(4).unwrap().seal().unwrap()).unwrap();
    let checkpoint = game.save();
    fs::write(lobby.dir.join("sparse.save"), &checkpoint).unwrap();
    let (host, addr) = lobby.listen();
    lobby.refused(
        "automatic",
        &["join", &addr, "--from-host", "--load", "sparse.save"],
        "does not offer a skirmish settings preview",
    );
    lobby.refused(
        "stale",
        &[
            "join",
            &addr,
            "--arena",
            "--host-slot",
            "2",
            "--slot",
            "0",
            "--load",
            "demo.save",
        ],
        "different starting state or map",
    );
    assert!(!lobby.log("host").contains("Accepted slot"));
    let manual = |name, slot| {
        lobby.launch(
            name,
            &[
                "join",
                &addr,
                "--arena",
                "--host-slot",
                "2",
                "--slot",
                slot,
                "--load",
                "sparse.save",
                "--turns",
                &TURNS.to_string(),
            ],
        )
    };
    let first = manual("first", "0");
    let last = manual("last", "3");
    for client in [host, first, last] {
        lobby.finish(client, 0);
    }
    let expected = lobby.bytes("demo", "save");
    let resumed = Session::restore(land, &expected).unwrap();
    assert_eq!(resumed.next_sequences().len(), 4);
    assert_eq!(resumed.next_sequences()[1], OrderNo(0));
    assert!(resumed.next_sequences()[3].0 > 0);
    for side in ["host", "first", "last"] {
        assert_eq!(lobby.bytes(side, "save"), expected);
        assert_eq!(lobby.bytes(side, "rec"), lobby.bytes("demo", "rec"));
    }
    assert_eq!(lobby.bytes("sparse", "save"), checkpoint);
}

#[test]
fn basin_guests_adopt_builder_rules_and_can_choose_a_later_open_slot() {
    let mut lobby = Lobby::new("--builders", None);
    let (mut host, addr) = lobby.listen();
    let first = lobby.launch("first", &["join", &addr, "--from-host", "--slot", "3"]);
    lobby.wait_for(&mut host, "Accepted slot 3");
    lobby.complete(host, first, &addr, Land::basin());
    assert!(!lobby.log("first").contains("Joined slot"));
    assert!(
        lobby
            .log("last")
            .lines()
            .any(|line| line == "Joined slot 0")
    );
}
