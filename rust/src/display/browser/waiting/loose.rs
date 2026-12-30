//! A loose terrain is shared by content, even when the local paths differ.
use super::{
    KeyCode, Picker, Waiting,
    setup::{Action, Setup},
};
use crate::options::parse;
use moon2510::land::Land;
use moon2510::session::{Session, TICKS_PER_TURN};
use moon2510::world::{Command, Player};
use std::fs;
use std::path::PathBuf;
use std::time::Duration;

struct Maps(PathBuf);

impl Drop for Maps {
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
    panic!("timed out waiting for loose terrain peers");
}

#[test]
fn loose_map_join_checks_the_preview_before_connecting_across_local_paths() {
    use KeyCode::*;
    let dir = std::env::temp_dir().join(format!("moon-loose-setup-{}", std::process::id()));
    fs::create_dir(&dir).unwrap();
    let maps = Maps(dir);
    let local = maps.0.join("my map.lnd");
    let remote = maps.0.join("host.lnd");
    let mut bytes = [0u8; 32 + 16 * 16 * 7 + 4];
    bytes[0] = 16;
    bytes[4] = 16;
    fs::write(&local, bytes).unwrap();
    fs::write(&remote, bytes).unwrap();

    let options = |mode: &str, flags: &[&str]| {
        parse(mode.into(), flags.iter().map(|s| s.to_string())).unwrap()
    };
    let mut menu = Setup::new(options("skirmish", &["--land", local.to_str().unwrap()])).unwrap();
    let preview = menu.preview_save();
    let land = Land::parse(&bytes, None).unwrap();
    let game = Session::restore(land, &preview).unwrap();
    let unit = game
        .world()
        .units()
        .find(|u| u.player() == Player(1) && u.is_factory())
        .unwrap()
        .id();
    let mut host = Waiting::new(options(
        "host",
        &[
            "127.0.0.1:0",
            "--window",
            "--land",
            remote.to_str().unwrap(),
        ],
    ));
    assert!(host.advance().unwrap().is_none());
    let address = until(|| {
        let status = &host.monitor.lock().unwrap().status;
        (status.open.as_deref() == Some(&[1])).then(|| status.address.clone())
    });
    let press = |menu: &mut Setup, key| {
        let input = menu.key(key).unwrap();
        assert!(menu.apply(input).is_none());
    };
    for key in [KeyN, ArrowRight, Tab, Tab] {
        press(&mut menu, key);
    }
    let digits = [
        Digit0, Digit1, Digit2, Digit3, Digit4, Digit5, Digit6, Digit7, Digit8, Digit9,
    ];
    for digit in address.strip_prefix("127.0.0.1:").unwrap().bytes() {
        press(&mut menu, digits[usize::from(digit - b'0')]);
    }

    // A valid edit to one height leaves the form open. Restoring the
    // original file must allow retry without retyping the endpoint.
    let mut edited = bytes;
    edited[32] = 1;
    fs::write(&local, edited).unwrap();
    press(&mut menu, Enter);
    assert!(matches!(menu.key(Tab), Some(Action::Edit(_))));
    assert_eq!(menu.preview_save(), preview);
    fs::write(&local, bytes).unwrap();
    press(&mut menu, Enter);
    let mut guest = menu.into_waiting().unwrap();
    let guest = until(|| guest.advance().unwrap()).state;
    let host = until(|| host.advance().unwrap()).state;
    assert_eq!((host.player, guest.player), (Player(0), Player(1)));
    let jobs = [host, guest].map(|mut side| {
        assert_eq!(side.game.save(), preview);
        std::thread::spawn(move || {
            let orders = if side.player == Player(1) {
                vec![Command::Produce { unit }]
            } else {
                vec![]
            };
            side.advance(orders).unwrap();
            assert_eq!(side.game.world().tick(), TICKS_PER_TURN as u64);
            assert_eq!(
                side.game.world().unit(unit).unwrap().production(),
                Some((1, 15))
            );
            side.game.save()
        })
    });
    until(|| jobs.iter().all(|job| job.is_finished()).then_some(()));
    let [host, guest] = jobs.map(|job| job.join().unwrap());
    assert_eq!(host, guest);
}
