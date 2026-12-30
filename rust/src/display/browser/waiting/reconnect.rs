//! Exercise the recovery form and network workers without opening a window.
use super::{KeyCode, Picker, Waiting, setup::Setup};
use crate::options::parse;
use moon2510::land::Land;
use moon2510::peer::Recovery;
use moon2510::skirmish;
use moon2510::turns::{Host, MachineId, OrderSource};
use moon2510::world::{Command, Player};
use std::fs;
use std::path::PathBuf;
use std::time::Duration;

struct TempDir(PathBuf);

impl Drop for TempDir {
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
    panic!("timed out reconnecting from skirmish setup");
}

fn join(mut menu: Setup, address: &str) -> Waiting {
    use KeyCode::*;
    let mut press = |key| {
        let action = menu.key(key).unwrap();
        assert!(menu.apply(action).is_none());
    };
    // Recovery opens directly on Role. Pick Join and move to Port.
    for key in [ArrowRight, ArrowDown, Tab] {
        press(key);
    }
    let digits = [
        Digit0, Digit1, Digit2, Digit3, Digit4, Digit5, Digit6, Digit7, Digit8, Digit9,
    ];
    for digit in address.strip_prefix("127.0.0.1:").unwrap().bytes() {
        press(digits[usize::from(digit - b'0')]);
    }
    press(Enter);
    menu.into_waiting().expect("join from recovery preview")
}

#[test]
fn reconnect_uses_previewed_checkpoint_and_rotates_only_fresh_autosaves() {
    let path = std::env::temp_dir().join(format!("moon-setup-reconnect-{}", std::process::id()));
    fs::create_dir(&path).unwrap();
    let dir = TempDir(path);
    let host_input = dir.0.join("host.resume");
    let guest_input = dir.0.join("guest.resume");
    let previewed = dir.0.join("previewed.resume");
    let host_output = dir.0.join("host new.resume");
    let guest_output = dir.0.join("guest new.resume");

    let mut game = skirmish::start(Land::arena(), None, 12)
        .unwrap()
        .with_teams(&[7, 3])
        .unwrap()
        .with_fog()
        .unwrap();
    let mut turns = Host::new(2).unwrap();
    game.advance(turns.seal().unwrap()).unwrap();
    let initial = Recovery::new(&game).encode().unwrap();
    fs::write(&host_input, &initial).unwrap();
    fs::write(&guest_input, &initial).unwrap();
    let options = parse(
        "skirmish".into(),
        [
            "--recover",
            guest_input.to_str().unwrap(),
            "--autosave",
            guest_output.to_str().unwrap(),
        ]
        .into_iter()
        .map(String::from),
    )
    .unwrap();
    let menu = Setup::new(options).unwrap();
    assert!(!guest_output.exists());
    // Replace the selected file with a different, valid checkpoint before
    // pressing Enter. Reopening the path would negotiate a different match.
    fs::rename(&guest_input, &previewed).unwrap();
    let other = skirmish::start(Land::arena(), None, 13).unwrap();
    let replacement = Recovery::new(&other).encode().unwrap();
    fs::write(&guest_input, &replacement).unwrap();

    let options = parse(
        "host".into(),
        [
            "127.0.0.1:0",
            "--window",
            "--arena",
            "--recover",
            host_input.to_str().unwrap(),
            "--autosave",
            host_output.to_str().unwrap(),
        ]
        .into_iter()
        .map(String::from),
    )
    .unwrap();
    let mut host = Waiting::new(options);
    assert!(host.advance().unwrap().is_none());
    let address = until(|| {
        let status = &host.monitor.lock().unwrap().status;
        (status.open.as_deref() == Some(&[1])).then(|| status.address.clone())
    });
    let mut guest = join(menu, &address);
    assert!(!host_output.exists() && !guest_output.exists());
    let guest = until(|| guest.advance().unwrap()).state;
    let host = until(|| host.advance().unwrap()).state;
    assert_eq!((host.player, guest.player), (Player(0), Player(1)));
    for side in [&host, &guest] {
        assert_eq!(side.game.save(), game.save());
    }
    for path in [&host_output, &guest_output] {
        assert_eq!(fs::read(path).unwrap(), initial);
    }

    // Check the guest's first order against an independent local turn.
    let unit = game
        .world()
        .units()
        .find(|u| u.is_factory() && u.player() == guest.player)
        .unwrap()
        .id();
    let produce = Command::Produce { unit };
    let mut source = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
    assert!(turns.submit(source.issue(produce).unwrap()).unwrap());
    game.advance(turns.seal().unwrap()).unwrap();
    let jobs = [host, guest].map(|mut side| {
        std::thread::spawn(move || {
            let orders = if side.player == Player(1) {
                vec![produce]
            } else {
                vec![]
            };
            side.advance(orders).unwrap();
            side.game.save()
        })
    });
    until(|| jobs.iter().all(|j| j.is_finished()).then_some(()));
    for job in jobs {
        assert_eq!(job.join().unwrap(), game.save());
    }
    let updated = fs::read(&guest_output).unwrap();
    assert_ne!(updated, initial);
    assert_eq!(updated, fs::read(&host_output).unwrap());
    let restored = Recovery::decode(Land::arena(), &updated).unwrap();
    assert_eq!(restored.latest().save(), game.save());
    assert_eq!(fs::read(&host_input).unwrap(), initial);
    assert_eq!(fs::read(&previewed).unwrap(), initial);
    assert_eq!(fs::read(&guest_input).unwrap(), replacement);
}
