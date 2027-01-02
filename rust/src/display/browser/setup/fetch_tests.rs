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

// Each participant has its own path. Removing it before network setup
// catches accidental reads during either the query or the actual join.
fn frozen_setup(case: &str, save: &[u8], extra: &[&str]) -> Result<Setup> {
    let file = std::env::temp_dir().join(format!("moon-fetch-{case}-{}.sav", std::process::id()));
    let opts = parse(
        "skirmish".into(),
        ["--load", file.to_str().unwrap()]
            .into_iter()
            .chain(extra.iter().copied())
            .map(String::from),
    )?;
    crate::recovery_file::write_new(&file, save)?;
    let menu = Setup::new(opts);
    std::fs::remove_file(file)?;
    menu
}

#[test]
fn saved_guests_fetch_only_the_host_roster_then_join_the_frozen_checkpoint() -> Result<()> {
    use crate::host_settings::Source;
    use KeyCode::*;
    let mut game = skirmish::start_match(Land::arena(), 4, None, 91)?
        .with_teams(&[7, 8, 7, 8])?
        .with_fog()?;
    let earlier = game.save();
    game.advance(moon2510::turns::Host::new(4)?.seal()?)?;
    let save = game.save();
    let mut host = frozen_setup("host", &save, &["--bots", "1,2", "--turns", "37"])?;
    for key in [KeyN, Tab, Tab, Tab, ArrowRight] {
        press(&mut host, key);
    }
    let mut options = host.network.as_ref().unwrap().options(&host.opts)?;
    assert_eq!(options.load, host.opts.load);
    assert_eq!(options.host_slot, Some(3));
    // Only the test listener needs an ephemeral port.
    options.mode = Mode::Host("127.0.0.1:0".into());
    let mut host = Waiting::from_setup(options, host.launch_data()?);
    let address = until(|| {
        assert!(host.advance().unwrap().is_none());
        let status = host.status();
        (status.open.as_deref() == Some(&[0])).then_some(status.address)
    });
    for mut rejected in [
        guest_form(&address)?,
        join_form(frozen_setup("earlier", &earlier, &[])?, &address)?,
    ] {
        let before = rejected.preview_save();
        press(&mut rejected, KeyF);
        until(|| (!rejected.poll_fetch()).then_some(()));
        assert!(rejected.error.is_some());
        assert_eq!(rejected.preview_save(), before);
        let opts = rejected.network.as_ref().unwrap().options(&rejected.opts)?;
        assert!(opts.settings == Source::Manual);
        assert_eq!((opts.host_slot, opts.slot), (Some(0), Some(1)));
        assert!(rejected.waiting.is_none());
    }
    let local = frozen_setup("guest", &save, &["--turns", "9"])?;
    let path = local.opts.load.clone();
    let mut guest = join_form(local, &address)?;
    // Local control and endpoint survive both the query and a refresh.
    for key in [Tab, Tab, Tab, ArrowRight] {
        press(&mut guest, key);
    }
    for _ in 0..2 {
        press(&mut guest, KeyF);
        until(|| (!guest.poll_fetch()).then_some(()));
        assert!(guest.error.is_none(), "{:?}", guest.error);
        assert!(guest.waiting.is_none());
        assert_eq!(host.status().open.as_deref(), Some(&[0][..]));
        assert_eq!(guest.preview_save(), save);
        assert_eq!(guest.opts.turns, Some(9));
        assert_eq!(guest.opts.teams.as_deref(), Some(&[7, 8, 7, 8][..]));
        assert!(guest.opts.fog);
        press(&mut guest, ArrowRight);
        let opts = guest.network.as_ref().unwrap().options(&guest.opts)?;
        assert_eq!(opts.load, path);
        assert!(matches!(opts.map, Map::Arena));
        assert!(matches!(opts.mode, Mode::Join(addr) if addr == address));
        assert_eq!(
            (opts.host_slot, opts.slot, opts.turns),
            (Some(3), Some(0), Some(37))
        );
        assert!(opts.auto && opts.bots.is_empty());
        assert!(matches!(opts.settings, Source::Preview { bots: 0b0110 }));
        assert!(opts.players.is_none() && opts.seed.is_none() && opts.teams.is_none() && !opts.fog);
    }
    press(&mut guest, Enter);
    let mut guest = guest.into_waiting().expect("admit saved guest");
    let guest = until(|| guest.advance().unwrap()).state;
    let host = until(|| host.advance().unwrap()).state;
    assert_eq!((host.player, guest.player), (Player(3), Player(0)));
    assert!(guest.auto);
    for state in [host, guest] {
        assert_eq!(state.game.save(), save);
        assert_eq!(state.remaining, 37);
    }
    Ok(())
}

#[test]
fn tick_zero_saves_require_matching_saved_settings_even_for_identical_openings() -> Result<()> {
    use moon2510::peer::{HostSettings, SkirmishMap};
    let address = "127.0.0.1:2510";
    let game = skirmish::start_match(Land::arena(), 4, None, 0)?;
    let save = game.save();
    let mut saved = join_form(frozen_setup("zero", &save, &[])?, address)?;
    let settings = HostSettings {
        map: SkirmishMap::Arena,
        seed: 0,
        saved_tick: Some(0),
        turns: 21,
        count: 4,
        host: 2,
        bots: 0b1010,
        open: 1,
        teams: None,
        fog: false,
        design: None,
        factory_slots: 0,
        funds: 0,
        terrain: saved.terrain,
        checksum: u64::from_le_bytes(*save.last_chunk::<8>().unwrap()),
    };
    let mut fresh = join_form(
        Setup::new(parse(
            "skirmish".into(),
            ["--arena", "--players", "4", "--seed", "0"]
                .into_iter()
                .map(String::from),
        )?)?,
        address,
    )?;
    assert_eq!(fresh.preview_save(), save);
    assert!(fresh.adopt_settings(&settings).is_err());
    for bad in [
        HostSettings {
            saved_tick: None,
            ..settings.clone()
        },
        HostSettings {
            saved_tick: Some(5),
            ..settings.clone()
        },
        HostSettings {
            checksum: settings.checksum ^ 1,
            ..settings.clone()
        },
        HostSettings {
            terrain: settings.terrain ^ 1,
            ..settings.clone()
        },
        HostSettings {
            open: 0,
            ..settings.clone()
        },
    ] {
        assert!(saved.adopt_settings(&bad).is_err());
        let opts = saved.network.as_ref().unwrap().options(&saved.opts)?;
        assert_eq!(
            (opts.host_slot, opts.slot, opts.turns),
            (Some(0), Some(1), None)
        );
        assert_eq!(saved.preview_save(), save);
    }
    saved.adopt_settings(&settings)?;
    let opts = saved.network.as_ref().unwrap().options(&saved.opts)?;
    assert_eq!(
        (opts.host_slot, opts.slot, opts.turns),
        (Some(2), Some(0), Some(21))
    );
    Ok(())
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
    assert_eq!(host.status().bots, Some(0b1100));
    let opening = menu.preview_save();
    press(&mut menu, Enter);
    let mut guest = menu.into_waiting().expect("guest admission");
    let joined = until(|| guest.advance().unwrap()).state;
    assert_eq!(guest.status().bots, Some(0b1100));
    assert!(guest.status().open.is_none());
    let host = until(|| host.advance().unwrap()).state;
    assert_eq!((host.player, joined.player), (Player(0), Player(1)));
    assert!(joined.game.save() == opening);
    assert!(host.game.save() == opening);
    std::fs::remove_file(path)?;
    Ok(())
}

#[test]
fn fetching_smaller_roster_drops_only_an_absent_local_seat() -> Result<()> {
    use KeyCode::*;
    let opening = skirmish::start(Land::arena(), None, 123)?
        .with_fog()?
        .save();
    for (local, retained, host_slot) in [(3, None, 1), (1, Some(1), 0)] {
        let args = format!(
            "127.0.0.1:0 --window --arena --players 2 --host-slot {host_slot} --seed 123 --fog"
        );
        let mut host = Waiting::new(parse(
            "host".into(),
            args.split_whitespace().map(String::from),
        )?);
        let guest_slot = 1 - host_slot;
        let address = until(|| {
            assert!(host.advance().unwrap().is_none());
            let status = host.status();
            (status.open.as_deref() == Some(&[guest_slot])).then_some(status.address)
        });
        let mut menu = Setup::new(parse(
            "skirmish".into(),
            "--arena --players 4".split_whitespace().map(String::from),
        )?)?;
        menu.set_seat(Some(local))?;
        let mut menu = join_form(menu, &address)?;
        press(&mut menu, KeyF);
        until(|| (!menu.poll_fetch()).then_some(()));
        assert!(menu.error.is_none(), "{:?}", menu.error);
        assert_eq!(menu.preview_save(), opening);
        assert_eq!(
            (menu.opts.players, menu.opts.host_slot),
            (Some(2), retained)
        );
        let opts = menu.network.as_ref().unwrap().options(&menu.opts)?;
        assert_eq!(
            (opts.host_slot, opts.slot),
            (Some(host_slot), Some(guest_slot))
        );
        assert!(menu.waiting.is_none());
        assert_eq!(host.status().open.as_deref(), Some(&[guest_slot][..]));

        press(&mut menu, Enter);
        let mut guest = menu.into_waiting().expect("Enter starts admission");
        let joined = until(|| guest.advance().unwrap()).state;
        let hosted = until(|| host.advance().unwrap()).state;
        assert_eq!(
            (hosted.player, joined.player),
            (Player(host_slot), Player(guest_slot))
        );
        assert_eq!(hosted.game.save(), opening);
        assert_eq!(joined.game.save(), opening);
    }
    Ok(())
}

#[test]
fn fetching_an_arena_from_builder_setup_leaves_the_last_slot_open_until_enter() -> Result<()> {
    arena_fetch_and_join("127.0.0.1:0", guest_form)
}

#[test]
fn ipv6_invite_fetches_the_arena_and_joins_the_last_seat() -> Result<()> {
    use std::io::ErrorKind;
    // Probe only the local stack. Once the bind succeeds, any error from the
    // actual lobby, invitation, preview or turn exchange must fail this test.
    let bind = "[::1]:0";
    if let Err(error) = TcpListener::bind(bind) {
        // Address family unsupported may have no portable ErrorKind.
        let family_unavailable = match std::env::consts::OS {
            "linux" | "android" => Some(97),
            "macos" | "ios" | "freebsd" | "openbsd" | "netbsd" | "dragonfly" => Some(47),
            "windows" => Some(10047),
            _ => None,
        };
        if matches!(
            error.kind(),
            ErrorKind::AddrNotAvailable | ErrorKind::Unsupported
        ) || family_unavailable.is_some_and(|code| error.raw_os_error() == Some(code))
        {
            return Ok(());
        }
        return Err(error.into());
    }
    arena_fetch_and_join(bind, |invite| {
        let endpoint = invite.parse::<std::net::SocketAddrV6>()?;
        assert!(endpoint.ip().is_loopback());
        assert_ne!(endpoint.port(), 0);
        let mut menu = Setup::new(parse("skirmish".into(), ["--builders".into()].into_iter())?)?;
        press(&mut menu, KeyCode::KeyN);
        let form = menu.network.as_mut().unwrap();
        form.paste(invite)?;
        assert_eq!(form.query_address()?, std::net::SocketAddr::V6(endpoint));
        assert_eq!(menu.key(KeyCode::KeyF), Some(Action::Edit(Input::Fetch)));
        Ok(menu)
    })
}

fn arena_fetch_and_join(bind: &str, guest: impl FnOnce(&str) -> Result<Setup>) -> Result<()> {
    use KeyCode::*;
    let args = format!(
        "{bind} --window --arena --seed 123 --teams 3,4,3,4 --bots 1,2 --host-slot 3 --turns 42 --fog"
    );
    let mut host = Waiting::new(parse(
        "host".into(),
        args.split_whitespace().map(String::from),
    )?);
    let address = until(|| {
        assert!(host.advance().unwrap().is_none());
        let status = host.status();
        (status.open.as_deref() == Some(&[0])).then_some(status.address)
    });
    host.refresh_status();
    let invite = host.invite().expect("bound listener with an open slot");
    assert_eq!(invite, address);
    let mut menu = guest(invite)?;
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

#[test]
fn losing_a_seat_allows_a_fresh_preview_without_an_automatic_join() -> Result<()> {
    use KeyCode::*;
    let mut host = Waiting::new(parse(
        "host".into(),
        "127.0.0.1:0 --window --arena --players 3 --seed 123 --fog --turns 42"
            .split_whitespace()
            .map(String::from),
    )?);
    let address = until(|| {
        assert!(host.advance().unwrap().is_none());
        let s = host.status();
        (s.open.as_deref() == Some(&[1, 2])).then_some(s.address)
    });
    let fetch = || -> Result<Setup> {
        let mut menu = guest_form(&address)?;
        press(&mut menu, KeyF);
        until(|| (!menu.poll_fetch()).then_some(()));
        assert!(menu.error.is_none(), "{:?}", menu.error);
        assert_eq!(
            menu.network.as_ref().unwrap().options(&menu.opts)?.slot,
            Some(1)
        );
        Ok(menu)
    };
    // Several guests preview the same seat before the first accepts it.
    let mut first = fetch()?;
    let mut retry = fetch()?;
    let mut back = fetch()?;
    let opening = retry.preview_save();
    press(&mut first, Enter);
    let mut first = first.into_waiting().unwrap();
    assert!(first.advance()?.is_none());
    until(|| (host.status().open.as_deref() == Some(&[2])).then_some(()));
    let refresh = Some(Action::Edit(Input::Fetch));
    for menu in [&mut back, &mut retry] {
        press(menu, Enter);
        assert_eq!(menu.key(KeyF), None);
        let waiting = menu.waiting.as_mut().unwrap();
        until(|| {
            assert!(waiting.poll_connection().is_none());
            waiting.failure().map(|_| ())
        });
        assert_eq!(menu.key(KeyF), refresh);
        assert_eq!(menu.key(Enter), None);
        for (w, h) in [(600, 370), (2400, 1480), (1800, 740)] {
            let c = super::Canvas::new(w, h);
            let at = [(c.w - 1200.) * 0.5 + 440., (c.h - 740.) * 0.5 + 668.].map(|x| x * c.scale);
            assert_eq!(menu.click(&c, at), refresh);
        }
    }
    press(&mut back, Escape);
    assert_eq!(back.key(Enter), None);
    assert_eq!(back.key(KeyF), refresh);
    assert!(back.waiting.is_none() && back.fetch.is_none());
    press(&mut back, KeyF);
    press(&mut back, Escape);
    assert_eq!(back.key(Enter), None);
    assert_eq!(back.preview_save(), opening);

    press(&mut retry, KeyF);
    assert!(retry.waiting.is_none() && retry.fetch.is_some());
    until(|| (!retry.poll_fetch()).then_some(()));
    assert!(retry.error.is_none(), "{:?}", retry.error);
    assert_eq!(
        retry.network.as_ref().unwrap().options(&retry.opts)?.slot,
        Some(2)
    );
    assert_eq!(retry.preview_save(), opening);
    assert_eq!(host.status().open.as_deref(), Some(&[2][..]));
    press(&mut retry, Enter);
    let mut last = retry.into_waiting().unwrap();
    assert!(last.advance()?.is_none());
    let peers = [&mut host, &mut first, &mut last].map(|side| until(|| side.advance().unwrap()));
    for (slot, peer) in peers.iter().enumerate() {
        assert_eq!(peer.state.player.0 as usize, slot);
        assert_eq!(peer.state.game.save(), opening);
    }
    Ok(())
}

#[test]
fn recovery_setup_preserves_both_controllers_and_rejoins_the_exported_turn() -> Result<()> {
    recovery_setup_round_trip(None)
}

#[test]
fn recovery_setup_warns_the_new_host_when_the_guest_is_one_turn_behind() -> Result<()> {
    recovery_setup_round_trip(Some(Player(3)))
}

#[test]
fn recovery_setup_warns_the_guest_when_the_new_host_is_one_turn_behind() -> Result<()> {
    recovery_setup_round_trip(Some(Player(0)))
}

fn recovery_setup_round_trip(behind: Option<Player>) -> Result<()> {
    use crate::display::{
        Canvas, ElementState, MouseButton, WindowEvent, rescue::Rescue, rescue_panel,
    };
    use KeyCode::*;
    use winit::event::DeviceId;
    let mut host = Setup::new(parse(
        "skirmish".into(),
        "--arena --teams 3,4,3,4 --seed 123 --bots 1,2 --turns 42 --fog"
            .split_whitespace()
            .map(String::from),
    )?)?;
    let listener = TcpListener::bind("127.0.0.1:0")?;
    let address = listener.local_addr()?;
    let mut guest = guest_form(&address.to_string())?;
    for key in [KeyN, Tab, Tab] {
        press(&mut host, key);
    }
    for digit in address.port().to_string().chars() {
        host.apply(Action::Edit(Input::Insert(digit)));
    }
    // P3 hosts. P0 uses automatic control and fetches the original preview.
    for key in [Tab, ArrowRight] {
        press(&mut host, key);
    }
    for key in [Tab, Tab, Tab, ArrowRight] {
        press(&mut guest, key);
    }
    drop(listener);
    let mut checkpoint = host.preview_save();
    let mut uninterrupted = crate::Session::restore(Land::arena(), &checkpoint)?;
    let opening_credits = uninterrupted.world().credits(Player(3));
    for (recovering, swap) in [(false, false), (true, false), (true, true)] {
        if swap {
            for menu in [&mut host, &mut guest] {
                assert_eq!(menu.key(KeyH), Some(Action::Edit(Input::SwapHost)));
                for (width, height) in [(600, 370), (2400, 1480), (1800, 740)] {
                    let c = Canvas::new(width, height);
                    let point = [(c.w - 1200.) * 0.5 + 390., (c.h - 740.) * 0.5 + 662.]
                        .map(|x| x * c.scale);
                    assert_eq!(menu.click(&c, point), menu.key(KeyH));
                }
                let before = menu.preview_save();
                press(menu, KeyH);
                assert!(menu.waiting.is_none() && menu.fetch.is_none());
                assert_eq!(menu.preview_save(), before);
            }
            std::mem::swap(&mut host, &mut guest);
        }
        let (host_slot, guest_slot) = if swap { (0, 3) } else { (3, 0) };
        let host_options = host.network.as_ref().unwrap().options(&host.opts)?;
        assert_eq!(host_options.host_slot, Some(host_slot));
        assert_eq!(host_options.auto, swap);
        assert_eq!(host_options.bots, [1, 2]);
        press(&mut host, Enter);
        let waiting = host.waiting.as_mut().unwrap();
        until(|| {
            assert!(waiting.advance().unwrap().is_none());
            (waiting.status().open.as_deref() == Some(&[guest_slot])).then_some(())
        });
        if !recovering {
            press(&mut guest, KeyF);
            until(|| (!guest.poll_fetch()).then_some(()));
            assert!(guest.error.is_none(), "{:?}", guest.error);
        }
        let guest_options = guest.network.as_ref().unwrap().options(&guest.opts)?;
        assert_eq!(guest_options.auto, !swap);
        assert!(guest_options.bots.is_empty());
        assert_eq!(
            (
                guest_options.slot,
                guest_options.host_slot,
                guest_options.turns
            ),
            (Some(guest_slot), Some(host_slot), Some(42))
        );
        assert!(matches!(guest_options.mode,Mode::Join(addr) if addr==address.to_string()));
        assert_eq!(guest_options.recover.is_some(), recovering);
        press(&mut guest, Enter);
        let next = |menu: &mut Setup| {
            let ready = until(|| menu.waiting.as_mut().unwrap().advance().unwrap());
            let mut app = crate::display::with_assets(ready);
            let state = app.state.take().unwrap();
            let rolled_back = swap && behind.is_some_and(|p| p != state.player);
            assert_eq!(
                app.notice.as_deref(),
                rolled_back.then_some("Tick 10 rolled back to 5. Reissue orders.")
            );
            state
        };
        let mut joined = next(&mut guest);
        let mut hosted = next(&mut host);
        assert_eq!(
            (joined.player, hosted.player),
            (Player(guest_slot), Player(host_slot))
        );
        assert_eq!(joined.game.save(), checkpoint);
        assert_eq!(hosted.game.save(), checkpoint);
        // One player can lose the last confirmation. Freeze that player's
        // export before the others advance, then negotiate again after H.
        let mut earlier = if recovering
            && !swap
            && let Some(player) = behind
        {
            let state = if hosted.player == player {
                &hosted
            } else {
                &joined
            };
            Rescue::capture(state, "confirmation lost")?
        } else {
            None
        };
        let base = checkpoint.clone();
        // Reissue a non-idempotent order after rollback. The reference
        // advances once through tick 10 even when the peers play it twice.
        let turns = if swap && behind.is_some() { 2 } else { 1 };
        for _ in 0..turns {
            let commands = if hosted.game.world().tick() == 5 {
                vec![crate::Command::Give {
                    to: Player(1),
                    amount: 100,
                }]
            } else {
                Vec::new()
            };
            let (host_orders, guest_orders) = if swap {
                (Vec::new(), commands.clone())
            } else {
                (commands.clone(), Vec::new())
            };
            let worker = std::thread::spawn(move || {
                joined.advance(guest_orders).unwrap();
                joined
            });
            hosted.advance(host_orders)?;
            joined = worker.join().unwrap();
            // P3 is still the human after the swap. P0 plays automatically
            // and the host always supplies P1 and P2.
            if uninterrupted.world().tick() < hosted.game.world().tick() {
                uninterrupted.advance(crate::local_turn(&uninterrupted, Player(3), commands)?)?;
            }
            checkpoint = uninterrupted.save();
            assert_eq!(joined.game.save(), checkpoint);
            assert_eq!(hosted.game.save(), checkpoint);
        }
        if swap {
            let world = uninterrupted.world();
            assert_eq!(world.tick(), 15);
            assert_eq!(
                world.credits(Player(3)) + 100,
                opening_credits + world.income(Player(3))
            );
            if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
                let file = match behind {
                    None => "handoff.save",
                    Some(Player(0)) => "handoff-host-behind.save",
                    Some(Player(3)) => "handoff-guest-behind.save",
                    _ => unreachable!(),
                };
                std::fs::write(std::path::PathBuf::from(dir).join(file), hosted.game.save())?;
            }
            break;
        }

        let dir =
            std::env::temp_dir().join(format!("moon-reopen-{}-{behind:?}", std::process::id()));
        std::fs::create_dir(&dir)?;
        for (menu, state) in [(&mut host, hosted), (&mut guest, joined)] {
            let stale = recovering && behind == Some(state.player);
            let mut rescue = if stale {
                earlier.take().unwrap()
            } else {
                Rescue::capture(&state, "link closed")?.unwrap()
            };
            assert!(!rescue.request_setup());
            rescue.save_in(&dir);
            assert!(rescue.take_export().is_none());
            if state.player == Player(3) {
                assert!(rescue.request_setup());
            } else {
                let mut c = Canvas::new(900, 520);
                c.from_home = true;
                rescue.draw(&mut c);
                let [x, y, r, b] = rescue_panel::setup_bounds(&c);
                let device_id = DeviceId::dummy();
                let position = ((x + r) * 0.5, (y + b) * 0.5).into();
                let moved = WindowEvent::CursorMoved {
                    device_id,
                    position,
                };
                let click = WindowEvent::MouseInput {
                    device_id,
                    button: MouseButton::Left,
                    state: ElementState::Pressed,
                };
                assert!(!rescue.pointer(&moved, &dir));
                assert!(rescue.pointer(&click, &dir));
            }
            let export = rescue.take_export().unwrap();
            assert!(rescue.take_export().is_none());
            let path = dir.join(&export.name);
            assert_eq!(std::fs::read(&path)?, export.bytes);
            std::fs::remove_file(path)?;
            menu.reopen_recovery(export);
            assert!(menu.error.is_none(), "{:?}", menu.error);
            assert!(menu.recovery.is_some());
            assert!(menu.waiting.is_none() && menu.fetch.is_none());
            assert_eq!(
                &menu.preview_save(),
                if stale { &base } else { &checkpoint }
            );
            assert_eq!(menu.key(KeyF), None);
            assert_eq!(menu.key(Enter), Some(Action::Edit(Input::Start)));
        }
        std::fs::remove_dir(dir)?;
        if recovering && behind.is_some() {
            checkpoint = base;
        }
        let settings = host.network.as_ref().unwrap().options(&host.opts)?;
        assert_eq!(settings.bots, [1, 2]);
        assert_eq!(settings.host_slot, Some(3));
        assert!(matches!(settings.mode,Mode::Host(addr) if addr==address.to_string()));
    }
    Ok(())
}

#[test]
fn returned_local_preview_restarts_from_the_same_opening_and_seat() -> Result<()> {
    let mut menu = Setup::new(parse(
        "skirmish".into(),
        "--arena --players 4 --seed 32 --fog"
            .split_whitespace()
            .map(String::from),
    )?)?;
    menu.set_seat(Some(3))?;
    let opening = menu.preview_save();
    for _ in 0..2 {
        let mut game = menu.apply(Action::Start).expect("local launch").state;
        assert_eq!(game.player, Player(3));
        assert_eq!(game.game.save(), opening);
        game.advance(Vec::new())?;
        assert_ne!(game.game.save(), opening);
        drop(game);
        menu.returned();
        assert!(menu.waiting.is_none() && menu.fetch.is_none() && menu.network.is_none());
        assert!(menu.error.is_none());
        assert_eq!(menu.key(KeyCode::Enter), Some(Action::Start));
        assert_eq!(menu.preview_save(), opening);
    }
    Ok(())
}

#[test]
fn returned_host_and_guest_refresh_a_changed_roster_before_a_loopback_rematch() -> Result<()> {
    use crate::host_settings::Source;
    use KeyCode::*;
    let args = "--arena --teams 3,4,3,4 --seed 123 --bots 1,2 --turns 42 --fog";
    let mut host = Setup::new(parse(
        "skirmish".into(),
        args.split_whitespace().map(String::from),
    )?)?;
    let port = TcpListener::bind("127.0.0.1:0")?;
    let address = port.local_addr()?;
    let mut guest = guest_form(&address.to_string())?;
    let opening = host.preview_save();
    for key in [KeyN, Tab, Tab] {
        press(&mut host, key);
    }
    for digit in address.port().to_string().chars() {
        host.apply(Action::Edit(Input::Insert(digit)));
    }
    // P3 hosts both games. Automatic local control survives on the guest.
    for key in [Tab, ArrowRight] {
        press(&mut host, key);
    }
    for key in [Tab, Tab, Tab, ArrowRight] {
        press(&mut guest, key);
    }
    drop(port);

    for (seat, bots) in [(0, 0b0110), (2, 0b0011)] {
        if seat == 2 {
            // The former guest P0 is now a bot. Opening P2 does not change
            // the game checksum, so a replay of the old claim would be wrong.
            for key in [KeyB, Space, ArrowDown, ArrowDown, Space, Enter] {
                press(&mut host, key);
            }
        }
        press(&mut host, Enter);
        let waiting = host.waiting.as_mut().expect("new host admission");
        until(|| {
            assert!(waiting.advance().unwrap().is_none());
            (waiting.status().open.as_deref() == Some(&[seat])).then_some(())
        });
        press(&mut guest, KeyF);
        until(|| (!guest.poll_fetch()).then_some(()));
        assert!(guest.error.is_none(), "{:?}", guest.error);
        assert!(guest.waiting.is_none());
        assert_eq!(guest.preview_save(), opening);
        if seat == 2 {
            guest.apply(Action::Edit(Input::SelectGuest(0)));
        }
        let preview = guest.network.as_ref().unwrap().options(&guest.opts)?;
        assert_eq!(
            (preview.slot, preview.host_slot, preview.turns),
            (Some(seat), Some(3), Some(42))
        );
        assert!(matches!(preview.settings,Source::Preview{bots: mask} if mask == bots));
        assert!(preview.auto && preview.bots.is_empty());
        press(&mut guest, Enter);
        let next =
            |menu: &mut Setup| until(|| menu.waiting.as_mut().unwrap().advance().unwrap()).state;
        let joined = next(&mut guest);
        let hosted = next(&mut host);
        assert_eq!((joined.player, hosted.player), (Player(seat), Player(3)));
        assert_eq!(joined.game.save(), opening);
        assert_eq!(hosted.game.save(), opening);
        drop(joined);
        drop(hosted);

        for menu in [&mut host, &mut guest] {
            menu.returned();
            assert!(menu.waiting.is_none() && menu.fetch.is_none());
            assert_eq!(menu.preview_save(), opening);
        }
        let settings = host.network.as_ref().unwrap().options(&host.opts)?;
        assert!(matches!(settings.mode, Mode::Host(a) if a == address.to_string()));
        assert_eq!(settings.host_slot, Some(3));
        assert_eq!(settings.bots, if seat == 0 { [1, 2] } else { [0, 1] });
        assert_eq!(host.key(Enter), Some(Action::Edit(Input::Start)));
        assert!(host.error.is_none());
        assert_eq!(guest.network.as_ref().unwrap().query_address()?, address);
        assert!(
            guest
                .error
                .as_deref()
                .is_some_and(|message| message.contains("Press F"))
        );
        assert_eq!(guest.key(KeyF), Some(Action::Edit(Input::Fetch)));
        assert_eq!(guest.key(Enter), None);
        assert_eq!(
            guest.click(&super::Canvas::new(1200, 740), [900., 670.]),
            None
        );
        // Even an old Start event cannot bypass the refreshed-seat gate.
        guest.apply(Action::Edit(Input::Start));
        assert!(guest.waiting.is_none() && guest.fetch.is_none());
    }
    Ok(())
}

#[test]
fn returned_query_cannot_later_replace_the_manual_guest_form() -> Result<()> {
    let listener = TcpListener::bind("127.0.0.1:0")?;
    listener.set_nonblocking(true)?;
    let address = listener.local_addr()?;
    let mut menu = guest_form(&address.to_string())?;
    let previous = menu.preview_save();
    press(&mut menu, KeyCode::KeyF);
    let socket = until(|| match listener.accept() {
        Ok((stream, _)) => Some(stream),
        Err(e) if e.kind() == std::io::ErrorKind::WouldBlock => None,
        Err(e) => panic!("accept failed: {e}"),
    });
    assert!(menu.poll_fetch());
    menu.returned();
    drop(socket);
    assert!(!menu.poll_fetch());
    assert!(menu.waiting.is_none() && menu.fetch.is_none());
    assert_eq!(menu.preview_save(), previous);
    assert_eq!(menu.network.as_ref().unwrap().query_address()?, address);
    // A manual guest never depended on a fetched list and can still join manually.
    assert_eq!(menu.key(KeyCode::Enter), Some(Action::Edit(Input::Start)));
    assert!(
        menu.error
            .as_deref()
            .is_some_and(|text| text.contains("Press F"))
    );
    Ok(())
}
