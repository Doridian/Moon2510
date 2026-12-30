//! Host settings choose the rules. Each peer supplies the installed mission.
use moon2510::archive::Archive;
use moon2510::parameters::Parameters;
use moon2510::replay::Replay;
use moon2510::research::{Mode, Queue};
use moon2510::session::{Session, TICKS_PER_TURN, terrain_id};
use moon2510::skirmish::{installed_builders, start_match};
use moon2510::world::Pos;
use std::collections::BTreeSet;
use std::fs::{self, File};
use std::io;
use std::net::SocketAddr;
use std::path::PathBuf;
use std::process::{Child, Command, Stdio};
use std::time::Duration;

const SEED: u64 = (1 << 32) + 17;
const TURNS: usize = 3;

#[derive(Clone, Copy, Debug)]
enum Join {
    PinnedBuilder,
    BrowseBuilder,
    BrowseMission,
    HiddenBuilder,
}

fn hidden(name: &str) -> bool {
    name.rsplit(['/', '\\']).next().unwrap().starts_with('!')
}

// Pick a later playable map with different terrain so accepting the first
// catalogue entry cannot pass discovery. Both pinned maps must work locally.
fn missions<'a>(
    data: &'a Archive,
    params: Option<&Parameters>,
    case: Join,
) -> io::Result<(&'a str, Session, Option<&'a str>)> {
    let excluded = matches!(case, Join::HiddenBuilder);
    // A normal map with the same terrain could legitimately reproduce a
    // hidden mission's opening. Use terrain absent from the entire catalogue.
    let mut ordinary = BTreeSet::new();
    if excluded {
        for name in data.missions().filter(|n| !hidden(n)) {
            if let Ok((_, land)) = data.mission(name) {
                ordinary.insert(terrain_id(&land));
            }
        }
    }
    let mut names: Vec<_> = data
        .missions()
        .filter(|name| hidden(name) == excluded)
        .collect();
    names.sort_by_cached_key(|name| (name.to_ascii_lowercase(), *name));
    let mut first: Option<(&str, Session)> = None;
    for name in names {
        let Ok((mission, land)) = data.mission(name) else {
            continue;
        };
        if (params.is_none() && mission.starts().len() < 2)
            || (excluded && ordinary.contains(&terrain_id(&land)))
        {
            continue;
        }
        let game = if let Some(params) = params {
            match installed_builders(land, &mission, params, 2, SEED) {
                Ok(game) => game,
                Err(e) if e.kind() == io::ErrorKind::Unsupported => continue,
                Err(e) => return Err(e),
            }
        } else {
            let starts: Vec<_> = mission
                .starts()
                .iter()
                .map(|s| Pos { x: s.x, y: s.y })
                .collect();
            start_match(land, 2, Some(&starts), SEED)?
        };
        if game.finished() {
            continue;
        }
        if excluded {
            return Ok((name, game, None));
        }
        if let Some((host, opening)) = first
            && terrain_id(opening.world().land()) != terrain_id(game.world().land())
        {
            return if matches!(case, Join::PinnedBuilder) {
                Ok((host, opening, Some(name)))
            } else {
                Ok((name, game, None))
            };
        }
        first = Some((name, game));
    }
    panic!("no suitable installed terrain for {case:?}");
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
    wd: PathBuf,
    dir: PathBuf,
    polls: u32,
}

impl Drop for Lobby {
    fn drop(&mut self) {
        let _ = fs::remove_dir_all(&self.dir);
    }
}

impl Lobby {
    fn launch(
        &self,
        name: &'static str,
        mission: Option<&str>,
        builders: bool,
        args: &[&str],
    ) -> Client {
        let mut cmd = Command::new(env!("CARGO_BIN_EXE_moon2510"));
        cmd.current_dir(&self.dir)
            .stdin(Stdio::null())
            .stdout(File::create_new(self.dir.join(format!("{name}.trace"))).unwrap())
            .stderr(File::create_new(self.dir.join(format!("{name}.log"))).unwrap())
            .args(args);
        if let Some(mission) = mission {
            cmd.arg("--mission").arg(&self.wd).arg(mission);
        } else {
            cmd.arg("--browse").arg(&self.wd);
        }
        if builders {
            cmd.arg("--builders");
        }
        let child = cmd
            .args([
                "--auto",
                "--trace",
                "--autosave",
                &format!("{name}.resume"),
                "--save",
                &format!("{name}.save"),
                "--record",
                &format!("{name}.rec"),
            ])
            .spawn()
            .unwrap();
        Client { name, child }
    }

    fn log(&self, name: &str) -> String {
        fs::read_to_string(self.dir.join(format!("{name}.log"))).unwrap()
    }

    fn pause(&mut self, client: &Client) {
        assert!(
            self.polls > 0,
            "timed out waiting for {}: {}",
            client.name,
            self.log(client.name)
        );
        self.polls -= 1;
        std::thread::sleep(Duration::from_millis(10));
    }

    fn address(&mut self, host: &mut Client) -> String {
        loop {
            let log = self.log(host.name);
            if log.contains("Host slot 1. Open guest slots 0") {
                let addr = log
                    .lines()
                    .find_map(|line| line.strip_prefix("Waiting for 1 peer(s) on "))
                    .expect(&log);
                let bound = addr.parse::<SocketAddr>().unwrap();
                assert!(bound.ip().is_loopback() && bound.port() != 0);
                return addr.to_owned();
            }
            assert!(host.child.try_wait().unwrap().is_none(), "{log}");
            self.pause(host);
        }
    }

    fn finish(&mut self, mut client: Client, code: i32) {
        loop {
            if let Some(status) = client.child.try_wait().unwrap() {
                assert_eq!(status.code(), Some(code), "{}", self.log(client.name));
                return;
            }
            self.pause(&client);
        }
    }
}

#[test]
#[ignore = "requires MOON_WD pointing to the installed WDFiles directory"]
fn installed_builder_join_checks_terrain_and_design() -> Result<(), Box<dyn std::error::Error>> {
    exercise(Join::PinnedBuilder)
}

#[test]
#[ignore = "requires MOON_WD pointing to the installed WDFiles directory"]
fn installed_builder_join_browses_for_terrain() -> Result<(), Box<dyn std::error::Error>> {
    exercise(Join::BrowseBuilder)
}

#[test]
#[ignore = "requires MOON_WD pointing to the installed WDFiles directory"]
fn installed_join_browses_for_ordinary_mission() -> Result<(), Box<dyn std::error::Error>> {
    exercise(Join::BrowseMission)
}

#[test]
#[ignore = "requires MOON_WD pointing to the installed WDFiles directory"]
fn installed_hidden_map_needs_an_explicit_mission() -> Result<(), Box<dyn std::error::Error>> {
    exercise(Join::HiddenBuilder)
}

fn exercise(case: Join) -> Result<(), Box<dyn std::error::Error>> {
    let wd = fs::canonicalize(std::env::var_os("MOON_WD").ok_or("missing MOON_WD")?)?;
    let data = Archive::open(&wd)?;
    let browse = matches!(case, Join::BrowseBuilder | Join::BrowseMission);
    let builders = !matches!(case, Join::BrowseMission);
    let params = builders.then(|| data.parameters()).transpose()?;
    let (name, mut game, other) = missions(&data, params.as_ref(), case)?;
    let design = if let Some(params) = &params {
        let queue = Queue::new(2, Mode::Skirmish)?;
        let design = params
            .ground_designs(&queue)?
            .find(|d| !params.is_builder_default(d).unwrap())
            .expect("nondefault opening ED design");
        game = game.with_builder_design(params, design.ids)?;
        Some(design)
    } else {
        None
    };
    let reference = game.with_teams(&[15, 3])?.with_fog()?;
    let dir = std::env::temp_dir().join(format!(
        "moon-join-installed-{case:?}-{}",
        std::process::id()
    ));
    fs::create_dir(&dir)?;
    let mut lobby = Lobby {
        wd,
        dir,
        polls: 6000,
    };
    let seed = SEED.to_string();
    let turns = TURNS.to_string();
    let mut flags = vec![
        "host",
        "127.0.0.1:0",
        "--host-slot",
        "1",
        "--seed",
        &seed,
        "--teams",
        "15,3",
        "--fog",
        "--turns",
        &turns,
    ];
    if let Some(design) = design {
        flags.extend(["--factory-design", design.hull, design.weapon]);
    }
    let mut host = lobby.launch("host", Some(name), builders, &flags);
    let address = lobby.address(&mut host);
    let join = ["join", address.as_str(), "--from-host"];
    let (wrong_builders, diagnostic) = match case {
        Join::PinnedBuilder => (true, "Terrain differs"),
        Join::BrowseBuilder => (false, "Add --builders"),
        Join::BrowseMission => (true, "Omit --builders"),
        Join::HiddenBuilder => (true, "No local skirmish map matches"),
    };
    let wrong = lobby.launch("wrong", other, wrong_builders, &join);
    lobby.finish(wrong, 1);
    let log = lobby.log("wrong");
    assert!(log.contains(diagnostic), "{log}");
    assert!(fs::read(lobby.dir.join("wrong.trace"))?.is_empty());
    for ext in ["save", "rec", "resume", "resume.part"] {
        assert!(!lobby.dir.join(format!("wrong.{ext}")).exists());
    }
    assert!(!lobby.log("host").contains("Accepted slot"));

    let guest = lobby.launch("guest", (!browse).then_some(name), builders, &join);
    lobby.finish(guest, 0);
    lobby.finish(host, 0);
    // The wrong map should have failed locally before guest admission.
    let log = lobby.log("host");
    assert!(!log.contains("Rejected guest"), "{log}");
    assert_eq!(log.matches("Accepted slot 0").count(), 1, "{log}");
    let save = fs::read(lobby.dir.join("guest.save"))?;
    let tape = fs::read(lobby.dir.join("guest.rec"))?;
    assert_eq!(save, fs::read(lobby.dir.join("host.save"))?);
    assert_eq!(tape, fs::read(lobby.dir.join("host.rec"))?);
    for ext in ["trace", "resume"] {
        assert_eq!(
            fs::read(lobby.dir.join(format!("guest.{ext}")))?,
            fs::read(lobby.dir.join(format!("host.{ext}")))?
        );
    }
    let (mut game, mut replay) = Replay::open(reference.world().land().clone(), tape.as_slice())?;
    assert_eq!(game.save(), reference.save());
    for _ in 0..TURNS {
        assert!(replay.advance(&mut game)?.is_some());
    }
    assert!(replay.advance(&mut game)?.is_none());
    assert_eq!(game.world().tick(), (TURNS * TICKS_PER_TURN) as u64);
    assert_eq!(game.world().factory_design(), design.map(|d| d.ids));
    if let Some(design) = design {
        assert!(game.world().matches_factory_design(&design));
    }
    assert_eq!(game.save(), save);
    Ok(())
}
