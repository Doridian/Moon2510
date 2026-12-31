//! Host settings choose the rules. Each peer supplies the installed mission.
use moon2510::archive::Archive;
use moon2510::deployment::Deployment;
use moon2510::parameters::Parameters;
use moon2510::replay::Replay;
use moon2510::research::{Mode, Queue};
use moon2510::session::{Session, TICKS_PER_TURN, terrain_id};
use moon2510::skirmish::{installed_builders, start_match};
use moon2510::world::{Player, Pos};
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
    BrowsePlacements,
    PinnedPlacements,
}

#[derive(Clone, Copy)]
enum Units {
    Standard,
    Builders,
    Placements,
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
        units: Units,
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
        match units {
            Units::Standard => {}
            Units::Builders => {
                cmd.arg("--builders");
            }
            Units::Placements => {
                cmd.arg("--placements").arg(&self.wd);
            }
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

    fn address(&mut self, host: &mut Client, host_slot: &str, guest_slot: &str) -> String {
        let seats = format!("Host slot {host_slot}. Open guest slots {guest_slot}");
        loop {
            let log = self.log(host.name);
            if log.lines().any(|s| s == seats) {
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

    fn reject_before_admission(&mut self, client: Client, diagnostic: &str) -> io::Result<()> {
        let name = client.name;
        self.finish(client, 1);
        let log = self.log(name);
        assert!(log.contains(diagnostic), "{log}");
        assert!(fs::read(self.dir.join(format!("{name}.trace")))?.is_empty());
        for ext in ["save", "rec", "resume", "resume.part"] {
            assert!(!self.dir.join(format!("{name}.{ext}")).exists());
        }
        assert!(!self.log("host").contains("Accepted slot"));
        Ok(())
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
fn installed_builder_join_browses_for_sixteen_players() -> Result<(), Box<dyn std::error::Error>> {
    sixteen_players(false)
}

#[test]
#[ignore = "requires MOON_WD pointing to the installed WDFiles directory"]
fn installed_builder_join_browses_for_sixteen_split() -> Result<(), Box<dyn std::error::Error>> {
    sixteen_players(true)
}

fn sixteen_players(split: bool) -> Result<(), Box<dyn std::error::Error>> {
    let wd = fs::canonicalize(std::env::var_os("MOON_WD").ok_or("missing MOON_WD")?)?;
    let data = Archive::open(&wd)?;
    let name = "marenectaris";
    let (mission, land) = data.mission(name)?;
    // Sixteen builders fit on one connected region despite only five markers.
    assert_eq!(mission.starts().len(), 5);
    let params = data.parameters()?;
    let mut reference = installed_builders(land.clone(), &mission, &params, 16, SEED)?;
    let slots = if split { 1u16 << 15 } else { 0 };
    let alternate = if split {
        let queue = Queue::new(2, Mode::Skirmish)?;
        let design = params.ground_design(&queue, "EDUOH1", "EDWCH1")?;
        assert!(!params.is_builder_default(&design)?);
        reference = reference.with_builder_design_slots(&params, design.ids, slots)?;
        Some(design)
    } else {
        None
    };
    reference = reference.with_fog()?;
    let dir = std::env::temp_dir().join(format!("moon-join-wide-{split}-{}", std::process::id()));
    fs::create_dir(&dir)?;
    let mut lobby = Lobby {
        wd,
        dir,
        polls: 6000,
    };
    let bots = (1..15).map(|n| n.to_string()).collect::<Vec<_>>().join(",");
    let seed = SEED.to_string();
    let turns = TURNS.to_string();
    // The only open slot is bit 15. After the first three turns, swap
    // hosts and have each peer load its own copy of the same checkpoint.
    for (host, guest, host_slot, open) in
        [("host", "guest", "0", "15"), ("next", "back", "15", "0")]
    {
        let mut flags = vec!["host", "127.0.0.1:0", "--host-slot", host_slot];
        flags.extend(["--bots", &bots, "--turns", &turns]);
        let fresh = reference.world().tick() == 0;
        if fresh {
            flags.extend(["--players", "16", "--fog", "--seed", &seed]);
            if let Some(design) = alternate {
                flags.extend([
                    "--factory-design",
                    design.hull,
                    design.weapon,
                    "--factory-slots",
                    "15",
                ]);
            }
        } else {
            flags.extend(["--load", "guest.save"]);
        }
        let mut server = lobby.launch(host, Some(name), Units::Builders, &flags);
        let address = lobby.address(&mut server, host_slot, open);
        let mut join = vec!["join", address.as_str(), "--from-host"];
        if !fresh {
            join.extend(["--load", "host.save"]);
        }
        let client = lobby.launch(guest, None, Units::Builders, &join);
        lobby.finish(client, 0);
        lobby.finish(server, 0);
        for (peer, event) in [(guest, "Joined"), (host, "Accepted")] {
            let message = format!("{event} slot {open}");
            let log = lobby.log(peer);
            assert!(log.lines().any(|s| s == message), "{log}");
        }
        let read = |peer, ext| fs::read(lobby.dir.join(format!("{peer}.{ext}")));
        for ext in ["save", "rec", "resume", "trace"] {
            let bytes = read(host, ext)?;
            assert!(!bytes.is_empty());
            assert_eq!(bytes, read(guest, ext)?);
        }
        let tape = read(host, "rec")?;
        let (mut game, mut replay) = Replay::open(land.clone(), tape.as_slice())?;
        assert_eq!(game.save(), reference.save());
        for _ in 0..TURNS {
            assert!(replay.advance(&mut game)?.is_some());
        }
        assert!(replay.advance(&mut game)?.is_none());
        let save = read(host, "save")?;
        assert_eq!(game.save(), save);
        reference = Session::restore(land.clone(), &save)?;
        assert_eq!(reference.next_sequences().len(), 16);
        let world = reference.world();
        assert!(world.matches_factory_economy(&params)?);
        assert_eq!(world.factory_slots(), slots);
        if let Some(design) = alternate {
            for player in world.players() {
                let selected = player == Player(15);
                assert_eq!(world.factory_choice(player), Some(selected));
                assert_eq!(
                    world.factory_design_for(player),
                    selected.then_some(design.ids)
                );
            }
            assert_eq!(
                world.factory_terms_for(Player(15)),
                Some((design.price(), design.ticks()))
            );
        }
    }
    assert_eq!(
        reference.world().tick(),
        (2 * TURNS * TICKS_PER_TURN) as u64
    );
    Ok(())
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

#[test]
#[ignore = "requires MOON_WD pointing to the installed WDFiles directory"]
fn installed_placement_join_browses_for_mare_nectaris() -> Result<(), Box<dyn std::error::Error>> {
    exercise(Join::BrowsePlacements)
}

#[test]
#[ignore = "requires MOON_WD pointing to the installed WDFiles directory"]
fn installed_placement_join_pins_aegean_sea() -> Result<(), Box<dyn std::error::Error>> {
    exercise(Join::PinnedPlacements)
}

fn exercise(case: Join) -> Result<(), Box<dyn std::error::Error>> {
    let wd = fs::canonicalize(std::env::var_os("MOON_WD").ok_or("missing MOON_WD")?)?;
    let data = Archive::open(&wd)?;
    let browse = matches!(
        case,
        Join::BrowseBuilder | Join::BrowseMission | Join::BrowsePlacements
    );
    let units = match case {
        Join::BrowseMission => Units::Standard,
        Join::BrowsePlacements | Join::PinnedPlacements => Units::Placements,
        _ => Units::Builders,
    };
    let params = matches!(units, Units::Builders)
        .then(|| data.parameters())
        .transpose()?;
    let teams: &[u8] = match case {
        Join::BrowsePlacements => &[15, 3, 2, 1, 0],
        Join::PinnedPlacements => &[15, 3, 2, 1],
        _ => &[15, 3],
    };
    let (name, mut game, other) = if matches!(units, Units::Placements) {
        let name = if browse { "marenectaris" } else { "aegeansea" };
        let (mission, land) = data.mission(name)?;
        let deployment = Deployment::read(land, &mission, &data.parameters()?, SEED)?;
        let game = deployment.start(teams.len().try_into()?)?;
        // An ordinary mission with the same terrain cannot reproduce the roster.
        (name, game, Some(name))
    } else {
        missions(&data, params.as_ref(), case)?
    };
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
    let reference = game.with_teams(teams)?.with_fog()?;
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
    let players = teams.len().to_string();
    let bots = (2..teams.len())
        .map(|slot| slot.to_string())
        .collect::<Vec<_>>()
        .join(",");
    let teams = teams
        .iter()
        .map(u8::to_string)
        .collect::<Vec<_>>()
        .join(",");
    let mut flags = vec![
        "host",
        "127.0.0.1:0",
        "--host-slot",
        "1",
        "--seed",
        &seed,
        "--teams",
        &teams,
        "--fog",
        "--turns",
        &turns,
    ];
    if !bots.is_empty() {
        flags.extend(["--players", &players, "--bots", &bots]);
    }
    if let Some(design) = design {
        flags.extend(["--factory-design", design.hull, design.weapon]);
    }
    let mut host = lobby.launch("host", Some(name), units, &flags);
    let address = lobby.address(&mut host, "1", "0");
    let join = ["join", address.as_str(), "--from-host"];
    let (wrong_units, diagnostic) = match case {
        Join::PinnedBuilder => (Units::Builders, "Terrain differs"),
        Join::BrowseBuilder => (Units::Standard, "Add --builders"),
        Join::BrowseMission => (Units::Builders, "Omit --builders"),
        Join::HiddenBuilder => (Units::Builders, "No local skirmish map matches"),
        Join::BrowsePlacements | Join::PinnedPlacements => (Units::Standard, "--placements"),
    };
    let wrong = lobby.launch("wrong", other, wrong_units, &join);
    lobby.reject_before_admission(wrong, diagnostic)?;
    if matches!(case, Join::PinnedPlacements) {
        // Both placements support four players. A valid local deployment
        // on the wrong terrain must still fail before admission.
        let other = lobby.launch("other", Some("marenectaris"), Units::Placements, &join);
        lobby.reject_before_admission(other, "Terrain differs")?;
    }

    let guest = lobby.launch("guest", (!browse).then_some(name), units, &join);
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
    if matches!(case, Join::BrowsePlacements) {
        // All three placed LCUFG3 units carry four linked launchers.
        assert_eq!(
            game.world()
                .units()
                .filter(|u| u.linked_guns() == 4)
                .count(),
            3
        );
    }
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
