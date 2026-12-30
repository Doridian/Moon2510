//! Pending, rejected and disconnected guests cannot stall a new or resumed match.
use moon2510::land::Land;
use moon2510::peer::Recovery;
use moon2510::session::{Session, TICKS_PER_TURN};
use moon2510::skirmish::start_match;
use moon2510::turns::Host;
use std::fs::{self, File};
use std::io::{Read, Write};
use std::net::{SocketAddr, TcpStream};
use std::path::PathBuf;
use std::process::{Child, Command, Stdio};
use std::time::Duration;

const TURNS: usize = 4;

#[derive(Clone, Copy)]
enum Opening {
    Fresh(&'static str),
    Recover(u64),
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
    opening: Opening,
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
        Self {
            dir,
            polls: 3000,
            opening: Opening::Fresh("12"),
        }
    }

    fn recovery(case: &str) -> Self {
        let mut lobby = Self::new(case);
        let mut game = start_match(Land::arena(), 3, None, 12).unwrap();
        game.advance(Host::new(3).unwrap().seal().unwrap()).unwrap();
        fs::write(
            lobby.dir.join("match.resume"),
            Recovery::new(&game).encode().unwrap(),
        )
        .unwrap();
        lobby.opening = Opening::Recover(game.world().tick());
        lobby
    }

    fn start(
        &self,
        name: &'static str,
        address: &str,
        slot: Option<&str>,
        opening: Opening,
    ) -> Client {
        let output = |ext| File::create_new(self.dir.join(format!("{name}.{ext}"))).unwrap();
        let mut cmd = Command::new(env!("CARGO_BIN_EXE_moon2510"));
        if let Some(slot) = slot {
            cmd.args(["join", address, "--slot", slot]);
        } else {
            cmd.args(["host", address]);
        }
        match opening {
            Opening::Fresh(seed) => cmd.args(["--players", "3", "--seed", seed]),
            Opening::Recover(_) => cmd.args(["--recover", "match.resume"]),
        };
        // Keep traces and diagnostics separate and avoid blocking on a full pipe.
        let child = cmd
            .current_dir(&self.dir)
            .stdin(Stdio::null())
            .stdout(output("trace"))
            .stderr(output("log"))
            .args([
                "--arena",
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
        let mut host = self.start("host", "127.0.0.1:0", None, self.opening);
        let log = self.wait_log(&mut host, |log| {
            log.contains("Host slot 0. Open guest slots 1, 2")
        });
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
        let mut last = self.start("last", address, Some("1"), self.opening);
        for peer in [&mut host, &mut first, &mut last] {
            self.finish(peer, 0);
        }
        let read = |name, ext| fs::read(self.dir.join(format!("{name}.{ext}"))).unwrap();
        let trace = read("host", "trace");
        let save = read("host", "save");
        let ticks = TURNS * TICKS_PER_TURN;
        assert_eq!(trace.split_inclusive(|&b| b == b'\n').count(), ticks);
        let game = Session::restore(Land::arena(), &save).unwrap();
        let initial = match self.opening {
            Opening::Fresh(_) => 0,
            Opening::Recover(tick) => tick,
        };
        assert_eq!(game.world().tick(), initial + ticks as u64);
        assert_eq!(game.world().players().count(), 3);
        for guest in [first.name, last.name] {
            assert_eq!(read(guest, "trace"), trace, "{guest}");
            assert_eq!(read(guest, "save"), save, "{guest}");
        }
    }
}

fn check_rejections(lobby: &mut Lobby, name: &'static str, wrong: Opening) {
    let (mut host, address) = lobby.listen();
    let mut first = lobby.start("first", &address, Some("2"), lobby.opening);
    lobby.wait_log(&mut host, |log| log.contains("Accepted slot 2"));
    for (name, slot, opening, count) in
        [("duplicate", "2", lobby.opening, 1), (name, "1", wrong, 2)]
    {
        let mut refused = lobby.start(name, &address, Some(slot), opening);
        lobby.wait_log(&mut host, |log| {
            log.matches("Rejected guest (").count() >= count
        });
        lobby.finish(&mut refused, 1);
        assert!(!lobby.dir.join(format!("{name}.save")).exists());
        assert!(
            first.child.try_wait().unwrap().is_none(),
            "{}",
            lobby.log("first")
        );
    }
    lobby.complete(host, first, &address);
    let log = lobby.log("host");
    assert_eq!(log.matches("Rejected guest").count(), 2, "{log}");
    assert_eq!(log.matches("Accepted slot 1").count(), 1, "{log}");
    assert_eq!(log.matches("Accepted slot 2").count(), 1, "{log}");
}

#[test]
fn rejected_joins_preserve_the_first_guest() {
    let mut lobby = Lobby::new("reject");
    check_rejections(&mut lobby, "wrong-seed", Opening::Fresh("13"));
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
}

#[test]
fn recovery_rejects_duplicate_slots_and_fresh_joins_without_displacing_a_guest() {
    let mut lobby = Lobby::recovery("recover-reject");
    check_rejections(&mut lobby, "fresh", Opening::Fresh("12"));
}

fn check_incomplete(mut lobby: Lobby) {
    let (mut host, address) = lobby.listen();
    let magic = match lobby.opening {
        Opening::Fresh(_) => b"M25P",
        Opening::Recover(_) => b"M25Q",
    };
    let pending = |prefix: &[u8]| {
        let timeout = Duration::from_secs(5);
        let mut socket = TcpStream::connect_timeout(&address.parse().unwrap(), timeout).unwrap();
        socket.set_write_timeout(Some(timeout)).unwrap();
        socket.set_read_timeout(Some(timeout)).unwrap();
        socket.write_all(prefix).unwrap();
        // Wait for proof that the host has accepted this socket.
        let mut greeting = [0; 4];
        socket.read_exact(&mut greeting).unwrap();
        assert_eq!(&greeting, magic);
        socket
    };
    let silent = pending(b"");
    let partial = pending(b"M25");
    let offer = if matches!(lobby.opening, Opening::Recover(_)) {
        // Mirror the negotiated protocol and rules, request slot 2, then
        // stall after just the challenge field of the recovery offer.
        let mut socket = pending(b"");
        let mut header = [0; 21];
        header[..4].copy_from_slice(magic);
        socket.read_exact(&mut header[4..]).unwrap();
        header[6] = 2;
        header[13..].copy_from_slice(&12u64.to_le_bytes());
        socket.write_all(&header).unwrap();
        socket.write_all(&header[13..]).unwrap();
        Some(socket)
    } else {
        None
    };
    let first = lobby.start("first", &address, Some("2"), lobby.opening);
    let log = lobby.wait_log(&mut host, |log| log.contains("Accepted slot 2"));
    assert!(!log.contains("Rejected guest"), "{log}");
    // Keep every pending socket open until all three real processes exit.
    lobby.complete(host, first, &address);
    assert!(!lobby.log("host").contains("Rejected guest"));
    drop((silent, partial, offer));
}

#[test]
fn incomplete_hellos_do_not_hold_up_admission_or_match_completion() {
    check_incomplete(Lobby::new("pending"));
}

#[test]
fn recovery_does_not_reserve_slots_for_partial_headers_or_offers() {
    check_incomplete(Lobby::recovery("recover-pending"));
}

fn check_replacement(mut lobby: Lobby) {
    let (mut host, address) = lobby.listen();
    let original = lobby.start("original", &address, Some("2"), lobby.opening);
    lobby.wait_log(&mut host, |log| log.contains("Accepted slot 2"));
    drop(original);
    // No connection can wake a blocked accept here. Check the new list,
    // ignoring the same list printed when the lobby was initially empty.
    lobby.wait_log(&mut host, |log| {
        log.split_once("Slot 2 disconnected before start")
            .is_some_and(|(_, after)| after.contains("Open guest slots 1, 2"))
    });
    let replacement = lobby.start("replacement", &address, Some("2"), lobby.opening);
    lobby.wait_log(&mut host, |log| log.matches("Accepted slot 2").count() == 2);
    lobby.complete(host, replacement, &address);
}

#[test]
fn abandoned_slot_is_reclaimed_before_another_connection_arrives() {
    check_replacement(Lobby::new("abandon"));
}

#[test]
fn recovery_replaces_a_disconnected_guest_before_negotiation() {
    check_replacement(Lobby::recovery("recover-abandon"));
}
