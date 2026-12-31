//! Exercise the actual binary, including interrupted recordings and fresh
//! connections. A host using port zero announces its assigned address.
use std::fs;
use std::io::{BufRead, BufReader};
use std::path::Path;
use std::process::{Command, Output, Stdio};

#[path = "support/native.rs"]
mod native;

// A previous interrupted run may have used the same process ID.
// Never reuse or remove that run's recovery files.
fn fresh_dir(label: &str) -> std::path::PathBuf {
    let pid = std::process::id();
    for suffix in 0..1024 {
        let dir = std::env::temp_dir().join(format!("moon-{label}-{pid}-{suffix}"));
        match fs::create_dir(&dir) {
            Ok(()) => return dir,
            Err(e) if e.kind() == std::io::ErrorKind::AlreadyExists => continue,
            Err(e) => panic!("cannot create {}: {e}", dir.display()),
        }
    }
    panic!("no free recovery test directory for {label}")
}

fn client(dir: &Path) -> Command {
    let mut command = Command::new(env!("CARGO_BIN_EXE_moon2510"));
    command
        .current_dir(dir)
        .stdin(Stdio::null())
        .stdout(Stdio::piped())
        .stderr(Stdio::piped());
    command
}

fn check(output: &Output) {
    assert!(
        output.status.success(),
        "{}",
        String::from_utf8_lossy(&output.stderr)
    );
}

fn connect(
    dir: &Path,
    name: &str,
    host: usize,
    files: Option<[&str; 3]>,
    limits: [u32; 3],
) -> [Output; 3] {
    connect_map(
        dir,
        name,
        host,
        files.map_or(Start::New, Start::Recover),
        limits.map(Some),
        None,
        |_| {},
    )
}

#[derive(Clone, Copy)]
enum Start<'a, const N: usize> {
    New,
    Load([&'a str; N]),
    Recover([&'a str; N]),
}

fn connect_map<const N: usize>(
    dir: &Path,
    name: &str,
    host: usize,
    start: Start<'_, N>,
    limits: [Option<u32>; N],
    mission: Option<(&str, &Path)>,
    before_guests: impl FnOnce(&mut std::process::Child),
) -> [Output; N] {
    let launch = |slot: usize, addr: &str| {
        let mut cmd = client(dir);
        if slot == host {
            cmd.args(["host", addr]);
        } else {
            cmd.args(["join", addr, "--slot", &slot.to_string()]);
        }
        if let Some((flag, wd)) = mission {
            cmd.arg(flag).arg(wd);
        } else {
            cmd.arg("--arena");
        }
        match start {
            Start::New => cmd.args(["--seed", "12", "--players", &N.to_string(), "--fog"]),
            Start::Load(paths) => cmd.args(["--load", paths[slot]]),
            Start::Recover(paths) => cmd.args(["--recover", paths[slot]]),
        };
        let stem = format!("{name}-{slot}");
        if let Some(turns) = limits[slot] {
            cmd.args(["--turns", &turns.to_string()]);
        }
        cmd.args([
            "--auto",
            "--trace",
            "--host-slot",
            &host.to_string(),
            "--autosave",
            &format!("{stem}.resume"),
            "--save",
            &format!("{stem}.save"),
            "--record",
            &format!("{stem}.rec"),
        ]);
        cmd.spawn().unwrap()
    };
    let mut server = launch(host, "127.0.0.1:0");
    let mut address = String::new();
    BufReader::new(server.stderr.as_mut().unwrap())
        .read_line(&mut address)
        .unwrap();
    let address = address
        .trim()
        .strip_prefix(&format!("Waiting for {} peer(s) on ", N - 1))
        .expect("listening host");
    before_guests(&mut server);
    let mut server = Some(server);
    let peers: [_; N] = std::array::from_fn(|slot| {
        if slot == host {
            server.take().unwrap()
        } else {
            launch(slot, address)
        }
    });
    peers.map(|peer| peer.wait_with_output().unwrap())
}

#[test]
fn manual_guests_finish_at_the_hosts_limit_after_load_and_rollback() {
    use moon2510::{land::Land, session::Session};

    let dir = fresh_dir("turn-limit");
    let leg = |name: &str, host: usize, start, turns: u32, tick: u64| {
        let mut limits = [None; 3];
        limits[host] = Some(turns);
        limits[(host + 1) % 3] = Some(turns + 10);
        let peers = connect_map(&dir, name, host, start, limits, None, |_| {});
        let read = |slot, ext| fs::read(dir.join(format!("{name}-{slot}.{ext}"))).unwrap();
        for (slot, peer) in peers.iter().enumerate() {
            check(peer);
            assert_eq!(peer.stdout, peers[host].stdout);
            if slot != host {
                let err = String::from_utf8_lossy(&peer.stderr);
                assert!(
                    err.contains(&format!("Using host turn limit {turns}")),
                    "{err}"
                );
                assert!(!err.contains("disconnected"), "{err}");
            }
            for ext in ["rec", "save", "resume"] {
                assert!(read(slot, ext) == read(host, ext), "{name}-{slot}.{ext}");
            }
        }
        let game = Session::restore(Land::arena(), &read(host, "save")).unwrap();
        assert_eq!(game.world().tick(), tick);
    };
    leg("open", 0, Start::New, 3, 15);
    leg(
        "load",
        1,
        Start::Load(["open-0.save", "open-1.save", "open-2.save"]),
        1,
        20,
    );
    // Slot zero missed the turn. Count two turns from the common tick 15,
    // even for the replacement host whose local file was at tick 20.
    leg(
        "resume",
        2,
        Start::Recover(["open-0.resume", "load-1.resume", "load-2.resume"]),
        2,
        25,
    );
    leg("zero", 0, Start::Load(["resume-0.save"; 3]), 0, 25);
    fs::remove_dir_all(dir).unwrap();
}

#[test]
fn broken_trace_keeps_the_match_and_recording_in_sync() {
    let dir = fresh_dir("trace");
    let [host, guest, other] =
        connect_map(&dir, "trace", 0, Start::New, [Some(3); 3], None, |host| {
            // Even the first trace write must fail.
            drop(host.stdout.take().unwrap());
        });
    check(&guest);
    check(&other);
    assert_eq!(host.status.code(), Some(1));
    let diagnostic = String::from_utf8_lossy(&host.stderr);
    assert!(diagnostic.contains("trace"), "{diagnostic}");
    assert!(!diagnostic.contains("panicked"), "{diagnostic}");
    for ext in ["rec", "save", "resume"] {
        let confirmed = fs::read(dir.join(format!("trace-0.{ext}"))).unwrap();
        for slot in [1, 2] {
            assert!(
                fs::read(dir.join(format!("trace-{slot}.{ext}"))).unwrap() == confirmed,
                "host and guest {slot} differ on {ext}"
            );
        }
    }
    let replay = client(&dir)
        .args(["replay", "trace-0.rec", "--arena", "--trace"])
        .output()
        .unwrap();
    check(&replay);
    assert_eq!(replay.stdout, guest.stdout);
    assert_eq!(replay.stdout, other.stdout);
    assert_eq!(replay.stdout.split_inclusive(|&b| b == b'\n').count(), 15);
    fs::remove_dir_all(dir).unwrap();
}

fn closed_pipe() -> Stdio {
    let (read, write) = std::io::pipe().unwrap();
    drop(read);
    write.into()
}

#[test]
fn help_reports_a_closed_pipe_without_panicking() {
    let output = Command::new(env!("CARGO_BIN_EXE_moon2510"))
        .arg("--help")
        .stdout(closed_pipe())
        .output()
        .unwrap();
    assert_eq!(output.status.code(), Some(1));
    let diagnostic = String::from_utf8_lossy(&output.stderr);
    assert!(diagnostic.contains("moon2510:"), "{diagnostic}");
    assert!(!diagnostic.contains("panicked"), "{diagnostic}");
}

#[test]
fn closed_pipe_at_prompt_keeps_the_checkpoint_playable() {
    let dir = fresh_dir("prompt");
    let play = client(&dir)
        .args(["play", "--record", "prompt.rec"])
        .stdout(closed_pipe())
        .output()
        .unwrap();
    assert_eq!(play.status.code(), Some(1));
    let replay = client(&dir)
        .args(["replay", "prompt.rec", "--trace"])
        .output()
        .unwrap();
    check(&replay);
    assert!(replay.stdout.is_empty());
    fs::remove_dir_all(dir).unwrap();
}

#[test]
fn failed_autosave_preserves_recording_of_confirmed_turn() {
    let dir = fresh_dir("autosave");
    for output in connect(&dir, "before", 0, None, [1; 3]) {
        check(&output);
    }
    let files = ["before-0.resume", "before-1.resume", "before-2.resume"];
    let prior = fs::read(dir.join(files[1])).unwrap();

    // Introduce the conflict after preflight but before any guest joins.
    // The host can create its initial checkpoint, but cannot rotate it
    // after all peers confirm the next turn.
    let part = dir.join("fault-1.resume.part");
    let [guest, host, other] = connect_map(
        &dir,
        "fault",
        1,
        Start::Recover(files),
        [Some(1); 3],
        None,
        |_| {
            fs::write(&part, b"stale").unwrap();
        },
    );
    check(&guest);
    check(&other);
    assert!(!host.status.success());
    let diagnostic = String::from_utf8_lossy(&host.stderr);
    assert!(
        diagnostic.contains("cannot update recovery file fault-1.resume"),
        "{diagnostic}"
    );
    assert_eq!(fs::read(part).unwrap(), b"stale");
    assert_eq!(fs::read(dir.join(files[1])).unwrap(), prior);
    assert_eq!(fs::read(dir.join("fault-1.resume")).unwrap(), prior);
    assert_ne!(fs::read(dir.join("fault-0.resume")).unwrap(), prior);

    let recording = fs::read(dir.join("fault-1.rec")).unwrap();
    for slot in [0, 2] {
        assert!(
            fs::read(dir.join(format!("fault-{slot}.rec"))).unwrap() == recording,
            "host recording differs from guest {slot}"
        );
    }
    let replay = client(&dir)
        .args([
            "replay",
            "fault-1.rec",
            "--arena",
            "--trace",
            "--save",
            "verified.save",
        ])
        .output()
        .unwrap();
    check(&replay);
    assert_eq!(replay.stdout, guest.stdout);
    assert_eq!(replay.stdout, other.stdout);
    assert_eq!(
        fs::read(dir.join("verified.save")).unwrap(),
        fs::read(dir.join("fault-0.save")).unwrap()
    );
    fs::remove_dir_all(dir).unwrap();
}

#[test]
fn reconnect_after_disconnect_with_a_different_host() {
    let dir = fresh_dir("reconnect");
    let run = |args: &[&str]| {
        let result = client(&dir).args(args).output().unwrap();
        check(&result);
        result.stdout
    };
    let full = run(&[
        "demo",
        "--arena",
        "--seed",
        "12",
        "--players",
        "3",
        "--fog",
        "--trace",
        "--save",
        "offline.save",
    ]);
    let prefix = connect(&dir, "break", 0, None, [200, 200, 7]);
    for (slot, result) in prefix.iter().enumerate() {
        // The third participant exits while the other two are still playing.
        assert_eq!(result.status.success(), slot == 2);
        assert_eq!(result.stdout, prefix[2].stdout);
        let verified = run(&["replay", &format!("break-{slot}.rec"), "--arena", "--trace"]);
        assert_eq!(result.stdout, verified);
    }
    assert_eq!(
        prefix[2].stdout.split_inclusive(|&b| b == b'\n').count(),
        35
    );
    // Construct the one-turn skew of a lost final acknowledgement.
    let files = ["break-0.resume", "break-1.resume", "break-2.resume"];
    for output in connect(&dir, "plus", 1, Some(files), [1; 3]) {
        check(&output);
    }
    let skew = ["plus-0.resume", "break-1.resume", "plus-2.resume"];
    let final_peers = connect(&dir, "end", 2, Some(skew), [200; 3]);
    let offline = fs::read(dir.join("offline.save")).unwrap();
    for (slot, result) in final_peers.iter().enumerate() {
        check(result);
        let err = String::from_utf8_lossy(&result.stderr);
        assert!(err.contains("Reconnected at tick 35"), "{err}");
        assert_eq!(err.contains("Rolled back"), slot != 1);
        let mut trace = prefix[2].stdout.clone();
        trace.extend(&result.stdout);
        assert_eq!(trace, full);
        assert_eq!(
            fs::read(dir.join(format!("end-{slot}.save"))).unwrap(),
            offline
        );
        let replayed = run(&["replay", &format!("end-{slot}.rec"), "--arena", "--trace"]);
        assert_eq!(replayed, result.stdout);
    }
    if let Some(out) = std::env::var_os("MOON_TEST_OUTPUT") {
        for name in ["break-1.resume", "plus-0.resume", "end-2.resume"] {
            let bytes = fs::read(dir.join(name)).unwrap();
            for slot in 0..3 {
                let prefix = name.split_once('-').unwrap().0;
                assert_eq!(
                    fs::read(dir.join(format!("{prefix}-{slot}.resume"))).unwrap(),
                    bytes
                );
            }
            let mut file = fs::File::create_new(Path::new(&out).join(name)).unwrap();
            std::io::Write::write_all(&mut file, &bytes).unwrap();
        }
    }
    fs::remove_dir_all(dir).unwrap();
}

#[test]
#[ignore = "set a native interchange root and allow loopback sockets"]
fn interchange_flight_handoff() {
    let builds = native::native_outputs().expect("missing native artifact root");
    let [first, second, reference] = native::roles(&builds);
    let dir = fresh_dir("flight");
    for (target, platform) in [("0", first), ("1", second), ("offline", reference)] {
        fs::copy(platform.join("flight-mid.save"), dir.join(target)).unwrap();
    }
    let run = |args: &[&str]| {
        let result = client(&dir)
            .args(args)
            .args(["--arena", "--trace"])
            .output()
            .unwrap();
        check(&result);
        result.stdout
    };
    // Tick 25 is mid-ascent with both weapons cooling down. At tick 30
    // the aircraft has just reached altitude but has yet to move.
    let reference = run(&[
        "demo",
        "--load",
        "offline",
        "--turns",
        "40",
        "--save",
        "final.save",
    ]);
    let mut trace = Vec::new();
    let mut leg = |name: &str, host, start, turns, tick: Option<u32>| {
        let peers = connect_map(&dir, name, host, start, [Some(turns); 2], None, |_| {});
        for (slot, p) in peers.iter().enumerate() {
            check(p);
            if let Some(t) = tick {
                let err = String::from_utf8_lossy(&p.stderr);
                assert!(err.contains(&format!("Reconnected at tick {t}")), "{err}");
            }
            assert_eq!(p.stdout, peers[0].stdout);
            assert_eq!(run(&["replay", &format!("{name}-{slot}.rec")]), p.stdout);
        }
        for suffix in ["rec", "resume", "save"] {
            let read = |slot| fs::read(dir.join(format!("{name}-{slot}.{suffix}"))).unwrap();
            assert!(read(0) == read(1), "{name} {suffix}");
        }
        trace.extend_from_slice(&peers[0].stdout);
    };
    leg("rise", 0, Start::Load(["0", "1"]), 1, None);
    leg(
        "fly",
        1,
        Start::Recover(["rise-0.resume", "rise-1.resume"]),
        4,
        Some(30),
    );
    leg(
        "finish",
        0,
        Start::Recover(["fly-0.resume", "fly-1.resume"]),
        35,
        Some(50),
    );
    assert_eq!(trace, reference);
    assert!(
        fs::read(dir.join("finish-0.save")).unwrap() == fs::read(dir.join("final.save")).unwrap()
    );
    fs::remove_dir_all(dir).unwrap();
}

#[test]
#[ignore = "set a native interchange root and allow loopback sockets"]
fn interchange_recovery() {
    let builds = native::native_outputs().expect("missing native artifact root");
    let [first, second, reference] = native::roles(&builds);
    let dir = fresh_dir("interchange");
    for (slot, path) in [
        second.join("plus-0.resume"),
        reference.join("break-1.resume"),
        first.join("plus-0.resume"),
    ]
    .iter()
    .enumerate()
    {
        fs::copy(path, dir.join(slot.to_string())).unwrap();
    }
    let expected = fs::read(reference.join("end-2.resume")).unwrap();
    let peers = connect(&dir, "mixed", 2, Some(["0", "1", "2"]), [200; 3]);
    for (slot, peer) in peers.iter().enumerate() {
        check(peer);
        let stderr = String::from_utf8_lossy(&peer.stderr);
        assert!(stderr.contains("Reconnected at tick 35"), "{stderr}");
        assert_eq!(stderr.contains("Rolled back"), slot != 1);
        assert!(fs::read(dir.join(format!("mixed-{slot}.resume"))).unwrap() == expected);
    }
    fs::remove_dir_all(dir).unwrap();
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ucs5_contact_recovery() {
    // First contact at 2,217.
    recover_mission::<3>("--ucs5", 2215);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ucs6_transfer_recovery() {
    // Truck ownership changes at 59,767, then LC arrives at 59,788.
    recover_mission::<3>("--ucs6", 59_765);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ed3_relief_recovery() {
    recover_mission::<2>("--ed3", 65);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_lc4_capture_recovery() {
    // HQ capture is recognized at 3529. Roll back the launch of the final strike.
    recover_mission::<2>("--lc4", 3525);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_lc5_contact_recovery() {
    // The observer finds the neutral base at 18392. Replaying that turn
    // must launch the same ambush and transfer control on the same tick.
    recover_mission::<2>("--lc5", 18_390);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_lc6_radar_recovery() {
    // Release at 2127 changes the truck's owner without a casualty.
    recover_mission::<2>("--lc6", 2125);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ucs_scout_recovery() {
    // Replay the briefing transition at tick 84 with the expanded roster.
    recover_mission::<2>("--ucs", 80);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ucs3_air_recovery() {
    // Six planes arrive at 7,433 after the fifth building.
    recover_mission::<2>("--ucs3", 7_440);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ucs4_escort_recovery() {
    // The second pair in each group of escorts carries independent launchers.
    recover_mission::<2>("--ucs4", 57_460);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ed1_refinery_recovery() {
    recover_ed_ore(1, &[EdEvent::Delivery, EdEvent::Sale]);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ed1_mine_recovery() {
    recover_ed_ore(
        1,
        &[EdEvent::Extraction, EdEvent::Reservation, EdEvent::Pickup],
    );
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ed2_home_ore_recovery() {
    // Deliver both home carriers before building the mine. Roll back
    // extraction, a contested pickup, then the close of a sale.
    recover_ed_ore(
        2,
        &[
            EdEvent::Extraction,
            EdEvent::Reservation,
            EdEvent::Pickup,
            EdEvent::Sale,
        ],
    );
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ed10_parallel_sales_recovery() {
    recover_ed_ore(10, &[EdEvent::Unloading, EdEvent::ParallelSales]);
}

#[derive(Clone, Copy, Debug)]
enum EdEvent {
    Extraction,
    Reservation,
    Pickup,
    Delivery,
    Sale,
    Unloading,
    ParallelSales,
}

impl EdEvent {
    // The first host plays three turns from this checkpoint. The next
    // five ticks must include the event on both replacement hosts.
    fn checkpoint(self, w: &moon2510::world::World) -> bool {
        use moon2510::world::{Building, Player, World};
        let due = |tick: u16| {
            w.ed_mining()
                .is_some_and(|(progress, _)| (progress + 16..=progress + 20).contains(&tick))
        };
        match self {
            Self::Extraction => due(World::ED_EXTRACTION_TICKS),
            // The first load waits for the refinery to be built. On the
            // second cycle the carrier returns before the mine is ready.
            Self::Reservation => w.income(Player(1)) > 0 && due(World::ED_MINE_TICKS),
            Self::Pickup | Self::Delivery => {
                let (kind, tick) = if matches!(self, Self::Pickup) {
                    (Building::Mine, World::ED_PICKUP_TICK)
                } else {
                    (Building::Refinery, World::ED_DELIVERY_TICK)
                };
                w.units().any(|u| {
                    w.ed_transfer_at(u.id()).is_some_and(|(id, elapsed)| {
                        (elapsed + 16..=elapsed + 20).contains(&tick)
                            && w.unit(id).unwrap().building() == Some(kind)
                    })
                })
            }
            Self::Sale => matches!(w.ed_refining(), Some((_, 31..=34))),
            // Resume at elapsed 28–31 with no earlier load in the queue.
            // The rollback includes both staging and the first payment.
            Self::Unloading => w.units().any(|u| {
                matches!(w.ed_unloading_at(u.id()), Some(13..=16))
                    && w.ed_refining_at(u.id()).is_none()
                    && w.powered(u.id())
            }),
            // Leave both sales at least twenty installments before closing.
            Self::ParallelSales => {
                w.units()
                    .filter(|u| {
                        u.building() == Some(Building::Refinery)
                            && matches!(w.ed_refining_at(u.id()), Some((1.., 0..=30)))
                            && w.powered(u.id())
                    })
                    .count()
                    >= 2
            }
        }
    }
}

fn recover_ed_ore(number: u8, events: &[EdEvent]) {
    use moon2510::{
        archive::Archive,
        objective::Objective,
        session::Session,
        skirmish::{delivery_order, ed10_orders, mission_bot},
        turns::{Host, MachineId, OrderSource},
        world::Player,
    };
    let wd = fs::canonicalize(std::env::var_os("MOON_WD").unwrap()).unwrap();
    let data = Archive::open(&wd).unwrap();
    let (mission, land) = data.mission(&format!("!ds_edmission{number}")).unwrap();
    let params = data.parameters().unwrap();
    let mut game = match number {
        1 => Session::ed1(land, &mission, &params, &data, 12),
        2 => Session::ed2(land, &mission, &params, &data, 12)
            .unwrap()
            .with_pad_manifest(0, 2),
        10 => Session::ed10(land, &mission, &params, &data, 12),
        _ => unreachable!(),
    }
    .unwrap()
    .with_fog()
    .unwrap();
    let flag = format!("--ed{number}");
    // ED1 grants the builder at 21,680 under fog. Require the ore events
    // before the first raid at 26,480, including the second mine cycle.
    let deadline = if number == 1 { 26_480 } else { 18_400 };
    for &event in events {
        while !event.checkpoint(game.world()) {
            assert!(
                !game.finished() && game.world().tick() < deadline,
                "ED{number} missing {event:?} at tick {}",
                game.world().tick()
            );
            // ED10's preplaced mines work through the opening briefing.
            if number == 10 && game.world().tick() == 195 {
                let w = game.world();
                let ready = w.units().filter(|u| {
                    matches!(w.ed_mining_at(u.id()), Some((192, 1..=8))) && w.powered(u.id())
                });
                assert!(ready.count() >= 2);
                assert_eq!(w.income(Player(1)), 0);
            }
            let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
            for player in [Player(0), Player(1)] {
                let mut source = OrderSource::new(
                    MachineId(player.0),
                    game.next_sequences()[usize::from(player.0)],
                )
                .unwrap();
                // The CLI reserves the builder's turn for the landing zone.
                let orders = match game.objective() {
                    Objective::Ed10(m) => ed10_orders(game.world(), player, m),
                    _ => delivery_order(&game, player)
                        .map_or_else(|| mission_bot(&game, player), |order| vec![order]),
                };
                for order in orders {
                    host.submit(source.issue(order).unwrap()).unwrap();
                }
            }
            game.advance(host.seal().unwrap()).unwrap();
        }
        let frontier = u32::try_from(game.world().tick()).unwrap() + 15;
        recover_from_map::<2>(&flag, frontier, Opening::EdOre(number, event, game.save()));
    }
}

fn check_ed_ore(
    wd: &Path,
    dir: &Path,
    frontier: u32,
    last_peer: usize,
    number: u8,
    event: EdEvent,
) {
    use moon2510::{
        archive::Archive,
        replay::Replay,
        world::{Player, World},
    };
    let (_, land) = Archive::open(wd)
        .unwrap()
        .mission(&format!("!ds_edmission{number}"))
        .unwrap();
    let before = fs::read(dir.join("before-0.save")).unwrap();
    let after = fs::read(dir.join("after-0.save")).unwrap();
    for (path, continuing) in [
        ("after-0.rec".to_owned(), false),
        (format!("finish-{last_peer}.rec"), true),
    ] {
        let (mut game, mut replay) =
            Replay::open(land.clone(), fs::File::open(dir.join(path)).unwrap()).unwrap();
        assert!(game.save() == before);
        let w = game.world().clone();
        assert!(w.fog_enabled());
        assert!(w.timed_ed_economy());
        assert_eq!(w.tick(), u64::from(frontier));
        game.capture_frames();
        assert!(replay.advance(&mut game).unwrap().is_some());
        assert!(game.save() == after);
        if number == 2 {
            // No base-produced carrier can stand in for a missing shipment.
            let home = |world: &World| [1, 0].map(|i| world.pad_carrier_id(i).unwrap());
            let ids = home(&w);
            assert_eq!(home(game.world()), ids);
            for world in [&w, game.world()] {
                assert_eq!(world.pad_carriers_in_transit(), 0);
                let carriers = world
                    .units()
                    .filter(|u| u.player() == Player(1) && u.is_carrier())
                    .map(|u| u.id());
                assert!(carriers.eq(ids));
            }
        }
        match event {
            EdEvent::Sale => check_refinery(&w, &game),
            EdEvent::Unloading | EdEvent::ParallelSales => check_ed10_refineries(&w, &game, event),
            EdEvent::Extraction | EdEvent::Reservation => check_mine(&w, &game, event),
            EdEvent::Pickup | EdEvent::Delivery => {
                check_transfer(&w, &mut game, &mut replay, event, continuing);
            }
        }
    }
}

fn check_transfer(
    before: &moon2510::world::World,
    game: &mut moon2510::session::Session,
    replay: &mut moon2510::replay::Replay<fs::File>,
    event: EdEvent,
    continuing: bool,
) {
    use moon2510::world::{Building, Player, World};
    let pickup = matches!(event, EdEvent::Pickup);
    let (kind, transfer) = if pickup {
        (Building::Mine, World::ED_PICKUP_TICK)
    } else {
        (Building::Refinery, World::ED_DELIVERY_TICK)
    };
    let (carrier, site, elapsed) = before
        .units()
        .find_map(|u| {
            let (site, elapsed) = before.ed_transfer_at(u.id())?;
            (before.unit(site)?.building() == Some(kind)).then_some((u, site, elapsed))
        })
        .unwrap();
    assert!((elapsed + 1..=elapsed + 5).contains(&transfer));
    let load = if pickup {
        assert_eq!(carrier.cargo(), 0);
        let (progress, ore) = before.ed_mining_at(site).unwrap();
        assert_eq!(progress, World::ED_MINE_TICKS);
        ore
    } else {
        assert_eq!(before.ed_unloading_at(site), None);
        carrier.cargo()
    };
    assert!(load > 0);
    // Both recordings cover the handoff. The longer replay also covers
    // retraction and, at the refinery, the first paid installment.
    let staged = World::ED_DELIVERY_TICK + World::ED_UNLOAD_TICKS;
    let end = if !continuing {
        elapsed + 5
    } else if pickup {
        World::ED_TRANSFER_TICKS
    } else {
        staged + 1
    };
    for tick in elapsed + 1..=end {
        let frame = usize::from(tick - elapsed - 1) % 5;
        if frame == 0 && tick > elapsed + 1 {
            assert!(replay.advance(game).unwrap().is_some());
        }
        let w = game.frame(frame);
        let unit = w.unit(carrier.id()).unwrap();
        if tick <= World::ED_TRANSFER_TICKS {
            assert_eq!(unit.pos(), carrier.pos());
            assert_eq!(
                w.ed_transfer_at(unit.id()),
                (tick < World::ED_TRANSFER_TICKS).then_some((site, tick))
            );
            assert!(!w.units().any(|other| {
                other.id() != carrier.id()
                    && w.ed_transfer_at(other.id())
                        .is_some_and(|(id, _)| id == site)
            }));
        }
        let cargo = if tick < transfer {
            carrier.cargo()
        } else if pickup {
            load
        } else {
            0
        };
        assert_eq!(unit.cargo(), cargo);
        if pickup {
            let expected = if tick < transfer {
                (World::ED_MINE_TICKS, load)
            } else {
                (u16::from(tick - transfer), 0)
            };
            assert_eq!(w.ed_mining_at(site), Some(expected));
        } else {
            assert_eq!(
                w.ed_unloading_at(site),
                tick.checked_sub(transfer).filter(|_| tick < staged)
            );
            assert_eq!(
                w.ed_refining_at(site),
                tick.checked_sub(staged).map(|n| (1, n))
            );
            assert_eq!(
                w.income(Player(1)),
                before.income(Player(1)) + 5 * u32::from(tick > staged)
            );
        }
    }
}

fn check_ed10_refineries(
    before: &moon2510::world::World,
    game: &moon2510::session::Session,
    event: EdEvent,
) {
    use moon2510::world::{Building, Player};
    let ed = Player(1);
    let sites: Vec<_> = before
        .units()
        .filter(|u| u.player() == ed && u.building() == Some(Building::Refinery))
        .map(|u| u.id())
        .collect();
    assert_eq!(sites.len(), 4);
    if matches!(event, EdEvent::Unloading) {
        let (site, elapsed) = sites
            .iter()
            .find_map(|&site| {
                let elapsed = before.ed_unloading_at(site)?;
                ((28..=31).contains(&elapsed)
                    && before.ed_refining_at(site).is_none()
                    && before.powered(site))
                .then_some((site, elapsed))
            })
            .unwrap();
        let staged = usize::from(31 - elapsed);
        assert_eq!(game.frame(staged).ed_refining_at(site), Some((1, 0)));
        assert_eq!(game.frame(staged + 1).ed_refining_at(site), Some((1, 1)));
    }
    let mut previous = before;
    for frame in 0..5 {
        let current = game.frame(frame);
        let mut paying = 0;
        for &site in &sites {
            let (mut queued, mut paid) = previous.ed_refining_at(site).unwrap_or_default();
            let elapsed = previous.ed_unloading_at(site);
            if !previous.powered(site) {
                assert_eq!(current.ed_unloading_at(site), elapsed);
            } else {
                // Staging takes 32 powered ticks after the carrier transfers ore.
                if paid == 50 {
                    queued -= 1;
                    paid = 0;
                } else if queued != 0 {
                    paying += 1;
                    paid += 1;
                }
                match elapsed {
                    Some(n @ 0..=30) => assert_eq!(current.ed_unloading_at(site), Some(n + 1)),
                    _ => {
                        queued += u32::from(elapsed == Some(31));
                        // A transfer starts the unloading timer at zero.
                        assert!(matches!(current.ed_unloading_at(site), None | Some(0)));
                    }
                }
            }
            assert_eq!(
                current.ed_refining_at(site),
                (queued != 0).then_some((queued, paid)),
                "{site:?}"
            );
        }
        if matches!(event, EdEvent::ParallelSales) {
            assert!(paying >= 2);
        }
        assert_eq!(current.income(ed), previous.income(ed) + 5 * paying);
        previous = current;
    }
}

fn check_mine(before: &moon2510::world::World, game: &moon2510::session::Session, event: EdEvent) {
    use moon2510::world::{Building, Command as Order, Player, World};
    let ed = Player(1);
    let mine = before
        .units()
        .find(|u| u.player() == ed && u.building() == Some(Building::Mine))
        .unwrap();
    assert!(before.powered(mine.id()));
    let vein = before.mine_deposit(mine.pos()).unwrap();
    let resources = before.resources(vein);
    let (progress, stored) = before.ed_mining().unwrap();
    if matches!(event, EdEvent::Extraction) {
        if before.ed1() {
            assert!(!before.units().any(|u| u.player() == ed && u.is_carrier()));
        }
        assert_eq!(stored, 0);
        assert!((1..=5).contains(&(World::ED_EXTRACTION_TICKS - progress)));
    } else {
        assert!(stored > 0);
        assert!((1..=5).contains(&(World::ED_MINE_TICKS - progress)));
    }
    let mut reserved = None;
    for step in 1u16..=5 {
        let w = game.frame(usize::from(step - 1));
        assert!(w.powered(mine.id()));
        let tick = progress + step;
        assert!(
            !w.units()
                .any(|u| u.player() == ed && u.is_carrier() && u.cargo() > 0)
        );
        if matches!(event, EdEvent::Reservation) {
            // The first eligible carrier holds the dock. Ore stays at
            // the mine until its arm reaches the pickup frame.
            assert_eq!(w.resources(vein), resources);
            assert_eq!(
                w.ed_mining(),
                Some((tick.min(World::ED_MINE_TICKS), stored))
            );
            if tick == World::ED_MINE_TICKS {
                let first = w.units().find(|u| {
                    let pos = u.pos();
                    u.is_carrier()
                        && u.player() == ed
                        && matches!(u.command(), Some(Order::Harvest { at, .. }) if at == mine.pos())
                        && mine.tiles().any(|p| p.x.abs_diff(pos.x) <= 1 && p.y.abs_diff(pos.y) <= 1)
                });
                reserved = Some(first.unwrap().id());
            }
            let mut actions = w.units().filter_map(|u| {
                let (site, age) = w.ed_transfer_at(u.id())?;
                (site == mine.id()).then_some((u.id(), u16::from(age)))
            });
            assert_eq!(
                actions.next(),
                reserved.map(|id| (id, tick - World::ED_MINE_TICKS))
            );
            assert_eq!(actions.next(), None);
        } else {
            let extracted = if tick >= World::ED_EXTRACTION_TICKS {
                resources.min(8)
            } else {
                0
            };
            assert_eq!(w.resources(vein), resources - extracted);
            assert_eq!(w.ed_mining(), Some((tick, extracted)));
        }
    }
}

fn check_refinery(before: &moon2510::world::World, game: &moon2510::session::Session) {
    use moon2510::world::Player;
    let ed = Player(1);
    let (pending, paid) = before.ed_refining().unwrap();
    assert_eq!(pending, 1);
    assert!((46..=49).contains(&paid));
    assert_eq!(before.income(ed) % 250, u32::from(paid) * 5);
    for step in 1u8..=5 {
        let w = game.frame(usize::from(step - 1));
        // Closing the sale pays nothing. The next load is still being mined.
        let earned = u32::from(step.min(50 - paid)) * 5;
        assert_eq!(
            w.ed_refining(),
            (paid + step <= 50).then_some((1, paid + step))
        );
        assert_eq!(w.income(ed), before.income(ed) + earned);
        assert_eq!(w.credits(ed), before.credits(ed) + earned);
    }
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ed2_air_recovery() {
    recover_mission::<2>("--ed2", 6_695);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ed4_air_recovery() {
    // The demo launches the first wave at 89,209.
    recover_mission::<2>("--ed4", 89_215);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ed6_wave_recovery() {
    // Both enemy timers fire at 13,064. The second one counts the first wave.
    recover_mission::<3>("--ed6", 13_060);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ucs7_harbor_recovery() {
    // One peer stops just before a paid launch, the other two cross it.
    recover_from_map::<3>("--ucs7", 5995, Opening::Harbor);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ucs7_fleet_recovery() {
    // Both enemies are clear. Roll back the launch of 30 warships at 131,619.
    recover_mission::<3>("--ucs7", 131_615);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_lc7_artifact_recovery() {
    // The first squad reaches the artifact at 7,827 under fog.
    recover_mission::<2>("--lc7", 7825);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ed7_defense_recovery() {
    // Cross the first mixed ground and air wave at tick 6,878.
    recover_mission::<3>("--ed7", 6875);
}

const ED7_SUPPLY_FRONTIER: u32 = 2_990;

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ed7_supply_recovery() {
    recover_mission::<3>("--ed7", ED7_SUPPLY_FRONTIER);
}

const ED10_SUPPLY_FRONTIER: u32 = 5_830;

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ed10_supply_recovery() {
    recover_mission::<2>("--ed10", ED10_SUPPLY_FRONTIER);
}

const ED10_COURIER_FRONTIER: u32 = 1_620;

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ed10_courier_recovery() {
    recover_from_map::<2>("--ed10", ED10_COURIER_FRONTIER, Opening::Courier);
}

fn order_courier(wd: &Path, dir: &Path) {
    use moon2510::{
        archive::Archive,
        session::Session,
        turns::{MachineId, OrderSource, Turn},
        world::{Command as Order, Player, UnitId},
    };
    let data = Archive::open(wd).unwrap();
    let (mission, land) = data.mission("!ds_edmission10").unwrap();
    let mut game = Session::ed10(land, &mission, &data.parameters().unwrap(), &data, 12)
        .unwrap()
        .with_fog()
        .unwrap();
    let unit = UnitId::new(9).unwrap();
    let mut source = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
    let credits = game.world().credits(Player(1));
    while game.world().tick() < u64::from(ED10_COURIER_FRONTIER) - 15 {
        // First complete turn after ED gains control at tick 1,324.
        let orders = if game.world().tick() == 1325 {
            assert!(game.world().powered(unit));
            vec![source.issue(Order::ProduceCourier { unit }).unwrap()]
        } else {
            vec![]
        };
        game.advance(Turn {
            number: game.next_turn(),
            orders,
        })
        .unwrap();
    }
    let w = game.world();
    assert_eq!(w.credits(Player(1)), credits - 800);
    assert!(w.courier_queued(unit));
    assert_eq!(w.unit(unit).unwrap().production(), Some((1, 20)));
    fs::write(dir.join("start.save"), game.save()).unwrap();
}

fn check_courier_launch(wd: &Path, dir: &Path, last_peer: usize) {
    use moon2510::{
        archive::Archive,
        replay::Replay,
        world::{FlightPhase, Player, UnitId},
    };
    let (_, land) = Archive::open(wd)
        .unwrap()
        .mission("!ds_edmission10")
        .unwrap();
    let before = fs::read(dir.join("before-0.save")).unwrap();
    let after = fs::read(dir.join("after-0.save")).unwrap();
    let base = UnitId::new(9).unwrap();
    // Roll back the completed launch. Both hosts must reproduce the same
    // aircraft, fully loaded, on the last tick of the replacement turn.
    for path in ["after-0.rec".to_owned(), format!("finish-{last_peer}.rec")] {
        let (mut game, mut replay) =
            Replay::open(land.clone(), fs::File::open(dir.join(path)).unwrap()).unwrap();
        assert!(game.save() == before);
        assert_eq!(game.world().tick(), u64::from(ED10_COURIER_FRONTIER));
        assert!(game.world().courier_queued(base));
        assert_eq!(game.world().unit(base).unwrap().production(), Some((1, 5)));
        game.capture_frames();
        assert!(replay.advance(&mut game).unwrap().is_some());
        let pending = game.frame(3);
        assert_eq!(pending.tick(), 1624);
        assert!(pending.courier_queued(base));
        assert_eq!(pending.unit(base).unwrap().production(), Some((1, 1)));
        let w = game.world();
        assert_eq!(w.tick(), 1625);
        assert!(!w.courier_queued(base));
        assert_eq!(w.unit(base).unwrap().production(), Some((0, 0)));
        assert_eq!(w.credits(Player(1)), pending.credits(Player(1)));
        let mut new_aircraft = w
            .units()
            .filter(|u| u.is_aircraft() && pending.unit(u.id()).is_none());
        let courier = new_aircraft.next().unwrap();
        assert!(new_aircraft.next().is_none());
        assert_eq!(courier.player(), Player(1));
        assert_eq!(courier.flight_phase(), Some(FlightPhase::Grounded));
        assert_eq!(w.supply_payload(courier.id()), Some(500));
        assert!(game.save() == after);
    }
}

fn check_delivery(wd: &Path, dir: &Path, mission: u8, frontier: u32, last_peer: usize) {
    use moon2510::{
        archive::Archive,
        replay::Replay,
        world::{UnitId, World},
    };
    let (_, land) = Archive::open(wd)
        .unwrap()
        .mission(&format!("!ds_edmission{mission}"))
        .unwrap();
    let before = fs::read(dir.join("before-0.save")).unwrap();
    let after = fs::read(dir.join("after-0.save")).unwrap();
    let (courier, tank, other, [first, second]) = match mission {
        7 => (26, 127, 106, [98, 96]),
        10 => (53, 38, 43, [24, 24]),
        _ => unreachable!(),
    };
    let courier = UnitId::new(courier).unwrap();
    let tank = UnitId::new(tank).unwrap();
    let other = UnitId::new(other).unwrap();
    let check = |w: &World, tick, load, first, second| {
        assert_eq!(w.tick(), tick);
        assert_eq!(w.supply_payload(courier), Some(load));
        assert_eq!(w.supply_stock(tank), Some([first, 0]));
        assert_eq!(w.supply_stock(other), Some([second, 0]));
    };
    // The first replacement host commits the delivery. The second must
    // roll it back and repeat the same debit and refill exactly once.
    let finish = format!("finish-{last_peer}.rec");
    for path in ["after-0.rec", finish.as_str()] {
        let (mut game, mut replay) =
            Replay::open(land.clone(), fs::File::open(dir.join(path)).unwrap()).unwrap();
        assert!(game.save() == before);
        assert!(game.world().fog_enabled());
        check(game.world(), u64::from(frontier), 500, first, second);
        game.capture_frames();
        assert!(replay.advance(&mut game).unwrap().is_some());
        if mission == 7 {
            // The larger deficit takes priority over the lower tank ID.
            check(game.frame(2), 2993, 500, 98, 96);
            check(game.frame(3), 2994, 402, 0, 96);
            check(game.world(), 2995, 306, 0, 0);
        } else {
            // The same helicopter supplies two different pairs in consecutive ticks.
            check(game.frame(0), 5831, 500, 24, 24);
            check(game.frame(1), 5832, 476, 0, 24);
            check(game.frame(2), 5833, 452, 0, 0);
            check(game.world(), 5835, 452, 0, 0);
        }
        assert!(game.save() == after);
        if mission == 7 && path == finish {
            // Both tanks fire again at 3008. The helicopter tops them
            // up separately while also servicing other tanks.
            assert!(replay.advance(&mut game).unwrap().is_some());
            check(game.world(), 3000, 306, 0, 0);
            assert!(replay.advance(&mut game).unwrap().is_some());
            check(game.world(), 3005, 274, 0, 0);
            assert!(replay.advance(&mut game).unwrap().is_some());
            check(game.frame(1), 3007, 274, 0, 0);
            check(game.frame(2), 3008, 274, 2, 2);
            check(game.frame(3), 3009, 272, 2, 0);
            check(game.world(), 3010, 172, 2, 0);
            assert!(replay.advance(&mut game).unwrap().is_some());
            check(game.frame(1), 3012, 168, 2, 0);
            check(game.frame(2), 3013, 166, 0, 0);
            check(game.world(), 3015, 166, 0, 0);
        }
    }
}

// The first capture lands on the last tick of a turn. Recover from
// the preceding boundary so both replacement hosts must simulate it.
const ED8_CAPTURE_FRONTIER: u32 = 56_100;

fn check_ed8_capture(wd: &Path, dir: &Path, last_peer: usize) {
    use moon2510::{
        archive::Archive,
        replay::Replay,
        world::{Player, World},
    };
    let (_, land) = Archive::open(wd)
        .unwrap()
        .mission("!ds_edmission8")
        .unwrap();
    let before = fs::read(dir.join("before-0.save")).unwrap();
    let after = fs::read(dir.join("after-0.save")).unwrap();
    // Both replacement hosts must transfer the same neutral center on
    // the same script poll, leaving all other centers untouched.
    for path in ["after-0.rec".to_owned(), format!("finish-{last_peer}.rec")] {
        let (mut game, mut replay) =
            Replay::open(land.clone(), fs::File::open(dir.join(path)).unwrap()).unwrap();
        assert!(game.save() == before);
        assert_eq!(game.world().tick(), u64::from(ED8_CAPTURE_FRONTIER));
        let centers = game.world().ed8_centers().map(Option::unwrap);
        let owners = |w: &World| centers.map(|id| w.unit(id).unwrap().player());
        let neutral = [Player(2); 4];
        assert_eq!(owners(game.world()), neutral);
        game.capture_frames();
        assert!(replay.advance(&mut game).unwrap().is_some());
        for frame in 0..4 {
            assert_eq!(owners(game.frame(frame)), neutral);
        }
        assert_eq!(game.frame(4).tick(), 56_105);
        let captured = owners(game.frame(4));
        assert_eq!(captured.iter().filter(|&&p| p == Player(1)).count(), 1);
        assert_eq!(captured.iter().filter(|&&p| p == Player(2)).count(), 3);
        assert_eq!(owners(game.world()), captured);
        assert!(game.save() == after);
    }
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ed8_capture_recovery() {
    // Restore just before the first command center changes hands.
    recover_mission::<3>("--ed8", ED8_CAPTURE_FRONTIER);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ucs8_reinforcement_recovery() {
    // Cross the first random reinforcement at tick 8,000.
    recover_mission::<3>("--ucs8", 7995);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_lc8_underground_recovery() {
    recover_mission::<2>("--lc8", 7995);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ed9_wave_recovery() {
    // One peer stops before the count, the others receive the wave.
    // Rewind and replay the same 22 arrivals on the new host.
    recover_from_map::<3>("--ed9", 17_695, Opening::Hold);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ed9_recovery() {
    recover_mission::<3>("--ed9", 2465);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_lc9_recovery() {
    recover_mission::<2>("--lc9", 1655);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ucs9_recovery() {
    recover_mission::<3>("--ucs9", 9900);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ed5_air_recovery() {
    recover_mission::<3>("--ed5", 1_295);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ed10_recovery() {
    // The demo can win before the wave. Delay the assault to exercise
    // a real host change during the first bomber takeoff.
    recover_from_map::<2>("--ed10", 15_825, Opening::Hold);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_ucs10_recovery() {
    recover_mission::<4>("--ucs10", 11995);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_lc10_recovery() {
    recover_mission::<2>("--lc10", 89995);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_tutorial_ed1_recovery() {
    recover_mission::<2>("--tutorial-ed1", 1250);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_tutorial_ucs_recovery() {
    recover_mission::<2>("--tutorial-ucs", 620);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_tutorial_ed2_recovery() {
    recover_mission::<3>("--tutorial-ed2", 250);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_tutorial_lc_recovery() {
    recover_mission::<2>("--tutorial-lc", 715);
}

#[test]
#[ignore = "set MOON_WD and allow loopback sockets"]
fn installed_tutorial_ed3_recovery() {
    recover_mission::<2>("--tutorial-ed3", 520);
}

fn recover_mission<const N: usize>(flag: &str, frontier: u32) {
    recover_from_map::<N>(flag, frontier, Opening::Default);
}

#[test]
#[ignore = "set MOON_WD to the installed directory and allow loopback sockets"]
fn installed_factory_selection_recovery() {
    // The host starts through the campaign, then the new host and
    // both replays must recover the chosen product from the save alone.
    recover_from_map::<2>("--ed1", 500, Opening::Factory(["EDUMT3", "EDWCH2"]));
}

#[test]
#[ignore = "set MOON_WD to the installed directory and allow loopback sockets"]
fn installed_lc_factory_selection_recovery() {
    recover_from_map::<2>("--lc", 500, Opening::Factory(["LCUMO2", "LCWSR2"]));
}

#[test]
#[ignore = "set MOON_WD to the installed directory and allow loopback sockets"]
fn installed_ucs7_shipment_recovery() {
    recover_from_map::<3>("--ucs7", 55, Opening::Shipment);
}

#[test]
#[ignore = "set MOON_WD to the installed directory and allow loopback sockets"]
fn installed_ed4_shipment_recovery() {
    // One peer receives payment, then must undo it before retrying
    // the tick with the replacement host.
    recover_from_map::<2>("--ed4", 55, Opening::Shipment);
}

#[test]
#[ignore = "set MOON_WD to the installed directory and allow loopback sockets"]
fn installed_lc2_air_recovery() {
    recover_mission::<2>("--lc2", 65);
}

#[test]
#[ignore = "set MOON_WD to the installed directory and allow loopback sockets"]
fn installed_lc3_air_recovery() {
    recover_mission::<2>("--lc3", 65);
}

#[test]
#[ignore = "set MOON_WD to the installed directory and allow loopback sockets"]
fn installed_lc_air_recovery() {
    // First attack at 10,612 in the two-bot fog run. Interrupt rotor spin-up.
    recover_from_map::<2>("--lc", 10_630, Opening::Default);
}

#[test]
#[ignore = "set MOON_WD to the installed directory and allow loopback sockets"]
fn installed_ucs2_air_recovery() {
    // Reconnect while the first bomber group takes off.
    recover_from_map::<2>("--ucs2", 24_005, Opening::Default);
}

#[test]
#[ignore = "set MOON_WD to the installed directory and allow loopback sockets"]
fn installed_ed2_pad_recovery() {
    // The replacement host must finish the site again after rolling back
    // the other peer's completion turn, with no second debit or pad.
    recover_from_map::<2>("--ed2", 495, Opening::Pad);
}

#[test]
#[ignore = "set MOON_WD to the installed directory and allow loopback sockets"]
fn installed_ed2_delivery_recovery() {
    recover_from_map::<2>("--ed2", 555, Opening::Pad);
}

#[test]
#[ignore = "set MOON_WD to the installed directory and allow loopback sockets"]
fn installed_ed2_carrier_recovery() {
    // The first carrier and all cash arrived at the rollback frontier.
    // The next turn must unload the second without repeating either.
    recover_from_map::<2>("--ed2", 560, Opening::Freight);
}

enum Opening {
    EdOre(u8, EdEvent, Vec<u8>),
    Courier,
    Harbor,
    Hold,
    Freight,
    Pad,
    Default,
    Factory([&'static str; 2]),
    Shipment,
}

fn recover_from_map<const N: usize>(flag: &str, frontier: u32, opening: Opening) {
    let wd = fs::canonicalize(std::env::var_os("MOON_WD").unwrap()).unwrap();
    let dir = fresh_dir(&format!("{flag}-{frontier}-reconnect"));
    let run = |args: &[&str]| {
        let mut cmd = client(&dir);
        cmd.args(args);
        if let Opening::Factory([hull, weapon]) = opening
            && args.contains(&"--seed")
        {
            let (campaign, slot) = match flag {
                "--ed1" => ("campaignED_LS", "1"),
                "--lc" => ("campaignlc_ds", "0"),
                _ => panic!("missing campaign for {flag}"),
            };
            cmd.arg("--campaign").arg(&wd).args([
                campaign,
                "--select",
                slot,
                "--factory-design",
                hull,
                weapon,
            ]);
        } else {
            cmd.arg(flag).arg(&wd);
        }
        let result = cmd.arg("--trace").output().unwrap();
        check(&result);
        result.stdout
    };
    // Give the first host three turns before the event.
    let turns = (frontier / 5 - 3).to_string();
    if let Opening::EdOre(_, _, save) = &opening {
        fs::write(dir.join("start.save"), save).unwrap();
    } else if matches!(opening, Opening::Courier) {
        order_courier(&wd, &dir);
    } else if matches!(opening, Opening::Harbor) {
        use moon2510::{
            archive::Archive,
            session::Session,
            turns::{MachineId, OrderSource, Turn},
            world::{Building, Command as Order, Player, Pos},
        };
        let data = Archive::open(&wd).unwrap();
        let (mission, land) = data.mission("!ds_ucsmission7").unwrap();
        let mut game = Session::ucs7(land, &mission, &data.parameters().unwrap(), &data, 12)
            .unwrap()
            .with_ucs7_cargo(5000)
            .unwrap()
            .with_fog()
            .unwrap();
        let mut source = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
        let mut advance = |game: &mut Session, end: u64, cmd: Option<Order>| {
            let mut orders = cmd
                .map(|c| vec![source.issue(c).unwrap()])
                .unwrap_or_default();
            while game.world().tick() < end {
                game.advance(Turn {
                    number: game.next_turn(),
                    orders: std::mem::take(&mut orders),
                })
                .unwrap();
            }
        };
        advance(&mut game, 330, None);
        let human = Player(1);
        let unit = game
            .world()
            .units()
            .find(|u| u.player() == human && u.is_builder())
            .unwrap()
            .id();
        advance(
            &mut game,
            2130,
            Some(Order::Move {
                unit,
                to: Pos { x: 125, y: 163 },
            }),
        );
        let plant = Building::PowerPlant;
        let at = 2130 + u64::from(game.world().construction_ticks(plant).unwrap());
        advance(
            &mut game,
            at,
            Some(Order::Construct {
                unit,
                building: plant,
                at: Pos { x: 123, y: 163 },
            }),
        );
        advance(
            &mut game,
            4400,
            Some(Order::Construct {
                unit,
                building: Building::Harbor,
                at: Pos { x: 126, y: 163 },
            }),
        );
        let port = game.world().ucs7_harbor().unwrap();
        assert_eq!(game.world().vehicle_ticks(port), 1600);
        let before = game.world().credits(human);
        advance(&mut game, 5980, Some(Order::Produce { unit: port }));
        assert_eq!(game.world().credits(human), before - 1050);
        let ships = |s: &Session| {
            s.world()
                .units()
                .filter(|u| u.player() == human && u.is_ship())
                .count()
        };
        fs::write(dir.join("start.save"), game.save()).unwrap();
        advance(&mut game, 5995, None);
        assert_eq!(ships(&game), 0);
        advance(&mut game, 6000, None);
        assert_eq!(ships(&game), 1);
    } else if matches!(opening, Opening::Hold) {
        use moon2510::{archive::Archive, session::Session, turns::Turn};
        let data = Archive::open(&wd).unwrap();
        let (map, land) = data
            .mission(match flag {
                "--ed9" => "!ds_edmission9",
                "--ed10" => "!ds_edmission10",
                _ => panic!("missing hold scenario for {flag}"),
            })
            .unwrap();
        let start = if flag == "--ed9" {
            Session::ed9
        } else {
            Session::ed10
        };
        let mut game = start(land.clone(), &map, &data.parameters().unwrap(), &data, 12)
            .unwrap()
            .with_fog()
            .unwrap();
        while game.world().tick() < u64::from(frontier) - 15 {
            game.advance(Turn {
                number: game.next_turn(),
                orders: vec![],
            })
            .unwrap();
        }
        fs::write(dir.join("start.save"), game.save()).unwrap();
        run(&[
            "demo",
            "--load",
            "start.save",
            "--turns",
            if flag == "--ed9" { "4" } else { "3" },
            "--save",
            "wave.save",
        ]);
        let at = Session::restore(land, &fs::read(dir.join("wave.save")).unwrap()).unwrap();
        let w = at.world();
        if flag == "--ed9" {
            assert_eq!(w.tick(), 17_700);
            assert_eq!(
                w.units()
                    .filter(|u| matches!(w.ed9_arrival(u), Some(0 | 1)))
                    .count(),
                22
            );
        } else {
            assert_eq!(w.tick(), u64::from(frontier));
            assert!(
                w.units()
                    .any(|u| w.ed10_arrival(u) == Some(2) && u.airborne())
            );
        }
    } else if matches!(opening, Opening::Pad | Opening::Freight) {
        use moon2510::{
            archive::Archive,
            session::Session,
            turns::{MachineId, OrderSource, Turn},
            world::{Building, Command as Order, Player, Pos},
        };
        let data = Archive::open(&wd).unwrap();
        let (map, land) = data.mission("!ds_edmission2").unwrap();
        let mut game = Session::ed2(land, &map, &data.parameters().unwrap(), &data, 12)
            .unwrap()
            .with_fog()
            .unwrap();
        let freight = matches!(opening, Opening::Freight);
        game = game
            .with_pad_manifest(3100, if freight { 2 } else { 0 })
            .unwrap();
        let w = game.world();
        let owner = Player(1);
        let before = w.credits(owner);
        let builder = w
            .units()
            .find(|u| u.player() == owner && u.is_builder())
            .unwrap();
        let unit = builder.id();
        let p = builder.pos();
        let building = Building::LandingZone;
        let at = (p.y.saturating_sub(1)..=p.y + 1)
            .flat_map(|y| (p.x.saturating_sub(1)..=p.x + 1).map(move |x| Pos { x, y }))
            .find(|&pos| w.can_place(unit, building, pos))
            .unwrap();
        let mut source = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
        let mut orders = vec![
            source
                .issue(Order::Construct { unit, building, at })
                .unwrap(),
        ];
        while game.world().tick() < 560 {
            if game.world().tick() == u64::from(frontier) - 15 {
                fs::write(dir.join("start.save"), game.save()).unwrap();
            }
            if game.world().tick() == 555 {
                assert_eq!(game.world().pad_eta(), Some(5));
                assert_eq!(game.world().pad_in_transit(), 3100);
                assert_eq!(game.world().credits(owner), before - 500);
            }
            if game.world().tick() == 495 {
                assert!(game.world().ed_pad().is_none());
                assert_eq!(game.world().credits(owner), before - 500);
            }
            game.advance(Turn {
                number: game.next_turn(),
                orders: std::mem::take(&mut orders),
            })
            .unwrap();
        }
        assert!(game.world().ed_pad().is_some());
        assert_eq!(game.world().pad_in_transit(), 0);
        assert_eq!(game.world().credits(owner), before - 500 + 3100);
        if freight {
            assert_eq!(game.world().pad_carriers_in_transit(), 1);
            assert!(game.world().pad_carrier_id(1).is_some());
            assert!(game.world().pad_carrier_id(0).is_none());
            game.advance(Turn {
                number: game.next_turn(),
                orders: vec![],
            })
            .unwrap();
            assert_eq!(game.world().pad_carriers_in_transit(), 0);
            assert!(game.world().pad_carrier_id(0).is_some());
            assert_eq!(game.world().credits(owner), before - 500 + 3100);
        }
    } else if matches!(opening, Opening::Shipment) {
        use moon2510::{archive::Archive, session::Session};
        let data = Archive::open(&wd).unwrap();
        let ed = flag == "--ed4";
        let (mission, land) = data
            .mission(if ed {
                "!ds_edmission4"
            } else {
                "!ds_ucsmission7"
            })
            .unwrap();
        let params = data.parameters().unwrap();
        let game = if ed {
            Session::ed4(land.clone(), &mission, &params, &data, 12)
                .unwrap()
                .with_ed4_manifest(5000, 2)
        } else {
            Session::ucs7(land.clone(), &mission, &params, &data, 12)
                .unwrap()
                .with_ucs7_cargo(5000)
        }
        .unwrap()
        .with_fog()
        .unwrap();
        fs::write(dir.join("flight.save"), game.save()).unwrap();
        run(&[
            "demo",
            "--load",
            "flight.save",
            "--turns",
            &turns,
            "--save",
            "start.save",
        ]);
        let at = |path: &str| {
            Session::restore(land.clone(), &fs::read(dir.join(path)).unwrap()).unwrap()
        };
        let initial = at("start.save");
        if ed {
            assert_eq!(initial.world().ed4_in_transit(), 5000);
        } else {
            assert_eq!(initial.world().ucs7_in_transit(), 5000);
        }
        run(&[
            "demo",
            "--load",
            "start.save",
            "--turns",
            "4",
            "--save",
            "receipt.save",
        ]);
        let receipt = at("receipt.save");
        if ed {
            assert_eq!(receipt.world().ed4_in_transit(), 0);
            assert_eq!(receipt.world().ed4_carriers_in_transit(), 1);
            assert!(receipt.world().ed4_carrier_id(1).is_some());
        } else {
            assert_eq!(receipt.world().ucs7_cargo(), 5000);
            assert_eq!(receipt.world().ucs7_in_transit(), 0);
        }
    } else {
        run(&[
            "demo",
            "--seed",
            "12",
            "--fog",
            "--turns",
            &turns,
            "--save",
            "start.save",
        ]);
    }
    if matches!(flag, "--ed2" | "--ed4" | "--ucs3") && matches!(opening, Opening::Default) {
        use moon2510::{archive::Archive, session::Session};
        let (_, land) = Archive::open(&wd)
            .unwrap()
            .mission(match flag {
                "--ed2" => "!ds_edmission2",
                "--ucs3" => "!ds_ucsmission3",
                _ => "!ds_edmission4",
            })
            .unwrap();
        run(&[
            "demo",
            "--load",
            "start.save",
            "--turns",
            "3",
            "--save",
            "raid.save",
        ]);
        let game = Session::restore(land, &fs::read(dir.join("raid.save")).unwrap()).unwrap();
        assert_eq!(game.world().tick(), u64::from(frontier));
        assert!(
            game.world()
                .units()
                .any(|u| u.airborne() && u.can_attack_ground())
        );
    }
    if flag == "--ed5" {
        use moon2510::{archive::Archive, session::Session, world::FlightPhase};
        let (_, land) = Archive::open(&wd)
            .unwrap()
            .mission("!ds_edmission5")
            .unwrap();
        run(&[
            "demo",
            "--load",
            "start.save",
            "--turns",
            "3",
            "--save",
            "ambush.save",
        ]);
        let game = Session::restore(land, &fs::read(dir.join("ambush.save")).unwrap()).unwrap();
        let w = game.world();
        assert_eq!(w.tick(), u64::from(frontier));
        assert!(
            w.units()
                .any(|u| w.ed5_ambusher(u).is_some()
                    && u.flight_phase() == Some(FlightPhase::SpinUp))
        );
    }
    if flag == "--lc" && frontier == 10_630 {
        use moon2510::{archive::Archive, session::Session, world::FlightPhase};
        let (_, land) = Archive::open(&wd)
            .unwrap()
            .mission("!ds_lcmission1")
            .unwrap();
        run(&[
            "demo",
            "--load",
            "start.save",
            "--turns",
            "3",
            "--save",
            "rotors.save",
        ]);
        let game = Session::restore(land, &fs::read(dir.join("rotors.save")).unwrap()).unwrap();
        assert_eq!(game.world().tick(), u64::from(frontier));
        assert!(
            game.world()
                .units()
                .any(|u| u.flight_phase() == Some(FlightPhase::SpinUp))
        );
    }
    if flag == "--ucs2" {
        use moon2510::{archive::Archive, session::Session};
        let (_, land) = Archive::open(&wd)
            .unwrap()
            .mission("!ds_ucsmission2")
            .unwrap();
        run(&[
            "demo",
            "--load",
            "start.save",
            "--turns",
            "3",
            "--save",
            "launch.save",
        ]);
        let game = Session::restore(land, &fs::read(dir.join("launch.save")).unwrap()).unwrap();
        assert_eq!(game.world().tick(), u64::from(frontier));
        assert!(game.world().units().any(|u| u.airborne()));
        assert!(game.world().units().any(|u| u.anti_air_damage().is_some()));
    }
    let full = run(&[
        "demo",
        "--load",
        "start.save",
        "--turns",
        "168",
        "--save",
        "offline.save",
    ]);
    let mut limits = [8; N];
    limits[0] = 3;
    let prefix = connect_map(
        &dir,
        "before",
        1,
        Start::Load(["start.save"; N]),
        limits.map(Some),
        Some((flag, &wd)),
        |_| {},
    );
    for (slot, p) in prefix.iter().enumerate() {
        assert_eq!(p.status.success(), slot == 0);
        assert_eq!(p.stdout, prefix[0].stdout);
        assert_eq!(p.stdout, run(&["replay", &format!("before-{slot}.rec")]));
    }
    let files: [String; N] = std::array::from_fn(|slot| format!("before-{slot}.resume"));
    for p in connect_map(
        &dir,
        "after",
        0,
        Start::Recover(files.each_ref().map(String::as_str)),
        [Some(1); N],
        Some((flag, &wd)),
        |_| {},
    ) {
        check(&p);
    }
    // Only the original host lacks the event.
    let skew: [String; N] = std::array::from_fn(|slot| {
        if slot == 1 {
            files[slot].clone()
        } else {
            format!("after-{slot}.resume")
        }
    });
    let peers = connect_map(
        &dir,
        "finish",
        N - 1,
        Start::Recover(skew.each_ref().map(String::as_str)),
        [Some(165); N],
        Some((flag, &wd)),
        |_| {},
    );
    if let Opening::EdOre(number, event, _) = opening {
        check_ed_ore(&wd, &dir, frontier, N - 1, number, event);
    }
    match (flag, frontier) {
        ("--ed8", ED8_CAPTURE_FRONTIER) => check_ed8_capture(&wd, &dir, N - 1),
        ("--ed7", ED7_SUPPLY_FRONTIER) => check_delivery(&wd, &dir, 7, frontier, N - 1),
        ("--ed10", ED10_SUPPLY_FRONTIER) => check_delivery(&wd, &dir, 10, frontier, N - 1),
        ("--ed10", ED10_COURIER_FRONTIER) => check_courier_launch(&wd, &dir, N - 1),
        _ => (),
    }
    let expected = fs::read(dir.join("offline.save")).unwrap();
    for (slot, p) in peers.iter().enumerate() {
        check(p);
        let stderr = String::from_utf8_lossy(&p.stderr);
        assert!(
            stderr.contains(&format!("Reconnected at tick {frontier}")),
            "{stderr}"
        );
        assert_eq!(stderr.contains("Rolled back"), slot != 1);
        assert!([prefix[0].stdout.as_slice(), p.stdout.as_slice()].concat() == full);
        assert!(fs::read(dir.join(format!("finish-{slot}.save"))).unwrap() == expected);
        assert!(run(&["replay", &format!("finish-{slot}.rec")]) == p.stdout);
    }
    fs::remove_dir_all(dir).unwrap();
}
