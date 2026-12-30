//! Exercise the same keyboard actions as the skirmish window. The draft
//! becomes part of the launch options only after a valid confirmation.
use super::{Action, KeyCode, Picker, Setup};
use KeyCode::{ArrowDown, ArrowLeft, ArrowRight, ArrowUp, Enter, Escape, KeyN, KeyT};

fn setup(roster: &str) -> Setup {
    let args = format!("--arena --seed 47 --fog {roster}");
    let opts = crate::options::parse("skirmish".into(), args.split_whitespace().map(String::from))
        .unwrap();
    Setup::new(opts).unwrap()
}

fn direct(teams: &str) -> Vec<u8> {
    let args = format!("--window --arena --seed 47 --fog --teams {teams}");
    let opts =
        crate::options::parse("play".into(), args.split_whitespace().map(String::from)).unwrap();
    crate::prepare(opts).unwrap().state.game.save()
}

fn press(menu: &mut Setup, key: KeyCode) {
    let action = menu.key(key).unwrap_or_else(|| panic!("unhandled {key:?}"));
    assert_ne!(action, Action::Quit);
    assert!(menu.apply(action).is_none(), "unexpected launch on {key:?}");
}

fn stays_in_editor(menu: &mut Setup, key: KeyCode) {
    if menu.key(key).is_some() {
        press(menu, key);
    }
    assert!(menu.network.is_none());
    assert_ne!(menu.key(Escape), Some(Action::Quit));
}

#[test]
fn full_roster_wraps_both_ways_and_committed_teams_reach_network_and_local_play() {
    let mut menu = setup("--players 16");
    press(&mut menu, KeyT);
    stays_in_editor(&mut menu, KeyN);
    // Up from slot zero selects slot fifteen. Down returns to zero.
    for key in [ArrowUp, ArrowRight, ArrowDown, ArrowLeft, Enter] {
        press(&mut menu, key);
    }
    let teams = [15, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 2];
    let save = direct("15,1,0,1,0,1,0,1,0,1,0,1,0,1,0,2");
    assert_eq!(menu.opts.teams.as_deref(), Some(teams.as_slice()));
    assert_eq!(menu.game.save(), save);
    assert_eq!(menu.key(Escape), Some(Action::Quit));

    press(&mut menu, KeyN);
    let network = menu.network.as_ref().unwrap().options(&menu.opts).unwrap();
    assert_eq!(network.players, Some(16));
    assert_eq!(network.teams.as_deref(), Some(teams.as_slice()));
    press(&mut menu, Escape);
    assert!(menu.network.is_none());
    assert_eq!(menu.game.save(), save);
    let action = menu.key(Enter).unwrap();
    let launch = menu.apply(action).unwrap();
    assert_eq!(launch.state.game.save(), save);
}

#[test]
fn escape_discards_edits_and_reopening_starts_at_slot_zero_with_the_original_teams() {
    let mut menu = setup("--teams 15,6,1,6");
    let opening = menu.game.save();
    for key in [KeyT, ArrowDown, ArrowRight, Escape] {
        press(&mut menu, key);
    }
    assert_eq!(menu.key(Escape), Some(Action::Quit));
    assert_eq!(menu.opts.teams.as_deref(), Some(&[15, 6, 1, 6][..]));
    assert_eq!(menu.game.save(), opening);

    // Right wraps team fifteen to zero without changing the other players.
    for key in [KeyT, ArrowRight, Enter] {
        press(&mut menu, key);
    }
    assert_eq!(menu.opts.teams.as_deref(), Some(&[0, 6, 1, 6][..]));
    assert_eq!(menu.game.save(), direct("0,6,1,6"));
}

#[test]
fn all_allied_draft_stays_editable_until_a_second_team_exists() {
    let mut menu = setup("--players 2");
    let opening = menu.game.save();
    // Free-for-all opens as [0, 1]. Changing the first slot leaves [1, 1].
    press(&mut menu, KeyT);
    press(&mut menu, ArrowRight);
    stays_in_editor(&mut menu, Enter);
    stays_in_editor(&mut menu, KeyN);
    assert!(menu.opts.teams.is_none());
    assert_eq!(menu.game.save(), opening);
    for key in [ArrowDown, ArrowRight, Enter] {
        press(&mut menu, key);
    }
    assert_eq!(menu.key(Enter), Some(Action::Start));
    assert_eq!(menu.opts.teams.as_deref(), Some(&[1, 2][..]));
    assert_eq!(menu.game.save(), direct("1,2"));
}

#[test]
fn click_a_player_and_team_then_apply_on_different_aspect_ratios() {
    for (w, h) in [(800, 500), (3200, 1500), (900, 1200)] {
        let mut menu = setup("--players 4");
        let mut c = super::Canvas::new(w, h);
        let mut click = |x: f32, y: f32| {
            menu.draw(&mut c);
            let pt = [
                (x + (c.w - 1200.) * 0.5) * c.scale,
                (y + (c.h - 740.) * 0.5) * c.scale,
            ];
            let action = menu.click(&c, pt).unwrap();
            assert!(menu.apply(action).is_none());
        };
        click(1100., 598.); // P3
        click(620., 490.); // T15
        click(750., 598.); // P0
        click(427., 260.); // T2
        click(930., 670.); // Apply
        assert_eq!(menu.game.save(), direct("2,1,0,15"));
        assert_eq!(menu.key(Escape), Some(Action::Quit));
    }
}
