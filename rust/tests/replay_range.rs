//! Replay boundaries are absolute ticks, including when a second recording
//! starts at a checkpoint extracted from the first.
use moon2510::land::Land;
use moon2510::replay::Replay;
use std::fs::{self, File};
use std::net::SocketAddr;
use std::path::PathBuf;
use std::process::{Child, Command, Stdio};
use std::time::Duration;

#[path = "support/native.rs"]
mod native;

struct Client(Child);

impl Drop for Client {
    fn drop(&mut self) {
        let _ = self.0.kill();
        let _ = self.0.wait();
    }
}

struct Run(PathBuf);

impl Drop for Run {
    fn drop(&mut self) {
        let _ = fs::remove_dir_all(&self.0);
    }
}

impl Run {
    fn new(case: &str) -> Self {
        let dir = std::env::temp_dir().join(format!("moon-range-{case}-{}", std::process::id()));
        fs::create_dir(&dir).unwrap();
        Self(dir)
    }

    fn read(&self, name: &str) -> Vec<u8> {
        fs::read(self.0.join(name)).unwrap()
    }

    fn log(&self, label: &str) -> String {
        String::from_utf8_lossy(&self.read(&format!("{label}.log"))).into_owned()
    }

    fn launch(&self, label: &str, args: &[&str]) -> Client {
        let file = |ext| File::create(self.0.join(format!("{label}.{ext}"))).unwrap();
        let mut cmd = Command::new(env!("CARGO_BIN_EXE_moon2510"));
        cmd.current_dir(&self.0)
            .stdin(Stdio::null())
            .stdout(file("trace"))
            .stderr(file("log"))
            .args(args)
            .args(["--arena", "--trace", "--save", &format!("{label}.save")]);
        if matches!(args[0], "host" | "join") {
            cmd.args([
                "--load",
                "start.save",
                "--host-slot",
                "1",
                "--turns",
                "7",
                "--auto",
                "--record",
                &format!("{label}.rec"),
            ]);
        }
        Client(cmd.spawn().unwrap())
    }

    fn finish(&self, label: &str, mut client: Client, code: i32) {
        for _ in 0..1500 {
            if let Some(status) = client.0.try_wait().unwrap() {
                assert_eq!(status.code(), Some(code), "{label}: {}", self.log(label));
                return;
            }
            std::thread::sleep(Duration::from_millis(10));
        }
        panic!("{label} timed out: {}", self.log(label));
    }

    fn play(&self, label: &str, args: &[&str]) -> Vec<u8> {
        self.finish(label, self.launch(label, args), 0);
        self.read(&format!("{label}.trace"))
    }

    fn demo(&self, label: &str, turns: &str) -> Vec<u8> {
        self.play(
            label,
            &[
                "demo",
                "--seed",
                "12",
                "--fog",
                "--teams",
                "5,2",
                "--turns",
                turns,
                "--record",
                &format!("{label}.rec"),
            ],
        )
    }

    fn reject(&self, args: &[&str]) {
        self.finish("invalid", self.launch("invalid", args), 1);
        assert!(!self.0.join("invalid.save").exists(), "{args:?}");
    }

    fn continue_on_peers(&self) {
        let mut host = self.launch("host", &["host", "127.0.0.1:0"]);
        for _ in 0..1500 {
            let log = self.log("host");
            if log.contains("Host slot 1. Open guest slots 0") {
                let addr: SocketAddr = log
                    .lines()
                    .find_map(|line| line.strip_prefix("Waiting for 1 peer(s) on "))
                    .expect(&log)
                    .parse()
                    .unwrap();
                assert!(addr.ip().is_loopback() && addr.port() != 0);
                let guest = self.launch("guest", &["join", &addr.to_string(), "--slot", "0"]);
                self.finish("guest", guest, 0);
                self.finish("host", host, 0);
                for ext in ["rec", "trace", "save"] {
                    assert_eq!(
                        self.read(&format!("host.{ext}")),
                        self.read(&format!("guest.{ext}"))
                    );
                }
                return;
            }
            assert!(host.0.try_wait().unwrap().is_none(), "{log}");
            std::thread::sleep(Duration::from_millis(10));
        }
        panic!("host failed to listen: {}", self.log("host"));
    }
}

fn interval(full: &[u8], from: usize, to: usize) -> Vec<u8> {
    let lines: Vec<_> = full.split_inclusive(|&b| b == b'\n').collect();
    assert_eq!(lines.len(), 60);
    lines[from..to].concat()
}

#[test]
fn interchange_replay_range_resumes_a_clipped_snapshot_on_new_peers() {
    let run = Run::new("peers");
    let full = run.demo("full", "12");
    assert_eq!(run.demo("five", "5"), interval(&full, 0, 25));
    assert_eq!(run.demo("eight", "8"), interval(&full, 0, 40));
    let clip = |file| ["replay", file, "--from-tick", "30", "--to-tick", "40"];
    let start = run.play(
        "start",
        &["replay", "full.rec", "--from-tick", "25", "--to-tick", "25"],
    );
    assert!(start.is_empty());
    assert_eq!(run.read("start.save"), run.read("five.save"));

    run.continue_on_peers();
    let tape = run.read("host.rec");
    let (opening, _) = Replay::open(Land::arena(), tape.as_slice()).unwrap();
    assert_eq!(opening.world().tick(), 25);
    assert_eq!(opening.save(), run.read("five.save"));
    assert_eq!(run.read("host.trace"), interval(&full, 25, 60));
    let final_save = run.read("host.save");
    assert_eq!(final_save, run.read("full.save"));

    let trace = run.play("clip", &clip("host.rec"));
    assert_eq!(trace, interval(&full, 30, 40));
    let save = run.read("clip.save");
    assert_eq!(save, run.read("eight.save"));
    for (label, flag, tick, from, to, reference) in [
        ("prefix", "--to-tick", "40", 25, 40, "eight.save"),
        ("suffix", "--from-tick", "40", 40, 60, "full.save"),
        ("opening", "--to-tick", "25", 25, 25, "five.save"),
        ("end", "--from-tick", "60", 60, 60, "full.save"),
    ] {
        let actual = run.play(label, &["replay", "host.rec", flag, tick]);
        assert_eq!(actual, interval(&full, from, to), "{label}");
        assert_eq!(run.read(&format!("{label}.save")), run.read(reference));
    }
    for (flag, tick) in [
        ("--from-tick", "20"),
        ("--to-tick", "20"),
        ("--from-tick", "65"),
        ("--to-tick", "65"),
    ] {
        run.reject(&["replay", "host.rec", flag, tick]);
    }
    assert_eq!(run.read("host.rec"), tape);

    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let dir = PathBuf::from(dir);
        fs::write(dir.join("range.rec"), &tape).unwrap();
        fs::write(dir.join("range-clip.save"), &save).unwrap();
        fs::write(dir.join("range.trace"), &trace).unwrap();
        fs::write(dir.join("range.save"), &final_save).unwrap();
    }
    if let Some(paths) = native::native_outputs() {
        let [source, checkpoint, reference] = native::roles(&paths);
        let input = fs::read(source.join("range.rec")).unwrap();
        let mid = fs::read(checkpoint.join("range-clip.save")).unwrap();
        let expected = fs::read(reference.join("range.save")).unwrap();
        assert_eq!(input, tape);
        assert_eq!(mid, save);
        assert_eq!(expected, final_save);
        fs::write(run.0.join("foreign.rec"), input).unwrap();
        let actual = run.play("foreign", &clip("foreign.rec"));
        assert_eq!(actual, fs::read(reference.join("range.trace")).unwrap());
        assert_eq!(run.read("foreign.save"), mid);
        fs::write(run.0.join("mid.save"), mid).unwrap();
        let continued = run.play("continued", &["demo", "--load", "mid.save", "--turns", "4"]);
        assert_eq!(continued, interval(&full, 40, 60));
        assert_eq!(run.read("continued.save"), expected);
    }
}

#[test]
fn invalid_ranges_and_damaged_turns_outside_the_clip_never_write_a_save() {
    let run = Run::new("invalid");
    run.demo("full", "12");
    for (start, end) in [("11", "20"), ("10", "21"), ("25", "20"), ("0", "65")] {
        run.reject(&["replay", "full.rec", "--from-tick", start, "--to-tick", end]);
    }
    let tape = run.read("full.rec");
    let reject = |bytes: &[u8], end| {
        fs::write(run.0.join("bad.rec"), bytes).unwrap();
        run.reject(&["replay", "bad.rec", "--from-tick", "10", "--to-tick", end]);
        assert_eq!(run.read("bad.rec"), bytes);
    };
    // Skip the opening and first length-prefixed turn to hit tick one's
    // world hash. The final orders hash immediately precedes the terminator.
    let block_end = |offset: usize| {
        let len = u32::from_le_bytes(tape[offset..offset + 4].try_into().unwrap());
        offset + 4 + len as usize
    };
    let first = block_end(block_end(6));
    for (offset, reason) in [
        (first, "tick 1 world diverged"),
        (tape.len() - 5, "tick 60 orders diverged"),
    ] {
        let mut bad = tape.clone();
        bad[offset] ^= 1;
        for end in ["20", "10"] {
            reject(&bad, end);
            let log = run.log("invalid");
            assert!(log.contains(reason), "{log}");
        }
    }
    reject(&tape[..tape.len() - 4], "20");
    reject(&tape[..tape.len() - 12], "20");
    let mut trailing = tape;
    trailing.push(1);
    reject(&trailing, "20");
}
