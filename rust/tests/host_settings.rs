//! Query a listening CLI host between ordinary joins, before the first turn.
use moon2510::land::Land;
use moon2510::peer::{HostSettings, SkirmishMap, query_settings};
use moon2510::session::{Session, TICKS_PER_TURN, terrain_id};
use moon2510::skirmish::start_match;
use std::fs::{self, File};
use std::io;
use std::net::{SocketAddr, TcpStream};
use std::path::PathBuf;
use std::process::{Child, Command, Stdio};
use std::time::Duration;

const SEED: u64 = (1 << 32) + 11;
const TURNS: u32 = 3;

fn opening(seed: u64) -> Session {
    start_match(Land::arena(), 4, None, seed)
        .unwrap()
        .with_teams(&[0, 1, 0, 1])
        .unwrap()
        .with_fog()
        .unwrap()
}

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
    polls: u32,
}

impl Drop for Lobby {
    fn drop(&mut self) {
        let _ = fs::remove_dir_all(&self.dir);
    }
}

impl Lobby {
    fn new(case: &str) -> Self {
        let dir = std::env::temp_dir().join(format!("moon-settings-{case}-{}", std::process::id()));
        fs::create_dir(&dir).unwrap();
        Self { dir, polls: 3000 }
    }

    fn launch(&self, name: &'static str, args: &[&str], seed: Option<u64>) -> Client {
        let mut cmd = Command::new(env!("CARGO_BIN_EXE_moon2510"));
        cmd.current_dir(&self.dir)
            .stdin(Stdio::null())
            .stdout(Stdio::null())
            .stderr(File::create_new(self.dir.join(format!("{name}.log"))).unwrap())
            .args(args)
            .args([
                "--arena",
                "--auto",
                "--host-slot",
                "2",
                "--turns",
                &TURNS.to_string(),
            ])
            .args(["--save", &format!("{name}.save")]);
        if let Some(seed) = seed {
            cmd.args([
                "--players",
                "4",
                "--teams",
                "0,1,0,1",
                "--fog",
                "--seed",
                &seed.to_string(),
            ]);
        } else {
            cmd.args(["--load", "opening.save"]);
        }
        Client {
            name,
            child: cmd.spawn().unwrap(),
        }
    }

    fn log(&self, name: &str) -> String {
        fs::read_to_string(self.dir.join(format!("{name}.log"))).unwrap()
    }

    fn pause(&mut self, name: &str) {
        assert!(
            self.polls > 0,
            "timeout waiting for {name}, host log {}",
            self.log("host")
        );
        self.polls -= 1;
        std::thread::sleep(Duration::from_millis(10));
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

    fn finish(&mut self, mut client: Client, code: i32) {
        loop {
            if let Some(status) = client.child.try_wait().unwrap() {
                assert_eq!(status.code(), Some(code), "{}", self.log(client.name));
                return;
            }
            self.pause(client.name);
        }
    }

    fn listen(&mut self, seed: Option<u64>) -> (Client, SocketAddr) {
        let mut host = self.launch("host", &["host", "127.0.0.1:0", "--bots", "1"], seed);
        let log = self.wait_for(&mut host, "Host slot 2. Open guest slots 0, 3");
        let addr: SocketAddr = log
            .lines()
            .find_map(|line| line.strip_prefix("Waiting for 2 peer(s) on "))
            .expect(&log)
            .parse()
            .unwrap();
        assert!(addr.ip().is_loopback() && addr.port() != 0);
        (host, addr)
    }

    fn complete(&mut self, host: Client, first: Client, addr: SocketAddr, seed: Option<u64>) {
        let last = self.launch("last", &["join", &addr.to_string(), "--slot", "0"], seed);
        for client in [host, first, last] {
            self.finish(client, 0);
        }
        let bytes = fs::read(self.dir.join("host.save")).unwrap();
        let game = Session::restore(Land::arena(), &bytes).unwrap();
        assert_eq!(
            game.world().tick(),
            u64::from(TURNS) * TICKS_PER_TURN as u64
        );
        for name in ["first.save", "last.save"] {
            assert_eq!(fs::read(self.dir.join(name)).unwrap(), bytes);
        }
    }
}

fn query(addr: SocketAddr) -> io::Result<HostSettings> {
    let timeout = Duration::from_secs(5);
    let stream = TcpStream::connect_timeout(&addr, timeout).unwrap();
    stream.set_read_timeout(Some(timeout)).unwrap();
    stream.set_write_timeout(Some(timeout)).unwrap();
    query_settings(stream)
}

fn check_settings(settings: HostSettings, open: u16) {
    let game = opening(SEED);
    assert_eq!(settings.map, SkirmishMap::Arena);
    assert_eq!(settings.saved_tick, None);
    assert_eq!(settings.seed, SEED);
    assert_eq!(settings.turns, TURNS);
    assert_eq!((settings.count, settings.host), (4, 2));
    assert_eq!(settings.bots, 0b0010);
    assert_eq!(settings.open, open);
    assert_eq!(settings.teams, Some(vec![0, 1, 0, 1]));
    assert!(settings.fog);
    assert_eq!(settings.design, None);
    assert_eq!(settings.terrain, terrain_id(game.world().land()));
    assert_eq!(
        settings.checksum,
        u64::from_le_bytes(*game.save().last_chunk().unwrap())
    );
    assert!(settings.matches(&game));
    assert!(!settings.matches(&opening(11)));
}

#[test]
fn settings_track_open_slots_without_reserving_a_seat() {
    let mut lobby = Lobby::new("fresh");
    let (mut host, addr) = lobby.listen(Some(SEED));
    check_settings(query(addr).unwrap(), 0b1001);
    let first = lobby.launch(
        "first",
        &["join", &addr.to_string(), "--slot", "3"],
        Some(SEED),
    );
    lobby.wait_for(&mut host, "Accepted slot 3");
    check_settings(query(addr).unwrap(), 0b0001);

    // A client that kept only the low 32 seed bits cannot take the final slot.
    let wrong = lobby.launch(
        "wrong",
        &["join", &addr.to_string(), "--slot", "0"],
        Some(11),
    );
    lobby.finish(wrong, 1);
    lobby.wait_for(&mut host, "different starting state");
    check_settings(query(addr).unwrap(), 0b0001);
    lobby.complete(host, first, addr, Some(SEED));
}

#[test]
fn loaded_tick_zero_host_advertises_a_save_and_accepts_ordinary_joins() {
    let mut lobby = Lobby::new("load");
    let opening = opening(SEED);
    fs::write(lobby.dir.join("opening.save"), opening.save()).unwrap();
    let (host, addr) = lobby.listen(None);
    let settings = query(addr).unwrap();
    assert_eq!(settings.saved_tick, Some(0));
    assert_eq!(settings.seed, 0);
    assert_eq!(settings.map, SkirmishMap::Arena);
    assert_eq!((settings.host, settings.count), (2, 4));
    assert_eq!((settings.bots, settings.open), (0b0010, 0b1001));
    assert_eq!(settings.turns, TURNS);
    assert_eq!(settings.teams, Some(vec![0, 1, 0, 1]));
    assert!(settings.fog && settings.matches(&opening));
    let first = lobby.launch("first", &["join", &addr.to_string(), "--slot", "3"], None);
    lobby.complete(host, first, addr, None);
}
