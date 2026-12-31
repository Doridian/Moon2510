//! The displayed tick can precede the confirmed match in live play and
//! during review of a verified replay.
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

fn check_live_hud(app: &App, finished: bool) {
    let state = app.state.as_ref().unwrap();
    assert!(state.finished() && !state.auto && state.playback.is_none());
    assert_eq!(app.displayed_finished(state), finished);
    assert_eq!(app.running, !finished);
    assert_eq!(app.map_order_available(state), !finished);
    let c = Canvas::new(1200, 740);
    assert!(app.command_bar_hit(&c, state, [44., 699.]).is_none());
    assert!(app.turn_bar_hit(&c, [1080., 671.]).is_none());
    let mut frame = Canvas::new(1200, 740);
    app.frame(&mut frame, state);
    // Inspect the drawn controls separately from permission to issue orders
    // against an already finished turn. Check Attack Move and Space Step.
    for (x, y, width) in [(24., 689., 228.), (1070., 659., 106.)] {
        let mut button = Canvas::new(1200, 740);
        button.rect(x, y, width, 28., 0);
        let drawn = frame.vertices.windows(button.vertices.len()).any(|rect| {
            rect.iter()
                .zip(&button.vertices)
                .all(|(actual, expected)| actual.pos == expected.pos)
        });
        assert_eq!(
            drawn, !finished,
            "button at {x},{y} on frame {}",
            app.frame_index
        );
    }
}

#[test]
fn live_hud_waits_for_the_lethal_tick_of_a_confirmed_turn() -> Result<()> {
    let mut world = World::new(Land::flat(32, 16)?, 12);
    let unit = world.spawn(Player(0), Pos { x: 2, y: 8 })?;
    let target = world.spawn(Player(1), Pos { x: 8, y: 8 })?;
    // Closing to range three takes three steps. Subsequent shots also
    // fall on the third tick of a turn because reload takes five ticks.
    world.issue(Player(0), Command::Attack { unit, target })?;
    let mut state = client().state.unwrap();
    state.game = Session::new(world, 2)?.with_fog()?;
    let mut app = App::new(state);
    let mut host = Host::new(2)?;
    // Seal empty turns to leave the target stationary without a local bot.
    for _ in 0..5 {
        let game = &mut app.state.as_mut().unwrap().game;
        game.advance(host.seal()?)?;
        if game.finished() {
            break;
        }
    }
    app.running = true;
    app.after_turn();
    for index in 0..=TICKS_PER_TURN {
        app.show_frame(index);
        let world = app.visible_world(app.state.as_ref().unwrap());
        assert_eq!(world.unit(target).is_none(), index >= 2);
        check_live_hud(&app, index >= 2);
    }
    Ok(())
}

#[test]
fn live_hud_keeps_controls_visible_until_the_last_budgeted_tick() -> Result<()> {
    let mut app = client();
    app.running = true;
    app.state.as_mut().unwrap().remaining = 1;
    app.submit()?;
    assert!(!app.state.as_ref().unwrap().game.finished());
    for index in 0..=TICKS_PER_TURN {
        app.show_frame(index);
        check_live_hud(&app, index + 1 >= TICKS_PER_TURN);
    }
    Ok(())
}

fn playback(case: &str, test: impl FnOnce(App, &[Vec<u8>]) -> Result<()>) -> Result<()> {
    let mut world = World::new(Land::flat(128, 16)?, 12);
    world.spawn(Player(0), Pos { x: 2, y: 8 })?;
    let unit = world.spawn(Player(1), Pos { x: 125, y: 8 })?;
    recorded_playback(
        case,
        world,
        MachineId(1),
        &[Command::Move {
            unit,
            to: Pos { x: 70, y: 8 },
        }],
        test,
    )
}

fn recorded_playback(
    case: &str,
    world: World,
    machine: MachineId,
    commands: &[Command],
    test: impl FnOnce(App, &[Vec<u8>]) -> Result<()>,
) -> Result<()> {
    let land = world.land().clone();
    let players = u8::try_from(world.players().count())?;
    let mut host = Host::new(players)?;
    let mut orders = OrderSource::new(machine, OrderNo(0))?;
    let mut game = Session::new(world, players)?.with_fog()?;
    let path = std::env::temp_dir().join(format!("moon-review-{case}-{}.rec", std::process::id()));
    let mut writer = Recorder::start(File::create_new(&path)?, &game)?;
    let mut saves = vec![game.save()];
    for index in 0..14 {
        if let Some(&command) = commands.get(index) {
            host.submit(orders.issue(command)?)?;
        }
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
    state.remaining = u32::try_from(saves.len() - 1)?;
    state.playback = Some(reader);
    let result = test(App::new(state), &saves);
    fs::remove_file(path)?;
    result
}

#[test]
fn review_preserves_visible_hits_from_before_the_oldest_retained_tick() -> Result<()> {
    let mut world = World::new(Land::flat(48, 16)?, 12);
    let unit = world.spawn(Player(0), Pos { x: 4, y: 8 })?;
    let at = Pos { x: 5, y: 8 };
    let target = world.spawn(Player(1), at)?;
    world.spawn(Player(2), Pos { x: 44, y: 8 })?;
    // One shot on tick 1. Stop at the start of the next turn, before reload.
    let commands = [Command::Attack { unit, target }, Command::Stop { unit }];
    recorded_playback("hit", world, MachineId(0), &commands, |mut app, saves| {
        // Give the target a four-stage skin without requiring local artwork.
        let world = app.state.as_ref().unwrap().game.world();
        let mut catalog = models::Models::default();
        catalog.add_skirmish_models(world);
        let mesh = catalog.index(world.unit(target).unwrap()).unwrap();
        let frames = [1, 2, 3].map(|v| models::Picture::new([1, 1], vec![v, v, v, 255]));
        catalog.meshes[mesh].damage.insert(0, frames.into());
        app.model = Some(Arc::new(catalog));
        let check_contact = |app: &App, visible: bool| {
            let state = app.state.as_ref().unwrap();
            let mut c = Canvas::new(1200, 740);
            let view = app.board_view(&c, app.visible_world(state));
            let [x, y] = view.center(at);
            assert!(view.on_board(&c, [x, y]));
            app.frame(&mut c, state);
            let draws = c.placements.instances.get(&mesh);
            assert_eq!(draws.is_some(), visible);
            if let Some(draws) = draws {
                assert_eq!(draws.len(), 1);
                assert_eq!(draws[0].damage, 1);
            }
            let half = (view.center(Pos { x: 6, y: 8 })[0] - x) / 2.;
            let health = [118., 233., 172.].map(|v| v / 255.);
            let bar = c.vertices[c.placements.split..].iter().filter(|v| {
                v.color[..3] == health
                    && ((1. + v.pos[0]) * c.w / 2. - x).abs() < half
                    && ((1. - v.pos[1]) * c.h / 2. - y).abs() < half
            });
            assert_eq!(bar.count(), if visible { 6 } else { 0 });
        };
        let visible_hit = |app: &mut App, tick: u64| -> Result<()> {
            let state = app.state.as_ref().unwrap();
            let world = app.visible_world(state);
            assert_eq!(world.tick(), tick);
            assert_eq!(
                app.headings.combat(world, state.player, app.camera.layer),
                Some((at, tick - 1))
            );
            assert!(app.headings.recently_hit(target));
            assert!(!app.headings.recently_hit(unit));
            app.key(KeyCode::F3)?;
            assert_eq!(app.camera.focus, [5.5, 8.5]);
            Ok(())
        };
        for _ in 1..=50 {
            app.present(app.next)?;
        }
        visible_hit(&mut app, 50)?;
        app.key(Comma)?;
        visible_hit(&mut app, 49)?;
        app.key(Period)?;
        visible_hit(&mut app, 50)?;

        // At ten verified turns the first retained frame is tick 6. Its
        // already damaged hull alone cannot tell us when the shot landed.
        for _ in 0..8 {
            app.key(PageUp)?;
        }
        for _ in 1..TICKS_PER_TURN {
            app.key(Comma)?;
        }
        check(&app, saves, 10, 6, 8);
        visible_hit(&mut app, 6)?;
        check_contact(&app, true);
        app.key(BracketRight)?;
        visible_hit(&mut app, 6)?;
        check_contact(&app, true);
        app.key(BracketRight)?;
        let state = app.state.as_ref().unwrap();
        assert_eq!(state.player, Player(2));
        let past = app.visible_world(state);
        assert!(!past.visible(state.player, at));
        assert_eq!(
            app.headings.combat(past, state.player, app.camera.layer),
            None
        );
        assert!(!app.headings.recently_hit(target));
        assert!(app.key(KeyCode::F3).is_err());
        // Keep the target in frame so camera culling cannot mask a fog leak.
        app.camera.focus = [5.5, 8.5];
        check_contact(&app, false);
        app.key(BracketRight)?;
        visible_hit(&mut app, 6)?;
        check_contact(&app, true);

        // Jump back to the latest frame. Neither review nor repainting
        // should refresh the sixty-tick lifetimes.
        app.step_once()?;
        check(&app, saves, 10, 50, 0);
        visible_hit(&mut app, 50)?;
        app.key(Enter)?;
        for _ in 51..=60 {
            app.present(app.next)?;
        }
        visible_hit(&mut app, 60)?;
        app.present(app.next)?;
        check(&app, saves, 13, 61, 0);
        assert!(!app.headings.recently_hit(target));
        assert!(app.key(KeyCode::F3).is_err());
        Ok(())
    })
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
#[cfg(feature = "sound")]
fn paused_and_reviewed_ticks_never_rearm_live_effects() -> Result<()> {
    playback("sound", |mut app, saves| {
        for _ in 1..=10 {
            app.present(app.next)?;
            assert!(app.take_sound_tick(true));
        }
        app.key(Enter)?;
        app.key(BracketRight)?;
        assert!(!app.take_sound_tick(true));
        app.key(Enter)?;
        assert!(!app.take_sound_tick(true));

        app.key(PageUp)?;
        check(&app, saves, 2, 5, 1);
        assert!(!app.take_sound_tick(true));
        app.key(Enter)?;
        for tick in 6..=10 {
            app.present(app.next)?;
            check(&app, saves, 2, tick, 0);
            assert!(!app.take_sound_tick(true));
        }
        app.present(app.next)?;
        check(&app, saves, 3, 11, 0);
        // The pending sound belonged to the previous viewer.
        app.key(BracketRight)?;
        assert!(!app.take_sound_tick(true));
        app.present(app.next)?;
        assert!(app.take_sound_tick(true));
        Ok(())
    })
}

#[test]
fn enter_pauses_and_resumes_the_last_turn_of_a_replay_range() -> Result<()> {
    for (case, hidden) in [("pause-hud", false), ("pause-clean", true)] {
        playback(case, |mut app, saves| {
            app.state.as_mut().unwrap().remaining = 2;
            if hidden {
                app.key(KeyCode::KeyH)?;
            }
            for _ in 1..=6 {
                app.present(app.next)?;
            }
            // Tick 10 is already verified, but the viewer must still be
            // able to pause on any presented frame of this last turn.
            let displayed = |app: &App, tick: u64| {
                let state = app.state.as_ref().unwrap();
                assert!(state.finished());
                assert!(state.game.save() == saves[2]);
                assert_eq!(app.visible_world(state).tick(), tick);
                assert!(app.watching());
                let mut c = Canvas::new(1200, 740);
                app.frame(&mut c, state);
                assert_eq!(c.no_hud, hidden);
            };
            displayed(&app, 6);
            assert!(app.running && !app.inspecting_tick);
            app.key(Enter)?;
            app.present(app.next + Duration::from_secs(1))?;
            displayed(&app, 6);
            assert!(app.inspecting_tick && !app.running);
            app.key(Enter)?;
            for tick in 7..=10 {
                app.present(app.next)?;
                displayed(&app, tick);
                assert!(app.running && !app.inspecting_tick);
            }
            app.present(app.next)?;
            assert!(!app.running && !app.watching());
            assert_eq!(app.frame_index, TICKS_PER_TURN);
            let state = app.state.unwrap();
            assert!(state.game.save() == saves[2]);
            state.playback.unwrap().verify_tail(&state.game)?;
            Ok(())
        })?;
    }
    Ok(())
}

#[test]
fn playing_back_to_the_range_end_leaves_the_unread_tail_for_verification() -> Result<()> {
    playback("range", |mut app, saves| {
        app.state.as_mut().unwrap().remaining = 2;
        app.submit()?;
        app.submit()?;
        assert!(app.state.as_ref().unwrap().finished());
        let dock = Canvas::new(1200, 740);
        let latest = [1157., 724.];
        assert!(!app.dock_step(&dock, latest));
        app.key(PageUp)?;
        assert_eq!(app.visible_world(app.state.as_ref().unwrap()).tick(), 5);
        assert!(app.dock_step(&dock, latest));
        app.step_once()?;
        assert_eq!(app.review_back, 0);
        assert_eq!(app.visible_world(app.state.as_ref().unwrap()).tick(), 10);
        assert!(!app.dock_step(&dock, latest));
        app.key(PageUp)?;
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
