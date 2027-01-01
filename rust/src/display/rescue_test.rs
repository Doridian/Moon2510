//! Exercise the graphical client's network worker without opening a window
//! or starting a GPU.
use super::{
    App, Canvas, ElementState, MouseButton, PhysicalSize, WindowEvent, rescue::Rescue, result,
    scene::GOLD, tests::client,
};
use crate::{RecoveryFile, Result};
use moon2510::peer::{Peer, Recovery};
use moon2510::replay::{Recorder, Replay};
use moon2510::session::{Session, TICKS_PER_TURN};
use moon2510::turns::{MachineId, OrderNo};
use moon2510::world::{Command, Player};
use std::fs;
use std::io;
use std::net::{TcpListener, TcpStream};
use std::path::{Path, PathBuf};
use std::thread;
use std::time::Duration;
use winit::event::DeviceId;

// Locate the actual gold rectangle on the rendered panel, independently
// of the input handler and the length of the platform's socket error.
fn point_at_export(rescue: &mut Rescue, size: PhysicalSize<u32>) -> WindowEvent {
    let mut c = Canvas::new(size.width, size.height);
    rescue.draw(&mut c);
    let mut sample = Canvas::new(1, 1);
    sample.rect(0., 0., 1., 1., GOLD);
    let button = c
        .vertices
        .as_chunks::<6>()
        .0
        .iter()
        .find(|rect| rect[0].color == sample.vertices[0].color)
        .expect("export button");
    let [x, y] = button[0].pos;
    let [u, v] = button[2].pos;
    WindowEvent::CursorMoved {
        device_id: DeviceId::dummy(),
        position: (
            (2. + x + u) * 0.25 * size.width as f32,
            (2. - y - v) * 0.25 * size.height as f32,
        )
            .into(),
    }
}

fn export_by_mouse(rescue: &mut Rescue, dir: &Path) -> io::Result<()> {
    let mouse = |button, state| WindowEvent::MouseInput {
        device_id: DeviceId::dummy(),
        button,
        state,
    };
    let press = mouse(MouseButton::Left, ElementState::Pressed);
    let target = point_at_export(rescue, PhysicalSize::new(800, 500));
    assert!(!rescue.pointer(&press, dir));
    assert!(!rescue.pointer(&target, dir));
    assert!(!rescue.pointer(&mouse(MouseButton::Right, ElementState::Pressed), dir));
    assert!(!rescue.pointer(&mouse(MouseButton::Left, ElementState::Released), dir));
    assert!(!rescue.pointer(&WindowEvent::Focused(false), dir));
    assert!(!rescue.pointer(&press, dir));
    assert!(!rescue.pointer(&WindowEvent::Focused(true), dir));
    assert!(!rescue.pointer(&target, dir));
    assert!(rescue.pointer(&press, &dir.join("missing")));
    assert!(fs::read_dir(dir)?.next().is_none());

    // The failed write leaves the button active, but a resize invalidates
    // its bounds until the next redraw. The old position now misses it.
    let size = PhysicalSize::new(2560, 1080);
    assert!(!rescue.pointer(&WindowEvent::Resized(size), dir));
    assert!(!rescue.pointer(&target, dir));
    assert!(!rescue.pointer(&press, dir));
    let wide = point_at_export(rescue, size);
    assert!(!rescue.pointer(&press, dir));
    assert!(!rescue.pointer(&wide, dir));
    assert!(rescue.pointer(&press, dir));
    assert!(!rescue.pointer(&press, dir));
    Ok(())
}

fn sockets() -> io::Result<(TcpStream, TcpStream)> {
    let timeout = Duration::from_secs(5);
    let listener = TcpListener::bind(("127.0.0.1", 0))?;
    let guest = TcpStream::connect_timeout(&listener.local_addr()?, timeout)?;
    let (host, _) = listener.accept()?;
    for stream in [&host, &guest] {
        stream.set_read_timeout(Some(timeout))?;
        stream.set_write_timeout(Some(timeout))?;
    }
    Ok((host, guest))
}

fn connected() -> Result<(App, Peer, Session)> {
    let mut app = client();
    let state = app.state.as_mut().unwrap();
    let land = state.game.world().land().clone();
    let remote = Session::restore(land, &state.game.save())?;
    let (server, link) = sockets()?;
    let guest = thread::scope(|scope| -> io::Result<_> {
        let joining = scope.spawn(|| Peer::join(link, MachineId(1), &remote));
        state.peer = Some(Peer::host(vec![server], &state.game)?);
        joining.join().unwrap()
    })?;
    Ok((app, guest, remote))
}

fn wait_for_worker(app: &App) {
    let worker = app.exchange.as_ref().unwrap();
    for _ in 0..2000 {
        if worker.is_finished() {
            return;
        }
        thread::sleep(Duration::from_millis(5));
    }
    panic!("network worker did not finish");
}

#[test]
fn replaced_autosave_survives_and_the_confirmed_turn_can_be_exported() -> Result<()> {
    let (mut app, mut guest, mut remote) = connected()?;
    let dir = std::env::temp_dir().join(format!("moon-replaced-{}", std::process::id()));
    fs::create_dir(&dir)?;
    let path = dir.join("host.resume");
    let state = app.state.as_mut().unwrap();
    state.recovery = Some(RecoveryFile::create(
        path.clone(),
        state.peer.as_ref().unwrap(),
        &state.game,
    )?);
    app.submit()?;
    // The worker cannot commit until the guest sends its proposal.
    fs::rename(&path, dir.join("original.resume"))?;
    fs::write(&path, b"unrelated")?;
    guest.advance(&mut remote, &[])?;
    app.finish_exchange()?;
    assert!(
        app.error
            .unwrap()
            .to_string()
            .contains("checkpoint changed")
    );
    assert_eq!(fs::read(&path)?, b"unrelated");
    assert!(!dir.join("host.resume.part").exists());
    app.rescue.as_mut().unwrap().save_in(&dir);
    let name = format!("moon-p0-t{}.resume", remote.world().tick());
    assert_eq!(fs::read(dir.join(name))?, guest.encode_recovery(&remote)?);
    fs::remove_dir_all(dir)?;
    Ok(())
}

#[test]
fn closing_before_the_next_poll_keeps_the_confirmed_turn() -> Result<()> {
    let (mut app, mut guest, mut remote) = connected()?;
    let dir = std::env::temp_dir().join(format!("moon-close-{}", std::process::id()));
    fs::create_dir(&dir)?;
    let path = dir.join("host.rec");
    let autosave = dir.join("host.resume");
    let state = app.state.as_mut().unwrap();
    let remaining = state.remaining;
    state.recording = Some(crate::Recording::start(
        io::BufWriter::new(fs::File::create_new(&path)?),
        &state.game,
    )?);
    state.recovery = Some(RecoveryFile::create(
        autosave.clone(),
        state.peer.as_ref().unwrap(),
        &state.game,
    )?);
    let unit = app.single().unwrap();
    app.queue(&[Command::Stop { unit }])?;
    app.running = true;
    app.submit()?;
    let ticks = guest.advance(&mut remote, &[])?;
    wait_for_worker(&app);
    assert!(app.state.is_none());

    // Exit directly, without another poll or presentation pass.
    let mut state = result(app)?;
    assert_eq!(state.game.save(), remote.save());
    assert_eq!(state.game.next_sequences(), &[OrderNo(1), OrderNo(0)]);
    assert_eq!(state.remaining, remaining - 1);
    assert_eq!(fs::read(&autosave)?, guest.encode_recovery(&remote)?);
    state.recording.take().unwrap().finish()?;
    let bytes = fs::read(path)?;
    let land = remote.world().land().clone();
    let (mut played, mut replay) = Replay::open(land, bytes.as_slice())?;
    assert_eq!(replay.advance(&mut played)?, Some(ticks));
    assert!(replay.advance(&mut played)?.is_none());
    assert_eq!(played.save(), remote.save());
    fs::remove_dir_all(dir)?;
    Ok(())
}

#[test]
fn closing_does_not_wait_for_a_missing_guest_proposal() -> Result<()> {
    let (mut app, mut guest, mut remote) = connected()?;
    let path = std::env::temp_dir().join(format!("moon-prefix-{}.rec", std::process::id()));
    let state = app.state.as_mut().unwrap();
    let recording = crate::Recording::start(
        io::BufWriter::new(fs::File::create_new(&path)?),
        &state.game,
    )?;
    state.recording = Some(recording.clone());
    let unit = app.single().unwrap();
    app.queue(&[Command::Stop { unit }])?;
    app.submit()?;
    let ticks = guest.advance(&mut remote, &[])?;
    app.finish_exchange()?;

    app.submit()?;
    assert!(!app.exchange.as_ref().unwrap().is_finished());
    let Err(error) = result(app) else {
        panic!("an unconfirmed turn was returned");
    };
    assert_eq!(error.to_string(), "closed during unconfirmed network turn");
    let bytes = fs::read(&path)?;
    let land = remote.world().land().clone();
    let (mut played, mut replay) = Replay::open(land, bytes.as_slice())?;
    assert_eq!(replay.advance(&mut played)?, Some(ticks));
    assert!(replay.advance(&mut played)?.is_none());
    assert_eq!(played.save(), remote.save());

    // Only now let the worker finish. Waiting for it on close would have
    // timed out the host socket and prevented this exchange.
    let late = guest.advance(&mut remote, &[])?;
    // Also exercise the detached writer synchronously, independent of how
    // soon the worker runs after the last packet.
    recording.record(guest.last_turn().unwrap(), &late)?;
    recording.finish()?;
    assert_eq!(fs::read(&path)?, bytes);
    fs::remove_file(path)?;
    Ok(())
}

#[test]
fn closing_during_exchange_reports_recording_flush_failure() -> Result<()> {
    let (mut app, mut guest, mut remote) = connected()?;
    let path = std::env::temp_dir().join(format!("moon-flush-{}.rec", std::process::id()));
    drop(fs::File::create_new(&path)?);
    let state = app.state.as_mut().unwrap();
    // Buffer the entire opening so writing to a read-only file fails on close.
    let file = io::BufWriter::with_capacity(state.game.save().len() + 64, fs::File::open(&path)?);
    state.recording = Some(crate::Recording::start(file, &state.game)?);
    app.submit()?;
    let Err(error) = result(app) else {
        panic!("failed recording was returned");
    };
    assert!(error.is::<io::Error>());
    guest.advance(&mut remote, &[])?;
    fs::remove_file(path)?;
    Ok(())
}

#[test]
fn closing_after_a_failed_exchange_preserves_the_network_error() -> Result<()> {
    let (mut app, guest, _) = connected()?;
    app.submit()?;
    drop(guest);
    wait_for_worker(&app);
    let Err(error) = result(app) else {
        panic!("failed turn was returned");
    };
    assert!(
        error
            .to_string()
            .contains("peer disconnected after local tick 0")
    );
    Ok(())
}

#[test]
fn disconnected_host_exports_only_confirmed_orders_and_rejoins_as_guest() -> Result<()> {
    let (mut app, mut guest, mut remote) = connected()?;
    let state = app.state.as_mut().unwrap();
    let land = state.game.world().land().clone();
    let mut tape = Recorder::start(Vec::new(), &state.game)?;
    let [ours, theirs] = [Player(0), Player(1)].map(|player| {
        state
            .game
            .world()
            .units()
            .find(|u| u.player() == player && u.production().is_some())
            .unwrap()
            .id()
    });
    let buy = |unit| Command::Produce { unit };
    app.running = true;
    app.queue(&[buy(ours)])?;
    app.submit()?;
    #[cfg(feature = "sound")]
    assert!(!app.take_sound_tick(true));
    let first = guest.advance(&mut remote, &[buy(theirs)])?;
    app.finish_exchange()?;
    #[cfg(feature = "sound")]
    assert!(app.take_sound_tick(true));
    tape.record(guest.last_turn().unwrap(), &first)?;
    let confirmed = remote.save();
    assert_eq!(app.state.as_ref().unwrap().game.save(), confirmed);
    assert!(app.error.is_none() && app.rescue.is_none());
    assert_eq!(remote.world().tick(), TICKS_PER_TURN as u64);
    let backup = guest.recovery(&remote)?;

    // Trigger a real EOF while the host awaits the second proposal.
    // Neither the cancellation nor its sequence number may be committed.
    let dir = std::env::temp_dir().join(format!("moon-rescue-{}", std::process::id()));
    fs::create_dir(&dir)?;
    app.show_frame(TICKS_PER_TURN);
    let cancel = Command::CancelProduction { unit: ours };
    app.queue(&[cancel])?;
    assert_eq!(app.inputs, [cancel]);
    app.submit()?;
    assert!(app.state.is_none() && app.exchange.is_some());
    app.save_after_exchange = true;
    drop(guest);
    app.finish_exchange()?;
    assert!(app.error.is_some() && app.rescue.is_some());
    assert!(app.state.is_none() && app.exchange.is_none());
    #[cfg(feature = "sound")]
    assert!(!app.take_sound_tick(true));
    assert!(!app.running && !app.save_after_exchange);
    assert!(app.inputs.is_empty() && app.undo.is_empty());
    app.queue(&[cancel])?;
    app.submit()?;
    assert!(app.inputs.is_empty() && app.undo.is_empty());
    assert!(app.state.is_none() && app.exchange.is_none());
    assert!(fs::read_dir(&dir)?.next().is_none());

    let rescue = app.rescue.as_mut().unwrap();
    export_by_mouse(rescue, &dir)?;
    let name = format!("moon-p0-t{}.resume", remote.world().tick());
    let bytes = fs::read(dir.join(&name))?;
    assert_eq!(bytes, backup.encode()?);
    rescue.save_in(&dir);
    assert_eq!(fs::read_dir(&dir)?.count(), 1);
    assert_eq!(fs::read(dir.join(name))?, bytes);
    fs::remove_dir_all(&dir)?;
    let exported = Recovery::decode(land.clone(), &bytes)?;
    assert_eq!(exported.latest().save(), confirmed);
    assert_eq!(exported.latest().next_sequences(), &[OrderNo(1); 2]);

    // The original guest now hosts. A fresh purchase uses the sequence
    // number previously proposed by the discarded cancellation.
    let (server, link) = sockets()?;
    let joining = thread::spawn(move || -> io::Result<_> {
        let (mut peer, mut game) = Peer::rejoin(link, MachineId(0), MachineId(1), exported)?;
        let ticks = peer.advance(&mut game, &[buy(ours)])?;
        Ok((ticks, game.save()))
    });
    let (mut host, mut game) = Peer::recover_as(vec![server], MachineId(1), backup)?;
    assert_eq!(game.save(), confirmed);
    let second = host.advance(&mut game, &[buy(theirs)])?;
    assert_eq!(joining.join().unwrap()?, (second, game.save()));
    tape.record(host.last_turn().unwrap(), &second)?;
    for factory in [ours, theirs] {
        assert_eq!(
            game.world().unit(factory).unwrap().production(),
            Some((2, 10))
        );
    }
    assert_eq!(game.next_sequences(), &[OrderNo(2); 2]);
    let recording = tape.finish()?;
    let (mut played, mut replay) = Replay::open(land, recording.as_slice())?;
    assert_eq!(replay.advance(&mut played)?, Some(first));
    assert_eq!(played.save(), confirmed);
    assert_eq!(replay.advance(&mut played)?, Some(second));
    assert!(replay.advance(&mut played)?.is_none());
    assert_eq!(played.save(), game.save());
    if let Some(out) = std::env::var_os("MOON_TEST_OUTPUT") {
        fs::write(PathBuf::from(out).join("rescue.resume"), bytes)?;
    }
    Ok(())
}

#[test]
fn home_disconnect_confirms_only_after_exchange_and_preserves_the_last_turn() -> Result<()> {
    use super::{KeyCode, interface::Leave};
    let (mut app, mut guest, mut remote) = connected()?;
    app.dock.leave = Leave::Playing;
    app.running = true;
    app.submit()?;
    assert!(app.state.is_none());
    app.ask_leave();
    assert_eq!(app.dock.leave, Leave::AfterExchange);
    app.leave_key(KeyCode::Enter);
    assert_eq!(app.dock.leave, Leave::AfterExchange);
    app.ask_leave();
    assert_eq!(app.dock.leave, Leave::Playing);
    app.ask_leave();
    guest.advance(&mut remote, &[])?;
    app.finish_exchange()?;
    assert_eq!(app.dock.leave, Leave::Confirm);
    assert!(!app.running);
    assert_eq!(app.state.as_ref().unwrap().game.save(), remote.save());
    app.leave_key(KeyCode::Escape);
    assert!(app.running);
    app.submit()?;
    guest.advance(&mut remote, &[])?;
    app.finish_exchange()?;
    assert_eq!(app.dock.leave, Leave::Playing);
    assert_eq!(app.state.as_ref().unwrap().game.save(), remote.save());
    app.ask_leave();
    app.leave_key(KeyCode::Enter);
    app.finish_menu_return()
}

#[test]
fn home_disconnect_during_exchange_keeps_recovery_until_dismissal() -> Result<()> {
    use super::interface::Leave;
    let (mut app, guest, _) = connected()?;
    app.dock.leave = Leave::Playing;
    app.submit()?;
    app.ask_leave();
    drop(guest);
    app.finish_exchange()?;
    assert!(app.state.is_none() && app.rescue.is_some());
    assert!(app.error.is_some() && app.exchange.is_none());
    assert_ne!(app.dock.leave, Leave::Accepted);
    app.dock.leave = Leave::Accepted;
    app.finish_menu_return()
}

// The worker owns the match during an exchange. A click or a selection box
// given then belongs to the confirmed turn and must neither vanish nor move.
#[test]
fn input_during_an_exchange_waits_for_the_confirmed_turn() -> Result<()> {
    let moved = |x: f64, y: f64| WindowEvent::CursorMoved {
        device_id: DeviceId::dummy(),
        position: (x, y).into(),
    };
    let mouse = |button, state| WindowEvent::MouseInput {
        device_id: DeviceId::dummy(),
        button,
        state,
    };
    let press = mouse(MouseButton::Left, ElementState::Pressed);
    let release = mouse(MouseButton::Left, ElementState::Released);
    let order = mouse(MouseButton::Right, ElementState::Pressed);

    let (mut app, mut guest, mut remote) = connected()?;
    assert!(!app.hold_input(&press, None));
    app.submit()?;
    assert!(app.state.is_none());
    let cursor = app.cursor;
    for event in [
        moved(1., 1.),
        moved(10., 20.),
        press.clone(),
        moved(300., 200.),
        release.clone(),
        order.clone(),
        WindowEvent::Focused(false),
    ] {
        assert!(app.hold_input(&event, None), "{event:?}");
    }
    assert_eq!(app.cursor, cursor);
    // These never needed the match, and closing the window can't wait.
    assert!(!app.hold_input(&WindowEvent::CloseRequested, None));
    assert!(!app.hold_input(&WindowEvent::RedrawRequested, None));
    assert_eq!(app.release_input(), None);

    guest.advance(&mut remote, &[])?;
    wait_for_worker(&app);
    app.finish_exchange()?;
    // Two moves in a row are one. Everything else keeps its place.
    for expected in [
        moved(10., 20.),
        press.clone(),
        moved(300., 200.),
        release,
        order,
        WindowEvent::Focused(false),
    ] {
        assert_eq!(app.release_input(), Some(expected));
    }
    assert_eq!(app.release_input(), None);

    // A stopped match has no turn left to give it to.
    app.submit()?;
    assert!(app.hold_input(&press, None));
    drop(guest);
    wait_for_worker(&app);
    app.finish_exchange()?;
    assert!(app.rescue.is_some());
    assert!(!app.hold_input(&press, None));
    assert_eq!(app.release_input(), None);
    Ok(())
}

#[test]
fn leaving_breaks_off_a_turn_that_never_comes() -> Result<()> {
    use super::interface::Leave;
    let (mut app, guest, _remote) = connected()?;
    app.state
        .as_ref()
        .unwrap()
        .peer
        .as_ref()
        .unwrap()
        .allow_pauses()?;
    app.dock.leave = Leave::Playing;
    let tick = app.state.as_ref().unwrap().game.world().tick();
    app.submit()?;
    let now = super::presentation_time();
    app.abandon_stalled_turn(now + Duration::from_secs(3600));
    thread::sleep(Duration::from_millis(50));
    assert!(!app.exchange.as_ref().unwrap().is_finished());

    app.ask_leave();
    assert_eq!(app.dock.leave, Leave::AfterExchange);
    app.abandon_stalled_turn(now + Duration::from_secs(5));
    thread::sleep(Duration::from_millis(50));
    assert!(!app.exchange.as_ref().unwrap().is_finished());
    // Changing one's mind keeps waiting.
    app.ask_leave();
    app.abandon_stalled_turn(now + Duration::from_secs(60));
    thread::sleep(Duration::from_millis(50));
    assert!(!app.exchange.as_ref().unwrap().is_finished());

    app.ask_leave();
    app.abandon_stalled_turn(now + Duration::from_secs(60));
    wait_for_worker(&app);
    app.finish_exchange()?;
    assert!(app.rescue.is_some());
    assert_eq!(tick, 0);
    drop(guest);
    Ok(())
}
