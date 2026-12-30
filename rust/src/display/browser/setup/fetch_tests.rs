//! Fetching a live host's setup is a preview. Joining requires a second,
//! explicit action even when the host only has one guest slot left.
use super::{
    Action, KeyCode, Land, Map, Mode, Picker, Player, Result, Setup, Waiting, network::Input,
};
use crate::options::parse;
use moon2510::skirmish;
use std::{net::TcpListener, time::Duration};

fn until<T>(mut poll: impl FnMut() -> Option<T>) -> T {
    for _ in 0..2000 {
        if let Some(value) = poll() {
            return value;
        }
        std::thread::sleep(Duration::from_millis(5));
    }
    panic!("timed out waiting for skirmish setup");
}

fn press(menu: &mut Setup, key: KeyCode) {
    let action = menu.key(key).unwrap_or_else(|| panic!("unhandled {key:?}"));
    assert_ne!(action, Action::Quit);
    assert!(menu.apply(action).is_none());
}

fn guest_form(address: &str) -> Result<Setup> {
    let menu = Setup::new(parse("skirmish".into(), ["--builders".into()].into_iter())?)?;
    assert!(menu.game.world().builder_skirmish());
    join_form(menu, address)
}

fn join_form(mut menu: Setup, address: &str) -> Result<Setup> {
    use KeyCode::*;
    press(&mut menu, KeyN);
    assert_eq!(menu.key(KeyF), None);
    press(&mut menu, ArrowRight);
    press(&mut menu, Tab);
    let digits = [
        Digit0, Digit1, Digit2, Digit3, Digit4, Digit5, Digit6, Digit7, Digit8, Digit9,
    ];
    for byte in address.bytes() {
        press(
            &mut menu,
            match byte {
                b'.' => Period,
                b':' => Tab,
                b'0'..=b'9' => digits[usize::from(byte - b'0')],
                _ => panic!("expected an IPv4 endpoint"),
            },
        );
    }
    let opts = menu.network.as_ref().unwrap().options(&menu.opts)?;
    assert!(matches!(opts.mode, Mode::Join(addr) if addr == address));
    assert_eq!(menu.key(KeyF), Some(Action::Edit(Input::Fetch)));
    Ok(menu)
}

#[test]
fn isolated_guest_can_fetch_a_playable_roster_before_joining() -> Result<()> {
    use KeyCode::*;
    let (menu, path) = super::tests::isolated_setup("guest")?;
    let mut host = Waiting::new(parse(
        "host".into(),
        [
            "127.0.0.1:0",
            "--window",
            "--land",
            path.to_str().unwrap(),
            "--players",
            "4",
            "--bots",
            "2,3",
            "--seed",
            "27",
            "--fog",
        ]
        .into_iter()
        .map(String::from),
    )?);
    let address = until(|| {
        assert!(host.advance().unwrap().is_none());
        let status = host.status();
        (status.open.as_deref() == Some(&[1])).then_some(status.address)
    });
    let mut menu = join_form(menu, &address)?;
    press(&mut menu, Enter);
    assert_eq!(menu.error.as_deref(), Some(super::ISOLATED));
    assert!(menu.waiting.is_none());

    // Only the teams separated the two shores. The host uses free-for-all.
    press(&mut menu, KeyF);
    until(|| (!menu.poll_fetch()).then_some(()));
    assert!(menu.error.is_none(), "{:?}", menu.error);
    assert!(!menu.game.finished());
    assert!(menu.opts.teams.is_none() && menu.opts.fog);
    assert!(menu.waiting.is_none());
    assert_eq!(host.status().open.as_deref(), Some(&[1][..]));
    let opening = menu.preview_save();
    press(&mut menu, Enter);
    let mut guest = menu.into_waiting().expect("guest admission");
    let guest = until(|| guest.advance().unwrap()).state;
    let host = until(|| host.advance().unwrap()).state;
    assert_eq!((host.player, guest.player), (Player(0), Player(1)));
    assert!(guest.game.save() == opening);
    assert!(host.game.save() == opening);
    std::fs::remove_file(path)?;
    Ok(())
}

#[test]
fn fetching_an_arena_from_builder_setup_leaves_the_last_slot_open_until_enter() -> Result<()> {
    use KeyCode::*;
    let args = "127.0.0.1:0 --window --arena --seed 123 --teams 3,4,3,4 --bots 1,2 --host-slot 3 --turns 42 --fog";
    let mut host = Waiting::new(parse(
        "host".into(),
        args.split_whitespace().map(String::from),
    )?);
    let address = until(|| {
        assert!(host.advance().unwrap().is_none());
        let status = host.status();
        (status.open.as_deref() == Some(&[0])).then_some(status.address)
    });
    let mut menu = guest_form(&address)?;
    press(&mut menu, KeyF);
    until(|| (!menu.poll_fetch()).then_some(()));
    assert!(menu.error.is_none(), "{:?}", menu.error);

    let mut reference = skirmish::start_match(Land::arena(), 4, None, 123)?
        .with_teams(&[3, 4, 3, 4])?
        .with_fog()?;
    let opening = reference.save();
    assert_eq!(menu.preview_save(), opening);
    let opts = menu.network.as_ref().unwrap().options(&menu.opts)?;
    assert!(matches!(opts.mode, Mode::Join(addr) if addr == address));
    assert!(matches!(opts.map, Map::Arena) && !opts.builders);
    assert_eq!((opts.slot, opts.host_slot), (Some(0), Some(3)));
    assert_eq!(
        (opts.seed, opts.turns, opts.players),
        (Some(123), Some(42), Some(4))
    );
    assert_eq!(opts.teams.as_deref(), Some(&[3, 4, 3, 4][..]));
    assert!(opts.fog && opts.bots.is_empty());
    assert!(menu.waiting.is_none());
    assert_eq!(menu.key(Enter), Some(Action::Edit(Input::Start)));
    assert!(host.advance()?.is_none());
    assert_eq!(host.status().open.as_deref(), Some(&[0][..]));

    press(&mut menu, Enter);
    let mut guest = menu.into_waiting().expect("Enter starts admission");
    let guest = until(|| guest.advance().unwrap()).state;
    let host = until(|| host.advance().unwrap()).state;
    assert_eq!((host.player, guest.player), (Player(3), Player(0)));
    let orders = skirmish::bot(reference.world(), Player(0));
    reference.advance(crate::local_turn(&reference, Player(0), orders)?)?;
    let jobs = [host, guest].map(|mut side| {
        assert_eq!(side.game.save(), opening);
        assert_eq!(side.remaining, 42);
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
fn cancelled_or_disconnected_fetch_keeps_the_builder_preview_and_endpoint() -> Result<()> {
    let listener = TcpListener::bind("127.0.0.1:0")?;
    listener.set_nonblocking(true)?;
    let address = listener.local_addr()?.to_string();
    let mut menu = guest_form(&address)?;
    let opening = menu.preview_save();
    for cancel in [true, false] {
        press(&mut menu, KeyCode::KeyF);
        // An accepted but silent socket keeps the operation pending without
        // relying on a race between the test thread and the network worker.
        let socket = until(|| match listener.accept() {
            Ok((stream, _)) => Some(stream),
            Err(e) if e.kind() == std::io::ErrorKind::WouldBlock => None,
            Err(e) => panic!("accept failed: {e}"),
        });
        if cancel {
            assert!(menu.poll_fetch());
            assert_eq!(menu.key(KeyCode::Enter), None);
            assert_eq!(menu.key(KeyCode::Escape), Some(Action::Cancel));
            press(&mut menu, KeyCode::Escape);
            assert!(!menu.poll_fetch());
        }
        drop(socket);
        until(|| (!menu.poll_fetch()).then_some(()));
        if !cancel {
            assert!(menu.error.is_some());
        }
        assert_eq!(menu.preview_save(), opening);
        assert!(menu.opts.builders && menu.waiting.is_none());
        assert_eq!(menu.key(KeyCode::KeyF), Some(Action::Edit(Input::Fetch)));
        let opts = menu.network.as_ref().unwrap().options(&menu.opts)?;
        assert!(matches!(opts.mode, Mode::Join(addr) if addr == address));
    }
    Ok(())
}
