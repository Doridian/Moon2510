//! Locate the terrain of an existing match without reapplying local starts.
use moon2510::archive::Archive;
use moon2510::land::Land;
use moon2510::replay::{MAX_SAVE, Replay};
use moon2510::session::{SaveHeader, Session, TICKS_PER_TURN, checksum, terrain_id};
use std::fs;
use std::path::PathBuf;
use std::process::{Command, Output};

#[path = "support/skirmish_maps.rs"]
mod maps;

const PINNED: &[&str] = &["--mission", "original", "HostField"];
const BROWSE: &[&str] = &["--browse", "renamed"];

struct Library(PathBuf);

impl Drop for Library {
    fn drop(&mut self) {
        let _ = fs::remove_dir_all(&self.0);
    }
}

impl Library {
    fn new(case: &str) -> Self {
        let dir = std::env::temp_dir().join(format!("moon-locate-{case}-{}", std::process::id()));
        fs::create_dir(&dir).unwrap();
        let library = Self(dir);
        for (name, mut bytes) in [
            ("original", maps::archive(true)),
            ("renamed", maps::decoy_only()),
            ("wrong", maps::archive(false)),
        ] {
            // Raise the first height after the six LND3 header words so
            // neither matching archive can be replaced by built-in flat land.
            assert_eq!(&bytes[8..12], b"LD\0\x03");
            if name != "wrong" {
                bytes[8 + 24] += 1;
            }
            let path = library.0.join(name);
            fs::create_dir(&path).unwrap();
            fs::write(path.join("Maps.wd"), bytes).unwrap();
        }
        library
    }

    fn run(&self, label: &str, args: &[&str], map: &[&str]) -> Output {
        let mut cmd = Command::new(env!("CARGO_BIN_EXE_moon2510"));
        cmd.current_dir(&self.0).args(args).args(map).args([
            "--trace",
            "--save",
            &format!("{label}.save"),
        ]);
        if args[0] == "demo" {
            cmd.args(["--record", &format!("{label}.rec")]);
        }
        cmd.output().unwrap()
    }

    fn trace(&self, label: &str, args: &[&str], map: &[&str]) -> Vec<u8> {
        let output = self.run(label, args, map);
        assert!(
            output.status.success(),
            "{label}: {}",
            String::from_utf8_lossy(&output.stderr)
        );
        output.stdout
    }

    fn opening(&self, label: &str, turns: &str) -> Vec<u8> {
        self.trace(
            label,
            &[
                "demo", "--seed", "712", "--fog", "--teams", "5,2", "--turns", turns,
            ],
            PINNED,
        )
    }

    fn read(&self, file: &str) -> Vec<u8> {
        fs::read(self.0.join(file)).unwrap()
    }

    fn reject(&self, args: &[&str], map: &[&str], reason: &str) {
        let output = self.run("rejected", args, map);
        let log = String::from_utf8_lossy(&output.stderr);
        assert_eq!(output.status.code(), Some(1), "{args:?} {map:?}: {log}");
        assert!(log.contains(reason), "{args:?} {map:?}: {log}");
        assert!(output.stdout.is_empty());
        assert!(!self.0.join("rejected.save").exists());
        assert!(!self.0.join("rejected.rec").exists());
    }
}

#[test]
fn renamed_map_preserves_the_saved_deployment_and_every_tick() {
    let library = Library::new("resume");
    let mission = |folder: &str, name: &str| {
        Archive::open(&library.0.join(folder))
            .unwrap()
            .mission(name)
            .unwrap()
    };
    let (original, land) = mission("original", "HostField");
    let (renamed, local) = mission("renamed", "ADecoy");
    assert_eq!(land, local);
    assert_ne!(original.starts(), renamed.starts());
    assert_ne!(terrain_id(&land), terrain_id(&Land::flat(32, 16).unwrap()));

    let first = library.opening("first", "1");
    let full = library.opening("full", "6");
    let resume = ["demo", "--load", "first.save", "--turns", "5"];
    let pinned = library.trace("pinned", &resume, PINNED);
    let located = library.trace("located", &resume, BROWSE);
    assert_eq!(located, pinned);
    assert_eq!(
        std::str::from_utf8(&located).unwrap().lines().count(),
        5 * TICKS_PER_TURN
    );
    assert_eq!([first, located].concat(), full);
    let save = library.read("full.save");
    let game = Session::restore(land.clone(), &save).unwrap();
    assert_eq!(game.world().tick(), (6 * TICKS_PER_TURN) as u64);
    assert_eq!(library.read("pinned.save"), save);
    assert_eq!(library.read("located.save"), save);
    let tape = library.read("located.rec");
    assert_eq!(tape, library.read("pinned.rec"));
    let (checkpoint, _) = Replay::open(local, tape.as_slice()).unwrap();
    assert_eq!(checkpoint.save(), library.read("first.save"));

    // The recording starts after the original deployment and has its
    // own verified order sequences. Both CLI paths must play that same leg.
    for (label, map) in [("play-pinned", PINNED), ("play-located", BROWSE)] {
        assert_eq!(
            library.trace(label, &["replay", "located.rec"], map),
            pinned
        );
        assert_eq!(library.read(&format!("{label}.save")), save);
    }
}

#[test]
fn invalid_inputs_and_mismatched_terrain_fail_before_output() {
    let library = Library::new("reject");
    library.opening("first", "1");
    let save = library.read("first.save");
    let tape = library.read("first.rec");
    for args in [
        &["demo", "--load", "first.save", "--turns", "1"][..],
        &["replay", "first.rec"],
    ] {
        library.reject(args, &["--browse", "wrong"], "No skirmish map with terrain");
    }
    let mut damaged = save.clone();
    *damaged.last_mut().unwrap() ^= 1;
    fs::write(library.0.join("bad.save"), damaged).unwrap();
    let load = ["demo", "--load", "bad.save", "--turns", "1"];
    library.reject(&load, BROWSE, "damaged save");

    // The magic, format, rules and terrain are enough for lookup. A valid
    // checksum over that prefix cannot replace the rest of the checkpoint.
    let mut prefix = save[..18].to_vec();
    prefix.extend(checksum(&prefix).to_le_bytes());
    assert_eq!(
        SaveHeader::read(&prefix).unwrap(),
        SaveHeader::read(&save).unwrap()
    );
    fs::write(library.0.join("bad.save"), prefix).unwrap();
    library.reject(&load, BROWSE, "truncated data");

    let reject_tape = |bytes, reason: &str| {
        fs::write(library.0.join("bad.rec"), bytes).unwrap();
        library.reject(&["replay", "bad.rec"], BROWSE, reason);
    };
    let mut bad = tape.clone();
    bad[0] ^= 1;
    reject_tape(bad, "unsupported recording");
    let mut bad = tape.clone();
    bad[6..10].copy_from_slice(&(MAX_SAVE as u32 + 1).to_le_bytes());
    reject_tape(bad, "oversized replay block");
    // A valid opening cannot authorize a corrupt turn. Flip the last order
    // hash just before the four-byte terminator of this one-turn recording.
    let mut bad = tape.clone();
    bad[tape.len() - 5] ^= 1;
    reject_tape(bad, "orders diverged");
    assert_eq!(library.read("first.save"), save);
    assert_eq!(library.read("first.rec"), tape);
}
