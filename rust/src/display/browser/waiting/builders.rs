//! Exercise installed terrain and construction rules across a real reconnect.
use super::{KeyCode, Picker, Waiting, setup::Setup};
use crate::{Archive, Match, Result, options::parse};
use moon2510::peer::Recovery;
use moon2510::session::Session;
use moon2510::skirmish;
use moon2510::turns::{Host, MachineId, OrderSource};
use moon2510::world::Player;
use std::fs;
use std::path::{Path, PathBuf};
use std::time::Duration;

struct Saves(PathBuf);

impl Drop for Saves {
    fn drop(&mut self) {
        let _ = fs::remove_dir_all(&self.0);
    }
}

fn opening(dir: &str) -> Result<(String, Session)> {
    let data = Archive::open(Path::new(dir))?;
    let params = data.parameters()?;
    for name in data.missions().filter(|n| !n.contains('!')) {
        let (mission, land) = data.mission(name)?;
        if mission.starts().len() < 2 {
            continue;
        }
        match skirmish::installed_builders(land, &mission, &params, 2, 12) {
            Ok(game) => return Ok((name.to_owned(), game.with_teams(&[15, 3])?.with_fog()?)),
            Err(e) if e.kind() == std::io::ErrorKind::Unsupported => continue,
            Err(e) => return Err(e.into()),
        }
    }
    Err("no installed two-player skirmish terrain supports builders".into())
}

fn until<T>(mut poll: impl FnMut() -> Option<T>) -> T {
    for _ in 0..6000 {
        if let Some(value) = poll() {
            return value;
        }
        std::thread::sleep(Duration::from_millis(5));
    }
    panic!("timed out waiting for installed builder peers");
}

fn bound(host: &mut Waiting, host_slot: u8) -> String {
    until(|| {
        assert!(host.advance().unwrap().is_none());
        let status = &host.monitor.lock().unwrap().status;
        (status.open.as_deref() == Some(&[1 - host_slot])).then(|| status.address.clone())
    })
}

fn join(mut menu: Setup, recovering: bool, address: &str, host_slot: u8) -> Waiting {
    use KeyCode::*;
    let mut press = |key| {
        let action = menu.key(key).unwrap();
        assert!(menu.apply(action).is_none());
    };
    if !recovering {
        press(KeyN);
    }
    for key in [ArrowRight, Tab, Tab] {
        press(key);
    }
    let digits = [
        Digit0, Digit1, Digit2, Digit3, Digit4, Digit5, Digit6, Digit7, Digit8, Digit9,
    ];
    for digit in address.strip_prefix("127.0.0.1:").unwrap().bytes() {
        press(digits[usize::from(digit - b'0')]);
    }
    if host_slot == 1 {
        press(Tab);
        press(ArrowRight);
    }
    press(Enter);
    menu.into_waiting().expect("join installed builder match")
}

fn play_turn(peers: [Match; 2], reference: &mut Session) -> Result<()> {
    let mut host = Host::resume(reference.next_turn(), reference.next_sequences())?;
    for side in &peers {
        assert_eq!(side.game.save(), reference.save());
        let slot = side.player.0;
        let mut source = OrderSource::new(
            MachineId(slot),
            reference.next_sequences()[usize::from(slot)],
        )?;
        for command in skirmish::bot(reference.world(), side.player) {
            assert!(host.submit(source.issue(command)?)?);
        }
    }
    reference.advance(host.seal()?)?;
    let jobs = peers.map(|mut side| {
        std::thread::spawn(move || {
            let orders = skirmish::bot(side.game.world(), side.player);
            side.advance(orders).unwrap();
            side.game.save()
        })
    });
    until(|| jobs.iter().all(|job| job.is_finished()).then_some(()));
    for job in jobs {
        assert_eq!(job.join().unwrap(), reference.save());
    }
    Ok(())
}

#[test]
#[ignore = "requires MOON_WD pointing to the installed WDFiles directory"]
fn installed_builders_join_and_recover_on_the_previewed_mission() -> Result<()> {
    let dir = std::env::var("MOON_WD")?;
    let (name, game) = opening(&dir)?;
    exercise(&dir, &name, game, None)
}

#[test]
#[ignore = "requires MOON_WD pointing to the installed WDFiles directory"]
fn installed_builders_require_matching_factory_design_and_keep_it_on_host_handoff() -> Result<()> {
    use moon2510::research::{Mode, Queue};

    let dir = std::env::var("MOON_WD")?;
    let (name, game) = opening(&dir)?;
    let params = Archive::open(Path::new(&dir))?.parameters()?;
    let queue = Queue::new(2, Mode::Skirmish)?;

    let design = params
        .ground_designs(&queue)?
        .find(|d| !params.is_builder_default(d).unwrap())
        .expect("nondefault opening ED design");
    let pair = Some([design.hull, design.weapon]);
    let shared = Session::restore(game.world().land().clone(), &game.save())?
        .with_builder_design(&params, design.ids)?;
    assert!(shared.world().matches_factory_design(&design));
    exercise(&dir, &name, shared, pair)?;
    // P1 is initially a guest. The custom product follows the player
    // through the host change, even with non-contiguous team IDs.
    let mixed = game.with_builder_design_slots(&params, design.ids, 2)?;
    assert_eq!(mixed.world().factory_design_for(Player(0)), None);
    assert_eq!(
        mixed.world().factory_design_for(Player(1)),
        Some(design.ids)
    );
    exercise(&dir, &name, mixed, pair)
}

fn exercise(dir: &str, name: &str, mut game: Session, design: Option<[&str; 2]>) -> Result<()> {
    let split = game.world().factory_slots() != 0;
    let case = if split {
        "split"
    } else if design.is_some() {
        "design"
    } else {
        "form"
    };
    let path = std::env::temp_dir().join(format!("moon-builder-{case}-{}", std::process::id()));
    fs::create_dir(&path)?;
    let saves = Saves(path);
    let host_file = saves.0.join("host.resume");
    let guest_file = saves.0.join("guest.resume");
    for recovering in [false, true] {
        let handoff = recovering && design.is_some();
        let host_slot = u8::from(handoff);
        let options = |mode: &str, file: &Path| {
            let mut flags = Vec::new();
            if mode == "host" {
                flags.extend(["127.0.0.1:0", "--window"]);
                if handoff {
                    flags.extend(["--host-slot", "1"]);
                }
            }
            flags.extend(["--builders", "--mission", dir, name]);
            let file = file.to_str().unwrap();
            if recovering {
                flags.extend(["--recover", file]);
            } else {
                if let Some([hull, weapon]) = design {
                    flags.extend(["--factory-design", hull, weapon]);
                    if split {
                        flags.extend(["--factory-slots", "1"]);
                    }
                }
                flags.extend([
                    "--seed",
                    "12",
                    "--teams",
                    "15,3",
                    "--fog",
                    "--autosave",
                    file,
                ]);
            }
            parse(mode.into(), flags.into_iter().map(String::from))
        };
        let (local, remote) = if handoff {
            (&guest_file, &host_file)
        } else {
            (&host_file, &guest_file)
        };
        let mut host = Waiting::new(options("host", local)?);
        let address = bound(&mut host, host_slot);
        let opts = options("skirmish", remote)?;
        if opts.factory_design.is_some() {
            // The same map, seed, teams and fog must not admit a different recipe.
            let mut wrong = opts.clone();
            if split {
                wrong.factory_slots = 1;
            } else {
                wrong.factory_design = None;
            }
            wrong.autosave = None;
            let mut guest = join(Setup::new(wrong)?, false, &address, host_slot);
            let error = until(|| match guest.advance() {
                Ok(Some(_)) => panic!("mismatched factory assignments joined a custom match"),
                Ok(None) => None,
                Err(e) => Some(e),
            });
            assert!(
                error.to_string().contains("different starting state"),
                "{error}"
            );
        }
        let menu = Setup::new(opts)?;
        assert_eq!(menu.preview_save(), game.save(), "{name}");
        let mut guest = join(menu, recovering, &address, host_slot);
        let guest = until(|| guest.advance().unwrap()).state;
        let host = until(|| host.advance().unwrap()).state;
        assert_eq!(host.player, Player(host_slot));
        assert_eq!(guest.player, Player(1 - host_slot));
        play_turn([host, guest], &mut game)?;
        if !recovering {
            let bytes = fs::read(&guest_file)?;
            assert_eq!(bytes, fs::read(&host_file)?);
            let checkpoint = Recovery::decode(game.world().land().clone(), &bytes)?;
            assert_eq!(checkpoint.latest().save(), game.save());
        }
    }
    Ok(())
}
