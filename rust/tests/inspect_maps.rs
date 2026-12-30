//! Inspection restores the recorded deployment. Only terrain needs to match.
use moon2510::archive::Archive;
use moon2510::land::Land;
use moon2510::replay::Recorder;
use moon2510::session::{Session, terrain_id};
use moon2510::skirmish;
use moon2510::turns::{Host, MachineId, OrderNo, OrderSource};
use moon2510::world::{Command, Player, Pos};
use std::fs;
use std::path::PathBuf;
use std::process::{Command as Process, Output};

#[path = "support/skirmish_maps.rs"]
mod maps;

struct Library(PathBuf);

impl Drop for Library {
    fn drop(&mut self) {
        let _ = fs::remove_dir_all(&self.0);
    }
}

impl Library {
    fn new() -> Self {
        let root = std::env::temp_dir().join(format!("moon-inspect-maps-{}", std::process::id()));
        fs::create_dir(&root).unwrap();
        let library = Self(root);
        for (folder, mut bytes) in [
            ("original", maps::archive(true)),
            ("renamed", maps::decoy_only()),
            ("wrong", maps::archive(false)),
        ] {
            // The fixture stores an uncompressed LND3 followed by a mission.
            // Raise one corner so the matching archives require local terrain
            // even when automatic lookup knows about the built-in flat map.
            let end = bytes.windows(4).position(|w| w == b"MD\0\x06").unwrap();
            let level = &mut bytes[8..end];
            assert!(level.starts_with(b"LD\0\x03"));
            if folder != "wrong" {
                level[24] += 1; // first height after the six header words
            }
            let path = library.0.join(folder);
            fs::create_dir(&path).unwrap();
            fs::write(path.join("field.lnd"), level).unwrap();
            fs::write(path.join("Maps.wd"), bytes).unwrap();
        }
        library
    }

    fn opening(&self, folder: &str, name: &str) -> Session {
        let data = Archive::open(&self.0.join(folder)).unwrap();
        let (mission, land) = data.mission(name).unwrap();
        let starts: Vec<_> = mission
            .starts()
            .iter()
            .map(|s| Pos { x: s.x, y: s.y })
            .collect();
        skirmish::start_match(land, 2, Some(&starts), 712)
            .unwrap()
            .with_fog()
            .unwrap()
    }

    fn inspect(&self, file: &str, flags: &[&str]) -> Output {
        Process::new(env!("CARGO_BIN_EXE_moon2510"))
            .current_dir(&self.0)
            .args(["inspect", file])
            .args(flags)
            .output()
            .unwrap()
    }
}

fn check(output: Output, game: &Session) {
    assert!(
        output.status.success(),
        "{}",
        String::from_utf8_lossy(&output.stderr)
    );
    let text = String::from_utf8(output.stdout).unwrap();
    let state = u64::from_le_bytes(*game.save().last_chunk().unwrap());
    for (key, value) in [
        (
            "Terrain",
            format!("{:016x}", terrain_id(game.world().land())),
        ),
        ("Tick", game.world().tick().to_string()),
        ("State", format!("{state:016x}")),
    ] {
        assert!(
            text.lines()
                .any(|line| line.split_whitespace().eq([key, value.as_str()])),
            "expected {key} {value} in {text}"
        );
    }
}

#[test]
fn inspect_uses_saved_starts_and_verifies_the_selected_terrain() {
    let library = Library::new();
    let mut game = library.opening("original", "HostField");
    let decoy = library.opening("renamed", "ADecoy");
    assert_eq!(game.world().land(), decoy.world().land());
    assert_ne!(game.save(), decoy.save());
    assert_ne!(
        terrain_id(game.world().land()),
        terrain_id(&Land::flat(32, 16).unwrap())
    );

    let mut recorder = Recorder::start(Vec::new(), &game).unwrap();
    let mut host = Host::new(2).unwrap();
    let mut orders = OrderSource::new(MachineId(0), OrderNo(0)).unwrap();
    let unit = game
        .world()
        .units()
        .find(|u| u.player() == Player(0) && u.is_factory())
        .unwrap()
        .id();
    host.submit(orders.issue(Command::Produce { unit }).unwrap())
        .unwrap();
    for _ in 0..3 {
        let turn = host.seal().unwrap();
        let ticks = game.advance(turn.clone()).unwrap();
        recorder.record(&turn, &ticks).unwrap();
    }
    let save = game.save();
    let tape = recorder.finish().unwrap();
    fs::write(library.0.join("field.save"), &save).unwrap();
    fs::write(library.0.join("field.rec"), &tape).unwrap();

    for file in ["field.save", "field.rec"] {
        check(library.inspect(file, &["--browse", "renamed"]), &game);
        check(
            library.inspect(file, &["--mission", "renamed", "ADecoy"]),
            &game,
        );
        check(
            library.inspect(file, &["--land", "renamed/field.lnd"]),
            &game,
        );
        for flags in [
            &["--browse", "wrong"][..],
            &["--mission", "wrong", "ZLocal"],
            &["--land", "wrong/field.lnd"],
        ] {
            let output = library.inspect(file, flags);
            assert!(!output.status.success(), "accepted {file} with {flags:?}");
        }
    }
    assert_eq!(fs::read(library.0.join("field.save")).unwrap(), save);
    assert_eq!(fs::read(library.0.join("field.rec")).unwrap(), tape);
}
