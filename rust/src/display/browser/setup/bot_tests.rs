//! Drive the network form through the window's key path, stopping before
//! opening a socket. Only a confirmed roster should reach host options.
use super::{Action, KeyCode, Mode, Options, Picker, Setup, network::Input};
use KeyCode::{
    ArrowDown, ArrowRight, Digit1, Digit2, Digit4, Digit6, Enter, Escape, KeyB, KeyN, KeyR, Space,
};

fn keys(menu: &mut Setup, keys: &[KeyCode]) {
    for &key in keys {
        let action = menu.key(key).unwrap_or_else(|| panic!("unhandled {key:?}"));
        assert_ne!(action, Action::Quit);
        assert_ne!(
            action,
            Action::Edit(Input::Start),
            "unexpected connection on {key:?}"
        );
        assert!(menu.apply(action).is_none(), "unexpected launch on {key:?}");
    }
}

fn network(roster: &str) -> Setup {
    let args = format!("--arena --seed 47 --fog {roster}");
    let opts = crate::options::parse("skirmish".into(), args.split_whitespace().map(String::from))
        .unwrap();
    let mut menu = Setup::new(opts).unwrap();
    keys(&mut menu, &[KeyN]);
    menu
}

fn options(menu: &Setup) -> Options {
    assert_eq!(menu.key(Enter), Some(Action::Edit(Input::Start)));
    menu.network.as_ref().unwrap().options(&menu.opts).unwrap()
}

#[test]
fn accepting_bots_preserves_endpoint_host_and_match_settings() {
    let mut menu = network("--teams 0,1,0,1 --bots 3 --autosave match.state");
    let opening = menu.game.save();
    // Type a replacement port, then move hosting from P0 to P2.
    keys(
        &mut menu,
        &[ArrowDown, ArrowDown, Digit6, Digit4, Digit2, Digit1],
    );
    keys(&mut menu, &[ArrowDown, ArrowRight, ArrowRight]);
    assert_eq!(options(&menu).host_slot, Some(2));
    keys(&mut menu, &[ArrowDown, Space]); // Enable automatic local control.
    keys(&mut menu, &[KeyB, Space]);
    assert_eq!(menu.opts.bots, [3]);
    keys(&mut menu, &[Enter]);
    assert_eq!(menu.opts.bots, [0, 3]);
    let opts = options(&menu);
    assert!(matches!(opts.mode, Mode::Host(addr) if addr == "127.0.0.1:6421"));
    assert_eq!((opts.host_slot, opts.slot), (Some(2), None));
    assert_eq!(opts.bots, [0, 3]);
    assert_eq!(opts.players, Some(4));
    assert_eq!(opts.teams.as_deref(), Some(&[0, 1, 0, 1][..]));
    assert_eq!(opts.seed, Some(47));
    assert!(opts.fog && opts.auto && opts.window && !opts.setup);
    assert_eq!(opts.autosave, Some("match.state".into()));
    assert_eq!(menu.game.save(), opening);
}

#[test]
fn only_hosts_edit_bots_and_their_own_slot_stays_reserved() {
    let mut menu = network("--players 4");
    keys(&mut menu, &[ArrowRight]);
    assert!(matches!(options(&menu).mode, Mode::Join(_)));
    assert_eq!(menu.key(KeyB), None);
    keys(
        &mut menu,
        &[ArrowRight, KeyB, Space, ArrowDown, Space, Enter],
    );
    let opts = options(&menu);
    assert!(matches!(opts.mode, Mode::Host(_)));
    assert_eq!(opts.host_slot, Some(0));
    assert_eq!(opts.bots, [1]);
}

#[test]
fn assigning_every_guest_keeps_the_draft_open_for_correction() {
    let mut menu = network("--players 4");
    keys(
        &mut menu,
        &[
            KeyB, ArrowDown, Space, ArrowDown, Space, ArrowDown, Space, Enter,
        ],
    );
    assert!(menu.opts.bots.is_empty());
    // P3 is still selected. Free it and keep both previous choices.
    keys(&mut menu, &[Space, Enter]);
    assert_eq!(menu.opts.bots, [1, 2]);
    let opts = options(&menu);
    assert_eq!(opts.host_slot, Some(0));
    assert_eq!(opts.bots, [1, 2]);
}

#[test]
fn escape_discards_reset_and_edits_until_reset_is_confirmed() {
    let mut menu = network("--players 4 --bots 1,3");
    keys(
        &mut menu,
        &[KeyB, KeyR, ArrowDown, ArrowDown, Space, Escape],
    );
    assert_eq!(menu.opts.bots, [1, 3]);
    assert_eq!(options(&menu).bots, [1, 3]);
    keys(&mut menu, &[KeyB, KeyR]);
    assert_eq!(menu.opts.bots, [1, 3]);
    keys(&mut menu, &[Enter]);
    assert!(menu.opts.bots.is_empty());
    assert!(options(&menu).bots.is_empty());
    keys(&mut menu, &[Escape]);
    assert_eq!(menu.key(Enter), Some(Action::Start));
}

#[test]
fn full_roster_reaches_the_last_slot_and_keeps_it_when_reopening_network() {
    let mut menu = network("--players 16");
    keys(&mut menu, &[KeyB]);
    keys(&mut menu, &[ArrowDown; 15]);
    keys(&mut menu, &[Space, Enter]);
    assert_eq!(options(&menu).bots, [15]);
    keys(&mut menu, &[Escape]);
    assert_eq!(menu.key(Enter), Some(Action::Network));
    keys(&mut menu, &[KeyN, KeyB, ArrowDown, Space, Enter]);
    let opts = options(&menu);
    assert_eq!(opts.players, Some(16));
    assert_eq!(opts.bots, [1, 15]);
}
