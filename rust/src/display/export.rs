//! Offline replay rendering. Advance through the same presented frames as
//! the window to reconstruct headings, visibility and transient effects.
use super::{App, Match, Result, TICKS_PER_TURN, gpu};
use std::io::{self, IsTerminal, Write};
use std::path::Path;

fn check_start(first: u64, start: u64) -> Result<()> {
    if first < start {
        return Err(
            format!("requested tick {first} is before replay checkpoint at tick {start}").into(),
        );
    }
    Ok(())
}

fn walk(
    app: &mut App,
    first: u64,
    last: u64,
    mut visit: impl FnMut(&mut App) -> Result<()>,
) -> Result<Match> {
    let mut tick = app
        .state
        .as_ref()
        .expect("offline replay")
        .game
        .world()
        .tick();
    check_start(first, tick)?;
    if tick == first {
        visit(app)?;
    }
    while tick < last {
        let state = app.state.as_mut().expect("offline replay");
        state.advance(Vec::new())?;
        if state.game.world().tick() == tick {
            return Err(
                format!("replay stopped at tick {tick} before requested tick {last}").into(),
            );
        }
        for index in 0..TICKS_PER_TURN {
            app.show_frame(index);
            tick = app
                .visible_world(app.state.as_ref().expect("offline replay"))
                .tick();
            if tick >= first {
                visit(app)?;
            }
            if tick == last {
                break;
            }
        }
    }
    app.state.take().expect("offline replay").terminal()
}

pub(super) fn screenshot(mut app: App, wanted: u64, path: &Path, no_hud: bool) -> Result<Match> {
    let mut canvas = gpu::board_canvas();
    canvas.no_hud = no_hud;
    // Hold a single CPU draw list until the tail and terminator check out.
    let state = walk(&mut app, wanted, wanted, |app| {
        app.frame(&mut canvas, app.state.as_ref().expect("offline replay"));
        Ok(())
    })?;
    let bytes = gpu::board_png(&app, &canvas)?;
    crate::recovery_file::write_new(path, &bytes)?;
    Ok(state)
}

pub(super) fn frames(
    mut app: App,
    first: u64,
    last: u64,
    no_hud: bool,
    effects: Option<(String, String)>,
) -> Result<Match> {
    if io::stdout().is_terminal() {
        return Err("--frames writes binary RGBA. Redirect stdout to a file or encoder".into());
    }
    // A stream cannot be retracted. Check the whole tape on the same open
    // file first. Replay verifies it again during the bounded-memory pass.
    let state = app.state.as_mut().expect("offline replay");
    check_start(first, state.game.world().tick())?;
    let end = state
        .playback
        .as_mut()
        .ok_or("missing replay")?
        .verified_end_tick(&state.game)?;
    if last > end {
        return Err(format!("replay stopped at tick {end} before requested tick {last}").into());
    }
    let mut renderer = gpu::BoardRenderer::new(&app)?;
    let mut sound = effects
        .map(|(wd, path)| {
            super::effects::Track::start(Path::new(&wd), Path::new(&path), first, last)
        })
        .transpose()?;
    let mut out = io::stdout().lock();
    let result = walk(&mut app, first, last, |app| {
        for phase in [1. / 3., 2. / 3., 1.] {
            app.phase = phase;
            let mut canvas = gpu::board_canvas();
            canvas.no_hud = no_hud;
            app.frame(&mut canvas, app.state.as_ref().expect("offline replay"));
            out.write_all(&renderer.rgba(&canvas)?)?;
            // The settled sample contributes one audio tick. The other
            // two samples interpolate the same already verified events.
            if phase == 1.
                && let Some(sound) = &mut sound
            {
                sound.tick(app, &canvas)?;
            }
        }
        Ok(())
    })?;
    out.flush()?;
    if let Some(track) = sound {
        track.finish()?;
    }
    Ok(result)
}
