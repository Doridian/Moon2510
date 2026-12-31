//! A shared save must stay pinned while the guest fills out the network form.
use super::{KeyCode, Picker, Waiting, setup::Setup};
use crate::{Result, options::parse};
use moon2510::land::Land;
use moon2510::skirmish;
use moon2510::turns::{Host, MachineId, OrderSource};
use moon2510::world::{Command, Player};
use std::fs;
use std::path::PathBuf;
use std::time::Duration;

struct Saves(PathBuf);

impl Drop for Saves {
    fn drop(&mut self) {
        let _ = fs::remove_dir_all(&self.0);
    }
}

fn until<T>(mut poll: impl FnMut() -> Option<T>) -> T {
    for _ in 0..2000 {
        if let Some(value) = poll() {
            return value;
        }
        std::thread::sleep(Duration::from_millis(5));
    }
    panic!("timed out joining a saved skirmish");
}

fn join(mut menu: Setup, address: &str) -> Waiting {
    use KeyCode::*;
    let mut press = |key| {
        let action = menu.key(key).unwrap();
        assert!(menu.apply(action).is_none());
    };
    for key in [KeyN, ArrowRight, Tab, Tab] {
        press(key);
    }
    let digits = [
        Digit0, Digit1, Digit2, Digit3, Digit4, Digit5, Digit6, Digit7, Digit8, Digit9,
    ];
    for digit in address.strip_prefix("127.0.0.1:").unwrap().bytes() {
        press(digits[usize::from(digit - b'0')]);
    }
    // P1 belongs to a bot. The guest selector must use the saved roster.
    for key in [Tab, Tab, ArrowRight, Enter] {
        press(key);
    }
    menu.into_waiting().expect("join from shared save preview")
}

#[test]
fn sparse_shared_save_opens_a_manual_graphical_lobby() -> Result<()> {
    use crate::Start;
    use moon2510::session::Session;
    use moon2510::world::{Pos, World};

    // Use the pinned setup state on both sides, including the empty P1
    // machine. The worker must never reopen the original save.
    let land = Land::flat(32, 16)?;
    let mut world = World::new(land.clone(), 12);
    world.spawn(Player(0), Pos { x: 4, y: 6 })?;
    world.spawn(Player(2), Pos { x: 25, y: 6 })?;
    let save = Session::new(world, 3)?.save();
    let wait = |mode: &str, endpoint: &str, option: &str, slot: &str| -> Result<Waiting> {
        let args = [endpoint, "--window", "--load", "pinned.save", option, slot];
        Ok(Waiting::from_setup(
            parse(mode.into(), args.into_iter().map(String::from))?,
            Some(Start::new(Session::restore(land.clone(), &save)?)),
        ))
    };
    let mut host = wait("host", "127.0.0.1:0", "--bots", "1")?;
    let address = until(|| {
        assert!(host.advance().unwrap().is_none());
        let status = &host.monitor.lock().unwrap().status;
        (status.open.as_deref() == Some(&[2])).then(|| status.address.clone())
    });
    let mut guest = wait("join", &address, "--slot", "2")?;
    assert_eq!(host.status().bots, Some(0b010));
    let joined = until(|| guest.advance().unwrap()).state;
    assert_eq!(guest.status().bots, None);
    let host = until(|| host.advance().unwrap()).state;
    assert_eq!((host.player, joined.player), (Player(0), Player(2)));
    assert_eq!(host.game.save(), save);
    assert_eq!(joined.game.save(), save);
    Ok(())
}

#[test]
fn loaded_skirmish_joins_from_preview_and_continues_with_host_bots() -> Result<()> {
    let path = std::env::temp_dir().join(format!("moon-load-form-{}", std::process::id()));
    fs::create_dir(&path)?;
    let dir = Saves(path);
    let host_path = dir.0.join("host.save");
    let guest_path = dir.0.join("local copy.save");
    let mut game = skirmish::start_match(Land::arena(), 4, None, 12)?
        .with_teams(&[7, 7, 3, 3])?
        .with_fog()?;
    let opening = game.save();
    let mut turns = Host::new(4)?;
    let mut source = OrderSource::new(MachineId(2), game.next_sequences()[2])?;
    assert!(turns.submit(source.issue(Command::Give {
        to: Player(3),
        amount: 5,
    })?)?);
    game.advance(turns.seal()?)?;
    let checkpoint = game.save();
    fs::write(&host_path, &checkpoint)?;
    fs::write(&guest_path, &checkpoint)?;

    let menu = Setup::new(parse(
        "skirmish".into(),
        ["--load", guest_path.to_str().unwrap()]
            .into_iter()
            .map(String::from),
    )?)?;
    assert_eq!(menu.preview_save(), checkpoint);
    // Roll the local file back to a valid earlier turn of this very match.
    fs::write(&guest_path, &opening)?;
    let mut host = Waiting::new(parse(
        "host".into(),
        [
            "127.0.0.1:0",
            "--window",
            "--arena",
            "--load",
            host_path.to_str().unwrap(),
            "--bots",
            "1,3",
        ]
        .into_iter()
        .map(String::from),
    )?);
    let address = until(|| {
        assert!(host.advance().unwrap().is_none());
        let status = &host.monitor.lock().unwrap().status;
        (status.open.as_deref() == Some(&[2])).then(|| status.address.clone())
    });
    let mut guest = join(menu, &address);
    let guest = until(|| guest.advance().unwrap()).state;
    let host = until(|| host.advance().unwrap()).state;
    assert_eq!((host.player, guest.player), (Player(0), Player(2)));

    // Seal the expected next turn with the original, uninterrupted sequencer.
    let unit = game
        .world()
        .units()
        .find(|unit| unit.player() == guest.player && unit.is_factory())
        .unwrap()
        .id();
    let produce = Command::Produce { unit };
    assert!(turns.submit(source.issue(produce)?)?);
    for slot in [1, 3] {
        let commands = skirmish::bot(game.world(), Player(slot));
        assert!(!commands.is_empty());
        let mut bot = OrderSource::new(MachineId(slot), game.next_sequences()[usize::from(slot)])?;
        for command in commands {
            assert!(turns.submit(bot.issue(command)?)?);
        }
    }
    let expected = turns.seal()?;
    game.advance(expected.clone())?;
    let jobs = [host, guest].map(|mut side| {
        assert_eq!(side.game.save(), checkpoint);
        std::thread::spawn(move || {
            let commands = if side.player == Player(2) {
                vec![produce]
            } else {
                vec![]
            };
            side.advance(commands).unwrap();
            let turn = side.peer.as_ref().unwrap().last_turn().unwrap();
            (turn.clone(), side.game.save())
        })
    });
    until(|| jobs.iter().all(|job| job.is_finished()).then_some(()));
    for job in jobs {
        let (turn, save) = job.join().unwrap();
        assert_eq!(turn, expected);
        assert_eq!(save, game.save());
    }
    assert_eq!(fs::read(host_path)?, checkpoint);
    assert_eq!(fs::read(guest_path)?, opening);
    Ok(())
}
