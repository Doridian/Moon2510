//! Replay review changes the displayed world while the reader and the
//! confirmed match stay at the latest verified turn.
use super::{tests::client, *};
use KeyCode::{BracketRight, Comma, Enter, PageDown, PageUp, Period};
use moon2510::{
    land::Land,
    replay::{Recorder, Replay},
    session::Session,
    turns::{Host, MachineId, OrderNo, OrderSource},
    world::{Player, Pos},
};
use std::{
    fs::{self, File},
    io::BufReader,
};

fn playback(case: &str, test: impl FnOnce(App, &[Vec<u8>]) -> Result<()>) -> Result<()> {
    let land = Land::flat(128, 16)?;
    let mut world = World::new(land.clone(), 12);
    world.spawn(Player(0), Pos { x: 2, y: 8 })?;
    let unit = world.spawn(Player(1), Pos { x: 125, y: 8 })?;
    let mut host = Host::new(2)?;
    let mut orders = OrderSource::new(MachineId(1), OrderNo(0))?;
    host.submit(orders.issue(Command::Move {
        unit,
        to: Pos { x: 70, y: 8 },
    })?)?;
    let mut game = Session::new(world, 2)?.with_fog()?;
    let path = std::env::temp_dir().join(format!("moon-review-{case}-{}.rec", std::process::id()));
    let mut writer = Recorder::start(File::create_new(&path)?, &game)?;
    let mut saves = vec![game.save()];
    for _ in 0..12 {
        let turn = host.seal()?;
        let ticks = game.advance(turn.clone())?;
        writer.record(&turn, &ticks)?;
        saves.push(game.save());
    }
    drop(writer.finish()?);
    let (game, reader) = Replay::open(land, BufReader::new(File::open(&path)?))?;
    let mut state = client().state.unwrap();
    state.game = game;
    state.auto = true;
    state.remaining = 12;
    state.playback = Some(reader);
    let result = test(App::new(state), &saves);
    fs::remove_file(path)?;
    result
}

fn check(app: &App, saves: &[Vec<u8>], verified: usize, tick: u64, back: usize) {
    let state = app.state.as_ref().unwrap();
    assert_eq!(app.visible_world(state).tick(), tick);
    assert_eq!(app.review_back, back);
    assert_eq!(state.remaining as usize, saves.len() - 1 - verified);
    assert!(state.game.save() == saves[verified]);
}

#[test]
fn review_crosses_turns_and_switches_perspective_on_the_historical_frame() -> Result<()> {
    playback("fog", |mut app, saves| {
        for _ in 0..3 {
            app.submit()?;
        }
        app.show_frame(TICKS_PER_TURN - 1);
        for (key, tick, back) in [
            (PageUp, 10, 1),
            (PageUp, 5, 2),
            (PageUp, 0, 3),
            (Comma, 0, 3),
            (Period, 1, 2),
            (Comma, 0, 3),
            (PageDown, 5, 2),
            (Period, 6, 1),
            (Comma, 5, 2),
            (BracketRight, 5, 2),
        ] {
            app.key(key)?;
            assert!(app.inspecting_tick && !app.running);
            app.present(app.next + Duration::from_secs(1))?;
            check(&app, saves, 3, tick, back);
        }
        let state = app.state.as_ref().unwrap();
        let past = app.visible_world(state);
        assert_eq!(state.player, Player(1));
        let own = past.units().find(|u| u.player() == state.player).unwrap();
        let here = own.pos();
        assert_ne!(app.headings.get(own.id()), facing::Facing::default());
        assert!(!app.headings.moving());
        let trails = app.headings.trails(state.player, past.tick(), own.layer());
        assert_eq!(trails.len(), 5);
        assert_eq!(trails.last().unwrap().to, here);
        assert!(trails.iter().all(|step| step.to.x >= here.x));
        let later = state.game.world().unit(own.id()).unwrap().pos();
        assert_eq!(
            app.camera.focus,
            [f32::from(here.x) + 0.5, f32::from(here.y) + 0.5]
        );
        assert!(past.visible(state.player, here));
        assert!(!past.explored(state.player, later));
        assert!(state.game.world().visible(state.player, later));
        for (key, tick, back) in [
            (PageDown, 10, 1),
            (PageDown, 15, 0),
            (PageDown, 15, 0),
            (Period, 15, 0),
        ] {
            app.key(key)?;
            check(&app, saves, 3, tick, back);
        }
        Ok(())
    })
}

#[test]
fn review_evicts_old_turns_and_space_returns_before_reading_a_new_turn() -> Result<()> {
    playback("limit", |mut app, saves| {
        for _ in 0..10 {
            app.submit()?;
        }
        for back in 1..=8 {
            app.key(PageUp)?;
            check(&app, saves, 10, 50 - back as u64 * 5, back);
        }
        app.key(PageUp)?;
        check(&app, saves, 10, 10, 8);
        for tick in [9, 8, 7, 6, 6] {
            app.key(Comma)?;
            check(&app, saves, 10, tick, 8);
        }
        // Space goes through step_once in the window event handler.
        app.step_once()?;
        check(&app, saves, 10, 50, 0);
        app.step_once()?;
        check(&app, saves, 11, 51, 0);
        let state = app.state.unwrap();
        state.playback.unwrap().verify_tail(&state.game)?;
        Ok(())
    })
}

#[test]
fn enter_replays_verified_ticks_before_advancing_the_reader() -> Result<()> {
    playback("resume", |mut app, saves| {
        for _ in 0..3 {
            app.submit()?;
        }
        for _ in 0..3 {
            app.key(PageUp)?;
        }
        check(&app, saves, 3, 0, 3);
        app.key(Enter)?;
        assert!(app.running && !app.inspecting_tick);
        for (back, ticks) in [(2, 1..=5), (1, 6..=10), (0, 11..=15)] {
            for tick in ticks {
                app.present(app.next)?;
                check(&app, saves, 3, tick, back);
            }
        }
        app.present(app.next)?;
        check(&app, saves, 4, 16, 0);
        Ok(())
    })
}

#[test]
fn playing_back_to_the_range_end_leaves_the_unread_tail_for_verification() -> Result<()> {
    playback("range", |mut app, saves| {
        app.state.as_mut().unwrap().remaining = 2;
        app.submit()?;
        app.submit()?;
        assert!(app.state.as_ref().unwrap().finished());
        app.key(PageUp)?;
        assert_eq!(app.visible_world(app.state.as_ref().unwrap()).tick(), 5);
        app.key(Enter)?;
        for tick in 6..=10 {
            app.present(app.next)?;
            assert_eq!(app.visible_world(app.state.as_ref().unwrap()).tick(), tick);
        }
        app.present(app.next)?;
        assert!(!app.running);
        let mut state = app.state.unwrap();
        assert!(state.game.save() == saves[2]);
        assert_eq!(state.remaining, 0);
        let mut reader = state.playback.take().unwrap();
        assert!(reader.advance(&mut state.game)?.is_some());
        assert!(state.game.save() == saves[3]);
        reader.verify_tail(&state.game)?;
        Ok(())
    })
}
