//! Host settings choose the rules. Each peer supplies the installed mission.
use moon2510::archive::Archive;
use moon2510::parameters::Parameters;
use moon2510::replay::Replay;
use moon2510::research::{Mode, Queue};
use moon2510::session::{Session, TICKS_PER_TURN, terrain_id};
use moon2510::skirmish::installed_builders;
use std::fs::{self, File};
use std::io;
use std::net::SocketAddr;
use std::path::PathBuf;
use std::process::{Child, Command, Stdio};
use std::time::Duration;

const SEED: u64 = (1 << 32) + 17;
const TURNS: usize = 3;

// Both missions must support a builder opening. Otherwise a deployment error
// could mask a failure to compare the map with the host's terrain.
fn missions<'a>(data: &'a Archive, params: &Parameters) -> io::Result<(&'a str, Session, &'a str)> {
    let mut first: Option<(&str, Session)> = None;
    for name in data.missions().filter(|n| !n.contains('!')) {
        let (mission, land) = data.mission(name)?;
        if mission.starts().len() < 2 {
            continue;
        }
        let game = match installed_builders(land, &mission, params, 2, SEED) {
            Ok(game) => game,
            Err(e) if e.kind() == io::ErrorKind::Unsupported => continue,
            Err(e) => return Err(e),
        };
        if game.finished() {
            continue;
        }
        if let Some((host, opening)) = first
            && terrain_id(opening.world().land()) != terrain_id(game.world().land())
        {
            return Ok((host, opening, name));
        }
        first = Some((name, game));
    }
    panic!("expected two distinct installed builder maps");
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
    fn launch(&self, name: &'static str, mission: &str, args: &[&str]) -> Client {
        let child = Command::new(env!("CARGO_BIN_EXE_moon2510"))
            .current_dir(&self.dir)
            .stdin(Stdio::null())
            .stdout(Stdio::null())
            .stderr(File::create_new(self.dir.join(format!("{name}.log"))).unwrap())
            .args(args)
            .arg("--mission")
            .arg(&self.wd)
            .args([mission, "--builders", "--auto"])
            .args([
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
    let wd = fs::canonicalize(std::env::var_os("MOON_WD").ok_or("missing MOON_WD")?)?;
    let data = Archive::open(&wd)?;
    let params = data.parameters()?;
    let (name, game, other) = missions(&data, &params)?;
    let queue = Queue::new(2, Mode::Skirmish)?;
    let design = params
        .ground_designs(&queue)?
        .find(|d| !params.is_builder_default(d).unwrap())
        .expect("nondefault opening ED design");
    let reference = game
        .with_builder_design(&params, design.ids)?
        .with_teams(&[15, 3])?
        .with_fog()?;
    let dir = std::env::temp_dir().join(format!("moon-join-installed-{}", std::process::id()));
    fs::create_dir(&dir)?;
    let mut lobby = Lobby {
        wd,
        dir,
        polls: 6000,
    };
    let mut host = lobby.launch(
        "host",
        name,
        &[
            "host",
            "127.0.0.1:0",
            "--host-slot",
            "1",
            "--factory-design",
            design.hull,
            design.weapon,
            "--seed",
            &SEED.to_string(),
            "--teams",
            "15,3",
            "--fog",
            "--turns",
            &TURNS.to_string(),
        ],
    );
    let address = lobby.address(&mut host);
    let join = ["join", address.as_str(), "--from-host"];
    let wrong = lobby.launch("wrong", other, &join);
    lobby.finish(wrong, 1);
    let log = lobby.log("wrong");
    assert!(log.contains("Terrain differs"), "{log}");
    assert!(!lobby.dir.join("wrong.save").exists());
    assert!(!lobby.dir.join("wrong.rec").exists());
    assert!(!lobby.log("host").contains("Accepted slot"));

    let guest = lobby.launch("guest", name, &join);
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
    let (mut game, mut replay) = Replay::open(reference.world().land().clone(), tape.as_slice())?;
    assert_eq!(game.save(), reference.save());
    for _ in 0..TURNS {
        assert!(replay.advance(&mut game)?.is_some());
    }
    assert!(replay.advance(&mut game)?.is_none());
    assert_eq!(game.world().tick(), (TURNS * TICKS_PER_TURN) as u64);
    assert_eq!(game.world().factory_design(), Some(design.ids));
    assert!(game.world().matches_factory_design(&design));
    assert_eq!(game.save(), save);
    Ok(())
}
