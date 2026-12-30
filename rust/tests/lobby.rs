//! Pending, rejected and disconnected guests must not prevent a fresh match.
use moon2510::land::Land;
use moon2510::session::{Session, TICKS_PER_TURN};
use std::fs::{self, File};
use std::io::{Read, Write};
use std::net::{SocketAddr, TcpStream};
use std::path::PathBuf;
use std::process::{Child, Command, Stdio};
use std::time::Duration;

const TURNS: usize = 4;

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
        let dir = std::env::temp_dir().join(format!("moon-lobby-{case}-{}", std::process::id()));
        fs::create_dir(&dir).unwrap();
        Self { dir, polls: 3000 }
    }

    fn start(&self, name: &'static str, address: &str, slot: Option<&str>, seed: &str) -> Client {
        let output = |ext| File::create_new(self.dir.join(format!("{name}.{ext}"))).unwrap();
        let mut cmd = Command::new(env!("CARGO_BIN_EXE_moon2510"));
        if let Some(slot) = slot {
            cmd.args(["join", address, "--slot", slot]);
        } else {
            cmd.args(["host", address]);
        }
        // Keep traces and diagnostics separate and avoid blocking on a full pipe.
        let child = cmd
            .current_dir(&self.dir)
            .stdin(Stdio::null())
            .stdout(output("trace"))
            .stderr(output("log"))
            .args([
                "--arena",
                "--players",
                "3",
                "--seed",
                seed,
                "--auto",
                "--trace",
                "--turns",
                &TURNS.to_string(),
                "--save",
                &format!("{name}.save"),
            ])
            .spawn()
            .unwrap();
        Client { name, child }
    }

    fn log(&self, name: &str) -> String {
        fs::read_to_string(self.dir.join(format!("{name}.log"))).unwrap()
    }

    // All startup, rejection and completion waits share a single budget.
    fn pause(&mut self, name: &str) {
        assert!(
            self.polls > 0,
            "timeout waiting for {name}, host log {:?}",
            self.log("host")
        );
        self.polls -= 1;
        std::thread::sleep(Duration::from_millis(10));
    }

    fn wait_log(&mut self, host: &mut Client, ready: impl Fn(&str) -> bool) -> String {
        loop {
            let log = self.log(host.name);
            if ready(&log) {
                return log;
            }
            assert!(
                host.child.try_wait().unwrap().is_none(),
                "host exited early: {log}"
            );
            self.pause(host.name);
        }
    }

    fn finish(&mut self, client: &mut Client, code: i32) {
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
        let mut host = self.start("host", "127.0.0.1:0", None, "12");
        let log = self.wait_log(&mut host, |log| log.contains('\n'));
        let address = log
            .lines()
            .next()
            .unwrap()
            .strip_prefix("Waiting for 2 peer(s) on ")
            .expect(&log);
        let bound = address.parse::<SocketAddr>().unwrap();
        assert!(bound.ip().is_loopback());
        assert_ne!(bound.port(), 0);
        (host, address.to_owned())
    }

    fn complete(&mut self, mut host: Client, mut first: Client, address: &str) {
        let mut last = self.start("last", address, Some("1"), "12");
        for peer in [&mut host, &mut first, &mut last] {
            self.finish(peer, 0);
        }
        let read = |name, ext| fs::read(self.dir.join(format!("{name}.{ext}"))).unwrap();
        let trace = read("host", "trace");
        let save = read("host", "save");
        let ticks = TURNS * TICKS_PER_TURN;
        assert_eq!(trace.split_inclusive(|&b| b == b'\n').count(), ticks);
        let game = Session::restore(Land::arena(), &save).unwrap();
        assert_eq!(game.world().tick(), ticks as u64);
        assert_eq!(game.world().players().count(), 3);
        for guest in [first.name, last.name] {
            assert_eq!(read(guest, "trace"), trace, "{guest}");
            assert_eq!(read(guest, "save"), save, "{guest}");
        }
    }
}

#[test]
fn rejected_joins_preserve_the_first_guest() {
    let mut lobby = Lobby::new("reject");
    let (mut host, address) = lobby.listen();
    let mut first = lobby.start("first", &address, Some("2"), "12");
    lobby.wait_log(&mut host, |log| log.contains("Accepted slot 2"));
    for (name, slot, seed, count) in [("duplicate", "2", "12", 1), ("wrong-seed", "1", "13", 2)] {
        let mut refused = lobby.start(name, &address, Some(slot), seed);
        lobby.wait_log(&mut host, |log| {
            log.matches("Rejected guest").count() >= count
        });
        lobby.finish(&mut refused, 1);
        assert!(!lobby.dir.join(format!("{name}.save")).exists());
        assert!(
            first.child.try_wait().unwrap().is_none(),
            "{}",
            lobby.log("first")
        );
    }

    assert!(
        lobby
            .log("duplicate")
            .contains("guest slot 2 is already occupied")
    );
    assert!(
        lobby
            .log("wrong-seed")
            .contains("different starting state or map")
    );
    lobby.complete(host, first, &address);
    let log = lobby.log("host");
    assert_eq!(log.matches("Rejected guest").count(), 2, "{log}");
    assert_eq!(log.matches("Accepted slot 2").count(), 1, "{log}");
}

#[test]
fn incomplete_hellos_do_not_hold_up_admission_or_match_completion() {
    let mut lobby = Lobby::new("pending");
    let (mut host, address) = lobby.listen();
    let pending = |prefix: &[u8]| {
        let timeout = Duration::from_secs(5);
        let mut socket = TcpStream::connect_timeout(&address.parse().unwrap(), timeout).unwrap();
        socket.set_write_timeout(Some(timeout)).unwrap();
        socket.set_read_timeout(Some(timeout)).unwrap();
        socket.write_all(prefix).unwrap();
        // Wait for proof that the host has accepted this socket.
        let mut magic = [0; 4];
        socket.read_exact(&mut magic).unwrap();
        assert_eq!(&magic, b"M25P");
        socket
    };
    let silent = pending(b"");
    let partial = pending(b"M25");
    let first = lobby.start("first", &address, Some("2"), "12");
    let log = lobby.wait_log(&mut host, |log| log.contains("Accepted slot 2"));
    assert!(!log.contains("Rejected guest"), "{log}");
    // Keep both sockets open until all three real processes have exited.
    lobby.complete(host, first, &address);
    drop((silent, partial));
}

#[test]
fn abandoned_slot_is_reclaimed_before_another_connection_arrives() {
    let mut lobby = Lobby::new("abandon");
    let (mut host, address) = lobby.listen();
    let original = lobby.start("original", &address, Some("2"), "12");
    lobby.wait_log(&mut host, |log| log.contains("Accepted slot 2"));
    drop(original);
    // No connection can wake a blocked accept here. Check the new list,
    // ignoring the same list printed when the lobby was initially empty.
    lobby.wait_log(&mut host, |log| {
        log.split_once("Slot 2 disconnected before start")
            .is_some_and(|(_, after)| after.contains("Open guest slots 1, 2"))
    });
    let replacement = lobby.start("replacement", &address, Some("2"), "12");
    lobby.wait_log(&mut host, |log| log.matches("Accepted slot 2").count() == 2);
    lobby.complete(host, replacement, &address);
}
